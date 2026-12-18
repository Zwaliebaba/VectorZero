#pragma once

#include "Catalogue.h"
#include "EventQueue.h"
#include "Ids.h"
#include "Message.h"
#include "RunLog.h"
#include "ShipKind.h"
#include "SimTime.h"
#include "Situation.h"
#include "StarSystem.h"
#include "Temperament.h"

#include <cstddef>
#include <cstdint>
#include <functional>
#include <optional>
#include <string>
#include <utility>
#include <vector>

namespace GameLogic
{

class Universe;

/// Fills Events.log, Choices.csv, Beliefs.log and Orders.csv from a real run (S4.9b, ADR-019). The universe and
/// its world call it from inside their events; it reads what they hand it and changes nothing in
/// the run, so a run with a recorder and one without are the same state.
///
/// - **Events.log** is the truth: every fired event that sent a message, with the ids of those
///   messages, and every arrival, fall, scuttle, convoy, operation step, build and empty store,
///   whether it sent one or not. A message sent outside any event, as an order is, is its own line.
/// - **Beliefs.log** is a line for each message that reaches the seat, saying what it carried.
/// - **Choices.csv** is a row for each response a governor applied by doctrine, and for each order
///   the seat sent that answers, sets doctrine or starts an operation. A choice by doctrine is
///   released once the seat has believed the report of it; rows are released in order of time, so
///   a later choice waits behind an earlier one whose report is still on its way.
/// - **Orders.csv** is a row for each order the seat sent in person, a request for detail aside,
///   with what prompted it: the player, a card, or a hint (C-01).
class RunRecorder
{
public:
  /// When an order the seat sends at a time lands at a region's governor: the seat's link to it.
  using LandsAt = std::function<CommonLogic::SimTime(CommonLogic::PlaceId, CommonLogic::SimTime)>;

  /// _startSinceMonday is where the run's sim time 0 sits on its first Monday, which every time in
  /// its logs reads from (CommonLogic::RunStartSinceMonday).
  RunRecorder(std::int32_t _delayScaleHundredths, CommonLogic::SimDuration _startSinceMonday, std::uint64_t _firstMessage, LandsAt _landsAt,
              std::vector<std::pair<CommonLogic::PlaceId, std::string>> _regionNames);

  // ── Hooks: Universe and World call these inside the run ────────────────────────────────────────

  void EventBegins() noexcept;
  void EventEnds(const Universe& _universe, const Event& _event);
  void MessageSent(const CommonLogic::Message& _message, const CommonLogic::StarSystem& _system);
  void Believed(const CommonLogic::Message& _message, CommonLogic::SimTime _received, const CommonLogic::StarSystem& _system);

  /// A governor applied _response to _situation of _region by doctrine. Its report to the seat is
  /// among the messages from _firstMessage up to, not including, _endMessage.
  void DoctrineDecided(CommonLogic::PlaceId _region, const CommonLogic::Situation& _situation, CommonLogic::Response _response,
                       bool _standingWasDefault, CommonLogic::SimTime _now, std::uint64_t _firstMessage, std::uint64_t _endMessage);
  /// A new governor of temperament _to, carried by a ship of _ship's kind, took the colony at _body
  /// from one of temperament _from (SB.7, ADR-064; C-42): a line of Events.log after the arrival's own.
  void GovernorReplaced(const CommonLogic::StarSystem& _system, CommonLogic::BodyId _body, CommonLogic::Temperament _from,
                        CommonLogic::Temperament _to, CommonLogic::ShipKind _ship, CommonLogic::SimTime _now);

  // ── From the run host ───────────────────────────────────────────────────────────────────────────

  /// An order the seat sent in person, as a row of Choices.csv.
  void ChosenInPerson(CommonLogic::ChoiceRecord _choice);

  /// An order the seat sent in person, a request for detail aside, as a row of Orders.csv (C-01).
  void OrderSent(CommonLogic::SentOrderRecord _order);

  /// Watches for G0's and G1B's moments of _seat's empire (SA.10, ADR-038): D50's first session, and
  /// the founding of its first colony (SB.3). Only the first week's run host asks for it.
  void WatchMilestones(CommonLogic::SeatId _seat, CommonLogic::EmpireId _empire) noexcept
  {
    m_milestonesOf = Watched{_seat, _empire};
  }

  /// Records each watched moment the run has reached by _now for the first time, as a row of
  /// Milestones.csv. The universe calls it as each event ends, and the run host after each order the
  /// seat sends, since sending a standing answer is an order and no event.
  void CheckMilestones(const Universe& _universe, CommonLogic::SimTime _now);

  /// Records _milestone as a row of Milestones.csv, as it is: one the run host knows of and the run
  /// does not, such as the pause between stage A's build and B's (D155).
  void Reached(CommonLogic::MilestoneRecord _milestone);

  /// The name a region goes by in Choices.csv.
  [[nodiscard]] std::string RegionName(CommonLogic::PlaceId _region) const;
  /// _region is known to the seat from now as _name, as a colony is once the seat hears of it (C-43).
  void NameRegion(CommonLogic::PlaceId _region, std::string _name);

  /// Numbers the events not yet written after _lastId, the last one of a file written before:
  /// Events.log goes on counting across a restart. Only before anything has been taken.
  void ContinueAfter(std::uint64_t _lastId);

  /// What has been released and not yet taken, in order: the lines to append to the files.
  [[nodiscard]] CommonLogic::RunLogs TakeUnwritten();

  /// Everything released since the recorder began, for checking that the four files agree.
  [[nodiscard]] const CommonLogic::RunLogs& Released() const noexcept
  {
    return m_released;
  }

private:
  struct HeldChoice
  {
    CommonLogic::ChoiceRecord record;
    bool waitingForBelief = false;
    std::uint64_t firstMessage = 0;
    std::uint64_t endMessage = 0;
    CommonLogic::PlaceId region;
    std::optional<CommonLogic::SimTime> actBy;
  };

  struct Watched
  {
    CommonLogic::SeatId seat;
    CommonLogic::EmpireId empire;
  };

  void Release();
  void Emit(CommonLogic::TrueEventRecord _event);

  std::int32_t m_delayScaleHundredths = 0;
  CommonLogic::SimDuration m_startSinceMonday;
  std::uint64_t m_firstMessage = 0;
  LandsAt m_landsAt;
  std::vector<std::pair<CommonLogic::PlaceId, std::string>> m_regionNames;

  bool m_inEvent = false;
  std::vector<std::uint64_t> m_told;                 // the messages the event in hand has sent
  std::vector<CommonLogic::TrueEventRecord> m_after; // lines of the event in hand that follow its own
  std::uint64_t m_nextEventId = 1;
  bool m_taken = false;

  std::optional<Watched> m_milestonesOf;
  bool m_firstSessionFound = false; // a restored run finds it again: the run host keeps it to one row
  bool m_colonyFound = false;       // likewise

  std::vector<HeldChoice> m_held; // in the order they were made
  CommonLogic::RunLogs m_released;
  CommonLogic::RunLogs m_unwritten;
};

/// What a message carries, in a line: the seat's belief when it lands, its times read from
/// _startSinceMonday.
[[nodiscard]] std::string DescribeMessage(const CommonLogic::MessagePayload& _payload, const CommonLogic::StarSystem& _system,
                                          CommonLogic::SimDuration _startSinceMonday);

/// The one word Events.log names an event's kind by: "arrives", "siege-falls" ...
[[nodiscard]] std::string_view EventWord(EventKind _kind) noexcept;

} // namespace GameLogic
