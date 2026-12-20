#pragma once

#include "Module.h"
#include "ResearchTree.h"
#include "ShipKind.h"
#include "SimTime.h"

#include <array>
#include <cstddef>
#include <cstdint>
#include <optional>
#include <span>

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

/// A works beyond the first of its kind at an outpost, which stands only at home (D383, D392): its
/// kind, its level as built and as its queue will bring it, and its site. The first works of each
/// kind is held as every other module is, in the arrays by kind, so that an outpost with one of each
/// reads as it always has; a second, and any after it, is held here.
struct ExtraWorks
{
  ModuleKind kind = ModuleKind::Mine;
  std::int32_t level = 0;       // as built
  std::int32_t queuedLevel = 0; // as it will stand once the queue is done
  std::int32_t site = NO_SITE;

  [[nodiscard]] friend bool operator==(const ExtraWorks&, const ExtraWorks&) noexcept = default;
};

/// The most works beyond the first of their kinds an outpost may hold: every site of Command's
/// highest level but its own and the first works' (COMMAND_SITES).
inline constexpr std::size_t EXTRA_WORKS_CAPACITY = 8;

/// Where a field of the ground lies on the body's disc, in thousandths of its radius from the disc's
/// centre (D379; C-58, ADR-086).
struct FieldPlace
{
  std::int32_t x = 0;
  std::int32_t y = 0;

  [[nodiscard]] friend bool operator==(const FieldPlace&, const FieldPlace&) noexcept = default;
};

/// No field: a works with none, or an order that names none, whose works goes on the free field
/// nearest the foot (DefaultField).
inline constexpr std::int32_t NO_FIELD = -1;

/// The most fields a ground holds, and the most works an outpost holds: the first of each kind and
/// those beyond (D392).
inline constexpr std::size_t GROUND_FIELD_CAPACITY = 16;
inline constexpr std::size_t WORKS_CAPACITY = EXTRA_WORKS_CAPACITY + 2;

/// No run: a works queued and not yet built, which has never had one (D378).
inline constexpr std::int32_t NO_RUN = -1;

/// A Mine or an Ice works on the ground: the site it stands on, or is queued for, and its field;
/// whether it is on the move to that field, making nothing (D384); and its run (D378), an index into
/// RUN_MINUTES, the last one set, and when it ends, while it has not. Once it has ended the works
/// makes nothing until another is set.
struct WorksPlace
{
  std::int32_t site = NO_SITE;
  std::int32_t field = NO_FIELD;
  bool moving = false;
  std::int32_t run = NO_RUN;
  std::optional<SimTime> runUntil;

  [[nodiscard]] friend bool operator==(const WorksPlace&, const WorksPlace&) noexcept = default;
};

/// The looks the home's Array holds (D379; C-60, ADR-086): how many, and what it has earned toward the
/// next since _since, in milliseconds times its looks a day, so that a look is a day's milliseconds of it.
/// What it holds at a later time is LooksAt's.
struct Looks
{
  std::int32_t held = 0;
  std::int64_t progress = 0;
  SimTime since;

  [[nodiscard]] friend bool operator==(const Looks&, const Looks&) noexcept = default;
};

/// What a look found on a field (D379; C-60): when it was taken, and its ore and its ice in thousandths
/// of the plain rate. At Array 1 a reading is a word, held as the richness the word is taken for
/// (READING_WORD_TAKEN_FOR_THOUSANDTHS), and figure is false; from Array 2 it is the field's figure.
struct FieldReading
{
  SimTime taken;
  bool figure = false;
  std::int32_t oreThousandths = 0;
  std::int32_t iceThousandths = 0;

  [[nodiscard]] friend bool operator==(const FieldReading&, const FieldReading&) noexcept = default;
};

/// The words a reading at Array 1 is given (D379).
enum class ReadingWord : std::uint8_t
{
  Poor,
  Fair,
  Rich
};

/// The word for a richness of _thousandths (READING_WORD_BELOW_THOUSANDTHS).
[[nodiscard]] ReadingWord ReadingWordOf(std::int32_t _thousandths) noexcept;
/// What a look at an Array of _arrayLevel tells of a richness of _thousandths: the figure from
/// READING_FIGURE_ARRAY_LEVEL, and below it the richness its word is taken for.
[[nodiscard]] std::int32_t ReadingOf(std::int32_t _thousandths, std::int32_t _arrayLevel) noexcept;

/// The looks an Array of _arrayLevel earns a day, and the most it holds: none below level 1.
[[nodiscard]] std::int32_t LooksPerDay(std::int32_t _arrayLevel) noexcept;
[[nodiscard]] std::int32_t LooksHeldAtMost(std::int32_t _arrayLevel) noexcept;
/// The looks _looks comes to at _now, earned by an Array of _arrayLevel since its time, to the most it
/// holds; once full, it earns nothing until one is spent. _now is not before _looks.since.
[[nodiscard]] Looks LooksAt(const Looks& _looks, std::int32_t _arrayLevel, SimTime _now) noexcept;

/// The ground below the home station as the rules of its builds and moves read it (D379, D384): where
/// its fields lie, which one the foot stands on, and which field each works holds. A colony has none
/// (D392): its fieldCount is 0. What each field holds is the server's, and the seat learns it only by a
/// look (C-60).
struct GroundState
{
  std::array<FieldPlace, GROUND_FIELD_CAPACITY> fields{};
  std::int32_t fieldCount = 0;
  std::int32_t foot = NO_FIELD;
  bool footMoving = false; // the foot is on the move to its field, and every works makes nothing
  std::array<WorksPlace, WORKS_CAPACITY> works{};
  std::int32_t worksCount = 0;
  Looks looks;                                                               // the Array's (C-60)
  std::array<std::optional<FieldReading>, GROUND_FIELD_CAPACITY> readings{}; // each field's last, by its index

  [[nodiscard]] bool Has() const noexcept
  {
    return fieldCount > 0;
  }
  /// The works, in the order of their sites.
  [[nodiscard]] std::span<const WorksPlace> Works() const noexcept;
  /// The field the works on _site holds.
  [[nodiscard]] std::optional<std::int32_t> FieldOf(std::int32_t _site) const noexcept;
  /// Whether a works stands on _field, or is queued for it.
  [[nodiscard]] bool IsTaken(std::int32_t _field) const noexcept;
  /// What a works on _field draws while the foot stands on _foot, in tenths (D384): POWER_AT_THE_FOOT and
  /// POWER_PER_RADIUS for each radius of the disc between them.
  [[nodiscard]] std::int32_t DrawTenths(std::int32_t _field, std::int32_t _foot) const noexcept;
  /// What every works draws while the foot stands on _foot.
  [[nodiscard]] std::int32_t DrawnTenths(std::int32_t _foot) const noexcept;
  /// The free field nearest the foot, the lowest first among those as near: where a works goes when its
  /// order names none. NO_FIELD when every field is taken.
  [[nodiscard]] std::int32_t DefaultField() const noexcept;

  [[nodiscard]] friend bool operator==(const GroundState&, const GroundState&) noexcept = default;
};

/// The whole square root of _value, rounded down; 0 for a value below 1. The ground's distances are
/// worked out with it, so that the server and the client agree to the thousandth (ADR-005).
[[nodiscard]] std::int64_t WholeSquareRoot(std::int64_t _value) noexcept;

/// How far apart two fields lie, in thousandths of the disc's radius.
[[nodiscard]] std::int32_t FieldDistance(FieldPlace _from, FieldPlace _to) noexcept;

/// The module an order to build names at an outpost (D85, D392): its level as built and as its queue
/// will bring it, both 0 for a new one, and its site, NO_SITE for Defences and for a new module whose
/// order gave none. Every kind but a works names the one of its kind. A works is named by its site: the
/// one of its kind that stands on it or is queued for it, or a new one beyond the first when none does;
/// with no site given, the one of its kind if it stands alone, and none (named false) if several do.
struct BuildTarget
{
  std::int32_t level = 0;
  std::int32_t queuedLevel = 0;
  std::int32_t site = NO_SITE;
  bool extra = false; // a works beyond the first of its kind, standing or new
  bool named = true;

  [[nodiscard]] friend bool operator==(const BuildTarget&, const BuildTarget&) noexcept = default;
};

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
  // The works beyond the first of their kinds, in the order of their sites; the slots past the count
  // stay as they are made (D392).
  std::array<ExtraWorks, EXTRA_WORKS_CAPACITY> extraWorks{};
  std::int32_t extraWorksCount = 0;
  GroundState ground{};   // the home's alone (D379, D392)
  std::int32_t parts = 0; // the parts the home holds, a count (D389; C-66); a colony holds none

  /// The level _kind stands at, and will once the queue is done: of a works, the highest of its kind.
  [[nodiscard]] std::int32_t Level(ModuleKind _kind) const noexcept;
  [[nodiscard]] std::int32_t QueuedLevel(ModuleKind _kind) const noexcept;
  /// The site _kind stands on or is queued for: of a works, the first's.
  [[nodiscard]] std::optional<std::int32_t> SiteOf(ModuleKind _kind) const noexcept;
  /// The module that stands on, or is queued for, _site, a works beyond the first included.
  [[nodiscard]] std::optional<ModuleKind> ModuleAt(std::int32_t _site) const noexcept;
  /// The level of the module on _site, as built and as it will stand once the queue is done; 0 for a
  /// free site.
  [[nodiscard]] std::int32_t LevelAt(std::int32_t _site) const noexcept;
  [[nodiscard]] std::int32_t QueuedLevelAt(std::int32_t _site) const noexcept;
  /// The works beyond the first of their kinds (D392).
  [[nodiscard]] std::span<const ExtraWorks> Extras() const noexcept;
  /// How many works of _kind stand or are queued: 0 or 1 for a kind that is not a works.
  [[nodiscard]] std::int32_t CountOf(ModuleKind _kind) const noexcept;
  /// The module an order for _kind on _site names (BuildTarget).
  [[nodiscard]] BuildTarget TargetOf(ModuleKind _kind, std::optional<std::int32_t> _site) const noexcept;
  /// The level an order for _kind on _site would queue: the next of the module it names.
  [[nodiscard]] std::int32_t NextLevel(ModuleKind _kind, std::optional<std::int32_t> _site) const noexcept;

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
  /// The power Command's built level gives the ground, and what its works draw, in tenths (D384): both
  /// 0 without a ground.
  [[nodiscard]] std::int32_t PowerHeldTenths() const noexcept;
  [[nodiscard]] std::int32_t PowerUsedTenths() const noexcept;

  [[nodiscard]] friend bool operator==(const OutpostState&, const OutpostState&) noexcept = default;
};

/// Why the next level of _kind may not be queued at an outpost in _state, a new module on _site,
/// leaving its cost aside: the first of BuildRefusal's reasons that applies, in that order, up to
/// StaffShort. Nothing when it may. The gates of research, NotResearched and NotAtHome, come after
/// Command's own gate and before the queue, the sites and the staff (ADR-031); Defences 1 is never
/// gated (D133). Defences take no site: no site reason applies to them, and a site given with them
/// is ignored (D131). Whether the stores hold its cost (GoodsShort) is the pools'
/// question, asked after this one.
///
/// At home, a new Mine or Ice works also takes a field of the ground (C-58, ADR-086): _field, or with
/// none the free field nearest the foot. After StaffShort, NoSuchField, FieldTaken and PowerShort are
/// asked of it, in that order. A field given with any other build is ignored, as a site is with
/// Defences.
[[nodiscard]] std::optional<BuildRefusal> RefusalFor(const OutpostState& _state, ModuleKind _kind, std::optional<std::int32_t> _site,
                                                     std::optional<std::int32_t> _field = std::nullopt) noexcept;

/// Why the works on _site may not be moved to _field (D384): NoWorksThere when no Mine or Ice works
/// stands built there, NoSuchField, Moving while it is on the move, FieldTaken, and PowerShort when it
/// would draw more than it does and more than the ground is given, in that order. Nothing when it may.
[[nodiscard]] std::optional<BuildRefusal> MoveRefusalFor(const OutpostState& _state, std::int32_t _site, std::int32_t _field) noexcept;

/// Why the foot may not be moved to _field (D384): NoSuchField, Moving while it is on the move,
/// FieldTaken where it stands, and PowerShort when the works would draw more than they do and more than
/// the ground is given, in that order. Nothing when it may. Whether the stores hold the move's cost
/// (GoodsShort) is the pools' question, asked after this one.
[[nodiscard]] std::optional<BuildRefusal> FootRefusalFor(const OutpostState& _state, std::int32_t _field) noexcept;

/// Why the works on _site may not be set on _run (D378): NoWorksThere when no Mine or Ice works stands
/// built there on a ground, and NoSuchRun when _run is not one of RUN_MINUTES, in that order. Nothing
/// when it may. A run may be set while another is going, which it ends, and while the works moves.
[[nodiscard]] std::optional<BuildRefusal> RunRefusalFor(const OutpostState& _state, std::int32_t _site, std::int32_t _run) noexcept;

/// Why a look may not be spent on _field at _now (D379; C-60): NoSuchField when the outpost has no
/// ground or _field is not one of its fields, and NoLooks when its Array holds none then, in that order.
/// Nothing when it may.
[[nodiscard]] std::optional<BuildRefusal> ProspectRefusalFor(const OutpostState& _state, std::int32_t _field, SimTime _now) noexcept;

/// The site an order to build _kind carries when the player taps _tapped (nothing for the walls): a
/// new module's site, and none for an upgrade, as D85 has it; but a works' always, since the home may
/// hold several (D392). For a works that is the tapped site when a works of _kind stands on it, or
/// when it is free and the outpost may build another there; otherwise the site of the one that stands.
[[nodiscard]] std::optional<std::int32_t> OrderSiteFor(const OutpostState& _state, ModuleKind _kind,
                                                       std::optional<std::int32_t> _tapped) noexcept;

/// Why the Shipyard of an outpost in _state may not take an order for a ship of _kind, leaving its
/// cost aside: the first of ShipRefusal's reasons that applies, from NotBuiltHere to NoFreeBerth, in
/// that order. Nothing when it may. Whether the stores hold its cost (GoodsShort) is the pools'
/// question, asked after this one, as a module's is (ADR-034).
[[nodiscard]] std::optional<ShipRefusal> ShipRefusalFor(const OutpostState& _state, ShipKind _kind) noexcept;

/// Why the Shipyard of an outpost in _state may not take a batch of parts (D389; C-66), leaving its
/// cost aside: NotAtHome, ShipyardTooLow when it has no Shipyard, and QueueFull, in that order. A
/// batch takes a slot of the queue and no berth. Nothing when it may.
[[nodiscard]] std::optional<ShipRefusal> PartsRefusalFor(const OutpostState& _state) noexcept;

} // namespace CommonLogic
