#pragma once

#include "BaseModel.h"
#include "Ui.h"

#include <cstddef>
#include <functional>
#include <optional>
#include <span>

namespace GameApp
{

/// What the strike sheet asks for on one frame.
struct StrikeSheetResult
{
  bool close = false;
  std::optional<std::size_t> send; // "Send" was pressed: the offer it leaves from
};

/// The sheet that plans a strike on the raiders' base (D40, D419): how many guard ships, how fast, against
/// what odds, and whether they come home; and what to expect of it, worked out before it is sent. Every
/// figure on it is the offer's or PreviewStrike's; the sheet works none out.
class StrikeSheet
{
public:
  using Preview = std::function<std::optional<CommonLogic::StrikePreview>(std::size_t, const StrikeChoice&)>;

  /// Opens the sheet on _target, with every docked guard ship in the strike.
  void Open(CommonLogic::BodyId _target) noexcept
  {
    m_target = _target;
    m_choice.reset();
    m_offer = 0;
  }
  void Close() noexcept
  {
    m_target.reset();
  }
  [[nodiscard]] const std::optional<CommonLogic::BodyId>& Target() const noexcept
  {
    return m_target;
  }
  [[nodiscard]] StrikeChoice Choice() const noexcept
  {
    return m_choice.value_or(StrikeChoice{});
  }

  /// _offers: one for each base with a guard ship docked. _preview answers for an offer by its index.
  StrikeSheetResult Show(NeuronClient::Ui& _ui, const NeuronClient::Rect& _area, std::span<const StrikeOffer> _offers,
                         const Preview& _preview, CommonLogic::SimTime _now, CommonLogic::SimDuration _startSinceMonday);

private:
  std::optional<CommonLogic::BodyId> m_target;
  std::optional<StrikeChoice> m_choice; // nothing until the first frame has an offer to choose from
  std::size_t m_offer = 0;
};

} // namespace GameApp
