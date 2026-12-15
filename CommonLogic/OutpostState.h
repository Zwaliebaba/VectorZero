#pragma once

#include "Module.h"
#include "ResearchTree.h"
#include "ShipKind.h"

#include <array>
#include <cstdint>
#include <optional>

namespace CommonLogic
{

/// The levels of an outpost's modules, one for each kind, in the order of ModuleKind. Level 0 is a
/// module not built.
using ModuleLevels = std::array<std::int32_t, MODULE_KIND_COUNT>;

/// The site each module stands on, or is queued for, one for each kind in the order of ModuleKind
/// (D85). A site is an index, from 0, among the outpost's sites; NO_SITE for a module neither built
/// nor queued, and always for Defences, which take no site (D131).
using ModuleSites = std::array<std::int32_t, MODULE_KIND_COUNT>;
inline constexpr std::int32_t NO_SITE = -1;

/// What the rules of an outpost's builds read of it (SA.1, ADR-029, ADR-034): its levels, the levels
/// its queue will bring them to, where each module stands, how long its queue is and what its body
/// allows; and, for the gates of research (SA.2, ADR-031), whether it stands at its empire's home and
/// what its empire has researched. The server's Universe and the client's outpost report both give
/// one, so that both ask the same rules the same question: the client says why a site cannot take a
/// module before the player asks, and the server refuses it for the same reason when the order lands.
struct OutpostState
{
  ModuleLevels levels{};       // as built
  ModuleLevels queuedLevels{}; // as they will stand once the queue is done
  ModuleSites sites{};         // NO_SITE for a module neither built nor queued, and for Defences
  std::int32_t queueLength = 0;
  std::int32_t fewerSites = 0; // an outpost a settler founded (OUTPOST_FEWER_SITES, D314)
  std::int32_t commandHighestLevel = HighestLevel(ModuleKind::Command);
  bool atHome = false;              // at a settlement of the Home kind: where a Lab may stand (D89)
  ResearchedItems researched{};     // the empire's, which open the gated levels (ResearchNeededFor)
  std::int32_t shipQueueLength = 0; // the ships its Shipyard's queue holds, the one under way first (SA.3)
  std::int32_t berthsUsed = 0;      // its ships that last, wherever they are, and those its Shipyard is to build (D97)

  [[nodiscard]] std::int32_t Level(ModuleKind _kind) const noexcept;
  [[nodiscard]] std::int32_t QueuedLevel(ModuleKind _kind) const noexcept;
  [[nodiscard]] std::optional<std::int32_t> SiteOf(ModuleKind _kind) const noexcept;
  [[nodiscard]] std::optional<ModuleKind> ModuleAt(std::int32_t _site) const noexcept;

  /// The sites Command's built level gives the body, and how many are built on or queued for:
  /// Defences take none (D131).
  [[nodiscard]] std::int32_t Sites() const noexcept;
  [[nodiscard]] std::int32_t SitesUsed() const noexcept;
  /// The staff Command and Habitat house, and what the modules need once the queue is done (D98).
  [[nodiscard]] std::int32_t StaffHoused() const noexcept;
  [[nodiscard]] std::int32_t StaffNeeded() const noexcept;
  /// The builds the queue holds at Command's built level, and how many its crews build at once.
  [[nodiscard]] std::int32_t QueueSlots() const noexcept;
  [[nodiscard]] std::int32_t Crews() const noexcept;
  /// The highest level _kind may reach here: its kind's highest, or for Command the body's.
  [[nodiscard]] std::int32_t HighestLevelOf(ModuleKind _kind) const noexcept;
  /// Whether research lets _level of _kind be built here (ResearchNeededFor; Defences 1 always, D133).
  [[nodiscard]] bool IsLevelResearched(ModuleKind _kind, std::int32_t _level) const noexcept;
  /// The berths Command and the Dock give at their built levels (D97).
  [[nodiscard]] std::int32_t Berths() const noexcept;

  [[nodiscard]] friend bool operator==(const OutpostState&, const OutpostState&) noexcept = default;
};

/// Why the next level of _kind may not be queued at an outpost in _state, a new module on _site,
/// leaving its cost aside: the first of BuildRefusal's reasons that applies, in that order, up to
/// StaffShort. Nothing when it may. The gates of research, NotResearched and NotAtHome, come after
/// Command's own gate and before the queue, the sites and the staff (ADR-031); Defences 1 is never
/// gated (D133). Defences take no site: no site reason applies to them, and a site given with them
/// is ignored (D131). Whether the stores hold its cost (GoodsShort) is the pools'
/// question, asked after this one.
[[nodiscard]] std::optional<BuildRefusal> RefusalFor(const OutpostState& _state, ModuleKind _kind,
                                                     std::optional<std::int32_t> _site) noexcept;

/// Why the Shipyard of an outpost in _state may not take an order for a ship of _kind, leaving its
/// cost aside: the first of ShipRefusal's reasons that applies, from NotBuiltHere to NoFreeBerth, in
/// that order. Nothing when it may. Whether the stores hold its cost (GoodsShort) is the pools'
/// question, asked after this one, as a module's is (ADR-034).
[[nodiscard]] std::optional<ShipRefusal> ShipRefusalFor(const OutpostState& _state, ShipKind _kind) noexcept;

} // namespace CommonLogic
