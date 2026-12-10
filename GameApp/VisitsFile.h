#pragma once

#include "PlaceView.h"
#include "RunLog.h"
#include "RunMarks.h"
#include "SimTime.h"
#include "VisitTracker.h"

#include <cstdint>
#include <filesystem>
#include <string_view>

namespace GameApp
{

/// The file in the run folder each visit's row is added to (MvpPlan 3.8, section 15).
inline constexpr std::wstring_view VISITS_FILE_NAME = L"Visits.csv";
/// A Visits.csv begun under another header is set aside under this name, then Visits-old-2.csv and on,
/// and a new one begun (ADR-038).
inline constexpr std::wstring_view OLD_VISITS_FILE_NAME = L"Visits-old.csv";

/// What the client counted during a visit, for its row (section 15).
struct VisitCounts
{
  std::uint32_t actionsTaken = 0; // the orders the seat sent in the visit (GameApp::DecisionsSent)
};

/// The player's offset from UTC, in minutes, at the start and the end of a visit (SA.10).
struct VisitOffsets
{
  std::int32_t startMinutes = 0;
  std::int32_t endMinutes = 0;
};

/// The row of Visits.csv for _visit: its sim times, its wall times as the player's local times at
/// _offsets, what was counted, its two answers, and whether the run counted and at what delay scale,
/// by _marks as they were when it ended. The visit's number is left for AppendVisit to give.
[[nodiscard]] CommonLogic::VisitRecord MakeVisitRecord(const Visit& _visit, const RunMarks& _marks, const VisitCounts& _counts,
                                                       const VisitOffsets& _offsets);

/// Adds _record to Visits.csv in _runFolder as the next visit, after the rows already there and those of
/// the files set aside, its times read from the run's _startSinceMonday, and starts the file with its
/// header when there is none. A file whose header is not the writer's is set aside first. False when the
/// file cannot be written or set aside.
bool AppendVisit(const std::filesystem::path& _runFolder, CommonLogic::VisitRecord _record, CommonLogic::SimDuration _startSinceMonday);

} // namespace GameApp
