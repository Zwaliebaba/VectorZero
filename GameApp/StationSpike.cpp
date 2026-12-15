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

// Where things stand on the spire, counted in sections from the keel.
constexpr std::size_t DEPOT_SECTION = 1;
constexpr std::array<std::size_t, 2> COLLAR_SECTIONS = {3, 8};
constexpr std::size_t DOCK_SECTION = 5;
constexpr std::size_t COMMAND_SECTION = 7; // the first lit: the light climbs from here (3DPlan.md, section 5)
constexpr float GAP_METERS = 2.0f;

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
constexpr std::size_t MEASURES_SHOWN = 6;
constexpr double READOUT_WIDTH_MILLIMETERS = 110.0;

[[nodiscard]] float Extent(const ModelPart& _part, std::size_t _axis) noexcept
{
  return _part.boundsMax[_axis] - _part.boundsMin[_axis];
}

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

[[nodiscard]] std::wstring StateText(bool _lit, bool _turning, bool _stationShown, bool _multisampled)
{
  return std::format(L"{}, {}, {}, MSAA {}", _turning ? L"turning" : L"at rest", _lit ? L"lit" : L"dark",
                     _stationShown ? L"station drawn" : L"station hidden", _multisampled ? L"4x" : L"off");
}

/// How far the lamps of a section _sections from Command are lit when the station is _lampShare brought up: the
/// light reaches the farthest section last, and every lamp is full at 1.
[[nodiscard]] float LampAt(float _lampShare, std::size_t _section) noexcept
{
  const std::size_t away = _section > COMMAND_SECTION ? _section - COMMAND_SECTION : COMMAND_SECTION - _section;
  const float late = static_cast<float>(away) / static_cast<float>(StationSpike::SECTION_COUNT) * LAMP_CLIMB_SPAN;
  return std::clamp(_lampShare * (1.0f + LAMP_CLIMB_SPAN) - late, 0.0f, 1.0f);
}

} // namespace

std::vector<MeshInstance> BuildSpire(const ModelTable& _table, double _turnRadians, float _lampShare)
{
  std::vector<MeshInstance> spire;
  const MeshTransform turn = NeuronClient::MeshTurned(MeshAxis::Y, _turnRadians);
  const auto add = [&](std::size_t _part, const MeshTransform& _place, std::size_t _section)
  {
    MeshInstance instance;
    instance.part = static_cast<std::uint32_t>(_part);
    instance.world = NeuronClient::MeshThen(_place, turn);
    instance.lamp = LampAt(_lampShare, _section);
    spire.push_back(instance);
  };
  const auto find = [&](StationPart _part) { return _table.Find(static_cast<std::uint32_t>(_part)); };

  const std::optional<std::size_t> section = find(StationPart::Section);
  if (!section.has_value())
  {
    return spire;
  }
  const ModelPart& drum = _table.parts[*section];
  const float deck = Extent(drum, 1);
  const float drumRadius = drum.boundsMax[0];
  const auto deckBase = [&](std::size_t _section) { return deck * static_cast<float>(_section); };
  for (std::size_t index = 0; index < StationSpike::SECTION_COUNT; ++index)
  {
    add(*section, NeuronClient::MeshMoved(0.0f, deckBase(index), 0.0f), index);
  }

  if (const std::optional<std::size_t> tank = find(StationPart::Tank); tank.has_value())
  {
    // Four tanks round the Depot, clear of the drum.
    const ModelPart& part = _table.parts[*tank];
    const float out = drumRadius + part.boundsMax[0] + GAP_METERS;
    const float base = deckBase(DEPOT_SECTION) + (deck - Extent(part, 1)) * 0.5f;
    for (const auto& [x, z] : {std::pair{out, 0.0f}, std::pair{-out, 0.0f}, std::pair{0.0f, out}, std::pair{0.0f, -out}})
    {
      add(*tank, NeuronClient::MeshMoved(x, base, z), DEPOT_SECTION);
    }
  }

  if (const std::optional<std::size_t> collar = find(StationPart::Collar); collar.has_value())
  {
    const ModelPart& part = _table.parts[*collar];
    for (const std::size_t index : COLLAR_SECTIONS)
    {
      add(*collar, NeuronClient::MeshMoved(0.0f, deckBase(index) + (deck - Extent(part, 1)) * 0.5f, 0.0f), index);
    }
  }

  if (const std::optional<std::size_t> arm = find(StationPart::TrussArm); arm.has_value())
  {
    // An arm lies along its own +X. Four stand out from the Dock; one hangs below as the keel and one stands above as
    // the mast.
    const ModelPart& part = _table.parts[*arm];
    const float reach = part.boundsMax[0];
    const float dockHeight = deckBase(DOCK_SECTION) + deck * 0.5f;
    const std::optional<std::size_t> dart = find(StationPart::Dart);
    for (std::size_t quarter = 0; quarter < 4; ++quarter)
    {
      const double angle = HALF_PI * static_cast<double>(quarter);
      const MeshTransform outward = NeuronClient::MeshTurned(MeshAxis::Y, angle);
      const std::array<float, 3> root = NeuronClient::MeshPointAt(outward, {drumRadius * 0.9f, 0.0f, 0.0f});
      add(*arm, NeuronClient::MeshThen(outward, NeuronClient::MeshMoved(root[0], dockHeight, root[2])), DOCK_SECTION);
      if (dart.has_value() && quarter % 2 == 0)
      {
        // A ship waits at the tip, nose out: its nose is its own -Z, which a quarter turn back lays along the arm.
        const ModelPart& hull = _table.parts[*dart];
        const float berth = drumRadius * 0.9f + reach + hull.boundsMax[2] + GAP_METERS;
        const std::array<float, 3> at = NeuronClient::MeshPointAt(outward, {berth, 0.0f, 0.0f});
        const MeshTransform noseOut = NeuronClient::MeshTurned(MeshAxis::Y, angle - HALF_PI);
        add(*dart, NeuronClient::MeshThen(noseOut, NeuronClient::MeshMoved(at[0], dockHeight, at[2])), DOCK_SECTION);
      }
    }
    add(*arm, NeuronClient::MeshTurned(MeshAxis::Z, -HALF_PI), 0);
    add(*arm,
        NeuronClient::MeshThen(NeuronClient::MeshTurned(MeshAxis::Z, HALF_PI),
                               NeuronClient::MeshMoved(0.0f, deckBase(StationSpike::SECTION_COUNT), 0.0f)),
        StationSpike::SECTION_COUNT - 1);
  }
  return spire;
}

bool StationSpike::Show(NeuronClient::Ui& _ui, const Rect& _area, const ModelTable& _table, const FrameStats& _last, bool _multisampled,
                        std::int64_t _monotonicMilliseconds)
{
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
  if (m_stationShown)
  {
    DrawStation(_ui, _area, _table);
  }
  else
  {
    m_instances.clear();
    m_triangles = 0;
  }
  DrawReadout(_ui, _area, _last, _multisampled);
  DrawButtons(_ui, _area);

  // What moves asks for the next frame. What has stopped is drawn a few frames more, until the figures on screen
  // are this picture's own, and then no more.
  const float lampTarget = m_lit ? 1.0f : 0.0f;
  m_moving = m_turning || m_lampShare != lampTarget || Measuring();
  if (m_moving || m_changed)
  {
    m_settleLeft = SETTLE_FRAMES;
  }
  else if (m_settleLeft > 0)
  {
    --m_settleLeft;
  }
  m_changed = false;
  return m_moving || m_settleLeft > 0;
}

void StationSpike::ReadInput(NeuronClient::Ui& _ui, const Rect& _area)
{
  if (const std::optional<std::uint8_t> digit = _ui.NumberPressed(); digit.has_value())
  {
    Act(*digit == LIT_DIGIT, *digit == TURN_DIGIT, *digit == STATION_DIGIT, *digit == MEASURE_DIGIT);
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
  // The four keys again as buttons along the foot of the view, for a device with no keys. They are drawn last, over
  // the body and the station; what one changes is seen in the next frame.
  const float spacing = _ui.SpacingPixels();
  const float target = _ui.TargetPixels();
  const std::array<std::wstring_view, 4> labels = {m_lit ? L"1 Dark" : L"1 Lit", m_turning ? L"2 Stop" : L"2 Turn",
                                                   m_stationShown ? L"3 Hide" : L"3 Show", L"4 Measure"};
  const std::array<NeuronClient::WidgetId, 4> ids = {NeuronClient::MakeId("spike-lit"), NeuronClient::MakeId("spike-turn"),
                                                     NeuronClient::MakeId("spike-station"), NeuronClient::MakeId("spike-measure")};
  const float width = (_area.Width() - spacing * static_cast<float>(labels.size() + 1)) / static_cast<float>(labels.size());
  std::array<bool, 4> pressed = {};
  for (std::size_t index = 0; index < labels.size(); ++index)
  {
    const float left = _area.left + spacing + static_cast<float>(index) * (width + spacing);
    const float top = _area.bottom - spacing - target;
    pressed[index] = _ui.Button(ids[index], {left, top, left + width, top + target}, labels[index]);
  }
  Act(pressed[0], pressed[1], pressed[2], pressed[3]);
}

void StationSpike::Act(bool _lit, bool _turn, bool _station, bool _measure) noexcept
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
  if (_measure && !Measuring())
  {
    BeginMeasure();
  }
  m_changed = m_changed || _lit || _turn || _station || _measure;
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
    StateText(measure.lit, measure.turning, measure.stationShown, measure.multisampled), Milliseconds(measure.passGpuMeanMilliseconds),
    Milliseconds(measure.passGpuMostMilliseconds), Milliseconds(measure.frameGpuMeanMilliseconds),
    Milliseconds(measure.frameGpuMostMilliseconds), measure.cpuMeanMilliseconds, measure.cpuMostMilliseconds, measure.frames);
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
  m_instances = BuildSpire(_table, m_turnRadians, m_lampShare);
  m_triangles = 0;
  if (m_instances.empty() || _area.Width() <= 0.0f || _area.Height() <= 0.0f)
  {
    return;
  }

  // The box that holds the spire, whatever way it is turned: its height, and how far a part reaches from the axis.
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
  _ui.Draw().DrawMeshes(scene, m_instances);
}

void StationSpike::DrawReadout(NeuronClient::Ui& _ui, const Rect& _area, const FrameStats& _last, bool _multisampled)
{
  const NeuronClient::Theme& theme = _ui.Colors();
  const float spacing = _ui.SpacingPixels();
  const Rect inside = _area.Inflated(-spacing);
  const float right = std::min(inside.right, inside.left + _ui.Pixels(READOUT_WIDTH_MILLIMETERS));
  std::vector<std::wstring> lines = {
    std::format(L"{:.0f} × {:.0f} px · {}", _area.Width(), _area.Height(), StateText(m_lit, m_turning, m_stationShown, _multisampled)),
    std::format(L"CPU frame {:.3f} ms · GPU frame {} ms", _last.cpuMilliseconds, Milliseconds(_last.gpuMilliseconds)),
    std::format(L"GPU station pass {} ms · {} parts · {} triangles", Milliseconds(_last.meshGpuMilliseconds), m_instances.size(),
                m_triangles),
    L"Keys: 1 lit or dark, 2 turn, 3 station, 4 measure, Q and E step. A drag turns.",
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
                                StateText(measure.lit, measure.turning, measure.stationShown, measure.multisampled),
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
