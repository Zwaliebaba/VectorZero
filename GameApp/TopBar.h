#pragma once

#include "BaseModel.h"
#include "SimTime.h"
#include "Ui.h"

#include <array>
#include <cstdint>
#include <optional>
#include <span>
#include <string>

namespace GameApp
{

/// The two tabs of the system screen (D175): the outpost's planet screen and the system map.
enum class SystemTab : std::uint8_t
{
  Outpost,
  SystemMap
};

/// Personnel already needed by built and queued facilities, against housing (D98).
/// There is no manual assignment mechanic: "available" means housing left after these commitments.
struct TopBarPersonnel
{
  std::int32_t committed = 0;
  std::int32_t housed = 0;
};

/// What the top bar shows on one frame.
struct TopBarFacts
{
  SystemTab tab = SystemTab::Outpost;
  PoolReading pool; // the stores of the outpost on screen, or the home's on the map
  CommonLogic::SimTime now;
  CommonLogic::SimDuration startSinceMonday;
  std::optional<TopBarPersonnel> personnel;
  bool offersBriefing = false; // "Briefing", the way to the seat screens while they stand (ADR-035)
};

/// What the top bar asks for on one frame.
struct TopBarResult
{
  std::optional<SystemTab> chosen; // a tab tapped, or its key pressed: 1 for the outpost, 2 for the map
  bool briefing = false;
};

/// How much of each store the top bar shows (D201): a store never leaves the bar. Where both do not fit,
/// the limit ("/ 150") goes first, or else the word over the amount, which the sign already says, then
/// both, then the sign; the amount always stays.
enum class StoreDetail : std::uint8_t
{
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
  float rate = 0.0f;   // net change, which stays visible at every detail level
};

/// The width _store takes at _detail.
[[nodiscard]] float StoreWidth(const StoreWidths& _store, StoreDetail _detail) noexcept;

/// The most detail at which every one of _stores fits in _available pixels, with _gap between each two; the
/// least, ValueOnly, when none does, since the amounts are drawn whatever the room.
[[nodiscard]] StoreDetail FitStores(float _available, std::span<const StoreWidths> _stores, float _gap) noexcept;

/// A store's condition as the reported amounts and rates describe it. Colour never carries it alone.
enum class StoreStatus : std::uint8_t
{
  Nominal,
  NearCapacity,
  Full,
  Reserve,
  Depleting
};

/// A pure presentation of one reported good, shared by indicators, details and tests.
struct StorePresentation
{
  std::wstring amount;
  std::wstring capacity;
  std::wstring rate; // signed net change per simulation day
  std::wstring status;
  float utilization = 0.0f;         // clamped for drawing; amount and capacity stay unmodified
  std::int64_t availableTenths = 0; // the amount above the protected reserve, never negative
  StoreStatus condition = StoreStatus::Nominal;
};

[[nodiscard]] StorePresentation PresentStore(const GoodReading& _good);

/// Where the top bar put things on its last frame, for tests.
struct TopBarLayout
{
  NeuronClient::Rect outpostTab;
  NeuronClient::Rect mapTab;
  std::array<NeuronClient::Rect, 2> stores; // materials, then propellant
  std::optional<NeuronClient::Rect> personnel;
  bool twoRows = false;
  StoreDetail storeDetail = StoreDetail::Full; // how much of the stores fitted (D201)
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
