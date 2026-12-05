#include "pch.h"

#include "Flight.h"
#include "Ids.h"
#include "PlaceView.h"
#include "Report.h"
#include "ResponseBudget.h"
#include "RulersDesk.h"
#include "Settlement.h"
#include "SimTime.h"
#include "Units.h"
#include "Universe.h"
#include "World.h"

#include <cmath>
#include <cstdint>
#include <optional>
#include <span>
#include <stdexcept>

using namespace Microsoft::VisualStudio::CppUnitTestFramework;
using CommonLogic::BodyId;
using CommonLogic::ForceId;
using CommonLogic::SimDuration;
using CommonLogic::SimTime;

namespace GameLogicTests
{

namespace
{

constexpr std::uint64_t SEED = 20261205;
constexpr std::uint64_t STREAM = 100;

// Arden's bodies, in the order MakeArden adds them.
constexpr BodyId HALLA{0};
constexpr BodyId BRASK{1};
constexpr BodyId TUVE{2};
constexpr BodyId VESPER_WORKS{3};
constexpr BodyId VESPER_CUT{4};
constexpr BodyId ASHFALL{5};
constexpr BodyId PALE_HARBOR{6};
constexpr BodyId FARPOINT{7};

// The thrusts an attacker flies in at: a warship's ceiling, and the cheapest there is.
constexpr std::int32_t TENTH_G_MILLI_G = 100;
const CommonLogic::FlightProfile ONE_G = {CommonLogic::MILLI_G_PER_G, std::nullopt};
const CommonLogic::FlightProfile TENTH_G = {TENTH_G_MILLI_G, std::nullopt};

// D57: what is lost or won for good, in materials. A point of strength is 20, a unit of propellant 3.
constexpr std::int64_t MATERIALS_PER_POINT = 20;
constexpr std::int64_t MATERIALS_PER_PROPELLANT = 3;
constexpr std::int64_t TENTHS = 10;
constexpr std::int64_t DAYS_PER_WEEK = 7;

// D43: a captured settlement keeps half of what was built; it is read here as half its output.
constexpr std::int64_t CAPTURE_KEEPS_PERCENT = 50;

// G1: a capture pays when it repays its bill inside about six weeks.
constexpr double PAYBACK_LIMIT_WEEKS = 6.0;

// An attack lands six hours into the run, Monday 13:00, on section 12's stores and guards, unless it
// says otherwise.
constexpr SimDuration ARRIVAL_AFTER_START = SimDuration::Hours(6);

// The run is read this often, and waits this long past the target's clock for it to fall.
constexpr SimDuration READ_STEP = SimDuration::Minutes(10);
constexpr SimDuration FALL_GRACE = SimDuration::Days(2);

// The last transmission reaches the region's governor within seconds; the run waits this long for it.
constexpr SimDuration TRANSMISSION_WAIT = SimDuration::Minutes(1);

/// A flight's departure moved until it arrives at _arrival, to the millisecond: the orbits drift,
/// so a long flight is planned from its own date. The same secant search as DoctrineTests'.
[[nodiscard]] SimTime DepartureFor(const GameLogic::Universe& _universe, BodyId _from, BodyId _to, SimTime _arrival,
                                   const CommonLogic::FlightProfile& _profile)
{
  const auto arrivalFrom = [&](SimTime _departure)
  {
    const std::optional<CommonLogic::Flight> flight = CommonLogic::PlanFlight(_universe.System(), _from, _to, _departure, _profile);
    if (!flight.has_value())
    {
      throw std::logic_error("The flight cannot be flown.");
    }
    return flight->arrival;
  };

  SimTime before = _arrival - (arrivalFrom(_arrival) - _arrival);
  SimTime after = before + SimDuration::Days(1);
  double missBefore = (arrivalFrom(before) - _arrival).InSeconds();
  for (int step = 0; step < 64; ++step)
  {
    const double missAfter = (arrivalFrom(after) - _arrival).InSeconds();
    if (std::abs(missAfter) <= 0.001)
    {
      return after;
    }
    const double slope = (missAfter - missBefore) / (after - before).InSeconds();
    if (slope == 0.0)
    {
      break;
    }
    before = after;
    missBefore = missAfter;
    after = after - SimDuration::Milliseconds(static_cast<std::int64_t>(std::llround(missAfter / slope * 1000.0)));
  }
  throw std::logic_error("The departure did not settle.");
}

/// An attack on a settlement of the scenario: a force from Ashfall, the raiders' home in these
/// tests, that lands at its target on its outbound profile, this long into the run.
struct Attack
{
  BodyId target;
  std::int32_t points = 0;
  CommonLogic::FlightProfile outbound;
  SimDuration landsAfterStart = ARRIVAL_AFTER_START;
};

/// What an attack cost and what it took, as the run gave them.
struct Outcome
{
  bool fell = false;                          // the target's clock ran out: sacked, or a home plundered
  std::int64_t propellantTenths = 0;          // every leg the attacker flew or set out on, at its strength then
  std::int32_t pointsLost = 0;                // in the fight and the siege
  CommonLogic::LastTransmission transmission; // what the target said as it fell
  std::int64_t ownOutputPerDayTenths = 0;     // what the target itself makes, in tenths of a material a day
  bool home = false;                          // a home cannot fall: it is plundered, and never captured
};

/// The bill, in tenths of a material (D57): the propellant burnt there and back, and the points lost.
/// Nothing is paid under the governors' default doctrine, which never buys an attacker off.
[[nodiscard]] std::int64_t BillTenths(const Outcome& _outcome) noexcept
{
  return MATERIALS_PER_PROPELLANT * _outcome.propellantTenths + MATERIALS_PER_POINT * TENTHS * _outcome.pointsLost;
}

/// What a sack carries off, in tenths of a material: half of what the region's stores held above
/// their reserves (section 13).
[[nodiscard]] std::int64_t SackPrizeTenths(const Outcome& _outcome) noexcept
{
  return _outcome.transmission.materialsTakenTenths + MATERIALS_PER_PROPELLANT * _outcome.transmission.propellantTakenTenths;
}

/// What a capture keeps at once, in tenths of a material: the garrison that did not get away (D43).
[[nodiscard]] std::int64_t CaptureKeepsTenths(const Outcome& _outcome) noexcept
{
  return MATERIALS_PER_POINT * TENTHS * _outcome.transmission.garrisonLostPoints;
}

/// What a captured settlement makes for its new owner each week, in tenths of a material: half of
/// what it made (D43).
[[nodiscard]] std::int64_t CaptureOutputPerWeekTenths(const Outcome& _outcome) noexcept
{
  return _outcome.ownOutputPerDayTenths * DAYS_PER_WEEK * CAPTURE_KEEPS_PERCENT / 100;
}

/// The weeks a capture takes to repay its bill from what it keeps and makes; nothing if it never
/// does, or if the target is a home, which cannot be captured.
[[nodiscard]] std::optional<double> CapturePaybackWeeks(const Outcome& _outcome) noexcept
{
  if (_outcome.home)
  {
    return std::nullopt;
  }
  const std::int64_t owed = BillTenths(_outcome) - CaptureKeepsTenths(_outcome);
  if (owed <= 0)
  {
    return 0.0;
  }
  const std::int64_t perWeek = CaptureOutputPerWeekTenths(_outcome);
  if (perWeek <= 0)
  {
    return std::nullopt;
  }
  return static_cast<double>(owed) / static_cast<double>(perWeek);
}

/// What _settlement makes itself, leaving out what it uses, in tenths of a material a day at D57's
/// prices.
[[nodiscard]] std::int64_t OwnOutputPerDayTenths(const GameLogic::RulersDesk& _desk, const GameLogic::Settlement& _settlement)
{
  std::int64_t perDay = 0;
  for (const GameLogic::Share& share : _settlement.shares)
  {
    if (share.ratePerDayTenths > 0)
    {
      const bool materials = _desk.universe.PoolResource(share.pool) == CommonLogic::Resource::Materials;
      perDay += share.ratePerDayTenths * (materials ? 1 : MATERIALS_PER_PROPELLANT);
    }
  }
  return perDay;
}

/// Runs _attack on the Ruler's Desk, under the governors' default doctrine, until the target falls,
/// the attacker is destroyed or turns for home without it, or the target's clock and FALL_GRACE have
/// passed. The attacker's legs are charged as it sets out on each: the flight in, the flight home
/// that the engine gives it after the sack, and any withdrawal or fall back. A home is plundered and
/// its raiders stay; they are charged the flight home they would take then.
[[nodiscard]] Outcome RunAttack(const Attack& _attack, std::uint64_t _stream = STREAM)
{
  GameLogic::RulersDesk desk = GameLogic::MakeRulersDesk(SEED, _stream);
  GameLogic::Universe& universe = desk.universe;
  const GameLogic::World& world = universe.Truth();
  const std::optional<GameLogic::SettlementId> target = world.SettlementAtBody(_attack.target);
  if (!target.has_value())
  {
    throw std::logic_error("The target is not a settlement.");
  }
  const GameLogic::Settlement& settlement = world.SettlementAt(*target);

  const SimTime arrival = SimTime::Start() + _attack.landsAfterStart;
  const SimTime departure = DepartureFor(universe, ASHFALL, _attack.target, arrival, _attack.outbound);
  const std::optional<ForceId> attacker =
    universe.AddForceInFlight(GameLogic::RAIDER_EMPIRE, _attack.points, ASHFALL, _attack.target, departure, _attack.outbound);
  if (!attacker.has_value() || !universe.SetHome(*attacker, ASHFALL))
  {
    throw std::logic_error("The attacker could not be placed.");
  }

  Outcome outcome;
  outcome.ownOutputPerDayTenths = OwnOutputPerDayTenths(desk, settlement);
  outcome.home = settlement.kind == CommonLogic::SettlementKind::Home;
  const std::optional<CommonLogic::Flight>& inbound = world.ForceAt(*attacker).flight;
  if (!inbound.has_value())
  {
    throw std::logic_error("The attacker is not in flight.");
  }
  SimTime chargedDeparture = inbound->departure;
  outcome.propellantTenths += CommonLogic::PropellantChargeTenths(*inbound, _attack.points);

  const SimTime limit = arrival + CommonLogic::SiegeClock(settlement.kind) + FALL_GRACE;
  bool goneHome = false;
  while (universe.Now() < limit && !outcome.fell && !goneHome)
  {
    static_cast<void>(universe.AdvanceTo(universe.Now() + READ_STEP));
    const GameLogic::Force& force = world.ForceAt(*attacker);
    if (force.flight.has_value() && force.flight->departure != chargedDeparture)
    {
      chargedDeparture = force.flight->departure;
      outcome.propellantTenths += CommonLogic::PropellantChargeTenths(*force.flight, force.strengthPoints);
    }
    outcome.fell = settlement.outputStoppedUntil.has_value();
    goneHome = force.strengthPoints == 0 || (force.flight.has_value() && force.flight->to == ASHFALL && universe.Now() > arrival);
  }
  outcome.pointsLost = _attack.points - world.ForceAt(*attacker).strengthPoints;
  if (!outcome.fell)
  {
    return outcome;
  }

  // A home's raiders stay to plunder it again; the bill counts the flight home they would take now.
  const GameLogic::Force& force = world.ForceAt(*attacker);
  if (force.strengthPoints > 0 && (!force.flight.has_value() || force.flight->to != ASHFALL))
  {
    const std::optional<CommonLogic::Flight> home =
      CommonLogic::PlanFlight(universe.System(), _attack.target, ASHFALL, universe.Now(), ONE_G);
    if (!home.has_value())
    {
      throw std::logic_error("The flight home cannot be flown.");
    }
    outcome.propellantTenths += CommonLogic::PropellantChargeTenths(*home, force.strengthPoints);
  }

  static_cast<void>(universe.AdvanceTo(universe.Now() + TRANSMISSION_WAIT));
  const std::span<const CommonLogic::LastTransmissionReading> heard = world.PlaceAt(settlement.region).view.LastTransmissions();
  if (heard.empty())
  {
    throw std::logic_error("The target fell without a last transmission.");
  }
  outcome.transmission = heard.back().transmission;
  return outcome;
}

/// One target of the table: the smallest force from Ashfall at 1 g that takes it, found by running
/// every force from one point up, and what the table says of the attack.
struct Row
{
  BodyId target;
  std::int32_t smallestPoints = 0;
  bool raidPays = false;                       // a sack carries off more than its bill
  std::optional<bool> captureRepaysInSixWeeks; // nothing where the table is too close to call
};

// The table of Design/Playtests/Rules1-Checks.md at 1 g, seed 20261205 and stream 100. Brask's
// capture repays in 6.5 weeks at 1 g and in 4.6 at 0.1 g: about six weeks, which is not pinned.
const Row TABLE[] = {
  {HALLA, 10, false, false},       // a home is plundered after seven days, and never captured
  {BRASK, 8, false, std::nullopt}, // 2.4 AU from Ashfall; Home's reserve of 8 beats fewer
  {TUVE, 8, false, false},         // a yard makes nothing
  {VESPER_WORKS, 4, true, true},   // Ashfall's own group
  {VESPER_CUT, 3, true, true},     // Ashfall's own group
  {PALE_HARBOR, 4, false, false},  // 36 AU from Ashfall
  {FARPOINT, 2, false, true},      // 36 AU from Ashfall, and the richest site
};

} // namespace

// MvpPlan S4.11 and G1: the attacker's bill and prize for every target of the scenario (D43), in
// D57's materials. Design/Playtests/Rules1-Checks.md has the table at three thrusts and eight
// streams, and how it was measured; these hold its shape at 1 g on one stream.
TEST_CLASS(AttackerBillTests)
{
public:
  TEST_METHOD(OnePointLessDoesNotTakeTheTarget)
  {
    // The table's forces are the smallest that take their targets: a raider one point weaker is
    // met by the relief the governors' default doctrine sends, or refuses the guard it finds.
    for (const Row& row : TABLE)
    {
      Assert::IsFalse(RunAttack({row.target, row.smallestPoints - 1, ONE_G}).fell, L"One point less takes the target.");
    }
  }

  TEST_METHOD(SomeCaptureRepaysAndRaidingStoresAtRangeDoesNot)
  {
    // G1. A sack inside Ashfall's own group carries off several times its bill. Anywhere else the
    // flights there and home cost more than half the stores above their reserves, even flown in at
    // 0.1 g, the cheapest thrust there is. A capture keeps half of what its site makes for good, so
    // a rich site repays even across 36 AU; a yard and a home never do.
    int repaid = 0;
    for (const Row& row : TABLE)
    {
      const Outcome outcome = RunAttack({row.target, row.smallestPoints, ONE_G});
      Assert::IsTrue(outcome.fell, L"The smallest force does not take its target.");
      Assert::AreEqual(row.raidPays, SackPrizeTenths(outcome) > BillTenths(outcome), L"A raid pays where the table says it does not.");
      if (!row.raidPays)
      {
        const Outcome slow = RunAttack({row.target, row.smallestPoints, TENTH_G});
        Assert::IsTrue(slow.fell && SackPrizeTenths(slow) < BillTenths(slow), L"A raid at range pays at 0.1 g.");
      }

      const std::optional<double> weeks = CapturePaybackWeeks(outcome);
      const bool repays = weeks.has_value() && *weeks < PAYBACK_LIMIT_WEEKS;
      if (row.captureRepaysInSixWeeks.has_value())
      {
        Assert::AreEqual(*row.captureRepaysInSixWeeks, repays, L"A capture repays where the table says it does not.");
      }
      repaid += repays ? 1 : 0;
    }
    Assert::IsTrue(repaid > 0, L"No target repays its capture inside six weeks.");
  }
};

} // namespace GameLogicTests
