#include "pch.h"

#include "FirstWeek.h"
#include "LightDelay.h"
#include "Module.h"
#include "OpportunityOffer.h"
#include "OutpostReport.h"
#include "PlaceView.h"
#include "Pool.h"
#include "RulersDesk.h"
#include "SaveArchive.h"
#include "SimTime.h"
#include "StartingOutpost.h"
#include "Tuning.h"
#include "Units.h"
#include "Universe.h"

#include <algorithm>
#include <array>
#include <cstddef>
#include <cstdint>
#include <optional>
#include <span>
#include <stdexcept>
#include <utility>
#include <vector>

using namespace Microsoft::VisualStudio::CppUnitTestFramework;
using CommonLogic::ModuleKind;
using CommonLogic::OpportunityKind;
using CommonLogic::OpportunityOffer;
using CommonLogic::OpportunityRefusal;
using CommonLogic::OpportunityState;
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

[[nodiscard]] StreamOnly MakeStreamOnly(std::uint64_t _seed = SEED)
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
  const SimTime firstSessionEnds = SimTime::Start() + SimDuration::Minutes(CommonLogic::OPPORTUNITY_FIRST_SESSION_MINUTES);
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

} // namespace

// SA.4 (MvpPlan 2.1, D124): the scenario of stage A. Valen's layout (D107), the start on Cradle (D94,
// D128), the scout of day 3 and the raid of week 2 (D122), and the stream of opportunities (D120),
// with Overhaul.md 3.1's figures.
TEST_CLASS(FirstWeekTests)
{
public:
  // 3.1's layout as the scenario builds it: Valen's bodies, and the raiders' base half an AU from
  // Hollin, which it stays through the fortnight.
  TEST_METHOD(TheBaseLiesHalfAnAuFromHollin)
  {
    const GameLogic::FirstWeek week = MakeWeek();
    const CommonLogic::StarSystem& valen = week.universe.System();
    Assert::IsTrue(week.universe.Truth().SystemOf() == CommonLogic::SystemKind::Valen);
    Assert::IsTrue(valen.BodyAt(week.cradle).name == "Cradle");
    Assert::IsTrue(valen.BodyAt(week.veil).name == "Veil");
    Assert::IsTrue(valen.BodyAt(week.marrow).name == "Marrow");
    Assert::IsTrue(valen.BodyAt(week.tessalyReach).name == "Tessaly Reach");
    Assert::AreEqual(400'000.0 * CommonLogic::METERS_PER_KILOMETER, valen.SeparationMeters(week.cradle, week.veil).value_or(0.0), 1.0);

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

  // D120 and 3.1: one opportunity about every 6 hours from the end of the first session, 56 in the
  // model's fortnight, give or take 3; each offered once its light from Marrow is in, and each
  // expiring its kind's hours after that.
  TEST_METHOD(TheStreamOffersAboutFiftySixInAFortnight)
  {
    GameLogic::FirstWeek week = MakeWeek();
    const SimTime fortnight = SimTime::Start() + SimDuration::Days(14);
    static_cast<void>(week.universe.AdvanceTo(fortnight + SimDuration::Days(2)));

    const std::span<const OpportunityOffer> offers = week.universe.Opportunities();
    std::array<int, CommonLogic::OPPORTUNITY_KIND_COUNT> kinds{};
    int offered = 0;
    const SimDuration light = CommonLogic::LightDelay(0.6 * CommonLogic::METERS_PER_AU, CommonLogic::LIGHT_DELAY_SCALE_HUNDREDTHS);
    const SimTime firstSlot =
      SimTime::Start() + SimDuration::Minutes(CommonLogic::OPPORTUNITY_FIRST_SESSION_MINUTES + CommonLogic::OPPORTUNITY_EVERY_MINUTES);
    for (std::size_t index = 0; index < offers.size(); ++index)
    {
      const OpportunityOffer& offer = offers[index];
      // Its slot, give or take 90 minutes.
      const SimTime slot = firstSlot + SimDuration::Minutes(CommonLogic::OPPORTUNITY_EVERY_MINUTES * static_cast<std::int64_t>(index));
      Assert::IsTrue(offer.arose >= slot - SimDuration::Minutes(CommonLogic::OPPORTUNITY_JITTER_MINUTES));
      Assert::IsTrue(offer.arose <= slot + SimDuration::Minutes(CommonLogic::OPPORTUNITY_JITTER_MINUTES));
      Assert::IsTrue(offer.origin == week.marrow);
      // Five minutes of light from Marrow, give or take what Cradle's offset from Hollin adds.
      Assert::AreEqual(light.InSeconds(), (offer.offered - offer.arose).InSeconds(), 2.0);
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
    Assert::IsTrue(offered >= 53 && offered <= 59);
    for (const int count : kinds)
    {
      Assert::IsTrue(count > 0);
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
  // at the seat's own base; a claim costs a material and is kept; a survey find and a trader's offer
  // are taken and wait on research (SA.2) and the trader's ship (SA.3); a declined offer is gone,
  // and nothing is answered twice.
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
    Assert::IsTrue(bytes[FORMAT_OFFSET] == std::byte{12});
    const GameLogic::Universe loaded = SaveAndLoad(week.universe);
    Assert::IsTrue(loaded.Save().Bytes() == bytes);
    Assert::IsTrue(loaded.Truth().SystemOf() == CommonLogic::SystemKind::Valen);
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
};

} // namespace GameLogicTests
