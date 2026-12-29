#include "pch.h"

#include "TerrainView.h"

#include <algorithm>
#include <cstddef>

namespace NeuronClient
{

namespace
{

// The farthest ground the map holds: past the horizon, with the tops of what stands beyond it.
constexpr float FAR_Y = 8.2f;
constexpr float NEAR_GROUND = 0.2f;  // the ground in the foreground is no higher than this
constexpr float NEAR_VALLEY = 0.15f; // nor lower than this below z = 0
constexpr float NEAR_MARGIN = 0.05f;
constexpr float SIDE_MARGIN = 0.12f;
constexpr float WIDENING_MARGIN = 1.02f;

[[nodiscard]] float Dot(const std::array<float, 3>& _a, const std::array<float, 3>& _b) noexcept
{
  return _a[0] * _b[0] + _a[1] * _b[1] + _a[2] * _b[2];
}

} // namespace

TerrainMap TerrainMapFor(const TerrainView& _view, std::uint32_t _widthPixels, std::uint32_t _heightPixels) noexcept
{
  // The nearest ground: under the ray through the middle of the bottom edge.
  const float below = static_cast<float>(_heightPixels) - _view.axisPixels[1];
  const float alongY = _view.forward[1] * _view.focalPixels - _view.up[1] * below;
  const float alongZ = _view.forward[2] * _view.focalPixels - _view.up[2] * below;
  const float nearY = _view.eye[1] + alongY * (_view.eye[2] - NEAR_GROUND) / std::max(-alongZ, 1.0e-3f) - NEAR_MARGIN;
  // And as wide as the wider side of the view is at each distance.
  const float side = std::max(_view.axisPixels[0], static_cast<float>(_widthPixels) - _view.axisPixels[0]) / _view.focalPixels;
  const float depth = _view.forward[1] * (nearY - _view.eye[1]) + _view.forward[2] * (-NEAR_VALLEY - _view.eye[2]);
  return {.nearY = nearY,
          .lengthY = std::max(1.0f, FAR_Y - nearY),
          .halfWidth = side * depth + SIDE_MARGIN,
          .widening = side * _view.forward[1] * WIDENING_MARGIN};
}

float TerrainFall(const TerrainView& _view, float _x, float _y) noexcept
{
  return (_x * _x + _y * _y) / (2.0f * _view.bodyRadius);
}

std::array<float, 2> TerrainPixelAt(const TerrainView& _view, float _x, float _y, float _rise) noexcept
{
  const std::array<float, 3> from = {_x - _view.eye[0], _y - _view.eye[1], _rise - TerrainFall(_view, _x, _y) - _view.eye[2]};
  const float scale = _view.focalPixels / Dot(_view.forward, from);
  return {_view.axisPixels[0] + scale * Dot(_view.right, from), _view.axisPixels[1] - scale * Dot(_view.up, from)};
}

ClipTransform TerrainClip(const TerrainView& _view, const TerrainArea& _area, float _frameWidthPixels, float _frameHeightPixels,
                          float _metersPerLength, float _nearMeters, float _farMeters) noexcept
{
  // A direction of the patch, and its product with a point of the world, whose y is the patch's z and whose z is its -y.
  using Row = std::array<float, 4>;
  const auto along = [&](const std::array<float, 3>& _way)
  { return Row{_way[0], _way[2], -_way[1], -Dot(_way, _view.eye) * _metersPerLength}; };
  const Row right = along(_view.right);
  const Row up = along(_view.up);
  const Row forward = along(_view.forward);
  const float axisX = static_cast<float>(_area.left) + _view.axisPixels[0];
  const float axisY = static_cast<float>(_area.top) + _view.axisPixels[1];
  const float wide = 2.0f * _view.focalPixels / _frameWidthPixels;
  const float tall = 2.0f * _view.focalPixels / _frameHeightPixels;
  const float offX = 2.0f * axisX / _frameWidthPixels - 1.0f;
  const float offY = 1.0f - 2.0f * axisY / _frameHeightPixels;
  const float depth = _farMeters / (_farMeters - _nearMeters);
  ClipTransform clip = {};
  for (std::size_t column = 0; column < 4; ++column)
  {
    clip[column] = wide * right[column] + offX * forward[column];
    clip[4 + column] = tall * up[column] + offY * forward[column];
    clip[8 + column] = depth * forward[column];
    clip[12 + column] = forward[column];
  }
  clip[11] -= depth * _nearMeters;
  return clip;
}

} // namespace NeuronClient
