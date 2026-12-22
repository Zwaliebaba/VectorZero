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
  std::optional<ModuleKind> enqueue;                       // "Add to build queue" was pressed for this module
  std::optional<ModuleKind> cancel;                        // "Cancel build" was pressed for the build of this module (D126)
  std::optional<CommonLogic::ShipKind> orderShip;          // "Order" was pressed for a ship of this kind (SA.3)
  bool orderParts = false;                                 // "Make" was pressed for a batch of parts (C-67)
  std::optional<std::uint32_t> cancelShip;                 // "Cancel" was pressed for the ship at this place in the queue
  std::optional<CommonLogic::ResearchItem> startResearch;  // "Research" was pressed for this item (ADR-031)
  std::optional<CommonLogic::ResearchItem> cancelResearch; // "Cancel" was pressed for this item of the Lab's queue
  std::optional<std::int32_t> setRun;                      // "Set" was pressed for this run, an index into RUN_MINUTES (D378)
  bool ground = false;                                     // the Ground tab was pressed: the ground, on this works' field
};

/// The sheet a tapped build site opens (SA.5, D85): on a free site, a choice of module; on a built
/// one, its next level. Either way it shows what the next level costs in materials and propellant
/// against the pool, how long it takes and when it would be done, the staff it needs against what is
/// housed (D98), and what it gives. A module that cannot be built is shown dimmed with the reason. A
/// site whose build is in the queue shows when it is done and what cancelling it gives back (D126).
/// A works at home has a tab for its run beside its next level (C-59, D378), and one that opens the ground on
/// its field (D417). Every figure on it is the
/// base model's (SiteOffer) or the rules' (RUN_MINUTES); the sheet works none out.
class SiteSheet
{
public:
  /// Opens the sheet on _site, with nothing chosen yet; or, with _module, on that module's next level:
  /// chosen among a free site's offers, and on a built Shipyard's or Lab's Upgrade tab (C-04).
  void Open(std::uint32_t _site, std::optional<ModuleKind> _module = std::nullopt) noexcept;
  void Close() noexcept
  {
    m_site.reset();
    m_inspectedAt.reset();
  }
  [[nodiscard]] std::optional<std::uint32_t> Site() const noexcept
  {
    return m_site;
  }

  /// _ships are the Shipyard's offers (SA.3): on a built Shipyard the sheet has two tabs, its ships
  /// and its next level. _research are the Lab's (ADR-031): on a built Lab it has two tabs likewise,
  /// its research and its next level, and the research tab stays while its next level is queued.
  SiteSheetResult Show(NeuronClient::Ui& _ui, const NeuronClient::Rect& _area, const BaseSnapshot& _base,
                       std::span<const SiteOffer> _offers, std::span<const ShipOffer> _ships = {},
                       std::span<const ResearchOffer> _research = {});

private:
  void ShowResearch(NeuronClient::Ui& _ui, const NeuronClient::Rect& _area, const BaseSnapshot& _base,
                    std::span<const ResearchOffer> _research, SiteSheetResult& _result);

  void ShowShips(NeuronClient::Ui& _ui, const NeuronClient::Rect& _area, const BaseSnapshot& _base, std::span<const ShipOffer> _ships,
                 SiteSheetResult& _result);

  void ShowRun(NeuronClient::Ui& _ui, const NeuronClient::Rect& _area, const BaseSnapshot& _base, const WorksRun& _run,
               SiteSheetResult& _result);

  void ShowFacts(NeuronClient::Ui& _ui, const NeuronClient::Rect& _area, const BaseSnapshot& _base, const SiteOffer& _offer);
  void ShowFactRows(NeuronClient::Ui& _ui, const NeuronClient::Rect& _area, const BaseSnapshot& _base, const SiteOffer& _offer);

  std::optional<std::uint32_t> m_site;
  std::optional<std::int64_t> m_inspectedAt;
  std::size_t m_choice = 0;            // the offer shown, by index
  std::optional<ModuleKind> m_opensOn; // the module to choose once the offers are known (C-04)
  std::size_t m_tab = 0;               // on a built Shipyard, Lab or works at home: 0 its ships, research or run, 1 its next level;
                                       // on a works, 2 opens its ground and goes back to 0
  std::size_t m_firstBranch = 0;       // the research tab's first branch shown, when they do not all fit (C-04)
  std::size_t m_firstShip = 0;         // the ships tab's first ship shown, the same way (D432)
};

} // namespace GameApp
