#pragma once

#include "BaseModel.h"
#include "SimTime.h"
#include "Ui.h"

#include <cstddef>
#include <cstdint>
#include <optional>
#include <string>

namespace GameApp
{

// The outpost screen's cues (D201, ADR-041): the slow pulse of LIVE and of the head of the job being
// built, how a module that is not built is drawn, and the words under the active job and on the ones
// that wait. Pure, so that what is drawn follows from the time and the snapshot alone.

/// Construction and research progress from the reported start/end times; waiting jobs have no progress.
[[nodiscard]] float ProgressOf(const BaseQueueEntry& _entry, CommonLogic::SimTime _now) noexcept;
[[nodiscard]] float ProgressOf(const BaseResearchEntry& _entry, CommonLogic::SimTime _now) noexcept;

/// The pulse: opacity eases from PULSE_LOWEST_OPACITY up to 1 and back on a sine, once a period.
inline constexpr double PULSE_PERIOD_SECONDS = NeuronClient::DesignTokens::ACTIVITY_PERIOD_SECONDS;
inline constexpr float PULSE_LOWEST_OPACITY = 0.35f;

/// A module that is not built is drawn with its sign at this opacity.
inline constexpr float NOT_BUILT_SIGN_OPACITY = 0.35f;

/// The pulse's opacity _seconds into the wall clock: PULSE_LOWEST_OPACITY at whole periods, 1 half a
/// period after, eased between. With no clock (the screen is at rest) it is 1, never dim.
[[nodiscard]] float PulseOpacity(std::optional<double> _seconds) noexcept;

/// How a module's mark is drawn: not built at level 0, built at 1 and up.
enum class ModuleMarkState : std::uint8_t
{
  NotBuilt,
  Built
};

[[nodiscard]] ModuleMarkState MarkStateOf(std::int32_t _level) noexcept;

/// "Shield · not built": the label of a module that is not built.
[[nodiscard]] std::wstring NotBuiltText(ModuleKind _kind);

/// "2nd", "3rd", "4th": a job's place in the build queue, counted from 1 for the one under way.
[[nodiscard]] std::wstring QueuePlaceText(std::size_t _place);

/// " · 1 MORE": what a queue's heading adds when _hidden of its jobs are not listed under it (D205);
/// nothing when every job is.
[[nodiscard]] std::wstring HiddenJobsText(std::size_t _hidden);

/// How much of the queue heading's name is kept where the heading is narrow: the count of what is left
/// out is never the part that goes (D205).
enum class HeadingLength : std::uint8_t
{
  Full,  // "BUILD QUEUE · 2 OF 2 SLOTS · 1 MORE"
  Short, // "QUEUE · 2 OF 2 SLOTS · 1 MORE"
  Bare   // "2 OF 2 SLOTS · 1 MORE"
};

/// The base view's queue heading: "BUILD QUEUE · 2 OF 2 SLOTS", and " · 1 MORE" when _hidden jobs are
/// not listed (D205), at _length.
[[nodiscard]] std::wstring QueueHeadingText(std::size_t _used, std::int32_t _slots, std::size_t _hidden,
                                            HeadingLength _length = HeadingLength::Full);

/// The line under the active job's label: "Shipyard 2 · 1 h 7 min left" for an upgrade, which names
/// the level it builds, and "1 h 7 min left" for a new module, whose label already names it.
[[nodiscard]] std::wstring TimeLeftText(const std::optional<std::wstring>& _upgradeTo, CommonLogic::SimDuration _left);

/// What a site's or the Shield's mark shows of the queue: a progress ring for the job under way, and
/// for a job that waits its place in the queue and no ring.
struct QueueMark
{
  bool ring = false;
  std::optional<std::size_t> place; // counted from 1
};

/// The queue's mark on _site (a site's index, or WALLS) in _base: none when nothing is queued there.
[[nodiscard]] QueueMark QueueMarkOn(const BaseSnapshot& _base, std::uint32_t _site) noexcept;

} // namespace GameApp
