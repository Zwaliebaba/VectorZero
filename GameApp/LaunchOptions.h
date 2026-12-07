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
  bool base = false;               // runs the first week and opens on its base view (ADR-030, ADR-035)
};

/// LaunchOptions, or why there are none.
struct LaunchParse
{
  std::optional<LaunchOptions> options;
  std::wstring error;
};

/// %LOCALAPPDATA%\VectorZero\Run, the run folder when --run names none.
[[nodiscard]] std::filesystem::path DefaultRunFolder(const std::filesystem::path& _localAppData);

/// %LOCALAPPDATA%\VectorZero\FirstWeek, the run folder of --base when --run names none: the first
/// week's run is kept apart from the Ruler's Desk's (ADR-035).
[[nodiscard]] std::filesystem::path DefaultFirstWeekFolder(const std::filesystem::path& _localAppData);

/// Reads _arguments, which do not include the program's own name. It knows:
///   --run <folder>  the run folder, so that one run can live in a folder both devices reach;
///   --dev           offers the developer controls;
///   --software      selects WARP for diagnostics, only with --dev;
///   --base          runs the first week (SA.4) and opens on its base view and rail (ADR-030,
///                   ADR-035), in DefaultFirstWeekFolder unless --run names another.
/// Anything else is an error, as is --run without a folder or given twice. _localAppData is
/// %LOCALAPPDATA%, or empty when it is not set, which is an error only when --run is not given.
[[nodiscard]] LaunchParse ParseLaunchOptions(std::span<const std::wstring> _arguments, const std::filesystem::path& _localAppData);

} // namespace GameApp
