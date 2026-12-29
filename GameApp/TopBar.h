#pragma once

#include "BaseModel.h"
#include "SimTime.h"
#include "Ui.h"

#include <array>
#include <cstdint>
#include <optional>
#include <span>
#include <string>
#include <string_view>
#include <vector>

namespace GameApp
{

/// The two tabs of the system screen (D175): the outpost's planet screen and the system map.
enum class SystemTab : std::uint8_t
{
  Outpost,
  SystemMap
};

/// The staff of the outpost on screen (D98): what its modules need once the queue is done, against what
/// its Command and Habitat house.
struct StaffReading
{
  std::int32_t needed = 0;
  std::int32_t housed = 0;
};

/// What the top bar shows on one frame.
struct TopBarFacts
{
  SystemTab tab = SystemTab::Outpost;
  PoolReading pool;                  // the stores of the outpost on screen, or the home's on the map
  std::optional<StaffReading> staff; // the same outpost's staff; nothing where there is no outpost to read
  std::optional<double> wallSeconds; // the wall clock while the screen is awake, for a changed figure's flash
  CommonLogic::SimTime now;
  CommonLogic::SimDuration startSinceMonday;
  bool gear = false;         // the gear that opens the game's menu (D332, D439), on the Outpost and System map screens
  bool settingsOpen = false; // the page is open: the gear is lit as a tab shown is
};

/// What the top bar asks for on one frame.
struct TopBarResult
{
  std::optional<SystemTab> chosen; // a tab tapped, or its key pressed: 1 for the outpost, 2 for the map
  bool shownAgain = false;         // the tab already on screen tapped, or its key pressed
  bool settings = false;           // Settings chosen in the gear's menu, or the gear tapped while the page is open, to close it
  bool quit = false;               // Quit game chosen in the gear's menu (D439)
};

/// The gear's target on the top bar, and the two items of the menu it opens (D439), for tests to touch.
inline constexpr NeuronClient::WidgetId TOP_BAR_GEAR = NeuronClient::MakeId("top-gear");
inline constexpr NeuronClient::WidgetId GAME_MENU_SETTINGS = NeuronClient::MakeId("game-menu-settings");
inline constexpr NeuronClient::WidgetId GAME_MENU_QUIT = NeuronClient::MakeId("game-menu-quit");

/// How much of each store the top bar shows (D201): a store never leaves the bar. Where both do not fit,
/// the limit ("/ 150") goes first, or else the word over the amount, which the sign already says, then
/// both, then the sign; the amount always stays.
enum class StoreDetail : std::uint8_t
{
  Rated,    // the sign, the word with the rate beside it, the amount and its limit (ADR-047)
  Full,     // the sign, the word, the amount and its limit
  NoLimit,  // the sign, the word and the amount
  NoName,   // the sign, the amount and its limit
  Bare,     // the sign and the amount
  ValueOnly // the amount
};

/// What one store takes, in pixels, at full detail.
struct StoreWidths
{
  float name = 0.0f;   // "MATERIALS"
  float amount = 0.0f; // "103.3"
  float limit = 0.0f;  // " / 150"
  float sign = 0.0f;   // its sign, with the gap before the text
  float rate = 0.0f;   // "+6/day" with the gap before it, beside the word; nothing when it has no rate
};

/// The width _store takes at _detail.
[[nodiscard]] float StoreWidth(const StoreWidths& _store, StoreDetail _detail) noexcept;

/// The most detail at which every one of _stores fits in _available pixels, with _gap between each two; the
/// least, ValueOnly, when none does, since the amounts are drawn whatever the room. Rated is tried only
/// when a store has a rate to show; the rate is the first thing to go (ADR-047), before the limit (D201).
[[nodiscard]] StoreDetail FitStores(float _available, std::span<const StoreWidths> _stores, float _gap) noexcept;

/// How a store stands against its limit and its rate, as the meter and the rate's word say it (ADR-047).
/// The colour goes with a word, never alone: "Full" where output is lost, the rate's sign otherwise.
enum class StoreState : std::uint8_t
{
  Steady,   // it neither fills nor drains
  Filling,  // it fills, with room to spare
  NearFull, // it fills, and is at METER_NEAR_FULL_SHARE of its limit or more
  Losing,   // it is full and still fills: what passes the limit is lost (D127)
  Draining  // it drains
};

[[nodiscard]] StoreState StoreStateOf(const GoodReading& _good) noexcept;

/// The rate beside a store's word: "+6/day", "-1.5/day", "Full" while it is losing, "Steady" when it
/// neither fills nor drains. The rules give the rate per day (D21), and so does the bar.
[[nodiscard]] std::wstring StoreRateText(const GoodReading& _good);

/// How long until a store reaches its limit, filling, or empty, draining, at today's rate; nothing when it
/// is steady, or is already there.
[[nodiscard]] std::optional<CommonLogic::SimDuration> TimeToLimit(const GoodReading& _good) noexcept;

/// What a store's popover says, line by line: what it holds of its limit, its rate, when it fills or
/// empties at that rate, and what a full store does. Every figure is the rules'; the time is their rate
/// carried forward, and says so.
[[nodiscard]] std::vector<std::wstring> StoreDetailLines(std::wstring_view _name, const GoodReading& _good);

/// The line under the staff's figure: "4 free", "None free", or "2 short" when the queue needs more than
/// is housed (D98).
[[nodiscard]] std::wstring StaffFreeText(const StaffReading& _staff);

/// Where the top bar put things on its last frame, for tests.
struct TopBarLayout
{
  NeuronClient::Rect outpostTab;
  NeuronClient::Rect mapTab;
  bool twoRows = false;
  std::optional<NeuronClient::Rect> gear;      // what the gear is drawn in; its target is a full 9 mm about its middle
  StoreDetail storeDetail = StoreDetail::Full; // how much of the stores fitted (D201)
  std::vector<NeuronClient::Rect> stores;      // each store's block, materials first, then propellant
  std::optional<NeuronClient::Rect> staff;     // the staff's block, where it fitted
  bool flashing = false;                       // a figure that changed is lit: worth a redraw at the pulse's cadence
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
  std::array<std::int64_t, 3> m_lastAmounts = {-1, -1, -1}; // materials, propellant and staff as last drawn
  std::array<double, 3> m_changedAt = {-1.0e9, -1.0e9, -1.0e9};
};

/// "DAY 1": the day of the run, counted from its first day, as the clock reads it.
[[nodiscard]] std::wstring RunDayText(CommonLogic::SimTime _now, CommonLogic::SimDuration _startSinceMonday);
/// "19:01": the clock time, to the minute.
[[nodiscard]] std::wstring ClockTimeText(CommonLogic::SimTime _now, CommonLogic::SimDuration _startSinceMonday);

} // namespace GameApp
