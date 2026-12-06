#include "pch.h"

#include "Arden.h"
#include "Flight.h"
#include "MapTransit.h"
#include "Message.h"
#include "SaveArchive.h"

#include <cmath>
#include <limits>
#include <optional>
#include <stdexcept>

using namespace Microsoft::VisualStudio::CppUnitTestFramework;

namespace GameAppTests
{

TEST_CLASS(MapTransitTests)
{
public:
  TEST_METHOD(SignalsUseThePersistedTransmissionNotTheCurrentSeat)
  {
    CommonLogic::PlaceView view;
    CommonLogic::Order order;
    order.id = 17;
    CommonLogic::OrderMoments moments;
    moments.lands = CommonLogic::SimTime::Start() + CommonLogic::SimDuration::Minutes(2);
    moments.acknowledged = moments.lands + CommonLogic::SimDuration::Minutes(2);
    moments.path = CommonLogic::OrderPath{{10, 20}, {110, 220}, {500, 600}};
    view.Record(order, moments);
    auto written = NeuronCore::SaveArchive::ForWriting();
    view.Serialize(written);
    Assert::IsTrue(written.IsGood());
    auto read = NeuronCore::SaveArchive::ForReading(written.Bytes());
    CommonLogic::PlaceView restored;
    restored.Serialize(read);
    Assert::IsTrue(read.IsGood() && read.AtEnd());

    const auto signals = GameApp::ReadMapTransmissions(restored, {}, CommonLogic::SimTime::Start() + CommonLogic::SimDuration::Minutes(1));
    Assert::AreEqual(std::size_t{1}, signals.size());
    Assert::AreEqual(0.5, signals[0].progress, 1e-9);
    const auto path = signals[0].path;
    Assert::IsTrue(path.has_value());
    if (!path.has_value())
    {
      throw std::logic_error("The restored signal needs its transmission geometry.");
    }
    Assert::IsTrue(path->sentFromMeters == CommonLogic::Vec2{10, 20});
    Assert::IsTrue(path->confirmationAtMeters == CommonLogic::Vec2{500, 600});
    Assert::IsTrue(signals[0].positionMeters == CommonLogic::Vec2{60, 120});
  }

  TEST_METHOD(ExpectedArrivalDoesNotBecomeConfirmedReceipt)
  {
    CommonLogic::PlaceView view;
    CommonLogic::Order order;
    order.id = 42;
    CommonLogic::OrderMoments moments;
    moments.lands = CommonLogic::SimTime::Start() + CommonLogic::SimDuration::Minutes(2);
    moments.acknowledged = moments.lands + CommonLogic::SimDuration::Minutes(2);
    moments.path = CommonLogic::OrderPath{{0, 0}, {100, 0}, {0, 0}};
    view.Record(order, moments);
    auto signals = GameApp::ReadMapTransmissions(view, {}, moments.lands);
    Assert::AreEqual(std::size_t{1}, signals.size());
    Assert::IsTrue(signals[0].phase == GameApp::TransmissionPhase::AwaitingConfirmation);
    Assert::AreEqual(1.0, signals[0].progress);
    signals = GameApp::ReadMapTransmissions(view, {}, moments.acknowledged + CommonLogic::SimDuration::Hours(1));
    Assert::AreEqual(std::size_t{1}, signals.size());
    CommonLogic::Acknowledgement acknowledgement;
    acknowledgement.order = order.id;
    CommonLogic::Message message;
    message.payload = acknowledgement;
    view.Receive(message, moments.acknowledged);
    Assert::IsTrue(GameApp::ReadMapTransmissions(view, {}, moments.acknowledged).empty());
  }

  TEST_METHOD(ZeroDelayAndUnlocatedRecordsDoNotInventGeometry)
  {
    CommonLogic::PlaceView view;
    CommonLogic::Order order;
    order.id = 1;
    view.Record(order, {});
    const auto signals = GameApp::ReadMapTransmissions(view, {}, CommonLogic::SimTime::Start());
    Assert::AreEqual(std::size_t{1}, signals.size());
    Assert::IsFalse(signals[0].path.has_value());
    Assert::IsTrue(std::isfinite(signals[0].progress));
    Assert::IsTrue(signals[0].phase == GameApp::TransmissionPhase::AwaitingConfirmation);
    order.id = 2;
    order.sent = CommonLogic::SimTime::Start() + CommonLogic::SimDuration::Days(1);
    view.Record(order, {});
    Assert::AreEqual(std::size_t{1}, GameApp::ReadMapTransmissions(view, {}, CommonLogic::SimTime::Start()).size());
  }

  TEST_METHOD(CorruptTransmissionPositionsFailTheArchive)
  {
    CommonLogic::OrderMoments moments;
    moments.path = CommonLogic::OrderPath{};
    moments.path->sentFromMeters.x = std::numeric_limits<double>::quiet_NaN();
    auto archive = NeuronCore::SaveArchive::ForWriting();
    moments.Serialize(archive);
    Assert::IsFalse(archive.IsGood());
  }

  TEST_METHOD(ShipProgressUsesAccelerationAndItsOwnOrigin)
  {
    const auto system = CommonLogic::MakeArden();
    const auto from = system.FindBody("Halla");
    const auto to = system.FindBody("Brask");
    Assert::IsTrue(from.has_value() && to.has_value());
    if (!from.has_value() || !to.has_value())
    {
      throw std::logic_error("Missing scenario bodies");
    }
    const auto flight = CommonLogic::PlanFlight(system, *from, *to, CommonLogic::SimTime::Start(), {});
    Assert::IsTrue(flight.has_value());
    if (!flight.has_value())
    {
      throw std::logic_error("Missing scenario flight");
    }
    CommonLogic::ForceReport report;
    report.force = CommonLogic::ForceId{3};
    report.body = *from;
    report.flight = CommonLogic::FlightPlan{*to, flight->departure, flight->profile};
    CommonLogic::PlaceView view;
    view.Receive(report, flight->departure, flight->departure);
    CommonLogic::SeatBrief brief;
    brief.forces.push_back({report.force, CommonLogic::PlaceId{5}, "R-1"});
    const auto now = flight->departure + CommonLogic::SimDuration::SecondsRoundedUp(flight->FlightSeconds() * 0.25);
    const auto journeys = GameApp::ReadMapJourneys(view, brief, system, now);
    Assert::AreEqual(std::size_t{1}, journeys.size());
    Assert::AreEqual(0.125, journeys[0].progress, 1e-4);
    Assert::IsTrue(journeys[0].estimated);
    Assert::IsTrue(journeys[0].positionMeters == CommonLogic::FlightPositionAt(system, *flight, now.InSeconds()));
    Assert::IsTrue(journeys[0].flight.from == *from && journeys[0].flight.to == *to);
    Assert::IsTrue(GameApp::ReadMapJourneys(view, brief, system, flight->arrival).empty());
  }
};

} // namespace GameAppTests
