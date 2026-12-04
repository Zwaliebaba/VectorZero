#pragma once

#include <algorithm>
#include <cmath>

namespace NeuronClient
{

/// A position on the screen, in pixels from the top left of the client area.
struct Point
{
  float x = 0.0f;
  float y = 0.0f;

  [[nodiscard]] friend constexpr bool operator==(const Point&, const Point&) noexcept = default;
};

struct Size
{
  float width = 0.0f;
  float height = 0.0f;

  [[nodiscard]] friend constexpr bool operator==(const Size&, const Size&) noexcept = default;
};

/// An axis-aligned rectangle in pixels. Its left and top edges are inside it; its right and bottom
/// edges are not.
struct Rect
{
  float left = 0.0f;
  float top = 0.0f;
  float right = 0.0f;
  float bottom = 0.0f;

  [[nodiscard]] static constexpr Rect At(Point _origin, Size _size) noexcept
  {
    return {_origin.x, _origin.y, _origin.x + _size.width, _origin.y + _size.height};
  }

  [[nodiscard]] constexpr float Width() const noexcept
  {
    return right - left;
  }
  [[nodiscard]] constexpr float Height() const noexcept
  {
    return bottom - top;
  }
  [[nodiscard]] constexpr Point Center() const noexcept
  {
    return {(left + right) * 0.5f, (top + bottom) * 0.5f};
  }
  [[nodiscard]] constexpr bool Contains(Point _point) const noexcept
  {
    return _point.x >= left && _point.x < right && _point.y >= top && _point.y < bottom;
  }

  /// The same rectangle grown by _pixels on every side; a negative value shrinks it.
  [[nodiscard]] constexpr Rect Inflated(float _pixels) const noexcept
  {
    return {left - _pixels, top - _pixels, right + _pixels, bottom + _pixels};
  }

  [[nodiscard]] friend constexpr bool operator==(const Rect&, const Rect&) noexcept = default;
};

/// How far _point lies outside _rect: zero inside it.
[[nodiscard]] inline float DistanceTo(const Rect& _rect, Point _point) noexcept
{
  const float dx = std::max({_rect.left - _point.x, 0.0f, _point.x - _rect.right});
  const float dy = std::max({_rect.top - _point.y, 0.0f, _point.y - _rect.bottom});
  return std::sqrt(dx * dx + dy * dy);
}

[[nodiscard]] inline float Distance(Point _a, Point _b) noexcept
{
  return std::hypot(_b.x - _a.x, _b.y - _a.y);
}

} // namespace NeuronClient
