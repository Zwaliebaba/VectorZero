#include "pch.h"

#include "LightBench.h"

#include "ShieldGlow.h"

#include <algorithm>
#include <cmath>
#include <format>
#include <numbers>
#include <utility>

namespace GameApp
{

namespace
{

constexpr std::array<ModuleKind, 7> FAMILIES = {ModuleKind::Depot,   ModuleKind::Shipyard, ModuleKind::Habitat, ModuleKind::Dock,
                                                ModuleKind::Command, ModuleKind::Lab,      ModuleKind::Array};
constexpr std::array<std::int32_t, 7> HIGHEST = {6, 3, 6, 5, 5, 3, 4};
// The star from behind the station and to its right, so that the face the camera sees is mostly the night side, where the
// lamps' light shows; and the camera a little above the middle, turned as the base screen rests it.
constexpr std::array<double, 3> STAR_TOWARD = {0.55, 0.35, -0.76};
constexpr double CAMERA_RISE_RADIANS = 10.0 * std::numbers::pi / 180.0;
constexpr double CAMERA_ROOM = 1.1;

[[nodiscard]] StationPlan HighestPlan(const NeuronClient::ModelTable& _table)
{
  BaseSnapshot base;
  base.sites.reserve(FAMILIES.size());
  for (std::size_t family = 0; family < FAMILIES.size(); ++family)
  {
    base.sites.push_back({FAMILIES[family], HIGHEST[family]});
  }
  base.walls = SHIELD_TOP_LEVEL;
  return PlanStation(base, StationGeometryOf(&_table));
}

[[nodiscard]] std::string Spread(const std::vector<double>& _samples)
{
  const std::optional<LightBenchSpread> spread = SpreadOf(_samples);
  if (!spread.has_value())
  {
    return "null";
  }
  return std::format(R"({{"median":{:.4f},"p95":{:.4f},"count":{}}})", spread->median, spread->percentile95, spread->count);
}

/// _text as a JSON string's contents: quotes, backslashes and control characters escaped.
[[nodiscard]] std::string Escaped(const std::string& _text)
{
  std::string escaped;
  escaped.reserve(_text.size());
  for (const char letter : _text)
  {
    if (letter == '"' || letter == '\\')
    {
      escaped += '\\';
      escaped += letter;
    }
    else if (static_cast<unsigned char>(letter) < 0x20)
    {
      escaped += std::format("\\u{:04x}", static_cast<unsigned>(static_cast<unsigned char>(letter)));
    }
    else
    {
      escaped += letter;
    }
  }
  return escaped;
}

} // namespace

std::optional<LightBenchSpread> SpreadOf(std::vector<double> _samples)
{
  if (_samples.empty())
  {
    return std::nullopt;
  }
  std::ranges::sort(_samples);
  // The nearest rank: the smallest sample at or above the share of them.
  const auto rank = [&](double _share)
  {
    const auto at = static_cast<std::size_t>(std::ceil(_share * static_cast<double>(_samples.size())));
    return _samples[std::clamp<std::size_t>(at, 1, _samples.size()) - 1];
  };
  return LightBenchSpread{rank(0.5), rank(0.95), _samples.size()};
}

std::vector<NeuronClient::MeshInstance> LightBenchInstances(const NeuronClient::ModelTable& _table)
{
  const StationPlan plan = HighestPlan(_table);
  std::vector<NeuronClient::MeshInstance> instances = StationInstances(_table, plan, 0.0);
  std::vector<StationShip> ships;
  ships.reserve(LIGHT_BENCH_SHIPS.size());
  for (std::uint32_t slot = 0; slot < LIGHT_BENCH_SHIPS.size(); ++slot)
  {
    ships.push_back({slot, LIGHT_BENCH_SHIPS[slot], slot});
  }
  const auto add = [&](NeuronClient::StationPart _part, const NeuronClient::MeshTransform& _world)
  {
    if (const std::optional<std::size_t> found = _table.Find(static_cast<std::uint32_t>(_part)); found.has_value())
    {
      NeuronClient::MeshInstance instance;
      instance.part = static_cast<std::uint32_t>(*found);
      instance.world = _world;
      instances.push_back(instance);
    }
  };
  for (const ShipBerth& berth : PlaceShips(plan, ships))
  {
    add(berth.hull, berth.world);
  }
  if (const std::optional<NeuronClient::MeshTransform> seat = SeatShipAt(plan); seat.has_value())
  {
    add(NeuronClient::StationPart::SeatShip, *seat);
  }
  const std::vector<NeuronClient::MeshInstance> shield = PlaceShield(_table, plan.heightMeters, SHIELD_TOP_LEVEL, std::nullopt);
  instances.insert(instances.end(), shield.begin(), shield.end());
  // Every lamp lit: a free site's collar too, and the frames, which have none, are lit by nothing.
  for (NeuronClient::MeshInstance& instance : instances)
  {
    instance.lamp = 1.0f;
  }
  return instances;
}

LightBench::LightBench(const NeuronClient::ModelTable& _table, std::optional<LightBenchTextures> _textures)
  : m_table(&_table),
    m_textures(std::move(_textures)),
    m_instances(LightBenchInstances(_table))
{
  m_lit = LightStation(_table, m_instances);
  m_wall.reserve(LIGHT_BENCH_FRAMES);
  m_gpu.reserve(LIGHT_BENCH_FRAMES);
  m_shadow.reserve(LIGHT_BENCH_FRAMES);
  m_litPass.reserve(LIGHT_BENCH_FRAMES);
  m_starAtRest.reserve(LIGHT_BENCH_FRAMES);
  m_dragStar.reserve(LIGHT_BENCH_DRAG_FRAMES);
  m_dragGpu.reserve(LIGHT_BENCH_DRAG_FRAMES);
  m_dragLit.reserve(LIGHT_BENCH_DRAG_FRAMES);
  m_changes.assign(LIGHT_BENCH_CHANGES, 0.0);
}

void LightBench::Take(const LightBenchReading& _last)
{
  if (m_frame == 0)
  {
    return; // nothing was drawn before the first frame
  }
  m_latest = _last;
  const std::size_t drawn = m_frame - 1;
  const double shadow = _last.shadowMilliseconds.value_or(0.0);
  if (drawn < LIGHT_BENCH_SETTLE_FRAMES)
  {
    // Every map is made on the first frame; its time comes back a few frames later.
    m_firstMake = std::max(m_firstMake, shadow);
    return;
  }
  if (drawn < LIGHT_BENCH_SETTLE_FRAMES + LIGHT_BENCH_FRAMES)
  {
    m_wall.push_back(_last.wallMilliseconds);
    if (_last.gpuMilliseconds.has_value())
    {
      m_gpu.push_back(*_last.gpuMilliseconds);
    }
    if (_last.shadowMilliseconds.has_value())
    {
      m_shadow.push_back(*_last.shadowMilliseconds);
    }
    if (_last.litMilliseconds.has_value())
    {
      m_litPass.push_back(*_last.litMilliseconds);
    }
    if (_last.starMilliseconds.has_value())
    {
      m_starAtRest.push_back(*_last.starMilliseconds);
    }
    return;
  }
  if (drawn >= DragStart())
  {
    // The drag: every frame makes the star's map again; its first frames' timestamps are the frames' before it.
    if (drawn >= DragStart() + LIGHT_BENCH_DRAG_LAG_FRAMES)
    {
      for (const auto& [value, samples] : {std::pair{_last.starMilliseconds, &m_dragStar}, std::pair{_last.gpuMilliseconds, &m_dragGpu},
                                           std::pair{_last.litMilliseconds, &m_dragLit}})
      {
        if (value.has_value())
        {
          samples->push_back(*value);
        }
      }
    }
    return;
  }
  const std::size_t change = (drawn - LIGHT_BENCH_SETTLE_FRAMES - LIGHT_BENCH_FRAMES) / LIGHT_BENCH_CHANGE_FRAMES;
  if (change < m_changes.size())
  {
    m_changes[change] = std::max(m_changes[change], shadow);
    m_changeViews = std::max(m_changeViews, _last.shadowViewsMade);
  }
}

LightBenchStep LightBench::Advance(const LightBenchReading& _last)
{
  Take(_last);
  LightBenchStep step;
  if (Finished())
  {
    step.finished = true;
    return step;
  }
  // Each change of station starts its run of frames with every map made again.
  constexpr std::size_t AT_REST_END = LIGHT_BENCH_SETTLE_FRAMES + LIGHT_BENCH_FRAMES;
  step.invalidateShadows = m_frame >= AT_REST_END && m_frame < DragStart() && (m_frame - AT_REST_END) % LIGHT_BENCH_CHANGE_FRAMES == 0;
  ++m_frame;
  return step;
}

NeuronClient::MeshTransform LightBench::Frame() const noexcept
{
  // m_frame counts the frame being drawn from 1.
  if (m_frame <= DragStart())
  {
    return NeuronClient::MESH_IDENTITY;
  }
  return NeuronClient::MeshTurned(NeuronClient::MeshAxis::Y,
                                  static_cast<double>(m_frame - DragStart()) * LIGHT_BENCH_DRAG_RADIANS_PER_FRAME);
}

void LightBench::Draw(NeuronClient::Ui& _ui, const NeuronClient::Rect& _area) const
{
  // The fixed pose: the whole station in view, from a little above its middle, turned as the base screen rests it.
  const StationPlan plan = HighestPlan(*m_table);
  const double middle = static_cast<double>(plan.heightMeters) * 0.5;
  const double fieldOfView = STATION_FIELD_OF_VIEW_DEGREES * std::numbers::pi / 180.0;
  const double distance = middle / std::tan(fieldOfView * 0.5) * CAMERA_ROOM;
  const std::array<double, 3> target = {0.0, middle, 0.0};
  const std::array<double, 3> eye = {distance * std::cos(CAMERA_RISE_RADIANS) * std::sin(STATION_REST_RADIANS),
                                     middle + distance * std::sin(CAMERA_RISE_RADIANS),
                                     distance * std::cos(CAMERA_RISE_RADIANS) * std::cos(STATION_REST_RADIANS)};
  const double aspect = static_cast<double>(std::max(1.0f, _area.Width())) / static_cast<double>(std::max(1.0f, _area.Height()));
  NeuronClient::MeshScene scene;
  scene.clip =
    NeuronClient::MeshLookAt(eye, target, {0.0, 1.0, 0.0}, fieldOfView, aspect, std::max(1.0, distance - 800.0), distance + 800.0);
  const double length = std::hypot(STAR_TOWARD[0], STAR_TOWARD[1], STAR_TOWARD[2]);
  scene.starToward = {static_cast<float>(STAR_TOWARD[0] / length), static_cast<float>(STAR_TOWARD[1] / length),
                      static_cast<float>(STAR_TOWARD[2] / length), 0.0f};
  scene.starColor = LinearFromDisplay(STATION_STAR_COLOR);
  const StationFill fill = StationIceFill(scene.starToward);
  scene.fillToward = fill.toward;
  scene.fillColor = fill.color;
  scene.ambient = LinearFromDisplay(STATION_AMBIENT);
  scene.materials = m_table->palette;
  SetShieldGlow(scene, ShieldShapeOf(m_table), eye, plan.heightMeters, SHIELD_TOP_LEVEL, 0.0, std::nullopt);

  _ui.Draw().FillRect(_area, NeuronClient::Color{0.0f, 0.0f, 0.0f, 1.0f});
  _ui.Draw().DrawMeshes(scene, m_instances, m_lit.lights, m_lit.assignment.indices, Frame());
  const std::wstring progress =
    std::format(L"Measuring the {}: frame {} of {}, {} lights", m_textures.has_value() ? L"parts' textures" : L"lamps' lights", m_frame,
                TotalFrames(), m_lit.lights.size());
  static_cast<void>(_ui.Label(_area.Inflated(-_ui.SpacingPixels()), progress, _ui.Body(), _ui.Colors().text));
}

std::string LightBench::Json(const LightBenchDevice& _device) const
{
  if (!Finished())
  {
    return {};
  }
  std::string changes;
  for (const double change : m_changes)
  {
    changes += std::format("{}{:.4f}", changes.empty() ? "" : ",", change);
  }
  const auto number = [](std::optional<double> _value)
  { return _value.has_value() ? std::format("{:.4f}", *_value) : std::string("null"); };
  // The parts' textures, which without --measure-textures are the neutral three alone.
  const std::string textures =
    std::format(R"({{"count": {}, "gpuBytes": {}, "mipsAndUploadMemoryMilliseconds": {:.4f}, "uploadGpuMilliseconds": {}, "images": {}, )"
                R"("folderReadMilliseconds": {}, "folder": "{}"}})",
                m_latest.textures, m_latest.textureBytes, m_latest.texturePrepareMilliseconds, number(m_latest.uploadMilliseconds),
                m_textures.has_value() ? m_textures->images : 0,
                number(m_textures.has_value() ? std::optional<double>(m_textures->readMilliseconds) : std::nullopt),
                Escaped(m_textures.has_value() ? m_textures->folder : std::string()));
  // The star's map (D321): its memory and view, its time at rest, where it should be made on no frame, and the drag.
  const std::string star = std::format(
    R"({{"mapBytes": {}, "texelMeters": [{:.4f}, {:.4f}], "depthMeters": {:.1f}, "atRestMilliseconds": {}, )"
    R"("drag": {{"frames": {}, "radiansPerFrame": {}, "remakeMilliseconds": {}, "gpuFrameMilliseconds": {}, "litPassMilliseconds": {}}}}})",
    m_latest.starShadowBytes, m_latest.starTexelMeters[0], m_latest.starTexelMeters[1], m_latest.starDepthMeters, Spread(m_starAtRest),
    LIGHT_BENCH_DRAG_FRAMES, LIGHT_BENCH_DRAG_RADIANS_PER_FRAME, Spread(m_dragStar), Spread(m_dragGpu), Spread(m_dragLit));
  // The parts that the limit the measure ran under keeps from some of their lamps.
  const auto capped = std::ranges::count_if(m_instances, [&_device](const NeuronClient::MeshInstance& _instance)
                                            { return _instance.lightCount > _device.lightsPerPart; });
  return std::format(
    "{{\n"
    "  \"measure\": \"{}\",\n"
    "  \"device\": {{\"adapter\": \"{}\", \"widthPixels\": {}, \"heightPixels\": {}, \"multisampled\": {}, \"depthFirst\": {},\n"
    "             \"litRooms\": {}, \"wear\": {}}},\n"
    "  \"scene\": {{\"parts\": {}, \"lights\": {}, \"lightsPerPartLimit\": {}, \"mostLightsMeetingAPart\": {}, \"partsMetByMore\": {},\n"
    "            \"shadowSlices\": {}, \"shadowMapBytes\": {}, \"shadowFaults\": {}}},\n"
    "  \"atRest\": {{\"frames\": {}, \"wallMilliseconds\": {}, \"gpuFrameMilliseconds\": {}, \"shadowPassMilliseconds\": {},\n"
    "             \"litPassMilliseconds\": {}}},\n"
    "  \"firstShadowMakeMilliseconds\": {:.4f},\n"
    "  \"stationChange\": {{\"count\": {}, \"shadowViewsMade\": {}, \"shadowPassMilliseconds\": [{}], \"spread\": {}}},\n"
    "  \"textures\": {},\n"
    "  \"starShadow\": {}\n"
    "}}\n",
    m_textures.has_value() ? "the parts' textures, three images on each part (ADR-079, D320)"
                           : "the lamps' lights and their shadows (ADR-078, D319)",
    Escaped(_device.adapter), _device.widthPixels, _device.heightPixels, _device.multisampled ? "true" : "false",
    _device.depthFirst ? "true" : "false", _device.litRooms ? "true" : "false", _device.wear ? "true" : "false", m_instances.size(),
    m_lit.lights.size(), _device.lightsPerPart, m_lit.assignment.mostMet, capped, m_latest.shadowSlices, m_latest.shadowBytes,
    m_latest.shadowFaults, m_wall.size(), Spread(m_wall), Spread(m_gpu), Spread(m_shadow), Spread(m_litPass), m_firstMake, m_changes.size(),
    m_changeViews, changes, Spread(m_changes), textures, star);
}

} // namespace GameApp
