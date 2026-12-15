#pragma once

#include <array>
#include <cstdint>

namespace NeuronClient
{

// The arithmetic of the mesh pipeline's views (ADR-072), with no Windows in it. Space is the baked table's:
// metres, right-handed, +Y up. A transform is rows, and a point is turned by taking each row's dot product with
// (x, y, z, 1), which is how Shader/MeshVS.hlsl reads it: nothing here depends on how a matrix is stored.

/// Where a part stands in the world: three rows of four.
using MeshTransform = std::array<float, 12>;
/// The world to clip space, x and y from -1 to 1 and depth from 0 at the near plane to 1 at the far: four rows of four.
using ClipTransform = std::array<float, 16>;

inline constexpr MeshTransform MESH_IDENTITY = {1.0f, 0.0f, 0.0f, 0.0f, 0.0f, 1.0f, 0.0f, 0.0f, 0.0f, 0.0f, 1.0f, 0.0f};

enum class MeshAxis : std::uint8_t
{
  X,
  Y,
  Z
};

/// A move by (_x, _y, _z) metres.
[[nodiscard]] MeshTransform MeshMoved(float _xMeters, float _yMeters, float _zMeters) noexcept;

/// A turn about _axis through the origin, counter-clockwise seen from the axis's positive end (the right hand's).
[[nodiscard]] MeshTransform MeshTurned(MeshAxis _axis, double _radians) noexcept;

/// A stretch by a factor along each axis, about the origin. A part so stretched no longer turns its normals as it
/// turns its points; the vertex shader carries them by the inverse transpose, so any of these transforms may be used.
[[nodiscard]] MeshTransform MeshStretched(float _x, float _y, float _z) noexcept;

/// _second done after _first.
[[nodiscard]] MeshTransform MeshThen(const MeshTransform& _first, const MeshTransform& _second) noexcept;

/// Where _transform puts the point _point.
[[nodiscard]] std::array<float, 3> MeshPointAt(const MeshTransform& _transform, const std::array<float, 3>& _point) noexcept;

/// A camera at _eye looking at _target with _up upward, seeing _fieldOfViewRadians from top to bottom of a view
/// _aspect times as wide as it is tall, and from _nearMeters to _farMeters in front of it.
[[nodiscard]] ClipTransform MeshLookAt(const std::array<double, 3>& _eye, const std::array<double, 3>& _target,
                                       const std::array<double, 3>& _up, double _fieldOfViewRadians, double _aspect, double _nearMeters,
                                       double _farMeters) noexcept;

/// Where _clip puts the world point _point: x, y and depth after the divide, and w, which is the distance in front
/// of the camera. A point behind the camera has a w of zero or less, and its other three mean nothing.
[[nodiscard]] std::array<float, 4> MeshClipAt(const ClipTransform& _clip, const std::array<float, 3>& _point) noexcept;

} // namespace NeuronClient
