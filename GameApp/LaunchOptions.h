#pragma once

#include <cstdint>
#include <filesystem>
#include <optional>
#include <span>
#include <string>

namespace GameApp
{

/// What the command line asks of the client (MvpPlan 3.7, 3.8).
struct LaunchOptions
{
  std::filesystem::path runFolder;       // where Run.sav and the logs live
  bool dev = false;                      // the developer controls are offered
  bool software = false;                 // WARP, only with --dev, for Windows rendering diagnostics
  bool frameLog = false;                 // a line a frame to the debugger, for the application smoke test and a device's measure
  bool measureLights = false;            // the measure of the lamps' lights, at launch, written into the run folder (ADR-078)
  std::filesystem::path measureTextures; // the folder of textured parts to measure, at launch; empty for none (ADR-079)
  std::int32_t awayDays = 0;             // only with --dev: a resumed run caught up as if left this many days more (ADR-081)
  bool litRooms = false;                 // only with --dev: the station drawn with its lit rooms above the screen's white (ADR-072)
  bool depthFirst = false;               // only with --dev: the station's depth drawn before it is lit (ADR-072)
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
///   --frame-log     writes each frame's CPU and GPU time, its glyph count and the station's pass and the sky on the GPU to
///                   the debugger, as "Vector:Zero frame: CPU … ms, GPU … ms, N glyphs, station … ms, sky … ms", which the
///                   application smoke test reads and a device is measured by (ADR-072); without it a run writes
///                   nothing a frame;
///   --measure-lights  runs the measure of the lamps' lights once the station is read (ADR-078, LightBench.h) and writes
///                   what it found into the run folder as LightMeasure-<date>-<time>.json; it needs no --dev;
///   --measure-textures <folder>  runs the same measure on the parts in <folder>, which
///                   Tools/StationModels/MakeTextureMeasure.py writes with three images on each, and writes what it
///                   found as TextureMeasure-<date>-<time>.json (ADR-079); not with --measure-lights;
///   --away <days>   only with --dev: a run restored from its save is caught up as if it had been left <days> more days,
///                   1 to 365, its clock moved on so; for the smoke's measure of a resumed launch (ADR-081);
///   --lit-rooms     only with --dev: the station and the ships are drawn with their lit rooms, lit glass, windows and
///                   a lit lamp's face at three times their light under a shoulder that keeps their amber, for the
///                   owner's judgment of the look on a device before it is the look (ADR-072, amended 18 December 2026);
///   --depth-first   only with --dev: the station's and the ships' depth is drawn before they are lit, so that a pixel
///                   is lit once; for the measure of what that saves on a device, by --measure-lights with it and
///                   without (ADR-072, amended 18 December 2026);
///   --base          accepted, and changes nothing: the first week, on its base view and rail, is
///                   what a launch runs (D138). It was the first week's option before, and
///                   shortcuts that still pass it keep working.
/// The run is the first week (SA.4, ADR-035), in DefaultFirstWeekFolder unless --run names another.
/// Anything else is an error, as is --run without a folder or given twice. --desk, which launched the
/// Ruler's Desk until SA.9 retired it (D117), is refused with that reason, and so are --station and --station-msaa,
/// which opened the station's bench until D308 removed it. _localAppData is
/// %LOCALAPPDATA%, or empty when it is not set, which is an error only when --run is not given.
[[nodiscard]] LaunchParse ParseLaunchOptions(std::span<const std::wstring> _arguments, const std::filesystem::path& _localAppData);

} // namespace GameApp
