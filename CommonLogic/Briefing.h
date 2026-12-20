#pragma once

#include "Desk.h"
#include "Ids.h"
#include "PlaceView.h"
#include "SimTime.h"
#include "Situation.h"
#include "StarSystem.h"

#include <cstddef>
#include <cstdint>
#include <optional>
#include <vector>

namespace CommonLogic
{

// The Briefing of UIDesignSystem.md 6.2: the desk of MvpPlan 3.5 regrouped into five groups, with
// the raid card, "Yours to change" and the next news. Like the desk (ADR-013) it is worked out from
// the seat's view and nothing else, on every frame, and nothing is stored.

/// The Briefing's five groups, in the order the page lists them (UIDesignSystem.md 6.2).
enum class BriefingGroup : std::uint8_t
{
  NeedsYou = 0,      // an order still reaches it, and its window is long enough to wait for the player
  YoursToChange = 1, // its window is too short to wait for the player, and a standing-order change sent now still lands in time
  InMotion = 2,      // the player's operations, and orders not yet heard to be done
  HandledForYou = 3, // what standing orders did, and what the player could no longer reach
  WorthALook = 4     // opportunities
};

/// What a card stands for.
enum class CardKind : std::uint8_t
{
  Raid,             // one region's open "unknown contact inbound" situations raised by one contact, with their help
  RaidOver,         // a raid whose every situation has ended, folded into one card of what standing orders did
  Situation,        // one situation
  Operation,        // an operation in motion
  Order,            // an order in flight that is not an operation
  LastTransmission, // a settlement fell, and said so
  Opportunity
};

/// When standing orders act on a situation, as the seat can work it out, and whether it worked it
/// out itself rather than heard it reported.
struct ActBy
{
  SimTime at;
  bool estimated = false;
};

/// The act-by of _situation as the seat knows it: what its governor reported, or, for a situation
/// about a settlement whose governor reported none, the seat's own bound. This is the one place the
/// Briefing reads act-by, and it reads it as the desk does (ADR-013), so that when the governor's
/// act-by is corrected both move together. None when nothing bounds it.
[[nodiscard]] std::optional<ActBy> ActByOf(const PlaceView& _view, const Situation& _situation, const StarSystem& _system);

/// One card of the Briefing.
struct BriefingCard
{
  BriefingGroup group = BriefingGroup::NeedsYou;
  CardKind kind = CardKind::Situation;
  PlaceId region;

  /// Raid, RaidOver and Situation: the situations it stands for, as indices into the view's
  /// Situations(). A raid card lists its "unknown contact inbound" situations, one per threatened
  /// place, by act-by; a raid that is over lists every situation of the raid, in the order heard.
  std::vector<std::size_t> situations;

  /// Raid: the "settlement threatened" situations of the same region about the same places, raised
  /// at the same moment: the help standing orders would send (UIDesignSystem.md 6.7).
  std::vector<std::size_t> help;

  /// Raid and RaidOver: the contact. A siege's card: the contact of the raid it carries on (D163).
  std::optional<ForceId> contact;

  /// RaidOver: when its last situation ended, there.
  std::optional<SimTime> ended;

  /// RaidOver: the inbound situation that ended last, as an index into the view's Situations(), and
  /// why it ended as the seat came to know it (A-15): its governor's reason, or, for a contact a
  /// shadow named, what the seat's own track of it showed after.
  std::optional<std::size_t> lastInbound;
  SituationEnd endedBecause = SituationEnd::Unrecorded;

  /// RaidOver, a raider that arrived: when its place's word from after the arrival was sent, there,
  /// and whether that word told of a fight.
  std::optional<SimTime> placeWord;
  bool fought = false;

  /// RaidOver: its siege ended in a sack at home, the raiders leaving with what they took (D167).
  /// lastTransmission is then the sack's, and the sack is not a card of its own.
  bool sacked = false;

  /// RaidOver: its siege ended with a settlement of it fallen or scuttled (the owner's answer of 14
  /// December 2026). lastTransmission is then that settlement's, which is not a card of its own.
  bool lost = false;

  /// Needs you and Yours to change: the earliest act-by of what it stands for.
  std::optional<SimTime> actBy;
  bool actByEstimated = false;

  /// Needs you: decide by, the latest an answer can leave the seat and land before act-by. Yours to
  /// change: change by, the same for a standing-order change. None when nothing bounds it.
  std::optional<SimTime> decideBy;

  /// Handled for you: what became of the report (ADR-013's kinds).
  std::optional<RegionReportKind> report;

  /// LastTransmission: its index in the view's LastTransmissions().
  std::size_t lastTransmission = 0;

  /// Operation, Order: the order's id. Opportunity: the operation drafted for it.
  std::uint64_t order = 0;

  /// Operation: when its next report is due, and whether that has passed. Order: when its result is
  /// due to be known.
  std::optional<SimTime> due;
  bool overdue = false;
};

/// The seat's Briefing (UIDesignSystem.md 6.2).
struct Briefing
{
  std::vector<BriefingCard> cards; // group by group, in BriefingGroup's order

  /// The earliest moment after now at which anything the player set in motion is due to report, or
  /// a decision falls due (UIDesignSystem.md 6.2). None when there is none.
  std::optional<SimTime> nextNews;

  [[nodiscard]] std::size_t CountOf(BriefingGroup _group) const noexcept;
};

/// The Briefing, from the seat's _view and nothing else, read against what the desk is read against.
///
/// - The desk's decisions are "Needs you", with their leave-by as decide by.
/// - A short-window report is "Yours to change" while an order sent now lands before its act-by, with
///   change by the latest such an order can leave; after that it is "Handled for you".
/// - The open "unknown contact inbound" situations of one region and one contact among those two
///   groups are one raid card, which takes in the "settlement threatened" situations of that region
///   about the same places raised at the same moment. It needs you when any of its places does.
/// - "Needs you" is ordered by decide by and "Yours to change" by change by, the earliest first,
///   with what has none last; "In motion" lists the operations as the desk does, then every other
///   order not yet heard to be done, by id; "Handled for you" is the desk's region lines, region by
///   region; "Worth a look" is the opportunities.
/// - A raid that is over is one "Handled for you" card (UIDesignSystem.md 6.2): once every "unknown
///   contact inbound" situation one contact raised in a region has ended, those situations, and the
///   region's "settlement threatened" and "settlement under assault" situations about the same
///   places opened from the raid's first sighting to its end, fold into one card where the first of
///   them stood.
[[nodiscard]] Briefing ReadBriefing(const PlaceView& _view, const StarSystem& _system, const DeskInputs& _inputs);

/// The next news (UIDesignSystem.md 6.2): the earliest moment after _now among every report due of an
/// operation in motion, every acknowledgement and result not yet heard of an order in flight, and
/// every decide by of a "Needs you" card.
[[nodiscard]] std::optional<SimTime> NextNews(const PlaceView& _view, const std::vector<BriefingCard>& _cards, SimTime _now);

} // namespace CommonLogic
