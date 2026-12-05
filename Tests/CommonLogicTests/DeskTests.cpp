#include "pch.h"

#include "Arden.h"
#include "Briefing.h"
#include "Catalogue.h"
#include "Desk.h"
#include "Ledger.h"
#include "Message.h"
#include "OperationPlan.h"
#include "Order.h"
#include "PlaceView.h"
#include "Report.h"
#include "SimTime.h"
#include "Situation.h"
#include "StarSystem.h"
#include "Track.h"
#include "Tuning.h"
#include "Units.h"
#include "Vec2.h"

#include <algorithm>
#include <array>
#include <cstddef>
#include <cstdint>
#include <deque>
#include <optional>
#include <span>
#include <stdexcept>
#include <string_view>
#include <utility>
#include <variant>
#include <vector>

using namespace Microsoft::VisualStudio::CppUnitTestFramework;
using CommonLogic::BodyId;
using CommonLogic::DeskGroup;
using CommonLogic::PlaceId;
using CommonLogic::RegionReportKind;
using CommonLogic::SimDuration;
using CommonLogic::SimTime;
using CommonLogic::SituationKind;

namespace CommonLogicTests
{

namespace
{

constexpr PlaceId HOME{0};
constexpr PlaceId PALE{2};

/// The seat at Halla, Tuesday 07:00, with Home's governor at Halla and the Pale's five light-hours
/// away at Pale Harbor.
class DeskBench
{
public:
  DeskBench()
    : m_arden(CommonLogic::MakeArden()),
      m_halla(Body("Halla")),
      m_paleHarbor(Body("Pale Harbor")),
      m_regions{CommonLogic::DeskRegion{HOME, m_halla}, CommonLogic::DeskRegion{PALE, m_paleHarbor}}
  {
  }

  [[nodiscard]] static SimTime Now() noexcept
  {
    return SimTime::Start() + SimDuration::Days(1);
  }

  [[nodiscard]] BodyId Body(std::string_view _name) const
  {
    const std::optional<BodyId> body = m_arden.FindBody(_name);
    if (!body.has_value())
    {
      throw std::logic_error("Arden has no such body.");
    }
    return *body;
  }

  /// A situation of _region about _settlement, opened at _opened with act-by at _actBy, as it reached
  /// the seat now.
  CommonLogic::Situation& Raise(PlaceId _region, SituationKind _kind, std::string_view _settlement, SimTime _opened,
                                std::optional<SimTime> _actBy)
  {
    CommonLogic::Situation situation;
    situation.id = m_nextId++;
    situation.about = {_kind, Body(_settlement).index};
    situation.opened = _opened;
    situation.actBy = _actBy;
    m_raised.push_back({_region, situation});
    return m_raised.back().situation;
  }

  [[nodiscard]] CommonLogic::Desk Read(std::span<const CommonLogic::InMotion> _inMotion = {},
                                       std::span<const CommonLogic::Opportunity> _opportunities = {})
  {
    for (const CommonLogic::SituationReport& report : m_raised)
    {
      CommonLogic::Message message;
      message.payload = report;
      m_view.Receive(message, Now());
    }
    m_raised.clear();
    CommonLogic::DeskInputs inputs;
    inputs.now = Now();
    inputs.seat = {m_halla, std::nullopt};
    inputs.regions = m_regions;
    inputs.inMotion = _inMotion;
    inputs.opportunities = _opportunities;
    return CommonLogic::ReadDesk(m_view, m_arden, inputs);
  }

  CommonLogic::PlaceView& View() noexcept
  {
    return m_view;
  }
  [[nodiscard]] const CommonLogic::StarSystem& System() const noexcept
  {
    return m_arden;
  }

  /// A report of _contact, seen at _seen (now unless given), coasting, as far from _settlement as a
  /// warship from rest at the thrust ceiling flies in _flight: the soonest it can arrive is _flight
  /// after it was seen. Returns that soonest arrival as the seat works it out.
  SimTime Sight(CommonLogic::ForceId _contact, std::string_view _settlement, SimDuration _flight, SimTime _seen = Now())
  {
    const BodyId settlement = Body(_settlement);
    const double seconds = _flight.InSeconds();
    const double meters =
      0.5 * CommonLogic::AccelerationMetersPerSecondSquared(CommonLogic::WARSHIP_THRUST_CEILING_MILLI_G) * seconds * seconds;
    CommonLogic::TrackReport report;
    report.contact = _contact;
    report.inView = true;
    report.lightLeft = _seen;
    report.positionMeters = m_arden.BodyPositionAt(settlement, _seen.InSeconds()) + CommonLogic::Vec2{meters, 0.0};
    m_view.Receive(report, Now());
    return CommonLogic::EarliestArrival(report, m_arden, settlement);
  }

private:
  CommonLogic::StarSystem m_arden;
  BodyId m_halla;
  BodyId m_paleHarbor;
  std::array<CommonLogic::DeskRegion, 2> m_regions;
  CommonLogic::PlaceView m_view;
  std::deque<CommonLogic::SituationReport> m_raised; // a deque, so that what Raise returns stays put
  std::uint32_t m_nextId = 0;
};

[[nodiscard]] std::vector<DeskGroup> Groups(const CommonLogic::Desk& _desk)
{
  std::vector<DeskGroup> groups;
  groups.reserve(_desk.entries.size());
  for (const CommonLogic::DeskEntry& entry : _desk.entries)
  {
    groups.push_back(CommonLogic::GroupOf(entry));
  }
  return groups;
}

/// The region line of _region, which must be on the desk.
[[nodiscard]] const CommonLogic::RegionLine& RegionOf(const CommonLogic::Desk& _desk, PlaceId _region)
{
  for (const CommonLogic::DeskEntry& entry : _desk.entries)
  {
    if (const auto* line = std::get_if<CommonLogic::RegionLine>(&entry); line != nullptr && line->region == _region)
    {
      return *line;
    }
  }
  throw std::logic_error("The region has no line on the desk.");
}

[[nodiscard]] std::size_t CountOf(const CommonLogic::Desk& _desk, DeskGroup _group)
{
  std::size_t count = 0;
  for (const CommonLogic::DeskEntry& entry : _desk.entries)
  {
    if (CommonLogic::GroupOf(entry) == _group)
    {
      ++count;
    }
  }
  return count;
}

[[nodiscard]] SimTime In(SimDuration _duration)
{
  return DeskBench::Now() + _duration;
}

} // namespace

// MvpPlan S4.7: the desk of 3.5.
TEST_CLASS(DeskTests)
{
public:
  // In motion, decide, handled by doctrine, optional: whatever order the inputs come in.
  TEST_METHOD(TheFourGroupsAreInTheirOrder)
  {
    DeskBench bench;
    CommonLogic::Situation& handled =
      bench.Raise(PALE, SituationKind::UnknownContactInbound, "Farpoint", In(-SimDuration::Hours(5)), In(-SimDuration::Hours(5)));
    handled.applied = CommonLogic::Response::StandTo;
    static_cast<void>(bench.Raise(HOME, SituationKind::SupplyLow, "Halla", In(-SimDuration::Hours(1)), In(SimDuration::Days(2))));
    const std::array<CommonLogic::InMotion, 2> inMotion = {CommonLogic::InMotion{7, 0, In(SimDuration::Hours(3))},
                                                           CommonLogic::InMotion{4, 1, In(SimDuration::Hours(2))}};
    const std::array<CommonLogic::Opportunity, 1> opportunities = {CommonLogic::Opportunity{11}};

    const CommonLogic::Desk desk = bench.Read(inMotion, opportunities);
    const std::vector<DeskGroup> expected = {DeskGroup::InMotion, DeskGroup::InMotion, DeskGroup::Decide, DeskGroup::HandledByDoctrine,
                                             DeskGroup::Optional};
    Assert::IsTrue(Groups(desk) == expected);
    Assert::AreEqual(std::uint64_t{4}, std::get<CommonLogic::MotionLine>(desk.entries[0]).item.operation); // due first
    Assert::AreEqual(std::uint32_t{1}, std::get<CommonLogic::DecisionLine>(desk.entries[2]).situation);
    const CommonLogic::RegionLine& pale = std::get<CommonLogic::RegionLine>(desk.entries[3]);
    Assert::IsTrue(pale.region == PALE && pale.reports.size() == 1 && pale.reports[0].kind == RegionReportKind::DoctrineApplied);
    Assert::IsTrue(pale.reports[0].OpensInFull());
    Assert::AreEqual(std::uint64_t{11}, std::get<CommonLogic::OpportunityLine>(desk.entries[4]).opportunity.operation);
  }

  TEST_METHOD(AReportPastItsTimeIsOverdue)
  {
    DeskBench bench;
    const std::array<CommonLogic::InMotion, 4> inMotion = {
      CommonLogic::InMotion{1, 0, std::nullopt}, CommonLogic::InMotion{2, 0, In(SimDuration::Minutes(1))},
      CommonLogic::InMotion{3, 2, In(-SimDuration::Minutes(1))}, CommonLogic::InMotion{4, 0, DeskBench::Now()}};
    const CommonLogic::Desk desk = bench.Read(inMotion);
    const auto line = [&](std::size_t _index) { return std::get<CommonLogic::MotionLine>(desk.entries[_index]); };
    Assert::IsTrue(line(0).item.operation == 3 && line(0).overdue);
    Assert::IsTrue(line(1).item.operation == 4 && !line(1).overdue); // due now is not yet past
    Assert::IsTrue(line(2).item.operation == 2 && !line(2).overdue);
    Assert::IsTrue(line(3).item.operation == 1 && !line(3).overdue); // nothing expected comes last
  }

  // A window shorter than a waking gap is doctrine's from the start, near or far.
  TEST_METHOD(AShortWindowIsDoctrines)
  {
    DeskBench bench;
    const SimTime opened = In(-SimDuration::Minutes(10));
    const SimDuration shortWindow = SimDuration::Hours(CommonLogic::SHORT_WINDOW_HOURS) - SimDuration::Minutes(1);
    static_cast<void>(bench.Raise(HOME, SituationKind::SettlementUnderAssault, "Brask", opened, opened + shortWindow));
    static_cast<void>(
      bench.Raise(HOME, SituationKind::SettlementThreatened, "Tuve", opened, opened + SimDuration::Hours(CommonLogic::SHORT_WINDOW_HOURS)));

    const CommonLogic::Desk desk = bench.Read();
    Assert::AreEqual(std::size_t{1}, CountOf(desk, DeskGroup::Decide));
    Assert::AreEqual(std::uint32_t{1}, std::get<CommonLogic::DecisionLine>(desk.entries[0]).situation);
    const CommonLogic::RegionLine& home = RegionOf(desk, HOME);
    Assert::IsTrue(home.reports.size() == 1 && home.reports[0].kind == RegionReportKind::ShortWindow);
    Assert::IsFalse(home.reports[0].OpensInFull());
  }

  // At the Pale an order takes five hours to land: a long window it cannot reach is doctrine's too.
  TEST_METHOD(AnActByAnOrderCannotReachIsDoctrines)
  {
    DeskBench bench;
    const SimTime opened = In(-SimDuration::Hours(4));
    static_cast<void>(
      bench.Raise(PALE, SituationKind::SettlementThreatened, "Farpoint", opened, In(SimDuration::Hours(5) - SimDuration::Minutes(1))));
    static_cast<void>(
      bench.Raise(PALE, SituationKind::SettlementUnderAssault, "Pale Harbor", opened, In(SimDuration::Hours(5) + SimDuration::Minutes(1))));

    const CommonLogic::Desk desk = bench.Read();
    Assert::AreEqual(std::size_t{1}, CountOf(desk, DeskGroup::Decide));
    const CommonLogic::DecisionLine& decision = std::get<CommonLogic::DecisionLine>(desk.entries[0]);
    Assert::AreEqual(std::uint32_t{1}, decision.situation);
    Assert::AreEqual(5.0, (decision.lands - DeskBench::Now()).InHours(), 0.01);
    Assert::IsTrue(decision.leaveBy.has_value() && *decision.leaveBy >= DeskBench::Now());
    Assert::IsTrue(RegionOf(desk, PALE).reports[0].kind == RegionReportKind::TooLate);
  }

  // Decisions are listed by when their order must leave, which is not when they must land; the line
  // that ends the desk names the earliest moment of the first two groups.
  TEST_METHOD(NothingKnownNeedsYouBeforeTheEarliestDeadline)
  {
    DeskBench bench;
    const SimTime opened = In(-SimDuration::Hours(1));
    static_cast<void>(bench.Raise(HOME, SituationKind::SupplyLow, "Halla", opened, In(SimDuration::Hours(10))));
    static_cast<void>(bench.Raise(PALE, SituationKind::SettlementThreatened, "Farpoint", opened, In(SimDuration::Hours(12))));
    const std::array<CommonLogic::InMotion, 1> later = {CommonLogic::InMotion{1, 0, In(SimDuration::Hours(9))}};

    const CommonLogic::Desk desk = bench.Read(later);
    const CommonLogic::DecisionLine& first = std::get<CommonLogic::DecisionLine>(desk.entries[1]);
    const CommonLogic::DecisionLine& second = std::get<CommonLogic::DecisionLine>(desk.entries[2]);
    Assert::IsTrue(first.region == PALE && second.region == HOME); // leave by 19:00 before 17:00 + 10 h
    Assert::IsTrue(desk.nothingNeedsYouBefore == first.leaveBy);
    Assert::AreEqual(7.0, (desk.nothingNeedsYouBefore.value_or(SimTime{}) - DeskBench::Now()).InHours(), 0.01);

    const std::array<CommonLogic::InMotion, 1> sooner = {CommonLogic::InMotion{1, 0, In(SimDuration::Hours(3))}};
    Assert::IsTrue(bench.Read(sooner).nothingNeedsYouBefore == In(SimDuration::Hours(3)));
  }

  // What the seat has answered leaves the decisions; what nothing answered, and a fall, stay under
  // their region.
  TEST_METHOD(AnsweredAndEndedSituationsAndLastTransmissionsAreUnderTheirRegion)
  {
    DeskBench bench;
    const SimTime opened = In(-SimDuration::Hours(1));
    CommonLogic::Situation& answered = bench.Raise(PALE, SituationKind::SettlementThreatened, "Farpoint", opened, In(SimDuration::Days(1)));
    CommonLogic::Situation& ended = bench.Raise(PALE, SituationKind::UnknownContactInbound, "Farpoint", opened, In(SimDuration::Days(1)));
    ended.ended = In(-SimDuration::Minutes(30));
    CommonLogic::Situation& byOrder =
      bench.Raise(PALE, SituationKind::SettlementUnderAssault, "Pale Harbor", opened, In(SimDuration::Days(1)));
    byOrder.applied = CommonLogic::Response::Hold;
    byOrder.byOrder = true;

    CommonLogic::Order answer;
    answer.id = 1;
    answer.kind = CommonLogic::OrderKind::Answer;
    answer.recipient = PALE;
    answer.sent = DeskBench::Now();
    answer.response = CommonLogic::Response::RelieveAtOnce;
    answer.premise = answered.about;
    CommonLogic::OrderMoments moments;
    moments.lands = In(SimDuration::Hours(5));
    bench.View().Record(answer, moments);

    CommonLogic::LastTransmission last;
    last.settlement = bench.Body("Farpoint");
    last.fell = In(-SimDuration::Hours(6));
    CommonLogic::Message fell;
    fell.payload = last;
    bench.View().Receive(fell, DeskBench::Now());

    const CommonLogic::Desk desk = bench.Read();
    Assert::AreEqual(std::size_t{0}, CountOf(desk, DeskGroup::Decide));
    Assert::IsFalse(desk.nothingNeedsYouBefore.has_value());
    const CommonLogic::RegionLine& pale = RegionOf(desk, PALE);
    const std::vector<RegionReportKind> expected = {RegionReportKind::AnswerSent, RegionReportKind::EndedUnanswered,
                                                    RegionReportKind::AnsweredByOrder, RegionReportKind::LastTransmission};
    Assert::AreEqual(expected.size(), pale.reports.size());
    for (std::size_t index = 0; index < expected.size(); ++index)
    {
      Assert::IsTrue(pale.reports[index].kind == expected[index]);
    }
    Assert::IsTrue(pale.reports[3].OpensInFull());
  }

  // A threat answered when the clock starts has no act-by of its own; the desk bounds it by the
  // soonest the contact can arrive. At Farpoint that is the sighting and 34 minutes, past, but word
  // of a siege begun then would take five hours to reach Halla: not yet watched, and too short a
  // window to wait for the seat. A sensor at Brask that saw a dark contact twelve and a half hours
  // out leaves time to decide.
  TEST_METHOD(AThreatThatWaitsForTheClockIsBoundedByTheArrival)
  {
    DeskBench bench;
    bench.View().SetCover({CommonLogic::SensorCover{bench.Body("Farpoint"), {0.0, 0.0, 20'000'000.0}},
                           CommonLogic::SensorCover{bench.Body("Brask"), {0.0, 0.0, 10'000'000'000.0}}});
    static_cast<void>(bench.Raise(PALE, SituationKind::SettlementThreatened, "Farpoint", In(-SimDuration::Hours(5)), std::nullopt));
    static_cast<void>(bench.Raise(HOME, SituationKind::SettlementThreatened, "Brask", In(-SimDuration::Hours(1)), std::nullopt));

    const CommonLogic::Desk desk = bench.Read();
    Assert::AreEqual(std::size_t{1}, CountOf(desk, DeskGroup::Decide));
    const CommonLogic::DecisionLine& brask = std::get<CommonLogic::DecisionLine>(desk.entries[0]);
    Assert::IsTrue(brask.region == HOME && brask.actByEstimated);
    Assert::AreEqual(11.5, (brask.actBy.value_or(SimTime{}) - DeskBench::Now()).InHours(), 0.1);
    Assert::IsTrue(RegionOf(desk, PALE).reports[0].kind == RegionReportKind::ShortWindow);
  }

  // An unknown contact inbound whose act-by the seat has not heard is estimated as doctrine would
  // set it, two hours before the soonest the contact can arrive (MvpPlan 3.11), and not at the
  // arrival: one that can arrive seven hours after it opened has a window of five, which is
  // doctrine's, and one that can arrive in nine is offered, by the estimate.
  TEST_METHOD(AnInboundActByIsEstimatedTwoHoursBeforeTheArrival)
  {
    DeskBench bench;
    const SimTime opened = DeskBench::Now();
    CommonLogic::Situation& sooner = bench.Raise(HOME, SituationKind::UnknownContactInbound, "Brask", opened, std::nullopt);
    sooner.contact = CommonLogic::ForceId{5};
    CommonLogic::Situation& later = bench.Raise(HOME, SituationKind::UnknownContactInbound, "Tuve", opened, std::nullopt);
    later.contact = CommonLogic::ForceId{6};
    const SimTime soonerArrives = bench.Sight(CommonLogic::ForceId{5}, "Brask", SimDuration::Hours(7));
    const SimTime laterArrives = bench.Sight(CommonLogic::ForceId{6}, "Tuve", SimDuration::Hours(9));
    const SimDuration margin = SimDuration::Hours(CommonLogic::INBOUND_ACT_BY_HOURS);

    const CommonLogic::Desk desk = bench.Read();
    Assert::AreEqual(std::size_t{1}, CountOf(desk, DeskGroup::Decide));
    const CommonLogic::DecisionLine& decision = std::get<CommonLogic::DecisionLine>(desk.entries[0]);
    Assert::IsTrue(decision.situation == 1 && decision.actByEstimated && decision.actBy == laterArrives - margin);
    Assert::IsTrue(RegionOf(desk, HOME).reports[0].kind == RegionReportKind::ShortWindow);

    // The ledger reads the same estimate, as the soonest doctrine can answer.
    const CommonLogic::SituationReading& reading = bench.View().Situations()[0];
    const CommonLogic::LedgerInputs inputs{
      DeskBench::Now(), {{bench.Body("Halla"), std::nullopt}, bench.Body("Halla")}, CommonLogic::SettlementKind::Outpost};
    const CommonLogic::Ledger ledger = CommonLogic::ReadLedger(bench.View(), reading, bench.System(), inputs);
    bool answered = false;
    for (const CommonLogic::LedgerRow& row : ledger.rows)
    {
      if (row.event == CommonLogic::LedgerEvent::Answered)
      {
        answered = true;
        Assert::IsTrue(row.there == soonerArrives - margin && row.earliest);
      }
    }
    Assert::IsTrue(answered);

    // And the Briefing reads it as the desk does.
    const std::optional<CommonLogic::ActBy> briefed = CommonLogic::ActByOf(bench.View(), reading.report.situation, bench.System());
    Assert::IsTrue(briefed.has_value() && briefed->estimated && briefed->at == soonerArrives - margin);
  }

  // A threat to a settlement names no contact. Without a siege it is bounded by the contacts inbound
  // to the settlement that the seat holds, and not by the settlement's shortest warning, which with
  // no sensor near is nothing at all: a contact twelve hours out leaves time to decide.
  TEST_METHOD(AThreatIsBoundedByTheContactsInboundToIt)
  {
    DeskBench bench;
    const SimTime opened = DeskBench::Now();
    CommonLogic::Situation& inbound =
      bench.Raise(HOME, SituationKind::UnknownContactInbound, "Brask", opened, opened + SimDuration::Hours(10));
    inbound.contact = CommonLogic::ForceId{5};
    static_cast<void>(bench.Raise(HOME, SituationKind::SettlementThreatened, "Brask", opened, std::nullopt));
    const SimTime arrives = bench.Sight(CommonLogic::ForceId{5}, "Brask", SimDuration::Hours(12));

    const CommonLogic::Desk desk = bench.Read();
    Assert::AreEqual(std::size_t{2}, CountOf(desk, DeskGroup::Decide));
    for (std::size_t index = 0; index < 2; ++index)
    {
      const CommonLogic::DecisionLine& decision = std::get<CommonLogic::DecisionLine>(desk.entries[index]);
      if (decision.situation == 1)
      {
        Assert::IsTrue(decision.actByEstimated && decision.actBy == arrives);
      }
    }
  }

  // A threat whose bound has passed with no siege heard is watched: its contact could have arrived,
  // no siege has been heard, and standing orders hold, so it is neither a decision nor too late (the
  // owner's decision of 5 December 2026). The ledger's row for doctrine's answer reads the same. A
  // minute before its bound passes, the same threat is still a decision.
  TEST_METHOD(AThreatWhoseArrivalHasPassedUnheardIsWatched)
  {
    for (const SimDuration flight : {SimDuration::Hours(12), SimDuration::Hours(14) + SimDuration::Minutes(1)})
    {
      DeskBench bench;
      const SimTime opened = DeskBench::Now() - SimDuration::Hours(14);
      CommonLogic::Situation& inbound =
        bench.Raise(HOME, SituationKind::UnknownContactInbound, "Brask", opened, opened + SimDuration::Hours(10));
      inbound.contact = CommonLogic::ForceId{5};
      static_cast<void>(bench.Raise(HOME, SituationKind::SettlementThreatened, "Brask", opened, std::nullopt));
      const SimTime arrives = bench.Sight(CommonLogic::ForceId{5}, "Brask", flight, opened);
      const bool passed = arrives <= DeskBench::Now();

      const CommonLogic::Desk desk = bench.Read();
      const CommonLogic::RegionLine& home = RegionOf(desk, HOME);
      const auto watched = std::ranges::find_if(home.reports, [&](const CommonLogic::RegionReport& _report)
                                                { return bench.View().Situations()[_report.reading].report.situation.id == 1; });
      Assert::AreEqual(passed, watched != home.reports.end() && watched->kind == RegionReportKind::NoSiegeHeard);
      Assert::AreEqual(passed ? std::size_t{0} : std::size_t{1}, CountOf(desk, DeskGroup::Decide));

      const CommonLogic::SituationReading& threat = bench.View().Situations()[1];
      const BodyId halla = bench.Body("Halla");
      const CommonLogic::LedgerInputs inputs{DeskBench::Now(), {{halla, std::nullopt}, halla}, CommonLogic::SettlementKind::Outpost};
      const CommonLogic::Ledger ledger = CommonLogic::ReadLedger(bench.View(), threat, bench.System(), inputs);
      const auto answered = std::ranges::find_if(ledger.rows, [](const CommonLogic::LedgerRow& _row)
                                                 { return _row.event == CommonLogic::LedgerEvent::Answered; });
      Assert::IsTrue(answered != ledger.rows.end() && answered->there == arrives && answered->earliest);
      Assert::AreEqual(passed, answered->mark == CommonLogic::LedgerMark::NoSiegeHeard);
    }
  }

  TEST_METHOD(TheOperationsInMotionAreReadFromTheSeatsView)
  {
    const SimTime now = DeskBench::Now();
    const PlaceId wing{20};
    const PlaceId patrol{21};
    const auto mark = [&](CommonLogic::OperationMoment _moment, std::int64_t _dueHours)
    {
      CommonLogic::Expectation expectation;
      expectation.moment = _moment;
      expectation.at = now + SimDuration::Hours(_dueHours - 1);
      expectation.due = now + SimDuration::Hours(_dueHours);
      return expectation;
    };
    CommonLogic::PlaceView view;
    const auto send = [&](std::uint64_t _id, PlaceId _recipient, std::vector<CommonLogic::Expectation> _marks)
    {
      CommonLogic::Order order;
      order.id = _id;
      order.kind = CommonLogic::OrderKind::Operation;
      order.recipient = _recipient;
      order.sent = now;
      view.Record(order, {}, std::move(_marks));
    };
    const auto receive = [&](CommonLogic::MessagePayload _payload)
    {
      CommonLogic::Message message;
      message.payload = std::move(_payload);
      view.Receive(message, now);
    };
    const auto report = [&](std::uint64_t _order, CommonLogic::OperationMoment _moment, bool _failed)
    {
      CommonLogic::OperationReport operationReport;
      operationReport.order = _order;
      operationReport.moment = _moment;
      operationReport.at = now;
      operationReport.failed = _failed;
      receive(operationReport);
    };
    using CommonLogic::OperationMoment;

    send(1, wing, {mark(OperationMoment::Leaves, 1), mark(OperationMoment::Arrives, 9)}); // its first mark heard: in motion
    report(1, OperationMoment::Leaves, false);
    send(2, patrol, {mark(OperationMoment::Leaves, 2)}); // every mark heard: done
    report(2, OperationMoment::Leaves, false);
    send(3, patrol, {mark(OperationMoment::Leaves, 3), mark(OperationMoment::Arrives, 4)}); // could not leave
    report(3, OperationMoment::Leaves, true);
    send(4, patrol, {mark(OperationMoment::Leaves, -1)}); // never heard from: in motion, and overdue
    send(5, wing, {mark(OperationMoment::Leaves, 6)});    // sent to the wing, not yet landed: 1 is not superseded
    CommonLogic::Order chat;
    chat.id = 6;
    chat.recipient = patrol;
    view.Record(chat, {});

    std::vector<CommonLogic::InMotion> inMotion = CommonLogic::OperationsInMotion(view);
    Assert::AreEqual(std::size_t{3}, inMotion.size());
    Assert::IsTrue(inMotion[0].operation == 1 && inMotion[0].report == 1 && inMotion[0].due == now + SimDuration::Hours(9));
    Assert::IsTrue(inMotion[1].operation == 4 && inMotion[1].report == 0 && inMotion[1].due == now + SimDuration::Hours(-1));
    Assert::IsTrue(inMotion[2].operation == 5);

    receive(CommonLogic::Acknowledgement{5});
    inMotion = CommonLogic::OperationsInMotion(view);
    Assert::AreEqual(std::size_t{2}, inMotion.size());
    Assert::IsTrue(inMotion[0].operation == 4 && inMotion[1].operation == 5);

    DeskBench bench;
    const CommonLogic::Desk desk = bench.Read(inMotion);
    Assert::AreEqual(std::size_t{2}, CountOf(desk, DeskGroup::InMotion));
    Assert::IsTrue(std::get<CommonLogic::MotionLine>(desk.entries[0]).overdue);
  }
};

} // namespace CommonLogicTests
