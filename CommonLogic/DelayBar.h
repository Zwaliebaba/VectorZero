#pragma once

#include "Ledger.h"
#include "SimTime.h"

#include <cstdint>
#include <optional>
#include <vector>

namespace CommonLogic
{

// The delay bar of Interface.md 5.5 and 13.5: the two clocks of D49 drawn as a small space-time
// diagram, a lane for "there" and one for "here". This is its model: which marks it has, in which
// lane, at which moments, and where its horizon is. It draws no mark the ledger does not compute.

/// The bar's horizon: at least an hour, at most three days, from now.
inline constexpr SimDuration DELAY_BAR_SHORTEST = SimDuration::Hours(1);
inline constexpr SimDuration DELAY_BAR_LONGEST = SimDuration::Days(3);

enum class DelayLane : std::uint8_t
{
  There,
  Here,
  Both // now
};

enum class DelayMarkKind : std::uint8_t
{
  Now,
  OrderArrives,      // there: an order sent now arrives (the ledger's lands)
  ResultHeard,       // here: its result is known
  StandingOrdersAct, // there, with when it is heard here
  CouldArrive,       // there: the earliest the contact can arrive, with when it is heard here
  DecideBy,          // here: on a "Needs you" card
  ChangeBy,          // here: on a "Yours to change" card
  CanFall            // there: the earliest the place can fall, usually beyond the horizon
};

struct DelayMark
{
  DelayMarkKind kind = DelayMarkKind::Now;
  DelayLane lane = DelayLane::Both;
  std::optional<SimTime> there; // the moment there, for a mark in the there-lane
  SimTime here;                 // when it is, or is heard, here
  bool earliest = false;        // "from": the soonest it can be
  bool known = false;           // the seat has heard it
  bool offScale = false;        // beyond the horizon: an arrow at the right edge with its time
};

struct DelayBar
{
  SimTime now;
  SimTime horizon;
  std::vector<DelayMark> marks; // in the order of DelayMarkKind, a kind at most once

  /// Where _time falls between now and the horizon: 0 at now, 1 at the horizon, more beyond it.
  [[nodiscard]] double FractionOf(SimTime _time) const noexcept;
};

/// The delay bar of _ledger at _now. _decideBy is the card's decide by or, when _changeBy, its change
/// by. The horizon holds every mark but the earliest fall, within DELAY_BAR_SHORTEST and
/// DELAY_BAR_LONGEST of now; a mark beyond it is off scale.
[[nodiscard]] DelayBar DelayBarModel(const Ledger& _ledger, SimTime _now, std::optional<SimTime> _decideBy, bool _changeBy);

} // namespace CommonLogic
