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

/// The ten kinds of module (Overhaul.md D97), in the order and with the values of SA.1's
/// CommonLogic::ModuleKind, which replaces this one when the view is wired to it (ADR-030).
enum class ModuleKind : std::uint8_t
{
  Command = 0,
  Mine = 1,
  IceWorks = 2,
  Depot = 3,
  Habitat = 4,
  Lab = 5,
  Shipyard = 6,
  Array = 7,
  Defenses = 8, // "Defences" on screen, as the design spells it; R11 spells identifiers the SDK's way
  Dock = 9
};

inline constexpr std::size_t MODULE_KIND_COUNT = 10;

inline constexpr std::array<ModuleKind, MODULE_KIND_COUNT> ALL_MODULE_KINDS = {
  ModuleKind::Command, ModuleKind::Mine,     ModuleKind::IceWorks, ModuleKind::Depot,    ModuleKind::Habitat,
  ModuleKind::Lab,     ModuleKind::Shipyard, ModuleKind::Array,    ModuleKind::Defenses, ModuleKind::Dock};

/// Why the next level of a module may not be queued, as SA.1's CommonLogic::BuildRefusal gives it:
/// where several apply, the first in this order.
enum class BuildRefusal : std::uint8_t
{
  NoSuchOutpost,
  HighestLevel,
  NotAllowedYet,
  TooFarAboveCommand,
  AlreadyQueued,
  QueueFull,
  NoFreeSite,
  StaffShort,
  GoodsShort
};

/// What a level costs, in tenths, as the pools hold it (SA.1's CommonLogic::ModuleCost).
struct ModuleCost
{
  std::int64_t materialsTenths = 0;
  std::int64_t propellantTenths = 0;

  [[nodiscard]] friend constexpr bool operator==(const ModuleCost&, const ModuleCost&) noexcept = default;
};

[[nodiscard]] std::wstring_view ModuleName(ModuleKind _kind) noexcept;

/// "Mine 2".
[[nodiscard]] std::wstring ModuleLevelName(ModuleKind _kind, std::int32_t _level);

/// An amount held in tenths, as a person reads it: whole units without a decimal, "12.5" with one.
[[nodiscard]] std::wstring UnitsText(std::int64_t _tenths);

/// One build site of a base (D85): free, or holding a module at a level.
struct BaseSite
{
  std::optional<ModuleKind> kind;
  std::int32_t level = 0;
};

/// One build of the queue: the next level of a module, on its site. A build under way has the time
/// its crew finishes it; every build has the time it finishes if nothing more is added, and what
/// cancelling it would give back (D126).
struct BaseQueueEntry
{
  std::uint32_t site = 0;
  ModuleKind kind = ModuleKind::Command;
  std::int32_t level = 0; // the level it builds to
  CommonLogic::SimDuration duration;
  std::optional<CommonLogic::SimTime> done; // under way: when its crew finishes it
  CommonLogic::SimTime finishes;
  ModuleCost refund;

  [[nodiscard]] bool UnderWay() const noexcept
  {
    return done.has_value();
  }
  [[nodiscard]] std::optional<CommonLogic::SimTime> Start() const noexcept
  {
    return done.has_value() ? std::optional<CommonLogic::SimTime>{*done - duration} : std::nullopt;
  }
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
  std::int32_t commandLevel = 1;
  std::vector<BaseSite> sites; // as many as Command allows; site 0 holds Command
  std::vector<BaseQueueEntry> queue;
  std::int32_t queueSlots = 0;
  std::int32_t staffNeeded = 0; // by the modules once the queue is done (D98)
  std::int32_t staffHoused = 0;
  PoolReading pool;
  std::vector<NearPlace> nearPlaces;
  std::vector<RailItem> rail;

  [[nodiscard]] std::int32_t SitesUsed() const noexcept;
  /// The entry of the queue that builds on _site, if any: one level at a time per site.
  [[nodiscard]] const BaseQueueEntry* QueuedOn(std::uint32_t _site) const noexcept;
};

/// What building one module's next level on a site would take and give, as the rules compute it,
/// for the site sheet. When it may not be queued, refusal says why, as SA.1's rules give it; on a free
/// site, a kind that already stands elsewhere is offered with the site it stands on instead, since an
/// outpost has one module of each kind.
struct SiteOffer
{
  ModuleKind kind = ModuleKind::Command;
  std::int32_t level = 0;
  ModuleCost cost;
  CommonLogic::SimDuration duration;
  std::optional<CommonLogic::SimTime> finishes; // when it would finish if queued now
  bool startsNow = false;                       // a crew is free for it
  std::int32_t staffAfter = 0;
  std::int32_t staffHoused = 0;
  std::int32_t commandLevelNeeded = 0; // for NotAllowedYet and TooFarAboveCommand
  std::vector<std::wstring> gives;     // what this level gives and unlocks
  std::optional<BuildRefusal> refusal;
  std::optional<std::uint32_t> standsOnSite; // on a free site: the kind already stands there

  [[nodiscard]] bool Allowed() const noexcept
  {
    return !refusal.has_value() && !standsOnSite.has_value();
  }
};

/// The few words that say why _offer may not be queued: "Needs Command 2.", "The queue is full."
[[nodiscard]] std::wstring RefusalText(const SiteOffer& _offer, const BaseSnapshot& _base);

/// What the base view may ask of the base model. Each is the model's, reached through a host; an
/// empty one does nothing.
struct BaseOrders
{
  /// Every module that could go on _site: its next level, allowed or not.
  std::function<std::vector<SiteOffer>(std::uint32_t)> offers;
  /// Queues the next level of _kind on _site. True when the model accepted it.
  std::function<bool(std::uint32_t, ModuleKind)> enqueue;
  /// Cancels the build of _kind in the queue, with D126's refund. True when there was one.
  std::function<bool(ModuleKind)> cancel;

  [[nodiscard]] std::vector<SiteOffer> Offers(std::uint32_t _site) const
  {
    return offers ? offers(_site) : std::vector<SiteOffer>{};
  }
  bool Enqueue(std::uint32_t _site, ModuleKind _kind) const
  {
    return enqueue ? enqueue(_site, _kind) : false;
  }
  bool Cancel(ModuleKind _kind) const
  {
    return cancel ? cancel(_kind) : false;
  }
};

} // namespace GameApp
