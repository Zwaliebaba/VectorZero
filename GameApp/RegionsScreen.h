#pragma once

#include "Catalogue.h"
#include "Fight.h"
#include "Ids.h"
#include "SeatBrief.h"
#include "SeatFeed.h"
#include "Ui.h"

#include <array>
#include <cstddef>
#include <cstdint>
#include <functional>
#include <optional>
#include <span>
#include <string>
#include <vector>

namespace GameApp
{

/// What the regions screen did on one frame.
struct RegionsResult
{
  std::optional<CommonLogic::BodyId> viewedBody;
  bool entryOpened = false;
  std::uint32_t ordersSent = 0;
  std::optional<CommonLogic::ForceId> compose; // the player asked for an operation for this force
  bool newOperation = false;                   // the player asked for an operation, with no force chosen
};

/// The Regions tab and the Standing orders page (Interface.md 6, MvpPlan S4.15). The regions are
/// cards on a ladder of light from the seat, nearest first: a status in words, each place with its
/// response line, the forces, and the stores with their age. A region opens to the same at length,
/// with an operation for each force; its standing orders are a page of their own, one section per
/// situation and one for the fight limit, each a group of options with what it does. Changes are
/// collected and sent from one button, one order each, and a change in flight shows in its section
/// when it is in force there and when it is confirmed here.
class RegionsScreen
{
public:
  RegionsResult Show(NeuronClient::Ui& _ui, const NeuronClient::Rect& _area, const SeatFeed& _feed, const SeatOrders& _orders);

  /// Opens _region's Standing orders page: a decision card's "Change standing orders" (Interface.md 6).
  void OpenStandingOrders(CommonLogic::PlaceId _region) noexcept;

  /// The brief's regions, nearest the seat in light first.
  [[nodiscard]] static std::vector<const CommonLogic::BriefRegion*> Ladder(const SeatFeed& _feed);

private:
  /// What stands beside the ladder, or in its place on one column.
  enum class Detail : std::uint8_t
  {
    None,
    Region,
    StandingOrders
  };

  /// A piece of a page that is laid out whole: its height at the page's width, and how to draw it.
  struct Block
  {
    float height = 0.0f;
    std::function<void(const NeuronClient::Rect&)> draw;
  };

  void ShowLadder(NeuronClient::Ui& _ui, const NeuronClient::Rect& _area, const SeatFeed& _feed,
                  const std::vector<const CommonLogic::BriefRegion*>& _ladder, RegionsResult& _result);
  void ShowRegion(NeuronClient::Ui& _ui, const NeuronClient::Rect& _area, const CommonLogic::BriefRegion& _region, const SeatFeed& _feed,
                  bool _withBack, RegionsResult& _result);
  void ShowStandingOrders(NeuronClient::Ui& _ui, const NeuronClient::Rect& _area, const CommonLogic::BriefRegion& _region,
                          const SeatFeed& _feed, const SeatOrders& _orders, RegionsResult& _result);

  /// Draws _blocks in _area a page at a time, whole blocks only, with a bar to turn the page when
  /// they do not fit on one.
  static void ShowPaged(NeuronClient::Ui& _ui, const NeuronClient::Rect& _area, std::span<const Block> _blocks, std::size_t& _page,
                        NeuronClient::WidgetId _id);

  /// Forgets the changes not yet sent.
  void ForgetChanges() noexcept;
  [[nodiscard]] std::size_t ChangeCount() const noexcept;

  std::optional<CommonLogic::PlaceId> m_open;
  Detail m_detail = Detail::None;
  std::size_t m_ladderPage = 0;
  std::size_t m_detailPage = 0;
  std::size_t m_standingCategory = 0;

  // The Standing orders page's changes, not yet sent, for the region m_open names.
  std::optional<CommonLogic::AcceptedOdds> m_pendingOdds;
  std::array<std::optional<CommonLogic::Response>, CommonLogic::SITUATION_KIND_COUNT> m_pendingAnswers{};
  std::wstring m_status;
};

} // namespace GameApp
