#pragma once

#include "BaseModel.h"
#include "GovernorPlan.h"
#include "Ui.h"

#include <cstdint>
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
    m_answering.reset();
  }
  /// Opens the sheet from "Alter" on the governor's project request _request (SB.9, ADR-069): the edit
  /// is the plan last sent, or else the one in force, with the project _drafted names, and sending it
  /// answers the request.
  void OpenAnswering(const ColonyPlan& _plan, const CommonLogic::GovernorPlan& _drafted, std::uint32_t _request) noexcept
  {
    Open(_plan);
    m_edit.project = _drafted.project;
    m_edit.projectLevel = _drafted.projectLevel;
    m_answering = _request;
  }
  void Close() noexcept
  {
    m_open = false;
    m_answering.reset();
  }
  /// The request sending the plan answers, when the sheet was opened from one.
  [[nodiscard]] std::optional<std::uint32_t> Answering() const noexcept
  {
    return m_answering;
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
  std::optional<std::uint32_t> m_answering;
};

} // namespace GameApp
