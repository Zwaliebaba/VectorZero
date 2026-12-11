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
  FirstBuild,     // the first build: Mine 2, then a Shipyard on a free site (D184)
  SurveyShip,     // a survey ship, built and sent to the nearest body not yet surveyed
  Array,          // Array 1 on a free site
  Lab,            // a Lab on a free site, which opens research
  Research,       // the first research: the settler ship, then the guard ship (D190)
  StandingAnswer, // a standing answer for unknown ships (D50's first session)
  SurveyOnward,   // the survey ship on from its first survey to the next body, Marrow (D192)
  FirstRequest,   // the first governor's request heard: send it, alter it or refuse it (D114, D243)
  Charter,        // the Reach research to the governor's charter, then a settler sent to found in another group (D90, D108)
  FirstFarReport, // the first colony's first report: as old as its light, and its plan set on its planet screen (D93, D101)
  FirstConvoy     // the seat's first cargo, on its way between groups (D148, SB.6)
};

inline constexpr std::size_t HINT_KIND_COUNT = 13;

/// The research step's two items, in the order they are queued (D190): the settler ship, then the
/// guard ship, which is what meets the day-3 scout.
inline constexpr std::array<ResearchItem, 2> FIRST_SESSION_RESEARCH = {ResearchItem::SettlerShip, ResearchItem::GuardShip};

/// The charter hint's research, in Reach's order (D108): each needs the one before it.
inline constexpr std::array<ResearchItem, 3> REACH_RESEARCH = {ResearchItem::SettlerShip, ResearchItem::Freighter,
                                                               ResearchItem::GovernorsCharter};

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
  Outpost    // the planet screen of the player's base on `to`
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
  // Module, Research and Send: nothing to do but wait, for the level or item under way, or for the
  // stores to hold the send's goods.
  bool waiting = false;
  std::uint32_t request = 0;
  std::optional<SimTime> at; // Outpost, for a cargo: when it lands
  // Send, for a founding, the goods it takes from home; Outpost, for a cargo, what it carries.
  std::int64_t materialsTenths = 0;
  std::int64_t propellantTenths = 0;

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

} // namespace CommonLogic
