#include "pch.h"

#include "Arden.h"
#include "Briefing.h"
#include "BriefingText.h"
#include "Catalogue.h"
#include "DevControls.h"
#include "DevScreen.h"
#include "DrawList.h"
#include "Flight.h"
#include "Ids.h"
#include "Ledger.h"
#include "Message.h"
#include "OperationPlan.h"
#include "Order.h"
#include "PlaceView.h"
#include "Pool.h"
#include "Report.h"
#include "ResponseBudget.h"
#include "RunLog.h"
#include "RunMarks.h"
#include "SeatBrief.h"
#include "SeatFeed.h"
#include "SeatReading.h"
#include "SeatText.h"
#include "Sensing.h"
#include "SimTime.h"
#include "Situation.h"
#include "TemperamentPreset.h"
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
    orders.submit = [this](const CommonLogic::OrderRequest& _request, CommonLogic::OrderOrigin /*_origin*/) { return Submit(_request); };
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

/// A 13-inch tablet, at ten pixels to the millimetre.
constexpr NeuronClient::Size TABLET = {2'750.0f, 1'830.0f};

} // namespace

// The doctrine the seat knows: the brief's, with the changes its regions have confirmed.
TEST_CLASS(SeatReadingTests)
{
public:
  // C-43 (ADR-055): a colony in the seat's brief is named as the brief names it, where the client read
  // "Region 3" before, and its standing answers and odds are the preset of the temperament the seat
  // chartered until the seat changes them.
  TEST_METHOD(AColonyInTheBriefIsNamedByItAndStandsByItsCharteredPreset)
  {
    const CommonLogic::StarSystem valen = CommonLogic::MakeSystem(CommonLogic::SystemKind::Valen);
    const CommonLogic::BodyId cradle = valen.FindBody("Cradle").value_or(CommonLogic::BodyId{});
    const CommonLogic::BodyId marrow = valen.FindBody("Marrow").value_or(CommonLogic::BodyId{});
    const CommonLogic::TemperamentPreset bold = CommonLogic::PresetOf(CommonLogic::Temperament::Bold);
    CommonLogic::SeatBrief brief;
    brief.system = CommonLogic::SystemKind::Valen;
    brief.regions.push_back({CommonLogic::PlaceId{1},
                             "Cradle",
                             cradle,
                             {{cradle, CommonLogic::SettlementKind::Home}},
                             {},
                             {},
                             CommonLogic::DEFAULT_ACCEPTED_ODDS});
    brief.regions.push_back(
      {CommonLogic::PlaceId{3}, "Marrow", marrow, {{marrow, CommonLogic::SettlementKind::Outpost}}, {}, bold.doctrine, bold.odds});
    const CommonLogic::PlaceView view;
    GameApp::SeatFeed feed;
    feed.view = &view;
    feed.brief = &brief;
    feed.system = &valen;
    Assert::AreEqual(std::wstring(L"Marrow"), GameApp::RegionName(feed, CommonLogic::PlaceId{3}));
    Assert::AreEqual(std::wstring(L"Region 9"), GameApp::RegionName(feed, CommonLogic::PlaceId{9}), L"A region the brief does not list");
    const GameApp::KnownDoctrine known = GameApp::KnownDoctrineOf(brief.regions[1], view);
    Assert::IsTrue(known.odds == CommonLogic::AcceptedOdds::Evens);
    Assert::IsTrue(known.doctrine.AnswerTo(CommonLogic::SituationKind::SettlementThreatened) == CommonLogic::Response::RelieveAtOnce);
    Assert::IsTrue(known.inFlight.empty());
    const GameApp::KnownDoctrine home = GameApp::KnownDoctrineOf(brief.regions[0], view);
    Assert::IsTrue(home.odds == CommonLogic::DEFAULT_ACCEPTED_ODDS, L"The home region as it began");
  }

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

  TEST_METHOD(DecisionsSentInAVisitAreCountedAndAskingIsNotOne)
  {
    SeatBench bench;
    const auto send = [&bench](std::uint64_t _id, CommonLogic::OrderKind _kind, SimTime _sent)
    {
      CommonLogic::Order order;
      order.id = _id;
      order.kind = _kind;
      order.sent = _sent;
      bench.View().Record(order, {});
    };
    send(1, CommonLogic::OrderKind::Build, Tuesday(8, 0));
    send(2, CommonLogic::OrderKind::AskForDetail, Tuesday(8, 5));
    send(3, CommonLogic::OrderKind::TakeOpportunity, Tuesday(8, 10));
    send(4, CommonLogic::OrderKind::StartResearch, Tuesday(12, 0));
    // A visit from 08:00 to 08:10 holds both its ends, and the request for detail decides nothing.
    Assert::AreEqual(std::uint32_t{2}, GameApp::DecisionsSent(bench.View(), Tuesday(8, 0), Tuesday(8, 10)));
    // A visit in which the seat only asked is an empty one.
    Assert::AreEqual(std::uint32_t{0}, GameApp::DecisionsSent(bench.View(), Tuesday(8, 1), Tuesday(8, 9)));
    Assert::AreEqual(std::uint32_t{3}, GameApp::DecisionsSent(bench.View(), Tuesday(7, 0), Tuesday(14, 0)));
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
    const CommonLogic::VisitRecord record = GameApp::MakeVisitRecord(visit, marks, {2}, {});
    Assert::AreEqual(Tuesday(7, 30).InMilliseconds(), record.end.InMilliseconds());
    Assert::AreEqual(std::uint32_t{2}, record.actionsTaken);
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
    const CommonLogic::SimDuration desk = CommonLogic::RunStartSinceMonday(CommonLogic::SystemKind::Arden);
    Assert::IsTrue(GameApp::AppendVisit(folder, first, desk));
    Assert::IsTrue(GameApp::AppendVisit(folder, second, desk));

    std::ifstream file(folder / GameApp::VISITS_FILE_NAME, std::ios::binary);
    const std::string text((std::istreambuf_iterator<char>(file)), std::istreambuf_iterator<char>());
    file.close();
    CommonLogic::VisitRecord numberedFirst = first;
    numberedFirst.visit = 1;
    CommonLogic::VisitRecord numberedSecond = second;
    numberedSecond.visit = 2;
    const std::string expected = std::string(CommonLogic::VisitsHeader()) + "\r\n" + CommonLogic::FormatVisit(numberedFirst, desk) +
                                 "\r\n" + CommonLogic::FormatVisit(numberedSecond, desk) + "\r\n";
    Assert::AreEqual(expected.c_str(), text.c_str());
    std::filesystem::remove_all(folder, error);
  }

  // A Visits.csv begun by an older build, under another header, is set aside whole as Visits-old.csv
  // and a new file begun, whose visits are numbered after the old file's (ADR-038).
  TEST_METHOD(AVisitsCsvUnderAnotherHeaderIsSetAside)
  {
    const std::filesystem::path folder = std::filesystem::temp_directory_path() / L"VectorZeroVisitsSetAsideTest";
    std::error_code error;
    std::filesystem::remove_all(folder, error);
    Assert::IsTrue(std::filesystem::create_directories(folder, error));
    const std::string older = "visit,start,end,entries_shown\r\n1,a,b,0\r\n2,c,d,0\r\n";
    {
      std::ofstream file(folder / GameApp::VISITS_FILE_NAME, std::ios::binary);
      file.write(older.data(), static_cast<std::streamsize>(older.size()));
    }

    CommonLogic::VisitRecord visit;
    visit.start = Tuesday(7, 0);
    visit.end = Tuesday(7, 30);
    const CommonLogic::SimDuration desk = CommonLogic::RunStartSinceMonday(CommonLogic::SystemKind::Arden);
    Assert::IsTrue(GameApp::AppendVisit(folder, visit, desk));
    Assert::IsTrue(GameApp::AppendVisit(folder, visit, desk));

    std::ifstream setAside(folder / GameApp::OLD_VISITS_FILE_NAME, std::ios::binary);
    Assert::AreEqual(older.c_str(), std::string((std::istreambuf_iterator<char>(setAside)), std::istreambuf_iterator<char>()).c_str());
    setAside.close();
    std::ifstream file(folder / GameApp::VISITS_FILE_NAME, std::ios::binary);
    const std::string text((std::istreambuf_iterator<char>(file)), std::istreambuf_iterator<char>());
    file.close();
    CommonLogic::VisitRecord third = visit;
    third.visit = 3;
    CommonLogic::VisitRecord fourth = visit;
    fourth.visit = 4;
    const std::string expected = std::string(CommonLogic::VisitsHeader()) + "\r\n" + CommonLogic::FormatVisit(third, desk) + "\r\n" +
                                 CommonLogic::FormatVisit(fourth, desk) + "\r\n";
    Assert::AreEqual(expected.c_str(), text.c_str());
    std::filesystem::remove_all(folder, error);
  }
};

} // namespace GameAppTests
