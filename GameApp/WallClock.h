#pragma once

#include "SimTime.h"

#include <chrono>

namespace GameApp
{

/// The one place the client reads the clock (AGENTS.md R16: wall time maps to sim time at one
/// seam). Until the server sends the client its time, sim time on the client is the time since the
/// client started, at one second a second.
class WallClock
{
public:
  WallClock() noexcept
    : m_start(std::chrono::steady_clock::now())
  {
  }

  [[nodiscard]] CommonLogic::SimTime Now() const noexcept
  {
    const auto elapsed = std::chrono::duration_cast<std::chrono::milliseconds>(std::chrono::steady_clock::now() - m_start);
    return CommonLogic::SimTime::Milliseconds(elapsed.count());
  }

private:
  std::chrono::steady_clock::time_point m_start;
};

} // namespace GameApp
