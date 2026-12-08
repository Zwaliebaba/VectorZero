#pragma once

#include "EventQueue.h"
#include "Ids.h"
#include "ResearchTree.h"
#include "SimTime.h"

#include <array>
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

/// An item in the Lab's queue.
struct QueuedResearch
{
  CommonLogic::ResearchItem item = CommonLogic::ResearchItem::SettlerShip;

  /// When the Lab finishes it, which is when it started plus its time; nothing while it waits.
  std::optional<CommonLogic::SimTime> done;

  [[nodiscard]] friend bool operator==(const QueuedResearch&, const QueuedResearch&) noexcept = default;

  void Serialize(NeuronCore::SaveArchive& _archive);
};

/// One empire's research (D88, D89, D108, D109; SA.2, ADR-031): what it has researched, and the
/// Lab's queue, which runs one item at a time beside the build queue. Each item researched is an
/// unlock of the thing it names, and is asked of here by whatever that thing is.
///
/// It holds the rules that need nothing else. Where the Lab stands, what an item costs the home
/// region's stores, and the event that finishes an item are the Universe's.
class Research
{
public:
  Research() = default;
  explicit Research(CommonLogic::EmpireId _empire)
    : m_empire(_empire)
  {
  }

  [[nodiscard]] CommonLogic::EmpireId Empire() const noexcept
  {
    return m_empire;
  }

  /// Whether _item is researched: whether what it names is unlocked for the empire (D88).
  [[nodiscard]] bool IsResearched(CommonLogic::ResearchItem _item) const noexcept;
  [[nodiscard]] bool IsQueued(CommonLogic::ResearchItem _item) const noexcept;
  [[nodiscard]] std::int32_t ResearchedCount() const noexcept;

  /// Whether every item is researched: research has ended (D109).
  [[nodiscard]] bool IsTreeDone() const noexcept;

  [[nodiscard]] std::span<const QueuedResearch> Queue() const noexcept
  {
    return m_queue;
  }

  /// The items of the queue, the one under way first, as the shared rules read them.
  [[nodiscard]] std::vector<CommonLogic::ResearchItem> QueuedItems() const;

  /// What it has researched, one flag for each item.
  [[nodiscard]] const CommonLogic::ResearchedItems& Researched() const noexcept
  {
    return m_researched;
  }

  /// Why _item may not be queued now, with the Lab at _labLevel and leaving its cost aside; nothing
  /// when it may.
  [[nodiscard]] std::optional<CommonLogic::ResearchRefusal> RefusalFor(CommonLogic::ResearchItem _item, std::int32_t _labLevel) const;

  /// Queues _item, which RefusalFor must allow, after every item already queued. There is no urgent
  /// item: with two slots, nothing that waits could be passed (ADR-031).
  void Enqueue(CommonLogic::ResearchItem _item);

  /// Marks _item researched without the Lab, as a scenario's start or a test gives it. False,
  /// changing nothing, for an item already researched or queued, or one whose earlier item in its
  /// branch is not researched.
  bool AddResearched(CommonLogic::ResearchItem _item);

  /// Starts the first item that waits, when none is under way, and schedules its completion as an
  /// event for the empire.
  void StartNext(CommonLogic::SimTime _now, EventQueue& _queue);

  /// The item under way is done at _now: it is researched, and leaves the queue. False, changing
  /// nothing, when _item is not the one under way or is not done then.
  bool Finish(CommonLogic::ResearchItem _item, CommonLogic::SimTime _now);

  /// Takes _by off the item under way (a survey find, D120): it is done _by sooner, and at _now at
  /// the soonest, and its completion is scheduled then. What is left of _by past _now is lost. The
  /// caller cancels the completion it had. False, changing nothing, when nothing is under way or _by
  /// is not positive.
  bool Hasten(CommonLogic::SimDuration _by, CommonLogic::SimTime _now, EventQueue& _queue);

  /// Why _item may not be taken out of the queue; nothing when it may.
  [[nodiscard]] std::optional<CommonLogic::ResearchCancelRefusal> CancelRefusalFor(CommonLogic::ResearchItem _item) const;

  /// Takes _item out of the queue, which CancelRefusalFor must allow. What was taken out, under way
  /// or waiting. The caller cancels its completion and starts what waits.
  QueuedResearch Cancel(CommonLogic::ResearchItem _item);

  void Serialize(NeuronCore::SaveArchive& _archive);

  /// Whether the research keeps its own rules at _now: an item before another in its branch is
  /// researched first, the queue holds at most RESEARCH_QUEUE_SLOTS items, none twice and none
  /// researched, each after the item before it in its branch, and only its first under way, which it
  /// is whenever an item is queued, and not due before _now.
  [[nodiscard]] bool IsConsistent(CommonLogic::SimTime _now) const;

  [[nodiscard]] friend bool operator==(const Research&, const Research&) noexcept = default;

private:
  CommonLogic::EmpireId m_empire;
  CommonLogic::ResearchedItems m_researched{};
  std::vector<QueuedResearch> m_queue; // the item under way first, then those that wait, in order
};

} // namespace GameLogic
