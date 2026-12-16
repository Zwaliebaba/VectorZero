#include "pch.h"

#include "DrawList.h"
#include "MeshView.h"
#include "ModelTable.h"
#include "ShieldGlow.h"
#include "StationParts.h"
#include "StationTable.h"

#include <algorithm>
#include <array>
#include <cstddef>
#include <cstdint>
#include <optional>
#include <vector>

using namespace Microsoft::VisualStudio::CppUnitTestFramework;
using GameApp::StationPace;

namespace GameAppTests
{

namespace
{

/// The Shield's field as the boxed table's ShieldField gives it (D318).
[[nodiscard]] GameApp::ShieldShape Shape()
{
  return GameApp::ShieldShapeOf(&StationTable());
}

/// The glow's capsule as the baked table holds it: 280 m across, from 25 m below the keel to 625 m.
[[nodiscard]] NeuronClient::ModelPart Capsule()
{
  NeuronClient::ModelPart part;
  part.boundsMin = {-140.0f, -25.0f, -140.0f};
  part.boundsMax = {140.0f, 625.0f, 140.0f};
  part.glow = true;
  return part;
}

/// A camera 2 km out along +Z at the station's middle, looking at _target.
[[nodiscard]] NeuronClient::ClipTransform LookingAt(const std::array<double, 3>& _target)
{
  return NeuronClient::MeshLookAt({0.0, 300.0, 2'000.0}, _target, {0.0, 1.0, 0.0}, 0.5, 1.6, 10.0, 5'000.0);
}

} // namespace

// C-21 and D306: the Shield seen as its field's glow, and the pace a view of it is drawn at.
TEST_CLASS(ShieldGlowTests)
{
public:
  TEST_METHOD(AViewDriftsOnlyWhileABuiltShieldIsSeenAndNothingElseMoves)
  {
    Assert::IsTrue(GameApp::PaceOf(true, false, false) == StationPace::Display);
    Assert::IsTrue(GameApp::PaceOf(true, true, true) == StationPace::Display, L"A drag, a glide or a strike: the display's pace");
    Assert::IsTrue(GameApp::PaceOf(false, true, true) == StationPace::ShieldDrift);
    Assert::IsTrue(GameApp::PaceOf(false, true, false) == StationPace::Rest, L"A Shield off screen does not drift");
    Assert::IsTrue(GameApp::PaceOf(false, false, true) == StationPace::Rest, L"nor one not built");
    Assert::IsTrue(GameApp::PaceOf(false, false, false) == StationPace::Rest);

    Assert::AreEqual(0.0, GameApp::SecondsToNextFrame(StationPace::Display).value_or(-1.0));
    Assert::AreEqual(1.0 / 15.0, GameApp::SecondsToNextFrame(StationPace::ShieldDrift).value_or(-1.0), 1e-12);
    Assert::IsFalse(GameApp::SecondsToNextFrame(StationPace::Rest).has_value());
  }

  TEST_METHOD(TheShieldIsOnScreenWhenAnyOfItIsInTheView)
  {
    const NeuronClient::ModelPart capsule = Capsule();
    const NeuronClient::MeshTransform stretched = NeuronClient::MeshStretched(1.0f, 626.0f / 600.0f, 1.0f);
    Assert::IsTrue(GameApp::PartInView(LookingAt({0.0, 300.0, 0.0}), stretched, capsule));
    // Turned away until only an edge of it is in the view, and then quite away from it.
    Assert::IsTrue(GameApp::PartInView(LookingAt({600.0, 300.0, 0.0}), stretched, capsule));
    Assert::IsFalse(GameApp::PartInView(LookingAt({3'000.0, 300.0, 0.0}), stretched, capsule));
    Assert::IsFalse(GameApp::PartInView(LookingAt({0.0, 300.0, 4'000.0}), stretched, capsule), L"Behind the camera");
    Assert::IsFalse(GameApp::PartInView(LookingAt({0.0, 300.0, 0.0}), NeuronClient::MeshMoved(0.0f, 5'000.0f, 0.0f), capsule));
  }

  TEST_METHOD(TheSceneCarriesTheLineTheDriftAndARecentStrike)
  {
    NeuronClient::MeshScene scene;
    GameApp::SetShieldGlow(scene, Shape(), {1.0, 2.0, 3.0}, 626.0f, 5, 20'012.5, GameApp::ShieldStrike{{0.0f, 200.0f, 140.0f}, 0.25});
    Assert::AreEqual(3.0f, scene.eye[2]);
    Assert::AreEqual(140.0f, scene.eye[3], 1e-4f, L"The shell's radius, for the path through its wall");
    Assert::AreEqual(GameApp::SHIELD_GLOW_COLOR[1], scene.glowColor[1]);
    Assert::AreEqual(GameApp::SHIELD_GLOW_COLOR[2], scene.glowColor[2]);
    Assert::AreEqual(GameApp::ShieldGlowAtRest(5), scene.glowColor[3]);
    Assert::AreEqual(313.0f, scene.glowField[1]);
    Assert::AreEqual(12.5f, scene.glowField[3], 1e-3f, L"The drift is sent wrapped, at a whole number of filament lives");
    Assert::AreEqual(200.0f, scene.glowStrike[1]);
    Assert::AreEqual(0.25f, scene.glowStrike[3]);

    GameApp::SetShieldGlow(scene, Shape(), {1.0, 2.0, 3.0}, 626.0f, 5, 1.0, GameApp::ShieldStrike{{0.0f, 200.0f, 140.0f}, 1.0});
    Assert::IsTrue(scene.glowStrike[3] < 0.0f, L"A strike a second old is gone");
    GameApp::SetShieldGlow(scene, Shape(), {1.0, 2.0, 3.0}, 626.0f, 5, 1.0, std::nullopt);
    Assert::IsTrue(scene.glowStrike[3] < 0.0f);
  }

  TEST_METHOD(AShieldHasACoilALevelAlongTheCapsuleAndClearOfTheDock)
  {
    // D193: a field needs the currents that make it; D302: a level is seen as a count. The full station is 626 m, its
    // Dock from 314 m to 374 m, kept clear by 15 m either way. As Tools/StationModels/Assembly.py places them.
    const std::array<float, 2> dock = {299.0f, 389.0f};
    const std::vector<float> five = GameApp::ShieldCoilHeights(Shape(), 626.0f, 5, dock);
    const std::array<float, 5> expected = {149.6f, 208.8f, 268.0f, 417.2f, 476.4f};
    Assert::AreEqual(expected.size(), five.size());
    for (std::size_t coil = 0; coil < expected.size(); ++coil)
    {
      Assert::AreEqual(expected[coil], five[coil], 0.05f);
    }
    for (int level = 1; level <= GameApp::SHIELD_TOP_LEVEL; ++level)
    {
      const std::vector<float> heights = GameApp::ShieldCoilHeights(Shape(), 626.0f, level, dock);
      Assert::AreEqual(static_cast<std::size_t>(level), heights.size());
      for (const float height : heights)
      {
        Assert::IsTrue(height > 115.0f * 626.0f / 600.0f && height < 485.0f * 626.0f / 600.0f, L"along the capsule's straight length");
        Assert::IsTrue(height < dock[0] || height > dock[1], L"never in the Dock's band");
      }
    }
    // With no Dock, evenly from end to end of the straight length.
    const std::vector<float> two = GameApp::ShieldCoilHeights(Shape(), 600.0f, 2, std::nullopt);
    Assert::AreEqual(115.0f + 92.5f, two[0], 1e-3f);
    Assert::AreEqual(115.0f + 277.5f, two[1], 1e-3f);

    NeuronClient::ModelTable table;
    for (const std::uint32_t partId : {17U, 18U})
    {
      NeuronClient::ModelPart part;
      part.partId = partId;
      table.parts.push_back(part);
    }
    const std::vector<NeuronClient::MeshInstance> shield = GameApp::PlaceShield(table, 626.0f, 3, dock);
    Assert::AreEqual(std::size_t{4}, shield.size(), L"the capsule and three coils");
    Assert::AreEqual(626.0f / 600.0f, shield.front().world[5], 1e-6f, L"the capsule stretched along the spire");
    Assert::AreEqual(1.0f, shield.back().world[5], 1e-6f, L"a coil not");

    // A short station's Shield is drawn narrower, to half its width at the most, and still clears its keel's 47 m.
    Assert::AreEqual(1.0f, GameApp::ShieldAcrossShare(626.0f));
    Assert::AreEqual(0.5f, GameApp::ShieldAcrossShare(130.0f));
    Assert::AreEqual(0.75f, GameApp::ShieldAcrossShare(450.0f), 1e-6f);
    const std::vector<NeuronClient::MeshInstance> small = GameApp::PlaceShield(table, 130.0f, 1, std::nullopt);
    Assert::AreEqual(0.5f, small.front().world[0], 1e-6f);
    Assert::AreEqual(0.5f, small.back().world[10], 1e-6f);
    Assert::IsTrue(GameApp::ShieldRadiusMeters(Shape(), 130.0f) > 47.0f);
    const std::array<float, 3> struck = GameApp::ShieldPointAt(Shape(), 130.0f, 0.5 * 3.14159265358979, 0.5f);
    Assert::AreEqual(70.0f, struck[2], 1e-3f, L"A strike lands on the capsule");
    Assert::AreEqual(65.0f, struck[1], 1e-3f, L"half way up its straight length");
  }

  TEST_METHOD(ACoilNeverReachesPastTheCapsuleAtAnyStationHeight)
  {
    // The coils carry the field's currents inside it (D193): at every station height and level, drawn from the baked
    // table's boxes, a coil's radius is inside the capsule's, and both are drawn at the same share across.
    const NeuronClient::ModelTable& table = StationTable();
    const auto radius = [&](const NeuronClient::MeshInstance& _instance)
    {
      const NeuronClient::ModelPart& part = table.parts[_instance.part];
      return std::max(part.boundsMax[0] * _instance.world[0], part.boundsMax[2] * _instance.world[10]);
    };
    for (int tens = 4; tens <= 120; ++tens)
    {
      const float meters = 10.0f * static_cast<float>(tens);
      for (int level = 1; level <= GameApp::SHIELD_TOP_LEVEL; ++level)
      {
        const std::vector<NeuronClient::MeshInstance> shield = GameApp::PlaceShield(table, meters, level, std::nullopt);
        Assert::AreEqual(static_cast<std::size_t>(level) + 1, shield.size());
        Assert::AreEqual(static_cast<std::uint32_t>(NeuronClient::StationPart::ShieldField), table.parts[shield.front().part].partId);
        const float capsule = radius(shield.front());
        Assert::AreEqual(GameApp::ShieldRadiusMeters(Shape(), meters), capsule, 0.5f, L"the capsule as wide as its strikes land");
        for (std::size_t coil = 1; coil < shield.size(); ++coil)
        {
          Assert::AreEqual(static_cast<std::uint32_t>(NeuronClient::StationPart::ShieldCoil), table.parts[shield[coil].part].partId);
          Assert::IsTrue(radius(shield[coil]) < capsule, L"a coil inside the capsule");
        }
      }
    }
  }

  TEST_METHOD(AStrongerShieldHoldsMorePlasmaAndGlowsBrighter)

  {
    for (int level = 1; level < GameApp::SHIELD_TOP_LEVEL; ++level)
    {
      Assert::IsTrue(GameApp::ShieldGlowAtRest(level + 1) > GameApp::ShieldGlowAtRest(level));
    }
    Assert::AreEqual(GameApp::ShieldGlowAtRest(1), GameApp::ShieldGlowAtRest(0));
    Assert::AreEqual(GameApp::ShieldGlowAtRest(5), GameApp::ShieldGlowAtRest(9));
    // Almost unseen at rest: face on through both walls, a few of the frame's 255 steps at the top level.
    Assert::IsTrue(2.0f * GameApp::ShieldGlowAtRest(5) * 255.0f < 4.0f);
  }

  TEST_METHOD(TheCalloutsAnchorIsTheRimOfTheNearestCoil)
  {
    // D313: the Shield's callout ends on the coil the player sees: the one nearest the height asked, at the reach of the
    // coil's part as PlaceShield stretches it across, on the side asked.
    const NeuronClient::ModelTable& table = StationTable();
    const NeuronClient::ModelPart& coil =
      table.parts[table.Find(static_cast<std::uint32_t>(NeuronClient::StationPart::ShieldCoil)).value_or(0)];
    constexpr float STATION_METERS = 600.0f;
    const std::vector<float> heights = GameApp::ShieldCoilHeights(Shape(), STATION_METERS, 3, std::nullopt);
    Assert::AreEqual(std::size_t{3}, heights.size());
    const float across = GameApp::ShieldAcrossShare(STATION_METERS);
    for (std::size_t index = 0; index < heights.size(); ++index)
    {
      const std::optional<std::array<float, 3>> right =
        GameApp::ShieldCoilRim(table, STATION_METERS, 3, std::nullopt, heights[index] + 1.0f, 1.0f);
      const std::optional<std::array<float, 3>> left =
        GameApp::ShieldCoilRim(table, STATION_METERS, 3, std::nullopt, heights[index] - 1.0f, -1.0f);
      Assert::IsTrue(right.has_value() && left.has_value());
      Assert::AreEqual(heights[index], (*right)[1], 0.001f, L"The nearest coil");
      Assert::AreEqual(heights[index], (*left)[1], 0.001f);
      Assert::AreEqual(coil.boundsMax[0] * across, (*right)[0], 0.001f, L"Its rim, on the right");
      Assert::AreEqual(coil.boundsMin[0] * across, (*left)[0], 0.001f, L"and on the left");
      Assert::AreEqual(0.0f, (*right)[2], 0.0f);
    }
    // Below the lowest coil, the lowest; with no Shield, none.
    Assert::AreEqual(heights.front(),
                     GameApp::ShieldCoilRim(table, STATION_METERS, 3, std::nullopt, 0.0f, 1.0f).value_or(std::array<float, 3>{})[1],
                     0.001f);
    Assert::IsFalse(GameApp::ShieldCoilRim(table, STATION_METERS, 0, std::nullopt, 0.0f, 1.0f).has_value());
  }
};

} // namespace GameAppTests
