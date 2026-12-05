#include "pch.h"

#include "DevControls.h"

#include <cstdint>

namespace GameApp
{

bool DevControls::SetSpeed(std::int64_t _speedFactor, std::int64_t _wallMilliseconds, ClockAnchor& _anchor, RunMarks& _marks) const noexcept
{
  if (!m_enabled || _speedFactor < 1)
  {
    return false;
  }
  _anchor.SetSpeed(_wallMilliseconds, _speedFactor);
  _marks.counting = false;
  return true;
}

bool DevControls::JumpAhead(CommonLogic::SimDuration _duration, std::int64_t _wallMilliseconds, ClockAnchor& _anchor,
                            RunMarks& _marks) const noexcept
{
  if (!m_enabled || _duration <= CommonLogic::SimDuration())
  {
    return false;
  }
  _anchor.JumpAhead(_wallMilliseconds, _duration);
  _marks.counting = false;
  return true;
}

bool DevControls::BeginRun(const NewRunRequest& _request, std::int64_t _wallMilliseconds, ClockAnchor& _anchor,
                           RunMarks& _marks) const noexcept
{
  if (!m_enabled || _request.delayScaleHundredths < 0)
  {
    return false;
  }
  _anchor = ClockAnchor(_wallMilliseconds, CommonLogic::SimTime::Start(), 1);
  _marks.counting = false;
  _marks.delayScaleHundredths = _request.delayScaleHundredths;
  return true;
}

bool DevControls::RevealTruth(RunMarks& _marks) const noexcept
{
  if (!m_enabled)
  {
    return false;
  }
  _marks.counting = false;
  return true;
}

} // namespace GameApp
