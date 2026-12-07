#pragma once

#include "Ledger.h"
#include "PlaceView.h"
#include "SeatBrief.h"
#include "ShipKind.h"
#include "SimTime.h"
#include "StarSystem.h"
#include "Ui.h"

#include <cstdint>
#include <optional>
#include <string>
#include <vector>

namespace GameApp
{

/// What the body sheet says of one body without a base of the player's (D164), worked out from what
/// the seat was told and the rules, without a window, so that tests can hold it (ADR-037).
struct BodyFacts
{
  CommonLogic::BodyId body;
  std::wstring name;                             // "Veil"
  std::wstring line;                             // "Hollin's group · news takes 1.3 s"
  bool surveyed = false;                         // a survey of it has reached the seat
  std::wstring survey;                           // "Not surveyed yet. …" or "Surveyed Tue 10:00. No one has settled it."
  std::optional<std::int32_t> sitesAtCommandOne; // the sites a base founded here would have, once it is surveyed
  std::optional<std::int32_t> highestCommand;    // and the highest its Command could go
  std::wstring sites;                            // those two in words; empty until it is surveyed
  std::vector<CommonLogic::ShipErrand> errands;  // what a ship could be sent here to do: survey, found, move
  std::wstring errandsLine;                      // "A ship could survey it, or move there."
};

/// The facts of _body for the body sheet, at _now: its survey as the seat last heard it, and the sites
/// a base founded on it would have by the rules a founding follows (Overhaul.md 3.1: a smaller body than
/// the home, so fewer sites and a lower highest Command). A found is offered only on a surveyed body
/// that no one has settled, in _homeGroup, since a founding outside it needs the charter (D90); a
/// survey only where none has reached the seat; a move always.
[[nodiscard]] BodyFacts ReadBodyFacts(const CommonLogic::StarSystem& _system, CommonLogic::BodyId _body,
                                      const CommonLogic::PlaceView& _view, const CommonLogic::SeatBrief& _brief,
                                      const CommonLogic::SeatLocation& _seat, CommonLogic::SimTime _now, std::int32_t _delayScaleHundredths,
                                      CommonLogic::SimDuration _startSinceMonday, CommonLogic::GroupId _homeGroup);

/// What the body sheet asks for on one frame.
struct BodySheetResult
{
  bool close = false;    // "Close", or Escape: the map zooms back out (D100)
  bool sendShip = false; // "Send a ship here": the send sheet opens on this body (D166)
};

/// The sheet a body without a base of the player's opens on the map once the camera is on it (D164):
/// what the survey has found, its sites once it is surveyed, and the errands a ship could be sent on
/// there. There is no planet screen until there is a base. "Send a ship here" opens D166's send sheet
/// on the body, which offers each docked ship's errands there.
class BodySheet
{
public:
  BodySheetResult Show(NeuronClient::Ui& _ui, const NeuronClient::Rect& _area, const BodyFacts& _facts);
};

} // namespace GameApp
