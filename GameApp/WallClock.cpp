#include "pch.h"

#include "WallClock.h"

#include "Input.h"
#include "SaveArchive.h"

#include <algorithm>
#include <chrono>
#include <cstdint>

namespace GameApp
{

ClockAnchor::ClockAnchor(std::int64_t _wallMilliseconds, CommonLogic::SimTime _sim, std::int64_t _speedFactor) noexcept
  : m_wallMilliseconds(_wallMilliseconds),
    m_sim(_sim),
    m_speedFactor(std::max<std::int64_t>(1, _speedFactor))
{
}

CommonLogic::SimTime ClockAnchor::SimAt(std::int64_t _wallMilliseconds) const noexcept
{
  const std::int64_t elapsed = std::max<std::int64_t>(0, _wallMilliseconds - m_wallMilliseconds);
  return m_sim + CommonLogic::SimDuration::Milliseconds(elapsed * m_speedFactor);
}

std::int64_t ClockAnchor::WallAt(CommonLogic::SimTime _sim) const noexcept
{
  const std::int64_t ahead = std::max<std::int64_t>(0, (_sim - m_sim).InMilliseconds());
  return m_wallMilliseconds + ahead / m_speedFactor;
}

void ClockAnchor::SetSpeed(std::int64_t _wallMilliseconds, std::int64_t _speedFactor) noexcept
{
  m_sim = SimAt(_wallMilliseconds);
  m_wallMilliseconds = std::max(m_wallMilliseconds, _wallMilliseconds);
  m_speedFactor = std::max<std::int64_t>(1, _speedFactor);
}

void ClockAnchor::JumpAhead(std::int64_t _wallMilliseconds, CommonLogic::SimDuration _duration) noexcept
{
  m_sim = SimAt(_wallMilliseconds) + std::max(CommonLogic::SimDuration(), _duration);
  m_wallMilliseconds = std::max(m_wallMilliseconds, _wallMilliseconds);
}

void ClockAnchor::Serialize(NeuronCore::SaveArchive& _archive)
{
  _archive.Value(m_wallMilliseconds);
  m_sim.Serialize(_archive);
  _archive.Value(m_speedFactor);
  if (_archive.IsReading() && m_speedFactor < 1)
  {
    _archive.Fail();
  }
}

ClockAnchor RunStartsAt(std::int64_t _wallMilliseconds) noexcept
{
  return ClockAnchor(_wallMilliseconds, CommonLogic::SimTime::Start(), 1);
}

WallClock::WallClock() noexcept
  : m_anchor(RunStartsAt(WallNow()))
{
}

std::int64_t WallClock::WallNow() noexcept
{
  const auto sinceEpoch = std::chrono::system_clock::now().time_since_epoch();
  return std::chrono::duration_cast<std::chrono::milliseconds>(sinceEpoch).count();
}

std::int64_t WallClock::MonotonicNow() noexcept
{
  return NeuronClient::MonotonicMilliseconds();
}

std::int32_t WallClock::UtcOffsetMinutesAt(std::int64_t _wallMilliseconds) noexcept
{
  try
  {
    const std::chrono::sys_time<std::chrono::milliseconds> at{std::chrono::milliseconds(_wallMilliseconds)};
    const std::chrono::sys_info info = std::chrono::current_zone()->get_info(at);
    return static_cast<std::int32_t>(std::chrono::duration_cast<std::chrono::minutes>(info.offset).count());
  }
  catch (...)
  {
    // No time zone database: the visit is dated in UTC, and says so by its +00:00.
    return 0;
  }
}

} // namespace GameApp
