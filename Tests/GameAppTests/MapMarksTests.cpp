#include "pch.h"

#include "Arden.h"
#include "Camera.h"
#include "DrawList.h"
#include "Flight.h"
#include "Framing.h"
#include "MapLabels.h"
#include "MapMarks.h"
#include "Order.h"
#include "OutpostReport.h"
#include "PlaceView.h"
#include "Report.h"
#include "ShipKind.h"
#include "SimTime.h"
#include "Track.h"
#include "Trip.h"
#include "Tuning.h"
#include "Units.h"

#include <algorithm>
#include <array>
#include <cmath>
#include <cstddef>
#include <cstdint>
#include <initializer_list>
#include <iterator>
#include <numbers>
#include <optional>
#include <string>
#include <utility>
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
    Assert::IsTrue(GameApp::TrackCaption(assessment, now, START_SINCE_MONDAY) == L"Held · stops Day 1 13:00");
    assessment.stopTime.reset();

    assessment.state = TrackState::OnRails;
    Assert::IsTrue(GameApp::TrackCaption(assessment, now, START_SINCE_MONDAY) == L"On rails · dark 3 h 5 min");
    assessment.state = TrackState::Bounded;
    Assert::IsTrue(GameApp::TrackCaption(assessment, At(7), START_SINCE_MONDAY) == L"Bounded · dark 5 h");
    assessment.state = TrackState::Lost;
    Assert::IsTrue(GameApp::TrackCaption(assessment, now, START_SINCE_MONDAY) == L"Lost since Day 1 09:00");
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

  // D415: a force heard to leave on a trip, a shadow's or a scout's, is carried along it and not along
  // any flight its report holds, until the trip lands; then it is home, where it left from.
  TEST_METHOD(AnOwnForceOnATripIsCarriedAlongItUntilItLands)
  {
    const CommonLogic::StarSystem arden = CommonLogic::MakeArden();
    const CommonLogic::BodyId halla = Body(arden, "Halla");
    const CommonLogic::BodyId vesper = Body(arden, "Vesper Works");
    const std::optional<CommonLogic::Trip> trip = CommonLogic::PlanScoutTrip(arden, halla, vesper, At(2), CommonLogic::MILLI_G_PER_G);
    Assert::IsTrue(trip.has_value());
    const CommonLogic::Trip planned = trip.value_or(CommonLogic::Trip{});
    CommonLogic::ForceReading reading;
    reading.report.force = CommonLogic::ForceId{4};
    reading.report.strengthPoints = 1;
    reading.report.body = halla;
    reading.report.trip = planned;
    reading.asOf = At(2);
    reading.received = At(2);

    for (const SimTime at : {planned.passes, planned.TurnsForHome() + SimDuration::Minutes(1)})
    {
      const GameApp::OwnForcePlace away = GameApp::PlaceOwnForce(reading, std::nullopt, {}, arden, at);
      Assert::IsTrue(away.trip == planned);
      Assert::IsFalse(away.flight.has_value());
      Assert::AreEqual(0.0, CommonLogic::Distance(away.positionMeters, planned.PositionAt(arden, at.InSeconds())), 1e-3);
    }
    const GameApp::OwnForcePlace home = GameApp::PlaceOwnForce(reading, std::nullopt, {}, arden, planned.lands);
    Assert::IsFalse(home.trip.has_value() || home.flight.has_value());
    Assert::IsTrue(home.dockedAt == halla);
    Assert::AreEqual(0.0, CommonLogic::Distance(home.positionMeters, arden.BodyPositionAt(halla, planned.lands.InSeconds())), 1e-3);
  }

  // SB.8, D251: a ship of a base's report that flies as no force is carried along its flight, planned
  // again from where and when it left; before it leaves it waits, and once it should have landed it
  // is at its end. A ship docked at its base, a guard ship and a report without a departure give no
  // mark; a ship docked away from its base is at the body it is docked at (D411).
  TEST_METHOD(AShipOfABasesReportIsCarriedAlongItsFlight)
  {
    const CommonLogic::StarSystem arden = CommonLogic::MakeArden();
    const CommonLogic::BodyId halla = Body(arden, "Halla");
    const CommonLogic::BodyId vesper = Body(arden, "Vesper Works");
    CommonLogic::ShipReport ship{
      3, CommonLogic::ShipKind::Survey, CommonLogic::ShipStatus::Flying, halla, vesper, std::nullopt, CommonLogic::ShipErrand::Survey};
    Assert::IsFalse(GameApp::PlaceFleetShip(ship, halla, At(2), arden, At(3)).has_value(), L"no departure");
    ship.departs = At(2);
    const std::optional<CommonLogic::Flight> flight =
      CommonLogic::PlanFlight(arden, halla, vesper, At(2), {CommonLogic::ShipThrustMilliG(CommonLogic::ShipKind::Survey), std::nullopt});
    Assert::IsTrue(flight.has_value());
    const CommonLogic::Flight planned = flight.value_or(CommonLogic::Flight{});
    ship.ends = planned.arrival;
    const auto at = [](const std::optional<GameApp::FleetShipPlace>& _place)
    { return _place.value_or(GameApp::FleetShipPlace{}).positionMeters; };

    const std::optional<GameApp::FleetShipPlace> waiting = GameApp::PlaceFleetShip(ship, halla, At(2), arden, At(1));
    Assert::IsTrue(waiting.has_value() && !waiting->flight.has_value(), L"waiting where it leaves from");
    Assert::AreEqual(0.0, CommonLogic::Distance(at(waiting), arden.BodyPositionAt(halla, At(1).InSeconds())), 1e-3);
    const SimTime during = At(2) + SimDuration::Milliseconds((planned.arrival - At(2)).InMilliseconds() / 2);
    const std::optional<GameApp::FleetShipPlace> flying = GameApp::PlaceFleetShip(ship, halla, At(2), arden, during);
    Assert::IsTrue(flying.has_value() && flying->flight.has_value() && flying->bound == vesper, L"on its way");
    Assert::AreEqual(0.0, CommonLogic::Distance(at(flying), CommonLogic::ForcePositionAt(arden, halla, flight, during.InSeconds())), 1e-3);
    const SimTime after = planned.arrival + SimDuration::Hours(1);
    const std::optional<GameApp::FleetShipPlace> landed = GameApp::PlaceFleetShip(ship, halla, At(2), arden, after);
    Assert::IsTrue(landed.has_value() && !landed->flight.has_value(), L"landed");
    Assert::IsTrue(landed.has_value() && landed->unheard, L"D93: the report, from before it landed, did not cover it there");
    const std::optional<GameApp::FleetShipPlace> heard = GameApp::PlaceFleetShip(ship, halla, after, arden, after);
    Assert::IsTrue(heard.has_value() && !heard->unheard, L"a report from after it should have landed");
    Assert::IsTrue(flying.has_value() && !flying->unheard);
    Assert::AreEqual(0.0, CommonLogic::Distance(at(landed), arden.BodyPositionAt(vesper, after.InSeconds())), 1e-3);

    // D425: sent slower than it is built for, the report says so only by when it lands, and it is carried at that.
    const std::optional<CommonLogic::Flight> slow = CommonLogic::PlanFlight(arden, halla, vesper, At(2), {100, std::nullopt});
    CommonLogic::ShipReport crawls = ship;
    crawls.ends = slow.value_or(planned).arrival;
    const std::optional<GameApp::FleetShipPlace> crawling = GameApp::PlaceFleetShip(crawls, halla, At(2), arden, after);
    Assert::IsTrue(crawling.has_value() && crawling->flight.has_value(), L"still on its way");

    CommonLogic::ShipReport guard = ship;
    guard.kind = CommonLogic::ShipKind::Guard;
    Assert::IsFalse(GameApp::PlaceFleetShip(guard, halla, At(2), arden, during).has_value(), L"a guard is drawn as its force");
    CommonLogic::ShipReport docked = ship;
    docked.status = CommonLogic::ShipStatus::Docked;
    Assert::IsFalse(GameApp::PlaceFleetShip(docked, halla, At(2), arden, during).has_value(), L"docked at its base");
    Assert::IsFalse(flying.has_value() && flying->docked);

    // D411: docked away from its base, it is at that body, with no flight, and drawn as heard.
    docked.body = vesper;
    const std::optional<GameApp::FleetShipPlace> away = GameApp::PlaceFleetShip(docked, halla, At(2), arden, during);
    Assert::IsTrue(away.has_value() && away->docked && away->bound == vesper && !away->flight.has_value() && !away->unheard);
    Assert::AreEqual(0.0, CommonLogic::Distance(at(away), arden.BodyPositionAt(vesper, during.InSeconds())), 1e-3);
    CommonLogic::ShipReport founding = docked;
    founding.kind = CommonLogic::ShipKind::Settler;
    founding.status = CommonLogic::ShipStatus::Founding;
    Assert::IsFalse(GameApp::PlaceFleetShip(founding, halla, At(2), arden, during).has_value(), L"a settler founding is its settlement");
    CommonLogic::ShipReport dockedGuard = docked;
    dockedGuard.kind = CommonLogic::ShipKind::Guard;
    Assert::IsFalse(GameApp::PlaceFleetShip(dockedGuard, halla, At(2), arden, during).has_value(), L"a guard docked away is its force");
  }

  // D412: a ship is drawn nose first along the way it points, reaching no farther than 1.45 radii ahead;
  // while it burns, its plume reaches out behind it; and an outline is four strokes and no plume.
  TEST_METHOD(AShipIsDrawnNoseFirstWithItsDriveLitWhileItBurns)
  {
    static constexpr NeuronClient::Point CENTER = {100.0f, 100.0f};
    static constexpr float RADIUS = 10.0f;
    const auto segments = [](const GameApp::ShipGlyph& _glyph)
    {
      NeuronClient::DrawList draw;
      GameApp::DrawShipGlyph(draw, CENTER, RADIUS, GameApp::MARK_SHIP_COLOR, _glyph);
      std::vector<NeuronClient::ShapeInstance> found;
      std::ranges::copy_if(draw.Shapes(), std::back_inserter(found),
                           [](const NeuronClient::ShapeInstance& _shape) { return _shape.kind == NeuronClient::ShapeKind::Segment; });
      return found;
    };
    // How far along +x the segments reach, their round ends left out: the most and the least.
    const auto reach = [](const std::vector<NeuronClient::ShapeInstance>& _segments)
    {
      float most = -1e9f;
      float least = 1e9f;
      for (const NeuronClient::ShapeInstance& segment : _segments)
      {
        most = std::max({most, segment.x0 - CENTER.x, segment.x1 - CENTER.x});
        least = std::min({least, segment.x0 - CENTER.x, segment.x1 - CENTER.x});
      }
      return std::pair{most, least};
    };

    const auto [noseAhead, sternBehind] = reach(segments({{1.0f, 0.0f}, false, false}));
    Assert::AreEqual(1.45f * RADIUS, noseAhead, 1e-3f, L"its nose, ahead along +x");
    Assert::IsTrue(sternBehind >= -1.05f * RADIUS - 1e-3f, L"unlit, nothing behind its fins");

    const auto [litAhead, plumeBehind] = reach(segments({{1.0f, 0.0f}, true, false}));
    Assert::AreEqual(noseAhead, litAhead, 1e-3f);
    Assert::AreEqual(-3.1f * RADIUS, plumeBehind, 1e-3f, L"its plume, out behind it");

    const auto [turnedAhead, turnedBehind] = reach(segments({{-1.0f, 0.0f}, true, false}));
    Assert::AreEqual(3.1f * RADIUS, turnedAhead, 1e-3f, L"turned about to brake: its plume ahead along +x");
    Assert::AreEqual(-1.45f * RADIUS, turnedBehind, 1e-3f);

    Assert::AreEqual(std::size_t{4}, segments({{1.0f, 0.0f}, true, true}).size(), L"an outline, and no plume");
  }

  // D250: a colony has not faded while its next report could not yet have arrived, a day and the
  // light after its newest; it fades over the day after that, and with no report it has faded.
  TEST_METHOD(AColonyFadesOnlyOnceItsReportIsLate)
  {
    const SimDuration light = SimDuration::Minutes(5);
    const SimDuration day = SimDuration::Hours(CommonLogic::SUMMARY_INTERVAL_HOURS);
    Assert::AreEqual(1.0f, GameApp::ReportLateness(std::nullopt, light, At(1)));
    Assert::AreEqual(0.0f, GameApp::ReportLateness(At(1), light, At(1)));
    Assert::AreEqual(0.0f, GameApp::ReportLateness(At(1), light, At(1) + day + light));
    Assert::AreEqual(0.5f, GameApp::ReportLateness(At(1), light, At(1) + day + light + SimDuration::Hours(12)), 1e-6f);
    Assert::AreEqual(1.0f, GameApp::ReportLateness(At(1), light, At(1) + day + day + light));
    Assert::AreEqual(1.0f, GameApp::ReportLateness(At(1), light, At(1) + day * 5));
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

  // MvpPlan S5.4 (D59): tilted, what lies beyond the middle of the view keeps less of its colour, to
  // MAP_FAR_SIDE_DIM_PERCENT less at the far edge; the near side and a flat view keep all of it.
  TEST_METHOD(TheFarSideIsDimmer)
  {
    const double dim = static_cast<double>(CommonLogic::MAP_FAR_SIDE_DIM_PERCENT) / 100.0;
    Assert::AreEqual(1.0f, GameApp::FarSideShare(-5.0, 10.0));
    Assert::AreEqual(1.0f, GameApp::FarSideShare(0.0, 10.0));
    Assert::AreEqual(static_cast<float>(1.0 - dim * 0.5), GameApp::FarSideShare(5.0, 10.0), 1e-6f);
    Assert::AreEqual(static_cast<float>(1.0 - dim), GameApp::FarSideShare(10.0, 10.0), 1e-6f);
    Assert::AreEqual(static_cast<float>(1.0 - dim), GameApp::FarSideShare(80.0, 10.0), 1e-6f);
    Assert::AreEqual(1.0f, GameApp::FarSideShare(5.0, 0.0), L"looking straight down there is no far side");

    NeuronClient::Camera camera;
    camera.Frame({0.0, 0.0}, 1.0e9, {1'600.0f, 1'000.0f});
    Assert::AreEqual(0.0, GameApp::FarEdgeDepth(camera));
    camera.SetElevation(CommonLogic::MAP_TILT_ELEVATION_DEGREES * std::numbers::pi / 180.0);
    // The top edge of a 1,000-pixel map 10^9 m wide lies 3.125 × 10^8 m up the screen, which the
    // tilt spreads across the plane and then carries away from the viewer.
    const double elevation = CommonLogic::MAP_TILT_ELEVATION_DEGREES * std::numbers::pi / 180.0;
    Assert::AreEqual(3.125e8 / std::tan(elevation), GameApp::FarEdgeDepth(camera), 1.0);
  }

  // MvpPlan S5.4 (D59): the ecliptic grid lies on the plane, at whole multiples of a round length so
  // that it holds still, fades from the near edge of the view to the far, and is not drawn flat.
  TEST_METHOD(TheGridLiesOnThePlaneAndFades)
  {
    NeuronClient::Camera camera;
    camera.Frame({3.0e11, -2.0e11}, 1.0e12, {1'600.0f, 1'000.0f});
    Assert::IsTrue(GameApp::GridFor(camera).strokes.empty(), L"flat is today's map");

    camera.SetElevation(CommonLogic::MAP_TILT_ELEVATION_DEGREES * std::numbers::pi / 180.0);
    const GameApp::EclipticGrid grid = GameApp::GridFor(camera);
    Assert::IsFalse(grid.strokes.empty());
    // The plane in view is 10^12 m wide and about 1.09 × 10^12 m deep: squares of 0.5 AU.
    Assert::AreEqual(0.5 * CommonLogic::METERS_PER_AU, grid.spacingMeters, 1.0);
    Assert::IsTrue(grid.label == L"0.5 AU \u00B7 4.16 light-minutes");

    float nearest = 0.0f;
    float farthest = 1.0f;
    for (const GameApp::GridStroke& stroke : grid.strokes)
    {
      // Every stroke is a piece of a line of the plane at a whole multiple of the spacing.
      const NeuronClient::WorldPoint from = camera.ToPlane(stroke.from);
      const NeuronClient::WorldPoint to = camera.ToPlane(stroke.to);
      const bool alongX = std::abs(from.x - to.x) < std::abs(from.y - to.y);
      const double fixed = alongX ? from.x : from.y;
      const double multiple = fixed / grid.spacingMeters;
      // To a thousandth of a square: a pixel's float rounding, carried back onto the plane.
      Assert::AreEqual(std::round(multiple), multiple, 1e-3);
      Assert::IsTrue(stroke.share > 0.0f && stroke.share <= 1.0f);
      nearest = std::max(nearest, stroke.share);
      farthest = std::min(farthest, stroke.share);
    }
    Assert::IsTrue(nearest > 0.9f && farthest < 0.3f, L"the grid fades with distance");

    // A tall map, as a phone held upright gives, still has a grid of a bounded number of lines.
    camera.Frame({0.0, 0.0}, 1.0e12, {700.0f, 1'500.0f});
    const GameApp::EclipticGrid tall = GameApp::GridFor(camera);
    Assert::IsFalse(tall.strokes.empty());
    Assert::IsTrue(tall.strokes.size() <=
                   std::size_t{2} * static_cast<std::size_t>(GameApp::MOST_GRID_LINES) * static_cast<std::size_t>(GameApp::GRID_PIECES));
  }

  // MvpPlan S5.4: labels are placed from the projected marks, clear of the marks they name and of
  // one another, tilted as they are flat.
  TEST_METHOD(LabelsAreClearAtBothCameraSettings)
  {
    const CommonLogic::StarSystem arden = CommonLogic::MakeArden();
    constexpr float MARK_RADIUS_PIXELS = 12.0f;
    constexpr float MERGE_PIXELS = 90.0f;
    constexpr NeuronClient::Size VIEWPORT = {1'600.0f, 1'000.0f};
    for (const GameApp::FramingKind kind : {GameApp::FramingKind::Neighborhood, GameApp::FramingKind::TwoRegions})
    {
      for (const bool flat : {true, false})
      {
        const double elevation = flat ? std::numbers::pi / 2.0 : CommonLogic::MAP_TILT_ELEVATION_DEGREES * std::numbers::pi / 180.0;
        const GameApp::Framing framing = GameApp::FrameFor(kind, arden, 0.0, 1.6 * std::sin(elevation));
        NeuronClient::Camera camera;
        camera.Frame(framing.center, framing.widthMeters, VIEWPORT);
        camera.SetElevation(elevation);

        std::vector<std::optional<NeuronClient::Point>> points(arden.BodyCount());
        for (std::size_t index = 0; index < arden.BodyCount(); ++index)
        {
          const CommonLogic::Vec2 position = arden.BodyPositionAt(CommonLogic::BodyId{static_cast<std::uint16_t>(index)}, 0.0);
          const NeuronClient::Point point = camera.ToScreen({position.x, position.y});
          if (point.x >= 0.0f && point.y >= 0.0f && point.x < VIEWPORT.width && point.y < VIEWPORT.height)
          {
            points[index] = point;
          }
        }
        const std::vector<GameApp::MapLabel> labels = GameApp::LabelBodies(arden, points, MARK_RADIUS_PIXELS, MERGE_PIXELS);
        std::vector<NeuronClient::Size> sizes;
        sizes.reserve(labels.size());
        for (const GameApp::MapLabel& label : labels)
        {
          sizes.push_back({static_cast<float>(label.text.size()) * 9.0f, 18.0f});
        }
        std::vector<NeuronClient::Rect> marks;
        for (const std::optional<NeuronClient::Point>& point : points)
        {
          if (point.has_value())
          {
            marks.push_back(NeuronClient::Rect{point->x, point->y, point->x, point->y}.Inflated(MARK_RADIUS_PIXELS));
          }
        }
        const std::vector<std::optional<NeuronClient::Rect>> placed =
          NeuronClient::PlaceLabels(marks, labels, sizes, MARK_RADIUS_PIXELS,
                                    NeuronClient::Rect{0.0f, 0.0f, VIEWPORT.width, VIEWPORT.height})
            .rects;
        Assert::IsTrue(std::ranges::any_of(placed, [](const auto& _rect) { return _rect.has_value(); }));
        for (std::size_t index = 0; index < placed.size(); ++index)
        {
          if (!placed[index].has_value())
          {
            continue;
          }
          const NeuronClient::Rect& rect = *placed[index];
          // Clear of every mark, its own among them.
          for (const NeuronClient::Rect& mark : marks)
          {
            Assert::IsFalse(rect.left < mark.right && mark.left < rect.right && rect.top < mark.bottom && mark.top < rect.bottom);
          }
          for (std::size_t other = index + 1; other < placed.size(); ++other)
          {
            if (placed[other].has_value())
            {
              const NeuronClient::Rect& next = *placed[other];
              Assert::IsFalse(rect.left < next.right && next.left < rect.right && rect.top < next.bottom && next.top < rect.bottom);
            }
          }
        }
      }
    }
  }
};

} // namespace GameAppTests
