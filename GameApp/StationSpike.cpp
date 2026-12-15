#include "pch.h"

#include "StationSpike.h"

#include "BaseArt.h"
#include "DesignTokens.h"
#include "MeshView.h"
#include "StationParts.h"

#include <algorithm>
#include <array>
#include <cmath>
#include <cstddef>
#include <cstdint>
#include <format>
#include <numbers>
#include <optional>
#include <string>
#include <string_view>
#include <utility>
#include <vector>

namespace GameApp
{

namespace
{

using NeuronClient::Color;
using NeuronClient::MeshAxis;
using NeuronClient::MeshInstance;
using NeuronClient::MeshTransform;
using NeuronClient::ModelPart;
using NeuronClient::ModelTable;
using NeuronClient::Rect;
using NeuronClient::StationPart;

constexpr double PI = std::numbers::pi;
constexpr double HALF_PI = PI / 2.0;

// The station is the README's full one (Tools/StationModels/README.md, section 4): each module at its highest
// level, its foot at the sum of the heights under it. Heights are in metres.
constexpr float KEEL_METERS = 44.0f;
constexpr std::size_t DEPOT_TANKS = 6;
constexpr float DEPOT_TIER_METERS = 20.0f;
constexpr float DEPOT_METERS = 60.0f;
constexpr std::size_t SHIPYARD_BAYS = 3;
constexpr float SHIPYARD_END_METERS = 3.0f;
constexpr float SHIPYARD_BAY_METERS = 42.0f;
constexpr float SHIPYARD_METERS = 132.0f;
constexpr std::size_t HABITAT_RINGS = 6;
constexpr float HABITAT_RING_METERS = 13.0f;
constexpr float HABITAT_METERS = 78.0f;
constexpr std::size_t DOCK_ARMS = 5;
constexpr float DOCK_HUB_METERS = 12.0f;
constexpr float DOCK_METERS = 60.0f;
constexpr std::size_t COMMAND_DECKS = 4;
constexpr float COMMAND_CORE_METERS = 36.0f;
constexpr float COMMAND_DECK_METERS = 12.0f;
constexpr float COMMAND_METERS = 92.0f;
constexpr std::array<float, 3> LAB_BOOM_METERS = {6.5f, 12.0f, 17.5f};
constexpr float LAB_METERS = 24.0f;
constexpr std::size_t ARRAY_MASTS = 4;
constexpr float ARRAY_MAST_METERS = 24.0f;
constexpr float SHIELD_MADE_FOR_METERS = 600.0f;
// The glow's capsule is 280 m across (Tools/StationModels/Shield.py). The bench strikes it on the side toward the
// camera, in turn at each of these places: round the axis from +X toward +Z, and up the station's height.
constexpr float SHIELD_FIELD_RADIUS_METERS = 140.0f;
constexpr std::array<double, 3> STRIKE_AROUND_DEGREES = {55.0, 100.0, 130.0};
constexpr std::array<float, 3> STRIKE_HEIGHT_SHARES = {0.55f, 0.30f, 0.75f};
// A Dock arm's berth, in the arm's own space, and Command's lock, in the core's.
constexpr std::array<float, 3> BERTH = {55.0f, 6.0f, 0.0f};
constexpr std::array<float, 3> LOCK = {0.0f, 15.0f, 36.0f};
constexpr float LOCK_GAP_METERS = 1.0f;
// The ship that waits at each arm, the topmost arm first.
constexpr std::array<StationPart, DOCK_ARMS> DOCKED = {StationPart::SurveyShip, StationPart::GuardShip, StationPart::Freighter,
                                                       StationPart::Trader, StationPart::Settler};

// The view: a camera a little above the spire's middle, 30 degrees from top to bottom as the map's is (ADR-045).
constexpr double FIELD_OF_VIEW_RADIANS = 30.0 * PI / 180.0;
constexpr double ELEVATION_RADIANS = 6.0 * PI / 180.0;
constexpr double SPIRE_HEIGHT_SHARE = 0.66; // of the view's height: the body's limb has the rest
constexpr double SPIRE_WIDTH_SHARE = 0.90;
constexpr double SPIRE_RAISED_SHARE = 0.10; // the spire's middle stands this far above the view's
constexpr float BODY_RADIUS_SHARE = 1.25f;  // of the view's height
constexpr float BODY_LIMB_SHARE = 0.22f;    // how far up the view the body's limb reaches

// The light, as the viewer sees it: right, up and toward the viewer. The star stands high on the left, and the
// body below gives back a little of it.
constexpr std::array<float, 3> STAR_TOWARD = {-0.62f, 0.31f, 0.72f};
constexpr std::array<float, 3> FILL_TOWARD = {0.0f, -0.98f, 0.20f};
constexpr std::array<float, 4> STAR_COLOR = {1.00f, 0.96f, 0.90f, 0.0f};
constexpr std::array<float, 4> FILL_COLOR = {0.14f, 0.18f, 0.24f, 0.0f};
constexpr std::array<float, 4> AMBIENT = {0.035f, 0.035f, 0.04f, 0.0f}; // the planets' night side keeps as much (ADR-041)

constexpr double TURN_RADIANS_PER_SECOND = 20.0 * PI / 180.0;
constexpr double TURN_STEP_RADIANS = 15.0 * PI / 180.0;
constexpr double LONGEST_STEP_SECONDS = 0.1; // a frame that came late does not jump the turn
constexpr float LAMP_CLIMB_SPAN = 2.0f;      // how much of the bringing-up the climb from Command to the ends takes

constexpr std::uint8_t LIT_DIGIT = 1;
constexpr std::uint8_t TURN_DIGIT = 2;
constexpr std::uint8_t STATION_DIGIT = 3;
constexpr std::uint8_t MEASURE_DIGIT = 4;
constexpr std::uint8_t SHIELD_DIGIT = 5;
constexpr std::uint8_t STRIKE_DIGIT = 6;
constexpr std::int64_t RATE_WINDOW_MILLISECONDS = 1'000;
constexpr std::size_t MEASURES_SHOWN = 6;
constexpr double READOUT_WIDTH_MILLIMETERS = 110.0;

[[nodiscard]] std::array<float, 4> Shade(const Color& _color, float _share) noexcept
{
  return {_color.red * _share, _color.green * _share, _color.blue * _share, 1.0f};
}

[[nodiscard]] std::array<float, 4> UnitOf(const std::array<float, 3>& _vector) noexcept
{
  const float length = std::sqrt(_vector[0] * _vector[0] + _vector[1] * _vector[1] + _vector[2] * _vector[2]);
  return {_vector[0] / length, _vector[1] / length, _vector[2] / length, 0.0f};
}

[[nodiscard]] std::wstring Milliseconds(const std::optional<double>& _milliseconds)
{
  return _milliseconds.has_value() ? std::format(L"{:.3f}", *_milliseconds) : std::wstring(L"-");
}

[[nodiscard]] std::wstring PaceText(StationPace _pace)
{
  switch (_pace)
  {
  case StationPace::Display:
    return L"every frame";
  case StationPace::ShieldDrift:
    return std::format(L"{:.0f} frames a second, the Shield's drift", SHIELD_DRIFT_FRAMES_PER_SECOND);
  case StationPace::Rest:
    break;
  }
  return L"at rest, no frames";
}

[[nodiscard]] std::wstring StateText(bool _lit, bool _turning, bool _stationShown, bool _shieldShown, bool _multisampled)
{
  return std::format(L"{}, {}, {}, MSAA {}", _turning ? L"turning" : L"at rest", _lit ? L"lit" : L"dark",
                     !_stationShown ? L"station hidden"
                     : _shieldShown ? L"station and Shield drawn"
                                    : L"station drawn",
                     _multisampled ? L"4x" : L"off");
}

/// How far the lamps of a part _awayMeters along the spire from Command's foot are lit when the station is
/// _lampShare brought up: the light reaches the farthest part last, and every lamp is full at 1.
[[nodiscard]] float LampAt(float _lampShare, float _awayMeters) noexcept
{
  const float late = std::abs(_awayMeters) / StationSpike::STATION_METERS * LAMP_CLIMB_SPAN;
  return std::clamp(_lampShare * (1.0f + LAMP_CLIMB_SPAN) - late, 0.0f, 1.0f);
}

} // namespace

std::vector<MeshInstance> BuildStation(const ModelTable& _table, double _turnRadians, float _lampShare, bool _shield)
{
  std::vector<MeshInstance> station;
  const MeshTransform turned = NeuronClient::MeshTurned(MeshAxis::Y, _turnRadians);
  const float depotFoot = KEEL_METERS;
  const float shipyardFoot = depotFoot + DEPOT_METERS;
  const float habitatFoot = shipyardFoot + SHIPYARD_METERS;
  const float dockFoot = habitatFoot + HABITAT_METERS;
  const float commandFoot = dockFoot + DOCK_METERS;
  const float labFoot = commandFoot + COMMAND_METERS;
  const float arrayFoot = labFoot + LAB_METERS;

  const auto find = [&](StationPart _part) { return _table.Find(static_cast<std::uint32_t>(_part)); };
  // A part in its place: _place is where it stands before the whole station is turned, and _heightMeters where
  // along the spire its lamps count from.
  const auto add = [&](StationPart _part, const MeshTransform& _place, float _heightMeters, bool _lamps = true)
  {
    const std::optional<std::size_t> found = find(_part);
    if (!found.has_value())
    {
      return;
    }
    MeshInstance instance;
    instance.part = static_cast<std::uint32_t>(*found);
    instance.world = NeuronClient::MeshThen(_place, turned);
    instance.lamp = _lamps ? LampAt(_lampShare, _heightMeters - commandFoot) : 0.0f;
    station.push_back(instance);
  };
  // The README's placement: turned about the spire, counter-clockwise from above, and then raised.
  const auto at = [](float _heightMeters, double _turnDegrees = 0.0)
  {
    return NeuronClient::MeshThen(NeuronClient::MeshTurned(MeshAxis::Y, _turnDegrees * PI / 180.0),
                                  NeuronClient::MeshMoved(0.0f, _heightMeters, 0.0f));
  };
  const auto place = [&](StationPart _part, float _heightMeters, double _turnDegrees = 0.0)
  { add(_part, at(_heightMeters, _turnDegrees), _heightMeters); };

  place(StationPart::Keel, 0.0f);

  // Depot 6: three tiers, each turned 60 degrees on from the one below, and two tanks a tier, one to either side.
  for (std::size_t tank = 0; tank < DEPOT_TANKS; ++tank)
  {
    const std::size_t tier = tank / 2;
    const float height = depotFoot + DEPOT_TIER_METERS * static_cast<float>(tier);
    const double turn = 60.0 * static_cast<double>(tier);
    if (tank % 2 == 0)
    {
      place(StationPart::DepotTier, height, turn);
    }
    place(StationPart::DepotTank, height, turn + (tank % 2 == 0 ? 0.0 : 180.0));
  }

  // Shipyard 3: a spider at each end of three bays.
  place(StationPart::ShipyardEnd, shipyardFoot);
  for (std::size_t bay = 0; bay < SHIPYARD_BAYS; ++bay)
  {
    place(StationPart::ShipyardBay, shipyardFoot + SHIPYARD_END_METERS + SHIPYARD_BAY_METERS * static_cast<float>(bay));
  }
  place(StationPart::ShipyardEnd, shipyardFoot + SHIPYARD_END_METERS + SHIPYARD_BAY_METERS * static_cast<float>(SHIPYARD_BAYS));

  for (std::size_t ring = 0; ring < HABITAT_RINGS; ++ring)
  {
    place(StationPart::HabitatRing, habitatFoot + HABITAT_RING_METERS * static_cast<float>(ring));
  }

  // Dock 5: the first arm is the topmost, and the arms stand to one side and the other in turn. A ship waits at
  // each, its tail at the berth and its nose out along the arm: a hull's nose is its own -Z.
  for (std::size_t arm = 0; arm < DOCK_ARMS; ++arm)
  {
    const float height = dockFoot + DOCK_HUB_METERS * static_cast<float>(DOCK_ARMS - 1 - arm);
    const double turn = 180.0 * static_cast<double>(arm);
    place(StationPart::DockHub, height);
    place(StationPart::DockArm, height, turn);
    if (const std::optional<std::size_t> hull = find(DOCKED[arm]); hull.has_value())
    {
      const float tail = _table.parts[*hull].boundsMax[2];
      const MeshTransform berthed = NeuronClient::MeshThen(NeuronClient::MeshTurned(MeshAxis::Y, -HALF_PI),
                                                           NeuronClient::MeshMoved(BERTH[0] + tail, BERTH[1], BERTH[2]));
      add(DOCKED[arm], NeuronClient::MeshThen(berthed, at(height, turn)), height);
    }
  }

  // Command 5: the core, four decks and the roof, and the seat's ship at the lock, nose up the spire and belly to it.
  place(StationPart::CommandCore, commandFoot);
  for (std::size_t deck = 0; deck < COMMAND_DECKS; ++deck)
  {
    place(StationPart::CommandDeck, commandFoot + COMMAND_CORE_METERS + COMMAND_DECK_METERS * static_cast<float>(deck));
  }
  place(StationPart::CommandCap, commandFoot + COMMAND_CORE_METERS + COMMAND_DECK_METERS * static_cast<float>(COMMAND_DECKS));
  if (const std::optional<std::size_t> seat = find(StationPart::SeatShip); seat.has_value())
  {
    const float belly = -_table.parts[*seat].boundsMin[1];
    const MeshTransform docked = NeuronClient::MeshThen(NeuronClient::MeshTurned(MeshAxis::X, HALF_PI),
                                                        NeuronClient::MeshMoved(LOCK[0], LOCK[1], LOCK[2] + belly + LOCK_GAP_METERS));
    add(StationPart::SeatShip, NeuronClient::MeshThen(docked, at(commandFoot)), commandFoot);
  }

  // Lab 3: the drum, and three booms in one plane, the long end to one side and the other in turn.
  place(StationPart::LabCore, labFoot);
  for (std::size_t boom = 0; boom < LAB_BOOM_METERS.size(); ++boom)
  {
    place(StationPart::LabBoom, labFoot + LAB_BOOM_METERS[boom], boom % 2 == 0 ? 0.0 : 180.0);
  }

  // Array 4: four lengths of mast, each a quarter turn on, and the mast's head.
  for (std::size_t mast = 0; mast < ARRAY_MASTS; ++mast)
  {
    place(StationPart::ArrayMast, arrayFoot + ARRAY_MAST_METERS * static_cast<float>(mast), 90.0 * static_cast<double>(mast));
  }
  place(StationPart::ArrayTip, arrayFoot + ARRAY_MAST_METERS * static_cast<float>(ARRAY_MASTS));

  if (_shield)
  {
    // The Shield's glow (C-21): its capsule, made for 600 m and stretched along the spire to this station. It has
    // no lamp; the pipeline draws it as light added, after the solids.
    const float stretch = StationSpike::STATION_METERS / SHIELD_MADE_FOR_METERS;
    add(StationPart::ShieldField, NeuronClient::MeshStretched(1.0f, stretch, 1.0f), 0.0f, false);
  }
  return station;
}

StationPace StationSpike::Show(NeuronClient::Ui& _ui, const Rect& _area, const ModelTable& _table, const FrameStats& _last,
                               bool _multisampled, std::int64_t _monotonicMilliseconds)
{
  m_nowMilliseconds = _monotonicMilliseconds;
  if (!m_firstMilliseconds.has_value())
  {
    m_firstMilliseconds = _monotonicMilliseconds;
  }
  const std::size_t framesInASecond = CountFrame(_monotonicMilliseconds);
  // The time since the frame before counts only when that frame moved: a view that rested does not jump ahead.
  double seconds = 0.0;
  if (m_moving && m_lastMilliseconds.has_value())
  {
    seconds = std::clamp(static_cast<double>(_monotonicMilliseconds - *m_lastMilliseconds) / 1000.0, 0.0, LONGEST_STEP_SECONDS);
  }
  m_lastMilliseconds = _monotonicMilliseconds;

  Count(_last, _multisampled);
  ReadInput(_ui, _area);
  Advance(seconds);

  DrawBody(_ui, _area);
  m_shieldOnScreen = false;
  if (m_stationShown)
  {
    DrawStation(_ui, _area, _table);
  }
  else
  {
    m_instances.clear();
    m_triangles = 0;
  }
  DrawReadout(_ui, _area, _last, _multisampled, framesInASecond);
  DrawButtons(_ui, _area);

  // What moves asks for every frame. What has stopped is drawn a few frames more, until the figures on screen are
  // this picture's own. Then, while the Shield's glow is seen, its drift asks for fifteen frames a second (D306), and
  // otherwise nothing is drawn until something changes.
  const float lampTarget = m_lit ? 1.0f : 0.0f;
  m_moving = m_turning || m_lampShare != lampTarget || Measuring() || Struck();
  if (m_moving || m_changed)
  {
    m_settleLeft = SETTLE_FRAMES;
  }
  else if (m_settleLeft > 0)
  {
    --m_settleLeft;
  }
  m_changed = false;
  m_pace = PaceOf(m_moving || m_settleLeft > 0, m_stationShown && m_shieldShown, m_shieldOnScreen);
  return m_pace;
}

std::size_t StationSpike::CountFrame(std::int64_t _monotonicMilliseconds)
{
  std::erase_if(m_frameMilliseconds, [&](std::int64_t _shown) { return _shown <= _monotonicMilliseconds - RATE_WINDOW_MILLISECONDS; });
  m_frameMilliseconds.push_back(_monotonicMilliseconds);
  return m_frameMilliseconds.size();
}

void StationSpike::ReadInput(NeuronClient::Ui& _ui, const Rect& _area)
{
  if (const std::optional<std::uint8_t> digit = _ui.NumberPressed(); digit.has_value())
  {
    Act(*digit == LIT_DIGIT, *digit == TURN_DIGIT, *digit == STATION_DIGIT, *digit == MEASURE_DIGIT, *digit == SHIELD_DIGIT,
        *digit == STRIKE_DIGIT);
  }
  for (const NeuronClient::InputEvent& event : _ui.Input())
  {
    m_changed = true;
    if (event.kind == NeuronClient::InputKind::Pan && _area.Width() > 0.0f)
    {
      // A drag across the whole view is half a turn, and the near side goes with the finger.
      m_turnRadians += static_cast<double>(event.delta.x) / static_cast<double>(_area.Width()) * PI;
    }
    else if (event.kind == NeuronClient::InputKind::KeyDown && event.key == NeuronClient::Key::Q)
    {
      m_turnRadians -= TURN_STEP_RADIANS;
    }
    else if (event.kind == NeuronClient::InputKind::KeyDown && event.key == NeuronClient::Key::E)
    {
      m_turnRadians += TURN_STEP_RADIANS;
    }
  }
}

void StationSpike::DrawButtons(NeuronClient::Ui& _ui, const Rect& _area)
{
  // The six keys again as buttons along the foot of the view, for a device with no keys. They are drawn last, over
  // the body and the station; what one changes is seen in the next frame.
  const float spacing = _ui.SpacingPixels();
  const float target = _ui.TargetPixels();
  const std::array<std::wstring_view, 6> labels = {m_lit ? L"1 Dark" : L"1 Lit",
                                                   m_turning ? L"2 Stop" : L"2 Turn",
                                                   m_stationShown ? L"3 Hide" : L"3 Show",
                                                   L"4 Measure",
                                                   m_shieldShown ? L"5 No Shield" : L"5 Shield",
                                                   L"6 Strike"};
  const std::array<NeuronClient::WidgetId, 6> ids = {NeuronClient::MakeId("spike-lit"),     NeuronClient::MakeId("spike-turn"),
                                                     NeuronClient::MakeId("spike-station"), NeuronClient::MakeId("spike-measure"),
                                                     NeuronClient::MakeId("spike-shield"),  NeuronClient::MakeId("spike-strike")};
  const float width = (_area.Width() - spacing * static_cast<float>(labels.size() + 1)) / static_cast<float>(labels.size());
  std::array<bool, 6> pressed = {};
  for (std::size_t index = 0; index < labels.size(); ++index)
  {
    const float left = _area.left + spacing + static_cast<float>(index) * (width + spacing);
    const float top = _area.bottom - spacing - target;
    pressed[index] = _ui.Button(ids[index], {left, top, left + width, top + target}, labels[index]);
  }
  Act(pressed[0], pressed[1], pressed[2], pressed[3], pressed[4], pressed[5]);
}

void StationSpike::Act(bool _lit, bool _turn, bool _station, bool _measure, bool _shield, bool _strike) noexcept
{
  if (_lit)
  {
    m_lit = !m_lit;
  }
  if (_turn)
  {
    m_turning = !m_turning;
  }
  if (_station)
  {
    m_stationShown = !m_stationShown;
  }
  if (_shield)
  {
    m_shieldShown = !m_shieldShown;
  }
  if (_measure && !Measuring())
  {
    BeginMeasure();
  }
  // A strike lands on the Shield the bench draws; with none drawn there is nothing to strike.
  if (_strike && m_stationShown && m_shieldShown)
  {
    m_strikeMilliseconds = m_nowMilliseconds;
    m_strikeAsked = true;
  }
  m_changed = m_changed || _lit || _turn || _station || _measure || _shield || _strike;
}

void StationSpike::Advance(double _seconds)
{
  if (m_turning)
  {
    m_turnRadians += TURN_RADIANS_PER_SECOND * _seconds;
  }
  m_turnRadians = std::remainder(m_turnRadians, 2.0 * PI);

  // The station is brought up, or let go dark, over the time a changed figure stays lit (DesignTokens.h).
  const float step = static_cast<float>(_seconds / NeuronClient::MOTION_CHANGE_FLASH_SECONDS);
  m_lampShare = m_lit ? std::min(1.0f, m_lampShare + step) : std::max(0.0f, m_lampShare - step);

  // A strike asked for lands at the next of the bench's places, on the camera's side of the capsule.
  if (std::exchange(m_strikeAsked, false))
  {
    const std::size_t place = m_strikes++ % STRIKE_AROUND_DEGREES.size();
    const double around = STRIKE_AROUND_DEGREES[place] * PI / 180.0;
    m_strike =
      ShieldStrike{{SHIELD_FIELD_RADIUS_METERS * static_cast<float>(std::cos(around)), STATION_METERS * STRIKE_HEIGHT_SHARES[place],
                    SHIELD_FIELD_RADIUS_METERS * static_cast<float>(std::sin(around))},
                   0.0};
  }
  if (m_strike.has_value() && m_strikeMilliseconds.has_value())
  {
    m_strike->seconds = static_cast<double>(m_nowMilliseconds - *m_strikeMilliseconds) / 1000.0;
  }
}

void StationSpike::BeginMeasure() noexcept
{
  m_measureWarmLeft = MEASURE_WARM_FRAMES;
  m_measureLeft = MEASURE_FRAMES;
  m_cpu = {};
  m_frameGpu = {};
  m_passGpu = {};
}

void StationSpike::Count(const FrameStats& _last, bool _multisampled)
{
  if (!Measuring())
  {
    return;
  }
  // The first frames are let pass: a GPU that was resting takes some to come up to its pace, and its times come
  // back two frames late.
  if (m_measureWarmLeft > 0)
  {
    --m_measureWarmLeft;
    return;
  }
  const auto tally = [](Tally& _tally, double _milliseconds)
  {
    _tally.sum += _milliseconds;
    _tally.most = std::max(_tally.most, _milliseconds);
    ++_tally.count;
  };
  tally(m_cpu, _last.cpuMilliseconds);
  if (_last.gpuMilliseconds.has_value())
  {
    tally(m_frameGpu, *_last.gpuMilliseconds);
  }
  if (_last.meshGpuMilliseconds.has_value() && m_stationShown)
  {
    tally(m_passGpu, *_last.meshGpuMilliseconds);
  }
  --m_measureLeft;
  if (m_measureLeft > 0)
  {
    return;
  }

  const auto mean = [](const Tally& _tally)
  { return _tally.count > 0 ? std::optional<double>{_tally.sum / static_cast<double>(_tally.count)} : std::nullopt; };
  const auto most = [](const Tally& _tally) { return _tally.count > 0 ? std::optional<double>{_tally.most} : std::nullopt; };
  SpikeMeasure measure;
  measure.lit = m_lit;
  measure.turning = m_turning;
  measure.stationShown = m_stationShown;
  measure.shieldShown = m_shieldShown;
  measure.multisampled = _multisampled;
  measure.frames = m_cpu.count;
  measure.cpuMeanMilliseconds = mean(m_cpu).value_or(0.0);
  measure.cpuMostMilliseconds = m_cpu.most;
  measure.frameGpuMeanMilliseconds = mean(m_frameGpu);
  measure.frameGpuMostMilliseconds = most(m_frameGpu);
  measure.passGpuMeanMilliseconds = mean(m_passGpu);
  measure.passGpuMostMilliseconds = most(m_passGpu);
  m_measures.push_back(measure);
  m_measureLine = std::format(
    L"Vector:Zero station measure: {}: station pass GPU mean {} ms, most {} ms; frame GPU mean {} ms, most {} ms; CPU mean {:.3f} ms, "
    L"most {:.3f} ms; {} frames\n",
    StateText(measure.lit, measure.turning, measure.stationShown, measure.shieldShown, measure.multisampled),
    Milliseconds(measure.passGpuMeanMilliseconds), Milliseconds(measure.passGpuMostMilliseconds),
    Milliseconds(measure.frameGpuMeanMilliseconds), Milliseconds(measure.frameGpuMostMilliseconds), measure.cpuMeanMilliseconds,
    measure.cpuMostMilliseconds, measure.frames);
}

std::wstring StationSpike::LogLine(const FrameStats& _last) const
{
  return std::format(L"Vector:Zero station: pass GPU {} ms, lamps {:.2f}, turned {:.1f} deg, {} parts, {} triangles\n",
                     Milliseconds(_last.meshGpuMilliseconds), m_lampShare, m_turnRadians * 180.0 / PI, m_instances.size(), m_triangles);
}

std::optional<std::wstring> StationSpike::TakeMeasureLine()
{
  return std::exchange(m_measureLine, std::nullopt);
}

void StationSpike::DrawBody(NeuronClient::Ui& _ui, const Rect& _area) const
{
  // Cradle below, its limb across the foot of the view, by the planets pipeline as the base view draws it (ADR-041).
  const SurfaceLook look = SurfaceFor(L"Cradle");
  const std::array<float, 4> star = UnitOf(STAR_TOWARD);
  const float radius = _area.Height() * BODY_RADIUS_SHARE;
  const NeuronClient::Point center = {(_area.left + _area.right) * 0.5f, _area.bottom - _area.Height() * BODY_LIMB_SHARE + radius};
  _ui.Draw().FillSurface(center, radius, look.palette, look.seed, Color{1.0f, 1.0f, 1.0f, 1.0f}, star[0], star[1], star[2]);
}

void StationSpike::DrawStation(NeuronClient::Ui& _ui, const Rect& _area, const ModelTable& _table)
{
  m_instances = BuildStation(_table, m_turnRadians, m_lampShare, m_shieldShown);
  m_triangles = 0;
  if (m_instances.empty() || _area.Width() <= 0.0f || _area.Height() <= 0.0f)
  {
    return;
  }

  // The box that holds the station, whatever way it is turned: its height, and how far a part reaches from the axis.
  float low = 0.0f;
  float high = 0.0f;
  float reach = 0.0f;
  for (const MeshInstance& instance : m_instances)
  {
    const ModelPart& part = _table.parts[instance.part];
    m_triangles += part.indexCount / 3;
    for (std::size_t corner = 0; corner < 8; ++corner)
    {
      const std::array<float, 3> local = {(corner & 1) != 0 ? part.boundsMax[0] : part.boundsMin[0],
                                          (corner & 2) != 0 ? part.boundsMax[1] : part.boundsMin[1],
                                          (corner & 4) != 0 ? part.boundsMax[2] : part.boundsMin[2]};
      const std::array<float, 3> at = NeuronClient::MeshPointAt(instance.world, local);
      low = std::min(low, at[1]);
      high = std::max(high, at[1]);
      reach = std::max(reach, std::hypot(at[0], at[2]));
    }
  }

  // The camera stands back until the spire has its share of the view's height and of its width.
  const double aspect = static_cast<double>(_area.Width()) / static_cast<double>(_area.Height());
  const double height = static_cast<double>(high) - static_cast<double>(low);
  const double viewPerMeter = 2.0 * std::tan(FIELD_OF_VIEW_RADIANS * 0.5);
  const double distance =
    std::max(height / (SPIRE_HEIGHT_SHARE * viewPerMeter), 2.0 * static_cast<double>(reach) / (SPIRE_WIDTH_SHARE * aspect * viewPerMeter));
  const double middle = (static_cast<double>(high) + static_cast<double>(low)) * 0.5;
  const std::array<double, 3> target = {0.0, middle - SPIRE_RAISED_SHARE * distance * viewPerMeter, 0.0};
  const std::array<double, 3> eye = {0.0, target[1] + distance * std::sin(ELEVATION_RADIANS), distance * std::cos(ELEVATION_RADIANS)};
  const double aroundMeters = std::hypot(height * 0.5, static_cast<double>(reach)) * 1.1 + distance * SPIRE_RAISED_SHARE;
  const double nearMeters = std::max(1.0, distance - aroundMeters);
  const double farMeters = distance + aroundMeters;

  const NeuronClient::Theme& theme = _ui.Colors();
  NeuronClient::MeshScene scene;
  scene.clip = NeuronClient::MeshLookAt(eye, target, {0.0, 1.0, 0.0}, FIELD_OF_VIEW_RADIANS, aspect, nearMeters, farMeters);
  scene.starToward = UnitOf(STAR_TOWARD);
  scene.starColor = STAR_COLOR;
  scene.fillToward = UnitOf(FILL_TOWARD);
  scene.fillColor = FILL_COLOR;
  scene.ambient = AMBIENT;
  // The six materials, from the theme's colours (Ui.h): DesignTokens.h holds measures and motion, and no colour.
  scene.materials = {Shade(theme.standing, 0.62f),  // hull: steel
                     Shade(theme.mutedText, 0.42f), // panel: a darker plate on it
                     Shade(theme.background, 1.0f), // glass: dark until the deck is lit
                     Shade(theme.needs, 1.0f),      // lamp: amber
                     Shade(theme.standing, 0.80f),  // truss: bare steel
                     Shade(theme.accent, 0.85f)};   // accent: steel blue
  // The Shield's glow: its field's middle on the axis at the capsule's, its plasma drifting since the bench opened.
  const float fieldMiddle = STATION_METERS * 0.5f; // the capsule's middle: 300 m of the 600 it is made for, stretched
  const double drifted = static_cast<double>(m_nowMilliseconds - m_firstMilliseconds.value_or(m_nowMilliseconds)) / 1000.0;
  SetShieldGlow(scene, eye, {0.0f, fieldMiddle, 0.0f}, SHIELD_TOP_LEVEL, drifted, m_strike);
  if (m_shieldShown)
  {
    const auto seen = [&](const MeshInstance& _instance)
    {
      const ModelPart& part = _table.parts[_instance.part];
      return part.partId == static_cast<std::uint32_t>(StationPart::ShieldField) && PartInView(scene.clip, _instance.world, part);
    };
    m_shieldOnScreen = std::ranges::any_of(m_instances, seen);
  }
  _ui.Draw().DrawMeshes(scene, m_instances);
}

void StationSpike::DrawReadout(NeuronClient::Ui& _ui, const Rect& _area, const FrameStats& _last, bool _multisampled,
                               std::size_t _framesInASecond)
{
  const NeuronClient::Theme& theme = _ui.Colors();
  const float spacing = _ui.SpacingPixels();
  const Rect inside = _area.Inflated(-spacing);
  const float right = std::min(inside.right, inside.left + _ui.Pixels(READOUT_WIDTH_MILLIMETERS));
  std::vector<std::wstring> lines = {
    std::format(L"{:.0f} × {:.0f} px · {}", _area.Width(), _area.Height(),
                StateText(m_lit, m_turning, m_stationShown, m_shieldShown, _multisampled)),
    std::format(L"CPU frame {:.3f} ms · GPU frame {} ms", _last.cpuMilliseconds, Milliseconds(_last.gpuMilliseconds)),
    std::format(L"GPU station pass {} ms · {} parts · {} triangles", Milliseconds(_last.meshGpuMilliseconds), m_instances.size(),
                m_triangles),
    // D306: the pace the view asked for after the frame before, and how many frames the last second had.
    std::format(L"Redraw: {} · {} frames in the last second", PaceText(m_pace), _framesInASecond),
    L"Keys: 1 lit or dark, 2 turn, 3 station, 4 measure, 5 Shield, 6 strike it, Q and E step. A drag turns.",
  };

  if (Measuring())
  {
    lines.push_back(std::format(L"Measuring: {} of {} frames", MEASURE_FRAMES - m_measureLeft, MEASURE_FRAMES));
  }
  const std::size_t first = m_measures.size() > MEASURES_SHOWN ? m_measures.size() - MEASURES_SHOWN : 0;
  for (std::size_t index = first; index < m_measures.size(); ++index)
  {
    const SpikeMeasure& measure = m_measures[index];
    lines.push_back(std::format(L"{}. {}: pass {} (most {}) · GPU {} (most {}) · CPU {:.3f} (most {:.3f}) ms", index + 1,
                                StateText(measure.lit, measure.turning, measure.stationShown, measure.shieldShown, measure.multisampled),
                                Milliseconds(measure.passGpuMeanMilliseconds), Milliseconds(measure.passGpuMostMilliseconds),
                                Milliseconds(measure.frameGpuMeanMilliseconds), Milliseconds(measure.frameGpuMostMilliseconds),
                                measure.cpuMeanMilliseconds, measure.cpuMostMilliseconds));
  }

  // Measured first, so that the panel is drawn under its words at their height.
  const float width = right - inside.left - spacing * 2.0f;
  float height = _ui.Measure(L"Station spike", _ui.Heading(), width).height + spacing;
  for (const std::wstring& line : lines)
  {
    height += _ui.Measure(line, _ui.Body(), width).height + spacing * 0.5f;
  }
  _ui.Panel({inside.left, inside.top, right, inside.top + height + spacing * 2.0f});
  const float left = inside.left + spacing;
  float top = inside.top + spacing;
  top += _ui.Label({left, top, left + width, inside.bottom}, L"Station spike", _ui.Heading(), theme.text) + spacing;
  for (const std::wstring& line : lines)
  {
    top += _ui.Label({left, top, left + width, inside.bottom}, line, _ui.Body(), theme.mutedText) + spacing * 0.5f;
  }
}

} // namespace GameApp
