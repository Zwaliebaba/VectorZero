#pragma once

#include "DeskScreen.h"
#include "ComingScreen.h"
#include "MapScreen.h"
#include "OrderComposer.h"
#include "RegionsScreen.h"
#include "SeatFeed.h"
#include "Ui.h"

#include <cstddef>
#include <cstdint>
#include <optional>

namespace GameApp
{

/// What the seat screens ask of the client after a frame, and what the visit's record counts.
struct SeatScreensResult
{
  bool endVisit = false;      // the desk's "End visit" (the owner's answer of 5 December 2026)
  bool openDeveloper = false; // the desk's place for the developer page, behind --dev
  bool toggleFullScreen = false;
  std::uint32_t entriesShown = 0;
  std::uint32_t actionsTaken = 0;
  bool expectedOpenedWithNothingToDecide = false;
  std::optional<double> redrawAfterSimSeconds; // the map's: how much sim time may pass before it must be drawn again
  bool raidCardOpened = false;                 // for the drill (Interface.md 11.2, step 3): set by the Briefing (S4.14)
  bool siegeReportOpened = false;              // for the drill (step 7): set by the Briefing (S4.14)
};

/// The four screens of stage 4 (MvpPlan 3.10, S4.8) behind tabs, keys 1 to 3: the desk, the
/// regions and what's coming, with the order composer in front of them while an operation is
/// being drafted. Above them, the seat's clock and the buttons a finger needs: a new operation,
/// "End visit", the developer page under --dev, and full screen (ADR-002).
///
/// The map (S5.1) stands where MvpPlan 3.10 puts it. With three panes it is the third, beside the
/// desk and its entry. With fewer, the screens are a sequence, desk, then entry, then map: "Map"
/// in the row of buttons, or the 4 key, goes to it, and "Back", the key again or a tab comes back.
class SeatScreens
{
public:
  SeatScreensResult Show(NeuronClient::Ui& _ui, const SeatFeed& _feed, const SeatOrders& _orders, bool _developer, bool _fullScreen);

  [[nodiscard]] std::size_t Tab() const noexcept
  {
    return m_tab;
  }
  [[nodiscard]] bool Composing() const noexcept
  {
    return m_composing;
  }
  /// Whether the map is the screen shown, in the sequence of a narrower screen.
  [[nodiscard]] bool MapShown() const noexcept
  {
    return m_mapShown;
  }

private:
  /// The tab's screen, or the composer in front of it, in _content.
  void ShowContent(NeuronClient::Ui& _ui, const NeuronClient::Rect& _content, const SeatFeed& _feed, const SeatOrders& _orders,
                   SeatScreensResult& _result);

  std::size_t m_tab = 0;
  bool m_composing = false;
  bool m_mapShown = false;
  DeskScreen m_desk;
  RegionsScreen m_regions;
  ComingScreen m_coming;
  OrderComposer m_composer;
  MapScreen m_map;
};

} // namespace GameApp
