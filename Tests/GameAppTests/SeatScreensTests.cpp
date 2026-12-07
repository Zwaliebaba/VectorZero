#include "pch.h"

#include "Arden.h"
#include "Briefing.h"
#include "BriefingText.h"
#include "Catalogue.h"
#include "ComingScreen.h"
#include "DelayBarLayout.h"
#include "DevControls.h"
#include "DevScreen.h"
#include "DrawList.h"
#include "DrillSession.h"
#include "Flight.h"
#include "Glossary.h"
#include "Hints.h"
#include "Ids.h"
#include "Ledger.h"
#include "MapScreen.h"
#include "Message.h"
#include "OperationPlan.h"
#include "Order.h"
#include "PlaceView.h"
#include "RegionsScreen.h"
#include "Pool.h"
#include "Report.h"
#include "ResponseBudget.h"
#include "RunLog.h"
#include "RunMarks.h"
#include "SeatBrief.h"
#include "SeatFeed.h"
#include "SeatReading.h"
#include "SeatScreens.h"
#include "SeatText.h"
#include "Sensing.h"
#include "SimTime.h"
#include "Situation.h"
#include "StarSystem.h"
#include "Timeline.h"
#include "Tuning.h"
#include "Ui.h"
#include "Units.h"
#include "Vec2.h"
#include "VisitTracker.h"
#include "VisitsFile.h"

#include <algorithm>
#include <array>
#include <cmath>
#include <cstddef>
#include <cstdint>
#include <filesystem>
#include <fstream>
#include <ios>
#include <iterator>
#include <memory>
#include <optional>
#include <ranges>
#include <span>
#include <stdexcept>
#include <string>
#include <string_view>
#include <system_error>
#include <vector>

using namespace Microsoft::VisualStudio::CppUnitTestFramework;
using CommonLogic::BodyId;
using CommonLogic::PlaceId;
using CommonLogic::SimDuration;
using CommonLogic::SimTime;
using NeuronClient::InputEvent;

namespace GameAppTests
{

namespace
{

constexpr PlaceId HOME{0};
constexpr PlaceId VESPER{1};
constexpr PlaceId PALE{2};
constexpr CommonLogic::ForceId RAIDERS{9};
constexpr CommonLogic::ForceId HOME_SQUADRON{0};
constexpr PlaceId HOME_SQUADRON_COMMAND{3};

/// Tuesday at _hours:_minutes, in the run that starts on Monday at 07:00.
[[nodiscard]] SimTime Tuesday(std::int64_t _hours, std::int64_t _minutes)
{
  return SimTime::Start() + SimDuration::Hours(_hours + 17) + SimDuration::Minutes(_minutes);
}

/// Stands in for DirectWrite: every character is half an em wide and a line is 1.2 em tall.
[[nodiscard]] NeuronClient::Size FakeMeasure(std::wstring_view _text, const NeuronClient::TextStyle& _style, float _maxWidth)
{
  const float width = static_cast<float>(_text.size()) * _style.emPixels * 0.5f;
  const float lines = std::max(1.0f, std::ceil(width / std::max(1.0f, _maxWidth)));
  return {std::min(width, _maxWidth), lines * _style.emPixels * 1.2f};
}

[[nodiscard]] BodyId Body(const CommonLogic::StarSystem& _system, std::string_view _name)
{
  const std::optional<BodyId> body = _system.FindBody(_name);
  if (!body.has_value())
  {
    throw std::logic_error("Arden has no such body.");
  }
  return *body;
}

[[nodiscard]] InputEvent Key(NeuronClient::Key _key, std::uint8_t _number = 0)
{
  InputEvent event;
  event.kind = NeuronClient::InputKind::KeyDown;
  event.key = _key;
  event.number = _number;
  return event;
}

/// The seat at Halla on the morning of the Farpoint example (MvpPlan 3.5), Tuesday 07:05. At 02:00
/// Farpoint saw contacts at 20,000 km with their drives off, and the Pale's governor stood to at
/// once; both were heard at 07:00. Home's store of propellant is running low, with two days to act.
/// Orders are drafted and sent as the seat would send them, and recorded in its view.
class SeatBench
{
public:
  SeatBench()
    : m_arden(CommonLogic::MakeArden()),
      m_halla(Body(m_arden, "Halla")),
      m_paleHarbor(Body(m_arden, "Pale Harbor")),
      m_farpoint(Body(m_arden, "Farpoint")),
      m_now(Tuesday(7, 5))
  {
    namespace Cl = CommonLogic;
    constexpr double KILOMETER = Cl::METERS_PER_KILOMETER;
    m_view.SetCover(
      {Cl::SensorCover{m_paleHarbor,
                       {Cl::PALE_HARBOR_HARD_BURN_REACH_AU * Cl::METERS_PER_AU, Cl::PALE_HARBOR_LOW_BURN_REACH_AU * Cl::METERS_PER_AU,
                        Cl::PALE_HARBOR_COASTING_REACH_KILOMETERS * KILOMETER}},
       Cl::SensorCover{m_farpoint, {0.0, 0.0, Cl::FARPOINT_COASTING_REACH_KILOMETERS * KILOMETER}}});

    const SimTime seen = Tuesday(2, 0);
    const Cl::Vec2 farpoint = m_arden.BodyPositionAt(m_farpoint, seen.InSeconds());
    const Cl::Vec2 line = farpoint - m_arden.BodyPositionAt(m_paleHarbor, seen.InSeconds());
    const Cl::Vec2 inward = line * (1.0 / line.Length());
    Cl::TrackReport track;
    track.contact = RAIDERS;
    track.sensor = Cl::SensorId{3};
    track.inView = true;
    track.lightLeft = seen;
    track.positionMeters = farpoint - inward * (Cl::FARPOINT_COASTING_REACH_KILOMETERS * KILOMETER);
    track.velocityMetersPerSecond = inward * 11'800.0;
    m_view.Receive(track, Tuesday(7, 0));

    Cl::Situation inbound;
    inbound.about = {Cl::SituationKind::UnknownContactInbound, m_farpoint.index};
    inbound.contact = RAIDERS;
    inbound.observation = Cl::Observation{seen, track.positionMeters, Cl::Brightness::Coasting, false};
    inbound.opened = seen + SimDuration::Seconds(1);
    inbound.actBy = inbound.opened; // closer than two hours: at once (3.11)
    inbound.applied = Cl::Response::StandTo;
    Cl::Message raised;
    raised.payload = Cl::SituationReport{PALE, inbound};
    m_view.Receive(raised, Tuesday(7, 0));

    Cl::Situation supply;
    supply.about = {Cl::SituationKind::SupplyLow, 1};
    supply.opened = m_now - SimDuration::Hours(1);
    supply.actBy = m_now + SimDuration::Days(2);
    Cl::Message low;
    low.payload = Cl::SituationReport{HOME, supply};
    m_view.Receive(low, m_now - SimDuration::Hours(1));

    Cl::ForceReport squadron;
    squadron.force = HOME_SQUADRON;
    squadron.strengthPoints = 6;
    squadron.body = m_halla;
    m_view.Receive(squadron, m_now - SimDuration::Hours(1), m_now - SimDuration::Hours(1));

    const auto region = [&](PlaceId _region, const char* _name, BodyId _governor, std::vector<Cl::BriefSettlement> _settlements)
    {
      Cl::BriefRegion made;
      made.region = _region;
      made.name = _name;
      made.governor = _governor;
      made.settlements = std::move(_settlements);
      made.pools = {{static_cast<std::uint32_t>(_region.index * 2), Cl::Resource::Materials},
                    {static_cast<std::uint32_t>(_region.index * 2 + 1), Cl::Resource::Propellant}};
      return made;
    };
    m_brief.regions = {
      region(HOME, "Home", m_halla, {{m_halla, Cl::SettlementKind::Home}}),
      region(VESPER, "Vesper", Body(m_arden, "Vesper Works"), {{Body(m_arden, "Vesper Works"), Cl::SettlementKind::Developed}}),
      region(PALE, "the Pale", m_paleHarbor, {{m_paleHarbor, Cl::SettlementKind::Developed}, {m_farpoint, Cl::SettlementKind::Outpost}})};
    m_brief.forces = {{HOME_SQUADRON, HOME_SQUADRON_COMMAND, "the Home Squadron"}};
  }

  [[nodiscard]] GameApp::SeatFeed Feed() const
  {
    GameApp::SeatFeed feed;
    feed.view = &m_view;
    feed.brief = &m_brief;
    feed.system = &m_arden;
    feed.now = m_now;
    feed.location = {m_halla, std::nullopt};
    return feed;
  }

  [[nodiscard]] GameApp::SeatOrders Orders()
  {
    GameApp::SeatOrders orders;
    orders.draft = [this](const CommonLogic::OrderRequest& _request) { return Moments(_request); };
    orders.preview = [this](const CommonLogic::OrderRequest& _request) { return Preview(_request); };
    orders.submit = [this](const CommonLogic::OrderRequest& _request) { return Submit(_request); };
    return orders;
  }

  [[nodiscard]] std::span<const CommonLogic::OrderRequest> Sent() const noexcept
  {
    return m_sent;
  }
  CommonLogic::PlaceView& View() noexcept
  {
    return m_view;
  }
  [[nodiscard]] SimTime Now() const noexcept
  {
    return m_now;
  }
  void SetNow(SimTime _now) noexcept
  {
    m_now = _now;
  }
  [[nodiscard]] const CommonLogic::SeatBrief& Brief() const noexcept
  {
    return m_brief;
  }

private:
  /// For a governor, as the light runs from Halla; for a commander, docked at Halla, at once.
  [[nodiscard]] std::optional<CommonLogic::OrderMoments> Moments(const CommonLogic::OrderRequest& _request) const
  {
    const CommonLogic::BriefRegion* region = GameApp::FindRegion(m_brief, _request.recipient);
    const BodyId governor = region != nullptr ? region->governor : m_halla;
    const CommonLogic::SeatLink link{{m_halla, std::nullopt}, governor, CommonLogic::LIGHT_DELAY_SCALE_HUNDREDTHS};
    return link.Answer(m_arden, m_now);
  }

  [[nodiscard]] std::optional<CommonLogic::OperationPreview> Preview(const CommonLogic::OrderRequest& _request) const
  {
    if (_request.kind != CommonLogic::OrderKind::Operation)
    {
      return std::nullopt;
    }
    const SimDuration flight = SimDuration::Hours(std::int64_t{CommonLogic::MILLI_G_PER_G / _request.operation.thrustMilliG} * 3);
    CommonLogic::OperationPreview preview;
    preview.expected = {{CommonLogic::OperationMoment::Leaves, m_now, m_now, std::nullopt, false},
                        {CommonLogic::OperationMoment::Arrives, m_now + flight, m_now + flight, std::nullopt, false},
                        {CommonLogic::OperationMoment::Acts, m_now + flight, m_now + flight, std::nullopt, false}};
    preview.propellantTenths = 120;
    return preview;
  }

  std::optional<std::uint64_t> Submit(const CommonLogic::OrderRequest& _request)
  {
    const std::optional<CommonLogic::OrderMoments> moments = Moments(_request);
    if (!moments.has_value())
    {
      return std::nullopt;
    }
    CommonLogic::Order order;
    order.id = m_sent.size() + 1;
    order.kind = _request.kind;
    order.recipient = _request.recipient;
    order.sent = m_now;
    order.response = _request.response;
    order.odds = _request.odds;
    order.premise = _request.premise;
    order.operation = _request.operation;
    std::vector<CommonLogic::Expectation> expected;
    if (_request.kind == CommonLogic::OrderKind::Operation)
    {
      const std::optional<CommonLogic::OperationPreview> preview = Preview(_request);
      if (preview.has_value())
      {
        expected = preview->expected;
      }
    }
    m_view.Record(order, *moments, std::move(expected));
    m_sent.push_back(_request);
    return order.id;
  }

  CommonLogic::StarSystem m_arden;
  BodyId m_halla;
  BodyId m_paleHarbor;
  BodyId m_farpoint;
  SimTime m_now;
  CommonLogic::PlaceView m_view;
  CommonLogic::SeatBrief m_brief;
  std::vector<CommonLogic::OrderRequest> m_sent;
};

/// A phone held upright, a 13-inch tablet and a desktop monitor, at ten pixels to the millimetre.
constexpr NeuronClient::Size PHONE = {700.0f, 1'500.0f};
constexpr NeuronClient::Size TABLET = {2'750.0f, 1'830.0f};
constexpr NeuronClient::Size DESKTOP = {5'200.0f, 2'900.0f};

/// Frames of the seat screens, as the client draws them, and what each drew.
class Harness
{
public:
  explicit Harness(NeuronClient::Size _viewport, bool _developer = false)
    : m_ui(FakeMeasure),
      m_viewport(_viewport),
      m_developer(_developer)
  {
    // Every first-encounter hint seen: a hint's popover covers the screen, and would take the taps
    // these tests script. The hints' own test shows them.
    GameApp::SeenHints seen;
    for (std::size_t hint = 0; hint < GameApp::HINT_COUNT; ++hint)
    {
      seen.MarkSeen(static_cast<GameApp::Hint>(hint));
    }
    m_screens.SetHints(seen);
  }

  /// Turns the opened card's page with "More ▾" until _done holds or there is no more.
  template <typename Fn> void PageUntil(const GameApp::SeatFeed& _feed, const GameApp::SeatOrders& _orders, Fn _done)
  {
    for (int page = 0; page < 20 && !_done(); ++page)
    {
      if (!Shows(L"More ▾"))
      {
        return;
      }
      static_cast<void>(Frame(_feed, _orders, {Tap(L"More ▾")}));
      static_cast<void>(Frame(_feed, _orders));
    }
  }

  GameApp::SeatScreensResult Frame(const GameApp::SeatFeed& _feed, const GameApp::SeatOrders& _orders,
                                   const std::vector<InputEvent>& _input = {})
  {
    m_draw.Clear();
    m_ui.Begin({m_viewport, {10.0, true}, _input}, m_draw);
    const GameApp::SeatScreensResult result = m_screens.Show(m_ui, _feed, _orders, m_developer, true);
    m_ui.End();
    return result;
  }

  /// A tap on what was drawn with exactly _text in the last frame, as a finger or a mouse gives one.
  [[nodiscard]] InputEvent Tap(std::wstring_view _text) const
  {
    return TapWhere([_text](const std::wstring& _drawn) { return _drawn == _text; });
  }

  /// A tap on the last thing drawn with exactly _text in the last frame.
  [[nodiscard]] InputEvent TapLast(std::wstring_view _text) const
  {
    for (const NeuronClient::TextItem& item : std::views::reverse(m_draw.Texts()))
    {
      if (item.text == _text)
      {
        InputEvent event;
        event.kind = NeuronClient::InputKind::Tap;
        event.position = {(item.bounds.left + item.bounds.right) * 0.5f, (item.bounds.top + item.bounds.bottom) * 0.5f};
        return event;
      }
    }
    throw std::logic_error("Nothing with that text was drawn.");
  }

  /// A tap on what was drawn starting with _text: a line of a list.
  [[nodiscard]] InputEvent TapLine(std::wstring_view _text) const
  {
    return TapWhere([_text](const std::wstring& _drawn) { return _drawn.starts_with(_text); });
  }

  /// Turns the pages of a paged screen until _text is drawn: back to the first page, then on.
  void Seek(const GameApp::SeatFeed& _feed, const GameApp::SeatOrders& _orders, std::wstring_view _text)
  {
    for (int turn = 0; turn < 10 && Shows(L"‹ Previous") && !Shows(_text); ++turn)
    {
      static_cast<void>(Frame(_feed, _orders, {Tap(L"‹ Previous")}));
      static_cast<void>(Frame(_feed, _orders));
    }
    for (int turn = 0; turn < 10 && !Shows(_text) && Shows(L"More ›"); ++turn)
    {
      static_cast<void>(Frame(_feed, _orders, {Tap(L"More ›")}));
      static_cast<void>(Frame(_feed, _orders));
    }
  }

  /// Whether some text drawn in the last frame holds _text.
  [[nodiscard]] bool Shows(std::wstring_view _text) const
  {
    return std::ranges::any_of(m_draw.Texts(),
                               [_text](const NeuronClient::TextItem& _item) { return _item.text.find(_text) != std::wstring::npos; });
  }

  /// Where the first text drawn with exactly _text in the last frame is, if any was.
  [[nodiscard]] std::optional<NeuronClient::Rect> BoundsOf(std::wstring_view _text) const
  {
    const auto found = std::ranges::find_if(m_draw.Texts(), [_text](const NeuronClient::TextItem& _item) { return _item.text == _text; });
    return found != m_draw.Texts().end() ? std::optional(found->bounds) : std::nullopt;
  }

  /// Everything drawn in the last frame, for a failing assertion to show.
  [[nodiscard]] std::wstring Drawn() const
  {
    std::wstring drawn;
    for (const NeuronClient::TextItem& item : m_draw.Texts())
    {
      drawn += item.text;
      drawn += L" | ";
    }
    return drawn;
  }

  [[nodiscard]] const std::vector<NeuronClient::TextItem>& Texts() const noexcept
  {
    return m_draw.Texts();
  }

  [[nodiscard]] const GameApp::SeatScreens& Screens() const noexcept
  {
    return m_screens;
  }
  GameApp::SeatScreens& Screens() noexcept
  {
    return m_screens;
  }
  [[nodiscard]] NeuronClient::Size Viewport() const noexcept
  {
    return m_viewport;
  }
  [[nodiscard]] NeuronClient::SizeClass Class() const
  {
    return m_ui.Class();
  }

private:
  template <typename Fn> [[nodiscard]] InputEvent TapWhere(Fn _matches) const
  {
    for (const NeuronClient::TextItem& item : m_draw.Texts())
    {
      if (_matches(item.text))
      {
        InputEvent event;
        event.kind = NeuronClient::InputKind::Tap;
        event.position = {(item.bounds.left + item.bounds.right) * 0.5f, (item.bounds.top + item.bounds.bottom) * 0.5f};
        return event;
      }
    }
    throw std::logic_error("Nothing with that text was drawn.");
  }

  NeuronClient::Ui m_ui;
  NeuronClient::DrawList m_draw;
  GameApp::SeatScreens m_screens;
  NeuronClient::Size m_viewport;
  bool m_developer = false;
};

/// That _text was drawn in _harness's last frame; if not, the failure says what was.
void AssertShows(const Harness& _harness, std::wstring_view _text)
{
  if (!_harness.Shows(_text))
  {
    const std::wstring message = std::wstring(L"Not drawn: ") + std::wstring(_text) + L" — drawn: " + _harness.Drawn();
    Assert::Fail(message.c_str());
  }
}

/// Monday at _hours:_minutes, in the run that starts on Monday at 07:00.
[[nodiscard]] SimTime Monday(std::int64_t _hours, std::int64_t _minutes)
{
  return SimTime::Start() + SimDuration::Hours(_hours - 7) + SimDuration::Minutes(_minutes);
}

constexpr CommonLogic::ForceId CONTACT_8{8};
constexpr CommonLogic::ForceId VESPER_GUARD{2};

/// The owner's moment (Interface.md 5.2, 15), rebuilt in a seat's view from its figures: Mon 07:03,
/// contact 8 of strength 8 to 10 seen burning hard and braking at 06:59, 1,486,091 km from Vesper
/// Works; Vesper's standing orders raise the alert at Vesper Works at 09:50 and at Vesper Cut at
/// 10:17, both raised with less than six hours' warning; the Vesper Guard, strength 3, at Vesper
/// Works. GameAppTests cannot run the fortnight itself, which is the server's (ADR-001); the seat
/// here is docked at Vesper Cut, seconds from Vesper's governor, where the owner's was aboard the
/// court ship two minutes away, so its change-by is the model's for this seat and not 09:48.
///
/// With a _later, both act-bys are that much later: with twelve hours, the raid gave more than six
/// hours' warning and needs the player, and its two orders are sent and kept.
class MomentBench
{
public:
  explicit MomentBench(SimDuration _later = SimDuration::Milliseconds(0))
    : m_arden(CommonLogic::MakeArden()),
      m_halla(Body(m_arden, "Halla")),
      m_works(Body(m_arden, "Vesper Works")),
      m_cut(Body(m_arden, "Vesper Cut")),
      m_now(Monday(7, 3))
  {
    namespace Cl = CommonLogic;
    const SimTime seen = Monday(6, 59);
    const Cl::Vec2 works = m_arden.BodyPositionAt(m_works, seen.InSeconds());
    const Cl::Vec2 from = works + Cl::Vec2{1'486'091'000.0, 0.0};
    Cl::TrackReport track;
    track.contact = CONTACT_8;
    track.sensor = Cl::SensorId{1};
    track.inView = true;
    track.lightLeft = seen;
    track.positionMeters = from;
    track.velocityMetersPerSecond = {-60'000.0, 0.0};
    track.accelerationMetersPerSecondSquared = {9.81, 0.0};
    track.brightness = Cl::Brightness::HardBurn;
    track.braking = true;
    track.strengthLowPoints = 8;
    track.strengthHighPoints = 10;
    m_view.Receive(track, Monday(7, 2));

    const auto raise = [&](BodyId _place, SimTime _actBy)
    {
      Cl::Situation inbound;
      inbound.id = _place.index;
      inbound.about = {Cl::SituationKind::UnknownContactInbound, _place.index};
      inbound.contact = CONTACT_8;
      inbound.observation = Cl::Observation{seen, from, Cl::Brightness::HardBurn, true};
      inbound.opened = seen + SimDuration::Seconds(1);
      inbound.actBy = _actBy;
      Cl::Message raised;
      raised.payload = Cl::SituationReport{VESPER, inbound};
      m_view.Receive(raised, Monday(7, 1));
    };
    raise(m_works, Monday(9, 50) + _later);
    raise(m_cut, Monday(10, 17) + _later);

    Cl::ForceReport guard;
    guard.force = VESPER_GUARD;
    guard.strengthPoints = 3;
    guard.body = m_works;
    m_view.Receive(guard, Monday(7, 0), Monday(7, 0));

    const auto region = [&](PlaceId _region, const char* _name, BodyId _governor, std::vector<Cl::BriefSettlement> _settlements)
    {
      Cl::BriefRegion made;
      made.region = _region;
      made.name = _name;
      made.governor = _governor;
      made.settlements = std::move(_settlements);
      return made;
    };
    m_brief.regions = {
      region(HOME, "Home", m_halla, {{m_halla, Cl::SettlementKind::Home}}),
      region(VESPER, "Vesper", m_works, {{m_works, Cl::SettlementKind::Developed}, {m_cut, Cl::SettlementKind::Outpost}}),
      region(PALE, "the Pale", Body(m_arden, "Pale Harbor"), {{Body(m_arden, "Pale Harbor"), Cl::SettlementKind::Developed}})};
    m_brief.forces = {{VESPER_GUARD, PlaceId{9}, "the Vesper Guard"}};
  }

  [[nodiscard]] GameApp::SeatFeed Feed() const
  {
    GameApp::SeatFeed feed;
    feed.view = &m_view;
    feed.brief = &m_brief;
    feed.system = &m_arden;
    feed.now = m_now;
    feed.location = {m_cut, std::nullopt};
    return feed;
  }

  [[nodiscard]] GameApp::SeatOrders Orders() const
  {
    GameApp::SeatOrders orders;
    orders.draft = [this](const CommonLogic::OrderRequest& _request) -> std::optional<CommonLogic::OrderMoments>
    {
      const CommonLogic::BriefRegion* region = GameApp::FindRegion(m_brief, _request.recipient);
      if (region == nullptr)
      {
        return std::nullopt;
      }
      return CommonLogic::SeatLink{{m_cut, std::nullopt}, region->governor, CommonLogic::LIGHT_DELAY_SCALE_HUNDREDTHS}.Answer(m_arden,
                                                                                                                              m_now);
    };
    orders.submit = [sent = m_sent](const CommonLogic::OrderRequest& _request) -> std::optional<std::uint64_t>
    {
      sent->push_back(_request);
      return sent->size();
    };
    return orders;
  }

  [[nodiscard]] std::span<const CommonLogic::OrderRequest> Sent() const noexcept
  {
    return *m_sent;
  }
  [[nodiscard]] BodyId Works() const noexcept
  {
    return m_works;
  }
  [[nodiscard]] BodyId Cut() const noexcept
  {
    return m_cut;
  }
  /// A feed of the same moment with the seat on its way to _to, arriving _arrival.
  [[nodiscard]] GameApp::SeatFeed FlyingFeed(BodyId _to, SimTime _arrival) const
  {
    GameApp::SeatFeed feed = Feed();
    CommonLogic::Flight flight;
    flight.from = m_cut;
    flight.to = _to;
    flight.departure = m_now - SimDuration::Hours(1);
    flight.arrival = _arrival;
    feed.location.flight = flight;
    return feed;
  }

private:
  CommonLogic::StarSystem m_arden;
  BodyId m_halla;
  BodyId m_works;
  BodyId m_cut;
  SimTime m_now;
  CommonLogic::PlaceView m_view;
  CommonLogic::SeatBrief m_brief;
  std::shared_ptr<std::vector<CommonLogic::OrderRequest>> m_sent = std::make_shared<std::vector<CommonLogic::OrderRequest>>();
};

constexpr CommonLogic::ForceId WATCHED{5};

/// Adds to _bench's view a threat to Brask whose contact could have arrived and whose siege nobody
/// has heard begin (the owner's decision of 5 December 2026): contact 5 seen at Brask, coasting, at
/// Tuesday 05:05, and Home's report that Brask is threatened by it, with no act-by. Word of a siege
/// begun at 05:05 would have reached Halla long before 07:05, so the threat is watched.
void HearAWatchedThreat(SeatBench& _bench, const CommonLogic::StarSystem& _system)
{
  namespace Cl = CommonLogic;
  const BodyId brask = Body(_system, "Brask");
  const SimTime seen = _bench.Now() - SimDuration::Hours(2);
  Cl::TrackReport track;
  track.contact = WATCHED;
  track.sensor = Cl::SensorId{2};
  track.inView = true;
  track.lightLeft = seen;
  track.positionMeters = _system.BodyPositionAt(brask, seen.InSeconds());
  _bench.View().Receive(track, seen + SimDuration::Minutes(1));

  Cl::Situation threatened;
  threatened.id = 7;
  threatened.about = {Cl::SituationKind::SettlementThreatened, brask.index};
  threatened.contact = WATCHED;
  threatened.opened = seen;
  Cl::Message raised;
  raised.payload = Cl::SituationReport{HOME, threatened};
  _bench.View().Receive(raised, seen + SimDuration::Minutes(1));
}

[[nodiscard]] bool Overlap(const NeuronClient::Rect& _a, const NeuronClient::Rect& _b)
{
  return _a.left < _b.right && _b.left < _a.right && _a.top < _b.bottom && _b.top < _a.bottom;
}

} // namespace

// MvpPlan S4.14: the seat's screens redesigned to Interface.md 3, 5 and 10, read from the seat's view
// and brief alone.
TEST_CLASS(SeatScreensTests)
{
public:
  // The headline of the owner's moment (Interface.md 5.2): standing orders will meet the raid, and
  // the player can change that until the change-by the model works out.
  TEST_METHOD(TheOwnersMomentHasItsHeadline)
  {
    const MomentBench bench;
    const CommonLogic::Briefing briefing = GameApp::ReadSeatBriefing(bench.Feed());
    const auto raid = std::ranges::find(briefing.cards, CommonLogic::CardKind::Raid, &CommonLogic::BriefingCard::kind);
    Assert::IsTrue(raid != briefing.cards.end() && raid->group == CommonLogic::BriefingGroup::YoursToChange && raid->decideBy.has_value());
    for (const NeuronClient::Size viewport : {PHONE, TABLET, DESKTOP})
    {
      Harness harness(viewport);
      static_cast<void>(harness.Frame(bench.Feed(), bench.Orders()));
      AssertShows(harness, L"Raiders are heading for Vesper. Standing orders will meet them.");
      AssertShows(harness, L"You can change that until " + GameApp::ClockText(raid->decideBy.value_or(SimTime{}), bench.Feed().now) + L".");
      AssertShows(harness, L"Unknown ships heading for Vesper");
      AssertShows(harness, L"Yours to change");
    }
  }

  // The map follows the Briefing (Interface.md 8.1, RedesignReview1 item 7). On a desktop the Vesper raid
  // card is shown beside the list with nothing tapped; on a tablet it is tapped open. Either way the map
  // chooses contact 8 and frames it together with its local planetary context.
  TEST_METHOD(TheMapFollowsTheVesperRaidCard)
  {
    const MomentBench bench;
    const GameApp::SeatFeed feed = bench.Feed();
    const CommonLogic::Track* track = feed.view->Find(CONTACT_8);
    Assert::IsTrue(track != nullptr);
    const CommonLogic::Vec2 contact = feed.view->Assess(*track, feed.now, *feed.system).positionMeters;
    const auto framesContact8 = [&](const Harness& _harness)
    {
      const GameApp::MapScreen& map = _harness.Screens().Map();
      const std::optional<GameApp::MapMark> chosen = map.Selected();
      if (!chosen.has_value())
      {
        return false;
      }
      const bool isContact8 = chosen->kind == GameApp::MapMarkKind::Track && chosen->index == CONTACT_8.index;
      const double offMeters = CommonLogic::Distance(map.View().CenterAt(*feed.system, feed.now.InSeconds()), contact);
      return isContact8 && offMeters < map.View().WidthMeters() && chosen->center.x > 0 && chosen->center.y > 0 &&
             chosen->center.x < _harness.Viewport().width && chosen->center.y < _harness.Viewport().height;
    };

    Harness desktop(DESKTOP);
    static_cast<void>(desktop.Frame(bench.Feed(), bench.Orders()));
    static_cast<void>(desktop.Frame(bench.Feed(), bench.Orders()));
    AssertShows(desktop, L"Unknown ships heading for Vesper");
    Assert::IsTrue(framesContact8(desktop), L"the desktop's map did not choose and frame contact 8");
    AssertShows(desktop, L"Contact 8");

    Harness tablet(TABLET);
    static_cast<void>(tablet.Frame(bench.Feed(), bench.Orders()));
    static_cast<void>(tablet.Frame(bench.Feed(), bench.Orders(), {tablet.TapLine(L"Unknown ships heading for Vesper")}));
    static_cast<void>(tablet.Frame(bench.Feed(), bench.Orders(), {tablet.Tap(L"Map")}));
    static_cast<void>(tablet.Frame(bench.Feed(), bench.Orders()));
    Assert::IsTrue(tablet.Screens().MapShown());
    Assert::IsTrue(framesContact8(tablet), L"the tablet's map did not choose and frame contact 8");
  }

  // The map's caption line keeps to one line, clear of its age chip and of Details and Legend, at all three
  // size classes; on a phone it keeps to its sheet, above the bottom tabs (Interface.md 8.4, 8.6).
  TEST_METHOD(TheMapCaptionKeepsClearOfItsChipAndButtons)
  {
    const MomentBench bench;
    // The caption's pieces: the contact's name, the summary after it, the age chip's words, and the
    // two buttons. Each is laid out on one line, and no two of them meet. Returns the lowest of them.
    const auto assertClear = [](const Harness& _harness)
    {
      const auto inCaption = [](const std::wstring& _text)
      {
        return _text == L"Details" || _text == L"Legend" || _text == L"Contact 8" || _text.starts_with(L" \u00B7 ") ||
               _text.ends_with(L" old");
      };
      // Only what is in the map's pane: the desktop's Briefing beside it has an age chip of its own.
      const auto& texts = _harness.Texts();
      const auto scale =
        std::ranges::find_if(texts, [](const NeuronClient::TextItem& _item) { return _item.text.starts_with(L"Grid squares"); });
      Assert::IsTrue(scale != texts.end(), _harness.Drawn().c_str());
      const auto legend = std::ranges::find_if(texts, [](const NeuronClient::TextItem& _item) { return _item.text == L"Legend"; });
      Assert::IsTrue(legend != texts.end());
      const float mapLeft = scale->bounds.left - 40.0f; // the scale is drawn a spacing in from the map's edge
      std::vector<std::pair<std::wstring, NeuronClient::Rect>> pieces;
      for (const NeuronClient::TextItem& item : texts)
      {
        if (!inCaption(item.text) || item.bounds.left < mapLeft || item.bounds.left > legend->bounds.right ||
            std::abs(item.bounds.top - legend->bounds.top) > 160.0f)
        {
          continue;
        }
        const NeuronClient::Size size = FakeMeasure(item.text, item.style, item.bounds.Width());
        Assert::AreEqual(item.style.emPixels * 1.2f, size.height, 1e-3f, (item.text + L" wrapped").c_str());
        Assert::IsTrue(item.bounds.left + size.width <= _harness.Viewport().width, (item.text + L" runs off the screen").c_str());
        pieces.emplace_back(
          item.text, NeuronClient::Rect{item.bounds.left, item.bounds.top, item.bounds.left + size.width, item.bounds.top + size.height});
      }
      Assert::AreEqual(std::size_t{5}, pieces.size(), _harness.Drawn().c_str());
      float bottom = 0.0f;
      for (std::size_t first = 0; first < pieces.size(); ++first)
      {
        const NeuronClient::Rect& a = pieces[first].second;
        bottom = std::max(bottom, a.bottom);
        for (std::size_t second = first + 1; second < pieces.size(); ++second)
        {
          const NeuronClient::Rect& b = pieces[second].second;
          const bool meet = a.left < b.right && b.left < a.right && a.top < b.bottom && b.top < a.bottom;
          Assert::IsFalse(meet, (pieces[first].first + L" meets " + pieces[second].first).c_str());
        }
      }
      return bottom;
    };

    Harness desktop(DESKTOP);
    static_cast<void>(desktop.Frame(bench.Feed(), bench.Orders()));
    static_cast<void>(desktop.Frame(bench.Feed(), bench.Orders()));
    static_cast<void>(assertClear(desktop));

    Harness tablet(TABLET);
    static_cast<void>(tablet.Frame(bench.Feed(), bench.Orders()));
    static_cast<void>(tablet.Frame(bench.Feed(), bench.Orders(), {tablet.TapLine(L"Unknown ships heading for Vesper")}));
    static_cast<void>(tablet.Frame(bench.Feed(), bench.Orders(), {tablet.Tap(L"Map")}));
    static_cast<void>(tablet.Frame(bench.Feed(), bench.Orders()));
    static_cast<void>(assertClear(tablet));

    Harness phone(PHONE);
    static_cast<void>(phone.Frame(bench.Feed(), bench.Orders()));
    static_cast<void>(phone.Frame(bench.Feed(), bench.Orders(), {phone.TapLine(L"Unknown ships heading for Vesper")}));
    static_cast<void>(phone.Frame(bench.Feed(), bench.Orders(), {phone.Tap(L"Map")}));
    static_cast<void>(phone.Frame(bench.Feed(), bench.Orders()));
    Assert::IsTrue(phone.Screens().MapShown());
    const float captionBottom = assertClear(phone);
    // Above the bottom tabs: the caption line ends before the tabs' labels begin.
    const auto& texts = phone.Texts();
    const auto tab = std::ranges::find_if(texts, [](const NeuronClient::TextItem& _item) { return _item.text == L"Coming"; });
    Assert::IsTrue(tab != texts.end());
    Assert::IsTrue(captionBottom <= tab->bounds.top, L"the caption line reaches the bottom tabs");
  }

  // With nothing chosen, the map opens on your own region: at Vesper Cut, Home and Vesper, not Home.
  TEST_METHOD(WithNothingChosenTheMapShowsYourRegion)
  {
    const MomentBench bench;
    GameApp::MapScreen map;
    NeuronClient::Ui ui(FakeMeasure);
    NeuronClient::DrawList draw;
    ui.Begin({DESKTOP, {10.0, true}, {}}, draw);
    static_cast<void>(map.Show(ui, ui.Bounds(), bench.Feed()));
    ui.End();
    Assert::IsFalse(map.Selected().has_value());
    Assert::IsFalse(map.Framed().has_value());
    Assert::IsTrue(map.View().WidthMeters() < CommonLogic::METERS_PER_AU * 0.01);
  }

  // On a phone the owner's-moment card is no taller than one and a half screens (Interface.md 5.4),
  // with "Why is this yours to change?" folded and Does and Risk shown for the chosen answer only.
  TEST_METHOD(OnAPhoneTheDecisionCardFitsOneAndAHalfScreens)
  {
    const MomentBench bench;
    Harness harness(PHONE);
    static_cast<void>(harness.Frame(bench.Feed(), bench.Orders()));
    static_cast<void>(harness.Frame(bench.Feed(), bench.Orders(), {harness.TapLine(L"Unknown ships heading for Vesper")}));
    static_cast<void>(harness.Frame(bench.Feed(), bench.Orders()));
    Assert::IsTrue(harness.Screens().Briefing().CardOpen());
    AssertShows(harness, L"‹ Briefing");
    AssertShows(harness, L"Why is this yours to change? ›");
    AssertShows(harness, L"Keep standing orders");
    const float height = harness.Screens().Briefing().CardHeightPixels();
    Assert::IsTrue(height > 0.0f && height <= 1.5f * PHONE.height,
                   (L"The card is " + std::to_wstring(height) + L" px on a 1,500 px screen").c_str());
  }

  // The delay bar of the owner's moment places every label at the three size classes, none over
  // another label or a mark (Interface.md 5.5); on a phone the labels are in a key. The drill's step
  // 4, which GameAppTests cannot reach, is laid out across the same widths in DelayBarLayoutTests.
  TEST_METHOD(TheDelayBarPlacesEveryLabelAtEverySizeClass)
  {
    const MomentBench bench;
    for (const NeuronClient::Size viewport : {PHONE, TABLET, DESKTOP})
    {
      Harness harness(viewport);
      static_cast<void>(harness.Frame(bench.Feed(), bench.Orders()));
      static_cast<void>(harness.Frame(bench.Feed(), bench.Orders(), {harness.TapLine(L"Unknown ships heading for Vesper")}));
      static_cast<void>(harness.Frame(bench.Feed(), bench.Orders()));
      harness.PageUntil(bench.Feed(), bench.Orders(), [&harness] { return !harness.Screens().Briefing().Bar().Layout().marks.empty(); });
      const GameApp::DelayBarLayout& layout = harness.Screens().Briefing().Bar().Layout();
      Assert::IsFalse(layout.marks.empty(), L"the bar was drawn");
      Assert::IsTrue(layout.unplaced.empty(), L"every label is placed");
      Assert::AreEqual(viewport == PHONE, layout.keyed);
      std::vector<NeuronClient::Rect> placed;
      placed.reserve(layout.labels.size() + layout.ticks.size());
      for (const GameApp::DelayBarLabel& label : layout.labels)
      {
        placed.push_back(label.rect);
      }
      for (const GameApp::DelayBarTick& tick : layout.ticks)
      {
        if (tick.rect.has_value())
        {
          placed.push_back(*tick.rect);
        }
      }
      for (std::size_t a = 0; a < placed.size(); ++a)
      {
        for (std::size_t b = a + 1; b < placed.size(); ++b)
        {
          Assert::IsFalse(Overlap(placed[a], placed[b]), L"two labels overlap");
        }
        for (const GameApp::DelayBarMark& mark : layout.marks)
        {
          Assert::IsFalse(Overlap(placed[a], mark.visual), L"a label is over a mark");
        }
      }
    }
  }

  // "Compare outcomes" shows the Farpoint example of MvpPlan 3.5 row for row: there, here, what, and
  // whether it is known, in the term table's words.
  TEST_METHOD(CompareOutcomesShowsTheFarpointExampleRowForRow)
  {
    SeatBench bench;
    Harness harness(TABLET);
    static_cast<void>(harness.Frame(bench.Feed(), bench.Orders()));
    Assert::IsTrue(harness.Class() == NeuronClient::SizeClass::TwoPanes);
    AssertShows(harness, L"Standing orders: Raise the alert at Farpoint");
    static_cast<void>(harness.Frame(bench.Feed(), bench.Orders(), {harness.Tap(L"Standing orders: Raise the alert at Farpoint")}));
    static_cast<void>(harness.Frame(bench.Feed(), bench.Orders()));
    const GameApp::SeatScreensResult compared = harness.Frame(bench.Feed(), bench.Orders(), {harness.Tap(L"Compare outcomes")});
    static_cast<void>(compared);
    static_cast<void>(harness.Frame(bench.Feed(), bench.Orders()));
    AssertShows(harness, L"Compare outcomes");
    for (const std::wstring_view text : {L"The Pale: Unknown ships heading for Farpoint",
                                         L"02:00",
                                         L"07:00",
                                         L"Contacts at 20,000 km, drives off",
                                         L"known",
                                         L"Standing orders: Raise the alert",
                                         L"from 02:33",
                                         L"from 07:33",
                                         L"They can have arrived",
                                         L"not yet heard",
                                         L"from 03:33",
                                         L"from 08:33",
                                         L"Standing orders answer the siege",
                                         L"12:05",
                                         L"sent 07:05",
                                         L"An order sent now lands",
                                         L"still in reach: 14 h 28 min before Farpoint can fall",
                                         L"17:05",
                                         L"Earliest its result can be known",
                                         L"from Wed 02:33",
                                         L"from Wed 07:33",
                                         L"Earliest Farpoint can fall, and be heard to have fallen"})
    {
      AssertShows(harness, text);
    }
  }

  // A decision sent from the card is the same order the desk sent: an answer to the region with
  // the situation as its premise, and, made standing, a standing-order change after it.
  TEST_METHOD(ADecisionSentFromTheCardIsTheSameOrderAsBefore)
  {
    SeatBench bench;
    Harness harness(TABLET);
    static_cast<void>(harness.Frame(bench.Feed(), bench.Orders()));
    AssertShows(harness, L"Home running low on store 1");
    static_cast<void>(harness.Frame(bench.Feed(), bench.Orders(), {harness.Tap(L"Home running low on store 1")}));
    static_cast<void>(harness.Frame(bench.Feed(), bench.Orders()));
    AssertShows(harness, L"Choose an answer");
    static_cast<void>(harness.Frame(bench.Feed(), bench.Orders(), {harness.Tap(L"Ration")}));
    static_cast<void>(harness.Frame(bench.Feed(), bench.Orders()));
    harness.PageUntil(bench.Feed(), bench.Orders(), [&harness] { return harness.Shows(L"Also make this Home's standing order"); });
    static_cast<void>(harness.Frame(bench.Feed(), bench.Orders(), {harness.Tap(L"Also make this Home's standing order")}));
    static_cast<void>(harness.Frame(bench.Feed(), bench.Orders()));
    const GameApp::SeatScreensResult sent = harness.Frame(bench.Feed(), bench.Orders(), {harness.Tap(L"Send: Ration")});
    Assert::AreEqual(std::uint32_t{2}, sent.actionsTaken);
    Assert::AreEqual(std::size_t{2}, bench.Sent().size());
    const CommonLogic::OrderRequest& answer = bench.Sent()[0];
    Assert::IsTrue(answer.kind == CommonLogic::OrderKind::Answer && answer.recipient == HOME &&
                   answer.response == CommonLogic::Response::Ration && answer.premise.kind == CommonLogic::SituationKind::SupplyLow &&
                   answer.premise.subject == 1);
    const CommonLogic::OrderRequest& standing = bench.Sent()[1];
    Assert::IsTrue(standing.kind == CommonLogic::OrderKind::SetStandingAnswer && standing.recipient == HOME &&
                   standing.response == CommonLogic::Response::Ration);

    // It is in motion now, with its moments.
    static_cast<void>(harness.Frame(bench.Feed(), bench.Orders()));
    AssertShows(harness, L"Ration sent to Home");
  }

  // The top bar is one line at every size (Interface.md 3.2, redesign review 1, finding 1): on a
  // phone the arrival is left to the popover, and what is still too long ends in "…".
  TEST_METHOD(TheTopBarIsOneLine)
  {
    const MomentBench bench;
    const GameApp::SeatFeed feed = bench.FlyingFeed(Body(*bench.Feed().system, "Pale Harbor"), Monday(31, 0));
    for (const NeuronClient::Size viewport : {PHONE, TABLET, DESKTOP})
    {
      Harness harness(viewport);
      static_cast<void>(harness.Frame(feed, bench.Orders()));
      const auto& texts = harness.Texts();
      const auto bar =
        std::ranges::find_if(texts, [](const NeuronClient::TextItem& _item) { return _item.text.starts_with(L"Mon 07:03 · "); });
      Assert::IsTrue(bar != texts.end(), harness.Drawn().c_str());
      const float line = FakeMeasure(L"Ag", bar->style, 1.0e6f).height;
      Assert::IsTrue(bar->bounds.Height() <= line + 0.5f, (L"the top bar wraps: " + bar->text).c_str());
      Assert::IsTrue(FakeMeasure(bar->text, bar->style, 1.0e6f).width <= bar->bounds.Width() + 0.5f, bar->text.c_str());
      const bool arriving = bar->text.find(L"arriving") != std::wstring::npos;
      Assert::IsTrue(viewport.width == PHONE.width ? !arriving : arriving || bar->text.ends_with(L"…"), bar->text.c_str());
    }
  }

  // On a phone the Briefing's first page shows the first card under its group's heading (redesign
  // review 1, finding 3): a heading never ends a page.
  TEST_METHOD(OnAPhoneTheFirstPageShowsTheFirstCard)
  {
    for (const SimDuration later : {SimDuration::Milliseconds(0), SimDuration::Hours(12)})
    {
      const MomentBench bench(later);
      Harness harness(PHONE);
      static_cast<void>(harness.Frame(bench.Feed(), bench.Orders()));
      AssertShows(harness, L"Unknown ships heading for Vesper");
    }
  }

  // Every answer of the decision card is on some page whole, above the pager and the pinned footer,
  // and a tap on it chooses it (redesign review 1, finding 2). A page turns a page, not a block:
  // on a phone the answers are a turn or two away, on a tablet one, on a desktop none.
  TEST_METHOD(EveryAnswerIsReachableAndTappable)
  {
    const std::array<std::pair<NeuronClient::Size, int>, 3> classes = {{{PHONE, 2}, {TABLET, 1}, {DESKTOP, 0}}};
    for (const SimDuration later : {SimDuration::Milliseconds(0), SimDuration::Hours(12)})
    {
      for (const auto& [viewport, most] : classes)
      {
        for (const std::wstring_view answer : {L"Raise the alert", L"Scout them", L"Meet them outside"})
        {
          const MomentBench bench(later);
          const GameApp::SeatFeed feed = bench.Feed();
          Harness harness(viewport);
          static_cast<void>(harness.Frame(feed, bench.Orders()));
          static_cast<void>(harness.Frame(feed, bench.Orders(), {harness.TapLine(L"Unknown ships heading for Vesper")}));
          static_cast<void>(harness.Frame(feed, bench.Orders()));
          int turns = 0;
          for (; turns < 10 && !harness.Shows(answer) && harness.Shows(L"More ▾"); ++turns)
          {
            static_cast<void>(harness.Frame(feed, bench.Orders(), {harness.Tap(L"More ▾")}));
            static_cast<void>(harness.Frame(feed, bench.Orders()));
          }
          const std::wstring what = std::wstring(answer) + L" at " + std::to_wstring(static_cast<int>(viewport.width)) + L" px";
          Assert::IsTrue(turns <= most, (what + L" takes " + std::to_wstring(turns) + L" turns").c_str());
          const std::optional<NeuronClient::Rect> option = harness.BoundsOf(answer);
          Assert::IsTrue(option.has_value(), (what + L" is not drawn").c_str());
          // Above the pager and the footer: nothing drawn below it on the page covers it.
          for (const std::wstring_view below : {L"More ▾", L"▴ Back up", L"Keep standing orders", L"Choose an answer"})
          {
            const std::optional<NeuronClient::Rect> other = harness.BoundsOf(below);
            Assert::IsTrue(!other.has_value() || option.value_or(NeuronClient::Rect{}).bottom <= other->top,
                           (what + L" runs under " + std::wstring(below)).c_str());
          }
          static_cast<void>(harness.Frame(feed, bench.Orders(), {harness.Tap(answer)}));
          static_cast<void>(harness.Frame(feed, bench.Orders()));
          const bool kept = later == SimDuration::Milliseconds(0) && answer == L"Raise the alert";
          const std::wstring send = kept                                    ? L"Keep standing orders"
                                    : later == SimDuration::Milliseconds(0) ? L"Change standing order to: " + std::wstring(answer)
                                                                            : L"Send: " + std::wstring(answer);
          AssertShows(harness, send);
        }
      }
    }
  }

  // The "Now" lines (Interface.md 5.9, redesign review 1, finding 4): only "Meet them outside" goes
  // out to fight, so only it says it would stay in, with the guard counted as it fights, out of its
  // walls: 3 against 8 to 10, not the 4 it counts dug in.
  TEST_METHOD(OnlyMeetThemOutsideSaysItWouldStayIn)
  {
    const MomentBench bench;
    const GameApp::SeatFeed feed = bench.Feed();
    Harness harness(DESKTOP);
    static_cast<void>(harness.Frame(feed, bench.Orders()));
    static_cast<void>(harness.Frame(feed, bench.Orders(), {harness.TapLine(L"Unknown ships heading for Vesper")}));
    static_cast<void>(harness.Frame(feed, bench.Orders()));
    // Raise the alert is chosen, as the standing order: its Does and Risk show, and no "Now".
    AssertShows(harness, L"Does: ");
    Assert::IsFalse(harness.Shows(L"Now: "), harness.Drawn().c_str());
    AssertShows(harness, L"Now it would stay in: odds over your limit.");
    const std::optional<NeuronClient::Rect> stays = harness.BoundsOf(L"Now it would stay in: odds over your limit.");
    const std::optional<NeuronClient::Rect> meet = harness.BoundsOf(L"Meet them outside");
    const std::optional<NeuronClient::Rect> scout = harness.BoundsOf(L"Scout them");
    Assert::IsTrue(stays.has_value() && meet.has_value() && scout.has_value());
    Assert::IsTrue(stays.value_or(NeuronClient::Rect{}).top >= meet.value_or(NeuronClient::Rect{}).top, L"the line is Meet them outside's");
    Assert::AreEqual(std::size_t{1}, static_cast<std::size_t>(
                                       std::ranges::count_if(harness.Texts(), [](const NeuronClient::TextItem& _item)
                                                             { return _item.text.find(L"Now it would stay in") != std::wstring::npos; })));

    static_cast<void>(harness.Frame(feed, bench.Orders(), {harness.Tap(L"Meet them outside")}));
    static_cast<void>(harness.Frame(feed, bench.Orders()));
    AssertShows(harness, L"Now: 3 against 8 to 10 is worse than your limit of ");
    Assert::IsFalse(harness.Shows(L"Now: 4 against"));
  }

  // "What you have there" names each force once (Interface.md 5.4, redesign review 1, finding 6):
  // at Vesper Works the guard is the reserve, so it is said once, by name, with the report's time.
  TEST_METHOD(WhatYouHaveThereNamesEachForceOnce)
  {
    const MomentBench bench;
    const GameApp::SeatFeed feed = bench.Feed();
    const auto situation = [&feed](BodyId _place) -> const CommonLogic::Situation&
    {
      for (const CommonLogic::SituationReading& reading : feed.view->Situations())
      {
        if (reading.report.situation.about.subject == _place.index)
        {
          return reading.report.situation;
        }
      }
      throw std::logic_error("No situation about that place.");
    };
    Assert::AreEqual(L"What you have there: the Vesper Guard, strength 3, at Vesper Works (as of 07:00).",
                     GameApp::HaveThereText(feed, situation(bench.Works()), bench.Works()).c_str());
    Assert::AreEqual(
      L"What you have there: no force reported at Vesper Cut; the reserve: the Vesper Guard, strength 3, at Vesper Works (as "
      L"of 07:00).",
      GameApp::HaveThereText(feed, situation(bench.Cut()), bench.Works()).c_str());
  }

  // A threat whose siege nobody has heard begin is a card of Handled for you that says it is
  // watched (the owner's decision of 5 December 2026), opened from the Briefing like any other.
  TEST_METHOD(AThreatWithNoSiegeHeardIsAWatchedCardOnTheBriefing)
  {
    SeatBench bench;
    const CommonLogic::StarSystem arden = CommonLogic::MakeArden();
    HearAWatchedThreat(bench, arden);
    const GameApp::SeatFeed feed = bench.Feed();
    const CommonLogic::Briefing briefing = GameApp::ReadSeatBriefing(feed);
    const auto watched = std::ranges::find(briefing.cards, CommonLogic::RegionReportKind::NoSiegeHeard, &CommonLogic::BriefingCard::report);
    Assert::IsTrue(watched != briefing.cards.end() && watched->group == CommonLogic::BriefingGroup::HandledForYou);
    const GameApp::CardText text = GameApp::CardTextOf(*watched, feed);
    Assert::AreEqual(L"Watch: no siege heard. Standing orders hold until one is.", text.body.c_str());

    for (const NeuronClient::Size viewport : {PHONE, TABLET, DESKTOP})
    {
      Harness harness(viewport);
      static_cast<void>(harness.Frame(feed, bench.Orders()));
      harness.PageUntil(feed, bench.Orders(), [&harness, &text] { return harness.Shows(text.title); });
      AssertShows(harness, text.title);
      static_cast<void>(harness.Frame(feed, bench.Orders(), {harness.TapLine(text.title)}));
      static_cast<void>(harness.Frame(feed, bench.Orders()));
      Assert::IsTrue(harness.Screens().Briefing().CardOpen());
      AssertShows(harness, L"Watch: no siege heard. Standing orders hold until one is.");
    }
  }

  // A raid that needs you sends one order per place, and says so (Interface.md 5.4, the owner's
  // decision of 5 December 2026): "Sends 2 orders, one each for Vesper Works and Vesper Cut. All
  // arrive at Vesper at …". "Different answer for one place…" gives one place its own answer, and
  // that place's order carries it.
  TEST_METHOD(ARaidSendsOneOrderPerPlaceAndOnePlaceCanDiffer)
  {
    const MomentBench bench(SimDuration::Hours(12));
    const GameApp::SeatFeed feed = bench.Feed();
    const CommonLogic::Briefing briefing = GameApp::ReadSeatBriefing(feed);
    const auto raid = std::ranges::find(briefing.cards, CommonLogic::CardKind::Raid, &CommonLogic::BriefingCard::kind);
    Assert::IsTrue(raid != briefing.cards.end() && raid->group == CommonLogic::BriefingGroup::NeedsYou && raid->situations.size() == 2);
    CommonLogic::OrderRequest draft;
    draft.recipient = VESPER;
    const std::optional<CommonLogic::OrderMoments> moments = bench.Orders().Draft(draft);
    Assert::IsTrue(moments.has_value());
    const SimTime lands = moments.has_value() ? moments->lands : SimTime{};

    Harness harness(TABLET);
    static_cast<void>(harness.Frame(feed, bench.Orders()));
    static_cast<void>(harness.Frame(feed, bench.Orders(), {harness.TapLine(L"Unknown ships heading for Vesper")}));
    static_cast<void>(harness.Frame(feed, bench.Orders()));
    AssertShows(harness, L"Choose an answer");
    static_cast<void>(harness.Frame(feed, bench.Orders(), {harness.Tap(L"Raise the alert")}));
    static_cast<void>(harness.Frame(feed, bench.Orders()));
    AssertShows(harness, L"Sends 2 orders, one each for Vesper Works and Vesper Cut. All arrive at Vesper at " +
                           GameApp::ClockText(lands, feed.now) + L".");

    harness.PageUntil(feed, bench.Orders(), [&harness] { return harness.Shows(L"Different answer for one place…"); });
    static_cast<void>(harness.Frame(feed, bench.Orders(), {harness.Tap(L"Different answer for one place…")}));
    static_cast<void>(harness.Frame(feed, bench.Orders()));
    harness.PageUntil(feed, bench.Orders(), [&harness] { return harness.Shows(L"Vesper Cut (as above)"); });
    AssertShows(harness, L"Vesper Cut (as above)");
    static_cast<void>(harness.Frame(feed, bench.Orders(), {harness.TapLast(L"Scout them")}));
    static_cast<void>(harness.Frame(feed, bench.Orders()));
    Assert::IsFalse(harness.Shows(L"Vesper Cut (as above)"));
    AssertShows(harness, L"Vesper Cut");

    static_cast<void>(harness.Frame(feed, bench.Orders(), {harness.Tap(L"Send: Raise the alert")}));
    Assert::AreEqual(std::size_t{2}, bench.Sent().size());
    const auto sentFor = [&bench](BodyId _place)
    {
      return std::ranges::find_if(bench.Sent(),
                                  [_place](const CommonLogic::OrderRequest& _order) { return _order.premise.subject == _place.index; });
    };
    const auto works = sentFor(bench.Works());
    const auto cut = sentFor(bench.Cut());
    Assert::IsTrue(works != bench.Sent().end() && cut != bench.Sent().end());
    Assert::IsTrue(works->kind == CommonLogic::OrderKind::Answer && works->recipient == VESPER &&
                   works->response == CommonLogic::Response::StandTo);
    Assert::IsTrue(cut->kind == CommonLogic::OrderKind::Answer && cut->recipient == VESPER &&
                   cut->response == CommonLogic::Response::Shadow);
  }

  // "A doctrine change for the Pale shows 'in force there 12:05, confirmed here 17:05'" (S4.8).
  // MvpPlan S4.15: the regions stand on a ladder of light from the seat, nearest first.
  TEST_METHOD(TheLadderIsOrderedByLight)
  {
    SeatBench bench;
    const std::vector<const CommonLogic::BriefRegion*> ladder = GameApp::RegionsScreen::Ladder(bench.Feed());
    Assert::AreEqual(std::size_t{3}, ladder.size());
    Assert::AreEqual("Home", ladder[0]->name.c_str());
    Assert::AreEqual("Vesper", ladder[1]->name.c_str());
    Assert::AreEqual("the Pale", ladder[2]->name.c_str());

    // Drawn in that order, each with its light.
    Harness harness(TABLET);
    static_cast<void>(harness.Frame(bench.Feed(), bench.Orders(), {Key(NeuronClient::Key::Number, 2)}));
    Assert::AreEqual(std::size_t{1}, harness.Screens().Tab());
    const std::wstring drawn = harness.Drawn();
    const std::size_t home = drawn.find(L" | Home | ");
    const std::size_t vesper = drawn.find(L" | Vesper | ");
    const std::size_t pale = drawn.find(L" | The Pale | ");
    Assert::IsTrue(home != std::wstring::npos && vesper != std::wstring::npos && pale != std::wstring::npos, drawn.c_str());
    Assert::IsTrue(home < vesper && vesper < pale, drawn.c_str());
    AssertShows(harness, L"5 h");
  }

  // MvpPlan S4.15: a change for the Pale shows in its own section when it is in force there and when
  // it is confirmed here, and is the Pale's once it has been confirmed.
  TEST_METHOD(AChangeForThePaleShowsInItsSectionWhenInForceAndConfirmed)
  {
    SeatBench bench;
    Harness harness(TABLET);
    static_cast<void>(harness.Frame(bench.Feed(), bench.Orders(), {Key(NeuronClient::Key::Number, 2)}));
    static_cast<void>(harness.Frame(bench.Feed(), bench.Orders(), {harness.TapLine(L"The Pale")}));
    static_cast<void>(harness.Frame(bench.Feed(), bench.Orders()));
    AssertShows(harness, L"Standing orders: all the defaults · fight limit: up to 3 to 2 against");
    static_cast<void>(harness.Frame(bench.Feed(), bench.Orders(), {harness.Tap(L"Standing orders")}));
    static_cast<void>(harness.Frame(bench.Feed(), bench.Orders()));
    AssertShows(harness, L"The Pale's standing orders");

    static_cast<void>(harness.Frame(bench.Feed(), bench.Orders(), {harness.Tap(L"Contacts")}));
    static_cast<void>(harness.Frame(bench.Feed(), bench.Orders()));
    harness.Seek(bench.Feed(), bench.Orders(), L"Scout them");
    static_cast<void>(harness.Frame(bench.Feed(), bench.Orders(), {harness.Tap(L"Scout them")}));
    static_cast<void>(harness.Frame(bench.Feed(), bench.Orders()));
    AssertShows(harness, L"Changing to Scout them · not sent yet");
    AssertShows(harness, L"Arrives there 12:05 · confirmed here 17:05.");
    const GameApp::SeatScreensResult sent = harness.Frame(bench.Feed(), bench.Orders(), {harness.Tap(L"Send 1 change to the Pale")});
    Assert::AreEqual(std::uint32_t{1}, sent.actionsTaken);
    Assert::AreEqual(std::size_t{1}, bench.Sent().size());
    Assert::IsTrue(bench.Sent()[0].kind == CommonLogic::OrderKind::SetStandingAnswer && bench.Sent()[0].recipient == PALE &&
                   bench.Sent()[0].response == CommonLogic::Response::Shadow);
    static_cast<void>(harness.Frame(bench.Feed(), bench.Orders()));
    harness.Seek(bench.Feed(), bench.Orders(), L"Changing to Scout them · in force there");
    AssertShows(harness, L"Changing to Scout them · in force there 12:05, confirmed here 17:05");
    // Until it is confirmed, the standing order the seat knows is the one it had.
    Assert::IsTrue(GameApp::KnownDoctrineOf(bench.Brief().regions[2], bench.View())
                     .doctrine.AnswerTo(CommonLogic::SituationKind::UnknownContactInbound) == CommonLogic::Response::StandTo);

    // Confirmed: the change is the Pale's, and nothing is in flight.
    CommonLogic::Message acknowledged;
    acknowledged.payload = CommonLogic::Acknowledgement{1};
    bench.View().Receive(acknowledged, Tuesday(17, 5));
    bench.SetNow(Tuesday(17, 6));
    static_cast<void>(harness.Frame(bench.Feed(), bench.Orders()));
    Assert::IsTrue(GameApp::KnownDoctrineOf(bench.Brief().regions[2], bench.View())
                     .doctrine.AnswerTo(CommonLogic::SituationKind::UnknownContactInbound) == CommonLogic::Response::Shadow);
    Assert::IsFalse(harness.Shows(L"· in force there"));
  }

  // MvpPlan S4.15: several changes are collected and sent from one button, one order each.
  TEST_METHOD(SeveralChangesAreSentAsOneOrderEachFromOneButton)
  {
    SeatBench bench;
    Harness harness(TABLET);
    static_cast<void>(harness.Frame(bench.Feed(), bench.Orders(), {Key(NeuronClient::Key::Number, 2)}));
    static_cast<void>(harness.Frame(bench.Feed(), bench.Orders(), {harness.TapLine(L"The Pale")}));
    static_cast<void>(harness.Frame(bench.Feed(), bench.Orders()));
    static_cast<void>(harness.Frame(bench.Feed(), bench.Orders(), {harness.Tap(L"Standing orders")}));
    static_cast<void>(harness.Frame(bench.Feed(), bench.Orders()));
    for (const auto& [category, option] : std::array<std::pair<std::wstring_view, std::wstring_view>, 3>{
           {{L"Fight limit", L"Up to 2 to 1 against"}, {L"Contacts", L"Scout them"}, {L"Sieges", L"Evacuate and burn the stores"}}})
    {
      static_cast<void>(harness.Frame(bench.Feed(), bench.Orders(), {harness.Tap(category)}));
      static_cast<void>(harness.Frame(bench.Feed(), bench.Orders()));
      harness.Seek(bench.Feed(), bench.Orders(), option);
      static_cast<void>(harness.Frame(bench.Feed(), bench.Orders(), {harness.Tap(option)}));
      static_cast<void>(harness.Frame(bench.Feed(), bench.Orders()));
    }
    Assert::IsTrue(bench.Sent().empty());
    const GameApp::SeatScreensResult sent = harness.Frame(bench.Feed(), bench.Orders(), {harness.Tap(L"Send 3 changes to the Pale")});
    Assert::AreEqual(std::uint32_t{3}, sent.actionsTaken);
    Assert::AreEqual(std::size_t{3}, bench.Sent().size());
    Assert::IsTrue(bench.Sent()[0].kind == CommonLogic::OrderKind::SetAcceptedOdds &&
                   bench.Sent()[0].odds == CommonLogic::AcceptedOdds::TwoToOne);
    Assert::IsTrue(bench.Sent()[1].kind == CommonLogic::OrderKind::SetStandingAnswer &&
                   bench.Sent()[1].response == CommonLogic::Response::Shadow);
    Assert::IsTrue(bench.Sent()[2].kind == CommonLogic::OrderKind::SetStandingAnswer &&
                   bench.Sent()[2].response == CommonLogic::Response::EvacuateAndScuttle);
    for (const CommonLogic::OrderRequest& request : bench.Sent())
    {
      Assert::IsTrue(request.recipient == PALE);
    }
    // Nothing is left to send, and choosing the standing order again is no change.
    static_cast<void>(harness.Frame(bench.Feed(), bench.Orders()));
    Assert::IsFalse(harness.Shows(L"change to the Pale") || harness.Shows(L"changes to the Pale"));
  }

  TEST_METHOD(StandingOrderCategoriesRetainDraftsAndUndoClearsAllOfThem)
  {
    SeatBench bench;
    Harness harness(TABLET);
    static_cast<void>(harness.Frame(bench.Feed(), bench.Orders(), {Key(NeuronClient::Key::Number, 2)}));
    static_cast<void>(harness.Frame(bench.Feed(), bench.Orders(), {harness.TapLine(L"The Pale")}));
    static_cast<void>(harness.Frame(bench.Feed(), bench.Orders()));
    static_cast<void>(harness.Frame(bench.Feed(), bench.Orders(), {harness.Tap(L"Standing orders")}));
    static_cast<void>(harness.Frame(bench.Feed(), bench.Orders()));
    static_cast<void>(harness.Frame(bench.Feed(), bench.Orders(), {harness.Tap(L"Up to 2 to 1 against")}));
    static_cast<void>(harness.Frame(bench.Feed(), bench.Orders(), {harness.Tap(L"Contacts")}));
    static_cast<void>(harness.Frame(bench.Feed(), bench.Orders()));
    harness.Seek(bench.Feed(), bench.Orders(), L"Scout them");
    static_cast<void>(harness.Frame(bench.Feed(), bench.Orders(), {harness.Tap(L"Scout them")}));
    static_cast<void>(harness.Frame(bench.Feed(), bench.Orders()));
    AssertShows(harness, L"Send 2 changes to the Pale");
    static_cast<void>(harness.Frame(bench.Feed(), bench.Orders(), {harness.Tap(L"Fight limit")}));
    static_cast<void>(harness.Frame(bench.Feed(), bench.Orders()));
    AssertShows(harness, L"Send 2 changes to the Pale");
    Assert::IsTrue(bench.Sent().empty(), L"Switching categories and selecting options must not send orders.");
    static_cast<void>(harness.Frame(bench.Feed(), bench.Orders(), {harness.Tap(L"Undo changes")}));
    static_cast<void>(harness.Frame(bench.Feed(), bench.Orders()));
    Assert::IsFalse(harness.Shows(L"Send 2 changes"));
    static_cast<void>(harness.Frame(bench.Feed(), bench.Orders(), {harness.Tap(L"Contacts")}));
    static_cast<void>(harness.Frame(bench.Feed(), bench.Orders()));
    Assert::IsFalse(harness.Shows(L"not sent yet"));
    Assert::IsTrue(bench.Sent().empty());
  }

  // "Done for now" ends the visit as "End visit" did, and says what the sheet before the two
  // questions says (Interface.md 5.8).
  TEST_METHOD(DoneForNowEndsTheVisit)
  {
    SeatBench bench;
    Harness harness(TABLET);
    static_cast<void>(harness.Frame(bench.Feed(), bench.Orders()));
    const GameApp::SeatScreensResult done = harness.Frame(bench.Feed(), bench.Orders(), {harness.Tap(L"Done for now")});
    Assert::IsTrue(done.endVisit);
    Assert::IsTrue(done.doneSheet.starts_with(L"Before you go: Home running low on store 1."), done.doneSheet.c_str());
  }

  // On a phone the button reads "Done" and ends the visit the same way, and the top bar keeps
  // where the seat is beside it (the owner's decision of 5 December 2026).
  TEST_METHOD(OnAPhoneDoneForNowReadsDone)
  {
    SeatBench bench;
    Harness harness(PHONE);
    static_cast<void>(harness.Frame(bench.Feed(), bench.Orders()));
    Assert::IsFalse(harness.BoundsOf(L"Done for now").has_value());
    AssertShows(harness, L"Tue 07:05 · at Halla");
    const GameApp::SeatScreensResult done = harness.Frame(bench.Feed(), bench.Orders(), {harness.Tap(L"Done")});
    Assert::IsTrue(done.endVisit);
    Assert::IsTrue(done.doneSheet.starts_with(L"Before you go: "), done.doneSheet.c_str());

    Harness tablet(TABLET);
    static_cast<void>(tablet.Frame(bench.Feed(), bench.Orders()));
    AssertShows(tablet, L"Done for now");
  }

  // The rest of the loop by taps: an operation from the Regions tab, in motion on the Briefing, due
  // on What's coming, and overdue later.
  TEST_METHOD(TheLoopIsPlayedByTapsWithAnOperation)
  {
    SeatBench bench;
    Harness harness(TABLET);
    static_cast<void>(harness.Frame(bench.Feed(), bench.Orders(), {Key(NeuronClient::Key::Number, 2)}));
    static_cast<void>(harness.Frame(bench.Feed(), bench.Orders(), {harness.Tap(L"New operation")}));
    Assert::IsTrue(harness.Screens().Composing(), L"loop check 1");
    // The tab's own button opens the composer for the next frame, as a force's button does.
    static_cast<void>(harness.Frame(bench.Feed(), bench.Orders()));
    AssertShows(harness, L"An operation");
    static_cast<void>(harness.Frame(bench.Feed(), bench.Orders(), {harness.Tap(L"›")}));
    static_cast<void>(harness.Frame(bench.Feed(), bench.Orders()));
    AssertShows(harness, L"Strike");
    static_cast<void>(harness.Frame(bench.Feed(), bench.Orders(), {harness.TapLine(L"0.3 g")}));
    const GameApp::SeatScreensResult composed = harness.Frame(bench.Feed(), bench.Orders(), {harness.Tap(L"Send")});
    Assert::AreEqual(std::uint32_t{1}, composed.actionsTaken);
    const CommonLogic::OrderRequest& operation = bench.Sent().back();
    Assert::IsTrue(operation.kind == CommonLogic::OrderKind::Operation && operation.recipient == HOME_SQUADRON_COMMAND, L"loop check 2");
    static_cast<void>(harness.Frame(bench.Feed(), bench.Orders(), {harness.Tap(L"Close")}));
    Assert::IsFalse(harness.Screens().Composing(), L"loop check 3");

    static_cast<void>(harness.Frame(bench.Feed(), bench.Orders(), {harness.Tap(L"Briefing")}));
    static_cast<void>(harness.Frame(bench.Feed(), bench.Orders()));
    AssertShows(harness, L"The Home Squadron: Strike");
    static_cast<void>(harness.Frame(bench.Feed(), bench.Orders(), {harness.Tap(L"What's coming")}));
    Assert::AreEqual(std::size_t{2}, harness.Screens().Tab());
    // What's coming lists it under today, at its time; past the first page, "Later" turns to it.
    static_cast<void>(harness.Frame(bench.Feed(), bench.Orders()));
    if (!harness.Shows(L"Word that the Home Squadron arrives"))
    {
      static_cast<void>(harness.Frame(bench.Feed(), bench.Orders(), {harness.Tap(L"Later")}));
      static_cast<void>(harness.Frame(bench.Feed(), bench.Orders()));
    }
    AssertShows(harness, L"Word that the Home Squadron arrives");
    AssertShows(harness, L"16:05");

    bench.SetNow(Tuesday(18, 0));
    static_cast<void>(harness.Frame(bench.Feed(), bench.Orders(), {harness.Tap(L"Briefing")}));
    static_cast<void>(harness.Frame(bench.Feed(), bench.Orders()));
    AssertShows(harness, L"Overdue");
  }

  // The desktop's keys work the same screens: 1 to 3 choose the tab, Esc closes an opened card.
  TEST_METHOD(TheKeysChooseTheScreens)
  {
    SeatBench bench;
    Harness harness(DESKTOP);
    for (std::uint8_t number = 1; number <= 3; ++number)
    {
      static_cast<void>(harness.Frame(bench.Feed(), bench.Orders(), {Key(NeuronClient::Key::Number, number)}));
      Assert::AreEqual(static_cast<std::size_t>(number - 1), harness.Screens().Tab());
    }
    static_cast<void>(harness.Frame(bench.Feed(), bench.Orders(), {Key(NeuronClient::Key::Number, 1)}));
    static_cast<void>(harness.Frame(bench.Feed(), bench.Orders(), {harness.Tap(L"Home running low on store 1")}));
    Assert::IsTrue(harness.Screens().Briefing().CardOpen());
    static_cast<void>(harness.Frame(bench.Feed(), bench.Orders(), {Key(NeuronClient::Key::Escape)}));
    Assert::IsFalse(harness.Screens().Briefing().CardOpen());
  }

  // On a phone the card replaces the list, with a way back; the tabs run along the bottom.
  TEST_METHOD(OnAPhoneTheCardReplacesTheList)
  {
    SeatBench bench;
    Harness harness(PHONE);
    static_cast<void>(harness.Frame(bench.Feed(), bench.Orders()));
    Assert::IsTrue(harness.Class() == NeuronClient::SizeClass::OneColumn);
    AssertShows(harness, L"Coming");
    static_cast<void>(harness.Frame(bench.Feed(), bench.Orders(), {harness.Tap(L"Home running low on store 1")}));
    static_cast<void>(harness.Frame(bench.Feed(), bench.Orders()));
    AssertShows(harness, L"‹ Briefing");
    Assert::IsFalse(harness.Shows(L"Aims: "));
    static_cast<void>(harness.Frame(bench.Feed(), bench.Orders(), {harness.Tap(L"‹ Briefing")}));
    static_cast<void>(harness.Frame(bench.Feed(), bench.Orders()));
    AssertShows(harness, L"Home running low on store 1");
    // The list is turned a card at a time, as the card is.
    harness.PageUntil(bench.Feed(), bench.Orders(), [&harness] { return harness.Shows(L"Standing orders: Raise the alert at Farpoint"); });
    AssertShows(harness, L"Standing orders: Raise the alert at Farpoint");

    // The map is the fourth tab.
    const GameApp::SeatScreensResult map = harness.Frame(bench.Feed(), bench.Orders(), {harness.Tap(L"Map")});
    static_cast<void>(map);
    Assert::IsTrue(harness.Screens().MapShown());
  }

  // With three panes the map stands beside the Briefing and its card, and is drawn on every frame.
  TEST_METHOD(OnTheDesktopTheMapStandsBesideTheBriefing)
  {
    SeatBench bench;
    Harness harness(DESKTOP);
    const GameApp::SeatScreensResult result = harness.Frame(bench.Feed(), bench.Orders());
    Assert::IsTrue(harness.Class() == NeuronClient::SizeClass::ThreePanes);
    AssertShows(harness, L"Home running low on store 1");
    AssertShows(harness, L"Legend");
    Assert::IsFalse(harness.Shows(L"Back"), L"no button goes to a map already on screen");
    Assert::IsTrue(result.redrawAfterSimSeconds.has_value());
  }

  TEST_METHOD(TheDesktopMapCanExpandAndReturnToThreePanes)
  {
    SeatBench bench;
    Harness harness(DESKTOP);
    static_cast<void>(harness.Frame(bench.Feed(), bench.Orders()));
    static_cast<void>(harness.Frame(bench.Feed(), bench.Orders(), {harness.Tap(L"Map")}));
    static_cast<void>(harness.Frame(bench.Feed(), bench.Orders()));
    Assert::IsTrue(harness.Screens().MapShown());
    Assert::IsTrue(harness.Shows(L"In transit"));
    Assert::IsFalse(harness.Shows(L"Home running low on store 1"));
    static_cast<void>(harness.Frame(bench.Feed(), bench.Orders(), {Key(NeuronClient::Key::Number, 4)}));
    static_cast<void>(harness.Frame(bench.Feed(), bench.Orders()));
    Assert::IsFalse(harness.Screens().MapShown());
    AssertShows(harness, L"Home running low on store 1");
  }

  // On a tablet the map follows the Briefing in sequence: "Map", or the 4 key, goes to it, and
  // "Back", the key again or a tab comes back (ADR-017).
  TEST_METHOD(OnATabletTheMapFollowsTheBriefing)
  {
    SeatBench bench;
    Harness harness(TABLET);
    GameApp::SeatScreensResult result = harness.Frame(bench.Feed(), bench.Orders());
    Assert::IsFalse(harness.Shows(L"Legend"));
    Assert::IsFalse(result.redrawAfterSimSeconds.has_value());

    static_cast<void>(harness.Frame(bench.Feed(), bench.Orders(), {harness.Tap(L"Map")}));
    result = harness.Frame(bench.Feed(), bench.Orders());
    Assert::IsTrue(harness.Screens().MapShown());
    AssertShows(harness, L"Legend");
    Assert::IsFalse(harness.Shows(L"Home running low on store 1"));
    Assert::IsTrue(result.redrawAfterSimSeconds.has_value());

    static_cast<void>(harness.Frame(bench.Feed(), bench.Orders(), {harness.Tap(L"Back")}));
    static_cast<void>(harness.Frame(bench.Feed(), bench.Orders()));
    Assert::IsFalse(harness.Screens().MapShown());

    static_cast<void>(harness.Frame(bench.Feed(), bench.Orders(), {Key(NeuronClient::Key::Number, 4)}));
    Assert::IsTrue(harness.Screens().MapShown());
    static_cast<void>(harness.Frame(bench.Feed(), bench.Orders(), {Key(NeuronClient::Key::Number, 2)}));
    Assert::IsFalse(harness.Screens().MapShown());
    Assert::AreEqual(std::size_t{1}, harness.Screens().Tab());
  }

  // "⋯" holds the developer page under --dev only, full screen, the glossary and "Show hints again".
  TEST_METHOD(TheMenuOffersTheDeveloperPageOnlyUnderDev)
  {
    SeatBench bench;
    Harness plain(TABLET);
    static_cast<void>(plain.Frame(bench.Feed(), bench.Orders()));
    static_cast<void>(plain.Frame(bench.Feed(), bench.Orders(), {plain.Tap(L"⋯")}));
    AssertShows(plain, L"Glossary");
    AssertShows(plain, L"Show hints again");
    Assert::IsFalse(plain.Shows(L"Developer"));
    Assert::IsTrue(plain.Frame(bench.Feed(), bench.Orders(), {plain.Tap(L"Window")}).toggleFullScreen);

    Harness developer(TABLET, true);
    static_cast<void>(developer.Frame(bench.Feed(), bench.Orders()));
    static_cast<void>(developer.Frame(bench.Feed(), bench.Orders(), {developer.Tap(L"⋯")}));
    Assert::IsTrue(developer.Frame(bench.Feed(), bench.Orders(), {developer.Tap(L"Developer")}).openDeveloper);
  }

  // What the drill reads of the seat screens (Interface.md 11, ADR-023): where its coach marks point,
  // a raid card opened, "Change standing orders" opening the region's page, and "⋯ › Run the drill again".
  TEST_METHOD(TheScreensTellTheDrillWhatTheyDrewAndWhatWasDone)
  {
    const auto target = [](const GameApp::SeatScreensResult& _result, CommonLogic::DrillStep _step)
    { return _result.drillTargets[static_cast<std::size_t>(_step)].has_value(); };
    const MomentBench moment;
    Harness raid(TABLET);
    const GameApp::SeatScreensResult first = raid.Frame(moment.Feed(), moment.Orders());
    Assert::IsTrue(target(first, CommonLogic::DrillStep::Briefing) && target(first, CommonLogic::DrillStep::AboardTheCourtShip));
    Assert::IsTrue(target(first, CommonLogic::DrillStep::RaidCard) && target(first, CommonLogic::DrillStep::RaidOver));
    const GameApp::SeatScreensResult opened =
      raid.Frame(moment.Feed(), moment.Orders(), {raid.TapLine(L"Unknown ships heading for Vesper")});
    Assert::IsTrue(opened.raidCardOpened && !opened.siegeReportOpened);
    Assert::IsTrue(target(raid.Frame(moment.Feed(), moment.Orders()), CommonLogic::DrillStep::Answers));

    // A report's "Change standing orders" opens the Standing orders page of its region (Interface.md 6).
    SeatBench bench;
    Harness harness(TABLET);
    static_cast<void>(harness.Frame(bench.Feed(), bench.Orders()));
    static_cast<void>(harness.Frame(bench.Feed(), bench.Orders(), {harness.Tap(L"Standing orders: Raise the alert at Farpoint")}));
    static_cast<void>(harness.Frame(bench.Feed(), bench.Orders()));
    harness.Seek(bench.Feed(), bench.Orders(), L"Change standing orders");
    Assert::IsTrue(target(harness.Frame(bench.Feed(), bench.Orders()), CommonLogic::DrillStep::StandingOrders));
    static_cast<void>(harness.Frame(bench.Feed(), bench.Orders(), {harness.Tap(L"Change standing orders")}));
    static_cast<void>(harness.Frame(bench.Feed(), bench.Orders()));
    Assert::AreEqual(std::size_t{1}, harness.Screens().Tab());
    AssertShows(harness, L"The Pale's standing orders");

    static_cast<void>(harness.Frame(bench.Feed(), bench.Orders(), {harness.Tap(L"⋯")}));
    Assert::IsTrue(harness.Frame(bench.Feed(), bench.Orders(), {harness.Tap(L"Run the drill again")}).runDrill);
  }

  // The owner's decision of 5 December 2026: the drill's step 7 says that the headline leads with
  // what needs the player first, and names it from the model; the siege is handled below.
  TEST_METHOD(TheDrillsSiegeStepNamesWhatTheHeadlineLeadsWith)
  {
    const MomentBench bench(SimDuration::Hours(12));
    const GameApp::SeatFeed feed = bench.Feed();
    const CommonLogic::Briefing briefing = GameApp::ReadSeatBriefing(feed);
    Assert::IsTrue(!briefing.cards.empty() && briefing.cards.front().group == CommonLogic::BriefingGroup::NeedsYou);
    const std::wstring headline = GameApp::HeadlineOf(briefing, feed, 0).title;
    const std::wstring text = GameApp::DrillSiegeText(feed, L"Tuve", std::nullopt, SimDuration::Hours(52));
    Assert::IsTrue(text.find(L"The headline leads with what needs you first: “" + headline + L"”") != std::wstring::npos, text.c_str());
    Assert::IsTrue(text.find(L"The siege at Tuve is handled for you below.") != std::wstring::npos, text.c_str());

    // With nothing that needs the player, the text is the siege's alone.
    const MomentBench quiet;
    if (GameApp::ReadSeatBriefing(quiet.Feed()).CountOf(CommonLogic::BriefingGroup::NeedsYou) == 0)
    {
      Assert::IsTrue(
        GameApp::DrillSiegeText(quiet.Feed(), L"Tuve", std::nullopt, SimDuration::Hours(52)).starts_with(L"The raiders arrived"));
    }
  }

  // The glossary lists every term with the design's own beside it, reached from "⋯".
  TEST_METHOD(TheGlossaryListsTheDesignsTerms)
  {
    SeatBench bench;
    Harness harness(DESKTOP);
    static_cast<void>(harness.Frame(bench.Feed(), bench.Orders()));
    static_cast<void>(harness.Frame(bench.Feed(), bench.Orders(), {harness.Tap(L"⋯")}));
    static_cast<void>(harness.Frame(bench.Feed(), bench.Orders(), {harness.Tap(L"Glossary")}));
    AssertShows(harness, L"4X — A strategy genre");
    AssertShows(harness, L"In the design: leave-by.");
    const GameApp::GlossaryEntry* entry = GameApp::FindTerm(L"Standing Orders");
    Assert::IsTrue(entry != nullptr && entry->design == L"doctrine");
    Assert::IsTrue(GameApp::GlossaryEntries().size() == 60);
  }

  // Guidance is requested from the menu, then closed and remembered (Interface.md 19).
  TEST_METHOD(HintsWaitForARequestAndAreRemembered)
  {
    SeatBench bench;
    Harness harness(TABLET);
    harness.Screens().SetHints({});
    static_cast<void>(harness.Frame(bench.Feed(), bench.Orders()));
    Assert::IsFalse(harness.Shows(L"Standing orders act when you can't."));
    static_cast<void>(harness.Frame(bench.Feed(), bench.Orders(), {harness.Tap(L"\u22EF")}));
    static_cast<void>(harness.Frame(bench.Feed(), bench.Orders(), {harness.Tap(L"Show hints again")}));
    static_cast<void>(harness.Frame(bench.Feed(), bench.Orders()));
    AssertShows(harness, L"Standing orders act when you can't.");
    static_cast<void>(harness.Frame(bench.Feed(), bench.Orders(), {harness.Tap(L"Got it")}));
    const GameApp::SeatScreensResult closed = harness.Frame(bench.Feed(), bench.Orders());
    Assert::IsTrue(closed.hintsChanged);
    Assert::IsTrue(harness.Screens().Hints().Seen(GameApp::Hint::StandingOrders));
    Assert::IsFalse(harness.Shows(L"Standing orders act when you can't."));

    const std::filesystem::path folder = std::filesystem::temp_directory_path() / L"VectorZeroTests-HintsWaitForARequestAndAreRemembered";
    std::filesystem::create_directories(folder);
    Assert::IsTrue(GameApp::WriteSeenHints(folder, harness.Screens().Hints()));
    Assert::IsTrue(GameApp::ReadSeenHints(folder) == harness.Screens().Hints());
    std::error_code ignored;
    std::filesystem::remove_all(folder, ignored);
  }

  // What's coming (Interface.md 7) lists what is expected under day headings: today, tomorrow, a
  // weekday this week, and a weekday next week.
  TEST_METHOD(WhatsComingIsGroupedByDay)
  {
    SeatBench bench;
    CommonLogic::Order order;
    order.id = 1;
    order.kind = CommonLogic::OrderKind::Operation;
    order.recipient = HOME_SQUADRON_COMMAND;
    order.sent = bench.Now();
    order.operation.target = BodyId{0};
    const auto mark = [&](CommonLogic::OperationMoment _moment, SimDuration _after)
    { return CommonLogic::Expectation{_moment, bench.Now() + _after, bench.Now() + _after, std::nullopt, false}; };
    bench.View().Record(
      order, {bench.Now(), bench.Now(), bench.Now(), bench.Now(), false},
      {mark(CommonLogic::OperationMoment::Leaves, SimDuration::Hours(1)), mark(CommonLogic::OperationMoment::Arrives, SimDuration::Days(1)),
       mark(CommonLogic::OperationMoment::Acts, SimDuration::Days(3)), mark(CommonLogic::OperationMoment::Returns, SimDuration::Days(9))});
    const GameApp::SeatFeed feed = bench.Feed();
    const std::vector<CommonLogic::TimelineItem> timeline =
      CommonLogic::ReadTimeline(*feed.view, *feed.system, GameApp::ReadSeatBriefing(feed), feed.now);
    std::vector<GameApp::ComingRow> words;
    for (const GameApp::ComingRow& row : GameApp::ComingRows(feed, timeline))
    {
      if (row.text.starts_with(L"Word that"))
      {
        words.push_back(row);
      }
    }
    Assert::AreEqual(std::size_t{4}, words.size());
    Assert::IsTrue(words[0].text.starts_with(L"Word that the Home Squadron leaves"));
    Assert::AreEqual(std::wstring(L"Today"), GameApp::DayHeading(words[0], feed.now));
    Assert::AreEqual(std::wstring(L"Tomorrow"), GameApp::DayHeading(words[1], feed.now));
    Assert::AreEqual(std::wstring(L"Friday"), GameApp::DayHeading(words[2], feed.now));
    Assert::AreEqual(std::wstring(L"Thursday next week"), GameApp::DayHeading(words[3], feed.now));
    Assert::IsTrue(std::ranges::is_sorted(words, {}, &GameApp::ComingRow::at));

    // The operation's end is due to happen, and is listed too, with the shape of a completion.
    const std::vector<GameApp::ComingRow> rows = GameApp::ComingRows(feed, timeline);
    Assert::IsTrue(std::ranges::any_of(
      rows, [](const GameApp::ComingRow& _row)
      { return _row.shape == NeuronClient::Glyph::Square && _row.text.find(L"operation ends") != std::wstring::npos; }));
  }

  // An overdue report stays at the top, with when it was due and the last word of its order.
  TEST_METHOD(AnOverdueReportStaysAtTheTopOfWhatsComing)
  {
    SeatBench bench;
    CommonLogic::Order order;
    order.id = 1;
    order.kind = CommonLogic::OrderKind::Operation;
    order.recipient = HOME_SQUADRON_COMMAND;
    order.sent = bench.Now() - SimDuration::Hours(10);
    order.operation.target = BodyId{0};
    bench.View().Record(order, {order.sent, order.sent, order.sent, order.sent, false},
                        {CommonLogic::Expectation{CommonLogic::OperationMoment::Leaves, bench.Now() - SimDuration::Hours(3),
                                                  bench.Now() - SimDuration::Hours(2), std::nullopt, false},
                         CommonLogic::Expectation{CommonLogic::OperationMoment::Arrives, bench.Now() + SimDuration::Hours(1),
                                                  bench.Now() + SimDuration::Hours(1), std::nullopt, false}});
    const GameApp::SeatFeed feed = bench.Feed();
    const std::vector<GameApp::ComingRow> rows = GameApp::ComingRows(feed, {});
    Assert::AreEqual(std::size_t{2}, rows.size());
    Assert::IsTrue(rows[0].overdue && rows[0].shape == NeuronClient::Glyph::Triangle);
    Assert::AreEqual(std::wstring(L"Overdue"), GameApp::DayHeading(rows[0], feed.now));
    Assert::IsTrue(rows[0].text.find(L"It was due") != std::wstring::npos && rows[0].text.find(L"last word") != std::wstring::npos);
    Assert::IsFalse(rows[1].overdue);
  }

  // The strips of S5.3 stand on What's coming, both from two panes up, one at a time on a phone; and
  // on no other screen.
  TEST_METHOD(TheStripsStandOnWhatsComingOnly)
  {
    SeatBench bench;
    for (const NeuronClient::Size viewport : {TABLET, DESKTOP})
    {
      Harness harness(viewport);
      static_cast<void>(harness.Frame(bench.Feed(), bench.Orders()));
      Assert::IsFalse(harness.Shows(L"Next 24 hours"), L"not on the desk");
      static_cast<void>(harness.Frame(bench.Feed(), bench.Orders(), {Key(NeuronClient::Key::Number, 3)}));
      static_cast<void>(harness.Frame(bench.Feed(), bench.Orders()));
      AssertShows(harness, L"Next 24 hours");
      AssertShows(harness, L"Next 14 days");
    }

    Harness phone(PHONE);
    static_cast<void>(phone.Frame(bench.Feed(), bench.Orders(), {Key(NeuronClient::Key::Number, 3)}));
    static_cast<void>(phone.Frame(bench.Feed(), bench.Orders()));
    AssertShows(phone, L"24 h");
    AssertShows(phone, L"14 days");
    Assert::IsFalse(phone.Shows(L"Next 24 hours"));
  }
};

// The doctrine the seat knows: the brief's, with the changes its regions have confirmed.
TEST_CLASS(SeatReadingTests)
{
public:
  TEST_METHOD(AConfirmedChangeIsTheRegionsAndOneInFlightIsNot)
  {
    SeatBench bench;
    const CommonLogic::BriefRegion& pale = bench.Brief().regions[2];
    CommonLogic::Order odds;
    odds.id = 1;
    odds.kind = CommonLogic::OrderKind::SetAcceptedOdds;
    odds.recipient = PALE;
    odds.odds = CommonLogic::AcceptedOdds::Any;
    CommonLogic::Order standing;
    standing.id = 2;
    standing.kind = CommonLogic::OrderKind::SetStandingAnswer;
    standing.recipient = PALE;
    standing.response = CommonLogic::Response::EvacuateAndScuttle;
    bench.View().Record(odds, {Tuesday(12, 5), Tuesday(17, 5), Tuesday(12, 5), Tuesday(17, 5), false});
    bench.View().Record(standing, {Tuesday(12, 5), Tuesday(17, 5), Tuesday(12, 5), Tuesday(17, 5), false});
    CommonLogic::Message acknowledged;
    acknowledged.payload = CommonLogic::Acknowledgement{1};
    bench.View().Receive(acknowledged, Tuesday(17, 5));

    const GameApp::KnownDoctrine known = GameApp::KnownDoctrineOf(pale, bench.View());
    Assert::IsTrue(known.odds == CommonLogic::AcceptedOdds::Any);
    // Not yet confirmed: the region holds, as it began.
    Assert::IsTrue(known.doctrine.AnswerTo(CommonLogic::SituationKind::SettlementUnderAssault) == CommonLogic::Response::Hold);
    Assert::AreEqual(std::size_t{1}, known.inFlight.size());
    Assert::AreEqual(L"Settlement under assault: evacuate and scuttle — in force there 12:05, confirmed here 17:05",
                     GameApp::ChangeText(known.inFlight[0], bench.Now()).c_str());
  }

  // A threat whose clock waits on a siege nobody has heard begin reads "Watch: no siege heard", on
  // doctrine's row and on the row of an answer sent now, and not "too late" (the owner's decision of
  // 5 December 2026). The same ledger without the watch is too late.
  TEST_METHOD(AThreatWithNoSiegeHeardReadsAsWatched)
  {
    const SimTime now = Tuesday(7, 5);
    CommonLogic::LedgerRow answered;
    answered.event = CommonLogic::LedgerEvent::Answered;
    answered.there = Tuesday(2, 33);
    answered.here = Tuesday(2, 34);
    answered.earliest = true;
    answered.mark = CommonLogic::LedgerMark::NoSiegeHeard;
    CommonLogic::LedgerRow lands;
    lands.event = CommonLogic::LedgerEvent::OrderLands;
    lands.there = Tuesday(7, 6);
    lands.here = now;
    CommonLogic::Ledger ledger;
    ledger.rows = {answered, lands};
    const std::vector<GameApp::LedgerRowText> watched = GameApp::LedgerText(ledger, now, L"Brask");
    Assert::AreEqual(L"Watch: no siege heard", watched[0].mark.c_str());
    Assert::AreEqual(L"Watch: no siege heard", watched[1].mark.c_str());

    ledger.rows[0].mark = CommonLogic::LedgerMark::NotYetHeard;
    Assert::AreEqual(L"too late", GameApp::LedgerText(ledger, now, L"Brask")[1].mark.c_str());
  }

  // The top bar names the ship the seat rides with (Interface.md 5.1): "aboard the court ship", and
  // in its popover where the ship is bound and when it arrives, or where it is docked. A seat that
  // rides with no force is where it is, as the delay bar says it.
  TEST_METHOD(TheTopBarSaysWhichShipTheSeatRides)
  {
    const SeatBench bench;
    GameApp::SeatFeed feed = bench.Feed();
    Assert::AreEqual(L"at Halla", GameApp::AboardText(feed).c_str());
    Assert::AreEqual(L"at Halla", GameApp::SeatPlaceText(feed).c_str());

    CommonLogic::SeatBrief brief = bench.Brief();
    constexpr CommonLogic::ForceId COURT_SHIP{4};
    brief.forces.push_back({COURT_SHIP, PlaceId{9}, "the court ship"});
    brief.aboard = COURT_SHIP;
    feed.brief = &brief;
    Assert::AreEqual(L"aboard the court ship", GameApp::AboardText(feed).c_str());
    Assert::AreEqual(L"aboard the court ship at Halla", GameApp::SeatPlaceText(feed).c_str());

    CommonLogic::Flight flight;
    flight.from = feed.location.body;
    flight.to = Body(*feed.system, "Vesper Works");
    flight.departure = Tuesday(7, 0);
    flight.arrival = Tuesday(31, 0);
    feed.location.flight = flight;
    Assert::AreEqual(L"aboard the court ship", GameApp::AboardText(feed).c_str());
    Assert::AreEqual(L"aboard the court ship, bound for Vesper Works, arriving Wed 07:00", GameApp::SeatPlaceText(feed).c_str());
    Assert::AreEqual(L"on the way to Vesper Works, arriving Wed 07:00", GameApp::WhereText(feed).c_str());
  }

  // All quiet with something due, and something handled (Interface.md 5.2, rule 6): "Since {last
  // visit}: …", the start of the last visit from VisitTracker; before any visit has ended, "Lately".
  TEST_METHOD(AllQuietSaysWhatWasHandledSinceTheLastVisit)
  {
    const SeatBench bench;
    GameApp::SeatFeed feed = bench.Feed();
    CommonLogic::Briefing briefing = GameApp::ReadSeatBriefing(feed);
    std::erase_if(briefing.cards, [](const CommonLogic::BriefingCard& _card)
                  { return _card.group != CommonLogic::BriefingGroup::HandledForYou || _card.overdue; });
    Assert::IsFalse(briefing.cards.empty(), L"the Farpoint example has something handled for you");
    briefing.nextNews = Tuesday(12, 5);
    const std::wstring handled = GameApp::CardTextOf(briefing.cards.front(), feed).title;

    GameApp::Headline headline = GameApp::HeadlineOf(briefing, feed, 0);
    Assert::AreEqual(L"All quiet. Next news at 12:05.", headline.title.c_str());
    Assert::AreEqual((L"Nothing needs you. Lately: " + handled + L".").c_str(), headline.line.c_str());

    feed.lastVisit = Tuesday(-2, 40);
    headline = GameApp::HeadlineOf(briefing, feed, 0);
    Assert::AreEqual((L"Nothing needs you. Since Mon 22:40: " + handled + L".").c_str(), headline.line.c_str());
  }

  // A convoy is named by its route, from where it loaded to where it is bound (the owner's decision
  // of 5 December 2026): "the Pale Harbor–Halla convoy", and where two share the route, by when it
  // left as well. One no report has named is still its index, and the card's title reads the name.
  TEST_METHOD(AConvoyIsNamedByItsRoute)
  {
    const CommonLogic::StarSystem arden = CommonLogic::MakeArden();
    const BodyId harbor = Body(arden, "Pale Harbor");
    const BodyId halla = Body(arden, "Halla");
    const BodyId works = Body(arden, "Vesper Works");
    CommonLogic::PlaceView view;
    const auto threaten = [&](std::uint32_t _convoy, BodyId _from, SimTime _departure)
    {
      CommonLogic::Situation situation;
      situation.id = _convoy;
      situation.about = {CommonLogic::SituationKind::ConvoyThreatened, _convoy};
      situation.opened = Tuesday(6, 0);
      situation.actBy = Tuesday(20, 0);
      situation.convoy = CommonLogic::ConvoyPassage{_from, halla, _departure};
      CommonLogic::Message raised;
      raised.payload = CommonLogic::SituationReport{HOME, situation};
      view.Receive(raised, Tuesday(7, 0));
    };
    threaten(0, harbor, Tuesday(-3, 0));
    Assert::AreEqual(L"the Pale Harbor–Halla convoy", GameApp::ConvoyName(view, arden, 0).c_str());
    Assert::AreEqual(L"convoy 1", GameApp::ConvoyName(view, arden, 1).c_str());
    const std::wstring subject = GameApp::SubjectText(arden, {CommonLogic::SituationKind::ConvoyThreatened, 0}, &view);
    Assert::AreEqual(L"The Pale Harbor–Halla convoy in danger",
                     GameApp::SituationTitle(CommonLogic::SituationKind::ConvoyThreatened, subject, L"Home").c_str());
    Assert::AreEqual(L"What should the Pale Harbor–Halla convoy do?",
                     GameApp::QuestionOf(CommonLogic::SituationKind::ConvoyThreatened, subject, L"Home").c_str());

    threaten(1, works, Tuesday(0, 0));
    threaten(2, harbor, Tuesday(7, 0));
    Assert::AreEqual(L"the Vesper Works–Halla convoy", GameApp::ConvoyName(view, arden, 1).c_str());
    Assert::AreEqual(L"the Pale Harbor–Halla convoy of Mon 21:00", GameApp::ConvoyName(view, arden, 0).c_str());
    Assert::AreEqual(L"the Pale Harbor–Halla convoy of Tue 07:00", GameApp::ConvoyName(view, arden, 2).c_str());
  }

  TEST_METHOD(TimesLeaveOutTheDayOnlyOnTheSameDay)
  {
    const SimTime now = Tuesday(7, 5);
    Assert::AreEqual(L"12:05", GameApp::ClockText(Tuesday(12, 5), now).c_str());
    Assert::AreEqual(L"Wed 02:33", GameApp::ClockText(Tuesday(26, 33), now).c_str());
    Assert::AreEqual(L"Mon 20:59", GameApp::ClockText(Tuesday(-4, 59), now).c_str());
    Assert::AreEqual(L"20,000", GameApp::GroupedText(20'000).c_str());
    Assert::AreEqual(L"0.3 g", GameApp::ThrustText(300).c_str());
    Assert::AreEqual(L"1 g", GameApp::ThrustText(1'000).c_str());
  }

  TEST_METHOD(ReportsThatLandedBetweenVisitsAreCounted)
  {
    SeatBench bench;
    CommonLogic::Order order;
    order.id = 1;
    order.kind = CommonLogic::OrderKind::Operation;
    CommonLogic::Expectation early{CommonLogic::OperationMoment::Leaves, Tuesday(8, 0), Tuesday(8, 0), Tuesday(8, 0), false};
    CommonLogic::Expectation late{CommonLogic::OperationMoment::Arrives, Tuesday(12, 0), Tuesday(12, 0), Tuesday(12, 0), false};
    CommonLogic::Expectation unheard{CommonLogic::OperationMoment::Acts, Tuesday(13, 0), Tuesday(13, 0), std::nullopt, false};
    bench.View().Record(order, {}, {early, late, unheard});
    Assert::AreEqual(std::uint32_t{1}, GameApp::ReportsLanded(bench.View(), Tuesday(9, 0), Tuesday(12, 0)));
    Assert::AreEqual(std::uint32_t{2}, GameApp::ReportsLanded(bench.View(), Tuesday(7, 0), Tuesday(14, 0)));
  }
};

// The owner's answers of 5 December 2026 (ADR-015): End visit, the reveal, and the visit's row.
TEST_CLASS(VisitEndAndRevealTests)
{
public:
  TEST_METHOD(EndVisitEndsTheVisitAndAsksAtOnce)
  {
    constexpr std::int64_t WALL = 1'800'000'000'000;
    GameApp::VisitTracker visits;
    visits.Attend({WALL, SimTime::Start()});
    visits.EndNow({WALL + 60'000, SimTime::Milliseconds(60'000)});
    Assert::IsTrue(visits.Asking().has_value());
    Assert::IsTrue(visits.Asking().value_or(GameApp::Visit{}).endedBy == GameApp::VisitEnd::Chosen);
    Assert::AreEqual(WALL + 60'000, visits.Asking().value_or(GameApp::Visit{}).end.wallMilliseconds);
    Assert::IsFalse(visits.InVisit());
    visits.AnswerWantedThis(GameApp::Answer::Yes);
    visits.AnswerWantsNext(GameApp::Answer::No);
    Assert::AreEqual(std::size_t{1}, visits.TakeFinished().size());
    // With no visit in progress there is nothing to end.
    visits.EndNow({WALL + 120'000, SimTime::Milliseconds(120'000)});
    Assert::IsFalse(visits.Asking().has_value());
  }

  TEST_METHOD(TheRevealStopsTheRunCountingOnlyUnderDev)
  {
    GameApp::RunMarks marks;
    Assert::IsFalse(GameApp::DevControls(false).RevealTruth(marks));
    Assert::IsTrue(marks.counting);
    Assert::IsTrue(GameApp::DevControls(true).RevealTruth(marks));
    Assert::IsFalse(marks.counting);
  }

  TEST_METHOD(TheDeveloperPageAsksForTheReveal)
  {
    GameApp::DevScreen screen;
    NeuronClient::Ui ui(FakeMeasure);
    NeuronClient::DrawList draw;
    ui.Begin({TABLET, {10.0, true}, {}}, draw);
    static_cast<void>(screen.Show(ui, ui.Bounds(), 1, GameApp::RunMarks{}, SimTime::Start(), L""));
    ui.End();
    InputEvent tap;
    tap.kind = NeuronClient::InputKind::Tap;
    for (const NeuronClient::TextItem& item : draw.Texts())
    {
      if (item.text == L"Write the truth to the run folder")
      {
        tap.position = {(item.bounds.left + item.bounds.right) * 0.5f, (item.bounds.top + item.bounds.bottom) * 0.5f};
      }
    }
    const std::vector<InputEvent> input = {tap};
    draw.Clear();
    ui.Begin({TABLET, {10.0, true}, input}, draw);
    const GameApp::DevAction action = screen.Show(ui, ui.Bounds(), 1, GameApp::RunMarks{}, SimTime::Start(), L"");
    ui.End();
    Assert::IsTrue(action.revealTruth);
  }

  TEST_METHOD(AVisitsRowCarriesItsCountsAnswersAndMarks)
  {
    GameApp::Visit visit;
    visit.start = {0, Tuesday(7, 0)};
    visit.end = {0, Tuesday(7, 30)};
    visit.wantedThis = GameApp::Answer::Yes;
    GameApp::RunMarks marks;
    marks.counting = false;
    marks.delayScaleHundredths = 500;
    const CommonLogic::VisitRecord record = GameApp::MakeVisitRecord(visit, marks, {3, 2, 1, true}, {});
    Assert::AreEqual(Tuesday(7, 30).InMilliseconds(), record.end.InMilliseconds());
    Assert::AreEqual(std::uint32_t{3}, record.entriesShown);
    Assert::AreEqual(std::uint32_t{2}, record.actionsTaken);
    Assert::AreEqual(std::uint32_t{1}, record.expectedReportsLanded);
    // What's coming holds both the expected list and the timeline (S4.16).
    Assert::IsTrue(record.expectedOpenedWithNothingToDecide && record.timelineOpenedWithNothingToDecide);
    Assert::IsTrue(record.wantedThisVisit == std::optional<bool>{true} && !record.wantsNextVisit.has_value());
    Assert::IsFalse(record.counts);
    Assert::AreEqual(500, record.delayScaleHundredths);
  }

  // Visits.csv starts with its header and numbers each visit after the rows already there.
  TEST_METHOD(VisitsAreAddedToVisitsCsvInOrder)
  {
    const std::filesystem::path folder = std::filesystem::temp_directory_path() / L"VectorZeroVisitsTest";
    std::error_code error;
    std::filesystem::remove_all(folder, error);
    Assert::IsTrue(std::filesystem::create_directories(folder, error));

    CommonLogic::VisitRecord first;
    first.start = Tuesday(7, 0);
    first.end = Tuesday(7, 30);
    first.delayScaleHundredths = 100;
    CommonLogic::VisitRecord second = first;
    second.start = Tuesday(9, 0);
    second.end = Tuesday(9, 10);
    Assert::IsTrue(GameApp::AppendVisit(folder, first));
    Assert::IsTrue(GameApp::AppendVisit(folder, second));

    std::ifstream file(folder / GameApp::VISITS_FILE_NAME, std::ios::binary);
    const std::string text((std::istreambuf_iterator<char>(file)), std::istreambuf_iterator<char>());
    file.close();
    CommonLogic::VisitRecord numberedFirst = first;
    numberedFirst.visit = 1;
    CommonLogic::VisitRecord numberedSecond = second;
    numberedSecond.visit = 2;
    const std::string expected = std::string(CommonLogic::VisitsHeader()) + "\r\n" + CommonLogic::FormatVisit(numberedFirst) + "\r\n" +
                                 CommonLogic::FormatVisit(numberedSecond) + "\r\n";
    Assert::AreEqual(expected.c_str(), text.c_str());
    std::filesystem::remove_all(folder, error);
  }
};

} // namespace GameAppTests
