#include "pch.h"

#include "Pool.h"
#include "SaveArchive.h"
#include "SimTime.h"

#include <cstdint>
#include <optional>
#include <stdexcept>

using namespace Microsoft::VisualStudio::CppUnitTestFramework;
using CommonLogic::SimDuration;
using CommonLogic::SimTime;

namespace CommonLogicTests
{

TEST_CLASS(PoolTests)
{
public:
  // Home's propellant in section 12: 50 units, using 4 a day.
  TEST_METHOD(TheAmountIsAFormulaOfTimeRoundedDown)
  {
    const CommonLogic::Pool home(500, -40, SimTime::Start());
    Assert::AreEqual(std::int64_t{500}, home.AmountTenthsAt(SimTime::Start()));
    Assert::AreEqual(std::int64_t{460}, home.AmountTenthsAt(SimTime::Start() + SimDuration::Days(1)));
    // Six hours uses exactly one unit; a millisecond more starts on the next tenth.
    Assert::AreEqual(std::int64_t{490}, home.AmountTenthsAt(SimTime::Start() + SimDuration::Hours(6)));
    Assert::AreEqual(std::int64_t{489}, home.AmountTenthsAt(SimTime::Start() + SimDuration::Hours(6) + SimDuration::Milliseconds(1)));

    const CommonLogic::Pool vesper(900, 60, SimTime::Start());
    Assert::AreEqual(std::int64_t{920}, vesper.AmountTenthsAt(SimTime::Start() + SimDuration::Hours(8) + SimDuration::Minutes(1)));
  }

  TEST_METHOD(APoolNeverGoesBelowZero)
  {
    CommonLogic::Pool pool(10, -10, SimTime::Start());
    Assert::AreEqual(std::int64_t{0}, pool.AmountTenthsAt(SimTime::Start() + SimDuration::Days(30)));

    pool.Add(SimTime::Start() + SimDuration::Hours(1), -1'000);
    Assert::AreEqual(std::int64_t{0}, pool.AmountTenthsAt(SimTime::Start() + SimDuration::Hours(1)));
  }

  // The supply alarm of section 12: under 10 days at 4 a day is under 40 units, which Home's 50
  // reach after two and a half days.
  TEST_METHOD(FirstTimeBelowIsTheExactMillisecond)
  {
    const CommonLogic::Pool home(500, -40, SimTime::Start());
    const std::optional<SimTime> alarm = home.FirstTimeBelow(400);
    const std::optional<SimTime> empty = home.FirstTimeBelow(1);
    if (!alarm.has_value() || !empty.has_value())
    {
      throw std::logic_error("A falling pool crosses every level above zero.");
    }
    Assert::IsTrue(*alarm == SimTime::Start() + SimDuration::Hours(60) + SimDuration::Milliseconds(1));
    Assert::IsTrue(home.AmountTenthsAt(*alarm) < 400);
    Assert::IsTrue(home.AmountTenthsAt(*alarm - SimDuration::Milliseconds(1)) >= 400);

    Assert::AreEqual(std::int64_t{0}, home.AmountTenthsAt(*empty));
    Assert::AreEqual(std::int64_t{1}, home.AmountTenthsAt(*empty - SimDuration::Milliseconds(1)));
  }

  TEST_METHOD(FirstTimeBelowIsNothingForAPoolThatDoesNotFall)
  {
    Assert::IsFalse(CommonLogic::Pool(400, 0, SimTime::Start()).FirstTimeBelow(100).has_value());
    Assert::IsFalse(CommonLogic::Pool(400, 30, SimTime::Start()).FirstTimeBelow(100).has_value());
    Assert::IsTrue(CommonLogic::Pool(50, 30, SimTime::Start()).FirstTimeBelow(100) == std::optional<SimTime>(SimTime::Start()));
  }

  TEST_METHOD(ChangesRebaseAtTheirTime)
  {
    CommonLogic::Pool pool(500, -40, SimTime::Start());
    const SimTime noon = SimTime::Start() + SimDuration::Hours(12);
    pool.Add(noon, 300);
    Assert::AreEqual(std::int64_t{780}, pool.AmountTenthsAt(noon));
    Assert::IsTrue(pool.Since() == noon);

    pool.SetRate(noon + SimDuration::Hours(12), 0);
    Assert::AreEqual(std::int64_t{760}, pool.AmountTenthsAt(noon + SimDuration::Days(10)));
    Assert::AreEqual(std::int64_t{0}, pool.RatePerDayTenths());
  }

  TEST_METHOD(APoolSurvivesASave)
  {
    CommonLogic::Pool original(500, -40, SimTime::Start());
    original.Add(SimTime::Start() + SimDuration::Minutes(7), 3);

    auto writer = NeuronCore::SaveArchive::ForWriting();
    original.Serialize(writer);
    auto reader = NeuronCore::SaveArchive::ForReading(writer.Bytes());
    CommonLogic::Pool restored;
    restored.Serialize(reader);
    Assert::IsTrue(reader.IsGood() && reader.AtEnd());
    Assert::IsTrue(restored == original);
  }
};

} // namespace CommonLogicTests
