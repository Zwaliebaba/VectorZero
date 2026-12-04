#pragma once

#include "Camera.h"
#include "StarSystem.h"

#include <cstdint>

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

/// The step, in pixels, a body may move on screen before the map is drawn again.
inline constexpr double REDRAW_STEP_PIXELS = 0.5;
inline constexpr double SHORTEST_REDRAW_SECONDS = 0.05;
inline constexpr double LONGEST_REDRAW_SECONDS = 60.0;

/// How long until the fastest body has moved REDRAW_STEP_PIXELS at _pixelsPerMeter, within the
/// bounds above: a map nobody touches is drawn only as often as something on it visibly moves.
[[nodiscard]] double RedrawIntervalSeconds(const CommonLogic::StarSystem& _system, double _pixelsPerMeter);

} // namespace GameApp
