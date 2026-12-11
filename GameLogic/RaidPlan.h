#pragma once

#include "Fight.h"
#include "Flight.h"
#include "Ids.h"
#include "RulersDesk.h"
#include "SimTime.h"
#include "StarSystem.h"

#include <cstdint>
#include <optional>
#include <string>
#include <vector>

namespace GameLogic
{

/// How a raid flies, in the words of a raid-plan file (section 14). The values are never renumbered.
enum class RaidBehavior : std::uint8_t
{
  Burn = 0,  // burns hard, above the low-burn ceiling, all the way
  Low = 1,   // burns low, at or under the ceiling, all the way
  Coast = 2, // burns for COAST_BURN_EACH_END_MINUTES, coasts dark, and brakes as long
  Convoy = 3 // burns all the way, to an end of a convoy's flight before the convoy is there
};

/// Where the raiders' base lies at the start of the run, seen from Vesper Works, and its guard. The
/// base is a body of its own on a circular orbit round Arden through that point (section 14).
struct RaiderBasePlacement
{
  std::int32_t distanceMilliAu = 0; // from Vesper Works, in thousandths of an AU
  std::int32_t bearingDegrees = 0;  // in Arden's frame, counted from its x axis towards its y axis
  std::int32_t guardPoints = 0;
};

/// One line of a raid plan: a force that leaves the base at its start and flies to its target.
struct Raid
{
  CommonLogic::SimTime start; // when it leaves the base, to the minute; before the run, it is on its way
  std::int32_t strengthPoints = 0;
  CommonLogic::BodyId target;
  RaidBehavior behavior = RaidBehavior::Burn;
  std::int32_t thrustMilliG = 0;
  CommonLogic::AcceptedOdds odds = CommonLogic::DEFAULT_ACCEPTED_ODDS;
};

/// What a raid-plan file holds (section 14): the run's seed, the base, and the raids in the order
/// they leave.
struct RaidPlan
{
  std::uint64_t seed = 0;
  RaiderBasePlacement base;
  std::vector<Raid> raids;
};

/// What applying a plan added to the desk.
struct RaiderForces
{
  CommonLogic::BodyId base;
  CommonLogic::PlaceId region;
  CommonLogic::SensorId sensor;
  CommonLogic::ForceId guard;
  std::vector<CommonLogic::ForceId> raids; // in the order of the plan's lines
};

/// The generator's own stream of the run's seed, apart from the stream the run's dice use.
inline constexpr std::uint64_t RAID_PLAN_STREAM = 14;

/// The stream of the run's seed that says whether its convoys are due, apart from the plan's own,
/// so that a fortnight with its convoys draws the plan it drew before the draw existed.
inline constexpr std::uint64_t CONVOY_DRAW_STREAM = 15;

/// Whether section 12's convoys are due in the fortnight generated from _seed: false in
/// NO_CONVOY_FORTNIGHT_PERCENT of seeds (the owner's decision of 5 December 2026, ADR-011). It is
/// drawn before the plan, which reads the convoys already sailed.
[[nodiscard]] bool ConvoysDue(std::uint64_t _seed);

/// A plan of RAID_PLAN_DAYS for the Ruler's Desk, drawn from _seed alone by the run's PCG32
/// (section 14, S4.9). One raid arrives in each slot of RAID_SLOT_DAYS. It reads _desk for its
/// geography, the player's settlements, which are the targets, and the convoys and routes already
/// sailed, which a raid on a convoy is timed to. Each raid is planned back from its arrival, on its
/// own date, so a raid that needs longer than the time before its slot leaves before the run.
[[nodiscard]] RaidPlan GenerateRaidPlan(const RulersDesk& _desk, std::uint64_t _seed);

/// The flight profile a raid flies.
[[nodiscard]] CommonLogic::FlightProfile ProfileOf(const Raid& _raid) noexcept;

/// The orbit the base keeps: circular round Arden, through where _placement puts it at the start.
[[nodiscard]] CommonLogic::Orbit BaseOrbit(const CommonLogic::StarSystem& _system, const RaiderBasePlacement& _placement);

/// The orbit a base keeps round a star of _gravitationalParameter: circular, through where
/// _placement puts it at the start, counted from _anchorMeters rather than from Vesper Works.
[[nodiscard]] CommonLogic::Orbit BaseOrbit(const RaiderBasePlacement& _placement, CommonLogic::Vec2 _anchorMeters,
                                           double _gravitationalParameterCubicMetersPerSecondSquared);

/// Puts _plan into _desk, which must not have a base yet: the base as a body of its own, with a
/// region of the raiders, a sensor of Pale Harbor's class and its guard docked there; and each raid
/// as a raider force whose home is the base, flying from the base at its start on its profile,
/// with its own accepted odds. A raid waits docked at the base until it leaves. Throws when a
/// raid's flight cannot be flown.
RaiderForces ApplyRaidPlan(RulersDesk& _desk, const RaidPlan& _plan);

/// The same for any universe whose player and raiders are PLAYER_EMPIRE and RAIDER_EMPIRE: the base
/// on _baseOrbit, round the star or round _baseParent, and the plan's raids from it. How the Valen
/// scenario applies its scripted raids (SA.4, ADR-033), with the base a moon of Hollin (D193).
RaiderForces ApplyRaidPlan(Universe& _universe, const RaidPlan& _plan, const CommonLogic::Orbit& _baseOrbit,
                           std::optional<CommonLogic::GroupId> _baseParent = std::nullopt);

/// _raid as a raider force in _universe whose home is _base: docked there until it leaves at its
/// start, then flying to its target on its profile, with its own accepted odds. Nothing, when its
/// flight cannot be flown.
std::optional<CommonLogic::ForceId> FlyRaid(Universe& _universe, CommonLogic::BodyId _base, const Raid& _raid);

/// _plan as the text of a raid-plan file (ADR-014): a seed line, a base line, and a line for each
/// raid. Bodies are named as _system names them.
[[nodiscard]] std::string FormatRaidPlan(const RaidPlan& _plan, const CommonLogic::StarSystem& _system);

} // namespace GameLogic
