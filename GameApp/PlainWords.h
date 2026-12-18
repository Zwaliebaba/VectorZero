#pragma once

#include "Catalogue.h"
#include "Fight.h"
#include "ResponseBudget.h"

#include <string>
#include <string_view>

namespace GameApp
{

// The in-game words for the design's terms (UIDesignSystem.md 11.1, approved by the owner on 5 December
// 2026). The code and the design keep their own names (Response::StandTo); only the strings drawn
// change.

/// An answer's name as a choice reads: "Raise the alert".
[[nodiscard]] std::wstring_view AnswerName(CommonLogic::Response _response) noexcept;

/// An answer's one line (UIDesignSystem.md 11.3): "Ships stay in port; the guard stays home."
[[nodiscard]] std::wstring_view AnswerLine(CommonLogic::Response _response) noexcept;

/// What a chosen answer does, and what it risks, with _place and _region filled in (UIDesignSystem.md 11.3).
[[nodiscard]] std::wstring AnswerDoes(CommonLogic::Response _response, std::wstring_view _place, std::wstring_view _region);
[[nodiscard]] std::wstring AnswerRisk(CommonLogic::Response _response, std::wstring_view _place, std::wstring_view _region);

/// The answer as standing orders do it, a verb phrase (UIDesignSystem.md 11.3): "raise the alert".
[[nodiscard]] std::wstring_view AnswerVerb(CommonLogic::Response _response) noexcept;

/// A kind of situation as a standing order's heading: "Unknown ships heading for a place".
[[nodiscard]] std::wstring_view SituationHeading(CommonLogic::SituationKind _kind) noexcept;

/// When a standing order for _kind applies, in one sentence about _region (UIDesignSystem.md 6.7).
[[nodiscard]] std::wstring SituationWhen(CommonLogic::SituationKind _kind, std::wstring_view _region);

/// A kind of situation as a region's status reads: "Raiders heading for it", "Running low".
[[nodiscard]] std::wstring_view SituationStatus(CommonLogic::SituationKind _kind) noexcept;

/// A fight limit as a choice reads: "Up to 3 to 2 against".
[[nodiscard]] std::wstring_view FightLimitName(CommonLogic::AcceptedOdds _odds) noexcept;

/// A fight limit inside a sentence: "up to 3 to 2 against".
[[nodiscard]] std::wstring FightLimitPhrase(CommonLogic::AcceptedOdds _odds);

/// A fight limit's one line: "Fight when outnumbered by up to half again."
[[nodiscard]] std::wstring_view FightLimitLine(CommonLogic::AcceptedOdds _odds) noexcept;

/// A settlement's response line in plain words: "holds without you", "help can reach it: 4 days
/// 10 h", "on its own: help 17 days 9 h away".
[[nodiscard]] std::wstring PlainBudgetText(const CommonLogic::ResponseBudget& _budget);

} // namespace GameApp
