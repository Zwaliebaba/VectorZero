#pragma once

#include "SimTime.h"

#include <array>
#include <cstddef>
#include <cstdint>
#include <functional>
#include <optional>
#include <string>
#include <string_view>
#include <vector>

namespace GameApp
{

/// The ten kinds of module (Overhaul.md D97). The client's own until the base model of SA.1 lands in
/// CommonLogic, when this becomes that one (ADR-030).
enum class ModuleKind : std::uint8_t
{
  Command,
  Mine,
  IceWorks,
  Depot,
  Shipyard,
  Array,
  Lab,
  Defenses,
  Dock,
  Habitat
};

inline constexpr std::size_t MODULE_KIND_COUNT = 10;

inline constexpr std::array<ModuleKind, MODULE_KIND_COUNT> ALL_MODULE_KINDS = {
  ModuleKind::Command, ModuleKind::Mine, ModuleKind::IceWorks, ModuleKind::Depot, ModuleKind::Shipyard,
  ModuleKind::Array,   ModuleKind::Lab,  ModuleKind::Defenses, ModuleKind::Dock,  ModuleKind::Habitat};

[[nodiscard]] std::wstring_view ModuleName(ModuleKind _kind) noexcept;

/// "Mine 2".
[[nodiscard]] std::wstring ModuleLevelName(ModuleKind _kind, std::uint32_t _level);

/// An amount held in tenths, as a person reads it: whole units without a decimal, "12.5" with one.
[[nodiscard]] std::wstring UnitsText(std::int64_t _tenths);

/// One build site of a base (D85): free, or holding a module at a level.
struct BaseSite
{
  std::optional<ModuleKind> module;
  std::uint32_t level = 0;
};

/// One entry of the build queue: a level of a module on a site. A build under way has a start; a
/// waiting one does not, and its end is when it will finish if nothing more is added.
struct BaseQueueEntry
{
  std::uint32_t site = 0;
  ModuleKind module = ModuleKind::Command;
  std::uint32_t level = 0; // the level it builds to
  std::optional<CommonLogic::SimTime> start;
  CommonLogic::SimTime end;
};

/// One good of the pool (D21, D45), in tenths of a unit, as the rules compute it at the reading.
struct GoodReading
{
  std::int64_t amountTenths = 0;
  std::int64_t limitTenths = 0;
  std::int64_t reserveTenths = 0;
  std::int64_t ratePerDayTenths = 0;
};

/// The region's pool as the view knows it: live at home, or as last reported (D81).
struct PoolReading
{
  GoodReading materials;
  GoodReading propellant;
  std::optional<CommonLogic::SimTime> reportedAt; // when the light left; nothing when the pool is live
};

/// Another place of the home group, for the chip that names it and how far its light is.
struct NearPlace
{
  std::wstring name;
  CommonLogic::SimDuration light;
  std::optional<CommonLogic::SimTime> reportedAt; // nothing when it is live
};

/// The five sections of the event rail (D92), in the order the rail shows them.
enum class RailSection : std::uint8_t
{
  Decision,
  News,
  InFlight,
  ComingUp
};

/// Where a card of the rail jumps to.
struct RailJump
{
  enum class Kind : std::uint8_t
  {
    None,
    Site,  // a build site of the base on screen
    Queue, // the build queue
    Place  // another place: the body _index of the base's NearPlace list
  };

  Kind kind = Kind::None;
  std::uint32_t index = 0;

  [[nodiscard]] friend bool operator==(const RailJump&, const RailJump&) noexcept = default;
};

/// One thing the rail may show. Every time on it is the rules': when it happened or falls due, by
/// when it must be decided, and, for a fact that came from somewhere else, when its light left there.
struct RailItem
{
  RailSection section = RailSection::News;
  std::wstring title;
  std::wstring detail;
  std::optional<CommonLogic::SimTime> at;        // News: when it happened. In flight, coming up: when it is due.
  std::optional<CommonLogic::SimTime> decideBy;  // Decision: by when; nothing is "No deadline"
  std::optional<CommonLogic::SimTime> lightLeft; // a fact from a distance: its age runs from here
  RailJump jump;
};

/// What the base view reads on one frame (SA.5): a base as the seat knows it, and the rail's items.
/// Nothing in it is the truth; the base model of SA.1 fills it through CommonLogic messages, and until
/// then a fixture does (ADR-030).
struct BaseSnapshot
{
  std::wstring place;     // "Cradle"
  std::wstring placeLine; // "Home base · moon of Hollin · home group"
  CommonLogic::SimTime now;
  CommonLogic::SimDuration startSinceMonday; // for the clock, as FormatClock reads it
  std::uint32_t commandLevel = 1;
  std::vector<BaseSite> sites; // as many as Command allows; site 0 holds Command
  std::vector<BaseQueueEntry> queue;
  std::uint32_t queueSlots = 0;
  std::uint32_t staffUsed = 0;
  std::uint32_t staffHoused = 0;
  PoolReading pool;
  std::vector<NearPlace> nearPlaces;
  std::vector<RailItem> rail;

  [[nodiscard]] std::uint32_t SitesUsed() const noexcept;
  /// The entry of the queue that builds on _site, if any: one level at a time per site.
  [[nodiscard]] const BaseQueueEntry* QueuedOn(std::uint32_t _site) const noexcept;
};

/// What building one module's next level on a site would take and give, as the rules compute it,
/// for the site sheet. When it cannot be built, blockedBecause says why in a few words.
struct SiteOffer
{
  ModuleKind module = ModuleKind::Command;
  std::uint32_t level = 0;
  std::int64_t materialsTenths = 0;
  std::int64_t propellantTenths = 0;
  CommonLogic::SimDuration buildTime;
  std::optional<CommonLogic::SimTime> doneAt; // when it would finish if queued now
  bool startsNow = false;                     // a crew is free for it
  std::uint32_t staffAfter = 0;
  std::uint32_t staffHoused = 0;
  std::vector<std::wstring> gives; // what this level gives and unlocks
  std::wstring blockedBecause;     // empty when it can be queued

  [[nodiscard]] bool Allowed() const noexcept
  {
    return blockedBecause.empty();
  }
};

/// What the base view may ask of the base model. Each is the model's, reached through a host; an
/// empty one does nothing.
struct BaseOrders
{
  /// Every module that could go on _site: its next level, allowed or not.
  std::function<std::vector<SiteOffer>(std::uint32_t)> offers;
  /// Queues the next level of _module on _site. True when the model accepted it.
  std::function<bool(std::uint32_t, ModuleKind)> enqueue;

  [[nodiscard]] std::vector<SiteOffer> Offers(std::uint32_t _site) const
  {
    return offers ? offers(_site) : std::vector<SiteOffer>{};
  }
  bool Enqueue(std::uint32_t _site, ModuleKind _module) const
  {
    return enqueue ? enqueue(_site, _module) : false;
  }
};

} // namespace GameApp
