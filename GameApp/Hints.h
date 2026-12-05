#pragma once

#include <array>
#include <cstddef>
#include <cstdint>
#include <filesystem>
#include <string_view>

namespace GameApp
{

// The first-encounter hints of Interface.md 10.2: each is shown once per player, remembered in the
// run folder beside the run's logs and not in Run.sav (the owner's decision of 5 December 2026),
// and "⋯ › Show hints again" resets them. The file is ADR-023's.

enum class Hint : std::uint8_t
{
  OldNews,
  DelayBar,
  StandingOrders,
  DoneForNow,
  MapLegend,
  WhenToFight
};

inline constexpr std::size_t HINT_COUNT = 6;

/// The file in the run folder that holds the hints seen, one name a line.
inline constexpr std::wstring_view HINTS_FILE_NAME = L"Hints.txt";

/// A hint's name in the file, and its text on screen: a bold first sentence, then the rest.
[[nodiscard]] std::string_view HintName(Hint _hint) noexcept;
[[nodiscard]] std::wstring_view HintTitle(Hint _hint) noexcept;
[[nodiscard]] std::wstring_view HintText(Hint _hint) noexcept;

/// Which hints the player has seen.
class SeenHints
{
public:
  [[nodiscard]] bool Seen(Hint _hint) const noexcept
  {
    return m_seen[static_cast<std::size_t>(_hint)];
  }
  void MarkSeen(Hint _hint) noexcept
  {
    m_seen[static_cast<std::size_t>(_hint)] = true;
  }
  void Reset() noexcept
  {
    m_seen = {};
  }

  [[nodiscard]] friend bool operator==(const SeenHints&, const SeenHints&) noexcept = default;

private:
  std::array<bool, HINT_COUNT> m_seen{};
};

/// The hints seen, from the file in _runFolder; none when there is no file. A line that names no
/// hint is passed over.
[[nodiscard]] SeenHints ReadSeenHints(const std::filesystem::path& _runFolder);

/// Writes _hints to the file in _runFolder, replacing it. False when it cannot be written.
bool WriteSeenHints(const std::filesystem::path& _runFolder, const SeenHints& _hints);

} // namespace GameApp
