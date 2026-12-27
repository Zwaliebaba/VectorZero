#pragma once

#include "Ids.h"
#include "RaidPlan.h"
#include "SimTime.h"
#include "StarSystem.h"
#include "StartingOutpost.h"
#include "Tuning.h"
#include "Universe.h"

#include <cstddef>
#include <cstdint>

namespace GameLogic
{

/// The world of the overhaul's first playable at sim time 0 (D115, SA.4, ADR-033), and the names of
/// what is in it: D94's outpost on Cradle in Valen's layout (D107), the seat there, the raiders'
/// base with D122's two scripted raids, and D120's stream of opportunities.
///
/// Arden's Ruler's Desk (RulersDesk.h) stays as it is, the test scenario (D86). Which of the two a
/// new run is built from is the client's choice, and its launch default is unchanged.
struct FirstWeek
{
  Universe universe;

  // D94's start on Cradle: the region, its two stores, the home settlement and its outpost.
  StartingOutpost start{};

  // The bodies of D107's layout.
  CommonLogic::BodyId cradle{};
  CommonLogic::BodyId veil{};
  CommonLogic::BodyId marrow{};
  CommonLogic::BodyId tessalyReach{};

  // The seat, at Cradle, and Command's own sensor there (3.1: Pale Harbor's class).
  CommonLogic::SeatId seat{};
  CommonLogic::SensorId commandSensor{};

  // The raiders' base and its raids: raids[0] the scout of day 3, raids[1] the raid of week 2, and
  // raids[2] B's raid on the colony at Marrow, of day 24 (SB.10).
  RaiderForces raiders{};
};

/// The indices of the scripted raids in FirstWeek::raiders.raids.
inline constexpr std::size_t FIRST_WEEK_SCOUT = 0;
inline constexpr std::size_t FIRST_WEEK_RAID = 1;
inline constexpr std::size_t FIRST_WEEK_COLONY_RAID = 2;

/// The bearing of the raiders' base from Hollin's centre at the start of the run, in Valen's frame,
/// counted from its x axis towards its y axis. The base is a distant moon of Hollin, retrograde
/// (D193), so it starts along Hollin's orbit, ahead of it, and turns back about 5 degrees in three
/// weeks. Straight out it would be 0.1 AU from Marrow, where B's colony is founded; here it is 0.78 AU
/// from Marrow, and off the lines from Cradle to Marrow and to Veil. A raid's flight to Cradle is
/// 1 d 23 h 56 at 1 g (measured), 3.1's 2 days. 3.1 gives the distance and not the bearing.
inline constexpr std::int32_t FIRST_WEEK_RAIDER_BASE_BEARING_DEGREES = 90;

/// The moment the scenario calls day _day at _hour:_minute. Day 1 is the day the run starts, and the
/// run starts at FIRST_WEEK_START_HOUR on it, so day 1 at 19:00 is sim time 0.
[[nodiscard]] constexpr CommonLogic::SimTime FirstWeekTime(std::int64_t _day, std::int64_t _hour, std::int64_t _minute = 0) noexcept
{
  return CommonLogic::SimTime::Start() + CommonLogic::SimDuration::Days(_day - 1) +
         CommonLogic::SimDuration::Hours(_hour - CommonLogic::FIRST_WEEK_START_HOUR) + CommonLogic::SimDuration::Minutes(_minute);
}

/// Where stage B starts in a run (D252): STAGE_B_FROM_DAYS after its start, day 8 at 19:00.
[[nodiscard]] constexpr CommonLogic::SimTime StageBStart() noexcept
{
  return CommonLogic::SimTime::Start() + CommonLogic::SimDuration::Days(CommonLogic::STAGE_B_FROM_DAYS);
}

/// The system the seat is told its run is in at _now, where the truth is in _truth (D248, ADR-063):
/// stage B's Valen is told as stage A's until stage B starts, so that Splint is on no map in A's week.
/// The two number their bodies alike, Splint after A's, so every body the seat knows keeps its id.
[[nodiscard]] constexpr CommonLogic::SystemKind SeatSystemAt(CommonLogic::SystemKind _truth, CommonLogic::SimTime _now) noexcept
{
  return _truth == CommonLogic::SystemKind::ValenWithSplint && _now < StageBStart() ? CommonLogic::SystemKind::Valen : _truth;
}

/// D122's scripted raids as a raid plan (section 14's vocabulary, S4.9's machinery): the scout,
/// leaving the base at 10:00 on day 3, and the raid of week 2, leaving at 10:00 on day 9, each at
/// 1 g to Cradle; and B's raid on the colony, leaving at 10:00 on day 24 at 1 g to Marrow (D213).
/// Its base lies RAIDER_BASE_FROM_HOLLIN_AU from Hollin's centre, at
/// FIRST_WEEK_RAIDER_BASE_BEARING_DEGREES. _system is Valen, which names Cradle.
[[nodiscard]] RaidPlan FirstWeekRaidPlan(const CommonLogic::StarSystem& _system, std::uint64_t _seed);

/// _plan applied to _universe, a universe of Valen, as the first week applies its own: the base a
/// retrograde moon of Hollin at the plan's placement (D193), and the plan's raids from it.
RaiderForces ApplyFirstWeekRaids(Universe& _universe, const RaidPlan& _plan);

/// Builds the first week's world in Valen at sim time 0, from the run's seed and stream: D94's start
/// on Cradle with Command's store full, Command's sensor and the seat there, the raiders hostile
/// with their base and D122's raids, and D120's stream, from the end of the first session, arising
/// at Marrow. A new run is made in stage B's Valen, with Splint, which the seat is told of only from
/// stage B (SeatSystemAt, ADR-063); a week that a loaded save replaces is made in the save's own
/// layout, so that the ids it names are the save's.
[[nodiscard]] FirstWeek MakeFirstWeek(std::uint64_t _seed, std::uint64_t _stream,
                                      std::int32_t _delayScaleHundredths = CommonLogic::LIGHT_DELAY_SCALE_HUNDREDTHS,
                                      CommonLogic::SystemKind _system = CommonLogic::SystemKind::ValenWithSplint);

/// A first week whose universe was lifted from stage A's save gains B's raid on the colony, which
/// A's build never planned (SB.2's rule, SB.10): it waits at the base as a new run's does, and its
/// id replaces raids[FIRST_WEEK_COLONY_RAID], which a fresh week names for its own universe. False,
/// and nothing added, when the raid has already left by the plan or cannot be flown.
bool CarryIntoStageB(FirstWeek& _week, std::uint64_t _seed);

/// When the first base's raids start, where they recur: RECURRING_RAID_FIRST_DAY at RECURRING_RAID_FIRST_HOUR.
[[nodiscard]] constexpr CommonLogic::SimTime FirstRecurringRaid() noexcept
{
  return FirstWeekTime(CommonLogic::RECURRING_RAID_FIRST_DAY, CommonLogic::RECURRING_RAID_FIRST_HOUR);
}

/// A first week whose universe was loaded from a save made before the raiders' bases were kept gains
/// them: its base stands, and raids as a new run's does (RAIDS_RECUR), with none of the raids missed; or, where
/// a strike has destroyed its guard already, the next base stands RAIDER_BASE_FOLLOWS_DAYS from now.
/// One whose bases were kept while they did not raid has them raid the same way (D435). False, and nothing
/// changed, when the universe keeps bases that raid as a new run's do.
bool CarryIntoLaterBases(FirstWeek& _week);

/// A first week whose universe was loaded from a save made before the sites of the missing radio were
/// kept gains them: the wreck at Cradle and the rack at Veil. Where the player has surveyed Veil already,
/// or has a settlement there, the signal is heard once, now, from Veil; no other history is made up. The
/// pad at Marrow is gained the same way, also by a save that has the other two and not this one, and so are
/// the door and the records of the old war, whose shelter only a system with Splint has. False,
/// and nothing changed, when the universe keeps them all already.
bool CarryIntoDiscoveries(FirstWeek& _week);

/// Gives a loaded week whose save is from before it the seat's chronicle, begun with what its view holds.
/// False when it keeps one. After CarryIntoDiscoveries, whose sites are saved before it.
bool CarryIntoChronicle(FirstWeek& _week);

} // namespace GameLogic
