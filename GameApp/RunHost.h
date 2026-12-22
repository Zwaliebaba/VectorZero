#pragma once

#include "DevControls.h"
#include "RunMarks.h"
#include "SeatFeed.h"
#include "SimTime.h"
#include "WallClock.h"

#include <cstdint>
#include <filesystem>
#include <functional>
#include <optional>

namespace GameApp
{

/// The client's half of a run that was saved: its clock anchor and its marks.
struct RunResume
{
  ClockAnchor anchor;
  RunMarks marks;
  CommonLogic::SimTime savedAt; // the last moment of the visit it was saved in
};

/// What the host's last catch-up covered, for the launch's timeline (ADR-081): the sim time it stepped across, in hours,
/// and the events it fired. Figures about the step, not the world: the client learns nothing of the run from them.
struct CatchUpFigures
{
  double simHours = 0.0;
  std::uint64_t events = 0;
};

/// What the client asks of the server it runs beside (ADR-015, ADR-016). In VectorZero.exe the
/// server is in the same process, and Main.cpp sets each of these; a client without a host shows
/// the stage 2 workbench, and its developer page says it has no server.
struct RunHost
{
  /// Starts the new run a developer asked for. True when it did.
  std::function<bool(const NewRunRequest&)> newRun;

  /// Writes the true state now into the run folder, beside Events.log. True when it did. The client
  /// reads none of it (MvpPlan 3.5, 3.8).
  std::function<bool(const std::filesystem::path&)> revealTruth;

  /// Fires every event due up to the client's clock.
  std::function<void(CommonLogic::SimTime)> catchUp;

  /// What the last catchUp covered (ADR-081).
  std::function<CatchUpFigures()> lastCatchUp;

  /// What the seat may read now: its view, its brief, where it is and the run's delay scale. The
  /// client adds its own map and clock.
  std::function<SeatFeed()> seat;

  /// What the seat may do.
  SeatOrders orders;

  /// Why the run saved in the run folder is kept as it is, neither loaded nor saved over: it is a run
  /// of the other scenario (ADR-035). Empty when there is none, or when load may read it.
  std::function<std::wstring(const std::filesystem::path&)> keptRun;

  /// Restores the run saved in the run folder, if there is one the server accepts, and hands back
  /// the client's half of it. Nothing, and the run as it was, otherwise (MvpPlan 3.7).
  std::function<std::optional<RunResume>(const std::filesystem::path&)> load;

  /// Saves the run, with the client's anchor and marks, to Run.sav in the run folder. True when it
  /// did.
  std::function<bool(const std::filesystem::path&, const ClockAnchor&, const RunMarks&)> save;
};

} // namespace GameApp
