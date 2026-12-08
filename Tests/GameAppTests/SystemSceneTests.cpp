#include "pch.h"

#include "PerspectiveCamera.h"
#include "SystemCamera.h"
#include "SystemScene.h"
#include "Tuning.h"
#include "Units.h"
#include "Valen.h"

#include <algorithm>
#include <array>
#include <cmath>
#include <cstddef>
#include <initializer_list>
#include <optional>
#include <string>
#include <string_view>
#include <utility>

using namespace Microsoft::VisualStudio::CppUnitTestFramework;
using GameApp::SceneDisc;
using GameApp::SceneDiscKind;

namespace GameAppTests
{

namespace
{

constexpr NeuronClient::Size DESKTOP = {1'920.0f, 1'080.0f};
constexpr double DESKTOP_PIXELS_PER_MILLIMETER = 1'920.0 / 508.0;
constexpr double DAY_TWO_SECONDS = 48'360.0; // day 2 at 08:26
constexpr double FULL_SYSTEM = 3.475e10;     // the four mockup views' scales, in m/mm
constexpr double MID_ZOOM = 5.6e8;
constexpr double HOLLIN_GROUP = 1.4e7;
constexpr float TARGET_PIXELS = 34.0f; // 9 mm at the desktop's density

/// A scene of _system on day 2, looking at _focus at _metersPerMillimeter, on the desktop.
struct SceneAt
{
  NeuronClient::PerspectiveCamera camera;
  GameApp::SystemScene scene;
};

[[nodiscard]] SceneAt Scene(const CommonLogic::StarSystem& _system, CommonLogic::Vec2 _focus, double _metersPerMillimeter)
{
  GameApp::SystemCamera state;
  state.Frame(_focus, _metersPerMillimeter, _system, DAY_TWO_SECONDS);
  SceneAt at;
  at.camera = state.CameraAt(_system, DAY_TWO_SECONDS, DESKTOP, DESKTOP_PIXELS_PER_MILLIMETER);
  GameApp::SceneInput input;
  input.system = &_system;
  input.timeSeconds = DAY_TWO_SECONDS;
  input.camera = &at.camera;
  input.pixelsPerMillimeter = DESKTOP_PIXELS_PER_MILLIMETER;
  input.home = _system.FindBody("Cradle");
  input.measure = [](std::wstring_view _text, bool _name)
  { return NeuronClient::Size{static_cast<float>(_text.size()) * (_name ? 8.0f : 6.0f), _name ? 14.0f : 11.0f}; };
  at.scene = GameApp::BuildSystemScene(input);
  return at;
}

[[nodiscard]] CommonLogic::Vec2 HollinAt(const CommonLogic::StarSystem& _system)
{
  const std::optional<CommonLogic::GroupId> hollin = _system.FindGroup("Hollin");
  Assert::IsTrue(hollin.has_value());
  return _system.GroupCenterAt(hollin.value_or(CommonLogic::GroupId{}), DAY_TWO_SECONDS);
}

[[nodiscard]] const SceneDisc* Named(const GameApp::SystemScene& _scene, std::wstring_view _name)
{
  const auto found = std::ranges::find_if(_scene.discs, [&](const SceneDisc& _disc) { return _disc.name == _name; });
  return found == _scene.discs.end() ? nullptr : &*found;
}

} // namespace

// D200, Overhaul 2.18, ADR-045: what the 3D system view draws, built from the known system.
TEST_CLASS(SystemSceneTests)
{
public:
  TEST_METHOD(TheOrderOfTrueRadiiHoldsAtEveryZoom)
  {
    // Valen, Hollin, Veil, Cradle, Tessaly Reach, Marrow: a larger body is drawn larger at every scale.
    const std::array<double, 6> radii = {GameApp::SCENE_SUN_RADIUS_KILOMETERS,         CommonLogic::HOLLIN_RADIUS_KILOMETERS,
                                         CommonLogic::VEIL_RADIUS_KILOMETERS,          CommonLogic::CRADLE_RADIUS_KILOMETERS,
                                         CommonLogic::TESSALY_REACH_RADIUS_KILOMETERS, CommonLogic::MARROW_RADIUS_KILOMETERS};
    for (int step = 0; step <= 40; ++step)
    {
      const double scale = GameApp::SYSTEM_VIEW_CLOSEST_METERS_PER_MILLIMETER *
                           std::pow(GameApp::SYSTEM_VIEW_WIDEST_METERS_PER_MILLIMETER / GameApp::SYSTEM_VIEW_CLOSEST_METERS_PER_MILLIMETER,
                                    static_cast<double>(step) / 40.0);
      for (std::size_t index = 1; index < radii.size(); ++index)
      {
        Assert::IsTrue(GameApp::SceneRadiusMillimeters(radii[index - 1], scale) > GameApp::SceneRadiusMillimeters(radii[index], scale));
      }
    }
    // And in the scenes of the mockups' three zooms: the star, then Hollin, then every moon.
    const CommonLogic::StarSystem valen = CommonLogic::MakeValen();
    for (const auto& [focus, scale] :
         {std::pair{CommonLogic::Vec2{}, FULL_SYSTEM}, std::pair{HollinAt(valen), MID_ZOOM}, std::pair{HollinAt(valen), HOLLIN_GROUP}})
    {
      const SceneAt at = Scene(valen, focus, scale);
      const SceneDisc* star = Named(at.scene, L"Valen");
      const SceneDisc* hollin = Named(at.scene, L"Hollin");
      Assert::IsTrue(star != nullptr && hollin != nullptr);
      Assert::IsTrue(star->radiusMillimeters > hollin->radiusMillimeters);
      for (const std::wstring_view moon : {L"Cradle", L"Veil", L"Marrow"})
      {
        const SceneDisc* disc = Named(at.scene, moon);
        Assert::IsTrue(disc != nullptr && disc->radiusMillimeters < hollin->radiusMillimeters);
      }
    }
  }

  TEST_METHOD(EachMoonIsAQuarterToASixthOfItsPrimary)
  {
    // Where the rule governs, which is wider than about 1.4e6 m/mm, below which Hollin's true size
    // takes over and its moons are smaller still.
    for (int step = 0; step <= 30; ++step)
    {
      const double scale = 1.5e6 * std::pow(GameApp::SYSTEM_VIEW_WIDEST_METERS_PER_MILLIMETER / 1.5e6, static_cast<double>(step) / 30.0);
      const double hollin = GameApp::SceneRadiusMillimeters(CommonLogic::HOLLIN_RADIUS_KILOMETERS, scale);
      for (const double moon :
           {CommonLogic::VEIL_RADIUS_KILOMETERS, CommonLogic::CRADLE_RADIUS_KILOMETERS, CommonLogic::MARROW_RADIUS_KILOMETERS})
      {
        const double share = GameApp::SceneRadiusMillimeters(moon, scale) / hollin;
        Assert::IsTrue(share >= 1.0 / 6.0 && share <= 1.0 / 4.0, L"A quarter to a sixth");
      }
    }
    const double closest = GameApp::SYSTEM_VIEW_CLOSEST_METERS_PER_MILLIMETER;
    Assert::IsTrue(GameApp::SceneRadiusMillimeters(CommonLogic::VEIL_RADIUS_KILOMETERS, closest) <
                   GameApp::SceneRadiusMillimeters(CommonLogic::HOLLIN_RADIUS_KILOMETERS, closest) / 4.0);
    Assert::AreEqual(78.6, GameApp::SceneRadiusMillimeters(CommonLogic::HOLLIN_RADIUS_KILOMETERS, closest), 1e-9,
                     L"Close in Hollin is its true size: never drawn smaller than it is");
  }

  TEST_METHOD(OnlyWhatTheSeatKnowsIsShown)
  {
    // On day 2 the seat knows Hollin's group, Marrow and Tessaly Reach, not the raiders' base (D58):
    // the full system folds Hollin's three known moons, and draws no base, ring or tag.
    const CommonLogic::StarSystem known = CommonLogic::MakeValen();
    const SceneAt full = Scene(known, {}, FULL_SYSTEM);
    const SceneDisc* hollin = Named(full.scene, L"Hollin");
    Assert::IsTrue(hollin != nullptr);
    Assert::AreEqual(std::size_t{3}, hollin != nullptr ? hollin->foldedMoons : 0);
    Assert::IsTrue(std::ranges::any_of(full.scene.tags, [](const GameApp::SceneTag& _tag) { return _tag.name == L"HOLLIN  · 3 moons"; }));
    Assert::IsTrue(Named(full.scene, L"Raiders' base") == nullptr);
    const SceneAt mid = Scene(known, HollinAt(known), MID_ZOOM);
    constexpr double BASE_ORBIT = CommonLogic::RAIDER_BASE_FROM_HOLLIN_AU * CommonLogic::METERS_PER_AU;
    Assert::IsTrue(std::ranges::none_of(mid.scene.rings,
                                        [&](const GameApp::SceneRing& _ring) { return std::abs(_ring.radiusMeters - BASE_ORBIT) < 1.0e9; }),
                   L"No ring of the base");
    // At the mid zoom Marrow is drawn apart, and the fold covers Cradle and Veil.
    Assert::IsTrue(std::ranges::any_of(mid.scene.tags, [](const GameApp::SceneTag& _tag) { return _tag.name == L"HOLLIN  · 2 moons"; }));
    for (const SceneAt* at : {&full, &mid})
    {
      Assert::IsTrue(std::ranges::none_of(at->scene.tags, [](const GameApp::SceneTag& _tag) { return _tag.name.starts_with(L"RAIDERS"); }),
                     L"No tag of the base");
    }

    // The scene draws exactly the system it is given: the world's truth, with the base, would count four.
    CommonLogic::StarSystem truth = CommonLogic::MakeValen();
    const std::optional<CommonLogic::GroupId> parent = truth.FindGroup("Hollin");
    const CommonLogic::GroupId base = truth.AddGroup(
      "Raiders' base",
      CommonLogic::Orbit::Circular(BASE_ORBIT, CommonLogic::HOLLIN_GRAVITATIONAL_PARAMETER_CUBIC_METERS_PER_SECOND_SQUARED, 0.0, true),
      parent);
    truth.AddBody("Raiders' base", base, {});
    const SceneAt leaked = Scene(truth, {}, FULL_SYSTEM);
    const SceneDisc* truthHollin = Named(leaked.scene, L"Hollin");
    Assert::AreEqual(std::size_t{4}, truthHollin != nullptr ? truthHollin->foldedMoons : 0);
  }

  TEST_METHOD(ABodyUnderTheFingerIsPickedAtEveryZoom)
  {
    const CommonLogic::StarSystem valen = CommonLogic::MakeValen();
    for (const auto& [focus, scale] :
         {std::pair{CommonLogic::Vec2{}, FULL_SYSTEM}, std::pair{HollinAt(valen), MID_ZOOM}, std::pair{HollinAt(valen), HOLLIN_GROUP}})
    {
      const SceneAt at = Scene(valen, focus, scale);
      std::size_t picked = 0;
      for (std::size_t index = 0; index < at.scene.discs.size(); ++index)
      {
        const SceneDisc& disc = at.scene.discs[index];
        const bool shown =
          disc.depth > 0.0 && disc.pixel.x > 0.0f && disc.pixel.x < DESKTOP.width && disc.pixel.y > 0.0f && disc.pixel.y < DESKTOP.height;
        if (!shown)
        {
          continue;
        }
        const std::optional<std::size_t> under = at.scene.Pick(disc.pixel, TARGET_PIXELS);
        Assert::IsTrue(under.has_value());
        // A folded moon is reached through its primary.
        Assert::AreEqual(disc.foldedInto.value_or(index), under.value_or(at.scene.discs.size()));
        ++picked;
      }
      Assert::IsTrue(picked >= 3, L"Something to pick at every zoom");
    }
  }

  TEST_METHOD(TheMoonsPartAsTheViewZoomsIn)
  {
    const CommonLogic::StarSystem valen = CommonLogic::MakeValen();
    const SceneAt mid = Scene(valen, HollinAt(valen), MID_ZOOM);
    const SceneAt group = Scene(valen, HollinAt(valen), HOLLIN_GROUP);
    const SceneDisc* cradleMid = Named(mid.scene, L"Cradle");
    const SceneDisc* cradleGroup = Named(group.scene, L"Cradle");
    const SceneDisc* marrowMid = Named(mid.scene, L"Marrow");
    Assert::IsTrue(cradleMid != nullptr && cradleGroup != nullptr && marrowMid != nullptr);
    Assert::IsTrue(cradleMid->foldedInto.has_value(), L"At the mid zoom Cradle is within Hollin's disc");
    Assert::IsFalse(marrowMid->foldedInto.has_value(), L"Marrow, 0.6 AU out, is apart");
    Assert::IsFalse(cradleGroup->foldedInto.has_value(), L"In Hollin's group it is apart");
    Assert::IsTrue(std::ranges::any_of(group.scene.tags, [](const GameApp::SceneTag& _tag) { return _tag.name == L"CRADLE"; }));
  }

  TEST_METHOD(TheStarIsFindableOffTheView)
  {
    const CommonLogic::StarSystem valen = CommonLogic::MakeValen();
    const SceneAt full = Scene(valen, {}, FULL_SYSTEM);
    Assert::IsFalse(full.scene.starEdge.has_value(), L"In the full system the star is in view");
    const SceneAt mid = Scene(valen, HollinAt(valen), MID_ZOOM);
    Assert::IsTrue(mid.scene.starEdge.has_value());
    Assert::IsTrue(mid.scene.starEdge.has_value() && mid.scene.starEdge->text == L"VALEN  8.6 AU");
    const NeuronClient::Point edge = mid.scene.starEdge.has_value() ? mid.scene.starEdge->pixel : NeuronClient::Point{};
    Assert::IsTrue(edge.x < DESKTOP.width * 0.5f, L"Valen is sunward of Hollin: its light rises on the left");
  }

  TEST_METHOD(RingsFadeByTheirSizeOnTheScreen)
  {
    const CommonLogic::StarSystem valen = CommonLogic::MakeValen();
    const auto has = [](const GameApp::SystemScene& _scene, double _radius)
    {
      return std::ranges::any_of(_scene.rings,
                                 [&](const GameApp::SceneRing& _ring) { return std::abs(_ring.radiusMeters - _radius) < 1.0; });
    };
    const SceneAt full = Scene(valen, {}, FULL_SYSTEM);
    const SceneAt group = Scene(valen, HollinAt(valen), HOLLIN_GROUP);
    const double hollinOrbit = CommonLogic::HOLLIN_ORBIT_RADIUS_AU * CommonLogic::METERS_PER_AU;
    const double cradleOrbit = CommonLogic::CRADLE_ORBIT_KILOMETERS * 1'000.0;
    Assert::IsTrue(has(full.scene, hollinOrbit), L"Hollin's orbit in the full system");
    Assert::IsFalse(has(full.scene, cradleOrbit), L"Cradle's, a fraction of a pixel there, is not");
    Assert::IsTrue(has(group.scene, cradleOrbit), L"Cradle's in Hollin's group");
    Assert::IsFalse(has(group.scene, hollinOrbit), L"Hollin's, many screens wide there, is not");
  }
};

} // namespace GameAppTests
