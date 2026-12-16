#include "pch.h"

#include "MeshStarShadow.h"

#include <algorithm>
#include <bit>
#include <cmath>

namespace NeuronClient
{

namespace
{

constexpr std::uint64_t FNV_BASIS = 14'695'981'039'346'656'037ull;
constexpr std::uint64_t FNV_PRIME = 1'099'511'628'211ull;
constexpr std::size_t CORNERS = 8;
constexpr float DEPTH_LEVELS = 65535.0f;

template <typename T> void Mix(std::uint64_t& _hash, const T& _value) noexcept
{
  const auto bytes = std::bit_cast<std::array<unsigned char, sizeof(T)>>(_value);
  for (const unsigned char byte : bytes)
  {
    _hash = (_hash ^ byte) * FNV_PRIME;
  }
}

[[nodiscard]] float Dot(const std::array<float, 3>& _a, const std::array<float, 3>& _b) noexcept
{
  return _a[0] * _b[0] + _a[1] * _b[1] + _a[2] * _b[2];
}

[[nodiscard]] std::array<float, 3> Unit(const std::array<float, 3>& _value) noexcept
{
  const float length = std::sqrt(Dot(_value, _value));
  return length > 0.0f ? std::array<float, 3>{_value[0] / length, _value[1] / length, _value[2] / length}
                       : std::array<float, 3>{0.0f, 1.0f, 0.0f};
}

[[nodiscard]] std::array<float, 3> Cross(const std::array<float, 3>& _a, const std::array<float, 3>& _b) noexcept
{
  return {_a[1] * _b[2] - _a[2] * _b[1], _a[2] * _b[0] - _a[0] * _b[2], _a[0] * _b[1] - _a[1] * _b[0]};
}

/// The map's depth at texel (_x, _y), 0 to 1, as the GPU reads its 16 bits; outside it, the far end.
[[nodiscard]] float DepthAt(const MeshStarMap& _map, int _x, int _y) noexcept
{
  const int size = static_cast<int>(_map.size);
  if (_x < 0 || _y < 0 || _x >= size || _y >= size)
  {
    return 1.0f;
  }
  return static_cast<float>(_map.depth[static_cast<std::size_t>(_y) * _map.size + static_cast<std::size_t>(_x)]) / DEPTH_LEVELS;
}

/// SampleCmpLevelZero with the comparison sampler s0: each of the four texels round (_u, _v) lit where _reference is no
/// farther than it, outside the map lit, filtered between them.
[[nodiscard]] float Compare(const MeshStarMap& _map, float _u, float _v, float _reference) noexcept
{
  const float x = _u * static_cast<float>(_map.size) - 0.5f;
  const float y = _v * static_cast<float>(_map.size) - 0.5f;
  const float x0 = std::floor(x);
  const float y0 = std::floor(y);
  const float fx = x - x0;
  const float fy = y - y0;
  const auto lit = [&](int _dx, int _dy)
  { return _reference <= DepthAt(_map, static_cast<int>(x0) + _dx, static_cast<int>(y0) + _dy) ? 1.0f : 0.0f; };
  return (lit(0, 0) * (1.0f - fx) + lit(1, 0) * fx) * (1.0f - fy) + (lit(0, 1) * (1.0f - fx) + lit(1, 1) * fx) * fy;
}

} // namespace

std::array<float, 3> MeshStarInStation(const std::array<float, 4>& _worldToward, const MeshTransform& _frame) noexcept
{
  // The frame's turn is orthonormal: its transpose undoes it.
  std::array<float, 3> local = {};
  for (std::size_t column = 0; column < 3; ++column)
  {
    local[column] = _frame[column] * _worldToward[0] + _frame[4 + column] * _worldToward[1] + _frame[8 + column] * _worldToward[2];
  }
  return Unit(local);
}

MeshStarView MeshStarShadowView(const std::array<float, 3>& _towardStar, std::span<const MeshInstance> _instances,
                                std::span<const ModelPart> _parts) noexcept
{
  // The view's axes: depth along the light, away from the star; across, any two at right angles to it.
  const std::array<float, 3> toward = Unit(_towardStar);
  const std::array<float, 3> helper =
    std::abs(toward[1]) < 0.9f ? std::array<float, 3>{0.0f, 1.0f, 0.0f} : std::array<float, 3>{1.0f, 0.0f, 0.0f};
  const std::array<float, 3> right = Unit(Cross(helper, toward));
  const std::array<float, 3> up = Cross(toward, right);
  std::array<float, 3> low = {};
  std::array<float, 3> high = {};
  bool any = false;
  for (const MeshInstance& instance : _instances)
  {
    if (instance.part >= _parts.size() || _parts[instance.part].glow || (instance.flags & MESH_INSTANCE_MOVES) != 0)
    {
      continue;
    }
    const ModelPart& part = _parts[instance.part];
    for (std::size_t corner = 0; corner < CORNERS; ++corner)
    {
      const std::array<float, 3> local = {(corner & 1u) != 0 ? part.boundsMax[0] : part.boundsMin[0],
                                          (corner & 2u) != 0 ? part.boundsMax[1] : part.boundsMin[1],
                                          (corner & 4u) != 0 ? part.boundsMax[2] : part.boundsMin[2]};
      const std::array<float, 3> at = MeshPointAt(instance.world, local);
      const std::array<float, 3> seen = {Dot(at, right), Dot(at, up), Dot(at, toward)};
      for (std::size_t axis = 0; axis < 3; ++axis)
      {
        low[axis] = any ? std::min(low[axis], seen[axis]) : seen[axis];
        high[axis] = any ? std::max(high[axis], seen[axis]) : seen[axis];
      }
      any = true;
    }
  }
  MeshStarView view;
  if (!any)
  {
    return view;
  }
  for (std::size_t axis = 0; axis < 3; ++axis)
  {
    low[axis] -= MESH_STAR_FIT_MARGIN_METERS;
    high[axis] += MESH_STAR_FIT_MARGIN_METERS;
  }
  const float width = high[0] - low[0];
  const float height = high[1] - low[1];
  const float depth = high[2] - low[2];
  // x = 2 (p . right - low) / width - 1, y the same along up, and depth = (high - p . toward) / depth: 0 nearest the star.
  view.clip = {2.0f * right[0] / width,
               2.0f * right[1] / width,
               2.0f * right[2] / width,
               -(high[0] + low[0]) / width,
               2.0f * up[0] / height,
               2.0f * up[1] / height,
               2.0f * up[2] / height,
               -(high[1] + low[1]) / height,
               -toward[0] / depth,
               -toward[1] / depth,
               -toward[2] / depth,
               high[2] / depth,
               0.0f,
               0.0f,
               0.0f,
               1.0f};
  view.texelMeters = {width / static_cast<float>(MESH_STAR_SHADOW_SIZE), height / static_cast<float>(MESH_STAR_SHADOW_SIZE)};
  view.depthMeters = depth;
  view.valid = true;
  return view;
}

std::uint64_t MeshStarShadowKey(const std::array<float, 3>& _towardStar, std::span<const MeshInstance> _instances,
                                std::span<const ModelPart> _parts)
{
  std::uint64_t hash = FNV_BASIS;
  Mix(hash, _towardStar);
  for (const MeshInstance& instance : _instances)
  {
    if (instance.part >= _parts.size() || _parts[instance.part].glow)
    {
      continue;
    }
    Mix(hash, instance.part);
    Mix(hash, instance.world);
    Mix(hash, static_cast<std::uint16_t>(instance.flags & MESH_INSTANCE_MOVES));
  }
  return hash;
}

float MeshStarPenumbraMeters(float _distanceMeters) noexcept
{
  return std::max(0.0f, _distanceMeters) * MESH_STAR_PENUMBRA_PER_METER;
}

float MeshStarVisibility(const MeshStarMap& _map, const std::array<float, 3>& _point, const std::array<float, 3>& _faceNormal) noexcept
{
  const MeshStarView& view = _map.view;
  if (!view.valid || _map.size == 0)
  {
    return 1.0f;
  }
  const float size = static_cast<float>(_map.size);
  const float texel = std::max(view.texelMeters[0], view.texelMeters[1]);
  const float out = texel * MESH_STAR_NORMAL_OFFSET_TEXELS;
  const std::array<float, 3> at = {_point[0] + _faceNormal[0] * out, _point[1] + _faceNormal[1] * out, _point[2] + _faceNormal[2] * out};
  const std::array<float, 4> clip = MeshClipAt(view.clip, at);
  if (std::abs(clip[0]) > 1.0f || std::abs(clip[1]) > 1.0f)
  {
    return 1.0f;
  }
  const float u = clip[0] * 0.5f + 0.5f;
  const float v = 0.5f - clip[1] * 0.5f;
  const float reference = clip[2] - MESH_STAR_BIAS_METERS / view.depthMeters;
  // The casters: nine depths across the widest penumbra this point could have, from a caster at the map's near end.
  const float reach = 0.5f * MeshStarPenumbraMeters(std::max(reference, 0.0f) * view.depthMeters);
  const float stepU = std::max(1.0f, reach / view.texelMeters[0]);
  const float stepV = std::max(1.0f, reach / view.texelMeters[1]);
  float nearer = 0.0f;
  int casters = 0;
  for (int dy = -1; dy <= 1; ++dy)
  {
    for (int dx = -1; dx <= 1; ++dx)
    {
      const float depth = DepthAt(_map, static_cast<int>(std::floor(u * size + static_cast<float>(dx) * stepU)),
                                  static_cast<int>(std::floor(v * size + static_cast<float>(dy) * stepV)));
      if (depth < reference)
      {
        nearer += depth;
        ++casters;
      }
    }
  }
  if (casters == 0)
  {
    return 1.0f;
  }
  // The penumbra's half width, from the casters' mean depth, in texels along u and v, never less than one.
  const float half = 0.5f * MeshStarPenumbraMeters((reference - nearer / static_cast<float>(casters)) * view.depthMeters);
  const float spreadU = std::max(1.0f, half / view.texelMeters[0]);
  const float spreadV = std::max(1.0f, half / view.texelMeters[1]);
  const int steps = std::clamp(static_cast<int>(std::ceil(std::max(spreadU, spreadV))), 1, MESH_STAR_KERNEL_MOST_STEPS);
  float lit = 0.0f;
  for (int dy = -steps; dy <= steps; ++dy)
  {
    for (int dx = -steps; dx <= steps; ++dx)
    {
      const float offsetU = static_cast<float>(dx) * spreadU / static_cast<float>(steps) / size;
      const float offsetV = static_cast<float>(dy) * spreadV / static_cast<float>(steps) / size;
      lit += Compare(_map, u + offsetU, v + offsetV, reference);
    }
  }
  const int side = 2 * steps + 1;
  return lit / static_cast<float>(side * side);
}

} // namespace NeuronClient
