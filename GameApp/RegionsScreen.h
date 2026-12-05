#pragma once

#include "Ids.h"
#include "SeatBrief.h"
#include "SeatFeed.h"
#include "Ui.h"

#include <cstddef>
#include <cstdint>
#include <optional>
#include <string>
#include <vector>

namespace GameApp
{

/// What the regions screen did on one frame.
struct RegionsResult
{
  bool entryOpened = false;
  std::uint32_t ordersSent = 0;
  std::optional<CommonLogic::ForceId> compose; // the player asked for an operation for this force
};

/// The regions on a ladder of light-time from the seat (MvpPlan 3.10). Each row: the stores with
/// the age of their figures, the settlements with their response budgets, the forces, and the
/// region's doctrine with its accepted odds. An opened region changes its doctrine and odds by
/// order, and a change in flight shows "in force there" and "confirmed here".
class RegionsScreen
{
public:
  RegionsResult Show(NeuronClient::Ui& _ui, const NeuronClient::Rect& _area, const SeatFeed& _feed, const SeatOrders& _orders);

  /// The brief's regions, nearest the seat in light first.
  [[nodiscard]] static std::vector<const CommonLogic::BriefRegion*> Ladder(const SeatFeed& _feed);

  /// A region's row on the ladder.
  [[nodiscard]] static std::wstring RowText(const SeatFeed& _feed, const CommonLogic::BriefRegion& _region);

private:
  void ShowRegion(NeuronClient::Ui& _ui, const NeuronClient::Rect& _area, const CommonLogic::BriefRegion& _region, const SeatFeed& _feed,
                  const SeatOrders& _orders, bool _withBack, RegionsResult& _result);

  NeuronClient::Ui::ListState m_list;
  std::optional<CommonLogic::PlaceId> m_open;
  bool m_entryShown = false; // on one column: the region is shown in place of the ladder
  std::wstring m_status;
};

} // namespace GameApp
