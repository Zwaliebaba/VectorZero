#include "pch.h"

#include "Pool.h"
#include "SaveArchive.h"
#include "SimTime.h"

#include <algorithm>
#include <cstddef>
#include <cstdint>
#include <optional>
#include <stdexcept>
#include <vector>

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

  // SA.1: a store with a limit (D45). What is made beyond it is lost, and a full store stays full.
  TEST_METHOD(APoolNeverRisesAboveItsLimit)
  {
    CommonLogic::Pool pool(1'000, 240, SimTime::Start(), 1'200);
    Assert::AreEqual(std::int64_t{1'120}, pool.AmountTenthsAt(SimTime::Start() + SimDuration::Hours(12)));
    Assert::AreEqual(std::int64_t{1'200}, pool.AmountTenthsAt(SimTime::Start() + SimDuration::Days(1)));
    Assert::AreEqual(std::int64_t{1'200}, pool.AmountTenthsAt(SimTime::Start() + SimDuration::Days(30)));

    // A delivery that does not fit is lost; a withdrawal from a full store starts from the limit.
    pool.Add(SimTime::Start() + SimDuration::Days(2), 500);
    Assert::AreEqual(std::int64_t{1'200}, pool.AmountTenthsAt(SimTime::Start() + SimDuration::Days(2)));
    pool.Add(SimTime::Start() + SimDuration::Days(2), -200);
    Assert::AreEqual(std::int64_t{1'000}, pool.AmountTenthsAt(SimTime::Start() + SimDuration::Days(2)));

    // A higher limit lets it fill further; a lower one trims what lies above it.
    pool.SetLimit(SimTime::Start() + SimDuration::Days(2), 2'000);
    Assert::AreEqual(std::int64_t{1'240}, pool.AmountTenthsAt(SimTime::Start() + SimDuration::Days(3)));
    pool.SetLimit(SimTime::Start() + SimDuration::Days(3), 900);
    Assert::AreEqual(std::int64_t{900}, pool.AmountTenthsAt(SimTime::Start() + SimDuration::Days(3)));
    Assert::AreEqual(std::int64_t{900}, pool.LimitTenths());

    // A pool without a limit has none, and one made above its limit starts at it.
    Assert::AreEqual(CommonLogic::NO_LIMIT_TENTHS, CommonLogic::Pool(10, 0, SimTime::Start()).LimitTenths());
    Assert::AreEqual(std::int64_t{50}, CommonLogic::Pool(80, 0, SimTime::Start(), 50).AmountTenthsAt(SimTime::Start()));
  }

  // A full store rebased at an event and one that was not agree, as an unlimited one does (ADR-005).
  TEST_METHOD(AFullPoolRebasedAgreesWithOneThatWasNot)
  {
    const CommonLogic::Pool straight(1'400, 60, SimTime::Start(), 1'500);
    CommonLogic::Pool rebased = straight;
    rebased.SetRate(SimTime::Start() + SimDuration::Days(20), 60);
    for (const std::int64_t day : {21, 25, 40})
    {
      const SimTime when = SimTime::Start() + SimDuration::Days(day);
      Assert::AreEqual(straight.AmountTenthsAt(when), rebased.AmountTenthsAt(when));
    }
  }

  TEST_METHOD(ALimitSurvivesASaveAndAnAmountAboveItIsRefused)
  {
    const CommonLogic::Pool original(300, 60, SimTime::Start(), 1'500);
    auto writer = NeuronCore::SaveArchive::ForWriting();
    CommonLogic::Pool copy = original;
    copy.Serialize(writer);
    auto reader = NeuronCore::SaveArchive::ForReading(writer.Bytes());
    CommonLogic::Pool restored;
    restored.Serialize(reader);
    Assert::IsTrue(reader.IsGood() && reader.AtEnd());
    Assert::IsTrue(restored == original);

    // The limit is the eight bytes after the amount, the rate and the time: here, under the amount.
    std::vector<std::byte> bytes = writer.Bytes();
    constexpr std::size_t LIMIT_OFFSET = 8 + 8 + 8;
    std::fill(bytes.begin() + LIMIT_OFFSET, bytes.begin() + LIMIT_OFFSET + 8, std::byte{0});
    bytes[LIMIT_OFFSET] = std::byte{100};
    auto damaged = NeuronCore::SaveArchive::ForReading(bytes);
    CommonLogic::Pool refused;
    refused.Serialize(damaged);
    Assert::IsFalse(damaged.IsGood());
  }
};

} // namespace CommonLogicTests
