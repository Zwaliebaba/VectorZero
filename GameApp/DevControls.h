#pragma once

#include "RunMarks.h"
#include "SimTime.h"
#include "WallClock.h"

#include <array>
#include <cstdint>
#include <optional>

namespace GameApp
{

/// The speeds the developer controls offer, in sim seconds per wall second (MvpPlan 3.8).
inline constexpr std::array<std::int64_t, 3> DEV_SPEED_FACTORS = {1, 60, 3'600};

/// The delay scales a new run can be started at: the real one, and the two arms of S4.11.
inline constexpr std::array<std::int32_t, 3> DEV_DELAY_SCALES_HUNDREDTHS = {100, 500, 0};

/// How far "jump ahead" moves sim time.
inline constexpr std::array<std::int64_t, 2> DEV_JUMP_HOURS = {1, 24};

/// What the client asks of the server when the developer starts a new run. The server builds the
/// run; the client only asks. raidSeed, when there is one, is handed to the seeded raid generator,
/// which lays out the run's raids in place of a raid-plan file.
struct NewRunRequest
{
  std::int32_t delayScaleHundredths = CommonLogic::LIGHT_DELAY_SCALE_HUNDREDTHS;
  std::optional<std::uint64_t> raidSeed;
  bool firstWeek = false; // a new first week (SA.4, ADR-035) instead of the Ruler's Desk; raidSeed is then ignored
};

/// The developer controls of MvpPlan 3.8, offered only behind --dev. Each acts on the client's
/// clock anchor and on the run's marks, and any use marks the run as not counting. A call on
/// controls that are not enabled changes nothing and returns false.
///
/// The reveal of the truth is the server's: the client half cannot read it (MvpPlan 3.5, ADR-001),
/// so it only asks the server to write it to the run folder, and marks the run (ADR-015).
class DevControls
{
public:
  constexpr DevControls() noexcept = default;
  explicit constexpr DevControls(bool _enabled) noexcept
    : m_enabled(_enabled)
  {
  }

  [[nodiscard]] bool Enabled() const noexcept
  {
    return m_enabled;
  }

  /// Sim time runs _speedFactor times as fast as wall time from _wallMilliseconds on.
  bool SetSpeed(std::int64_t _speedFactor, std::int64_t _wallMilliseconds, ClockAnchor& _anchor, RunMarks& _marks) const noexcept;

  /// Sim time moves forward by _duration at _wallMilliseconds.
  bool JumpAhead(CommonLogic::SimDuration _duration, std::int64_t _wallMilliseconds, ClockAnchor& _anchor, RunMarks& _marks) const noexcept;

  /// The client's half of a new run, once the server has started it: sim time starts again at
  /// _wallMilliseconds, at one second a second, and the marks are the new run's. A run begun from
  /// the developer controls never counts. False, and nothing changed, for a negative scale.
  bool BeginRun(const NewRunRequest& _request, std::int64_t _wallMilliseconds, ClockAnchor& _anchor, RunMarks& _marks) const noexcept;

  /// The client's half of a reveal of the truth, once the server has written it: the run no
  /// longer counts.
  bool RevealTruth(RunMarks& _marks) const noexcept;

private:
  bool m_enabled = false;
};

} // namespace GameApp
