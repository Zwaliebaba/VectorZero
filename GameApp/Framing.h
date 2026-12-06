#pragma once

#include "Camera.h"
#include "StarSystem.h"

#include <cstdint>
#include <string>
#include <span>

namespace GameApp
{

/// The three fixed framings of the map's first pass (MvpPlan S2.5); free zoom comes with stage 5.
enum class FramingKind : std::uint8_t
{
  Neighborhood, // the bodies of Home, round Oro
  TwoRegions,   // Home and Vesper
  WholeSystem   // every orbit, out to the Pale
};

/// Where a framing puts the camera: its centre and the width of the view, in metres.
struct Framing
{
  NeuronClient::WorldPoint center;
  double widthMeters = 0.0;
};

/// What a framing must show beyond its tight fit, so that nothing sits on the edge.
inline constexpr double FRAMING_MARGIN = 1.25;

/// The view that fits a framing's bodies at _timeSeconds into a viewport of _aspect (width over
/// height), with FRAMING_MARGIN round them. The whole system is fitted to the largest orbit, about
/// Arden, rather than to where the bodies are on it.
[[nodiscard]] Framing FrameFor(FramingKind _kind, const CommonLogic::StarSystem& _system, double _timeSeconds, double _aspect);

/// A generous local view of a group's real body positions, including space for enhanced discs and labels.
[[nodiscard]] Framing FrameGroupFor(CommonLogic::GroupId _group, const CommonLogic::StarSystem& _system, double _timeSeconds,
                                    double _aspect);
[[nodiscard]] Framing FramePoints(std::span<const CommonLogic::Vec2> _points, double _aspect, double _margin = FRAMING_MARGIN);

/// The step, in pixels, a body may move on screen before the map is drawn again.
inline constexpr double REDRAW_STEP_PIXELS = 0.5;
inline constexpr double SHORTEST_REDRAW_SECONDS = 0.05;
inline constexpr double LONGEST_REDRAW_SECONDS = 60.0;

/// A scale bar: a round length in the unit it is shown in, and what it says.
struct ScaleBar
{
  double meters = 0.0;
  std::wstring label; // the length, then the time light takes to cross it: "20 AU · 2.77 light-hours"
};

/// The scale bar for a view _widthMeters wide: at most a quarter of it, rounded down to 1, 2 or 5
/// times a power of ten of the unit it is labelled in. That unit is the AU from half an AU up and
/// the kilometre below; the light-time is in microseconds, milliseconds, seconds, minutes or hours,
/// whichever is the largest that is at least one. Free zoom's narrowest view, 10^5 m, has a bar of
/// "20 km · 66.7 light-microseconds"; its widest, 10^13 m, one of "10 AU · 1.39 light-hours".
[[nodiscard]] ScaleBar ScaleBarFor(double _widthMeters);

/// How long until the fastest body has moved REDRAW_STEP_PIXELS at _pixelsPerMeter, within the
/// bounds above: a map nobody touches is drawn only as often as something on it visibly moves.
[[nodiscard]] double RedrawIntervalSeconds(const CommonLogic::StarSystem& _system, double _pixelsPerMeter);

} // namespace GameApp
