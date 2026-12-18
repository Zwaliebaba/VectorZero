#pragma once

#include "Flight.h"
#include "Ids.h"
#include "Ledger.h"
#include "PlaceView.h"
#include "SeatText.h"
#include "SimTime.h"
#include "StarSystem.h"
#include "Track.h"

#include <cstdint>
#include <span>
#include <string>
#include <string_view>

namespace GameApp
{

/// What the map says of the thing chosen on it (Game/System-Map.md 2.19, M44): one short line above the map, or
/// in a sheet at its foot, and the rest under "Details". The words are the plain ones of
/// UIDesignSystem.md 11.1.
struct MapCaption
{
  std::wstring name;    // in bold: "Contact 8"
  std::wstring summary; // after the name: "in sight · strength 8 to 10 · seen 06:59 there"
  std::wstring age;     // in a time chip after it, when the line is news: "2 min old"
  std::wstring details; // the sentences under "Details"
  std::wstring tagLine; // a contact: its tag's line on the system map, in words and times (M44)
  bool hasCard = false; // a contact, whose card the Briefing can open: "Open its card"
};

/// The plain word for a track's state (UIDesignSystem.md 11.1): "in sight", "dark, course known",
/// "dark, area known", "lost".
[[nodiscard]] std::wstring_view StateWords(CommonLogic::TrackState _state) noexcept;

/// The caption of the contact of _track, which the seat's view puts as _assessment says at _now.
/// "It could reach" names the earliest of _settlements the contact could reach and stop at. Every
/// clock in a caption reads from the run's start, _startSinceMonday after its first Monday 00:00.
[[nodiscard]] MapCaption CaptionForContact(const CommonLogic::Track& _track, const CommonLogic::TrackAssessment& _assessment,
                                           CommonLogic::SimTime _now, const CommonLogic::StarSystem& _system,
                                           std::span<const CommonLogic::BodyId> _settlements,
                                           CommonLogic::SimDuration _startSinceMonday = CommonLogic::SimDuration::Hours(RUN_START_HOUR));

/// The caption of one of the seat's own forces, named _name, last heard of in _reading, at _place
/// now: docked at _dockedAt, or flying _flight; _presumed while an order to it is unheard of.
[[nodiscard]] MapCaption CaptionForForce(std::wstring_view _name, const CommonLogic::ForceReading& _reading, CommonLogic::BodyId _dockedAt,
                                         const CommonLogic::Flight* _flight, bool _presumed, CommonLogic::SimTime _now,
                                         const CommonLogic::StarSystem& _system,
                                         CommonLogic::SimDuration _startSinceMonday = CommonLogic::SimDuration::Hours(RUN_START_HOUR));

/// The caption of where you are.
[[nodiscard]] MapCaption CaptionForSeat(const CommonLogic::SeatLocation& _seat, CommonLogic::SimTime _now,
                                        const CommonLogic::StarSystem& _system,
                                        CommonLogic::SimDuration _startSinceMonday = CommonLogic::SimDuration::Hours(RUN_START_HOUR));

/// The caption of a body, with how long news takes from it to the seat at the run's delay scale.
[[nodiscard]] MapCaption CaptionForBody(const CommonLogic::StarSystem& _system, CommonLogic::BodyId _body,
                                        const CommonLogic::SeatLocation& _seat, CommonLogic::SimTime _now,
                                        std::int32_t _delayScaleHundredths);

} // namespace GameApp
