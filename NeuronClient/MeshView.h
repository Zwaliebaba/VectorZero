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

/// The flag of MeshInstance::flags for a part that moves against the station, such as the seat's ship in the arrival: it
/// casts no shadow from the lights that stand still, and its own lights' maps are made every frame (ADR-078).
inline constexpr std::uint32_t MESH_INSTANCE_MOVES = 1u;
/// The flags of MeshInstance::flags for an engine's exhaust, a part of the glow material drawn by Shader/MeshGlowPS.hlsl
/// as light added (C-36), in the exhaust's own frame: its origin the middle of the bell's exit, its +Z downstream. The
/// plume's draws the plume and the gas inside the bell, its lamp the engine's thrust, 0 to 1; the bell's draws the bell's
/// hot metal, its lamp the bell's temperature against its temperature at full thrust. Neither is drawn as the Shield's is.
inline constexpr std::uint32_t MESH_INSTANCE_PLUME = 2u;
inline constexpr std::uint32_t MESH_INSTANCE_HOT_BELL = 4u;

/// One part drawn by the mesh pipeline, as Shader/MeshVS.hlsl and MeshPS.hlsl read it: its layout is theirs.
struct MeshInstance
{
  MeshTransform world = MESH_IDENTITY; // where the part stands
  float lamp = 0.0f;                   // how far its lamps are lit: 0 dark, 1 lit
  std::uint32_t part = 0;              // which part, as an index into the model table's parts; not read by the shaders
  std::uint32_t lightFirst = 0;        // its lights: a run of its pass's light indices (MeshLights.h, AssignMeshLights)
  std::uint16_t lightCount = 0;        // how many, at most MESH_LIGHTS_PER_PART
  std::uint16_t flags = 0;             // MESH_INSTANCE_MOVES, read by no shader; MESH_INSTANCE_PLUME and _HOT_BELL, by the glow's
};
static_assert(sizeof(MeshInstance) == 64, "MeshInstance is sent to MeshVS.hlsl and MeshPS.hlsl as 16 root constants");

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
