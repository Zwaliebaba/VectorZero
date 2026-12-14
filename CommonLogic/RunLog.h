#pragma once

#include "Catalogue.h"
#include "Order.h"
#include "SimTime.h"
#include "StarSystem.h"
#include "Tuning.h"

#include <array>
#include <cstdint>
#include <optional>
#include <string>
#include <string_view>
#include <vector>

namespace CommonLogic
{

// The records of the four logs of a run (MvpPlan 3.8, section 15) and the one text each is
// written as (ADR-014). Visits.csv, Choices.csv and Beliefs.log are what the seat knew and did,
// and are filled by the client half; Events.log is the truth, and is filled by the server half.
// Both halves format through here, so the four files cannot drift apart in their times or words.

/// One visit (3.8): from the window gaining focus after five minutes away to its losing focus,
/// being minimised or lying idle for five minutes. A row of Visits.csv.
struct VisitRecord
{
  std::uint32_t visit = 0; // counted from 1, in order
  SimTime start;
  SimTime end;
  std::uint32_t actionsTaken = 0;
  std::optional<bool> wantedThisVisit; // the two questions at the end of the visit, if answered
  std::optional<bool> wantsNextVisit;
  bool counts = true; // no developer control has been used in the run so far
  std::int32_t delayScaleHundredths = 0;
  // The player's own clock (SA.10, ADR-038): when the visit began and ended, in milliseconds since
  // the Unix epoch, and the offset from UTC in force at each, in minutes. G0 counts the days a
  // player returned by these, not by the run's clock. A wall time of 0 is not known.
  std::int64_t startWallMilliseconds = 0;
  std::int64_t endWallMilliseconds = 0;
  std::int32_t startUtcOffsetMinutes = 0;
  std::int32_t endUtcOffsetMinutes = 0;
};

/// What prompted an order the seat sent (C-01, D264, D280): the player unprompted, or a card on the
/// seat's screens. A stream card is an offer (D120), a governor's request is a request (SB.6), a
/// situation's card, the raid's among them, is a report, and a chamberlain's hint that opened the
/// sheet the order was sent from is a hint (D118).
enum class OrderOrigin : std::uint8_t
{
  Player = 0,
  Offer = 1,
  Request = 2,
  Report = 3,
  Hint = 4
};

inline constexpr std::uint8_t ORDER_ORIGIN_COUNT = 5;

/// Whether a choice began from a report, a card the seat was shown, or from the player, or from a
/// chamberlain's hint that opened the sheet it was made on (C-01, D280).
enum class ChoiceOrigin : std::uint8_t
{
  Report = 0,
  Player = 1,
  Hint = 2
};

/// A choice's origin, from the origin of the order that made it (C-01): a card's is a report's.
[[nodiscard]] ChoiceOrigin ChoiceOriginOf(OrderOrigin _origin) noexcept;

/// Whether a choice was made in person, by an order, or by doctrine.
enum class ChoiceMaker : std::uint8_t
{
  InPerson = 0,
  Doctrine = 1
};

/// A response chosen or applied, or an operation started (section 15). A row of Choices.csv.
struct ChoiceRecord
{
  SimTime at; // when it was chosen, or applied where it acts
  std::string region;
  std::optional<SituationKind> situation; // what it answers; empty for an operation the player began
  std::uint32_t situationId = 0;          // the region's own count of its situations
  std::string choice;                     // a response's word (ResponseWord), or an operation's
  ChoiceOrigin origin = ChoiceOrigin::Report;
  ChoiceMaker maker = ChoiceMaker::Doctrine;
  std::optional<SimDuration> window;           // from the sighting to act-by
  std::optional<bool> orderInTime;             // whether an order could have arrived in time
  std::optional<bool> orderInTimeWithoutDelay; // and whether it could have with the delay off
  std::optional<std::int32_t> thrustMilliG;
  std::vector<std::int32_t> alternativeThrustsMilliG;
  std::optional<bool> standingWasDefault; // the standing answer was the governor's default
  std::optional<std::uint64_t> message;   // for one made by doctrine: the message that told the seat
  std::int32_t delayScaleHundredths = 0;
};

/// An order the seat sent in person, a request for detail aside (C-01): the orders
/// GameApp::DecisionsSent counts, each with what prompted it. A row of Orders.csv.
struct SentOrderRecord
{
  SimTime at; // when it was sent
  OrderKind kind = OrderKind::AskForDetail;
  OrderOrigin origin = OrderOrigin::Player;
  std::uint64_t order = 0; // the order's id, as the seat's view knows it
  std::int32_t delayScaleHundredths = 0;
};

/// Something that truly happened. A line of Events.log.
struct TrueEventRecord
{
  std::uint64_t id = 0; // given out in order
  SimTime at;
  std::string kind;  // one word: "arrives", "fight", "siege-starts" ...
  std::string where; // a body's name, or empty
  std::string detail;
  std::vector<std::uint64_t> told; // the messages that carry news of it, in the order they were sent
};

/// What the seat believed when a message reached it. A line of Beliefs.log.
struct BeliefRecord
{
  SimTime received;
  std::uint64_t message = 0;
  std::string belief;
};

/// The file G0's moments are written to in the run folder (SA.10, ADR-038).
inline constexpr std::string_view MILESTONES_FILE_NAME = "Milestones.csv";

/// D50's first session: the first moment the player has three things in flight and has set a
/// standing answer (SA.10, ADR-038).
inline constexpr std::string_view FIRST_SESSION_MILESTONE = "first-session";

/// The file the orders the seat sent are written to in the run folder, with what prompted each (C-01).
inline constexpr std::string_view ORDERS_FILE_NAME = "Orders.csv";

/// The pause between stage A's build and B's (D155, SB.2): when a stage-A save is lifted, the run
/// resumes where it was saved, and this row says when the player's clock stopped and started again.
inline constexpr std::string_view BUILD_PAUSE_MILESTONE = "build-pause";

/// A moment a gate reads off a run, the first time the run reaches it (SA.10, ADR-038): its name,
/// when, and what made it. A row of Milestones.csv, once for each name in a run.
struct MilestoneRecord
{
  std::string milestone;
  SimTime at;
  std::string detail;
};

/// A response's word in the logs: "stand-to", "relieve-at-once" ...
[[nodiscard]] std::string_view ResponseWord(Response _response) noexcept;
[[nodiscard]] std::string_view SituationWord(SituationKind _situation) noexcept;
/// An order's kind and its origin in Orders.csv: "build", "take-opportunity" ...; "player", "offer" ...
[[nodiscard]] std::string_view OrderKindWord(OrderKind _kind) noexcept;
[[nodiscard]] std::string_view OrderOriginWord(OrderOrigin _origin) noexcept;

/// The hour of its first Monday at which the Ruler's Desk starts (MvpPlan 3.2, section 12).
inline constexpr std::int64_t RULERS_DESK_START_HOUR = 7;

/// Where a run's sim time 0 sits after the Monday 00:00 of its first day, which its clock reads
/// from: RULERS_DESK_START_HOUR at Arden, FIRST_WEEK_START_HOUR for the first week at Valen
/// (ADR-035). The logs' clock and the top bar's are both read from it.
[[nodiscard]] constexpr SimDuration RunStartSinceMonday(SystemKind _system) noexcept
{
  return SimDuration::Hours(IsValen(_system) ? FIRST_WEEK_START_HOUR : RULERS_DESK_START_HOUR);
}

/// A time of the run, exactly and as a clock read from _startSinceMonday: "+1d 19:00:00.000 Tue
/// 02:00", for a run that started on Monday at 07:00. Before the run it reads "-0d 05:00:00.000
/// Mon 02:00".
[[nodiscard]] std::string FormatRunTime(SimTime _time, SimDuration _startSinceMonday);

/// _wallMilliseconds since the Unix epoch as the local time _utcOffsetMinutes from UTC, in ISO 8601
/// with its offset: "2026-12-08T07:31:05+01:00". Empty for a wall time of 0, which is not known.
[[nodiscard]] std::string FormatLocalTime(std::int64_t _wallMilliseconds, std::int32_t _utcOffsetMinutes);

/// The first line of each file.
[[nodiscard]] std::string_view VisitsHeader() noexcept;
[[nodiscard]] std::string_view ChoicesHeader() noexcept;
[[nodiscard]] std::string EventsHeader(std::int32_t _delayScaleHundredths);
[[nodiscard]] std::string BeliefsHeader(std::int32_t _delayScaleHundredths);
[[nodiscard]] std::string_view MilestonesHeader() noexcept;
[[nodiscard]] std::string_view OrdersHeader() noexcept;

/// One line of each file, without its line ending, its times read from _startSinceMonday.
[[nodiscard]] std::string FormatVisit(const VisitRecord& _visit, SimDuration _startSinceMonday);
[[nodiscard]] std::string FormatChoice(const ChoiceRecord& _choice, SimDuration _startSinceMonday);
[[nodiscard]] std::string FormatTrueEvent(const TrueEventRecord& _event, SimDuration _startSinceMonday);
[[nodiscard]] std::string FormatBelief(const BeliefRecord& _belief, SimDuration _startSinceMonday);
[[nodiscard]] std::string FormatMilestone(const MilestoneRecord& _milestone, SimDuration _startSinceMonday);
[[nodiscard]] std::string FormatSentOrder(const SentOrderRecord& _order, SimDuration _startSinceMonday);

/// The four logs of one run, as their records.
struct RunLogs
{
  std::int32_t delayScaleHundredths = 0;                                 // the run's, which every log records
  SimDuration startSinceMonday = RunStartSinceMonday(SystemKind::Arden); // the run's, which every time in the logs reads from
  std::vector<VisitRecord> visits;
  std::vector<ChoiceRecord> choices;
  std::vector<TrueEventRecord> events;
  std::vector<BeliefRecord> beliefs;
  std::vector<MilestoneRecord> milestones;
  std::vector<SentOrderRecord> orders;
};

/// One file of the run folder: its name, and its text, a header line and then a line for each
/// record, each ended by CR LF.
struct RunLogFile
{
  std::string_view name;
  std::string text;
};

/// Visits.csv, Choices.csv, Events.log and Beliefs.log, in that order.
[[nodiscard]] std::array<RunLogFile, 4> FormatRunLogs(const RunLogs& _logs);

/// Where the four logs disagree with one another, one sentence each; empty when they agree.
/// - Each file is in order of time, and visits are numbered from 1 and do not overlap.
/// - Every belief came by a message that one true event sent, and was received no earlier than
///   that event happened.
/// - Every choice made in person falls inside a visit; every choice made by doctrine was told to the
///   seat by a message it believed, received no earlier than the choice was applied.
/// - Every order the seat sent falls inside a visit, in order of time.
/// - The visits, the choices and the orders carry the run's delay scale, and a run that has stopped counting does not
///   count again.
[[nodiscard]] std::vector<std::string> Disagreements(const RunLogs& _logs);

} // namespace CommonLogic
