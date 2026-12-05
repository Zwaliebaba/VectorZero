#include "pch.h"

#include "SavePolicy.h"

#include "SimTime.h"
#include "Tuning.h"

#include <cstdint>
#include <optional>

namespace GameApp
{

namespace
{

constexpr std::int64_t INTERVAL_MILLISECONDS = CommonLogic::SAVE_INTERVAL_MINUTES * CommonLogic::MILLISECONDS_PER_MINUTE;

} // namespace

SavePolicy::SavePolicy(std::int64_t _openedWallMilliseconds) noexcept
  : m_lastSaveWallMilliseconds(_openedWallMilliseconds)
{
}

void SavePolicy::VisitEnded() noexcept
{
  m_visitEnded = true;
}

void SavePolicy::Exiting() noexcept
{
  m_exiting = true;
}

std::optional<SaveReason> SavePolicy::Due(std::int64_t _wallMilliseconds) const noexcept
{
  if (m_exiting)
  {
    return SaveReason::Exit;
  }
  if (m_visitEnded)
  {
    return SaveReason::VisitEnded;
  }
  if (_wallMilliseconds >= NextIntervalWallMilliseconds())
  {
    return SaveReason::Interval;
  }
  return std::nullopt;
}

void SavePolicy::Saved(std::int64_t _wallMilliseconds) noexcept
{
  m_lastSaveWallMilliseconds = _wallMilliseconds;
  m_visitEnded = false;
  m_exiting = false;
}

std::int64_t SavePolicy::NextIntervalWallMilliseconds() const noexcept
{
  return m_lastSaveWallMilliseconds + INTERVAL_MILLISECONDS;
}

} // namespace GameApp
