#include "pch.h"

#include "Arden.h"
#include "Message.h"
#include "PlaceView.h"
#include "SaveArchive.h"
#include "SimTime.h"

#include <cstdint>
#include <vector>

using namespace Microsoft::VisualStudio::CppUnitTestFramework;
using CommonLogic::ForceId;
using CommonLogic::SensorId;
using CommonLogic::SimDuration;
using CommonLogic::SimTime;

namespace CommonLogicTests
{

namespace
{

[[nodiscard]] CommonLogic::TrackReport Report(std::uint16_t _contact, std::uint16_t _sensor, bool _inView, std::int64_t _seenMinutes)
{
  CommonLogic::TrackReport report;
  report.contact = ForceId{_contact};
  report.sensor = SensorId{_sensor};
  report.inView = _inView;
  report.lightLeft = SimTime::Start() + SimDuration::Minutes(_seenMinutes);
  report.positionMeters = {static_cast<double>(_contact) * 1e9, static_cast<double>(_seenMinutes) * 1e6};
  return report;
}

} // namespace

// MvpPlan 3.5: a view holds one track for each contact, changed only by the reports that reach it.
TEST_CLASS(PlaceViewTests)
{
public:
  TEST_METHOD(TracksAreKeptInTheOrderOfTheirContacts)
  {
    CommonLogic::PlaceView view;
    const SimTime now = SimTime::Start() + SimDuration::Hours(1);
    view.Receive(Report(5, 0, true, 10), now);
    view.Receive(Report(2, 0, true, 10), now);
    view.Receive(Report(9, 0, true, 10), now);

    Assert::AreEqual(std::size_t{3}, view.Tracks().size());
    Assert::IsTrue(view.Tracks()[0].contact == ForceId{2});
    Assert::IsTrue(view.Tracks()[2].contact == ForceId{9});
    Assert::IsTrue(view.Find(ForceId{5}) != nullptr);
    Assert::IsTrue(view.Find(ForceId{4}) == nullptr);
  }

  // A report that took a longer path can arrive after a later one from the same sensor.
  TEST_METHOD(AnOlderReportDoesNotReplaceANewerOne)
  {
    CommonLogic::PlaceView view;
    const SimTime now = SimTime::Start() + SimDuration::Hours(1);
    view.Receive(Report(1, 0, false, 30), now);
    view.Receive(Report(1, 0, true, 20), now + SimDuration::Minutes(1));

    const CommonLogic::Track* track = view.Find(ForceId{1});
    Assert::IsTrue(track != nullptr && track->readings.size() == 1);
    Assert::IsFalse(track->Current().report.inView);
    Assert::IsTrue(track->Current().received == now);
  }

  // One sensor losing a contact another still sees does not lose the track.
  TEST_METHOD(ASensorThatStillSeesAContactHoldsIt)
  {
    CommonLogic::PlaceView view;
    const SimTime now = SimTime::Start() + SimDuration::Hours(1);
    view.Receive(Report(1, 3, true, 10), now);  // seen once, when it came into view, and still seen
    view.Receive(Report(1, 1, false, 40), now); // lost by another sensor later

    const CommonLogic::Track* track = view.Find(ForceId{1});
    Assert::IsTrue(track != nullptr && track->readings.size() == 2);
    Assert::IsTrue(track->readings[0].report.sensor == SensorId{1});
    Assert::IsTrue(track->Current().report.inView);
    Assert::IsTrue(track->Current().report.sensor == SensorId{3});

    view.Receive(Report(1, 3, false, 50), now + SimDuration::Minutes(10));
    Assert::IsTrue(view.Find(ForceId{1})->Current().report.sensor == SensorId{3});
    Assert::IsFalse(view.Find(ForceId{1})->Current().report.inView);
  }

  TEST_METHOD(AViewSurvivesASave)
  {
    CommonLogic::PlaceView view;
    view.SetCover({{CommonLogic::BodyId{0}, {1.0, 2.0, 3.0}}, {CommonLogic::BodyId{7}, {0.0, 0.0, 4.0}}});
    const SimTime now = SimTime::Start() + SimDuration::Hours(1);
    view.Receive(Report(4, 0, true, 10), now);
    view.Receive(Report(4, 2, false, 12), now);
    view.Receive(Report(6, 1, true, 11), now);

    auto written = NeuronCore::SaveArchive::ForWriting();
    view.Serialize(written);
    auto reader = NeuronCore::SaveArchive::ForReading(written.Bytes());
    CommonLogic::PlaceView loaded;
    loaded.Serialize(reader);
    Assert::IsTrue(reader.IsGood() && reader.AtEnd());

    auto again = NeuronCore::SaveArchive::ForWriting();
    loaded.Serialize(again);
    Assert::IsTrue(written.Bytes() == again.Bytes());
    Assert::AreEqual(std::size_t{2}, loaded.Cover().size());
    Assert::AreEqual(std::size_t{2}, loaded.Find(ForceId{4})->readings.size());
  }
};

} // namespace CommonLogicTests
