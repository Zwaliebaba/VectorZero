#include "pch.h"

#include "BaseStation.h"

#include "OutpostCues.h"
#include "ShipKind.h"
#include "StationParts.h"
#include "Tuning.h"

#include <algorithm>
#include <array>
#include <cmath>
#include <cstddef>
#include <cstdint>
#include <limits>
#include <numbers>
#include <optional>
#include <string_view>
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

// Command's berths (D97: COMMAND_BERTHS).
constexpr std::uint32_t COMMAND_PLACES = 2;
// How far apart ships wait beside the seat's ship at Command, in metres.
constexpr float SHIP_SIDE_GAP_METERS = 4.0f;
// A standard gravity, for a thrust given in milli-g.
constexpr double STANDARD_GRAVITY = 9.80665;
// How much of the box the Dock's shot fills at the end of the glide.
constexpr float DOCK_SHOT_FILL = 0.9f;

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
constexpr Girth COLLAR_GIRTH = {7.0f, 13.0f};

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

/// _axis turned by _radians toward _other, square to it, both of unit length: a camera's axis after a roll.
[[nodiscard]] std::array<double, 3> Rolled(const std::array<double, 3>& _axis, const std::array<double, 3>& _other,
                                           double _radians) noexcept
{
  std::array<double, 3> turned = {};
  for (std::size_t index = 0; index < 3; ++index)
  {
    turned[index] = std::cos(_radians) * _axis[index] + std::sin(_radians) * _other[index];
  }
  return turned;
}

using Vector = std::array<double, 3>;

[[nodiscard]] double Dot(const Vector& _a, const Vector& _b) noexcept
{
  return _a[0] * _b[0] + _a[1] * _b[1] + _a[2] * _b[2];
}

[[nodiscard]] Vector Cross(const Vector& _a, const Vector& _b) noexcept
{
  return {_a[1] * _b[2] - _a[2] * _b[1], _a[2] * _b[0] - _a[0] * _b[2], _a[0] * _b[1] - _a[1] * _b[0]};
}

[[nodiscard]] Vector UnitOf(const Vector& _vector) noexcept
{
  const double length = std::sqrt(Dot(_vector, _vector));
  return length > 0.0 ? Vector{_vector[0] / length, _vector[1] / length, _vector[2] / length} : _vector;
}

[[nodiscard]] Vector Wide(const std::array<float, 3>& _vector) noexcept
{
  return {_vector[0], _vector[1], _vector[2]};
}

[[nodiscard]] std::array<float, 3> Narrow(const Vector& _vector) noexcept
{
  return {static_cast<float>(_vector[0]), static_cast<float>(_vector[1]), static_cast<float>(_vector[2])};
}

/// A turn as a unit quaternion: w, then x, y and z.
using Turn = std::array<double, 4>;

/// The turn that carries the axes x, y and z onto _right, _up and _toward, which are a right-handed frame.
[[nodiscard]] Turn TurnOf(const Vector& _right, const Vector& _up, const Vector& _toward) noexcept
{
  // The matrix's columns are the axes; Shepperd's choice of the largest of the four for the division.
  const double trace = _right[0] + _up[1] + _toward[2];
  Turn turn = {};
  if (trace > 0.0)
  {
    const double root = std::sqrt(trace + 1.0) * 2.0;
    turn = {0.25 * root, (_up[2] - _toward[1]) / root, (_toward[0] - _right[2]) / root, (_right[1] - _up[0]) / root};
  }
  else if (_right[0] > _up[1] && _right[0] > _toward[2])
  {
    const double root = std::sqrt(1.0 + _right[0] - _up[1] - _toward[2]) * 2.0;
    turn = {(_up[2] - _toward[1]) / root, 0.25 * root, (_up[0] + _right[1]) / root, (_toward[0] + _right[2]) / root};
  }
  else if (_up[1] > _toward[2])
  {
    const double root = std::sqrt(1.0 + _up[1] - _right[0] - _toward[2]) * 2.0;
    turn = {(_toward[0] - _right[2]) / root, (_up[0] + _right[1]) / root, 0.25 * root, (_toward[1] + _up[2]) / root};
  }
  else
  {
    const double root = std::sqrt(1.0 + _toward[2] - _right[0] - _up[1]) * 2.0;
    turn = {(_right[1] - _up[0]) / root, (_toward[0] + _right[2]) / root, (_toward[1] + _up[2]) / root, 0.25 * root};
  }
  return turn;
}

/// The axis _axis, 0 for x, 1 for y and 2 for z, carried by _turn.
[[nodiscard]] Vector TurnedAxis(const Turn& _turn, std::size_t _axis) noexcept
{
  const auto [w, x, y, z] = _turn;
  switch (_axis)
  {
  case 0:
    return {1.0 - 2.0 * (y * y + z * z), 2.0 * (x * y + w * z), 2.0 * (x * z - w * y)};
  case 1:
    return {2.0 * (x * y - w * z), 1.0 - 2.0 * (x * x + z * z), 2.0 * (y * z + w * x)};
  default:
    return {2.0 * (x * z + w * y), 2.0 * (y * z - w * x), 1.0 - 2.0 * (x * x + y * y)};
  }
}

/// Part way from the unit vector _from to _to, by the shorter way round, at an even rate.
[[nodiscard]] Vector Between(const Vector& _from, const Vector& _to, double _share) noexcept
{
  const double cosine = std::clamp(Dot(_from, _to), -1.0, 1.0);
  const double angle = std::acos(cosine);
  if (angle < 1e-9)
  {
    return _to;
  }
  const double a = std::sin((1.0 - _share) * angle) / std::sin(angle);
  const double b = std::sin(_share * angle) / std::sin(angle);
  return UnitOf(Vector{a * _from[0] + b * _to[0], a * _from[1] + b * _to[1], a * _from[2] + b * _to[2]});
}

/// Part way from _from to _to, by the shorter way, at an even rate.
[[nodiscard]] Turn TurnBetween(const Turn& _from, Turn _to, double _share) noexcept
{
  double cosine = _from[0] * _to[0] + _from[1] * _to[1] + _from[2] * _to[2] + _from[3] * _to[3];
  if (cosine < 0.0)
  {
    cosine = -cosine;
    for (double& part : _to)
    {
      part = -part;
    }
  }
  double a = 1.0 - _share;
  double b = _share;
  if (cosine < 0.9999)
  {
    const double angle = std::acos(std::min(1.0, cosine));
    a = std::sin((1.0 - _share) * angle) / std::sin(angle);
    b = std::sin(_share * angle) / std::sin(angle);
  }
  Turn turn = {};
  for (std::size_t part = 0; part < 4; ++part)
  {
    turn[part] = a * _from[part] + b * _to[part];
  }
  const double length = std::sqrt(turn[0] * turn[0] + turn[1] * turn[1] + turn[2] * turn[2] + turn[3] * turn[3]);
  for (double& part : turn)
  {
    part /= length;
  }
  return turn;
}

} // namespace

std::array<float, 3> StationFrame::Local(const std::array<float, 3>& _world) const noexcept
{
  const auto dot = [&](const std::array<float, 3>& _axis) { return _axis[0] * _world[0] + _axis[1] * _world[1] + _axis[2] * _world[2]; };
  return {dot(x), dot(y), dot(z)};
}

std::array<float, 3> StationFrame::World(const std::array<float, 3>& _local) const noexcept
{
  std::array<float, 3> world = {};
  for (std::size_t axis = 0; axis < 3; ++axis)
  {
    world[axis] = _local[0] * x[axis] + _local[1] * y[axis] + _local[2] * z[axis];
  }
  return world;
}

/// How far through its log-distance the approach holds the limb on the rest's horizon line, from none at the switch; by
/// when the eye's bearing from the station has bent onto the rest camera's line of sight; and by when the camera has
/// turned from the map's axis to look at the station.
constexpr double APPROACH_HORIZON_HELD_SHARE = 0.4;
constexpr double APPROACH_BEND_SHARE = 0.5;
constexpr double APPROACH_AIM_SHARE = 0.15;

double ApproachExponent(double _logSpan) noexcept
{
  // (1 - u)^a of the log-distance left at u: a tenth of the station's rest size, ln 10 left, by 60% of the time.
  const double logSpan = std::max(_logSpan, 1e-9);
  return std::max(2.0, std::log(std::log(10.0) / logSpan) / std::log(1.0 - APPROACH_TENTH_SHARE));
}

double ApproachLogLeft(double _share, double _logSpan) noexcept
{
  const double share = std::clamp(_share, 0.0, 1.0);
  return _logSpan * std::pow(1.0 - share, ApproachExponent(_logSpan));
}

double ApproachStartSpeed(double _logSpan) noexcept
{
  return ApproachExponent(_logSpan) * _logSpan;
}

double ApproachLogSpanOf(const MapHandoff& _handoff, double _bodyRadiusMeters, double _restDistanceMeters) noexcept
{
  const double seen = std::atan(std::max(0.5f, _handoff.bodyRadiusPixels) / std::max(1.0f, _handoff.focalPixels));
  return std::log1p(_bodyRadiusMeters / std::sin(seen) / std::max(_restDistanceMeters, 1.0));
}

StationFrame StationFrameOn(const std::array<float, 3>& _right, const std::array<float, 3>& _up, const std::array<float, 3>& _toward,
                            const std::array<float, 3>& _star) noexcept
{
  // A point of the limb, at angle a round the disc from its right, has the level whose up is cos a right + sin a up; the
  // star stands over it at asin(r cos(a - b)), r and b the star's reach across the view and its angle round it.
  const Vector right = Wide(_right);
  const Vector up = Wide(_up);
  const Vector toward = Wide(_toward);
  const Vector star = UnitOf(Wide(_star));
  const double across = Dot(star, right);
  const double along = Dot(star, up);
  const double reach = std::hypot(across, along);
  const double wanted = std::sin(STATION_STAR_ELEVATION_DEGREES * PI / 180.0);
  double angle = PI * 0.5;
  if (reach > 1e-6)
  {
    const double bearing = std::atan2(along, across);
    const double off = reach > wanted ? std::acos(wanted / reach) : 0.0;
    // Of the two, the one nearer the top: the shorter way round from it.
    const auto fromTop = [](double _angle) { return std::abs(std::remainder(_angle - PI * 0.5, 2.0 * PI)); };
    angle = fromTop(bearing + off) <= fromTop(bearing - off) ? bearing + off : bearing - off;
  }
  const Vector y = UnitOf(Vector{std::cos(angle) * right[0] + std::sin(angle) * up[0], std::cos(angle) * right[1] + std::sin(angle) * up[1],
                                 std::cos(angle) * right[2] + std::sin(angle) * up[2]});
  const Vector z = UnitOf(Vector{toward[0] - Dot(toward, y) * y[0], toward[1] - Dot(toward, y) * y[1], toward[2] - Dot(toward, y) * y[2]});
  const Vector x = Cross(y, z);
  return {Narrow(x), Narrow(y), Narrow(z), Narrow(star)};
}

std::array<float, 4> LinearFromDisplay(const std::array<float, 4>& _display) noexcept
{
  return {NeuronClient::LinearFromDisplay(_display[0]), NeuronClient::LinearFromDisplay(_display[1]),
          NeuronClient::LinearFromDisplay(_display[2]), _display[3]};
}

double StationStarLux() noexcept
{
  return SOLAR_ILLUMINANCE_AT_ONE_AU_LUX / (CommonLogic::HOLLIN_ORBIT_RADIUS_AU * CommonLogic::HOLLIN_ORBIT_RADIUS_AU);
}

NeuronClient::MeshLightScale StationLightScale() noexcept
{
  // The star's light in the scene is STATION_STAR_COLOR decoded; its luminance, by the weights of the scene's primaries
  // (Rec. 709, sRGB's), is what StationStarLux lux look like, so a lux is that luminance over StationStarLux.
  const std::array<float, 4> star = LinearFromDisplay(STATION_STAR_COLOR);
  const double luminance = 0.2126 * star[0] + 0.7152 * star[1] + 0.0722 * star[2];
  const double lux = StationStarLux();
  return {luminance / lux, NeuronClient::MESH_LIGHT_REACH_SHARE * lux};
}

StationLights LightStation(const NeuronClient::ModelTable& _table, std::span<NeuronClient::MeshInstance> _instances,
                           std::span<const NeuronClient::MeshLight> _more)
{
  StationLights lit;
  lit.lights = NeuronClient::MeshLightsOf(_table, _instances, StationLightScale());
  lit.lights.insert(lit.lights.end(), _more.begin(), _more.end());
  lit.assignment = NeuronClient::AssignMeshLights(_table, _instances, lit.lights);
  return lit;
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

double HorizonDepressionRadians(const StationPlan& _plan) noexcept
{
  return std::acos(_plan.bodyRadiusMeters / (_plan.bodyRadiusMeters + _plan.orbitHeightMeters));
}

double StationPitchRadians() noexcept
{
  return HorizonDepressionRadians() - FIELD_OF_VIEW_RADIANS * 0.5;
}

double StationPitchRadians(const StationPlan& _plan) noexcept
{
  if (_plan.lean.has_value())
  {
    return HorizonDepressionRadians(_plan) - _plan.lean->aboveHorizonRadians;
  }
  return _plan.pitchRadians.value_or(HorizonDepressionRadians(_plan) - FIELD_OF_VIEW_RADIANS * 0.5);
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

float ModuleHeightMeters(ModuleKind _kind, std::int32_t _level, const StationGeometry& _geometry) noexcept
{
  const std::int32_t level = StationLevelOf(_kind, _level);
  const auto count = static_cast<float>(level);
  const StationGeometry& g = _geometry;
  switch (_kind)
  {
  case ModuleKind::Array:
    return g.arrayMastTop.heightMeters * count + g.arrayTipTop.heightMeters;
  case ModuleKind::Lab:
    return g.labCoreTop.heightMeters;
  case ModuleKind::Command:
    return g.commandCoreTop.heightMeters + g.commandDeckTop.heightMeters * (count - 1.0f) + g.commandCapTop.heightMeters;
  case ModuleKind::Dock:
    return g.dockHubTop.heightMeters * count;
  case ModuleKind::Habitat:
    return g.habitatRingTop.heightMeters * count;
  case ModuleKind::Shipyard:
    return 2.0f * g.shipyardEndTop.heightMeters + g.shipyardBayTop.heightMeters * count;
  case ModuleKind::Depot:
  {
    // A tier for every two tanks, the odd one with a tier of its own: the count is whole.
    const std::int32_t tiers = (level + 1) / 2;
    return g.depotTierTop.heightMeters * static_cast<float>(tiers);
  }
  case ModuleKind::Mine:
  case ModuleKind::IceWorks:
  case ModuleKind::Defenses:
    break;
  }
  return 0.0f;
}

StationPlan PlanStation(const BaseSnapshot& _base, const StationGeometry& _geometry)
{
  StationPlan plan;
  plan.geometry = _geometry;
  if (_base.bodyRadiusMeters.has_value() && *_base.bodyRadiusMeters > 0.0)
  {
    plan.bodyRadiusMeters = *_base.bodyRadiusMeters;
  }
  float foot = 0.0f;
  const auto add = [&](StationSection _section, Girth _girth)
  {
    _section.footMeters = foot;
    _section.coreMeters = _girth.coreMeters;
    _section.reachMeters = _girth.reachMeters;
    foot += _section.heightMeters;
    plan.sections.push_back(_section);
  };

  add({StationSectionKind::Keel, StationState::Standing, ModuleKind::Command, 0, std::nullopt, 0.0f, _geometry.keelTop.heightMeters},
      KEEL_GIRTH);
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
      StationSection collar = {StationSectionKind::Collar,      StationState::Standing, ModuleKind::Command, 0, index, 0.0f,
                               _geometry.collarTop.heightMeters};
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
        add({StationSectionKind::Module, state, kind, StationLevelOf(kind, held.level), index, 0.0f,
             ModuleHeightMeters(kind, held.level, _geometry)},
            GirthOf(kind));
      }
      else if (rising(site) == kind)
      {
        const std::int32_t level = _base.QueuedOn(index)->level;
        add({StationSectionKind::Module, StationState::Rising, kind, StationLevelOf(kind, level), index, 0.0f,
             ModuleHeightMeters(kind, level, _geometry)},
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

  const StationGeometry& g = _plan.geometry;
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
    // Each repeated part stands on the Top of the one below it, turned on by that Top's turn (D318).
    switch (section.module)
    {
    case ModuleKind::Depot:
    {
      // A tier for every two tanks, each on its tier's socket: the first and the second to one side and the other.
      float height = foot;
      double turn = 0.0;
      for (std::size_t tank = 0; tank < count; ++tank)
      {
        if (tank % 2 == 0 && tank > 0)
        {
          height += g.depotTierTop.heightMeters;
          turn += g.depotTierTop.turnDegrees;
        }
        if (tank % 2 == 0)
        {
          place(StationPart::DepotTier, height, turn, lit);
        }
        const StationMark& socket = g.depotTanks[tank % 2];
        place(StationPart::DepotTank, height + socket.heightMeters, turn + socket.turnDegrees, lit);
      }
      break;
    }
    case ModuleKind::Shipyard:
    {
      place(StationPart::ShipyardEnd, foot, 0.0, lit);
      float height = foot + g.shipyardEndTop.heightMeters;
      double turn = 0.0;
      for (std::size_t bay = 0; bay < count; ++bay)
      {
        place(StationPart::ShipyardBay, height, turn, lit);
        height += g.shipyardBayTop.heightMeters;
        turn += g.shipyardBayTop.turnDegrees;
      }
      place(StationPart::ShipyardEnd, height, 0.0, lit);
      break;
    }
    case ModuleKind::Habitat:
    {
      float height = foot;
      double turn = 0.0;
      for (std::size_t ring = 0; ring < count; ++ring)
      {
        place(StationPart::HabitatRing, height, turn, lit);
        height += g.habitatRingTop.heightMeters;
        turn += g.habitatRingTop.turnDegrees;
      }
      break;
    }
    case ModuleKind::Dock:
    {
      // The first arm is the topmost, and the arms stand to one side and the other in turn, each on its hub's socket.
      for (std::size_t arm = 0; arm < count; ++arm)
      {
        const auto below = static_cast<float>(count - 1 - arm); // how many hubs stand under this one
        const float height = foot + g.dockHubTop.heightMeters * below;
        const double turn = g.dockHubTop.turnDegrees * static_cast<double>(below);
        place(StationPart::DockHub, height, turn, lit);
        place(StationPart::DockArm, height + g.dockArm.heightMeters, turn + g.dockArm.turnDegrees + 180.0 * static_cast<double>(arm), lit);
      }
      break;
    }
    case ModuleKind::Command:
    {
      place(StationPart::CommandCore, foot, 0.0, lit);
      float height = foot + g.commandCoreTop.heightMeters;
      double turn = 0.0;
      for (std::size_t deck = 0; deck + 1 < count; ++deck)
      {
        place(StationPart::CommandDeck, height, turn, lit);
        height += g.commandDeckTop.heightMeters;
        turn += g.commandDeckTop.turnDegrees;
      }
      place(StationPart::CommandCap, height, 0.0, lit);
      break;
    }
    case ModuleKind::Lab:
      // The drum, and its booms on its sockets.
      place(StationPart::LabCore, foot, 0.0, lit);
      for (std::size_t boom = 0; boom < std::min(count, g.labBooms.size()); ++boom)
      {
        place(StationPart::LabBoom, foot + g.labBooms[boom].heightMeters, g.labBooms[boom].turnDegrees, lit);
      }
      break;
    case ModuleKind::Array:
    {
      // Lengths of mast, each turned on by the Top of the one below, and the mast's head.
      float height = foot;
      double turn = 0.0;
      for (std::size_t mast = 0; mast < count; ++mast)
      {
        place(StationPart::ArrayMast, height, turn, lit);
        height += g.arrayMastTop.heightMeters;
        turn += g.arrayMastTop.turnDegrees;
      }
      place(StationPart::ArrayTip, height, 0.0, lit);
      break;
    }
    case ModuleKind::Mine:
    case ModuleKind::IceWorks:
    case ModuleKind::Defenses:
      break;
    }
    if (section.state == StationState::Rising || section.state == StationState::Upgrading)
    {
      // A frame of struts round the section going up, stretched from its own Top to the section's height. Its work lamps
      // burn at the plan's share while the build runs, round a rising module that is dark and round a lit one alike.
      if (const std::optional<std::size_t> frame = _table.Find(static_cast<std::uint32_t>(StationPart::BuildFrame)); frame.has_value())
      {
        MeshInstance instance;
        instance.part = static_cast<std::uint32_t>(*frame);
        const MeshTransform stretched =
          NeuronClient::MeshThen(NeuronClient::MeshStretched(1.0f, section.heightMeters / g.buildFrameTop.heightMeters, 1.0f),
                                 NeuronClient::MeshMoved(0.0f, foot, 0.0f));
        instance.world = NeuronClient::MeshThen(stretched, turned);
        instance.lamp = _plan.lampShare;
        station.push_back(instance);
      }
    }
  }
  // The station's solids catch the star even before power returns. Visiting hulls and the
  // Shield are appended separately and keep their own finishes.
  for (MeshInstance& instance : station)
  {
    instance.flags |= NeuronClient::MESH_INSTANCE_HIGHLIGHTS;
  }
  return station;
}

StationPart HullOf(CommonLogic::ShipKind _kind) noexcept
{
  switch (_kind)
  {
  case CommonLogic::ShipKind::Survey:
  case CommonLogic::ShipKind::PicketBuoy: // the two of the Sight branch have no hull of their own yet (D432)
  case CommonLogic::ShipKind::SurveyDrone:
    return StationPart::SurveyShip;
  case CommonLogic::ShipKind::Settler:
    return StationPart::Settler;
  case CommonLogic::ShipKind::Guard:
    return StationPart::GuardShip;
  case CommonLogic::ShipKind::Trader:
    return StationPart::Trader;
  case CommonLogic::ShipKind::Freighter:
    return StationPart::Freighter;
  }
  return StationPart::SurveyShip;
}

HullSize HullSizeOf(StationPart _hull) noexcept
{
  // The hulls' boxes (README section 5): a ship's origin is its middle, its nose toward -Z and its roof toward +Y.
  switch (_hull)
  {
  case StationPart::SeatShip:
    return {30.0f, 5.0f, 7.4f};
  case StationPart::SurveyShip:
    return {45.0f, 20.7f, 10.5f};
  case StationPart::GuardShip:
    return {60.0f, 14.4f, 11.5f};
  case StationPart::Freighter:
    return {110.0f, 19.0f, 5.5f};
  case StationPart::Settler:
    return {120.0f, 17.7f, 17.7f};
  case StationPart::Trader:
    return {80.0f, 15.0f, 12.1f};
  case StationPart::Raider:
    return {50.0f, 17.4f, 9.0f};
  default:
    return {};
  }
}

namespace
{

/// The turn a point's -Z gives about +Y, right-handed, in degrees from 0 up to 360: to the whole degree where it is within
/// a ten-thousandth of one, which a direction held in singles cannot tell apart.
[[nodiscard]] double TurnDegrees(const std::array<float, 3>& _forward) noexcept
{
  constexpr double SNAP_DEGREES = 1e-4;
  double degrees = std::atan2(-static_cast<double>(_forward[0]), -static_cast<double>(_forward[2])) * 180.0 / PI;
  if (const double whole = std::round(degrees); std::abs(degrees - whole) < SNAP_DEGREES)
  {
    degrees = whole;
  }
  if (degrees < 0.0)
  {
    degrees += 360.0;
  }
  return degrees >= 360.0 ? degrees - 360.0 : degrees;
}

/// _forward with each part within a millionth of 0 or of 1 made exactly that, so that a direction along an axis, which
/// a turn held in singles leaves a little off it, is the axis.
[[nodiscard]] std::array<float, 3> Squared(const std::array<float, 3>& _forward) noexcept
{
  constexpr float SNAP = 1e-6f;
  std::array<float, 3> squared = _forward;
  for (float& part : squared)
  {
    if (std::abs(part) < SNAP)
    {
      part = 0.0f;
    }
    else if (std::abs(std::abs(part) - 1.0f) < SNAP)
    {
      part = part < 0.0f ? -1.0f : 1.0f;
    }
  }
  return squared;
}

} // namespace

StationGeometry StationGeometryOf(const NeuronClient::ModelTable* _table) noexcept
{
  StationGeometry geometry;
  if (_table == nullptr)
  {
    return geometry;
  }
  const auto find = [&](StationPart _part, std::string_view _name) { return _table->FindAttach(static_cast<std::uint32_t>(_part), _name); };
  // A Top or a socket: its height and its turn about the axis.
  const auto mark = [&](StationPart _part, std::string_view _name, StationMark& _outMark)
  {
    if (const NeuronClient::ModelAttach* attach = find(_part, _name))
    {
      _outMark = {attach->position[1], TurnDegrees(attach->forward)};
    }
  };
  const std::string_view top = NeuronClient::STATION_TOP_NODE;
  mark(StationPart::Keel, top, geometry.keelTop);
  mark(StationPart::Collar, top, geometry.collarTop);
  mark(StationPart::BuildFrame, top, geometry.buildFrameTop);
  mark(StationPart::DepotTier, top, geometry.depotTierTop);
  mark(StationPart::DepotTier, NeuronClient::STATION_TANK1_NODE, geometry.depotTanks[0]);
  mark(StationPart::DepotTier, NeuronClient::STATION_TANK2_NODE, geometry.depotTanks[1]);
  mark(StationPart::ShipyardEnd, top, geometry.shipyardEndTop);
  mark(StationPart::ShipyardBay, top, geometry.shipyardBayTop);
  mark(StationPart::HabitatRing, top, geometry.habitatRingTop);
  mark(StationPart::DockHub, top, geometry.dockHubTop);
  mark(StationPart::DockHub, NeuronClient::STATION_ARM_NODE, geometry.dockArm);
  mark(StationPart::CommandCore, top, geometry.commandCoreTop);
  mark(StationPart::CommandDeck, top, geometry.commandDeckTop);
  mark(StationPart::CommandCap, top, geometry.commandCapTop);
  mark(StationPart::LabCore, top, geometry.labCoreTop);
  mark(StationPart::LabCore, NeuronClient::STATION_BOOM1_NODE, geometry.labBooms[0]);
  mark(StationPart::LabCore, NeuronClient::STATION_BOOM2_NODE, geometry.labBooms[1]);
  mark(StationPart::LabCore, NeuronClient::STATION_BOOM3_NODE, geometry.labBooms[2]);
  mark(StationPart::ArrayMast, top, geometry.arrayMastTop);
  mark(StationPart::ArrayTip, top, geometry.arrayTipTop);
  if (const NeuronClient::ModelAttach* lock = find(StationPart::CommandCore, NeuronClient::STATION_LOCK_NODE))
  {
    geometry.lock = lock->position;
  }
  if (const NeuronClient::ModelAttach* berth = find(StationPart::DockArm, NeuronClient::STATION_BERTH_NODE))
  {
    geometry.berth = berth->position;
    geometry.berthNose = Squared(berth->forward);
  }
  return geometry;
}

std::vector<ShipBerth> PlaceShips(const StationPlan& _plan, std::span<const StationShip> _ships)
{
  const StationGeometry& g = _plan.geometry;
  std::vector<ShipBerth> berths;
  const StationSection* dock = nullptr;
  const StationSection* command = nullptr;
  for (const StationSection& section : _plan.sections)
  {
    if (section.kind == StationSectionKind::Module && section.module == ModuleKind::Dock)
    {
      dock = &section;
    }
    if (section.kind == StationSectionKind::Module && section.module == ModuleKind::Command)
    {
      command = &section;
    }
  }
  const auto arms = static_cast<std::size_t>(dock != nullptr ? std::max(dock->level, 0) : 0);
  if (arms == 0 && command == nullptr)
  {
    return berths;
  }

  // An arm's ships in line out from its berth along the berth's nose, the longest hull and a gap apart.
  const auto atArm = [&](const StationShip& _ship, std::uint32_t _place)
  {
    const std::size_t arm = _place % arms;
    const std::size_t place = _place / arms; // how many ships out in line from the arm
    const auto inLine = static_cast<float>(place);
    const StationPart hull = HullOf(_ship.kind);
    const float line = inLine * SHIP_LINE_PITCH_METERS;
    const float half = 0.5f * HullSizeOf(hull).lengthMeters;
    const std::array<float, 3>& at = g.berth;
    const std::array<float, 3>& nose = g.berthNose;
    // The first arm is the topmost, and the arms stand to one side and the other in turn, as StationInstances has them.
    const float x = at[0] + nose[0] * line + nose[0] * half;
    const auto below = static_cast<float>(arms - 1 - arm); // how many hubs stand under the arm's
    const float height =
      dock->footMeters + g.dockHubTop.heightMeters * below + g.dockArm.heightMeters + at[1] + nose[1] * line + nose[1] * half;
    const float z = at[2] + nose[2] * line + nose[2] * half;
    // The arm's own turn on its hub, and its hub's from the hubs under it, then to one side and the other in turn.
    const double socketTurn = g.dockHubTop.turnDegrees * static_cast<double>(below) + g.dockArm.turnDegrees;
    const double turn = socketTurn * PI / 180.0 + PI * static_cast<double>(arm % 2);
    ShipBerth berth{_ship.ship, _ship.kind, _ship.slot, hull};
    // Its nose from -Z to the berth's, out along the arm, then turned with its arm and raised to it.
    const double yaw = std::atan2(-static_cast<double>(nose[0]), -static_cast<double>(nose[2]));
    berth.world =
      NeuronClient::MeshThen(NeuronClient::MeshThen(NeuronClient::MeshTurned(MeshAxis::Y, yaw), NeuronClient::MeshMoved(x, height, z)),
                             NeuronClient::MeshTurned(MeshAxis::Y, turn));
    const double cosine = std::cos(turn);
    const double sine = std::sin(turn);
    berth.nose = {static_cast<float>(nose[0] * cosine + nose[2] * sine), 0.0f, static_cast<float>(-(nose[0] * sine - nose[2] * cosine))};
    berth.away = berth.nose;
    berths.push_back(berth);
  };
  // Command's berths, to either side of the seat's ship at the lock, a little further out each time they are full.
  const auto atCommand = [&](const StationShip& _ship, std::uint32_t _place)
  {
    const StationPart hull = HullOf(_ship.kind);
    const HullSize size = HullSizeOf(hull);
    const float side = _place % 2 == 0 ? 1.0f : -1.0f;
    const std::uint32_t pair = _place / 2; // which pair of places out from the lock's face
    const auto ring = static_cast<float>(pair);
    const HullSize seat = HullSizeOf(StationPart::SeatShip);
    const HullSize widest = HullSizeOf(StationPart::SurveyShip);
    // Along the lock's face, its tail beside the seat's ship and its nose out to its side; a further pair stands
    // further out from the face.
    const float x = side * (seat.halfWidthMeters + SHIP_SIDE_GAP_METERS + 0.5f * size.lengthMeters);
    const float y = command->footMeters + g.lock[1];
    const float z = g.lock[2] + 1.0f + size.halfWidthMeters + ring * (2.0f * widest.halfWidthMeters + SHIP_SIDE_GAP_METERS);
    ShipBerth berth{_ship.ship, _ship.kind, _ship.slot, hull};
    // Its nose from -Z to +X or to -X, roof up.
    berth.world = NeuronClient::MeshThen(NeuronClient::MeshTurned(MeshAxis::Y, -0.5 * side * PI), NeuronClient::MeshMoved(x, y, z));
    berth.nose = {side, 0.0f, 0.0f};
    berth.away = {0.0f, 0.0f, 1.0f};
    berths.push_back(berth);
  };

  // The arms first, then Command's two berths (D97), then in line beyond the arms.
  const auto armSlots = static_cast<std::uint32_t>(arms);
  const std::uint32_t commandSlots = command != nullptr ? COMMAND_PLACES : 0;
  for (const StationShip& ship : _ships)
  {
    if (arms == 0)
    {
      atCommand(ship, ship.slot);
    }
    else if (ship.slot < armSlots)
    {
      atArm(ship, ship.slot);
    }
    else if (ship.slot < armSlots + commandSlots)
    {
      atCommand(ship, ship.slot - armSlots);
    }
    else
    {
      atArm(ship, ship.slot - commandSlots);
    }
  }
  return berths;
}

std::uint32_t BerthSlotFor(const StationPlan& _plan, std::span<const StationShip> _waiting, CommonLogic::ShipKind _kind)
{
  std::uint32_t arms = 0;
  bool command = false;
  for (const StationSection& section : _plan.sections)
  {
    if (section.kind == StationSectionKind::Module && section.module == ModuleKind::Dock)
    {
      arms = static_cast<std::uint32_t>(std::max(section.level, 0));
    }
    if (section.kind == StationSectionKind::Module && section.module == ModuleKind::Command)
    {
      command = true;
    }
  }
  const auto taken = [&](std::uint32_t _slot) { return std::ranges::contains(_waiting, _slot, &StationShip::slot); };
  const std::uint32_t commandSlots = arms != 0 && command ? COMMAND_PLACES : 0;
  // A slot's place among the arms' lines, as PlaceShips counts it: nothing for one of Command's.
  const auto placeOf = [&](std::uint32_t _slot) -> std::optional<std::uint32_t>
  {
    if (_slot < arms)
    {
      return _slot;
    }
    return _slot < arms + commandSlots ? std::nullopt : std::optional{_slot - commandSlots};
  };
  // The arms stand to one side and the other in turn, so the places beside one are two arms up and two down, as far out
  // in line, two hubs away.
  const float apartMeters = 2.0f * _plan.geometry.dockHubTop.heightMeters;
  const float halfHeight = HullSizeOf(HullOf(_kind)).halfHeightMeters;
  const auto clear = [&](std::uint32_t _place)
  {
    return std::ranges::none_of(_waiting,
                                [&](const StationShip& _other)
                                {
                                  const std::optional<std::uint32_t> other = placeOf(_other.slot);
                                  if (!other.has_value() || *other / arms != _place / arms)
                                  {
                                    return false;
                                  }
                                  const std::uint32_t arm = _place % arms;
                                  const std::uint32_t otherArm = *other % arms;
                                  return (arm + 2 == otherArm || otherArm + 2 == arm) &&
                                         halfHeight + HullSizeOf(HullOf(_other.kind)).halfHeightMeters >= apartMeters;
                                });
  };
  const bool atArmsOnly = _kind == CommonLogic::ShipKind::Settler || _kind == CommonLogic::ShipKind::Trader;
  std::uint32_t slot = 0;
  for (;; ++slot)
  {
    if (taken(slot))
    {
      continue;
    }
    if (arms == 0)
    {
      break;
    }
    const std::optional<std::uint32_t> place = placeOf(slot);
    if (place.has_value() ? clear(*place) : !atArmsOnly)
    {
      break;
    }
  }
  return slot;
}

std::vector<ShipBerth> FramedBerths(const StationPlan& _plan, std::span<const ShipBerth> _ships)
{
  std::uint32_t fixed = 0;
  for (const StationSection& section : _plan.sections)
  {
    if (section.kind == StationSectionKind::Module && section.module == ModuleKind::Dock)
    {
      fixed += static_cast<std::uint32_t>(std::max(section.level, 0));
    }
    if (section.kind == StationSectionKind::Module && section.module == ModuleKind::Command)
    {
      fixed += COMMAND_PLACES;
    }
  }
  std::vector<StationShip> places;
  places.reserve(fixed);
  for (std::uint32_t slot = 0; slot < fixed; ++slot)
  {
    places.push_back({0, CommonLogic::ShipKind::Settler, slot});
  }
  std::vector<ShipBerth> framed = PlaceShips(_plan, places);
  for (const ShipBerth& ship : _ships)
  {
    if (ship.slot >= fixed)
    {
      framed.push_back(ship);
    }
  }
  return framed;
}

std::optional<MeshTransform> SeatShipAt(const StationPlan& _plan)
{
  for (const StationSection& section : _plan.sections)
  {
    if (section.kind == StationSectionKind::Module && section.module == ModuleKind::Command)
    {
      return NeuronClient::MeshThen(NeuronClient::MeshTurned(MeshAxis::X, 0.5 * PI),
                                    NeuronClient::MeshMoved(_plan.geometry.lock[0], section.footMeters + _plan.geometry.lock[1],
                                                            _plan.geometry.lock[2] + SEAT_SHIP_OUT_METERS));
    }
  }
  return std::nullopt;
}

MeshTransform LeavingBerth(const ShipBerth& _berth, double _seconds) noexcept
{
  // On the ship's own clock: the back-off at constant thrust, then the drive's on top of the way it carries.
  const double seconds = std::clamp(_seconds, 0.0, SHIP_LEAVE_SECONDS) * SHIP_LEAVE_TIME_SCALE;
  const double backOff = SHIP_BACK_OFF_MILLI_G / 1'000.0 * STANDARD_GRAVITY;
  const double backOffSeconds = SHIP_BACK_OFF_SECONDS * SHIP_LEAVE_TIME_SCALE;
  const double drifting = std::min(seconds, backOffSeconds);
  const double driving = std::max(0.0, seconds - backOffSeconds);
  const double drive = static_cast<double>(CommonLogic::ShipThrustMilliG(_berth.kind)) / 1'000.0 * STANDARD_GRAVITY;
  const double away = 0.5 * backOff * drifting * drifting + backOff * backOffSeconds * driving;
  const double along = 0.5 * drive * driving * driving;
  std::array<float, 3> moved = {};
  for (std::size_t axis = 0; axis < 3; ++axis)
  {
    moved[axis] = static_cast<float>(away * static_cast<double>(_berth.away[axis]) + along * static_cast<double>(_berth.nose[axis]));
  }
  return NeuronClient::MeshThen(_berth.world, NeuronClient::MeshMoved(moved[0], moved[1], moved[2]));
}

StationShot DockShot(const StationPlan& _plan, std::span<const ShipBerth> _berths, double _turnRadians)
{
  // The camera at the Dock's axes: across, and up its view, which looks down by the pitch and keeps its roll.
  const double orbit = DOCK_ORBIT_RADIANS;
  const double pitch = StationPitchRadians(_plan);
  const std::array<double, 3> level = {std::cos(orbit), 0.0, -std::sin(orbit)};
  const std::array<double, 3> upright = {-std::sin(pitch) * std::sin(orbit), std::cos(pitch), -std::sin(pitch) * std::cos(orbit)};
  const double roll = _plan.lean.has_value() ? _plan.lean->rollRadians : 0.0;
  const std::array<double, 3> across = Rolled(level, upright, -roll);
  const std::array<double, 3> up = Rolled(upright, level, roll);
  const MeshTransform turned = NeuronClient::MeshTurned(MeshAxis::Y, _turnRadians);
  std::vector<std::array<float, 3>> points;

  // The section the ships wait at: the Dock, or Command without one, or the whole station without either, as a drum of
  // its reach.
  float low = 0.0f;
  float high = _plan.heightMeters;
  float reach = 1.0f;
  for (const ModuleKind kind : {ModuleKind::Command, ModuleKind::Dock})
  {
    for (const StationSection& section : _plan.sections)
    {
      if (section.kind == StationSectionKind::Module && section.module == kind)
      {
        low = section.footMeters;
        high = section.footMeters + section.heightMeters;
        reach = section.reachMeters;
      }
    }
  }
  for (const float y : {low, high})
  {
    for (const std::array<float, 2> xz : {std::array<float, 2>{reach, 0.0f}, std::array<float, 2>{-reach, 0.0f},
                                          std::array<float, 2>{0.0f, reach}, std::array<float, 2>{0.0f, -reach}})
    {
      points.push_back({xz[0], y, xz[1]});
    }
  }
  // And each ship's box, turned with the station.
  for (const ShipBerth& berth : _berths)
  {
    const HullSize size = HullSizeOf(berth.hull);
    const MeshTransform world = NeuronClient::MeshThen(berth.world, turned);
    for (const float x : {-size.halfWidthMeters, size.halfWidthMeters})
    {
      for (const float y : {-size.halfHeightMeters, size.halfHeightMeters})
      {
        for (const float z : {-0.5f * size.lengthMeters, 0.5f * size.lengthMeters})
        {
          points.push_back(NeuronClient::MeshPointAt(world, {x, y, z}));
        }
      }
    }
  }
  // The middle of their height on the axis, and how far they reach from it across and up the view.
  float lowest = std::numeric_limits<float>::max();
  float highest = std::numeric_limits<float>::lowest();
  for (const std::array<float, 3>& point : points)
  {
    lowest = std::min(lowest, point[1]);
    highest = std::max(highest, point[1]);
  }
  const std::array<float, 3> target = {0.0f, 0.5f * (lowest + highest), 0.0f};
  double width = 1.0;
  double height = 1.0;
  for (const std::array<float, 3>& point : points)
  {
    const std::array<double, 3> from = {point[0], static_cast<double>(point[1] - target[1]), point[2]};
    width = std::max(width, std::abs(from[0] * across[0] + from[1] * across[1] + from[2] * across[2]));
    height = std::max(height, std::abs(from[0] * up[0] + from[1] * up[1] + from[2] * up[2]));
  }
  return {target, static_cast<float>(width), static_cast<float>(height)};
}

std::optional<StationReach> ShipsReach(std::span<const ShipBerth> _ships)
{
  std::optional<StationReach> reach;
  for (const ShipBerth& ship : _ships)
  {
    const HullSize size = HullSizeOf(ship.hull);
    for (const float x : {-size.halfWidthMeters, size.halfWidthMeters})
    {
      for (const float y : {-size.halfHeightMeters, size.halfHeightMeters})
      {
        for (const float z : {-0.5f * size.lengthMeters, 0.5f * size.lengthMeters})
        {
          const std::array<float, 3> at = NeuronClient::MeshPointAt(ship.world, {x, y, z});
          const float out = std::hypot(at[0], at[2]);
          reach = reach.has_value() ? StationReach{std::max(reach->reachMeters, out), std::min(reach->footMeters, at[1]),
                                                   std::max(reach->headMeters, at[1])}
                                    : StationReach{out, at[1], at[1]};
        }
      }
    }
  }
  return reach;
}

StationCamera::StationCamera(const StationPlan& _plan, const Rect& _box, const Rect& _frame, std::optional<StationReach> _ships) noexcept
{
  m_bodyRadius = _plan.bodyRadiusMeters;
  m_orbitHeight = _plan.orbitHeightMeters;
  const double pitchRadians = StationPitchRadians(_plan);
  m_pitch = pitchRadians;
  if (_plan.lean.has_value())
  {
    m_field = _plan.lean->fieldRadians;
  }
  const double boxWidth = std::max(1.0, static_cast<double>(_box.Width()));
  const double boxHeight = std::max(1.0, static_cast<double>(_box.Height()));
  const double aspect = boxWidth / boxHeight;
  // What is framed, whichever way it is turned: each section as a drum of its reach, and the ships waiting at it as the
  // drum they sweep round the axis.
  const auto drum = [&](std::size_t _index)
  {
    return _index < _plan.sections.size() ? StationReach{_plan.sections[_index].reachMeters, _plan.sections[_index].footMeters,
                                                         _plan.sections[_index].footMeters + _plan.sections[_index].heightMeters}
                                          : _ships.value_or(StationReach{});
  };
  const std::size_t drums = _plan.sections.size() + (_ships.has_value() ? 1 : 0);
  double reach = 1.0;
  for (std::size_t index = 0; index < drums; ++index)
  {
    reach = std::max(reach, static_cast<double>(drum(index).reachMeters));
  }
  const double height = std::max(1.0, static_cast<double>(_plan.heightMeters));

  // Stand back until the station would fill the box, more or less; the box's own scale below makes it exact.
  const double viewPerMeter = 2.0 * std::tan(m_field * 0.5);
  const double distance = std::max(height / viewPerMeter, 2.0 * reach / (aspect * viewPerMeter)) * 1.2;
  const std::array<double, 3> target = {0.0, height * 0.5, 0.0};
  const std::array<double, 3> eye = {0.0, target[1] + distance * std::sin(pitchRadians), distance * std::cos(pitchRadians)};
  m_eye = eye;
  m_distance = distance;
  m_aspect = aspect;
  // Near enough for the station and far enough for a siege's raiders standing off beyond it (C-17).
  const double around = std::hypot(height * 0.5, reach) * 1.5;
  m_around = around;
  m_view = NeuronClient::MeshLookAt(eye, target, {0.0, 1.0, 0.0}, m_field, aspect, std::max(1.0, distance - around),
                                    distance + std::max(around, RAIDER_STANDOFF_METERS * 1.25));
  m_toward = Unit({0.0f, static_cast<float>(std::sin(pitchRadians)), static_cast<float>(std::cos(pitchRadians))});
  m_up = Unit({0.0f, static_cast<float>(std::cos(pitchRadians)), -static_cast<float>(std::sin(pitchRadians))});
  if (_plan.lean.has_value())
  {
    const Vector right = Wide(m_right);
    const Vector up = Wide(m_up);
    m_right = Narrow(Rolled(right, up, -_plan.lean->rollRadians));
    m_up = Narrow(Rolled(up, right, _plan.lean->rollRadians));
    m_view = NeuronClient::MeshLookAt(eye, target, Wide(m_up), m_field, aspect, std::max(1.0, distance - around),
                                      distance + std::max(around, RAIDER_STANDOFF_METERS * 1.25));
  }

  // What the drums take in the camera's view, whichever way the station is turned.
  float lowX = std::numeric_limits<float>::max();
  float highX = std::numeric_limits<float>::lowest();
  float lowY = std::numeric_limits<float>::max();
  float highY = std::numeric_limits<float>::lowest();
  for (std::size_t index = 0; index < drums; ++index)
  {
    const StationReach sweep = drum(index);
    const float reachMeters = sweep.reachMeters;
    for (const float y : {sweep.footMeters, sweep.headMeters})
    {
      // A rolled camera sees a drum's rim farthest out between its axes, so four more points of it are framed.
      const float slant = _plan.lean.has_value() ? reachMeters * std::numbers::sqrt2_v<float> * 0.5f : 0.0f;
      const std::array<std::array<float, 3>, 8> rim = {{{reachMeters, y, 0.0f},
                                                        {-reachMeters, y, 0.0f},
                                                        {0.0f, y, reachMeters},
                                                        {0.0f, y, -reachMeters},
                                                        {slant, y, slant},
                                                        {-slant, y, slant},
                                                        {slant, y, -slant},
                                                        {-slant, y, -slant}}};
      for (const std::array<float, 3>& point : std::span(rim).first(_plan.lean.has_value() ? 8 : 4))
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
  if (_plan.lean.has_value())
  {
    // Leaning, the station's axis runs across the box, so its outline is what stands in the box's middle.
    const float across = std::max(1e-4f, highX - lowX);
    const float fit = std::min(static_cast<float>(boxWidth) / (across * halfWidth), static_cast<float>(boxHeight) / (spanY * halfHeight));
    m_scaleX = fit * halfWidth;
    m_scaleY = fit * halfHeight;
    const Point middle = _box.Center();
    m_centerX = middle.x - m_scaleX * (lowX + highX) * 0.5f;
    m_footY = middle.y + m_scaleY * spanY * 0.5f;
    m_bounds = {middle.x - m_scaleX * across * 0.5f, m_footY - m_scaleY * spanY, middle.x + m_scaleX * across * 0.5f, m_footY};
  }
  m_frameMiddle = _frame.Center();
  m_frame = _frame;
  FrameClip();
}

StationCamera::StationCamera(const StationPlan& _plan, const Rect& _box, const Rect& _frame, std::optional<StationReach> _ships,
                             const StationGlide& _glide) noexcept
  : StationCamera(_plan, _box, _frame, _ships)
{
  const double share = std::clamp(static_cast<double>(_glide.share), 0.0, 1.0);
  if (share <= 0.0)
  {
    return;
  }
  // How far from the shot it fills its room, at this focal length: the shot's middle is drawn where the station's middle
  // was, so its room is the glide's to either side of that.
  const Point middle = {m_centerX, m_footY + m_scaleY * m_footNdc};
  const Rect& room = _glide.room.Width() > 0.0f ? _glide.room : _box;
  const double roomX = std::max(1.0f, std::min(middle.x - room.left, room.right - middle.x)) * DOCK_SHOT_FILL;
  const double roomY = std::max(1.0f, std::min(middle.y - room.top, room.bottom - middle.y)) * DOCK_SHOT_FILL;
  const double focal = FocalPixels();
  const double shotDistance = std::max(focal * static_cast<double>(_glide.shot.halfWidthMeters) / roomX,
                                       focal * static_cast<double>(_glide.shot.halfHeightMeters) / roomY);
  // In toward the shot, the distance closing by the same factor each moment, and round the spire.
  const std::array<double, 3> restTarget = {0.0, m_eye[1] - m_distance * std::sin(m_pitch), 0.0};
  const std::array<double, 3> target = {0.0, restTarget[1] + share * (static_cast<double>(_glide.shot.target[1]) - restTarget[1]), 0.0};
  const double distance = m_distance * std::pow(std::max(1.0, shotDistance) / m_distance, share);
  const double orbit = DOCK_ORBIT_RADIANS * share;
  const auto round = [&](const std::array<float, 3>& _axis)
  {
    const auto cosine = static_cast<float>(std::cos(orbit));
    const auto sine = static_cast<float>(std::sin(orbit));
    return std::array<float, 3>{cosine * _axis[0] + sine * _axis[2], _axis[1], cosine * _axis[2] - sine * _axis[0]};
  };
  m_right = round(m_right);
  m_up = round(m_up);
  m_toward = round(m_toward);
  for (std::size_t axis = 0; axis < 3; ++axis)
  {
    m_eye[axis] = target[axis] + distance * static_cast<double>(m_toward[axis]);
  }
  m_distance = distance;
  // Near enough for a ship whose nose points at the camera, which at the Dock may reach most of the way to it.
  m_view = NeuronClient::MeshLookAt(m_eye, target, _plan.lean.has_value() ? Wide(m_up) : Vector{0.0, 1.0, 0.0}, m_field, m_aspect,
                                    std::max(1.0, std::min(distance - m_around, distance * 0.1)),
                                    distance + std::max(m_around, RAIDER_STANDOFF_METERS * 1.25));
  FrameClip();
}

StationCamera::StationCamera(const StationPlan& _plan, const Rect& _box, const Rect& _frame, std::optional<StationReach> _ships,
                             const StationApproach& _approach) noexcept
  : StationCamera(_plan, _box, _frame, _ships)
{
  const double share = std::clamp(static_cast<double>(_approach.share), 0.0, 1.0);
  if (share >= 1.0)
  {
    return;
  }
  m_approaching = true;
  const double restFocal = FocalPixels();
  const Point restAxis = {m_centerX, m_footY + m_scaleY * m_footNdc};
  // Where the rest's axis meets the screen, less where the limb crosses the view beside it: what the limb is held to.
  const double restLimb = static_cast<double>(restAxis.y) + restFocal * LimbTangent();

  // Where the map's camera would stand to see the body as its disc: on the ray through the disc's middle, as far from the
  // body's centre as makes the sphere's edge the disc's radius from it.
  const double mapFocal = std::max(1.0f, _approach.focalPixels);
  const Vector mapRight = Wide(_approach.right);
  const Vector mapUp = Wide(_approach.up);
  const Vector mapToward = Wide(_approach.toward);
  const double across = static_cast<double>(_approach.body.x - _approach.axis.x) / mapFocal;
  const double down = static_cast<double>(_approach.body.y - _approach.axis.y) / mapFocal;
  Vector ray = {};
  for (std::size_t axis = 0; axis < 3; ++axis)
  {
    ray[axis] = across * mapRight[axis] - down * mapUp[axis] - mapToward[axis];
  }
  ray = UnitOf(ray);
  const double seen = std::atan(std::max(0.5f, _approach.bodyRadiusPixels) / mapFocal);
  const double away = m_bodyRadius / std::sin(seen);
  const Vector center = BodyCenter();
  Vector mapEye = {};
  for (std::size_t axis = 0; axis < 3; ++axis)
  {
    mapEye[axis] = center[axis] - away * ray[axis];
  }

  // The eye comes in toward the station's middle by its log-distance from it, fast while far and slowing as it comes
  // near (ApproachLogLeft). Its bearing from the middle bends from the map camera's to the rest camera's line of sight
  // over the first part, so that it comes in down the line the rest camera looks along: the station stays before it, and
  // the horizon stands below it as it does at rest.
  const Vector middle = {0.0, static_cast<double>(_plan.heightMeters) * 0.5, 0.0};
  const Vector out = {mapEye[0] - middle[0], mapEye[1] - middle[1], mapEye[2] - middle[2]};
  const double span = std::max(std::sqrt(Dot(out, out)), m_distance);
  const double logSpan = std::log(span / m_distance);
  const double logLeft = ApproachLogLeft(share, logSpan);
  const double come = logSpan > 0.0 ? 1.0 - logLeft / logSpan : 1.0;
  const Vector restToward = Wide(m_toward);
  const double bend = std::clamp(come / APPROACH_BEND_SHARE, 0.0, 1.0);
  const Vector bearing = Between(UnitOf(out), restToward, bend * bend * (3.0 - 2.0 * bend));
  const double distance = m_distance * std::exp(logLeft);
  for (std::size_t axis = 0; axis < 3; ++axis)
  {
    m_eye[axis] = middle[axis] + distance * bearing[axis];
  }
  // The camera rolls from the map's axes to the rest's as the eye comes in, and looks from the map's axis to the
  // station's middle over the start of the way: at both ends it is exactly the map's and the rest's.
  const Turn turn = TurnBetween(TurnOf(mapRight, mapUp, mapToward), TurnOf(Wide(m_right), Wide(m_up), restToward), come);
  const double aim = std::clamp(come / APPROACH_AIM_SHARE, 0.0, 1.0);
  const Vector toward = Between(mapToward, bearing, aim * aim * (3.0 - 2.0 * aim));
  const Vector right = UnitOf(Cross(TurnedAxis(turn, 1), toward));
  m_toward = Narrow(toward);
  m_right = Narrow(right);
  m_up = Narrow(Cross(toward, right));
  const double focal = mapFocal * std::pow(restFocal / mapFocal, come);
  Point axisPixel = {_approach.axis.x + (restAxis.x - _approach.axis.x) * static_cast<float>(come),
                     _approach.axis.y + (restAxis.y - _approach.axis.y) * static_cast<float>(come)};
  // As it comes, the axis is raised or lowered on the screen so that the top of the body's limb above its column stands
  // where the horizon does at rest: the camera looks down by less than at rest on its way, and the limb would fall out
  // of the view's foot. A move of the axis on the screen turns no direction, so the sky, the light and the body's lit
  // side are as they were. At rest it is the rest's axis.
  {
    const double held = restLimb - focal * LimbTangent();
    const double hold = std::clamp(come / APPROACH_HORIZON_HELD_SHARE, 0.0, 1.0);
    const double weight = hold * hold * (3.0 - 2.0 * hold);
    axisPixel.y += static_cast<float>(weight * (held - static_cast<double>(axisPixel.y)));
  }
  m_scaleY = static_cast<float>(focal * std::tan(m_field * 0.5));
  m_scaleX = m_scaleY * static_cast<float>(m_aspect);
  m_centerX = axisPixel.x;
  m_footY = axisPixel.y - m_scaleY * m_footNdc;

  // Looking along the view, through the station's middle's distance.
  m_distance = std::max(1.0, distance);
  const std::array<double, 3> target = {m_eye[0] - distance * static_cast<double>(m_toward[0]),
                                        m_eye[1] - distance * static_cast<double>(m_toward[1]),
                                        m_eye[2] - distance * static_cast<double>(m_toward[2])};
  m_view =
    NeuronClient::MeshLookAt(m_eye, target, Wide(m_up), m_field, m_aspect, std::max(1.0, std::min(distance - m_around, distance * 0.1)),
                             distance + std::max(m_around, RAIDER_STANDOFF_METERS * 1.25));
  FrameClip();
}

double StationCamera::LimbTangent() const noexcept
{
  const Vector center = BodyCenter();
  const Vector centerward = {center[0] - m_eye[0], center[1] - m_eye[1], center[2] - m_eye[2]};
  const double reach = std::sqrt(Dot(centerward, centerward));
  const double below = std::atan2(-Dot(centerward, Wide(m_up)), -Dot(centerward, Wide(m_toward)));
  return std::tan(std::clamp(below - std::asin(std::min(1.0, m_bodyRadius / std::max(reach, m_bodyRadius))), -1.4, 1.4));
}

void StationCamera::FrameClip() noexcept
{
  // The frame's clip: the box's pixels as the whole frame's -1 to 1, on the camera's rows. A move and a scale of x and y
  // after the divide are rows of the clip transform mixed with its w row, so the depth and the faces' winding stay.
  const float frameWidth = std::max(1.0f, m_frame.Width());
  const float frameHeight = std::max(1.0f, m_frame.Height());
  const float ax = 2.0f * m_scaleX / frameWidth;
  const float bx = 2.0f * (m_centerX - m_frame.left) / frameWidth - 1.0f;
  const float ay = 2.0f * m_scaleY / frameHeight;
  const float by = 1.0f - 2.0f * (m_footY - m_frame.top + m_scaleY * m_footNdc) / frameHeight;
  m_clip = m_view;
  for (std::size_t column = 0; column < 4; ++column)
  {
    m_clip[column] = ax * m_view[column] + bx * m_view[12 + column];
    m_clip[4 + column] = ay * m_view[4 + column] + by * m_view[12 + column];
  }
}

float StationCamera::FocalPixels() const noexcept
{
  return m_scaleY / static_cast<float>(std::tan(m_field * 0.5));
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
  view.distanceRadii = static_cast<float>((m_bodyRadius + m_orbitHeight + m_eye[1]) / m_bodyRadius);
  if (!m_approaching)
  {
    return view;
  }
  // On the approach the eye is anywhere round the body: the near view's frame has its y up from the body's centre
  // through the eye, and its z as near the station's own as that leaves.
  const Vector center = BodyCenter();
  const Vector out = {m_eye[0] - center[0], m_eye[1] - center[1], m_eye[2] - center[2]};
  const Vector y = UnitOf(out);
  Vector z = {-y[2] * y[0], -y[2] * y[1], 1.0 - y[2] * y[2]};
  z = Dot(z, z) > 1e-12 ? UnitOf(z) : Vector{1.0, 0.0, 0.0};
  const Vector x = Cross(y, z);
  const auto into = [&](const std::array<float, 3>& _axis)
  {
    const Vector axis = Wide(_axis);
    return Narrow({Dot(axis, x), Dot(axis, y), Dot(axis, z)});
  };
  view.right = into(m_right);
  view.up = into(m_up);
  view.toward = into(m_toward);
  view.distanceRadii = static_cast<float>(std::sqrt(Dot(out, out)) / m_bodyRadius);
  return view;
}

std::array<double, 3> StationCamera::BodyCenter() const noexcept
{
  return {0.0, -(m_bodyRadius + m_orbitHeight), 0.0};
}

double StationPitchOnLine(const StationPlan& _plan, const Rect& _box, const Rect& _frame, std::optional<StationReach> _ships, float _lowest)
{
  // Cradle's station at the start, framed in the same box: where it puts the horizon is the line.
  StationPlan start;
  float foot = 0.0f;
  const auto add = [&](StationSectionKind _kind, std::optional<std::uint32_t> _site, std::int32_t _level, float _height, Girth _girth)
  {
    start.sections.push_back(
      {_kind, StationState::Standing, ModuleKind::Command, _level, _site, foot, _height, _girth.coreMeters, _girth.reachMeters});
    foot += _height;
  };
  add(StationSectionKind::Keel, std::nullopt, 0, _plan.geometry.keelTop.heightMeters, KEEL_GIRTH);
  for (std::uint32_t site = 1; site <= 3; ++site)
  {
    add(StationSectionKind::Collar, site, 0, _plan.geometry.collarTop.heightMeters, COLLAR_GIRTH);
  }
  add(StationSectionKind::Module, 0, 1, ModuleHeightMeters(ModuleKind::Command, 1, _plan.geometry), GirthOf(ModuleKind::Command));
  start.geometry = _plan.geometry;
  start.heightMeters = foot;
  const float axis = (_box.left + _box.right) * 0.5f;
  const float line = std::min(StationCamera(start, _box, _frame).HorizonAt(axis), _lowest);

  // Where _plan's horizon falls at a pitch; it climbs the screen as the camera looks further down.
  StationPlan plan = _plan;
  const auto horizon = [&](double _pitch)
  {
    plan.pitchRadians = _pitch;
    return static_cast<double>(StationCamera(plan, _box, _frame, _ships).HorizonAt(axis));
  };
  const double natural = HorizonDepressionRadians(_plan) - FIELD_OF_VIEW_RADIANS * 0.5;
  if (std::abs(horizon(natural) - static_cast<double>(line)) < 1e-3)
  {
    return natural;
  }
  // From level to the horizon at the top of the camera's own view.
  double low = 0.0;
  double high = HorizonDepressionRadians(_plan) + FIELD_OF_VIEW_RADIANS * 0.45;
  if (horizon(low) <= line)
  {
    return low;
  }
  if (horizon(high) >= line)
  {
    return high;
  }
  for (int step = 0; step < 48; ++step)
  {
    const double middle = 0.5 * (low + high);
    (horizon(middle) > line ? low : high) = middle;
  }
  return 0.5 * (low + high);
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
  // A pixel's ray is forward + a right + b up, a and b in the image plane at unit distance. The rays that touch the body
  // make the angle of the horizon's depression below the level, so a ray's height in the world over its length is
  // -sin(depression): a quadratic in b for each a, whichever way the camera is pitched and rolled.
  const double tangent = std::tan(m_field * 0.5);
  const double perPixel = tangent / static_cast<double>(m_scaleY);
  const double a = static_cast<double>(_x - m_centerX) * perPixel;
  const double sine = std::sin(std::acos(m_bodyRadius / (m_bodyRadius + m_orbitHeight)));
  const double up = m_up[1];
  const double level = a * static_cast<double>(m_right[1]) - static_cast<double>(m_toward[1]); // the ray's height where b is 0
  // (level + b up)^2 = sine^2 (1 + a^2 + b^2), on the side where the ray goes down.
  const double qa = up * up - sine * sine;
  const double qb = 2.0 * level * up;
  const double qc = level * level - sine * sine * (1.0 + a * a);
  const double root = std::sqrt(std::max(0.0, qb * qb - 4.0 * qa * qc));
  const double b = (-qb - root) / (2.0 * qa); // the lower root: the ray going down
  const double ndc = b / tangent;
  return m_footY - m_scaleY * static_cast<float>(ndc - static_cast<double>(m_footNdc));
}

std::array<float, 3> StationCamera::WorldAt(Point _screen, double _beyondMeters) const noexcept
{
  // The pixel's ray in the camera's frame, as HorizonAt has it, then carried out along the view to the distance.
  const double tangent = std::tan(m_field * 0.5);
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

std::array<float, 3> StationCamera::SeenToward(const std::array<float, 4>& _world) const noexcept
{
  const auto dot = [&](const std::array<float, 3>& _axis) { return _axis[0] * _world[0] + _axis[1] * _world[1] + _axis[2] * _world[2]; };
  return {dot(m_right), dot(m_up), dot(m_toward)};
}

std::array<float, 3> StationCamera::RayAt(Point _screen) const noexcept
{
  const std::array<float, 3> out = WorldAt(_screen, 0.0);
  return Unit({out[0] - static_cast<float>(m_eye[0]), out[1] - static_cast<float>(m_eye[1]), out[2] - static_cast<float>(m_eye[2])});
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
