#include "pch.h"

#include "BaseArt.h"
#include "BaseFixture.h"
#include "BaseModel.h"
#include "BaseScreen.h"
#include "BodyCard.h"
#include "ChamberlainHint.h"
#include "Chronicle.h"
#include "ChronicleSheet.h"
#include "Camera.h"
#include "PerspectiveCamera.h"
#include "DrawList.h"
#include "FirstReport.h"
#include "Framing.h"
#include "Flight.h"
#include "Input.h"
#include "KnownSystem.h"
#include "Ledger.h"
#include "LightDelay.h"
#include "MapMarks.h"
#include "Module.h"
#include "Message.h"
#include "Order.h"
#include "OutpostReport.h"
#include "OutcomeRail.h"
#include "PlaceView.h"
#include "RaidRail.h"
#include "Report.h"
#include "RequestRail.h"
#include "SeatBrief.h"
#include "SeatFeed.h"
#include "SeatText.h"
#include "ShipKind.h"
#include "SimTime.h"
#include "Situation.h"
#include "StarSystem.h"
#include "StrikeReport.h"
#include "SystemScene.h"
#include "SystemBench.h"
#include "SystemScreen.h"
#include "SystemView.h"
#include "SystemZoom.h"
#include "Track.h"
#include "TopBar.h"
#include "Trip.h"
#include "Tuning.h"
#include "Units.h"
#include "Ui.h"

#include <algorithm>
#include <array>
#include <cmath>
#include <cstdint>
#include <cwctype>
#include <format>
#include <limits>
#include <map>
#include <memory>
#include <optional>
#include <set>
#include <span>
#include <stdexcept>
#include <string>
#include <string_view>
#include <utility>
#include <vector>

using namespace Microsoft::VisualStudio::CppUnitTestFramework;
using CommonLogic::BodyId;
using CommonLogic::SimDuration;
using CommonLogic::SimTime;
using GameApp::SystemZoom;
using GameApp::ZoomStage;

namespace GameAppTests
{

namespace
{

constexpr BodyId FIRST{0};
constexpr BodyId SECOND{1};
constexpr SimDuration MINUTE = SimDuration::Minutes(1);

} // namespace

// D100's zoom, without a window (ADR-037).
TEST_CLASS(SystemZoomTests)
{
public:
  TEST_METHOD(ItOpensOnThePlanetScreenWithNoGlide)
  {
    SystemZoom zoom;
    Assert::IsTrue(zoom.Stage() == ZoomStage::Map);
    zoom.Open(FIRST);
    Assert::IsTrue(zoom.Stage() == ZoomStage::Outpost);
    Assert::IsTrue(zoom.Subject() == FIRST);
    Assert::IsFalse(zoom.ShowsMap());
    Assert::AreEqual(1.0, zoom.Closeness(0));
  }

  TEST_METHOD(MapThenEnterThenOutpostThenBack)
  {
    SystemZoom zoom;
    Assert::IsTrue(zoom.Enter(FIRST, 0));
    Assert::IsTrue(zoom.Stage() == ZoomStage::Entering);
    zoom.Tick(GameApp::HANDOFF_MILLISECONDS - 1);
    Assert::IsTrue(zoom.Stage() == ZoomStage::Entering);
    Assert::IsTrue(zoom.RemainingMilliseconds(GameApp::HANDOFF_MILLISECONDS - 1) == 1);
    zoom.Tick(GameApp::HANDOFF_MILLISECONDS);
    Assert::IsTrue(zoom.Stage() == ZoomStage::Outpost);

    Assert::IsTrue(zoom.Leave(1'000));
    Assert::IsTrue(zoom.Stage() == ZoomStage::Leaving);
    Assert::IsTrue(zoom.Subject() == FIRST);
    zoom.Tick(1'000 + GameApp::HANDOFF_MILLISECONDS);
    Assert::IsTrue(zoom.Stage() == ZoomStage::Map);
    Assert::IsFalse(zoom.Subject().has_value());
    Assert::IsFalse(zoom.Leave(2'000), L"The map has nowhere to leave for");
  }

  TEST_METHOD(OutpostToOutpostGoesBodyToBody)
  {
    SystemZoom zoom;
    zoom.Open(FIRST);
    Assert::IsFalse(zoom.Enter(FIRST, 0), L"The handoff is already on it");
    Assert::IsTrue(zoom.Enter(SECOND, 0));
    Assert::IsTrue(zoom.From() == FIRST);
    Assert::IsTrue(zoom.Subject() == SECOND);
    zoom.Tick(GameApp::HANDOFF_MILLISECONDS);
    Assert::IsTrue(zoom.Stage() == ZoomStage::Outpost);
    Assert::IsFalse(zoom.From().has_value());
  }

  TEST_METHOD(OneGlideAtATimeAndAReversalRetargets)
  {
    // M30: a reverse request turns the glide round from where it has reached; every other is dropped.
    SystemZoom zoom;
    Assert::IsTrue(zoom.Enter(FIRST, 0));
    Assert::IsFalse(zoom.Enter(SECOND, 10));
    Assert::IsFalse(zoom.Enter(FIRST, 10));
    constexpr std::int64_t AT = GameApp::HANDOFF_MILLISECONDS / 3;
    const double reached = zoom.Closeness(AT);
    Assert::IsTrue(zoom.Leave(AT));
    Assert::IsTrue(zoom.Stage() == ZoomStage::Leaving);
    Assert::AreEqual(reached, zoom.Closeness(AT), 0.01, L"Leaving starts from the closeness reached");
    Assert::IsTrue(zoom.Closeness(AT + 50) < zoom.Closeness(AT));
    Assert::IsFalse(zoom.Leave(AT + 60));
    Assert::IsFalse(zoom.Enter(SECOND, AT + 60), L"Only the outpost being left can be turned back to");
    const double back = zoom.Closeness(AT + 60);
    Assert::IsTrue(zoom.Enter(FIRST, AT + 60));
    Assert::AreEqual(back, zoom.Closeness(AT + 60), 0.01);
    zoom.Tick(AT + 60 + GameApp::HANDOFF_MILLISECONDS);
    Assert::IsTrue(zoom.Stage() == ZoomStage::Outpost);
    Assert::IsTrue(zoom.Subject() == FIRST);
  }

  TEST_METHOD(ALostOutpostGoesToTheMapWithNoGlide)
  {
    SystemZoom zoom;
    zoom.Open(FIRST);
    static_cast<void>(zoom.Leave(0));
    zoom.Lose();
    Assert::IsTrue(zoom.Stage() == ZoomStage::Map);
    Assert::IsFalse(zoom.Gliding());
    Assert::IsFalse(zoom.Subject().has_value());
  }

  TEST_METHOD(TheGlideEasesAndEndsExactly)
  {
    SystemZoom zoom;
    static_cast<void>(zoom.Enter(FIRST, 0));
    double last = -1.0;
    for (std::int64_t step = 0; step <= GameApp::HANDOFF_MILLISECONDS; step += GameApp::HANDOFF_MILLISECONDS / 10)
    {
      const double closeness = zoom.Closeness(step);
      Assert::IsTrue(closeness >= last);
      last = closeness;
    }
    Assert::AreEqual(0.0, zoom.Closeness(0));
    Assert::AreEqual(0.5, zoom.Closeness(GameApp::HANDOFF_MILLISECONDS / 2), 1e-9);
    Assert::AreEqual(1.0, zoom.Closeness(GameApp::HANDOFF_MILLISECONDS), L"The frame that reaches the end draws exactly 1 (M29)");

    // The scale halves its log at half way, the focus comes to the body as the width does, and each
    // end is the pose it was given, bit for bit (M29).
    const CommonLogic::StarSystem valen = CommonLogic::MakeSystem(CommonLogic::SystemKind::Valen);
    GameApp::MapPose from;
    from.logScale = std::log(1.0e10);
    from.offsetMeters = {1.0e9, 0.0};
    from.turnRadians = 0.25;
    GameApp::MapPose to;
    to.logScale = std::log(1.0e6);
    to.turnRadians = 6.0;
    const GameApp::MapPose half = GameApp::PoseBetween(from, to, 0.5, valen, 0.0);
    Assert::AreEqual(std::log(1.0e8), half.logScale, 1e-12);
    Assert::IsTrue(half.offsetMeters.x > 0.0 && half.offsetMeters.x < from.offsetMeters.x * 0.02);
    Assert::IsTrue(half.turnRadians < 0.25 || half.turnRadians > 6.0, L"The turn takes the shorter way, across zero");
    Assert::IsTrue(GameApp::PoseBetween(from, to, 0.0, valen, 0.0) == from);
    Assert::IsTrue(GameApp::PoseBetween(from, to, 1.0, valen, 0.0) == to);
  }
};

// The system screen (SA.8, ADR-037, ADR-040): the inner system's map, a planet screen per outpost,
// the top bar and its tabs over both, the rail across both and the zoom between them.
TEST_CLASS(SystemScreenTests)
{
public:
  TEST_METHOD(ItOpensOnTheHomeBaseAndTheMapTabGoesOutToTheMap)
  {
    for (const NeuronClient::Size viewport : {SYSTEM_PHONE, SYSTEM_TABLET})
    {
      SystemBench bench(viewport);
      static_cast<void>(bench.Frame());
      Assert::IsTrue(bench.screen.Zoom().Stage() == ZoomStage::Outpost);
      Assert::IsTrue(bench.screen.Zoom().Subject() == bench.cradle);
      Assert::IsTrue(bench.screen.Tab() == GameApp::SystemTab::Outpost);
      Assert::IsTrue(bench.Shows(L"Your first build: a Shipyard"), L"The planet screen has the rail");
      Assert::IsFalse(bench.Shows(L"System"), L"D175: the tabs replace D165's \"System\" button");

      static_cast<void>(bench.Tap(L"System map"));
      Assert::IsTrue(bench.screen.Zoom().Stage() == ZoomStage::Leaving);
      Assert::IsTrue(bench.screen.Tab() == GameApp::SystemTab::SystemMap);
      const GameApp::SystemScreenResult gliding = bench.Wait(GameApp::HANDOFF_MILLISECONDS / 2);
      Assert::IsTrue(gliding.redrawAfterWallMilliseconds.has_value(), L"A glide asks for its next frame");
      const GameApp::SystemScreenResult out = bench.Wait(GameApp::HANDOFF_MILLISECONDS);
      static_cast<void>(bench.Frame());
      Assert::IsTrue(bench.screen.Zoom().Stage() == ZoomStage::Map);
      // The glide is over and the map rests: no more frames every 16 ms (M34). The star is off the
      // first visit's view, so it asks for none either (ADR-043).
      Assert::IsTrue(out.redrawAfterWallMilliseconds.value_or(GameApp::STAR_FRAME_MILLISECONDS) >= GameApp::STAR_FRAME_MILLISECONDS);

      // Game/System-Map.md 2.19, M26: the glide out ends on the first visit's composition, the home group seen
      // as D203 sees it, exactly.
      Assert::IsTrue(bench.screen.Map().Home() == bench.valen.BodyAt(bench.cradle).group);
      Assert::IsTrue(bench.screen.Map().Opening().has_value(), L"The composition was worked out");
      Assert::IsTrue(bench.screen.Map().Camera().Shown() == bench.screen.Map().Opening().value_or(GameApp::MapPose{}),
                     L"The glide ends on it exactly");
      Assert::IsTrue(bench.Shows(L"CRADLE · YOU"), L"Cradle is tagged");
      Assert::IsTrue(bench.Shows(L"VEIL"), L"Veil is tagged");
      Assert::IsTrue(bench.Shows(L"Your first build: a Shipyard") || bench.ShowsStarting(L"ALL CLEAR"),
                     L"The rail stays on the map: a column, or a sheet in portrait");
    }
  }

  TEST_METHOD(TheStarIsSizedByTheRuleAndGlowsSeveralRadii)
  {
    // D200 (2.18): the star is drawn at the size the scene gives it, by the rule; smaller zoomed out
    // and larger zoomed in, and its glow reaches several radii round it.
    SystemBench bench(SYSTEM_TABLET);
    bench.OnTheStar();
    const auto star = [&bench]() -> std::optional<std::pair<float, float>>
    {
      std::optional<float> disc;
      std::optional<float> reach;
      for (const NeuronClient::ShapeInstance& shape : bench.Drawn().Shapes())
      {
        if (shape.kind == NeuronClient::ShapeKind::Photosphere)
        {
          disc = (shape.x1 - shape.x0) * 0.5f;
        }
        else if (shape.kind == NeuronClient::ShapeKind::Corona)
        {
          reach = (shape.x1 - shape.x0) * 0.5f;
        }
      }
      if (!disc.has_value() || !reach.has_value())
      {
        return std::nullopt;
      }
      return std::pair{disc.value_or(0.0f), reach.value_or(0.0f)};
    };
    const auto sceneStar = [&bench]() -> std::optional<float>
    {
      for (const GameApp::SceneDisc& disc : bench.screen.Map().Scene().discs)
      {
        if (disc.kind == GameApp::SceneDiscKind::Star)
        {
          return disc.radiusPixels;
        }
      }
      return std::nullopt;
    };
    const std::optional<std::pair<float, float>> home = star();
    Assert::IsTrue(home.has_value());
    const std::pair<float, float> atHome = home.value_or(std::pair{0.0f, 0.0f});
    Assert::IsTrue(sceneStar().has_value());
    Assert::AreEqual(static_cast<double>(sceneStar().value_or(0.0f)), static_cast<double>(atHome.first), 1e-3, L"As the scene sizes it");
    Assert::IsTrue(atHome.second >= atHome.first * GameApp::SCENE_CORONA_REACH_SHARE, L"Its glow reaches several radii");

    static_cast<void>(bench.Tap(L"−"));
    static_cast<void>(bench.Settle());
    const std::optional<std::pair<float, float>> out = star();
    Assert::IsTrue(out.has_value());
    Assert::IsTrue(out.value_or(atHome).first < atHome.first, L"Smaller zoomed out");

    static_cast<void>(bench.Tap(L"+"));
    static_cast<void>(bench.Tap(L"+"));
    static_cast<void>(bench.Settle());
    const std::optional<std::pair<float, float>> in = star();
    Assert::IsTrue(in.has_value(), L"Every zoom keeps the middle, where the star is (D187)");
    Assert::IsTrue(in.value_or(atHome).first > atHome.first, L"Larger zoomed in");
  }

  TEST_METHOD(TheStarBoilsForAMinuteAfterInputAndThenTheMapIdles)
  {
    // D189, ADR-043: the star on the map asks for a frame at a low rate while the player is about,
    // and stands still once nothing has happened for STAR_AWAKE_MILLISECONDS.
    SystemBench bench(SYSTEM_TABLET);
    bench.OnTheStar();
    const auto photosphere = [&bench]() -> std::optional<float>
    {
      for (const NeuronClient::ShapeInstance& shape : bench.Drawn().Shapes())
      {
        if (shape.kind == NeuronClient::ShapeKind::Photosphere)
        {
          return shape.thickness;
        }
      }
      return std::nullopt;
    };
    const auto corona = std::ranges::count_if(bench.Drawn().Shapes(), [](const NeuronClient::ShapeInstance& _shape)
                                              { return _shape.kind == NeuronClient::ShapeKind::Corona; });
    Assert::IsTrue(corona == 1, L"The star has its corona");
    Assert::IsTrue(std::ranges::any_of(bench.Drawn().Batches(),
                                       [](const NeuronClient::Batch& _batch) { return _batch.kind == NeuronClient::BatchKind::Coronas; }));

    const GameApp::SystemScreenResult awake = bench.Wait(GameApp::STAR_FRAME_MILLISECONDS);
    Assert::IsTrue(awake.redrawAfterWallMilliseconds.has_value());
    Assert::AreEqual(GameApp::STAR_FRAME_MILLISECONDS, awake.redrawAfterWallMilliseconds.value_or(0));
    const std::optional<float> before = photosphere();
    static_cast<void>(bench.Wait(GameApp::STAR_FRAME_MILLISECONDS));
    const std::optional<float> after = photosphere();
    Assert::IsTrue(before.has_value() && after.has_value());
    Assert::AreEqual(0.25, static_cast<double>(after.value_or(0.0f) - before.value_or(0.0f)), 1e-3, L"Its clock is the wall's");

    const GameApp::SystemScreenResult idle = bench.Wait(GameApp::STAR_AWAKE_MILLISECONDS);
    Assert::IsFalse(idle.redrawAfterWallMilliseconds.has_value(), L"A minute after the last input the map idles");
    const std::optional<float> still = photosphere();
    static_cast<void>(bench.Wait(GameApp::STAR_FRAME_MILLISECONDS * 8));
    Assert::IsTrue(still.has_value());
    Assert::AreEqual(static_cast<double>(still.value_or(0.0f)), static_cast<double>(photosphere().value_or(1.0f)), 1e-6,
                     L"Idle, the star stands still");

    // Any input wakes it.
    NeuronClient::InputEvent cancel;
    cancel.kind = NeuronClient::InputKind::Cancel;
    const GameApp::SystemScreenResult woken = bench.Frame({cancel});
    Assert::IsTrue(woken.redrawAfterWallMilliseconds.has_value());
    Assert::AreEqual(GameApp::STAR_FRAME_MILLISECONDS, woken.redrawAfterWallMilliseconds.value_or(0));
  }

  TEST_METHOD(TheKeysOneAndTwoSwitchTheTabs)
  {
    SystemBench bench(SYSTEM_TABLET);
    static_cast<void>(bench.Frame());
    static_cast<void>(bench.Key(2));
    Assert::IsTrue(bench.screen.Zoom().Stage() == ZoomStage::Leaving);
    static_cast<void>(bench.Wait(GameApp::HANDOFF_MILLISECONDS));
    Assert::IsTrue(bench.screen.Tab() == GameApp::SystemTab::SystemMap);
    static_cast<void>(bench.Key(1));
    Assert::IsTrue(bench.screen.Zoom().Stage() == ZoomStage::Entering);
    static_cast<void>(bench.Wait(GameApp::HANDOFF_MILLISECONDS));
    Assert::IsTrue(bench.screen.Zoom().Stage() == ZoomStage::Outpost);
    Assert::IsTrue(bench.screen.Zoom().Subject() == bench.cradle, L"The Outpost tab goes back to the planet screen last shown");
  }

  TEST_METHOD(TheTopBarHasTheTabsTheStoresAndTheDay)
  {
    for (const NeuronClient::Size viewport : {SYSTEM_PHONE, SYSTEM_TABLET})
    {
      SystemBench bench(viewport);
      static_cast<void>(bench.Frame());
      const GameApp::TopBarLayout& bar = bench.screen.Bar().Layout();
      Assert::AreEqual(viewport.height < viewport.width ? false : true, bar.twoRows, L"Two rows in portrait");
      Assert::IsTrue(bar.outpostTab.Width() > 0.0f && bar.mapTab.left >= bar.outpostTab.right);
      Assert::IsTrue(bench.screen.Layout().topBar.Contains(bar.mapTab.Center()));
      Assert::IsTrue(bench.Shows(L"Outpost") && bench.Shows(L"System map"));
      Assert::IsTrue(bench.Shows(L"MATERIALS") && bench.Shows(L"PROPELLANT"));
      Assert::IsTrue(bench.Shows(L"DAY 1"));
    }
    Assert::AreEqual(std::wstring(L"DAY 2"), GameApp::RunDayText(SimTime{} + SimDuration::Hours(20), SimDuration::Hours(7)));
    Assert::AreEqual(std::wstring(L"03:00"), GameApp::ClockTimeText(SimTime{} + SimDuration::Hours(20), SimDuration::Hours(7)));
  }

  TEST_METHOD(APinchOutPastTheBasesWidestGoesToTheMap)
  {
    SystemBench bench(SYSTEM_TABLET);
    static_cast<void>(bench.Frame());
    bench.Pinch(0.9f);
    Assert::IsTrue(bench.screen.Zoom().Stage() == ZoomStage::Outpost, L"A small pinch is not past the base's widest");
    bench.Pinch(0.6f);
    Assert::IsTrue(bench.screen.Zoom().Stage() == ZoomStage::Leaving);
  }

  TEST_METHOD(TheRestOfThePinchThatWentOutIsNotTheMaps)
  {
    // Game/System-Map.md 2.19, M31: fingers that keep closing after the pinch went out to the map leave the map
    // where it opened, through the glide and after it, until they lift.
    SystemBench bench(SYSTEM_TABLET);
    static_cast<void>(bench.Frame());
    bench.Pinch(0.6f);
    Assert::IsTrue(bench.screen.Zoom().Stage() == ZoomStage::Leaving);
    NeuronClient::InputEvent pinch;
    pinch.kind = NeuronClient::InputKind::Pinch;
    pinch.position = {SYSTEM_TABLET.width * 0.5f, SYSTEM_TABLET.height * 0.5f};
    pinch.pinchScale = 0.8f;
    NeuronClient::InputEvent twist = pinch;
    twist.kind = NeuronClient::InputKind::Twist;
    twist.twistRadians = 0.2f;
    for (int frame = 0; frame < 45; ++frame)
    {
      static_cast<void>(bench.Wait(16));
      static_cast<void>(bench.Frame({pinch, twist}));
    }
    Assert::IsTrue(bench.screen.Zoom().Stage() == ZoomStage::Map);
    const std::optional<GameApp::MapPose>& opening = bench.screen.Map().Opening();
    Assert::IsTrue(opening.has_value());
    const GameApp::MapPose opened = opening.value_or(GameApp::MapPose{});
    Assert::AreEqual(opened.logScale, bench.screen.Map().Camera().Target().logScale, L"The pinch went out, and zoomed nothing");
    Assert::AreEqual(opened.turnRadians, bench.screen.Map().Camera().Target().turnRadians, L"Nor turned anything");

    // The fingers lift: the next pinch is the map's.
    NeuronClient::InputEvent up = pinch;
    up.kind = NeuronClient::InputKind::TwoFingersUp;
    static_cast<void>(bench.Frame({up}));
    bench.Pinch(0.8f);
    Assert::AreEqual(opened.logScale - std::log(0.8), bench.screen.Map().Camera().Target().logScale, 1e-6, L"The next pinch zooms out");
  }

  TEST_METHOD(TheRestOfTheWheelThatWentOutIsNotTheMaps)
  {
    // M31: the turn of the wheel that went out goes on through the glide and is not the map's, until
    // the wheel has been still for WHEEL_GESTURE_QUIET_MILLISECONDS.
    SystemBench bench(SYSTEM_TABLET);
    static_cast<void>(bench.Frame());
    NeuronClient::InputEvent wheel;
    wheel.kind = NeuronClient::InputKind::Wheel;
    wheel.position = {SYSTEM_TABLET.width * 0.5f, SYSTEM_TABLET.height * 0.5f};
    wheel.wheelNotches = -1.0f;
    wheel.timeMilliseconds = bench.wallMilliseconds;
    static_cast<void>(bench.Frame({wheel}));
    Assert::IsTrue(bench.screen.Zoom().Stage() == ZoomStage::Leaving);
    for (int notch = 0; notch < 16; ++notch)
    {
      bench.wallMilliseconds += 50;
      wheel.timeMilliseconds = bench.wallMilliseconds;
      static_cast<void>(bench.Frame({wheel}));
    }
    Assert::IsTrue(bench.screen.Zoom().Stage() == ZoomStage::Map);
    const double opened = bench.screen.Map().Opening().value_or(GameApp::MapPose{}).logScale;
    Assert::AreEqual(opened, bench.screen.Map().Camera().Target().logScale, L"The wheel went out, and zoomed nothing");

    bench.wallMilliseconds += NeuronClient::WHEEL_GESTURE_QUIET_MILLISECONDS + 1;
    wheel.timeMilliseconds = bench.wallMilliseconds;
    static_cast<void>(bench.Frame({wheel}));
    Assert::AreEqual(opened + std::log(GameApp::SYSTEM_VIEW_WHEEL_NOTCH_FACTOR), bench.screen.Map().Camera().Target().logScale, 1e-9,
                     L"After the quiet, a notch is the map's");
  }

  TEST_METHOD(TheBasesWheelCountsWithinOneTurnOfIt)
  {
    // M32: notches toward the player add up to WHEEL_OUT_TO_SYSTEM_NOTCHES only within one turn of the
    // wheel; after WHEEL_GESTURE_QUIET_MILLISECONDS without one, the count starts again.
    SystemBench bench(SYSTEM_TABLET);
    static_cast<void>(bench.Frame());
    NeuronClient::InputEvent wheel;
    wheel.kind = NeuronClient::InputKind::Wheel;
    wheel.position = {SYSTEM_TABLET.width * 0.5f, SYSTEM_TABLET.height * 0.5f};
    wheel.wheelNotches = -0.6f;
    const auto turn = [&](std::int64_t _afterMilliseconds)
    {
      bench.wallMilliseconds += _afterMilliseconds;
      wheel.timeMilliseconds = bench.wallMilliseconds;
      static_cast<void>(bench.Frame({wheel}));
    };
    turn(0);
    turn(NeuronClient::WHEEL_GESTURE_QUIET_MILLISECONDS + 100);
    Assert::IsTrue(bench.screen.Zoom().Stage() == ZoomStage::Outpost, L"Two turns of 0.6 a notch apart are not one notch");
    turn(100);
    Assert::IsTrue(bench.screen.Zoom().Stage() == ZoomStage::Leaving, L"One turn of 1.2 notches goes out");
  }

  TEST_METHOD(AHeldKeyZoomsOnAtItsRateAndAPressSteps)
  {
    // M5: a press of − steps ln 2. Held, it zooms on at the rate that crosses from the first visit's
    // scale to the widest in SYSTEM_VIEW_HELD_ZOOM_SPAN_SECONDS, and the system's repeats add nothing.
    const auto held = [](std::int64_t _milliseconds, bool _repeats)
    {
      SystemBench bench(SYSTEM_TABLET);
      bench.OnTheMap();
      const double opened = bench.screen.Map().Opening().value_or(GameApp::MapPose{}).logScale;
      bench.Hold(NeuronClient::Key::Minus, _milliseconds, _repeats);
      return std::pair{bench.screen.Map().Camera().Target().logScale - opened,
                       std::log(bench.screen.Map().Camera().WidestMetersPerMillimeter()) - opened};
    };
    {
      SystemBench bench(SYSTEM_TABLET);
      bench.OnTheMap();
      const double opened = bench.screen.Map().Opening().value_or(GameApp::MapPose{}).logScale;
      bench.Press(NeuronClient::Key::Minus);
      Assert::AreEqual(opened + std::log(GameApp::SYSTEM_VIEW_STEP_FACTOR), bench.screen.Map().Camera().Target().logScale, 1e-9,
                       L"A press steps");
    }
    const auto [second, span] = held(1'000, true);
    const double rate = span / GameApp::SYSTEM_VIEW_HELD_ZOOM_SPAN_SECONDS;
    Assert::IsTrue(rate > std::log(GameApp::SYSTEM_VIEW_STEP_FACTOR), L"A second held is past the press's step");
    Assert::AreEqual(rate, second, 1e-9, L"A second held zooms a second's worth");
    Assert::AreEqual(second, held(1'000, false).first, 1e-12, L"Repeats add nothing");
    Assert::IsTrue(held(2'375, true).first < span - 1e-6, L"Not across 5% early");
    Assert::AreEqual(span, held(2'625, true).first, 1e-9, L"Across by 5% late");
  }

  TEST_METHOD(ATapSelectsAndViewBaseGlidesOntoTheBase)
  {
    // D177: a tap selects and shows the card; the zoom is on "View base", not on the tap.
    for (const NeuronClient::Size viewport : {SYSTEM_PHONE, SYSTEM_TABLET})
    {
      SystemBench bench(viewport);
      bench.OnTheMap();
      bench.screen.ChooseBody(bench.veil);
      static_cast<void>(bench.Frame());
      Assert::IsTrue(bench.screen.Zoom().Stage() == ZoomStage::Map, L"Selecting is not zooming");
      Assert::IsTrue(bench.screen.ShownCard().has_value() && bench.screen.ShownCard()->name == L"Veil");
      Assert::IsTrue(bench.screen.Layout().card.has_value());
      Assert::IsFalse(bench.Shows(L"View base ↗"), L"Veil has no base");

      bench.screen.ChooseBody(bench.cradle);
      static_cast<void>(bench.Frame());
      Assert::IsTrue(bench.screen.Zoom().Stage() == ZoomStage::Map);
      Assert::IsTrue(bench.screen.ShownCard().has_value() && bench.screen.ShownCard()->hasBase);
      static_cast<void>(bench.Tap(L"View base ↗"));
      Assert::IsTrue(bench.screen.Zoom().Stage() == ZoomStage::Entering);
      static_cast<void>(bench.Wait(GameApp::HANDOFF_MILLISECONDS));
      Assert::IsTrue(bench.screen.Zoom().Stage() == ZoomStage::Outpost);
      Assert::IsTrue(bench.screen.Zoom().Subject() == bench.cradle);
      Assert::IsTrue(bench.screen.Tab() == GameApp::SystemTab::Outpost);
    }
  }

  TEST_METHOD(ARailCardOfAPlaceGlidesOntoABaseAndSelectsAnyOtherBody)
  {
    SystemBench bench(SYSTEM_TABLET, true);
    bench.OnTheMap();
    bench.screen.Jump({GameApp::RailJump::Kind::Place, 0, bench.marrow});
    static_cast<void>(bench.Frame());
    Assert::IsTrue(bench.screen.Zoom().Stage() == ZoomStage::Map);
    Assert::IsTrue(bench.screen.ShownCard().has_value() && bench.screen.ShownCard()->body == bench.marrow);

    bench.screen.Jump({GameApp::RailJump::Kind::Place, 0, bench.veil});
    static_cast<void>(bench.Frame());
    Assert::IsTrue(bench.screen.Zoom().Stage() == ZoomStage::Entering, L"A base named by a card is glided onto");
    static_cast<void>(bench.Wait(GameApp::HANDOFF_MILLISECONDS));
    Assert::IsTrue(bench.screen.Zoom().Subject() == bench.veil);
  }

  // C-01, D280: a hint's Place jump holds the body it selected while it stays selected, and the base it
  // glided to until the player leaves that planet screen; any other jump drops both, and a card's holds none.
  TEST_METHOD(AHintsPlaceIsHeldUntilThePlayerMovesOn)
  {
    SystemBench bench(SYSTEM_TABLET, true);
    bench.OnTheMap();
    bench.screen.Jump({GameApp::RailJump::Kind::Place, 0, bench.marrow});
    static_cast<void>(bench.Frame());
    Assert::IsFalse(bench.screen.HintBody().has_value(), L"A card's jump is not a hint's");

    bench.screen.Jump({GameApp::RailJump::Kind::Place, 0, bench.marrow, true});
    static_cast<void>(bench.Frame());
    static_cast<void>(bench.Frame());
    Assert::IsTrue(bench.screen.HintBody() == bench.marrow);
    bench.screen.ChooseBody(bench.veil);
    static_cast<void>(bench.Frame());
    static_cast<void>(bench.Frame());
    Assert::IsFalse(bench.screen.HintBody().has_value(), L"Another body selected");

    bench.OnTheMap();
    bench.screen.Jump({GameApp::RailJump::Kind::Place, 0, bench.veil, true});
    static_cast<void>(bench.Frame());
    Assert::IsTrue(bench.screen.Zoom().Stage() == ZoomStage::Entering);
    Assert::IsTrue(bench.screen.HintPlanet() == bench.veil, L"Held while the glide is under way");
    static_cast<void>(bench.Wait(GameApp::HANDOFF_MILLISECONDS));
    static_cast<void>(bench.Frame());
    Assert::IsTrue(bench.screen.Zoom().Subject() == bench.veil && bench.screen.HintPlanet() == bench.veil);
    bench.OnTheMap();
    static_cast<void>(bench.Frame());
    Assert::IsFalse(bench.screen.HintPlanet().has_value(), L"The player left the planet screen");

    bench.screen.Jump({GameApp::RailJump::Kind::Place, 0, bench.veil, true});
    static_cast<void>(bench.Frame());
    bench.screen.Jump({GameApp::RailJump::Kind::Site, 4, std::nullopt});
    static_cast<void>(bench.Frame());
    Assert::IsFalse(bench.screen.HintPlanet().has_value(), L"Another jump drops it");
  }

  TEST_METHOD(AFarPlacesCardSendsAShipThere)
  {
    // D224: a far place's card offers "Send a ship here", for survey and move, and the send sheet
    // opens on it; it has no base to view.
    for (const NeuronClient::Size viewport : {SYSTEM_PHONE, SYSTEM_TABLET})
    {
      SystemBench bench(viewport);
      bench.OnTheMap();
      bench.screen.ChooseBody(bench.marrow);
      static_cast<void>(bench.Frame());
      Assert::IsTrue(bench.screen.Zoom().Stage() == ZoomStage::Map);
      Assert::IsTrue(bench.screen.ShownCard().has_value());
      const GameApp::BodyCard card = bench.screen.ShownCard().value_or(GameApp::BodyCard{});
      Assert::IsTrue(card.isFar);
      Assert::IsFalse(card.hasBase);
      Assert::IsTrue(card.canSend);
      Assert::IsFalse(bench.Shows(L"View base ↗"));
      Assert::IsTrue(bench.Shows(card.flight), L"Its flight time at 1 g is on the card");
      static_cast<void>(bench.Tap(L"Send a ship here"));
      const std::optional<GameApp::SendRequest> sending = bench.screen.Sending();
      Assert::IsTrue(sending.has_value() && sending->to == std::optional<CommonLogic::BodyId>{bench.marrow});
    }
  }

  TEST_METHOD(AFarBodysCardPointsTheArrayThere)
  {
    // C-63: with the home's Array standing on its ground, another group's body offers a look to point
    // the Array at it, and sends the order that names it; a body of the home's group offers none, and
    // with no look held the card says so.
    for (const NeuronClient::Size viewport : {SYSTEM_PHONE, SYSTEM_TABLET})
    {
      SystemBench bench(viewport);
      std::vector<CommonLogic::OrderRequest> sent;
      bench.orders.submit = [&sent](const CommonLogic::OrderRequest& _request, CommonLogic::OrderOrigin /*_origin*/)
      {
        sent.push_back(_request);
        return std::optional<std::uint64_t>{sent.size()};
      };
      CommonLogic::OutpostReport report = GameApp::BaseFixture(GameApp::BaseFixture::Moment::Start).Report();
      report.body = bench.cradle;
      report.region = SystemBench::REGION;
      report.outpost = 0;
      report.asOf = bench.now;
      const auto array = static_cast<std::size_t>(CommonLogic::ModuleKind::Array);
      report.state.levels[array] = 1;
      report.state.queuedLevels[array] = 1;
      report.state.sites[array] = 4;
      report.state.ground.fieldCount = 1;
      report.state.ground.foot = 0;
      report.state.ground.looks = {3, 0, bench.now};
      bench.Hear(report, bench.now);
      bench.OnTheMap();
      bench.screen.ChooseBody(bench.veil);
      static_cast<void>(bench.Frame());
      Assert::IsFalse(bench.screen.ShownCard().value_or(GameApp::BodyCard{}).skyLooks.has_value(), L"Not at the home's own group");
      bench.screen.ChooseBody(bench.marrow);
      static_cast<void>(bench.Frame());
      Assert::IsTrue(bench.screen.ShownCard().value_or(GameApp::BodyCard{}).skyLooks == std::optional<std::int32_t>{3});
      static_cast<void>(bench.Tap(L"Point the Array here · 3 looks"));
      Assert::AreEqual(std::size_t{1}, sent.size());
      const CommonLogic::OrderRequest pointed = sent.empty() ? CommonLogic::OrderRequest{} : sent.front();
      Assert::IsTrue(pointed.kind == CommonLogic::OrderKind::PointArray && pointed.recipient == SystemBench::REGION &&
                     pointed.toward == SystemBench::REGION && pointed.site == bench.marrow);

      report.state.ground.looks = {0, 0, bench.now};
      bench.Hear(report, bench.now);
      static_cast<void>(bench.Frame());
      Assert::IsTrue(bench.Shows(L"The Array holds no look now"));
      Assert::IsFalse(bench.ShowsStarting(L"Point the Array here"));
    }
  }

  TEST_METHOD(TheOutpostTabGoesBackFromTheGroundToTheStation)
  {
    // D466: the ground has a button that names the station; the Outpost tab, already chosen there, and its key 1 go
    // back too.
    for (const NeuronClient::Size viewport : {SYSTEM_PHONE, SYSTEM_TABLET, SYSTEM_DESKTOP})
    {
      SystemBench bench(viewport);
      CommonLogic::OutpostReport report = GameApp::BaseFixture(GameApp::BaseFixture::Moment::Start).Report();
      report.body = bench.cradle;
      report.region = SystemBench::REGION;
      report.outpost = 0;
      report.asOf = bench.now;
      const auto mine = static_cast<std::size_t>(CommonLogic::ModuleKind::Mine);
      report.state.ground.fieldCount = 1;
      report.state.ground.foot = 0;
      const auto site = static_cast<std::size_t>(report.state.sites[mine]);
      report.state.ground.works[0] = {report.state.sites[mine], 0};
      report.state.ground.worksCount = 1;
      bench.Hear(report, bench.now);
      static_cast<void>(bench.Frame());
      static_cast<void>(bench.Frame());
      const auto open = [&bench, site]
      {
        static_cast<void>(bench.TapAt(bench.screen.PlanetScreen(bench.cradle)->Layout().siteMarks.at(site).Center()));
        Assert::IsTrue(bench.Shows(L"‹ Station"), L"The ground, with its way back");
      };
      open();
      static_cast<void>(bench.Tap(L"‹ Station"));
      Assert::IsFalse(bench.Shows(L"‹ Station"));
      open();
      static_cast<void>(bench.Tap(L"Outpost"));
      Assert::IsFalse(bench.Shows(L"‹ Station"), L"The tab goes back");
      open();
      static_cast<void>(bench.Key(1));
      Assert::IsFalse(bench.Shows(L"‹ Station"), L"and so does its key");
    }
  }

  TEST_METHOD(SplintJoinsTheMapMidSessionAtStageB)
  {
    // D248, ADR-063: at stage B the brief names Valen with Splint, and the client remakes its system in
    // place, mid-session, with a card up. Every body keeps its id, and Splint is drawn and chosen.
    for (const NeuronClient::Size viewport : {SYSTEM_PHONE, SYSTEM_TABLET})
    {
      SystemBench bench(viewport);
      bench.OnTheMap();
      bench.screen.ChooseBody(bench.marrow);
      static_cast<void>(bench.Wait(GameApp::HANDOFF_MILLISECONDS));
      const auto drawsSplint = [&] {
        return std::ranges::any_of(bench.screen.Map().Scene().discs,
                                   [](const GameApp::SceneDisc& _disc) { return _disc.name == L"Splint"; });
      };
      Assert::IsFalse(drawsSplint());
      bench.valen = CommonLogic::MakeSystem(CommonLogic::SystemKind::ValenWithSplint);
      bench.brief.system = CommonLogic::SystemKind::ValenWithSplint;
      static_cast<void>(bench.Frame());
      Assert::IsTrue(bench.screen.ShownCard().has_value() && bench.screen.ShownCard()->body == bench.marrow);
      Assert::IsTrue(drawsSplint());
      const std::optional<BodyId> splint = bench.valen.FindBody("Splint");
      Assert::IsTrue(splint.has_value());
      bench.screen.ChooseBody(splint.value_or(BodyId{}));
      static_cast<void>(bench.Wait(GameApp::HANDOFF_MILLISECONDS));
      Assert::IsTrue(bench.screen.ShownCard().has_value() && bench.screen.ShownCard()->name == L"Splint");
    }
  }

  TEST_METHOD(WhereRaidersFlyFromJoinsTheMapAtStageBAndIsNamedByASurvey)
  {
    // D418: the body the raiders were seen to leave is on the map from stage B, under the id the run gives
    // it, as a raid source only a survey ship is sent to; the survey's report names it the raiders' base,
    // with its guard, and nothing more is sent there.
    for (const NeuronClient::Size viewport : {SYSTEM_PHONE, SYSTEM_TABLET})
    {
      SystemBench bench(viewport);
      const BodyId source{static_cast<std::uint16_t>(CommonLogic::MakeSystem(CommonLogic::SystemKind::ValenWithSplint).BodyCount())};
      CommonLogic::RaidSourceReport traced;
      traced.body = source;
      traced.contact = CommonLogic::ForceId{4};
      traced.lit = bench.now;
      traced.parent = bench.valen.FindGroup("Hollin").value_or(CommonLogic::GroupId{});
      traced.orbit = CommonLogic::Orbit::Circular(CommonLogic::METERS_PER_AU * 0.5, 1.0e18, 1.0, true);
      bench.Hear(traced, bench.now);

      GameApp::KnownSystem known;
      Assert::AreEqual(std::size_t{bench.valen.BodyCount()}, known.Of(CommonLogic::SystemKind::Valen, &bench.view, bench.now).BodyCount(),
                       L"Not in stage A");
      bench.now = CommonLogic::SimTime::Start() + CommonLogic::SimDuration::Days(CommonLogic::STAGE_B_FROM_DAYS);
      bench.brief.system = CommonLogic::SystemKind::ValenWithSplint;
      bench.valen = known.Of(bench.brief.system, &bench.view, bench.now);
      Assert::IsTrue(bench.valen.FindBody("Raid source") == std::optional<BodyId>{source});

      bench.OnTheMap();
      bench.screen.ChooseBody(source);
      static_cast<void>(bench.Wait(GameApp::HANDOFF_MILLISECONDS));
      GameApp::BodyCard card = bench.screen.ShownCard().value_or(GameApp::BodyCard{});
      Assert::IsTrue(card.name == L"Raid source" && card.canSend);
      Assert::IsTrue(card.kind == L"Raiders lit their drives here · not surveyed");

      // A guard ship and a survey ship docked: the sheet refuses the one and sends the other.
      CommonLogic::OutpostReport report = GameApp::BaseFixture(GameApp::BaseFixture::Moment::Start).Report();
      report.body = bench.cradle;
      report.region = SystemBench::REGION;
      report.outpost = 0;
      report.asOf = bench.now;
      report.fleet = {{7, CommonLogic::ShipKind::Guard, CommonLogic::ShipStatus::Docked, bench.cradle, bench.cradle},
                      {8, CommonLogic::ShipKind::Survey, CommonLogic::ShipStatus::Docked, bench.cradle, bench.cradle}};
      bench.Hear(report, bench.now);
      std::vector<CommonLogic::OrderRequest> sent;
      bench.orders.submit = [&sent](const CommonLogic::OrderRequest& _request, CommonLogic::OrderOrigin /*_origin*/)
      {
        sent.push_back(_request);
        return std::optional<std::uint64_t>{sent.size()};
      };
      static_cast<void>(bench.Tap(L"Send a ship here"));
      Assert::IsTrue(bench.Shows(L"Only a survey ship surveys."));
      static_cast<void>(bench.Tap(L"Send"));
      Assert::AreEqual(std::size_t{1}, sent.size());
      const CommonLogic::OrderRequest order = sent.empty() ? CommonLogic::OrderRequest{} : sent.front();
      Assert::IsTrue(order.kind == CommonLogic::OrderKind::SendShip && order.ship == 8 && order.site == source &&
                     order.errand == CommonLogic::ShipErrand::Survey);

      CommonLogic::SurveyReport survey;
      survey.body = source;
      survey.surveyed = bench.now;
      survey.guardPoints = 3;
      bench.Hear(survey, bench.now);
      bench.valen = known.Of(bench.brief.system, &bench.view, bench.now);
      static_cast<void>(bench.Frame());
      card = bench.screen.ShownCard().value_or(GameApp::BodyCard{});
      Assert::IsTrue(card.body == source && card.name == L"Raiders' base" && card.kind == L"Guard 3 when surveyed");
      Assert::IsFalse(card.canSend);
      Assert::IsTrue(card.canStrike);

      // D419: a strike is planned there: two guard ships fly it on one order, or the one the player picks.
      report.fleet.push_back({9, CommonLogic::ShipKind::Guard, CommonLogic::ShipStatus::Docked, bench.cradle, bench.cradle});
      bench.Hear(report, bench.now);
      sent.clear();
      static_cast<void>(bench.Tap(L"Plan a strike"));
      Assert::IsTrue(bench.Shows(L"2 of 2 at Cradle"));
      Assert::IsTrue(bench.Shows(L"None is left to guard Cradle."));
      static_cast<void>(bench.Tap(L"2 to 1"));
      static_cast<void>(bench.Tap(L"Stay there"));
      static_cast<void>(bench.Tap(L"Send 2 guard ships"));
      Assert::AreEqual(std::size_t{1}, sent.size());
      const CommonLogic::OrderRequest strike = sent.empty() ? CommonLogic::OrderRequest{} : sent.front();
      Assert::IsTrue(strike.kind == CommonLogic::OrderKind::Operation && strike.recipient == SystemBench::REGION && strike.outpost == 0);
      Assert::IsTrue(strike.operation.aim == CommonLogic::Aim::Strike && strike.operation.target == source);
      Assert::IsTrue(strike.operation.ships == std::vector<std::uint32_t>{7, 9});
      Assert::IsTrue(strike.operation.odds == CommonLogic::AcceptedOdds::TwoToOne &&
                     strike.operation.end == CommonLogic::EndCondition::Stay);

      const std::vector<GameApp::RailItem> news = GameApp::OutcomeRailItems(bench.Feed(), {});
      const auto told = [&](std::wstring_view _title, std::wstring_view _detail) {
        return std::ranges::any_of(news, [&](const GameApp::RailItem& _item) { return _item.title == _title && _item.detail == _detail; });
      };
      Assert::IsTrue(told(L"Raiders' base found", L"The raiders fly from here. Guard 3. They destroyed the survey ship."));
      Assert::IsTrue(
        told(L"Raid source traced", L"Raiders lit their drives there. A survey ship can tell what it is, but may not come back."));
    }
  }

  TEST_METHOD(ADroneOrABuoyIsSentToCountTheRaidersAgain)
  {
    // D432: with a drone or a buoy docked, the card of the raiders' base sends it to count them again. Its
    // report is news, and a buoy that watches says so on the card and the strike's sheet.
    for (const NeuronClient::Size viewport : {SYSTEM_PHONE, SYSTEM_TABLET})
    {
      SystemBench bench(viewport);
      const BodyId source{static_cast<std::uint16_t>(CommonLogic::MakeSystem(CommonLogic::SystemKind::ValenWithSplint).BodyCount())};
      bench.now = CommonLogic::SimTime::Start() + CommonLogic::SimDuration::Days(CommonLogic::STAGE_B_FROM_DAYS);
      bench.brief.system = CommonLogic::SystemKind::ValenWithSplint;
      CommonLogic::RaidSourceReport traced;
      traced.body = source;
      traced.contact = CommonLogic::ForceId{4};
      traced.lit = bench.now;
      traced.parent = bench.valen.FindGroup("Hollin").value_or(CommonLogic::GroupId{});
      traced.orbit = CommonLogic::Orbit::Circular(CommonLogic::METERS_PER_AU * 0.5, 1.0e18, 1.0, true);
      bench.Hear(traced, bench.now);
      CommonLogic::SurveyReport survey;
      survey.body = source;
      survey.surveyed = bench.now;
      survey.guardPoints = 3;
      bench.Hear(survey, bench.now);
      GameApp::KnownSystem known;
      bench.valen = known.Of(bench.brief.system, &bench.view, bench.now);

      CommonLogic::OutpostReport report = GameApp::BaseFixture(GameApp::BaseFixture::Moment::Start).Report();
      report.body = bench.cradle;
      report.region = SystemBench::REGION;
      report.outpost = 0;
      report.asOf = bench.now;
      report.fleet = {{7, CommonLogic::ShipKind::Guard, CommonLogic::ShipStatus::Docked, bench.cradle, bench.cradle},
                      {8, CommonLogic::ShipKind::SurveyDrone, CommonLogic::ShipStatus::Docked, bench.cradle, bench.cradle}};
      bench.Hear(report, bench.now);
      std::vector<CommonLogic::OrderRequest> sent;
      bench.orders.submit = [&sent](const CommonLogic::OrderRequest& _request, CommonLogic::OrderOrigin /*_origin*/)
      {
        sent.push_back(_request);
        return std::optional<std::uint64_t>{sent.size()};
      };
      bench.OnTheMap();
      bench.screen.ChooseBody(source);
      static_cast<void>(bench.Wait(GameApp::HANDOFF_MILLISECONDS));
      static_cast<void>(bench.Tap(L"Send a drone to count"));
      static_cast<void>(bench.Tap(L"Send"));
      Assert::AreEqual(std::size_t{1}, sent.size());
      const CommonLogic::OrderRequest order = sent.empty() ? CommonLogic::OrderRequest{} : sent.front();
      Assert::IsTrue(order.kind == CommonLogic::OrderKind::SendShip && order.ship == 8 && order.site == source &&
                     order.errand == CommonLogic::ShipErrand::Survey);

      const auto told = [&](std::wstring_view _title, std::wstring_view _detail)
      {
        const std::vector<GameApp::RailItem> news = GameApp::OutcomeRailItems(bench.Feed(), {});
        return std::ranges::any_of(news, [&](const GameApp::RailItem& _item) { return _item.title == _title && _item.detail == _detail; });
      };
      bench.now += CommonLogic::SimDuration::Hours(1);
      survey.surveyed = bench.now;
      survey.guardPoints = 2;
      survey.by = CommonLogic::Surveyor::Drone;
      bench.Hear(survey, bench.now);
      Assert::IsTrue(told(L"Raiders' base: guard 2", L"Your survey drone counted them."));

      // A buoy lands and watches: it is not offered again, and its count is current.
      bench.now += CommonLogic::SimDuration::Hours(1);
      survey.surveyed = bench.now;
      survey.guardPoints = 4;
      survey.by = CommonLogic::Surveyor::Buoy;
      bench.Hear(survey, bench.now);
      const CommonLogic::SimTime ends = bench.now + CommonLogic::SimDuration::Days(CommonLogic::BUOY_WATCH_DAYS);
      CommonLogic::ShipReport buoy{9, CommonLogic::ShipKind::PicketBuoy, CommonLogic::ShipStatus::Watching, source, {}};
      buoy.ends = ends;
      report.asOf = bench.now;
      report.fleet.back() = buoy;
      bench.Hear(report, bench.now);
      static_cast<void>(bench.Frame());
      Assert::IsTrue(told(L"Raiders' base: guard 4", L"Your buoy tells you when it changes."));
      const GameApp::BodyCard card = bench.screen.ShownCard().value_or(GameApp::BodyCard{});
      Assert::AreEqual(std::wstring(L"Guard 4 · your buoy is watching"), card.kind);
      Assert::IsTrue(card.countAgain.empty() && card.canStrike);
      static_cast<void>(bench.Tap(L"Plan a strike"));
      Assert::IsTrue(bench.ShowsStarting(L"Guard 4"));

      // The watch ends: the count ages again.
      Assert::IsTrue(GameApp::WatchedUntil(bench.view, source, bench.now) == std::optional<CommonLogic::SimTime>{ends});
      Assert::IsFalse(GameApp::WatchedUntil(bench.view, source, ends).has_value());
    }
  }

  // The chronicle (D426): a headline of what came while the player was away, the page it opens, a row that
  // leads to its place, and the plain card once it was read.
  TEST_METHOD(TheChronicleTellsWhatCameWhileAway)
  {
    for (const NeuronClient::Size viewport : {SYSTEM_PHONE, SYSTEM_TABLET})
    {
      SystemBench bench(viewport);
      const auto card = [&](bool _read)
      {
        std::vector<GameApp::RailItem> items;
        GameApp::AppendChronicleCard(items, bench.Feed(), CommonLogic::RunStartSinceMonday(bench.brief.system), _read);
        return items;
      };
      Assert::IsTrue(card(false).empty(), L"No chronicle is kept");
      Assert::IsTrue(bench.view.KeepChronicle());
      Assert::IsTrue(card(false).empty(), L"Nothing to tell yet");

      const SimTime left = bench.now + SimDuration::Hours(1);
      bench.Hear(CommonLogic::SurveyReport{bench.marrow, left - MINUTE}, left);
      bench.Hear(CommonLogic::SurveyReport{bench.veil, left}, left + MINUTE);
      CommonLogic::SituationReport siege;
      siege.region = SystemBench::REGION;
      siege.situation.about = {CommonLogic::SituationKind::SettlementUnderAssault, bench.cradle.index};
      siege.situation.opened = left + SimDuration::Hours(30);
      siege.situation.ended = left + SimDuration::Hours(31);
      bench.Hear(siege, left + SimDuration::Hours(31));
      bench.now = left + SimDuration::Hours(40);
      Assert::IsTrue(card(false).size() == 1 && card(false).front().title == L"Chronicle", L"The first visit has nothing before it");

      bench.absence = GameApp::Absence{left, bench.now};
      // Raiders were seen to light their drives, at a place that is on no map yet: nothing is said of it.
      CommonLogic::RaidSourceReport source;
      source.body = BodyId{static_cast<std::uint16_t>(bench.valen.BodyCount())};
      source.lit = left + SimDuration::Hours(35);
      bench.Hear(source, source.lit);
      Assert::AreEqual(std::size_t{4}, GameApp::ShownEntries(bench.Feed()).size());
      const std::vector<GameApp::RailItem> away = card(false);
      Assert::IsTrue(away.size() == 1 && away.front().headline);
      Assert::AreEqual(std::wstring(L"Cradle under siege, Siege of Cradle ended and Veil surveyed."), away.front().detail);
      Assert::IsFalse(card(true).front().headline, L"Read already");

      static_cast<void>(bench.Frame());
      static_cast<void>(bench.Tap(away.front().title));
      static_cast<void>(bench.Wait(GameApp::HANDOFF_MILLISECONDS));
      Assert::IsTrue(bench.Shows(L"Chronicle") && bench.Shows(L"Marrow surveyed") && bench.Shows(L"Cradle under siege"));
      Assert::IsFalse(bench.Shows(away.front().title), L"It has been read");
      // Its second entry is Veil's; the Log beside it can say the same.
      static_cast<void>(
        bench.TapAt(bench.Interface().TargetRect(NeuronClient::MakeId("chronicle-row", 1)).value_or(NeuronClient::Rect{}).Center()));
      Assert::IsFalse(bench.Interface().TargetRect(NeuronClient::MakeId("chronicle-sheet-close")).has_value(), L"The page closed");
      Assert::IsTrue(bench.screen.ShownCard().value_or(GameApp::BodyCard{}).body == bench.veil);
    }
  }

  // More than a page holds is turned through, and a page stays where it is as news comes in.
  // D427: the last fight a settlement told of is news on the rail, in the words the chronicle keeps it in.
  TEST_METHOD(AFightAtHomeIsNews)
  {
    struct Case
    {
      CommonLogic::SettlementFight fight;
      std::wstring title;
      std::wstring detail;
    };
    const std::vector<Case> cases = {
      {{.guardPoints = 2, .guardLeft = 1, .wallPoints = 1, .wallsLeft = 1, .raiderPoints = 2, .fought = true, .held = true},
       L"Raid on Cradle beaten off",
       L"2 of 2 raiders destroyed, 1 of 2 guard ships lost, the Shield unharmed."},
      {{.wallPoints = 1, .raiderPoints = 1, .fought = true, .held = true},
       L"Raid on Cradle beaten off",
       L"1 of 1 raiders destroyed, the Shield down 1 level."},
      {{.wallPoints = 2, .wallsLeft = 2, .raiderPoints = 1, .raidersLeft = 1, .held = true},
       L"Raiders turned back at Cradle",
       L"About 1 raider met the Shield. Nobody fired."},
      {{.guardPoints = 1, .raiderPoints = 4, .raidersLeft = 4, .fought = true},
       L"Raiders won the fight at Cradle",
       L"0 of 4 raiders destroyed, 1 of 1 guard ships lost."},
      {{.guardPoints = 1, .guardLeft = 1, .raiderPoints = 4, .raidersLeft = 4},
       L"The guard at Cradle refused battle",
       L"About 4 raiders met 1 guard ship. Nobody fired."}};
    for (const Case& shown : cases)
    {
      SystemBench bench(SYSTEM_TABLET);
      Assert::IsTrue(bench.view.KeepChronicle());
      CommonLogic::SettlementReport report;
      report.settlement = bench.cradle;
      report.fight = shown.fight;
      report.fight->at = bench.now;
      bench.Hear(report, bench.now);

      std::vector<GameApp::RailItem> items;
      GameApp::AppendFightNews(items, bench.Feed());
      Assert::AreEqual(std::size_t{1}, items.size());
      Assert::AreEqual(shown.title, items.front().title);
      Assert::AreEqual(shown.detail, items.front().detail);
      Assert::IsTrue(items.front().headline && items.front().threat != shown.fight.held);
      const std::span<const CommonLogic::ChronicleEntry> entries = bench.view.Chronicled()->Entries();
      Assert::AreEqual(shown.title, GameApp::ChronicleTextOf(entries.back(), bench.Feed()).title);

      bench.now = bench.now + SimDuration::Days(2);
      items.clear();
      GameApp::AppendFightNews(items, bench.Feed());
      Assert::IsFalse(items.front().headline, L"It goes down among the news after a day");
    }
  }

  // D427: raiders on their way are seen in the Outpost's sky, closing in, and a tap on them shows them on the map.
  TEST_METHOD(AnInboundRaidIsSeenInTheOutpostsSky)
  {
    for (const NeuronClient::Size viewport : {SYSTEM_PHONE, SYSTEM_TABLET, SYSTEM_DESKTOP})
    {
      SystemBench bench(viewport);
      const auto marks = [&]
      {
        const GameApp::BaseScreen* const home = bench.screen.PlanetScreen(bench.cradle);
        return home != nullptr ? home->Layout().inbound : std::vector<GameApp::BaseLayout::InboundMark>{};
      };
      static_cast<void>(bench.Frame());
      Assert::IsTrue(marks().empty());

      bench.HearScout(CommonLogic::ForceId{0});
      const std::vector<GameApp::InboundRaid> raids = GameApp::InboundRaidsAt(bench.Feed(), bench.cradle);
      Assert::IsTrue(raids.size() == 1 && raids.front().burning && raids.front().reaches > bench.now);
      Assert::IsTrue(GameApp::InboundRaidsAt(bench.Feed(), bench.veil).empty());
      static_cast<void>(bench.Frame());
      const std::vector<GameApp::BaseLayout::InboundMark> first = marks();
      Assert::AreEqual(std::size_t{1}, first.size());
      bench.now = raids.front().reaches - MINUTE;
      static_cast<void>(bench.Frame());
      const std::vector<GameApp::BaseLayout::InboundMark> last = marks();
      Assert::IsTrue(last.size() == 1 && last.front().at.y > first.front().at.y, L"Closer");
      // The upright station has the first to come on its right, the leaning one, whose head is there, on its left (D455).
      Assert::IsTrue(viewport.width == SYSTEM_PHONE.width ? last.front().at.x > first.front().at.x
                                                          : last.front().at.x < first.front().at.x);
      Assert::IsTrue(last.front().touch.Height() >= bench.Interface().TargetPixels());
      for (const GameApp::BaseLayout::InboundMark& mark : {first.front(), last.front()})
      {
        Assert::IsTrue(mark.label.top >= bench.screen.Layout().topBar.bottom, L"Its label is under the top bar");
        for (const NeuronClient::Rect& site : bench.screen.PlanetScreen(bench.cradle)->Layout().siteMarks)
        {
          const bool apart = mark.label.right <= site.left || site.right <= mark.label.left || mark.label.bottom <= site.top ||
                             site.bottom <= mark.label.top;
          Assert::IsTrue(apart, L"Its label is clear of the sites' marks");
        }
      }

      static_cast<void>(bench.TapAt(last.front().at));
      static_cast<void>(bench.Wait(GameApp::HANDOFF_MILLISECONDS));
      static_cast<void>(bench.Frame());
      const std::optional<GameApp::MapMark> selected = bench.screen.Map().Selected();
      Assert::IsTrue(selected.has_value() && selected->kind == GameApp::MapMarkKind::Track && selected->index == 0);
    }
  }

  TEST_METHOD(TheChronicleTurnsItsPages)
  {
    SystemBench bench(SYSTEM_TABLET);
    Assert::IsTrue(bench.view.KeepChronicle());
    CommonLogic::OutpostReport report = GameApp::BaseFixture(GameApp::BaseFixture::Moment::Start).Report();
    report.body = bench.cradle;
    report.region = SystemBench::REGION;
    report.outpost = 0;
    const auto build = [&](std::int32_t _level)
    {
      bench.now = bench.now + SimDuration::Hours(1);
      report.state.levels[static_cast<std::size_t>(CommonLogic::ModuleKind::Mine)] = _level;
      report.asOf = bench.now;
      bench.Hear(report, bench.now);
    };
    constexpr std::int32_t LEVELS = 40;
    for (std::int32_t level = 2; level < LEVELS; ++level)
    {
      build(level);
    }
    GameApp::ChronicleSheet sheet;
    NeuronClient::Ui ui(HalfEmMeasure);
    NeuronClient::DrawList drawn;
    const auto frame = [&](const std::vector<NeuronClient::InputEvent>& _input = {})
    {
      drawn.Clear();
      ui.Begin({SYSTEM_TABLET, {PIXELS_PER_MILLIMETER, true}, _input}, drawn);
      static_cast<void>(sheet.Show(ui, ui.Bounds(), bench.Feed(), {}));
      ui.End();
    };
    const auto shows = [&](std::wstring_view _text)
    { return std::ranges::any_of(drawn.Texts(), [&](const NeuronClient::TextItem& _item) { return _item.text == _text; }); };
    const auto tap = [&](std::string_view _button)
    {
      NeuronClient::InputEvent event;
      event.kind = NeuronClient::InputKind::Tap;
      event.position = ui.TargetRect(NeuronClient::MakeId(_button)).value_or(NeuronClient::Rect{}).Center();
      frame({event});
      frame();
    };
    sheet.Open();
    frame();
    Assert::IsTrue(shows(L"Mine 39 finished") && !shows(L"Mine 2 finished") && !shows(L"‹ Newer"));
    tap("chronicle-older");
    Assert::IsTrue(!shows(L"Mine 39 finished") && shows(L"‹ Newer"));
    std::wstring first;
    for (const NeuronClient::TextItem& item : drawn.Texts())
    {
      if (first.empty() && item.text.starts_with(L"Mine "))
      {
        first = item.text;
      }
    }
    build(LEVELS);
    frame();
    Assert::IsTrue(shows(first) && !shows(L"Mine 40 finished"));
    for (int turn = 0; turn < LEVELS && shows(L"Older ›"); ++turn)
    {
      tap("chronicle-older");
    }
    Assert::IsTrue(shows(L"Mine 2 finished"), L"The first of it is reached");
    for (int turn = 0; turn < LEVELS && shows(L"‹ Newer"); ++turn)
    {
      tap("chronicle-newer");
    }
    Assert::IsTrue(shows(L"Mine 40 finished"));
  }

  TEST_METHOD(TheMissingRadioIsFollowedFromTheDarkShipToMarrow)
  {
    // D423: the dark ship on Cradle's card, inspected by a docked survey ship; its record leads to Veil, Veil's
    // signal to the service rack, and the rack's record to Marrow. Each record stays, and turns to the others.
    using CommonLogic::DiscoveryRecord;
    for (const NeuronClient::Size viewport : {SYSTEM_PHONE, SYSTEM_TABLET})
    {
      SystemBench bench(viewport);
      std::vector<CommonLogic::OrderRequest> sent;
      bench.orders.submit = [&sent](const CommonLogic::OrderRequest& _request, CommonLogic::OrderOrigin /*_origin*/)
      {
        sent.push_back(_request);
        return std::optional<std::uint64_t>{sent.size()};
      };
      const auto select = [&](BodyId _body)
      {
        bench.screen.ChooseBody(_body);
        static_cast<void>(bench.Wait(GameApp::HANDOFF_MILLISECONDS));
      };
      const auto news = [&](std::wstring_view _title)
      {
        const std::vector<GameApp::RailItem> items = GameApp::OutcomeRailItems(bench.Feed(), {});
        return std::ranges::count(items, _title, &GameApp::RailItem::title);
      };
      CommonLogic::OutpostReport report = GameApp::BaseFixture(GameApp::BaseFixture::Moment::Start).Report();
      report.body = bench.cradle;
      report.region = SystemBench::REGION;
      report.outpost = 0;
      report.asOf = bench.now;
      report.fleet.clear();
      bench.Hear(report, bench.now);
      Assert::AreEqual(std::ptrdiff_t{0}, news(L"A dark ship near Cradle"), L"Nothing to do with it yet");

      bench.OnTheMap();
      select(bench.cradle);
      static_cast<void>(bench.Tap(L"Look at the dark ship"));
      Assert::IsTrue(bench.Shows(L"It takes a survey ship docked at Cradle."));
      static_cast<void>(bench.TapClose("discovery-sheet"));

      report.fleet = {{8, CommonLogic::ShipKind::Survey, CommonLogic::ShipStatus::Docked, bench.cradle, bench.cradle}};
      bench.Hear(report, bench.now);
      Assert::AreEqual(std::ptrdiff_t{1}, news(L"A dark ship near Cradle"));
      static_cast<void>(bench.Tap(L"Look at the dark ship"));
      static_cast<void>(bench.Tap(L"Inspect it"));
      Assert::AreEqual(std::size_t{1}, sent.size());
      const CommonLogic::OrderRequest order = sent.empty() ? CommonLogic::OrderRequest{} : sent.front();
      Assert::IsTrue(order.kind == CommonLogic::OrderKind::SendShip && order.ship == 8 && order.site == bench.cradle &&
                     order.errand == CommonLogic::ShipErrand::Inspect);

      report.fleet.front().status = CommonLogic::ShipStatus::Inspecting;
      report.fleet.front().ends = bench.now + SimDuration::Minutes(CommonLogic::INSPECTION_MINUTES);
      bench.Hear(report, bench.now);
      static_cast<void>(bench.Tap(L"Look at the dark ship"));
      Assert::IsTrue(bench.ShowsStarting(L"The survey ship is at work there."));
      Assert::IsFalse(bench.Shows(L"Inspect it"));
      static_cast<void>(bench.TapClose("discovery-sheet"));

      bench.Hear(CommonLogic::DiscoveryReport{DiscoveryRecord::Mount, bench.cradle, bench.now}, bench.now);
      Assert::IsTrue(news(L"Four clean bolts") == 1 && news(L"A dark ship near Cradle") == 0);
      static_cast<void>(bench.Frame());
      static_cast<void>(bench.Tap(L"What we found here"));
      Assert::IsTrue(bench.Shows(L"Four clean bolts"));
      static_cast<void>(bench.Tap(L"Show Veil"));
      static_cast<void>(bench.Wait(GameApp::HANDOFF_MILLISECONDS));
      Assert::IsTrue(bench.screen.ShownCard().value_or(GameApp::BodyCard{}).body == bench.veil);

      bench.Hear(CommonLogic::DiscoveryReport{DiscoveryRecord::Signal, bench.veil, bench.now}, bench.now + SimDuration::Minutes(1));
      bench.now = bench.now + SimDuration::Minutes(1);
      static_cast<void>(bench.Frame());
      static_cast<void>(bench.Tap(L"Look at the service rack"));
      Assert::IsTrue(bench.Shows(L"It takes a survey ship docked at Veil."));
      static_cast<void>(bench.Tap(L"What we know so far"));
      Assert::IsTrue(bench.Shows(L"A voice above Veil"));
      static_cast<void>(bench.Tap(L"‹ Earlier"));
      Assert::IsTrue(bench.Shows(L"Four clean bolts") && !bench.Shows(L"Show Veil"));
      static_cast<void>(bench.TapClose("discovery-sheet"));

      bench.Hear(CommonLogic::DiscoveryReport{DiscoveryRecord::Crate, bench.veil, bench.now}, bench.now);
      static_cast<void>(bench.Frame());
      static_cast<void>(bench.Tap(L"What we found here"));
      Assert::IsTrue(bench.Shows(L"Six empty sockets"));
      static_cast<void>(bench.Tap(L"Show Marrow"));
      static_cast<void>(bench.Wait(GameApp::HANDOFF_MILLISECONDS));
      Assert::IsTrue(bench.screen.ShownCard().value_or(GameApp::BodyCard{}).name == L"Marrow");

      const BodyId marrow = bench.screen.ShownCard().value_or(GameApp::BodyCard{}).body;
      bench.Hear(CommonLogic::DiscoveryReport{DiscoveryRecord::Pad, marrow, bench.now}, bench.now);
      static_cast<void>(bench.Frame());
      Assert::IsTrue(news(L"A crate on Marrow") == 1);
      static_cast<void>(bench.Tap(L"Look at the dark hull"));
      Assert::IsTrue(bench.Shows(L"On Marrow") && bench.Shows(L"It takes a survey ship docked at Marrow."));
      static_cast<void>(bench.Tap(L"What we know so far"));
      Assert::IsTrue(bench.Shows(L"A crate on Marrow") && bench.Shows(L"Look at the dark hull"));
      static_cast<void>(bench.Tap(L"‹ Earlier"));
      Assert::IsTrue(bench.Shows(L"Six empty sockets") && !bench.Shows(L"Show Marrow"), L"Marrow has told what it had");
      static_cast<void>(bench.TapClose("discovery-sheet"));
      bench.Hear(CommonLogic::DiscoveryReport{DiscoveryRecord::Hull, marrow, bench.now}, bench.now);
      static_cast<void>(bench.Frame());
      static_cast<void>(bench.Tap(L"What we found here"));
      Assert::IsTrue(bench.Shows(L"Lark called first") && !bench.Shows(L"Show where the raiders fly from"), L"No raid is traced");

      // With a raid traced, and its source on the map, the last record leads there.
      const BodyId source{static_cast<std::uint16_t>(bench.valen.BodyCount())};
      CommonLogic::RaidSourceReport traced;
      traced.body = source;
      traced.parent = bench.valen.FindGroup("Hollin").value_or(CommonLogic::GroupId{});
      traced.orbit = CommonLogic::Orbit::Circular(CommonLogic::METERS_PER_AU * 0.5, 1.0e18, 1.0, true);
      bench.Hear(traced, bench.now);
      static_cast<void>(bench.Frame());
      Assert::IsFalse(bench.Shows(L"Show where the raiders fly from"), L"It is on no map yet");
      GameApp::KnownSystem known;
      bench.brief.system = CommonLogic::SystemKind::ValenWithSplint;
      bench.valen = known.Of(bench.brief.system, &bench.view, bench.now);
      static_cast<void>(bench.Frame());
      static_cast<void>(bench.Tap(L"Show where the raiders fly from"));
      static_cast<void>(bench.Wait(GameApp::HANDOFF_MILLISECONDS));
      Assert::IsTrue(bench.screen.ShownCard().value_or(GameApp::BodyCard{}).body == source);

      // D430: the base's tallies lead on to Tessaly Reach, where the door is, and then what it opens on.
      const BodyId reach = bench.valen.FindBody("Tessaly Reach").value_or(BodyId{});
      bench.Hear(CommonLogic::DiscoveryReport{DiscoveryRecord::Tally, source, bench.now}, bench.now);
      static_cast<void>(bench.Frame());
      static_cast<void>(bench.Tap(L"What we found here"));
      Assert::IsTrue(bench.Shows(L"They were counting"));
      static_cast<void>(bench.Tap(L"Show Tessaly Reach"));
      static_cast<void>(bench.Wait(GameApp::HANDOFF_MILLISECONDS));
      Assert::IsTrue(bench.screen.ShownCard().value_or(GameApp::BodyCard{}).body == reach);
      bench.Hear(CommonLogic::DiscoveryReport{DiscoveryRecord::Door, reach, bench.now}, bench.now);
      static_cast<void>(bench.Frame());
      static_cast<void>(bench.Tap(L"Look at the door"));
      Assert::IsTrue(bench.Shows(L"Near Tessaly Reach") && bench.Shows(L"It takes a survey ship docked at Tessaly Reach."));
      static_cast<void>(bench.TapClose("discovery-sheet"));
      bench.Hear(CommonLogic::DiscoveryReport{DiscoveryRecord::Threshold, reach, bench.now}, bench.now);
      static_cast<void>(bench.Frame());
      static_cast<void>(bench.Tap(L"What we found here"));
      Assert::IsTrue(bench.Shows(L"It stands open") && !bench.Shows(L"Show Tessaly Reach"));
    }
  }

  TEST_METHOD(TheOldWarIsFollowedFromHomeToTheShelterOnSplint)
  {
    // D436: the records found at Cradle lead on to where the story is told next, the trader's word to Splint once
    // it is on the map, and the shelter there to its notebook.
    using CommonLogic::DiscoveryRecord;
    for (const NeuronClient::Size viewport : {SYSTEM_PHONE, SYSTEM_TABLET})
    {
      SystemBench bench(viewport);
      const auto select = [&](BodyId _body)
      {
        bench.screen.ChooseBody(_body);
        static_cast<void>(bench.Wait(GameApp::HANDOFF_MILLISECONDS));
      };
      const auto shown = [&] { return bench.screen.ShownCard().value_or(GameApp::BodyCard{}); };
      CommonLogic::OutpostReport report = GameApp::BaseFixture(GameApp::BaseFixture::Moment::Start).Report();
      report.body = bench.cradle;
      report.region = SystemBench::REGION;
      report.outpost = 0;
      report.asOf = bench.now;
      report.fleet.clear();
      bench.Hear(report, bench.now);
      bench.Hear(CommonLogic::DiscoveryReport{DiscoveryRecord::Mount, bench.cradle, bench.now}, bench.now);
      bench.OnTheMap();

      const auto open = [&](DiscoveryRecord _record, std::wstring_view _title)
      {
        bench.now = bench.now + SimDuration::Minutes(1);
        bench.Hear(CommonLogic::DiscoveryReport{_record, bench.cradle, bench.now}, bench.now);
        select(bench.cradle);
        static_cast<void>(bench.Tap(L"What we found here"));
        Assert::IsTrue(bench.Shows(_title));
      };
      open(DiscoveryRecord::Minute, L"A minute's silence");
      static_cast<void>(bench.Tap(L"Show Veil"));
      static_cast<void>(bench.Wait(GameApp::HANDOFF_MILLISECONDS));
      Assert::IsTrue(shown().body == bench.veil);
      open(DiscoveryRecord::Drill, L"Drill nine");
      static_cast<void>(bench.Tap(L"Show Marrow"));
      static_cast<void>(bench.Wait(GameApp::HANDOFF_MILLISECONDS));
      Assert::IsTrue(shown().name == L"Marrow");
      open(DiscoveryRecord::Half, L"Their half");
      Assert::IsFalse(bench.Shows(L"Show Splint"), L"Splint is on no map before stage B");

      bench.valen = CommonLogic::MakeSystem(CommonLogic::SystemKind::ValenWithSplint);
      bench.brief.system = CommonLogic::SystemKind::ValenWithSplint;
      static_cast<void>(bench.Frame());
      static_cast<void>(bench.Tap(L"Show Splint"));
      static_cast<void>(bench.Wait(GameApp::HANDOFF_MILLISECONDS));
      const BodyId splint = shown().body;
      Assert::IsTrue(shown().name == L"Splint");

      bench.Hear(CommonLogic::DiscoveryReport{DiscoveryRecord::Shelter, splint, bench.now}, bench.now);
      static_cast<void>(bench.Frame());
      static_cast<void>(bench.Tap(L"Look inside the shelter"));
      Assert::IsTrue(bench.Shows(L"On Splint") && bench.Shows(L"It takes a survey ship docked at Splint."));
      static_cast<void>(bench.TapClose("discovery-sheet"));
      bench.Hear(CommonLogic::DiscoveryReport{DiscoveryRecord::Notebook, splint, bench.now}, bench.now);
      static_cast<void>(bench.Frame());
      static_cast<void>(bench.Tap(L"What we found here"));
      Assert::IsTrue(bench.Shows(L"Read before") && !bench.Shows(L"Look inside the shelter"));
    }
  }

  TEST_METHOD(AFallenBaseIsNamedSoAndTheNextJoinsTheMapBesideIt)
  {
    // D422: once a strike's word says that every raider at the base was destroyed, the map calls it the fallen
    // base and no strike is planned there. The next base is a raid source of its own when its light is seen.
    SystemBench bench(SYSTEM_TABLET);
    bench.now = CommonLogic::SimTime::Start() + CommonLogic::SimDuration::Days(CommonLogic::STAGE_B_FROM_DAYS);
    bench.brief.system = CommonLogic::SystemKind::ValenWithSplint;
    const BodyId first{static_cast<std::uint16_t>(CommonLogic::MakeSystem(CommonLogic::SystemKind::ValenWithSplint).BodyCount())};
    CommonLogic::RaidSourceReport traced;
    traced.body = first;
    traced.parent = bench.valen.FindGroup("Hollin").value_or(CommonLogic::GroupId{});
    traced.orbit = CommonLogic::Orbit::Circular(CommonLogic::METERS_PER_AU * 0.5, 1.0e18, 1.0, true);
    bench.Hear(traced, bench.now);
    CommonLogic::SurveyReport survey;
    survey.body = first;
    survey.surveyed = bench.now;
    survey.guardPoints = 3;
    bench.Hear(survey, bench.now);
    GameApp::KnownSystem known;
    Assert::IsTrue(known.Of(bench.brief.system, &bench.view, bench.now).FindBody("Raiders' base") == std::optional<BodyId>{first});

    CommonLogic::Order order;
    order.id = 1;
    order.kind = CommonLogic::OrderKind::Operation;
    order.operation.aim = CommonLogic::Aim::Strike;
    order.operation.target = first;
    order.operation.end = CommonLogic::EndCondition::ReturnAfterEngagement;
    order.operation.ships = {2, 3, 4, 5};
    bench.view.Record(order, CommonLogic::OrderMoments{});
    CommonLogic::OperationReport word;
    word.order = order.id;
    word.moment = CommonLogic::OperationMoment::Acts;
    word.at = bench.now;
    word.body = first;
    word.fought = true;
    word.battle = CommonLogic::BattleReport{4, 3, 3, 0, true, true};
    bench.Hear(word, bench.now);
    traced.body = BodyId{static_cast<std::uint16_t>(first.index + 1)};
    traced.orbit = CommonLogic::Orbit::Circular(CommonLogic::METERS_PER_AU * 0.65, 1.0e18, 2.0, true);
    bench.Hear(traced, bench.now);
    bench.valen = known.Of(bench.brief.system, &bench.view, bench.now);
    Assert::IsTrue(bench.valen.FindBody("Fallen base") == std::optional<BodyId>{first});
    Assert::IsTrue(bench.valen.FindBody("Raid source") == std::optional<BodyId>{traced.body});
    Assert::IsFalse(bench.valen.FindBody("Raiders' base").has_value());

    const std::vector<GameApp::RailItem> news = GameApp::OutcomeRailItems(bench.Feed(), {});
    const auto titled = [&](std::wstring_view _title) { return std::ranges::count(news, _title, &GameApp::RailItem::title); };
    Assert::IsTrue(titled(L"Raiders' base found") == 1 && titled(L"Strike won at Raiders' base") == 1 &&
                   titled(L"Raid source traced") == 2);
    Assert::AreEqual(std::ptrdiff_t{2}, std::ranges::count_if(news, &GameApp::RailItem::headline),
                     L"The strike and the new place stand above the offers, not the first trace");

    bench.OnTheMap();
    bench.screen.ChooseBody(first);
    static_cast<void>(bench.Wait(GameApp::HANDOFF_MILLISECONDS));
    const GameApp::BodyCard card = bench.screen.ShownCard().value_or(GameApp::BodyCard{});
    Assert::IsTrue(card.name == L"Fallen base" && card.kind == L"The raiders' base until your strike");
    Assert::IsTrue(!card.canStrike && !card.canSend && card.lastStrike.has_value());
    static_cast<void>(bench.Tap(L"Last strike"));
    Assert::IsTrue(bench.Shows(L"STRIKE REPORT"), L"The report of the strike that felled it opens from the card");
    static_cast<void>(bench.TapClose("strike-report"));
    bench.screen.ChooseBody(traced.body);
    static_cast<void>(bench.Wait(GameApp::HANDOFF_MILLISECONDS));
    Assert::IsTrue(bench.screen.ShownCard().value_or(GameApp::BodyCard{}).canSend);
  }

  TEST_METHOD(AStrikesWordIsNewsAndItsReportOpensFromTheRailAndTheCard)
  {
    // D420: what a strike's marks say, in the rail's words and the report sheet's, on phone and tablet.
    using CommonLogic::BattleReport;
    using CommonLogic::Expectation;
    using CommonLogic::OperationMoment;
    for (const NeuronClient::Size viewport : {SYSTEM_PHONE, SYSTEM_TABLET})
    {
      SystemBench bench(viewport);
      const BodyId target = bench.veil;
      CommonLogic::RaidSourceReport traced;
      traced.body = target;
      bench.Hear(traced, bench.now);
      CommonLogic::SurveyReport survey;
      survey.body = target;
      survey.surveyed = bench.now;
      survey.guardPoints = 3;
      bench.Hear(survey, bench.now);

      CommonLogic::Order order;
      order.id = 1;
      order.kind = CommonLogic::OrderKind::Operation;
      order.operation.aim = CommonLogic::Aim::Strike;
      order.operation.target = target;
      order.operation.end = CommonLogic::EndCondition::ReturnAfterEngagement;
      order.operation.ships = {2, 3, 4, 5};
      const CommonLogic::SimTime at = bench.now + CommonLogic::SimDuration::Hours(1);
      const auto storyOf = [&](std::vector<Expectation> _marks, CommonLogic::EndCondition _end)
      {
        CommonLogic::OrderRecord record;
        record.order = order;
        record.order.operation.end = _end;
        record.expected = std::move(_marks);
        const std::optional<GameApp::StrikeStory> story = GameApp::StrikeStoryOf(record, bench.valen, {});
        return story.has_value() ? story->headline + L"|" + story->detail + L"|" + story->after : std::wstring{};
      };
      const auto fought = [&](const BattleReport& _battle)
      { return std::vector<Expectation>{{OperationMoment::Acts, at, at, at, false, false, _battle}}; };
      constexpr auto RETURN = CommonLogic::EndCondition::ReturnAfterEngagement;
      constexpr auto STAY = CommonLogic::EndCondition::Stay;
      Assert::AreEqual(std::wstring(), storyOf({{OperationMoment::Acts, at, at}}, RETURN), L"No word yet");
      Assert::AreEqual(
        std::wstring(L"Strike won at Veil|3 raiders destroyed, 1 ship lost. The base has fallen.|The other 3 are coming home."),
        storyOf(fought({4, 3, 3, 0, true, true}), RETURN));
      Assert::AreEqual(
        std::wstring(L"Strike won at Veil|3 raiders destroyed, 1 ship lost. The base has fallen. They took back 14.0 materials and 6.2 "
                     L"propellant.|The other 3 are coming home."),
        storyOf(fought({4, 3, 3, 0, true, true, 140, 62}), RETURN));
      order.operation.runsDark = true; // D434
      Assert::AreEqual(std::wstring(L"Strike won at Veil|They never saw it coming. 3 raiders destroyed, 1 ship lost. The base has fallen.|"
                                    L"The other 3 are coming home."),
                       storyOf(fought({4, 3, 3, 0, true, true}), RETURN));
      order.operation.runsDark = false;
      Assert::AreEqual(std::wstring(L"Strike won at Veil|1 raider destroyed, no ship lost. The base has fallen.|All 4 hold the place."),
                       storyOf(fought({4, 4, 1, 0, true, true}), STAY));
      Assert::AreEqual(
        std::wstring(L"Strike thrown back from Veil|3 of 4 ships lost, 1 raider destroyed. 5 still hold it.|The other 1 is falling back."),
        storyOf(fought({4, 1, 6, 5, true, false}), RETURN));
      Assert::AreEqual(
        std::wstring(L"Strike turned back from Veil|9 raiders held it, more than the odds they were given.|All 4 are falling back."),
        storyOf(fought({4, 4, 9, 9, false, false}), RETURN));
      Assert::AreEqual(std::wstring(L"Nobody at Veil|The strike landed and met no raiders.|All 4 wait there for a fight."),
                       storyOf({{OperationMoment::Acts, at, at, at}}, RETURN));
      Assert::IsTrue(storyOf({{OperationMoment::Arrives, at, at, at, true, true}, {OperationMoment::Acts, at, at, at, true, true}}, RETURN)
                       .ends_with(L"The 4 guard ships are counted lost.|"));

      // Its word heard: the rail's headline, the card's newer guard, and the sheet from either.
      bench.view.Record(order, CommonLogic::OrderMoments{});
      CommonLogic::OperationReport word;
      word.order = order.id;
      word.moment = OperationMoment::Acts;
      word.at = at;
      word.body = target;
      word.fought = true;
      word.battle = BattleReport{4, 1, 3, 2, true, false};
      bench.Hear(word, at);
      bench.now = at;
      const std::vector<GameApp::RailItem> news = GameApp::OutcomeRailItems(bench.Feed(), {});
      const auto item = std::ranges::find(news, L"Strike thrown back from Veil", &GameApp::RailItem::title);
      Assert::IsTrue(item != news.end() && item->headline && item->threat && item->jump.kind == GameApp::RailJump::Kind::Strike &&
                     item->jump.body == target);

      bench.OnTheMap();
      bench.screen.ChooseBody(target);
      static_cast<void>(bench.Wait(GameApp::HANDOFF_MILLISECONDS));
      Assert::IsTrue(bench.screen.ShownCard().value_or(GameApp::BodyCard{}).kind == L"Guard 2 after your strike");
      Assert::IsFalse(bench.Shows(L"STRIKE REPORT"));
      static_cast<void>(bench.Tap(L"Last strike"));
      Assert::IsTrue(bench.Shows(L"STRIKE REPORT"));
      Assert::IsTrue(bench.Shows(L"The other 1 is falling back."));
      Assert::IsTrue(bench.Shows(L"4 → 1") && bench.Shows(L"3 → 2"));
    }
  }

  TEST_METHOD(AGuardShipWhoseFlightHasEndedIsDockedWhereItWasBound)
  {
    // A base's report has a guard ship flying until its next one. Once its flight has ended it is docked
    // where it was bound, but not where raiders fly from: it may have been lost there (D419).
    const CommonLogic::SimTime ends = CommonLogic::SimTime::Start() + CommonLogic::SimDuration::Days(12);
    CommonLogic::ShipReport ship{7, CommonLogic::ShipKind::Guard, CommonLogic::ShipStatus::Flying, BodyId{1}, BodyId{2}};
    ship.ends = ends;
    SystemBench bench(SYSTEM_TABLET);
    Assert::IsTrue(GameApp::ShipAsOf(ship, &bench.view, ends - CommonLogic::SimDuration::Minutes(1)).status ==
                   CommonLogic::ShipStatus::Flying);
    const CommonLogic::ShipReport landed = GameApp::ShipAsOf(ship, &bench.view, ends);
    Assert::IsTrue(landed.status == CommonLogic::ShipStatus::Docked && landed.body == BodyId{2});
    CommonLogic::RaidSourceReport source;
    source.body = BodyId{2};
    bench.Hear(source, ends);
    Assert::IsTrue(GameApp::ShipAsOf(ship, &bench.view, ends).status == CommonLogic::ShipStatus::Flying);
  }

  TEST_METHOD(TheMostRaidersAStrikeFightsFollowsItsOdds)
  {
    Assert::AreEqual(4, GameApp::MostFought(3, CommonLogic::AcceptedOdds::ThreeToTwo).value_or(-1));
    Assert::AreEqual(3, GameApp::MostFought(3, CommonLogic::AcceptedOdds::Evens).value_or(-1));
    Assert::AreEqual(6, GameApp::MostFought(3, CommonLogic::AcceptedOdds::TwoToOne).value_or(-1));
    Assert::IsFalse(GameApp::MostFought(3, CommonLogic::AcceptedOdds::Any).has_value());
    Assert::AreEqual(6, GameApp::MostFought(3, CommonLogic::AcceptedOdds::ThreeToTwo, true).value_or(-1), L"Dark, they count one more");
  }

  TEST_METHOD(SendAShipHereOpensTheSendSheetOnTheBody)
  {
    // D166 from the card: the send sheet opens with the body filled in; its Close goes back to the
    // map, with the card still up.
    for (const NeuronClient::Size viewport : {SYSTEM_PHONE, SYSTEM_TABLET})
    {
      SystemBench bench(viewport);
      bench.OnTheMap();
      bench.screen.ChooseBody(bench.veil);
      static_cast<void>(bench.Frame());
      static_cast<void>(bench.Tap(L"Send a ship here"));
      const std::optional<GameApp::SendRequest> sending = bench.screen.Sending();
      Assert::IsTrue(sending.has_value() && !sending->ship.has_value() && sending->to == std::optional<CommonLogic::BodyId>{bench.veil});
      Assert::IsTrue(bench.Shows(L"No ship of the base's is docked to send."));

      static_cast<void>(bench.TapClose("send-sheet"));
      Assert::IsFalse(bench.screen.Sending().has_value());
      Assert::IsTrue(bench.screen.Zoom().Stage() == ZoomStage::Map);
      Assert::IsTrue(bench.screen.ShownCard().has_value() && bench.screen.ShownCard()->name == L"Veil");
    }
  }

  TEST_METHOD(TessalyIsAPointerAtTheEdge)
  {
    // D176: Tessaly, 34.8 AU out, is off the inner system's map, and keeps a pointer at its edge.
    SystemBench bench(SYSTEM_TABLET);
    bench.OnTheMap();
    const BodyId tessaly = bench.valen.FindBody("Tessaly Reach").value_or(BodyId{});
    const std::span<const BodyId> pointers = bench.screen.Map().EdgePointers();
    Assert::IsTrue(std::ranges::find(pointers, tessaly) != pointers.end(), L"A pointer to Tessaly");
    Assert::IsTrue(bench.Shows(L"TESSALY REACH"), L"Named");
    // Its distance is on the pointer where there is room, and on the card a tap on it opens (D204).
    if (!bench.ShowsStarting(L"34.8"))
    {
      static_cast<void>(bench.Tap(L"TESSALY REACH"));
    }
    Assert::IsTrue(bench.ShowsStarting(L"34.8"), L"With its distance");
  }

  TEST_METHOD(DockedTheSeatIsABadgeOnItsBase)
  {
    // D169, D200: docked, "YOU" is on the base's tag, and the home base reads "home base · live", once
    // the home group is framed and its moons part from Hollin.
    SystemBench bench(SYSTEM_TABLET);
    bench.OnTheMap();
    Assert::IsTrue(bench.Shows(L"CRADLE · YOU"));
    Assert::IsTrue(bench.Shows(L"home base · live"));
  }

  TEST_METHOD(EachOutpostHasItsOwnPlanetScreen)
  {
    SystemBench bench(SYSTEM_TABLET, true);
    static_cast<void>(bench.Frame());
    const std::vector<BodyId> outposts = bench.screen.Outposts();
    Assert::AreEqual(std::size_t{2}, outposts.size());
    Assert::IsTrue(outposts.front() == bench.cradle, L"The home base, which the screen opens on, comes first");
    Assert::IsTrue(bench.screen.PlanetScreen(bench.cradle)->Outpost() == bench.cradle);
    Assert::IsTrue(bench.screen.PlanetScreen(bench.veil)->Outpost() == bench.veil);

    // The chamberlain's hints are the seat's, read from the home base: once, and under no base's name.
    Assert::IsTrue(bench.Shows(L"Your first build: a Shipyard"));
    Assert::IsFalse(bench.ShowsStarting(L"Veil · "));

    bench.screen.ChooseBody(bench.veil);
    static_cast<void>(bench.Frame());
    static_cast<void>(bench.Wait(GameApp::HANDOFF_MILLISECONDS));
    static_cast<void>(bench.Frame());
    static_cast<void>(bench.Tap(L"View base ↗"));
    static_cast<void>(bench.Wait(GameApp::HANDOFF_MILLISECONDS));
    Assert::IsTrue(bench.screen.Zoom().Stage() == ZoomStage::Outpost);
    Assert::IsTrue(bench.screen.Zoom().Subject() == bench.veil);
  }

  TEST_METHOD(ARailCardLandsOnItsOutpostsScreen)
  {
    SystemBench bench(SYSTEM_TABLET, true);
    static_cast<void>(bench.Frame());
    // From Cradle's screen, a card of Veil's site: the screen glides to Veil and opens the site there.
    bench.screen.Jump({GameApp::RailJump::Kind::Site, 3, bench.veil});
    static_cast<void>(bench.Frame());
    Assert::IsTrue(bench.screen.Zoom().Stage() == ZoomStage::Entering);
    Assert::IsFalse(bench.screen.PlanetScreen(bench.veil)->SheetSite().has_value());
    static_cast<void>(bench.Wait(GameApp::HANDOFF_MILLISECONDS));
    static_cast<void>(bench.Frame());
    Assert::IsTrue(bench.screen.Zoom().Subject() == bench.veil);
    Assert::IsTrue(bench.screen.PlanetScreen(bench.veil)->SheetSite() == 3u);
    Assert::IsFalse(bench.screen.PlanetScreen(bench.cradle)->SheetSite().has_value());

    // A card of the screen's own outpost opens there at once, with no glide.
    bench.screen.Jump({GameApp::RailJump::Kind::Site, 4, std::nullopt});
    static_cast<void>(bench.Frame());
    Assert::IsTrue(bench.screen.Zoom().Stage() == ZoomStage::Outpost);
    Assert::IsTrue(bench.screen.PlanetScreen(bench.veil)->SheetSite() == 4u);
  }
};

// D177's body card, worked out from what the seat was told (ADR-040).
TEST_CLASS(BodyCardTests)
{
public:
  TEST_METHOD(TheHomeBaseIsLiveWhereTheSeatIsDocked)
  {
    SystemBench bench(SYSTEM_TABLET);
    const GameApp::BodyCard card = Card(bench, bench.cradle);
    Assert::AreEqual(std::wstring(L"Cradle"), card.name);
    Assert::AreEqual(std::wstring(L"Home base · Hollin"), card.kind);
    Assert::AreEqual(std::wstring(L"Live"), card.report);
    Assert::AreEqual(std::wstring(L"Home base · live"), card.mapLine);
    Assert::IsTrue(card.live && card.hasBase && card.canSend);
    Assert::IsFalse(card.isFar);
  }

  TEST_METHOD(ANearBodyWithoutABaseHasItsSurveyAndTheLightAcrossTheGroup)
  {
    SystemBench bench(SYSTEM_TABLET);
    const GameApp::BodyCard unsurveyed = Card(bench, bench.veil);
    Assert::AreEqual(std::wstring(L"Hollin's group · not surveyed"), unsurveyed.kind);
    Assert::AreEqual(std::wstring(L"No report yet"), unsurveyed.report);
    Assert::AreEqual(std::wstring(L"400,000 km"), unsurveyed.distance);
    Assert::IsTrue(unsurveyed.canSend);
    Assert::IsFalse(unsurveyed.hasBase || unsurveyed.isFar || unsurveyed.live);

    // A survey seen two hours ago dates the card, by when it was made, not when it arrived.
    bench.Hear(CommonLogic::SurveyReport{bench.veil, bench.now - SimDuration::Hours(2), std::nullopt}, bench.now - SimDuration::Hours(1));
    const GameApp::BodyCard surveyed = Card(bench, bench.veil);
    Assert::AreEqual(std::wstring(L"Hollin's group · surveyed"), surveyed.kind);
    Assert::AreEqual(std::wstring(L"2 h old"), surveyed.report);
    // What the survey found is on the card, as D164's sheet had it (ADR-040).
    Assert::AreEqual(std::format(L"{} build sites, all free · Command up to {}",
                                 CommonLogic::CommandSites(1) - CommonLogic::OUTPOST_FEWER_SITES,
                                 CommonLogic::OUTPOST_COMMAND_HIGHEST_LEVEL),
                     surveyed.sitesLine);
    Assert::IsTrue(surveyed.surveyLine.starts_with(L"Surveyed ") && surveyed.surveyLine.ends_with(L" · unclaimed"));
    Assert::IsTrue(unsurveyed.sitesLine.empty() && unsurveyed.surveyLine.empty(), L"An unsurveyed card stays as it was");
  }

  TEST_METHOD(AFarPlaceIsShownAsLastReported)
  {
    SystemBench bench(SYSTEM_TABLET);
    const GameApp::BodyCard card = Card(bench, bench.marrow);
    Assert::IsTrue(card.isFar);
    Assert::IsTrue(card.canSend && !card.hasBase, L"D224: a ship can be sent, to survey it or to move");
    // D224: the flight at 1 g from the seat's place, as the rules plan it.
    const std::optional<CommonLogic::Flight> flight =
      CommonLogic::PlanFlight(bench.valen, bench.cradle, bench.marrow, bench.now, {CommonLogic::MILLI_G_PER_G, std::nullopt});
    Assert::IsTrue(flight.has_value());
    Assert::AreEqual(L"Flight at 1 g: " + GameApp::DurationText(flight.has_value() ? flight->arrival - flight->departure : SimDuration{}),
                     card.flight);
    Assert::IsTrue(Card(bench, bench.veil).flight.empty(), L"Only a far place's card gives it");
    Assert::AreEqual(std::wstring(L"Far group · not surveyed"), card.kind);
    Assert::AreEqual(std::wstring(L"0.61 AU"), card.distance,
                     L"Marrow, 0.6 AU from Hollin, seen from Cradle 2 million km sunward of it (D195)");
    Assert::AreEqual(std::wstring(L"No report yet"), card.mapLine);
    Assert::IsFalse(card.light.empty());

    bench.Hear(CommonLogic::SurveyReport{bench.marrow, bench.now - SimDuration::Hours(9), std::nullopt}, bench.now - SimDuration::Hours(8));
    Assert::AreEqual(std::wstring(L"9 h old"), Card(bench, bench.marrow).mapLine);
    Assert::IsTrue(Card(bench, bench.marrow).sitesLine.empty(), L"A far card stays as it was, surveyed or not");
  }

  TEST_METHOD(DistancesReadInAstronomicalUnitsOrKilometres)
  {
    Assert::AreEqual(std::wstring(L"34.8 AU"), GameApp::DistanceText(34.8 * CommonLogic::METERS_PER_AU));
    Assert::AreEqual(std::wstring(L"0.60 AU"), GameApp::DistanceText(0.6 * CommonLogic::METERS_PER_AU));
    Assert::AreEqual(std::wstring(L"0.01 AU"), GameApp::DistanceText(0.01 * CommonLogic::METERS_PER_AU));
    Assert::AreEqual(std::wstring(L"400,000 km"), GameApp::DistanceText(400'000'000.0));
  }

private:
  [[nodiscard]] static GameApp::BodyCard Card(const SystemBench& _bench, BodyId _body)
  {
    const GameApp::SeatFeed feed = _bench.Feed();
    const std::vector<BodyId> outposts = {_bench.cradle};
    return GameApp::ReadBodyCard(_bench.valen, _body, _bench.view, _bench.brief, feed.location, feed.now, feed.delayScaleHundredths,
                                 _bench.valen.BodyAt(_bench.cradle).group, outposts,
                                 SimDuration::Hours(CommonLogic::FIRST_WEEK_START_HOUR));
  }
};

// The outpost's look (D179 to D182, ADR-041): its name and stats, its sites, the queue and the ships.
TEST_CLASS(OutpostLookTests)
{
public:
  TEST_METHOD(TheOutpostHasItsNameItsStatsAndItsSites)
  {
    SystemBench bench(SYSTEM_TABLET);
    static_cast<void>(bench.Frame());
    // D313: one line of where and what it is above the name, and no separate line of its kind.
    Assert::IsTrue(bench.Shows(L"HOLLIN · HOME GROUP · HOME OUTPOST"));
    Assert::IsTrue(bench.Shows(L"CRADLE"));
    Assert::IsFalse(bench.Shows(L"Home outpost"));
    Assert::IsTrue(bench.Shows(L"LIVE"), L"The seat is at Cradle, so its pool is live");
    // D459: the base's figures stand in one row under its name.
    Assert::IsTrue(bench.Shows(L"COMMAND") && bench.Shows(L"SITES") && bench.Shows(L"STAFF"));
    Assert::IsTrue(bench.Shows(L"Light to Veil"), L"The nearest other place of the group, from the client's system");
    Assert::IsTrue(bench.Shows(L"Select a site to manage construction"));
    const GameApp::BaseScreen* home = bench.screen.PlanetScreen(bench.cradle);
    Assert::IsTrue(home != nullptr && home->Layout().title.has_value());
    // D455: on a tablet and a desktop every site has its tag, which names it, and a tap on the tag selects it.
    Assert::IsTrue(bench.Shows(L"Command  LV 1") && bench.Shows(L"Build site 04"));
    static_cast<void>(bench.TapAt(home->Layout().siteMarks.at(0).Center()));
    Assert::IsTrue(home->SheetSite() == 0u, L"The tag's site");
    SystemBench desktop(SYSTEM_DESKTOP);
    static_cast<void>(desktop.Frame());
    Assert::IsTrue(desktop.Shows(L"Command  LV 1"));
    Assert::IsTrue(desktop.Shows(L"Build site 04"));
  }

  TEST_METHOD(ATabletWithItsKeyboardKeepsTheStationLargeAndTheLimbInView)
  {
    // D324: a tablet with its keyboard on is laid out in three panes (ADR-048), and the desktop's columns of labels
    // left its station a third as wide and its limb under the screen's foot. The leaning view's tags stand in the
    // station's own room (D455), so it is as large with a mouse as with touch.
    SystemBench tablet(SYSTEM_TABLET);
    tablet.interaction = NeuronClient::InteractionMode::Mouse;
    static_cast<void>(tablet.Frame());
    const GameApp::BaseScreen* home = tablet.screen.PlanetScreen(tablet.cradle);
    Assert::IsTrue(home != nullptr && home->Layout().station.has_value());
    Assert::IsTrue(tablet.Shows(L"Command  LV 1") && tablet.Shows(L"Build site 04"));

    SystemBench touch(SYSTEM_TABLET);
    static_cast<void>(touch.Frame());
    const GameApp::BaseScreen* touched = touch.screen.PlanetScreen(touch.cradle);
    Assert::IsTrue(touched != nullptr && touched->Layout().station.has_value());
    Assert::AreEqual(touched->Layout().station.value_or(NeuronClient::Rect{}).Width(),
                     home->Layout().station.value_or(NeuronClient::Rect{}).Width(), 0.5f, L"As large as with touch");
    Assert::IsTrue(home->Layout().body.top < SYSTEM_TABLET.height * 0.95f, L"The limb in view");

    SystemBench desktop(SYSTEM_DESKTOP);
    desktop.interaction = NeuronClient::InteractionMode::Mouse;
    static_cast<void>(desktop.Frame());
    Assert::IsTrue(desktop.Shows(L"Command  LV 1") && desktop.Shows(L"Build site 04"), L"The desktop keeps its labels");
  }

  TEST_METHOD(NoTwoMarksStandOnOneAnotherOnTheOutpost)
  {
    // C-16: the station's callouts never crowd, on the phone, the tablet and the desktop, the Shield's mark among them.
    for (const NeuronClient::Size viewport : {SYSTEM_PHONE, SYSTEM_TABLET, SYSTEM_DESKTOP})
    {
      SystemBench bench(viewport);
      static_cast<void>(bench.Frame());
      const GameApp::BaseScreen* home = bench.screen.PlanetScreen(bench.cradle);
      Assert::IsTrue(home != nullptr && home->Layout().station.has_value());
      std::vector<NeuronClient::Rect> marks = home->Layout().siteMarks;
      marks.push_back(home->Layout().walls);
      for (std::size_t i = 0; i < marks.size(); ++i)
      {
        for (std::size_t j = i + 1; j < marks.size(); ++j)
        {
          const bool overlap = marks[i].left < marks[j].right && marks[j].left < marks[i].right && marks[i].top < marks[j].bottom &&
                               marks[j].top < marks[i].bottom;
          Assert::IsFalse(overlap, L"Two marks overlap");
        }
      }
    }
  }

  TEST_METHOD(TheBodyLeavesTheStatsClear)
  {
    // The UI review's item 2 (ADR-047): on a tablet's two panes the body ran under the stats column and hid
    // its values. The body may reach under the panels, which are drawn over it, but not under the stats.
    for (const NeuronClient::Size viewport : {SYSTEM_TABLET, SYSTEM_DESKTOP})
    {
      SystemBench bench(viewport);
      static_cast<void>(bench.Frame());
      const GameApp::BaseScreen* home = bench.screen.PlanetScreen(bench.cradle);
      Assert::IsTrue(home != nullptr && home->Layout().title.has_value());
      const NeuronClient::Rect& title = *home->Layout().title;
      const NeuronClient::Rect& body = home->Layout().body;
      const NeuronClient::Point center = body.Center();
      const float dx = std::max({title.left - center.x, 0.0f, center.x - title.right});
      const float dy = std::max({title.top - center.y, 0.0f, center.y - title.bottom});
      Assert::IsTrue(std::hypot(dx, dy) > body.Width() * 0.5f, L"The body's disc stays off the name and its stats");
    }
  }

  TEST_METHOD(QueueConstructionOpensTheFirstFreeSite)
  {
    for (const NeuronClient::Size viewport : {SYSTEM_PHONE, SYSTEM_TABLET})
    {
      SystemBench bench(viewport);
      static_cast<void>(bench.Frame());
      Assert::IsTrue(bench.Shows(L"CONSTRUCTION") || bench.Shows(L"BUILD"));
      Assert::IsTrue(bench.ShowsStarting(L"0 / 2"));
      const GameApp::BaseScreen* home = bench.screen.PlanetScreen(bench.cradle);
      Assert::IsTrue(home != nullptr && home->Layout().queueConstruction.has_value());
      static_cast<void>(bench.TapAt(home->Layout().queueConstruction.value_or(NeuronClient::Rect{}).Center()));
      Assert::IsTrue(home->SheetSite() == 3u, L"Sites 0 to 2 are built; 3 is the first free");
    }
  }

  // A run begun on the developer page starts its reports again at sim time 0. The planet screen kept the
  // old run's feed, which refused the new run's reports as older and kept the old Lab's item under way:
  // it stayed in the build queue and counted down past zero ("-7 h 13 min").
  TEST_METHOD(ANewRunForgetsTheOldRunsLab)
  {
    SystemBench bench(SYSTEM_TABLET);
    CommonLogic::OutpostReport report = GameApp::BaseFixture(GameApp::BaseFixture::Moment::Start).Report();
    report.body = bench.cradle;
    report.region = SystemBench::REGION;
    report.outpost = 0;
    const CommonLogic::SimTime start = report.asOf;

    // The old run, a day in: the settler ship under way, due in an hour.
    bench.now = start + CommonLogic::SimDuration::Days(1);
    report.asOf = bench.now;
    bench.Hear(report, bench.now);
    CommonLogic::ResearchReport research;
    research.outpost = 0;
    research.asOf = bench.now;
    CommonLogic::QueuedResearchReport underWay;
    underWay.item = CommonLogic::ResearchItem::SettlerShip;
    underWay.done = bench.now + CommonLogic::SimDuration::Hours(1);
    underWay.finishes = *underWay.done;
    research.queue = {underWay};
    bench.Hear(research, bench.now);
    static_cast<void>(bench.Frame());
    Assert::IsTrue(bench.Shows(L"Settler ship") && bench.Shows(L"Research in progress"));

    // The new run: a view that has heard only its outpost, at its start, and two days on, past the old
    // item's end.
    bench.view = CommonLogic::PlaceView{};
    report.asOf = start;
    bench.Hear(report, start);
    bench.now = start + CommonLogic::SimDuration::Days(2);
    bench.screen.ForgetRun();
    static_cast<void>(bench.Frame());
    Assert::IsTrue(bench.ShowsStarting(L"0 / 2"), L"The new run's empty queue");
    Assert::IsFalse(bench.Shows(L"Settler ship"), L"The old run's Lab is forgotten");
    Assert::IsFalse(bench.ShowsStarting(L"-"), L"No time left reads below zero");
  }

  TEST_METHOD(TheShipsPanelIsACountWithNoShips)
  {
    SystemBench bench(SYSTEM_TABLET);
    static_cast<void>(bench.Frame());
    Assert::IsTrue(bench.Shows(L"SHIPS") && bench.Shows(L"NONE"));
    const GameApp::BaseScreen* home = bench.screen.PlanetScreen(bench.cradle);
    Assert::IsTrue(home != nullptr && home->Layout().ships.has_value() && home->Layout().shipRows.empty());
  }

  TEST_METHOD(TheFirstHintHoldsTheBuildAloneOnEveryDevice)
  {
    // D309, amending D288 and C-11's ruling of 14 December 2026: the premise is told in the arrival (C-19), on every
    // device. The first hint shows its title and its instruction, and the strip keeps its own height, so that the
    // station keeps its room; the first order sent changes nothing of the strip's height.
    constexpr std::wstring_view PREMISE =
      L"You are not the first to come to Valen. StarWatch sent an expedition before you, and it never sent word home. "
      L"Its ships are still out there, dark, where they stopped.";
    SystemBench bench(SYSTEM_PHONE);
    static_cast<void>(bench.Frame());
    Assert::IsTrue(bench.Shows(L"Your first build: a Shipyard"));
    Assert::IsFalse(bench.Shows(PREMISE), L"The premise is not on the phone's first hint");
    Assert::IsTrue(bench.Shows(L"On a free site. It builds ships, starting with a survey ship."), L"The instruction is");
    const GameApp::BaseScreen* home = bench.screen.PlanetScreen(bench.cradle);
    const float first = home != nullptr ? home->Layout().rail.Height() : 0.0f;

    bench.Sent(CommonLogic::OrderKind::Build, CommonLogic::ModuleKind::Shipyard);
    static_cast<void>(bench.Frame());
    home = bench.screen.PlanetScreen(bench.cradle);
    const float after = home != nullptr ? home->Layout().rail.Height() : 0.0f;
    Assert::AreEqual(after, first, 0.5f, L"The strip did not grow for the premise");
    // Nor the tablet's or the desktop's.
    for (const NeuronClient::Size size : {SYSTEM_TABLET, SYSTEM_DESKTOP})
    {
      SystemBench wide(size);
      static_cast<void>(wide.Frame());
      Assert::IsTrue(wide.Shows(L"Your first build: a Shipyard"));
      Assert::IsFalse(wide.Shows(PREMISE), L"The premise is told in the arrival");
    }
  }

  TEST_METHOD(TheFirstBuildIsAHintNotADecision)
  {
    // D182: a nudge with no clock is drawn as a hint and kept out of the count of decisions. The
    // free-sites nudge it was is the chamberlain's first hint now (SA.7).
    SystemBench bench(SYSTEM_TABLET);
    static_cast<void>(bench.Frame());
    Assert::IsTrue(bench.Shows(L"HINT"));
    Assert::IsTrue(bench.Shows(L"Your first build: a Shipyard"));
    Assert::IsTrue(bench.Shows(L"ALL CLEAR"), L"Nothing requires attention: a hint is not counted (ADR-047)");
    Assert::IsTrue(bench.Shows(L"On a free site. It builds ships, starting with a survey ship."), L"The instruction");
  }
};

// The chamberlain's hints on the rail (D118, SA.7, ADR-042): a tap lands where the hint points.
TEST_CLASS(ChamberlainRailTests)
{
public:
  TEST_METHOD(ReducingMotionDuringDepartureRestoresTheMapOnce)
  {
    SystemBench bench(SYSTEM_TABLET);
    bench.motion = true;
    static_cast<void>(bench.Frame());
    bench.screen.ZoomOut();
    static_cast<void>(bench.Frame());
    static_cast<void>(bench.Wait(100));
    Assert::IsTrue(bench.screen.Zoom().Gliding());
    bench.reduced = true;
    static_cast<void>(bench.Frame());
    Assert::IsTrue(bench.screen.Zoom().Stage() == ZoomStage::Map);
    bench.reduced = false;
    static_cast<void>(bench.Wait(100));
    Assert::IsTrue(bench.screen.Zoom().Stage() == ZoomStage::Map);
  }

  TEST_METHOD(ARefusedSurveyIsReportedOnceAndOnlyWhenHeard)
  {
    SystemBench bench(SYSTEM_TABLET);
    bench.motion = true;
    CommonLogic::Order order;
    order.kind = CommonLogic::OrderKind::SendShip;
    order.id = 42;
    order.site = bench.marrow;
    order.errand = CommonLogic::ShipErrand::Survey;
    order.sent = bench.now;
    bench.view.Record(order, CommonLogic::OrderMoments{});
    static_cast<void>(bench.Frame());
    Assert::IsTrue(GameApp::OutcomeRailItems(bench.Feed(), {}).empty());
    CommonLogic::OrderResult answer;
    answer.order = order.id;
    answer.sendRefusal = CommonLogic::SendRefusal::NotDocked;
    bench.Hear(answer, bench.now);
    static_cast<void>(bench.Wait(100));
    Assert::IsTrue(bench.ShowsStarting(L"Order failed"));
    const auto news = GameApp::OutcomeRailItems(bench.Feed(), {});
    Assert::IsTrue(news.size() == 1 && news.front().orderId == order.id && news.front().detail.starts_with(L"It is not docked"));
    static_cast<void>(bench.Wait(2'400));
    Assert::IsFalse(bench.ShowsStarting(L"Order failed"));
    Assert::AreEqual(std::size_t{1}, GameApp::OutcomeRailItems(bench.Feed(), {}).size());
  }

  TEST_METHOD(ReviewingASurveyFromTheMapOpensTheShipWithoutSendingIt)
  {
    SystemBench bench(SYSTEM_TABLET);
    std::vector<CommonLogic::OrderRequest> sent;
    bench.orders.submit = [&sent](const CommonLogic::OrderRequest& _request, CommonLogic::OrderOrigin /*_origin*/)
    {
      sent.push_back(_request);
      return std::optional<std::uint64_t>{sent.size()};
    };
    static_cast<void>(bench.Frame());
    Assert::IsFalse(bench.Shows(L"Review flight"));
    CommonLogic::OutpostReport report = GameApp::BaseFixture(GameApp::BaseFixture::Moment::Start).Report();
    report.body = bench.cradle;
    report.region = SystemBench::REGION;
    report.outpost = 0;
    report.asOf = bench.now;
    const auto yard = static_cast<std::size_t>(CommonLogic::ModuleKind::Shipyard);
    report.state.levels[yard] = 1;
    report.state.queuedLevels[yard] = 1;
    report.state.sites[yard] = 3;
    report.fleet = {{5, CommonLogic::ShipKind::Survey, CommonLogic::ShipStatus::Docked, bench.cradle, bench.cradle, std::nullopt,
                     CommonLogic::ShipErrand::Move}};
    bench.Hear(report, bench.now);
    bench.OnTheMap();
    Assert::IsTrue(bench.Shows(L"SUGGESTED ACTION") && bench.Shows(L"Survey Veil"));
    Assert::IsTrue(bench.ShowsStarting(L"Flight ") && bench.Shows(L"Review flight"));
    static_cast<void>(bench.Tap(L"Review flight"));
    static_cast<void>(bench.Wait(GameApp::HANDOFF_MILLISECONDS));
    static_cast<void>(bench.Frame());
    Assert::IsTrue(bench.Shows(L"SEND THE SURVEY SHIP"));
    Assert::IsTrue(sent.empty());
  }

  TEST_METHOD(TheFirstBuildHintOpensAFreeSiteForTheShipyard)
  {
    SystemBench bench(SYSTEM_TABLET);
    bench.motion = true;
    std::vector<CommonLogic::OrderRequest> sent;
    bench.orders.submit = [&sent](const CommonLogic::OrderRequest& _request, CommonLogic::OrderOrigin /*_origin*/)
    {
      sent.push_back(_request);
      return std::optional<std::uint64_t>{sent.size()};
    };
    static_cast<void>(bench.Frame());
    static_cast<void>(bench.Tap(L"Your first build: a Shipyard"));
    const GameApp::BaseScreen* home = bench.screen.PlanetScreen(bench.cradle);
    Assert::IsTrue(home != nullptr && home->SheetSite() == 3u, L"D94: Command, the Mine and the Ice Works stand on sites 0 to 2");
    // C-04: chosen on the Shipyard, not the Depot first in the list, and the button queues it.
    Assert::IsTrue(bench.Shows(L"SHIPYARD 1") && !bench.Shows(L"DEPOT 1"));
    static_cast<void>(bench.Tap(L"Add to build queue"));
    Assert::IsTrue(sent.size() == 1 && sent.front().kind == CommonLogic::OrderKind::Build &&
                   sent.front().module == CommonLogic::ModuleKind::Shipyard && sent.front().outpostSite == 3);

    Assert::IsTrue(bench.Shows(L"Order queued"));
    static_cast<void>(bench.Wait(360));
    Assert::IsTrue(bench.Shows(L"Order queued"));
    static_cast<void>(bench.Wait(2'040));
    Assert::IsFalse(bench.Shows(L"Order queued"));
    Assert::AreEqual(std::size_t{1}, sent.size());

    // The Shipyard sent: the next hint is the Array, behind it in the queue (D262), and it opens on the Array.
    bench.Sent(CommonLogic::OrderKind::Build, CommonLogic::ModuleKind::Shipyard);
    static_cast<void>(bench.Frame());
    Assert::IsTrue(bench.Shows(L"Next: an Array on a free site"));
    Assert::IsFalse(bench.Shows(L"Your first build: a Shipyard"));
    static_cast<void>(bench.Tap(L"Next: an Array on a free site"));
    Assert::IsTrue(bench.Shows(L"ARRAY 1") && !bench.Shows(L"DEPOT 1"));
  }

  TEST_METHOD(TheStandingHintOpensTheStandingOrderAloneAndLeavesOnceSet)
  {
    SystemBench bench(SYSTEM_TABLET);
    std::vector<CommonLogic::OrderRequest> sent;
    std::vector<CommonLogic::OrderOrigin> origins;
    bench.orders.submit = [&sent, &origins](const CommonLogic::OrderRequest& _request, CommonLogic::OrderOrigin _origin)
    {
      sent.push_back(_request);
      origins.push_back(_origin);
      return std::optional<std::uint64_t>{sent.size()};
    };
    // D184's last step, once the Lab stands.
    bench.Sent(CommonLogic::OrderKind::Build, CommonLogic::ModuleKind::Shipyard);
    bench.Sent(CommonLogic::OrderKind::Build, CommonLogic::ModuleKind::Array);
    bench.HearLabStands();
    static_cast<void>(bench.Frame());
    Assert::IsTrue(bench.Shows(L"HINT"));
    Assert::IsTrue(bench.Shows(L"ALL CLEAR"), L"D182: a hint is not counted as a decision");
    static_cast<void>(bench.Tap(L"Set a standing order for unknown ships"));
    const GameApp::BaseScreen* home = bench.screen.PlanetScreen(bench.cradle);
    Assert::IsTrue(home != nullptr && home->StandingSheet() == CommonLogic::SituationKind::UnknownContactInbound);
    Assert::IsTrue(bench.Shows(L"Standing order"));

    // Set as it stands: setting it is the decision (D50), so "Set it" is offered without a change.
    static_cast<void>(bench.Tap(L"Raise the alert"));
    static_cast<void>(bench.Tap(L"Set it"));
    Assert::AreEqual(std::size_t{1}, sent.size());
    Assert::IsTrue(sent.front().kind == CommonLogic::OrderKind::SetStandingAnswer);
    Assert::IsTrue(sent.front().response == CommonLogic::Response::StandTo);
    Assert::IsTrue(origins.front() == CommonLogic::OrderOrigin::Hint, L"C-01, D280: sent from the sheet the hint opened");
    Assert::IsFalse(home->StandingSheet().has_value(), L"The sheet closes once it is sent");

    bench.Sent(CommonLogic::OrderKind::SetStandingAnswer);
    static_cast<void>(bench.Frame());
    Assert::IsFalse(bench.Shows(L"Set a standing order for unknown ships"));
  }

  TEST_METHOD(TheAnswerSheetShowsOneSetOfAnswersAndClosesByItsCross)
  {
    // D235: beside an answer the standing order is one line, "Standing order: Raise the alert", whose
    // Change opens its choice. D234: the sheet's cross closes it; its footer holds only the answer.
    constexpr CommonLogic::ForceId SCOUT{9};
    SystemBench bench(SYSTEM_TABLET);
    bench.HearScout(SCOUT);
    static_cast<void>(bench.Frame());
    static_cast<void>(bench.Tap(L"Errand heading for Cradle")); // the first raid answers as Errand (D414)
    static_cast<void>(bench.Frame());
    Assert::IsTrue(bench.Shows(L"How should Cradle meet them?"), L"The answer sheet is open");
    Assert::IsTrue(bench.Shows(L"Standing order: Raise the alert"), L"The standing order is one line");
    Assert::IsFalse(bench.ShowsStarting(L"STANDING ORDER · "), L"Its choice is closed");
    Assert::IsFalse(bench.Shows(L"Close"), L"No Close in the footer");

    static_cast<void>(bench.Tap(L"Change"));
    static_cast<void>(bench.Frame());
    Assert::IsTrue(bench.ShowsStarting(L"STANDING ORDER · "), L"Change opens the standing choice");
    Assert::IsFalse(bench.Shows(L"Standing order: Raise the alert"));

    static_cast<void>(bench.TapClose("answer-sheet"));
    static_cast<void>(bench.Frame());
    Assert::IsFalse(bench.Shows(L"How should Cradle meet them?"), L"The cross closes the sheet");
  }
};

// The trader's ship on the map (D140, ADR-037).
// D187: on the system map every zoom keeps the world point at the middle of the map where it is, in
// and out, whichever input zooms: the buttons, the keys, the wheel or a pinch.
TEST_CLASS(SystemMapZoomTests)
{
  enum class ZoomInput : std::uint8_t
  {
    Button,
    Key,
    Wheel,
    Pinch
  };

  // On the tablet's map, well away from the middle and clear of the controls, the card and the legend.
  static constexpr NeuronClient::Point POINTER = {1'500.0f, 1'250.0f};

  static CommonLogic::Vec2 Middle(const SystemBench& _bench)
  {
    return _bench.screen.Map().Camera().FocusAt(_bench.valen, _bench.now.InSeconds());
  }

  static double Width(const SystemBench& _bench)
  {
    return _bench.screen.Map().Now(_bench.valen, _bench.now.InSeconds()).widthMeters;
  }

  // How far from the middle of the map _world is drawn now, in pixels.
  static double DriftPixels(const SystemBench& _bench, CommonLogic::Vec2 _world)
  {
    const NeuronClient::Size viewport = _bench.screen.Map().Viewport();
    const NeuronClient::PerspectiveCamera camera = _bench.screen.Map().CameraAt(_bench.valen, _bench.now.InSeconds());
    const NeuronClient::Point drawn = camera.Project({_world.x, _world.y, 0.0}).pixel;
    return std::hypot(static_cast<double>(drawn.x - viewport.width * 0.5f), static_cast<double>(drawn.y - viewport.height * 0.5f));
  }

  // Out on the map, panned so that the middle is not Valen, and one step in, so that a step out
  // is not stopped by the widest view.
  static void OnTheMapOffTheStar(SystemBench& _bench)
  {
    _bench.OnTheMap();
    NeuronClient::InputEvent start;
    start.kind = NeuronClient::InputKind::PanStart;
    start.position = POINTER;
    NeuronClient::InputEvent pan;
    pan.kind = NeuronClient::InputKind::Pan;
    pan.position = {POINTER.x - 300.0f, POINTER.y - 200.0f};
    pan.delta = {-300.0f, -200.0f};
    NeuronClient::InputEvent end;
    end.kind = NeuronClient::InputKind::PanEnd;
    end.position = pan.position;
    static_cast<void>(_bench.Frame({start, pan, end}));
    static_cast<void>(_bench.Frame());
    Zoom(_bench, ZoomInput::Button, true);
    Assert::IsTrue(Middle(_bench).Length() > 0.5 * CommonLogic::METERS_PER_AU, L"The middle is off the star");
  }

  static void Zoom(SystemBench& _bench, ZoomInput _input, bool _in)
  {
    NeuronClient::InputEvent press;
    press.kind = NeuronClient::InputKind::Press;
    press.position = POINTER;
    NeuronClient::InputEvent event;
    event.position = POINTER;
    switch (_input)
    {
    case ZoomInput::Button:
      static_cast<void>(_bench.Tap(_in ? L"+" : L"−"));
      break;
    case ZoomInput::Key:
    {
      event.kind = NeuronClient::InputKind::KeyDown;
      event.key = _in ? NeuronClient::Key::Plus : NeuronClient::Key::Minus;
      NeuronClient::InputEvent up = event;
      up.kind = NeuronClient::InputKind::KeyUp;
      static_cast<void>(_bench.Frame({event, up}));
      break;
    }
    case ZoomInput::Wheel:
      event.kind = NeuronClient::InputKind::Wheel;
      event.wheelNotches = _in ? 2.0f : -2.0f;
      static_cast<void>(_bench.Frame({event}));
      break;
    case ZoomInput::Pinch:
      event.kind = NeuronClient::InputKind::Pinch;
      event.pinchScale = _in ? 1.5f : 1.0f / 1.5f;
      static_cast<void>(_bench.Frame({press, event}));
      break;
    }
    static_cast<void>(_bench.Settle());
  }

  // How far from POINTER _world is drawn now, in pixels.
  static double DriftFromPointer(const SystemBench& _bench, CommonLogic::Vec2 _world)
  {
    const NeuronClient::Rect map = _bench.screen.Layout().map;
    const NeuronClient::PerspectiveCamera camera = _bench.screen.Map().CameraAt(_bench.valen, _bench.now.InSeconds());
    const NeuronClient::Point drawn = camera.Project({_world.x, _world.y, 0.0}).pixel;
    return std::hypot(static_cast<double>(drawn.x + map.left - POINTER.x), static_cast<double>(drawn.y + map.top - POINTER.y));
  }

  // What is under POINTER now, on the plane.
  static CommonLogic::Vec2 UnderPointer(const SystemBench& _bench)
  {
    const NeuronClient::Rect map = _bench.screen.Layout().map;
    const std::optional<NeuronClient::WorldPoint> at =
      _bench.screen.Map().CameraAt(_bench.valen, _bench.now.InSeconds()).ToPlane({POINTER.x - map.left, POINTER.y - map.top});
    Assert::IsTrue(at.has_value());
    return {at.value_or(NeuronClient::WorldPoint{}).x, at.value_or(NeuronClient::WorldPoint{}).y};
  }

  // The wheel, in and out, and a pinch keep what is under the pointer; everything else keeps the middle
  // (D220, D323).
  static bool AboutThePointer(ZoomInput _input)
  {
    return _input == ZoomInput::Pinch || _input == ZoomInput::Wheel;
  }

public:
  TEST_METHOD(EveryZoomKeepsTheMiddleInAndOut)
  {
    for (const ZoomInput input : {ZoomInput::Button, ZoomInput::Key, ZoomInput::Wheel, ZoomInput::Pinch})
    {
      for (const bool in : {true, false})
      {
        SystemBench bench(SYSTEM_TABLET);
        OnTheMapOffTheStar(bench);
        const CommonLogic::Vec2 middle = Middle(bench);
        const CommonLogic::Vec2 pointed = UnderPointer(bench);
        const double before = Width(bench);
        Zoom(bench, input, in);
        Assert::IsTrue(in ? Width(bench) < before : Width(bench) > before, L"The view zoomed");
        if (AboutThePointer(input))
        {
          Assert::AreEqual(0.0, DriftFromPointer(bench, pointed), 1.0, L"What was under the pointer stays there");
        }
        else
        {
          Assert::AreEqual(0.0, DriftPixels(bench, middle), 1.0, L"What was in the middle stays there");
        }
      }
    }
  }

  TEST_METHOD(OutThenInReturnsToTheSameView)
  {
    for (const ZoomInput input : {ZoomInput::Button, ZoomInput::Key, ZoomInput::Wheel, ZoomInput::Pinch})
    {
      SystemBench bench(SYSTEM_TABLET);
      OnTheMapOffTheStar(bench);
      const CommonLogic::Vec2 middle = Middle(bench);
      const double width = Width(bench);
      Zoom(bench, input, false);
      Zoom(bench, input, true);
      // A pinch's scale is a float, so out and in again are equal only to its precision.
      Assert::AreEqual(width, Width(bench), width * 1.0e-6);
      // The wheel goes out and in about the cursor (D323), so the middle returns with the rest.
      Assert::AreEqual(0.0, DriftPixels(bench, middle), 1.0);
    }
  }

  TEST_METHOD(AZoomOutAtTheWidestStaysInsideTheBound)
  {
    for (const ZoomInput input : {ZoomInput::Button, ZoomInput::Key, ZoomInput::Wheel, ZoomInput::Pinch})
    {
      SystemBench bench(SYSTEM_TABLET);
      OnTheMapOffTheStar(bench);
      // The widest view holds the full system across the view, at 3.5 × 10^10 m/mm or wider (D200).
      const double widest = bench.screen.Map().Camera().WidestMetersPerMillimeter() *
                            static_cast<double>(bench.screen.Map().Viewport().width) / PIXELS_PER_MILLIMETER;
      for (int step = 0; step < 30; ++step)
      {
        // A pinch keeps what is under the fingers, so it moves the middle until the bound stops it; the
        // wheel keeps what is under the cursor, and the notch that reaches the widest centres the system
        // on the star (D323).
        const bool atBound = Width(bench) >= widest * (1.0 - 1.0e-9);
        const CommonLogic::Vec2 middle = Middle(bench);
        Zoom(bench, input, false);
        Assert::IsTrue(Width(bench) <= widest * (1.0 + 1.0e-9), L"The view stays inside the bound");
        if ((input != ZoomInput::Pinch && input != ZoomInput::Wheel) || atBound)
        {
          Assert::AreEqual(0.0, DriftPixels(bench, middle), 1.0, L"Past the bound, a zoom out does not move the view");
        }
      }
      Assert::AreEqual(widest, Width(bench), widest * 1.0e-9, L"The view reached the bound");
      if (input == ZoomInput::Wheel)
      {
        Assert::AreEqual(0.0, DriftPixels(bench, CommonLogic::Vec2{}), 0.5, L"The wheel's widest is centred on the star");
      }
    }
  }
};

// The 3D system view on the system screen (D200, ADR-045).
TEST_CLASS(SystemViewTests)
{
  // Where the scene drew _disc, in the window.
  static NeuronClient::Point InWindow(const SystemBench& _bench, const GameApp::SceneDisc& _disc)
  {
    const NeuronClient::Rect map = _bench.screen.Layout().map;
    return {_disc.pixel.x + map.left, _disc.pixel.y + map.top};
  }

  // Whether the system screen draws over _point: its title, controls, legend, card or rail.
  static bool Covered(const SystemBench& _bench, NeuronClient::Point _point)
  {
    const GameApp::SystemLayout& layout = _bench.screen.Layout();
    const std::array<NeuronClient::Rect, 5> fixed = {layout.title, layout.controls, layout.legend, layout.rail, layout.light};
    return std::ranges::any_of(fixed, [&](const NeuronClient::Rect& _rect) { return _rect.Contains(_point); }) ||
           (layout.card.has_value() && layout.card->Contains(_point)) || !layout.map.Contains(_point);
  }

public:
  TEST_METHOD(ATapPicksTheBodyUnderItAtEveryZoom)
  {
    // 2.18: whatever its drawn size, a body under the finger is the one chosen, at every zoom: the
    // first visit's, two steps out, and the widest. Each size has bodies to tap overall.
    for (const NeuronClient::Size viewport : {SYSTEM_PHONE, SYSTEM_TABLET})
    {
      int tapped = 0;
      for (const int outward : {0, 2, 40})
      {
        SystemBench bench(viewport);
        bench.OnTheMap();
        for (int press = 0; press < outward && press < 2; ++press)
        {
          bench.Press(NeuronClient::Key::Minus);
        }
        if (outward > 2)
        {
          bench.Widest();
        }
        for (std::size_t index = 0; index < bench.screen.Map().Scene().discs.size(); ++index)
        {
          const GameApp::SceneDisc disc = bench.screen.Map().Scene().discs[index];
          // A moon huddled into its primary is reached through the primary's card (M18, D236).
          if (disc.kind != GameApp::SceneDiscKind::Body || !disc.body.has_value() ||
              bench.screen.Map().Scene().Huddled(index, bench.Interface().TargetPixels()) || disc.depth <= 0.0)
          {
            continue;
          }
          const NeuronClient::Point at = InWindow(bench, disc);
          if (Covered(bench, at) ||
              std::ranges::find(bench.screen.Map().EdgePointers(), disc.body.value_or(BodyId{})) != bench.screen.Map().EdgePointers().end())
          {
            continue;
          }
          static_cast<void>(bench.TapAt(at));
          Assert::IsTrue(bench.screen.ShownCard().has_value(), disc.name.c_str());
          Assert::IsTrue(bench.screen.ShownCard().value_or(GameApp::BodyCard{}).body == disc.body.value_or(BodyId{}), disc.name.c_str());
          ++tapped;
          // The card may now cover what is left: the selection is put away before the next.
          NeuronClient::InputEvent escape;
          escape.kind = NeuronClient::InputKind::KeyDown;
          escape.key = NeuronClient::Key::Escape;
          static_cast<void>(bench.Frame({escape}));
          static_cast<void>(bench.Frame());
        }
      }
      Assert::IsTrue(tapped >= 3, L"Bodies were in view to tap");
    }
  }

  TEST_METHOD(TheHomeBaseIsAlwaysTagged)
  {
    // The home base's tag comes first after the star's, and is set apart with a leader when there is
    // no room beside it, as on the phone, where Cradle and Veil overlap on day 2.
    for (const NeuronClient::Size viewport : {SYSTEM_PHONE, SYSTEM_TABLET})
    {
      SystemBench bench(viewport);
      bench.OnTheMap();
      Assert::IsTrue(bench.Shows(L"CRADLE · YOU"));
      Assert::IsTrue(bench.Shows(L"home base · live"));
    }
  }

  TEST_METHOD(TheFullSystemFitsEvenThePhone)
  {
    // The widest view holds the full system across the view, however narrow (ADR-045): on the
    // phone it is wider than 3.5 × 10^10 m/mm, and Tessaly, 43 AU out, is in it, not at the edge.
    for (const NeuronClient::Size viewport : {SYSTEM_PHONE, SYSTEM_TABLET})
    {
      SystemBench bench(viewport);
      bench.OnTheMap();
      bench.Widest();
      Assert::IsTrue(bench.screen.Map().EdgePointers().empty(), L"Every body is in the view");
      Assert::IsTrue(bench.screen.Map().Camera().MetersPerMillimeter() >= GameApp::SYSTEM_VIEW_WIDEST_METERS_PER_MILLIMETER * 0.5);
    }
  }

  TEST_METHOD(ATapOnHollinSelectsItAndMovesNothing)
  {
    // Game/System-Map.md 2.19, M15: a tap on Hollin selects it, and the pose stays bitwise equal; nothing is
    // framed for it any more (D219).
    for (const NeuronClient::Size viewport : {SYSTEM_PHONE, SYSTEM_TABLET})
    {
      SystemBench bench(viewport);
      bench.OnTheMap();
      const auto hollin = std::ranges::find(bench.screen.Map().Scene().discs, GameApp::SceneDiscKind::Primary, &GameApp::SceneDisc::kind);
      Assert::IsTrue(hollin != bench.screen.Map().Scene().discs.end());
      const GameApp::MapPose before = bench.screen.Map().Camera().Shown();
      static_cast<void>(bench.TapAt(InWindow(bench, *hollin)));
      static_cast<void>(bench.Settle());
      Assert::IsTrue(bench.screen.Map().Camera().Shown() == before, L"The pose is bitwise equal");
      const std::optional<GameApp::MapMark> selected = bench.screen.Map().Selected();
      Assert::IsTrue(selected.has_value() && selected->kind == GameApp::MapMarkKind::Primary);
    }
  }

  // A two-finger event at the middle of the map.
  static NeuronClient::InputEvent AtTheMiddle(const SystemBench& _bench, NeuronClient::InputKind _kind)
  {
    NeuronClient::InputEvent event;
    event.kind = _kind;
    event.position = _bench.screen.Layout().map.Center();
    return event;
  }

  static double Degrees(double _radians)
  {
    return _radians * 180.0 / 3.14159265358979;
  }

  TEST_METHOD(ATwistTurnsWhatIsDrawnWithTheFingersAboutTheMiddle)
  {
    // 2.18: a two-finger twist, or a right drag across, turns the view about its middle, and what is
    // drawn turns the way the fingers do.
    SystemBench bench(SYSTEM_TABLET);
    bench.OnTheMap();
    const CommonLogic::Vec2 cradle = bench.valen.BodyPositionAt(bench.cradle, bench.now.InSeconds());
    const CommonLogic::Vec2 focus = bench.screen.Map().Camera().FocusAt(bench.valen, bench.now.InSeconds());
    const auto angleOf = [&bench](CommonLogic::Vec2 _world)
    {
      const NeuronClient::PerspectiveCamera camera = bench.screen.Map().CameraAt(bench.valen, bench.now.InSeconds());
      const NeuronClient::Point drawn = camera.Project({_world.x, _world.y, 0.0}).pixel;
      const NeuronClient::Size viewport = bench.screen.Map().Viewport();
      return std::atan2(static_cast<double>(drawn.y - viewport.height * 0.5f), static_cast<double>(drawn.x - viewport.width * 0.5f));
    };
    const double before = angleOf(cradle);
    NeuronClient::InputEvent twist = AtTheMiddle(bench, NeuronClient::InputKind::Twist);
    twist.twistRadians = 0.2f;
    static_cast<void>(bench.Frame({twist}));
    static_cast<void>(bench.Frame());
    // On a screen whose y runs down, clockwise is an angle that grows.
    double turned = angleOf(cradle) - before;
    turned = std::remainder(turned, 2.0 * 3.14159265358979);
    Assert::IsTrue(turned > 0.05, L"Turned clockwise, with the fingers");
    const CommonLogic::Vec2 after = bench.screen.Map().Camera().FocusAt(bench.valen, bench.now.InSeconds());
    Assert::AreEqual(0.0, CommonLogic::Distance(focus, after), 1.0, L"About the middle: the focus stays");
  }

  TEST_METHOD(TheTiltIsHeldBetweenTwentyAndSeventyFiveDegrees)
  {
    // 2.18: two fingers, or a right drag, up tilt toward edge-on and down toward top-down, held to
    // 20° to 75°; the default is 55°.
    SystemBench bench(SYSTEM_TABLET);
    bench.OnTheMap();
    Assert::AreEqual(NeuronClient::PerspectiveCamera::TILT_DEFAULT_DEGREES, Degrees(bench.screen.Map().Camera().TiltRadians()), 1e-6);
    for (const float way : {-1.0f, 1.0f})
    {
      for (int step = 0; step < 12; ++step)
      {
        NeuronClient::InputEvent tilt = AtTheMiddle(bench, NeuronClient::InputKind::Tilt);
        tilt.delta = {0.0f, way * 200.0f};
        static_cast<void>(bench.Frame({tilt}));
      }
      Assert::AreEqual(way < 0.0f ? 75.0 : 20.0, Degrees(bench.screen.Map().Camera().TiltRadians()), 1e-6,
                       way < 0.0f ? L"Up, edge-on at most 75°" : L"Down, top-down at most 20°");
    }
  }

  TEST_METHOD(TheKeysTurnTiltAndRecenter)
  {
    // 2.18: Q and E turn, R and F tilt; Home recenters on the active Outpost with nothing selected,
    // and keeps the scale, the turn and the tilt (D219, M21). Level brings the angles back (M24).
    SystemBench bench(SYSTEM_TABLET);
    bench.OnTheMap();
    const auto press = [&bench](NeuronClient::Key _key)
    {
      NeuronClient::InputEvent key;
      key.kind = NeuronClient::InputKind::KeyDown;
      key.key = _key;
      static_cast<void>(bench.Frame({key}));
      static_cast<void>(bench.Settle());
    };
    // Turns are measured from the home group's own (D203), round the circle.
    const double framed = Degrees(bench.screen.Map().Camera().TurnRadians());
    const auto turn = [&bench, framed] { return std::remainder(Degrees(bench.screen.Map().Camera().TurnRadians()) - framed, 360.0); };
    const auto tilt = [&bench] { return Degrees(bench.screen.Map().Camera().TiltRadians()); };
    press(NeuronClient::Key::Q);
    Assert::AreEqual(GameApp::SYSTEM_VIEW_TURN_STEP_DEGREES, turn(), 1e-6);
    press(NeuronClient::Key::E);
    press(NeuronClient::Key::E);
    Assert::AreEqual(-GameApp::SYSTEM_VIEW_TURN_STEP_DEGREES, turn(), 1e-6, L"The turn wraps, and E turns the other way");
    press(NeuronClient::Key::R);
    Assert::AreEqual(NeuronClient::PerspectiveCamera::TILT_DEFAULT_DEGREES + GameApp::SYSTEM_VIEW_TILT_STEP_DEGREES, tilt(), 1e-6);
    press(NeuronClient::Key::F);
    press(NeuronClient::Key::F);
    Assert::AreEqual(NeuronClient::PerspectiveCamera::TILT_DEFAULT_DEGREES - GameApp::SYSTEM_VIEW_TILT_STEP_DEGREES, tilt(), 1e-6);

    // Panned away, Home centres Cradle, the active Outpost, and follows it; the angles stay.
    NeuronClient::InputEvent start = AtTheMiddle(bench, NeuronClient::InputKind::PanStart);
    NeuronClient::InputEvent pan = AtTheMiddle(bench, NeuronClient::InputKind::Pan);
    pan.position = {pan.position.x - 400.0f, pan.position.y};
    pan.delta = {-400.0f, 0.0f};
    static_cast<void>(bench.Frame({start, pan}));
    const double scale = bench.screen.Map().Camera().Shown().logScale;
    press(NeuronClient::Key::Home);
    static_cast<void>(bench.Frame());
    Assert::AreEqual(NeuronClient::PerspectiveCamera::TILT_DEFAULT_DEGREES - GameApp::SYSTEM_VIEW_TILT_STEP_DEGREES, tilt(), 1e-6,
                     L"Home no longer levels the view");
    Assert::AreEqual(-GameApp::SYSTEM_VIEW_TURN_STEP_DEGREES, turn(), 1e-6);
    Assert::AreEqual(scale, bench.screen.Map().Camera().Shown().logScale, 0.0, L"The scale is kept bitwise");
    Assert::IsTrue(bench.screen.Map().Camera().Shown().anchor == GameApp::MapAnchor{GameApp::MapAnchorKind::Body, bench.cradle.index});
    const CommonLogic::Vec2 cradle = bench.valen.BodyPositionAt(bench.cradle, bench.now.InSeconds());
    Assert::AreEqual(0.0, CommonLogic::Distance(cradle, bench.screen.Map().Camera().FocusAt(bench.valen, bench.now.InSeconds())), 1.0);

    // Turned and tilted off the default, Level is offered, and brings both back about the middle.
    Assert::IsTrue(bench.screen.Map().LevelShown());
    static_cast<void>(bench.Tap(L"Level"));
    static_cast<void>(bench.Settle());
    Assert::AreEqual(NeuronClient::PerspectiveCamera::TILT_DEFAULT_DEGREES, tilt(), 1e-6);
    Assert::AreEqual(0.0, turn(), 1e-6, L"Level is the home group's own turn again (D203)");
    Assert::IsFalse(bench.screen.Map().LevelShown());
    Assert::IsFalse(bench.Shows(L"Level"));
  }

  TEST_METHOD(AtTheStartTheHomeGroupShowsCradleAndVeilApart)
  {
    // D203: the home group is seen side-on to the line of its moons, which start at the same phase, so
    // on every size Cradle and Veil are drawn apart at the start of a new game, and both are tagged.
    for (const NeuronClient::Size viewport : {SYSTEM_PHONE, SYSTEM_TABLET, SYSTEM_DESKTOP})
    {
      SystemBench bench(viewport);
      bench.OnTheMap();
      const std::vector<GameApp::SceneDisc>& discs = bench.screen.Map().Scene().discs;
      const auto cradle = std::ranges::find(discs, std::optional<BodyId>{bench.cradle}, &GameApp::SceneDisc::body);
      const auto veil = std::ranges::find(discs, std::optional<BodyId>{bench.veil}, &GameApp::SceneDisc::body);
      Assert::IsTrue(cradle != discs.end() && veil != discs.end());
      if (cradle == discs.end() || veil == discs.end())
      {
        continue;
      }
      const float apart = std::hypot(cradle->pixel.x - veil->pixel.x, cradle->pixel.y - veil->pixel.y);
      Assert::IsTrue(apart > cradle->radiusPixels + veil->radiusPixels, std::format(L"Apart at {} wide", viewport.width).c_str());
      Assert::IsFalse(Huddled(bench, bench.cradle) || Huddled(bench, bench.veil), L"Neither is huddled into Hollin");
      Assert::IsTrue(bench.Shows(L"CRADLE · YOU") && bench.Shows(L"VEIL"));
    }
  }

  TEST_METHOD(TheMapFirstOpenedHoursOnShowsTheHomeGroupAsItStandsNow)
  {
    // M26: the composition was worked out at the launch and kept, so a map first opened half a day on
    // looked along where the moons' line had been, and on a phone Cradle was off the view.
    for (const NeuronClient::Size viewport : {SYSTEM_PHONE, SYSTEM_TABLET, SYSTEM_DESKTOP})
    {
      for (const int hours : {6, 13, 27, 40})
      {
        SystemBench bench(viewport);
        static_cast<void>(bench.Frame());
        bench.now = bench.now + SimDuration::Hours(hours);
        bench.OnTheMap();
        static_cast<void>(bench.Settle());
        const NeuronClient::Size view = bench.screen.Map().Viewport();
        for (const BodyId body : {bench.cradle, bench.veil})
        {
          const std::vector<GameApp::SceneDisc>& discs = bench.screen.Map().Scene().discs;
          const auto disc = std::ranges::find(discs, std::optional<BodyId>{body}, &GameApp::SceneDisc::body);
          Assert::IsTrue(disc != discs.end() && disc->depth > 0.0);
          Assert::IsTrue(disc != discs.end() && disc->pixel.x - disc->radiusPixels >= 0.0f &&
                           disc->pixel.x + disc->radiusPixels <= view.width && disc->pixel.y - disc->radiusPixels >= 0.0f &&
                           disc->pixel.y + disc->radiusPixels <= view.height,
                         std::format(L"Whole in the view, {} hours on, at {} wide", hours, viewport.width).c_str());
        }
      }
    }
  }

  TEST_METHOD(ThePhonesHomeGroupPointsToMarrowAndTessaly)
  {
    // D204: a pointer whose full tag has no clear place takes a compact one, the name alone, so the
    // phone's Home group still points to the far places off its view; a tap shows the distance.
    SystemBench bench(SYSTEM_PHONE);
    bench.OnTheMap();
    const BodyId tessaly = bench.valen.FindBody("Tessaly Reach").value_or(BodyId{});
    const std::span<const BodyId> pointers = bench.screen.Map().EdgePointers();
    Assert::IsTrue(std::ranges::find(pointers, bench.marrow) != pointers.end(), L"A pointer to Marrow");
    Assert::IsTrue(std::ranges::find(pointers, tessaly) != pointers.end(), L"A pointer to Tessaly Reach");
    Assert::IsTrue(bench.Shows(L"MARROW") && bench.Shows(L"TESSALY REACH"));
  }

  static void Press(SystemBench& _bench, NeuronClient::Key _key)
  {
    _bench.Press(_key);
  }

  static CommonLogic::Vec2 Focus(const SystemBench& _bench)
  {
    return _bench.screen.Map().Camera().FocusAt(_bench.valen, _bench.now.InSeconds());
  }

  TEST_METHOD(AnArrowWithNothingFocusedPansAndMovesNoFocus)
  {
    // D202: the arrows pan while the map holds the focus.
    SystemBench bench(SYSTEM_TABLET);
    bench.OnTheMap();
    Assert::IsFalse(bench.Interface().KeyboardFocus().has_value());
    const CommonLogic::Vec2 before = Focus(bench);
    Press(bench, NeuronClient::Key::Right);
    Assert::IsTrue(CommonLogic::Distance(before, Focus(bench)) > 1.0e6, L"The view panned");
    Assert::IsFalse(bench.Interface().KeyboardFocus().has_value(), L"No control took the focus");
  }

  TEST_METHOD(AnArrowWithAControlFocusedMovesTheFocusAndDoesNotPan)
  {
    // D202: Tab moves the focus into the controls, and the arrows then move it.
    SystemBench bench(SYSTEM_TABLET);
    bench.OnTheMap();
    Press(bench, NeuronClient::Key::Tab);
    const std::optional<NeuronClient::WidgetId> focused = bench.Interface().KeyboardFocus();
    Assert::IsTrue(focused.has_value(), L"Tab focused a control");
    const CommonLogic::Vec2 before = Focus(bench);
    Press(bench, NeuronClient::Key::Right);
    Assert::IsTrue(bench.Interface().KeyboardFocus().has_value());
    Assert::IsTrue(bench.Interface().KeyboardFocus() != focused, L"The focus moved");
    Assert::AreEqual(0.0, CommonLogic::Distance(before, Focus(bench)), 1.0, L"The view did not pan");
  }

  TEST_METHOD(EscOrAClickOnTheMapGivesTheFocusBack)
  {
    // D202: Esc, or a click on the map, gives the focus back to the map, and the arrows pan again.
    SystemBench bench(SYSTEM_TABLET);
    bench.OnTheMap();
    Press(bench, NeuronClient::Key::Tab);
    Assert::IsTrue(bench.Interface().KeyboardFocus().has_value());
    Press(bench, NeuronClient::Key::Escape);
    Assert::IsFalse(bench.Interface().KeyboardFocus().has_value(), L"Esc gave the focus back");
    const CommonLogic::Vec2 before = Focus(bench);
    Press(bench, NeuronClient::Key::Left);
    Assert::IsTrue(CommonLogic::Distance(before, Focus(bench)) > 1.0e6, L"The arrows pan again");

    Press(bench, NeuronClient::Key::Tab);
    Assert::IsTrue(bench.Interface().KeyboardFocus().has_value());
    const NeuronClient::Rect map = bench.screen.Layout().map;
    static_cast<void>(bench.TapAt({map.left + map.Width() * 0.3f, map.top + map.Height() * 0.8f}));
    Assert::IsFalse(bench.Interface().KeyboardFocus().has_value(), L"A click on the map gave the focus back");
  }

  TEST_METHOD(TheViewDrawsTheKnownSystemAndNothingElse)
  {
    // D58: one disc for each body of the system the seat's brief names, one for each group's primary
    // and one for the star; nothing the seat was not told of.
    SystemBench bench(SYSTEM_TABLET);
    bench.OnTheMap();
    const std::vector<GameApp::SceneDisc>& discs = bench.screen.Map().Scene().discs;
    const auto bodies = std::ranges::count(discs, GameApp::SceneDiscKind::Body, &GameApp::SceneDisc::kind);
    Assert::AreEqual(bench.valen.BodyCount(), static_cast<std::size_t>(bodies));
    for (const GameApp::SceneDisc& disc : discs)
    {
      if (disc.body.has_value())
      {
        Assert::IsTrue(disc.body->index < bench.valen.BodyCount());
        Assert::AreEqual(std::wstring(GameApp::Widen(bench.valen.BodyAt(*disc.body).name)), disc.name);
      }
    }
  }

  TEST_METHOD(TheMapReturnsExactlyAfterTheBase)
  {
    // Game/System-Map.md 2.19, M27, M29: the map comes back from the base on the pose the player left it on,
    // anchored, so the group it follows is drawn where it was however far it has moved.
    SystemBench bench(SYSTEM_TABLET);
    bench.OnTheMap();
    static_cast<void>(bench.Settle());
    NeuronClient::InputEvent twist = AtTheMiddle(bench, NeuronClient::InputKind::Twist);
    twist.twistRadians = -0.5235988f; // the view turns 30°
    NeuronClient::InputEvent tilt = AtTheMiddle(bench, NeuronClient::InputKind::Tilt);
    tilt.delta = {0.0f, bench.screen.Map().Viewport().height * 0.25f}; // by 15°
    static_cast<void>(bench.Frame({twist, tilt}));
    NeuronClient::InputEvent start = AtTheMiddle(bench, NeuronClient::InputKind::PanStart);
    NeuronClient::InputEvent pan = AtTheMiddle(bench, NeuronClient::InputKind::Pan);
    pan.position = {pan.position.x + 120.0f, pan.position.y + 60.0f};
    pan.delta = {120.0f, 60.0f};
    NeuronClient::InputEvent end = AtTheMiddle(bench, NeuronClient::InputKind::PanEnd);
    static_cast<void>(bench.Frame({start, pan, end}));
    bench.Press(NeuronClient::Key::Plus);
    Assert::AreEqual(NeuronClient::PerspectiveCamera::TILT_DEFAULT_DEGREES - 15.0, Degrees(bench.screen.Map().Camera().TiltRadians()),
                     1e-6);
    const GameApp::MapPose left = bench.screen.Map().Camera().Shown();
    Assert::IsTrue(left.anchor.kind != GameApp::MapAnchorKind::Star, L"Close enough to follow a group");
    const auto anchorPixel = [&bench](const GameApp::MapPose& _pose)
    {
      const CommonLogic::Vec2 at = GameApp::MapAnchorAt(_pose.anchor, bench.valen, bench.now.InSeconds());
      return bench.screen.Map().CameraAt(bench.valen, bench.now.InSeconds()).Project({at.x, at.y, 0.0}).pixel;
    };
    const NeuronClient::Point was = anchorPixel(left);

    static_cast<void>(bench.Key(1));
    static_cast<void>(bench.Settle());
    Assert::IsTrue(bench.screen.Zoom().Stage() == ZoomStage::Outpost);
    bench.now = bench.now + SimDuration::Minutes(60);
    static_cast<void>(bench.Key(2));
    static_cast<void>(bench.Settle());
    Assert::IsTrue(bench.screen.Zoom().Stage() == ZoomStage::Map);
    const GameApp::MapPose back = bench.screen.Map().Camera().Shown();
    Assert::IsTrue(back.anchor == left.anchor);
    Assert::AreEqual(left.logScale, back.logScale, 1e-12);
    Assert::AreEqual(left.turnRadians, back.turnRadians, 1e-12);
    Assert::AreEqual(left.tiltRadians, back.tiltRadians, 1e-12);
    const NeuronClient::Point now = anchorPixel(back);
    Assert::AreEqual(static_cast<double>(was.x), static_cast<double>(now.x), 1.0);
    Assert::AreEqual(static_cast<double>(was.y), static_cast<double>(now.y), 1.0);
  }

  TEST_METHOD(RecenterFollowsTheSelectionAndASecondHomeGoesHome)
  {
    // D219, M21, M22: Home centres the selection and follows it, keeping the scale, the turn and the
    // tilt; already on it, Home goes on to the active Outpost.
    SystemBench bench(SYSTEM_TABLET);
    bench.OnTheMap();
    const auto veil = std::ranges::find(bench.screen.Map().Scene().discs, std::optional<BodyId>{bench.veil}, &GameApp::SceneDisc::body);
    Assert::IsTrue(veil != bench.screen.Map().Scene().discs.end());
    static_cast<void>(bench.TapAt(InWindow(bench, *veil)));
    Assert::IsTrue(bench.screen.Map().SelectedBody() == bench.veil);
    const GameApp::MapPose before = bench.screen.Map().Camera().Shown();
    bench.Press(NeuronClient::Key::Home);
    const GameApp::MapPose on = bench.screen.Map().Camera().Shown();
    Assert::IsTrue(on.anchor == GameApp::MapAnchor{GameApp::MapAnchorKind::Body, bench.veil.index}, L"Veil is followed");
    Assert::AreEqual(before.logScale, on.logScale, 0.0);
    Assert::AreEqual(before.turnRadians, on.turnRadians, 0.0);
    Assert::AreEqual(before.tiltRadians, on.tiltRadians, 0.0);
    Assert::IsFalse(bench.screen.Map().OffTarget(), L"Recenter is quiet once on its target");
    // Ten sim minutes on, Veil is still in the middle.
    bench.now = bench.now + SimDuration::Minutes(10);
    static_cast<void>(bench.Settle());
    const CommonLogic::Vec2 at = bench.valen.BodyPositionAt(bench.veil, bench.now.InSeconds());
    const NeuronClient::Point drawn = bench.screen.Map().CameraAt(bench.valen, bench.now.InSeconds()).Project({at.x, at.y, 0.0}).pixel;
    Assert::AreEqual(static_cast<double>(bench.screen.Map().Viewport().width) * 0.5, static_cast<double>(drawn.x), 1.0);
    Assert::AreEqual(static_cast<double>(bench.screen.Map().Viewport().height) * 0.5, static_cast<double>(drawn.y), 1.0);

    bench.Press(NeuronClient::Key::Home);
    Assert::IsTrue(bench.screen.Map().Camera().Shown().anchor == GameApp::MapAnchor{GameApp::MapAnchorKind::Body, bench.cradle.index},
                   L"A second Home goes to the active Outpost");
    Assert::IsTrue(bench.screen.Map().SelectedBody() == bench.veil, L"The selection is kept");
    Assert::IsTrue(bench.screen.Map().OffTarget(), L"Recenter lights up: its target, Veil, is off the middle");
  }

  TEST_METHOD(RecenterLightsBeyondTwoMillimetresAndDimsWithinOne)
  {
    // M40: Recenter's emphasis is a latch in physical units, lit beyond 2 mm off its target and dark
    // again only within 1 mm, so a view held near either edge does not flicker.
    SystemBench bench(SYSTEM_TABLET);
    bench.OnTheMap();
    bench.Press(NeuronClient::Key::Home);
    static_cast<void>(bench.Settle());
    Assert::IsFalse(bench.screen.Map().OffTarget());
    const NeuronClient::Point from = {1'000.0f, 900.0f};
    const auto pan = [&](float _millimeters)
    {
      NeuronClient::InputEvent start;
      start.kind = NeuronClient::InputKind::PanStart;
      start.position = from;
      NeuronClient::InputEvent move;
      move.kind = NeuronClient::InputKind::Pan;
      move.delta = {_millimeters * static_cast<float>(PIXELS_PER_MILLIMETER), 0.0f};
      move.position = {from.x + move.delta.x, from.y};
      NeuronClient::InputEvent end;
      end.kind = NeuronClient::InputKind::PanEnd;
      end.position = move.position;
      static_cast<void>(bench.Frame({start, move}));
      static_cast<void>(bench.Wait(200));
      static_cast<void>(bench.Frame({end}));
      static_cast<void>(bench.Settle());
    };
    pan(1.5f);
    Assert::IsFalse(bench.screen.Map().OffTarget(), L"1.5 mm off: still dark");
    pan(1.0f);
    Assert::IsTrue(bench.screen.Map().OffTarget(), L"2.5 mm off: lit");
    pan(-1.0f);
    Assert::IsTrue(bench.screen.Map().OffTarget(), L"Back to 1.5 mm: still lit");
    pan(-1.0f);
    Assert::IsFalse(bench.screen.Map().OffTarget(), L"0.5 mm: dark again");
  }

  TEST_METHOD(TheLatchesComeBackWithThePose)
  {
    // M27, M35: the latches are saved with the pose a glide in leaves from, so the map the player comes
    // back to tags what it tagged, where it tagged it, as they left it.
    SystemBench bench(SYSTEM_TABLET);
    bench.OnTheMap();
    for (int step = 0; step < 6; ++step)
    {
      bench.Pinch(0.8f);
    }
    static_cast<void>(bench.Settle());
    const auto placed = [&]
    {
      std::vector<std::pair<std::wstring, NeuronClient::Rect>> tags;
      for (const GameApp::SceneTag& tag : bench.screen.Map().Scene().tags)
      {
        tags.emplace_back(tag.name, tag.rect);
      }
      return tags;
    };
    const auto left = placed();
    Assert::IsFalse(left.empty());
    static_cast<void>(bench.Tap(L"Outpost"));
    static_cast<void>(bench.Wait(1'000));
    static_cast<void>(bench.Tap(L"System map"));
    static_cast<void>(bench.Settle());
    const auto back = placed();
    Assert::AreEqual(left.size(), back.size(), L"The same tags");
    for (std::size_t index = 0; index < left.size() && index < back.size(); ++index)
    {
      Assert::IsTrue(left[index].first == back[index].first, left[index].first.c_str());
      Assert::AreEqual(left[index].second.left, back[index].second.left, 0.5f, L"In the same place");
      Assert::AreEqual(left[index].second.top, back[index].second.top, 0.5f, L"In the same place");
    }
  }

  TEST_METHOD(FirstVisitIsLocal)
  {
    // D219, M26: on every viewport the first visit is the home group's composition: Cradle and Veil
    // apart and tagged, Hollin in view, no menu, and on the phone the pointers to the far places.
    for (const NeuronClient::Size viewport : {SYSTEM_PHONE, SYSTEM_TABLET, SYSTEM_DESKTOP})
    {
      SystemBench bench(viewport);
      bench.OnTheMap();
      Assert::IsTrue(bench.Shows(L"CRADLE · YOU") && bench.Shows(L"VEIL"), L"Cradle and Veil are tagged");
      const auto hollin = std::ranges::find(bench.screen.Map().Scene().discs, GameApp::SceneDiscKind::Primary, &GameApp::SceneDisc::kind);
      Assert::IsTrue(hollin != bench.screen.Map().Scene().discs.end() && hollin->depth > 0.0);
      const NeuronClient::Size view = bench.screen.Map().Viewport();
      Assert::IsTrue(hollin->pixel.x >= 0.0f && hollin->pixel.y >= 0.0f && hollin->pixel.x <= view.width && hollin->pixel.y <= view.height,
                     L"Hollin is in view");
      Assert::IsFalse(
        std::ranges::any_of(bench.Drawn().Texts(), [](const NeuronClient::TextItem& _item) { return _item.text.ends_with(L" ▾"); }),
        L"No text ends in a menu's arrow");
      if (viewport.width < viewport.height)
      {
        const BodyId tessaly = bench.valen.FindBody("Tessaly Reach").value_or(BodyId{});
        const std::span<const BodyId> pointers = bench.screen.Map().EdgePointers();
        Assert::IsTrue(std::ranges::find(pointers, bench.marrow) != pointers.end(), L"The phone keeps its pointer to Marrow");
        Assert::IsTrue(std::ranges::find(pointers, tessaly) != pointers.end(), L"And to Tessaly Reach");
      }
    }
  }

  TEST_METHOD(WithNoOutpostTheFirstVisitCentersTheSeat)
  {
    // D219, M26: with no outpost the map opens on the seat's place, with no glide.
    SystemBench bench(SYSTEM_TABLET, false, true);
    static_cast<void>(bench.Frame());
    Assert::IsTrue(bench.screen.Zoom().Stage() == ZoomStage::Map);
    static_cast<void>(bench.Frame());
    const CommonLogic::Vec2 at = bench.valen.BodyPositionAt(bench.cradle, bench.now.InSeconds());
    const NeuronClient::Point drawn = bench.screen.Map().CameraAt(bench.valen, bench.now.InSeconds()).Project({at.x, at.y, 0.0}).pixel;
    Assert::AreEqual(static_cast<double>(bench.screen.Map().Viewport().width) * 0.5, static_cast<double>(drawn.x), 1.0);
    Assert::AreEqual(static_cast<double>(bench.screen.Map().Viewport().height) * 0.5, static_cast<double>(drawn.y), 1.0);
  }

  TEST_METHOD(ATapPicksWhatWasDrawn)
  {
    // Game/System-Map.md 2.19, M16: while the view eases, a tap reads the frame the player saw, not the one
    // drawn after it.
    SystemBench bench(SYSTEM_TABLET);
    bench.OnTheMap();
    static_cast<void>(bench.Settle());
    NeuronClient::InputEvent plus;
    plus.kind = NeuronClient::InputKind::KeyDown;
    plus.key = NeuronClient::Key::Plus;
    NeuronClient::InputEvent up = plus;
    up.kind = NeuronClient::InputKind::KeyUp;
    static_cast<void>(bench.Frame({plus, up, plus, up, plus, up, plus, up}));
    const std::vector<GameApp::SceneDisc>& discs = bench.screen.Map().Scene().discs;
    const auto cradle = std::ranges::find(discs, std::optional<BodyId>{bench.cradle}, &GameApp::SceneDisc::body);
    Assert::IsTrue(cradle != discs.end() && !Huddled(bench, bench.cradle), L"Cradle apart from Hollin");
    const NeuronClient::Point drawn = InWindow(bench, *cradle);
    NeuronClient::InputEvent tap;
    tap.kind = NeuronClient::InputKind::Tap;
    tap.position = drawn;
    bench.wallMilliseconds += 50;
    static_cast<void>(bench.Frame({tap}));
    Assert::IsTrue(bench.screen.Map().SelectedBody() == bench.cradle, L"The body the tap was on");
    const auto moved = std::ranges::find(bench.screen.Map().Scene().discs, std::optional<BodyId>{bench.cradle}, &GameApp::SceneDisc::body);
    Assert::IsTrue(moved != bench.screen.Map().Scene().discs.end());
    const NeuronClient::Point after = InWindow(bench, *moved);
    Assert::IsTrue(std::hypot(after.x - drawn.x, after.y - drawn.y) > bench.Interface().TargetPixels(),
                   L"Cradle moved further than a target on the frame the tap was read in");
  }

  static const GameApp::SceneDisc* DiscOf(const SystemBench& _bench, BodyId _body)
  {
    const std::vector<GameApp::SceneDisc>& discs = _bench.screen.Map().Scene().discs;
    const auto disc = std::ranges::find(discs, std::optional<BodyId>{_body}, &GameApp::SceneDisc::body);
    return disc != discs.end() ? &*disc : nullptr;
  }

  /// Whether _body is drawn inside its primary's target, where a tap means the primary (D236).
  static bool Huddled(const SystemBench& _bench, BodyId _body)
  {
    const GameApp::SceneDisc* disc = DiscOf(_bench, _body);
    const GameApp::SystemScene& scene = _bench.screen.Map().Scene();
    return disc != nullptr && scene.Huddled(static_cast<std::size_t>(disc - scene.discs.data()), _bench.Interface().TargetPixels());
  }

  TEST_METHOD(TheWidestFitsTheKnownSystemOnEveryViewportAtAnyTilt)
  {
    // Game/System-Map.md 2.19, M43: the widest scale holds the farthest orbit × 1.15 across both of the map's
    // dimensions at the least tilt, computed from the known system; tilting at the widest never
    // changes it, and centred on the star every body is on the view.
    for (const NeuronClient::Size viewport : {SYSTEM_PHONE, SYSTEM_TABLET, SYSTEM_DESKTOP})
    {
      SystemBench bench(viewport);
      bench.OnTheMap();
      const NeuronClient::Rect map = bench.screen.Layout().map;
      const double across = 2.0 * GameApp::FarthestKnownMeters(bench.valen) * GameApp::SYSTEM_VIEW_WIDEST_REACH_MARGIN;
      const double leastTilt = NeuronClient::PerspectiveCamera::TILT_LEAST_DEGREES * 3.14159265358979 / 180.0;
      const double expected = std::max(across / (static_cast<double>(map.Width()) / PIXELS_PER_MILLIMETER),
                                       across * std::cos(leastTilt) / (static_cast<double>(map.Height()) / PIXELS_PER_MILLIMETER));
      Assert::AreEqual(expected, bench.screen.Map().Camera().WidestMetersPerMillimeter(), expected * 1e-12);

      bench.Widest();
      const auto star = std::ranges::find(bench.screen.Map().Scene().discs, GameApp::SceneDiscKind::Star, &GameApp::SceneDisc::kind);
      Assert::IsTrue(star != bench.screen.Map().Scene().discs.end());
      static_cast<void>(bench.TapAt(InWindow(bench, *star)));
      bench.Press(NeuronClient::Key::Home);
      for (int press = 0; press < 10; ++press)
      {
        bench.Press(NeuronClient::Key::F); // toward top-down, to the least tilt
      }
      Assert::AreEqual(expected, bench.screen.Map().Camera().WidestMetersPerMillimeter(), expected * 1e-12, L"Tilting changes nothing");
      Assert::AreEqual(std::log(expected), bench.screen.Map().Camera().Target().logScale, 1e-9, L"Still at the widest");
      for (const GameApp::SceneDisc& disc : bench.screen.Map().Scene().discs)
      {
        Assert::IsTrue(disc.depth > 0.0 && disc.pixel.x >= 0.0f && disc.pixel.y >= 0.0f && disc.pixel.x <= map.Width() &&
                         disc.pixel.y <= map.Height(),
                       L"Every body is on the view");
      }
    }
  }

  TEST_METHOD(TheReadoutIsABarOfTheLargestOneTwoFiveDistanceThatFits)
  {
    // Game/System-Map.md 2.19, M48: the distance and its light time in the table's words, a bar 8 to 24 mm long,
    // and never "0".
    const auto at = [](double _meters, double _millimeters) { return GameApp::ReadScaleReadout(_meters / _millimeters, 100); };
    const GameApp::ScaleReadout thousands = at(2.0e8, 20.0);
    Assert::AreEqual(std::wstring(L"200,000 km"), thousands.distance);
    Assert::AreEqual(std::wstring(L"0.67 s light"), thousands.light);
    Assert::AreEqual(20.0, thousands.barMillimeters, 1e-9);
    const GameApp::ScaleReadout millions = at(2.0e9, 20.0);
    Assert::AreEqual(std::wstring(L"2 million km"), millions.distance);
    Assert::AreEqual(std::wstring(L"6.7 s light"), millions.light);
    const GameApp::ScaleReadout half = at(0.5 * CommonLogic::METERS_PER_AU, 20.0);
    Assert::AreEqual(std::wstring(L"0.5 AU"), half.distance);
    Assert::AreEqual(std::wstring(L"4.2 min light"), half.light);
    const GameApp::ScaleReadout distant = at(20.0 * CommonLogic::METERS_PER_AU, 20.0);
    Assert::AreEqual(std::wstring(L"20 AU"), distant.distance);
    Assert::AreEqual(std::wstring(L"2 h 46 min light"), distant.light);
    Assert::AreEqual(std::wstring(L"20 s light"), GameApp::ReadScaleReadout(2.0e8 / 20.0, 3'000).light, L"At the run's delay scale");

    // From the closest zoom to past the widest: a bar 8 to 24 mm long, and never a zero.
    double scale = GameApp::SYSTEM_VIEW_CLOSEST_METERS_PER_MILLIMETER;
    while (scale < 1.0e11)
    {
      const GameApp::ScaleReadout readout = GameApp::ReadScaleReadout(scale, 100);
      Assert::IsTrue(readout.barMillimeters >= 8.0 && readout.barMillimeters <= GameApp::SCALE_BAR_MOST_MILLIMETERS,
                     readout.distance.c_str());
      Assert::IsFalse(readout.distance.starts_with(L"0 ") || readout.light.starts_with(L"0 "), readout.distance.c_str());
      scale *= 1.13;
    }
    Assert::AreEqual(std::wstring(L"20,000 km"),
                     GameApp::ReadScaleReadout(GameApp::SYSTEM_VIEW_CLOSEST_METERS_PER_MILLIMETER, 100).distance);

    // On the map, over the cluster.
    SystemBench bench(SYSTEM_TABLET);
    bench.OnTheMap();
    const GameApp::ScaleReadout shown = GameApp::ReadScaleReadout(bench.screen.Map().Camera().MetersPerMillimeter(), 100);
    Assert::IsTrue(bench.Shows(shown.distance) && bench.Shows(shown.light));
    const GameApp::SystemLayout& layout = bench.screen.Layout();
    Assert::IsTrue(layout.readout.right < layout.map.Center().x && layout.readout.top > layout.map.Center().y,
                   L"At the map's foot, on the left");
  }

  TEST_METHOD(TheCrumbNamesHollinOnlyWhileItsMoonsStandApart)
  {
    // Game/System-Map.md 2.19, M49, D236: the crumb names the group at the focus once its moons stand apart from
    // it, and the system once one is inside its target, read from the same test as Hollin's chips.
    SystemBench bench(SYSTEM_TABLET);
    bench.OnTheMap();
    const auto anyHuddled = [&bench] { return Huddled(bench, bench.cradle) || Huddled(bench, bench.veil) || Huddled(bench, bench.marrow); };
    Assert::IsFalse(anyHuddled(), L"The first visit draws the home group apart");
    Assert::IsTrue(bench.Shows(L"HOLLIN / NAVIGATION"));
    for (int press = 0; press < 30 && !anyHuddled(); ++press)
    {
      bench.Press(NeuronClient::Key::Minus);
    }
    Assert::IsTrue(anyHuddled());
    Assert::IsTrue(bench.Shows(L"VALEN / NAVIGATION"), L"A moon inside Hollin's target: the crumb names the system");
    Assert::IsFalse(bench.Shows(L"HOLLIN / NAVIGATION"));
  }

  TEST_METHOD(TheFooterTeachesByModeAndByWhatThePlayerHasDone)
  {
    // Game/System-Map.md 2.19, M51: touch at first, touch once the player has zoomed and panned, and the mouse
    // with its keys as chips.
    SystemBench bench(SYSTEM_DESKTOP);
    bench.OnTheMap();
    Assert::IsTrue(bench.Shows(L"Pinch to zoom · drag to pan"));
    bench.Pinch(0.8f);
    static_cast<void>(bench.Settle());
    Assert::IsTrue(bench.Shows(L"Pinch to zoom · drag to pan"), L"Zoomed, not yet panned");
    bench.Press(NeuronClient::Key::Left);
    Assert::IsTrue(bench.Shows(L"Tap a body for its card · twist to turn"));

    bench.interaction = NeuronClient::InteractionMode::Mouse;
    static_cast<void>(bench.Frame());
    Assert::IsTrue(bench.Shows(L"Click a body · drag to pan · wheel to zoom · right-drag to turn and tilt"));
    Assert::IsTrue(bench.Shows(L"Q") && bench.Shows(L"E") && bench.Shows(L"turn") && bench.Shows(L"Home") && bench.Shows(L"recenter"));
  }

  TEST_METHOD(HollinTheStarAndAContactHaveCards)
  {
    // Game/System-Map.md 2.19, M20: Hollin's card says what it is, with no actions; the star's says it is the
    // star; a contact's carries its rail card, its decide-by and its answer.
    constexpr CommonLogic::ForceId SCOUT{9};
    SystemBench bench(SYSTEM_TABLET);
    bench.HearScout(SCOUT);
    bench.OnTheMap();
    const auto hollin = std::ranges::find(bench.screen.Map().Scene().discs, GameApp::SceneDiscKind::Primary, &GameApp::SceneDisc::kind);
    Assert::IsTrue(hollin != bench.screen.Map().Scene().discs.end());
    static_cast<void>(bench.TapAt(InWindow(bench, *hollin)));
    const std::optional<GameApp::BodyCard>& card = bench.screen.ShownCard();
    Assert::IsTrue(card.has_value() && card->subject == GameApp::CardSubject::Primary);
    Assert::AreEqual(std::wstring(L"Hollin"), card.has_value() ? card->name : std::wstring());
    Assert::AreEqual(std::wstring(L"Giant planet · centre of the home group"), card.has_value() ? card->kind : std::wstring());
    Assert::AreEqual(std::wstring(L"Live"), card.has_value() ? card->report : std::wstring(), L"The seat is in its group");
    Assert::IsFalse(bench.Shows(L"View base ↗") || bench.Shows(L"Send a ship here"), L"No errand fits a giant");

    bench.OnTheStar();
    Assert::IsTrue(bench.screen.ShownCard().has_value() && bench.screen.ShownCard()->subject == GameApp::CardSubject::Star);
    Assert::IsTrue(bench.Shows(L"VALEN") && bench.Shows(L"The star"));
    Assert::IsFalse(bench.Shows(L"Far place: shown as last reported. You can look, not act, until stage B."));

    bench.screen.ChooseMark(GameApp::MapMark{GameApp::MapMarkKind::Track, SCOUT.index, {}});
    static_cast<void>(bench.Frame());
    static_cast<void>(bench.Frame());
    const std::optional<GameApp::BodyCard>& contact = bench.screen.ShownCard();
    Assert::IsTrue(contact.has_value() && contact->subject == GameApp::CardSubject::Contact);
    Assert::IsTrue(contact.has_value() && contact->answer.has_value() && contact->answer->kind == GameApp::RailJump::Kind::Answer);
    Assert::IsTrue(contact.has_value() && contact->when.starts_with(L"Decide by"), L"Its decide-by, as the rail says it");
    // The story's one planted line, on the first inbound raid (C-11): on its card, drawn whole.
    constexpr std::wstring_view PLANTED = L"It answers with the call sign of Errand, a ship of the first expedition.";
    Assert::AreEqual(std::wstring(PLANTED), contact.has_value() ? contact->planted : std::wstring());
    Assert::IsTrue(bench.Shows(PLANTED), L"The planted line is drawn on the card");
    static_cast<void>(bench.Tap(L"Answer"));
    Assert::IsTrue(bench.screen.Zoom().Stage() == ZoomStage::Entering, L"Answered where the rail answers it: Cradle's planet screen");
  }

  TEST_METHOD(AHeldMapLabelSelectsItsBodyWithoutMovingTheCamera)
  {
    for (const NeuronClient::Size viewport : {SYSTEM_PHONE, SYSTEM_TABLET})
    {
      SystemBench bench(viewport);
      bench.motion = true;
      bench.OnTheMap();
      static_cast<void>(bench.Wait(300));
      const auto pose = bench.screen.Map().Camera().Shown();
      const auto targets = bench.screen.Map().KeyTargets();
      const auto tag =
        std::ranges::find_if(targets, [&](const auto& _target)
                             { return _target.mark.kind == GameApp::MapMarkKind::Body && _target.mark.index == bench.cradle.index; });
      Assert::IsTrue(tag != targets.end());
      NeuronClient::InputEvent event;
      event.kind = NeuronClient::InputKind::Press;
      event.position = tag->rect.Center();
      static_cast<void>(bench.Frame({event}));
      static_cast<void>(bench.Wait(60));
      event.kind = NeuronClient::InputKind::Tap;
      static_cast<void>(bench.Frame({event}));
      Assert::IsTrue(bench.screen.ShownCard().has_value() && bench.screen.ShownCard()->body == bench.cradle);
      Assert::IsTrue(bench.screen.Map().Camera().Shown() == pose);
    }
  }

  TEST_METHOD(ASecondTapEntersOnlyWhenTheViewHasNotMoved)
  {
    // M15: a second tap on an owned outpost enters it, but only if the camera has not moved between
    // the two taps; otherwise it is a first tap.
    {
      SystemBench bench(SYSTEM_TABLET);
      bench.OnTheMap();
      const GameApp::SceneDisc* cradle = DiscOf(bench, bench.cradle);
      Assert::IsTrue(cradle != nullptr);
      const NeuronClient::Point at = InWindow(bench, *cradle);
      static_cast<void>(bench.TapAt(at));
      Assert::IsTrue(bench.screen.Zoom().Stage() == ZoomStage::Map, L"A first tap selects");
      static_cast<void>(bench.TapAt(at));
      Assert::IsTrue(bench.screen.Zoom().Stage() == ZoomStage::Entering, L"A second tap enters");
    }
    {
      SystemBench bench(SYSTEM_TABLET);
      bench.OnTheMap();
      static_cast<void>(bench.TapAt(InWindow(bench, *DiscOf(bench, bench.cradle))));
      bench.Press(NeuronClient::Key::Left);
      static_cast<void>(bench.TapAt(InWindow(bench, *DiscOf(bench, bench.cradle))));
      Assert::IsTrue(bench.screen.Zoom().Stage() == ZoomStage::Map, L"The view moved: a first tap again");
      Assert::IsTrue(bench.screen.Map().SelectedBody() == bench.cradle);
      static_cast<void>(bench.TapAt(InWindow(bench, *DiscOf(bench, bench.cradle))));
      Assert::IsTrue(bench.screen.Zoom().Stage() == ZoomStage::Entering);
    }
  }

  TEST_METHOD(TheLightLayerIsOffUntilAskedForAndSaysHowLongAnOrderTakes)
  {
    // M56: the Light button turns on rings of light travel time from the seat, and each tag then says how
    // long an order there and its answer take; the home base, where the seat is, keeps its own words.
    for (const NeuronClient::Size device : {SYSTEM_DESKTOP, SYSTEM_TABLET, SYSTEM_PHONE})
    {
      SystemBench bench(device);
      bench.OnTheMap();
      static_cast<void>(bench.Settle());
      const auto words = [&bench](std::wstring_view _start)
      {
        return std::ranges::count_if(bench.Drawn().Texts(), [&](const NeuronClient::TextItem& _item)
                                     { return std::wstring_view(_item.text).starts_with(_start); });
      };
      const auto rings = [&bench]
      {
        return std::ranges::count_if(bench.Drawn().Shapes(),
                                     [](const NeuronClient::ShapeInstance& _shape)
                                     {
                                       // The home's colour, times the ring's opacity.
                                       const NeuronClient::Color home = NeuronClient::DEFAULT_THEME.home;
                                       const float alpha = _shape.color[3];
                                       return _shape.kind == NeuronClient::ShapeKind::Segment &&
                                              std::abs(_shape.color[0] - home.red * alpha) < 1e-4f &&
                                              std::abs(_shape.color[1] - home.green * alpha) < 1e-4f &&
                                              std::abs(_shape.color[2] - home.blue * alpha) < 1e-4f;
                                     });
      };
      Assert::IsFalse(bench.screen.Map().LightLayer(), L"Off at first");
      Assert::IsTrue(words(L"light in ") == 0 && words(L"order ") == 0, L"and it draws nothing");
      const auto without = rings();
      static_cast<void>(bench.Tap(L"Light"));
      static_cast<void>(bench.Settle());
      Assert::IsTrue(bench.screen.Map().LightLayer());
      Assert::IsTrue(words(L"light in ") >= 1, L"A ring says its time");
      Assert::IsTrue(words(L"order ") >= 1, L"A tag says how long an order takes");
      Assert::IsTrue(rings() > without + 20, L"The rings are drawn, dashed");
      const auto& tags = bench.screen.Map().Scene().tags;
      Assert::IsTrue(std::ranges::any_of(tags, [](const GameApp::SceneTag& _tag) { return _tag.line == L"home base · live"; }),
                     L"The home base, where the seat is, keeps its words");
      static_cast<void>(bench.Tap(L"Light"));
      static_cast<void>(bench.Settle());
      Assert::IsTrue(words(L"light in ") == 0 && words(L"order ") == 0, L"A second tap puts it away");

      static_cast<void>(bench.Tap(L"Light"));
      // The card's View base is the page's one Primary, and the bench refuses a second (UIDesignSystem.md 6.6).
      bench.screen.ChooseBody(bench.cradle);
      static_cast<void>(bench.Settle());
      Assert::IsTrue(bench.Shows(L"View base ↗"));
    }
  }

  TEST_METHOD(NothingOverTheMapOverlapsOnAnyScreen)
  {
    // M53: the title, the readout, the cluster, Legend and the card each keep their own place; and on a
    // phone turned to landscape, where the map is too short for the card below the title and the
    // cluster, the card is a sheet up from the foot, beside the cluster, and the title and Legend stand
    // aside while it is open (D229).
    const NeuronClient::Size turnedPhone = {1'500.0f, 700.0f};
    const auto overlap = [](const NeuronClient::Rect& _a, const NeuronClient::Rect& _b)
    { return _a.left < _b.right && _b.left < _a.right && _a.top < _b.bottom && _b.top < _a.bottom; };
    for (const NeuronClient::Size size : {SYSTEM_PHONE, SYSTEM_TABLET, SYSTEM_DESKTOP, turnedPhone})
    {
      SystemBench bench(size);
      bench.OnTheMap();
      for (const bool carded : {false, true})
      {
        if (carded)
        {
          bench.screen.ChooseMark(GameApp::MapMark{GameApp::MapMarkKind::Body, bench.cradle.index, {}});
          static_cast<void>(bench.Settle());
        }
        const GameApp::SystemLayout& layout = bench.screen.Layout();
        std::vector<NeuronClient::Rect> placed = {layout.readout, layout.controls};
        Assert::AreEqual(size.width == turnedPhone.width, layout.controlsRow, L"The cluster is a row on the turned phone only");
        Assert::AreEqual(carded && size.width == turnedPhone.width, layout.cardSheet, L"A sheet on the turned phone only");
        if (layout.cardSheet && layout.card.has_value())
        {
          // The card's words and actions all fit on the sheet: its height is the card's own, not cut.
          Assert::IsTrue(layout.card->Height() < layout.map.Height(), L"The whole card fits");
        }
        if (!layout.cardSheet)
        {
          placed.push_back(layout.title);
          placed.push_back(layout.legend);
          placed.push_back(layout.light);
        }
        if (layout.card.has_value())
        {
          placed.push_back(*layout.card);
          Assert::IsTrue(layout.card->bottom <= layout.map.bottom && layout.card->top >= layout.map.top, L"The card is on the map");
          Assert::AreEqual(layout.cardSheet, !bench.Shows(L"Legend"), L"Legend stands aside for the sheet only");
        }
        for (std::size_t a = 0; a < placed.size(); ++a)
        {
          Assert::IsTrue(layout.map.Contains({placed[a].left, placed[a].top}), L"On the map");
          for (std::size_t b = a + 1; b < placed.size(); ++b)
          {
            Assert::IsFalse(
              overlap(placed[a], placed[b]),
              std::format(L"{}x{}{}: {} and {} overlap", size.width, size.height, carded ? L" with a card" : L"", a, b).c_str());
          }
        }
      }
    }
  }

  TEST_METHOD(OverlaysOwnTheirInput)
  {
    // M2: a wheel over the card or the rail does not zoom; a pinch that starts on the map keeps the
    // map across the rail.
    SystemBench bench(SYSTEM_TABLET);
    bench.OnTheMap();
    bench.screen.ChooseMark(GameApp::MapMark{GameApp::MapMarkKind::Body, bench.cradle.index, {}});
    static_cast<void>(bench.Settle());
    const GameApp::SystemLayout& layout = bench.screen.Layout();
    Assert::IsTrue(layout.card.has_value() && layout.rail.Width() > 0.0f);
    const NeuronClient::Rect card = layout.card.value_or(NeuronClient::Rect{});
    const double before = bench.screen.Map().Camera().Target().logScale;
    for (const NeuronClient::Point over : {NeuronClient::Point{(card.left + card.right) * 0.5f, (card.top + card.bottom) * 0.5f},
                                           NeuronClient::Point{(layout.rail.left + layout.rail.right) * 0.5f, layout.rail.top + 4.0f}})
    {
      NeuronClient::InputEvent wheel;
      wheel.kind = NeuronClient::InputKind::Wheel;
      wheel.position = over;
      wheel.wheelNotches = 2.0f;
      static_cast<void>(bench.Frame({wheel}));
    }
    Assert::AreEqual(before, bench.screen.Map().Camera().Target().logScale, L"Neither wheel zoomed the map");

    const NeuronClient::Rect map = layout.map;
    NeuronClient::InputEvent press;
    press.kind = NeuronClient::InputKind::Press;
    press.position = {map.left + map.Width() * 0.3f, map.top + map.Height() * 0.3f};
    NeuronClient::InputEvent pinch = press;
    pinch.kind = NeuronClient::InputKind::Pinch;
    pinch.pinchScale = 1.25f;
    static_cast<void>(bench.Frame({press, pinch}));
    pinch.position = {(layout.rail.left + layout.rail.right) * 0.5f, layout.rail.top + 4.0f};
    static_cast<void>(bench.Frame({pinch}));
    Assert::AreEqual(before - 2.0 * std::log(1.25), bench.screen.Map().Camera().Target().logScale, 1e-6,
                     L"Both steps of the pinch were the map's");
  }

  TEST_METHOD(TabReachesTheTagsAfterTheControlsAndEnterOnOneIsATap)
  {
    // M52: the tags are focusable after the controls, nearest the middle first; Enter on one selects
    // it, and a second Enter on an owned outpost enters it.
    SystemBench bench(SYSTEM_TABLET);
    bench.OnTheMap();
    const NeuronClient::WidgetId cradleTag =
      NeuronClient::MakeId("map-key-target", static_cast<std::uint64_t>(GameApp::MapMarkKind::Body) * 65'536U + bench.cradle.index);
    const NeuronClient::WidgetId zoomIn = NeuronClient::MakeId("system-zoom-in");
    Press(bench, NeuronClient::Key::Tab);
    bool controlFirst = false;
    for (int presses = 0; presses < 64 && bench.Interface().KeyboardFocus() != cradleTag; ++presses)
    {
      controlFirst = controlFirst || bench.Interface().KeyboardFocus() == zoomIn;
      Press(bench, NeuronClient::Key::Tab);
    }
    Assert::IsTrue(bench.Interface().KeyboardFocus() == cradleTag, L"Tab reached Cradle's tag");
    Assert::IsTrue(controlFirst, L"The controls came before the tags");
    Assert::IsFalse(bench.screen.Map().SelectedBody().has_value());
    Press(bench, NeuronClient::Key::Enter);
    Assert::IsTrue(bench.screen.Map().SelectedBody() == bench.cradle, L"Enter selected Cradle");
    Assert::IsTrue(bench.screen.Zoom().Stage() == ZoomStage::Map);
    Assert::IsTrue(bench.Interface().KeyboardFocus() == cradleTag, L"The focus stayed on the tag");
    Press(bench, NeuronClient::Key::Enter);
    Assert::IsTrue(bench.screen.Zoom().Stage() == ZoomStage::Outpost, L"A second Enter entered");
  }

  TEST_METHOD(AClustersCardListsItsMoonsAsChipsAndTheSelectionSurvivesAZoom)
  {
    // M18, M19, D236: zoomed out until Cradle is inside Hollin's target, Cradle's card stays; a tap on
    // the cluster selects Hollin, whose card lists Cradle as a chip, and the chip selects it and moves
    // nothing.
    SystemBench bench(SYSTEM_TABLET);
    bench.OnTheMap();
    bench.screen.ChooseMark(GameApp::MapMark{GameApp::MapMarkKind::Body, bench.cradle.index, {}});
    static_cast<void>(bench.Frame());
    for (int press = 0; press < 30 && !Huddled(bench, bench.cradle); ++press)
    {
      bench.Press(NeuronClient::Key::Minus);
    }
    const GameApp::SceneDisc* cradle = DiscOf(bench, bench.cradle);
    Assert::IsTrue(cradle != nullptr && Huddled(bench, bench.cradle), L"Cradle is inside Hollin's target");
    Assert::IsTrue(bench.screen.ShownCard().has_value() && bench.screen.ShownCard()->body == bench.cradle, L"A zoom never closes the card");

    const GameApp::SceneDisc& hollin = bench.screen.Map().Scene().discs[cradle != nullptr ? cradle->primary.value_or(0) : 0];
    static_cast<void>(bench.TapAt(InWindow(bench, hollin)));
    const std::optional<GameApp::BodyCard>& card = bench.screen.ShownCard();
    Assert::IsTrue(card.has_value() && card->subject == GameApp::CardSubject::Primary, L"A tap on the cluster selects the primary");
    Assert::IsTrue(card.has_value() && std::ranges::any_of(card->members,
                                                           [&](const GameApp::CardMember& _member) {
                                                             return _member.mark.kind == GameApp::MapMarkKind::Body &&
                                                                    _member.mark.index == bench.cradle.index;
                                                           }));
    const GameApp::MapPose before = bench.screen.Map().Camera().Shown();
    if (!bench.Shows(L"Cradle"))
    {
      static_cast<void>(bench.Tap(std::format(L"{} moons ▸", card.has_value() ? card->members.size() : 0)));
    }
    static_cast<void>(bench.Tap(L"Cradle"));
    static_cast<void>(bench.Settle());
    Assert::IsTrue(bench.screen.Map().SelectedBody() == bench.cradle, L"The chip selects its member");
    Assert::IsTrue(bench.screen.Map().Camera().Shown() == before, L"And moves nothing");
  }

  TEST_METHOD(ARailJumpArrivesAtItsSubject)
  {
    // M25: a jump to a place without a base goes out to the map as the player left it, selects the
    // place and recenters on it, by an arc, when it is off the view; the old-light hint selects the
    // contact held most recently in view.
    constexpr CommonLogic::ForceId SCOUT{9};
    SystemBench bench(SYSTEM_TABLET);
    bench.HearScout(SCOUT);
    bench.OnTheMap();
    const GameApp::MapPose left = bench.screen.Map().Camera().Shown();
    static_cast<void>(bench.Key(1));
    static_cast<void>(bench.Settle());
    Assert::IsTrue(bench.screen.Zoom().Stage() == ZoomStage::Outpost);

    bench.screen.Jump({GameApp::RailJump::Kind::Place, 0, bench.marrow});
    static_cast<void>(bench.Frame());
    Assert::IsTrue(bench.screen.Zoom().Stage() == ZoomStage::Leaving);
    static_cast<void>(bench.Wait(GameApp::HANDOFF_MILLISECONDS));
    Assert::IsTrue(bench.screen.Map().Camera().Shown() == left, L"The pose is restored");
    Assert::IsTrue(bench.screen.Map().SelectedBody() == bench.marrow, L"The place is selected");
    static_cast<void>(bench.Frame());
    Assert::IsTrue(bench.screen.Map().Camera().ArcMilliseconds().has_value(), L"Marrow is off the view: an arc to it");
    static_cast<void>(bench.Settle());
    Assert::IsTrue(bench.screen.Map().Camera().Target().anchor ==
                     GameApp::MapAnchor{GameApp::MapAnchorKind::Body, static_cast<std::uint16_t>(bench.marrow.index)},
                   L"Recentered on Marrow");

    bench.screen.Jump({GameApp::RailJump::Kind::Map, 0, std::nullopt});
    static_cast<void>(bench.Frame());
    static_cast<void>(bench.Frame());
    const std::optional<GameApp::MapMark> selected = bench.screen.Map().Selected();
    Assert::IsTrue(selected.has_value() && selected->kind == GameApp::MapMarkKind::Track && selected->index == SCOUT.index,
                   L"The old-light hint's subject is the contact held most recently in view");
  }

  // The scene's tags of the last frame whose name is _name.
  static bool Tagged(const SystemBench& _bench, std::wstring_view _name)
  {
    return std::ranges::any_of(_bench.screen.Map().Scene().tags, [&](const GameApp::SceneTag& _tag) { return _tag.name == _name; });
  }

  TEST_METHOD(TheWorldTheDiagramAndTheLabelsAreDrawnInLayers)
  {
    // AC-19: the world, then the diagram over it, then the labels; a ring stops where a body stands
    // on it, as the approved mockups draw it. AC-11: a tag's words stand on a halo of the ground.
    for (const NeuronClient::Size device : {SYSTEM_DESKTOP, SYSTEM_TABLET, SYSTEM_PHONE})
    {
      SystemBench bench(device);
      bench.OnTheMap();
      for (int pose = 0; pose < 2; ++pose)
      {
        if (pose == 1)
        {
          bench.Widest();
        }
        static_cast<void>(bench.Settle());
        const std::vector<NeuronClient::ShapeInstance>& shapes = bench.Drawn().Shapes();
        std::optional<std::size_t> lastWorld;
        std::optional<std::size_t> firstChord;
        for (std::size_t index = 0; index < shapes.size(); ++index)
        {
          using NeuronClient::ShapeKind;
          const ShapeKind kind = shapes[index].kind;
          if (kind == ShapeKind::SurfaceFront || kind == ShapeKind::SurfaceBehind || kind == ShapeKind::Photosphere ||
              kind == ShapeKind::Corona || kind == ShapeKind::Backdrop)
          {
            lastWorld = index;
          }
          else if (kind == ShapeKind::Chord && !firstChord.has_value())
          {
            firstChord = index;
          }
        }
        Assert::IsTrue(lastWorld.has_value(), L"The world is drawn");
        Assert::IsTrue(pose == 0 || firstChord.has_value(), L"and at the widest, its rings");
        Assert::IsTrue(!firstChord.has_value() || lastWorld.value_or(0) < firstChord.value_or(0), L"Every ring is drawn over every body");
        for (const NeuronClient::ShapeInstance& body : shapes)
        {
          const float radius = (body.x1 - body.x0) * 0.5f;
          if ((body.kind != NeuronClient::ShapeKind::SurfaceFront && body.kind != NeuronClient::ShapeKind::SurfaceBehind) ||
              radius < 4.0f || body.color[3] < 0.99f)
          {
            continue;
          }
          const float cx = (body.x0 + body.x1) * 0.5f;
          const float cy = (body.y0 + body.y1) * 0.5f;
          for (const NeuronClient::ShapeInstance& chord : shapes)
          {
            if (chord.kind != NeuronClient::ShapeKind::Chord)
            {
              continue;
            }
            const float mx = (chord.x0 + chord.x1) * 0.5f - cx;
            const float my = (chord.y0 + chord.y1) * 0.5f - cy;
            Assert::IsTrue(std::hypot(mx, my) > radius * 0.8f, L"A ring stops at the disc of a body that stands on it");
          }
        }
      }
      SystemBench opening(device);
      opening.OnTheMap();
      static_cast<void>(opening.Settle());
      std::size_t halo = 0;
      bool word = false;
      for (const NeuronClient::TextItem& item : opening.Drawn().Texts())
      {
        if (item.text == L"VEIL")
        {
          const bool ground = item.color.red == NeuronClient::DEFAULT_THEME.background.red &&
                              item.color.green == NeuronClient::DEFAULT_THEME.background.green;
          halo += ground ? 1 : 0;
          word = word || (!ground && item.color.red == NeuronClient::DEFAULT_THEME.text.red);
        }
      }
      Assert::IsTrue(word, L"Veil's name is in the theme's text");
      Assert::AreEqual(std::size_t{8}, halo, L"on a halo of the ground, round it");
    }
  }

  TEST_METHOD(NothingPopsOnTheDrawList)
  {
    // AC-17: M36's sweep, on what is drawn. In steps of 1.10x from the nearest view out to the widest,
    // no body's disc and no tag's words change opacity by more than 0.25 a step or a frame, and none
    // appears or vanishes above 5%, on every device. What crosses the edge of the map in a step slides
    // in or out rather than pops, and is not compared; nor is the tag of a body that crosses it, which
    // comes and goes with its body's centre. A tag that finds or loses its room by the priority order
    // (M44) while its body stays drawn fades over 0.2 s on the clock, and is followed frame by frame
    // (D228).
    for (const NeuronClient::Size device : {SYSTEM_DESKTOP, SYSTEM_TABLET, SYSTEM_PHONE})
    {
      SystemBench bench(device);
      bench.OnTheMap();
      for (int step = 0; step < 30; ++step)
      {
        bench.Pinch(1.10f);
      }
      // Each disc and tag's opacity, and what lies across the map's edge.
      struct Drawn
      {
        std::map<std::wstring, float> alpha;
        std::set<std::wstring> edge;
      };
      // Filled in place rather than returned: the standard library's map can throw as it moves.
      const auto drawn = [&bench](Drawn& _frame)
      {
        std::map<std::wstring, float>& alpha = _frame.alpha;
        NeuronClient::Rect map{};
        for (const NeuronClient::ShapeInstance& shape : bench.Drawn().Shapes())
        {
          if (shape.kind == NeuronClient::ShapeKind::Backdrop)
          {
            map = {shape.x0, shape.y0, shape.x1, shape.y1};
          }
        }
        const auto inside = [&map](float _left, float _top, float _right, float _bottom)
        { return _left >= map.left && _right <= map.right && _top >= map.top && _bottom <= map.bottom; };
        for (const NeuronClient::ShapeInstance& shape : bench.Drawn().Shapes())
        {
          if (shape.kind == NeuronClient::ShapeKind::SurfaceFront || shape.kind == NeuronClient::ShapeKind::SurfaceBehind)
          {
            const std::wstring key = L"disc " + std::to_wstring(static_cast<int>(shape.radius));
            alpha[key] = shape.color[3];
            if (!inside(shape.x0, shape.y0, shape.x1, shape.y1))
            {
              _frame.edge.insert(key);
            }
          }
        }
        // A tag's words are those drawn on a halo of the ground (AC-11).
        std::set<std::wstring> haloed;
        for (const NeuronClient::TextItem& item : bench.Drawn().Texts())
        {
          if (item.color.red == NeuronClient::DEFAULT_THEME.background.red)
          {
            haloed.insert(item.text);
          }
        }
        for (const NeuronClient::TextItem& item : bench.Drawn().Texts())
        {
          // A tag is known by its name, the bold words before any " ·"; its line and the rest of its
          // words may change with the room it finds, at the tag's opacity.
          if (haloed.contains(item.text) && item.color.red != NeuronClient::DEFAULT_THEME.background.red &&
              item.style.weight == NeuronClient::FontWeight::Bold)
          {
            const std::wstring key = L"tag " + item.text.substr(0, item.text.find(L" · "));
            float& words = alpha[key];
            words = std::max(words, item.color.alpha);
            if (!inside(item.bounds.left, item.bounds.top, item.bounds.right, item.bounds.bottom))
            {
              _frame.edge.insert(key);
            }
          }
        }
        // A framed tag stands on a plate, with no halo to be known by (M54).
        for (const GameApp::SceneTag& tag : bench.screen.Map().Scene().tags)
        {
          if (tag.framed)
          {
            const std::wstring key = L"frame " + tag.name.substr(0, tag.name.find(L" · "));
            float& plate = alpha[key];
            plate = std::max(plate, tag.alpha);
            if (!inside(tag.rect.left + map.left, tag.rect.top + map.top, tag.rect.right + map.left, tag.rect.bottom + map.top))
            {
              _frame.edge.insert(key);
            }
          }
        }
        for (const GameApp::SceneDisc& disc : bench.screen.Map().Scene().discs)
        {
          const float x = disc.pixel.x + map.left;
          const float y = disc.pixel.y + map.top;
          if (!inside(x - disc.radiusPixels, y - disc.radiusPixels, x + disc.radiusPixels, y + disc.radiusPixels))
          {
            std::wstring name = disc.name;
            const GameApp::SurfaceLook look = GameApp::SurfaceFor(name);
            _frame.edge.insert(L"disc " +
                               std::to_wstring(static_cast<std::uint32_t>(look.palette) * NeuronClient::SURFACE_SEED_SPAN + look.seed));
            std::ranges::transform(name, name.begin(), [](wchar_t _c) { return static_cast<wchar_t>(std::towupper(_c)); });
            _frame.edge.insert(L"tag " + name);
            _frame.edge.insert(L"frame " + name);
          }
        }
      };
      static_cast<void>(bench.Frame());
      Drawn last;
      drawn(last);
      const auto compare = [&last](const Drawn& _now)
      {
        std::map<std::wstring, float> both = last.alpha;
        both.insert(_now.alpha.begin(), _now.alpha.end());
        for (const auto& [key, unused] : both)
        {
          const bool seenBefore = last.alpha.contains(key) && !last.edge.contains(key);
          const bool seenAfter = _now.alpha.contains(key) && !_now.edge.contains(key);
          if (last.edge.contains(key) || _now.edge.contains(key) || (!seenBefore && !seenAfter))
          {
            continue;
          }
          const float before = seenBefore ? last.alpha.at(key) : 0.0f;
          const float after = seenAfter ? _now.alpha.at(key) : 0.0f;
          const bool pops = std::abs(after - before) > 0.25f || (!seenBefore && after > 0.05f) || (!seenAfter && before > 0.05f);
          Assert::IsFalse(pops, std::format(L"Nothing pops: {} {} to {}", key, before, after).c_str());
        }
        last = _now;
      };
      const auto compareNext = [&]()
      {
        Drawn now;
        drawn(now);
        compare(now);
      };
      const double widest = std::log(bench.screen.Map().Camera().WidestMetersPerMillimeter());
      int faded = 0;
      for (int step = 0; step < 200 && bench.screen.Map().Camera().Target().logScale < widest; ++step)
      {
        bench.Pinch(1.0f / 1.10f);
        static_cast<void>(bench.Frame());
        compareNext();
        // A tag that found or lost its room fades on the clock, a frame each 16 ms (D228).
        for (int frame = 0; frame < 30 && bench.screen.Map().Scene().fading; ++frame)
        {
          static_cast<void>(bench.Wait(16));
          compareNext();
          faded += frame == 0 ? 1 : 0;
        }
        Assert::IsFalse(bench.screen.Map().Scene().fading, L"A fade ends");
      }
      // Measured: on the desktop, Valen's disc pushes Hollin's tag over Marrow's, which fades (ADR-052).
      if (device.width == SYSTEM_DESKTOP.width)
      {
        Assert::IsTrue(faded >= 1, L"The sweep meets a tag that loses its room");
      }
    }
  }

  TEST_METHOD(TheFiguresAgree)
  {
    // Game/System-Map.md 2.19, "the three figures": at a delay scale of 500, a far place's tag gives the distance
    // from the seat and the light delay at the run's scale, in the words its card gives them.
    SystemBench bench(SYSTEM_DESKTOP);
    bench.delayScaleHundredths = 500;
    bench.OnTheMap();
    bench.Widest();
    const GameApp::SystemScene& scene = bench.screen.Map().Scene();
    const auto distant = std::ranges::find_if(scene.tags,
                                              [&](const GameApp::SceneTag& _tag)
                                              {
                                                return _tag.disc < scene.discs.size() && scene.discs[_tag.disc].body.has_value() &&
                                                       _tag.line.find(L" light · ") != std::wstring::npos;
                                              });
    Assert::IsTrue(distant != scene.tags.end(), L"A far place is tagged with its distance, light and age");
    const GameApp::SceneDisc disc = scene.discs[distant->disc];
    const std::wstring line = distant->line;
    const double meters = CommonLogic::Distance(bench.valen.BodyPositionAt(bench.cradle, bench.now.InSeconds()), disc.worldMeters);
    const std::wstring figures =
      GameApp::DistanceText(meters) + L" · " + GameApp::DurationText(CommonLogic::LightDelay(meters, 500)) + L" light · ";
    Assert::IsTrue(line.starts_with(figures), line.c_str());
    Assert::IsTrue(line.ends_with(L"no report yet") || line.ends_with(L" old"), L"And the age of its newest report");

    static_cast<void>(bench.TapAt(InWindow(bench, disc)));
    const std::optional<GameApp::BodyCard>& card = bench.screen.ShownCard();
    Assert::IsTrue(card.has_value() && card->body == disc.body);
    Assert::IsTrue(card.has_value() && line.starts_with(card->distance + L" · " + card->light + L" light"), L"The card says the same");
  }

  TEST_METHOD(AShipOfYoursIsOnTheMapOnItsWay)
  {
    // SB.8, D251: a survey ship its base reported flying to Marrow, an hour after it left, is a mark of
    // yours on the map, tagged or pointed at.
    SystemBench bench(SYSTEM_TABLET);
    CommonLogic::OutpostReport report = GameApp::BaseFixture(GameApp::BaseFixture::Moment::Start).Report();
    report.body = bench.cradle;
    report.region = SystemBench::REGION;
    report.outpost = 0;
    report.asOf = bench.now;
    const CommonLogic::SimTime left = bench.now - SimDuration::Hours(1);
    const std::optional<CommonLogic::Flight> flight = CommonLogic::PlanFlight(
      bench.valen, bench.cradle, bench.marrow, left, {CommonLogic::ShipThrustMilliG(CommonLogic::ShipKind::Survey), std::nullopt});
    Assert::IsTrue(flight.has_value());
    CommonLogic::ShipReport ship{5,
                                 CommonLogic::ShipKind::Survey,
                                 CommonLogic::ShipStatus::Flying,
                                 bench.cradle,
                                 bench.marrow,
                                 flight.has_value() ? std::optional<SimTime>{flight->arrival} : std::nullopt,
                                 CommonLogic::ShipErrand::Survey};
    ship.departs = left;
    report.fleet = {ship};
    bench.Hear(report, bench.now);
    bench.OnTheMap();
    bench.Widest();
    const auto isShip = [](const GameApp::MapMark& _mark) { return _mark.kind == GameApp::MapMarkKind::Fleet && _mark.index == 5; };
    const bool tagged = std::ranges::any_of(bench.screen.Map().Scene().tags, [](const GameApp::SceneTag& _tag)
                                            { return _tag.mark.has_value() && _tag.name == L"SURVEY SHIP"; });
    Assert::IsTrue(tagged || std::ranges::any_of(bench.screen.Map().EdgeMarks(), isShip));
  }

  // C-03, P-03: a ship of yours in flight is tagged with where it is bound and when it lands, and its
  // landing is the next news, on the map as on a planet screen.
  TEST_METHOD(AShipInFlightSaysWhereItIsBoundAndItsLandingIsTheNextNews)
  {
    SystemBench bench(SYSTEM_TABLET);
    CommonLogic::OutpostReport report = GameApp::BaseFixture(GameApp::BaseFixture::Moment::Start).Report();
    report.body = bench.cradle;
    report.region = SystemBench::REGION;
    report.outpost = 0;
    report.asOf = bench.now;
    const CommonLogic::SimTime left = bench.now - SimDuration::Hours(1);
    const std::optional<CommonLogic::Flight> flight = CommonLogic::PlanFlight(
      bench.valen, bench.cradle, bench.marrow, left, {CommonLogic::ShipThrustMilliG(CommonLogic::ShipKind::Survey), std::nullopt});
    Assert::IsTrue(flight.has_value());
    const SimTime lands = flight.has_value() ? flight->arrival : bench.now;
    CommonLogic::ShipReport ship{5,     CommonLogic::ShipKind::Survey,  CommonLogic::ShipStatus::Flying, bench.cradle, bench.marrow,
                                 lands, CommonLogic::ShipErrand::Survey};
    ship.departs = left;
    report.fleet = {ship};
    bench.Hear(report, bench.now);
    static_cast<void>(bench.Frame());
    // The next news is when word of the landing can reach the seat: the landing, and the light back (D50).
    const CommonLogic::SeatLink link{bench.Feed().location, bench.marrow, bench.Feed().delayScaleHundredths};
    const SimTime heard = link.Heard(bench.valen, bench.marrow, lands);
    Assert::IsTrue(heard > lands, L"Marrow is light-minutes away");
    const std::wstring when = GameApp::ClockText(heard, bench.now, CommonLogic::RunStartSinceMonday(bench.brief.system));
    Assert::IsTrue(bench.Shows(L"Survey ship at Marrow") && bench.Shows(when), L"The next news, on the planet screen");

    bench.OnTheMap();
    Assert::IsTrue(bench.Shows(L"Survey ship at Marrow"), L"And on the map, where no base is on screen");
    bench.screen.ChooseMark({GameApp::MapMarkKind::Fleet, 5, {}});
    static_cast<void>(bench.Frame());
    static_cast<void>(bench.Frame());
    const auto& tags = bench.screen.Map().Scene().tags;
    const auto tag =
      std::ranges::find_if(tags, [](const GameApp::SceneTag& _tag) { return _tag.mark.has_value() && _tag.name == L"SURVEY SHIP"; });
    Assert::IsTrue(tag != tags.end(), L"The selected ship is tagged");
    const std::wstring line = tag != tags.end() ? tag->line : std::wstring();
    Assert::IsTrue(line.starts_with(L"to Marrow · lands "), line.c_str());
    Assert::IsTrue(line.ends_with(GameApp::ClockText(lands, bench.now, CommonLogic::RunStartSinceMonday(bench.brief.system))),
                   line.c_str());
  }

  // D411: a survey ship in flight is drawn on its course, from where it left to where it lands, as a
  // guard ship's journey is, and brighter once chosen; one docked away from its base keeps its mark
  // there, "docked at Veil", while one docked at its base has none.
  TEST_METHOD(AShipOfYoursIsDrawnOnItsCourseAndWhereItIsDockedAway)
  {
    // Half of 0.30 mm and of 0.42 mm on the tablet: the line ahead of it, and chosen.
    constexpr float AHEAD_PIXELS = 1.5f;
    constexpr float AHEAD_CHOSEN_PIXELS = 2.1f;
    const auto course = [](const SystemBench& _bench, float _radius, float _alpha)
    {
      return std::ranges::count_if(_bench.Drawn().Shapes(),
                                   [&](const NeuronClient::ShapeInstance& _shape)
                                   {
                                     return _shape.kind == NeuronClient::ShapeKind::Segment && std::abs(_shape.radius - _radius) < 1e-3f &&
                                            std::abs(_shape.color[3] - _alpha) < 1e-4f &&
                                            std::hypot(_shape.x1 - _shape.x0, _shape.y1 - _shape.y0) > 8.0f;
                                   });
    };
    const auto shipTag = [](const SystemBench& _bench)
    {
      const auto& tags = _bench.screen.Map().Scene().tags;
      const auto tag =
        std::ranges::find_if(tags, [](const GameApp::SceneTag& _tag) { return _tag.mark.has_value() && _tag.name == L"SURVEY SHIP"; });
      return tag != tags.end() ? std::optional<std::wstring>{tag->line} : std::nullopt;
    };
    const auto bench = [](CommonLogic::ShipStatus _status, bool _away)
    {
      auto made = std::make_unique<SystemBench>(SYSTEM_TABLET);
      CommonLogic::OutpostReport report = GameApp::BaseFixture(GameApp::BaseFixture::Moment::Start).Report();
      report.body = made->cradle;
      report.region = SystemBench::REGION;
      report.outpost = 0;
      report.asOf = made->now;
      const CommonLogic::SimTime left = made->now - SimDuration::Hours(1);
      const std::optional<CommonLogic::Flight> flight = CommonLogic::PlanFlight(
        made->valen, made->cradle, made->veil, left, {CommonLogic::ShipThrustMilliG(CommonLogic::ShipKind::Survey), std::nullopt});
      Assert::IsTrue(flight.has_value() && flight->arrival > made->now, L"an hour into a flight of hours");
      CommonLogic::ShipReport ship{5,
                                   CommonLogic::ShipKind::Survey,
                                   _status,
                                   _away ? made->veil : made->cradle,
                                   made->veil,
                                   flight.has_value() ? std::optional<SimTime>{flight->arrival} : std::nullopt,
                                   CommonLogic::ShipErrand::Survey};
      if (_status == CommonLogic::ShipStatus::Flying)
      {
        ship.departs = left;
      }
      report.fleet = {ship};
      made->Hear(report, made->now);
      made->OnTheMap();
      return made;
    };

    const std::unique_ptr<SystemBench> home = bench(CommonLogic::ShipStatus::Docked, false);
    Assert::IsFalse(shipTag(*home).has_value(), L"docked at its base: the ships strip lists it");
    const auto baseline = course(*home, AHEAD_PIXELS, 0.85f);

    const std::unique_ptr<SystemBench> flying = bench(CommonLogic::ShipStatus::Flying, false);
    Assert::AreEqual(baseline + 1, course(*flying, AHEAD_PIXELS, 0.85f), L"its course, drawn");
    flying->screen.ChooseMark({GameApp::MapMarkKind::Fleet, 5, {}});
    static_cast<void>(flying->Frame());
    static_cast<void>(flying->Frame());
    Assert::AreEqual(baseline, course(*flying, AHEAD_PIXELS, 0.85f), L"chosen, its course is no longer the faint one");
    Assert::IsTrue(course(*flying, AHEAD_CHOSEN_PIXELS, 1.0f) >= 1, L"and is drawn bright");

    const std::unique_ptr<SystemBench> away = bench(CommonLogic::ShipStatus::Docked, true);
    away->screen.ChooseMark({GameApp::MapMarkKind::Fleet, 5, {}});
    static_cast<void>(away->Frame());
    static_cast<void>(away->Frame());
    const std::optional<std::wstring> line = shipTag(*away);
    Assert::IsTrue(line.has_value() && *line == L"docked at Veil", line.value_or(L"no tag").c_str());
    Assert::AreEqual(baseline, course(*away, AHEAD_PIXELS, 0.85f), L"docked: no course");
  }

  // D415: a shadow and a scout away on their trips are the player's ships on their courses, drawn as a
  // flight is, and tagged with what they look at and when they are back: the shadow by its contact's
  // tag on the map, the scout by its target. The shadow is a mark of its own, apart from its guard.
  TEST_METHOD(AShadowAndAScoutAreDrawnOnTheirTripsWithTheirTags)
  {
    const auto course = [](const SystemBench& _bench)
    {
      return std::ranges::count_if(_bench.Drawn().Shapes(),
                                   [&](const NeuronClient::ShapeInstance& _shape)
                                   {
                                     return _shape.kind == NeuronClient::ShapeKind::Segment &&
                                            std::abs(_shape.radius - 1.5f) < 1e-3f && // 0.30 mm wide
                                            std::abs(_shape.color[3] - 0.85f) < 1e-4f &&
                                            std::hypot(_shape.x1 - _shape.x0, _shape.y1 - _shape.y0) > 8.0f;
                                   });
    };
    const auto tagOf = [](SystemBench& _bench, std::uint16_t _force, std::wstring_view _starts)
    {
      _bench.screen.ChooseMark({GameApp::MapMarkKind::OwnForce, _force, {}});
      static_cast<void>(_bench.Frame());
      static_cast<void>(_bench.Frame());
      const auto& tags = _bench.screen.Map().Scene().tags;
      const auto tag =
        std::ranges::find_if(tags, [&](const GameApp::SceneTag& _tag) { return _tag.mark.has_value() && _tag.line.starts_with(_starts); });
      return tag != tags.end() ? tag->line : std::wstring(L"no tag");
    };
    const CommonLogic::ForceId contact{7};
    const auto bench = [&](std::optional<CommonLogic::Trip> _trip)
    {
      auto made = std::make_unique<SystemBench>(SYSTEM_TABLET);
      made->HearScout(contact);
      if (_trip.has_value())
      {
        CommonLogic::ForceReport report;
        report.force = CommonLogic::ForceId{3};
        report.strengthPoints = 1;
        report.body = made->cradle;
        report.trip = _trip;
        made->view.Receive(report, _trip->departure, _trip->departure);
      }
      made->OnTheMap();
      return made;
    };
    const std::unique_ptr<SystemBench> none = bench(std::nullopt);
    const auto baseline = course(*none);
    const SimTime now = none->now;
    const CommonLogic::SimDuration start = CommonLogic::RunStartSinceMonday(none->brief.system);

    // A shadow out an hour, an hour from its pass: towards the contact, as far as 1 g takes it.
    const CommonLogic::Vec2 seen =
      none->valen.BodyPositionAt(none->cradle, now.InSeconds()) + CommonLogic::Vec2{CommonLogic::METERS_PER_AU * 0.5, 0.0};
    const std::optional<CommonLogic::Trip> shadow =
      CommonLogic::PlanTrip(none->valen, CommonLogic::TripKind::Shadow, contact.index, none->cradle, now - SimDuration::Hours(1),
                            now + SimDuration::Hours(1), seen, CommonLogic::MILLI_G_PER_G);
    Assert::IsTrue(shadow.has_value());
    const std::unique_ptr<SystemBench> out = bench(shadow);
    Assert::AreEqual(baseline + 1, course(*out), L"its course out, drawn");
    const std::wstring shadowing = tagOf(*out, 3, L"shadowing ");
    Assert::IsTrue(shadowing == L"shadowing ERRAND · back " + GameApp::ClockText(shadow.value_or(CommonLogic::Trip{}).lands, now, start),
                   shadowing.c_str());

    // A scout of Veil nine hours out, braking for home.
    const std::optional<CommonLogic::Trip> scout =
      CommonLogic::PlanScoutTrip(none->valen, none->cradle, none->veil, now - SimDuration::Hours(9), CommonLogic::MILLI_G_PER_G);
    Assert::IsTrue(scout.has_value() && scout->TurnsForHome() < now && now < scout->lands, L"coming home");
    const std::unique_ptr<SystemBench> home = bench(scout);
    Assert::AreEqual(baseline + 1, course(*home), L"its course home, drawn");
    const std::wstring scouting = tagOf(*home, 3, L"scouting ");
    Assert::IsTrue(scouting == L"scouting Veil · back " + GameApp::ClockText(scout.value_or(CommonLogic::Trip{}).lands, now, start),
                   scouting.c_str());

    // Heard to have rejoined its guard, the shadow is reported at no strength, and is no ship.
    const std::unique_ptr<SystemBench> rejoined = bench(shadow);
    CommonLogic::ForceReport landed;
    landed.force = CommonLogic::ForceId{3};
    landed.body = rejoined->cradle;
    rejoined->view.Receive(landed, now, now);
    rejoined->screen.ChooseMark({GameApp::MapMarkKind::OwnForce, 3, {}});
    static_cast<void>(rejoined->Frame());
    static_cast<void>(rejoined->Frame());
    Assert::AreEqual(baseline, course(*rejoined), L"no course");
    Assert::IsFalse(
      std::ranges::any_of(rejoined->screen.Map().Scene().tags, [](const GameApp::SceneTag& _tag) { return _tag.name == L"FORCE 3"; }),
      L"no mark");
  }

  // C-03, P-03: on a phone, the folded panel's bar gives the count and when the next news is due, and the
  // count alone when nothing is.
  TEST_METHOD(ThePhonesBarGivesTheCountAndTheNextNews)
  {
    // The bar stands under the map in portrait.
    SystemBench bench(SYSTEM_PHONE);
    bench.OnTheMap();
    Assert::IsTrue(bench.ShowsStarting(L"ALL CLEAR   "), L"Nothing due: the count alone");
    Assert::IsFalse(bench.ShowsStarting(L"OPERATIONS · "));
    // A survey ship flying to Marrow: its news is due.
    CommonLogic::OutpostReport report = GameApp::BaseFixture(GameApp::BaseFixture::Moment::Start).Report();
    report.body = bench.cradle;
    report.region = SystemBench::REGION;
    report.outpost = 0;
    report.asOf = bench.now;
    report.fleet = {{5, CommonLogic::ShipKind::Survey, CommonLogic::ShipStatus::Flying, bench.cradle, bench.marrow,
                     bench.now + SimDuration::Hours(20), CommonLogic::ShipErrand::Survey}};
    bench.Hear(report, bench.now);
    static_cast<void>(bench.Frame());
    Assert::IsTrue(bench.ShowsStarting(L"ALL CLEAR · NEXT NEWS "), L"The count, then when the next news is due");
  }

  // C-03, P-03: the charter's expedition, its settler docked at home and the stores short of what its send
  // takes, is an Upcoming card that says what it lacks, and gives no date (D49).
  TEST_METHOD(TheExpeditionSaysWhatItLacks)
  {
    SystemBench bench(SYSTEM_TABLET);
    CommonLogic::OutpostReport report = GameApp::BaseFixture(GameApp::BaseFixture::Moment::Start).Report();
    report.body = bench.cradle;
    report.region = SystemBench::REGION;
    report.outpost = 0;
    report.asOf = bench.now;
    for (const CommonLogic::ResearchItem item : CommonLogic::REACH_RESEARCH)
    {
      report.state.researched[static_cast<std::size_t>(item)] = true;
    }
    const std::int32_t yard = CommonLogic::ShipyardLevelFor(CommonLogic::ShipKind::Settler);
    report.state.levels[static_cast<std::size_t>(CommonLogic::ModuleKind::Shipyard)] = yard;
    report.state.queuedLevels[static_cast<std::size_t>(CommonLogic::ModuleKind::Shipyard)] = yard;
    report.fleet = {{7, CommonLogic::ShipKind::Settler, CommonLogic::ShipStatus::Docked, bench.cradle, bench.cradle, std::nullopt,
                     CommonLogic::ShipErrand::Move}};
    for (CommonLogic::StoreReport& store : report.stores)
    {
      store.amountTenths = store.reserveTenths; // nothing above the reserve
      store.ratePerDayTenths = 0;
    }
    bench.Hear(report, bench.now);
    const std::optional<CommonLogic::ExpeditionShort> expedition = CommonLogic::ExpeditionShortAt(bench.view, bench.valen, bench.now);
    Assert::IsTrue(expedition.has_value() && expedition->materialsTenths > 0 && expedition->propellantTenths > 0);
    static_cast<void>(bench.Frame());
    const std::wstring name = expedition.has_value() ? GameApp::Widen(bench.valen.BodyAt(expedition->to).name) : std::wstring();
    Assert::IsTrue(bench.Shows(name + L" expedition"), name.c_str());
    Assert::IsTrue(bench.ShowsStarting(L"Short ") &&
                     bench.ShowsStarting(L"Short " +
                                         GameApp::UnitsText(expedition.value_or(CommonLogic::ExpeditionShort{}).materialsTenths) +
                                         L" materials and "),
                   L"What it lacks, both goods");

    // Home holds the goods: the card goes.
    for (CommonLogic::StoreReport& store : report.stores)
    {
      store.amountTenths = store.limitTenths;
    }
    bench.Hear(report, bench.now);
    Assert::IsFalse(CommonLogic::ExpeditionShortAt(bench.view, bench.valen, bench.now).has_value());
    static_cast<void>(bench.Frame());
    Assert::IsFalse(bench.Shows(name + L" expedition"));
  }

  // C-05, D265: on a phone, the bar under the map says all clear with the offers open, terse, on one line.
  TEST_METHOD(ThePhonesBarCountsOpenOffersUnderAllClear)
  {
    SystemBench bench(SYSTEM_PHONE);
    CommonLogic::OpportunityReport derelict;
    derelict.opportunity = 3;
    derelict.region = SystemBench::REGION;
    derelict.offer.kind = CommonLogic::OpportunityKind::Derelict;
    derelict.offer.state = CommonLogic::OpportunityState::Open;
    derelict.offer.origin = bench.marrow;
    derelict.offer.offered = bench.now - SimDuration::Hours(1);
    derelict.offer.expires = bench.now + SimDuration::Hours(15);
    bench.Hear(derelict, bench.now);
    bench.OnTheMap();
    Assert::IsTrue(bench.ShowsStarting(L"ALL CLEAR · 1 OFFER   "), L"One offer, and nothing due");
  }

  // C-03, D51: a colony founded in another group first reports by its daily summary, the first after the
  // founding, heard after the light from it; nothing once it has reported, or for a founding at home.
  TEST_METHOD(AColonysFirstReportIsItsFirstSummaryHeard)
  {
    SystemBench bench(SYSTEM_TABLET);
    CommonLogic::OutpostReport report = GameApp::BaseFixture(GameApp::BaseFixture::Moment::Start).Report();
    report.body = bench.cradle;
    report.region = SystemBench::REGION;
    report.outpost = 0;
    report.asOf = bench.now;
    const SimTime founded = bench.now + SimDuration::Hours(30);
    report.fleet = {{7, CommonLogic::ShipKind::Settler, CommonLogic::ShipStatus::Founding, bench.marrow, bench.marrow, founded,
                     CommonLogic::ShipErrand::Found}};
    bench.Hear(report, bench.now);
    const GameApp::SeatFeed feed = bench.Feed();
    Assert::IsTrue(GameApp::FoundedAt(feed, bench.marrow) == founded);
    const SimTime summary = CommonLogic::NextOnTheHour(founded, SimDuration::Hours(CommonLogic::SUMMARY_INTERVAL_HOURS));
    const CommonLogic::SeatLink link{feed.location, bench.marrow, feed.delayScaleHundredths};
    const std::optional<SimTime> first = GameApp::FirstReportAt(feed, bench.marrow);
    Assert::IsTrue(first == link.Heard(bench.valen, bench.marrow, summary));
    Assert::IsTrue(first.has_value() && *first > summary, L"Marrow is light-minutes away");
    Assert::IsFalse(GameApp::FirstReportAt(feed, bench.veil).has_value(), L"Veil is in the home group");

    static_cast<void>(bench.Frame());
    Assert::IsTrue(bench.Shows(L"Marrow's first report") || bench.ShowsStarting(L"Marrow's first report"), L"The next news");

    CommonLogic::OutpostReport colony = report;
    colony.body = bench.marrow;
    colony.region = CommonLogic::PlaceId{3};
    colony.outpost = 1;
    colony.fleet.clear();
    bench.Hear(colony, bench.now);
    Assert::IsFalse(GameApp::FirstReportAt(bench.Feed(), bench.marrow).has_value(), L"Heard: no first report to wait for");
  }

  TEST_METHOD(ASettlerToldToFoundWhereItIsDockedCountsFromTheOrder)
  {
    // D447: the first send flew to Marrow and its founding was prevented, so no first report is on its way. Told
    // again there, the settler founds from when that order lands, with no flight before it.
    SystemBench bench(SYSTEM_TABLET);
    CommonLogic::OutpostReport report = GameApp::BaseFixture(GameApp::BaseFixture::Moment::Start).Report();
    report.body = bench.cradle;
    report.region = SystemBench::REGION;
    report.outpost = 0;
    report.fleet = {{7, CommonLogic::ShipKind::Settler, CommonLogic::ShipStatus::Docked, bench.marrow, bench.marrow, std::nullopt,
                     CommonLogic::ShipErrand::Move}};
    CommonLogic::Order order;
    order.id = 900;
    order.kind = CommonLogic::OrderKind::SendShip;
    order.errand = CommonLogic::ShipErrand::Found;
    order.ship = 7;
    order.site = bench.marrow;
    CommonLogic::OrderMoments drafted;
    drafted.lands = bench.now;
    bench.view.Record(order, drafted);
    Assert::IsTrue(GameApp::FoundedAt(bench.Feed(), bench.marrow).has_value(), L"Sent, and not yet seen prevented");

    bench.now = bench.now + SimDuration::Days(3);
    report.asOf = bench.now;
    bench.Hear(report, bench.now);
    Assert::IsFalse(GameApp::FoundedAt(bench.Feed(), bench.marrow).has_value(), L"Docked there: nothing is on its way");

    order.id = 901;
    drafted.lands = bench.now;
    bench.view.Record(order, drafted);
    Assert::IsTrue(GameApp::FoundedAt(bench.Feed(), bench.marrow) == bench.now + SimDuration::Days(CommonLogic::FOUND_BUILD_DAYS));
  }

  TEST_METHOD(AColonyFadesByHowLateItsReportIs)
  {
    // D250, ADR-009: a colony on Marrow is drawn in full colour while its report is on time, faded to a
    // far place's look once the next is a day overdue, and in full colour again when one is heard. The
    // fade follows the reports the seat holds, and nothing else: the bench has no truth to read.
    SystemBench bench(SYSTEM_TABLET);
    CommonLogic::OutpostReport colony = GameApp::BaseFixture(GameApp::BaseFixture::Moment::Start).Report();
    colony.body = bench.marrow;
    colony.region = CommonLogic::PlaceId{3};
    colony.outpost = 1;
    colony.asOf = bench.now;
    bench.Hear(colony, bench.now);
    bench.OnTheMap();
    const CommonLogic::GroupId marrows = bench.valen.BodyAt(bench.marrow).group;
    const CommonLogic::GroupId tessalys = bench.valen.BodyAt(bench.valen.FindBody("Tessaly Reach").value_or(CommonLogic::BodyId{})).group;
    Assert::AreEqual(0.0f, bench.screen.Map().GroupFade(bench.valen.BodyAt(bench.cradle).group), L"The home group is live");
    Assert::AreEqual(0.0f, bench.screen.Map().GroupFade(marrows), L"On time");
    Assert::AreEqual(1.0f, bench.screen.Map().GroupFade(tessalys), L"A far group with no colony");

    bench.now = bench.now + SimDuration::Hours(CommonLogic::SUMMARY_INTERVAL_HOURS) + SimDuration::Hours(1);
    static_cast<void>(bench.Frame());
    const float late = bench.screen.Map().GroupFade(marrows);
    Assert::IsTrue(late > 0.0f && late < 1.0f, L"An hour overdue, less the light: fading");
    bench.now = bench.now + SimDuration::Hours(CommonLogic::SUMMARY_INTERVAL_HOURS);
    static_cast<void>(bench.Frame());
    Assert::AreEqual(1.0f, bench.screen.Map().GroupFade(marrows), L"A day overdue: a far place's look");

    colony.asOf = bench.now - SimDuration::Minutes(10);
    bench.Hear(colony, bench.now);
    static_cast<void>(bench.Frame());
    Assert::AreEqual(0.0f, bench.screen.Map().GroupFade(marrows), L"Heard again");
  }

  /// A colony on Marrow, the far base of B (D143), as its governor last reported it.
  static void HearColony(SystemBench& _bench)
  {
    CommonLogic::OutpostReport colony = GameApp::BaseFixture(GameApp::BaseFixture::Moment::Start).Report();
    colony.body = _bench.marrow;
    colony.region = CommonLogic::PlaceId{3};
    colony.outpost = 1;
    colony.asOf = _bench.now;
    _bench.Hear(colony, _bench.now);
  }

  TEST_METHOD(AFarColonyHeldOpensOnTheMapAtBandN)
  {
    // D91, D249, ADR-067, Game/System-Map.md 2.19's band N: with a colony held on Marrow, the first frame is the map,
    // not the home base. Marrow is on it, and Cradle is drawn inside Hollin's target, whose tag carries
    // the seat. The Outpost tab still goes to the home base.
    for (const NeuronClient::Size viewport : {SYSTEM_PHONE, SYSTEM_TABLET})
    {
      SystemBench bench(viewport);
      HearColony(bench);
      static_cast<void>(bench.Settle());
      Assert::IsTrue(bench.screen.Zoom().Stage() == ZoomStage::Map, L"The first frame is the map");
      Assert::IsTrue(bench.screen.Tab() == GameApp::SystemTab::SystemMap);
      Assert::IsTrue(bench.screen.Map().HoldsFarBase(bench.valen));
      Assert::IsTrue(bench.screen.Map().Opening().has_value(), L"The composition was worked out");
      const GameApp::SceneDisc* marrow = DiscOf(bench, bench.marrow);
      Assert::IsTrue(marrow != nullptr && marrow->depth > 0.0, L"Marrow is in view");
      Assert::IsTrue(Huddled(bench, bench.cradle), L"Cradle is inside Hollin's target");
      const auto& tags = bench.screen.Map().Scene().tags;
      Assert::IsTrue(std::ranges::any_of(tags, [](const GameApp::SceneTag& _tag) { return _tag.name.starts_with(L"MARROW"); }),
                     L"Marrow is tagged");
      Assert::IsTrue(std::ranges::any_of(tags, [](const GameApp::SceneTag& _tag)
                                         { return _tag.name.starts_with(L"HOLLIN") && _tag.name.find(L"YOU") != std::wstring::npos; }),
                     L"Hollin's tag carries the seat");

      static_cast<void>(bench.Tap(L"Outpost"));
      static_cast<void>(bench.Wait(GameApp::HANDOFF_MILLISECONDS));
      Assert::IsTrue(bench.screen.Zoom().Stage() == ZoomStage::Outpost);
      Assert::IsTrue(bench.screen.Zoom().Subject() == bench.cradle, L"The Outpost tab goes to the home base");
    }
  }

  // D429: a base the seat only hears from says how old its last report is, and a job that must be over by now
  // is not told as time left.
  TEST_METHOD(AFarColonysScreenSaysHowOldItsReportIs)
  {
    SystemBench bench(SYSTEM_TABLET);
    // As its governor sent it, heard by light five hours later, and a day after that.
    CommonLogic::OutpostReport colony = GameApp::BaseFixture(GameApp::BaseFixture::Moment::Start).Report();
    colony.body = bench.marrow;
    colony.region = CommonLogic::PlaceId{3};
    colony.outpost = 1;
    colony.asOf = bench.now;
    bench.Hear(colony, bench.now + SimDuration::Hours(5));
    bench.now = bench.now + SimDuration::Hours(30);
    static_cast<void>(bench.Settle());
    bench.screen.ChooseBody(bench.marrow);
    static_cast<void>(bench.Frame());
    static_cast<void>(bench.Tap(L"View base ↗"));
    static_cast<void>(bench.Wait(GameApp::HANDOFF_MILLISECONDS));
    Assert::IsTrue(bench.screen.Zoom().Subject() == bench.marrow);
    Assert::IsTrue(bench.Shows(L"Last report") && bench.Shows(L"1 day 6 h old"));
  }

  TEST_METHOD(AProjectRequestOpensOnItsColonysScreenAndAltersThePlan)
  {
    // SB.9, ADR-069: a colony's project request, tapped on the rail, glides to the colony's planet screen
    // and opens there, where Alter opens the plan sheet. Cradle's screen opens nothing.
    SystemBench bench(SYSTEM_TABLET);
    HearColony(bench);
    CommonLogic::RequestReport request;
    request.request = 0;
    request.about.kind = CommonLogic::RequestKind::Project;
    request.about.region = CommonLogic::PlaceId{3};
    request.about.drafted = bench.now - CommonLogic::SimDuration::Hours(2);
    request.about.heard = bench.now - CommonLogic::SimDuration::Hours(1);
    request.about.module = CommonLogic::ModuleKind::Depot;
    request.about.level = 2;
    request.body = bench.marrow;
    bench.Hear(request, request.about.heard);
    static_cast<void>(bench.Settle());
    const std::vector<GameApp::RailItem> items = GameApp::RequestRailItems(bench.Feed(), bench.Feed().startSinceMonday);
    Assert::AreEqual(std::size_t{1}, items.size());
    bench.screen.Jump(items[0].jump);
    static_cast<void>(bench.Frame());
    static_cast<void>(bench.Wait(GameApp::HANDOFF_MILLISECONDS));
    static_cast<void>(bench.Frame());
    Assert::IsTrue(bench.screen.Zoom().Stage() == ZoomStage::Outpost && bench.screen.Zoom().Subject() == bench.marrow);
    const GameApp::BaseScreen* marrow = bench.screen.PlanetScreen(bench.marrow);
    const GameApp::BaseScreen* cradle = bench.screen.PlanetScreen(bench.cradle);
    if (marrow == nullptr || cradle == nullptr)
    {
      Assert::Fail(L"A base has no planet screen.");
      return;
    }
    Assert::IsTrue(marrow->Requesting() == 0u);
    Assert::IsFalse(cradle->Requesting().has_value());
    static_cast<void>(bench.Tap(L"Alter"));
    Assert::IsTrue(marrow->PlanOpen() && !marrow->Requesting().has_value());
    Assert::IsTrue(marrow->PlanEdit().project == CommonLogic::ModuleKind::Depot && marrow->PlanEdit().projectLevel == 2);
  }

  TEST_METHOD(BandNIsWiderThanTheHomeGroupsView)
  {
    // ADR-067: band N keeps D203's turn, and is wider than A's opening by as much as Marrow needs.
    SystemBench one(SYSTEM_TABLET);
    one.OnTheMap();
    SystemBench held(SYSTEM_TABLET);
    HearColony(held);
    static_cast<void>(held.Settle());
    const GameApp::MapPose a = one.screen.Map().Opening().value_or(GameApp::MapPose{});
    const GameApp::MapPose n = held.screen.Map().Opening().value_or(GameApp::MapPose{});
    Assert::IsFalse(one.screen.Map().HoldsFarBase(one.valen));
    Assert::IsTrue(n.logScale > a.logScale + 1.0, L"Band N is at least e times wider");
    Assert::AreEqual(a.turnRadians, n.turnRadians, 1e-9, L"D203's turn");
    Assert::AreEqual(a.tiltRadians, n.tiltRadians, 1e-9);
  }

  TEST_METHOD(AFarBasesViewBaseGlidesOntoIt)
  {
    // D177 beyond the home group: a held far colony's card offers "View base", which glides onto its
    // planet screen as onto the home base's.
    SystemBench bench(SYSTEM_TABLET);
    HearColony(bench);
    static_cast<void>(bench.Settle());
    bench.screen.ChooseBody(bench.marrow);
    static_cast<void>(bench.Frame());
    Assert::IsTrue(bench.screen.ShownCard().has_value() && bench.screen.ShownCard()->hasBase, L"Marrow's card has its base");
    static_cast<void>(bench.Tap(L"View base ↗"));
    Assert::IsTrue(bench.screen.Zoom().Stage() == ZoomStage::Entering);
    static_cast<void>(bench.Wait(GameApp::HANDOFF_MILLISECONDS));
    Assert::IsTrue(bench.screen.Zoom().Stage() == ZoomStage::Outpost);
    Assert::IsTrue(bench.screen.Zoom().Subject() == bench.marrow);
  }

  TEST_METHOD(TheScoutIsTaggedFirst)
  {
    // Game/System-Map.md 2.19, the one order and M44: a contact with a decision open is pointed at first while off
    // the view and tagged in words and times on it, and Hollin's cluster tag carries it. A raid's words are
    // C-06's: "inbound for Cradle" and the hour it could reach it.
    constexpr CommonLogic::ForceId SCOUT{9};
    SystemBench bench(SYSTEM_TABLET);
    bench.HearScout(SCOUT);
    bench.OnTheMap();
    const auto tagOf = [&]
    {
      return std::ranges::find_if(bench.screen.Map().Scene().tags, [](const GameApp::SceneTag& _tag)
                                  { return _tag.mark.has_value() && _tag.line.starts_with(L"inbound for Cradle · "); });
    };
    const std::vector<GameApp::MapMark> pointed = bench.screen.Map().EdgeMarks();
    Assert::IsTrue(tagOf() != bench.screen.Map().Scene().tags.end() ||
                     (!pointed.empty() && pointed.front().kind == GameApp::MapMarkKind::Track && pointed.front().index == SCOUT.index),
                   L"At the first visit, tagged or the first pointer");
    bench.Widest();
    Assert::IsTrue(tagOf() != bench.screen.Map().Scene().tags.end(), L"At the widest, its tag is placed");
    Assert::IsTrue(std::ranges::any_of(bench.screen.Map().Scene().tags, [](const GameApp::SceneTag& _tag)
                                       { return _tag.name.starts_with(L"HOLLIN") && _tag.name.ends_with(L"· 1 contact"); }),
                   L"Hollin's cluster tag names the contact with a decision open");
  }

  TEST_METHOD(TheClusterTagCarriesTheSeat)
  {
    // Game/System-Map.md 2.19, M43, M44 and D236: at the widest, Cradle inside Hollin's target, the seat docked
    // there is still on the map: "HOLLIN · YOU".
    SystemBench bench(SYSTEM_DESKTOP);
    bench.OnTheMap();
    bench.Widest();
    Assert::IsTrue(Tagged(bench, L"HOLLIN · YOU"));
  }

  TEST_METHOD(AnUnsurveyedHomeBodyIsLive)
  {
    // Game/System-Map.md 2.19, M44 and D81: a body of the home group no survey has reached is seen live.
    SystemBench bench(SYSTEM_TABLET);
    bench.OnTheMap();
    Assert::IsTrue(bench.Shows(L"Live · not surveyed"));
    Assert::IsFalse(bench.Shows(L"No report yet"));
  }

  TEST_METHOD(PageDownStepsThroughTheOrder)
  {
    // Game/System-Map.md 2.19, M50: the contacts with a decision open, the own ships in flight, the seat's place,
    // then the bodies by light from the seat; PageUp steps back.
    {
      SystemBench bench(SYSTEM_TABLET);
      bench.OnTheMap();
      bench.Press(NeuronClient::Key::PageDown);
      Assert::IsTrue(bench.screen.Map().SelectedBody() == bench.cradle, L"The seat's place first, with nothing needing the player");
      bench.Press(NeuronClient::Key::PageDown);
      const CommonLogic::Vec2 seat = bench.valen.BodyPositionAt(bench.cradle, bench.now.InSeconds());
      std::optional<BodyId> nearest;
      double least = std::numeric_limits<double>::max();
      for (std::size_t each = 0; each < bench.valen.BodyCount(); ++each)
      {
        const auto index = static_cast<std::uint16_t>(each);
        const double meters = CommonLogic::Distance(seat, bench.valen.BodyPositionAt(BodyId{index}, bench.now.InSeconds()));
        if (BodyId{index} != bench.cradle && meters < least)
        {
          least = meters;
          nearest = BodyId{index};
        }
      }
      Assert::IsTrue(bench.screen.Map().SelectedBody() == nearest, L"Then the body nearest by light");
      Assert::IsTrue(bench.screen.ShownCard().has_value() && bench.screen.ShownCard()->body == nearest, L"Its card opens");
      bench.Press(NeuronClient::Key::PageUp);
      Assert::IsTrue(bench.screen.Map().SelectedBody() == bench.cradle, L"PageUp steps back");
    }
    {
      constexpr CommonLogic::ForceId SCOUT{9};
      SystemBench bench(SYSTEM_TABLET);
      bench.HearScout(SCOUT);
      bench.OnTheMap();
      bench.Press(NeuronClient::Key::PageDown);
      const std::optional<GameApp::MapMark> selected = bench.screen.Map().Selected();
      Assert::IsTrue(selected.has_value() && selected->kind == GameApp::MapMarkKind::Track && selected->index == SCOUT.index,
                     L"What needs the player comes first");
    }
  }

  TEST_METHOD(TheSelectionAndTheHomeBaseArePointedAtFirst)
  {
    // Game/System-Map.md 2.19, M50: off the view, the selection and the home base each get a pointer, before the
    // far places.
    SystemBench bench(SYSTEM_TABLET);
    bench.OnTheMap();
    const GameApp::SceneDisc* veil = DiscOf(bench, bench.veil);
    Assert::IsTrue(veil != nullptr);
    static_cast<void>(bench.TapAt(InWindow(bench, *veil)));
    Assert::IsTrue(bench.screen.Map().SelectedBody() == bench.veil);
    for (int press = 0; press < 40; ++press)
    {
      bench.Press(NeuronClient::Key::Down);
    }
    const std::vector<GameApp::MapMark> pointed = bench.screen.Map().EdgeMarks();
    Assert::IsTrue(pointed.size() >= 2);
    Assert::IsTrue(pointed.size() >= 2 && pointed[0].kind == GameApp::MapMarkKind::Body && pointed[0].index == bench.veil.index,
                   L"The selection first");
    Assert::IsTrue(pointed.size() >= 2 && pointed[1].kind == GameApp::MapMarkKind::Body && pointed[1].index == bench.cradle.index,
                   L"Then the home base");
  }
};

TEST_CLASS(TraderMarkTests)
{
public:
  TEST_METHOD(OnlyAContactNamedAsTheTradersIsATrader)
  {
    constexpr CommonLogic::ForceId TRADER{4};
    constexpr CommonLogic::ForceId RAIDER{5};
    constexpr CommonLogic::ForceId UNKNOWN{6};
    SystemBench bench(SYSTEM_TABLET);
    bench.Hear(CommonLogic::Identification{TRADER, CommonLogic::TRADER_EMPIRE, CommonLogic::TRADER_SHIP_STRENGTH_POINTS, bench.now},
               bench.now);
    bench.Hear(CommonLogic::Identification{RAIDER, CommonLogic::EmpireId{1}, 1, bench.now}, bench.now);
    Assert::IsTrue(GameApp::IsTrader(bench.view, TRADER));
    Assert::IsFalse(GameApp::IsTrader(bench.view, RAIDER));
    Assert::IsFalse(GameApp::IsTrader(bench.view, UNKNOWN));
  }
};

} // namespace GameAppTests
