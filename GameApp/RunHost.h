#pragma once

#include "DevControls.h"
#include "SeatFeed.h"
#include "SimTime.h"

#include <filesystem>
#include <functional>

namespace GameApp
{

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

  /// What the seat may read now: its view, its brief, where it is and the run's delay scale. The
  /// client adds its own map and clock.
  std::function<SeatFeed()> seat;

  /// What the seat may do.
  SeatOrders orders;
};

} // namespace GameApp
