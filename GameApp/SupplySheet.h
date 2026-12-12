#pragma once

#include "BaseModel.h"
#include "Ui.h"

#include <cstdint>
#include <optional>
#include <string>

namespace GameApp
{

/// What the supply-rule sheet asks for on one frame.
struct SupplySheetResult
{
  bool close = false;
  std::optional<CommonLogic::GovernorPlan> send; // "Send" was pressed on a changed rule, or "Lift": its keepDays and sendTo
};

/// The sheet of home's supply rule (D148, SB.4, ADR-057): the days of its own output home keeps, and
/// the colony the rest goes to, edited here and sent as one order. It shows the rule as taken and,
/// while one is on its way, as sent. Home has none until one is taken, and a rule in force or on its
/// way may be lifted from here (D260).
class SupplySheet
{
public:
  /// Opens the sheet on _supply: the edit starts from the rule last sent, or else the one in force,
  /// or, with neither or one sent to lift it, keeping the most days and sending to the first colony.
  void Open(const SupplyRuleKnown& _supply) noexcept;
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

  /// _lands: when an order sent now lands, and when its result is heard.
  [[nodiscard]] SupplySheetResult Show(NeuronClient::Ui& _ui, const NeuronClient::Rect& _area, const SupplyRuleKnown& _supply,
                                       const std::wstring& _lands);

private:
  bool m_open = false;
  CommonLogic::GovernorPlan m_edit;
};

/// A supply rule in words, "keep 4 days, send the rest to Splint", naming its colony from _targets;
/// "lift the rule" for one that lifts it.
[[nodiscard]] std::wstring SupplyRuleText(const CommonLogic::GovernorPlan& _rule, const SupplyRuleKnown& _supply);

} // namespace GameApp
