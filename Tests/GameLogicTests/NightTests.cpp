#include "pch.h"

#include "Catalogue.h"
#include "Fight.h"
#include "Flight.h"
#include "Governor.h"
#include "Message.h"
#include "Order.h"
#include "PlaceView.h"
#include "Report.h"
#include "RulersDesk.h"
#include "Sensing.h"
#include "Settlement.h"
#include "SimTime.h"
#include "Situation.h"
#include "StarSystem.h"
#include "Track.h"
#include "Tuning.h"
#include "Units.h"
#include "Universe.h"
#include "World.h"

#include <algorithm>
#include <array>
#include <cstddef>
#include <cstdint>
#include <format>
#include <optional>
#include <stdexcept>
#include <string>
#include <utility>
#include <vector>

using namespace Microsoft::VisualStudio::CppUnitTestFramework;
using CommonLogic::BodyId;
using CommonLogic::ForceId;
using CommonLogic::GuardRule;
using CommonLogic::Response;
using CommonLogic::SimDuration;
using CommonLogic::SimTime;
using CommonLogic::Situation;
using CommonLogic::SituationKind;
using GameLogic::RulersDesk;

namespace GameLogicTests
{

namespace
{

constexpr std::uint64_t SEED = 20261205;
constexpr std::uint64_t STREAM = 100;

// Arden's bodies, in the order MakeArden adds them.
constexpr BodyId VESPER_WORKS{3};
constexpr BodyId ASHFALL{5};

const CommonLogic::FlightProfile ONE_G = {CommonLogic::MILLI_G_PER_G, std::nullopt};

// The night (MvpPlan section 14): an arrival at double strength, timed for just after the last
// evening visit, against a guarded settlement. On Tuesday night the Vesper Guard of 3 and the court
// ship of 1, which carries the seat and docked on Tuesday at 07:00, are at Vesper Works; a raider of
// 8 flies in from Ashfall at 1 g and arrives at 22:15. The run starts on Monday at 07:00.
constexpr std::int32_t RAIDER_POINTS = 8;
constexpr SimDuration RAID_ARRIVAL = SimDuration::Hours(39) + SimDuration::Minutes(15);
constexpr int DEPARTURE_CORRECTIONS = 4;

// The run goes on until a sack would have been counted in full: a developed settlement's clock of
// 72 hours, and the 7 days without output after it.
constexpr SimDuration AFTER_ARRIVAL = SimDuration::Days(10);

// The local time of day at sim time 0, and the rulers' habits, in minutes of the local day.
constexpr std::int64_t MINUTES_PER_HOUR = 60;
constexpr std::int64_t MINUTES_PER_DAY = 24 * MINUTES_PER_HOUR;
constexpr std::int64_t START_MINUTE_OF_DAY = 7 * MINUTES_PER_HOUR;
constexpr std::array<std::int64_t, 4> FOUR_VISITS_MINUTE_OF_DAY = {7 * MINUTES_PER_HOUR, 12 * MINUTES_PER_HOUR, 17 * MINUTES_PER_HOUR,
                                                                   22 * MINUTES_PER_HOUR};
constexpr std::int64_t AWAKE_FROM_MINUTE_OF_DAY = 7 * MINUTES_PER_HOUR;
constexpr std::int64_t AWAKE_UNTIL_MINUTE_OF_DAY = 23 * MINUTES_PER_HOUR;
constexpr std::int64_t CHECK_INTERVAL_MINUTES = 30;

// The run is stepped a minute at a time: the ruler who never leaves looks at every step, and the
// use that rationing saves is counted at every step.
constexpr SimDuration STEP = SimDuration::Minutes(1);

// D57: what is lost for good, in materials. A point of strength is 20, a unit of propellant 3.
constexpr std::int64_t MATERIALS_PER_POINT = 20;
constexpr std::int64_t MATERIALS_PER_PROPELLANT = 3;
constexpr std::int64_t TENTHS = 10;

// G1 (MvpPlan section 15): what is lost for good differs between the rulers by under a tenth of a
// week's output of the region struck.
constexpr std::int64_t DAYS_PER_WEEK = 7;

enum class Ruler : std::uint8_t
{
  FourVisitsADay, // at 07:00, 12:00, 17:00 and 22:00
  EveryHalfHour,  // every half hour from 07:00 to 23:00, and asleep until 07:00
  NeverLeaves     // at every step
};

constexpr std::array<Ruler, 3> RULERS = {Ruler::FourVisitsADay, Ruler::EveryHalfHour, Ruler::NeverLeaves};

/// Whether _ruler looks at the desk at _now.
[[nodiscard]] bool Looks(Ruler _ruler, SimTime _now) noexcept
{
  const std::int64_t minuteOfDay = (_now.InMilliseconds() / CommonLogic::MILLISECONDS_PER_MINUTE + START_MINUTE_OF_DAY) % MINUTES_PER_DAY;
  switch (_ruler)
  {
  case Ruler::FourVisitsADay:
    return std::ranges::find(FOUR_VISITS_MINUTE_OF_DAY, minuteOfDay) != FOUR_VISITS_MINUTE_OF_DAY.end();
  case Ruler::EveryHalfHour:
    return minuteOfDay >= AWAKE_FROM_MINUTE_OF_DAY && minuteOfDay <= AWAKE_UNTIL_MINUTE_OF_DAY && minuteOfDay % CHECK_INTERVAL_MINUTES == 0;
  case Ruler::NeverLeaves:
    return true;
  }
  return false;
}

/// Whether the seat's last report of one of its forces puts it docked at _body at _now: it was there
/// and had not left, or the flight it last heard of ends there and has arrived.
[[nodiscard]] bool ReportedAt(const CommonLogic::ForceReport& _report, BodyId _body, SimTime _now, const CommonLogic::StarSystem& _system)
{
  if (!_report.flight.has_value())
  {
    return _report.body == _body;
  }
  if (_report.flight->to != _body)
  {
    return false;
  }
  const std::optional<CommonLogic::Flight> flight =
    CommonLogic::PlanFlight(_system, _report.body, _report.flight->to, _report.flight->departure, _report.flight->profile);
  return flight.has_value() && flight->arrival <= _now;
}

/// The rulers' one fixed rule, read from the seat's view and nothing else. Unknown contact inbound
/// is answered by covering the approach where the guard, as the seat last heard of it, would accept
/// the contact as the seat's track counts it without its dug-in point, and by a shadow otherwise. A
/// settlement under assault is answered by buying them off. The other three situations are left to
/// doctrine. A governor applies the default where the answer's own condition does not hold.
[[nodiscard]] std::optional<Response> Rule(const CommonLogic::PlaceView& _view, const Situation& _situation, SimTime _now,
                                           const CommonLogic::StarSystem& _system)
{
  switch (_situation.about.kind)
  {
  case SituationKind::UnknownContactInbound:
  {
    const BodyId settlement{static_cast<std::uint16_t>(_situation.about.subject)};
    std::int32_t guardPoints = 0;
    for (const CommonLogic::ForceReading& reading : _view.OwnForces())
    {
      if (ReportedAt(reading.report, settlement, _now, _system))
      {
        guardPoints += reading.report.strengthPoints;
      }
    }
    std::int32_t contactPoints = 0;
    const CommonLogic::Track* track = _situation.contact.has_value() ? _view.Find(*_situation.contact) : nullptr;
    if (track != nullptr && track->Current().report.brightness != CommonLogic::Brightness::Coasting)
    {
      const CommonLogic::TrackReport& report = track->Current().report;
      contactPoints = std::max(1, (report.strengthLowPoints + report.strengthHighPoints) / 2);
    }
    const bool covers = guardPoints > 0 && CommonLogic::Accepts(CommonLogic::DEFAULT_ACCEPTED_ODDS, guardPoints, contactPoints);
    return covers ? Response::CoverTheApproach : Response::Shadow;
  }
  case SituationKind::SettlementUnderAssault:
    return Response::BuyThemOff;
  case SituationKind::SettlementThreatened:
  case SituationKind::ConvoyThreatened:
  case SituationKind::SupplyLow:
    return std::nullopt;
  }
  return std::nullopt;
}

/// Each open situation the seat's view shows that _answered does not hold yet is answered by the
/// rule, unless what was done already is what the rule would do, and is added to _answered.
void Look(RulersDesk& _desk, std::vector<std::pair<std::uint16_t, std::uint32_t>>& _answered)
{
  const CommonLogic::PlaceView& view = _desk.universe.View(_desk.seat);
  std::vector<CommonLogic::OrderRequest> answers;
  for (const CommonLogic::SituationReading& reading : view.Situations())
  {
    const Situation& situation = reading.report.situation;
    const std::pair<std::uint16_t, std::uint32_t> key{reading.report.region.index, situation.id};
    if (situation.ended.has_value() || std::ranges::find(_answered, key) != _answered.end())
    {
      continue;
    }
    _answered.push_back(key);
    const std::optional<Response> response = Rule(view, situation, _desk.universe.Now(), _desk.universe.System());
    if (!response.has_value() || situation.applied == response)
    {
      continue;
    }
    CommonLogic::OrderRequest answer{CommonLogic::OrderKind::Answer, reading.report.region};
    answer.response = *response;
    answer.premise = situation.about;
    answers.push_back(answer);
  }
  // Sent once the view has been read: each order the seat sends is recorded in its own view.
  for (const CommonLogic::OrderRequest& answer : answers)
  {
    if (!_desk.universe.Submit(_desk.seat, answer).has_value())
    {
      throw std::logic_error("An answer could not be sent.");
    }
  }
}

/// What the empire holds at the end of a night, as SweepTests counts it for D57. Use that rationing
/// saved is counted apart and taken off: the stores hold it only because the region went without.
struct Ledger
{
  std::int64_t strengthPoints = 0;
  std::int64_t materialsTenths = 0;
  std::int64_t propellantTenths = 0;
  // Tenths of a unit times percent times milliseconds, divided out once at the end.
  std::int64_t savedMaterials = 0;
  std::int64_t savedPropellant = 0;
};

[[nodiscard]] bool IsMaterials(const RulersDesk& _desk, std::uint32_t _pool) noexcept
{
  return _pool == _desk.homeMaterials || _pool == _desk.vesperMaterials || _pool == _desk.paleMaterials;
}

/// Adds to _ledger the use that rationing saves from now until _next.
void CountRationing(const RulersDesk& _desk, SimTime _next, Ledger& _ledger)
{
  const std::int64_t stepMilliseconds = (_next - _desk.universe.Now()).InMilliseconds();
  for (const GameLogic::Settlement& settlement : _desk.universe.Truth().Settlements())
  {
    const GameLogic::Governor* governor = _desk.universe.GovernorOf(settlement.region);
    if (governor == nullptr || !governor->IsRationing())
    {
      continue;
    }
    for (const GameLogic::Share& share : settlement.shares)
    {
      if (share.ratePerDayTenths < 0)
      {
        const std::int64_t saved = -share.ratePerDayTenths * (100 - CommonLogic::RATION_PERCENT) * stepMilliseconds;
        (IsMaterials(_desk, share.pool) ? _ledger.savedMaterials : _ledger.savedPropellant) += saved;
      }
    }
  }
}

void Tally(const RulersDesk& _desk, Ledger& _ledger)
{
  const GameLogic::World& world = _desk.universe.Truth();
  for (std::size_t index = 0; index < world.ForceCount(); ++index)
  {
    const GameLogic::Force& force = world.ForceAt(ForceId{static_cast<std::uint16_t>(index)});
    if (force.empire == GameLogic::PLAYER_EMPIRE)
    {
      _ledger.strengthPoints += force.strengthPoints;
    }
  }
  for (const std::uint32_t pool : {_desk.homeMaterials, _desk.vesperMaterials, _desk.paleMaterials})
  {
    _ledger.materialsTenths += _desk.universe.PoolAmountTenths(pool);
  }
  for (const std::uint32_t pool : {_desk.homePropellant, _desk.vesperPropellant, _desk.palePropellant})
  {
    _ledger.propellantTenths += _desk.universe.PoolAmountTenths(pool);
  }
}

/// What a night lost for good against _base, in tenths of a material (D57).
[[nodiscard]] std::int64_t LossTenths(const Ledger& _base, const Ledger& _run) noexcept
{
  constexpr std::int64_t SAVED_DIVISOR = 100 * CommonLogic::MILLISECONDS_PER_DAY;
  const auto held = [](std::int64_t _storeTenths, std::int64_t _saved) { return _storeTenths - _saved / SAVED_DIVISOR; };
  return MATERIALS_PER_POINT * TENTHS * (_base.strengthPoints - _run.strengthPoints) +
         (held(_base.materialsTenths, _base.savedMaterials) - held(_run.materialsTenths, _run.savedMaterials)) +
         MATERIALS_PER_PROPELLANT *
           (held(_base.propellantTenths, _base.savedPropellant) - held(_run.propellantTenths, _run.savedPropellant));
}

/// The scenario of section 12, its convoys sailing, under _rule. With _ruler, the raid comes and
/// _ruler looks at the desk by its habit; without, the same days pass with no raid and nobody looks,
/// which is what every night is measured against.
[[nodiscard]] Ledger Night(GuardRule _rule, std::optional<Ruler> _ruler)
{
  RulersDesk desk = GameLogic::MakeRulersDesk(SEED, STREAM);
  desk.universe.SetGuardRule(_rule);
  GameLogic::AddConvoys(desk);

  const SimTime arrival = SimTime::Start() + RAID_ARRIVAL;
  if (_ruler.has_value())
  {
    SimTime departure = arrival;
    for (int correction = 0; correction < DEPARTURE_CORRECTIONS; ++correction)
    {
      const std::optional<CommonLogic::Flight> flight =
        CommonLogic::PlanFlight(desk.universe.System(), ASHFALL, VESPER_WORKS, departure, ONE_G);
      if (!flight.has_value())
      {
        throw std::logic_error("The raid cannot be flown.");
      }
      departure = departure + (arrival - flight->arrival);
    }
    const std::optional<ForceId> raider =
      desk.universe.AddForceInFlight(GameLogic::RAIDER_EMPIRE, RAIDER_POINTS, ASHFALL, VESPER_WORKS, departure, ONE_G);
    if (!raider.has_value() || !desk.universe.SetHome(*raider, ASHFALL))
    {
      throw std::logic_error("The raider could not be placed.");
    }
  }

  Ledger ledger;
  std::vector<std::pair<std::uint16_t, std::uint32_t>> answered;
  const SimTime end = arrival + AFTER_ARRIVAL;
  while (desk.universe.Now() < end)
  {
    const SimTime next = desk.universe.Now() + STEP;
    CountRationing(desk, next, ledger);
    static_cast<void>(desk.universe.AdvanceTo(next));
    if (_ruler.has_value() && Looks(*_ruler, next))
    {
      Look(desk, answered);
    }
  }
  Tally(desk, ledger);
  return ledger;
}

/// A tenth of a week of what the settlements of _region make, priced by D57, in tenths of a material.
[[nodiscard]] std::int64_t TenthOfAWeeksOutputTenths(const RulersDesk& _desk, CommonLogic::PlaceId _region)
{
  std::int64_t perDayTenths = 0;
  for (const GameLogic::Settlement& settlement : _desk.universe.Truth().Settlements())
  {
    for (const GameLogic::Share& share : settlement.shares)
    {
      if (settlement.region == _region && share.ratePerDayTenths > 0)
      {
        perDayTenths += share.ratePerDayTenths * (IsMaterials(_desk, share.pool) ? 1 : MATERIALS_PER_PROPELLANT);
      }
    }
  }
  return perDayTenths * DAYS_PER_WEEK / TENTHS;
}

} // namespace

// S4.11 and G1: the scripted night, for a ruler who visits four times a day, one who checks every
// half hour and one who never leaves, under each guard rule (D54). What each loses for good is
// written to Design/Playtests/Rules1-Checks.md with how it was measured.
TEST_CLASS(NightTests)
{
public:
  TEST_METHOD(TheThreeRulersLoseAlikeUnderEachGuardRule)
  {
    const RulersDesk desk = GameLogic::MakeRulersDesk(SEED, STREAM);
    const std::int64_t tenthOfAWeekTenths = TenthOfAWeeksOutputTenths(desk, desk.vesper);
    const std::int64_t buyOffTenths = CommonLogic::BUY_OFF_FIRST_PRICE_MATERIALS * TENTHS;

    for (const GuardRule rule : {GuardRule::InsideTheWalls, GuardRule::Withdraw})
    {
      const Ledger base = Night(rule, std::nullopt);
      std::array<std::int64_t, RULERS.size()> losses{};
      for (std::size_t index = 0; index < RULERS.size(); ++index)
      {
        const Ledger night = Night(rule, RULERS[index]);
        losses[index] = LossTenths(base, night);

        // Every ruler buys the raiders off before the clock runs out, and no strength is lost.
        Assert::AreEqual(base.strengthPoints, night.strengthPoints, L"A ruler lost strength on the night.");
        Assert::IsTrue(losses[index] >= buyOffTenths, L"A ruler did not pay the raiders off.");
      }
      const std::string line = std::format(
        "S4.11 night, {}: lost for good {:.1f}, {:.1f} and {:.1f} materials; a tenth of a week of Vesper's output is {:.1f}",
        rule == GuardRule::InsideTheWalls ? "inside the walls" : "withdraw", static_cast<double>(losses[0]) / TENTHS,
        static_cast<double>(losses[1]) / TENTHS, static_cast<double>(losses[2]) / TENTHS, static_cast<double>(tenthOfAWeekTenths) / TENTHS);
      Logger::WriteMessage(line.c_str());

      // G1: the rulers differ by under a tenth of a week's output, and being there costs nothing.
      const auto [least, most] = std::ranges::minmax(losses);
      Assert::IsTrue(most - least < tenthOfAWeekTenths, L"Presence pays more than a tenth of a week's output.");
      Assert::IsTrue(losses[2] <= losses[0], L"The ruler who never leaves lost more than the one who visits.");
    }
  }
};

} // namespace GameLogicTests
