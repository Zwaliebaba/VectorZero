#pragma once

#include "AnswerComparison.h"
#include "Briefing.h"
#include "Catalogue.h"
#include "Fight.h"
#include "Ledger.h"
#include "PlainWords.h"
#include "Report.h"
#include "SeatFeed.h"
#include "SimTime.h"
#include "Situation.h"

#include <cstddef>
#include <optional>
#include <string>
#include <string_view>

namespace GameApp
{

// The words of the Briefing (Game/Words.md 11.1, UIDesignSystem.md 6.2): the plain in-game names of the design's terms,
// the sentences of the headline, the cards, the answers and "if you do nothing". The code keeps the
// design's names (Response::StandTo); only the words drawn change.

/// What a situation is called on a card (Game/Words.md 11.1): "Unknown ships heading for Vesper
/// Works", "Tuve under siege", "Help for Tuve", "The Pale Harbor–Halla convoy in danger", "Home running low on
/// propellant".
[[nodiscard]] std::wstring SituationTitle(CommonLogic::SituationKind _kind, std::wstring_view _subject, std::wstring_view _region);

/// The question above a card's answers (UIDesignSystem.md 6.7): "How should Vesper meet them?".
[[nodiscard]] std::wstring QuestionOf(CommonLogic::SituationKind _kind, std::wstring_view _subject, std::wstring_view _region);

/// The "Now" line of an answer the rules say would act as another (UIDesignSystem.md 6.7, Game/Words.md 11.3), or
/// nothing. _short is the one line that replaces the answer's own; otherwise the full sentence.
[[nodiscard]] std::optional<std::wstring> NowLine(const CommonLogic::AnswerComparison& _answer, const CommonLogic::CompareInputs& _inputs,
                                                  std::wstring_view _place, bool _short);

/// The names a card is written with.
[[nodiscard]] std::wstring RegionName(const SeatFeed& _feed, CommonLogic::PlaceId _region);
/// A card closed: its tag's word, its time chip, its title and its body (UIDesignSystem.md 6.2).
struct CardText
{
  std::wstring tag;
  std::wstring chip;
  std::wstring title;
  std::wstring body;
  bool overdue = false;
  bool lastTransmission = false;
};

[[nodiscard]] CardText CardTextOf(const CommonLogic::BriefingCard& _card, const SeatFeed& _feed);

/// What a sack at home took, the raiders gone with it (D167): "Cradle was sacked at Sat 10:40: the
/// raiders took 26.4 materials and 12 propellant, and left." Its clock reads from the run's start when
/// _startSinceMonday is given.
[[nodiscard]] std::wstring SackText(const CommonLogic::LastTransmission& _sack, const CommonLogic::StarSystem& _system,
                                    CommonLogic::SimTime _now, std::optional<CommonLogic::SimDuration> _startSinceMonday);

/// What a raid that is over came to, from what the seat's view holds and nothing more (the owner's
/// answer of 14 December 2026): a sack, a settlement fallen or scuttled, a payment, a siege lifted
/// with help or without, or no siege heard; the answer in force at the place struck, and whether
/// the seat's order or standing orders chose it; then when it ended there. It never claims a fight.
/// Its clocks read from the run's start when _startSinceMonday is given.
[[nodiscard]] std::wstring RaidOverBody(const CommonLogic::BriefingCard& _card, const SeatFeed& _feed,
                                        std::optional<CommonLogic::SimDuration> _startSinceMonday);

/// Whether the seat's view names _contact an enemy (D397): a shadow's or an operation's sighting of it,
/// of an empire other than the trader's. Until then a sighting says only that something is there (D27).
[[nodiscard]] bool ContactNamed(const CommonLogic::PlaceView& _view, CommonLogic::ForceId _contact) noexcept;

/// Whether a raid's card may call its ships raiders (D397): their contact is named, or the raid laid a
/// siege, which only raiders do. Until then they are unknown ships.
[[nodiscard]] bool RaidersNamed(const CommonLogic::BriefingCard& _card, const SeatFeed& _feed);

/// The contact of the first inbound raid the seat heard of: the unknown contact whose situation
/// opened first. On the first week it is the day-3 scout (D184).
[[nodiscard]] std::optional<CommonLogic::ForceId> FirstRaidContact(const SeatFeed& _feed);

/// The name of the ship of the first expedition whose call sign the first raid's contact answers with
/// (D414, Game/Story.md section 6).
inline constexpr std::wstring_view CALL_SIGN = L"Errand";

/// The name _contact answers to, if it answers (D414): the first inbound raid's contact answers with
/// CALL_SIGN from the moment the seat hears of it, and keeps it once it is named a raider. Every other
/// contact gives none, and is unknown ships or raiders by D399.
[[nodiscard]] std::optional<std::wstring> CallSignOf(const SeatFeed& _feed, CommonLogic::ForceId _contact);
} // namespace GameApp
