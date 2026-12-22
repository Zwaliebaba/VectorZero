#pragma once

#include "SimTime.h"

#include <cstdint>
#include <optional>
#include <vector>

namespace GameApp
{

/// A moment as the client sees it: the wall time, in milliseconds since the Unix epoch, and the
/// sim time it stood for then.
struct Moment
{
  std::int64_t wallMilliseconds = 0;
  CommonLogic::SimTime sim;
};

enum class VisitEnd : std::uint8_t
{
  LostFocus, // the window lost focus or was minimised, and did not come back within the away time
  Idle,      // the window had no input for the idle time
  Closed,    // the client closed during the visit
  Chosen     // the player chose "End visit" on the desk (the owner's answer of 5 December 2026)
};

/// One tap of the two questions asked at the end of a visit (MvpPlan 3.8).
enum class Answer : std::uint8_t
{
  NotAnswered,
  Yes,
  No
};

/// A visit, from the moment it began to the moment it ended, and the answers to its two questions.
struct Visit
{
  Moment start;
  Moment end;
  VisitEnd endedBy = VisitEnd::Closed;
  Answer wantedThis = Answer::NotAnswered; // "did you want this visit?"
  Answer wantsNext = Answer::NotAnswered;  // "do you want the next one?"
};

/// From the end of one visit to the start of the next.
struct Absence
{
  CommonLogic::SimTime left;
  CommonLogic::SimTime back;

  [[nodiscard]] friend bool operator==(const Absence&, const Absence&) noexcept = default;
};

/// When the player is visiting (MvpPlan 3.8). A visit begins when the window gains focus after
/// VISIT_AWAY_MINUTES away, and ends when it loses focus or is minimised, or when it has had no
/// input for VISIT_IDLE_MINUTES.
///
/// A visit that loses focus has not ended until it has been away for VISIT_AWAY_MINUTES: if the
/// window gains focus again sooner, that is no new visit, so the visit goes on. When it does end,
/// it ends at the moment focus was lost. A visit that goes idle ends at its last input, and the
/// next input begins a new one.
///
/// It reads no clock and knows nothing of windows: the client tells it what happened and when,
/// which is what lets it be tested. Every call takes the moment it happened, and the moments are
/// expected in order.
class VisitTracker
{
public:
  /// The window has focus and is not minimised.
  void Attend(const Moment& _now);
  /// The window lost focus or was minimised.
  void Leave(const Moment& _now);
  /// The player did something: a tap, a pan, a key.
  void Activity(const Moment& _now);
  /// Nothing happened; ends whatever time alone has ended.
  void Tick(const Moment& _now);
  /// The client is closing. A visit in progress ends now, and its questions go unanswered.
  void Close(const Moment& _now);
  /// The player chose "End visit": a visit in progress ends now, and its two questions are asked at
  /// once. The next input after them begins a new visit, as after an idle end.
  void EndNow(const Moment& _now);

  /// True from the moment a visit begins until it ends, including the away time in which a visit
  /// that lost focus can still come back.
  [[nodiscard]] bool InVisit() const noexcept
  {
    return m_presence != Presence::Away;
  }

  /// The wall time at which Tick next has something to end, if any.
  [[nodiscard]] std::optional<std::int64_t> NextCheckWallMilliseconds() const noexcept;

  /// The visit whose two questions are open: the last that ended, until both are answered, the
  /// questions are dismissed, or another visit ends.
  [[nodiscard]] const std::optional<Visit>& Asking() const noexcept
  {
    return m_asking;
  }
  void AnswerWantedThis(Answer _answer);
  void AnswerWantsNext(Answer _answer);
  /// Closes the questions with whatever has been answered so far.
  void Dismiss();

  /// The visits whose record is complete since the last call, oldest first. Each is handed over
  /// once.
  [[nodiscard]] std::vector<Visit> TakeFinished();

  /// The time away before the last visit to begin: from the end of the visit before it, which "Since
  /// {last visit}" counts from (D426). None in a run's first visit, or since ForgetLast.
  [[nodiscard]] const std::optional<Absence>& LastAbsence() const noexcept
  {
    return m_absence;
  }
  /// The player was last here at _end, in a launch before this one.
  void ResumeFrom(CommonLogic::SimTime _end) noexcept
  {
    m_lastEnd = _end;
  }
  /// A new run began: the visits before it are not this run's.
  void ForgetLast() noexcept
  {
    m_lastEnd.reset();
    m_absence.reset();
  }

private:
  enum class Presence : std::uint8_t
  {
    Away,
    Present,
    Departing // lost focus; it ends unless focus comes back within the away time
  };

  void Settle(const Moment& _now);
  void Begin(const Moment& _now);
  void End(const Moment& _end, VisitEnd _how);
  void FinishAsking();

  Presence m_presence = Presence::Away;
  bool m_attending = false;
  Moment m_start;
  Moment m_lastActivity;
  Moment m_leftAt;
  std::optional<Visit> m_asking;
  std::optional<CommonLogic::SimTime> m_lastEnd;
  std::optional<Absence> m_absence;
  std::vector<Visit> m_finished;
};

} // namespace GameApp
