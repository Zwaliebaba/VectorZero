#pragma once

#include "EventQueue.h"
#include "Module.h"
#include "OutpostState.h"
#include "Settlement.h"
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

/// The levels and sites of an outpost's modules, and the rules that read them, are CommonLogic's
/// (OutpostState.h), so that the client asks the same rules (ADR-034).
using CommonLogic::ModuleLevels;
using CommonLogic::ModuleSites;
using CommonLogic::NO_SITE;

/// A build in an outpost's queue: the next level of one of its modules.
struct QueuedBuild
{
  CommonLogic::ModuleKind kind = CommonLogic::ModuleKind::Command;
  std::int32_t level = 0;

  /// When its crew finishes it, which is when it started plus its build time; nothing while it
  /// waits for a crew.
  std::optional<CommonLogic::SimTime> done;

  [[nodiscard]] friend bool operator==(const QueuedBuild&, const QueuedBuild&) noexcept = default;

  void Serialize(NeuronCore::SaveArchive& _archive);
};

/// An outpost: the buildings of a settlement, which the design also calls its base (D85, D94 to
/// D98; SA.1, ADR-029). It has build sites, a module of each kind it has built on a site of its
/// own, growing a level at a time, and a build queue. ("Base" is not a name a type may have here:
/// AGENTS.md R2.)
///
/// The outpost holds its levels and its queue, and the rules that need only them. What a build
/// costs, and what a finished level changes in the region's stores, is the Universe's, which holds
/// the pools (D21, D45).
class Outpost
{
public:
  struct Desc
  {
    SettlementId settlement;

    /// A smaller body has fewer sites at every Command level than Cradle, and its Command stops
    /// lower (SMALL_BODY_FEWER_SITES, SMALL_BODY_COMMAND_HIGHEST_LEVEL).
    std::int32_t fewerSites = 0;
    std::int32_t commandHighestLevel = CommonLogic::HighestLevel(CommonLogic::ModuleKind::Command);

    /// The modules as the outpost starts. Command stands at level 1 at least.
    ModuleLevels levels{};

    /// The site each module that stands is on. Nothing puts them on sites 0, 1, 2 and on, in the
    /// order of ModuleKind, so that Command is on site 0; Defences go on none (D131).
    std::optional<ModuleSites> sites = std::nullopt;
  };

  Outpost() = default;
  explicit Outpost(const Desc& _desc);

  [[nodiscard]] SettlementId SettlementOf() const noexcept
  {
    return m_settlement;
  }
  [[nodiscard]] std::int32_t FewerSites() const noexcept
  {
    return m_fewerSites;
  }
  [[nodiscard]] std::int32_t CommandHighestLevel() const noexcept
  {
    return m_commandHighestLevel;
  }

  /// The level _kind stands at, and the level it will stand at once the queue is done.
  [[nodiscard]] std::int32_t Level(CommonLogic::ModuleKind _kind) const noexcept;
  [[nodiscard]] std::int32_t QueuedLevel(CommonLogic::ModuleKind _kind) const noexcept;

  /// The site _kind stands on or is queued for; nothing when it is neither built nor queued.
  [[nodiscard]] std::optional<std::int32_t> SiteOf(CommonLogic::ModuleKind _kind) const noexcept;

  /// The module that stands on, or is queued for, _site; nothing for a free site or one that is not.
  [[nodiscard]] std::optional<CommonLogic::ModuleKind> ModuleAt(std::int32_t _site) const noexcept;

  [[nodiscard]] std::span<const QueuedBuild> Queue() const noexcept
  {
    return m_queue;
  }

  /// The sites the outpost has at its Command level, and how many are built on or queued for:
  /// Defences take none (D131).
  [[nodiscard]] std::int32_t Sites() const noexcept;
  [[nodiscard]] std::int32_t SitesUsed() const noexcept;

  /// The staff Command and Habitat house, and what the modules need once the queue is done (D98).
  [[nodiscard]] std::int32_t StaffHoused() const noexcept;
  [[nodiscard]] std::int32_t StaffNeeded() const noexcept;

  /// The builds the queue holds at the outpost's Command level, and how many its crews build at once.
  [[nodiscard]] std::int32_t QueueSlots() const noexcept;
  [[nodiscard]] std::int32_t Crews() const noexcept;
  [[nodiscard]] std::int32_t BuildsUnderWay() const noexcept;

  /// The highest level _kind may reach here: its kind's highest, or for Command the body's.
  [[nodiscard]] std::int32_t HighestLevelOf(CommonLogic::ModuleKind _kind) const noexcept;

  /// Why the next level of _kind may not be queued now, on _site, leaving its cost aside; nothing
  /// when it may. A new module needs the free site the player tapped; an upgrade stays on its own
  /// site, and needs none given. Defences take no site, and a site given with them is ignored (D131).
  /// The outpost as the rules of its builds read it (CommonLogic::OutpostState), and as its report
  /// gives it to the seats.
  [[nodiscard]] CommonLogic::OutpostState State() const noexcept;

  [[nodiscard]] std::optional<CommonLogic::BuildRefusal> RefusalFor(CommonLogic::ModuleKind _kind,
                                                                    std::optional<std::int32_t> _site) const noexcept;

  /// Queues the next level of _kind, which RefusalFor must allow, a new module on _site: after every
  /// build that waits, or, when _urgent, ahead of them, though never ahead of a build already under
  /// way. The level.
  std::int32_t Enqueue(CommonLogic::ModuleKind _kind, std::optional<std::int32_t> _site, bool _urgent);

  /// Starts the builds that wait, in the queue's order, while a crew is free, and schedules each
  /// one's completion as an event for _self, this outpost's index.
  void StartWaiting(std::uint32_t _self, CommonLogic::SimTime _now, EventQueue& _queue);

  /// Takes the build of _kind out of the queue, freeing its staff and its slot, and the site of a new
  /// module (D126). The
  /// build taken out, under way or waiting, or nothing when no level of _kind is queued. The caller
  /// cancels its completion and starts what waits.
  std::optional<QueuedBuild> Cancel(CommonLogic::ModuleKind _kind);

  /// The build of _kind is done at _now: its module stands at the build's level, and the build
  /// leaves the queue. False, changing nothing, when no build of _kind is done then.
  bool Finish(CommonLogic::ModuleKind _kind, CommonLogic::SimTime _now);

  /// _kind falls to _level, below the level it stands at, as Defences do when their walls lose a
  /// fight (D136); at level 0 the module is gone, and a site it stood on is free (Defences stand on
  /// none, D131). False, changing nothing,
  /// when _level is not below its level, or a build of _kind is queued: the caller cancels that first.
  bool Lower(CommonLogic::ModuleKind _kind, std::int32_t _level);

  void Serialize(NeuronCore::SaveArchive& _archive);

  /// Whether the outpost keeps its own rules at _now: its levels within their limits, its sites and
  /// staff within Command's and Habitat's, and its queue a run of builds under way, no more than its
  /// crews and none due before _now, then those that wait, with a crew free only when none waits.
  [[nodiscard]] bool IsConsistent(CommonLogic::SimTime _now) const;

  [[nodiscard]] friend bool operator==(const Outpost&, const Outpost&) noexcept = default;

private:
  [[nodiscard]] const QueuedBuild* Queued(CommonLogic::ModuleKind _kind) const noexcept;

  SettlementId m_settlement;
  std::int32_t m_fewerSites = 0;
  std::int32_t m_commandHighestLevel = 0;
  ModuleLevels m_levels{};
  ModuleSites m_sites{};
  std::vector<QueuedBuild> m_queue; // the builds under way first, then those that wait, in order
};

} // namespace GameLogic
