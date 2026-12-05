#pragma once

#include <cstdint>
#include <optional>

namespace GameApp
{

/// Why a save is due (MvpPlan 3.7).
enum class SaveReason : std::uint8_t
{
  Interval,   // SAVE_INTERVAL_MINUTES have passed since the last save while the game was open
  VisitEnded, // a visit ended
  Exit        // the client is closing
};

/// When the run is saved (MvpPlan 3.7): at the end of every visit, every SAVE_INTERVAL_MINUTES
/// while the game is open, and on exit. It reads no clock and writes nothing: the client tells it
/// what happened and asks whether a save is due, saves, and says so. A save that fails is not
/// reported, so it stays due and is tried again the next time the client asks.
class SavePolicy
{
public:
  /// The game opened at _wallMilliseconds; the first interval runs from then.
  explicit SavePolicy(std::int64_t _openedWallMilliseconds) noexcept;

  /// A visit ended. A save is due at once.
  void VisitEnded() noexcept;
  /// The client is closing. A save is due at once, whatever else is.
  void Exiting() noexcept;

  /// Whether a save is due at _wallMilliseconds, and the most pressing reason: exit, then the end
  /// of a visit, then the interval.
  [[nodiscard]] std::optional<SaveReason> Due(std::int64_t _wallMilliseconds) const noexcept;

  /// The run was saved at _wallMilliseconds. Nothing is due, and the next interval runs from now.
  void Saved(std::int64_t _wallMilliseconds) noexcept;

  /// The wall time at which the interval next makes a save due, for the client to wake at.
  [[nodiscard]] std::int64_t NextIntervalWallMilliseconds() const noexcept;

private:
  std::int64_t m_lastSaveWallMilliseconds = 0;
  bool m_visitEnded = false;
  bool m_exiting = false;
};

} // namespace GameApp
