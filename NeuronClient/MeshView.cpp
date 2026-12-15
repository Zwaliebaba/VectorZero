#include "pch.h"

#include "MeshView.h"

#include <cmath>
#include <cstddef>

namespace NeuronClient
{

namespace
{

using Vector = std::array<double, 3>;

[[nodiscard]] Vector Minus(const Vector& _a, const Vector& _b) noexcept
{
  return {_a[0] - _b[0], _a[1] - _b[1], _a[2] - _b[2]};
}

[[nodiscard]] double Dot(const Vector& _a, const Vector& _b) noexcept
{
  return _a[0] * _b[0] + _a[1] * _b[1] + _a[2] * _b[2];
}

[[nodiscard]] Vector Cross(const Vector& _a, const Vector& _b) noexcept
{
  return {_a[1] * _b[2] - _a[2] * _b[1], _a[2] * _b[0] - _a[0] * _b[2], _a[0] * _b[1] - _a[1] * _b[0]};
}

[[nodiscard]] Vector Unit(const Vector& _a) noexcept
{
  const double length = std::sqrt(Dot(_a, _a));
  return length > 0.0 ? Vector{_a[0] / length, _a[1] / length, _a[2] / length} : Vector{0.0, 0.0, 0.0};
}

} // namespace

MeshTransform MeshMoved(float _xMeters, float _yMeters, float _zMeters) noexcept
{
  MeshTransform moved = MESH_IDENTITY;
  moved[3] = _xMeters;
  moved[7] = _yMeters;
  moved[11] = _zMeters;
  return moved;
}

MeshTransform MeshStretched(float _x, float _y, float _z) noexcept
{
  MeshTransform stretched = MESH_IDENTITY;
  stretched[0] = _x;
  stretched[5] = _y;
  stretched[10] = _z;
  return stretched;
}

MeshTransform MeshTurned(MeshAxis _axis, double _radians) noexcept
{
  const float cosine = static_cast<float>(std::cos(_radians));
  const float sine = static_cast<float>(std::sin(_radians));
  switch (_axis)
  {
  case MeshAxis::X:
    return {1.0f, 0.0f, 0.0f, 0.0f, 0.0f, cosine, -sine, 0.0f, 0.0f, sine, cosine, 0.0f};
  case MeshAxis::Y:
    return {cosine, 0.0f, sine, 0.0f, 0.0f, 1.0f, 0.0f, 0.0f, -sine, 0.0f, cosine, 0.0f};
  default:
    return {cosine, -sine, 0.0f, 0.0f, sine, cosine, 0.0f, 0.0f, 0.0f, 0.0f, 1.0f, 0.0f};
  }
}

MeshTransform MeshThen(const MeshTransform& _first, const MeshTransform& _second) noexcept
{
  MeshTransform both = {};
  for (std::size_t row = 0; row < 3; ++row)
  {
    for (std::size_t column = 0; column < 4; ++column)
    {
      float sum = column == 3 ? _second[row * 4 + 3] : 0.0f;
      for (std::size_t inner = 0; inner < 3; ++inner)
      {
        sum += _second[row * 4 + inner] * _first[inner * 4 + column];
      }
      both[row * 4 + column] = sum;
    }
  }
  return both;
}

std::array<float, 3> MeshPointAt(const MeshTransform& _transform, const std::array<float, 3>& _point) noexcept
{
  std::array<float, 3> at = {};
  for (std::size_t row = 0; row < 3; ++row)
  {
    at[row] =
      _transform[row * 4] * _point[0] + _transform[row * 4 + 1] * _point[1] + _transform[row * 4 + 2] * _point[2] + _transform[row * 4 + 3];
  }
  return at;
}

ClipTransform MeshLookAt(const std::array<double, 3>& _eye, const std::array<double, 3>& _target, const std::array<double, 3>& _up,
                         double _fieldOfViewRadians, double _aspect, double _nearMeters, double _farMeters) noexcept
{
  // The camera's frame in the world: it looks along forward, with right to its right and above over its head.
  const Vector forward = Unit(Minus(_target, _eye));
  const Vector right = Unit(Cross(forward, _up));
  const Vector above = Cross(right, forward);

  const double focal = 1.0 / std::tan(_fieldOfViewRadians * 0.5);
  const double across = focal / _aspect;
  // Depth is 0 at the near plane and 1 at the far, as Direct3D has it; w is the distance in front of the camera.
  const double depthScale = _farMeters / (_farMeters - _nearMeters);
  const double depthOffset = -_nearMeters * depthScale;

  const double rightEye = Dot(right, _eye);
  const double aboveEye = Dot(above, _eye);
  const double forwardEye = Dot(forward, _eye);

  const std::array<double, 16> rows = {
    right[0] * across,
    right[1] * across,
    right[2] * across,
    -rightEye * across,
    above[0] * focal,
    above[1] * focal,
    above[2] * focal,
    -aboveEye * focal,
    forward[0] * depthScale,
    forward[1] * depthScale,
    forward[2] * depthScale,
    -forwardEye * depthScale + depthOffset,
    forward[0],
    forward[1],
    forward[2],
    -forwardEye,
  };
  ClipTransform clip = {};
  for (std::size_t index = 0; index < rows.size(); ++index)
  {
    clip[index] = static_cast<float>(rows[index]);
  }
  return clip;
}

std::array<float, 4> MeshClipAt(const ClipTransform& _clip, const std::array<float, 3>& _point) noexcept
{
  std::array<float, 4> at = {};
  for (std::size_t row = 0; row < 4; ++row)
  {
    at[row] = _clip[row * 4] * _point[0] + _clip[row * 4 + 1] * _point[1] + _clip[row * 4 + 2] * _point[2] + _clip[row * 4 + 3];
  }
  if (at[3] > 0.0f)
  {
    at[0] /= at[3];
    at[1] /= at[3];
    at[2] /= at[3];
  }
  return at;
}

} // namespace NeuronClient
