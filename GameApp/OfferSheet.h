#pragma once

#include "BaseModel.h"
#include "Ui.h"

#include <cstdint>
#include <optional>

namespace GameApp
{

/// What the offer sheet asks for on one frame.
struct OfferSheetResult
{
  bool close = false;
  std::optional<bool> answer; // "Take" (true) or "Decline" (false) was pressed
};

/// The sheet an offer of the rail opens (D120, ADR-033): what it gives and costs, how it is paid and
/// carried out, when it expires, and Take or Decline. Every figure on it is the base model's
/// (OpportunityCard); the sheet works none out.
class OfferSheet
{
public:
  void Open(std::uint32_t _opportunity) noexcept
  {
    m_opportunity = _opportunity;
  }
  void Close() noexcept
  {
    m_opportunity.reset();
  }
  [[nodiscard]] std::optional<std::uint32_t> Opportunity() const noexcept
  {
    return m_opportunity;
  }

  [[nodiscard]] OfferSheetResult Show(NeuronClient::Ui& _ui, const NeuronClient::Rect& _area, const BaseSnapshot& _base,
                                      const OpportunityCard& _card) const;

private:
  std::optional<std::uint32_t> m_opportunity;
};

} // namespace GameApp
