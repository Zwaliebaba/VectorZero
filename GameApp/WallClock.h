#pragma once

#include "SimTime.h"

#include <cstdint>

namespace NeuronCore
{
class SaveArchive;
}

namespace GameApp
{

/// How wall time becomes sim time (MvpPlan 3.2): an anchor, which is a wall time and the sim time
/// it stands for, and a speed in sim milliseconds per wall millisecond. At 1 : 1 the mapping is
/// plain subtraction. The developer controls move the anchor to change the speed or to jump ahead;
/// nothing else does. Wall time is milliseconds since the Unix epoch, as the system clock gives it.
class ClockAnchor
{
public:
  constexpr ClockAnchor() noexcept = default;
  ClockAnchor(std::int64_t _wallMilliseconds, CommonLogic::SimTime _sim, std::int64_t _speedFactor) noexcept;

  /// The sim time at _wallMilliseconds. A wall time before the anchor, which a system clock set
  /// back can give, reads as the anchor's own sim time: sim time never runs backwards past it.
  [[nodiscard]] CommonLogic::SimTime SimAt(std::int64_t _wallMilliseconds) const noexcept;

  /// The wall time at which sim time stood at _sim. A sim time before the anchor's own reads as the
  /// anchor's wall time, as SimAt reads a wall time before it.
  [[nodiscard]] std::int64_t WallAt(CommonLogic::SimTime _sim) const noexcept;

  /// From _wallMilliseconds on, sim time runs _speedFactor times as fast as wall time. The sim
  /// time at that moment is unchanged. A factor below 1 is taken as 1.
  void SetSpeed(std::int64_t _wallMilliseconds, std::int64_t _speedFactor) noexcept;

  /// Moves sim time forward by _duration at _wallMilliseconds, at the same speed.
  void JumpAhead(std::int64_t _wallMilliseconds, CommonLogic::SimDuration _duration) noexcept;

  [[nodiscard]] std::int64_t SpeedFactor() const noexcept
  {
    return m_speedFactor;
  }

  /// The anchor is saved with the run (ADR-006). A reader fails on a speed below 1.
  void Serialize(NeuronCore::SaveArchive& _archive);

private:
  std::int64_t m_wallMilliseconds = 0;
  CommonLogic::SimTime m_sim;
  std::int64_t m_speedFactor = 1;
};

/// A new run's anchor, beginning at _wallMilliseconds: sim time's start at that moment, at one second a second. A new
/// clock is anchored by it at the moment it is made, and a new run's at the moment it begins, after its arrival (D298):
/// so the run's first save is the same bytes either way, for a run that begins at the same moment (ADR-073).
[[nodiscard]] ClockAnchor RunStartsAt(std::int64_t _wallMilliseconds) noexcept;

/// The one place the client reads the clock (AGENTS.md R16: wall time maps to sim time at one
/// seam). A new clock anchors the start of the run at the moment it is made, at one second a
/// second, until a saved anchor replaces it.
class WallClock
{
public:
  WallClock() noexcept;

  /// Milliseconds since the Unix epoch, from the system clock. This is the only read of it.
  [[nodiscard]] static std::int64_t WallNow() noexcept;
  /// Milliseconds on the steady clock, which never steps back: what the map's camera eases on and
  /// what input is stamped with (Game/System-Map.md 2.19, M33). Never mapped to sim time or to a date.
  [[nodiscard]] static std::int64_t MonotonicNow() noexcept;

  /// The player's offset from UTC at _wallMilliseconds, in minutes, by the machine's time zone and
  /// its daylight saving: what Visits.csv dates a visit by (SA.10, ADR-038). 0 when the zone cannot
  /// be read.
  [[nodiscard]] static std::int32_t UtcOffsetMinutesAt(std::int64_t _wallMilliseconds) noexcept;

  [[nodiscard]] CommonLogic::SimTime Now() const noexcept
  {
    return m_anchor.SimAt(WallNow());
  }
  [[nodiscard]] CommonLogic::SimTime SimAt(std::int64_t _wallMilliseconds) const noexcept
  {
    return m_anchor.SimAt(_wallMilliseconds);
  }

  [[nodiscard]] ClockAnchor& Anchor() noexcept
  {
    return m_anchor;
  }
  [[nodiscard]] const ClockAnchor& Anchor() const noexcept
  {
    return m_anchor;
  }

private:
  ClockAnchor m_anchor;
};

} // namespace GameApp
