#pragma once

#include "DrawList.h"
#include "MeshView.h"
#include "ModelTable.h"

#include <array>
#include <cmath>
#include <cstdint>
#include <numbers>

// The textured slab's scene (ADR-079), which MeshParityTests draws on WARP and Tools/ScreenPreview's textured-slab
// scenario draws in the preview, so that the two are compared on the same numbers: the slab of
// Tools/StationModels/MakeTexturedSlab.py at the origin, its lamps lit, seen from 32 degrees round and 24 up, under the
// low star of Design/Mockups/Station/Textured.png, 70 degrees round and 14 up, with a little light on every face and no
// fill; with its lit rooms where that is asked for, so that the look is compared too (ADR-072), and with its
// wear (D455). Without Windows.
namespace TexturedSlab
{

inline constexpr std::uint32_t WIDTH_PIXELS = 480;
inline constexpr std::uint32_t HEIGHT_PIXELS = 300;

/// The unit vector from the origin toward _azimuthDegrees round from +Z toward +X and _elevationDegrees up.
[[nodiscard]] inline std::array<double, 3> Toward(double _azimuthDegrees, double _elevationDegrees) noexcept
{
  const double azimuth = _azimuthDegrees * std::numbers::pi / 180.0;
  const double elevation = _elevationDegrees * std::numbers::pi / 180.0;
  return {std::sin(azimuth) * std::cos(elevation), std::sin(elevation), std::cos(azimuth) * std::cos(elevation)};
}

[[nodiscard]] inline NeuronClient::MeshScene Scene(const NeuronClient::ModelTable& _table, bool _litRooms = false,
                                                   bool _worn = false) noexcept
{
  constexpr double DISTANCE_METERS = 34.0;
  const std::array<double, 3> look = Toward(32.0, 24.0);
  NeuronClient::MeshScene scene;
  scene.clip = NeuronClient::MeshLookAt({look[0] * DISTANCE_METERS, look[1] * DISTANCE_METERS, look[2] * DISTANCE_METERS}, {0.0, 0.0, 0.0},
                                        {0.0, 1.0, 0.0}, 40.0 * std::numbers::pi / 180.0,
                                        static_cast<double>(WIDTH_PIXELS) / static_cast<double>(HEIGHT_PIXELS), 20.0, 80.0);
  const std::array<double, 3> star = Toward(70.0, 14.0);
  scene.starToward = {static_cast<float>(star[0]), static_cast<float>(star[1]), static_cast<float>(star[2]), _litRooms ? 1.0f : 0.0f};
  scene.starColor = {1.0f, 0.9114f, 0.7874f, 0.0f};
  scene.fillToward = {0.0f, -1.0f, 0.0f, 0.0f};
  scene.ambient = {0.012f, 0.012f, 0.012f, _worn ? 1.0f : 0.0f};
  scene.materials = _table.palette;
  for (std::size_t axis = 0; _worn && axis < look.size(); ++axis)
  {
    scene.eye[axis] = static_cast<float>(DISTANCE_METERS * look[axis]);
  }
  return scene;
}

/// The slab, part 0 of its table, where it stands, its lamps lit; worn, with the finish its wear breaks up.
[[nodiscard]] inline NeuronClient::MeshInstance Instance(bool _worn = false) noexcept
{
  NeuronClient::MeshInstance instance;
  instance.lamp = 1.0f;
  instance.flags = _worn ? NeuronClient::MESH_INSTANCE_HIGHLIGHTS : 0u;
  return instance;
}

} // namespace TexturedSlab
