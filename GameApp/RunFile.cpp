#include "pch.h"

#include "RunFile.h"

#include "RunLog.h"
#include "SaveArchive.h"

#include <algorithm>
#include <cstddef>
#include <array>
#include <cstdint>
#include <filesystem>
#include <format>
#include <fstream>
#include <ios>
#include <optional>
#include <string>
#include <string_view>
#include <system_error>
#include <vector>

namespace GameApp
{

namespace
{

// "VZRF" in the first four bytes: a run file, never to be taken for the universe's own save, which
// begins "VZSV" (ADR-006).
constexpr std::uint32_t RUN_FILE_MAGIC = 0x46525A56;

// The run-file frame's own counter, apart from the universe format inside it (ADR-006). A loader
// refuses any other.
constexpr std::uint32_t RUN_FILE_FRAME = 1;

// "VZSV": the universe's own save begins so (ADR-006), and its format follows.
constexpr std::uint32_t UNIVERSE_SAVE_MAGIC = 0x56535A56;

// Where the frame's number ends, and where the universe's format ends: after the frame's magic and
// number, the universe's byte count (8 bytes), and the universe's magic.
constexpr std::size_t FRAME_NUMBER_END = 8;
constexpr std::size_t UNIVERSE_FORMAT_END = 24;

// How many names "Run.sav.unreadable-12", "-2", "-3" and on a set-aside tries before it gives up.
constexpr int SET_ASIDE_ATTEMPTS = 100;

/// One function for both directions, as every saved type has (ADR-006).
void Serialize(NeuronCore::SaveArchive& _archive, RunFile& _file)
{
  _archive.Expect(RUN_FILE_MAGIC);
  std::uint32_t frame = RUN_FILE_FRAME;
  _archive.Value(frame);
  if (frame != RUN_FILE_FRAME)
  {
    _archive.Fail();
  }
  if (!_archive.IsGood())
  {
    return;
  }

  std::uint64_t count = _file.universe.size();
  _archive.Count(count, 1);
  if (!_archive.IsGood())
  {
    return;
  }
  if (_archive.IsReading())
  {
    _file.universe.assign(static_cast<std::size_t>(count), std::byte{0});
  }
  for (std::byte& byte : _file.universe)
  {
    auto raw = static_cast<std::uint8_t>(byte);
    _archive.Value(raw);
    byte = static_cast<std::byte>(raw);
  }

  _file.anchor.Serialize(_archive);
  _file.marks.Serialize(_archive);
}

} // namespace

std::filesystem::path RunFile::PathIn(const std::filesystem::path& _runFolder)
{
  return _runFolder / RUN_FILE_NAME;
}

NeuronCore::SaveArchive RunFile::Encode() const
{
  // Serialize is one function for both directions, so it takes the file by reference; writing
  // changes nothing in it, and a copy says so without a cast.
  RunFile copy = *this;
  auto archive = NeuronCore::SaveArchive::ForWriting();
  Serialize(archive, copy);
  return archive;
}

std::optional<RunFile> RunFile::Decode(NeuronCore::SaveArchive& _archive)
{
  if (!_archive.IsReading())
  {
    return std::nullopt;
  }
  RunFile file;
  Serialize(_archive, file);
  if (!_archive.IsGood() || !_archive.AtEnd())
  {
    return std::nullopt;
  }
  return file;
}

bool RunFile::WriteTo(const std::filesystem::path& _path) const
{
  return Encode().WriteToFile(_path);
}

std::optional<RunFile> RunFile::ReadFrom(const std::filesystem::path& _path)
{
  std::optional<NeuronCore::SaveArchive> archive = NeuronCore::SaveArchive::ReadFromFile(_path);
  if (!archive.has_value())
  {
    return std::nullopt;
  }
  return Decode(*archive);
}

std::wstring RunFile::FormatNameOf(const std::filesystem::path& _path)
{
  // The frame's magic and number, the universe's byte count, then the universe's own magic and
  // format: the first 24 bytes of any run file, read as the archive reads them.
  std::ifstream file(_path, std::ios::binary);
  std::array<char, UNIVERSE_FORMAT_END> head{};
  file.read(head.data(), static_cast<std::streamsize>(head.size()));
  const auto read = static_cast<std::size_t>(file.gcount());
  const auto word = [&head](std::size_t _at)
  {
    std::uint32_t value = 0;
    for (std::size_t index = 0; index < 4; ++index)
    {
      value |= static_cast<std::uint32_t>(static_cast<std::uint8_t>(head[_at + index])) << (8 * index);
    }
    return value;
  };
  if (read < FRAME_NUMBER_END || word(0) != RUN_FILE_MAGIC)
  {
    return L"unknown";
  }
  if (word(4) != RUN_FILE_FRAME)
  {
    return std::format(L"frame-{}", word(4));
  }
  if (read < UNIVERSE_FORMAT_END || word(16) != UNIVERSE_SAVE_MAGIC)
  {
    return L"unknown";
  }
  return std::to_wstring(word(20));
}

std::optional<std::filesystem::path> RunFile::SetAside(const std::filesystem::path& _path)
{
  std::error_code error;
  if (!std::filesystem::is_regular_file(_path, error))
  {
    return std::nullopt;
  }
  const std::wstring stem = _path.filename().wstring() + L".unreadable-" + FormatNameOf(_path);
  for (int attempt = 1; attempt <= SET_ASIDE_ATTEMPTS; ++attempt)
  {
    std::filesystem::path aside = _path.parent_path() / (attempt == 1 ? stem : std::format(L"{}-{}", stem, attempt));
    if (std::filesystem::exists(aside, error))
    {
      continue;
    }
    std::filesystem::rename(_path, aside, error);
    if (error)
    {
      return std::nullopt;
    }
    return aside;
  }
  return std::nullopt;
}

std::optional<std::filesystem::path> SetAsideUnreadableRun(const std::filesystem::path& _runFolder)
{
  std::optional<std::filesystem::path> aside = RunFile::SetAside(RunFile::PathIn(_runFolder));
  if (aside.has_value())
  {
    static_cast<void>(AppendLaunchLog(
      _runFolder, std::format("Run.sav could not be read, and was set aside as {}; a new run began.", aside->filename().string())));
  }
  return aside;
}

bool AppendLaunchLog(const std::filesystem::path& _runFolder, std::string_view _line)
{
  std::ofstream file(_runFolder / LAUNCH_LOG_FILE_NAME, std::ios::binary | std::ios::app);
  if (!file)
  {
    return false;
  }
  file.write(_line.data(), static_cast<std::streamsize>(_line.size()));
  file.write("\r\n", 2);
  return static_cast<bool>(file);
}

ClockAnchor ResumeWhereSaved(const ClockAnchor& _saved, CommonLogic::SimTime _savedAt, std::int64_t _wallNow) noexcept
{
  return {_wallNow, _savedAt, _saved.SpeedFactor()};
}

CommonLogic::MilestoneRecord BuildPause(const ClockAnchor& _saved, CommonLogic::SimTime _savedAt, std::int64_t _wallNow,
                                        std::int32_t _fromOffsetMinutes, std::int32_t _toOffsetMinutes)
{
  const std::int64_t from = std::min(_saved.WallAt(_savedAt), _wallNow);
  return {std::string(CommonLogic::BUILD_PAUSE_MILESTONE), _savedAt,
          std::format("paused from {} to {}", CommonLogic::FormatLocalTime(from, _fromOffsetMinutes),
                      CommonLogic::FormatLocalTime(_wallNow, _toOffsetMinutes))};
}

} // namespace GameApp
