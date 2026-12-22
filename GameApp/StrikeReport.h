#pragma once

#include "BaseModel.h"
#include "OperationPlan.h"
#include "PlaceView.h"
#include "SeatFeed.h"
#include "SimTime.h"
#include "Ui.h"

#include <cstddef>
#include <cstdint>
#include <optional>
#include <string>
#include <vector>

namespace GameApp
{

/// How long a strike's result, and the trace of a base that follows one, stand above the offers.
inline constexpr CommonLogic::SimDuration HEADLINE_FOR = CommonLogic::SimDuration::Days(1);

/// What the seat last heard holds a raid source: from its survey, or from a strike that came after it.
struct GuardHeard
{
  std::int32_t points = 0;
  CommonLogic::SimTime at;
  bool byStrike = false;
};

[[nodiscard]] std::optional<GuardHeard> GuardHeardAt(const CommonLogic::PlaceView& _view, CommonLogic::BodyId _body);

/// Until when a buoy of the seat's watches _body (D432): it tells each change of the strength there, so
/// what was last heard still holds, but for the light. Nothing where none does.
[[nodiscard]] std::optional<CommonLogic::SimTime> WatchedUntil(const CommonLogic::PlaceView& _view, CommonLogic::BodyId _body,
                                                               CommonLogic::SimTime _now);

/// Whether the seat has heard that a strike destroyed every raider at _body, which fells their base (D422).
[[nodiscard]] bool BaseFellAt(const CommonLogic::PlaceView& _view, CommonLogic::BodyId _body);

/// How a strike of guard ships went, as far as its word has come (D420): what its order's marks say, in
/// words for the rail and the report sheet.
struct StrikeStory
{
  std::uint64_t order = 0;
  CommonLogic::BodyId target;
  std::wstring place;    // "Raiders' base"
  std::wstring headline; // "Strike won at Raiders' base"
  std::wstring detail;   // "3 raiders destroyed, 1 ship lost."
  std::wstring after;    // what the ships do now: "The other 2 are coming home."; empty when none is left
  std::size_t sent = 0;
  std::optional<CommonLogic::BattleReport> battle; // the last it reported
  bool lost = false;                               // no word came: every ship is counted lost
  bool bad = false;                                // lost, thrown back or turned back
  CommonLogic::SimTime at;                         // when it happened; lost: when word was due
  CommonLogic::SimTime heard;
  std::optional<CommonLogic::SimTime> home; // when word came that those left are home
};

/// Nothing for an order that is no strike of guard ships, or one whose word has not come.
[[nodiscard]] std::optional<StrikeStory> StrikeStoryOf(const CommonLogic::OrderRecord& _record, const CommonLogic::StarSystem& _system,
                                                       CommonLogic::SimDuration _startSinceMonday);

/// The last strike on _body whose word has come, or nothing.
[[nodiscard]] const CommonLogic::OrderRecord* LastStrikeOn(const CommonLogic::PlaceView& _view, CommonLogic::BodyId _body);

/// "News" for each strike: how it went, and once those left are home, that they are.
void AppendStrikeNews(std::vector<RailItem>& _items, const SeatFeed& _feed, CommonLogic::SimDuration _startSinceMonday);

/// The report of a strike (D420): both sides before and after, what the ships do now, and each moment as
/// it was heard.
class StrikeReportSheet
{
public:
  void Open(std::uint64_t _order) noexcept
  {
    m_order = _order;
  }
  void Close() noexcept
  {
    m_order.reset();
  }
  [[nodiscard]] const std::optional<std::uint64_t>& Order() const noexcept
  {
    return m_order;
  }

  /// True when it was closed.
  [[nodiscard]] bool Show(NeuronClient::Ui& _ui, const NeuronClient::Rect& _area, const CommonLogic::OrderRecord& _record,
                          const StrikeStory& _story, CommonLogic::SimDuration _startSinceMonday) const;

private:
  std::optional<std::uint64_t> m_order;
};

} // namespace GameApp
