#include "pch.h"

#include "Hints.h"

#include <fstream>
#include <string>
#include <system_error>

namespace GameApp
{

namespace
{

struct HintWords
{
  std::string_view name;
  std::wstring_view title;
  std::wstring_view text;
};

constexpr std::array<HintWords, HINT_COUNT> WORDS = {{
  {"OldNews", L"Everything here is old news.",
   L"Reports travel at the speed of light. The further away a place is, the older its news when it reaches you."},
  {"DelayBar", L"Two clocks.",
   L"The top lane is what happens there; the bottom is when you hear of it. The slanted lines are light, crossing the distance."},
  {"StandingOrders", L"Standing orders act when you can't.",
   L"If no order from you can arrive in time, the commander there does what you set in advance. Change them on the Regions tab."},
  {"DoneForNow", L"You can go.", L"Nothing needs you. The game tells you when the next news is due."},
  {"MapLegend", L"What the shapes mean", L"is under Legend."},
  {"WhenToFight", L"Your fight limit", L"decides whether forces go out. Change it with a region's standing orders."},
}};

} // namespace

std::string_view HintName(Hint _hint) noexcept
{
  return WORDS[static_cast<std::size_t>(_hint)].name;
}

std::wstring_view HintTitle(Hint _hint) noexcept
{
  return WORDS[static_cast<std::size_t>(_hint)].title;
}

std::wstring_view HintText(Hint _hint) noexcept
{
  return WORDS[static_cast<std::size_t>(_hint)].text;
}

SeenHints ReadSeenHints(const std::filesystem::path& _runFolder)
{
  SeenHints hints;
  std::ifstream file(_runFolder / HINTS_FILE_NAME);
  std::string line;
  while (std::getline(file, line))
  {
    if (!line.empty() && line.back() == '\r')
    {
      line.pop_back();
    }
    for (std::size_t index = 0; index < HINT_COUNT; ++index)
    {
      if (WORDS[index].name == line)
      {
        hints.MarkSeen(static_cast<Hint>(index));
      }
    }
  }
  return hints;
}

bool WriteSeenHints(const std::filesystem::path& _runFolder, const SeenHints& _hints)
{
  const std::filesystem::path path = _runFolder / HINTS_FILE_NAME;
  const std::filesystem::path temporary = _runFolder / (std::wstring(HINTS_FILE_NAME) + L".new");
  {
    std::ofstream file(temporary, std::ios::binary | std::ios::trunc);
    if (!file)
    {
      return false;
    }
    for (std::size_t index = 0; index < HINT_COUNT; ++index)
    {
      if (_hints.Seen(static_cast<Hint>(index)))
      {
        file << WORDS[index].name << "\r\n";
      }
    }
    if (!file)
    {
      return false;
    }
  }
  std::error_code error;
  std::filesystem::rename(temporary, path, error);
  return !error;
}

} // namespace GameApp
