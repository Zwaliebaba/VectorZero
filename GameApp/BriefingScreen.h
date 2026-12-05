#pragma once

#include "Briefing.h"
#include "DelayBarView.h"
#include "SeatFeed.h"
#include "Ui.h"

#include <cstddef>
#include <cstdint>
#include <functional>
#include <map>
#include <optional>
#include <set>
#include <string>
#include <tuple>
#include <utility>
#include <vector>

namespace GameApp
{

/// What the Briefing did on one frame, for the frame around it and the visit's record.
struct BriefingResult
{
  bool cardOpened = false;
  std::uint32_t ordersSent = 0;
  bool compose = false;                                 // "Plan an operation"
  bool openRegions = false;                             // "Look at your regions", "Change standing orders"
  std::optional<CommonLogic::PlaceId> standingOrdersOf; // "Change standing orders": the card's region, whose page opens
  bool openGlossary = false;
  bool showOnMap = false;
  std::optional<CommonLogic::BriefingCard> chosen; // the card opened in this frame
  /// The card shown open in this frame, however it came to be: tapped, asked for by another screen,
  /// or the first card, shown beside the list when nothing is opened (Interface.md 5.12). The map
  /// follows it (8.1).
  std::optional<CommonLogic::BriefingCard> shown;

  // What the first-encounter hints of Interface.md 10.2 wait for, and where to point.
  std::optional<NeuronClient::Rect> chipShown;     // a light-age chip was drawn
  std::optional<NeuronClient::Rect> barShown;      // a decision card was opened, and its delay bar drawn
  std::optional<NeuronClient::Rect> standingShown; // a "Yours to change" or "Handled for you" card was drawn
  std::optional<NeuronClient::Rect> quietShown;    // the Briefing is quiet
  std::optional<NeuronClient::Rect> wouldNotFight; // a "Now:" line says an answer would not fight

  // What the drill's coach marks point at (Interface.md 11.2), where this frame drew it.
  std::optional<NeuronClient::Rect> headlineShown;
  std::optional<NeuronClient::Rect> raidRow;             // the first raid card of the list
  std::optional<NeuronClient::Rect> inMotionRow;         // the first "In motion" card of the list
  std::optional<NeuronClient::Rect> siegeRow;            // the first card of the list that stands for a siege
  std::optional<NeuronClient::Rect> answersShown;        // the opened card's answers
  std::optional<NeuronClient::Rect> cardShown;           // the opened card, its footer included
  std::optional<NeuronClient::Rect> changeStandingShown; // the opened card's "Change standing orders"
};

/// The seat's first page (Interface.md 5), in place of the desk: the headline, then the cards in
/// five groups, and a card opened beside them from two panes up, or in place of them on a phone.
/// It reads CommonLogic::ReadBriefing and nothing else, and sends the orders the desk sent.
class BriefingScreen
{
public:
  BriefingResult Show(NeuronClient::Ui& _ui, const NeuronClient::Rect& _area, const SeatFeed& _feed, const SeatOrders& _orders);

  /// Opens, on the next frame, the card that stands for the situation _situation of _region (its id
  /// in the region's count): a row of What's coming tapped.
  void OpenSituation(CommonLogic::PlaceId _region, std::uint32_t _situation) noexcept
  {
    m_pendingOpen = std::pair(_region, _situation);
  }

  /// Opens, on the next frame, the raid card of _contact: "Open its card" on the map.
  void OpenContact(CommonLogic::ForceId _contact) noexcept
  {
    m_pendingContact = _contact;
  }

  [[nodiscard]] bool CardOpen() const noexcept
  {
    return m_open.has_value();
  }

  /// The height of the opened card's content, laid out whole, as the last frame drew it: on a phone
  /// it is no more than about one and a half screens (Interface.md 5.4).
  [[nodiscard]] float CardHeightPixels() const noexcept
  {
    return m_cardHeight;
  }

  /// The delay bar of the opened card, as the last frame laid it out.
  [[nodiscard]] const DelayBarView& Bar() const noexcept
  {
    return m_bar;
  }

  /// A block of a page: its height, and how to draw it in a rectangle of that height.
  struct Block
  {
    float height = 0.0f;
    std::function<void(const NeuronClient::Rect&)> draw;
  };

private:
  /// Which card is open, by what it stands for, so that it stays open as the Briefing is read again.
  using CardKey = std::tuple<std::uint8_t, std::uint16_t, std::size_t, std::uint64_t, std::size_t>;
  [[nodiscard]] static CardKey KeyOf(const CommonLogic::BriefingCard& _card) noexcept;

  [[nodiscard]] std::size_t UnopenedOf(const CommonLogic::Briefing& _briefing) const;
  void ShowList(NeuronClient::Ui& _ui, const NeuronClient::Rect& _area, const CommonLogic::Briefing& _briefing, const SeatFeed& _feed,
                bool _withHeadline, BriefingResult& _result);
  void ShowCard(NeuronClient::Ui& _ui, const NeuronClient::Rect& _area, const CommonLogic::BriefingCard& _card, const SeatFeed& _feed,
                const SeatOrders& _orders, bool _withBack, BriefingResult& _result);
  void ShowComparison(NeuronClient::Ui& _ui, const NeuronClient::Rect& _area, const CommonLogic::BriefingCard& _card,
                      const SeatFeed& _feed);

  /// Draws _blocks from the first shown down _area, a whole block at a time, and turns to the next
  /// or the previous on a swipe, the wheel, or "More"/"Back up". Returns the height of all of them.
  float ShowBlocks(NeuronClient::Ui& _ui, NeuronClient::WidgetId _id, const NeuronClient::Rect& _area, const std::vector<Block>& _blocks,
                   std::size_t& _first);

  std::optional<CardKey> m_open;
  std::optional<std::pair<CommonLogic::PlaceId, std::uint32_t>> m_pendingOpen;
  std::optional<CommonLogic::ForceId> m_pendingContact;
  std::optional<CardKey> m_shown; // the card drawn last, whose answer and folds the state below holds
  bool m_cardShown = false;       // on a phone: the card is shown in place of the list
  bool m_comparing = false;
  bool m_whyOpen = false;
  bool m_aimsOpen = false;
  bool m_makeStanding = false;
  std::optional<std::size_t> m_chosen;
  bool m_perPlaceOpen = false;                   // a raid card's "Different answer for one place…"
  std::map<std::size_t, std::size_t> m_perPlace; // a raid card's situation, by index, to the answer chosen for it alone
  std::set<CardKey> m_kept;                      // "Yours to change" cards whose standing orders the player kept
  std::set<CardKey> m_opened;                    // cards the player has opened, for the headline's count
  std::size_t m_listFirst = 0;
  std::size_t m_cardFirst = 0;
  float m_cardHeight = 0.0f;
  DelayBarView m_bar;
};

} // namespace GameApp
