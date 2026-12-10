#pragma once

#include "SimTime.h"

#include <cstdint>
#include <filesystem>
#include <optional>
#include <string>
#include <string_view>
#include <utility>
#include <vector>

namespace GameApp
{

/// The file in the run folder each visit's use of the system map is added to (D225): a file of its own,
/// so that Visits.csv keeps its pinned header. Its rows join Visits.csv's by the visit and its start.
inline constexpr std::wstring_view MAP_USE_FILE_NAME = L"MapUse.csv";

/// How one visit used the system map (D225), the evidence for G0's debrief question 4.
struct MapUse
{
  std::int64_t mapMilliseconds = 0; // wall time with the system map's tab on screen
  std::uint32_t cardsOpened = 0;    // cards opened on the map, each a body, a primary, the star, a ship or a contact
};

/// Counts the system map's use as the client draws it, and hands each visit what fell within it.
class MapUseTracker
{
public:
  /// A frame drawn at _wallMilliseconds: whether the map's tab was on screen, and whether a card opened
  /// on it, or another card replaced the one shown.
  void Frame(std::int64_t _wallMilliseconds, bool _mapShown, bool _cardOpened);

  /// What fell within [_fromWall, _toWall], a visit's wall times; what came before _toWall is then
  /// forgotten. A tab still on screen counts up to _toWall.
  [[nodiscard]] MapUse Take(std::int64_t _fromWall, std::int64_t _toWall);

private:
  std::optional<std::int64_t> m_shownSince;
  std::vector<std::pair<std::int64_t, std::int64_t>> m_shown; // closed spans of the tab on screen
  std::vector<std::int64_t> m_cards;                          // when each card opened
};

/// MapUse.csv's header: "visit,start,map_seconds,cards_opened".
[[nodiscard]] std::string_view MapUseHeader() noexcept;

/// The row of _use for the _visit-th visit, which started at _start: its start in the run's time, as
/// Visits.csv writes it, from the run's _startSinceMonday; the map's time in seconds to the millisecond.
[[nodiscard]] std::string FormatMapUse(std::uint32_t _visit, CommonLogic::SimTime _start, const MapUse& _use,
                                       CommonLogic::SimDuration _startSinceMonday);

/// Adds _use to MapUse.csv in _runFolder as the next visit, after the rows already there, and starts
/// the file with its header when there is none. False when the file cannot be written.
bool AppendMapUse(const std::filesystem::path& _runFolder, CommonLogic::SimTime _start, const MapUse& _use,
                  CommonLogic::SimDuration _startSinceMonday);

} // namespace GameApp
