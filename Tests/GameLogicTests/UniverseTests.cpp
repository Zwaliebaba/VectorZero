#include "pch.h"

#include "Random.h"
#include "SaveArchive.h"
#include "SimTime.h"
#include "Universe.h"

#include <array>
#include <cstdint>
#include <optional>
#include <stdexcept>
#include <utility>
#include <vector>

using namespace Microsoft::VisualStudio::CppUnitTestFramework;
using CommonLogic::SimDuration;
using CommonLogic::SimTime;

namespace GameLogicTests
{

namespace
{

constexpr std::uint64_t SEED = 20261204;
constexpr std::uint64_t STREAM = 1;

struct PoolSeed
{
  std::int64_t amountTenths;
  std::int64_t ratePerDayTenths;
};

// The six pools of MvpPlan section 12, with their net daily rates: Home's materials and
// propellant, Vesper's, and the Pale's.
constexpr std::array<PoolSeed, 6> SECTION_TWELVE_POOLS = {{
  {1'200, 100},
  {500, -40},
  {400, 0},
  {900, 60},
  {300, 0},
  {800, 80},
}};

constexpr std::uint32_t HOME_PROPELLANT = 1;

[[nodiscard]] GameLogic::Universe MakeUniverse()
{
  GameLogic::Universe universe(SEED, STREAM);
  for (const PoolSeed& pool : SECTION_TWELVE_POOLS)
  {
    static_cast<void>(universe.AddPool(pool.amountTenths, pool.ratePerDayTenths));
  }
  return universe;
}

/// A fortnight of deliveries, withdrawals and changes of rate at times a seeded generator picks,
/// all scheduled at the start, so that the run is driven by its queue alone.
void ScheduleFortnight(GameLogic::Universe& _universe)
{
  NeuronCore::Random random(7, 11);
  const auto fortnightMilliseconds = static_cast<std::uint32_t>(SimDuration::Days(14).InMilliseconds());
  for (int index = 0; index < 300; ++index)
  {
    const std::uint32_t pool = random.Below(static_cast<std::uint32_t>(SECTION_TWELVE_POOLS.size()));
    const SimTime when = SimTime::Start() + SimDuration::Milliseconds(random.Below(fortnightMilliseconds));
    if (random.Below(4) == 0)
    {
      const std::int64_t rate = static_cast<std::int64_t>(random.Below(201)) - 120;
      Assert::IsTrue(_universe.ScheduleRateChange(pool, when, rate));
    }
    else
    {
      const std::int64_t amount = static_cast<std::int64_t>(random.Below(601)) - 300;
      Assert::IsTrue(_universe.ScheduleDelivery(pool, when, amount));
    }
  }
}

[[nodiscard]] GameLogic::Universe SaveAndLoad(const GameLogic::Universe& _universe)
{
  NeuronCore::SaveArchive written = _universe.Save();
  auto reader = NeuronCore::SaveArchive::ForReading(written.Bytes());
  std::optional<GameLogic::Universe> loaded = GameLogic::Universe::Load(reader);
  if (!loaded.has_value())
  {
    throw std::logic_error("A save this build wrote was refused.");
  }
  return *loaded;
}

[[nodiscard]] std::optional<GameLogic::Universe> LoadBytes(std::vector<std::byte> _bytes)
{
  auto reader = NeuronCore::SaveArchive::ForReading(std::move(_bytes));
  return GameLogic::Universe::Load(reader);
}

} // namespace

TEST_CLASS(UniverseTests)
{
public:
  TEST_METHOD(AdvanceToMovesTheClockAndNeverBack)
  {
    GameLogic::Universe universe = MakeUniverse();
    const SimTime noon = SimTime::Start() + SimDuration::Hours(5);
    Assert::IsTrue(universe.AdvanceTo(noon));
    Assert::IsTrue(universe.Now() == noon);
    Assert::IsFalse(universe.AdvanceTo(noon - SimDuration::Milliseconds(1)));
    Assert::IsTrue(universe.Now() == noon);
    Assert::IsTrue(universe.AdvanceTo(noon));
  }

  TEST_METHOD(NothingIsScheduledInThePastOrForAPoolThatDoesNotExist)
  {
    GameLogic::Universe universe = MakeUniverse();
    static_cast<void>(universe.AdvanceTo(SimTime::Start() + SimDuration::Days(1)));
    Assert::IsFalse(universe.ScheduleDelivery(0, SimTime::Start(), 10));
    Assert::IsFalse(universe.ScheduleDelivery(99, universe.Now(), 10));
    Assert::IsTrue(universe.ScheduleDelivery(0, universe.Now(), 10));
  }

  // Section 12: Home's 50 propellant at 4 a day raise the supply alarm on Wednesday evening if
  // convoy V-7 is lost, and not within the week if it lands its 30 on Wednesday at 12:00. The run
  // starts on Monday at 07:00.
  TEST_METHOD(TheSupplyAlarmFiresOnWednesdayEveningWithoutConvoyVSeven)
  {
    const SimDuration mondaySeven = SimDuration::Hours(7);
    GameLogic::Universe lost = MakeUniverse();
    Assert::IsFalse(lost.IsPoolLow(HOME_PROPELLANT));
    static_cast<void>(lost.AdvanceTo(SimTime::Start() + SimDuration::Hours(60)));
    Assert::IsFalse(lost.IsPoolLow(HOME_PROPELLANT));
    static_cast<void>(lost.AdvanceTo(SimTime::Start() + SimDuration::Hours(60) + SimDuration::Milliseconds(1)));
    Assert::IsTrue(lost.IsPoolLow(HOME_PROPELLANT));
    Assert::AreEqual("Wed 19:00", CommonLogic::FormatClock(lost.Now(), mondaySeven).c_str());

    GameLogic::Universe delivered = MakeUniverse();
    const SimTime wednesdayNoon = SimTime::Start() + SimDuration::Days(2) + SimDuration::Hours(5);
    Assert::IsTrue(delivered.ScheduleDelivery(HOME_PROPELLANT, wednesdayNoon, 300));
    static_cast<void>(delivered.AdvanceTo(SimTime::Start() + SimDuration::Days(7)));
    Assert::IsFalse(delivered.IsPoolLow(HOME_PROPELLANT));
  }

  TEST_METHOD(APoolRunsDryAndRecoversWithADelivery)
  {
    GameLogic::Universe universe = MakeUniverse();
    static_cast<void>(universe.AdvanceTo(SimTime::Start() + SimDuration::Days(13)));
    Assert::IsTrue(universe.IsPoolEmpty(HOME_PROPELLANT));
    Assert::AreEqual(std::int64_t{0}, universe.PoolAmountTenths(HOME_PROPELLANT));

    Assert::IsTrue(universe.ScheduleDelivery(HOME_PROPELLANT, universe.Now() + SimDuration::Hours(1), 1'000));
    static_cast<void>(universe.AdvanceTo(universe.Now() + SimDuration::Hours(1)));
    Assert::IsFalse(universe.IsPoolEmpty(HOME_PROPELLANT));
    Assert::IsFalse(universe.IsPoolLow(HOME_PROPELLANT));
    Assert::AreEqual(std::int64_t{1'000}, universe.PoolAmountTenths(HOME_PROPELLANT));
  }

  TEST_METHOD(ARateChangeReplacesThePredictedEvents)
  {
    GameLogic::Universe universe = MakeUniverse();
    const std::size_t pending = universe.PendingEventCount();
    Assert::IsTrue(universe.ScheduleRateChange(HOME_PROPELLANT, SimTime::Start() + SimDuration::Days(1), 0));
    static_cast<void>(universe.AdvanceTo(SimTime::Start() + SimDuration::Days(1)));

    // The alarm and the empty pool that the old rate predicted are canceled, not left to fire.
    Assert::AreEqual(pending - 2, universe.PendingEventCount());
    static_cast<void>(universe.AdvanceTo(SimTime::Start() + SimDuration::Days(30)));
    Assert::IsFalse(universe.IsPoolLow(HOME_PROPELLANT));
    Assert::AreEqual(std::int64_t{460}, universe.PoolAmountTenths(HOME_PROPELLANT));
  }

  TEST_METHOD(ARoundTripLeavesTheStateUnchanged)
  {
    GameLogic::Universe universe = MakeUniverse();
    ScheduleFortnight(universe);
    static_cast<void>(universe.AdvanceTo(SimTime::Start() + SimDuration::Days(5) + SimDuration::Milliseconds(123)));

    const GameLogic::Universe loaded = SaveAndLoad(universe);
    Assert::IsTrue(loaded.Save().Bytes() == universe.Save().Bytes());
    Assert::IsTrue(loaded.Now() == universe.Now());
    Assert::AreEqual(universe.PendingEventCount(), loaded.PendingEventCount());
  }

  // MvpPlan S1.7, the catch-up test: a run straight to day 14 and a run saved and reloaded at day 3
  // and at day 9 end in the same state, bit for bit (MvpPlan 3.6, ADR-005).
  TEST_METHOD(CatchingUpAfterALoadGivesTheSameState)
  {
    const SimTime dayThree = SimTime::Start() + SimDuration::Days(3);
    const SimTime dayNine = SimTime::Start() + SimDuration::Days(9);
    const SimTime dayFourteen = SimTime::Start() + SimDuration::Days(14);

    GameLogic::Universe straight = MakeUniverse();
    ScheduleFortnight(straight);
    static_cast<void>(straight.AdvanceTo(dayFourteen));

    GameLogic::Universe interrupted = MakeUniverse();
    ScheduleFortnight(interrupted);
    static_cast<void>(interrupted.AdvanceTo(dayThree));
    GameLogic::Universe second = SaveAndLoad(interrupted);
    static_cast<void>(second.AdvanceTo(dayNine));
    GameLogic::Universe third = SaveAndLoad(second);
    static_cast<void>(third.AdvanceTo(dayFourteen));

    Assert::AreEqual(straight.StateHash(), third.StateHash());

    // And the hash is a hash of something: a run without the fortnight's events ends elsewhere.
    GameLogic::Universe quiet = MakeUniverse();
    static_cast<void>(quiet.AdvanceTo(dayFourteen));
    Assert::AreNotEqual(straight.StateHash(), quiet.StateHash());
  }

  // Visits catch up in many small steps rather than one: that must not change the state either.
  TEST_METHOD(SmallStepsGiveTheSameStateAsOneLeap)
  {
    GameLogic::Universe leap = MakeUniverse();
    ScheduleFortnight(leap);
    static_cast<void>(leap.AdvanceTo(SimTime::Start() + SimDuration::Days(14)));

    GameLogic::Universe steps = MakeUniverse();
    ScheduleFortnight(steps);
    for (SimTime now = SimTime::Start(); now < SimTime::Start() + SimDuration::Days(14); now += SimDuration::Minutes(37))
    {
      static_cast<void>(steps.AdvanceTo(now));
    }
    static_cast<void>(steps.AdvanceTo(SimTime::Start() + SimDuration::Days(14)));

    Assert::AreEqual(leap.StateHash(), steps.StateHash());
  }

  TEST_METHOD(ASaveFromAnotherVersionOrDamagedIsRefused)
  {
    GameLogic::Universe universe = MakeUniverse();
    ScheduleFortnight(universe);
    const std::vector<std::byte> good = universe.Save().Bytes();
    Assert::IsTrue(LoadBytes(good).has_value());

    std::vector<std::byte> magic = good;
    magic[0] = std::byte{'X'};
    Assert::IsFalse(LoadBytes(magic).has_value());

    // The version follows the four bytes of the magic number: here, the one before this build's.
    std::vector<std::byte> version = good;
    version[4] = std::byte{9};
    Assert::IsFalse(LoadBytes(version).has_value());

    std::vector<std::byte> truncated = good;
    truncated.pop_back();
    Assert::IsFalse(LoadBytes(truncated).has_value());

    std::vector<std::byte> trailing = good;
    trailing.push_back(std::byte{0});
    Assert::IsFalse(LoadBytes(trailing).has_value());

    Assert::IsFalse(LoadBytes({}).has_value());
  }

  TEST_METHOD(TheRunKeepsItsDelayScale)
  {
    const GameLogic::Universe comparison(SEED, STREAM, 500);
    Assert::AreEqual(500, comparison.DelayScaleHundredths());
    Assert::AreEqual(500, SaveAndLoad(comparison).DelayScaleHundredths());
    Assert::AreEqual(CommonLogic::LIGHT_DELAY_SCALE_HUNDREDTHS, MakeUniverse().DelayScaleHundredths());
  }
};

} // namespace GameLogicTests
