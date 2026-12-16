#include "pch.h"

#include "MeshStarShadow.h"

#include <algorithm>
#include <array>
#include <cmath>
#include <cstddef>
#include <cstdint>
#include <format>
#include <numbers>
#include <string>
#include <vector>

using namespace Microsoft::VisualStudio::CppUnitTestFramework;

namespace NeuronClientTests
{

namespace
{

/// One part of the bounds given, standing where _world puts it.
struct Scene
{
  std::vector<NeuronClient::ModelPart> parts;
  std::vector<NeuronClient::MeshInstance> instances;
};

[[nodiscard]] Scene Box(const std::array<float, 3>& _low, const std::array<float, 3>& _high)
{
  Scene scene;
  NeuronClient::ModelPart part;
  part.boundsMin = _low;
  part.boundsMax = _high;
  scene.parts.push_back(part);
  scene.instances.push_back(NeuronClient::MeshInstance{});
  return scene;
}

/// The station-space x a map's row _row is at, for a star straight overhead (the map's v runs along -x).
[[nodiscard]] float RowX(const NeuronClient::MeshStarView& _view, std::uint32_t _row)
{
  const float height = _view.texelMeters[1] * static_cast<float>(NeuronClient::MESH_STAR_SHADOW_SIZE);
  const float clipY = 1.0f - 2.0f * (static_cast<float>(_row) + 0.5f) / static_cast<float>(NeuronClient::MESH_STAR_SHADOW_SIZE);
  return (clipY * height - _view.clip[7] * height) * 0.5f;
}

/// The depth, 0 to 1, of the height _y under a star straight overhead.
[[nodiscard]] float DepthOf(const NeuronClient::MeshStarView& _view, float _y)
{
  return NeuronClient::MeshClipAt(_view.clip, {0.0f, _y, 0.0f})[2];
}

[[nodiscard]] std::uint16_t Stored(float _depth)
{
  return static_cast<std::uint16_t>(std::lround(std::clamp(_depth, 0.0f, 1.0f) * 65535.0f));
}

/// Where the share of the star crosses _share along x on the receiver at height _y, from _from to _to.
[[nodiscard]] float Crossing(const NeuronClient::MeshStarMap& _map, float _y, float _share, float _from, float _to)
{
  constexpr int STEPS = 4000;
  float previous = NeuronClient::MeshStarVisibility(_map, {_from, _y, 0.0f}, {0.0f, 1.0f, 0.0f});
  for (int step = 1; step <= STEPS; ++step)
  {
    const float x = _from + (_to - _from) * static_cast<float>(step) / STEPS;
    const float lit = NeuronClient::MeshStarVisibility(_map, {x, _y, 0.0f}, {0.0f, 1.0f, 0.0f});
    if ((previous - _share) * (lit - _share) <= 0.0f && previous != lit)
    {
      return x;
    }
    previous = lit;
  }
  return _to;
}

} // namespace

// D321, ADR-078's amendment: the star's one orthographic view, its key, its penumbra and its bias.
TEST_CLASS(StarShadowTests)
{
public:
  TEST_METHOD(TheViewFitsTheBoundsSeenFromTheStar)
  {
    // A box 40 x 600 x 30 m, the star low and to one side: every corner on the map and between its near and far ends,
    // and the map no wider than the box seen from the star with its margin.
    const Scene scene = Box({-20.0f, 0.0f, -15.0f}, {20.0f, 600.0f, 15.0f});
    const std::array<float, 3> star = {0.8f, 0.2f, 0.5657f};
    const NeuronClient::MeshStarView view = NeuronClient::MeshStarShadowView(star, scene.instances, scene.parts);
    Assert::IsTrue(view.valid);
    float most = 0.0f;
    for (std::size_t corner = 0; corner < 8; ++corner)
    {
      const std::array<float, 3> at = {(corner & 1u) != 0 ? 20.0f : -20.0f, (corner & 2u) != 0 ? 600.0f : 0.0f,
                                       (corner & 4u) != 0 ? 15.0f : -15.0f};
      const std::array<float, 4> clip = NeuronClient::MeshClipAt(view.clip, at);
      Assert::IsTrue(std::abs(clip[0]) < 1.0f && std::abs(clip[1]) < 1.0f && clip[2] > 0.0f && clip[2] < 1.0f);
      most = std::max({most, std::abs(clip[0]), std::abs(clip[1])});
    }
    Assert::IsTrue(most > 0.99f, L"fitted tightly: a corner within the margin of the edge");
    Assert::IsTrue(view.texelMeters[1] > 0.29f && view.texelMeters[1] < 0.31f, std::format(L"{}", view.texelMeters[1]).c_str());
    // Nothing that casts, no map: a glow alone.
    Scene glow = Box({-1.0f, -1.0f, -1.0f}, {1.0f, 1.0f, 1.0f});
    glow.parts[0].glow = true;
    Assert::IsFalse(NeuronClient::MeshStarShadowView(star, glow.instances, glow.parts).valid);
  }

  TEST_METHOD(TheKeyFollowsTheStarInTheStationsSpaceTheLayoutAndAMovingShipAndNotTheCamera)
  {
    Scene scene = Box({-5.0f, 0.0f, -5.0f}, {5.0f, 50.0f, 5.0f});
    const std::array<float, 4> worldStar = {0.6f, 0.3f, 0.7416f, 0.0f};
    const NeuronClient::MeshTransform rest = NeuronClient::MeshTurned(NeuronClient::MeshAxis::Y, 0.3);
    const auto key = [&](const NeuronClient::MeshTransform& _frame)
    { return NeuronClient::MeshStarShadowKey(NeuronClient::MeshStarInStation(worldStar, _frame), scene.instances, scene.parts); };
    const std::uint64_t atRest = key(rest);
    // A glide moves the camera alone: the scene's clip changes, and neither the frame nor the star, so the key holds.
    Assert::AreEqual(atRest, key(rest), L"a glide, or a frame at rest, makes nothing");
    // A drag turns the station: the star turns in its space.
    Assert::AreNotEqual(atRest, key(NeuronClient::MeshTurned(NeuronClient::MeshAxis::Y, 0.31)), L"a drag makes the map again");
    // A turn of the station about the star's own direction leaves the star where it was in the station's space only if
    // the frame's turn undoes to the same direction; a move of the frame alone changes nothing.
    NeuronClient::MeshTransform moved = rest;
    moved[3] += 100.0f;
    Assert::AreEqual(atRest, key(moved), L"the frame's move is not the star's direction");
    // A change of layout: a part added.
    Scene grown = scene;
    grown.instances.push_back(NeuronClient::MeshInstance{});
    grown.instances.back().world = NeuronClient::MeshMoved(0.0f, 50.0f, 0.0f);
    Assert::AreNotEqual(atRest,
                        NeuronClient::MeshStarShadowKey(NeuronClient::MeshStarInStation(worldStar, rest), grown.instances, grown.parts));
    // A ship that moves: its place changes every frame, and the key with it; it casts, though it does not stretch the map.
    Scene flying = grown;
    flying.instances.back().flags = NeuronClient::MESH_INSTANCE_MOVES;
    const std::array<float, 3> star = NeuronClient::MeshStarInStation(worldStar, rest);
    const std::uint64_t before = NeuronClient::MeshStarShadowKey(star, flying.instances, flying.parts);
    flying.instances.back().world[3] += 0.5f;
    Assert::AreNotEqual(before, NeuronClient::MeshStarShadowKey(star, flying.instances, flying.parts));
    const NeuronClient::MeshStarView still = NeuronClient::MeshStarShadowView(star, scene.instances, scene.parts);
    const NeuronClient::MeshStarView withShip = NeuronClient::MeshStarShadowView(star, flying.instances, flying.parts);
    Assert::IsTrue(still.clip == withShip.clip, L"a moving ship does not stretch the map");
    // The lamps' share is no part of it: dimming makes nothing.
    Scene dimmed = scene;
    dimmed.instances[0].lamp = 0.25f;
    Assert::AreEqual(NeuronClient::MeshStarShadowKey(star, scene.instances, scene.parts),
                     NeuronClient::MeshStarShadowKey(star, dimmed.instances, dimmed.parts));
  }

  TEST_METHOD(ThePenumbraWidensWithTheDistanceBehindTheCasterAsTheStarsDiscDoes)
  {
    // A star straight overhead; a map 20.48 m across, a centimetre a texel; a caster covering x < 0 at the top, 300 m
    // over the floor; the floor's share of the star measured across the shadow's edge, from 10 to 90 per cent, at two
    // heights below the caster: it rises over most of the disc's penumbra, and never over more, which would be softer than
    // the disc allows.
    const Scene scene = Box({-9.24f, -301.0f, -9.24f}, {9.24f, 1.0f, 9.24f});
    const NeuronClient::MeshStarView view = NeuronClient::MeshStarShadowView({0.0f, 1.0f, 0.0f}, scene.instances, scene.parts);
    Assert::IsTrue(std::abs(view.texelMeters[0] - 0.01f) < 1e-4f && std::abs(view.texelMeters[1] - 0.01f) < 1e-4f);
    for (const float below : {100.0f, 200.0f, 300.0f})
    {
      const float floorY = -below;
      NeuronClient::MeshStarMap map;
      map.size = NeuronClient::MESH_STAR_SHADOW_SIZE;
      map.view = view;
      map.depth.resize(static_cast<std::size_t>(map.size) * map.size);
      for (std::uint32_t row = 0; row < map.size; ++row)
      {
        const std::uint16_t depth = Stored(DepthOf(view, RowX(view, row) < 0.0f ? 0.0f : floorY));
        std::fill_n(map.depth.begin() + static_cast<std::ptrdiff_t>(row) * map.size, map.size, depth);
      }
      const float dark = Crossing(map, floorY, 0.1f, -0.5f, 0.5f);
      const float lit = Crossing(map, floorY, 0.9f, -0.5f, 0.5f);
      const float measured = lit - dark;
      const float expected = NeuronClient::MeshStarPenumbraMeters(below);
      Logger::WriteMessage(std::format("StarShadow: {} m behind, edge {:.4f} m, the disc's {:.4f} m\n", below, measured, expected).c_str());
      Assert::IsTrue(measured > 0.75f * expected && measured < 1.05f * expected,
                     std::format(L"{} m behind: {} m against {} m", below, measured, expected).c_str());
    }
  }

  TEST_METHOD(TheFloorIsTheLampsThreeByThreeAndNeverSofterThanTheDiscWhereTheDiscIsWider)
  {
    Assert::AreEqual(1.08210e-3, static_cast<double>(NeuronClient::MESH_STAR_PENUMBRA_PER_METER), 1e-7);
    Assert::AreEqual(std::tan(NeuronClient::MESH_STAR_DISC_DEGREES * std::numbers::pi / 180.0),
                     static_cast<double>(NeuronClient::MESH_STAR_PENUMBRA_PER_METER), 1e-8);
    // A caster 1 m above the floor: the disc's penumbra is a millimetre, under a texel, so the edge is the floor's: two
    // texels of box filter, 0.8 x 2 cm from 10 to 90 per cent, and a little more for the texels' own filtering.
    const Scene scene = Box({-9.24f, -301.0f, -9.24f}, {9.24f, 1.0f, 9.24f});
    const NeuronClient::MeshStarView view = NeuronClient::MeshStarShadowView({0.0f, 1.0f, 0.0f}, scene.instances, scene.parts);
    NeuronClient::MeshStarMap map;
    map.size = NeuronClient::MESH_STAR_SHADOW_SIZE;
    map.view = view;
    map.depth.resize(static_cast<std::size_t>(map.size) * map.size);
    for (std::uint32_t row = 0; row < map.size; ++row)
    {
      const std::uint16_t depth = Stored(DepthOf(view, RowX(view, row) < 0.0f ? -9.0f : -10.0f));
      std::fill_n(map.depth.begin() + static_cast<std::ptrdiff_t>(row) * map.size, map.size, depth);
    }
    const float width = Crossing(map, -10.0f, 0.9f, -0.5f, 0.5f) - Crossing(map, -10.0f, 0.1f, -0.5f, 0.5f);
    Assert::IsTrue(width > 0.012f && width < 0.03f, std::format(L"{}", width).c_str());
  }

  TEST_METHOD(AFlatFaceLitAtAGrazingAngleDoesNotShadowItself)
  {
    // A floor 40 x 40 m, the star 8 degrees above its plane: the map holds the floor's own depth at every texel, as the
    // rasterizer writes it, and every point of the floor away from its edges must see the whole star.
    const float elevation = 8.0f * std::numbers::pi_v<float> / 180.0f;
    const std::array<float, 3> star = {std::cos(elevation), std::sin(elevation), 0.0f};
    const Scene scene = Box({-20.0f, -0.01f, -20.0f}, {20.0f, 0.0f, 20.0f});
    const NeuronClient::MeshStarView view = NeuronClient::MeshStarShadowView(star, scene.instances, scene.parts);
    NeuronClient::MeshStarMap map;
    map.size = NeuronClient::MESH_STAR_SHADOW_SIZE;
    map.view = view;
    map.depth.assign(static_cast<std::size_t>(map.size) * map.size, 65535);
    // Each texel's ray from the star meets the floor, y = 0, at the depth the rasterizer gives it there.
    const float width = view.texelMeters[0] * static_cast<float>(map.size);
    const float height = view.texelMeters[1] * static_cast<float>(map.size);
    const std::array<float, 3> toward = star;
    std::size_t covered = 0;
    for (std::uint32_t row = 0; row < map.size; ++row)
    {
      for (std::uint32_t column = 0; column < map.size; ++column)
      {
        // The texel's centre on the map's plane through the origin, then along the light down to the floor.
        const float clipX = 2.0f * (static_cast<float>(column) + 0.5f) / static_cast<float>(map.size) - 1.0f;
        const float clipY = 1.0f - 2.0f * (static_cast<float>(row) + 0.5f) / static_cast<float>(map.size);
        const float across = (clipX * width - view.clip[3] * width) * 0.5f;
        const float upward = (clipY * height - view.clip[7] * height) * 0.5f;
        // The view's axes, as MeshStarShadowView takes them for this star: right = Z x toward, up = toward x right.
        const std::array<float, 3> axisRight = {toward[2], 0.0f, -toward[0]};
        const float rightLength = std::sqrt(axisRight[0] * axisRight[0] + axisRight[2] * axisRight[2]);
        const std::array<float, 3> r = {axisRight[0] / rightLength, 0.0f, axisRight[2] / rightLength};
        const std::array<float, 3> u = {toward[1] * r[2] - toward[2] * r[1], toward[2] * r[0] - toward[0] * r[2],
                                        toward[0] * r[1] - toward[1] * r[0]};
        const std::array<float, 3> base = {r[0] * across + u[0] * upward, r[1] * across + u[1] * upward, r[2] * across + u[2] * upward};
        const float along = -base[1] / toward[1];
        const std::array<float, 3> hit = {base[0] + toward[0] * along, 0.0f, base[2] + toward[2] * along};
        if (std::abs(hit[0]) > 20.0f || std::abs(hit[2]) > 20.0f)
        {
          continue;
        }
        map.depth[static_cast<std::size_t>(row) * map.size + column] = Stored(NeuronClient::MeshClipAt(view.clip, hit)[2]);
        ++covered;
      }
    }
    Assert::IsTrue(covered > 100'000);
    float darkest = 1.0f;
    for (int i = 0; i <= 80; ++i)
    {
      for (int j = 0; j <= 72; ++j)
      {
        const float x = -15.0f + 0.37f * static_cast<float>(i);
        const float z = -15.0f + 0.41f * static_cast<float>(j);
        darkest = std::min(darkest, NeuronClient::MeshStarVisibility(map, {x, 0.0f, z}, {0.0f, 1.0f, 0.0f}));
      }
    }
    Assert::AreEqual(1.0f, darkest, std::format(L"the floor's darkest point sees {} of the star", darkest).c_str());
  }
};

} // namespace NeuronClientTests
