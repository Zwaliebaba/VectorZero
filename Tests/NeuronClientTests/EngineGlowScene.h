#pragma once

#include "DrawList.h"
#include "MeshView.h"

#include <array>
#include <cstdint>
#include <numbers>

// The engine's glow alone (C-46), which MeshParityTests draws on WARP and Tools/ScreenPreview's engine-face and
// engine-plume scenarios draw in the preview, so that the two are compared on the same numbers: the core's exit face,
// Exhaust.glb, at 1,404 K, where its middle, its rim and its seams differ in every channel, seen from 5 m and 20 degrees
// off its axis; and its plume, Plume.glb, at the burn's strength, seen whole from the side and a little ahead. Both
// stand in their own frame, the bell's exit at the origin and +Z downstream. Without Windows.
namespace EngineGlow
{

inline constexpr std::uint32_t WIDTH_PIXELS = 480;
inline constexpr std::uint32_t HEIGHT_PIXELS = 300;

enum class Picture
{
  Face,
  Plume,
};

[[nodiscard]] inline NeuronClient::MeshScene Scene(Picture _picture) noexcept
{
  const bool face = _picture == Picture::Face;
  // The face stands 3.465 m up the bell from its exit, at the back of the chamber behind the throat (D366).
  const std::array<double, 3> eye = face ? std::array<double, 3>{1.71, 0.0, 1.833} : std::array<double, 3>{45.0, 14.0, 8.0};
  const std::array<double, 3> target = face ? std::array<double, 3>{0.0, 0.0, -3.465} : std::array<double, 3>{0.0, 0.0, 22.0};
  NeuronClient::MeshScene scene;
  scene.clip =
    NeuronClient::MeshLookAt(eye, target, {0.0, 1.0, 0.0}, (face ? 20.0 : 60.0) * std::numbers::pi / 180.0,
                             static_cast<double>(WIDTH_PIXELS) / static_cast<double>(HEIGHT_PIXELS), face ? 1.0 : 5.0, face ? 20.0 : 200.0);
  scene.starToward = {0.0f, 1.0f, 0.0f, 0.0f};
  scene.starColor = {1.0f, 0.9114f, 0.7874f, 0.0f};
  scene.eye = {static_cast<float>(eye[0]), static_cast<float>(eye[1]), static_cast<float>(eye[2]), 0.0f};
  return scene;
}

/// The picture's one part, which is _part of the table it is drawn from: the face at 0.52 of the core's 2,700 K, or the
/// plume at the burn's strength.
[[nodiscard]] inline NeuronClient::MeshInstance Instance(Picture _picture, std::uint32_t _part) noexcept
{
  const bool face = _picture == Picture::Face;
  NeuronClient::MeshInstance instance;
  instance.part = _part;
  instance.lamp = face ? 0.52f : 1.0f;
  instance.flags = face ? NeuronClient::MESH_INSTANCE_HOT : NeuronClient::MESH_INSTANCE_PLUME;
  return instance;
}

} // namespace EngineGlow
