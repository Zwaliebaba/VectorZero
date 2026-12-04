#include "pch.h"

#include "SaveArchive.h"
#include "SimTime.h"

#include <cstdint>

using namespace Microsoft::VisualStudio::CppUnitTestFramework;
using CommonLogic::SimDuration;
using CommonLogic::SimTime;

namespace CommonLogicTests
{

TEST_CLASS(SimTimeTests)
{
public:
  TEST_METHOD(UnitsConvertToMilliseconds)
  {
    Assert::AreEqual(std::int64_t{1'500}, (SimDuration::Seconds(1) + SimDuration::Milliseconds(500)).InMilliseconds());
    Assert::AreEqual(std::int64_t{3'600'000}, SimDuration::Hours(1).InMilliseconds());
    Assert::AreEqual(std::int64_t{86'400'000}, SimDuration::Days(1).InMilliseconds());
    Assert::AreEqual(std::int64_t{120'000}, SimDuration::Minutes(2).InMilliseconds());
  }

  TEST_METHOD(TimeAndDurationArithmetic)
  {
    const SimTime start = SimTime::Start();
    const SimTime later = start + SimDuration::Hours(30);
    Assert::IsTrue(later - start == SimDuration::Hours(30));
    Assert::IsTrue(later - SimDuration::Hours(6) == start + SimDuration::Days(1));
    Assert::IsTrue(start < later);
    Assert::IsTrue(SimDuration::Minutes(90) == SimDuration::Hours(1) + SimDuration::Minutes(30));
    Assert::IsTrue(SimDuration::Minutes(10) * 6 == SimDuration::Hours(1));
    Assert::IsTrue(-SimDuration::Seconds(5) < SimDuration{});

    SimTime moving = start;
    moving += SimDuration::Seconds(2);
    Assert::AreEqual(2.0, moving.InSeconds(), 0.0);
    Assert::AreEqual(1.25, SimDuration::Hours(30).InDays(), 1e-12);
  }

  TEST_METHOD(SecondsRoundUpToTheMillisecond)
  {
    Assert::AreEqual(std::int64_t{1'500}, SimDuration::SecondsRoundedUp(1.5).InMilliseconds());
    Assert::AreEqual(std::int64_t{1'283}, SimDuration::SecondsRoundedUp(1.2822).InMilliseconds());
    Assert::AreEqual(std::int64_t{0}, SimDuration::SecondsRoundedUp(0.0).InMilliseconds());
    Assert::AreEqual(std::int64_t{100}, SimDuration::SecondsRoundedUp(0.1).InMilliseconds());
    Assert::AreEqual(std::int64_t{1'282}, CommonLogic::SimTimeRoundedDown(1.2829).InMilliseconds());
  }

  TEST_METHOD(FloorDivideRoundsTowardsMinusInfinity)
  {
    Assert::AreEqual(std::int64_t{2}, CommonLogic::FloorDivide(7, 3));
    Assert::AreEqual(std::int64_t{-3}, CommonLogic::FloorDivide(-7, 3));
    Assert::AreEqual(std::int64_t{-2}, CommonLogic::FloorDivide(-6, 3));
  }

  // The scenario starts on Monday at 07:00 (MvpPlan section 12); the Farpoint example is read on
  // Tuesday at 07:02 (MvpPlan 3.5).
  TEST_METHOD(ClockShowsWeekdayAndTime)
  {
    const SimDuration mondaySeven = SimDuration::Hours(7);
    Assert::AreEqual("Mon 07:00", CommonLogic::FormatClock(SimTime::Start(), mondaySeven).c_str());
    Assert::AreEqual("Tue 07:02",
                     CommonLogic::FormatClock(SimTime::Start() + SimDuration::Days(1) + SimDuration::Minutes(2), mondaySeven).c_str());
    Assert::AreEqual("Wed 19:00", CommonLogic::FormatClock(SimTime::Start() + SimDuration::Hours(60), mondaySeven).c_str());
  }

  TEST_METHOD(ClockRoundsDownToTheMinuteAndWrapsTheWeek)
  {
    const SimDuration mondaySeven = SimDuration::Hours(7);
    Assert::AreEqual("Mon 07:00", CommonLogic::FormatClock(SimTime::Start() + SimDuration::Seconds(59), mondaySeven).c_str());
    Assert::AreEqual("Sun 23:59", CommonLogic::FormatClock(
                                    SimTime::Start() + SimDuration::Days(7) - SimDuration::Hours(7) - SimDuration::Seconds(1), mondaySeven)
                                    .c_str());
    Assert::AreEqual("Mon 00:00",
                     CommonLogic::FormatClock(SimTime::Start() + SimDuration::Days(7) - SimDuration::Hours(7), mondaySeven).c_str());
    Assert::AreEqual("Sun 23:00", CommonLogic::FormatClock(SimTime::Start(), -SimDuration::Hours(1)).c_str());
  }

  TEST_METHOD(DurationsReadAsAPersonWouldSayThem)
  {
    Assert::AreEqual("1.28 s", CommonLogic::FormatDuration(SimDuration::Milliseconds(1'283)).c_str());
    Assert::AreEqual("45 s", CommonLogic::FormatDuration(SimDuration::Milliseconds(45'900)).c_str());
    Assert::AreEqual("19 min", CommonLogic::FormatDuration(SimDuration::Seconds(1'198)).c_str());
    Assert::AreEqual("20 min", CommonLogic::FormatDuration(SimDuration::Seconds(1'205)).c_str());
    Assert::AreEqual("14 h 29 min", CommonLogic::FormatDuration(SimDuration::Hours(14) + SimDuration::Minutes(29)).c_str());
    Assert::AreEqual("5 h", CommonLogic::FormatDuration(SimDuration::Hours(5)).c_str());
    Assert::AreEqual("1 day", CommonLogic::FormatDuration(SimDuration::Days(1) + SimDuration::Minutes(59)).c_str());
    Assert::AreEqual("3 days 4 h", CommonLogic::FormatDuration(SimDuration::Days(3) + SimDuration::Hours(4)).c_str());
    Assert::AreEqual("-12 min", CommonLogic::FormatDuration(-SimDuration::Minutes(12)).c_str());
    Assert::AreEqual("0.00 s", CommonLogic::FormatDuration(SimDuration{}).c_str());
  }

  TEST_METHOD(TimesSurviveASave)
  {
    SimTime time = SimTime::Milliseconds(-17);
    SimDuration duration = SimDuration::Days(400);
    auto writer = NeuronCore::SaveArchive::ForWriting();
    time.Serialize(writer);
    duration.Serialize(writer);

    auto reader = NeuronCore::SaveArchive::ForReading(writer.Bytes());
    SimTime readTime;
    SimDuration readDuration;
    readTime.Serialize(reader);
    readDuration.Serialize(reader);
    Assert::IsTrue(reader.IsGood() && reader.AtEnd());
    Assert::IsTrue(readTime == time && readDuration == duration);
  }
};

} // namespace CommonLogicTests
