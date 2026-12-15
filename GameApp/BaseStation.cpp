#include "pch.h"

#include "BaseStation.h"

#include "OutpostCues.h"
#include "StationParts.h"

#include <algorithm>
#include <array>
#include <cmath>
#include <cstddef>
#include <cstdint>
#include <limits>
#include <numbers>
#include <optional>
#include <vector>

namespace GameApp
{

namespace
{

using NeuronClient::MeshAxis;
using NeuronClient::MeshInstance;
using NeuronClient::MeshTransform;
using NeuronClient::ModelTable;
using NeuronClient::Point;
using NeuronClient::Rect;
using NeuronClient::StationPart;

constexpr double PI = std::numbers::pi;

// Tools/StationModels/README.md section 4: the heights a part takes on the spire, in metres.
constexpr float KEEL_METERS = 44.0f;
constexpr float COLLAR_METERS = 14.0f;
constexpr float BUILD_FRAME_METERS = 20.0f; // the build frame as made, stretched to the section it stands round
constexpr float DEPOT_TIER_METERS = 20.0f;
constexpr float SHIPYARD_END_METERS = 3.0f;
constexpr float SHIPYARD_BAY_METERS = 42.0f;
constexpr float HABITAT_RING_METERS = 13.0f;
constexpr float DOCK_HUB_METERS = 12.0f;
constexpr float COMMAND_CORE_METERS = 36.0f;
constexpr float COMMAND_DECK_METERS = 12.0f;
constexpr float COMMAND_CAP_METERS = 8.0f;
constexpr float LAB_METERS = 24.0f;
constexpr std::array<float, 3> LAB_BOOM_METERS = {6.5f, 12.0f, 17.5f};
constexpr float ARRAY_MAST_METERS = 24.0f;
constexpr float ARRAY_TIP_METERS = 40.0f;

// The highest level each family's parts show (the README's table).
constexpr std::int32_t ARRAY_MOST = 4;
constexpr std::int32_t LAB_MOST = 3;
constexpr std::int32_t COMMAND_MOST = 5;
constexpr std::int32_t DOCK_MOST = 5;
constexpr std::int32_t HABITAT_MOST = 6;
constexpr std::int32_t SHIPYARD_MOST = 3;
constexpr std::int32_t DEPOT_MOST = 6;

// The order on the spire from the keel up (D302, D303).
constexpr std::array<ModuleKind, 7> SPIRE_ORDER = {ModuleKind::Depot,   ModuleKind::Shipyard, ModuleKind::Habitat, ModuleKind::Dock,
                                                   ModuleKind::Command, ModuleKind::Lab,      ModuleKind::Array};

// Each section's body and reach from the axis, in metres, from the parts' boxes (README section 5): the body is where
// a callout's hairline ends, the reach what the camera keeps in view.
struct Girth
{
  float coreMeters = 0.0f;
  float reachMeters = 0.0f;
};
constexpr Girth KEEL_GIRTH = {30.0f, 49.0f};
constexpr Girth COLLAR_GIRTH = {16.0f, 23.0f};

[[nodiscard]] Girth GirthOf(ModuleKind _kind) noexcept
{
  switch (_kind)
  {
  case ModuleKind::Depot:
    return {9.0f, 24.0f};
  case ModuleKind::Shipyard:
    return {21.0f, 30.0f};
  case ModuleKind::Habitat:
    return {26.0f, 46.0f};
  case ModuleKind::Dock:
    return {10.0f, 55.0f};
  case ModuleKind::Command:
    return {30.0f, 57.0f};
  case ModuleKind::Lab:
    return {13.0f, 53.0f};
  case ModuleKind::Array:
    return {4.0f, 17.0f};
  case ModuleKind::Mine:
  case ModuleKind::IceWorks:
  case ModuleKind::Defenses:
    break;
  }
  return {};
}

[[nodiscard]] std::array<float, 3> Unit(const std::array<float, 3>& _vector) noexcept
{
  const float length = std::sqrt(_vector[0] * _vector[0] + _vector[1] * _vector[1] + _vector[2] * _vector[2]);
  return length > 0.0f ? std::array<float, 3>{_vector[0] / length, _vector[1] / length, _vector[2] / length} : _vector;
}

constexpr double FIELD_OF_VIEW_RADIANS = STATION_FIELD_OF_VIEW_DEGREES * PI / 180.0;

} // namespace

std::array<float, 4> LinearFromDisplay(const std::array<float, 4>& _display) noexcept
{
  return {NeuronClient::LinearFromDisplay(_display[0]), NeuronClient::LinearFromDisplay(_display[1]),
          NeuronClient::LinearFromDisplay(_display[2]), _display[3]};
}

std::array<std::array<float, 4>, 6> StationMaterials(const NeuronClient::Theme& _theme) noexcept
{
  // The theme's colour shaded as the bench had it, as the screen shows it, then decoded to light.
  const auto shade = [](const NeuronClient::Color& _color, float _share)
  { return LinearFromDisplay(std::array<float, 4>{_color.red * _share, _color.green * _share, _color.blue * _share, 1.0f}); };
  return {shade(_theme.standing, 0.62f), shade(_theme.mutedText, 0.42f), shade(_theme.background, 1.0f),
          shade(_theme.needs, 1.0f),     shade(_theme.standing, 0.80f),  shade(_theme.accent, 0.85f)};
}

StationFill StationIceFill(const std::array<float, 4>& _starToward) noexcept
{
  // The ice is a Lambertian ground of the colour it is drawn in, lit at the star's elevation over it: a face looking down
  // sees it fill the cone to the horizon, sin^2 of its half-angle, which is (R / (R + h))^2, of its hemisphere.
  const double ratio = STATION_BODY_RADIUS_METERS / (STATION_BODY_RADIUS_METERS + STATION_ORBIT_HEIGHT_METERS);
  const float strength = static_cast<float>(std::max(0.0, static_cast<double>(_starToward[1])) * ratio * ratio);
  StationFill fill;
  // In light: the star's colour and the ice's, each authored as the screen shows it, decoded (C-25).
  for (std::size_t channel = 0; channel < 3; ++channel)
  {
    fill.color[channel] =
      NeuronClient::LinearFromDisplay(STATION_STAR_COLOR[channel]) * NeuronClient::LinearFromDisplay(ICE_MEAN_COLOR[channel]) * strength;
  }
  return fill;
}

double HorizonDepressionRadians() noexcept
{
  return std::acos(STATION_BODY_RADIUS_METERS / (STATION_BODY_RADIUS_METERS + STATION_ORBIT_HEIGHT_METERS));
}

double StationPitchRadians() noexcept
{
  return HorizonDepressionRadians() - FIELD_OF_VIEW_RADIANS * 0.5;
}

bool StandsOnSurface(ModuleKind _kind) noexcept
{
  return _kind == ModuleKind::Mine || _kind == ModuleKind::IceWorks;
}

std::int32_t StationLevelOf(ModuleKind _kind, std::int32_t _level) noexcept
{
  std::int32_t most = 0;
  switch (_kind)
  {
  case ModuleKind::Array:
    most = ARRAY_MOST;
    break;
  case ModuleKind::Lab:
    most = LAB_MOST;
    break;
  case ModuleKind::Command:
    most = COMMAND_MOST;
    break;
  case ModuleKind::Dock:
    most = DOCK_MOST;
    break;
  case ModuleKind::Habitat:
    most = HABITAT_MOST;
    break;
  case ModuleKind::Shipyard:
    most = SHIPYARD_MOST;
    break;
  case ModuleKind::Depot:
    most = DEPOT_MOST;
    break;
  case ModuleKind::Mine:
  case ModuleKind::IceWorks:
  case ModuleKind::Defenses:
    return 0;
  }
  return std::clamp(_level, 1, most);
}

float ModuleHeightMeters(ModuleKind _kind, std::int32_t _level) noexcept
{
  const std::int32_t level = StationLevelOf(_kind, _level);
  const auto count = static_cast<float>(level);
  switch (_kind)
  {
  case ModuleKind::Array:
    return ARRAY_MAST_METERS * count + ARRAY_TIP_METERS;
  case ModuleKind::Lab:
    return LAB_METERS;
  case ModuleKind::Command:
    return COMMAND_CORE_METERS + COMMAND_DECK_METERS * (count - 1.0f) + COMMAND_CAP_METERS;
  case ModuleKind::Dock:
    return DOCK_HUB_METERS * count;
  case ModuleKind::Habitat:
    return HABITAT_RING_METERS * count;
  case ModuleKind::Shipyard:
    return 2.0f * SHIPYARD_END_METERS + SHIPYARD_BAY_METERS * count;
  case ModuleKind::Depot:
  {
    // A tier for every two tanks, the odd one with a tier of its own: the count is whole.
    const std::int32_t tiers = (level + 1) / 2;
    return DEPOT_TIER_METERS * static_cast<float>(tiers);
  }
  case ModuleKind::Mine:
  case ModuleKind::IceWorks:
  case ModuleKind::Defenses:
    break;
  }
  return 0.0f;
}

StationPlan PlanStation(const BaseSnapshot& _base)
{
  StationPlan plan;
  float foot = 0.0f;
  const auto add = [&](StationSection _section, Girth _girth)
  {
    _section.footMeters = foot;
    _section.coreMeters = _girth.coreMeters;
    _section.reachMeters = _girth.reachMeters;
    foot += _section.heightMeters;
    plan.sections.push_back(_section);
  };

  add({StationSectionKind::Keel, StationState::Standing, ModuleKind::Command, 0, std::nullopt, 0.0f, KEEL_METERS}, KEEL_GIRTH);
  // A base recovering from a sack shows its lights at a share until output returns (D284).
  if (_base.recoveringUntil.has_value() && _base.now < *_base.recoveringUntil)
  {
    plan.lampShare = RECOVERY_LAMP_SHARE;
  }

  // A new module going up on a site that holds none: it stands at its family's place, dark in its frame (C-17).
  const auto rising = [&](std::size_t _site) -> std::optional<ModuleKind>
  {
    const auto index = static_cast<std::uint32_t>(_site);
    const BaseSite& held = _base.sites[_site];
    const BaseQueueEntry* queued = _base.QueuedOn(index);
    const bool built = held.kind.has_value() && held.level >= 1;
    if (built || queued == nullptr || StandsOnSurface(queued->kind) || !QueueMarkOn(_base, index).ring)
    {
      return std::nullopt;
    }
    return queued->kind;
  };

  // The free sites' collars together above the keel, where the station grows, the lowest site nearest the keel. A
  // site whose module is only queued is a collar still, outlined while its build waits for a crew.
  for (std::size_t site = 0; site < _base.sites.size(); ++site)
  {
    const auto index = static_cast<std::uint32_t>(site);
    const BaseSite& held = _base.sites[site];
    const bool built = held.kind.has_value() && held.level >= 1;
    if (!built && !(held.kind.has_value() && StandsOnSurface(*held.kind)) && !rising(site).has_value())
    {
      StationSection collar = {StationSectionKind::Collar, StationState::Standing, ModuleKind::Command, 0, index, 0.0f, COLLAR_METERS};
      collar.state = FacilityStateOf(_base, index) == FacilityState::Planned ? StationState::Planned : StationState::Standing;
      add(collar, COLLAR_GIRTH);
    }
  }

  // Each module at its family's place, whichever site it stands on (D303): built, or rising. An outpost has one of each
  // kind.
  for (const ModuleKind kind : SPIRE_ORDER)
  {
    for (std::size_t site = 0; site < _base.sites.size(); ++site)
    {
      const auto index = static_cast<std::uint32_t>(site);
      const BaseSite& held = _base.sites[site];
      if (held.kind == kind && held.level >= 1)
      {
        const StationState state = QueueMarkOn(_base, index).ring ? StationState::Upgrading : StationState::Standing;
        add({StationSectionKind::Module, state, kind, StationLevelOf(kind, held.level), index, 0.0f, ModuleHeightMeters(kind, held.level)},
            GirthOf(kind));
      }
      else if (rising(site) == kind)
      {
        const std::int32_t level = _base.QueuedOn(index)->level;
        add({StationSectionKind::Module, StationState::Rising, kind, StationLevelOf(kind, level), index, 0.0f,
             ModuleHeightMeters(kind, level)},
            GirthOf(kind));
      }
    }
  }
  plan.heightMeters = foot;

  for (std::size_t site = 0; site < _base.sites.size(); ++site)
  {
    const BaseSite& held = _base.sites[site];
    if (held.kind.has_value() && StandsOnSurface(*held.kind))
    {
      // Its lights are out while its output is lost, and while it is not yet standing (C-17).
      const FacilityState state = FacilityStateOf(_base, static_cast<std::uint32_t>(site));
      plan.works.push_back({static_cast<std::uint32_t>(site), *held.kind, held.level, state == FacilityState::Operational});
    }
  }
  return plan;
}

std::vector<MeshInstance> StationInstances(const ModelTable& _table, const StationPlan& _plan, double _turnRadians)
{
  std::vector<MeshInstance> station;
  const MeshTransform turned = NeuronClient::MeshTurned(MeshAxis::Y, _turnRadians);
  // The README's placement: turned about the spire, counter-clockwise from above, and then raised.
  const auto place = [&](StationPart _part, float _heightMeters, double _turnDegrees, float _lamp)
  {
    const std::optional<std::size_t> found = _table.Find(static_cast<std::uint32_t>(_part));
    if (!found.has_value())
    {
      return;
    }
    MeshInstance instance;
    instance.part = static_cast<std::uint32_t>(*found);
    const MeshTransform at = NeuronClient::MeshThen(NeuronClient::MeshTurned(MeshAxis::Y, _turnDegrees * PI / 180.0),
                                                    NeuronClient::MeshMoved(0.0f, _heightMeters, 0.0f));
    instance.world = NeuronClient::MeshThen(at, turned);
    instance.lamp = _lamp;
    station.push_back(instance);
  };

  for (const StationSection& section : _plan.sections)
  {
    const float foot = section.footMeters;
    const std::int32_t level = section.level;
    const auto count = static_cast<std::size_t>(std::max(level, 0));
    // A standing module and the keel are lit at the plan's share, a rising module is dark (C-17).
    const float lit = section.state == StationState::Rising ? 0.0f : _plan.lampShare;
    switch (section.kind)
    {
    case StationSectionKind::Keel:
      place(StationPart::Keel, foot, 0.0, _plan.lampShare);
      continue;
    case StationSectionKind::Collar:
      // A free collar has no lamp; a planned one is outlined by the lamps' spill on its struts.
      place(StationPart::Collar, foot, 0.0, section.state == StationState::Planned ? 1.0f : 0.0f);
      continue;
    case StationSectionKind::Module:
      break;
    }
    switch (section.module)
    {
    case ModuleKind::Depot:
      // A tier for every two tanks, each turned 60 degrees on from the one below, and its tanks to one side and the other.
      for (std::size_t tank = 0; tank < count; ++tank)
      {
        const std::size_t tier = tank / 2;
        const float height = foot + DEPOT_TIER_METERS * static_cast<float>(tier);
        const double turn = 60.0 * static_cast<double>(tier);
        if (tank % 2 == 0)
        {
          place(StationPart::DepotTier, height, turn, lit);
        }
        place(StationPart::DepotTank, height, turn + (tank % 2 == 0 ? 0.0 : 180.0), lit);
      }
      break;
    case ModuleKind::Shipyard:
      place(StationPart::ShipyardEnd, foot, 0.0, lit);
      for (std::size_t bay = 0; bay < count; ++bay)
      {
        place(StationPart::ShipyardBay, foot + SHIPYARD_END_METERS + SHIPYARD_BAY_METERS * static_cast<float>(bay), 0.0, lit);
      }
      place(StationPart::ShipyardEnd, foot + SHIPYARD_END_METERS + SHIPYARD_BAY_METERS * static_cast<float>(count), 0.0, lit);
      break;
    case ModuleKind::Habitat:
      for (std::size_t ring = 0; ring < count; ++ring)
      {
        place(StationPart::HabitatRing, foot + HABITAT_RING_METERS * static_cast<float>(ring), 0.0, lit);
      }
      break;
    case ModuleKind::Dock:
      // The first arm is the topmost, and the arms stand to one side and the other in turn.
      for (std::size_t arm = 0; arm < count; ++arm)
      {
        const float height = foot + DOCK_HUB_METERS * static_cast<float>(count - 1 - arm);
        place(StationPart::DockHub, height, 0.0, lit);
        place(StationPart::DockArm, height, 180.0 * static_cast<double>(arm), lit);
      }
      break;
    case ModuleKind::Command:
      place(StationPart::CommandCore, foot, 0.0, lit);
      for (std::size_t deck = 0; deck + 1 < count; ++deck)
      {
        place(StationPart::CommandDeck, foot + COMMAND_CORE_METERS + COMMAND_DECK_METERS * static_cast<float>(deck), 0.0, lit);
      }
      place(StationPart::CommandCap, foot + COMMAND_CORE_METERS + COMMAND_DECK_METERS * static_cast<float>(count - 1), 0.0, lit);
      break;
    case ModuleKind::Lab:
      // The drum, and its booms in one plane, the long end to one side and the other in turn.
      place(StationPart::LabCore, foot, 0.0, lit);
      for (std::size_t boom = 0; boom < std::min(count, LAB_BOOM_METERS.size()); ++boom)
      {
        place(StationPart::LabBoom, foot + LAB_BOOM_METERS[boom], boom % 2 == 0 ? 0.0 : 180.0, lit);
      }
      break;
    case ModuleKind::Array:
      // Lengths of mast, each a quarter turn on, and the mast's head.
      for (std::size_t mast = 0; mast < count; ++mast)
      {
        place(StationPart::ArrayMast, foot + ARRAY_MAST_METERS * static_cast<float>(mast), 90.0 * static_cast<double>(mast), lit);
      }
      place(StationPart::ArrayTip, foot + ARRAY_MAST_METERS * static_cast<float>(count), 0.0, lit);
      break;
    case ModuleKind::Mine:
    case ModuleKind::IceWorks:
    case ModuleKind::Defenses:
      break;
    }
    if (section.state == StationState::Rising || section.state == StationState::Upgrading)
    {
      // A frame of struts round the section going up, stretched to its height (README section 4); it has no lamp.
      if (const std::optional<std::size_t> frame = _table.Find(static_cast<std::uint32_t>(StationPart::BuildFrame)); frame.has_value())
      {
        MeshInstance instance;
        instance.part = static_cast<std::uint32_t>(*frame);
        const MeshTransform stretched = NeuronClient::MeshThen(
          NeuronClient::MeshStretched(1.0f, section.heightMeters / BUILD_FRAME_METERS, 1.0f), NeuronClient::MeshMoved(0.0f, foot, 0.0f));
        instance.world = NeuronClient::MeshThen(stretched, turned);
        station.push_back(instance);
      }
    }
  }
  return station;
}

StationCamera::StationCamera(const StationPlan& _plan, const Rect& _box, const Rect& _frame) noexcept
{
  const double boxWidth = std::max(1.0, static_cast<double>(_box.Width()));
  const double boxHeight = std::max(1.0, static_cast<double>(_box.Height()));
  const double aspect = boxWidth / boxHeight;
  double reach = 1.0;
  for (const StationSection& section : _plan.sections)
  {
    reach = std::max(reach, static_cast<double>(section.reachMeters));
  }
  const double height = std::max(1.0, static_cast<double>(_plan.heightMeters));

  // Stand back until the station would fill the box, more or less; the box's own scale below makes it exact.
  const double viewPerMeter = 2.0 * std::tan(FIELD_OF_VIEW_RADIANS * 0.5);
  const double distance = std::max(height / viewPerMeter, 2.0 * reach / (aspect * viewPerMeter)) * 1.2;
  const std::array<double, 3> target = {0.0, height * 0.5, 0.0};
  const std::array<double, 3> eye = {0.0, target[1] + distance * std::sin(StationPitchRadians()),
                                     distance * std::cos(StationPitchRadians())};
  m_eye = eye;
  m_distance = distance;
  // Near enough for the station and far enough for a siege's raiders standing off beyond it (C-17).
  const double around = std::hypot(height * 0.5, reach) * 1.5;
  m_view = NeuronClient::MeshLookAt(eye, target, {0.0, 1.0, 0.0}, FIELD_OF_VIEW_RADIANS, aspect, std::max(1.0, distance - around),
                                    distance + std::max(around, RAIDER_STANDOFF_METERS * 1.25));
  m_toward = Unit({0.0f, static_cast<float>(std::sin(StationPitchRadians())), static_cast<float>(std::cos(StationPitchRadians()))});
  m_up = Unit({0.0f, static_cast<float>(std::cos(StationPitchRadians())), -static_cast<float>(std::sin(StationPitchRadians()))});

  // What the station takes in the camera's view, whichever way it is turned: each section as a drum of its reach.
  float lowX = std::numeric_limits<float>::max();
  float highX = std::numeric_limits<float>::lowest();
  float lowY = std::numeric_limits<float>::max();
  float highY = std::numeric_limits<float>::lowest();
  for (const StationSection& section : _plan.sections)
  {
    const float reachMeters = section.reachMeters;
    for (const float y : {section.footMeters, section.footMeters + section.heightMeters})
    {
      for (const std::array<float, 3> point : {std::array<float, 3>{reachMeters, y, 0.0f}, std::array<float, 3>{-reachMeters, y, 0.0f},
                                               std::array<float, 3>{0.0f, y, reachMeters}, std::array<float, 3>{0.0f, y, -reachMeters}})
      {
        const std::array<float, 4> seen = NeuronClient::MeshClipAt(m_view, point);
        lowX = std::min(lowX, seen[0]);
        highX = std::max(highX, seen[0]);
        lowY = std::min(lowY, seen[1]);
        highY = std::max(highY, seen[1]);
      }
    }
  }

  // In the box's pixels the camera's view is square, so one scale fits both ways: the axis in the middle of the box,
  // the foot on the box's foot, and the station as large as the box lets it be.
  const float halfWidth = static_cast<float>(boxWidth * 0.5);
  const float halfHeight = static_cast<float>(boxHeight * 0.5);
  const float spanX = std::max(1e-4f, 2.0f * std::max(std::abs(lowX), std::abs(highX)));
  const float spanY = std::max(1e-4f, highY - lowY);
  const float share = std::min(static_cast<float>(boxWidth) / (spanX * halfWidth), static_cast<float>(boxHeight) / (spanY * halfHeight));
  m_scaleX = share * halfWidth;
  m_scaleY = share * halfHeight;
  m_centerX = (_box.left + _box.right) * 0.5f;
  m_footY = _box.bottom;
  m_footNdc = lowY;
  m_bounds = {m_centerX - m_scaleX * spanX * 0.5f, m_footY - m_scaleY * spanY, m_centerX + m_scaleX * spanX * 0.5f, m_footY};
  m_frameMiddle = _frame.Center();

  // The frame's clip: the box's pixels as the whole frame's -1 to 1, on the camera's rows. A move and a scale of x and y
  // after the divide are rows of the clip transform mixed with its w row, so the depth and the faces' winding stay.
  const float frameWidth = std::max(1.0f, _frame.Width());
  const float frameHeight = std::max(1.0f, _frame.Height());
  const float ax = 2.0f * m_scaleX / frameWidth;
  const float bx = 2.0f * (m_centerX - _frame.left) / frameWidth - 1.0f;
  const float ay = 2.0f * m_scaleY / frameHeight;
  const float by = 1.0f - 2.0f * (m_footY - _frame.top + m_scaleY * m_footNdc) / frameHeight;
  m_clip = m_view;
  for (std::size_t column = 0; column < 4; ++column)
  {
    m_clip[column] = ax * m_view[column] + bx * m_view[12 + column];
    m_clip[4 + column] = ay * m_view[4 + column] + by * m_view[12 + column];
  }
}

float StationCamera::FocalPixels() const noexcept
{
  return m_scaleY / static_cast<float>(std::tan(FIELD_OF_VIEW_RADIANS * 0.5));
}

StationSky StationCamera::Sky(double _orbitRadians) const noexcept
{
  // The camera gone round the spire: its axes turned about Y as MeshTurned turns a point, so a star crosses the screen as
  // a fixed point of the world far along its direction would.
  const float cosine = static_cast<float>(std::cos(_orbitRadians));
  const float sine = static_cast<float>(std::sin(_orbitRadians));
  const auto round = [&](const std::array<float, 3>& _axis)
  { return std::array<float, 3>{cosine * _axis[0] + sine * _axis[2], _axis[1], cosine * _axis[2] - sine * _axis[0]}; };
  StationSky sky;
  sky.basis.right = round(m_right);
  sky.basis.up = round(m_up);
  sky.basis.toward = round(m_toward);
  // The camera's axis, its clip's x and y of 0, on the frame's pixels, from the frame's middle.
  sky.basis.axisOffsetPixels = {m_centerX - m_frameMiddle.x, m_footY + m_scaleY * m_footNdc - m_frameMiddle.y};
  sky.focalPixels = FocalPixels();
  return sky;
}

NeuronClient::NearBodyView StationCamera::NearBody() const noexcept
{
  const StationSky sky = Sky(0.0);
  NeuronClient::NearBodyView view;
  view.right = sky.basis.right;
  view.up = sky.basis.up;
  view.toward = sky.basis.toward;
  view.axisOffsetPixels = sky.basis.axisOffsetPixels;
  view.focalPixels = sky.focalPixels;
  view.distanceRadii =
    static_cast<float>((STATION_BODY_RADIUS_METERS + STATION_ORBIT_HEIGHT_METERS + m_eye[1]) / STATION_BODY_RADIUS_METERS);
  return view;
}

std::array<float, 3> StationStarSeen(const StationCamera& _camera, const std::array<float, 3>& _bearing) noexcept
{
  const std::array<float, 4> world = _camera.WorldToward(_bearing);
  const StationSky sky = _camera.Sky(0.0);
  // The bearing on the level, or the camera's left where the light stands straight up or down.
  double x = world[0];
  double z = world[2];
  double across = std::hypot(x, z);
  if (across < 1e-6)
  {
    x = -sky.basis.right[0];
    z = -sky.basis.right[2];
    across = std::hypot(x, z);
  }
  const double elevation = STATION_STAR_ELEVATION_DEGREES * PI / 180.0;
  const std::array<double, 3> star = {std::cos(elevation) * x / across, std::sin(elevation), std::cos(elevation) * z / across};
  const auto seen = [&](const std::array<float, 3>& _axis)
  { return static_cast<float>(star[0] * _axis[0] + star[1] * _axis[1] + star[2] * _axis[2]); };
  return {seen(sky.basis.right), seen(sky.basis.up), seen(sky.basis.toward)};
}

float StationCamera::HorizonAt(float _x) const noexcept
{
  // A pixel's ray in the camera's frame is forward + a right + b up, a and b in the image plane at unit distance. The
  // rays that touch the body make the angle of the horizon's depression below the level, so a ray's world height over
  // its length is -sin(depression): with the camera turned down by the pitch, that is a quadratic in b for each a.
  const double tangent = std::tan(FIELD_OF_VIEW_RADIANS * 0.5);
  const double perPixel = tangent / static_cast<double>(m_scaleY);
  const double a = static_cast<double>(_x - m_centerX) * perPixel;
  const double pitch = StationPitchRadians();
  const double sine = std::sin(HorizonDepressionRadians());
  const double c = std::cos(pitch);
  const double s = std::sin(pitch);
  // (b c - s)^2 = sine^2 (1 + a^2 + b^2), on the side where the ray goes down.
  const double qa = c * c - sine * sine;
  const double qb = -2.0 * s * c;
  const double qc = s * s - sine * sine * (1.0 + a * a);
  const double root = std::sqrt(std::max(0.0, qb * qb - 4.0 * qa * qc));
  const double b = (-qb - root) / (2.0 * qa); // the lower root: b c - s < 0, the ray going down
  const double ndc = b / tangent;
  return m_footY - m_scaleY * static_cast<float>(ndc - static_cast<double>(m_footNdc));
}

std::array<float, 3> StationCamera::WorldAt(Point _screen, double _beyondMeters) const noexcept
{
  // The pixel's ray in the camera's frame, as HorizonAt has it, then carried out along the view to the distance.
  const double tangent = std::tan(FIELD_OF_VIEW_RADIANS * 0.5);
  const double a = static_cast<double>(_screen.x - m_centerX) * tangent / static_cast<double>(m_scaleY);
  const double b = (static_cast<double>(m_footY - _screen.y) / static_cast<double>(m_scaleY) + static_cast<double>(m_footNdc)) * tangent;
  const double along = m_distance + _beyondMeters;
  std::array<float, 3> point = {};
  for (std::size_t axis = 0; axis < 3; ++axis)
  {
    const double forward = -static_cast<double>(m_toward[axis]);
    point[axis] =
      static_cast<float>(m_eye[axis] + along * (forward + a * static_cast<double>(m_right[axis]) + b * static_cast<double>(m_up[axis])));
  }
  return point;
}

Point StationCamera::ScreenAt(const std::array<float, 3>& _point) const noexcept
{
  const std::array<float, 4> seen = NeuronClient::MeshClipAt(m_view, _point);
  return {m_centerX + m_scaleX * seen[0], m_footY - m_scaleY * (seen[1] - m_footNdc)};
}

std::array<float, 4> StationCamera::WorldToward(const std::array<float, 3>& _seen) const noexcept
{
  const std::array<float, 3> world = Unit({_seen[0] * m_right[0] + _seen[1] * m_up[0] + _seen[2] * m_toward[0],
                                           _seen[0] * m_right[1] + _seen[1] * m_up[1] + _seen[2] * m_toward[1],
                                           _seen[0] * m_right[2] + _seen[1] * m_up[2] + _seen[2] * m_toward[2]});
  return {world[0], world[1], world[2], 0.0f};
}

void StationTurn::Drag(double _radians) noexcept
{
  m_dragging = true;
  m_releasedAt.reset();
  m_settleLeft = 0;
  m_radians = std::remainder(m_radians + _radians, 2.0 * PI);
}

void StationTurn::Release(std::optional<std::int64_t> _nowMilliseconds) noexcept
{
  if (!m_dragging)
  {
    return;
  }
  m_dragging = false;
  m_releasedRadians = m_radians;
  m_releasedAt = _nowMilliseconds;
  if (!_nowMilliseconds.has_value())
  {
    // With no clock to ease by, it comes back at once.
    m_radians = 0.0;
    m_settleLeft = STATION_SETTLE_FRAMES;
  }
}

void StationTurn::Advance(std::optional<std::int64_t> _nowMilliseconds) noexcept
{
  if (m_dragging || !m_releasedAt.has_value() || !_nowMilliseconds.has_value())
  {
    return;
  }
  const std::int64_t easing = *_nowMilliseconds - *m_releasedAt - STATION_HOLD_MILLISECONDS;
  if (easing < 0)
  {
    return;
  }
  if (easing >= STATION_EASE_MILLISECONDS)
  {
    m_radians = 0.0;
    m_releasedAt.reset();
    m_settleLeft = STATION_SETTLE_FRAMES;
    return;
  }
  // A smooth step from the turn it was let go at to its rest.
  const double t = static_cast<double>(easing) / static_cast<double>(STATION_EASE_MILLISECONDS);
  m_radians = m_releasedRadians * (1.0 - t * t * (3.0 - 2.0 * t));
}

std::optional<std::int64_t> StationTurn::NextFrameMilliseconds(std::optional<std::int64_t> _nowMilliseconds) noexcept
{
  if (m_releasedAt.has_value() && _nowMilliseconds.has_value())
  {
    const std::int64_t held = *_nowMilliseconds - *m_releasedAt;
    return held < STATION_HOLD_MILLISECONDS ? STATION_HOLD_MILLISECONDS - held : STATION_FRAME_MILLISECONDS;
  }
  if (m_settleLeft > 0)
  {
    --m_settleLeft;
    return STATION_FRAME_MILLISECONDS;
  }
  return std::nullopt;
}

} // namespace GameApp
