#pragma once

#include "BriefingScreen.h"
#include "ComingScreen.h"
#include "Drill.h"
#include "Glossary.h"
#include "Hints.h"
#include "MapScreen.h"
#include "MapSubject.h"
#include "OrderComposer.h"
#include "RegionsScreen.h"
#include "SeatFeed.h"
#include "Ui.h"

#include <array>
#include <cstddef>
#include <cstdint>
#include <optional>
#include <string>

namespace GameApp
{

/// What the seat screens ask of the client after a frame, and what the visit's record counts.
struct SeatScreensResult
{
  bool endVisit = false;      // "Done for now" (Interface.md 5.8), which ends the visit as "End visit" did
  std::wstring doneSheet;     // the sheet shown before the visit's two questions
  bool openDeveloper = false; // "⋯ › Developer", behind --dev
  bool toggleFullScreen = false;
  bool hintsChanged = false; // a hint was seen, or "Show hints again" was chosen: the run folder's record is due
  std::uint32_t entriesShown = 0;
  std::uint32_t actionsTaken = 0;
  bool expectedOpenedWithNothingToDecide = false;
  std::optional<double> redrawAfterSimSeconds; // the map's: how much sim time may pass before it must be drawn again
  bool runDrill = false;                       // "⋯ › Run the drill again" (Interface.md 11.1)
  bool raidCardOpened = false;                 // for the drill (Interface.md 11.2, step 3): a raid card was opened
  bool siegeReportOpened = false;              // for the drill (step 7): the card of a siege was opened
  // Where this frame drew what each of the drill's steps points at, by CommonLogic::DrillStep.
  std::array<std::optional<NeuronClient::Rect>, CommonLogic::DRILL_STEP_COUNT> drillTargets;
};

/// The seat's screens (Interface.md 3): the top bar, the tabs and what they open. On a phone the
/// tabs run along the bottom, Briefing, Regions, Coming and Map; on a tablet three run along the
/// top and the map follows in sequence; on the desktop the map is the third pane. Over them, the
/// "⋯" menu, the glossary, the explainers and the first-encounter hints.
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
  /// Whether the map is the screen shown: the Map tab on a phone, or the map in sequence on a tablet.
  [[nodiscard]] bool MapShown() const noexcept
  {
    return m_mapShown;
  }
  [[nodiscard]] const MapScreen& Map() const noexcept
  {
    return m_map;
  }
  [[nodiscard]] const BriefingScreen& Briefing() const noexcept
  {
    return m_briefing;
  }

  /// The hints the player has seen, as the run folder keeps them (Interface.md 10.2).
  [[nodiscard]] const SeenHints& Hints() const noexcept
  {
    return m_hints;
  }
  void SetHints(const SeenHints& _hints) noexcept
  {
    m_hints = _hints;
  }

  /// Leaves _pixels free at the top of the screen, for the drill's band (Interface.md 11.1).
  void ReserveTop(float _pixels) noexcept
  {
    m_reservedTop = _pixels;
  }

private:
  void ShowTopBar(NeuronClient::Ui& _ui, const NeuronClient::Rect& _bar, const SeatFeed& _feed, bool _developer, bool _fullScreen,
                  SeatScreensResult& _result);
  void ShowContent(NeuronClient::Ui& _ui, const NeuronClient::Rect& _content, const SeatFeed& _feed, const SeatOrders& _orders,
                   SeatScreensResult& _result);
  /// What the map's player chose: a contact's card opens on the Briefing (Interface.md 8.1).
  void FollowMap(const MapResult& _map);
  /// The first hint not yet seen whose moment has come, pointed at what it explains.
  void ShowHint(NeuronClient::Ui& _ui, SeatScreensResult& _result);

  std::size_t m_tab = 0;
  bool m_composing = false;
  bool m_mapShown = false;
  bool m_glossary = false;
  bool m_mapBeside = false; // three panes: the map stands beside the Briefing
  BriefingScreen m_briefing;
  RegionsScreen m_regions;
  ComingScreen m_coming;
  OrderComposer m_composer;
  MapScreen m_map;
  std::optional<MapSubject> m_mapFollows; // what the map was last handed from the Briefing
  GlossaryPage m_glossaryPage;
  SeenHints m_hints;
  bool m_hintsRequested = false;
  std::optional<Hint> m_hintShown;                                         // the hint on screen, one at a time
  std::array<std::optional<NeuronClient::Rect>, HINT_COUNT> m_hintAnchors; // where each hint's moment was seen this frame
  std::optional<NeuronClient::Rect> m_doneButton;
  float m_reservedTop = 0.0f;
};

} // namespace GameApp
