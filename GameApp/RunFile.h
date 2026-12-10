#pragma once

#include "RunLog.h"
#include "RunMarks.h"
#include "SaveArchive.h"
#include "SimTime.h"
#include "WallClock.h"

#include <cstddef>
#include <cstdint>
#include <filesystem>
#include <optional>
#include <string>
#include <string_view>
#include <vector>

namespace GameApp
{

/// The file name of a run in its run folder (MvpPlan 3.7).
inline constexpr const wchar_t* RUN_FILE_NAME = L"Run.sav";

/// Everything a run saves, in one file (ADR-006, run-file frame 1): the universe's own save, then the
/// client's clock anchor and run marks. The client never reads the universe's bytes; it only
/// carries them. Whoever joins the two halves fills `universe` from the universe's save and, on
/// loading, hands the bytes back to the universe's loader, which checks them as it always has.
struct RunFile
{
  std::vector<std::byte> universe;
  ClockAnchor anchor;
  RunMarks marks;

  /// Run.sav in _runFolder.
  [[nodiscard]] static std::filesystem::path PathIn(const std::filesystem::path& _runFolder);

  [[nodiscard]] NeuronCore::SaveArchive Encode() const;

  /// The run in _archive, or nothing if it is not a run file of this version, if any field is out
  /// of its range, or if any byte is left over.
  [[nodiscard]] static std::optional<RunFile> Decode(NeuronCore::SaveArchive& _archive);

  /// Writes through a temporary file and a rename, so an interrupted save leaves the last one whole.
  [[nodiscard]] bool WriteTo(const std::filesystem::path& _path) const;

  /// The run at _path, or nothing if there is no file there or Decode refuses it.
  [[nodiscard]] static std::optional<RunFile> ReadFrom(const std::filesystem::path& _path);

  /// What the file at _path says it is, from its first bytes, to name it by when it is set aside:
  /// "12" for universe format 12 in this build's frame, "frame-2" for a frame this build does not
  /// read, and "unknown" for a file that is not a run file or is too short to say.
  [[nodiscard]] static std::wstring FormatNameOf(const std::filesystem::path& _path);

  /// Moves the run at _path aside, in its folder, as "Run.sav.unreadable-<FormatNameOf>", or with
  /// "-2", "-3" and on after it when that name is taken, so that a run this build cannot read is
  /// never written over (ADR-006). The path it has now, or nothing when there was no file or it
  /// could not be moved.
  [[nodiscard]] static std::optional<std::filesystem::path> SetAside(const std::filesystem::path& _path);
};

/// The clock anchor of a run lifted from stage A's save into B's build (D155, SB.2): it resumes at
/// _savedAt, the moment the run was saved, from _wallNow and at _saved's speed, instead of catching
/// up the days between the two builds.
[[nodiscard]] ClockAnchor ResumeWhereSaved(const ClockAnchor& _saved, CommonLogic::SimTime _savedAt, std::int64_t _wallNow) noexcept;

/// The row of Milestones.csv that logs that pause (D155): at _savedAt, from the wall time _saved
/// puts _savedAt at to _wallNow, each as the player's local time at its own offset. Its days do not
/// count against returns, and Tools/G0Report leaves them out.
[[nodiscard]] CommonLogic::MilestoneRecord BuildPause(const ClockAnchor& _saved, CommonLogic::SimTime _savedAt, std::int64_t _wallNow,
                                                      std::int32_t _fromOffsetMinutes, std::int32_t _toOffsetMinutes);

/// The log of the launches' own notes in a run folder: what was set aside, and why.
inline constexpr const wchar_t* LAUNCH_LOG_FILE_NAME = L"Launch.log";

/// Appends _line, and a CR LF, to Launch.log in _runFolder. True when it was written.
bool AppendLaunchLog(const std::filesystem::path& _runFolder, std::string_view _line);

/// What a launch does when its run host could not restore Run.sav in _runFolder (ADR-006): sets the
/// file aside with RunFile::SetAside, and says so in Launch.log, so that the new run's first save
/// never writes over it. Where it went, or nothing when there was no file or it could not be moved.
std::optional<std::filesystem::path> SetAsideUnreadableRun(const std::filesystem::path& _runFolder);

} // namespace GameApp
