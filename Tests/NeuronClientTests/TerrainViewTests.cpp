#include "pch.h"

#include "DrawList.h"
#include "TerrainScene.h"
#include "TerrainView.h"

#include <array>
#include <cmath>
#include <cstddef>
#include <cstdint>

using namespace Microsoft::VisualStudio::CppUnitTestFramework;

namespace NeuronClientTests
{

/// The arithmetic of the ground on a slant (ADR-102), and what the draw list keeps of it.
TEST_CLASS(TerrainViewTests)
{
public:
  TEST_METHOD(APlaceShowsWhereTheRayThroughItsPixelMeetsTheGround)
  {
    const NeuronClient::TerrainView view = TerrainScene::View();
    const std::array<float, 2> axis = NeuronClient::TerrainPixelAt(
      view, view.eye[0], view.eye[1] + view.forward[1] * 3.0f,
      view.eye[2] + view.forward[2] * 3.0f + NeuronClient::TerrainFall(view, view.eye[0], view.eye[1] + view.forward[1] * 3.0f));
    Assert::AreEqual(view.axisPixels[0], axis[0], 0.01f, L"What the camera looks straight at is on its axis");
    Assert::AreEqual(view.axisPixels[1], axis[1], 0.01f);

    const std::array<float, 2> nearer = NeuronClient::TerrainPixelAt(view, 0.0f, -0.5f);
    const std::array<float, 2> farther = NeuronClient::TerrainPixelAt(view, 0.0f, 0.5f);
    const std::array<float, 2> raised = NeuronClient::TerrainPixelAt(view, 0.0f, 0.5f, 0.1f);
    Assert::IsTrue(farther[1] < nearer[1] && raised[1] < farther[1], L"Farther and higher both show higher");
  }

  TEST_METHOD(TheMapOfHeightsHoldsAllTheGroundTheAreaSees)
  {
    const NeuronClient::TerrainView view = TerrainScene::View();
    const NeuronClient::TerrainMap map = NeuronClient::TerrainMapFor(view, TerrainScene::WIDTH_PIXELS, TerrainScene::HEIGHT_PIXELS);
    // The rays through the foot of the area and its sides, down to the ground's level at z = 0.
    for (std::uint32_t y = 100; y <= TerrainScene::HEIGHT_PIXELS; y += 20)
    {
      for (std::uint32_t x = 0; x <= TerrainScene::WIDTH_PIXELS; x += 40)
      {
        const float across = (static_cast<float>(x) - view.axisPixels[0]) / view.focalPixels;
        const float up = (view.axisPixels[1] - static_cast<float>(y)) / view.focalPixels;
        const float rayY = view.forward[1] + view.up[1] * up;
        const float rayZ = view.forward[2] + view.up[2] * up;
        const float reach = view.eye[2] / -rayZ;
        const float placeX = across * reach;
        const float placeY = view.eye[1] + rayY * reach;
        const float half = map.halfWidth + map.widening * (placeY - map.nearY);
        Assert::IsTrue(placeY >= map.nearY && placeY <= map.nearY + map.lengthY && std::abs(placeX) <= half);
      }
    }
  }

  TEST_METHOD(SolidsStandWhereTheGroundShowsTheirPlace)
  {
    const NeuronClient::TerrainView view = TerrainScene::View();
    NeuronClient::TerrainArea area = TerrainScene::Area();
    area.left = 30;
    area.top = -12;
    constexpr float FRAME_WIDTH = 640.0f;
    constexpr float FRAME_HEIGHT = 400.0f;
    constexpr float METERS = 600.0f;
    const NeuronClient::ClipTransform clip = NeuronClient::TerrainClip(view, area, FRAME_WIDTH, FRAME_HEIGHT, METERS, 300.0f, 6'000.0f);
    for (const std::array<float, 2>& site : TerrainScene::SITES)
    {
      constexpr float RISE = 0.08f;
      const float low = NeuronClient::TerrainFall(view, site[0], site[1]) - RISE;
      const std::array<float, 4> out = NeuronClient::MeshClipAt(clip, {site[0] * METERS, -low * METERS, -site[1] * METERS});
      const std::array<float, 2> pixel = NeuronClient::TerrainPixelAt(view, site[0], site[1], RISE);
      Assert::AreEqual(static_cast<float>(area.left) + pixel[0], (out[0] + 1.0f) * 0.5f * FRAME_WIDTH, 0.05f);
      Assert::AreEqual(static_cast<float>(area.top) + pixel[1], (1.0f - out[1]) * 0.5f * FRAME_HEIGHT, 0.05f);
      Assert::IsTrue(out[2] >= 0.0f && out[2] <= 1.0f, L"between the near plane and the far one");
    }
  }

  TEST_METHOD(ATerrainIsABatchOfItsOwnAndKeepsItsMarksWhenListsJoin)
  {
    NeuronClient::DrawList under;
    under.DrawTerrain(TerrainScene::View(), TerrainScene::Area(), TerrainScene::SITES, TerrainScene::MARKS, 1.0f);
    NeuronClient::DrawList draw;
    draw.FillRect({0.0f, 0.0f, 10.0f, 10.0f}, {1.0f, 1.0f, 1.0f, 1.0f});
    draw.DrawTerrain(TerrainScene::View(), TerrainScene::Area(), {}, {}, 1.0f);
    draw.Append(under);
    Assert::AreEqual(std::size_t{2}, draw.Terrains().size());
    Assert::IsTrue(draw.Batches().back().kind == NeuronClient::BatchKind::Terrain);
    const NeuronClient::TerrainPass& pass = draw.Terrains().back();
    Assert::IsTrue(pass.siteCount == TerrainScene::SITES.size() && pass.markCount == TerrainScene::MARKS.size());
    Assert::IsTrue(draw.TerrainSites()[pass.firstSite + 1] == TerrainScene::SITES[1]);
    Assert::IsTrue(draw.TerrainMarks()[pass.firstMark + 3].kind == NeuronClient::TerrainMarkKind::Unknown);
    draw.Clear();
    Assert::IsTrue(draw.Terrains().empty() && draw.TerrainSites().empty() && draw.TerrainMarks().empty());
  }
};

} // namespace NeuronClientTests
