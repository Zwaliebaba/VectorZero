#pragma once

#include "TerrainView.h"

#include <array>
#include <cstdint>

// The ground on a slant (ADR-102) as MeshParityTests draws it on WARP and Tools/ScreenPreview's terrain scenario draws it in
// the preview, so that the two are compared on the same numbers: a small patch with a mark of each kind, its far mountains
// against the sky. Without Windows.
namespace TerrainScene
{

inline constexpr std::uint32_t WIDTH_PIXELS = 480;
inline constexpr std::uint32_t HEIGHT_PIXELS = 300;
inline constexpr float RIM_PIXELS = 1.2f;

[[nodiscard]] inline NeuronClient::TerrainView View() noexcept
{
  NeuronClient::TerrainView view;
  view.eye = {0.0f, -2.97f, 1.65f};
  view.up = {0.0f, 0.48480962f, 0.87461971f};
  view.forward = {0.0f, 0.87461971f, -0.48480962f};
  view.sunToward = {-0.77893955f, 0.45438140f, 0.43274419f};
  view.axisPixels = {230.0f, 130.0f};
  view.focalPixels = 640.0f;
  view.bodyRadius = 9.0f;
  view.seed = 7;
  return view;
}

[[nodiscard]] inline NeuronClient::TerrainArea Area() noexcept
{
  return {.left = 0,
          .top = 0,
          .widthPixels = WIDTH_PIXELS,
          .heightPixels = HEIGHT_PIXELS,
          .clip = {0, 0, static_cast<std::int32_t>(WIDTH_PIXELS), static_cast<std::int32_t>(HEIGHT_PIXELS)}};
}

inline constexpr std::array<std::array<float, 2>, 3> SITES = {{{-0.55f, 0.10f}, {0.10f, -0.20f}, {0.60f, 0.35f}}};

inline constexpr std::array<NeuronClient::TerrainMark, 6> MARKS = {
  {{.at = SITES[0], .radius = 0.133f, .strength = 0.6f, .kind = NeuronClient::TerrainMarkKind::Known, .color = {0.26f, 0.71f, 0.91f, 1.0f}},
   {.at = SITES[1], .radius = 0.133f, .strength = 0.9f, .kind = NeuronClient::TerrainMarkKind::Known, .color = {0.71f, 0.19f, 0.05f, 1.0f}},
   {.at = SITES[1], .radius = 0.133f, .kind = NeuronClient::TerrainMarkKind::Picked},
   {.at = SITES[2], .radius = 0.133f, .kind = NeuronClient::TerrainMarkKind::Unknown, .color = {0.50f, 0.58f, 0.66f, 1.0f}},
   {.at = SITES[0], .to = SITES[1], .kind = NeuronClient::TerrainMarkKind::Thread, .color = {0.20f, 0.46f, 0.72f, 1.0f}},
   {.at = SITES[0],
    .radius = 0.07f,
    .strength = 1.0f,
    .kind = NeuronClient::TerrainMarkKind::Site,
    .height = 0.1f,
    .color = {1.0f, 0.56f, 0.24f, 1.0f}}}};

} // namespace TerrainScene
