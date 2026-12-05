#include "pch.h"

#include "RunFile.h"

#include "SaveArchive.h"

#include <cstddef>
#include <cstdint>
#include <filesystem>
#include <optional>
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

} // namespace GameApp
