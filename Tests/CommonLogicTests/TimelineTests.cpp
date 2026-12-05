#include "pch.h"

#include "OperationPlan.h"
#include "Order.h"
#include "PlaceView.h"
#include "SimTime.h"
#include "Timeline.h"

#include <cstddef>
#include <cstdint>
#include <vector>

using namespace Microsoft::VisualStudio::CppUnitTestFramework;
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

    // A report not yet due is on the strip at its time.
    const std::vector<StripPlacement> placed = CommonLogic::PlaceOnStrip(due, NOW, CommonLogic::NEXT_DAY_STRIP);
    Assert::AreEqual(std::size_t{1}, placed.size());
    Assert::AreEqual(5.0 / 24.0, placed[0].atFraction, 1e-12);
  }
};

} // namespace CommonLogicTests
