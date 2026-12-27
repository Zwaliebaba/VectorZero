#pragma once

#include "Catalogue.h"
#include "Ids.h"
#include "Module.h"
#include "OutpostState.h"
#include "ResearchTree.h"
#include "ShipKind.h"
#include "SimTime.h"
#include "StarSystem.h"

#include <array>
#include <cstddef>
#include <cstdint>
#include <optional>
#include <vector>

namespace CommonLogic
{

class PlaceView;

/// The chamberlain's hints (D118, SA.7, ADR-042): the steps of D184's first session, D118's first
/// encounters with old light and a threat, and stage B's firsts (SB.11, ADR-070). Their order here is
/// the order they are shown in, so the values are not saved anywhere and may be renumbered.
enum class HintKind : std::uint8_t
{
  Threat,         // the first threat: unknown ships inbound, and what the standing order will do
  OldLight,       // the first old light: what is seen of the contact is hours old
  Shield,         // Shield 1 against the first threat, which needs no research (D133, D136, D261)
  FirstRun,       // the first run set: a works whose run has ended, or ends before the next visit (D378; C-63)
  FirstBuild,     // the first build: a Shipyard on a free site (D184, reordered by D262)
  SurveyShip,     // a survey ship, built and sent to the nearest body not yet surveyed
  Array,          // Array 1 on a free site
  Lab,            // a Lab on a free site, which opens research
  Mine,           // Mine 2, last of the first session's builds (D262)
  Research,       // the first research: the settler ship, then the guard ship (D190)
  StandingAnswer, // a standing answer for unknown ships (D50's first session)
  SurveyOnward,   // the survey ship on from its first survey to the next body, Marrow (D192)
  FirstLook,      // the first look spent: a field of the ground read by the Array (D379; C-63)
  FirstMove,      // the first works moved: to a read field that holds more of its good (D384; C-63)
  DugIn,          // walls for the raid after the scout: Defences 1, Dug-in defences, then Defences 2 (D135, D136, D261)
  FirstRequest,   // the first governor's request heard: send it, alter it or refuse it (D114, D243)
  Charter,        // the Reach research to the governor's charter, then a settler sent to found in another group (D90, D108)
  FirstFarReport, // the first colony's first report: as old as its light, and its plan set on its planet screen (D93, D101)
  FirstConvoy     // the seat's first cargo, on its way between groups (D148, SB.6)
};

inline constexpr std::size_t HINT_KIND_COUNT = 19;

/// The research step's two items, in the order they are queued (D190): the settler ship, then the
/// guard ship, which is what meets the day-3 scout.
inline constexpr std::array<ResearchItem, 2> FIRST_SESSION_RESEARCH = {ResearchItem::SettlerShip, ResearchItem::GuardShip};

/// The charter hint's research, in Reach's order (D108): each needs the one before it.
inline constexpr std::array<ResearchItem, 3> REACH_RESEARCH = {ResearchItem::SettlerShip, ResearchItem::Freighter,
                                                               ResearchItem::GovernorsCharter};

/// The dug-in hint's research, in the Guard branch's order: Dug-in defences needs the guard ship's.
inline constexpr std::array<ResearchItem, 2> DUG_IN_RESEARCH = {ResearchItem::GuardShip, ResearchItem::DugInDefenses};

/// The Defences level the dug-in hint raises the walls to: two dug-in points, which hold a raid of two
/// points on their own, there first, whatever the die (D135, D136). A guard in front of them would
/// take the raid's losses first and be lost.
inline constexpr std::int32_t DUG_IN_DEFENSES_LEVEL = 2;

/// The Ice Works level the charter hint raises home to while it waits (D261): the settler and its
/// send take propellant from home, which Ice Works 1 makes only a unit a day beyond its use.
inline constexpr std::int32_t CHARTER_ICE_WORKS_LEVEL = 4;

/// The first run's hint (C-63): it shows for a works whose run has ended, or ends within this many hours,
/// which a player who comes twice a day would not be back before (D376), and names the half-day run.
inline constexpr std::int64_t FIRST_RUN_AHEAD_HOURS = 12;

/// The first move's hint (C-63): it shows once a read field the works may move to holds at least this
/// share of what the works' own field was read to hold of its good, in hundredths.
inline constexpr std::int32_t FIRST_MOVE_GAIN_HUNDREDTHS = 115;

/// Never more than this many hints at once (SA.7).
inline constexpr std::size_t MAX_SHOWN_HINTS = 2;

/// What a hint points at: the one thing a tap on it opens, and what the player would do there.
enum class HintPoint : std::uint8_t
{
  Module,    // the next level of `module` at the home outpost, on `site`
  Ship,      // a ship of `shipKind` at the home outpost's Shipyard, on its `site`
  ShipQueue, // the Shipyard on `site`, where the ship it waits for is building: nothing to do but wait
  Send,      // the docked ship `ship` of the home outpost, from `from` to `to`
  Research,  // the Lab on `site`, where `research` is to be queued
  Standing,  // the standing answer to situations of `situationKind` in `region`
  Situation, // the `situation`-th of the view's Situations(), to answer it
  Contact,   // the contact `contact` on the map
  Request,   // the governor's request `request`, from the colony on `to`, to answer it
  Outpost,   // the planet screen of the player's base on `to`
  Parts,     // a batch of parts at the home outpost's Shipyard on `site`, for the next level of `module` (D389; C-66)
  Run,       // the works `module` on `site`, on `field` of the ground, to be set on `run` (C-63)
  Look,      // `field` of the ground, for a look of the Array (C-63)
  Move       // the works `module` on `site`, to be moved to `field` of the ground (C-63)
};

/// One hint shown, and what it points at. Only the fields its point names are set.
struct ChamberlainHint
{
  HintKind kind = HintKind::FirstBuild;
  HintPoint point = HintPoint::Module;
  ModuleKind module = ModuleKind::Command;
  std::int32_t site = NO_SITE;
  ShipKind shipKind = ShipKind::Survey;
  std::uint32_t ship = 0;
  BodyId from; // Send: where the ship is docked
  BodyId to;
  PlaceId region;
  SituationKind situationKind = SituationKind::UnknownContactInbound;
  std::uint32_t situation = 0;
  ForceId contact;
  ResearchItem research = ResearchItem::SettlerShip;
  ShipErrand errand = ShipErrand::Move; // Send: what the ship does there
  // Module, Research and Send: nothing to do but wait, for the level or item under way, for the stores to
  // hold the send's goods, or for the survey ship to land where it flies, which is then its to.
  bool waiting = false;
  std::uint32_t request = 0;
  std::optional<SimTime> at; // Outpost, for a cargo: when it lands
  // Send, for a founding, the goods it takes from home; Outpost, for a cargo, what it carries.
  std::int64_t materialsTenths = 0;
  std::int64_t propellantTenths = 0;
  std::int32_t field = NO_FIELD; // Run, Look and Move: the field of the home's ground
  std::int32_t run = NO_RUN;     // Run: an index into RUN_MINUTES

  [[nodiscard]] friend bool operator==(const ChamberlainHint&, const ChamberlainHint&) noexcept = default;
};

/// The body nearest _from at _now, other than _from and _home, that the seat whose view is _view has
/// no survey of: where a survey ship goes next. From Cradle that is Veil (D184); from Veil, once it
/// is surveyed, Marrow (D192). No body is named: the map's positions choose.
[[nodiscard]] std::optional<BodyId> NextSurveyTarget(const PlaceView& _view, const StarSystem& _system, BodyId _from, BodyId _home,
                                                     SimTime _now);

/// The hints shown at _now to the seat whose view is _view, at most MAX_SHOWN_HINTS, in HintKind's
/// order, read from the first outpost of the view (the home outpost) and the client's own _system.
///
/// They hold no state of their own (ADR-042): each is shown from its trigger until its done
/// condition, and both are read from what the seat has heard and the orders it has sent, which the
/// view keeps and the save keeps with it. Every done condition reads only what never goes back: an
/// order once sent, a level once reached, a situation once heard or ended. So a hint that has left
/// the rail never comes back, and a run restored from its save shows the same hints.
[[nodiscard]] std::vector<ChamberlainHint> ChamberlainHintsAt(const PlaceView& _view, const StarSystem& _system, SimTime _now);

/// Every hint whose trigger has fired and whose done condition has not been met at _now, before the
/// cut to MAX_SHOWN_HINTS: what the tests read.
[[nodiscard]] std::vector<ChamberlainHint> PendingHintsAt(const PlaceView& _view, const StarSystem& _system, SimTime _now);

/// What the charter's expedition still lacks (C-03, P-03): its settler docked at home and bound to found
/// in another group, and the goods its send takes from home (the colony's cargo and the flight's
/// propellant, D45) that home's stores do not hold above their reserves at _now. The charter hint's own
/// reading of the send. Nothing before the settler is docked, once a far founding is sent or a base
/// there heard of, or once home holds the goods.
struct ExpeditionShort
{
  BodyId to;
  std::uint32_t ship = 0;
  std::int64_t materialsTenths = 0; // short of what the send takes; 0 where home holds enough
  std::int64_t propellantTenths = 0;
};
[[nodiscard]] std::optional<ExpeditionShort> ExpeditionShortAt(const PlaceView& _view, const StarSystem& _system, SimTime _now);

} // namespace CommonLogic
