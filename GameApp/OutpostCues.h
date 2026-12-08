#pragma once

#include "BaseModel.h"
#include "SimTime.h"

#include <cstddef>
#include <cstdint>
#include <optional>
#include <string>

namespace GameApp
{

// The outpost screen's cues (D201, ADR-041): the slow pulse of LIVE and of the head of the job being
// built, how a module that is not built is drawn, and the words under the active job and on the ones
// that wait. Pure, so that what is drawn follows from the time and the snapshot alone.

/// The pulse: opacity eases from PULSE_LOWEST_OPACITY up to 1 and back on a sine, once a period.
inline constexpr double PULSE_PERIOD_SECONDS = 2.0;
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
