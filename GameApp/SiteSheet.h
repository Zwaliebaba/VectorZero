#pragma once

#include "BaseModel.h"
#include "Ui.h"

#include <cstddef>
#include <cstdint>
#include <optional>
#include <span>

namespace GameApp
{

/// What the site sheet asks for on one frame.
struct SiteSheetResult
{
  bool close = false;
  std::optional<ModuleKind> enqueue; // "Add to build queue" was pressed for this module
  std::optional<ModuleKind> cancel;  // "Cancel build" was pressed for the build of this module (D126)
};

/// The sheet a tapped build site opens (SA.5, D85): on a free site, a choice of module; on a built
/// one, its next level. Either way it shows what the next level costs in materials and propellant
/// against the pool, how long it takes and when it would be done, the staff it needs against what is
/// housed (D98), and what it gives. A module that cannot be built is shown dimmed with the reason. A
/// site whose build is in the queue shows when it is done and what cancelling it gives back (D126).
/// Every figure on it is the base model's (SiteOffer); the sheet works none out.
class SiteSheet
{
public:
  /// Opens the sheet on _site, with nothing chosen yet.
  void Open(std::uint32_t _site) noexcept;
  void Close() noexcept
  {
    m_site.reset();
  }
  [[nodiscard]] std::optional<std::uint32_t> Site() const noexcept
  {
    return m_site;
  }

  SiteSheetResult Show(NeuronClient::Ui& _ui, const NeuronClient::Rect& _area, const BaseSnapshot& _base,
                       std::span<const SiteOffer> _offers);

private:
  void ShowFacts(NeuronClient::Ui& _ui, const NeuronClient::Rect& _area, const BaseSnapshot& _base, const SiteOffer& _offer);
  void ShowFactRows(NeuronClient::Ui& _ui, const NeuronClient::Rect& _area, const BaseSnapshot& _base, const SiteOffer& _offer);

  std::optional<std::uint32_t> m_site;
  std::size_t m_choice = 0; // the offer shown, by index
};

} // namespace GameApp
