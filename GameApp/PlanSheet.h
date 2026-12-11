#pragma once

#include "BaseModel.h"
#include "GovernorPlan.h"
#include "Ui.h"

#include <optional>
#include <string>

namespace GameApp
{

/// What the plan sheet asks for on one frame.
struct PlanSheetResult
{
  bool close = false;
  std::optional<CommonLogic::GovernorPlan> send; // "Send to the governor" was pressed on a changed plan
};

/// The sheet of a governed colony's plan (D101, D110, D112, SB.9, ADR-068): the dial, the project and
/// the supply rule's days, edited here and sent whole as one order at light speed. It shows the plan as
/// confirmed and, while one is on its way, as sent. Where the surplus goes is kept as it stands: in B a
/// colony has one other region to send it to, its home. Every figure on it is the base model's.
class PlanSheet
{
public:
  /// Opens the sheet on _plan: the edit starts from the plan last sent, or else the one in force.
  void Open(const ColonyPlan& _plan) noexcept
  {
    m_open = true;
    m_edit = _plan.sent.value_or(_plan.inForce);
  }
  void Close() noexcept
  {
    m_open = false;
  }
  [[nodiscard]] bool IsOpen() const noexcept
  {
    return m_open;
  }
  [[nodiscard]] const CommonLogic::GovernorPlan& Edit() const noexcept
  {
    return m_edit;
  }

  /// _lands: when an order sent now reaches the governor, and when its result is heard.
  [[nodiscard]] PlanSheetResult Show(NeuronClient::Ui& _ui, const NeuronClient::Rect& _area, const ColonyPlan& _plan,
                                     const std::wstring& _lands);

private:
  bool m_open = false;
  CommonLogic::GovernorPlan m_edit;
};

} // namespace GameApp
