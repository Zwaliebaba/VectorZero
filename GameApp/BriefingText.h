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

// The words of the Briefing (Interface.md 2.1, 5): the plain in-game names of the design's terms,
// the sentences of the headline, the cards, the answers and "if you do nothing". The code keeps the
// design's names (Response::StandTo); only the words drawn change.

/// What a situation is called on a card (Interface.md 2.1): "Unknown ships heading for Vesper
/// Works", "Tuve under siege", "Help for Tuve", "The Pale Harbor–Halla convoy in danger", "Home running low on
/// propellant".
[[nodiscard]] std::wstring SituationTitle(CommonLogic::SituationKind _kind, std::wstring_view _subject, std::wstring_view _region);

/// The question above a card's answers (Interface.md 5.4): "How should Vesper meet them?".
[[nodiscard]] std::wstring QuestionOf(CommonLogic::SituationKind _kind, std::wstring_view _subject, std::wstring_view _region);

/// The "Now" line of an answer the rules say would act as another (Interface.md 5.4, 5.9), or
/// nothing. _short is the one line that replaces the answer's own; otherwise the full sentence.
[[nodiscard]] std::optional<std::wstring> NowLine(const CommonLogic::AnswerComparison& _answer, const CommonLogic::CompareInputs& _inputs,
                                                  std::wstring_view _place, bool _short);

/// The headline of the Briefing and the line below it (Interface.md 5.2).
struct Headline
{
  std::wstring title;
  std::wstring line;
  bool quiet = false; // all quiet: the Briefing offers its two suggestions (5.7)
};

/// The headline of _briefing at the seat of _feed. _unopened counts the In motion and Handled for
/// you cards the player has not opened.
[[nodiscard]] Headline HeadlineOf(const CommonLogic::Briefing& _briefing, const SeatFeed& _feed, std::size_t _unopened);

/// The ledger of the _situation-th situation of the seat's view, read now: the rows "Compare
/// outcomes" shows, and the moments of the delay bar.
[[nodiscard]] std::optional<CommonLogic::Ledger> LedgerOf(const SeatFeed& _feed, std::size_t _situation);

/// The names a card is written with.
[[nodiscard]] std::wstring RegionName(const SeatFeed& _feed, CommonLogic::PlaceId _region);
[[nodiscard]] std::wstring PlaceOf(const SeatFeed& _feed, std::size_t _situation);

/// A card closed: its tag's word, its time chip, its title and its body (Interface.md 5.3).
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

/// The light from the seat to _region's governor, as a duration: "2 min", "4 h 59 min".
[[nodiscard]] std::wstring LightTo(const SeatFeed& _feed, const CommonLogic::BriefRegion& _region);

/// "What you have there" (Interface.md 5.4): each force last heard docked at the threatened place,
/// by name, with its strength and the time of the report, then the region's reserve at its governor
/// where that is elsewhere. A force is named once, so a guard that is also the reserve is not
/// counted twice. A situation about no settlement has the reserve alone.
[[nodiscard]] std::wstring HaveThereText(const SeatFeed& _feed, const CommonLogic::Situation& _situation, CommonLogic::BodyId _governor);

/// Where the seat is, in the delay bar's words: "at Halla", "on the way to Vesper Works".
[[nodiscard]] std::wstring WhereText(const SeatFeed& _feed);
/// Where the seat is, in the top bar's words (5.1): "aboard the court ship" when the seat rides
/// with a force, and WhereText otherwise; without _arrival, "on the way to Vesper Works" alone.
[[nodiscard]] std::wstring AboardText(const SeatFeed& _feed, bool _arrival = true);
/// Where the seat is, in the top bar popover's words (5.1): "aboard the court ship, bound for
/// Vesper Works, arriving Tue 07:00", "aboard the court ship at Halla", or WhereText.
[[nodiscard]] std::wstring SeatPlaceText(const SeatFeed& _feed);

} // namespace GameApp
