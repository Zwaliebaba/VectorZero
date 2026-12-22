#pragma once

#include "Catalogue.h"
#include "Fight.h"
#include "GovernorPlan.h"
#include "GuardOrders.h"
#include "GovernorRequest.h"
#include "Ids.h"
#include "Module.h"
#include "OperationPlan.h"
#include "OutpostState.h"
#include "ResearchTree.h"
#include "ShipKind.h"
#include "Situation.h"
#include "SimTime.h"
#include "Temperament.h"
#include "Tuning.h"
#include "Vec2.h"

#include <cstdint>
#include <optional>

namespace NeuronCore
{
class SaveArchive;
}

namespace CommonLogic
{

/// What an order asks: the answers of section 13, an operation, and the plain orders of section 12.
/// The values are saved, so they are never renumbered.
enum class OrderKind : std::uint8_t
{
  AskForDetail = 0,      // a governor, or a force's commander, reports its forces and its stores
  SetStandingAnswer = 1, // a governor: the response becomes the region's standing answer to its situation
  SetAcceptedOdds = 2,   // a governor: the odds become the region's
  Answer = 3,            // a governor: the response answers the situation of the premise, if it still stands
  Operation = 4,         // a force's commander, or for a founding a governor: the operation (D40)
  HoldConvoy = 5,        // a governor: hold a convoy that leaves from the region in port, or let it go
  SendFreighter = 6,     // a governor: the region's spare freighter carries a load to a settlement
  BuildStrength = 7,     // a governor: a yard of the region builds a point of strength
  BuildSensor = 8,       // a governor: a sensor is built at a settlement of the region
  PointArray = 9,        // a governor: the region's array is pointed at a region for a day
  Build = 10,            // a governor: an outpost of the region queues the next level of a module (SA.5, ADR-034)
  CancelBuild = 11,      // a governor: an outpost of the region cancels the build of a module (D126)
  BuildShip = 12,        // a governor: an outpost's Shipyard of the region queues a ship (SA.3, ADR-034)
  CancelShip = 13,       // a governor: an outpost's Shipyard cancels the ship at a place in its queue (D126)
  SendShip = 14,         // a governor: a ship of the region's outpost flies to a body on an errand (SA.3)
  // The seat takes an opportunity (D120): decided at the seat, carried out by the region (ADR-033).
  TakeOpportunity = 15,
  // The seat declines an opportunity (D120): decided at the seat, with nothing to carry out.
  DeclineOpportunity = 16,
  StartResearch = 17,  // a governor: the empire's Lab, at home in the region, queues an item (ADR-031)
  CancelResearch = 18, // a governor: the Lab takes an item out of its queue, with D126's refund
  SetPlan = 19,        // a colony's governor: the plan it builds and keeps by (D101, D110, SB.5)
  SetSupplyRule = 20,  // a governor: the region's supply rule, the plan's keepDays and sendTo (D148, SB.4)
  AnswerRequest = 21,  // a colony's governor: the seat's answer to its request, which it marks answered (D114, SB.6)
  SendCargo = 22,      // a governor: a freighter of the region's base carries a cargo to a settlement of another region (SB.6)
  MoveWorks = 23,      // a governor: the home's Mine or Ice works on a site moves to a field of the ground (C-58, D384)
  MoveFoot = 24,       // a governor: the home's foot moves to a field of the ground, as a build (C-58, D384)
  SetRun = 25,         // a governor: the home's Mine or Ice works on a site is set on a run (C-59, D378)
  Prospect = 26,       // a governor: a look of the home's Array is spent on a field of its ground (C-60, D379)
  BuildParts = 27,     // a governor: the home's Shipyard queues a batch of parts (C-66, D389)
  SetGuardOrders = 28  // a governor: what the region's guard ships do by themselves (D433)
};

inline constexpr std::uint8_t ORDER_KIND_COUNT = 29;

/// Whether only a region's governor can be sent an order of _kind. An operation goes to the
/// commander of its force, and a founding to a governor, as does a strike a base's ships fly
/// together, whose base the order's outpost names; the draft checks which.
[[nodiscard]] constexpr bool IsForGovernors(OrderKind _kind) noexcept
{
  return _kind != OrderKind::AskForDetail && _kind != OrderKind::Operation;
}

/// How long after an order lands it is done. Every order is taken in hand as it lands; a yard and a
/// sensor take their building time to finish. An operation is done when it is taken in hand: its
/// own moments are its expectations.
[[nodiscard]] constexpr SimDuration CarryOutDuration(OrderKind _kind) noexcept
{
  switch (_kind)
  {
  case OrderKind::BuildStrength:
    return SimDuration::Days(BUILD_STRENGTH_DAYS);
  case OrderKind::BuildSensor:
    return SimDuration::Days(BUILD_SENSOR_DAYS);
  default:
    return SimDuration::Milliseconds(0);
  }
}

/// What the seat wants done, and by whom: a region's governor or a force's commander. The fields
/// after the recipient are read only by the kinds that need them.
struct OrderRequest
{
  OrderKind kind = OrderKind::AskForDetail;
  PlaceId recipient;
  Response response = Response::StandTo;     // SetStandingAnswer, Answer
  AcceptedOdds odds = DEFAULT_ACCEPTED_ODDS; // SetAcceptedOdds
  SituationSubject premise{};                // Answer: what it answers; it lapses without it (D41)
  OperationPlan operation{};                 // Operation
  BodyId site{};                             // BuildStrength, BuildSensor: where; SendFreighter: where it goes
  std::uint32_t convoy = 0;                  // HoldConvoy
  bool hold = true;                          // HoldConvoy: hold it, or let it go
  std::uint32_t pool = 0;                  // SendFreighter: the store it loads from; Build, Move*, Prospect: the field + 1; SetRun: the run
  PlaceId toward{};                        // PointArray: the region it is pointed at; the recipient's own for site's group (C-63)
  std::uint32_t outpost = 0;               // Build, CancelBuild, MoveWorks, MoveFoot, SetRun, Prospect, BuildParts: which outpost
  ModuleKind module = ModuleKind::Command; // Build, CancelBuild: which module
  std::int32_t outpostSite = NO_SITE;      // Build: the site a new module goes on (D85); MoveWorks, SetRun: the works' site
  ShipKind shipKind = ShipKind::Survey;    // BuildShip: the kind of ship
  std::uint32_t ship = 0;                  // SendShip: the ship, as its outpost's report names it
  std::uint32_t shipPlace = 0;             // CancelShip: its place in the Shipyard's queue
  ShipErrand errand = ShipErrand::Move;    // SendShip: what it does where it lands; site is where
  std::uint32_t opportunity = 0;           // TakeOpportunity, DeclineOpportunity: the stream's index of it
  ResearchItem research = ResearchItem::SettlerShip; // StartResearch, CancelResearch: the item
  Temperament temperament = Temperament::Steady;     // SendShip, a founding in another group: its governor's (D156)
  std::int32_t thrustMilliG = OWN_THRUST;            // SendShip: what it flies at, one of the drives' or its own (D425)
  GovernorPlan plan{};                               // SetPlan: the colony's new plan; SetSupplyRule: its rule
  std::uint32_t request = 0;                         // AnswerRequest: the universe's index of the request
  RequestAnswer answer = RequestAnswer::None;        // AnswerRequest: the seat's answer
  std::uint32_t cargoMaterialsTenths = 0;            // SendCargo: the materials it carries, in tenths
  std::uint32_t cargoPropellantTenths = 0;           // SendCargo: the propellant it carries, in tenths
  GuardOrders guards{};                              // SetGuardOrders: the region's new rule
};

/// An order as it was sent: a message that travels to its recipient, is acknowledged when it
/// lands, and is answered when it is done.
struct Order
{
  std::uint64_t id = 0;
  OrderKind kind = OrderKind::AskForDetail;
  SeatId seat;
  PlaceId recipient;
  SimTime sent;
  Response response = Response::StandTo;
  AcceptedOdds odds = DEFAULT_ACCEPTED_ODDS;
  SituationSubject premise{};
  OperationPlan operation{};
  BodyId site{};
  std::uint32_t convoy = 0;
  bool hold = true;
  std::uint32_t pool = 0;
  PlaceId toward{};
  std::uint32_t outpost = 0;
  ModuleKind module = ModuleKind::Command;
  std::int32_t outpostSite = NO_SITE;
  ShipKind shipKind = ShipKind::Survey;
  std::uint32_t ship = 0;
  std::uint32_t shipPlace = 0;
  ShipErrand errand = ShipErrand::Move;
  std::uint32_t opportunity = 0;
  // StartResearch, CancelResearch. On disk it takes the opportunity's place, which those kinds do
  // not use, so a format-12 save from before it reads unchanged (ADR-031, "research orders").
  ResearchItem research = ResearchItem::SettlerShip;
  // SendShip: the temperament of the governor a settler carries to found in another bound group
  // (D156). On disk it takes the opportunity's place too, which SendShip does not use (SB.3).
  Temperament temperament = Temperament::Steady;
  // SendShip: the thrust it flies at (IsSendThrust). On disk it takes the pool's place, which SendShip
  // does not use and wrote as 0, its own thrust, before the drives (D425).
  std::int32_t thrustMilliG = OWN_THRUST;
  // SetPlan: the colony's new plan (SB.5). On disk it takes the places SetPlan does not use, so no
  // byte moves: its project in the module's, the project's level in the site's, the rule's days in
  // the ship's place in a queue, where the surplus goes in the array's region, and the dial in the
  // opportunity's (ADR-056). SetSupplyRule reads only the rule's half, its days and where the
  // surplus goes, and is saved the same way (SB.4).
  GovernorPlan plan{};
  // AnswerRequest: the request it answers and the answer (SB.6). On disk the request takes the
  // opportunity's place and the answer the convoy's, which the kind does not use (ADR-059).
  std::uint32_t request = 0;
  RequestAnswer answer = RequestAnswer::None;
  // SendCargo: its cargo, in tenths, with the ship and the body (SB.6). On disk the materials take the
  // pool's place and the propellant the convoy's, which the kind does not use (ADR-060).
  std::uint32_t cargoMaterialsTenths = 0;
  std::uint32_t cargoPropellantTenths = 0;
  // SetGuardOrders: the rule (D433). On disk the guards it keeps, from 0 for none sent, take the pool's
  // place, and its escorts the ship's place in a queue, which the kind does not use.
  GuardOrders guards{};

  void Serialize(NeuronCore::SaveArchive& _archive);
};

/// Immutable positions from the seat's draft, not subsequent hidden recipient state.
struct OrderPath
{
  Vec2 sentFromMeters;
  Vec2 landsAtMeters;
  Vec2 confirmationAtMeters;
};

/// The four named moments of an order's path (MvpPlan 3.5): it lands; its acknowledgement reaches
/// the seat; it is done; the report that it is done reaches the seat.
struct OrderMoments
{
  SimTime lands;
  SimTime acknowledged;
  SimTime done;
  SimTime resultKnown;

  /// Worked out from where the seat believes a moving recipient is, rather than from where a body
  /// must be: the recipient may since have been given other orders.
  bool estimated = false;
  std::optional<OrderPath> path; // universe format 10: preserves the transmission origin across movement and reload

  void Serialize(NeuronCore::SaveArchive& _archive);
};

} // namespace CommonLogic
