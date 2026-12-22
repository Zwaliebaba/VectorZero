#pragma once

#include "Ids.h"
#include "Module.h"
#include "OutpostState.h"
#include "Pool.h"
#include "ShipKind.h"
#include "SimTime.h"
#include "StarSystem.h"

#include <cstdint>
#include <optional>
#include <vector>

namespace NeuronCore
{
class SaveArchive;
}

namespace CommonLogic
{

/// One build of an outpost's queue as its report gives it: what it builds, when its crew finishes it
/// if it is under way, when it finishes if nothing more is added, and what canceling it now would
/// give back (D126). The server works out the last two, so the client computes no schedule (ADR-034).
struct QueuedBuildReport
{
  ModuleKind kind = ModuleKind::Command;
  std::int32_t level = 0;
  std::optional<SimTime> done; // under way: when its crew finishes it
  SimTime finishes;
  ModuleCost refund;
  // A works beyond the first of its kind: its site, carried behind a flag in the kind's byte (ADR-065's
  // way), so that every other build is written as it always was. NO_SITE for any other build, which
  // is of the module that stands on its kind's site (D392).
  std::int32_t site = NO_SITE;

  void Serialize(NeuronCore::SaveArchive& _archive);

  [[nodiscard]] friend bool operator==(const QueuedBuildReport&, const QueuedBuildReport&) noexcept = default;
};

/// One store of the outpost's region as the report gives it, in tenths.
struct StoreReport
{
  Resource resource = Resource::Materials;
  std::int64_t amountTenths = 0;
  std::int64_t limitTenths = 0;
  std::int64_t reserveTenths = 0;
  std::int64_t ratePerDayTenths = 0;
  bool full = false; // at its limit: what its region makes of it now is lost (D127)

  void Serialize(NeuronCore::SaveArchive& _archive);

  [[nodiscard]] friend bool operator==(const StoreReport&, const StoreReport&) noexcept = default;
};

/// One ship of the Shipyard's queue as the report gives it (SA.3, ADR-034): its kind, when it is done
/// if it is under way, when it is done if nothing more is ordered, and what canceling it now would
/// give back (D126). Its place in the queue is its index in the report's list.
struct QueuedShipReport
{
  ShipKind kind = ShipKind::Survey; // a ship's; Survey for a batch
  std::optional<SimTime> done;      // under way: when the Shipyard finishes it
  SimTime finishes;
  ModuleCost refund;
  std::int32_t parts = 0; // a batch of parts, when more than none (D389; C-66)

  void Serialize(NeuronCore::SaveArchive& _archive);

  [[nodiscard]] friend bool operator==(const QueuedShipReport&, const QueuedShipReport&) noexcept = default;
};

/// Where one of the base's ships is, as the report gives it. The values are saved, so they are never
/// renumbered.
enum class ShipStatus : std::uint8_t
{
  Docked = 0,     // at its body
  Flying = 1,     // on its flight, to `to`, landing at `lands`
  Founding = 2,   // a settler founding a settlement at its body until `foundingDone`
  Inspecting = 3, // a survey ship inspecting the site at its body until `ends`
  Watching = 4    // a buoy watching its body until `ends`; it holds no berth (D432)
};

inline constexpr std::uint8_t SHIP_STATUS_COUNT = 5;
// The status byte's top bit, saved: a ship's departure time follows its report (ADR-065).
inline constexpr std::uint8_t SHIP_DEPARTS_FLAG = 0x80;
// A queued build's kind byte's top bit: its site follows, for a works beyond the first of its kind;
// and a bit of the report's at-home byte: the works beyond the first follow the state (D392).
inline constexpr std::uint8_t BUILD_SITE_FLAG = 0x80;
inline constexpr std::uint8_t EXTRA_WORKS_FLAG = 0x02;
// A bit of the at-home byte: the ground below the home station follows the state (C-58, ADR-086).
inline constexpr std::uint8_t GROUND_FLAG = 0x04;
// A bit of the at-home byte: the parts the home holds follow the state, when it holds any (C-66).
inline constexpr std::uint8_t PARTS_FLAG = 0x08;
// A queued ship's kind byte's top bit: the entry is a batch of parts, whose count follows (C-66).
inline constexpr std::uint8_t PARTS_BATCH_FLAG = 0x80;

/// One ship whose berth the outpost holds (D97), as the report gives it (SA.3, ADR-034): the
/// universe's index for it, which a SendShip order names, its kind and where it is.
struct ShipReport
{
  std::uint32_t ship = 0;
  ShipKind kind = ShipKind::Survey;
  ShipStatus status = ShipStatus::Docked;
  BodyId body;                 // docked or founding there; flying, where its flight left from
  BodyId to;                   // flying: where it lands
  std::optional<SimTime> ends; // flying: when it lands; founding: when the founding is done; inspecting: when it is docked again
  ShipErrand errand = ShipErrand::Move;
  // Flying: when it left, so that the seat can plan its flight again and draw it on the way (SB.8,
  // D251). Carried by a flag in the status byte, so a report without it keeps stage A's bytes
  // (ADR-065).
  std::optional<SimTime> departs;

  void Serialize(NeuronCore::SaveArchive& _archive);

  [[nodiscard]] friend bool operator==(const ShipReport&, const ShipReport&) noexcept = default;
};

/// What an outpost tells its empire's seats whenever it changes (SA.5, ADR-034): a build queued,
/// begun, finished or canceled, or one of its stores filling or no longer full. It carries the
/// outpost as the rules of its builds read it, so that the client asks them the same questions the
/// server will (CommonLogic::RefusalFor), and what its base view draws. At home it crosses no light
/// delay, so the seat there holds it live; elsewhere it ages as any report does (D81).
struct OutpostReport
{
  std::uint32_t outpost = 0;
  BodyId body;
  PlaceId region;
  SimTime asOf;
  OutpostState state;
  std::vector<QueuedBuildReport> queue; // in the queue's order: those under way first
  std::vector<StoreReport> stores;      // materials, then propellant, where the region has them
  std::vector<QueuedShipReport> ships;  // the Shipyard's queue, the one under way first (SA.3)
  std::vector<ShipReport> fleet;        // the ships whose berths it holds, in the order they were built

  [[nodiscard]] const StoreReport* Store(Resource _resource) const noexcept;

  void Serialize(NeuronCore::SaveArchive& _archive);

  [[nodiscard]] friend bool operator==(const OutpostReport&, const OutpostReport&) noexcept = default;
};

} // namespace CommonLogic
