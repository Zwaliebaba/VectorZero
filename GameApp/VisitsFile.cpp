#include "pch.h"

#include "VisitsFile.h"

#include <cstddef>
#include <cstdint>
#include <filesystem>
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
  record.entriesShown = _counts.entriesShown;
  record.actionsTaken = _counts.actionsTaken;
  record.expectedReportsLanded = _counts.reportsLanded;
  record.expectedOpenedWithNothingToDecide = _counts.expectedOpenedWithNothingToDecide;
  // What's coming holds both the expected list and the timeline (Interface.md 7, S4.16).
  record.timelineOpenedWithNothingToDecide = _counts.expectedOpenedWithNothingToDecide;
  record.wantedThisVisit = AnswerOf(_visit.wantedThis);
  record.wantsNextVisit = AnswerOf(_visit.wantsNext);
  record.counts = _marks.counting;
  record.delayScaleHundredths = _marks.delayScaleHundredths;
  return record;
}

bool AppendVisit(const std::filesystem::path& _runFolder, CommonLogic::VisitRecord _record, CommonLogic::SimDuration _startSinceMonday)
{
  const std::filesystem::path path = _runFolder / VISITS_FILE_NAME;
  std::error_code error;
  const bool exists = std::filesystem::exists(path, error);
  std::uint32_t rows = 0;
  if (exists)
  {
    std::ifstream existing(path, std::ios::binary);
    const std::string text((std::istreambuf_iterator<char>(existing)), std::istreambuf_iterator<char>());
    std::size_t lines = 0;
    for (std::size_t at = text.find("\r\n"); at != std::string::npos; at = text.find("\r\n", at + 2))
    {
      ++lines;
    }
    rows = lines > 0 ? static_cast<std::uint32_t>(lines - 1) : 0;
  }
  _record.visit = rows + 1;

  std::ofstream file(path, std::ios::binary | std::ios::app);
  if (!file)
  {
    return false;
  }
  std::string text;
  if (!exists)
  {
    text = std::string(CommonLogic::VisitsHeader()) + "\r\n";
  }
  text += CommonLogic::FormatVisit(_record, _startSinceMonday) + "\r\n";
  file.write(text.data(), static_cast<std::streamsize>(text.size()));
  return static_cast<bool>(file);
}

} // namespace GameApp
