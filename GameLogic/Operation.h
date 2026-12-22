#pragma once

#include "EventQueue.h"
#include "Ids.h"
#include "Order.h"
#include "OperationPlan.h"
#include "SimTime.h"
#include "StarSystem.h"
#include "Vec2.h"

#include <cstdint>
#include <optional>
#include <span>
#include <vector>

namespace NeuronCore
{
class SaveArchive;
}

namespace GameLogic
{

class Universe;
struct Clash;

/// Where an operation is in its life. The values are saved.
enum class OperationPhase : std::uint8_t
{
  Waiting = 0,   // taken in hand: its force is still on its way to where it leaves from, or waits for its convoy
  Outbound = 1,  // flying to its target
  There = 2,     // at its target: staying, waiting for its date or for an engagement, or building
  Away = 3,      // a scout, passing its target and coming back
  Returning = 4, // flying home
  Ended = 5      // nothing more will be done or reported
};

/// What an operation's own event does when it fires (event kind 21). The values are saved.
enum class OperationStep : std::uint8_t
{
  Leaves = 0,       // its force has reached where it leaves from
  TurnsRound = 1,   // the midpoint of its outbound flight
  ShipArrives = 2,  // a founding ship reaches the site
  Founded = 3,      // the outpost is built
  Passes = 4,       // a scout passes its target and looks
  ScoutBack = 5,    // a scout is back
  ReturnLeaves = 6, // the date to leave so as to be home by its date
  // Word of a strike's ships was due and none came: its region counts them lost, as they landed, while
  // they were there, or as they came home.
  SilentAtLanding = 7,
  SilentThere = 8,
  SilentAtHome = 9
};

inline constexpr std::uint8_t OPERATION_STEP_COUNT = 10;

/// An operation as its commander carries it out (D40, section 12, S4.6): one order, sent once,
/// carried through without hearing from the seat again. Its commander reports each of its moments
/// to the seat, from where it is, at the speed of light. Its end condition answers to engagements,
/// which World::Engage records, and never to a sighting.
///
/// A strike of a base's guard ships is one operation of several forces, each a ship of its plan,
/// sent to the governor of the base's region, who reports it: they leave on one flight, land at one
/// moment, fight as one side, and those that are left carry on together.
///
/// It works through the Universe that holds it, inside the Universe's events (ADR-005).
class Operation
{
public:
  Operation() = default;

  /// An operation that has just landed: its force leaves at once, or once it is where it can leave
  /// from. Nothing when it cannot be carried out, which its commander reports as lapsed.
  [[nodiscard]] static std::optional<Operation> Begin(Universe& _universe, const CommonLogic::Order& _order, std::uint32_t _index);

  /// What _seat would be shown of _request if it sent it now (MvpPlan 3.10): the marks it would
  /// expect, worked out from what the seat knows, and what it would cost. Nothing for an operation
  /// that cannot be sent as it stands.
  [[nodiscard]] static std::optional<CommonLogic::OperationPreview> Preview(const Universe& _universe, CommonLogic::SeatId _seat,
                                                                            const CommonLogic::OrderRequest& _request);

  [[nodiscard]] std::uint64_t OrderId() const noexcept
  {
    return m_order;
  }
  [[nodiscard]] const CommonLogic::OperationPlan& Plan() const noexcept
  {
    return m_plan;
  }
  [[nodiscard]] std::optional<CommonLogic::ForceId> Force() const noexcept
  {
    return m_force;
  }
  [[nodiscard]] CommonLogic::PlaceId Commander() const noexcept
  {
    return m_commander;
  }
  [[nodiscard]] OperationPhase Phase() const noexcept
  {
    return m_phase;
  }
  [[nodiscard]] bool Engaged() const noexcept
  {
    return m_engaged;
  }
  [[nodiscard]] std::optional<EventHandle> PendingStep() const noexcept
  {
    return m_step;
  }

  /// The forces that fly it and are alive: its force, or the ships of a strike flown together, in the
  /// order of the plan.
  [[nodiscard]] std::vector<CommonLogic::ForceId> Members(const Universe& _universe) const;

  /// Whether _force flies it, alive or not.
  [[nodiscard]] bool Flies(const Universe& _universe, CommonLogic::ForceId _force) const;

  /// Whether _force is a ship of a strike flown together whose leg that arrives at _arrival has
  /// already landed: the first of its ships to arrive met what was there for them all, so the others
  /// meet nothing again.
  [[nodiscard]] bool HasLanded(const Universe& _universe, CommonLogic::ForceId _force, CommonLogic::SimTime _arrival) const;

  /// _force, a ship of a strike flown together, is taken for another errand: it leaves the operation,
  /// which ends when it was the last.
  void Release(Universe& _universe, CommonLogic::ForceId _force);

  /// Its own event has come: _handle is the event's, so that a step that has been replaced does
  /// nothing.
  void Step(Universe& _universe, OperationStep _step, EventHandle _handle);

  /// Its force's flight that arrives at _arrival has arrived, and _engaged met an enemy there.
  void Arrived(Universe& _universe, CommonLogic::SimTime _arrival, std::span<const CommonLogic::ForceId> _engaged,
               std::span<const Clash> _clashes);

  /// _engaged met an enemy at a place: if its force is among them at its target, its end condition
  /// may answer. A strike flown together that was there already reports what it met.
  void Engagements(Universe& _universe, std::span<const CommonLogic::ForceId> _engaged, std::span<const Clash> _clashes);

  /// The convoy it escorts is leaving now: it leaves with it, or the operation fails.
  void ConvoyLeaves(Universe& _universe, bool _convoyLeft);

  /// Another operation has been given to its force: this one ends, its pending step canceled.
  void Supersede(Universe& _universe);

  void Serialize(NeuronCore::SaveArchive& _archive);

  /// What a loaded operation must satisfy beyond its bytes reading cleanly.
  [[nodiscard]] bool IsConsistent(const Universe& _universe) const;

private:
  /// A strike of a base's ships together that has just landed (Begin): every ship a guard ship of the
  /// order's outpost docked there, or the whole order lapses and the seat hears why.
  [[nodiscard]] static std::optional<Operation> BeginTogether(Universe& _universe, const CommonLogic::Order& _order, std::uint32_t _index);

  /// Leaves now from where its force is docked: it pays, sets out, and reports that it left.
  void Depart(Universe& _universe);

  /// Flies its force home from its target.
  void GoHome(Universe& _universe);

  /// Its commander reports _moment from _fromMeters to the seat.
  void Report(Universe& _universe, CommonLogic::OperationMoment _moment, CommonLogic::BodyId _body, CommonLogic::Vec2 _fromMeters,
              bool _fought, bool _failed, std::vector<CommonLogic::Identification> _seen = {},
              std::optional<CommonLogic::BattleReport> _battle = std::nullopt);

  /// What its forces met in _clashes, seen from their side; nothing when they met nobody.
  [[nodiscard]] std::optional<CommonLogic::BattleReport> BattleIn(const Universe& _universe, std::span<const Clash> _clashes) const;

  /// The last ship of a strike flown together is destroyed. It sends no word, and it ends; once word
  /// was due and STRIKE_SILENCE_MINUTES more have gone, its region tells the seat they are lost.
  void FallSilent(Universe& _universe, OperationStep _step);

  /// Tells the seat, from _fromMeters, where each ship of a strike flown together is and what is left of
  /// it, its own strength each. Nothing for an operation of one force, whose report says it.
  void TellShips(Universe& _universe, CommonLogic::Vec2 _fromMeters);

  /// The same with none left: what its region sends of ships it counts lost.
  void SendShips(Universe& _universe, CommonLogic::Vec2 _fromMeters);

  /// Reports that it could not go on, and ends.
  void Fail(Universe& _universe, CommonLogic::OperationMoment _moment, CommonLogic::BodyId _body, CommonLogic::Vec2 _fromMeters);

  /// Its force has been taken by the engine: it fell back, withdrew, or its governor sent it. A
  /// commander still alive says so, as word that it could not go on at _moment, from where it is
  /// and naming where it is bound; one destroyed says nothing. Then it ends.
  void TakenByTheEngine(Universe& _universe, CommonLogic::OperationMoment _moment);

  void End(Universe& _universe);
  void Schedule(Universe& _universe, CommonLogic::SimTime _time, OperationStep _step);

  /// How it flies: at its own thrust, or an escort at its convoy's.
  [[nodiscard]] CommonLogic::FlightProfile Profile(const Universe& _universe) const;

  /// The founding ship's flight, planned again from what is saved.
  [[nodiscard]] std::optional<CommonLogic::Flight> ShipFlight(const Universe& _universe) const;

  std::uint64_t m_order = 0;
  std::uint32_t m_index = 0; // its place among the Universe's operations, the subject of its events
  CommonLogic::SeatId m_seat;
  CommonLogic::PlaceId m_commander; // who reports: the force's commander, or the governor of a founding
  CommonLogic::OperationPlan m_plan;
  std::optional<CommonLogic::ForceId> m_force; // none for a founding ship, and for the ships of a strike flown together
  CommonLogic::BodyId m_origin;                // where it leaves from, and comes back to
  OperationPhase m_phase = OperationPhase::Waiting;
  CommonLogic::SimTime m_legDeparture; // when the leg it flies, or last flew, left
  CommonLogic::SimTime m_legArrival;   // when that leg arrives: a flight that arrives at another time is not its own
  bool m_engaged = false;              // its force has met an enemy at its target
  std::optional<EventHandle> m_step;   // its one pending event
};

} // namespace GameLogic
