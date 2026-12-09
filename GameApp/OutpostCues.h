#pragma once

#include "BaseModel.h"
#include "DesignTokens.h"
#include "Geometry.h"
#include "SimTime.h"

#include <array>
#include <cstddef>
#include <cstdint>
#include <optional>
#include <string>
#include <vector>

namespace GameApp
{

// The outpost screen's cues (D201, ADR-041): the slow pulse of LIVE and of the head of the job being
// built, how a module that is not built is drawn, and the words under the active job and on the ones
// that wait. Pure, so that what is drawn follows from the time and the snapshot alone.

/// The pulse: opacity eases from PULSE_LOWEST_OPACITY up to 1 and back on a sine, once a period.
inline constexpr double PULSE_PERIOD_SECONDS = NeuronClient::MOTION_PULSE_PERIOD_SECONDS;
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

/// The family a module's mark takes its shape from (ADR-047, amending D179): the shape says what kind of
/// thing stands on the site, before its sign is read. Command a hexagon; production, the Mine and the Ice
/// works, a diamond; storage and logistics, the Depot and the Dock, a square; the Shield its dome; and
/// support, the Habitat, the Lab, the Array and the Shipyard, a circle.
enum class FacilityFamily : std::uint8_t
{
  Command,
  Production,
  Storage,
  Shield,
  Support
};

[[nodiscard]] FacilityFamily FamilyOf(ModuleKind _kind) noexcept;

/// What a site's mark says of its state, apart from its shape and from being selected. The shape is the
/// type and this is the state, so neither has to be read from the other.
enum class FacilityState : std::uint8_t
{
  Free,     // no module and nothing queued: a faint dashed outline and a "+"
  NotBuilt, // the Shield's place before it stands, nothing queued: its dome dashed, its sign faint
  Planned,  // a module queued on it that waits for a crew: its shape dashed
  Building, // a module going up on it, the job under way: its shape drawn, its ring turning
  Operational,
  OutputLost // standing, and its store is full: what it makes is lost (D127)
};

/// The state of _site (a site's index, or WALLS) in _base. Only what the snapshot says: a production
/// module is OutputLost only when its good's store is full and still filling.
[[nodiscard]] FacilityState FacilityStateOf(const BaseSnapshot& _base, std::uint32_t _site) noexcept;

/// The outline of a family's mark about _center, _half its half-size, as the corners of a convex polygon
/// in order. With no family, a free site's: a circle, which a dashed edge and a "+" tell from support.
[[nodiscard]] std::vector<NeuronClient::Point> FacilityOutline(std::optional<FacilityFamily> _family, NeuronClient::Point _center,
                                                               float _half);

/// The line under a site's label when nothing is queued on it: "Store full · output lost" while its
/// output is lost, otherwise nothing.
[[nodiscard]] std::wstring FacilityStatusText(FacilityState _state);

/// The line under a site sheet's title (ADR-047): where the site is and what state it is in, and for a
/// standing module what it makes and the staff it takes, from the rules' figures: "Site 2 · operational ·
/// 6 materials a day · 1 staff", "Site 2 · store full, output lost", "Round the base · building".
[[nodiscard]] std::wstring FacilitySubtitle(const BaseSnapshot& _base, std::uint32_t _site);

/// How far into the night a point of a lit body's disc stands: 0 in full day, 1 deep in the night, by the
/// same terminator as PlanetPS.hlsl. _light is the light's direction, right, up and toward the viewer.
[[nodiscard]] float NightShareAt(NeuronClient::Point _at, NeuronClient::Point _center, float _radius, std::array<float, 3> _light) noexcept;

/// The lights round a standing module, seen on the night side (ADR-047): offsets from its site in units
/// of its mark, outside the mark, two at level 1 and two more a level up to SITE_LIGHTS_MOST, the same
/// every time for the same site and level. They follow the level and nothing else: no light stands for
/// activity the rules do not have.
inline constexpr std::size_t SITE_LIGHTS_MOST = 10;
[[nodiscard]] std::vector<NeuronClient::Point> SiteLightOffsets(std::uint32_t _site, std::int32_t _level);

/// Where the _index-th of _count ships docked at the outpost rides its orbit, in radians clockwise from
/// the right: evenly apart over a quarter turn, and the whole group once round in
/// MOTION_ORBIT_PERIOD_SECONDS of the run's own time, so the same moment draws them in the same place.
[[nodiscard]] float DockedShipAngle(std::size_t _index, std::size_t _count, CommonLogic::SimTime _now) noexcept;

} // namespace GameApp
