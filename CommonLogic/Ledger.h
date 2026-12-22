#pragma once

#include "Catalogue.h"
#include "Flight.h"
#include "Ids.h"
#include "Order.h"
#include "PlaceView.h"
#include "ResponseBudget.h"
#include "Sensing.h"
#include "SimTime.h"
#include "Situation.h"
#include "StarSystem.h"
#include "Tuning.h"
#include "Vec2.h"

#include <cstddef>
#include <cstdint>
#include <optional>
#include <vector>

namespace CommonLogic
{

/// Where the seat is, as it knows itself (D5): docked at a body, or aboard a ship on its flight.
struct SeatLocation
{
  BodyId body; // where it is docked; with a flight, where the flight left from
  std::optional<Flight> flight;

  [[nodiscard]] Vec2 PositionAt(const StarSystem& _system, double _timeSeconds) const;
};

/// The light between the seat and a region's governor, which every report from the region and every
/// order to it crosses. The governor is at a body, so where it is follows from the system alone.
struct SeatLink
{
  SeatLocation seat;
  BodyId governor;
  std::int32_t delayScaleHundredths = LIGHT_DELAY_SCALE_HUNDREDTHS;

  /// When an order the seat sends at _sent lands at the governor.
  [[nodiscard]] SimTime Lands(const StarSystem& _system, SimTime _sent) const;

  /// The latest the seat can send an order that lands at the governor by _landBy.
  [[nodiscard]] SimTime LeaveBy(const StarSystem& _system, SimTime _landBy) const;

  /// When word of what happened at _where at _at reaches the seat, passed on at once by the
  /// governor: across its group to the governor, then to the seat (D51).
  [[nodiscard]] SimTime Heard(const StarSystem& _system, BodyId _where, SimTime _at) const;

  /// The four moments of an answer the seat sends the governor at _sent, worked out as
  /// Universe::Draft works them out for an order to a region.
  [[nodiscard]] OrderMoments Answer(const StarSystem& _system, SimTime _sent) const;
};

/// What a row of the ledger is about (MvpPlan 3.5). The values are in the order a row is placed in
/// when two fall at the same moment.
enum class LedgerEvent : std::uint8_t
{
  Opened,          // the situation was raised: for an inbound contact, contacts sighted
  Answered,        // doctrine, or an order, answered it; not yet heard, doctrine answers it at act-by
  Ended,           // it ended before it was answered
  Arrived,         // the contact can have arrived at the settlement, or has, and its siege clock starts
  AssaultAnswered, // doctrine answers the assault, an hour into the siege
  OrderLands,      // an order sent now lands
  ResultKnown,     // the earliest its result can be known
  Falls            // the earliest the settlement can fall, or be plundered, and be heard to; or it did
};

/// The fourth column of a row: whether the seat has heard it.
enum class LedgerMark : std::uint8_t
{
  Known,       // the seat has heard it
  NotYetHeard, // it can have happened there, and word of it is not here yet
  Ahead,       // it cannot have happened yet, even there
  NoSiegeHeard // doctrine's answer waits on a siege that could have begun, and none has been heard: watch
};

/// One row of "there" and "here".
struct LedgerRow
{
  LedgerEvent event = LedgerEvent::Opened;

  /// When it happened where it happens, or the soonest it can. None for the result of an order,
  /// which is known only here.
  std::optional<SimTime> there;

  /// When word of it reaches the seat, or can first. For an order sent now, when it is sent.
  SimTime here;

  /// "From": the soonest it can be, not when it was.
  bool earliest = false;

  LedgerMark mark = LedgerMark::Ahead;

  /// For what an order changes (an answer, the assault's answer, a fall): the latest an order can
  /// leave the seat and land at the governor by then. Earlier than now, it is too late.
  std::optional<SimTime> leaveBy;

  /// Answered: what was applied, and whether by the seat's order.
  std::optional<Response> response;
  bool byOrder = false;

  /// Opened, for a contact, when the seat holds the reading the governor raised it from: how far
  /// from the settlement it was seen, and whether its drive was lit.
  std::optional<double> rangeMeters;
  std::optional<Brightness> brightness;
};

/// How one distant report is read (MvpPlan 3.5): its rows of "there" and "here", then what an
/// answer sent now would still reach and what it would not.
struct Ledger
{
  PlaceId region;
  std::uint32_t situation = 0;

  /// In the order of their moments there, with an order sent now placed where it lands and its
  /// result right after it.
  std::vector<LedgerRow> rows;

  /// The four moments of an answer sent now.
  OrderMoments order;

  /// The first row an answer sent now still lands before: "still in reach". None: too late.
  std::optional<std::size_t> reaches;

  /// How long before the row it reaches the answer lands: "14 h 28 min before it can fall".
  [[nodiscard]] std::optional<SimDuration> Margin() const;
};

/// What a ledger is read against, besides the seat's view.
struct LedgerInputs
{
  SimTime now;
  SeatLink link; // to the governor of the report's region

  /// The kind of the settlement a situation of the first three kinds is about, which sets its clock.
  SettlementKind settlementKind = SettlementKind::Outpost;
};

/// Whether a situation of _kind is about a settlement, whose body its subject names.
[[nodiscard]] constexpr bool IsAboutSettlement(SituationKind _kind) noexcept
{
  return _kind == SituationKind::UnknownContactInbound || _kind == SituationKind::SettlementUnderAssault ||
         _kind == SituationKind::SettlementThreatened;
}

/// When the contact behind a situation about a settlement can first have arrived there, or did.
struct ArrivalBound
{
  SimTime at;
  bool known = false; // the seat has heard the settlement's siege clock start
};

/// The arrival the seat can work out for _situation, a situation about a settlement:
/// - the start of its siege, when it has heard of one and the situation names no contact or names
///   the besieger: a siege counts as a contact's arrival only if the contact is among the forces
///   the settlement last reported there (the owner's decision of 5 December 2026);
/// - otherwise, for a situation that names its contact, the earliest that contact can arrive from
///   its track, when the seat holds one;
/// - otherwise, for one that names none, the earliest arrival of the open "unknown contact inbound"
///   situations about the same settlement, which are the threat it stands for;
/// - otherwise the moment the situation opened plus the settlement's shortest warning of a dark
///   approach against the view's cover, which is the soonest any contact first seen then can arrive.
[[nodiscard]] ArrivalBound ArrivalBoundOf(const PlaceView& _view, const Situation& _situation, const StarSystem& _system);

/// The same as a player is told it (D428): a contact on its way by its EarliestLanding.
[[nodiscard]] ArrivalBound ArrivalToldOf(const PlaceView& _view, const Situation& _situation, const StarSystem& _system);

/// When doctrine can first answer _situation, a situation about a settlement whose governor has not
/// yet given it an act-by, if its contact can first arrive at _arrival: for an unknown contact
/// inbound, INBOUND_ACT_BY_HOURS before that, or when it opened if that is later (MvpPlan 3.11);
/// for the others, the arrival itself, which starts the clock they wait on.
[[nodiscard]] SimTime EstimatedActBy(const Situation& _situation, SimTime _arrival) noexcept;

/// Whether _situation, open, unanswered and about a settlement, waits on a siege clock that its
/// contact could have started, as _arrival bounds it, and that the seat has not heard start though
/// word of it could have reached the seat over _link by _now: the governor has given it no act-by,
/// and it is not an unknown contact inbound, whose act-by comes before the arrival. Standing orders
/// hold; the desk files it "Watch: no siege heard", and the ledger's row for doctrine's answer
/// reads the same (the owner's decisions of 5 December 2026). Before word could have come, the row
/// is not yet heard, as any other bound in the past.
[[nodiscard]] bool NoSiegeHeard(const Situation& _situation, const ArrivalBound& _arrival, const SeatLink& _link, const StarSystem& _system,
                                SimTime _now);

/// The ledger of the situation _reading reports, from the seat's _view and nothing else.
[[nodiscard]] Ledger ReadLedger(const PlaceView& _view, const SituationReading& _reading, const StarSystem& _system,
                                const LedgerInputs& _inputs);

} // namespace CommonLogic
