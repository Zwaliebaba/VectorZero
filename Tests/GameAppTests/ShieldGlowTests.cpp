#include "pch.h"

#include "DrawList.h"
#include "MeshView.h"
#include "ModelTable.h"
#include "ShieldGlow.h"

#include <array>
#include <optional>

using namespace Microsoft::VisualStudio::CppUnitTestFramework;
using GameApp::StationPace;

namespace GameAppTests
{

namespace
{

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
    GameApp::SetShieldGlow(scene, {1.0, 2.0, 3.0}, {0.0f, 313.0f, 0.0f}, 5, 20'012.5, GameApp::ShieldStrike{{0.0f, 200.0f, 140.0f}, 0.25});
    Assert::AreEqual(3.0f, scene.eye[2]);
    Assert::AreEqual(GameApp::SHIELD_GLOW_COLOR[1], scene.glowColor[1]);
    Assert::AreEqual(GameApp::SHIELD_GLOW_COLOR[2], scene.glowColor[2]);
    Assert::AreEqual(GameApp::ShieldGlowAtRest(5), scene.glowColor[3]);
    Assert::AreEqual(313.0f, scene.glowField[1]);
    Assert::AreEqual(12.5f, scene.glowField[3], 1e-3f, L"The drift is sent wrapped, at a whole number of filament lives");
    Assert::AreEqual(200.0f, scene.glowStrike[1]);
    Assert::AreEqual(0.25f, scene.glowStrike[3]);

    GameApp::SetShieldGlow(scene, {1.0, 2.0, 3.0}, {0.0f, 313.0f, 0.0f}, 5, 1.0, GameApp::ShieldStrike{{0.0f, 200.0f, 140.0f}, 1.0});
    Assert::IsTrue(scene.glowStrike[3] < 0.0f, L"A strike a second old is gone");
    GameApp::SetShieldGlow(scene, {1.0, 2.0, 3.0}, {0.0f, 313.0f, 0.0f}, 5, 1.0, std::nullopt);
    Assert::IsTrue(scene.glowStrike[3] < 0.0f);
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
};

} // namespace GameAppTests
