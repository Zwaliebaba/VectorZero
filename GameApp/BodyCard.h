#pragma once

#include "Ledger.h"
#include "PlaceView.h"
#include "SeatBrief.h"
#include "SimTime.h"
#include "StarSystem.h"

#include <cstdint>
#include <span>
#include <string>

namespace GameApp
{

/// What the body card says of one body on the system map (D177), worked out from what the seat was
/// told, the client's system and the rules, without a window, so that tests can hold it (ADR-040).
/// A far place, outside the home group, is drawn and described as last reported, and in stage A can
/// be inspected but not acted on (D176).
struct BodyCard
{
  CommonLogic::BodyId body;
  std::wstring name;     // "Marrow"
  std::wstring kind;     // "Home base · Hollin", "Hollin's group · not surveyed", "Far group · unclaimed"
  std::wstring report;   // "Live", "2 h 4 min old", "No report yet"
  std::wstring distance; // from the seat: "0.60 AU", "400,000 km"
  std::wstring light;    // the light delay across that distance: "4 min 59 s"
  std::wstring mapLine;  // the second line of its label on the map: "Home base · live", "Not surveyed", "No report yet"
  // A surveyed body of the home group: what the survey found (ADR-040, after D164's sheet). Empty
  // for a far place and for a body no survey has reached.
  std::wstring sitesLine;  // "6 build sites · 3 free", or "4 build sites, all free · Command up to 4"
  std::wstring surveyLine; // "Surveyed Tue 10:00 · unclaimed"
  bool live = false;       // the seat is docked here, so what it shows is now
  bool isFar = false;      // outside the home group: inspect only in stage A (D176)
  bool hasBase = false;    // a base of the player's stands here: "View base"
  bool canSend = false;    // "Send a ship here" opens D166's send sheet
};

/// The card of _body at _now. _outposts are the bodies of the player's bases the seat has heard of,
/// the home first. The age is that of the newest report the seat holds of the body: its outpost's, its
/// survey's or its settlement's; "Live" where the seat is docked.
[[nodiscard]] BodyCard ReadBodyCard(const CommonLogic::StarSystem& _system, CommonLogic::BodyId _body, const CommonLogic::PlaceView& _view,
                                    const CommonLogic::SeatBrief& _brief, const CommonLogic::SeatLocation& _seat, CommonLogic::SimTime _now,
                                    std::int32_t _delayScaleHundredths, CommonLogic::GroupId _homeGroup,
                                    std::span<const CommonLogic::BodyId> _outposts, CommonLogic::SimDuration _startSinceMonday);

/// A distance in the card's words: astronomical units to two places from a hundredth of one, and
/// kilometres, grouped, below it.
[[nodiscard]] std::wstring DistanceText(double _meters);

} // namespace GameApp
