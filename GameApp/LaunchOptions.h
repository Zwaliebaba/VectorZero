#pragma once

#include <filesystem>
#include <optional>
#include <span>
#include <string>

namespace GameApp
{

/// What the command line asks of the client (MvpPlan 3.7, 3.8).
struct LaunchOptions
{
  std::filesystem::path runFolder; // where Run.sav and the logs live
  bool dev = false;                // the developer controls are offered
  bool software = false;           // WARP, only with --dev, for Windows rendering diagnostics
  bool frameLog = false;           // a line a frame to the debugger, for the application smoke test
  bool station = false;            // the developer view of the station's spike in place of the game, only with --dev (ADR-072)
  bool stationMultisample = false; // that view's solids at four samples a pixel, only with --station
};

/// LaunchOptions, or why there are none.
struct LaunchParse
{
  std::optional<LaunchOptions> options;
  std::wstring error;
};

/// %LOCALAPPDATA%\VectorZero\FirstWeek, the run folder when --run names none (ADR-035).
[[nodiscard]] std::filesystem::path DefaultFirstWeekFolder(const std::filesystem::path& _localAppData);

/// Reads _arguments, which do not include the program's own name. It knows:
///   --run <folder>  the run folder, so that one run can live in a folder both devices reach;
///   --dev           offers the developer controls;
///   --software      selects WARP for diagnostics, only with --dev;
///   --frame-log     writes each frame's CPU and GPU time and glyph count to the debugger, as
///                   "Vector:Zero frame: CPU … ms, GPU … ms, N glyphs", which the application smoke
///                   test reads; without it a run writes nothing a frame;
///   --station       shows the developer view of the station's spike in place of the game, only with --dev: a
///                   spire of plain parts over Cradle's disc, with its frame's cost (ADR-072). No run is begun,
///                   loaded, saved or logged under it;
///   --station-msaa  draws that view's solids at four samples a pixel, only with --station;
///   --base          accepted, and changes nothing: the first week, on its base view and rail, is
///                   what a launch runs (D138). It was the first week's option before, and
///                   shortcuts that still pass it keep working.
/// The run is the first week (SA.4, ADR-035), in DefaultFirstWeekFolder unless --run names another.
/// Anything else is an error, as is --run without a folder or given twice. --desk, which launched the
/// Ruler's Desk until SA.9 retired it (D117), is refused with that reason. _localAppData is
/// %LOCALAPPDATA%, or empty when it is not set, which is an error only when --run is not given.
[[nodiscard]] LaunchParse ParseLaunchOptions(std::span<const std::wstring> _arguments, const std::filesystem::path& _localAppData);

} // namespace GameApp
