#include "pch.h"

#include "MeshLights.h"

#include <array>
#include <cmath>
#include <cstddef>
#include <cstdint>
#include <numbers>
#include <span>
#include <vector>

using namespace Microsoft::VisualStudio::CppUnitTestFramework;
using NeuronClient::MeshInstance;
using NeuronClient::MeshLight;
using NeuronClient::ModelTable;

namespace NeuronClientTests
{

namespace
{

/// A star of 1,000 lux, a scene unit a lux, and a light that reaches to a thousandth of the star.
constexpr NeuronClient::MeshLightScale SCALE = {1.0 / 1'000.0, 1.0};

/// A table of _parts boxes a metre each way about their origins, the first _lit of them with a point light of _candela at
/// their origin, white.
[[nodiscard]] ModelTable Boxes(std::size_t _parts, std::size_t _lit, float _candela)
{
  ModelTable table;
  for (std::size_t at = 0; at < _parts; ++at)
  {
    NeuronClient::ModelPart part;
    part.partId = static_cast<std::uint32_t>(at);
    part.boundsMin = {-1.0f, -1.0f, -1.0f};
    part.boundsMax = {1.0f, 1.0f, 1.0f};
    part.firstLight = static_cast<std::uint32_t>(table.lights.size());
    if (at < _lit)
    {
      NeuronClient::ModelLight light;
      light.partId = part.partId;
      light.intensityCandela = _candela;
      table.lights.push_back(light);
      part.lightCount = 1;
    }
    table.parts.push_back(part);
  }
  return table;
}

[[nodiscard]] MeshInstance At(std::uint32_t _part, float _x, float _y, float _z, float _lamp = 1.0f)
{
  MeshInstance instance;
  instance.part = _part;
  instance.world = NeuronClient::MeshMoved(_x, _y, _z);
  instance.lamp = _lamp;
  return instance;
}

[[nodiscard]] std::vector<std::uint64_t> Keys(std::span<const MeshLight> _lights, std::span<const MeshInstance> _instances,
                                              const ModelTable& _table)
{
  std::vector<std::uint64_t> keys;
  keys.reserve(_lights.size());
  for (const MeshLight& light : _lights)
  {
    keys.push_back(NeuronClient::MeshShadowKey(light, _instances, _table.parts));
  }
  return keys;
}

/// The lights of _instances placed in _cache: which were made.
[[nodiscard]] NeuronClient::MeshShadowCache::Placement Place(NeuronClient::MeshShadowCache& _cache, const ModelTable& _table,
                                                             std::span<const MeshInstance> _instances)
{
  const std::vector<MeshLight> lights = NeuronClient::MeshLightsOf(_table, _instances, SCALE);
  return _cache.Place(Keys(lights, _instances, _table), lights);
}

} // namespace

// ADR-078: the lamps' lights in the world, which reach which part, and which shadow maps a frame makes, without a GPU.
TEST_CLASS(MeshLightsTests)
{
public:
  TEST_METHOD(ALightReachesWhereItFallsToItsShareOfTheStar)
  {
    // 1,000 cd gives 1 lux, a thousandth of the star, at sqrt(1,000) m; its brightest channel counts; a range is an end.
    Assert::AreEqual(std::sqrt(1'000.0f), NeuronClient::MeshLightReach(1'000.0f, {1.0f, 1.0f, 1.0f}, std::nullopt, SCALE), 1e-3f);
    Assert::AreEqual(std::sqrt(500.0f), NeuronClient::MeshLightReach(1'000.0f, {0.25f, 0.5f, 0.1f}, std::nullopt, SCALE), 1e-3f);
    Assert::AreEqual(10.0f, NeuronClient::MeshLightReach(1'000.0f, {1.0f, 1.0f, 1.0f}, 10.0f, SCALE));
    Assert::AreEqual(0.0f, NeuronClient::MeshLightReach(0.0f, {1.0f, 1.0f, 1.0f}, std::nullopt, SCALE));
  }

  TEST_METHOD(AGrayBodysLightIsPlancksAgainstTheStar)
  {
    // C-36, C-46: Shader/MeshGlowPS.hlsl's GreyBody on the CPU, for a hot face's light on what stands round it. At the
    // core's 2,700 K a face is 27,963, 16,940 and 6,640 times as bright as a white one under the star, in red, green and
    // blue; its red passes the white face's at about 1,243 K; and under 500 K it gives none.
    const std::array<double, 3> burning = NeuronClient::MeshGrayBody(2'700.0);
    Assert::AreEqual(27'962.6, burning[0], 0.5);
    Assert::AreEqual(16'940.1, burning[1], 0.5);
    Assert::AreEqual(6'640.3, burning[2], 0.5);
    Assert::IsTrue(NeuronClient::MeshGrayBody(1'230.0)[0] < 1.0 && NeuronClient::MeshGrayBody(1'255.0)[0] > 1.0);
    const std::array<double, 3> cold = NeuronClient::MeshGrayBody(499.0);
    Assert::AreEqual(0.0, cold[0] + cold[1] + cold[2]);
    Assert::IsTrue(NeuronClient::MeshGrayBody(500.0)[0] > 0.0);
  }

  TEST_METHOD(LightsStandWithTheirPartsAndGoWithTheirLamps)
  {
    ModelTable table = Boxes(1, 1, 2'000.0f);
    table.lights[0].position = {1.0f, 0.0f, 0.0f};
    table.lights[0].color = {1.0f, 0.5f, 0.25f};
    NeuronClient::ModelLight spot;
    spot.kind = NeuronClient::ModelLightKind::Spot;
    spot.intensityCandela = 100.0f;
    spot.innerConeRadians = 0.25f;
    spot.outerConeRadians = 0.5f;
    spot.direction = {0.0f, 0.0f, -1.0f};
    spot.rangeMeters = 20.0f;
    table.lights.push_back(spot);
    table.parts[0].lightCount = 2;

    // The part turned a quarter turn about +Y, which carries +X to -Z, and moved up 10 m, at half its lamps.
    MeshInstance instance;
    instance.world = NeuronClient::MeshThen(NeuronClient::MeshTurned(NeuronClient::MeshAxis::Y, std::numbers::pi / 2.0),
                                            NeuronClient::MeshMoved(0.0f, 10.0f, 0.0f));
    instance.lamp = 0.5f;
    instance.flags = NeuronClient::MESH_INSTANCE_MOVES;
    const std::vector<MeshLight> lights = NeuronClient::MeshLightsOf(table, std::span(&instance, 1), SCALE);
    Assert::AreEqual(std::size_t{2}, lights.size());
    Assert::AreEqual(0.0f, lights[0].position[0], 1e-6f);
    Assert::AreEqual(10.0f, lights[0].position[1], 1e-6f);
    Assert::AreEqual(-1.0f, lights[0].position[2], 1e-6f);
    Assert::AreEqual(1.0f, lights[0].color[0], 1e-6f, L"2,000 cd at half its lamp, a thousandth of a scene unit a lux");
    Assert::AreEqual(0.5f, lights[0].color[1], 1e-6f);
    Assert::AreEqual(0.25f, lights[0].color[2], 1e-6f);
    Assert::AreEqual(std::sqrt(2'000.0f), lights[0].reachMeters, 1e-3f, L"its reach is its full strength's");
    Assert::AreEqual(0.0f, lights[0].rangeMeters);
    Assert::AreEqual(0.0f, lights[0].coneScale);
    Assert::AreEqual(1.0f, lights[0].coneOffset);
    Assert::IsTrue((lights[0].flags & NeuronClient::MESH_LIGHT_MOVES) != 0, L"a light of a moving part moves");
    // The spot's axis, -Z, turned to -X; its cone terms; its range ends its reach.
    Assert::AreEqual(-1.0f, lights[1].direction[0], 1e-6f);
    Assert::AreEqual(0.0f, lights[1].direction[2], 1e-6f);
    const float scale = 1.0f / (std::cos(0.25f) - std::cos(0.5f));
    Assert::AreEqual(scale, lights[1].coneScale, 1e-3f);
    Assert::AreEqual(-std::cos(0.5f) * scale, lights[1].coneOffset, 1e-3f);
    Assert::AreEqual(20.0f, lights[1].rangeMeters);
    Assert::AreEqual(std::min(20.0f, std::sqrt(100.0f)), lights[1].reachMeters, 1e-4f);
    Assert::IsTrue((lights[1].flags & NeuronClient::MESH_LIGHT_SPOT) != 0);
    Assert::AreEqual(1u, NeuronClient::MeshShadowViewCount(lights[1]));
    Assert::AreEqual(6u, NeuronClient::MeshShadowViewCount(lights[0]));

    // A dark part has no light.
    instance.lamp = 0.0f;
    Assert::IsTrue(NeuronClient::MeshLightsOf(table, std::span(&instance, 1), SCALE).empty());
  }

  TEST_METHOD(APartTakesTheStrongestLightsThatReachIt)
  {
    // Two lights more than the limit in a row along +X, 0.25 m apart from 5 m out, each reaching 31.6 m; a part at the
    // origin, one beyond them all, and a glow.
    constexpr std::uint32_t LIGHTS = NeuronClient::MESH_LIGHTS_PER_PART + 2;
    ModelTable table = Boxes(LIGHTS + 2, LIGHTS, 1'000.0f);
    table.parts[LIGHTS + 1].glow = true;
    std::vector<MeshInstance> instances;
    instances.reserve(LIGHTS + 3);
    for (std::uint32_t at = 0; at < LIGHTS; ++at)
    {
      instances.push_back(At(at, 5.0f + 0.25f * static_cast<float>(at), 0.0f, 0.0f));
    }
    instances.push_back(At(LIGHTS, 0.0f, 0.0f, 0.0f));
    instances.push_back(At(LIGHTS + 1, 0.0f, 0.0f, 0.0f));
    instances.push_back(At(LIGHTS, 200.0f, 0.0f, 0.0f));
    const std::vector<MeshLight> lights = NeuronClient::MeshLightsOf(table, instances, SCALE);
    Assert::AreEqual(std::size_t{LIGHTS}, lights.size());
    const NeuronClient::MeshLightAssignment assignment = NeuronClient::AssignMeshLights(table, instances, lights);

    const MeshInstance& middle = instances[LIGHTS];
    Assert::AreEqual(std::uint16_t{NeuronClient::MESH_LIGHTS_PER_PART}, middle.lightCount);
    for (std::uint32_t at = 0; at < NeuronClient::MESH_LIGHTS_PER_PART; ++at)
    {
      Assert::AreEqual(at, assignment.indices[middle.lightFirst + at], L"the nearest first");
    }
    Assert::AreEqual(std::uint16_t{0}, instances[LIGHTS + 1].lightCount, L"a glow is lit by none");
    Assert::AreEqual(std::uint16_t{0}, instances[LIGHTS + 2].lightCount, L"beyond every reach");
    Assert::AreEqual(LIGHTS, assignment.mostMet);
    Assert::IsTrue(assignment.capped >= 1u);
  }

  TEST_METHOD(TheCacheMakesMapsOnALayoutOrLampChangeAndNeverOnACameraMove)
  {
    // Two lit parts 100 m apart, far beyond each other's reach of 31.6 m, and a dark one beside the first.
    const ModelTable table = Boxes(3, 3, 1'000.0f);
    std::vector<MeshInstance> instances = {At(0, 0.0f, 0.0f, 0.0f), At(1, 100.0f, 0.0f, 0.0f), At(2, 5.0f, 0.0f, 0.0f, 0.0f)};
    NeuronClient::MeshShadowCache cache;
    cache.Resize(NeuronClient::MESH_SHADOW_SLICE_STEP);
    Assert::AreEqual(std::size_t{2}, Place(cache, table, instances).made.size(), L"the first frame makes every map");

    // A camera move changes only the scene's clip, which no key holds: the next frames make nothing.
    for (int frame = 0; frame < 3; ++frame)
    {
      const NeuronClient::MeshShadowCache::Placement again = Place(cache, table, instances);
      Assert::IsTrue(again.made.empty());
      Assert::AreEqual(std::size_t{0}, again.faults);
    }

    // The station's layout changes near the first light: its map is made again, and the far one's is not.
    instances[2].world = NeuronClient::MeshMoved(6.0f, 0.0f, 0.0f);
    NeuronClient::MeshShadowCache::Placement moved = Place(cache, table, instances);
    Assert::AreEqual(std::size_t{1}, moved.made.size());
    Assert::AreEqual(std::size_t{0}, moved.made[0]);

    // The third part's lamp comes on: its new light's map is made; the others' are kept, as their maps are the same.
    instances[2].lamp = 1.0f;
    const NeuronClient::MeshShadowCache::Placement lit = Place(cache, table, instances);
    Assert::AreEqual(std::size_t{1}, lit.made.size());
    Assert::AreEqual(std::size_t{2}, lit.made[0]);
    // It dims: a lamp's share is no key, so nothing is made.
    instances[2].lamp = 0.25f;
    Assert::IsTrue(Place(cache, table, instances).made.empty());

    // A forced change, the measure's, makes every map again.
    cache.Invalidate();
    Assert::AreEqual(std::size_t{3}, Place(cache, table, instances).made.size());
  }

  TEST_METHOD(APartThatMovesCastsNoShadowFromLightsThatStandStill)
  {
    // A lit part and a ship in its reach that moves, with a light of its own: the still light's key ignores the ship, and the
    // ship's light is made every frame it moves.
    const ModelTable table = Boxes(2, 2, 1'000.0f);
    std::vector<MeshInstance> instances = {At(0, 0.0f, 0.0f, 0.0f), At(1, 10.0f, 0.0f, 0.0f)};
    instances[1].flags = NeuronClient::MESH_INSTANCE_MOVES;
    NeuronClient::MeshShadowCache cache;
    cache.Resize(NeuronClient::MESH_SHADOW_SLICE_STEP);
    Assert::AreEqual(std::size_t{2}, Place(cache, table, instances).made.size());
    for (int frame = 1; frame < 4; ++frame)
    {
      instances[1].world = NeuronClient::MeshMoved(10.0f + static_cast<float>(frame), 0.0f, 0.0f);
      const NeuronClient::MeshShadowCache::Placement placement = Place(cache, table, instances);
      Assert::AreEqual(std::size_t{1}, placement.made.size());
      Assert::AreEqual(std::size_t{1}, placement.made[0], L"only the moving light");
    }
    // Once it stops, nothing is made.
    Assert::IsTrue(Place(cache, table, instances).made.empty());
  }

  TEST_METHOD(ALightWithNoRoomForItsMapIsAFault)
  {
    const ModelTable table = Boxes(2, 2, 1'000.0f);
    const std::vector<MeshInstance> instances = {At(0, 0.0f, 0.0f, 0.0f), At(1, 100.0f, 0.0f, 0.0f)};
    NeuronClient::MeshShadowCache cache;
    cache.Resize(6);
    const NeuronClient::MeshShadowCache::Placement tight = Place(cache, table, instances);
    Assert::AreEqual(std::size_t{1}, tight.faults);
    Assert::AreEqual(12u, tight.slicesWanted);
    Assert::AreEqual(NeuronClient::MESH_NO_SHADOW, tight.slices[1]);
    cache.Resize(tight.slicesWanted);
    const NeuronClient::MeshShadowCache::Placement room = Place(cache, table, instances);
    Assert::AreEqual(std::size_t{0}, room.faults);
    Assert::AreEqual(0u, room.slices[0]);
    Assert::AreEqual(6u, room.slices[1]);
  }

  TEST_METHOD(AMapKeptInTheStationsSpaceStillFitsWhenTheStationTurns)
  {
    // A light's views are made in the station's own space; carried by the station's frame they see the turned station as
    // they saw it, so a drag makes no map again.
    MeshLight light;
    light.position = {5.0f, 20.0f, -3.0f};
    light.reachMeters = 60.0f;
    const NeuronClient::MeshTransform frame =
      NeuronClient::MeshThen(NeuronClient::MeshTurned(NeuronClient::MeshAxis::Y, 0.7), NeuronClient::MeshMoved(1.0f, 2.0f, 3.0f));
    const NeuronClient::MeshTransform back = NeuronClient::MeshRigidInverse(frame);
    const std::array<float, 3> there = NeuronClient::MeshPointAt(back, NeuronClient::MeshPointAt(frame, {7.0f, -2.0f, 4.0f}));
    Assert::AreEqual(7.0f, there[0], 1e-5f);
    Assert::AreEqual(-2.0f, there[1], 1e-5f);
    Assert::AreEqual(4.0f, there[2], 1e-5f);
    const std::array<float, 3> local = {12.0f, 18.0f, -1.0f};
    const std::array<float, 3> world = NeuronClient::MeshPointAt(frame, local);
    for (std::uint32_t face = 0; face < 6; ++face)
    {
      const NeuronClient::ClipTransform view = NeuronClient::MeshShadowView(light, face);
      const std::array<float, 4> seen = NeuronClient::MeshClipAt(view, local);
      const std::array<float, 4> carried = NeuronClient::MeshClipAt(NeuronClient::MeshClipAfter(back, view), world);
      for (std::size_t at = 0; at < 4; ++at)
      {
        Assert::AreEqual(seen[at], carried[at], 1e-4f);
      }
    }
    const MeshLight moved = NeuronClient::MeshLightAt(light, frame);
    const std::array<float, 3> expected = NeuronClient::MeshPointAt(frame, light.position);
    Assert::IsTrue(moved.position == expected);
  }

  TEST_METHOD(EachViewSeesItsOwnFace)
  {
    MeshLight light;
    light.position = {1.0f, 2.0f, 3.0f};
    light.reachMeters = 40.0f;
    constexpr std::array<std::array<float, 3>, 6> AXES = {
      {{1.0f, 0.0f, 0.0f}, {-1.0f, 0.0f, 0.0f}, {0.0f, 1.0f, 0.0f}, {0.0f, -1.0f, 0.0f}, {0.0f, 0.0f, 1.0f}, {0.0f, 0.0f, -1.0f}}};
    for (std::uint32_t face = 0; face < 6; ++face)
    {
      const NeuronClient::ClipTransform clip = NeuronClient::MeshShadowView(light, face);
      const std::array<float, 3> ahead = {1.0f + 10.0f * AXES[face][0], 2.0f + 10.0f * AXES[face][1], 3.0f + 10.0f * AXES[face][2]};
      const std::array<float, 4> seen = NeuronClient::MeshClipAt(clip, ahead);
      Assert::AreEqual(0.0f, seen[0], 1e-5f);
      Assert::AreEqual(0.0f, seen[1], 1e-5f);
      Assert::IsTrue(seen[2] > 0.0f && seen[2] < 1.0f);
      Assert::AreEqual(10.0f, seen[3], 1e-4f);
      // The edge of the face's quarter turn, 45 degrees off its axis, falls inside the view, short of its edge by the guard.
      const std::array<float, 3> side = face < 2 ? std::array<float, 3>{0.0f, 0.0f, 10.0f} : std::array<float, 3>{10.0f, 0.0f, 0.0f};
      const std::array<float, 4> edge = NeuronClient::MeshClipAt(clip, {ahead[0] + side[0], ahead[1] + side[1], ahead[2] + side[2]});
      const float guard =
        1.0f - 2.0f * static_cast<float>(NeuronClient::MESH_SHADOW_GUARD_TEXELS) / static_cast<float>(NeuronClient::MESH_SHADOW_SIZE);
      Assert::AreEqual(guard, std::max(std::abs(edge[0]), std::abs(edge[1])), 1e-4f);
      // At its reach the depth is 1.
      const std::array<float, 3> atReach = {1.0f + 40.0f * AXES[face][0], 2.0f + 40.0f * AXES[face][1], 3.0f + 40.0f * AXES[face][2]};
      Assert::AreEqual(1.0f, NeuronClient::MeshClipAt(clip, atReach)[2], 1e-5f);
    }
    // A spot sees along its axis.
    light.flags = NeuronClient::MESH_LIGHT_SPOT;
    light.direction = {0.0f, -1.0f, 0.0f};
    light.coneScale = 1.0f / (std::cos(0.2f) - std::cos(0.6f));
    light.coneOffset = -std::cos(0.6f) * light.coneScale;
    const std::array<float, 4> below = NeuronClient::MeshClipAt(NeuronClient::MeshShadowView(light, 0), {1.0f, -8.0f, 3.0f});
    Assert::AreEqual(0.0f, below[0], 1e-5f);
    Assert::AreEqual(0.0f, below[1], 1e-5f);
    Assert::AreEqual(10.0f, below[3], 1e-4f);
    // The cone's edge, 0.6 rad off the axis, is the view's edge.
    const std::array<float, 4> rim =
      NeuronClient::MeshClipAt(NeuronClient::MeshShadowView(light, 0), {1.0f + 10.0f * std::tan(0.6f), -8.0f, 3.0f});
    Assert::AreEqual(1.0f, std::abs(rim[0]) + std::abs(rim[1]), 1e-4f);
  }
};

} // namespace NeuronClientTests
