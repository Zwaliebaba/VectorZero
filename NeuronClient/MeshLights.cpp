#include "pch.h"

#include "MeshLights.h"

#include <algorithm>
#include <bit>
#include <cmath>
#include <numbers>
#include <utility>

namespace NeuronClient
{

namespace
{

constexpr std::uint64_t FNV_BASIS = 14'695'981'039'346'656'037ull;
constexpr std::uint64_t FNV_PRIME = 1'099'511'628'211ull;
constexpr std::uint32_t POINT_VIEWS = 6;
constexpr std::size_t CORNERS = 8;
/// Nearer than this a light's strength is taken as at this distance, when lights are ranked for a part.
constexpr float RANK_NEAREST_METERS = 0.5f;

/// FNV-1a over the bytes of one value after another.
class Hash
{
public:
  template <typename T> void Add(const T& _value) noexcept
  {
    const auto bytes = std::bit_cast<std::array<unsigned char, sizeof(T)>>(_value);
    for (const unsigned char byte : bytes)
    {
      m_value = (m_value ^ byte) * FNV_PRIME;
    }
  }

  [[nodiscard]] std::uint64_t Value() const noexcept
  {
    return m_value;
  }

private:
  std::uint64_t m_value = FNV_BASIS;
};

[[nodiscard]] float Brightest(const std::array<float, 3>& _color) noexcept
{
  return std::max({_color[0], _color[1], _color[2]});
}

/// The square of the distance from _point to the nearest point of _box.
[[nodiscard]] float DistanceSquared(const std::array<float, 3>& _point, const MeshBox& _box) noexcept
{
  float sum = 0.0f;
  for (std::size_t axis = 0; axis < 3; ++axis)
  {
    const float outside = std::max({_box.low[axis] - _point[axis], 0.0f, _point[axis] - _box.high[axis]});
    sum += outside * outside;
  }
  return sum;
}

[[nodiscard]] MeshBox PartBox(const MeshInstance& _instance, const ModelPart& _part) noexcept
{
  return MeshBoxAt(_instance.world, _part.boundsMin, _part.boundsMax);
}

/// _direction turned by _transform's rows, without its move, and made unit.
[[nodiscard]] std::array<float, 3> Turned(const MeshTransform& _transform, const std::array<float, 3>& _direction) noexcept
{
  std::array<double, 3> turned = {};
  for (std::size_t row = 0; row < 3; ++row)
  {
    turned[row] = static_cast<double>(_transform[row * 4]) * _direction[0] + static_cast<double>(_transform[row * 4 + 1]) * _direction[1] +
                  static_cast<double>(_transform[row * 4 + 2]) * _direction[2];
  }
  const double length = std::sqrt(turned[0] * turned[0] + turned[1] * turned[1] + turned[2] * turned[2]);
  if (length == 0.0)
  {
    return {0.0f, 0.0f, -1.0f};
  }
  return {static_cast<float>(turned[0] / length), static_cast<float>(turned[1] / length), static_cast<float>(turned[2] / length)};
}

} // namespace

MeshBox MeshBoxAt(const MeshTransform& _transform, const std::array<float, 3>& _low, const std::array<float, 3>& _high) noexcept
{
  MeshBox box;
  for (std::size_t corner = 0; corner < CORNERS; ++corner)
  {
    const std::array<float, 3> local = {(corner & 1u) != 0 ? _high[0] : _low[0], (corner & 2u) != 0 ? _high[1] : _low[1],
                                        (corner & 4u) != 0 ? _high[2] : _low[2]};
    const std::array<float, 3> at = MeshPointAt(_transform, local);
    for (std::size_t axis = 0; axis < 3; ++axis)
    {
      box.low[axis] = corner == 0 ? at[axis] : std::min(box.low[axis], at[axis]);
      box.high[axis] = corner == 0 ? at[axis] : std::max(box.high[axis], at[axis]);
    }
  }
  return box;
}

MeshTransform MeshRigidInverse(const MeshTransform& _rigid) noexcept
{
  MeshTransform inverse = {};
  for (std::size_t row = 0; row < 3; ++row)
  {
    float move = 0.0f;
    for (std::size_t column = 0; column < 3; ++column)
    {
      inverse[row * 4 + column] = _rigid[column * 4 + row];
      move -= _rigid[column * 4 + row] * _rigid[column * 4 + 3];
    }
    inverse[row * 4 + 3] = move;
  }
  return inverse;
}

ClipTransform MeshClipAfter(const MeshTransform& _first, const ClipTransform& _clip) noexcept
{
  ClipTransform both = {};
  for (std::size_t row = 0; row < 4; ++row)
  {
    for (std::size_t column = 0; column < 4; ++column)
    {
      float sum = column == 3 ? _clip[row * 4 + 3] : 0.0f;
      for (std::size_t inner = 0; inner < 3; ++inner)
      {
        sum += _clip[row * 4 + inner] * _first[inner * 4 + column];
      }
      both[row * 4 + column] = sum;
    }
  }
  return both;
}

bool MeshBallMeetsBox(const std::array<float, 3>& _center, float _radius, const MeshBox& _box) noexcept
{
  return DistanceSquared(_center, _box) <= _radius * _radius;
}

std::array<double, 3> MeshGrayBody(double _kelvin) noexcept
{
  // Shader/MeshGlowPS.hlsl: the fuel's emissivity; the star's radiance against a white face under it; the star's
  // temperature; and the second radiation constant over 610, 550 and 465 nm.
  constexpr double EMISSIVITY = 0.85;
  constexpr double STAR_RATIO = 3'496'588.0;
  constexpr double STAR_KELVIN = 5'772.0;
  constexpr std::array<double, 3> C2_OVER_WAVELENGTH = {23'586.5, 26'159.6, 30'941.4};
  std::array<double, 3> light = {};
  if (_kelvin < 500.0)
  {
    return light;
  }
  for (std::size_t channel = 0; channel < light.size(); ++channel)
  {
    light[channel] =
      EMISSIVITY * STAR_RATIO * std::expm1(C2_OVER_WAVELENGTH[channel] / STAR_KELVIN) / std::expm1(C2_OVER_WAVELENGTH[channel] / _kelvin);
  }
  return light;
}

float MeshLightReach(float _intensityCandela, const std::array<float, 3>& _color, const std::optional<float>& _rangeMeters,
                     const MeshLightScale& _scale) noexcept
{
  // I / d² = E, so d = sqrt(I / E), for the brightest channel of its colour.
  const double strength = static_cast<double>(_intensityCandela) * Brightest(_color);
  const double reach = _scale.reachLux > 0.0 ? std::sqrt(std::max(strength, 0.0) / _scale.reachLux) : 0.0;
  const float meters = static_cast<float>(reach);
  return _rangeMeters.has_value() ? std::min(meters, *_rangeMeters) : meters;
}

std::vector<MeshLight> MeshLightsOf(const ModelTable& _table, std::span<const MeshInstance> _instances, const MeshLightScale& _scale)
{
  std::vector<MeshLight> lights;
  std::size_t count = 0;
  for (const MeshInstance& instance : _instances)
  {
    count += instance.lamp > 0.0f && instance.part < _table.parts.size() ? _table.parts[instance.part].lightCount : 0;
  }
  lights.reserve(count);
  for (const MeshInstance& instance : _instances)
  {
    if (instance.lamp <= 0.0f || instance.part >= _table.parts.size())
    {
      continue;
    }
    const ModelPart& part = _table.parts[instance.part];
    const std::uint32_t end = std::min<std::uint32_t>(part.firstLight + part.lightCount, static_cast<std::uint32_t>(_table.lights.size()));
    for (std::uint32_t at = part.firstLight; at < end; ++at)
    {
      const ModelLight& source = _table.lights[at];
      MeshLight light;
      light.position = MeshPointAt(instance.world, source.position);
      light.direction = Turned(instance.world, source.direction);
      light.reachMeters = MeshLightReach(source.intensityCandela, source.color, source.rangeMeters, _scale);
      light.rangeMeters = source.rangeMeters.value_or(0.0f);
      const double strength = static_cast<double>(source.intensityCandela) * instance.lamp * _scale.scenePerLux;
      for (std::size_t channel = 0; channel < 3; ++channel)
      {
        light.color[channel] = static_cast<float>(source.color[channel] * strength);
      }
      if (source.kind == ModelLightKind::Spot)
      {
        // glTF's cone: full inside the inner angle, none outside the outer, the cosine's share between squared.
        const double inner = std::cos(static_cast<double>(source.innerConeRadians));
        const double outer = std::cos(static_cast<double>(source.outerConeRadians));
        const double scale = 1.0 / std::max(1.0e-3, inner - outer);
        light.coneScale = static_cast<float>(scale);
        light.coneOffset = static_cast<float>(-outer * scale);
        light.flags |= MESH_LIGHT_SPOT;
      }
      if ((instance.flags & MESH_INSTANCE_MOVES) != 0)
      {
        light.flags |= MESH_LIGHT_MOVES;
      }
      lights.push_back(light);
    }
  }
  return lights;
}

MeshLightAssignment AssignMeshLights(const ModelTable& _table, std::span<MeshInstance> _instances, std::span<const MeshLight> _lights)
{
  MeshLightAssignment assignment;
  std::vector<std::pair<float, std::uint32_t>> met;
  met.reserve(_lights.size());
  assignment.indices.reserve(_instances.size() * std::min<std::size_t>(_lights.size(), MESH_LIGHTS_PER_PART));
  for (MeshInstance& instance : _instances)
  {
    instance.lightFirst = static_cast<std::uint32_t>(assignment.indices.size());
    instance.lightCount = 0;
    if (instance.part >= _table.parts.size() || _table.parts[instance.part].glow)
    {
      continue;
    }
    const MeshBox box = PartBox(instance, _table.parts[instance.part]);
    met.clear();
    for (std::size_t at = 0; at < _lights.size(); ++at)
    {
      const MeshLight& light = _lights[at];
      const float squared = DistanceSquared(light.position, box);
      if (squared > light.reachMeters * light.reachMeters)
      {
        continue;
      }
      const float nearest = std::max(squared, RANK_NEAREST_METERS * RANK_NEAREST_METERS);
      met.emplace_back(Brightest(light.color) / nearest, static_cast<std::uint32_t>(at));
    }
    assignment.mostMet = std::max(assignment.mostMet, static_cast<std::uint32_t>(met.size()));
    if (met.size() > MESH_LIGHTS_PER_PART)
    {
      ++assignment.capped;
    }
    // The strongest first; between two as strong, the earlier light, so that the choice never flickers.
    const std::size_t kept = std::min<std::size_t>(met.size(), MESH_LIGHTS_PER_PART);
    std::partial_sort(met.begin(), met.begin() + static_cast<std::ptrdiff_t>(kept), met.end(), [](const auto& _a, const auto& _b)
                      { return _a.first > _b.first || (_a.first == _b.first && _a.second < _b.second); });
    for (std::size_t at = 0; at < kept; ++at)
    {
      assignment.indices.push_back(met[at].second);
    }
    instance.lightCount = static_cast<std::uint16_t>(kept);
  }
  return assignment;
}

std::uint64_t MeshShadowKey(const MeshLight& _light, std::span<const MeshInstance> _instances, std::span<const ModelPart> _parts)
{
  Hash hash;
  hash.Add(_light.position);
  hash.Add(_light.reachMeters);
  hash.Add(_light.flags & MESH_LIGHT_SPOT);
  if ((_light.flags & MESH_LIGHT_SPOT) != 0)
  {
    hash.Add(_light.direction);
    hash.Add(_light.coneOffset);
    hash.Add(_light.coneScale);
  }
  const bool moves = (_light.flags & MESH_LIGHT_MOVES) != 0;
  for (std::size_t at = 0; at < _instances.size(); ++at)
  {
    const MeshInstance& instance = _instances[at];
    if (instance.part >= _parts.size() || _parts[instance.part].glow || (!moves && (instance.flags & MESH_INSTANCE_MOVES) != 0))
    {
      continue;
    }
    if (!MeshBallMeetsBox(_light.position, _light.reachMeters, PartBox(instance, _parts[instance.part])))
    {
      continue;
    }
    hash.Add(instance.part);
    hash.Add(instance.world);
  }
  return hash.Value();
}

MeshLight MeshLightAt(const MeshLight& _light, const MeshTransform& _frame) noexcept
{
  MeshLight moved = _light;
  moved.position = MeshPointAt(_frame, _light.position);
  moved.direction = Turned(_frame, _light.direction);
  return moved;
}

std::uint32_t MeshShadowViewCount(const MeshLight& _light) noexcept
{
  return (_light.flags & MESH_LIGHT_SPOT) != 0 ? 1 : POINT_VIEWS;
}

ClipTransform MeshShadowView(const MeshLight& _light, std::uint32_t _view) noexcept
{
  const std::array<double, 3> eye = {_light.position[0], _light.position[1], _light.position[2]};
  const double nearMeters = MESH_SHADOW_NEAR_METERS;
  const double farMeters = std::max(static_cast<double>(_light.reachMeters), nearMeters * 2.0);
  if ((_light.flags & MESH_LIGHT_SPOT) != 0)
  {
    const std::array<double, 3> axis = {_light.direction[0], _light.direction[1], _light.direction[2]};
    const std::array<double, 3> up = std::abs(axis[1]) > 0.9 ? std::array<double, 3>{1.0, 0.0, 0.0} : std::array<double, 3>{0.0, 1.0, 0.0};
    const std::array<double, 3> target = {eye[0] + axis[0], eye[1] + axis[1], eye[2] + axis[2]};
    // coneOffset = -cos(outer) x coneScale.
    const double outerCosine = _light.coneScale > 0.0f ? -static_cast<double>(_light.coneOffset) / _light.coneScale : 0.0;
    const double cone = std::clamp(std::acos(std::clamp(outerCosine, -1.0, 1.0)), 0.01, std::numbers::pi / 2.0 - 0.01);
    return MeshLookAt(eye, target, up, cone * 2.0, 1.0, nearMeters, farMeters);
  }
  // The faces of a cube about the light, each with an up that is not its own axis.
  constexpr std::array<std::array<double, 3>, POINT_VIEWS> AXES = {
    {{1.0, 0.0, 0.0}, {-1.0, 0.0, 0.0}, {0.0, 1.0, 0.0}, {0.0, -1.0, 0.0}, {0.0, 0.0, 1.0}, {0.0, 0.0, -1.0}}};
  constexpr std::array<std::array<double, 3>, POINT_VIEWS> UPS = {
    {{0.0, 1.0, 0.0}, {0.0, 1.0, 0.0}, {0.0, 0.0, -1.0}, {0.0, 0.0, 1.0}, {0.0, 1.0, 0.0}, {0.0, 1.0, 0.0}}};
  const std::size_t face = std::min<std::size_t>(_view, POINT_VIEWS - 1);
  const std::array<double, 3> target = {eye[0] + AXES[face][0], eye[1] + AXES[face][1], eye[2] + AXES[face][2]};
  // A quarter turn's face, widened so that MESH_SHADOW_GUARD_TEXELS texels on each side lie outside it.
  const double half = 1.0 / (1.0 - 2.0 * static_cast<double>(MESH_SHADOW_GUARD_TEXELS) / static_cast<double>(MESH_SHADOW_SIZE));
  return MeshLookAt(eye, target, UPS[face], 2.0 * std::atan(half), 1.0, nearMeters, farMeters);
}

void MeshShadowCache::Resize(std::uint32_t _slices)
{
  m_maps.clear();
  m_taken.assign(_slices, false);
}

void MeshShadowCache::Invalidate() noexcept
{
  for (const Map& map : m_maps)
  {
    Free(map);
  }
  m_maps.clear();
}

void MeshShadowCache::Free(const Map& _map) noexcept
{
  const std::uint32_t count = _map.spot ? 1 : POINT_VIEWS;
  for (std::uint32_t at = 0; at < count && _map.slice + at < m_taken.size(); ++at)
  {
    m_taken[_map.slice + at] = false;
  }
}

std::optional<std::uint32_t> MeshShadowCache::Take(bool _spot)
{
  const auto slices = static_cast<std::uint32_t>(m_taken.size());
  if (_spot)
  {
    // A spot takes the highest free slice, so that the point lights' runs of six keep the low end whole.
    for (std::uint32_t at = slices; at-- > 0;)
    {
      if (!m_taken[at])
      {
        m_taken[at] = true;
        return at;
      }
    }
    return std::nullopt;
  }
  for (std::uint32_t first = 0; first + POINT_VIEWS <= slices; first += POINT_VIEWS)
  {
    bool free = true;
    for (std::uint32_t at = first; at < first + POINT_VIEWS && free; ++at)
    {
      free = !m_taken[at];
    }
    if (free)
    {
      for (std::uint32_t at = first; at < first + POINT_VIEWS; ++at)
      {
        m_taken[at] = true;
      }
      return first;
    }
  }
  return std::nullopt;
}

MeshShadowCache::Placement MeshShadowCache::Place(std::span<const std::uint64_t> _keys, std::span<const MeshLight> _lights)
{
  ++m_placement;
  Placement placement;
  const std::size_t count = std::min(_keys.size(), _lights.size());
  std::vector<bool> spot(count, false);
  for (std::size_t light = 0; light < count; ++light)
  {
    spot[light] = (_lights[light].flags & MESH_LIGHT_SPOT) != 0;
  }
  const auto isSpot = [&spot](std::size_t _at) { return static_cast<bool>(spot[_at]); };
  placement.slices.assign(count, MESH_NO_SHADOW);
  std::uint32_t spots = 0;
  std::uint32_t points = 0;
  // A key already made keeps its map: two lights with one key share it, as their maps would be the same.
  for (std::size_t light = 0; light < count; ++light)
  {
    (isSpot(light) ? spots : points) += 1;
    for (Map& map : m_maps)
    {
      if (map.key == _keys[light] && map.spot == isSpot(light))
      {
        map.used = m_placement;
        placement.slices[light] = map.slice;
        break;
      }
    }
  }
  placement.slicesWanted = points * POINT_VIEWS + spots;
  placement.made.reserve(count);
  m_maps.reserve(m_maps.size() + count);
  for (std::size_t light = 0; light < count; ++light)
  {
    if (placement.slices[light] != MESH_NO_SHADOW)
    {
      continue;
    }
    // A key made by a light before it in this placement shares that light's map.
    bool shared = false;
    for (const Map& map : m_maps)
    {
      if (map.used == m_placement && map.key == _keys[light] && map.spot == isSpot(light))
      {
        placement.slices[light] = map.slice;
        shared = true;
        break;
      }
    }
    if (shared)
    {
      continue;
    }
    std::optional<std::uint32_t> slice = Take(isSpot(light));
    while (!slice.has_value())
    {
      // The map longest unused that this placement does not need goes.
      auto oldest = m_maps.end();
      for (auto map = m_maps.begin(); map != m_maps.end(); ++map)
      {
        if (map->used != m_placement && (oldest == m_maps.end() || map->used < oldest->used))
        {
          oldest = map;
        }
      }
      if (oldest == m_maps.end())
      {
        break;
      }
      Free(*oldest);
      m_maps.erase(oldest);
      slice = Take(isSpot(light));
    }
    if (!slice.has_value())
    {
      ++placement.faults;
      continue;
    }
    m_maps.push_back({_keys[light], *slice, isSpot(light), m_placement});
    placement.slices[light] = *slice;
    placement.made.push_back(light);
  }
  return placement;
}

} // namespace NeuronClient
