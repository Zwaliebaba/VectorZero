#pragma once

#include "BaseModel.h"
#include "SimTime.h"
#include "Ui.h"

#include <cstdint>
#include <optional>
#include <string>

namespace GameApp
{

/// The two tabs of the system screen (D175): the outpost's planet screen and the system map.
enum class SystemTab : std::uint8_t
{
  Outpost,
  SystemMap
};

/// What the top bar shows on one frame.
struct TopBarFacts
{
  SystemTab tab = SystemTab::Outpost;
  PoolReading pool; // the stores of the outpost on screen, or the home's on the map
  CommonLogic::SimTime now;
  CommonLogic::SimDuration startSinceMonday;
  bool offersBriefing = false; // "Briefing", the way to the seat screens while they stand (ADR-035)
};

/// What the top bar asks for on one frame.
struct TopBarResult
{
  std::optional<SystemTab> chosen; // a tab tapped, or its key pressed: 1 for the outpost, 2 for the map
  bool briefing = false;
};

/// Where the top bar put things on its last frame, for tests.
struct TopBarLayout
{
  NeuronClient::Rect outpostTab;
  NeuronClient::Rect mapTab;
  bool twoRows = false;
};

/// The top bar both tabs share (D175, D178, ADR-040): the game's mark, the two tabs, the stores with
/// their limits, and the day of the run with the time. In landscape it is one row; on a phone or a
/// portrait tablet the stores and the time go to a second row under the tabs.
class TopBar
{
public:
  /// The bar's height at _ui's sizes, in one row or two.
  [[nodiscard]] static float Height(const NeuronClient::Ui& _ui, bool _twoRows) noexcept;

  TopBarResult Show(NeuronClient::Ui& _ui, const NeuronClient::Rect& _bar, const TopBarFacts& _facts);

  [[nodiscard]] const TopBarLayout& Layout() const noexcept
  {
    return m_layout;
  }

private:
  TopBarLayout m_layout;
};

/// "DAY 1": the day of the run, counted from its first day, as the clock reads it.
[[nodiscard]] std::wstring RunDayText(CommonLogic::SimTime _now, CommonLogic::SimDuration _startSinceMonday);
/// "19:01": the clock time, to the minute.
[[nodiscard]] std::wstring ClockTimeText(CommonLogic::SimTime _now, CommonLogic::SimDuration _startSinceMonday);

} // namespace GameApp
