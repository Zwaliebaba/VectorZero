#pragma once

#include "BaseModel.h"
#include "Ledger.h"
#include "MapMarks.h"
#include "PlaceView.h"
#include "SeatBrief.h"
#include "SimTime.h"
#include "StarSystem.h"

#include <cstdint>
#include <optional>
#include <span>
#include <string>
#include <string_view>
#include <vector>

namespace GameApp
{

/// What the body card says of one body on the system map (D177), worked out from what the seat was
/// told, the client's system and the rules, without a window, so that tests can hold it (ADR-040).
/// A far place, outside the home group, is drawn and described as last reported (D176); a ship can be
/// sent there to survey it or to move, and its card gives the flight time at 1 g (D224).
/// What a card on the system map is of (Game/System-Map.md 2.19, M20).
enum class CardSubject : std::uint8_t
{
  Body,
  Primary, // a group's primary, as Hollin
  Star,
  Contact,
  OwnShip
};

/// One thing inside a cluster's target, as its card lists it: a chip that selects it (M18).
struct CardMember
{
  MapMark mark;
  std::wstring name;
};

struct BodyCard
{
  CardSubject subject = CardSubject::Body;
  CommonLogic::BodyId body; // Body
  std::uint32_t index = 0;  // Primary: its group's index; Contact, OwnShip: the force's id, or a fleet ship's id
  std::wstring name;        // "Marrow"
  std::wstring kind;        // "Home base · Hollin", "Hollin's group · not surveyed", "Far group · unclaimed"
  std::wstring report;      // "Live", "2 h 4 min old", "No report yet"
  std::wstring distance;    // from the seat: "0.60 AU", "400,000 km"
  std::wstring light;       // the light delay across that distance: "4 min 59 s"
  std::wstring flight;      // a far place: "Flight at 1 g: 2 days 5 h" from the seat's place (D224); empty where none is found
  std::wstring mapLine;     // the second line of its label on the map: "Home base · live", "Not surveyed", "No report yet"
  // A surveyed body of the home group: what the survey found (ADR-040, after D164's sheet). Empty
  // for a far place and for a body no survey has reached.
  std::wstring sitesLine;                  // "6 build sites · 3 free", or "4 build sites, all free · Command up to 4"
  std::wstring surveyLine;                 // "Surveyed Tue 10:00 · unclaimed"
  bool live = false;                       // the seat is docked here, so what it shows is now
  bool isFar = false;                      // outside the home group: drawn as last reported (D176)
  bool hasBase = false;                    // a base of the player's stands here: "View base"
  bool canSend = false;                    // "Send a ship here" opens D166's send sheet: any body, far ones too (D224)
  bool canStrike = false;                  // the raiders' base, surveyed: "Plan a strike" opens the strike sheet (D419)
  std::optional<std::uint64_t> lastStrike; // the raiders' base: the last strike whose word has come (D420)
  std::wstring countAgain;                 // the raiders' base, with a drone or a buoy docked at a base: "Send the drone" (D432)
  std::wstring look;                       // a site of the missing radio, or what was found here (D423); empty for neither
  std::vector<CardMember> members;         // Primary: what its cluster holds, by light from the seat (M18)
  std::wstring when;                       // Contact: by when its situation must be answered, as the rail says it
  std::optional<RailJump> answer;          // Contact: the rail's card for its situation, while one is open (M20)
  std::wstring planted;                    // Contact: the story's planted line on the first inbound raid (C-11), wrapped under the kind
  // A body of another group, while the home's Array stands on its ground: the looks it holds, one of
  // which points it here, at the body's group, for a day (C-63).
  std::optional<std::int32_t> skyLooks;

  /// The same thing as _other is of, whatever either says of it.
  [[nodiscard]] bool SameSubject(const BodyCard& _other) const noexcept
  {
    return subject == _other.subject && (subject == CardSubject::Body ? body == _other.body : index == _other.index);
  }
};

/// The card of _body at _now. _outposts are the bodies of the player's bases the seat has heard of,
/// the home first. The age is that of the newest report the seat holds of the body: its outpost's, its
/// survey's or its settlement's; "Live" where the seat is docked.
[[nodiscard]] BodyCard ReadBodyCard(const CommonLogic::StarSystem& _system, CommonLogic::BodyId _body, const CommonLogic::PlaceView& _view,
                                    const CommonLogic::SeatBrief& _brief, const CommonLogic::SeatLocation& _seat, CommonLogic::SimTime _now,
                                    std::int32_t _delayScaleHundredths, CommonLogic::GroupId _homeGroup,
                                    std::span<const CommonLogic::BodyId> _outposts, CommonLogic::SimDuration _startSinceMonday);

/// The card of _group's primary (M20): what it is, and its distance and light from the seat. It is
/// geography, not a report: "Live" while the seat is in its group, and otherwise as old as its light.
[[nodiscard]] BodyCard ReadPrimaryCard(const CommonLogic::StarSystem& _system, CommonLogic::GroupId _group,
                                       const CommonLogic::SeatLocation& _seat, CommonLogic::SimTime _now,
                                       std::int32_t _delayScaleHundredths, CommonLogic::GroupId _homeGroup);

/// The star's card (M20): "Valen · the star", its distance and light from the seat.
[[nodiscard]] BodyCard ReadStarCard(std::wstring_view _starName, const CommonLogic::StarSystem& _system,
                                    const CommonLogic::SeatLocation& _seat, CommonLogic::SimTime _now, std::int32_t _delayScaleHundredths);

/// The card of a ship of the seat's or a contact, as the map drew it: its _name, its _line, and its
/// distance and light from the seat to _worldMeters (M15, M20). A contact's rail card, when the seat
/// has one for it, is added by whoever holds the rail.
[[nodiscard]] BodyCard ReadMarkCard(CardSubject _subject, std::uint32_t _force, std::wstring_view _name, std::wstring_view _line,
                                    CommonLogic::Vec2 _worldMeters, const CommonLogic::StarSystem& _system,
                                    const CommonLogic::SeatLocation& _seat, CommonLogic::SimTime _now, std::int32_t _delayScaleHundredths);

/// A distance in the card's words: astronomical units to two places from a hundredth of one, and
/// kilometres, grouped, below it.
[[nodiscard]] std::wstring DistanceText(double _meters);

/// The sites a body with no settlement has, as a survey finds them (ADR-032): "4 build sites, all
/// free". The body card and the survey's line on the rail (C-07) both say it so.
[[nodiscard]] std::wstring FreeSitesText();

/// When the newest report the seat holds of _body was made: what it saw, not when it arrived. A
/// base's report, a survey or a settlement's report, whichever is newest; nothing when none is held.
[[nodiscard]] std::optional<CommonLogic::SimTime> NewestReportOf(const CommonLogic::PlaceView& _view, CommonLogic::BodyId _body);

} // namespace GameApp
