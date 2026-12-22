#pragma once

#include "GovernorPlan.h"
#include "Ids.h"
#include "Module.h"
#include "Pool.h"
#include "SimTime.h"
#include "StarSystem.h"

#include <cstdint>

namespace NeuronCore
{
class SaveArchive;
}

namespace CommonLogic
{

/// What a colony's governor asks the seat for (D114, SB.6). The values are saved, so they are never
/// renumbered.
enum class RequestKind : std::uint8_t
{
  Reinforcements = 0, // guard ships, against a raid it has sighted
  Project = 1,        // a change of its plan's project
  Goods = 2,          // a convoy, when one of its stores is below its reserve
  Found = 3           // permission to found on the second body of its group (D160)
};
inline constexpr std::uint8_t REQUEST_KIND_COUNT = 4;

/// Where a request stands. The values are saved.
enum class RequestState : std::uint8_t
{
  OnItsWay = 0, // drafted at the colony; its light has not reached the seat
  Open = 1,     // heard at the seat, and not yet answered
  Answered = 2, // answered at the seat; the answer is on its way to the governor
  Closed = 3    // the answer has reached the governor, which marks the request answered; or it took it itself
};
inline constexpr std::uint8_t REQUEST_STATE_COUNT = 4;

/// The seat's answer (SB.6). Sent: the drafted order, or one the seat altered from it, has gone. The
/// values are saved.
enum class RequestAnswer : std::uint8_t
{
  None = 0,
  Sent = 1,
  Refused = 2,
  Granted = 3, // permission to found only
  Taken = 4,   // none came in time, and the governor did what it asked for (D431): never the seat's to send
  Relieved = 5 // home's relief order sent the guards it asked for (D433): never the seat's to send
};
inline constexpr std::uint8_t REQUEST_ANSWER_COUNT = 6;

/// Whether _answer is one given without the seat, which is then told of the request a second time.
[[nodiscard]] constexpr bool IsAnsweredWithoutTheSeat(RequestAnswer _answer) noexcept
{
  return _answer == RequestAnswer::Taken || _answer == RequestAnswer::Relieved;
}

/// A request a colony's governor drafted (D114, D51): heard at the seat when its light gets there,
/// answered there, and closed when the answer reaches the governor. The fields after the state are
/// read only by the kinds that need them. A public record, saved with the universe (ADR-059).
struct GovernorRequest
{
  RequestKind kind = RequestKind::Reinforcements;
  PlaceId region; // the colony's
  SeatId seat;    // the seat it is addressed to
  SimTime drafted;
  SimTime heard; // when its light reaches the seat
  RequestState state = RequestState::OnItsWay;
  RequestAnswer answer = RequestAnswer::None;
  ForceId contact;                         // Reinforcements, and a Project asked on sighting: the raid it is about
  std::int32_t raidPoints = 0;             // Reinforcements: the raid's strength, as the governor counts it
  SimTime raidArrives;                     // Reinforcements: the earliest it can arrive
  ModuleKind module = ModuleKind::Command; // Project: the project it asks for
  std::int32_t level = 0;                  // Project: its level
  Resource good = Resource::Materials;     // Goods: the store below its reserve
  // Goods: its condition has cleared since, every store back at its reserve; the governor may ask again
  // (D244). A Project asked on sighting: the seat has changed the colony's project since, so the governor
  // no longer takes the request itself (D431).
  bool cleared = false;

  [[nodiscard]] friend bool operator==(const GovernorRequest&, const GovernorRequest&) noexcept = default;

  void Serialize(NeuronCore::SaveArchive& _archive);
};

/// Whether _answer is one a request of _kind takes: sent or refused, or for permission to found,
/// granted or refused (D243).
[[nodiscard]] constexpr bool AnswerFits(RequestKind _kind, RequestAnswer _answer) noexcept
{
  return _answer == RequestAnswer::Refused ||
         (_kind == RequestKind::Found ? _answer == RequestAnswer::Granted : _answer == RequestAnswer::Sent);
}

/// Whether _request is one its governor takes itself when the seat leaves it unanswered (D431): Defences
/// asked for on sighting a raid that arrives after the seat's time to answer is over.
[[nodiscard]] bool IsTakenUnanswered(const GovernorRequest& _request) noexcept;

/// Until when the seat may answer a request its governor would take: an answer sent before then reaches
/// the governor before it takes it.
[[nodiscard]] SimTime AnswerUntil(const GovernorRequest& _request) noexcept;

/// A request as the seat hears of it (SB.6, ADR-061): sent from the colony when the governor drafts it,
/// it lands at the seat when the request is heard. It carries what the seat needs to draft the order
/// the request asks for and nothing the seat could read for itself. When the governor takes the request
/// itself, it is told a second time: closed, answered Taken, with the plan it then put in force (D431);
/// and so it is, by home, when home's relief order answers it (D433).
struct RequestReport
{
  std::uint32_t request = 0; // the universe's index of it, which an AnswerRequest order names
  GovernorRequest about;     // as it was drafted: on its way, unanswered; or closed, when the governor took it
  BodyId body;               // the colony's
  GovernorPlan plan;         // the colony's plan when it was drafted, which a Project request changes; or once taken
  SimTime taken;             // when the governor took it or home relieved it, where either did; it is saved only then
  std::int32_t relief = 0;   // the guards home sent, where it relieved it; saved only then

  [[nodiscard]] friend bool operator==(const RequestReport&, const RequestReport&) noexcept = default;

  void Serialize(NeuronCore::SaveArchive& _archive);
};

} // namespace CommonLogic
