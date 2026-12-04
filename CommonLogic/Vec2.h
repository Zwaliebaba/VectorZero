#pragma once

#include <cmath>

namespace CommonLogic
{

/// A position or a displacement in the plane of the system, in metres (D28, ADR-004). A double
/// resolves about 3 cm at 1,000 AU; the renderer subtracts the camera before it narrows to float.
struct Vec2
{
  double x = 0.0;
  double y = 0.0;

  [[nodiscard]] double Length() const noexcept
  {
    return std::hypot(x, y);
  }

  [[nodiscard]] friend constexpr Vec2 operator+(Vec2 _a, Vec2 _b) noexcept
  {
    return {_a.x + _b.x, _a.y + _b.y};
  }
  [[nodiscard]] friend constexpr Vec2 operator-(Vec2 _a, Vec2 _b) noexcept
  {
    return {_a.x - _b.x, _a.y - _b.y};
  }
  [[nodiscard]] friend constexpr Vec2 operator*(Vec2 _a, double _scale) noexcept
  {
    return {_a.x * _scale, _a.y * _scale};
  }
  [[nodiscard]] friend constexpr Vec2 operator*(double _scale, Vec2 _a) noexcept
  {
    return {_a.x * _scale, _a.y * _scale};
  }
  [[nodiscard]] friend constexpr bool operator==(const Vec2&, const Vec2&) noexcept = default;
};

[[nodiscard]] inline double Distance(Vec2 _a, Vec2 _b) noexcept
{
  return (_a - _b).Length();
}

} // namespace CommonLogic
