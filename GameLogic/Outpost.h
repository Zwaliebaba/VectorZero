#pragma once

#include "EventQueue.h"
#include "Ground.h"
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

/// The universe format from which an outpost's record holds its works beyond the first of their kinds,
/// and each queued build its site (D392, ADR-084). Universe.h's UNIVERSE_FORMAT is this or later.
inline constexpr std::uint32_t WORKS_UNIVERSE_FORMAT = 15;

/// A build in an outpost's queue: the next level of one of its modules.
struct QueuedBuild
{
  CommonLogic::ModuleKind kind = CommonLogic::ModuleKind::Command;
  std::int32_t level = 0;

  /// When its crew finishes it, which is when it started plus its build time; nothing while it
  /// waits for a crew.
  std::optional<CommonLogic::SimTime> done;

  /// The site of the module it builds, which names a works among several of its kind (D392);
  /// NO_SITE for Defences, which take none (D131).
  std::int32_t site = NO_SITE;

  [[nodiscard]] friend bool operator==(const QueuedBuild&, const QueuedBuild&) noexcept = default;

  /// A format older than WORKS_UNIVERSE_FORMAT has no site: the outpost gives it its kind's.
  void Serialize(NeuronCore::SaveArchive& _archive, std::uint32_t _format);
};

/// A works beyond the first of its kind, at home (D383, D392): its kind, its level as built, and its
/// site. Its level as its queue will bring it is the queue's.
struct Works
{
  CommonLogic::ModuleKind kind = CommonLogic::ModuleKind::Mine;
  std::int32_t level = 0;
  std::int32_t site = NO_SITE;

  [[nodiscard]] friend bool operator==(const Works&, const Works&) noexcept = default;
};

/// What a ModuleBuilt event carries (D392): the kind of the module built, and, for a works beyond the
/// first of its kind, its site. A build of the first module of its kind carries its kind alone, as every
/// event did before several works, so that an older save's events keep their meaning.
struct ModuleBuiltValue
{
  CommonLogic::ModuleKind kind = CommonLogic::ModuleKind::Command;
  std::optional<std::int32_t> site;

  [[nodiscard]] std::int64_t Encode() const noexcept;
  /// Nothing for a value no build carries.
  [[nodiscard]] static std::optional<ModuleBuiltValue> Decode(std::int64_t _value) noexcept;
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

    /// An outpost a settler founded has fewer sites at every Command level than Cradle, and its
    /// Command stops lower, whatever the size of its body (OUTPOST_FEWER_SITES,
    /// OUTPOST_COMMAND_HIGHEST_LEVEL, D314).
    std::int32_t fewerSites = 0;
    std::int32_t commandHighestLevel = CommonLogic::HighestLevel(CommonLogic::ModuleKind::Command);

    /// The modules as the outpost starts. Command stands at level 1 at least.
    ModuleLevels levels{};

    /// The site each module that stands is on. Nothing puts them on sites 0, 1, 2 and on, in the
    /// order of ModuleKind, so that Command is on site 0; Defences go on none (D131).
    std::optional<ModuleSites> sites = std::nullopt;

    /// The works beyond the first of their kinds, at home (D392), each on a site of its own.
    std::vector<Works> extraWorks{};

    /// The parts the outpost holds as it starts (C-66): none, but where a scaffold gives them.
    std::int32_t parts = 0;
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

  /// The level _kind stands at, and the level it will stand at once the queue is done: of a works,
  /// the highest of its kind (D392).
  [[nodiscard]] std::int32_t Level(CommonLogic::ModuleKind _kind) const noexcept;
  [[nodiscard]] std::int32_t QueuedLevel(CommonLogic::ModuleKind _kind) const noexcept;

  /// The levels of every module of _kind as built, the first of its kind first and then the works
  /// beyond it in the order of their sites; one for a kind that is not a works (D392).
  [[nodiscard]] std::vector<std::int32_t> LevelsOf(CommonLogic::ModuleKind _kind) const;

  /// A works that makes something now: its site and its level as built.
  struct Working
  {
    std::int32_t site = CommonLogic::NO_SITE;
    std::int32_t level = 0;
  };
  /// Every works of _kind that makes something now, in LevelsOf's order: at home, less those with no
  /// run going (D378), on the move or under a foot that moves (D384).
  [[nodiscard]] std::vector<Working> WorkingOf(CommonLogic::ModuleKind _kind) const;

  /// The works beyond the first of their kinds, in the order of their sites (D392).
  [[nodiscard]] std::span<const Works> Extras() const noexcept
  {
    return m_extraWorks;
  }

  /// The ground below the outpost, at home alone (C-58, ADR-086); nothing elsewhere.
  [[nodiscard]] const Ground* GroundOf() const noexcept
  {
    return m_ground.has_value() ? &*m_ground : nullptr;
  }
  [[nodiscard]] Ground* GroundOf() noexcept
  {
    return m_ground.has_value() ? &*m_ground : nullptr;
  }

  /// The parts the outpost holds, a count (D389; C-66): at home alone. A batch adds them, a build
  /// from the fourth level up spends them, and a cancel gives them back.
  [[nodiscard]] std::int32_t Parts() const noexcept
  {
    return m_parts;
  }
  void AddParts(std::int32_t _parts) noexcept
  {
    m_parts += _parts;
  }

  /// Gives the outpost _ground, and puts every works it holds on it as the first expedition left
  /// them: the first of each kind, then those beyond in the order of their sites, each on the free
  /// field nearest the foot.
  void SetGround(Ground _ground);

  /// The site _kind stands on or is queued for; nothing when it is neither built nor queued. Of a
  /// works, the first's.
  [[nodiscard]] std::optional<std::int32_t> SiteOf(CommonLogic::ModuleKind _kind) const noexcept;

  /// The site of the build that _site names for _kind, as an order or an event names it: _site
  /// itself, or with none, the site of the first module of _kind (NO_SITE for Defences).
  [[nodiscard]] std::int32_t BuildSite(CommonLogic::ModuleKind _kind, std::optional<std::int32_t> _site) const noexcept;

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

  /// The outpost as the rules of its builds read it (CommonLogic::OutpostState), but for what is
  /// not its own: whether it stands at home and what its empire has researched, which the Universe
  /// adds before it asks CommonLogic::RefusalFor and sends the report (ADR-031, ADR-034).
  [[nodiscard]] CommonLogic::OutpostState State() const noexcept;

  /// Queues the next level of the module of _kind that _site names, which Universe::BuildRefusalAt
  /// must allow (CommonLogic::OutpostState::TargetOf), a new module on _site: after every build that
  /// waits, or, when _urgent, ahead of them, though never ahead of a build already under way. A new
  /// works of a kind that stands already is a works beyond the first (D392). A new works on the ground
  /// takes _field, or the free field nearest the foot (C-58). The level.
  std::int32_t Enqueue(CommonLogic::ModuleKind _kind, std::optional<std::int32_t> _site, bool _urgent,
                       std::optional<std::int32_t> _field = std::nullopt);

  /// Starts the builds that wait, in the queue's order, while a crew is free, and schedules each
  /// one's completion as an event for _self, this outpost's index (ModuleBuiltValue).
  void StartWaiting(std::uint32_t _self, CommonLogic::SimTime _now, EventQueue& _queue);

  /// Takes the build of _kind on _site (BuildSite) out of the queue, freeing its staff and its slot,
  /// and the site of a new module (D126); a works beyond the first takes the place of a first that
  /// goes, the one on the lowest site (D392). The build taken out, under way or waiting, or nothing
  /// when no level of that module is queued. The caller cancels its completion and starts what waits.
  std::optional<QueuedBuild> Cancel(CommonLogic::ModuleKind _kind, std::optional<std::int32_t> _site = std::nullopt);

  /// The build of _kind on _site (BuildSite) is done at _now: its module stands at the build's level,
  /// and the build leaves the queue. False, changing nothing, when no such build is done then.
  bool Finish(CommonLogic::ModuleKind _kind, std::optional<std::int32_t> _site, CommonLogic::SimTime _now);

  /// The module of _kind on _site (BuildSite) falls to _level, below the level it stands at, as
  /// Defences do when their walls lose a fight (D136); at level 0 the module is gone, and a site it
  /// stood on is free (Defences stand on none, D131), and a works beyond the first takes the place of
  /// a first that goes (D392). False, changing nothing, when _level is not below its level, or a build
  /// of it is queued: the caller cancels that first.
  bool Lower(CommonLogic::ModuleKind _kind, std::int32_t _level, std::optional<std::int32_t> _site = std::nullopt);

  /// _format is the universe format being read or written: before WORKS_UNIVERSE_FORMAT an outpost
  /// holds one module of each kind, and is lifted as it stands, its builds on their kinds' sites.
  void Serialize(NeuronCore::SaveArchive& _archive, std::uint32_t _format);

  /// Whether the outpost keeps its own rules at _now: its levels within their limits, its sites and
  /// staff within Command's and Habitat's, and its queue a run of builds under way, no more than its
  /// crews and none due before _now, then those that wait, with a crew free only when none waits.
  [[nodiscard]] bool IsConsistent(CommonLogic::SimTime _now) const;

  [[nodiscard]] friend bool operator==(const Outpost&, const Outpost&) noexcept = default;

private:
  /// The build queued for the module of _kind on _site, or nothing.
  [[nodiscard]] const QueuedBuild* QueuedAt(CommonLogic::ModuleKind _kind, std::int32_t _site) const noexcept;
  /// The level the first module of _kind will stand at once the queue is done.
  [[nodiscard]] std::int32_t FirstQueuedLevel(CommonLogic::ModuleKind _kind) const noexcept;
  /// Whether _build is of a works beyond the first of its kind.
  [[nodiscard]] bool IsExtra(const QueuedBuild& _build) const noexcept;
  /// When no first module of _kind stands or is queued, the works beyond it on the lowest site takes
  /// its place (D392).
  void Promote(CommonLogic::ModuleKind _kind);

  SettlementId m_settlement;
  std::int32_t m_fewerSites = 0;
  std::int32_t m_commandHighestLevel = 0;
  ModuleLevels m_levels{};          // of the first module of each kind
  ModuleSites m_sites{};            // of the first module of each kind
  std::vector<Works> m_extraWorks;  // the works beyond the first of their kinds, in the order of their sites
  std::vector<QueuedBuild> m_queue; // the builds under way first, then those that wait, in order
  std::optional<Ground> m_ground;   // at home alone (C-58)
  std::int32_t m_parts = 0;         // at home alone (C-66)
};

} // namespace GameLogic
