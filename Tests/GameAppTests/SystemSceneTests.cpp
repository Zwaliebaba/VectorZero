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
#include <cstdint>
#include <cstring>
#include <format>
#include <initializer_list>
#include <map>
#include <numbers>
#include <optional>
#include <string>
#include <string_view>
#include <utility>
#include <vector>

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

/// The scales from _from up to, not including, _to, each _factor times the one before: a zoom swept
/// in even steps.
[[nodiscard]] std::vector<double> Sweep(double _from, double _to, double _factor)
{
  std::vector<double> scales;
  while (_from < _to)
  {
    scales.push_back(_from);
    _from *= _factor;
  }
  return scales;
}

/// A scene of _system on day 2, looking at _focus at _metersPerMillimeter, on the desktop.
struct SceneAt
{
  NeuronClient::PerspectiveCamera camera;
  GameApp::SystemScene scene;
};

[[nodiscard]] SceneAt Scene(const CommonLogic::StarSystem& _system, CommonLogic::Vec2 _focus, double _metersPerMillimeter,
                            double _timeSeconds = DAY_TWO_SECONDS)
{
  GameApp::SystemCamera state;
  state.Frame(_focus, _metersPerMillimeter, _system, _timeSeconds);
  SceneAt at;
  at.camera = state.CameraAt(_system, _timeSeconds, DESKTOP, DESKTOP_PIXELS_PER_MILLIMETER);
  GameApp::SceneInput input;
  input.system = &_system;
  input.timeSeconds = _timeSeconds;
  input.camera = &at.camera;
  input.pixelsPerMillimeter = DESKTOP_PIXELS_PER_MILLIMETER;
  input.home = _system.FindBody("Cradle");
  input.measure = [](std::wstring_view _text, bool _name)
  { return NeuronClient::Size{static_cast<float>(_text.size()) * (_name ? 8.0f : 6.0f), _name ? 14.0f : 11.0f}; };
  at.scene = GameApp::BuildSystemScene(input);
  return at;
}

/// A view that zooms, pinches and turns as the map's does, building each frame from the last one's
/// latches: for the sweeps of M36 and D228.
struct Viewer
{
  explicit Viewer(const CommonLogic::StarSystem& _system)
    : system(&_system)
  {
  }

  const CommonLogic::StarSystem* system = nullptr;
  NeuronClient::Size viewport = DESKTOP;
  double pixelsPerMillimeter = DESKTOP_PIXELS_PER_MILLIMETER;
  GameApp::SystemCamera camera;
  GameApp::SceneMemory memory;
  std::optional<double> clockSeconds;
  std::vector<NeuronClient::Rect> covered;

  void Look(CommonLogic::Vec2 _focus, double _metersPerMillimeter, double _turnRadians = 0.0)
  {
    camera.SetViewport(viewport, pixelsPerMillimeter);
    camera.Frame(_focus, _metersPerMillimeter, *system, DAY_TWO_SECONDS);
    camera.SetAngles(_turnRadians, camera.TiltRadians());
  }
  [[nodiscard]] GameApp::SystemScene Build()
  {
    const NeuronClient::PerspectiveCamera view = camera.CameraAt(*system, DAY_TWO_SECONDS, viewport, pixelsPerMillimeter);
    GameApp::SceneInput input;
    input.system = system;
    input.timeSeconds = DAY_TWO_SECONDS;
    input.camera = &view;
    input.pixelsPerMillimeter = pixelsPerMillimeter;
    input.home = system->FindBody("Cradle");
    input.memory = &memory;
    input.clockSeconds = clockSeconds;
    input.covered = covered;
    input.measure = [](std::wstring_view _text, bool _name)
    { return NeuronClient::Size{static_cast<float>(_text.size()) * (_name ? 8.0f : 6.0f), _name ? 14.0f : 11.0f}; };
    GameApp::SystemScene scene = GameApp::BuildSystemScene(input);
    memory = scene.memory;
    return scene;
  }
};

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

/// The moons the scene draws round the primary named _primary.
[[nodiscard]] std::size_t MoonsOf(const GameApp::SystemScene& _scene, std::wstring_view _primary)
{
  const auto primary = std::ranges::find_if(_scene.discs, [&](const SceneDisc& _disc)
                                            { return _disc.kind == GameApp::SceneDiscKind::Primary && _disc.name == _primary; });
  Assert::IsTrue(primary != _scene.discs.end());
  const auto at = static_cast<std::size_t>(primary - _scene.discs.begin());
  return static_cast<std::size_t>(std::ranges::count_if(_scene.discs, [&](const SceneDisc& _disc) { return _disc.primary == at; }));
}

} // namespace

// D200, Game/System-Map-Look.md 2.18, ADR-045: what the 3D system view draws, built from the known system.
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
    // the full system draws Hollin's three known moons, and no base, ring or tag.
    const CommonLogic::StarSystem known = CommonLogic::MakeValen();
    const SceneAt full = Scene(known, {}, FULL_SYSTEM);
    Assert::AreEqual(std::size_t{3}, MoonsOf(full.scene, L"Hollin"));
    Assert::IsTrue(std::ranges::any_of(full.scene.tags, [](const GameApp::SceneTag& _tag) { return _tag.name == L"HOLLIN"; }),
                   L"A primary's tag counts no moons (D236)");
    Assert::IsTrue(Named(full.scene, L"Raiders' base") == nullptr);
    const SceneAt mid = Scene(known, HollinAt(known), MID_ZOOM);
    constexpr double BASE_ORBIT = CommonLogic::RAIDER_BASE_FROM_HOLLIN_AU * CommonLogic::METERS_PER_AU;
    Assert::IsTrue(std::ranges::none_of(mid.scene.rings,
                                        [&](const GameApp::SceneRing& _ring) { return std::abs(_ring.radiusMeters - BASE_ORBIT) < 1.0e9; }),
                   L"No ring of the base");
    Assert::AreEqual(std::size_t{3}, MoonsOf(mid.scene, L"Hollin"));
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
    Assert::AreEqual(std::size_t{4}, MoonsOf(leaked.scene, L"Hollin"));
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
        // A moon huddled into its primary's target is reached through its primary (M18, D236); else
        // the finger finds the disc under it, or one drawn at the very same pixel.
        const std::size_t got = under.value_or(at.scene.discs.size());
        const std::size_t means = at.scene.Huddled(index, TARGET_PIXELS) ? disc.primary.value_or(index) : index;
        Assert::IsTrue(got < at.scene.discs.size());
        const SceneDisc& other = at.scene.discs[got < at.scene.discs.size() ? got : index];
        Assert::IsTrue(got == means || std::hypot(other.pixel.x - disc.pixel.x, other.pixel.y - disc.pixel.y) < 0.5f);
        ++picked;
      }
      Assert::IsTrue(picked >= 3, L"Something to pick at every zoom");
    }
  }

  TEST_METHOD(EveryMoonIsDrawnWhereItIsAtEveryZoom)
  {
    // D236: nothing folds. At the mid zoom Cradle is drawn where it is, inside Hollin's target, and
    // huddled; in Hollin's group it stands apart and is tagged.
    const CommonLogic::StarSystem valen = CommonLogic::MakeValen();
    const SceneAt mid = Scene(valen, HollinAt(valen), MID_ZOOM);
    const SceneAt group = Scene(valen, HollinAt(valen), HOLLIN_GROUP);
    for (const SceneAt* at : {&mid, &group})
    {
      for (const std::wstring_view moon : {L"Cradle", L"Veil", L"Marrow"})
      {
        const SceneDisc* disc = Named(at->scene, moon);
        Assert::IsTrue(disc != nullptr && disc->depth > 0.0 && disc->primary.has_value(), L"Every moon is in the scene, in front");
      }
    }
    const auto indexOf = [](const GameApp::SystemScene& _scene, std::wstring_view _name)
    { return static_cast<std::size_t>(Named(_scene, _name) - _scene.discs.data()); };
    Assert::IsTrue(mid.scene.Huddled(indexOf(mid.scene, L"Cradle"), TARGET_PIXELS), L"At the mid zoom Cradle is inside Hollin's target");
    Assert::IsFalse(mid.scene.Huddled(indexOf(mid.scene, L"Marrow"), TARGET_PIXELS), L"Marrow, 0.6 AU out, is apart");
    Assert::IsFalse(group.scene.Huddled(indexOf(group.scene, L"Cradle"), TARGET_PIXELS), L"In Hollin's group it is apart");
    Assert::IsTrue(std::ranges::any_of(group.scene.tags, [](const GameApp::SceneTag& _tag) { return _tag.name == L"CRADLE"; }));
  }

  TEST_METHOD(APickChangesOnceInAOneWayPinch)
  {
    // M17, D236: a finger held on Cradle while the view pinches out about it, out to the widest, goes
    // from Cradle to Hollin once, as Cradle comes inside Hollin's target, and never back.
    const CommonLogic::StarSystem valen = CommonLogic::MakeValen();
    Viewer viewer(valen);
    viewer.Look(HollinAt(valen), HOLLIN_GROUP);
    GameApp::SystemScene scene = viewer.Build();
    const SceneDisc* cradle = Named(scene, L"Cradle");
    Assert::IsTrue(cradle != nullptr);
    const NeuronClient::Point finger = cradle != nullptr ? cradle->pixel : NeuronClient::Point{};
    std::optional<std::wstring> was;
    int changes = 0;
    std::vector<std::wstring> seen;
    for (int step = 0; step < 40; ++step)
    {
      const std::optional<std::size_t> under = scene.Pick(finger, TARGET_PIXELS);
      const std::wstring now = under.has_value() ? scene.discs[*under].name : std::wstring(L"nothing");
      if (was.has_value() && *was != now)
      {
        ++changes;
      }
      if (seen.empty() || seen.back() != now)
      {
        seen.push_back(now);
      }
      was = now;
      viewer.camera.Pinch(finger, {}, 1.0 / 1.25, valen, DAY_TWO_SECONDS);
      scene = viewer.Build();
    }
    Assert::IsTrue(seen.size() == 2 && seen.front() == L"Cradle" && seen.back() == L"Hollin", L"Cradle, then Hollin");
    Assert::AreEqual(1, changes);
  }

  TEST_METHOD(NothingAppearsOrGoesAsTheViewZooms)
  {
    // D236, amending M36: in a sweep of 1.10x steps from Hollin's group out past the system, every
    // moon is in the scene and in front at every step, as a sphere, a point, or both, at weights that
    // add up to one. None is ever taken away.
    const CommonLogic::StarSystem valen = CommonLogic::MakeValen();
    Viewer viewer(valen);
    for (const double scale : Sweep(HOLLIN_GROUP, 1.0e11, 1.10))
    {
      viewer.Look(HollinAt(valen), scale);
      const GameApp::SystemScene scene = viewer.Build();
      for (const char* moon : {"Cradle", "Veil", "Marrow"})
      {
        const std::wstring name(moon, moon + std::strlen(moon));
        const auto disc = std::ranges::find_if(scene.discs, [&](const SceneDisc& _disc) { return _disc.body == valen.FindBody(moon); });
        Assert::IsTrue(disc != scene.discs.end(), std::format(L"{} at {}", name, scale).c_str());
        Assert::IsTrue(disc != scene.discs.end() && disc->depth > 0.0, std::format(L"{} in front at {}", name, scale).c_str());
        Assert::IsTrue(disc != scene.discs.end() && disc->sphere >= 0.0f && disc->sphere <= 1.0f);
      }
    }
  }

  TEST_METHOD(ATagFadesOutOfTheRoomItLost)
  {
    // D228: a tag whose room is taken while its body stays drawn fades out over 0.2 s on the clock,
    // where it stood and holding no room; with no clock it goes at once.
    const CommonLogic::StarSystem valen = CommonLogic::MakeValen();
    for (const bool clocked : {true, false})
    {
      Viewer viewer(valen);
      viewer.Look(HollinAt(valen), 2.0e8);
      viewer.clockSeconds = clocked ? std::optional<double>{10.0} : std::nullopt;
      const GameApp::SystemScene open = viewer.Build();
      Assert::IsFalse(open.tags.empty(), L"Tags with room");
      Assert::IsFalse(open.fading);
      viewer.covered = {{0.0f, 0.0f, viewer.viewport.width, viewer.viewport.height}};
      viewer.clockSeconds = clocked ? std::optional<double>{10.1} : std::nullopt;
      const GameApp::SystemScene half = viewer.Build();
      if (!clocked)
      {
        Assert::IsTrue(half.tags.empty(), L"Without a clock a tag goes at once");
        continue;
      }
      Assert::AreEqual(open.tags.size(), half.tags.size(), L"Every tag still drawn, fading");
      for (std::size_t index = 0; index < half.tags.size(); ++index)
      {
        Assert::IsTrue(half.tags[index].roomless);
        Assert::AreEqual(0.5f, half.tags[index].alpha, 0.01f, L"Half way out at 0.1 s");
      }
      Assert::IsTrue(half.fading, L"The next frame moves it on");
      viewer.clockSeconds = 10.25;
      const GameApp::SystemScene gone = viewer.Build();
      Assert::IsTrue(gone.tags.empty(), L"Gone after 0.2 s");
      Assert::IsFalse(gone.fading);
    }
  }

  TEST_METHOD(RingsFadeInMillimetres)
  {
    // M41: a ring's size is its diameter in millimetres at its centre's depth, so the same ring at the
    // same scale measures the same on the phone, the tablet and the desktop; and a ring fades by exactly
    // smoothstep(1.3, 4.3 mm) x (1 - smoothstep(12, 40 view widths)).
    const CommonLogic::StarSystem valen = CommonLogic::MakeValen();
    const auto smooth = [](double _low, double _high, double _value)
    {
      const double t = std::clamp((_value - _low) / (_high - _low), 0.0, 1.0);
      return t * t * (3.0 - 2.0 * t);
    };
    struct Device
    {
      NeuronClient::Size viewport;
      double perMillimeter;
    };
    const std::array<Device, 3> devices = {Device{{700.0f, 1'500.0f}, 10.0}, Device{{2'750.0f, 1'830.0f}, 10.0},
                                           Device{DESKTOP, DESKTOP_PIXELS_PER_MILLIMETER}};
    int checked = 0;
    for (const double scale : {HOLLIN_GROUP, MID_ZOOM, 5.0e9, FULL_SYSTEM})
    {
      std::vector<std::pair<double, double>> sizes; // each ring's radius and diameter on the first device
      for (std::size_t device = 0; device < devices.size(); ++device)
      {
        Viewer viewer(valen);
        viewer.viewport = devices[device].viewport;
        viewer.pixelsPerMillimeter = devices[device].perMillimeter;
        viewer.Look(HollinAt(valen), scale);
        const GameApp::SystemScene scene = viewer.Build();
        const double viewWidth = devices[device].viewport.width / devices[device].perMillimeter;
        for (const GameApp::SceneRing& ring : scene.rings)
        {
          if (ring.centerMeters.x == 0.0 && ring.centerMeters.y == 0.0)
          {
            const double expected =
              smooth(GameApp::RING_FADE_IN_LEAST_MILLIMETERS, GameApp::RING_FADE_IN_MOST_MILLIMETERS, ring.diameterMillimeters) *
              (1.0 - smooth(viewWidth * GameApp::RING_FADE_OUT_LEAST_WIDTHS, viewWidth * GameApp::RING_FADE_OUT_MOST_WIDTHS,
                            ring.diameterMillimeters));
            Assert::AreEqual(expected, static_cast<double>(ring.alpha), 1e-5);
            ++checked;
          }
          if (device == 0)
          {
            sizes.emplace_back(ring.radiusMeters, ring.diameterMillimeters);
            continue;
          }
          const auto same = std::ranges::find_if(sizes, [&](const auto& _size) { return std::abs(_size.first - ring.radiusMeters) < 1.0; });
          if (same != sizes.end())
          {
            Assert::AreEqual(1.0, ring.diameterMillimeters / same->second, 2e-3, L"The same size in mm on every device");
          }
        }
      }
    }
    Assert::IsTrue(checked > 0);
  }

  TEST_METHOD(TheStarHandsOff)
  {
    // M42: as the view moves off the star, its light rises at the edge from e = 0.3 to full at 1.0 and
    // its tag moves to the edge past 0.5; the star is never tagged in the view and at the edge at once.
    const CommonLogic::StarSystem valen = CommonLogic::MakeValen();
    const auto smooth = [](double _low, double _high, double _value)
    {
      const double t = std::clamp((_value - _low) / (_high - _low), 0.0, 1.0);
      return t * t * (3.0 - 2.0 * t);
    };
    std::array<bool, 3> passed = {false, false, false}; // e about 0.3, 0.5 and 1.0 were seen
    for (int step = 0; step < 750; ++step)              // 0 to 3e12 m in steps of 4e9
    {
      const double x = step * 4.0e9;
      Viewer viewer(valen);
      viewer.Look({x, 0.0}, 5.0e9);
      const GameApp::SystemScene scene = viewer.Build();
      const bool inView =
        std::ranges::any_of(scene.tags, [&](const GameApp::SceneTag& _tag) { return scene.discs[_tag.disc].kind == SceneDiscKind::Star; });
      if (!scene.starEdge.has_value())
      {
        continue;
      }
      const double e = scene.starEdge->outside;
      Assert::IsTrue(e > GameApp::SCENE_STAR_EDGE_LEAST_OUTSIDE, L"No edge light within 0.3");
      Assert::AreEqual(smooth(0.3, 1.0, e), static_cast<double>(scene.starEdge->glow), 1e-5);
      Assert::AreEqual(e > 0.5, scene.starEdge->tagged);
      Assert::IsFalse(inView && scene.starEdge->tagged, L"Never tagged twice");
      passed[0] = passed[0] || std::abs(e - 0.3) < 0.05;
      passed[1] = passed[1] || std::abs(e - 0.5) < 0.05;
      passed[2] = passed[2] || std::abs(e - 1.0) < 0.05;
    }
    Assert::IsTrue(passed[0] && passed[1] && passed[2], L"The sweep passed e = 0.3, 0.5 and 1.0");
  }

  TEST_METHOD(SpheresAndPointsCrossFade)
  {
    // M39: a body between 0.5 and 0.7 mm in drawn radius is both, at weights that add up to one; and its
    // tap target does not change through the fade.
    const CommonLogic::StarSystem valen = CommonLogic::MakeValen();
    int between = 0;
    for (const double scale : Sweep(HOLLIN_GROUP, FULL_SYSTEM, 1.10))
    {
      Viewer viewer(valen);
      viewer.Look(HollinAt(valen), scale);
      const GameApp::SystemScene scene = viewer.Build();
      for (std::size_t index = 0; index < scene.discs.size(); ++index)
      {
        const SceneDisc& disc = scene.discs[index];
        const double radius = disc.radiusPixels / DESKTOP_PIXELS_PER_MILLIMETER;
        if (disc.depth <= 0.0)
        {
          continue;
        }
        if (radius <= 0.5)
        {
          Assert::AreEqual(0.0f, disc.sphere);
        }
        else if (radius >= 0.7)
        {
          Assert::AreEqual(1.0f, disc.sphere);
        }
        else
        {
          ++between;
          Assert::IsTrue(disc.sphere > 0.0f && disc.sphere < 1.0f);
          if (disc.pixel.x > 0.0f && disc.pixel.x < DESKTOP.width && disc.pixel.y > 0.0f && disc.pixel.y < DESKTOP.height)
          {
            // The same 9 mm target as before and after.
            const NeuronClient::Point edge = {disc.pixel.x + TARGET_PIXELS * 0.5f - 0.5f, disc.pixel.y};
            const std::optional<std::size_t> under = scene.Pick(edge, TARGET_PIXELS);
            Assert::IsTrue(under.has_value());
          }
        }
      }
    }
    Assert::IsTrue(between > 0, L"Some body passed through the fade");
  }

  TEST_METHOD(TheStarIsFindableOffTheView)
  {
    const CommonLogic::StarSystem valen = CommonLogic::MakeValen();
    const SceneAt full = Scene(valen, {}, FULL_SYSTEM);
    Assert::IsFalse(full.scene.starEdge.has_value(), L"In the full system the star is in view");
    const SceneAt mid = Scene(valen, HollinAt(valen), MID_ZOOM);
    Assert::IsTrue(mid.scene.starEdge.has_value());
    Assert::IsTrue(mid.scene.starEdge.has_value() && mid.scene.starEdge->text == L"VALEN · 8.59 AU", L"In the card's words");
    const NeuronClient::Point edge = mid.scene.starEdge.has_value() ? mid.scene.starEdge->pixel : NeuronClient::Point{};
    Assert::IsTrue(edge.x < DESKTOP.width * 0.5f, L"Valen is sunward of Hollin: its light rises on the left");
  }

  TEST_METHOD(TheLightRingsStandAtRoundTimesAndNoStepOfTheZoomPopsOne)
  {
    // M56: 5 minutes of light is 0.6 AU, at any scale of the view; twice the delay, half as far; none
    // where light takes no time. In steps of 1.10x no ring moves its opacity by more than 0.25 (M36).
    constexpr double FIVE_MINUTES_METERS = 300.0 * CommonLogic::SPEED_OF_LIGHT_METERS_PER_SECOND;
    const auto five = [](std::int32_t _delay)
    {
      const std::vector<GameApp::SceneLightRing> rings = GameApp::SceneLightRings(FIVE_MINUTES_METERS * 3.0, _delay);
      const auto at = std::ranges::find(rings, std::int64_t{300'000}, &GameApp::SceneLightRing::milliseconds);
      Assert::IsTrue(at != rings.end());
      return at != rings.end() ? at->radiusMeters : 0.0;
    };
    Assert::AreEqual(FIVE_MINUTES_METERS, five(100), 1.0);
    Assert::AreEqual(FIVE_MINUTES_METERS * 0.5, five(200), 1.0);
    Assert::IsTrue(GameApp::SceneLightRings(FIVE_MINUTES_METERS, 0).empty(), L"No delay, no rings");
    std::map<std::int64_t, float> last;
    for (int step = 0; step < 145; ++step) // to 100 million million metres
    {
      const double across = 1.0e8 * std::pow(1.10, step);
      const std::vector<GameApp::SceneLightRing> rings = GameApp::SceneLightRings(across, 100);
      Assert::IsTrue(rings.size() <= 6, L"A few at a time");
      std::map<std::int64_t, float> now;
      for (const GameApp::SceneLightRing& ring : rings)
      {
        now[ring.milliseconds] = ring.alpha;
      }
      std::map<std::int64_t, float> both = now;
      both.insert(last.begin(), last.end());
      for (const auto& [milliseconds, unused] : both)
      {
        const float before = last.contains(milliseconds) ? last.at(milliseconds) : 0.0f;
        const float after = now.contains(milliseconds) ? now.at(milliseconds) : 0.0f;
        Assert::IsTrue(last.empty() || std::abs(after - before) <= 0.25f, L"Nothing pops");
      }
      last = now;
    }
    Assert::AreEqual(std::wstring(L"light in 0.5 s"), GameApp::SceneLightRingText(500));
    Assert::AreEqual(std::wstring(L"light in 30 s"), GameApp::SceneLightRingText(30'000));
    Assert::AreEqual(std::wstring(L"light in 5 min"), GameApp::SceneLightRingText(300'000));
    Assert::AreEqual(std::wstring(L"light in 2 h"), GameApp::SceneLightRingText(7'200'000));
  }

  TEST_METHOD(ATrailLiesBehindWhatItFollows)
  {
    // M55: each ring knows what goes round on it, where on it that is, and which way round it came from.
    const CommonLogic::StarSystem valen = CommonLogic::MakeValen();
    const SceneAt group = Scene(valen, HollinAt(valen), HOLLIN_GROUP);
    const SceneAt later = Scene(valen, HollinAt(valen), HOLLIN_GROUP, DAY_TWO_SECONDS + 60.0);
    int followed = 0;
    for (const GameApp::SceneRing& ring : group.scene.rings)
    {
      const auto mover =
        std::ranges::find_if(group.scene.discs, [&](const SceneDisc& _disc) { return GameApp::SceneKeyOf(_disc) == ring.mover; });
      const auto after =
        std::ranges::find_if(later.scene.rings, [&](const GameApp::SceneRing& _ring) { return _ring.mover == ring.mover; });
      if (mover == group.scene.discs.end() || after == later.scene.rings.end())
      {
        continue;
      }
      const CommonLogic::Vec2 at =
        ring.centerMeters + CommonLogic::Vec2{std::cos(ring.moverRadians), std::sin(ring.moverRadians)} * ring.radiusMeters;
      Assert::IsTrue(CommonLogic::Distance(at, mover->worldMeters) < ring.radiusMeters * 1.0e-6, L"On its orbit, where the disc is");
      const double turned = std::remainder(after->moverRadians - ring.moverRadians, 2.0 * std::numbers::pi);
      Assert::IsTrue(turned * ring.behindRadians < 0.0, L"The trail lies the way it came from");
      ++followed;
    }
    Assert::IsTrue(followed >= 2, L"Cradle and Veil at least");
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
