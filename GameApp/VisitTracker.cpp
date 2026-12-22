#include "pch.h"

#include "VisitTracker.h"

#include "SimTime.h"
#include "Tuning.h"

#include <cstdint>
#include <optional>
#include <utility>
#include <vector>

namespace GameApp
{

namespace
{

constexpr std::int64_t AWAY_MILLISECONDS = CommonLogic::VISIT_AWAY_MINUTES * CommonLogic::MILLISECONDS_PER_MINUTE;
constexpr std::int64_t IDLE_MILLISECONDS = CommonLogic::VISIT_IDLE_MINUTES * CommonLogic::MILLISECONDS_PER_MINUTE;

} // namespace

void VisitTracker::Attend(const Moment& _now)
{
  Settle(_now);
  m_attending = true;
  switch (m_presence)
  {
  case Presence::Away:
    Begin(_now);
    break;
  case Presence::Departing:
    // Back within the away time: the same visit goes on.
    m_presence = Presence::Present;
    m_lastActivity = _now;
    break;
  case Presence::Present:
    break;
  }
}

void VisitTracker::Leave(const Moment& _now)
{
  Settle(_now);
  m_attending = false;
  if (m_presence == Presence::Present)
  {
    m_presence = Presence::Departing;
    m_leftAt = _now;
  }
}

void VisitTracker::Activity(const Moment& _now)
{
  Settle(_now);
  if (m_presence == Presence::Present)
  {
    m_lastActivity = _now;
  }
  else if (m_presence == Presence::Away && m_attending)
  {
    // The window kept its focus through an idle end: the first input after it is the return.
    Begin(_now);
  }
}

void VisitTracker::Tick(const Moment& _now)
{
  Settle(_now);
}

void VisitTracker::Close(const Moment& _now)
{
  Settle(_now);
  if (m_presence == Presence::Present)
  {
    End(_now, VisitEnd::Closed);
  }
  else if (m_presence == Presence::Departing)
  {
    End(m_leftAt, VisitEnd::LostFocus);
  }
  m_attending = false;
  FinishAsking();
}

void VisitTracker::EndNow(const Moment& _now)
{
  Settle(_now);
  if (m_presence == Presence::Present)
  {
    End(_now, VisitEnd::Chosen);
  }
}

std::optional<std::int64_t> VisitTracker::NextCheckWallMilliseconds() const noexcept
{
  switch (m_presence)
  {
  case Presence::Present:
    return m_lastActivity.wallMilliseconds + IDLE_MILLISECONDS;
  case Presence::Departing:
    return m_leftAt.wallMilliseconds + AWAY_MILLISECONDS;
  case Presence::Away:
    break;
  }
  return std::nullopt;
}

void VisitTracker::AnswerWantedThis(Answer _answer)
{
  if (!m_asking.has_value())
  {
    return;
  }
  m_asking->wantedThis = _answer;
  if (m_asking->wantsNext != Answer::NotAnswered && _answer != Answer::NotAnswered)
  {
    FinishAsking();
  }
}

void VisitTracker::AnswerWantsNext(Answer _answer)
{
  if (!m_asking.has_value())
  {
    return;
  }
  m_asking->wantsNext = _answer;
  if (m_asking->wantedThis != Answer::NotAnswered && _answer != Answer::NotAnswered)
  {
    FinishAsking();
  }
}

void VisitTracker::Dismiss()
{
  FinishAsking();
}

std::vector<Visit> VisitTracker::TakeFinished()
{
  return std::exchange(m_finished, {});
}

void VisitTracker::Settle(const Moment& _now)
{
  if (m_presence == Presence::Present && _now.wallMilliseconds - m_lastActivity.wallMilliseconds >= IDLE_MILLISECONDS)
  {
    End(m_lastActivity, VisitEnd::Idle);
  }
  else if (m_presence == Presence::Departing && _now.wallMilliseconds - m_leftAt.wallMilliseconds >= AWAY_MILLISECONDS)
  {
    End(m_leftAt, VisitEnd::LostFocus);
  }
}

void VisitTracker::Begin(const Moment& _now)
{
  m_presence = Presence::Present;
  m_start = _now;
  m_lastActivity = _now;
  m_absence = m_lastEnd.has_value() ? std::optional{Absence{*m_lastEnd, _now.sim}} : std::nullopt;
}

void VisitTracker::End(const Moment& _end, VisitEnd _how)
{
  // The questions of an earlier visit that were never closed: its record is complete as it stands.
  FinishAsking();
  Visit visit;
  visit.start = m_start;
  visit.end = _end;
  visit.endedBy = _how;
  m_asking = visit;
  m_lastEnd = _end.sim;
  m_presence = Presence::Away;
}

void VisitTracker::FinishAsking()
{
  if (m_asking.has_value())
  {
    m_finished.push_back(*m_asking);
    m_asking.reset();
  }
}

} // namespace GameApp
