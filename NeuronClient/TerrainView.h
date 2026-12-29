#pragma once

#include "MeshView.h"

#include <array>
#include <cstdint>

namespace NeuronClient
{

// The arithmetic of the terrain pipeline's views (ADR-102), with no Windows in it. A patch of ground lies in a frame of its
// own: x right, y away from the eye, z up, in lengths of the caller's choosing, with the body falling away below z = 0 as a
// parabola of its radius.

/// A patch of ground and the camera it is seen by: what the picture of it is drawn from, once.
struct TerrainView
{
  std::array<float, 3> eye = {0.0f, -1.0f, 1.0f};
  std::array<float, 3> right = {1.0f, 0.0f, 0.0f};
  std::array<float, 3> up = {0.0f, 0.70710678f, 0.70710678f};
  std::array<float, 3> forward = {0.0f, 0.70710678f, -0.70710678f}; // level across: it has no x
  std::array<float, 3> sunToward = {0.0f, 0.0f, 1.0f};              // one unit long, above the ground
  std::array<float, 2> axisPixels = {0.0f, 0.0f};                   // where its axis meets the drawn area, from its top left
  float focalPixels = 1.0f;
  float bodyRadius = 1.0f;
  std::uint32_t seed = 0;

  [[nodiscard]] friend bool operator==(const TerrainView&, const TerrainView&) noexcept = default;
};

/// A terrain's place on the screen, in whole pixels: the area its picture fills, some of which may lie off the screen, and
/// the part of the screen it is drawn over.
struct TerrainArea
{
  std::int32_t left = 0;
  std::int32_t top = 0;
  std::uint32_t widthPixels = 0;
  std::uint32_t heightPixels = 0;
  std::array<std::int32_t, 4> clip = {}; // left, top, right, bottom
};

enum class TerrainMarkKind : std::uint32_t
{
  Known = 0,   // a patch in its colour, denser toward its rim, with the contours of its ground
  Unknown = 1, // a patch's dashed rim alone
  Picked = 2,  // four arcs about a patch
  Thread = 3,  // a line of light along the ground, with a light at each of its posts
  Site = 4,    // the ground about something built: its shadow, and its lamps' light
};

/// One mark on the ground, as Shader/TerrainPS.hlsl reads it: its layout is the shader's.
struct TerrainMark
{
  std::array<float, 2> at = {};
  std::array<float, 2> to = {}; // a thread's other end
  float radius = 0.0f;          // a patch's or a site's
  float strength = 0.0f;        // how rich a patch is, or how far a site's lamps are lit: 0 to 1
  TerrainMarkKind kind = TerrainMarkKind::Known;
  float height = 0.0f;             // a site's, which its shadow's length follows
  std::array<float, 4> color = {}; // in light; the fourth is not read
};
static_assert(sizeof(TerrainMark) == 48, "TerrainMark is read by TerrainPS.hlsl as a 48-byte record");

/// Where the map of heights lies on the patch: its first row's y, how far it reaches from there, half its width there, and
/// what each length further adds to that half.
struct TerrainMap
{
  float nearY = 0.0f;
  float lengthY = 1.0f;
  float halfWidth = 1.0f;
  float widening = 0.0f;
};

/// The map that holds all the ground _view sees over an area of _widthPixels by _heightPixels.
[[nodiscard]] TerrainMap TerrainMapFor(const TerrainView& _view, std::uint32_t _widthPixels, std::uint32_t _heightPixels) noexcept;

/// How far below z = 0 the body's curve lies at (_x, _y).
[[nodiscard]] float TerrainFall(const TerrainView& _view, float _x, float _y) noexcept;

/// Where _view shows the place (_x, _y), _rise above the body's curve: pixels from the drawn area's top left. The place lies
/// before the eye.
[[nodiscard]] std::array<float, 2> TerrainPixelAt(const TerrainView& _view, float _x, float _y, float _rise = 0.0f) noexcept;

/// The mesh pipeline's camera for solids that stand on the ground of _view, drawn over _area of a frame of _frameWidthPixels
/// by _frameHeightPixels: its world is in metres, _metersPerLength of them to a length of the patch, x right, y up from
/// z = 0, and z toward the eye, from _nearMeters to _farMeters in front of it.
[[nodiscard]] ClipTransform TerrainClip(const TerrainView& _view, const TerrainArea& _area, float _frameWidthPixels,
                                        float _frameHeightPixels, float _metersPerLength, float _nearMeters, float _farMeters) noexcept;

} // namespace NeuronClient
