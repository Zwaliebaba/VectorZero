#pragma once

#include "RunMarks.h"
#include "SaveArchive.h"
#include "WallClock.h"

#include <cstddef>
#include <filesystem>
#include <optional>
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
};

} // namespace GameApp
