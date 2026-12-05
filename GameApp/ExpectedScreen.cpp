#include "pch.h"

#include "ExpectedScreen.h"

#include "SeatReading.h"
#include "SeatText.h"

#include <cstdint>
#include <format>
#include <string>
#include <string_view>
#include <vector>

namespace GameApp
{

namespace
{

/// A week is this many days from today, today included.
constexpr std::int64_t DAYS_IN_A_WEEK = 7;

[[nodiscard]] std::wstring_view GroupName(std::int64_t _daysAhead) noexcept
{
  if (_daysAhead <= 0)
  {
    return L"Today";
  }
  if (_daysAhead == 1)
  {
    return L"Tomorrow";
  }
  if (_daysAhead < DAYS_IN_A_WEEK)
  {
    return L"This week";
  }
  return L"Later";
}

} // namespace

std::vector<std::wstring> ExpectedScreen::Rows(const SeatFeed& _feed)
{
  std::vector<std::wstring> rows;
  const std::int64_t today = DayOf(_feed.now);
  for (const ExpectedItem& item : ExpectedItems(_feed))
  {
    rows.push_back(std::format(L"{} · {} · {}{}", GroupName(DayOf(item.due) - today), ClockText(item.due, _feed.now), item.text,
                               item.overdue ? L" · OVERDUE" : L""));
  }
  return rows;
}

void ExpectedScreen::Show(NeuronClient::Ui& _ui, const NeuronClient::Rect& _area, const SeatFeed& _feed)
{
  const std::vector<std::wstring> rows = Rows(_feed);
  if (rows.empty())
  {
    _ui.Label(_area, L"Nothing is expected: no order or operation is waiting for word.", _ui.Body(), _ui.Colors().mutedText);
    return;
  }
  static_cast<void>(_ui.PagedList(NeuronClient::MakeId("expected"), _area, rows, m_list));
}

} // namespace GameApp
