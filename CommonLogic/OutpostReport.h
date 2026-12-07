#pragma once

#include "Ids.h"
#include "Module.h"
#include "OutpostState.h"
#include "Pool.h"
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

  [[nodiscard]] const StoreReport* Store(Resource _resource) const noexcept;

  void Serialize(NeuronCore::SaveArchive& _archive);

  [[nodiscard]] friend bool operator==(const OutpostReport&, const OutpostReport&) noexcept = default;
};

} // namespace CommonLogic
