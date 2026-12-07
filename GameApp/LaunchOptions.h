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
  bool base = false;               // opens on the base view over its fixture (ADR-030), until stage A's run exists
};

/// LaunchOptions, or why there are none.
struct LaunchParse
{
  std::optional<LaunchOptions> options;
  std::wstring error;
};

/// %LOCALAPPDATA%\VectorZero\Run, the run folder when --run names none.
[[nodiscard]] std::filesystem::path DefaultRunFolder(const std::filesystem::path& _localAppData);

/// Reads _arguments, which do not include the program's own name. It knows:
///   --run <folder>  the run folder, so that one run can live in a folder both devices reach;
///   --dev           offers the developer controls;
///   --software      selects WARP for diagnostics, only with --dev;
///   --base          opens on the base view and its rail, over the base fixture (ADR-030).
/// Anything else is an error, as is --run without a folder or given twice. _localAppData is
/// %LOCALAPPDATA%, or empty when it is not set, which is an error only when --run is not given.
[[nodiscard]] LaunchParse ParseLaunchOptions(std::span<const std::wstring> _arguments, const std::filesystem::path& _localAppData);

} // namespace GameApp
