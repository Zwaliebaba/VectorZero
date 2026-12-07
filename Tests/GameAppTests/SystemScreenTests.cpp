#include "pch.h"

#include "BaseFixture.h"
#include "BaseModel.h"
#include "BaseScreen.h"
#include "BodySheet.h"
#include "DrawList.h"
#include "Framing.h"
#include "Input.h"
#include "MapMarks.h"
#include "Message.h"
#include "OutpostReport.h"
#include "PlaceView.h"
#include "Report.h"
#include "SeatBrief.h"
#include "SeatFeed.h"
#include "ShipKind.h"
#include "SimTime.h"
#include "StarSystem.h"
#include "SystemScreen.h"
#include "SystemZoom.h"
#include "Tuning.h"
#include "Ui.h"

#include <algorithm>
#include <cmath>
#include <cstdint>
#include <optional>
#include <stdexcept>
#include <string>
#include <string_view>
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

constexpr double PIXELS_PER_MILLIMETER = 10.0;
constexpr NeuronClient::Size SYSTEM_PHONE = {700.0f, 1'500.0f};
constexpr NeuronClient::Size SYSTEM_TABLET = {2'750.0f, 1'830.0f};

/// Stands in for DirectWrite: every character is half an em wide and a line is 1.2 em tall.
[[nodiscard]] NeuronClient::Size HalfEmMeasure(std::wstring_view _text, const NeuronClient::TextStyle& _style, float _maxWidth)
{
  const float width = static_cast<float>(_text.size()) * _style.emPixels * 0.5f;
  const float lines = _style.singleLine ? 1.0f : std::max(1.0f, std::ceil(width / std::max(1.0f, _maxWidth)));
  return {std::min(width, _maxWidth), lines * _style.emPixels * 1.2f};
}

/// A first week's seat at Cradle, with D94's base there as the fixture reports it, and, when asked, a
/// second base on Veil: what the system screen reads, as the client hands it over.
class SystemBench
{
public:
  explicit SystemBench(NeuronClient::Size _viewport, bool _baseOnVeil = false)
    : valen(CommonLogic::MakeSystem(CommonLogic::SystemKind::Valen)),
      cradle(valen.FindBody("Cradle").value_or(BodyId{})),
      veil(valen.FindBody("Veil").value_or(BodyId{})),
      marrow(valen.FindBody("Marrow").value_or(BodyId{})),
      m_ui(HalfEmMeasure),
      m_viewport(_viewport)
  {
    brief.system = CommonLogic::SystemKind::Valen;
    CommonLogic::BriefRegion region;
    region.region = REGION;
    region.name = "Cradle";
    region.governor = cradle;
    region.settlements = {{cradle, CommonLogic::SettlementKind::Home}};
    brief.regions = {region};

    const GameApp::BaseFixture fixture(GameApp::BaseFixture::Moment::Start);
    CommonLogic::OutpostReport report = fixture.Report();
    report.body = cradle;
    report.region = REGION;
    report.outpost = 0;
    now = report.asOf + SimDuration::Minutes(1);
    Hear(report, report.asOf);
    if (_baseOnVeil)
    {
      report.body = veil;
      report.outpost = 1;
      Hear(report, report.asOf);
    }
  }

  template <class Payload> void Hear(const Payload& _payload, SimTime _received)
  {
    CommonLogic::Message message;
    message.recipient = SEAT;
    message.payload = _payload;
    view.Receive(message, _received);
  }

  [[nodiscard]] GameApp::SeatFeed Feed() const
  {
    GameApp::SeatFeed feed;
    feed.view = &view;
    feed.brief = &brief;
    feed.system = &valen;
    feed.now = now;
    feed.location = {cradle, std::nullopt};
    return feed;
  }

  GameApp::SystemScreenResult Frame(const std::vector<NeuronClient::InputEvent>& _input = {})
  {
    m_draw.Clear();
    m_ui.Begin({m_viewport, {PIXELS_PER_MILLIMETER, true}, _input}, m_draw);
    const GameApp::SystemScreenResult result = screen.Show(m_ui, m_ui.Bounds(), Feed(), GameApp::SeatOrders{}, wallMilliseconds);
    m_ui.End();
    return result;
  }

  /// The wall clock moves on by _milliseconds, and a frame is drawn at it.
  GameApp::SystemScreenResult Wait(std::int64_t _milliseconds)
  {
    wallMilliseconds += _milliseconds;
    return Frame();
  }

  /// A tap on what was drawn with exactly _text in the last frame, and the frame after it.
  GameApp::SystemScreenResult Tap(std::wstring_view _text)
  {
    for (const NeuronClient::TextItem& item : m_draw.Texts())
    {
      if (item.text == _text)
      {
        NeuronClient::InputEvent tap;
        tap.kind = NeuronClient::InputKind::Tap;
        tap.position = item.bounds.Center();
        const GameApp::SystemScreenResult result = Frame({tap});
        static_cast<void>(Frame());
        return result;
      }
    }
    throw std::logic_error("Nothing with that text was drawn.");
  }

  /// Two fingers that close to _share of how far apart they started, in one step.
  void Pinch(float _share)
  {
    NeuronClient::InputEvent press;
    press.kind = NeuronClient::InputKind::Press;
    press.position = {m_viewport.width * 0.5f, m_viewport.height * 0.5f};
    NeuronClient::InputEvent pinch;
    pinch.kind = NeuronClient::InputKind::Pinch;
    pinch.position = press.position;
    pinch.pinchScale = _share;
    static_cast<void>(Frame({press, pinch}));
  }

  [[nodiscard]] bool Shows(std::wstring_view _text) const
  {
    return std::ranges::any_of(m_draw.Texts(), [_text](const NeuronClient::TextItem& _item) { return _item.text == _text; });
  }

  static constexpr CommonLogic::PlaceId REGION{0};
  static constexpr CommonLogic::PlaceId SEAT{1};

  CommonLogic::StarSystem valen;
  BodyId cradle;
  BodyId veil;
  BodyId marrow;
  CommonLogic::SeatBrief brief;
  CommonLogic::PlaceView view;
  SimTime now;
  GameApp::SystemScreen screen;
  std::int64_t wallMilliseconds = 1'000'000;

private:
  NeuronClient::Ui m_ui;
  NeuronClient::DrawList m_draw;
  NeuronClient::Size m_viewport;
};

constexpr BodyId FIRST{0};
constexpr BodyId SECOND{1};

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
    Assert::IsTrue(zoom.Stage() == ZoomStage::Planet);
    Assert::IsTrue(zoom.Subject() == FIRST);
    Assert::IsFalse(zoom.ShowsMap());
    Assert::AreEqual(1.0, zoom.Closeness(0));
  }

  TEST_METHOD(MapThenZoomThenPlanetThenBack)
  {
    SystemZoom zoom;
    Assert::IsTrue(zoom.ZoomInto(FIRST, true, 0));
    Assert::IsTrue(zoom.Stage() == ZoomStage::ZoomingIn);
    zoom.Tick(GameApp::ZOOM_MILLISECONDS - 1);
    Assert::IsTrue(zoom.Stage() == ZoomStage::ZoomingIn);
    Assert::IsTrue(zoom.RemainingMilliseconds(GameApp::ZOOM_MILLISECONDS - 1) == 1);
    zoom.Tick(GameApp::ZOOM_MILLISECONDS);
    Assert::IsTrue(zoom.Stage() == ZoomStage::Planet);

    Assert::IsTrue(zoom.ZoomOut(1'000));
    Assert::IsTrue(zoom.Stage() == ZoomStage::ZoomingOut);
    Assert::IsTrue(zoom.Subject() == FIRST);
    zoom.Tick(1'000 + GameApp::ZOOM_MILLISECONDS);
    Assert::IsTrue(zoom.Stage() == ZoomStage::Map);
    Assert::IsFalse(zoom.Subject().has_value());
    Assert::IsFalse(zoom.ZoomOut(2'000), L"The map has nowhere to zoom out to");
  }

  TEST_METHOD(ABodyWithoutABaseEndsInItsSheet)
  {
    SystemZoom zoom;
    Assert::IsTrue(zoom.ZoomInto(SECOND, false, 0));
    zoom.Tick(GameApp::ZOOM_MILLISECONDS);
    Assert::IsTrue(zoom.Stage() == ZoomStage::Body);
    Assert::IsTrue(zoom.ShowsMap());
    // From one body to another, with no stop at the map.
    Assert::IsTrue(zoom.ZoomInto(FIRST, true, 1'000));
    zoom.Tick(1'000 + GameApp::ZOOM_MILLISECONDS);
    Assert::IsTrue(zoom.Stage() == ZoomStage::Planet);
    Assert::IsTrue(zoom.Subject() == FIRST);
  }

  TEST_METHOD(AGlideTakesNoOtherUntilItEnds)
  {
    SystemZoom zoom;
    Assert::IsTrue(zoom.ZoomInto(FIRST, true, 0));
    Assert::IsFalse(zoom.ZoomInto(SECOND, false, 10));
    Assert::IsFalse(zoom.ZoomOut(10));
    Assert::IsTrue(zoom.Subject() == FIRST);
    zoom.Tick(GameApp::ZOOM_MILLISECONDS);
    Assert::IsFalse(zoom.ZoomInto(FIRST, true, GameApp::ZOOM_MILLISECONDS), L"The zoom is already on it");
  }

  TEST_METHOD(TheGlideEasesAndTheViewNarrowsSteadily)
  {
    SystemZoom zoom;
    static_cast<void>(zoom.ZoomInto(FIRST, true, 0));
    double last = -1.0;
    for (std::int64_t step = 0; step <= GameApp::ZOOM_MILLISECONDS; step += GameApp::ZOOM_MILLISECONDS / 10)
    {
      const double closeness = zoom.Closeness(step);
      Assert::IsTrue(closeness >= last);
      last = closeness;
    }
    Assert::AreEqual(0.0, zoom.Closeness(0));
    Assert::AreEqual(0.5, zoom.Closeness(GameApp::ZOOM_MILLISECONDS / 2), 1e-9);
    Assert::AreEqual(1.0, zoom.Closeness(GameApp::ZOOM_MILLISECONDS));

    // The width halves its log at half way, and the centre comes to the body as the width does.
    const GameApp::Framing from{{1.0e9, 0.0}, 1.0e10};
    const GameApp::Framing to{{0.0, 0.0}, 1.0e6};
    const GameApp::Framing half = GameApp::ViewBetween(from, to, 0.5);
    Assert::AreEqual(1.0e8, half.widthMeters, 1.0);
    Assert::IsTrue(half.center.x > 0.0 && half.center.x < from.center.x * 0.02);
    const GameApp::Framing start = GameApp::ViewBetween(from, to, 0.0);
    const GameApp::Framing end = GameApp::ViewBetween(from, to, 1.0);
    Assert::AreEqual(from.widthMeters, start.widthMeters, 1.0);
    Assert::AreEqual(from.center.x, start.center.x, 1.0);
    Assert::AreEqual(to.widthMeters, end.widthMeters, 1e-3);
    Assert::AreEqual(0.0, end.center.x, 1e-3);
  }
};

// The system screen (SA.8, ADR-037): the home group's map, a planet screen per outpost, the rail
// across both and the zoom between them.
TEST_CLASS(SystemScreenTests)
{
public:
  TEST_METHOD(ItOpensOnTheHomeBaseAndSystemGoesOutToTheMap)
  {
    for (const NeuronClient::Size viewport : {SYSTEM_PHONE, SYSTEM_TABLET})
    {
      SystemBench bench(viewport);
      static_cast<void>(bench.Frame());
      Assert::IsTrue(bench.screen.Zoom().Stage() == ZoomStage::Planet);
      Assert::IsTrue(bench.screen.Zoom().Subject() == bench.cradle);
      Assert::IsTrue(bench.Shows(L"Cradle"));
      Assert::IsTrue(bench.Shows(L"Three free sites: what to build next?"), L"The planet screen has the rail");
      const GameApp::BaseScreen* home = bench.screen.PlanetScreen(bench.cradle);
      Assert::IsTrue(home != nullptr && home->Layout().system.has_value());

      static_cast<void>(bench.Tap(L"System"));
      Assert::IsTrue(bench.screen.Zoom().Stage() == ZoomStage::ZoomingOut);
      const GameApp::SystemScreenResult gliding = bench.Wait(GameApp::ZOOM_MILLISECONDS / 2);
      Assert::IsTrue(gliding.redrawAfterWallMilliseconds.has_value(), L"A glide asks for its next frame");
      const GameApp::SystemScreenResult out = bench.Wait(GameApp::ZOOM_MILLISECONDS);
      Assert::IsTrue(bench.screen.Zoom().Stage() == ZoomStage::Map);
      Assert::IsFalse(out.redrawAfterWallMilliseconds.has_value());

      // In stage A the map is the home group's, and the rail stays on it.
      Assert::IsTrue(bench.screen.Map().Confined() == bench.valen.BodyAt(bench.cradle).group);
      Assert::IsTrue(bench.Shows(L"Three free sites: what to build next?"));
      Assert::IsTrue(bench.Shows(L"Veil"));
      Assert::IsFalse(bench.Shows(L"Marrow"), L"A body outside the home group is not on the map");
    }
  }

  TEST_METHOD(APinchOutPastTheBasesWidestGoesToTheMap)
  {
    SystemBench bench(SYSTEM_TABLET);
    static_cast<void>(bench.Frame());
    bench.Pinch(0.9f);
    Assert::IsTrue(bench.screen.Zoom().Stage() == ZoomStage::Planet, L"A small pinch is not past the base's widest");
    bench.Pinch(0.6f);
    Assert::IsTrue(bench.screen.Zoom().Stage() == ZoomStage::ZoomingOut);
  }

  TEST_METHOD(TappingABaseGlidesOntoItsPlanetScreen)
  {
    SystemBench bench(SYSTEM_TABLET);
    static_cast<void>(bench.Frame());
    static_cast<void>(bench.Tap(L"System"));
    static_cast<void>(bench.Wait(GameApp::ZOOM_MILLISECONDS));
    bench.screen.ChooseBody(bench.cradle);
    static_cast<void>(bench.Frame());
    Assert::IsTrue(bench.screen.Zoom().Stage() == ZoomStage::ZoomingIn);
    static_cast<void>(bench.Wait(GameApp::ZOOM_MILLISECONDS));
    Assert::IsTrue(bench.screen.Zoom().Stage() == ZoomStage::Planet);
    Assert::IsTrue(bench.screen.Zoom().Subject() == bench.cradle);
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

    // Veil's rail items are on Cradle's rail, under Veil's name.
    Assert::IsTrue(bench.Shows(L"Veil · Three free sites: what to build next?"));

    bench.screen.ChooseBody(bench.veil);
    static_cast<void>(bench.Frame());
    static_cast<void>(bench.Wait(GameApp::ZOOM_MILLISECONDS));
    Assert::IsTrue(bench.screen.Zoom().Stage() == ZoomStage::Planet);
    Assert::IsTrue(bench.screen.Zoom().Subject() == bench.veil);
    Assert::IsTrue(bench.Shows(L"Base · Hollin"));
  }

  TEST_METHOD(ARailCardLandsOnItsOutpostsScreen)
  {
    SystemBench bench(SYSTEM_TABLET, true);
    static_cast<void>(bench.Frame());
    // From Cradle's screen, a card of Veil's site: the screen glides to Veil and opens the site there.
    bench.screen.Jump({GameApp::RailJump::Kind::Site, 3, bench.veil});
    static_cast<void>(bench.Frame());
    Assert::IsTrue(bench.screen.Zoom().Stage() == ZoomStage::ZoomingIn);
    Assert::IsFalse(bench.screen.PlanetScreen(bench.veil)->SheetSite().has_value());
    static_cast<void>(bench.Wait(GameApp::ZOOM_MILLISECONDS));
    static_cast<void>(bench.Frame());
    Assert::IsTrue(bench.screen.Zoom().Subject() == bench.veil);
    Assert::IsTrue(bench.screen.PlanetScreen(bench.veil)->SheetSite() == 3u);
    Assert::IsFalse(bench.screen.PlanetScreen(bench.cradle)->SheetSite().has_value());

    // A card of the screen's own outpost opens there at once, with no glide.
    bench.screen.Jump({GameApp::RailJump::Kind::Site, 4, std::nullopt});
    static_cast<void>(bench.Frame());
    Assert::IsTrue(bench.screen.Zoom().Stage() == ZoomStage::Planet);
    Assert::IsTrue(bench.screen.PlanetScreen(bench.veil)->SheetSite() == 4u);
  }

  TEST_METHOD(ABodyWithoutABaseOpensItsSheetAndCloseGoesBack)
  {
    for (const NeuronClient::Size viewport : {SYSTEM_PHONE, SYSTEM_TABLET})
    {
      SystemBench bench(viewport);
      static_cast<void>(bench.Frame());
      bench.screen.ChooseBody(bench.veil);
      static_cast<void>(bench.Frame());
      static_cast<void>(bench.Wait(GameApp::ZOOM_MILLISECONDS));
      Assert::IsTrue(bench.screen.Zoom().Stage() == ZoomStage::Body);
      Assert::IsTrue(bench.screen.PlanetScreen(bench.veil) == nullptr, L"There is no planet screen until there is a base");
      Assert::IsTrue(bench.screen.Layout().sheet.has_value());
      Assert::IsTrue(bench.screen.ShownFacts().has_value() && bench.screen.ShownFacts()->name == L"Veil");
      Assert::IsTrue(bench.Shows(L"SURVEY"));

      static_cast<void>(bench.Tap(L"Close"));
      Assert::IsTrue(bench.screen.Zoom().Stage() == ZoomStage::ZoomingOut);
      static_cast<void>(bench.Wait(GameApp::ZOOM_MILLISECONDS));
      Assert::IsTrue(bench.screen.Zoom().Stage() == ZoomStage::Map);
    }
  }
  TEST_METHOD(SendAShipHereOpensTheSendSheetOnTheBody)
  {
    // D166: the body sheet's "Send a ship here" opens the send sheet with the body filled in, over the
    // body sheet; its Close goes back to the body sheet, not out to the map.
    for (const NeuronClient::Size viewport : {SYSTEM_PHONE, SYSTEM_TABLET})
    {
      SystemBench bench(viewport);
      static_cast<void>(bench.Frame());
      bench.screen.ChooseBody(bench.veil);
      static_cast<void>(bench.Frame());
      static_cast<void>(bench.Wait(GameApp::ZOOM_MILLISECONDS));
      static_cast<void>(bench.Tap(L"Send a ship here"));
      const std::optional<GameApp::SendRequest> sending = bench.screen.Sending();
      Assert::IsTrue(sending.has_value() && !sending->ship.has_value() && sending->to == std::optional<CommonLogic::BodyId>{bench.veil});
      Assert::IsTrue(bench.Shows(L"No ship of the base's is docked to send."));

      static_cast<void>(bench.Tap(L"Close"));
      Assert::IsFalse(bench.screen.Sending().has_value());
      Assert::IsTrue(bench.screen.Zoom().Stage() == ZoomStage::Body);
      Assert::IsTrue(bench.Shows(L"SURVEY"));
    }
  }
};

// D164's body sheet: what the survey found, the sites once surveyed, and the errands that fit.
TEST_CLASS(BodySheetTests)
{
public:
  TEST_METHOD(AnUnsurveyedBodyOffersASurveyAndAMove)
  {
    SystemBench bench(SYSTEM_TABLET);
    const GameApp::BodyFacts facts = Facts(bench, bench.veil);
    Assert::AreEqual(std::wstring(L"Veil"), facts.name);
    Assert::IsFalse(facts.surveyed);
    Assert::IsFalse(facts.sitesAtCommandOne.has_value());
    Assert::IsTrue(facts.sites.empty());
    Assert::IsTrue(facts.errands == std::vector<CommonLogic::ShipErrand>{CommonLogic::ShipErrand::Survey, CommonLogic::ShipErrand::Move});
    Assert::AreEqual(std::wstring(L"A ship could survey it, or move there."), facts.errandsLine);
  }

  TEST_METHOD(ASurveyedFreeBodyOffersAFoundingAndItsSites)
  {
    SystemBench bench(SYSTEM_TABLET);
    bench.Hear(CommonLogic::SurveyReport{bench.veil, bench.now - SimDuration::Hours(2), std::nullopt}, bench.now - SimDuration::Hours(1));
    const GameApp::BodyFacts facts = Facts(bench, bench.veil);
    Assert::IsTrue(facts.surveyed);
    Assert::IsTrue(facts.survey.ends_with(L"No one has settled it."));
    // The rules a founding follows (Overhaul.md 3.1): a smaller body than the home.
    Assert::IsTrue(facts.sitesAtCommandOne == CommonLogic::COMMAND_SITES[0] - CommonLogic::SMALL_BODY_FEWER_SITES);
    Assert::IsTrue(facts.highestCommand == CommonLogic::SMALL_BODY_COMMAND_HIGHEST_LEVEL);
    Assert::IsTrue(facts.errands == std::vector<CommonLogic::ShipErrand>{CommonLogic::ShipErrand::Found, CommonLogic::ShipErrand::Move});
  }

  TEST_METHOD(NoFoundingWhereOneIsSettledOrOutsideTheHomeGroup)
  {
    SystemBench bench(SYSTEM_TABLET);
    bench.Hear(CommonLogic::SurveyReport{bench.veil, bench.now - SimDuration::Hours(2), bench.brief.empire},
               bench.now - SimDuration::Hours(1));
    bench.Hear(CommonLogic::SurveyReport{bench.marrow, bench.now - SimDuration::Hours(2), std::nullopt}, bench.now - SimDuration::Hours(1));
    const GameApp::BodyFacts settled = Facts(bench, bench.veil);
    Assert::IsTrue(settled.survey.ends_with(L"You have settled it."));
    Assert::IsTrue(settled.errands == std::vector<CommonLogic::ShipErrand>{CommonLogic::ShipErrand::Move});
    // A founding outside the home group needs the charter, which is stage B's (D90).
    const GameApp::BodyFacts outside = Facts(bench, bench.marrow);
    Assert::IsTrue(outside.errands == std::vector<CommonLogic::ShipErrand>{CommonLogic::ShipErrand::Move});
  }

private:
  [[nodiscard]] static GameApp::BodyFacts Facts(const SystemBench& _bench, BodyId _body)
  {
    const GameApp::SeatFeed feed = _bench.Feed();
    return GameApp::ReadBodyFacts(_bench.valen, _body, _bench.view, _bench.brief, feed.location, feed.now, feed.delayScaleHundredths,
                                  SimDuration::Hours(CommonLogic::FIRST_WEEK_START_HOUR), _bench.valen.BodyAt(_bench.cradle).group);
  }
};

// The trader's ship on the map (D140, ADR-037).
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
