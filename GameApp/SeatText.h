#pragma once

#include "Catalogue.h"
#include "Fight.h"
#include "Ledger.h"
#include "OperationPlan.h"
#include "Order.h"
#include "PlaceView.h"
#include "Pool.h"
#include "ResponseBudget.h"
#include "SimTime.h"
#include "Situation.h"
#include "StarSystem.h"

#include <cstdint>
#include <string>
#include <string_view>
#include <vector>

namespace GameApp
{

// The words the seat screens draw: times as the game draws them, to the minute and rounded down
// (MvpPlan 3.5), and a name for each thing of the catalogue and the plan.

/// The run starts on Monday at 07:00 (MvpPlan 3.2).
inline constexpr std::int64_t RUN_START_HOUR = 7;

/// ASCII to the wide text the interface kit draws.
[[nodiscard]] std::wstring Widen(std::string_view _text);

/// The first letter in capitals: "the Pale" at the start of a line.
[[nodiscard]] std::wstring Capitalized(std::wstring _text);

/// The day of the run that _time falls on, counted from 1, as the top bar counts it: the run starts
/// _startSinceMonday after the 00:00 of its first day, and each day turns at midnight.
[[nodiscard]] std::int64_t RunDay(CommonLogic::SimTime _time, CommonLogic::SimDuration _startSinceMonday) noexcept;

/// A moment to the minute: "12:05" on the same day as _now, "Wed 02:33" on any other. The old seat
/// screens' clock: the Ruler's Desk names weekdays, from Monday 07:00 (MvpPlan 3.2).
[[nodiscard]] std::wstring ClockText(CommonLogic::SimTime _time, CommonLogic::SimTime _now);
/// A moment to the minute, on the top bar's clock: "12:05" on the same day of the run as _now,
/// "Day 2 02:33" on any other. The run starts _startSinceMonday after the 00:00 of its first day.
[[nodiscard]] std::wstring ClockText(CommonLogic::SimTime _time, CommonLogic::SimTime _now, CommonLogic::SimDuration _startSinceMonday);

/// A moment with its day, always: "Tue 12:05" on the old seat screens' clock.
[[nodiscard]] std::wstring DayClockText(CommonLogic::SimTime _time);
/// A moment with its day of the run, always: "Day 2 12:05", the day the top bar shows then.
[[nodiscard]] std::wstring DayClockText(CommonLogic::SimTime _time, CommonLogic::SimDuration _startSinceMonday);

/// A duration as the game writes one: "14 h 28 min".
[[nodiscard]] std::wstring DurationText(CommonLogic::SimDuration _duration);

/// Tenths of a unit with one decimal: "85.5".
[[nodiscard]] std::wstring TenthsText(std::int64_t _tenths);

/// A whole number with a separator every three digits: "20,000".
[[nodiscard]] std::wstring GroupedText(std::int64_t _value);

/// A thrust in g: "1 g", "0.3 g".
[[nodiscard]] std::wstring ThrustText(std::int32_t _thrustMilliG);

[[nodiscard]] std::wstring_view ResponseName(CommonLogic::Response _response) noexcept;
[[nodiscard]] std::wstring_view SituationName(CommonLogic::SituationKind _kind) noexcept;
[[nodiscard]] std::wstring_view OddsName(CommonLogic::AcceptedOdds _odds) noexcept;
[[nodiscard]] std::wstring_view AimName(CommonLogic::Aim _aim) noexcept;
[[nodiscard]] std::wstring_view EndName(CommonLogic::EndCondition _end) noexcept;
[[nodiscard]] std::wstring_view MomentName(CommonLogic::OperationMoment _moment) noexcept;
[[nodiscard]] std::wstring_view ResourceName(CommonLogic::Resource _resource) noexcept;
[[nodiscard]] std::wstring_view OrderKindName(CommonLogic::OrderKind _kind) noexcept;

/// "holds without you", "in reach: help 2 h 10 min", "cannot be relieved: help 17 days".
[[nodiscard]] std::wstring BudgetText(const CommonLogic::ResponseBudget& _budget);

[[nodiscard]] std::wstring BodyName(const CommonLogic::StarSystem& _system, CommonLogic::BodyId _body);

/// A convoy's name, by its route (the owner's decision of 5 December 2026): "the Pale Harbor–Halla
/// convoy", from where it loaded to where it is bound, as a report to _view gave its passage. Where
/// another convoy _view knows of shares the route, its departure follows: "the Pale Harbor–Halla
/// convoy of Tue 07:00". Before any report has given its passage, "convoy {index}".
[[nodiscard]] std::wstring ConvoyName(const CommonLogic::PlaceView& _view, const CommonLogic::StarSystem& _system, std::uint32_t _convoy);

/// What a situation is about: a settlement's name, a convoy or a store. A convoy is named by
/// ConvoyName where _view is given.
[[nodiscard]] std::wstring SubjectText(const CommonLogic::StarSystem& _system, const CommonLogic::SituationSubject& _subject,
                                       const CommonLogic::PlaceView* _view = nullptr);

/// One row of a ledger as its four columns (MvpPlan 3.5).
struct LedgerRowText
{
  std::wstring there;
  std::wstring here;
  std::wstring what;
  std::wstring mark;
};

/// The rows of _ledger, read at _now, about _subject: "from 02:33 | from 07:33 | They can have
/// arrived | not yet heard". The row an answer sent now lands at carries "still in reach: 14 h 28
/// min before Farpoint can fall", or "too late".
[[nodiscard]] std::vector<LedgerRowText> LedgerText(const CommonLogic::Ledger& _ledger, CommonLogic::SimTime _now,
                                                    const std::wstring& _subject);

} // namespace GameApp
