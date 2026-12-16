#pragma once

#include "MeshView.h"
#include "ModelTable.h"

#include <array>
#include <cstdint>
#include <span>
#include <vector>

namespace NeuronClient
{

// The star's shadow (D321, ADR-078's amendment of 16 December 2026), with no Windows in it: one orthographic view from
// the star over the station and the ships at it, in the station's own space, and the rule by which Shader/MeshPS.hlsl
// reads it. The mesh pipeline draws by it (MeshPipeline.h); everything here is tested without a GPU, and
// Tools/ScreenPreview mirrors MeshStarVisibility.

/// The star's map: this many texels a side, of 16-bit depth.
inline constexpr std::uint32_t MESH_STAR_SHADOW_SIZE = 2048;
/// Valen is the Sun's twin seen from 8.6 AU, a disc of 0.062 degrees (D321): a shadow's edge widens by the tangent of that,
/// about 1.08 mm, for every metre between the caster and the face it falls on.
inline constexpr double MESH_STAR_DISC_DEGREES = 0.062;
inline constexpr float MESH_STAR_PENUMBRA_PER_METER = 1.08210e-3f;
/// The bias against a face shadowing itself, as the lamps' (ADR-078): the point looked up is moved out along its face's
/// normal by this many of the map's texels, and taken this much nearer the star.
inline constexpr float MESH_STAR_NORMAL_OFFSET_TEXELS = 1.5f;
inline constexpr float MESH_STAR_BIAS_METERS = 0.05f;
/// The filter's widest kernel: (2 x 3 + 1)^2 taps. At its narrowest it is the lamps' 3 x 3.
inline constexpr int MESH_STAR_KERNEL_MOST_STEPS = 3;
/// The map is fitted this far beyond the casters, in metres, so that no caster's edge lies on the map's own.
inline constexpr float MESH_STAR_FIT_MARGIN_METERS = 1.0f;

/// The star's view of the station: the station's space to the map, x and y across it in -1 to 1 and depth from the face
/// nearest the star, 0, to the farthest, 1; a texel's width in metres along the map's u and v; and its depth's range.
/// Nothing casts where valid is false: no map is made and every face sees the star.
struct MeshStarView
{
  ClipTransform clip = {};
  std::array<float, 2> texelMeters = {};
  float depthMeters = 0.0f;
  bool valid = false;
};

/// The direction toward the star in the station's own space, given it in the world (a MeshScene's starToward) and the
/// station's frame, a turn and a move: the turn undone, and made unit.
[[nodiscard]] std::array<float, 3> MeshStarInStation(const std::array<float, 4>& _worldToward, const MeshTransform& _frame) noexcept;

/// The view from the star along _towardStar, in the station's space, fitted to the boxes of _instances' solid parts that
/// stand still: its across axes to the corners they put on the map, its depth to the nearest and farthest of them, each
/// MESH_STAR_FIT_MARGIN_METERS wider. A glow casts no shadow; a part that moves (MESH_INSTANCE_MOVES) is drawn into the map
/// but does not stretch it.
[[nodiscard]] MeshStarView MeshStarShadowView(const std::array<float, 3>& _towardStar, std::span<const MeshInstance> _instances,
                                              std::span<const ModelPart> _parts) noexcept;

/// What the star's map holds, as a number: the star's direction in the station's space and every solid part, by its part and
/// its place, the moving ones among them. A map whose key the next frame finds again is not made again: a camera's glide
/// changes none of it, a drag that turns the station changes the star's direction in its space, and a ship that moves changes
/// its own place.
[[nodiscard]] std::uint64_t MeshStarShadowKey(const std::array<float, 3>& _towardStar, std::span<const MeshInstance> _instances,
                                              std::span<const ModelPart> _parts);

/// The width of the star's penumbra, in metres, on a face _distanceMeters behind its caster.
[[nodiscard]] float MeshStarPenumbraMeters(float _distanceMeters) noexcept;

/// A map as the GPU holds it, for the tests and the preview: _size x _size texels, row by row, each the 16-bit depth.
struct MeshStarMap
{
  std::vector<std::uint16_t> depth;
  std::uint32_t size = 0;
  MeshStarView view;
};

/// The share of the star that reaches _point, on a face whose own normal is _faceNormal, both in the station's space: 0 in
/// shadow, 1 in the open, between in the penumbra. Shader/MeshPS.hlsl's StarShadow, to the letter. The point is moved out by
/// the bias; nine depths round it, across the widest penumbra it could have, find the casters nearer the star than it; their
/// mean depth gives the penumbra's width, by the star's disc; and that width, never less than a texel either side, sets the
/// spread of a (2n + 1)^2 grid of filtered comparisons, n = 1 at the narrowest and MESH_STAR_KERNEL_MOST_STEPS at the widest.
[[nodiscard]] float MeshStarVisibility(const MeshStarMap& _map, const std::array<float, 3>& _point,
                                       const std::array<float, 3>& _faceNormal) noexcept;

} // namespace NeuronClient
