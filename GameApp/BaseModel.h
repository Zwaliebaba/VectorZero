#pragma once

#include "Catalogue.h"
#include "GovernorPlan.h"
#include "GovernorRequest.h"
#include "GuardOrders.h"
#include "Module.h"
#include "Order.h"
#include "OutpostReport.h"
#include "ResearchTree.h"
#include "ShipKind.h"
#include "SimTime.h"
#include "StarSystem.h"
#include "StrikePlan.h"
#include "Temperament.h"

#include <array>
#include <cstddef>
#include <cstdint>
#include <functional>
#include <limits>
#include <optional>
#include <span>
#include <string>
#include <string_view>
#include <vector>

namespace GameApp
{

// The kinds of module, why a build is refused and what it costs are CommonLogic's (SA.1, ADR-029),
// and the rules that refuse it (ADR-034).
using CommonLogic::BuildRefusal;
using CommonLogic::MODULE_KIND_COUNT;
using CommonLogic::ModuleCost;
using CommonLogic::ModuleKind;

inline constexpr std::array<ModuleKind, MODULE_KIND_COUNT> ALL_MODULE_KINDS = {
  ModuleKind::Command, ModuleKind::Mine,     ModuleKind::IceWorks, ModuleKind::Depot,    ModuleKind::Habitat,
  ModuleKind::Lab,     ModuleKind::Shipyard, ModuleKind::Array,    ModuleKind::Defenses, ModuleKind::Dock};

/// The name of a kind of module on screen: "Ice works", and "Shield" for ModuleKind::Defenses (D198).
[[nodiscard]] std::wstring_view ModuleLabel(ModuleKind _kind) noexcept;

/// The site the walls stand on: Defences take no build site (D131), and their sheet and queue entry
/// name this instead.
inline constexpr std::uint32_t WALLS = std::numeric_limits<std::uint32_t>::max();

/// "Mine 2".
[[nodiscard]] std::wstring ModuleLevelName(ModuleKind _kind, std::int32_t _level);

/// An amount held in tenths, as a person reads it: whole units without a decimal, "12.5" with one.
[[nodiscard]] std::wstring UnitsText(std::int64_t _tenths);

/// The run of a works on the home's ground, as the seat last heard it (C-59, D378): the one last set, an
/// index into RUN_MINUTES, and when it ends while it goes; and whether the works is on the move.
struct WorksRun
{
  std::int32_t run = CommonLogic::NO_RUN;
  std::optional<CommonLogic::SimTime> until;
  bool moving = false;

  /// Whether the run goes at _now. Once it has ended the works makes nothing until another is set.
  [[nodiscard]] bool GoesAt(CommonLogic::SimTime _now) const noexcept
  {
    return until.has_value() && _now < *until;
  }
};

/// One build site of a base (D85): free, or holding a module at a level.
struct BaseSite
{
  std::optional<ModuleKind> kind;
  std::int32_t level = 0;
  std::optional<WorksRun> run; // a Mine's or an Ice works' at home; nothing for any other module
};

/// A build, or the end of one, that the seat has sent and no report shows yet: the site is spoken for, and
/// nothing on the screen says that it is done until the outpost's own report does.
struct SentBuild
{
  std::uint32_t site = 0;
  ModuleKind kind = ModuleKind::Command;
  std::int32_t level = 0; // the level it would build to, by the outpost as last heard
  bool cancels = false;   // the order ends the queued build there
  CommonLogic::SimTime lands;
  CommonLogic::SimTime known; // when its result is heard

  /// Whether the result is less than a minute off, as it is at home, where a clock in minutes would only repeat itself.
  [[nodiscard]] bool SoonHeard(CommonLogic::SimTime _now) const noexcept
  {
    return known - _now < CommonLogic::SimDuration::Minutes(1);
  }
};

/// An order for a ship, a batch of parts or an item of research that no report shows yet, in the words of its queue.
struct SentWork
{
  std::wstring name;
  CommonLogic::SimTime lands;
  CommonLogic::SimTime known;
};

/// How far an order on its way is: "lands 19:01" until it lands, then "reply 19:40" until its result is heard, and
/// "awaiting reply" where that is less than a minute off, as it is at home.
[[nodiscard]] std::wstring SentText(CommonLogic::SimTime _lands, CommonLogic::SimTime _known, CommonLogic::SimTime _now,
                                    CommonLogic::SimDuration _startSinceMonday);

/// A build that was refused where it landed, and why, for the site it was meant for.
struct RefusedBuild
{
  std::uint64_t orderId = 0;
  std::uint32_t site = 0;
  ModuleKind kind = ModuleKind::Command;
  std::wstring reason;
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

/// One ship of the Shipyard's queue (SA.3): what it is, when it is done, and what canceling it gives
/// back (D126). Its place in the queue is its index in the snapshot's list.
struct BaseShipQueueEntry
{
  CommonLogic::ShipKind kind = CommonLogic::ShipKind::Survey;
  std::optional<CommonLogic::SimTime> done; // under way: when the Shipyard finishes it
  CommonLogic::SimTime finishes;
  ModuleCost refund;
  std::int32_t parts = 0; // a batch of parts, when more than none (C-66)

  [[nodiscard]] bool UnderWay() const noexcept
  {
    return done.has_value();
  }
};

/// A ship the Shipyard could build now (SA.3), as the sheet offers it: what it costs and takes, when
/// it would be done, and, when it may not be ordered, why, as the shared rules give it (ADR-034). A
/// batch of parts is offered as one too, at home (D389; C-67).
struct ShipOffer
{
  CommonLogic::ShipKind kind = CommonLogic::ShipKind::Survey;
  std::int32_t parts = 0; // a batch of this many parts, where above none: its kind means nothing
  ModuleCost cost;
  CommonLogic::SimDuration duration;
  CommonLogic::SimTime finishes; // after the ships already queued
  std::optional<CommonLogic::ShipRefusal> refusal;

  [[nodiscard]] bool Allowed() const noexcept
  {
    return !refusal.has_value();
  }
};

/// One item of the Lab's queue (ADR-031, "research orders"): what it researches, when the Lab
/// finishes it, and what cancelling it gives back (D126). The item under way first.
struct BaseResearchEntry
{
  CommonLogic::ResearchItem item = CommonLogic::ResearchItem::SettlerShip;
  CommonLogic::SimDuration duration;
  std::optional<CommonLogic::SimTime> done; // under way: when the Lab finishes it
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

/// An item the Lab could research (ADR-031), as the Lab's sheet offers it: its branch and tier, what
/// it costs and takes, when it would be done, and, when it may not be queued, why, as the shared rules
/// give it (CommonLogic::ResearchRefusalFor) and then the stores.
struct ResearchOffer
{
  CommonLogic::ResearchItem item = CommonLogic::ResearchItem::SettlerShip;
  CommonLogic::ResearchBranch branch = CommonLogic::ResearchBranch::Reach;
  std::int32_t tier = 1;
  ModuleCost cost;
  CommonLogic::SimDuration duration;
  CommonLogic::SimTime finishes; // after the items already queued
  std::optional<CommonLogic::ResearchRefusal> refusal;

  [[nodiscard]] bool Allowed() const noexcept
  {
    return !refusal.has_value();
  }
};

/// The name of a research item on screen: "Settler ship", "Hardened shield".
[[nodiscard]] std::wstring ResearchLabel(CommonLogic::ResearchItem _item);

/// The name of a branch of the tree on screen: "Reach", "Sight", "Drive", "Guard" (D108).
[[nodiscard]] std::wstring_view BranchLabel(CommonLogic::ResearchBranch _branch) noexcept;

/// One of the base's ships (SA.3), as its report gives it, with the places it names in words.
struct BaseShip
{
  std::uint32_t ship = 0; // the universe's index for it, which a SendShip order names
  CommonLogic::ShipKind kind = CommonLogic::ShipKind::Survey;
  CommonLogic::ShipStatus status = CommonLogic::ShipStatus::Docked;
  CommonLogic::BodyId body;                 // docked or founding there; flying, where it left from
  CommonLogic::BodyId to;                   // flying: where it lands
  std::wstring place;                       // body's name
  std::wstring toPlace;                     // to's name, when flying
  std::optional<CommonLogic::SimTime> ends; // flying: when it lands; founding: when the founding is done
  CommonLogic::ShipErrand errand = CommonLogic::ShipErrand::Move;
};

/// What the send sheet is opened on (SA.3, D166): a ship, a destination, or both. From the ships
/// strip it names the ship; from the system map's "Send a ship here" it names the body; the sheet then
/// offers every send that fits. A hint that names a body lists its sends there first, and the rest after
/// them (C-04).
struct SendRequest
{
  std::optional<std::uint32_t> ship;
  std::optional<CommonLogic::BodyId> to;
  std::optional<CommonLogic::BodyId> first;
  std::int32_t thrustMilliG = CommonLogic::OWN_THRUST; // what the ships would fly at (D425)
};

/// The thrusts a ship may be sent at with _researched (D425): its own first, as OWN_THRUST, then those a
/// drive opens, the fastest first. Its own alone until a drive is researched.
[[nodiscard]] std::vector<std::int32_t> SendThrusts(const CommonLogic::ResearchedItems& _researched);

/// A thrust on a button: "As built", "1 g", "0.3 g", "0.1 g".
[[nodiscard]] std::wstring_view ThrustLabel(std::int32_t _thrustMilliG) noexcept;

/// One way to send one ship (SA.3): where, on what errand, and when it would land and what it would
/// cost, by the flight rules on the client's map; or why it cannot go, as far as the seat can tell. A
/// reason only the server knows comes back as the order's result (ADR-034).
struct SendOption
{
  std::uint32_t ship = 0;
  CommonLogic::ShipKind kind = CommonLogic::ShipKind::Survey;
  CommonLogic::BodyId to;
  std::wstring toPlace;
  CommonLogic::ShipErrand errand = CommonLogic::ShipErrand::Move;
  // A founding in another bound group, under the charter (D90): the temperament of the governor the
  // settler carries (D156). Nothing for every other send.
  std::optional<CommonLogic::Temperament> temperament;
  std::int32_t thrustMilliG = CommonLogic::OWN_THRUST; // as the request asks; its own where that is what it asks
  std::optional<CommonLogic::SimTime> lands;
  std::optional<CommonLogic::SimTime> founded; // a settler founding where it is docked flies nowhere: when it is done (D447)
  std::int64_t propellantTenths = 0;           // the flight's, and the colony's cargo of it (D146)
  std::int64_t materialsTenths = 0;            // the colony's cargo (D146); none for any other send
  std::optional<CommonLogic::SendRefusal> refusal;

  [[nodiscard]] bool Allowed() const noexcept
  {
    return !refusal.has_value();
  }
};

/// The name of a kind of ship on screen: "Survey ship", "Settler", "Guard ship".
[[nodiscard]] std::wstring ShipLabel(CommonLogic::ShipKind _kind);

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
  ComingUp,
  Hint,     // a nudge with no clock (D182): drawn as a hint, never counted as a decision
  Offer,    // an offer of the stream (D120): in a group of its own under what needs the player, uncounted (D265)
  Chronicle // the Log's way into the chronicle: its one card, whatever else the Log holds (D426)
};

/// Where a card of the rail jumps to.
struct RailJump
{
  enum class Kind : std::uint8_t
  {
    None,
    Site,   // a build site of the base on screen
    Queue,  // the build queue
    Place,  // another place: the body _index of the base's NearPlace list
    Answer, // a situation to answer: the _index-th of the seat's view's Situations() (ADR-036)
    // An offer to take or decline: the stream's _index-th opportunity (D120, ADR-033).
    Opportunity,
    Ship,      // a docked ship of the base, by its report's _index: its send sheet (SA.7)
    Standing,  // the standing answer to situations of the kind _index, alone on the answer sheet (SA.7)
    Map,       // the system map (SA.7), with contact index - 1 selected, or with 0 the newest
    Request,   // a governor's request: the universe's _index-th request (SB.6, ADR-062)
    Ground,    // the home's ground, its _index-th field selected (C-63)
    Strike,    // the report of the strike whose order is _index, over the map on its target (D420)
    Discovery, // the record of the missing radio whose key is _index, or with 0 the site at the body (D423)
    Chronicle  // everything the seat has heard, over the map (D426)
  };

  Kind kind = Kind::None;
  std::uint32_t index = 0;
  // The body whose planet screen the jump lands on (SA.8): a site's or the queue's outpost, a place's
  // body. Nothing for the base on screen, as one base alone has it.
  std::optional<CommonLogic::BodyId> body;
  // A chamberlain's hint's (D118): what is sent from the sheet it opens was prompted by it (C-01, D280).
  bool fromHint = false;
  // A site's sheet opened on the next level of this module (C-04): chosen among a free site's offers, and
  // on a built Shipyard's or Lab's Upgrade tab. Nothing for a jump that only opens the site.
  std::optional<ModuleKind> module;
  // A ship's send sheet that lists its sends to this body first (C-04): the body a hint names.
  std::optional<CommonLogic::BodyId> to;

  [[nodiscard]] friend bool operator==(const RailJump&, const RailJump&) noexcept = default;
};

/// A contact on its way to the base on screen, as the seat last heard of it (D427): what the station's sky
/// shows of a raid before it lands.
struct InboundRaid
{
  std::uint32_t contact = 0;
  std::wstring name; // as the map's tag: "ERRAND", "RAIDERS"
  CommonLogic::SimTime sighted;
  CommonLogic::SimTime reaches; // the earliest it could be there
  bool burning = false;         // its drive was lit when it was last seen, and it is in view

  [[nodiscard]] friend bool operator==(const InboundRaid&, const InboundRaid&) noexcept = default;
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
  bool changeBy = false;                         // Decision: decideBy is the last moment a standing-order change lands (ADR-036)
  bool expires = false;                          // Decision: decideBy is when an offer expires (D120, ADR-033)
  std::optional<CommonLogic::SimTime> lightLeft; // a fact from a distance: its age runs from here
  RailJump jump;
  bool surveyReady = false; // A survey hint with a planned flight to review.
  std::optional<std::uint64_t> orderId;
  bool headline = false; // News: shown above the offers, as a strike's result is on its first day (D420)
  bool threat = false;   // raiders: a raid to answer, an assault, a siege; its arrival plays the stronger cue (D329)
};

/// A governed colony's plan as the seat knows it (D101, SB.5, SB.9): from the seat's own records of its
/// plan orders (PlaceView::PlanOf), not from a report.
struct ColonyPlan
{
  CommonLogic::GovernorPlan inForce;             // the last confirmed, or the founding's default
  bool confirmed = false;                        // a plan the seat sent has been taken
  std::optional<CommonLogic::GovernorPlan> sent; // a later plan on its way, its result not yet heard
  std::wstring sendTo;                           // where the surplus goes, in words: "home"
};

/// A region a supply rule may send the surplus to: a colony the seat knows, named for its outpost's body.
struct SupplyTarget
{
  CommonLogic::PlaceId region;
  std::wstring name; // "Splint"
};

/// Home's supply rule as the seat knows it (D148, ADR-057): from the seat's own records of its rule
/// orders (PlaceView::SupplyRuleOf), not from a report. Of each plan only keepDays and sendTo mean
/// anything. Home has no rule until one is taken, and none once one is lifted (D260): it keeps all it makes.
struct SupplyRuleKnown
{
  std::optional<CommonLogic::GovernorPlan> inForce; // the last taken, unless it lifted the rule
  std::optional<CommonLogic::GovernorPlan> sent;    // a later rule on its way, its result not yet heard; one
                                                    // of SUPPLY_RULE_LIFTED_DAYS lifts it
  std::vector<SupplyTarget> targets;                // the colonies it may send to, never empty
};

/// What home's guard ships do by themselves as the seat knows it (D433, ADR-100): from the seat's own
/// records of its guard orders (PlaceView::GuardOrdersOf), not from a report, and which halves of them
/// its research has opened.
struct GuardOrdersKnown
{
  CommonLogic::GuardOrders inForce;             // the last taken, none until one is
  std::optional<CommonLogic::GuardOrders> sent; // later ones on their way, their result not yet heard
  bool relief = false;                          // Relief standing order is researched
  bool escort = false;                          // Convoy escort is researched

  /// The orders the seat last chose: those sent, or else those in force.
  [[nodiscard]] const CommonLogic::GuardOrders& Chosen() const noexcept
  {
    return sent.has_value() ? *sent : inForce;
  }
};

/// The plan in a line: "Grow · Mine 3 · keep 2 days, the rest home".
[[nodiscard]] std::wstring PlanText(const CommonLogic::GovernorPlan& _plan, const std::wstring& _sendTo);

/// What the dial builds, in words (D112).
[[nodiscard]] std::wstring_view DialText(CommonLogic::Dial _dial) noexcept;

/// Whether a governor's plan may name _kind as its project: any kind that stands away from home.
[[nodiscard]] constexpr bool IsProjectKind(ModuleKind _kind) noexcept
{
  return !CommonLogic::AtHomeOnly(_kind);
}

/// What the base view reads on one frame (SA.5): a base as the seat knows it, and the rail's items.
/// Nothing in it is the truth; the base model of SA.1 fills it through CommonLogic messages, and until
/// then a fixture does (ADR-030).
struct BaseSnapshot
{
  std::wstring place;     // "Cradle"
  std::wstring placeLine; // "Home base · moon of Hollin · home group"
  std::wstring group;     // the bound group it is in, "Hollin", where the system screen names it (D179)
  bool home = false;      // the home outpost, which the run starts on
  CommonLogic::SimTime now;
  CommonLogic::SimDuration startSinceMonday; // for the clock, as FormatClock reads it
  std::int32_t commandLevel = 1;
  std::vector<BaseSite> sites; // as many as Command allows; site 0 holds Command
  std::vector<BaseQueueEntry> queue;
  std::vector<SentBuild> sentBuilds;       // on their way, or landed and not yet heard of, in the order they were sent
  std::vector<SentWork> sentShips;         // for the Shipyard
  std::vector<SentWork> sentResearch;      // for the Lab
  std::vector<RefusedBuild> refusedBuilds; // the last word on a site, until another order is sent for it
  std::int32_t queueSlots = 0;
  std::int32_t staffNeeded = 0; // by the modules once the queue is done (D98)
  std::int32_t staffHoused = 0;
  std::int32_t powerUsedTenths = 0;          // what the works draw from the ground's power (D384; C-58)
  std::int32_t powerHeldTenths = 0;          // what Command gives it: 0 where there is no ground
  std::int32_t walls = 0;                    // the level of Defences, which take no site (D131)
  std::vector<BaseShipQueueEntry> shipQueue; // the Shipyard's, the one under way first (SA.3)
  std::int32_t berths = 0;                   // what Command and the Dock give (D97)
  std::int32_t berthsUsed = 0;               // by the base's ships and those its Shipyard is to build
  std::int32_t parts = 0;                    // the parts the home holds (D389; C-66)
  std::vector<BaseShip> ships;               // the ships whose berths it holds, in the order they were built
  std::int32_t labLevel = 0;                 // the Lab's, at home; research is ordered from its sheet (D89)
  std::vector<BaseResearchEntry> research;   // the Lab's queue, the item under way first (ADR-031)
  PoolReading pool;
  std::vector<NearPlace> nearPlaces;
  std::vector<RailItem> rail;
  // What the seat set in motion that has no card of its own and whose news is due, for the next news
  // alone (D50, C-03): ships' landings and a colony's first report, from every base.
  std::vector<RailItem> due;
  // A governed colony's (SB.3, SB.9): its governor builds by the plan, and the seat sets the plan, not
  // the builds (D101). Nothing at a base the seat runs itself.
  std::optional<ColonyPlan> plan;
  // The supply rule of a region the seat runs itself, once it knows a colony to send to (SB.4); the
  // planet screen sets it at home.
  std::optional<SupplyRuleKnown> supply;
  // What home's guard ships do by themselves, once a half of it is researched and the seat knows a colony (D433).
  std::optional<GuardOrdersKnown> guards;
  // A raid on this base as the seat last heard it (C-06, D284), for the station's states (C-17): a siege standing since
  // this hour, and the hour output returns after a sack. Nothing where neither stands.
  std::optional<CommonLogic::SimTime> siegeSince;
  std::optional<CommonLogic::SimTime> recoveringUntil;
  std::vector<InboundRaid> inbound; // the raids on their way here that the seat has heard of, the first to arrive first (D427)
  // The ships the station shows beside its own (C-18): the seat's ship at Command's lock while the seat is docked here,
  // and when the trader's ship last docked here, as the seat heard it (D125).
  bool seatDocked = false;
  // The body's radius, in metres, where the system models one (C-20): its station stands over it. Nothing for Cradle's.
  std::optional<double> bodyRadiusMeters;
  // While a settler founds here and no outpost stands yet (C-20): when the founding ends. The planet screen then shows
  // the station dark, Command alone, and nothing to order.
  std::optional<CommonLogic::SimTime> foundingEnds;
  std::optional<CommonLogic::SimTime> traderDocked;

  [[nodiscard]] std::int32_t SitesUsed() const noexcept;
  /// The entry of the queue that builds on _site, if any: one level at a time per site.
  [[nodiscard]] const BaseQueueEntry* QueuedOn(std::uint32_t _site) const noexcept;
  /// The last order sent for _site whose result the seat has not heard, if any.
  [[nodiscard]] const SentBuild* SentFor(std::uint32_t _site) const noexcept;
  /// The refusal that is the last word on _site, if it is one.
  [[nodiscard]] const RefusedBuild* RefusedOn(std::uint32_t _site) const noexcept;
};

/// What building one module's next level on a site would take and give, as the rules compute it,
/// for the site sheet. When it may not be queued, refusal says why, as SA.1's rules give it; on a free
/// site, a kind that already stands elsewhere is offered with the site it stands on instead, since an
/// outpost has one module of each kind, but for a works at home, which is offered as a second (D392).
struct SiteOffer
{
  ModuleKind kind = ModuleKind::Command;
  std::int32_t level = 0;
  ModuleCost cost;
  std::int32_t parts = 0; // from the fourth level up at home (D389; C-67)
  CommonLogic::SimDuration duration;
  std::optional<CommonLogic::SimTime> finishes; // when it would finish if queued now
  bool startsNow = false;                       // a crew is free for it
  std::int32_t staffAfter = 0;
  std::int32_t staffHoused = 0;
  std::int32_t commandLevelNeeded = 0; // for NotAllowedYet and TooFarAboveCommand
  std::vector<std::wstring> gives;     // what this level gives and unlocks
  std::optional<BuildRefusal> refusal;
  std::optional<std::uint32_t> standsOnSite; // on a free site: the kind already stands there
  bool sent = false;                         // an order for it is on its way, so that another would only be refused

  [[nodiscard]] bool Allowed() const noexcept
  {
    return !refusal.has_value() && !standsOnSite.has_value() && !sent;
  }
};

/// Where a level of a module stands on the board (Game/Station-Work.md, "The board").
enum class BoardStep : std::uint8_t
{
  Standing, // built
  Queued,   // in the build queue
  Now,      // the next level, which can be queued now
  Waiting,  // the next level, which nothing locks, but which cannot be queued now: the queue, a site, staff or goods
  Later,    // nothing locks it, and it follows the level below it
  Locked    // Command's level, research or the home holds it
};

/// One level of a module on the board, and what holds it where it is held.
struct BoardLevel
{
  std::int32_t level = 0;
  BoardStep step = BoardStep::Later;
  std::optional<BuildRefusal> lock;    // for a locked level: NotAllowedYet, TooFarAboveCommand, NotResearched or NotAtHome
  std::int32_t commandLevelNeeded = 0; // for NotAllowedYet and TooFarAboveCommand
};

/// One kind of module on the board: every level its table has (D287), what stands, and its next level
/// as a site's sheet would offer it.
struct BoardRow
{
  ModuleKind kind = ModuleKind::Command;
  std::vector<std::int32_t> standing; // each of its modules' levels, the first first; of a works, each of several (D392)
  std::vector<BoardLevel> levels;     // 1 to its highest
  std::optional<SiteOffer> next;      // its next level, on the site it would go on; none at its highest
  std::uint32_t site = WALLS;         // that site: its module's, a free one for a new module, WALLS for Defences
};

/// What can be done on a field of the ground (Game/Station-Work.md, C-61).
enum class GroundActionKind : std::uint8_t
{
  Prospect,  // spend a look of the Array on it (D379)
  Build,     // build a new Mine or Ice works on it, on the first free site (D383)
  MoveWorks, // move a Mine or an Ice works to it (D384)
  MoveFoot,  // move the foot to it, as a build (D384)
  SetRun     // set the run of the works on it (D378)
};

/// One thing the player can do on a field, allowed or not, as the ground's sheet offers it: what it
/// costs and how long it takes, what it draws of the ground's power once done, and why not. Every
/// figure is the feed's, from the rules both halves share (ADR-034).
struct GroundAction
{
  GroundActionKind kind = GroundActionKind::Prospect;
  ModuleKind module = ModuleKind::Mine;     // Build, MoveWorks: which works
  std::int32_t site = CommonLogic::NO_SITE; // Build: the site it goes on; MoveWorks, SetRun: the works'
  std::int32_t run = 0;                     // SetRun: an index of the run lengths (D378)
  ModuleCost cost;                          // Build, MoveFoot
  CommonLogic::SimDuration duration;        // Build, MoveWorks, MoveFoot: how long; SetRun: the run's length
  std::int32_t rateThousandths = 0;         // SetRun: the share of the level's rate it makes
  std::int32_t drawTenths = 0;              // Build, MoveWorks: what the works will draw; MoveFoot: what all of them will
  std::optional<BuildRefusal> refusal;      // why not, as the server will refuse it

  [[nodiscard]] bool Allowed() const noexcept
  {
    return !refusal.has_value();
  }
};

/// A Mine or an Ice works on the ground: its kind, site and level, whether it is on the move, its run
/// and when that ends, and what it draws.
struct GroundWorks
{
  ModuleKind kind = ModuleKind::Mine;
  std::int32_t site = CommonLogic::NO_SITE;
  std::int32_t level = 0; // 0 while its first level is queued
  bool moving = false;
  std::int32_t run = CommonLogic::NO_RUN;
  std::optional<CommonLogic::SimTime> runUntil;
  std::int32_t drawTenths = 0;
};

/// One field of the ground: where it lies on the disc, in thousandths of its radius; its last reading;
/// the works on it, and whether the foot stands there; and what can be done there.
struct GroundField
{
  std::int32_t index = 0;
  CommonLogic::FieldPlace place;
  std::optional<CommonLogic::FieldReading> reading;
  std::optional<GroundWorks> works;
  bool foot = false;
  std::vector<GroundAction> actions;
};

/// The ground below the home station, as its sheet shows it (D379, D384; C-61): its fields, the foot,
/// the looks the Array holds now and earns, and the power used and held. A colony has none.
struct GroundView
{
  std::vector<GroundField> fields;
  bool footMoving = false;
  std::int32_t arrayLevel = 0;
  std::int32_t looksHeld = 0;
  std::int32_t looksAtMost = 0;
  std::int32_t looksPerDay = 0;
  std::int32_t powerUsedTenths = 0;
  std::int32_t powerHeldTenths = 0;

  [[nodiscard]] bool Has() const noexcept
  {
    return !fields.empty();
  }
};

/// A run's name, by its index: "Half a day", "A day", "2 days", "4 days", "A week" (D378).
[[nodiscard]] std::wstring RunName(std::int32_t _run);

/// The few words that say why a ground action may not be done: "The Array has no look to spend."
[[nodiscard]] std::wstring GroundRefusalText(const GroundAction& _action, const BaseSnapshot& _base);

/// What holds _level, to follow "Level 5": "needs Command 3", "needs Freighter researched at the Lab".
[[nodiscard]] std::wstring LockText(ModuleKind _kind, const BoardLevel& _level);

/// The few words that say why _offer may not be queued: "Needs Command 2.", "The queue is full."
[[nodiscard]] std::wstring RefusalText(const SiteOffer& _offer, const BaseSnapshot& _base);

/// One answer to a situation, as the answer sheet offers it (ADR-036): its plain name, its one line,
/// and the rules' "Now" line where they say it would act as another (UIDesignSystem.md 6.7).
struct AnswerChoice
{
  CommonLogic::Response response = CommonLogic::Response::StandTo;
  std::wstring name;
  std::wstring line;
  std::wstring does; // drawn when it is chosen (UIDesignSystem.md 6.7, Game/Words.md 11.3)
  std::wstring risk;
  bool standing = false; // the region's standing order, as the seat knows it
};

/// What the answer sheet shows for one decision of the rail (ADR-036). Every time on it is the
/// rules': the decide-by and act-by from the seat's Briefing, and when an order sent now lands and is
/// heard, from the seat's draft.
struct AnswerOffer
{
  std::uint32_t situation = 0; // its index in the seat's view's Situations()
  CommonLogic::SituationKind kind = CommonLogic::SituationKind::UnknownContactInbound;
  std::wstring title;    // "Unknown ships heading for Cradle"
  std::wstring have;     // "At Cradle: Shield 1 · no guard ship.": what the place has, as last reported (5.4)
  std::wstring facts;    // "Strength 1 to 2, burning hard. Could reach Cradle from Thu 10:31."
  std::wstring question; // "How should Cradle meet them?"
  std::array<AnswerChoice, CommonLogic::RESPONSES_PER_SITUATION> choices;
  bool answerable = false;   // an answer sent now still lands before standing orders act
  std::wstring ifNothing;    // "If you don't decide by …, standing orders will raise the alert at Cradle at …."
  std::wstring lands;        // "Arrives there 10:12. You hear the result from 10:24."
  std::wstring standingName; // "Unknown ships heading for a place": the standing order this kind follows
  std::wstring standingLands;
  std::optional<CommonLogic::SimTime> decideBy;
  // The sheet is the standing order alone, with no situation to answer (SA.7): what a hint opens
  // before the first threat comes. Its title says what kind of situation it is for.
  bool standingOnly = false;
};

/// What the offer sheet shows for one opportunity of the rail (D120, ADR-033): what it gives and
/// costs, by the stream's figures, and when it expires, from the seat's report of it.
struct OpportunityCard
{
  std::uint32_t opportunity = 0; // the stream's index of it
  std::wstring title;            // "A derelict near Marrow"
  std::wstring gives;            // "5 materials"
  std::wstring costs;            // "1 propellant", or "Nothing"
  std::wstring note;             // how and when it is paid and carried out
  CommonLogic::SimTime expires;
  bool answerable = false; // still open, and not yet answered
  std::wstring lands;      // "Arrives there 10:12. You hear the result from 10:24."
};

/// What the request sheet shows for one request of the rail (D114, SB.6, ADR-062): what the governor
/// asks, the order it drafted for the seat to send as it is or alter (D243), and whether it can still
/// be answered. Every figure is the base model's, from the seat's report of the request.
struct RequestCard
{
  std::uint32_t request = 0; // the universe's index of it
  CommonLogic::RequestKind kind = CommonLogic::RequestKind::Reinforcements;
  std::wstring title;                               // "Marrow asks for reinforcements"
  std::wstring asks;                                // "A raid of strength 1 could reach Marrow from Mon 03:10."
  std::wstring offers;                              // the drafted order: "Send the guard ship at Cradle to Marrow."
  std::wstring note;                                // how an answer travels, and what a refusal does
  std::optional<CommonLogic::OrderRequest> drafted; // nothing when nothing can be sent now
  bool answerable = false;                          // heard, and not yet answered
  std::wstring standing;                            // where it stands: "Asks you", "Answered", "With its governor"
  bool taken = false;                               // its governor took it, and the seat may change what it did (D431)
  // The drafted order has an editor here (D243): a cargo's load split on the sheet, or the send sheet
  // for a guard docked at this base, whose fleet the send sheet reads.
  bool alterable = false;
  // A cargo's load split, in tenths: the most of each good the base can spare beyond the flight.
  std::int64_t mostMaterialsTenths = 0;
  std::int64_t mostPropellantTenths = 0;
  std::wstring lands; // "Arrives there 10:12. You hear the result from 10:24."
};

/// The few words that say why _offer may not be ordered: "Needs Guard ship researched at the Lab."
[[nodiscard]] std::wstring ShipRefusalText(const ShipOffer& _offer, const BaseSnapshot& _base);

/// The few words that say why _offer may not be researched: "Needs Lab 2.", "Needs Settler ship first."
[[nodiscard]] std::wstring ResearchRefusalText(const ResearchOffer& _offer, const BaseSnapshot& _base);

/// What the Lab says once research has ended (D109): when the tree is done, and when every item it
/// lists is researched (ResearchEnded).
inline constexpr std::wstring_view RESEARCH_ENDED_TEXT = L"Every item is researched.";

/// Whether the Lab lists _item (D266, P-02): only an item whose rule exists in the build. The eight are
/// the settler ship, the freighter and the guard ship, which their ships need (ShipKind); the
/// freighter again, Deep array and Dug-in defences, which the Shipyard, the Array and the Shield need
/// from a level on (ResearchNeededFor); and the Governor's charter, which a founding in another bound
/// group needs (D90); and the Low-thrust and Hard-burn drives, which a thrust other than a ship's own needs
/// (D425). The five others are hidden until a rule backs them; the research tree and the
/// save still hold them.
[[nodiscard]] bool LabListsItem(CommonLogic::ResearchItem _item) noexcept;

/// Whether research has ended as the Lab shows it: _offers, the items it lists, are some, and every
/// one is researched. The tree's own end (D109) needs all thirteen, and the five it does not list are
/// never offered, so the Lab ends with the eight (P-02; the owner's decision, D287).
[[nodiscard]] bool ResearchEnded(std::span<const ResearchOffer> _offers) noexcept;

/// What a base can strike a place with (D419): the guard ships docked there, and what its survey said
/// holds the place. The sheet's figures are all read from here and from PreviewStrike.
struct StrikeOffer
{
  std::wstring fromPlace;
  std::wstring targetPlace;
  CommonLogic::BodyId target;
  std::vector<std::uint32_t> ships;       // the guard ships docked at the base, ascending
  std::int32_t guardPoints = 0;           // what held the place when it was surveyed, or after the last strike
  CommonLogic::SimTime surveyed;          // when that was
  bool struck = false;                    // a strike said so, after the survey (D420)
  bool watched = false;                   // a buoy there tells when it changes, so it is no older than the light (D432)
  std::int64_t propellantSpareTenths = 0; // what the base's region holds above its reserve
  std::vector<std::int32_t> thrusts = {CommonLogic::MILLI_G_PER_G}; // what they may fly at, the fastest first (D425)
  bool canRunDark = false; // the drive is researched, and the way there is long enough to coast (D434)
};

/// What a base has to inspect the site at a body with (D423): the survey ship docked there, or when the one at
/// work there is done.
struct InspectOffer
{
  std::optional<std::uint32_t> ship;
  std::optional<CommonLogic::SimTime> ends;
  std::int64_t propellantSpareTenths = 0; // what the base's region holds above its reserve
};

/// What the player chose on the strike sheet (D40, D419): the first _ships of the offer's ships go.
struct StrikeChoice
{
  std::size_t ships = 0;
  std::int32_t thrustMilliG = CommonLogic::MILLI_G_PER_G;
  bool runsDark = false; // at 1 g and then dark (D434)
  CommonLogic::AcceptedOdds odds = CommonLogic::DEFAULT_ACCEPTED_ODDS;
  CommonLogic::EndCondition end = CommonLogic::EndCondition::ReturnAfterEngagement;

  [[nodiscard]] friend bool operator==(const StrikeChoice&, const StrikeChoice&) noexcept = default;
};

/// The most raiders _ships guard ships fight at _odds, landing dark or not (D434); nothing where they
/// fight any number.
[[nodiscard]] std::optional<std::int32_t> MostFought(std::size_t _ships, CommonLogic::AcceptedOdds _odds, bool _runsDark = false) noexcept;

/// The few words that say why _option may not be sent: "It is a survey ship: it cannot found."
[[nodiscard]] std::wstring SendRefusalText(const SendOption& _option);

/// What a send does, in a few words: "Survey Veil", "Found on Veil", "Go to Veil".
[[nodiscard]] std::wstring SendErrandText(const SendOption& _option);

/// What the base view may ask of the base model. Each is the model's, reached through a host; an
/// empty one does nothing.
struct BaseOrders
{
  /// The answer sheet of the _index-th situation of the seat's view, while it can be answered or its
  /// standing order changed; nothing otherwise.
  std::function<std::optional<AnswerOffer>(std::uint32_t)> answerOffer;
  /// Sends _response as the answer to the _index-th situation (OrderKind::Answer). True when sent.
  std::function<bool(std::uint32_t, CommonLogic::Response)> answer;
  /// Makes _response the standing answer to the _index-th situation's kind, in its region
  /// (OrderKind::SetStandingAnswer). True when sent.
  std::function<bool(std::uint32_t, CommonLogic::Response)> standing;
  /// The answer sheet of the standing answer alone to situations of _kind in the home region (SA.7);
  /// nothing when the seat has no region to send it to.
  std::function<std::optional<AnswerOffer>(CommonLogic::SituationKind)> standingOffer;
  /// Makes _response the standing answer to situations of its kind in the home region. True when sent.
  std::function<bool(CommonLogic::Response)> setStanding;
  /// The offer sheet of the stream's _index-th opportunity, while the seat has heard of it; nothing
  /// otherwise (D120, ADR-033).
  std::function<std::optional<OpportunityCard>(std::uint32_t)> opportunityCard;
  /// Takes the _index-th opportunity, or declines it (OrderKind::TakeOpportunity,
  /// DeclineOpportunity). True when sent.
  std::function<bool(std::uint32_t, bool)> answerOpportunity;
  /// The request sheet of the universe's _index-th request, while the seat has heard of it; nothing
  /// otherwise (SB.6, ADR-062).
  std::function<std::optional<RequestCard>(std::uint32_t)> requestCard;
  /// Sends _order for the _index-th request, the drafted one or one the seat altered from it, and the
  /// answer "sent" to its governor (D243). True when both were sent.
  std::function<bool(std::uint32_t, const CommonLogic::OrderRequest&)> sendForRequest;
  /// Sends the answer _answer alone to the _index-th request: refused, for a founding granted, or sent
  /// once the seat has sent the order from its own editor (D243). True when sent.
  std::function<bool(std::uint32_t, CommonLogic::RequestAnswer)> answerRequest;
  /// The ships the Shipyard could build now: every kind it builds, allowed or not (SA.3).
  std::function<std::vector<ShipOffer>()> shipOffers;
  /// Orders a ship of _kind at the Shipyard. True when the order was sent.
  std::function<bool(CommonLogic::ShipKind)> orderShip;
  std::function<bool()> orderParts; // a batch of parts at the home's Shipyard (C-67)
  /// Cancels the ship at _place in the Shipyard's queue, with D126's refund. True when sent.
  std::function<bool(std::uint32_t)> cancelShip;
  /// Every item of the tree, branch by branch, as the Lab could research it now, allowed or not
  /// (ADR-031). Empty away from home, where no Lab stands (D89).
  std::function<std::vector<ResearchOffer>()> researchOffers;
  /// Queues _item at the Lab (OrderKind::StartResearch). True when the order was sent.
  std::function<bool(CommonLogic::ResearchItem)> startResearch;
  /// Takes _item out of the Lab's queue, with D126's refund (OrderKind::CancelResearch). True when sent.
  std::function<bool(CommonLogic::ResearchItem)> cancelResearch;
  /// Every send that fits _request: each docked ship of the base to each body, on each errand its kind
  /// does, allowed or not (SA.3, D166).
  std::function<std::vector<SendOption>(const SendRequest&)> sendOptions;
  /// Sends _ship to _to on _errand, with a governor of _temperament where it founds a colony or
  /// carries a new governor to one (OrderKind::SendShip). True when the order was sent.
  std::function<bool(std::uint32_t, CommonLogic::BodyId, CommonLogic::ShipErrand, CommonLogic::Temperament, std::int32_t)> sendShip;
  std::vector<std::int32_t> sendThrusts = {CommonLogic::OWN_THRUST}; // what a ship may be sent at (D425)

  /// What the base can strike a surveyed raiders' base with (D419); nothing where there is nothing to strike
  /// or no guard ship is docked.
  std::function<std::optional<StrikeOffer>(CommonLogic::BodyId)> strikeOffer;
  /// The moments and the price of a strike on the place as chosen, sent now, for a seat at the body given.
  std::function<std::optional<CommonLogic::StrikePreview>(const StrikeOffer&, const StrikeChoice&, CommonLogic::BodyId)> strikePreview;
  /// Sends the strike as one order (OrderKind::Operation). True when it was sent.
  std::function<bool(const StrikeOffer&, const StrikeChoice&)> sendStrike;

  /// What this base has at the body to inspect its site with (D423).
  std::function<InspectOffer(CommonLogic::BodyId)> inspectOffer;

  /// Every module that could go on _site: its next level, allowed or not.
  std::function<std::vector<SiteOffer>(std::uint32_t)> offers;
  /// Every kind of module and every level of it, as the board shows them.
  std::function<std::vector<BoardRow>()> board;
  /// The ground below the home station, and what can be done on each field (C-61); empty elsewhere.
  std::function<GroundView()> ground;
  /// Sends _action on _field: a look, a build, a move or a run. True when the order was sent.
  std::function<bool(std::int32_t, const GroundAction&)> groundAct;
  /// Queues the next level of _kind on _site. True when the model accepted it.
  std::function<bool(std::uint32_t, ModuleKind)> enqueue;
  /// Cancels the build of _kind in the queue, with D126's refund. True when there was one.
  std::function<bool(ModuleKind)> cancel;
  /// Cancels the build of _kind on _site, which names a works among several (D392); without it, cancel.
  std::function<bool(std::uint32_t, ModuleKind)> cancelAt;
  /// Sets the works on _site on the run _run, an index into RUN_MINUTES (OrderKind::SetRun; C-59, D378).
  /// True when the order was sent.
  std::function<bool(std::uint32_t, std::int32_t)> setRun;
  /// The looks the home's Array holds now, to point it at the sky (C-63); nothing where no Array stands
  /// on a ground.
  std::function<std::optional<std::int32_t>()> skyLooks;
  /// Points the home's Array at the group of _body, for a look (OrderKind::PointArray; C-63). True when
  /// the order was sent.
  std::function<bool(CommonLogic::BodyId)> pointArray;

  [[nodiscard]] std::vector<SiteOffer> Offers(std::uint32_t _site) const
  {
    return offers ? offers(_site) : std::vector<SiteOffer>{};
  }
  [[nodiscard]] std::vector<BoardRow> Board() const
  {
    return board ? board() : std::vector<BoardRow>{};
  }
  [[nodiscard]] GroundView Ground() const
  {
    return ground ? ground() : GroundView{};
  }
  bool GroundAct(std::int32_t _field, const GroundAction& _action) const
  {
    return groundAct ? groundAct(_field, _action) : false;
  }
  bool Enqueue(std::uint32_t _site, ModuleKind _kind) const
  {
    return enqueue ? enqueue(_site, _kind) : false;
  }
  bool Cancel(ModuleKind _kind) const
  {
    return cancel ? cancel(_kind) : false;
  }
  bool CancelAt(std::uint32_t _site, ModuleKind _kind) const
  {
    return cancelAt ? cancelAt(_site, _kind) : Cancel(_kind);
  }
  bool SetRun(std::uint32_t _site, std::int32_t _run) const
  {
    return setRun ? setRun(_site, _run) : false;
  }
  [[nodiscard]] std::optional<std::int32_t> SkyLooks() const
  {
    return skyLooks ? skyLooks() : std::nullopt;
  }
  bool PointArray(CommonLogic::BodyId _body) const
  {
    return pointArray ? pointArray(_body) : false;
  }
  [[nodiscard]] std::optional<AnswerOffer> AnswerOfferFor(std::uint32_t _situation) const
  {
    return answerOffer ? answerOffer(_situation) : std::nullopt;
  }
  bool Answer(std::uint32_t _situation, CommonLogic::Response _response) const
  {
    return answer ? answer(_situation, _response) : false;
  }
  bool Standing(std::uint32_t _situation, CommonLogic::Response _response) const
  {
    return standing ? standing(_situation, _response) : false;
  }
  [[nodiscard]] std::optional<AnswerOffer> StandingOfferFor(CommonLogic::SituationKind _kind) const
  {
    return standingOffer ? standingOffer(_kind) : std::nullopt;
  }
  bool SetStanding(CommonLogic::Response _response) const
  {
    return setStanding ? setStanding(_response) : false;
  }
  [[nodiscard]] std::optional<OpportunityCard> OpportunityCardFor(std::uint32_t _opportunity) const
  {
    return opportunityCard ? opportunityCard(_opportunity) : std::nullopt;
  }
  bool AnswerOpportunity(std::uint32_t _opportunity, bool _take) const
  {
    return answerOpportunity ? answerOpportunity(_opportunity, _take) : false;
  }
  [[nodiscard]] std::optional<RequestCard> RequestCardFor(std::uint32_t _request) const
  {
    return requestCard ? requestCard(_request) : std::nullopt;
  }
  bool SendForRequest(std::uint32_t _request, const CommonLogic::OrderRequest& _order) const
  {
    return sendForRequest ? sendForRequest(_request, _order) : false;
  }
  bool AnswerRequest(std::uint32_t _request, CommonLogic::RequestAnswer _answer) const
  {
    return answerRequest ? answerRequest(_request, _answer) : false;
  }
  [[nodiscard]] std::vector<ShipOffer> ShipOffers() const
  {
    return shipOffers ? shipOffers() : std::vector<ShipOffer>{};
  }
  bool OrderShip(CommonLogic::ShipKind _kind) const
  {
    return orderShip ? orderShip(_kind) : false;
  }
  bool OrderParts() const
  {
    return orderParts ? orderParts() : false;
  }
  bool CancelShip(std::uint32_t _place) const
  {
    return cancelShip ? cancelShip(_place) : false;
  }
  [[nodiscard]] std::vector<ResearchOffer> ResearchOffers() const
  {
    return researchOffers ? researchOffers() : std::vector<ResearchOffer>{};
  }
  bool StartResearch(CommonLogic::ResearchItem _item) const
  {
    return startResearch ? startResearch(_item) : false;
  }
  bool CancelResearch(CommonLogic::ResearchItem _item) const
  {
    return cancelResearch ? cancelResearch(_item) : false;
  }
  [[nodiscard]] std::vector<SendOption> SendOptions(const SendRequest& _request) const
  {
    return sendOptions ? sendOptions(_request) : std::vector<SendOption>{};
  }
  bool SendShip(std::uint32_t _ship, CommonLogic::BodyId _to, CommonLogic::ShipErrand _errand,
                CommonLogic::Temperament _temperament = CommonLogic::Temperament::Steady,
                std::int32_t _thrustMilliG = CommonLogic::OWN_THRUST) const
  {
    return sendShip ? sendShip(_ship, _to, _errand, _temperament, _thrustMilliG) : false;
  }

  /// A governed colony's plan orders (SB.9): when a plan sent now reaches its governor and its result is
  /// heard, in words, and sending _plan whole (OrderKind::SetPlan). True when sent.
  std::function<std::wstring()> planLands;
  std::function<bool(const CommonLogic::GovernorPlan&)> setPlan;
  [[nodiscard]] std::wstring PlanLands() const
  {
    return planLands ? planLands() : std::wstring{};
  }
  bool SetPlan(const CommonLogic::GovernorPlan& _plan) const
  {
    return setPlan ? setPlan(_plan) : false;
  }

  /// The supply rule of a region the seat runs itself (SB.4, ADR-057): when a rule sent now lands and
  /// its result is heard, in words, and sending one to keep _keepDays and send the rest to _sendTo
  /// (OrderKind::SetSupplyRule). True when sent.
  std::function<std::wstring()> supplyRuleLands;
  std::function<bool(std::int32_t, CommonLogic::PlaceId)> setSupplyRule;
  [[nodiscard]] std::wstring SupplyRuleLands() const
  {
    return supplyRuleLands ? supplyRuleLands() : std::wstring{};
  }
  bool SetSupplyRule(std::int32_t _keepDays, CommonLogic::PlaceId _sendTo) const
  {
    return setSupplyRule ? setSupplyRule(_keepDays, _sendTo) : false;
  }

  /// What home's guard ships do by themselves (D433, ADR-100): when an order sent now lands and its result
  /// is heard, in words, and sending one (OrderKind::SetGuardOrders). True when sent.
  std::function<std::wstring()> guardOrdersLand;
  std::function<bool(const CommonLogic::GuardOrders&)> setGuardOrders;
  [[nodiscard]] std::wstring GuardOrdersLand() const
  {
    return guardOrdersLand ? guardOrdersLand() : std::wstring{};
  }
  bool SetGuardOrders(const CommonLogic::GuardOrders& _guards) const
  {
    return setGuardOrders ? setGuardOrders(_guards) : false;
  }
};

} // namespace GameApp
