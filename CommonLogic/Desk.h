#pragma once

#include "Ids.h"
#include "Ledger.h"
#include "PlaceView.h"
#include "SimTime.h"
#include "StarSystem.h"
#include "Tuning.h"

#include <cstddef>
#include <cstdint>
#include <optional>
#include <span>
#include <variant>
#include <vector>

namespace CommonLogic
{

/// The four groups of the desk, in the order the desk lists them (MvpPlan 3.5).
enum class DeskGroup : std::uint8_t
{
  InMotion = 0,          // the player's operations, each with its next report due
  Decide = 1,            // situations an order can still reach, by when the order must leave
  HandledByDoctrine = 2, // one line per region, opening to its reports
  Optional = 3           // opportunities, each an operation already filled in
};

/// What the desk's first group is fed: one of the player's operations in motion, and the next report
/// it is expected to send. The operations themselves are S4.6's; whoever holds them gives the desk
/// one of these for each.
struct InMotion
{
  std::uint64_t operation = 0; // the operation, by the id its owner gives it
  std::uint32_t report = 0;    // which of its expected reports is next, in the operation's own count
  std::optional<SimTime> due;  // when that report is due to reach the seat; none when none is expected
};

/// What the desk's fourth group is fed: an opportunity, by the id of the operation drafted for it.
struct Opportunity
{
  std::uint64_t operation = 0;
};

/// One of the empire's regions, and where its governor is: the desk works out from it when an order
/// must leave the seat to land there in time.
struct DeskRegion
{
  PlaceId region;
  BodyId governor;
};

/// Group 1: an operation, and whether its next report is overdue: past its time and not here.
struct MotionLine
{
  InMotion item;
  bool overdue = false;
};

/// Group 2: a situation the seat can still decide.
struct DecisionLine
{
  PlaceId region;
  std::uint32_t situation = 0;
  std::size_t reading = 0; // its index in the seat's view's Situations()

  /// When doctrine applies there unless an order has landed, and whether the desk worked it out
  /// itself, from the arrival, where the governor has given none yet (EstimatedActBy): a
  /// settlement's clock cannot start before the contact can arrive. None when nothing bounds it.
  std::optional<SimTime> actBy;
  bool actByEstimated = false;

  std::optional<SimTime> leaveBy; // the latest an order can leave the seat and land by act-by
  SimTime lands;                  // when an order sent now lands
};

/// What became of a region's report, which says how the desk shows it.
enum class RegionReportKind : std::uint8_t
{
  DoctrineApplied,  // doctrine answered it there; it opens in full
  AnsweredByOrder,  // the seat's order answered it
  AnswerSent,       // the seat has sent an answer, which has not been heard to be done
  ShortWindow,      // unanswered, with a window shorter than SHORT_WINDOW_HOURS: doctrine's from the start
  TooLate,          // unanswered, and an order sent now would land after act-by: doctrine's
  EndedUnanswered,  // it ended before anything was applied
  LastTransmission, // a settlement of the region fell, and said so; it opens in full
  NoSiegeHeard      // "Watch: no siege heard": its contact could have arrived, no siege has been heard, standing orders hold
};

struct RegionReport
{
  RegionReportKind kind = RegionReportKind::DoctrineApplied;

  /// Its index in the seat's view: in LastTransmissions() for a last transmission, and in
  /// Situations() for anything else.
  std::size_t reading = 0;

  /// A report of applied doctrine and a last transmission always open in full (MvpPlan 3.5).
  [[nodiscard]] bool OpensInFull() const noexcept
  {
    return kind == RegionReportKind::DoctrineApplied || kind == RegionReportKind::LastTransmission;
  }
};

/// Group 3: one region, opening to its reports.
struct RegionLine
{
  PlaceId region;
  std::vector<RegionReport> reports; // its situations in the order of their ids, then its last transmissions
};

/// Group 4: an opportunity.
struct OpportunityLine
{
  Opportunity opportunity;
};

/// One line of the desk. The alternatives are in the order of DeskGroup.
using DeskEntry = std::variant<MotionLine, DecisionLine, RegionLine, OpportunityLine>;

[[nodiscard]] constexpr DeskGroup GroupOf(const DeskEntry& _entry) noexcept
{
  return static_cast<DeskGroup>(_entry.index());
}

/// The seat's first page (MvpPlan 3.5).
struct Desk
{
  std::vector<DeskEntry> entries; // group by group, in DeskGroup's order

  /// "Nothing known needs you before 19:40": the earliest moment of the first two groups, a report
  /// due or an order that must leave. None when the two groups hold no moment.
  std::optional<SimTime> nothingNeedsYouBefore;
};

/// What the desk is read against, besides the seat's view.
struct DeskInputs
{
  SimTime now;
  SeatLocation seat;
  std::int32_t delayScaleHundredths = LIGHT_DELAY_SCALE_HUNDREDTHS;
  std::span<const DeskRegion> regions; // the empire's regions, in the order group 3 lists them
  std::span<const InMotion> inMotion;
  std::span<const Opportunity> opportunities;
};

/// The desk, from the seat's _view and nothing else (MvpPlan 3.5, 3.11). A situation of a region not
/// among the inputs' regions is not on it.
///
/// - Group 1 lists the operations by when their next report is due, the earliest first, then by
///   operation; one past its time is overdue.
/// - Group 2 lists each open situation that nobody has answered, whose window from opening to
///   act-by is at least SHORT_WINDOW_HOURS, and for which an order sent now lands before act-by,
///   by when the order must leave, then by region and id.
/// - Group 3 lists every other situation, and each last transmission, under its region.
/// - Group 4 lists the opportunities in the order given.
[[nodiscard]] Desk ReadDesk(const PlaceView& _view, const StarSystem& _system, const DeskInputs& _inputs);

/// The desk's first group as the seat's _view holds it: one line for each operation it sent that is
/// still in motion, in the order of their ids. An operation is in motion while a mark of it is
/// unfilled, it has not lapsed, and the seat has not heard that a later operation to the same
/// commander has landed, which supersedes it (ADR-012). Word that it could not be done fills its
/// marks, so a failed operation is not in motion; one that is never heard from again stays, and
/// goes overdue.
[[nodiscard]] std::vector<InMotion> OperationsInMotion(const PlaceView& _view);

} // namespace CommonLogic
