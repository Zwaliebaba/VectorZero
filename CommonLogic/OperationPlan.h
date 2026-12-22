#pragma once

#include "Fight.h"
#include "Flight.h"
#include "Ids.h"
#include "Report.h"
#include "SimTime.h"
#include "StarSystem.h"
#include "Tuning.h"
#include "Units.h"

#include <algorithm>
#include <cstdint>
#include <functional>
#include <optional>
#include <vector>

namespace NeuronCore
{
class SaveArchive;
}

namespace CommonLogic
{

/// What an operation is for: section 12's list (D40). The values are saved, so they are never
/// renumbered.
enum class Aim : std::uint8_t
{
  Reinforce = 0,  // move a force to a settlement of its own empire, to stay or to return
  Strike = 1,     // go to a place and besiege it
  Scout = 2,      // pass a place without braking and look
  Found = 3,      // an outpost: a founding ship from the governor's settlement, and two days of building
  Escort = 4,     // leave with a convoy, on its profile
  MoveTheSeat = 5 // fly the force that carries the seat
};

inline constexpr std::uint8_t AIM_COUNT = 6;

/// The one end condition of an operation (D40). It answers to engagements, never to sightings.
/// The values are saved.
enum class EndCondition : std::uint8_t
{
  Stay = 0,
  ReturnByDate = 1,         // be back where it left by returnBy
  ReturnAfterEngagement = 2 // come back after its first engagement at its target
};

inline constexpr std::uint8_t END_CONDITION_COUNT = 3;

/// Whether _thrustMilliG is one of the three an operation may fly at.
[[nodiscard]] constexpr bool IsThrustChoice(std::int32_t _thrustMilliG) noexcept
{
  return std::ranges::find(OPERATION_THRUSTS_MILLI_G, _thrustMilliG) != OPERATION_THRUSTS_MILLI_G.end();
}

/// The top bit of a saved plan's aim: its ships follow its convoy. A plan without ships keeps the
/// bytes it always had.
inline constexpr std::uint8_t PLAN_SHIPS_FLAG = 0x80;

/// The next bit: its ships run dark (D434).
inline constexpr std::uint8_t PLAN_DARK_FLAG = 0x40;

/// How ships that run dark fly: at a guard ship's own thrust for DARK_BURN_EACH_END_HOURS at each end,
/// and with their drives off between.
[[nodiscard]] constexpr FlightProfile DarkProfile() noexcept
{
  return {MILLI_G_PER_G, SimDuration::Hours(DARK_BURN_EACH_END_HOURS)};
}

/// An operation as the seat sends it: every field a choice from a list (D40). The force is the
/// commander the order is sent to; a founding is sent to the governor who pays for it, and so is a
/// strike of a base's guard ships flying as one, to the governor of the base's region.
struct OperationPlan
{
  Aim aim = Aim::Reinforce;
  BodyId target; // where it goes; for an escort, where the convoy is bound
  std::int32_t thrustMilliG = MILLI_G_PER_G;
  EndCondition end = EndCondition::Stay;
  SimTime returnBy;                 // ReturnByDate
  std::optional<AcceptedOdds> odds; // its own; without, its region's (section 13)
  std::uint32_t convoy = 0;         // Escort: the convoy it leaves with

  /// Strike: the guard ships of one base that fly it as one, as the base's report names them,
  /// ascending and at most STRIKE_MOST_SHIPS; the order's outpost is the base. Empty for an operation
  /// of one force.
  std::vector<std::uint32_t> ships;

  bool runsDark = false; // Strike of a base's ships, at their own thrust: it flies DarkProfile (D434)

  /// How it flies; an escort flies as its convoy does instead.
  [[nodiscard]] constexpr FlightProfile Profile() const noexcept
  {
    return runsDark ? DarkProfile() : FlightProfile{thrustMilliG, std::nullopt};
  }

  /// Whether it may fly as it says: only a base's ships run dark, and only at their own thrust.
  [[nodiscard]] bool HasValidProfile() const noexcept
  {
    return !runsDark || (HasValidShips() && thrustMilliG == MILLI_G_PER_G);
  }

  /// Whether it is flown by a base's ships together, and so is sent to a governor.
  [[nodiscard]] bool FliesTogether() const noexcept
  {
    return !ships.empty();
  }

  /// Whether its ships are a list a strike can fly: some, no more than STRIKE_MOST_SHIPS, each named
  /// once, ascending.
  [[nodiscard]] bool HasValidShips() const noexcept
  {
    return aim == Aim::Strike && !ships.empty() && ships.size() <= STRIKE_MOST_SHIPS &&
           std::ranges::adjacent_find(ships, std::ranges::greater_equal{}) == ships.end();
  }

  /// Whether it comes back, and so is charged for both legs when it leaves (MvpPlan 3.3). A scout
  /// always comes back; a founding ship never does.
  [[nodiscard]] bool Returns() const noexcept
  {
    return aim == Aim::Scout || (aim != Aim::Found && end != EndCondition::Stay);
  }

  void Serialize(NeuronCore::SaveArchive& _archive);
};

/// The moments of an operation the seat expects word of: when it leaves, turns round, arrives and
/// acts, and when it is back (D40). The values are saved.
enum class OperationMoment : std::uint8_t
{
  Leaves = 0,
  TurnsRound = 1,
  Arrives = 2,
  Acts = 3, // a strike engages or besieges; a scout looks; a founding is built
  Returns = 4
};

inline constexpr std::uint8_t OPERATION_MOMENT_COUNT = 5;

/// What the forces of an operation met at one of its moments, as its commander reports it: the two
/// sides before and after, and who holds the field. A side that refused battle left without a fight.
struct BattleReport
{
  std::int32_t ownPoints = 0; // before
  std::int32_t ownLeft = 0;
  std::int32_t enemyPoints = 0; // before, as its commander counted them
  std::int32_t enemyLeft = 0;   // 0 when they were destroyed; otherwise they hold the field, or left it
  bool fought = false;          // neither side refused battle
  bool held = false;            // its own side holds the field
  // What it took back from raiders destroyed at their own base, in tenths: its ships bring it home.
  std::int64_t materialsTenths = 0;
  std::int64_t propellantTenths = 0;

  [[nodiscard]] bool HasLoot() const noexcept
  {
    return materialsTenths > 0 || propellantTenths > 0;
  }

  [[nodiscard]] friend bool operator==(const BattleReport&, const BattleReport&) noexcept = default;

  void Serialize(NeuronCore::SaveArchive& _archive);
};

/// One mark on the list of what is expected: the moment, when it is expected to happen there, and
/// when word of it is due here. It is filled when the word arrives (D40).
struct Expectation
{
  OperationMoment moment = OperationMoment::Leaves;
  SimTime at;
  SimTime due;
  std::optional<SimTime> heard; // when word of it reached the seat
  bool failed = false;          // the word was that it could not be done
  bool lost = false;            // no word came, and its region counts its forces lost
  std::optional<BattleReport> battle;

  /// The last two are carried by flags in the byte that says it failed, so a mark without them keeps
  /// its bytes.
  void Serialize(NeuronCore::SaveArchive& _archive);
};

/// What a commander reports of its operation at each of its moments. It travels at the speed of
/// light from where the commander is to the seat that sent the operation.
struct OperationReport
{
  std::uint64_t order = 0;
  OperationMoment moment = OperationMoment::Leaves;
  SimTime at;
  BodyId body;                      // where it is, or where it is going
  std::optional<ForceReport> force; // the force as it is after the moment; none for a founding ship
  bool fought = false;              // it met an enemy at this moment
  bool failed = false;              // it could not: no propellant, no convoy, the site taken, the ship lost
  std::vector<Identification> seen; // what a scout saw as it passed
  bool lost = false;                // sent by its region and not by its commander: word was due, and none came
  std::optional<BattleReport> battle;

  /// The last two are carried by flags in the byte that says it could not, as a mark's are.
  void Serialize(NeuronCore::SaveArchive& _archive);
};

/// What the seat is shown before it sends an operation (MvpPlan 3.10): the four moments of the
/// order, the marks it will expect, and the propellant it will cost.
struct OperationPreview
{
  std::vector<Expectation> expected;
  std::int64_t propellantTenths = 0;
  std::int64_t materialsTenths = 0; // a founding's price
};

/// When a flight turns round: the end of its first burn, rounded up to the millisecond.
[[nodiscard]] SimTime TurnsRoundAt(const Flight& _flight) noexcept;

/// When a scout that leaves _from at _departure at _thrustMilliG passes _target, burning all the
/// way: the first millisecond at which half its acceleration times the square of the time flown
/// reaches the distance between the two bodies then. Nothing for the same body at both ends.
[[nodiscard]] std::optional<SimTime> ScoutPassesAt(const StarSystem& _system, BodyId _from, BodyId _target, SimTime _departure,
                                                   std::int32_t _thrustMilliG);

/// The flight home from _from to _to that arrives by _returnBy, leaving as late as that allows and
/// never before _earliest: one that cannot be home by then leaves at _earliest. Nothing when no
/// such flight can be planned.
[[nodiscard]] std::optional<Flight> PlanReturn(const StarSystem& _system, BodyId _from, BodyId _to, SimTime _earliest, SimTime _returnBy,
                                               const FlightProfile& _profile);

/// What an operation's force of _strengthPoints is charged as it leaves on _outbound: both legs
/// for one that returns, each the price of the outbound one (MvpPlan 3.3).
[[nodiscard]] std::int64_t OperationChargeTenths(const Flight& _outbound, std::int32_t _strengthPoints, bool _returns) noexcept;

} // namespace CommonLogic
