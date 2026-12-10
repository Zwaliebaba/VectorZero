#include "pch.h"

#include "VisitsFile.h"

#include <cstddef>
#include <cstdint>
#include <filesystem>
#include <format>
#include <fstream>
#include <ios>
#include <iterator>
#include <optional>
#include <string>
#include <string_view>
#include <system_error>

namespace GameApp
{

namespace
{

[[nodiscard]] std::optional<bool> AnswerOf(Answer _answer) noexcept
{
  switch (_answer)
  {
  case Answer::Yes:
    return true;
  case Answer::No:
    return false;
  case Answer::NotAnswered:
    break;
  }
  return std::nullopt;
}

/// A CSV file's header, and how many rows follow it.
struct CsvFile
{
  std::string header;
  std::uint32_t rows = 0;
};

[[nodiscard]] std::optional<CsvFile> ReadCsv(const std::filesystem::path& _path)
{
  std::error_code error;
  if (!std::filesystem::exists(_path, error))
  {
    return std::nullopt;
  }
  std::ifstream file(_path, std::ios::binary);
  const std::string text((std::istreambuf_iterator<char>(file)), std::istreambuf_iterator<char>());
  CsvFile csv;
  csv.header = text.substr(0, text.find("\r\n"));
  std::size_t lines = 0;
  for (std::size_t at = text.find("\r\n"); at != std::string::npos; at = text.find("\r\n", at + 2))
  {
    ++lines;
  }
  csv.rows = lines > 0 ? static_cast<std::uint32_t>(lines - 1) : 0;
  return csv;
}

/// The _nth file an older Visits.csv was set aside as, counted from 1.
[[nodiscard]] std::filesystem::path SetAsidePath(const std::filesystem::path& _runFolder, std::uint32_t _nth)
{
  return _runFolder / (_nth == 1 ? std::wstring(OLD_VISITS_FILE_NAME) : std::format(L"Visits-old-{}.csv", _nth));
}

} // namespace

CommonLogic::VisitRecord MakeVisitRecord(const Visit& _visit, const RunMarks& _marks, const VisitCounts& _counts,
                                         const VisitOffsets& _offsets)
{
  CommonLogic::VisitRecord record;
  record.start = _visit.start.sim;
  record.end = _visit.end.sim;
  record.startWallMilliseconds = _visit.start.wallMilliseconds;
  record.endWallMilliseconds = _visit.end.wallMilliseconds;
  record.startUtcOffsetMinutes = _offsets.startMinutes;
  record.endUtcOffsetMinutes = _offsets.endMinutes;
  record.actionsTaken = _counts.actionsTaken;
  record.wantedThisVisit = AnswerOf(_visit.wantedThis);
  record.wantsNextVisit = AnswerOf(_visit.wantsNext);
  record.counts = _marks.counting;
  record.delayScaleHundredths = _marks.delayScaleHundredths;
  return record;
}

bool AppendVisit(const std::filesystem::path& _runFolder, CommonLogic::VisitRecord _record, CommonLogic::SimDuration _startSinceMonday)
{
  const std::filesystem::path path = _runFolder / VISITS_FILE_NAME;
  // The visits of the files set aside came first: this file's are numbered after theirs.
  std::uint32_t rows = 0;
  std::uint32_t setAside = 1;
  for (std::optional<CsvFile> old = ReadCsv(SetAsidePath(_runFolder, setAside)); old.has_value();
       old = ReadCsv(SetAsidePath(_runFolder, ++setAside)))
  {
    rows += old->rows;
  }
  std::optional<CsvFile> current = ReadCsv(path);
  if (current.has_value() && current->header != CommonLogic::VisitsHeader())
  {
    std::error_code error;
    std::filesystem::rename(path, SetAsidePath(_runFolder, setAside), error);
    if (error)
    {
      return false;
    }
    rows += current->rows;
    current.reset();
  }
  _record.visit = rows + (current.has_value() ? current->rows : 0) + 1;

  std::ofstream file(path, std::ios::binary | std::ios::app);
  if (!file)
  {
    return false;
  }
  std::string text;
  if (!current.has_value())
  {
    text = std::string(CommonLogic::VisitsHeader()) + "\r\n";
  }
  text += CommonLogic::FormatVisit(_record, _startSinceMonday) + "\r\n";
  file.write(text.data(), static_cast<std::streamsize>(text.size()));
  return static_cast<bool>(file);
}

} // namespace GameApp
