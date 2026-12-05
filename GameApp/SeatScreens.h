#pragma once

#include "DeskScreen.h"
#include "ExpectedScreen.h"
#include "OrderComposer.h"
#include "RegionsScreen.h"
#include "SeatFeed.h"
#include "Ui.h"

#include <cstddef>
#include <cstdint>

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
};

/// The four screens of stage 4 (MvpPlan 3.10, S4.8) behind tabs, keys 1 to 3: the desk, the
/// regions and what is expected, with the order composer in front of them while an operation is
/// being drafted. Above them, the seat's clock and the buttons a finger needs: a new operation,
/// "End visit", the developer page under --dev, and full screen (ADR-002).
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

private:
  std::size_t m_tab = 0;
  bool m_composing = false;
  DeskScreen m_desk;
  RegionsScreen m_regions;
  ExpectedScreen m_expected;
  OrderComposer m_composer;
};

} // namespace GameApp
