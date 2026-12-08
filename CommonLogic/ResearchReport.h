#pragma once

#include "Ids.h"
#include "Module.h"
#include "ResearchTree.h"
#include "SimTime.h"

#include <cstdint>
#include <optional>
#include <vector>

namespace NeuronCore
{
class SaveArchive;
}

namespace CommonLogic
{

/// One item of the Lab's queue as the research report gives it: what it is, when the Lab finishes it
/// if it is under way, when it finishes if nothing more is queued, and what cancelling it now would
/// give back (D126). The server works out the last two, so the client computes no schedule (ADR-034).
struct QueuedResearchReport
{
  ResearchItem item = ResearchItem::SettlerShip;
  std::optional<SimTime> done; // under way: when the Lab finishes it
  SimTime finishes;
  ModuleCost refund;

  void Serialize(NeuronCore::SaveArchive& _archive);

  [[nodiscard]] friend bool operator==(const QueuedResearchReport&, const QueuedResearchReport&) noexcept = default;
};

/// What an empire's research tells its seats whenever it changes (ADR-031, "research orders"): an
/// item queued, begun, finished, hastened or cancelled. It is sent from the home region, where the
/// Lab stands (D89), so the seat at home holds it live. With the home outpost's report, which carries
/// the Lab's level and the stores, it is everything the client asks CommonLogic::ResearchRefusalFor
/// with, as the server will.
struct ResearchReport
{
  EmpireId empire;
  std::uint32_t outpost = 0; // the home outpost, whose Lab it is
  SimTime asOf;
  ResearchedItems researched{};
  std::vector<QueuedResearchReport> queue; // the item under way first, then the one that waits

  /// The items of the queue, in its order, as the shared rules read them.
  [[nodiscard]] std::vector<ResearchItem> QueuedItems() const;

  void Serialize(NeuronCore::SaveArchive& _archive);

  [[nodiscard]] friend bool operator==(const ResearchReport&, const ResearchReport&) noexcept = default;
};

} // namespace CommonLogic
