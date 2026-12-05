#include "pch.h"

#include "Arden.h"
#include "Flight.h"
#include "Framing.h"
#include "MapMarks.h"
#include "Order.h"
#include "PlaceView.h"
#include "Report.h"
#include "SimTime.h"
#include "Track.h"

#include <array>
#include <cstddef>
#include <cstdint>
#include <optional>
#include <string>
#include <vector>

using namespace Microsoft::VisualStudio::CppUnitTestFramework;
using CommonLogic::SimDuration;
using CommonLogic::SimTime;
using CommonLogic::TrackState;
using GameApp::MapMark;
using GameApp::MapMarkKind;
using GameApp::MarkShape;

namespace GameAppTests
{

namespace
{

/// The scenario starts on Monday at 07:00 (MvpPlan 3.2).
constexpr SimDuration START_SINCE_MONDAY = SimDuration::Hours(7);
/// A 9 mm target at 4 pixels to the millimetre.
constexpr float TARGET_PIXELS = 36.0f;

[[nodiscard]] SimTime At(std::int64_t _hours, std::int64_t _minutes = 0)
{
  return SimTime::Start() + SimDuration::Hours(_hours) + SimDuration::Minutes(_minutes);
}

[[nodiscard]] CommonLogic::BodyId Body(const CommonLogic::StarSystem& _system, const char* _name)
{
  const std::optional<CommonLogic::BodyId> body = _system.FindBody(_name);
  Assert::IsTrue(body.has_value());
  return *body;
}

[[nodiscard]] CommonLogic::OrderRecord OrderTo(CommonLogic::PlaceId _recipient, SimTime _lands)
{
  CommonLogic::OrderRecord record;
  record.order.recipient = _recipient;
  record.drafted.lands = _lands;
  return record;
}

} // namespace

// MvpPlan S5.1: map marks have a 9 mm target, and a chooser where two overlap.
TEST_CLASS(MapMarksTests)
{
public:
  TEST_METHOD(ATouchThatOneTargetHoldsMeansThatMark)
  {
    const std::array<MapMark, 2> marks = {MapMark{MapMarkKind::Body, 0, {100.0f, 100.0f}},
                                          MapMark{MapMarkKind::Track, 4, {300.0f, 100.0f}}};
    const std::vector<std::size_t> under = GameApp::MarksUnder(marks, {110.0f, 92.0f}, TARGET_PIXELS);
    Assert::AreEqual(std::size_t{1}, under.size());
    Assert::AreEqual(std::size_t{0}, under.front());

    // Just outside the 9 mm square, nothing; a target is a square, not a circle.
    Assert::IsTrue(GameApp::MarksUnder(marks, {100.0f, 118.5f}, TARGET_PIXELS).empty());
    Assert::AreEqual(std::size_t{1}, GameApp::MarksUnder(marks, {117.0f, 117.0f}, TARGET_PIXELS).size());
  }

  // Two marks 3 mm apart: a touch between them is held by both targets, and opens the chooser with
  // the nearer first.
  TEST_METHOD(ATouchThatTwoTargetsHoldMeansBothNearestFirst)
  {
    const std::array<MapMark, 3> marks = {MapMark{MapMarkKind::Body, 2, {100.0f, 100.0f}},
                                          MapMark{MapMarkKind::OwnForce, 1, {112.0f, 100.0f}},
                                          MapMark{MapMarkKind::Seat, 0, {400.0f, 400.0f}}};
    const std::vector<std::size_t> under = GameApp::MarksUnder(marks, {108.0f, 100.0f}, TARGET_PIXELS);
    Assert::AreEqual(std::size_t{2}, under.size());
    Assert::AreEqual(std::size_t{1}, under[0]);
    Assert::AreEqual(std::size_t{0}, under[1]);
  }

  // Two marks on one point: the one drawn later, which is on top, comes first.
  TEST_METHOD(OfTwoMarksOnOnePointTheOneOnTopComesFirst)
  {
    const std::array<MapMark, 2> marks = {MapMark{MapMarkKind::Body, 0, {50.0f, 50.0f}}, MapMark{MapMarkKind::Seat, 0, {50.0f, 50.0f}}};
    const std::vector<std::size_t> under = GameApp::MarksUnder(marks, {55.0f, 50.0f}, TARGET_PIXELS);
    Assert::AreEqual(std::size_t{2}, under.size());
    Assert::AreEqual(std::size_t{1}, under[0]);
  }

  // MvpPlan 3.5: four states, each drawn its own way, and each with its own word, so that colour
  // never carries the state alone.
  TEST_METHOD(EachTrackStateHasItsOwnShapeWordAndGeometry)
  {
    const GameApp::TrackLook held = GameApp::LookOf(TrackState::Held);
    const GameApp::TrackLook rails = GameApp::LookOf(TrackState::OnRails);
    const GameApp::TrackLook bounded = GameApp::LookOf(TrackState::Bounded);
    const GameApp::TrackLook lost = GameApp::LookOf(TrackState::Lost);

    Assert::IsTrue(held.shape == MarkShape::Disc && held.course && !held.corridor && !held.bound);
    Assert::IsTrue(rails.shape == MarkShape::Ring && !rails.course && rails.corridor && !rails.bound);
    Assert::IsTrue(bounded.shape == MarkShape::Dotted && !bounded.course && !bounded.corridor && bounded.bound);
    Assert::IsTrue(lost.shape == MarkShape::Cross && !lost.course && !lost.corridor && !lost.bound);

    Assert::IsTrue(held.word == L"Held" && rails.word == L"On rails" && bounded.word == L"Bounded" && lost.word == L"Lost");
  }

  TEST_METHOD(ATrackSaysItsStateAndHowOldItIs)
  {
    CommonLogic::TrackAssessment assessment;
    assessment.lastSeen = At(2);
    const SimTime now = At(5, 5);

    assessment.state = TrackState::Held;
    Assert::IsTrue(GameApp::TrackCaption(assessment, now, START_SINCE_MONDAY) == L"Held · seen 3 h 5 min ago");
    assessment.stopTime = At(6);
    Assert::IsTrue(GameApp::TrackCaption(assessment, now, START_SINCE_MONDAY) == L"Held · stops Mon 13:00");
    assessment.stopTime.reset();

    assessment.state = TrackState::OnRails;
    Assert::IsTrue(GameApp::TrackCaption(assessment, now, START_SINCE_MONDAY) == L"On rails · dark 3 h 5 min");
    assessment.state = TrackState::Bounded;
    Assert::IsTrue(GameApp::TrackCaption(assessment, At(7), START_SINCE_MONDAY) == L"Bounded · dark 5 h");
    assessment.state = TrackState::Lost;
    Assert::IsTrue(GameApp::TrackCaption(assessment, now, START_SINCE_MONDAY) == L"Lost since Mon 09:00");
  }

  // MvpPlan 3.5: a ship is presumed from the moment an order should have landed until it is
  // acknowledged.
  TEST_METHOD(AShipIsPresumedFromTheLandingOfAnOrderUntilItIsAcknowledged)
  {
    const CommonLogic::PlaceId guard{3};
    std::vector<CommonLogic::OrderRecord> orders = {OrderTo(guard, At(10)), OrderTo(CommonLogic::PlaceId{4}, At(1))};

    Assert::IsFalse(GameApp::IsPresumed(guard, orders, At(9, 59)));
    Assert::IsTrue(GameApp::IsPresumed(guard, orders, At(10)));
    Assert::IsFalse(GameApp::IsPresumed(CommonLogic::PlaceId{5}, orders, At(10)));

    orders[0].acknowledged = At(15);
    Assert::IsFalse(GameApp::IsPresumed(guard, orders, At(16)));
    orders[0].acknowledged.reset();
    orders[0].lapsed = true;
    Assert::IsFalse(GameApp::IsPresumed(guard, orders, At(16)));
  }

  // MvpPlan 3.5: one of the seat's own ships is at its last reported place, carried along the plan
  // the seat last heard of, and at the end of that plan once it is over.
  TEST_METHOD(AnOwnShipIsCarriedAlongItsPlan)
  {
    const CommonLogic::StarSystem arden = CommonLogic::MakeArden();
    const CommonLogic::BodyId halla = Body(arden, "Halla");
    const CommonLogic::BodyId vesper = Body(arden, "Vesper Works");

    CommonLogic::ForceReading reading;
    reading.report.force = CommonLogic::ForceId{2};
    reading.report.strengthPoints = 4;
    reading.report.body = halla;
    reading.asOf = At(1);
    reading.received = At(1);

    const GameApp::OwnForcePlace docked = GameApp::PlaceOwnForce(reading, std::nullopt, {}, arden, At(3));
    Assert::IsFalse(docked.flight.has_value());
    Assert::IsTrue(docked.dockedAt == halla);
    Assert::AreEqual(0.0, CommonLogic::Distance(docked.positionMeters, arden.BodyPositionAt(halla, At(3).InSeconds())), 1e-3);

    reading.report.flight = CommonLogic::FlightPlan{vesper, At(2), CommonLogic::FlightProfile{}};
    const std::optional<CommonLogic::Flight> flight = CommonLogic::PlanFlight(arden, halla, vesper, At(2), CommonLogic::FlightProfile{});
    Assert::IsTrue(flight.has_value());
    const CommonLogic::Flight planned = flight.value_or(CommonLogic::Flight{});
    const SimTime during = At(2) + SimDuration::Milliseconds((planned.arrival - At(2)).InMilliseconds() / 2);

    const GameApp::OwnForcePlace flying = GameApp::PlaceOwnForce(reading, std::nullopt, {}, arden, during);
    Assert::IsTrue(flying.flight.has_value());
    const CommonLogic::Vec2 expected = CommonLogic::ForcePositionAt(arden, halla, flight, during.InSeconds());
    Assert::AreEqual(0.0, CommonLogic::Distance(flying.positionMeters, expected), 1e-3);
    // Between groups, the plan is drawn from where it left to where it arrives, in Arden's frame.
    const GameApp::FlightEnds ends = GameApp::EndsOf(flying.flight.value_or(CommonLogic::Flight{}), arden, during.InSeconds());
    Assert::IsTrue(ends.fromMeters == planned.startMeters && ends.toMeters == planned.endMeters);

    const GameApp::OwnForcePlace arrived =
      GameApp::PlaceOwnForce(reading, std::nullopt, {}, arden, planned.arrival + SimDuration::Hours(1));
    Assert::IsFalse(arrived.flight.has_value());
    Assert::IsTrue(arrived.dockedAt == vesper);

    const std::vector<CommonLogic::OrderRecord> orders = {OrderTo(CommonLogic::PlaceId{7}, At(2))};
    Assert::IsTrue(GameApp::PlaceOwnForce(reading, CommonLogic::PlaceId{7}, orders, arden, during).presumed);
    Assert::IsFalse(GameApp::PlaceOwnForce(reading, std::nullopt, orders, arden, during).presumed);
  }

  // Inside a group a plan's geometry moves with the group, so it is drawn about where the group is.
  TEST_METHOD(APlanInsideAGroupIsDrawnWhereTheGroupIs)
  {
    const CommonLogic::StarSystem arden = CommonLogic::MakeArden();
    const CommonLogic::BodyId halla = Body(arden, "Halla");
    const CommonLogic::BodyId brask = Body(arden, "Brask");
    const std::optional<CommonLogic::Flight> flight = CommonLogic::PlanFlight(arden, halla, brask, At(0), CommonLogic::FlightProfile{});
    Assert::IsTrue(flight.has_value() && flight->insideGroup);
    const double later = At(30).InSeconds();
    const GameApp::FlightEnds ends = GameApp::EndsOf(flight.value_or(CommonLogic::Flight{}), arden, later);
    Assert::AreEqual(0.0, CommonLogic::Distance(ends.fromMeters, arden.BodyPositionAt(halla, later)), 1.0);
    Assert::AreEqual(0.0, CommonLogic::Distance(ends.toMeters, arden.BodyPositionAt(brask, later)), 1.0);
  }

  TEST_METHOD(TheMapIsRedrawnAsOftenAsItsFastestMarkMovesHalfAPixel)
  {
    Assert::AreEqual(GameApp::LONGEST_REDRAW_SECONDS, GameApp::MapRedrawSeconds(0.0, 1.0));
    Assert::AreEqual(GameApp::SHORTEST_REDRAW_SECONDS, GameApp::MapRedrawSeconds(1.0e6, 1.0));
    // 10 km/s at a pixel to 10,000 km: half a pixel takes 500 s, more than the longest wait.
    Assert::AreEqual(GameApp::LONGEST_REDRAW_SECONDS, GameApp::MapRedrawSeconds(1.0e4, 1.0e-7));
    Assert::AreEqual(5.0, GameApp::MapRedrawSeconds(1.0e4, 1.0e-5), 1e-9);
  }
};

} // namespace GameAppTests
