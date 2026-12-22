#pragma once

#include "BaseModel.h"
#include "GuardOrders.h"
#include "Ui.h"

#include <optional>
#include <string>

namespace GameApp
{

/// What the guard-orders sheet asks for on one frame.
struct GuardSheetResult
{
  bool close = false;
  std::optional<CommonLogic::GuardOrders> send; // "Send the orders" was pressed on changed ones
};

/// The sheet of what home's guard ships do by themselves (D433, ADR-100): how many stay when a colony
/// asks for reinforcements, and how many fly with each loaded freighter, edited here and sent as one
/// order. Each half is shown once its research is done. It shows the orders as taken and, while some are
/// on their way, as sent.
class GuardSheet
{
public:
  /// Opens the sheet on _guards: the edit starts from the orders last sent, or else those in force.
  void Open(const GuardOrdersKnown& _guards) noexcept;
  void Close() noexcept
  {
    m_open = false;
  }
  [[nodiscard]] bool IsOpen() const noexcept
  {
    return m_open;
  }
  [[nodiscard]] const CommonLogic::GuardOrders& Edit() const noexcept
  {
    return m_edit;
  }

  /// _lands: when an order sent now lands, and when its result is heard.
  [[nodiscard]] GuardSheetResult Show(NeuronClient::Ui& _ui, const NeuronClient::Rect& _area, const GuardOrdersKnown& _guards,
                                      const std::wstring& _lands);

private:
  bool m_open = false;
  CommonLogic::GuardOrders m_edit;
};

/// Guard orders in words, "go to a colony that asks, keep 1, 2 with each freighter"; "none" for orders
/// that ask nothing.
[[nodiscard]] std::wstring GuardOrdersText(const CommonLogic::GuardOrders& _orders);

} // namespace GameApp
