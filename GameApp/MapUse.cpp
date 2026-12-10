#include "pch.h"

#include "MapUse.h"

#include "RunLog.h"

#include <algorithm>
#include <cstddef>
#include <cstdint>
#include <filesystem>
#include <format>
#include <fstream>
#include <ios>
#include <iterator>
#include <string>
#include <string_view>
#include <system_error>

namespace GameApp
{

namespace
{

constexpr std::int64_t MILLISECONDS_PER_SECOND = 1'000;

} // namespace

void MapUseTracker::Frame(std::int64_t _wallMilliseconds, bool _mapShown, bool _cardOpened)
{
  if (_mapShown && !m_shownSince.has_value())
  {
    m_shownSince = _wallMilliseconds;
  }
  else if (!_mapShown && m_shownSince.has_value())
  {
    m_shown.emplace_back(*m_shownSince, _wallMilliseconds);
    m_shownSince.reset();
  }
  if (_cardOpened)
  {
    m_cards.push_back(_wallMilliseconds);
  }
}

MapUse MapUseTracker::Take(std::int64_t _fromWall, std::int64_t _toWall)
{
  MapUse use;
  const auto overlap = [&](std::int64_t _from, std::int64_t _to)
  { return std::max<std::int64_t>(0, std::min(_to, _toWall) - std::max(_from, _fromWall)); };
  for (const auto& [from, to] : m_shown)
  {
    use.mapMilliseconds += overlap(from, to);
  }
  if (m_shownSince.has_value())
  {
    use.mapMilliseconds += overlap(*m_shownSince, _toWall);
    m_shownSince = std::max(*m_shownSince, _toWall);
  }
  use.cardsOpened =
    static_cast<std::uint32_t>(std::ranges::count_if(m_cards, [&](std::int64_t _at) { return _at >= _fromWall && _at <= _toWall; }));
  std::erase_if(m_shown, [&](const std::pair<std::int64_t, std::int64_t>& _span) { return _span.second <= _toWall; });
  std::erase_if(m_cards, [&](std::int64_t _at) { return _at <= _toWall; });
  return use;
}

std::string_view MapUseHeader() noexcept
{
  return "visit,start,map_seconds,cards_opened";
}

std::string FormatMapUse(std::uint32_t _visit, CommonLogic::SimTime _start, const MapUse& _use, CommonLogic::SimDuration _startSinceMonday)
{
  const std::int64_t milliseconds = std::max<std::int64_t>(0, _use.mapMilliseconds);
  return std::format("{},{},{}.{:03},{}", _visit, CommonLogic::FormatRunTime(_start, _startSinceMonday),
                     milliseconds / MILLISECONDS_PER_SECOND, milliseconds % MILLISECONDS_PER_SECOND, _use.cardsOpened);
}

bool AppendMapUse(const std::filesystem::path& _runFolder, CommonLogic::SimTime _start, const MapUse& _use,
                  CommonLogic::SimDuration _startSinceMonday)
{
  const std::filesystem::path path = _runFolder / MAP_USE_FILE_NAME;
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

  std::ofstream file(path, std::ios::binary | std::ios::app);
  if (!file)
  {
    return false;
  }
  std::string text;
  if (!exists)
  {
    text = std::string(MapUseHeader()) + "\r\n";
  }
  text += FormatMapUse(rows + 1, _start, _use, _startSinceMonday) + "\r\n";
  file.write(text.data(), static_cast<std::streamsize>(text.size()));
  return static_cast<bool>(file);
}

} // namespace GameApp
