#include "pch.h"

#include "RunLog.h"
#include "RunMarks.h"
#include "SimTime.h"
#include "StarSystem.h"
#include "TopBar.h"
#include "VisitTracker.h"
#include "VisitsFile.h"
#include "WallClock.h"

#include <cstddef>
#include <cstdint>
#include <filesystem>
#include <format>
#include <fstream>
#include <iterator>
#include <string>
#include <string_view>
#include <system_error>
#include <vector>

using namespace Microsoft::VisualStudio::CppUnitTestFramework;

namespace GameAppTests
{

namespace
{

/// 2026-12-07 18:00:00 UTC, 19:00 in Central Europe: the first week begins here, at 19:00 on its
/// first day (ADR-035), for a player an hour ahead of UTC.
constexpr std::int64_t RUN_BEGINS_WALL_MILLISECONDS = 1'796'666'400'000;
constexpr std::int32_t CET_MINUTES = 60;
constexpr std::int64_t MILLISECONDS_PER_MINUTE = 60'000;
constexpr std::int64_t MINUTES_PER_HOUR = 60;
constexpr std::int64_t MINUTES_PER_DAY = 24 * MINUTES_PER_HOUR;

/// The first week's clock: 19:00 on its first day, a Monday (ADR-035).
constexpr CommonLogic::SimDuration FIRST_WEEK = CommonLogic::RunStartSinceMonday(CommonLogic::SystemKind::Valen);

/// One scripted visit: the local day of the week it began on (1 to 7), its local start, and its length.
struct ScriptedVisit
{
  std::int32_t day = 1;
  std::int32_t hour = 0;
  std::int32_t minute = 0;
  std::int32_t lengthMinutes = 0;
};

/// The wall time of _hour:_minute local time on the _day-th day of the week the run begins on.
[[nodiscard]] std::int64_t LocalWall(std::int32_t _day, std::int32_t _hour, std::int32_t _minute) noexcept
{
  // Midnight local time on day 1 is 19 hours before the run begins.
  const std::int64_t dayOneMidnight = RUN_BEGINS_WALL_MILLISECONDS - 19 * MINUTES_PER_HOUR * MILLISECONDS_PER_MINUTE;
  const std::int64_t minutes = (static_cast<std::int64_t>(_day) - 1) * MINUTES_PER_DAY + _hour * MINUTES_PER_HOUR + _minute;
  return dayOneMidnight + minutes * MILLISECONDS_PER_MINUTE;
}

/// The run's clock at a wall time, at one second a second from the run's start: a counting run.
[[nodiscard]] GameApp::Moment At(std::int64_t _wallMilliseconds)
{
  return {_wallMilliseconds, CommonLogic::SimTime::Milliseconds(_wallMilliseconds - RUN_BEGINS_WALL_MILLISECONDS)};
}

[[nodiscard]] std::vector<std::vector<std::string>> ReadRows(const std::filesystem::path& _path)
{
  std::ifstream file(_path, std::ios::binary);
  const std::string text((std::istreambuf_iterator<char>(file)), std::istreambuf_iterator<char>());
  std::vector<std::vector<std::string>> rows;
  std::size_t lineStart = 0;
  for (std::size_t end = text.find("\r\n"); end != std::string::npos; end = text.find("\r\n", lineStart))
  {
    std::vector<std::string> fields;
    const std::string_view line(text.data() + lineStart, end - lineStart);
    std::size_t fieldStart = 0;
    for (std::size_t comma = line.find(','); comma != std::string_view::npos; comma = line.find(',', fieldStart))
    {
      fields.emplace_back(line.substr(fieldStart, comma - fieldStart));
      fieldStart = comma + 1;
    }
    fields.emplace_back(line.substr(fieldStart));
    rows.push_back(std::move(fields));
    lineStart = end + 2;
  }
  return rows;
}

} // namespace

// SA.10's acceptance (MvpPlan): a first week's worth of visits, scripted at the run's own speed through
// the tracker, the record and the file the client writes, give Visits.csv rows from which G0's returns
// and visit lengths are read: each visit's length, and the player's local time and date at its start
// and end, with the offset in force.
TEST_CLASS(VisitLogTests)
{
public:
  TEST_METHOD(VisitsCsvHasTheHeaderG0sReportReads)
  {
    Assert::AreEqual("visit,start,end,length_seconds,entries_shown,actions_taken,expected_reports_landed,"
                     "expected_opened_with_nothing_to_decide,timeline_opened_with_nothing_to_decide,wanted_this_visit,wants_next_visit,"
                     "counts,delay_scale_hundredths,start_local,end_local",
                     std::string(CommonLogic::VisitsHeader()).c_str());
  }

  TEST_METHOD(AWeekOfVisitsGivesItsLengthsAndLocalDays)
  {
    const std::filesystem::path folder = std::filesystem::temp_directory_path() / L"VectorZeroVisitLogTest";
    std::error_code error;
    std::filesystem::remove_all(folder, error);
    Assert::IsTrue(std::filesystem::create_directories(folder, error));

    // Six days of seven, the fourth missed; the sixth's late visit runs past midnight and belongs to
    // the day it began on.
    const std::vector<ScriptedVisit> script = {{1, 19, 5, 20}, {1, 22, 0, 8},   {2, 8, 0, 12}, {2, 20, 0, 30}, {3, 12, 0, 10},
                                               {5, 7, 30, 15}, {6, 23, 50, 30}, {7, 9, 0, 5},  {7, 18, 0, 10}};
    GameApp::VisitTracker tracker;
    GameApp::RunMarks marks;
    for (const ScriptedVisit& visit : script)
    {
      const std::int64_t start = LocalWall(visit.day, visit.hour, visit.minute);
      const std::int64_t end = start + visit.lengthMinutes * MILLISECONDS_PER_MINUTE;
      tracker.Attend(At(start));
      for (std::int64_t touch = start; touch < end; touch += 4 * MILLISECONDS_PER_MINUTE)
      {
        tracker.Activity(At(touch));
      }
      tracker.Leave(At(end));
      tracker.Tick(At(end + 6 * MILLISECONDS_PER_MINUTE));
      Assert::IsTrue(tracker.Asking().has_value());
      tracker.AnswerWantedThis(GameApp::Answer::Yes);
      tracker.AnswerWantsNext(GameApp::Answer::Yes);
      for (const GameApp::Visit& finished : tracker.TakeFinished())
      {
        const GameApp::VisitOffsets offsets{CET_MINUTES, CET_MINUTES};
        Assert::IsTrue(GameApp::AppendVisit(folder, GameApp::MakeVisitRecord(finished, marks, {}, offsets), FIRST_WEEK));
      }
    }

    const std::vector<std::vector<std::string>> rows = ReadRows(folder / GameApp::VISITS_FILE_NAME);
    Assert::AreEqual(script.size() + 1, rows.size());
    const std::vector<std::string>& header = rows.front();
    constexpr std::size_t START = 1;
    constexpr std::size_t LENGTH = 3;
    constexpr std::size_t COUNTS = 11;
    constexpr std::size_t START_LOCAL = 13;
    constexpr std::size_t END_LOCAL = 14;
    Assert::AreEqual(std::string("length_seconds"), header[LENGTH]);
    Assert::AreEqual(std::string("start_local"), header[START_LOCAL]);
    Assert::AreEqual(std::string("end_local"), header[END_LOCAL]);

    for (std::size_t index = 0; index < script.size(); ++index)
    {
      const ScriptedVisit& visit = script[index];
      const std::vector<std::string>& row = rows[index + 1];
      Assert::AreEqual(header.size(), row.size());
      Assert::AreEqual(std::to_string(index + 1), row[0]);
      Assert::AreEqual(std::to_string(visit.lengthMinutes * 60) + ".000", row[LENGTH]);
      Assert::AreEqual(std::string("yes"), row[COUNTS]);
      const std::int64_t start = LocalWall(visit.day, visit.hour, visit.minute);
      Assert::AreEqual(CommonLogic::FormatLocalTime(start, CET_MINUTES), row[START_LOCAL]);
      // Day 1 is 7 December, and a visit is dated by its start.
      Assert::AreEqual(std::format("{:02}", 6 + visit.day), row[START_LOCAL].substr(8, 2));
      Assert::IsTrue(row[START_LOCAL].ends_with("+01:00"));

      // The clock part of `start` is the one the top bar shows at that moment (ADR-038), and, for a
      // run counted from 19:00 local at one second a second, the player's own clock.
      const std::wstring bar = GameApp::ClockTimeText(At(start).sim, FIRST_WEEK);
      std::string barClock;
      for (const wchar_t character : bar)
      {
        barClock += static_cast<char>(character);
      }
      Assert::IsTrue(row[START].ends_with(" " + barClock), std::wstring(row[START].begin(), row[START].end()).c_str());
      Assert::AreEqual(row[START_LOCAL].substr(11, 5), barClock);
    }
    // The first visit, five minutes in: Monday 19:05 in the log as on the bar, not 07:05.
    Assert::IsTrue(rows[1][START].ends_with(" Mon 19:05"));
    // The sixth day's visit starts on the 12th and ends on the 13th.
    Assert::AreEqual(std::string("2026-12-12T23:50:00+01:00"), rows[7][START_LOCAL]);
    Assert::AreEqual(std::string("2026-12-13T00:20:00+01:00"), rows[7][END_LOCAL]);
    // The first visit begins five minutes into the run, at 19:05 on its first day.
    Assert::AreEqual(std::string("2026-12-07T19:05:00+01:00"), rows[1][START_LOCAL]);
    std::filesystem::remove_all(folder, error);
  }

  TEST_METHOD(TheOffsetIsReadFromTheMachinesZone)
  {
    // Whatever the machine's zone, an offset is whole minutes within a day of UTC.
    const std::int32_t offset = GameApp::WallClock::UtcOffsetMinutesAt(RUN_BEGINS_WALL_MILLISECONDS);
    Assert::IsTrue(offset > -24 * 60 && offset < 24 * 60);
  }
};

} // namespace GameAppTests
