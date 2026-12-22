#include "pch.h"

#include "FirstWeek.h"
#include "Flight.h"
#include "Governor.h"
#include "HostedRun.h"
#include "LightDelay.h"
#include "Module.h"
#include "OpportunityOffer.h"
#include "OutpostReport.h"
#include "PlaceView.h"
#include "Pool.h"
#include "Research.h"
#include "ResearchTree.h"
#include "RulersDesk.h"
#include "SaveArchive.h"
#include "Ship.h"
#include "ShipKind.h"
#include "SimTime.h"
#include "Situation.h"
#include "StartingOutpost.h"
#include "Track.h"
#include "Tuning.h"
#include "Units.h"
#include "Universe.h"
#include "Valen.h"
#include "WeekBeforeTheBases.h"

#include <algorithm>
#include <array>
#include <cstddef>
#include <cstdint>
#include <format>
#include <optional>
#include <span>
#include <stdexcept>
#include <string_view>
#include <utility>
#include <vector>

using namespace Microsoft::VisualStudio::CppUnitTestFramework;
using CommonLogic::ModuleKind;
using CommonLogic::OpportunityKind;
using CommonLogic::OpportunityOffer;
using CommonLogic::OpportunityRefusal;
using CommonLogic::OpportunityState;
using CommonLogic::ResearchItem;
using CommonLogic::SimDuration;
using CommonLogic::SimTime;
using GameLogic::FirstWeekTime;

namespace GameLogicTests
{

namespace
{

constexpr std::uint64_t SEED = 20261207;
constexpr std::uint64_t STREAM = 1;

// Where a universe's save keeps its format (ADR-006).
constexpr std::size_t FORMAT_OFFSET = 4;

// 3.1's moments: each raid leaves at 10:00 and, flying 0.5 AU at 1 g, arrives two days and about
// half an hour later.
constexpr std::int64_t RAID_ARRIVES_MINUTE = 31;

// A guard ship of 3.1's table: one point. SA.3 builds it at the Shipyard; here it is placed.
constexpr std::int32_t GUARD_SHIP_POINTS = 1;

[[nodiscard]] GameLogic::FirstWeek MakeWeek()
{
  return GameLogic::MakeFirstWeek(SEED, STREAM);
}

/// A Valen universe with D94's start, the seat and D120's stream and nothing else: no sensors and no
/// raiders, so that a stream of months runs quickly.
struct StreamOnly
{
  GameLogic::Universe universe;
  GameLogic::StartingOutpost start;
  CommonLogic::SeatId seat;
};

[[nodiscard]] StreamOnly MakeStreamOnly(std::uint64_t _seed = SEED,
                                        std::int64_t _firstSessionMinutes = CommonLogic::OPPORTUNITY_FIRST_SESSION_MINUTES)
{
  StreamOnly made{GameLogic::Universe(CommonLogic::SystemKind::Valen, _seed, STREAM), {}, {}};
  const CommonLogic::StarSystem& valen = made.universe.System();
  const std::optional<GameLogic::StartingOutpost> start =
    GameLogic::AddStartingOutpost(made.universe, GameLogic::PLAYER_EMPIRE, valen.FindBody("Cradle").value_or(CommonLogic::BodyId{}));
  if (!start.has_value())
  {
    throw std::logic_error("The starting outpost was refused.");
  }
  made.start = *start;
  const std::optional<CommonLogic::SeatId> seat =
    made.universe.AddSeat(GameLogic::PLAYER_EMPIRE, valen.FindBody("Cradle").value_or(CommonLogic::BodyId{}));
  const SimTime firstSessionEnds = SimTime::Start() + SimDuration::Minutes(_firstSessionMinutes);
  if (!seat.has_value() || !made.universe.StartOpportunities(*seat, made.start.region,
                                                             valen.FindBody("Marrow").value_or(CommonLogic::BodyId{}), firstSessionEnds))
  {
    throw std::logic_error("The stream was refused.");
  }
  made.seat = *seat;
  return made;
}

[[nodiscard]] GameLogic::Universe SaveAndLoad(const GameLogic::Universe& _universe)
{
  const NeuronCore::SaveArchive written = _universe.Save();
  auto reader = NeuronCore::SaveArchive::ForReading(written.Bytes());
  std::optional<GameLogic::Universe> loaded = GameLogic::Universe::Load(reader);
  if (!loaded.has_value())
  {
    throw std::logic_error("A save this build wrote was refused.");
  }
  return std::move(*loaded);
}

/// The first moment, on a grid of _step from _from to _until, at which the seat's view holds a
/// track of _contact; nothing if it never does.
[[nodiscard]] std::optional<SimTime> FirstSighting(GameLogic::FirstWeek& _week, CommonLogic::ForceId _contact, SimTime _from,
                                                   SimTime _until, SimDuration _step)
{
  for (SimTime at = _from; at <= _until; at = at + _step)
  {
    static_cast<void>(_week.universe.AdvanceTo(at));
    if (_week.universe.View(_week.seat).Find(_contact) != nullptr)
    {
      return at;
    }
  }
  return std::nullopt;
}

/// The index of the first opportunity of _kind open at the seat, advancing _universe by ten minutes
/// at a time until one is; throws when none opens by _until.
[[nodiscard]] std::uint32_t NextOpen(GameLogic::Universe& _universe, OpportunityKind _kind, SimTime _until)
{
  for (SimTime at = _universe.Now(); at <= _until; at = at + SimDuration::Minutes(10))
  {
    static_cast<void>(_universe.AdvanceTo(at));
    const std::span<const OpportunityOffer> offers = _universe.Opportunities();
    for (std::size_t index = 0; index < offers.size(); ++index)
    {
      if (offers[index].kind == _kind && offers[index].state == OpportunityState::Open)
      {
        return static_cast<std::uint32_t>(index);
      }
    }
  }
  throw std::logic_error("No opportunity of that kind opened.");
}

/// The answers a player gives at a visit: every open offer, taken when its index is even and
/// declined when it is odd.
void AnswerAll(GameLogic::Universe& _universe, CommonLogic::SeatId _seat)
{
  const std::span<const OpportunityOffer> offers = _universe.Opportunities();
  for (std::size_t index = 0; index < offers.size(); ++index)
  {
    if (offers[index].state == OpportunityState::Open)
    {
      static_cast<void>(_universe.AnswerOpportunity(_seat, static_cast<std::uint32_t>(index), index % 2 == 0));
    }
  }
}

/// Plays the first week with a guard at Cradle to _until, visiting at 08:00 and 20:00 each day and
/// answering every open offer there, saving and loading the universe at each of _reloads on the way.
[[nodiscard]] GameLogic::Universe PlayWeek(SimTime _until, const std::vector<SimTime>& _reloads)
{
  GameLogic::FirstWeek week = MakeWeek();
  static_cast<void>(week.universe.AddForce(GameLogic::PLAYER_EMPIRE, GUARD_SHIP_POINTS, week.cradle));
  std::vector<SimTime> visits;
  for (std::int64_t day = 2; FirstWeekTime(day, 8) <= _until; ++day)
  {
    visits.push_back(FirstWeekTime(day, 8));
    visits.push_back(FirstWeekTime(day, 20));
  }
  std::size_t reload = 0;
  const auto runTo = [&](SimTime _to)
  {
    for (; reload < _reloads.size() && _reloads[reload] <= _to; ++reload)
    {
      static_cast<void>(week.universe.AdvanceTo(_reloads[reload]));
      week.universe = SaveAndLoad(week.universe);
    }
    static_cast<void>(week.universe.AdvanceTo(_to));
  };
  for (const SimTime visit : visits)
  {
    if (visit > _until)
    {
      break;
    }
    runTo(visit);
    AnswerAll(week.universe, week.seat);
  }
  runTo(_until);
  return std::move(week.universe);
}

/// The site the tests' Lab stands on: one of the three D94's start leaves free.
constexpr std::int32_t LAB_SITE = 3;

/// MakeStreamOnly's universe with a Lab 1 standing at Cradle an hour in, so that research can be
/// ordered (D106).
[[nodiscard]] StreamOnly MakeStreamWithLab()
{
  StreamOnly made = MakeStreamOnly();
  if (made.universe.OrderBuild(made.start.outpost, ModuleKind::Lab, LAB_SITE).value_or(0) != 1)
  {
    throw std::logic_error("The Lab was refused.");
  }
  static_cast<void>(made.universe.AdvanceTo(SimTime::Start() + SimDuration::Hours(1)));
  if (made.universe.LabLevelOf(GameLogic::PLAYER_EMPIRE) != 1)
  {
    throw std::logic_error("The Lab was not built.");
  }
  return made;
}

/// Orders the settler ship and then the guard ship at the Lab of MakeStreamWithLab's universe: the
/// first under way and the second waiting.
void OrderTwoItems(GameLogic::Universe& _universe)
{
  if (!_universe.OrderResearch(GameLogic::PLAYER_EMPIRE, ResearchItem::SettlerShip).has_value() ||
      !_universe.OrderResearch(GameLogic::PLAYER_EMPIRE, ResearchItem::GuardShip).has_value())
  {
    throw std::logic_error("The research was refused.");
  }
}

/// When the item under way at the player's Lab is done; nothing when none is.
[[nodiscard]] std::optional<SimTime> UnderWayDone(const GameLogic::Universe& _universe)
{
  const GameLogic::Research* research = _universe.ResearchOf(GameLogic::PLAYER_EMPIRE);
  return research == nullptr || research->Queue().empty() ? std::nullopt : research->Queue().front().done;
}

/// The moments of a run that takes a survey find and a trader's offer of propellant, as a straight
/// run first finds them.
struct HookScript
{
  std::uint32_t find = 0;
  SimTime findOpen;
  std::uint32_t trader = 0;
  SimTime traderOpen;
};

/// Plays MakeStreamWithLab's universe to _until: at _script.findOpen it orders two items of research
/// and takes the survey find, and at _script.traderOpen it takes the trader's offer. It saves and
/// loads the universe at each of _reloads on the way, and right after each answer, while the taking
/// is on its way, when _reloadAtAnswers.
[[nodiscard]] GameLogic::Universe PlayHooks(const HookScript& _script, SimTime _until, const std::vector<SimTime>& _reloads,
                                            bool _reloadAtAnswers)
{
  StreamOnly made = MakeStreamWithLab();
  GameLogic::Universe& universe = made.universe;
  std::size_t reload = 0;
  const auto runTo = [&](SimTime _to)
  {
    for (; reload < _reloads.size() && _reloads[reload] <= _to; ++reload)
    {
      static_cast<void>(universe.AdvanceTo(_reloads[reload]));
      universe = SaveAndLoad(universe);
    }
    static_cast<void>(universe.AdvanceTo(_to));
  };
  const auto take = [&](std::uint32_t _index)
  {
    if (universe.AnswerOpportunity(made.seat, _index, true).has_value())
    {
      throw std::logic_error("The taking was refused.");
    }
    if (_reloadAtAnswers)
    {
      universe = SaveAndLoad(universe);
    }
  };
  runTo(_script.findOpen);
  OrderTwoItems(universe);
  take(_script.find);
  runTo(_script.traderOpen);
  take(_script.trader);
  runTo(_until);
  return std::move(made.universe);
}

} // namespace

// SA.4 (MvpPlan 2.1, D124): the scenario of stage A. Valen's layout (D107), the start on Cradle (D94,
// D128), the scout of day 3 and the raid of week 2 (D122), and the stream of opportunities (D120),
// with Game/Outpost-Modules.md 3.1's figures.
TEST_CLASS(FirstWeekTests)
{
public:
  // 3.1's layout as the scenario builds it: Valen's bodies, and the raiders' base half an AU from
  // Hollin, which it stays through the fortnight.
  TEST_METHOD(TheBaseLiesHalfAnAuFromHollin)
  {
    const GameLogic::FirstWeek week = MakeWeek();
    const CommonLogic::StarSystem& valen = week.universe.System();
    Assert::IsTrue(week.universe.Truth().SystemOf() == CommonLogic::SystemKind::ValenWithSplint);
    Assert::IsTrue(valen.BodyAt(week.cradle).name == "Cradle");
    Assert::IsTrue(valen.BodyAt(week.veil).name == "Veil");
    Assert::IsTrue(valen.BodyAt(week.marrow).name == "Marrow");
    Assert::IsTrue(valen.BodyAt(week.tessalyReach).name == "Tessaly Reach");
    // Cradle and Veil are real moons of Hollin (D195): 400,000 km apart at the start, in conjunction,
    // and never closer; their separation is a function of time, not a listed figure.
    Assert::IsFalse(valen.SeparationMeters(week.cradle, week.veil).has_value());
    Assert::AreEqual(400'000.0 * CommonLogic::METERS_PER_KILOMETER,
                     CommonLogic::Distance(valen.BodyPositionAt(week.cradle, 0.0), valen.BodyPositionAt(week.veil, 0.0)), 1.0);

    const CommonLogic::GroupId hollin = valen.BodyAt(week.cradle).group;
    for (const std::int64_t day : {1, 3, 5, 9, 11, 14})
    {
      const double seconds = FirstWeekTime(day, 12).InSeconds();
      const double meters = CommonLogic::Distance(valen.GroupCenterAt(hollin, seconds), valen.BodyPositionAt(week.raiders.base, seconds));
      Assert::AreEqual(0.5, meters / CommonLogic::METERS_PER_AU, 0.001);
    }
  }

  // D94 with D128's stores: one outpost, on Cradle, with Command, Mine and Ice works at level 1 on
  // three of six sites; Command's store full; the seat at Cradle, not aboard a ship; and the clock at
  // the run's start, 19:00 on day 1.
  TEST_METHOD(TheStartIsD94sOnCradle)
  {
    const GameLogic::FirstWeek week = MakeWeek();
    const GameLogic::Universe& universe = week.universe;
    Assert::IsTrue(universe.Now() == SimTime::Start());
    Assert::IsTrue(FirstWeekTime(1, 19) == SimTime::Start());

    Assert::AreEqual(std::size_t{1}, universe.Outposts().size());
    const GameLogic::Outpost& outpost = universe.Outposts()[week.start.outpost];
    Assert::IsTrue(universe.Truth().SettlementAt(outpost.SettlementOf()).body == week.cradle);
    Assert::AreEqual(1, outpost.Level(ModuleKind::Command));
    Assert::AreEqual(1, outpost.Level(ModuleKind::Mine));
    Assert::AreEqual(1, outpost.Level(ModuleKind::IceWorks));
    for (const ModuleKind kind : {ModuleKind::Depot, ModuleKind::Habitat, ModuleKind::Lab, ModuleKind::Shipyard, ModuleKind::Array,
                                  ModuleKind::Defenses, ModuleKind::Dock})
    {
      Assert::AreEqual(0, outpost.Level(kind));
    }
    Assert::AreEqual(6, outpost.Sites());
    Assert::AreEqual(3, outpost.SitesUsed());
    Assert::IsTrue(outpost.Queue().empty());

    Assert::AreEqual(CommonLogic::START_MATERIALS * CommonLogic::TENTHS_PER_UNIT, universe.PoolAmountTenths(week.start.materials));
    Assert::AreEqual(CommonLogic::START_PROPELLANT * CommonLogic::TENTHS_PER_UNIT, universe.PoolAmountTenths(week.start.propellant));

    const GameLogic::Place& seat = universe.Truth().PlaceAt(universe.Truth().SeatPlace(week.seat));
    Assert::IsTrue(seat.body == week.cradle);
    Assert::IsFalse(seat.aboard.has_value());

    // The player holds Cradle and nothing else: no force, no other settlement, nothing far away.
    for (const GameLogic::Settlement& settlement : universe.Truth().Settlements())
    {
      Assert::IsTrue(settlement.body == week.cradle);
    }
    for (std::size_t index = 0; index < universe.Truth().ForceCount(); ++index)
    {
      Assert::IsTrue(universe.Truth().ForceAt(CommonLogic::ForceId{static_cast<std::uint16_t>(index)}).empire == GameLogic::RAIDER_EMPIRE);
    }

    // Command's own sensor (3.1): 1 AU hard burn, 0.1 AU low burn, 50,000 km coasting.
    const GameLogic::Sensor& sensor = universe.Truth().SensorAt(week.commandSensor);
    Assert::IsTrue(sensor.body == week.cradle);
    Assert::AreEqual(1.0, sensor.reach.hardBurnMeters / CommonLogic::METERS_PER_AU, 1e-9);
    Assert::AreEqual(0.1, sensor.reach.lowBurnMeters / CommonLogic::METERS_PER_AU, 1e-9);
    Assert::AreEqual(50'000.0, sensor.reach.coastingMeters / CommonLogic::METERS_PER_KILOMETER, 1e-6);
  }

  // ADR-034: Cradle's outpost reports itself to the seat beside it from the start, so the seat's base
  // view has D94's outpost and D128's stores before the player does anything.
  TEST_METHOD(TheSeatHoldsAReportOfCradleAtTheStart)
  {
    GameLogic::FirstWeek week = MakeWeek();
    static_cast<void>(week.universe.AdvanceTo(SimTime::Start() + SimDuration::Seconds(1)));

    const CommonLogic::OutpostReading* reading = week.universe.View(week.seat).FindOutpost(week.start.outpost);
    if (reading == nullptr)
    {
      throw std::logic_error("The seat has no report of Cradle's outpost.");
    }
    const CommonLogic::OutpostReport& report = reading->report;
    Assert::IsTrue(report.body == week.cradle);
    Assert::IsTrue(report.region == week.start.region);
    Assert::IsTrue(report.asOf == SimTime::Start());
    Assert::IsTrue(report.state.atHome);
    Assert::AreEqual(1, report.state.Level(ModuleKind::Command));
    Assert::AreEqual(1, report.state.Level(ModuleKind::Mine));
    Assert::AreEqual(1, report.state.Level(ModuleKind::IceWorks));
    Assert::AreEqual(6, report.state.Sites());
    Assert::AreEqual(3, report.state.SitesUsed());
    Assert::IsTrue(report.queue.empty());

    const CommonLogic::StoreReport* materials = report.Store(CommonLogic::Resource::Materials);
    const CommonLogic::StoreReport* propellant = report.Store(CommonLogic::Resource::Propellant);
    if (materials == nullptr || propellant == nullptr)
    {
      throw std::logic_error("The report does not carry Cradle's two stores.");
    }
    Assert::AreEqual(CommonLogic::START_MATERIALS * CommonLogic::TENTHS_PER_UNIT, materials->amountTenths);
    Assert::AreEqual(CommonLogic::START_PROPELLANT * CommonLogic::TENTHS_PER_UNIT, propellant->amountTenths);
  }

  // D428: the hour the seat is told raiders could be there from is never after they are there, though Cradle moves
  // on its orbit to meet them.
  TEST_METHOD(TheScoutIsNeverThereBeforeTheHourTold)
  {
    GameLogic::FirstWeek week =
      GameLogic::MakeFirstWeek(GameLogic::HOSTED_RUN_SEED, GameLogic::HOSTED_RUN_STREAM, CommonLogic::LIGHT_DELAY_SCALE_HUNDREDTHS);
    const CommonLogic::ForceId scout = week.raiders.raids[GameLogic::FIRST_WEEK_SCOUT];
    const CommonLogic::StarSystem& system = week.universe.System();
    const CommonLogic::BodyId cradle = system.FindBody("Cradle").value_or(CommonLogic::BodyId{});
    const std::optional<CommonLogic::Flight> flight = week.universe.Truth().ForceAt(scout).flight;
    Assert::IsTrue(flight.has_value());
    const SimTime arrival = flight.has_value() ? flight->arrival : SimTime{};
    std::optional<SimTime> last;
    for (SimTime at = FirstWeekTime(3, 11); at < arrival; at = at + SimDuration::Hours(1))
    {
      static_cast<void>(week.universe.AdvanceTo(at));
      const CommonLogic::Track* const track = week.universe.View(week.seat).Find(scout);
      Assert::IsTrue(track != nullptr);
      if (track != nullptr)
      {
        last = CommonLogic::EarliestLanding(track->Current().report, system, cradle);
        Assert::IsTrue(*last <= arrival + SimDuration::Minutes(1));
      }
    }
    Assert::AreEqual(0.0, (arrival - last.value_or(SimTime{})).InHours(), 0.1, L"Seen as it brakes, to within minutes");
  }

  // D122 and D50: the scout leaves at 10:00 on day 3, is sighted at the seat within minutes, and
  // arrives at 10:31 on day 5 (3.1, within an hour): at least a day of warning.
  TEST_METHOD(TheScoutIsSightedADayAheadAndArrivesOnDayFive)
  {
    GameLogic::FirstWeek week = MakeWeek();
    const CommonLogic::ForceId scout = week.raiders.raids[GameLogic::FIRST_WEEK_SCOUT];
    const GameLogic::Force& truth = week.universe.Truth().ForceAt(scout);
    Assert::AreEqual(CommonLogic::SCOUT_STRENGTH_POINTS, truth.strengthPoints);
    Assert::IsTrue(truth.flight.has_value());
    const SimTime launch = FirstWeekTime(3, 10);
    const SimTime arrival = truth.flight.has_value() ? truth.flight->arrival : SimTime{};
    Assert::IsTrue(truth.flight.has_value() && truth.flight->departure == launch);
    Assert::AreEqual(0.0, (arrival - FirstWeekTime(5, 10, RAID_ARRIVES_MINUTE)).InHours(), 1.0);

    // Nothing is known of it before it leaves; the seat sees it once its light is in.
    static_cast<void>(week.universe.AdvanceTo(launch - SimDuration::Minutes(1)));
    Assert::IsTrue(week.universe.View(week.seat).Find(scout) == nullptr);
    const std::optional<SimTime> sighted = FirstSighting(week, scout, launch, launch + SimDuration::Hours(1), SimDuration::Seconds(10));
    Assert::IsTrue(sighted.has_value());
    const SimTime seen = sighted.value_or(arrival);
    Assert::IsTrue(seen >= launch + SimDuration::Minutes(4)); // 0.5 AU is 4 min 9 s of light
    Assert::IsTrue(seen <= launch + SimDuration::Minutes(5));
    Assert::IsTrue(arrival - seen >= SimDuration::Days(1));
  }

  // D122: the raid of week 2, two points, leaves on day 9 and arrives on day 11, with two days of
  // warning.
  TEST_METHOD(TheWeekTwoRaidArrivesOnDayEleven)
  {
    GameLogic::FirstWeek week = MakeWeek();
    const CommonLogic::ForceId raid = week.raiders.raids[GameLogic::FIRST_WEEK_RAID];
    const GameLogic::Force& truth = week.universe.Truth().ForceAt(raid);
    Assert::AreEqual(CommonLogic::WEEK_TWO_RAID_STRENGTH_POINTS, truth.strengthPoints);
    const SimTime launch = FirstWeekTime(9, 10);
    Assert::IsTrue(truth.flight.has_value() && truth.flight->departure == launch);
    const SimTime arrival = truth.flight.has_value() ? truth.flight->arrival : SimTime{};
    Assert::IsTrue(arrival >= FirstWeekTime(11, 0) && arrival < FirstWeekTime(12, 0));
    Assert::AreEqual(0.0, (arrival - FirstWeekTime(11, 10, RAID_ARRIVES_MINUTE)).InHours(), 1.0);

    const std::optional<SimTime> sighted = FirstSighting(week, raid, launch, launch + SimDuration::Hours(1), SimDuration::Minutes(1));
    Assert::IsTrue(sighted.has_value());
    Assert::IsTrue(arrival - sighted.value_or(arrival) >= SimDuration::Days(2) - SimDuration::Minutes(10));
  }

  // D213: B's raid on the colony, one point, leaves the base at 10:00 on day 24 for Marrow and lands
  // late on day 26, 3.1's 22:38 within an hour; Command's sensor at Cradle sees it leave, more than a
  // day before it lands.
  TEST_METHOD(TheColonyRaidLeavesOnDayTwentyFourForMarrow)
  {
    GameLogic::FirstWeek week = MakeWeek();
    Assert::AreEqual(std::size_t{3}, week.raiders.raids.size());
    const CommonLogic::ForceId raid = week.raiders.raids[GameLogic::FIRST_WEEK_COLONY_RAID];
    const GameLogic::Force& truth = week.universe.Truth().ForceAt(raid);
    Assert::AreEqual(CommonLogic::COLONY_RAID_STRENGTH_POINTS, truth.strengthPoints);
    const SimTime launch = FirstWeekTime(CommonLogic::COLONY_RAID_LAUNCH_DAY, CommonLogic::COLONY_RAID_LAUNCH_HOUR);
    Assert::IsTrue(truth.flight.has_value() && truth.flight->departure == launch && truth.flight->to == week.marrow);
    const SimTime arrival = truth.flight.has_value() ? truth.flight->arrival : SimTime{};
    Assert::AreEqual(0.0, (arrival - FirstWeekTime(26, 22, 38)).InHours(), 1.0);

    const std::optional<SimTime> sighted = FirstSighting(week, raid, launch, launch + SimDuration::Hours(1), SimDuration::Minutes(1));
    Assert::IsTrue(sighted.has_value());
    Assert::IsTrue(arrival - sighted.value_or(arrival) >= SimDuration::Days(1));
  }

  // With no colony on Marrow the raid lands on a body nobody holds: nothing is besieged there, and the
  // run stays consistent through it (a load checks it).
  TEST_METHOD(TheColonyRaidFindsNothingWhereNoColonyIsFounded)
  {
    GameLogic::FirstWeek week = MakeWeek();
    const SimTime lands = FirstWeekTime(27, 12);
    Assert::IsTrue(week.universe.AdvanceTo(lands));
    Assert::IsFalse(week.universe.Truth().SettlementAtBody(week.marrow).has_value());
    Assert::IsTrue(SaveAndLoad(week.universe).Save().Bytes() == week.universe.Save().Bytes());
  }

  // D122: a guard ship at Cradle, answering the scout in person, holds. The scout counts the guard,
  // dug in behind Defences 1, at two points against its one (D135: the dug-in points are Defences'),
  // refuses battle and goes home; the guard loses nothing and no siege starts. Without the guard or
  // the walls, the scout lays siege to Cradle.
  TEST_METHOD(AGuardShipHoldsAgainstTheScout)
  {
    GameLogic::FirstWeek guarded = MakeWeek();
    Assert::AreEqual(1, guarded.universe.OrderBuild(guarded.start.outpost, ModuleKind::Defenses).value_or(0));
    const CommonLogic::ForceId guard = guarded.universe.AddForce(GameLogic::PLAYER_EMPIRE, GUARD_SHIP_POINTS, guarded.cradle);
    const CommonLogic::ForceId scout = guarded.raiders.raids[GameLogic::FIRST_WEEK_SCOUT];
    const std::optional<CommonLogic::Flight>& flight = guarded.universe.Truth().ForceAt(scout).flight;
    Assert::IsTrue(flight.has_value());
    const SimTime arrival = flight.has_value() ? flight->arrival : SimTime{};
    const SimTime after = arrival + SimDuration::Hours(6);
    static_cast<void>(guarded.universe.AdvanceTo(after));

    const GameLogic::World& truth = guarded.universe.Truth();
    Assert::AreEqual(GUARD_SHIP_POINTS, truth.ForceAt(guard).strengthPoints);
    Assert::IsTrue(truth.DockedAt(guard, after) == std::optional<CommonLogic::BodyId>{guarded.cradle});
    Assert::IsFalse(truth.ForceAt(guard).inside);
    Assert::IsFalse(truth.SettlementAt(guarded.start.settlement).siegeSince.has_value());
    Assert::IsTrue(truth.DockedAt(scout, after) != std::optional<CommonLogic::BodyId>{guarded.cradle});

    GameLogic::FirstWeek open = MakeWeek();
    static_cast<void>(open.universe.AdvanceTo(after));
    Assert::IsTrue(open.universe.Truth().SettlementAt(open.start.settlement).siegeSince.has_value());
  }

  // D167: an undefended Cradle that never answers is sacked once when its siege clock runs out, seven
  // days on (a home's clock). The
  // scout leaves with what it took, the siege ends, and no second plunder follows: a home of the
  // overhaul's bases is not besieged without end, as Arden's are.
  TEST_METHOD(AnUndefendedHomeIsSackedOnceAndTheRaidersLeave)
  {
    GameLogic::FirstWeek week = MakeWeek();
    const CommonLogic::ForceId scout = week.raiders.raids[GameLogic::FIRST_WEEK_SCOUT];
    const std::optional<CommonLogic::Flight>& flight = week.universe.Truth().ForceAt(scout).flight;
    Assert::IsTrue(flight.has_value());
    const SimTime arrival = flight.has_value() ? flight->arrival : SimTime{};
    static_cast<void>(week.universe.AdvanceTo(arrival + SimDuration::Hours(1)));
    const std::optional<SimTime> since = week.universe.Truth().SettlementAt(week.start.settlement).siegeSince;
    Assert::IsTrue(since.has_value());

    const auto plunders = [&week]()
    {
      const auto transmissions = week.universe.View(week.seat).LastTransmissions();
      return std::ranges::count_if(transmissions,
                                   [](const CommonLogic::LastTransmissionReading& _reading) { return _reading.transmission.plundered; });
    };
    const SimTime falls = since.value_or(arrival) + CommonLogic::SiegeClock(CommonLogic::SettlementKind::Home);
    static_cast<void>(week.universe.AdvanceTo(falls + SimDuration::Minutes(1)));
    const GameLogic::World& truth = week.universe.Truth();
    Assert::IsFalse(truth.SettlementAt(week.start.settlement).siegeSince.has_value());
    Assert::IsTrue(truth.DockedAt(scout, week.universe.Now()) != std::optional<CommonLogic::BodyId>{week.cradle});
    Assert::AreEqual(std::ptrdiff_t{1}, plunders());

    // Days on: one plunder, and no siege. The week-2 raid, which joined the siege on day 11, left too.
    static_cast<void>(week.universe.AdvanceTo(FirstWeekTime(14, 0)));
    Assert::IsTrue(week.universe.Truth().DockedAt(week.raiders.raids[GameLogic::FIRST_WEEK_RAID], week.universe.Now()) !=
                   std::optional<CommonLogic::BodyId>{week.cradle});
    Assert::IsFalse(week.universe.Truth().SettlementAt(week.start.settlement).siegeSince.has_value());
    Assert::AreEqual(std::ptrdiff_t{1}, plunders());
  }

  // D120 and 3.1: one opportunity about every 6 hours from the end of the first session, 56 in the
  // model's fortnight, give or take 3, and one more inside the first session (D262); each offered
  // once its light from Marrow is in, and each expiring its kind's hours after that.
  TEST_METHOD(TheStreamOffersAboutFiftySixInAFortnight)
  {
    GameLogic::FirstWeek week = MakeWeek();
    const SimTime fortnight = SimTime::Start() + SimDuration::Days(14);
    static_cast<void>(week.universe.AdvanceTo(fortnight + SimDuration::Days(2)));

    const std::span<const OpportunityOffer> offers = week.universe.Opportunities();
    std::array<int, CommonLogic::OPPORTUNITY_KIND_COUNT> kinds{};
    int offered = 0;
    const SimDuration light = CommonLogic::LightDelay(0.6 * CommonLogic::METERS_PER_AU, CommonLogic::LIGHT_DELAY_SCALE_HUNDREDTHS);
    const SimTime sessionEnds = SimTime::Start() + SimDuration::Minutes(CommonLogic::OPPORTUNITY_FIRST_SESSION_MINUTES);
    Assert::IsFalse(offers.empty());
    Assert::IsTrue(offers.front().arose == SimTime::Start() + SimDuration::Minutes(CommonLogic::OPPORTUNITY_FIRST_ARISES_MINUTES),
                   L"D262: the first inside the first session, with no jitter");
    for (std::size_t index = 0; index < offers.size(); ++index)
    {
      const OpportunityOffer& offer = offers[index];
      // After the first, its slot, give or take 90 minutes.
      const SimTime slot = sessionEnds + SimDuration::Minutes(CommonLogic::OPPORTUNITY_EVERY_MINUTES * static_cast<std::int64_t>(index));
      if (index > 0)
      {
        Assert::IsTrue(offer.arose >= slot - SimDuration::Minutes(CommonLogic::OPPORTUNITY_JITTER_MINUTES));
        Assert::IsTrue(offer.arose <= slot + SimDuration::Minutes(CommonLogic::OPPORTUNITY_JITTER_MINUTES));
      }
      Assert::IsTrue(offer.origin == week.marrow);
      // Five minutes of light from Marrow, give or take what Cradle's orbit round Hollin adds (D195).
      const double orbitLight =
        CommonLogic::CRADLE_ORBIT_KILOMETERS * CommonLogic::METERS_PER_KILOMETER / CommonLogic::SPEED_OF_LIGHT_METERS_PER_SECOND;
      Assert::AreEqual(light.InSeconds(), (offer.offered - offer.arose).InSeconds(), orbitLight + 2.0);
      Assert::IsTrue(offer.expires == offer.offered + SimDuration::Hours(CommonLogic::TuningOf(offer.kind).expiryHours));
      if (offer.offered < fortnight)
      {
        ++offered;
        ++kinds[static_cast<std::size_t>(offer.kind)];
      }
      // Nobody answered, so every offer whose time is up has expired, and the rest are open.
      if (offer.offered <= week.universe.Now())
      {
        Assert::IsTrue(offer.state == (offer.expires <= week.universe.Now() ? OpportunityState::Expired : OpportunityState::Open));
      }
    }
    Logger::WriteMessage(("D262: offered in the fortnight: " + std::to_string(offered)).c_str());
    Assert::IsTrue(offered >= 54 && offered <= 60);
    for (const int count : kinds)
    {
      Assert::IsTrue(count > 0);
    }
  }

  // A stream whose first did not arise inside the first session, as none did before D262, keeps the
  // slots it had: the second in the second slot after the first session. So a carried save's stream
  // goes on as it was. Here the first session is taken to end as the stream starts.
  TEST_METHOD(AStreamWhoseFirstAroseAfterTheFirstSessionKeepsItsSlots)
  {
    StreamOnly stream = MakeStreamOnly(SEED, 0);
    static_cast<void>(stream.universe.AdvanceTo(SimTime::Start() + SimDuration::Days(2)));
    const std::span<const OpportunityOffer> offers = stream.universe.Opportunities();
    Assert::IsTrue(offers.size() >= 3);
    for (std::size_t index = 1; index < offers.size(); ++index)
    {
      const SimTime slot =
        SimTime::Start() + SimDuration::Minutes(CommonLogic::OPPORTUNITY_EVERY_MINUTES * (static_cast<std::int64_t>(index) + 1));
      Assert::IsTrue(offers[index].arose >= slot - SimDuration::Minutes(CommonLogic::OPPORTUNITY_JITTER_MINUTES));
      Assert::IsTrue(offers[index].arose <= slot + SimDuration::Minutes(CommonLogic::OPPORTUNITY_JITTER_MINUTES));
    }
  }

  // An offer opens when its light reaches the seat and not before, and expires on its hour, to the
  // millisecond.
  TEST_METHOD(AnOfferOpensWithItsLightAndExpiresOnTime)
  {
    StreamOnly stream = MakeStreamOnly();
    GameLogic::Universe& universe = stream.universe;
    static_cast<void>(universe.AdvanceTo(SimTime::Start() + SimDuration::Hours(9)));
    Assert::IsFalse(universe.Opportunities().empty());
    const OpportunityOffer first = universe.Opportunities().front();

    // The same stream again, from its start, up to the moments the first saw.
    StreamOnly again = MakeStreamOnly();
    GameLogic::Universe& early = again.universe;
    static_cast<void>(early.AdvanceTo(first.arose));
    Assert::IsTrue(early.Opportunities().front().offered == first.offered);
    Assert::IsTrue(early.Opportunities().front().state == OpportunityState::OnItsWay);
    static_cast<void>(early.AdvanceTo(first.offered - SimDuration::Milliseconds(1)));
    Assert::IsTrue(early.Opportunities().front().state == OpportunityState::OnItsWay);
    Assert::IsTrue(early.AnswerOpportunity(again.seat, 0, true) == OpportunityRefusal::NotOpen);
    static_cast<void>(early.AdvanceTo(first.offered));
    Assert::IsTrue(early.Opportunities().front().state == OpportunityState::Open);

    static_cast<void>(universe.AdvanceTo(first.expires - SimDuration::Milliseconds(1)));
    Assert::IsTrue(universe.Opportunities().front().state == OpportunityState::Open);
    static_cast<void>(universe.AdvanceTo(first.expires));
    Assert::IsTrue(universe.Opportunities().front().state == OpportunityState::Expired);
    Assert::IsTrue(universe.AnswerOpportunity(stream.seat, 0, true) == OpportunityRefusal::NotOpen);
    Assert::IsTrue(universe.AnswerOpportunity(stream.seat, 9'999, true) == OpportunityRefusal::NoSuchOpportunity);
  }

  // 3.1's mix, over a long stream: each kind's share within three in a hundred of its tenths.
  TEST_METHOD(TheMixHoldsOverAThousandOffers)
  {
    StreamOnly stream = MakeStreamOnly();
    constexpr std::size_t OFFERS = 1'000;
    for (std::int64_t day = 1; stream.universe.Opportunities().size() < OFFERS; ++day)
    {
      static_cast<void>(stream.universe.AdvanceTo(SimTime::Start() + SimDuration::Days(day)));
    }
    std::array<int, CommonLogic::OPPORTUNITY_KIND_COUNT> kinds{};
    for (std::size_t index = 0; index < OFFERS; ++index)
    {
      ++kinds[static_cast<std::size_t>(stream.universe.Opportunities()[index].kind)];
    }
    for (std::size_t kind = 0; kind < kinds.size(); ++kind)
    {
      Assert::AreEqual(100.0 * CommonLogic::OPPORTUNITY_KINDS[kind].shareTenths, static_cast<double>(kinds[kind]), 30.0);
    }
  }

  // The stream is pinned to seed 120: two runs of different seeds see the same opportunities.
  TEST_METHOD(EveryRunSeesTheSameStream)
  {
    StreamOnly one = MakeStreamOnly(SEED);
    StreamOnly other = MakeStreamOnly(SEED + 1);
    const SimTime week = SimTime::Start() + SimDuration::Days(7);
    static_cast<void>(one.universe.AdvanceTo(week));
    static_cast<void>(other.universe.AdvanceTo(week));
    Assert::IsTrue(one.universe.Stream() == other.universe.Stream());
    Assert::IsTrue(one.universe.Opportunities().size() > 20);
  }

  // Taking and declining (D120): a derelict pays a propellant for five materials, landing at once
  // at the seat's own base; a claim costs a material and is kept; a survey find with no Lab is taken
  // and does nothing, and a trader's offer is taken and pays nothing until its ship docks
  // (ATakenTradersOfferCallsTheTradersShip); a declined offer is gone, and nothing is answered twice.
  TEST_METHOD(TakingAndDecliningAnOffer)
  {
    StreamOnly stream = MakeStreamOnly();
    GameLogic::Universe& universe = stream.universe;
    const SimTime fortnight = SimTime::Start() + SimDuration::Days(14);
    const auto materials = [&] { return universe.PoolAmountTenths(stream.start.materials); };
    const auto propellant = [&] { return universe.PoolAmountTenths(stream.start.propellant); };
    const std::int64_t limit = universe.PoolLimitTenths(stream.start.materials);

    const std::uint32_t derelict = NextOpen(universe, OpportunityKind::Derelict, fortnight);
    std::int64_t beforeMaterials = materials();
    std::int64_t beforePropellant = propellant();
    Assert::IsFalse(universe.AnswerOpportunity(stream.seat, derelict, true).has_value());
    Assert::IsTrue(universe.Opportunities()[derelict].state == OpportunityState::Taking);
    Assert::IsTrue(universe.Opportunities()[derelict].answered == std::optional<SimTime>{universe.Now()});
    static_cast<void>(universe.AdvanceTo(universe.Now()));
    Assert::IsTrue(universe.Opportunities()[derelict].state == OpportunityState::Taken);
    Assert::AreEqual(std::min(beforeMaterials + 50, limit), materials());
    Assert::AreEqual(beforePropellant - 10, propellant());
    Assert::IsTrue(universe.AnswerOpportunity(stream.seat, derelict, true) == OpportunityRefusal::NotOpen);

    const std::uint32_t claim = NextOpen(universe, OpportunityKind::BodyWorthClaiming, fortnight);
    beforeMaterials = materials();
    beforePropellant = propellant();
    Assert::IsFalse(universe.AnswerOpportunity(stream.seat, claim, true).has_value());
    static_cast<void>(universe.AdvanceTo(universe.Now()));
    Assert::IsTrue(universe.Opportunities()[claim].state == OpportunityState::Taken);
    Assert::AreEqual(beforeMaterials - 10, materials());
    Assert::AreEqual(beforePropellant, propellant());

    for (const OpportunityKind hooked : {OpportunityKind::SurveyFind, OpportunityKind::TraderOffersPropellant})
    {
      const std::uint32_t index = NextOpen(universe, hooked, fortnight);
      beforeMaterials = materials();
      beforePropellant = propellant();
      Assert::IsFalse(universe.AnswerOpportunity(stream.seat, index, true).has_value());
      static_cast<void>(universe.AdvanceTo(universe.Now()));
      Assert::IsTrue(universe.Opportunities()[index].state == OpportunityState::Taken);
      Assert::AreEqual(beforeMaterials, materials());
      Assert::AreEqual(beforePropellant, propellant());
    }

    const std::uint32_t declined = NextOpen(universe, OpportunityKind::Derelict, fortnight);
    beforeMaterials = materials();
    Assert::IsFalse(universe.AnswerOpportunity(stream.seat, declined, false).has_value());
    Assert::IsTrue(universe.Opportunities()[declined].state == OpportunityState::Declined);
    Assert::IsTrue(universe.AnswerOpportunity(stream.seat, declined, true) == OpportunityRefusal::NotOpen);
    static_cast<void>(universe.AdvanceTo(universe.Opportunities()[declined].expires + SimDuration::Hours(1)));
    Assert::IsTrue(universe.Opportunities()[declined].state == OpportunityState::Declined);

    // Only the stream's seat may answer.
    const std::uint32_t other = NextOpen(universe, OpportunityKind::SurveyFind, fortnight + SimDuration::Days(7));
    Assert::IsTrue(universe.AnswerOpportunity(CommonLogic::SeatId{7}, other, true) == OpportunityRefusal::NoSuchSeat);
  }

  // ADR-005 and ADR-006: the week played straight through, and played with the game closed and
  // opened again at moments across it (an offer on its way, the scout in flight, the scout's arrival,
  // the raid's sighting), give the same state hash.
  TEST_METHOD(CatchUpAcrossSavesGivesTheSameState)
  {
    const SimTime until = FirstWeekTime(12, 9);
    const GameLogic::Universe straight = PlayWeek(until, {});
    const std::vector<SimTime> reloads = {
      FirstWeekTime(2, 1, 20),  FirstWeekTime(2, 9), FirstWeekTime(3, 10, 4), FirstWeekTime(4, 23, 59),
      FirstWeekTime(5, 10, 31), FirstWeekTime(7, 3), FirstWeekTime(9, 10, 5), FirstWeekTime(11, 11),
    };
    const GameLogic::Universe closed = PlayWeek(until, reloads);
    Assert::AreEqual(straight.StateHash(), closed.StateHash());
    Assert::IsTrue(straight.Stream() == closed.Stream());

    // The answers made a difference, so the hash is not equal by accident.
    std::size_t taken = 0;
    for (const OpportunityOffer& offer : closed.Opportunities())
    {
      taken += offer.state == OpportunityState::Taken ? 1U : 0U;
    }
    Assert::IsTrue(taken > 10);
  }

  // Universe format 12 as SA.4 extends it (ADR-006, ADR-033): a Valen run and its stream round-trip
  // to the same bytes, in Valen; and a save cut short is refused.
  TEST_METHOD(TheFirstWeekSurvivesASave)
  {
    GameLogic::FirstWeek week = MakeWeek();
    static_cast<void>(week.universe.AdvanceTo(FirstWeekTime(3, 12)));
    const std::uint32_t open = NextOpen(week.universe, OpportunityKind::SurveyFind, FirstWeekTime(6, 0));
    Assert::IsFalse(week.universe.AnswerOpportunity(week.seat, open, false).has_value());

    const NeuronCore::SaveArchive written = week.universe.Save();
    const std::vector<std::byte>& bytes = written.Bytes();
    Assert::IsTrue(bytes[FORMAT_OFFSET] == std::byte{15});
    const GameLogic::Universe loaded = SaveAndLoad(week.universe);
    Assert::IsTrue(loaded.Save().Bytes() == bytes);
    Assert::IsTrue(loaded.Truth().SystemOf() == CommonLogic::SystemKind::ValenWithSplint);
    Assert::IsTrue(loaded.System().FindBody("Cradle") == std::optional<CommonLogic::BodyId>{week.cradle});
    Assert::IsTrue(loaded.Stream() == week.universe.Stream());

    GameLogic::Universe original = week.universe;
    GameLogic::Universe resumed = loaded;
    static_cast<void>(original.AdvanceTo(FirstWeekTime(5, 12)));
    static_cast<void>(resumed.AdvanceTo(FirstWeekTime(5, 12)));
    Assert::AreEqual(original.StateHash(), resumed.StateHash());

    std::vector<std::byte> truncated = bytes;
    truncated.pop_back();
    auto reader = NeuronCore::SaveArchive::ForReading(std::move(truncated));
    Assert::IsFalse(GameLogic::Universe::Load(reader).has_value());
  }

  // D193, ADR-044: the raiders' base is a distant moon of Hollin, and a save keeps it one. A save of
  // universe format 12, whose lone groups name no parent, loaded until B's build; B lifts only stage
  // A's format 13, and refuses it (SB.2).
  TEST_METHOD(TheBaseStaysAMoonAndAFormat12SaveIsRefused)
  {
    GameLogic::FirstWeek week = MakeWeek();
    const CommonLogic::StarSystem& valen = week.universe.System();
    const CommonLogic::GroupId base = valen.BodyAt(week.raiders.base).group;
    Assert::IsTrue(valen.GroupAt(base).parent == valen.FindGroup("Hollin"));
    const GameLogic::Universe loaded = SaveAndLoad(week.universe);
    Assert::IsTrue(loaded.System().GroupAt(base).parent == valen.FindGroup("Hollin"));
    Assert::IsTrue(loaded.System().GroupAt(base).orbit.periodSeconds < 0.0, L"retrograde");

    // A run whose one lone group orbits the star, cut down to format 12: the format byte, and the two
    // bytes of the group's parent after its name and orbit.
    GameLogic::Universe old(CommonLogic::SystemKind::Valen, 7, 1, CommonLogic::LIGHT_DELAY_SCALE_HUNDREDTHS);
    const CommonLogic::Orbit orbit = CommonLogic::Orbit::Circular(
      9.1 * CommonLogic::METERS_PER_AU, CommonLogic::VALEN_GRAVITATIONAL_PARAMETER_CUBIC_METERS_PER_SECOND_SQUARED, 0.0);
    static_cast<void>(old.AddLoneBody("Old base", orbit));
    const std::vector<std::byte> current = old.Save().Bytes();
    Assert::IsTrue(current[FORMAT_OFFSET] == std::byte{15});
    constexpr std::string_view NAME = "Old base";
    const auto named = std::ranges::search(current, std::as_bytes(std::span(NAME)));
    Assert::IsFalse(named.empty());
    const auto parent = static_cast<std::size_t>(named.end() - current.begin()) + 3 * sizeof(double);
    Assert::IsTrue(current[parent] == std::byte{0xFF} && current[parent + 1] == std::byte{0xFF}, L"the star, as parent");
    std::vector<std::byte> format12 = current;
    format12.erase(format12.begin() + static_cast<std::ptrdiff_t>(parent), format12.begin() + static_cast<std::ptrdiff_t>(parent + 2));
    format12[FORMAT_OFFSET] = std::byte{12};

    auto reader = NeuronCore::SaveArchive::ForReading(std::move(format12));
    Assert::IsFalse(GameLogic::Universe::Load(reader).has_value());
  }

  // D122, D135 and D136: Defences 1 alone, with no guard, turn the scout back. The walls are the
  // defender; the scout fights them at three to two, is destroyed, and the walls hold, losing their
  // dug-in point: Defences fall to 0, and no siege starts.
  TEST_METHOD(DefencesOneAloneTurnBackTheScout)
  {
    GameLogic::FirstWeek week = MakeWeek();
    Assert::AreEqual(1, week.universe.OrderBuild(week.start.outpost, ModuleKind::Defenses).value_or(0));
    const CommonLogic::ForceId scout = week.raiders.raids[GameLogic::FIRST_WEEK_SCOUT];
    const std::optional<CommonLogic::Flight>& flight = week.universe.Truth().ForceAt(scout).flight;
    Assert::IsTrue(flight.has_value());
    const SimTime arrival = flight.has_value() ? flight->arrival : SimTime{};

    static_cast<void>(week.universe.AdvanceTo(arrival - SimDuration::Minutes(1)));
    Assert::AreEqual(1, week.universe.Outposts()[week.start.outpost].Level(ModuleKind::Defenses));
    Assert::AreEqual(CommonLogic::SCOUT_STRENGTH_POINTS, week.universe.Truth().ForceAt(scout).strengthPoints);

    static_cast<void>(week.universe.AdvanceTo(arrival + SimDuration::Hours(6)));
    const GameLogic::World& truth = week.universe.Truth();
    Assert::AreEqual(0, truth.ForceAt(scout).strengthPoints);
    Assert::IsFalse(truth.SettlementAt(week.start.settlement).siegeSince.has_value());
    Assert::AreEqual(0, week.universe.Outposts()[week.start.outpost].Level(ModuleKind::Defenses));
  }

  // ADR-033: the seat hears of each offer when its light arrives, and answers it by order. The order
  // is the decision's transport: the stream takes it at the seat when it is sent, by D120's rules,
  // and the order's result says what the region made of it. Answered or not, an offer is never
  // answered twice, and an order to another region is refused.
  TEST_METHOD(TheSeatHearsOfOffersAndAnswersThemByOrder)
  {
    StreamOnly stream = MakeStreamOnly();
    GameLogic::Universe& universe = stream.universe;
    const SimTime fortnight = SimTime::Start() + SimDuration::Days(14);
    const auto reading = [&](std::uint32_t _index) { return universe.View(stream.seat).FindOpportunity(_index); };
    const auto answer = [&](std::uint32_t _index, bool _take, CommonLogic::PlaceId _to)
    {
      CommonLogic::OrderRequest request;
      request.kind = _take ? CommonLogic::OrderKind::TakeOpportunity : CommonLogic::OrderKind::DeclineOpportunity;
      request.recipient = _to;
      request.opportunity = _index;
      return universe.Submit(stream.seat, request);
    };

    const std::uint32_t derelict = NextOpen(universe, OpportunityKind::Derelict, fortnight);
    const CommonLogic::OpportunityReading* heard = reading(derelict);
    Assert::IsTrue(heard != nullptr && heard->report.offer == universe.Opportunities()[derelict]);
    Assert::IsTrue(heard != nullptr && heard->received == universe.Opportunities()[derelict].offered);

    Assert::IsFalse(answer(derelict, true, CommonLogic::PlaceId{UINT16_MAX}).has_value());
    Assert::IsTrue(universe.Opportunities()[derelict].state == OpportunityState::Open);
    const std::optional<std::uint64_t> taken = answer(derelict, true, stream.start.region);
    Assert::IsTrue(taken.has_value());
    Assert::IsTrue(universe.Opportunities()[derelict].state == OpportunityState::Taking);
    Assert::IsFalse(answer(derelict, false, stream.start.region).has_value());
    static_cast<void>(universe.AdvanceTo(universe.Now()));
    Assert::IsTrue(universe.Opportunities()[derelict].state == OpportunityState::Taken);
    heard = reading(derelict);
    Assert::IsTrue(heard != nullptr && heard->report.offer.state == OpportunityState::Taken);
    const CommonLogic::OrderRecord* record = universe.View(stream.seat).FindOrder(taken.value_or(0));
    Assert::IsTrue(record != nullptr && record->resultKnown.has_value() && !record->lapsed);

    const std::uint32_t declined = NextOpen(universe, OpportunityKind::SurveyFind, fortnight);
    const std::optional<std::uint64_t> declining = answer(declined, false, stream.start.region);
    Assert::IsTrue(declining.has_value());
    static_cast<void>(universe.AdvanceTo(universe.Now()));
    heard = reading(declined);
    Assert::IsTrue(heard != nullptr && heard->report.offer.state == OpportunityState::Declined);
    record = universe.View(stream.seat).FindOrder(declining.value_or(0));
    Assert::IsTrue(record != nullptr && record->resultKnown.has_value() && !record->lapsed);

    // One left alone expires, and the seat hears so at once.
    const std::uint32_t ignored = NextOpen(universe, OpportunityKind::Derelict, fortnight);
    const SimTime expires = universe.Opportunities()[ignored].expires;
    static_cast<void>(universe.AdvanceTo(expires));
    heard = reading(ignored);
    Assert::IsTrue(heard != nullptr && heard->report.offer.state == OpportunityState::Expired && heard->received == expires);
    Assert::IsFalse(answer(ignored, true, stream.start.region).has_value());
  }

  // D140: a trader's offer taken by order is news at the seat when the trader's ship docks: what it
  // brought and what it took.
  TEST_METHOD(ATradeIsHeardWhenTheTradersShipDocks)
  {
    StreamOnly stream = MakeStreamOnly();
    GameLogic::Universe& universe = stream.universe;
    const std::uint32_t offer = NextOpen(universe, OpportunityKind::TraderOffersPropellant, SimTime::Start() + SimDuration::Days(14));
    CommonLogic::OrderRequest request;
    request.kind = CommonLogic::OrderKind::TakeOpportunity;
    request.recipient = stream.start.region;
    request.opportunity = offer;
    Assert::IsTrue(universe.Submit(stream.seat, request).has_value());
    static_cast<void>(universe.AdvanceTo(universe.Now()));
    Assert::IsTrue(universe.Opportunities()[offer].trader == std::optional<std::uint32_t>{0});
    const GameLogic::Ship& trader = universe.Ships().front();
    const SimTime docks = trader.flight.has_value() ? trader.flight->arrival : SimTime{};
    const CommonLogic::OpportunityReading* heard = universe.View(stream.seat).FindOpportunity(offer);
    Assert::IsTrue(heard != nullptr && heard->report.offer.state == OpportunityState::Taken && !heard->report.trade.has_value());

    static_cast<void>(universe.AdvanceTo(docks));
    heard = universe.View(stream.seat).FindOpportunity(offer);
    Assert::IsTrue(heard != nullptr && heard->report.trade.has_value());
    const CommonLogic::TradeOutcome trade =
      heard != nullptr ? heard->report.trade.value_or(CommonLogic::TradeOutcome{}) : CommonLogic::TradeOutcome{};
    Assert::IsTrue(heard != nullptr && trade.traded && trade.docked == docks && heard->received == docks);
    Assert::AreEqual(std::int64_t{4 * CommonLogic::TENTHS_PER_UNIT}, trade.gotPropellantTenths);
    Assert::AreEqual(std::int64_t{6 * CommonLogic::TENTHS_PER_UNIT}, trade.gaveMaterialsTenths);
  }

  // D125, D139 and ADR-033: a trader's offer of propellant, taken, calls a trader's ship from the
  // home bound group, Veil, to Cradle. Nothing is paid when the taking lands. When the ship docks,
  // hours later, it takes the offer's six materials, from above the reserve, and brings its four
  // propellant; then it flies home and is gone. A twin run that declined the offer shows the
  // difference.
  TEST_METHOD(ATakenTradersOfferCallsTheTradersShip)
  {
    StreamOnly taker = MakeStreamOnly();
    StreamOnly twin = MakeStreamOnly();
    GameLogic::Universe& universe = taker.universe;
    const std::uint32_t offer = NextOpen(universe, OpportunityKind::TraderOffersPropellant, SimTime::Start() + SimDuration::Days(14));
    static_cast<void>(twin.universe.AdvanceTo(universe.Now()));
    Assert::IsFalse(universe.AnswerOpportunity(taker.seat, offer, true).has_value());
    Assert::IsFalse(twin.universe.AnswerOpportunity(twin.seat, offer, false).has_value());
    Assert::IsTrue(universe.Ships().empty());
    static_cast<void>(universe.AdvanceTo(universe.Now()));
    Assert::IsTrue(universe.Opportunities()[offer].state == OpportunityState::Taken);

    const CommonLogic::BodyId cradle = universe.System().FindBody("Cradle").value_or(CommonLogic::BodyId{});
    Assert::AreEqual(std::size_t{1}, universe.Ships().size());
    const GameLogic::Ship& trader = universe.Ships().front();
    Assert::IsTrue(trader.kind == CommonLogic::ShipKind::Trader);
    Assert::IsTrue(trader.state == GameLogic::ShipState::Flying);
    const CommonLogic::BodyId veil = universe.System().FindBody("Veil").value_or(CommonLogic::BodyId{});
    Assert::IsTrue(trader.origin == veil);
    Assert::IsTrue(trader.flight.has_value() && trader.flight->from == veil);
    Assert::IsTrue(trader.flight.has_value() && trader.flight->to == cradle);
    const GameLogic::TraderGoods goods{{0, 4 * CommonLogic::TENTHS_PER_UNIT}, {6 * CommonLogic::TENTHS_PER_UNIT, 0}};
    Assert::IsTrue(trader.goods == goods);
    const SimTime docks = trader.flight.has_value() ? trader.flight->arrival : SimTime{};
    // Within hours (D139): Veil to Cradle at 1 g, which with the moons on their orbits (D195) is
    // 3 h 38 near conjunction and at most 11 h 58 over the run (measured).
    const double hours = (docks - universe.Now()).InSeconds() / 3'600.0;
    Assert::IsTrue(hours >= 3.5 && hours <= 12.0);
    Logger::WriteMessage(std::format("The trader's ship, called at {} ms, docks at Cradle {} ms later.",
                                     (universe.Now() - SimTime::Start()).InMilliseconds(), (docks - universe.Now()).InMilliseconds())
                           .c_str());

    const auto amounts = [](const StreamOnly& _run)
    { return std::pair{_run.universe.PoolAmountTenths(_run.start.materials), _run.universe.PoolAmountTenths(_run.start.propellant)}; };
    static_cast<void>(universe.AdvanceTo(docks - SimDuration::Milliseconds(1)));
    static_cast<void>(twin.universe.AdvanceTo(docks - SimDuration::Milliseconds(1)));
    Assert::IsTrue(amounts(taker) == amounts(twin));
    Assert::IsFalse(universe.Ships().front().traded);

    static_cast<void>(universe.AdvanceTo(docks));
    static_cast<void>(twin.universe.AdvanceTo(docks));
    Assert::IsTrue(universe.Ships().front().traded);
    Assert::AreEqual(amounts(twin).first - goods.takes.materialsTenths, amounts(taker).first);
    Assert::AreEqual(std::min(amounts(twin).second + goods.brings.propellantTenths, universe.PoolLimitTenths(taker.start.propellant)),
                     amounts(taker).second);
    Assert::IsTrue(universe.Ships().front().state == GameLogic::ShipState::Flying);

    static_cast<void>(
      universe.AdvanceTo(docks + (docks - universe.Opportunities()[offer].answered.value_or(docks)) + SimDuration::Hours(1)));
    Assert::IsTrue(universe.Ships().front().state == GameLogic::ShipState::Gone);
  }

  // D140 and ADR-037: the trader's ship is seen. A force of the trader empire, of one point, flies
  // its legs with it, the same flights; the seat tracks it by the rules every contact is tracked by,
  // and was told at the call that it is the trader's, so no situation is raised for it. Home at Veil,
  // it waits, and the next call sends the same force. A save and reload in flight changes nothing.
  TEST_METHOD(TheTradersShipIsAContactNamedAsTheTradersAndNoThreat)
  {
    GameLogic::FirstWeek week = MakeWeek();
    GameLogic::Universe& universe = week.universe;
    static_cast<void>(universe.AdvanceTo(SimTime::Start() + SimDuration::Minutes(10)));
    const GameLogic::TraderGoods goods{{0, 4 * CommonLogic::TENTHS_PER_UNIT}, {6 * CommonLogic::TENTHS_PER_UNIT, 0}};
    Assert::IsTrue(universe.DispatchTrader(week.start.outpost, week.veil, goods) == 0u);

    // The arrival of a flight that may be over, copied while it stands: a flight that lands is reset.
    const auto arrival = [](const std::optional<CommonLogic::Flight>& _flight)
    { return _flight.has_value() ? std::optional<SimTime>{_flight->arrival} : std::nullopt; };
    Assert::IsTrue(universe.Ships().front().force.has_value());
    const CommonLogic::ForceId force = universe.Ships().front().force.value_or(CommonLogic::ForceId{});
    const GameLogic::World& truth = universe.Truth();
    Assert::IsTrue(truth.ForceAt(force).empire == CommonLogic::TRADER_EMPIRE);
    Assert::AreEqual(CommonLogic::TRADER_SHIP_STRENGTH_POINTS, truth.ForceAt(force).strengthPoints);
    Assert::IsFalse(truth.AreHostile(CommonLogic::TRADER_EMPIRE, GameLogic::PLAYER_EMPIRE));
    Assert::IsFalse(truth.AreHostile(CommonLogic::TRADER_EMPIRE, GameLogic::RAIDER_EMPIRE));
    const std::optional<SimTime> docks = arrival(universe.Ships().front().flight);
    Assert::IsTrue(docks.has_value());
    Assert::IsTrue(arrival(truth.ForceAt(force).flight) == docks, L"The force flies the ship's own flight");

    // Half way: the seat holds its track, names it as the trader's, and nothing is raised.
    static_cast<void>(universe.AdvanceTo(SimTime::Start() + SimDuration::Minutes(100)));
    const CommonLogic::PlaceView& view = universe.View(week.seat);
    Assert::IsTrue(view.Find(force) != nullptr);
    const CommonLogic::IdentificationReading* named = view.FindIdentification(force);
    Assert::IsTrue(named != nullptr && named->identification.empire == CommonLogic::TRADER_EMPIRE);
    Assert::IsTrue(view.Situations().empty());

    // Saved and read back in flight, it goes on the same.
    const NeuronCore::SaveArchive written = universe.Save();
    auto reader = NeuronCore::SaveArchive::ForReading(written.Bytes());
    std::optional<GameLogic::Universe> loaded = GameLogic::Universe::Load(reader);
    Assert::IsTrue(loaded.has_value() && loaded->StateHash() == universe.StateHash());

    // It docks, trades and flies home with its force, and is gone there; the force waits at Veil.
    static_cast<void>(universe.AdvanceTo(docks.value_or(SimTime{})));
    Assert::IsTrue(universe.Ships().front().traded);
    const std::optional<SimTime> home = arrival(universe.Ships().front().flight);
    Assert::IsTrue(home.has_value());
    Assert::IsTrue(arrival(truth.ForceAt(force).flight) == home);
    const SimTime after = home.value_or(SimTime{}) + SimDuration::Minutes(1);
    static_cast<void>(universe.AdvanceTo(after));
    Assert::IsTrue(loaded.has_value());
    if (loaded.has_value())
    {
      static_cast<void>(loaded->AdvanceTo(after));
      Assert::AreEqual(universe.StateHash(), loaded->StateHash());
    }
    Assert::IsTrue(universe.Ships().front().state == GameLogic::ShipState::Gone);
    Assert::IsTrue(truth.DockedAt(force, universe.Now()) == week.veil);
    Assert::IsTrue(universe.View(week.seat).Situations().empty());

    // The next call sends the same force, so the map shows one trader, not one for every call.
    Assert::IsTrue(universe.DispatchTrader(week.start.outpost, week.veil, goods) == 1u);
    Assert::IsTrue(universe.Ships()[1].force == force);
  }

  // D140 and ADR-037, the conductor's condition: a trader called by taking the offer is named to the
  // seat before or with its first sighting, never after, and raises nothing. Against a twin run that
  // declined the offer, minute by minute until the trader is home: whenever the seat tracks it, the
  // seat has named it as the trader's; the seat's situations, and so its Briefing's raid cards, its
  // standing orders' alerts and their responses, are the twin's; and every force of the player's
  // stands and flies as the twin's does, so no reserve went out.
  TEST_METHOD(ACalledTraderIsNamedBeforeItIsSeenAndRaisesNothing)
  {
    GameLogic::FirstWeek taker = MakeWeek();
    GameLogic::FirstWeek twin = MakeWeek();
    GameLogic::Universe& universe = taker.universe;
    const std::uint32_t offer = NextOpen(universe, OpportunityKind::TraderOffersPropellant, SimTime::Start() + SimDuration::Days(14));
    static_cast<void>(twin.universe.AdvanceTo(universe.Now()));
    Assert::IsFalse(universe.AnswerOpportunity(taker.seat, offer, true).has_value());
    Assert::IsFalse(twin.universe.AnswerOpportunity(twin.seat, offer, false).has_value());
    static_cast<void>(universe.AdvanceTo(universe.Now()));
    static_cast<void>(twin.universe.AdvanceTo(universe.Now()));
    Assert::AreEqual(std::size_t{1}, universe.Ships().size());
    const std::optional<CommonLogic::ForceId> force = universe.Ships().front().force;
    Assert::IsTrue(force.has_value());
    if (!force.has_value())
    {
      return;
    }

    const auto sameSituations = [&]
    {
      const auto ours = universe.View(taker.seat).Situations();
      const auto theirs = twin.universe.View(twin.seat).Situations();
      return std::ranges::equal(ours, theirs,
                                [](const CommonLogic::SituationReading& _a, const CommonLogic::SituationReading& _b)
                                {
                                  const CommonLogic::Situation& a = _a.report.situation;
                                  const CommonLogic::Situation& b = _b.report.situation;
                                  return a.about == b.about && a.contact == b.contact && a.applied == b.applied && a.actBy == b.actBy &&
                                         a.ended == b.ended;
                                });
    };
    const auto samePlayerForces = [&]
    {
      const GameLogic::World& ours = universe.Truth();
      const GameLogic::World& theirs = twin.universe.Truth();
      for (std::size_t index = 0; index < theirs.ForceCount(); ++index)
      {
        const CommonLogic::ForceId each{static_cast<std::uint16_t>(index)};
        if (theirs.ForceAt(each).empire != GameLogic::PLAYER_EMPIRE)
        {
          continue;
        }
        const std::optional<CommonLogic::BodyId> at = ours.DockedAt(each, universe.Now());
        if (at != theirs.DockedAt(each, universe.Now()) || ours.ForceAt(each).strengthPoints != theirs.ForceAt(each).strengthPoints)
        {
          return false;
        }
      }
      return true;
    };

    // Out and home again: each leg at most 12 hours with the moons on their orbits (D195).
    bool seen = false;
    const SimTime until = universe.Now() + SimDuration::Hours(26);
    while (universe.Now() < until && universe.Ships().front().state != GameLogic::ShipState::Gone)
    {
      const SimTime next = universe.Now() + SimDuration::Minutes(1);
      static_cast<void>(universe.AdvanceTo(next));
      static_cast<void>(twin.universe.AdvanceTo(next));
      const CommonLogic::PlaceView& view = universe.View(taker.seat);
      if (view.Find(*force) != nullptr)
      {
        seen = true;
        const CommonLogic::IdentificationReading* named = view.FindIdentification(*force);
        Assert::IsTrue(named != nullptr && named->identification.empire == CommonLogic::TRADER_EMPIRE,
                       L"The seat tracks the trader before it knows it as the trader's");
      }
      Assert::IsTrue(sameSituations(), L"The trader changed what the seat was told of its situations");
      Assert::IsTrue(samePlayerForces(), L"The trader moved a force of the player's");
    }
    Assert::IsTrue(seen, L"The seat never tracked the trader");
    Assert::IsTrue(universe.Ships().front().state == GameLogic::ShipState::Gone);
  }

  // D120 and ADR-033: a survey find takes two hours off the item under way at the home Lab, and its
  // completion moves with it. With less than two hours left the item is done at once, and the item
  // that waits starts then; what is left over is lost. With nothing under way the find is taken and
  // does nothing.
  TEST_METHOD(ASurveyFindTakesTwoHoursOffTheResearchUnderWay)
  {
    StreamOnly whole = MakeStreamWithLab();
    StreamOnly late = MakeStreamWithLab();
    const std::uint32_t find = NextOpen(whole.universe, OpportunityKind::SurveyFind, SimTime::Start() + SimDuration::Days(14));
    const SimTime open = whole.universe.Now();
    static_cast<void>(late.universe.AdvanceTo(open));
    OrderTwoItems(whole.universe);
    OrderTwoItems(late.universe);
    const SimTime due = open + CommonLogic::ResearchDuration(ResearchItem::SettlerShip);
    Assert::IsTrue(UnderWayDone(whole.universe) == std::optional<SimTime>{due});

    // Taken at once: two hours off, and done then, to the millisecond.
    const SimTime sooner = due - SimDuration::Hours(CommonLogic::TuningOf(OpportunityKind::SurveyFind).researchHours);
    Assert::IsFalse(whole.universe.AnswerOpportunity(whole.seat, find, true).has_value());
    static_cast<void>(whole.universe.AdvanceTo(open));
    Assert::IsTrue(whole.universe.Opportunities()[find].state == OpportunityState::Taken);
    Assert::IsTrue(UnderWayDone(whole.universe) == std::optional<SimTime>{sooner});
    static_cast<void>(whole.universe.AdvanceTo(sooner - SimDuration::Milliseconds(1)));
    Assert::IsFalse(whole.universe.IsUnlocked(GameLogic::PLAYER_EMPIRE, ResearchItem::SettlerShip));
    static_cast<void>(whole.universe.AdvanceTo(sooner));
    Assert::IsTrue(whole.universe.IsUnlocked(GameLogic::PLAYER_EMPIRE, ResearchItem::SettlerShip));
    Assert::IsTrue(UnderWayDone(whole.universe) == std::optional<SimTime>{sooner + CommonLogic::ResearchDuration(ResearchItem::GuardShip)});
    Assert::AreEqual(std::size_t{1}, whole.universe.ResearchOf(GameLogic::PLAYER_EMPIRE)->Queue().size());

    // Taken with half an hour left: done the moment it lands, and the next item starts then.
    const SimTime halfHourLeft = due - SimDuration::Minutes(30);
    static_cast<void>(late.universe.AdvanceTo(halfHourLeft));
    Assert::IsFalse(late.universe.AnswerOpportunity(late.seat, find, true).has_value());
    static_cast<void>(late.universe.AdvanceTo(halfHourLeft));
    Assert::IsTrue(late.universe.IsUnlocked(GameLogic::PLAYER_EMPIRE, ResearchItem::SettlerShip));
    Assert::IsTrue(UnderWayDone(late.universe) ==
                   std::optional<SimTime>{halfHourLeft + CommonLogic::ResearchDuration(ResearchItem::GuardShip)});

    // Nothing under way: the waiting guard ship is canceled, and the next find is taken for nothing.
    Assert::IsTrue(late.universe.CancelResearch(GameLogic::PLAYER_EMPIRE, ResearchItem::GuardShip).has_value());
    Assert::IsFalse(UnderWayDone(late.universe).has_value());
    const std::uint32_t next = NextOpen(late.universe, OpportunityKind::SurveyFind, SimTime::Start() + SimDuration::Days(14));
    Assert::IsTrue(next != find);
    const std::int64_t materials = late.universe.PoolAmountTenths(late.start.materials);
    Assert::IsFalse(late.universe.AnswerOpportunity(late.seat, next, true).has_value());
    static_cast<void>(late.universe.AdvanceTo(late.universe.Now()));
    Assert::IsTrue(late.universe.Opportunities()[next].state == OpportunityState::Taken);
    Assert::IsFalse(UnderWayDone(late.universe).has_value());
    Assert::AreEqual(materials, late.universe.PoolAmountTenths(late.start.materials));
  }

  // ADR-005 and ADR-006 across the hooks: a run that takes a survey find and a trader's offer gives
  // the same state hash played straight through as saved and loaded right after each taking, while
  // the find's earlier completion is pending, while the trader flies in and back, and as it docks.
  TEST_METHOD(TheHooksSurviveSavesWithTheSameState)
  {
    StreamOnly probe = MakeStreamWithLab();
    HookScript script;
    script.find = NextOpen(probe.universe, OpportunityKind::SurveyFind, SimTime::Start() + SimDuration::Days(14));
    script.findOpen = probe.universe.Now();
    script.trader = NextOpen(probe.universe, OpportunityKind::TraderOffersPropellant, SimTime::Start() + SimDuration::Days(14));
    script.traderOpen = probe.universe.Now();

    // The straight run, to find when the trader docks.
    const SimTime findDone = script.findOpen + CommonLogic::ResearchDuration(ResearchItem::SettlerShip) - SimDuration::Hours(2);
    const GameLogic::Universe called = PlayHooks(script, script.traderOpen + SimDuration::Minutes(1), {}, false);
    const std::span<const GameLogic::Ship> ships = called.Ships();
    Assert::AreEqual(std::size_t{1}, ships.size());
    const std::optional<CommonLogic::Flight>& flight = ships.front().flight;
    Assert::IsTrue(flight.has_value());
    const SimTime docks = flight.has_value() ? flight->arrival : SimTime{};
    const SimTime until = docks + SimDuration::Days(1);

    const GameLogic::Universe straight = PlayHooks(script, until, {}, false);
    std::vector<SimTime> reloads = {script.findOpen + SimDuration::Hours(1), findDone, script.traderOpen + SimDuration::Hours(1),
                                    docks - SimDuration::Minutes(1),         docks,    docks + SimDuration::Hours(1)};
    std::ranges::sort(reloads);
    const GameLogic::Universe closed = PlayHooks(script, until, reloads, true);
    Assert::AreEqual(straight.StateHash(), closed.StateHash());

    // The hooks did their work in both.
    for (const GameLogic::Universe* universe : {&straight, &closed})
    {
      Assert::IsTrue(universe->IsUnlocked(GameLogic::PLAYER_EMPIRE, ResearchItem::SettlerShip));
      Assert::IsTrue(universe->Ships().front().traded);
      Assert::IsTrue(universe->Opportunities()[script.find].state == OpportunityState::Taken);
      Assert::IsTrue(universe->Opportunities()[script.trader].state == OpportunityState::Taken);
    }
  }

  // Arden stays as it is (D86): its universe is in Arden, and runs no stream.
  TEST_METHOD(ArdenRunsNoStream)
  {
    GameLogic::RulersDesk desk = GameLogic::MakeRulersDesk(SEED, STREAM);
    Assert::IsTrue(desk.universe.Truth().SystemOf() == CommonLogic::SystemKind::Arden);
    static_cast<void>(desk.universe.AdvanceTo(SimTime::Start() + SimDuration::Days(1)));
    Assert::IsFalse(desk.universe.Stream().IsRunning());
    Assert::IsTrue(desk.universe.Opportunities().empty());
    const GameLogic::Universe loaded = SaveAndLoad(desk.universe);
    Assert::IsTrue(loaded.Truth().SystemOf() == CommonLogic::SystemKind::Arden);
    Assert::AreEqual(desk.universe.StateHash(), loaded.StateHash());
  }

  // C-08: the raid that never came. In the run the game plays, the week-two raider falls back and is
  // docked at the raiders' base from day 16, dark to Cradle but inside its hard-burn reach, so its
  // track is bounded. Its circle grows until its nearest point could reach Cradle within a day, and
  // then encloses Cradle. Read on its circle, it opened "unknown contact inbound" at Cradle on day 16
  // and ended it as if the raider had come on day 17; read on its line, it opens nothing.
  TEST_METHOD(ARaiderAtItsBaseIsNotInboundOnItsCircleAlone)
  {
    GameLogic::FirstWeek week =
      GameLogic::MakeFirstWeek(GameLogic::HOSTED_RUN_SEED, GameLogic::HOSTED_RUN_STREAM, CommonLogic::LIGHT_DELAY_SCALE_HUNDREDTHS);
    GameLogic::Universe& universe = week.universe;
    const CommonLogic::ForceId raider = week.raiders.raids.at(GameLogic::FIRST_WEEK_RAID);
    const GameLogic::Governor* governor = universe.GovernorOf(week.start.region);
    Assert::IsNotNull(governor);
    const auto opened = [&](SimTime _since)
    {
      return std::ranges::count_if(governor->Situations(),
                                   [&](const CommonLogic::Situation& _situation)
                                   {
                                     return _situation.about.kind == CommonLogic::SituationKind::UnknownContactInbound &&
                                            _situation.contact == raider && _situation.opened >= _since;
                                   });
    };

    const SimTime from = GameLogic::FirstWeekTime(16, 0);
    for (SimTime at = from; at <= GameLogic::FirstWeekTime(18, 0); at = at + SimDuration::Hours(1))
    {
      Assert::IsTrue(universe.AdvanceTo(at));
      Assert::IsTrue(universe.Truth().DockedAt(raider, at) == week.raiders.base, L"The raider is not at its base.");
      const CommonLogic::PlaceView& view = universe.Truth().PlaceAt(week.start.region).view;
      const CommonLogic::Track* track = view.Find(raider);
      Assert::IsTrue(track != nullptr && CommonLogic::AssessTrack(track->Current().report, at, universe.System(), view.Cover()).state ==
                                           CommonLogic::TrackState::Bounded,
                     L"Cradle's track of the raider is not bounded.");
      Assert::AreEqual(std::ptrdiff_t{0}, opened(from), L"A raider at its base was read as inbound to Cradle.");
    }
  }

  // D418: the first light of the scout's drive says where the raiders fly from, and the seat is told it
  // with the track: the base's own id and orbit, and that the raid of day 9 showed it again.
  TEST_METHOD(TheFirstLightOfARaidSaysWhereItFliesFrom)
  {
    GameLogic::FirstWeek week = MakeWeek();
    GameLogic::Universe& universe = week.universe;
    Assert::IsTrue(universe.AdvanceTo(FirstWeekTime(3, 10)));
    Assert::IsTrue(universe.View(week.seat).RaidSources().empty(), L"Nothing before the scout is seen");
    Assert::IsTrue(universe.AdvanceTo(FirstWeekTime(3, 10, 10)));
    Assert::IsTrue(universe.View(week.seat).Find(week.raiders.raids.at(GameLogic::FIRST_WEEK_SCOUT)) != nullptr);
    const CommonLogic::RaidSourceReading* source = universe.View(week.seat).FindRaidSource(week.raiders.base);
    Assert::IsTrue(source != nullptr && universe.View(week.seat).RaidSources().size() == 1);
    const CommonLogic::BoundGroup& truth = universe.System().GroupAt(universe.System().BodyAt(week.raiders.base).group);
    Assert::IsTrue(truth.parent == source->report.parent);
    Assert::AreEqual(truth.orbit.radiusMeters, source->report.orbit.radiusMeters);
    Assert::AreEqual(truth.orbit.periodSeconds, source->report.orbit.periodSeconds);
    Assert::AreEqual(truth.orbit.phaseAtStartRadians, source->report.orbit.phaseAtStartRadians);
    Assert::IsTrue(source->report.lit < FirstWeekTime(3, 10, 1), L"Its light left as the drive was lit");
    const SimTime heard = source->received;

    Assert::IsTrue(universe.AdvanceTo(FirstWeekTime(9, 10, 10)));
    source = universe.View(week.seat).FindRaidSource(week.raiders.base);
    Assert::IsTrue(source != nullptr && source->report.contact == week.raiders.raids.at(GameLogic::FIRST_WEEK_RAID));
    Assert::IsTrue(source->received == heard, L"It was first heard of on day 3");
    Assert::AreEqual(universe.StateHash(), SaveAndLoad(universe).StateHash());
  }

  // ADR-090: the sources are the save's last bytes. A save without them, as one from before D418, reads
  // back, and is given what its tracks show.
  TEST_METHOD(ASaveFromBeforeTheRaidSourcesIsGivenThem)
  {
    // A week that keeps no raiders' bases, as a build from before them made it: one that keeps them has
    // their launch in its queue and their bytes after the sources.
    GameLogic::FirstWeek week = MakeWeekBeforeTheBases(SEED, STREAM);
    Assert::IsTrue(week.universe.AdvanceTo(FirstWeekTime(4, 0)));
    const NeuronCore::SaveArchive written = week.universe.Save();
    // A count a place, and one reading of 46 bytes at the seat.
    const std::size_t section = week.universe.Truth().PlaceCount() * 8 + 46;
    const std::vector<std::byte> before(written.Bytes().begin(), written.Bytes().end() - static_cast<std::ptrdiff_t>(section));
    auto reader = NeuronCore::SaveArchive::ForReading(before);
    const std::optional<GameLogic::Universe> loaded = GameLogic::Universe::Load(reader);
    Assert::IsTrue(loaded.has_value(), L"The save without the section was refused");
    if (!loaded.has_value())
    {
      return;
    }
    const CommonLogic::RaidSourceReading* source = loaded->View(week.seat).FindRaidSource(week.raiders.base);
    Assert::IsTrue(source != nullptr && source->report.contact == week.raiders.raids.at(GameLogic::FIRST_WEEK_SCOUT));
    Assert::IsTrue(source->report.lit == FirstWeekTime(3, 10));
  }

  // D418: a survey ship sent there tells what holds the base, and is destroyed. Its base holds its berth,
  // and it takes no order, until the light of the report has come.
  TEST_METHOD(ASurveyOfTheRaidersBaseTellsItsGuardAndCostsTheShip)
  {
    GameLogic::FirstWeek week = MakeWeek();
    GameLogic::Universe& universe = week.universe;
    Assert::IsTrue(universe.AdvanceTo(SimTime::Start() + SimDuration::Minutes(1)));
    Assert::IsTrue(universe.OrderBuild(week.start.outpost, ModuleKind::Shipyard, 3).has_value());
    Assert::IsTrue(universe.AdvanceTo(FirstWeekTime(3, 0)));
    Assert::IsTrue(universe.OrderShip(week.start.outpost, CommonLogic::ShipKind::Survey).has_value());
    Assert::IsTrue(universe.AdvanceTo(FirstWeekTime(10, 9)));
    const auto lands = universe.SendShip(0, week.raiders.base, CommonLogic::ShipErrand::Survey);
    Assert::IsTrue(lands.has_value());

    const SimTime landed = *lands + SimDuration::Minutes(1);
    Assert::IsTrue(universe.AdvanceTo(landed));
    Assert::IsTrue(universe.View(week.seat).FindSurvey(week.raiders.base) == nullptr, L"Its light is on the way");
    Assert::IsFalse(universe.IsShipLost(0), L"And no one knows it is lost");
    Assert::IsTrue(universe.SendShip(0, week.cradle).error_or(CommonLogic::SendRefusal::NoSuchShip) == CommonLogic::SendRefusal::NotDocked);
    GameLogic::Universe loaded = SaveAndLoad(universe);

    const SimTime heard = *lands + SimDuration::Minutes(10);
    for (GameLogic::Universe* each : {&universe, &loaded})
    {
      Assert::IsTrue(each->AdvanceTo(heard));
      const CommonLogic::SurveyReading* survey = each->View(week.seat).FindSurvey(week.raiders.base);
      Assert::IsTrue(survey != nullptr && !survey->report.settledBy.has_value());
      // The guard, and the force that waits there for the raid of day 24.
      Assert::AreEqual(CommonLogic::FIRST_WEEK_RAIDER_BASE_GUARD_POINTS + CommonLogic::COLONY_RAID_STRENGTH_POINTS,
                       survey->report.guardPoints.value_or(0));
      Assert::IsTrue(each->IsShipLost(0));
      Assert::IsTrue(each->View(week.seat).Outposts().front().report.fleet.empty(), L"Its base reports the berth free");
      Assert::AreEqual(each->StateHash(), SaveAndLoad(*each).StateHash());
    }
    Assert::AreEqual(universe.StateHash(), loaded.StateHash());
  }

  // D432: once surveyed, the raiders' base is counted again by a drone, which is spent, and watched by a
  // buoy, which holds no berth and tells the seat within the hour when a raid has left.
  TEST_METHOD(ADroneCountsTheRaidersAgainAndABuoyWatchesThem)
  {
    using CommonLogic::ShipKind;
    GameLogic::FirstWeek week = MakeWeek();
    GameLogic::Universe& universe = week.universe;
    Assert::IsTrue(universe.AdvanceTo(SimTime::Start() + SimDuration::Minutes(1)));
    Assert::IsTrue(universe.OrderBuild(week.start.outpost, ModuleKind::Shipyard, 3).has_value());
    Assert::IsTrue(universe.AdvanceTo(FirstWeekTime(3, 0)));
    Assert::IsTrue(universe.ShipRefusalAt(week.start.outpost, ShipKind::SurveyDrone) == CommonLogic::ShipRefusal::NotResearched);
    for (const CommonLogic::ResearchItem item :
         {CommonLogic::ResearchItem::DeepArray, CommonLogic::ResearchItem::PicketBuoy, CommonLogic::ResearchItem::SurveyDrone})
    {
      Assert::IsTrue(universe.AddResearched(GameLogic::PLAYER_EMPIRE, item));
    }
    // A buoy needs Shipyard 2, and that Command 2.
    for (const ModuleKind kind : {ModuleKind::Command, ModuleKind::Shipyard})
    {
      Assert::IsTrue(universe.ScheduleDelivery(week.start.materials, universe.Now(), 1'500) && universe.AdvanceTo(universe.Now()));
      Assert::IsTrue(universe.OrderBuild(week.start.outpost, kind).has_value());
      Assert::IsTrue(universe.AdvanceTo(universe.Now() + SimDuration::Hours(12)));
    }
    const auto built = [&](ShipKind _kind)
    {
      Assert::IsTrue(universe.OrderShip(week.start.outpost, _kind).has_value());
      Assert::IsTrue(universe.AdvanceTo(universe.Now() + CommonLogic::ShipBuildDuration(_kind) + SimDuration::Minutes(1)));
      return static_cast<std::uint32_t>(universe.Ships().size() - 1);
    };
    const std::uint32_t survey = built(ShipKind::Survey);
    Assert::IsTrue(universe.AdvanceTo(FirstWeekTime(9, 12)));
    const SimTime found = *universe.SendShip(survey, week.raiders.base, CommonLogic::ShipErrand::Survey);
    Assert::IsTrue(universe.AdvanceTo(found + SimDuration::Minutes(10)));

    const std::uint32_t drone = built(ShipKind::SurveyDrone);
    const std::uint32_t buoy = built(ShipKind::PicketBuoy);
    Assert::IsTrue(universe.SendRefusalAt(drone, week.raiders.base, CommonLogic::ShipErrand::Found) == CommonLogic::SendRefusal::WrongKind);
    Assert::IsTrue(universe.AdvanceTo(FirstWeekTime(16, 9)));
    const SimTime counted = *universe.SendShip(drone, week.raiders.base, CommonLogic::ShipErrand::Survey);
    const SimTime watched = *universe.SendShip(buoy, week.raiders.base, CommonLogic::ShipErrand::Survey);
    Assert::IsTrue(watched > counted, L"A buoy is slow");
    const auto told = [&] { return universe.View(week.seat).FindSurvey(week.raiders.base)->report; };
    const std::int32_t before = told().guardPoints.value_or(0);

    Assert::IsTrue(universe.AdvanceTo(counted + SimDuration::Minutes(10)));
    Assert::IsTrue(universe.IsShipLost(drone) && told().by == CommonLogic::Surveyor::Drone && told().surveyed == counted);
    // The raiders of day 9 are home since.
    Assert::IsTrue(told().guardPoints.value_or(0) > before);

    Assert::IsTrue(universe.AdvanceTo(watched + SimDuration::Minutes(10)));
    Assert::IsTrue(told().by == CommonLogic::Surveyor::Buoy && told().surveyed == watched);
    Assert::AreEqual(0, universe.BerthsUsed(week.start.outpost), L"A buoy on watch holds no berth");
    const CommonLogic::ShipReport& watching = universe.View(week.seat).Outposts().front().report.fleet.front();
    Assert::IsTrue(watching.status == CommonLogic::ShipStatus::Watching && watching.body == week.raiders.base);
    const SimTime ends = watched + SimDuration::Days(CommonLogic::BUOY_WATCH_DAYS);
    Assert::IsTrue(watching.ends == ends);
    universe = SaveAndLoad(universe);
    Assert::AreEqual(universe.StateHash(), SaveAndLoad(universe).StateHash());

    // Nothing changes, so nothing is told, until the raid of day 24 leaves.
    const std::int32_t held = told().guardPoints.value_or(0);
    Assert::IsTrue(universe.AdvanceTo(FirstWeekTime(CommonLogic::COLONY_RAID_LAUNCH_DAY, CommonLogic::COLONY_RAID_LAUNCH_HOUR)));
    Assert::IsTrue(told().surveyed == watched);
    Assert::IsTrue(universe.AdvanceTo(universe.Now() + SimDuration::Minutes(CommonLogic::BUOY_LOOK_MINUTES + 10)));
    Assert::AreEqual(held - CommonLogic::COLONY_RAID_STRENGTH_POINTS, told().guardPoints.value_or(0));

    Assert::IsTrue(universe.AdvanceTo(ends));
    Assert::IsTrue(universe.IsShipLost(buoy) && universe.View(week.seat).Outposts().front().report.fleet.empty());
    Assert::AreEqual(universe.StateHash(), SaveAndLoad(universe).StateHash());
  }
};

} // namespace GameLogicTests
