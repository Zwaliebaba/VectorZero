#include "pch.h"

#include "Arden.h"
#include "Briefing.h"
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
#include "Timeline.h"
#include "Track.h"
#include "Tuning.h"
#include "Vec2.h"

#include <array>
#include <cstddef>
#include <cstdint>
#include <optional>
#include <stdexcept>
#include <string_view>
#include <vector>

using namespace Microsoft::VisualStudio::CppUnitTestFramework;
using CommonLogic::BodyId;
using CommonLogic::PlaceId;
using CommonLogic::SimDuration;
using CommonLogic::SimTime;
using CommonLogic::StripPlacement;
using CommonLogic::TimelineItem;
using CommonLogic::TimelineKind;

namespace CommonLogicTests
{

namespace
{

// Tuesday 07:00, as the desk's tests have it.
constexpr SimTime NOW = SimTime::Milliseconds(CommonLogic::MILLISECONDS_PER_DAY);

[[nodiscard]] TimelineItem Moment(SimDuration _fromNow)
{
  TimelineItem item;
  item.at = NOW + _fromNow;
  return item;
}

[[nodiscard]] TimelineItem Span(SimDuration _fromNow, SimDuration _length)
{
  TimelineItem item;
  item.kind = TimelineKind::OrderInFlight;
  item.from = NOW + _fromNow;
  item.at = NOW + _fromNow + _length;
  return item;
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

/// A situation of _region about _settlement, as it reached the seat now.
void Hear(CommonLogic::PlaceView& _view, PlaceId _region, CommonLogic::Situation _situation)
{
  CommonLogic::Message message;
  message.payload = CommonLogic::SituationReport{_region, _situation};
  _view.Receive(message, NOW);
}

[[nodiscard]] CommonLogic::Situation Raised(std::uint32_t _id, CommonLogic::SituationKind _kind, BodyId _settlement, SimTime _opened,
                                            std::optional<SimTime> _actBy)
{
  CommonLogic::Situation situation;
  situation.id = _id;
  situation.about = {_kind, _settlement.index};
  situation.opened = _opened;
  situation.actBy = _actBy;
  return situation;
}

/// A dark contact seen 20,000 km from _settlement an hour ago.
void SeeNear(CommonLogic::PlaceView& _view, const CommonLogic::StarSystem& _system, std::uint16_t _contact, BodyId _settlement)
{
  CommonLogic::TrackReport report;
  report.contact = CommonLogic::ForceId{_contact};
  report.inView = true;
  report.lightLeft = NOW - SimDuration::Hours(1);
  report.positionMeters = _system.BodyPositionAt(_settlement, report.lightLeft.InSeconds()) + CommonLogic::Vec2{20'000'000.0, 0.0};
  _view.Receive(report, NOW - SimDuration::Minutes(30));
}

[[nodiscard]] std::size_t CountOf(const std::vector<TimelineItem>& _items, TimelineKind _kind)
{
  std::size_t count = 0;
  for (const TimelineItem& item : _items)
  {
    count += item.kind == _kind ? 1 : 0;
  }
  return count;
}

} // namespace

// MvpPlan S5.3: the two strips of the timeline.
TEST_CLASS(TimelineTests)
{
public:
  TEST_METHOD(AFiveHourDelayIsFiveTwentyFourthsOfTheFirstStrip)
  {
    const std::vector<TimelineItem> items = {Span(SimDuration::Hours(2), SimDuration::Hours(5))};
    const std::vector<StripPlacement> placed = CommonLogic::PlaceOnStrip(items, NOW, CommonLogic::NEXT_DAY_STRIP);
    Assert::AreEqual(std::size_t{1}, placed.size());
    Assert::AreEqual(2.0 / 24.0, placed[0].fromFraction, 1e-12);
    Assert::AreEqual(5.0 / 24.0, placed[0].atFraction - placed[0].fromFraction, 1e-12);
    Assert::IsFalse(placed[0].clippedFrom || placed[0].clippedAt);

    // On the fortnight's strip the same delay is fourteen times shorter.
    const std::vector<StripPlacement> fortnight = CommonLogic::PlaceOnStrip(items, NOW, CommonLogic::NEXT_FORTNIGHT_STRIP);
    Assert::AreEqual(5.0 / (24.0 * 14.0), fortnight[0].atFraction - fortnight[0].fromFraction, 1e-12);
  }

  TEST_METHOD(WhatIsOutsideAStripsWindowIsNotOnIt)
  {
    const std::vector<TimelineItem> items = {
      Moment(SimDuration::Hours(-1)), // passed
      Moment(SimDuration()),          // now: on it
      Moment(SimDuration::Hours(24)), // the end: on it
      Moment(SimDuration::Hours(24) + SimDuration::Milliseconds(1)),
      Moment(SimDuration::Days(3)),
      Span(SimDuration::Hours(-6), SimDuration::Hours(2)), // over before now
      Span(SimDuration::Hours(25), SimDuration::Hours(2)), // begins after the end
    };
    const std::vector<StripPlacement> day = CommonLogic::PlaceOnStrip(items, NOW, CommonLogic::NEXT_DAY_STRIP);
    Assert::AreEqual(std::size_t{2}, day.size());
    Assert::AreEqual(std::size_t{1}, day[0].item);
    Assert::AreEqual(0.0, day[0].atFraction);
    Assert::AreEqual(std::size_t{2}, day[1].item);
    Assert::AreEqual(1.0, day[1].atFraction);

    // The fortnight holds the three moments the day did not reach, and the late span.
    const std::vector<StripPlacement> fortnight = CommonLogic::PlaceOnStrip(items, NOW, CommonLogic::NEXT_FORTNIGHT_STRIP);
    Assert::AreEqual(std::size_t{5}, fortnight.size());
    Assert::AreEqual(std::size_t{6}, fortnight[4].item);
  }

  TEST_METHOD(ASpanAcrossAnEdgeIsCutToTheStrip)
  {
    const std::vector<TimelineItem> items = {Span(SimDuration::Hours(-3), SimDuration::Hours(5)),
                                             Span(SimDuration::Hours(20), SimDuration::Hours(10))};
    const std::vector<StripPlacement> placed = CommonLogic::PlaceOnStrip(items, NOW, CommonLogic::NEXT_DAY_STRIP);
    Assert::AreEqual(std::size_t{2}, placed.size());
    Assert::IsTrue(placed[0].clippedFrom && !placed[0].clippedAt);
    Assert::AreEqual(0.0, placed[0].fromFraction);
    Assert::AreEqual(2.0 / 24.0, placed[0].atFraction, 1e-12);
    Assert::IsTrue(!placed[1].clippedFrom && placed[1].clippedAt);
    Assert::AreEqual(1.0, placed[1].atFraction);
  }

  TEST_METHOD(ReportsDueComeFromTheOperationsInMotionAndAgreeWithTheDesk)
  {
    CommonLogic::PlaceView view;
    const auto send = [&](std::uint64_t _id, std::uint16_t _recipient, std::int64_t _dueHours)
    {
      CommonLogic::Order order;
      order.id = _id;
      order.kind = CommonLogic::OrderKind::Operation;
      order.recipient = CommonLogic::PlaceId{_recipient};
      order.sent = NOW - SimDuration::Hours(10);
      CommonLogic::Expectation mark;
      mark.moment = CommonLogic::OperationMoment::Leaves;
      mark.at = NOW + SimDuration::Hours(_dueHours - 1);
      mark.due = NOW + SimDuration::Hours(_dueHours);
      view.Record(order, {}, {mark});
    };
    send(1, 20, 5);  // due in five hours
    send(2, 21, -1); // due an hour ago and not heard: overdue

    const std::vector<TimelineItem> due = CommonLogic::ReportsDue(view, NOW);
    Assert::AreEqual(std::size_t{2}, due.size());
    Assert::IsTrue(due[0].kind == TimelineKind::ReportDue && due[0].subject == 1 && due[0].at == NOW + SimDuration::Hours(5));
    Assert::IsFalse(due[0].overdue);
    Assert::IsTrue(due[1].subject == 2 && due[1].overdue);

    // A report not yet due is on the strip at its time; the overdue one is pinned at now.
    const std::vector<StripPlacement> placed = CommonLogic::PlaceOnStrip(due, NOW, CommonLogic::NEXT_DAY_STRIP);
    Assert::AreEqual(std::size_t{2}, placed.size());
    Assert::AreEqual(5.0 / 24.0, placed[0].atFraction, 1e-12);
    Assert::IsTrue(placed[1].pinned && placed[1].atFraction == 0.0);
  }

  TEST_METHOD(AnOverdueReportIsPinnedAtNowAndSaysWhenItWasLastHeardOf)
  {
    CommonLogic::PlaceView view;
    CommonLogic::Order order;
    order.id = 9;
    order.kind = CommonLogic::OrderKind::Operation;
    order.recipient = PlaceId{20};
    order.sent = NOW - SimDuration::Hours(10);
    CommonLogic::Expectation mark;
    mark.at = NOW - SimDuration::Hours(3);
    mark.due = NOW - SimDuration::Hours(2);
    view.Record(order, {}, {mark});
    CommonLogic::Message acknowledgement;
    acknowledgement.payload = CommonLogic::Acknowledgement{9};
    view.Receive(acknowledgement, NOW - SimDuration::Hours(7));

    const std::vector<TimelineItem> due = CommonLogic::ReportsDue(view, NOW);
    Assert::AreEqual(std::size_t{1}, due.size());
    Assert::IsTrue(due[0].overdue && due[0].noWordSince == NOW - SimDuration::Hours(7));
    for (const SimDuration length : {CommonLogic::NEXT_DAY_STRIP, CommonLogic::NEXT_FORTNIGHT_STRIP})
    {
      const std::vector<StripPlacement> placed = CommonLogic::PlaceOnStrip(due, NOW, length);
      Assert::AreEqual(std::size_t{1}, placed.size());
      Assert::IsTrue(placed[0].pinned);
      Assert::AreEqual(0.0, placed[0].atFraction);
    }
  }

  TEST_METHOD(AnOrdersBarRunsFromSentToResultKnownWithTheDelayAsItsFirstStretch)
  {
    CommonLogic::PlaceView view;
    CommonLogic::Order order;
    order.id = 4;
    order.kind = CommonLogic::OrderKind::Answer;
    order.recipient = PlaceId{2};
    order.sent = NOW;
    CommonLogic::OrderMoments drafted;
    drafted.lands = NOW + SimDuration::Hours(5);
    drafted.acknowledged = NOW + SimDuration::Hours(10);
    drafted.done = NOW + SimDuration::Hours(5);
    drafted.resultKnown = NOW + SimDuration::Hours(10);
    view.Record(order, drafted);

    std::vector<TimelineItem> inFlight = CommonLogic::OrdersInFlight(view);
    Assert::AreEqual(std::size_t{1}, inFlight.size());
    const TimelineItem& bar = inFlight[0];
    Assert::IsTrue(bar.from == NOW && bar.at == NOW + SimDuration::Hours(10) && bar.subject == 4);
    Assert::AreEqual(std::size_t{3}, bar.marks.size());
    Assert::IsTrue(bar.marks[0].at == drafted.lands && bar.marks[1].at == drafted.acknowledged && bar.marks[2].at == drafted.done);
    Assert::IsFalse(bar.estimated || bar.marks[0].estimated);

    // Sent to lands is the five hours' delay: five twenty-fourths of the first strip.
    const double lands = CommonLogic::FractionOnStrip(bar.marks[0].at, NOW, CommonLogic::NEXT_DAY_STRIP);
    const std::vector<StripPlacement> placed = CommonLogic::PlaceOnStrip(inFlight, NOW, CommonLogic::NEXT_DAY_STRIP);
    Assert::AreEqual(5.0 / 24.0, lands - placed[0].fromFraction, 1e-12);
    Assert::AreEqual(10.0 / 24.0, placed[0].atFraction, 1e-12);

    // The acknowledgement heard is a known mark; the result heard takes the order off the strip.
    CommonLogic::Message heard;
    heard.payload = CommonLogic::Acknowledgement{4};
    view.Receive(heard, NOW + SimDuration::Hours(10));
    inFlight = CommonLogic::OrdersInFlight(view);
    Assert::IsTrue(inFlight[0].marks[1].at == NOW + SimDuration::Hours(10) && !inFlight[0].marks[1].estimated);
    heard.payload = CommonLogic::OrderResult{4, false, std::nullopt};
    view.Receive(heard, NOW + SimDuration::Hours(10));
    Assert::IsTrue(CommonLogic::OrdersInFlight(view).empty());
  }

  TEST_METHOD(AContactIsShownOnlyAgainstASettlementASituationNames)
  {
    const CommonLogic::StarSystem arden = CommonLogic::MakeArden();
    const BodyId farpoint = Body(arden, "Farpoint");
    const BodyId brask = Body(arden, "Brask");
    CommonLogic::PlaceView view;
    SeeNear(view, arden, 3, farpoint);
    SeeNear(view, arden, 4, brask); // seen, but no situation names it

    CommonLogic::Situation inbound =
      Raised(1, CommonLogic::SituationKind::UnknownContactInbound, farpoint, NOW - SimDuration::Minutes(30), std::nullopt);
    inbound.contact = CommonLogic::ForceId{3};
    Hear(view, PlaceId{2}, inbound);
    CommonLogic::Situation ended =
      Raised(2, CommonLogic::SituationKind::UnknownContactInbound, brask, NOW - SimDuration::Hours(3), std::nullopt);
    ended.contact = CommonLogic::ForceId{4};
    ended.ended = NOW - SimDuration::Hours(1);
    Hear(view, PlaceId{2}, ended);

    const std::vector<TimelineItem> arrivals = CommonLogic::Arrivals(view, arden);
    Assert::AreEqual(std::size_t{1}, arrivals.size());
    Assert::IsTrue(arrivals[0].contact && arrivals[0].subject == 3 && arrivals[0].estimated);
    const CommonLogic::Track* track = view.Find(CommonLogic::ForceId{3});
    Assert::IsTrue(track != nullptr && arrivals[0].at == CommonLogic::EarliestArrival(track->Current().report, arden, farpoint));
  }

  // Interface.md 7: the act-by of what an order still reaches, "Needs you" and "Yours to change" both,
  // each with its decide by or change by; what is handled for the player has none.
  TEST_METHOD(WhatAnOrderStillReachesHasItsMomentsOnTheStrip)
  {
    const CommonLogic::StarSystem arden = CommonLogic::MakeArden();
    const BodyId halla = Body(arden, "Halla");
    const PlaceId home{0};
    CommonLogic::PlaceView view;
    const SimTime opened = NOW - SimDuration::Minutes(10);
    const SimTime shortActBy = opened + SimDuration::Hours(CommonLogic::SHORT_WINDOW_HOURS) - SimDuration::Minutes(1);
    const SimTime longActBy = opened + SimDuration::Hours(CommonLogic::SHORT_WINDOW_HOURS);
    // A window shorter than a waking gap is the player's to change while an order still lands in
    // time; one as long is theirs to decide; one whose act-by has passed is handled for them.
    Hear(view, home, Raised(0, CommonLogic::SituationKind::SettlementUnderAssault, Body(arden, "Brask"), opened, shortActBy));
    Hear(view, home, Raised(1, CommonLogic::SituationKind::SettlementThreatened, Body(arden, "Tuve"), opened, longActBy));
    Hear(view, home,
         Raised(2, CommonLogic::SituationKind::SettlementUnderAssault, Body(arden, "Halla"), NOW - SimDuration::Hours(3),
                NOW - SimDuration::Minutes(1)));

    const std::array<CommonLogic::DeskRegion, 1> regions = {CommonLogic::DeskRegion{home, halla}};
    CommonLogic::DeskInputs inputs;
    inputs.now = NOW;
    inputs.seat = {halla, std::nullopt};
    inputs.regions = regions;
    const CommonLogic::Briefing briefing = CommonLogic::ReadBriefing(view, arden, inputs);

    const std::vector<TimelineItem> moments = CommonLogic::ActBys(briefing, view, arden);
    Assert::AreEqual(std::size_t{4}, moments.size());
    // "Needs you" comes first in the Briefing, so its moments do too. The seat is at the governor, so
    // an order lands as it leaves, and decide by is act-by itself.
    Assert::IsTrue(moments[0].kind == TimelineKind::ActBy && moments[0].subject == 1 && moments[0].at == longActBy);
    Assert::IsTrue(moments[1].kind == TimelineKind::DecideBy && moments[1].subject == 1 && moments[1].at <= longActBy);
    Assert::IsTrue(moments[2].kind == TimelineKind::ActBy && moments[2].subject == 0 && moments[2].at == shortActBy);
    Assert::IsTrue(moments[3].kind == TimelineKind::ChangeBy && moments[3].subject == 0 && moments[3].at <= shortActBy);
    for (const TimelineItem& moment : moments)
    {
      Assert::IsTrue(moment.region == home && moment.subject != 2);
      Assert::IsTrue(moment.at > NOW, L"what an order still reaches is ahead");
    }

    const std::vector<TimelineItem> all = CommonLogic::ReadTimeline(view, arden, briefing, NOW);
    Assert::AreEqual(std::size_t{2}, CountOf(all, TimelineKind::ActBy));
    Assert::AreEqual(std::size_t{1}, CountOf(all, TimelineKind::DecideBy));
    Assert::AreEqual(std::size_t{1}, CountOf(all, TimelineKind::ChangeBy));
  }

  // Interface.md 7: a moment "there" is heard here as the ledger hears it, from the place across its
  // region's governor to the seat (D51); what is the seat's own, or the decide by, is not.
  TEST_METHOD(AMomentThereIsHeardHereAsTheLedgerHearsIt)
  {
    const CommonLogic::StarSystem arden = CommonLogic::MakeArden();
    const BodyId halla = Body(arden, "Halla");
    const BodyId brask = Body(arden, "Brask");
    const BodyId works = Body(arden, "Vesper Works");
    const PlaceId home{0};
    const SimTime actBy = NOW + SimDuration::Hours(9);
    TimelineItem standing = Moment(SimDuration::Hours(9));
    standing.kind = TimelineKind::ActBy;
    standing.region = home;
    standing.place = brask;
    TimelineItem supply = standing;
    supply.place.reset(); // a store running low: standing orders act at the governor
    TimelineItem decide = standing;
    decide.kind = TimelineKind::DecideBy;
    TimelineItem own = standing;
    own.kind = TimelineKind::Arrival;
    TimelineItem raiders = own;
    raiders.contact = true;
    std::vector<TimelineItem> items = {standing, supply, decide, own, raiders};

    const std::array<CommonLogic::DeskRegion, 1> regions = {CommonLogic::DeskRegion{home, halla}};
    CommonLogic::DeskInputs inputs;
    inputs.now = NOW;
    inputs.seat = {works, std::nullopt};
    inputs.regions = regions;
    CommonLogic::HearHere(items, arden, inputs);

    const CommonLogic::SeatLink link{inputs.seat, halla, CommonLogic::LIGHT_DELAY_SCALE_HUNDREDTHS};
    Assert::IsTrue(items[0].heardHere == link.Heard(arden, brask, actBy));
    Assert::IsTrue(items[1].heardHere == link.Heard(arden, halla, actBy));
    Assert::IsTrue(items[0].heardHere.value_or(actBy) > actBy, L"Vesper is light-minutes from Home");
    Assert::IsFalse(items[2].heardHere.has_value());
    Assert::IsFalse(items[3].heardHere.has_value());
    Assert::IsTrue(items[4].heardHere == items[0].heardHere);
  }

  TEST_METHOD(BuildsAndOperationsCompleteAndOwnForcesArriveAsEstimated)
  {
    const CommonLogic::StarSystem arden = CommonLogic::MakeArden();
    CommonLogic::PlaceView view;

    CommonLogic::Order build;
    build.id = 1;
    build.kind = CommonLogic::OrderKind::BuildSensor;
    build.recipient = PlaceId{0};
    build.sent = NOW;
    CommonLogic::OrderMoments drafted;
    drafted.done = NOW + SimDuration::Days(3);
    drafted.resultKnown = NOW + SimDuration::Days(3);
    view.Record(build, drafted);

    CommonLogic::Order founding;
    founding.id = 2;
    founding.kind = CommonLogic::OrderKind::Operation;
    founding.recipient = PlaceId{0};
    founding.sent = NOW;
    founding.operation.aim = CommonLogic::Aim::Found;
    CommonLogic::Expectation leaves;
    leaves.moment = CommonLogic::OperationMoment::Leaves;
    leaves.at = NOW + SimDuration::Hours(1);
    leaves.due = NOW + SimDuration::Hours(1);
    CommonLogic::Expectation built = leaves;
    built.moment = CommonLogic::OperationMoment::Acts;
    built.at = NOW + SimDuration::Days(4);
    built.due = NOW + SimDuration::Days(4);
    view.Record(founding, {}, {leaves, built});

    const std::vector<TimelineItem> completions = CommonLogic::Completions(view);
    Assert::AreEqual(std::size_t{2}, completions.size());
    Assert::IsTrue(completions[0].subject == 1 && completions[0].at == NOW + SimDuration::Days(3) && !completions[0].estimated);
    Assert::IsTrue(completions[1].subject == 2 && completions[1].at == NOW + SimDuration::Days(4) && completions[1].estimated);

    // An own force on its way arrives when the plan last heard of it says.
    const BodyId halla = Body(arden, "Halla");
    const BodyId works = Body(arden, "Vesper Works");
    CommonLogic::ForceReport force;
    force.force = CommonLogic::ForceId{5};
    force.body = halla;
    force.flight = CommonLogic::FlightPlan{works, NOW, {}};
    view.Receive(force, NOW, NOW);
    const std::vector<TimelineItem> arrivals = CommonLogic::Arrivals(view, arden);
    Assert::AreEqual(std::size_t{1}, arrivals.size());
    const std::optional<CommonLogic::Flight> flight = CommonLogic::PlanFlight(arden, halla, works, NOW, {});
    Assert::IsTrue(flight.has_value() && arrivals[0].at == flight->arrival && arrivals[0].estimated && !arrivals[0].contact);
  }
};

} // namespace CommonLogicTests
