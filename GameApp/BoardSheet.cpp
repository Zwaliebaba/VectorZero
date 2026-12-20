#include "pch.h"

#include "BoardSheet.h"

#include <algorithm>
#include <cstddef>
#include <format>
#include <string>
#include <vector>

namespace GameApp
{

namespace
{

using NeuronClient::Rect;
using NeuronClient::TextStyle;

constexpr double PADDING_MILLIMETERS = 3.0;
constexpr float CHIP_SHARE = 0.62f;     // a level's chip, of the name's line height
constexpr float CHIP_GAP_SHARE = 0.35f; // between two chips, of a chip
constexpr float LOCKED_ALPHA = 0.28f;
constexpr float LATER_ALPHA = 0.5f;

[[nodiscard]] TextStyle Bold(const NeuronClient::Ui& _ui)
{
  TextStyle style = _ui.Body();
  style.weight = NeuronClient::FontWeight::Bold;
  style.singleLine = true;
  return style;
}

/// The first level of _row whose step is _step, if any.
[[nodiscard]] const BoardLevel* FirstAt(const BoardRow& _row, BoardStep _step)
{
  const auto found = std::ranges::find(_row.levels, _step, &BoardLevel::step);
  return found != _row.levels.end() ? &*found : nullptr;
}

/// One level's chip: filled where it stands, amber while queued, ringed where it can be queued now,
/// outlined while it waits or follows, and dim where it is locked.
void DrawChip(NeuronClient::Ui& _ui, const Rect& _chip, BoardStep _step)
{
  const NeuronClient::Theme& theme = _ui.Colors();
  const float corner = _chip.Width() * 0.2f;
  const float stroke = std::max(1.0f, _ui.Pixels(0.3));
  switch (_step)
  {
  case BoardStep::Standing:
    _ui.Draw().FillRect(_chip, theme.text, corner);
    return;
  case BoardStep::Queued:
    _ui.Draw().FillRect(_chip, theme.needs, corner);
    return;
  case BoardStep::Now:
    _ui.Draw().StrokeRect(_chip, theme.accent, stroke * 2.0f, corner);
    return;
  case BoardStep::Waiting:
    _ui.Draw().StrokeRect(_chip, theme.mutedText, stroke, corner);
    return;
  case BoardStep::Later:
    _ui.Draw().StrokeRect(_chip, theme.mutedText.WithAlpha(LATER_ALPHA), stroke, corner);
    return;
  case BoardStep::Locked:
    _ui.Draw().FillRect(_chip, theme.mutedText.WithAlpha(LOCKED_ALPHA), corner);
    return;
  }
}

} // namespace

std::wstring BoardRowName(const BoardRow& _row)
{
  std::wstring name(ModuleLabel(_row.kind));
  for (std::size_t index = 0; index < _row.standing.size(); ++index)
  {
    name += std::format(L"{}{}", index == 0 ? L" " : L" · ", _row.standing[index]);
  }
  return name;
}

std::wstring BoardRowText(const BoardRow& _row, const BaseSnapshot& _base)
{
  std::wstring text;
  if (const BoardLevel* now = FirstAt(_row, BoardStep::Now); now != nullptr)
  {
    text = std::format(L"Level {} can be queued now.", now->level);
  }
  else if (const BoardLevel* waiting = FirstAt(_row, BoardStep::Waiting); waiting != nullptr)
  {
    text = std::format(L"Level {} waits. {}", waiting->level, _row.next.has_value() ? RefusalText(*_row.next, _base) : std::wstring());
  }
  else
  {
    // The highest level in the queue: one level of a module is queued at a time.
    const BoardLevel* queued = nullptr;
    for (const BoardLevel& level : _row.levels)
    {
      queued = level.step == BoardStep::Queued ? &level : queued;
    }
    if (queued != nullptr)
    {
      text = std::format(L"Level {} is in the queue.", queued->level);
    }
  }
  if (const BoardLevel* locked = FirstAt(_row, BoardStep::Locked); locked != nullptr)
  {
    const std::wstring lock = std::format(L"Level {} {}.", locked->level, LockText(_row.kind, *locked));
    text = text.empty() ? lock : text + L" " + lock;
  }
  if (text.empty() && !_row.levels.empty() && _row.levels.back().step == BoardStep::Standing)
  {
    text = L"At its highest level.";
  }
  return text;
}

BoardSheetResult BoardSheet::Show(NeuronClient::Ui& _ui, const Rect& _area, const BaseSnapshot& _base, std::span<const BoardRow> _rows)
{
  BoardSheetResult result;
  const NeuronClient::Theme& theme = _ui.Colors();
  _ui.Sheet(NeuronClient::MakeId("board-sheet"), _area, theme.panel, _ui.Pixels(0.5));
  const float padding = _ui.Pixels(PADDING_MILLIMETERS);
  const float spacing = _ui.SpacingPixels();
  const float target = _ui.TargetPixels();
  const Rect inner = _area.Inflated(-padding);
  const TextStyle bold = Bold(_ui);
  const TextStyle body = _ui.Body();
  const float lineHeight = _ui.Measure(L"0", bold, inner.Width()).height;
  float y = inner.top;

  // The heading, and the budgets as counts used and held: power where the station stands on its
  // ground (C-58).
  y += _ui.Label({inner.left, y, inner.right - target - spacing, inner.bottom}, L"Modules", _ui.Heading(), theme.text);
  std::wstring budgets =
    std::format(L"Sites {} of {} · Staff {} of {}", _base.SitesUsed(), _base.sites.size(), _base.staffNeeded, _base.staffHoused);
  if (_base.powerHeldTenths > 0)
  {
    budgets += std::format(L" · Power {} of {}", UnitsText(_base.powerUsedTenths), UnitsText(_base.powerHeldTenths));
  }
  // The parts the home holds, which its levels from the fourth up spend (C-67).
  if (_base.home)
  {
    budgets += std::format(L" · Parts {}", _base.parts);
  }
  const float budgetsTop = y;
  y += _ui.Label({inner.left, y, inner.right, inner.bottom}, budgets, body, theme.text);
  // The power opens the ground, which shows what draws it (C-61).
  if (_base.powerHeldTenths > 0 && _ui.Area(NeuronClient::MakeId("board-power"), {inner.left, budgetsTop, inner.right, y}))
  {
    result.ground = true;
  }
  y += spacing * 0.5f;

  // Each row's height: its name and chips on one line, and what holds it wrapped beneath.
  const auto heightOf = [&](const BoardRow& _row)
  {
    const float words = _ui.Measure(BoardRowText(_row, _base), body, inner.Width()).height;
    return std::max(target, lineHeight + words) + spacing * 0.5f;
  };
  // The rows that fit from the first shown; a footer pages them when they do not all fit.
  float all = 0.0f;
  for (const BoardRow& row : _rows)
  {
    all += heightOf(row);
  }
  const bool paged = all > inner.bottom - y;
  Rect page = {inner.left, y, inner.right, inner.bottom};
  std::optional<NeuronClient::FooterLayout> footer;
  if (paged)
  {
    footer = _ui.PinnedFooter(page, 1);
    page = footer->page;
  }
  m_firstRow = std::min(m_firstRow, _rows.empty() ? std::size_t{0} : _rows.size() - 1);
  std::size_t shown = m_firstRow;
  for (; shown < _rows.size(); ++shown)
  {
    const BoardRow& row = _rows[shown];
    const float height = heightOf(row);
    if (y + height > page.bottom && shown > m_firstRow)
    {
      break;
    }
    const Rect line = {page.left, y, page.right, y + height - spacing * 0.5f};
    const std::size_t count = row.levels.size();
    const float chip = lineHeight * CHIP_SHARE;
    const float gap = chip * CHIP_GAP_SHARE;
    const float chips = static_cast<float>(count) * chip + static_cast<float>(count > 0 ? count - 1 : 0) * gap;
    const Rect name = {line.left, line.top, std::max(line.left, line.right - chips - spacing), line.top + lineHeight};
    _ui.LabelLine(name, BoardRowName(row), bold, row.standing.empty() ? theme.mutedText : theme.text);
    for (std::size_t index = 0; index < count; ++index)
    {
      const float left = line.right - chips + static_cast<float>(index) * (chip + gap);
      const float top = line.top + (lineHeight - chip) * 0.5f;
      DrawChip(_ui, {left, top, left + chip, top + chip}, row.levels[index].step);
    }
    _ui.Label({line.left, line.top + lineHeight, line.right, line.bottom}, BoardRowText(row, _base), body, theme.mutedText);
    // A row whose next level can be queued opens its site's sheet on it.
    const bool now = FirstAt(row, BoardStep::Now) != nullptr;
    if (now && _ui.Area(NeuronClient::MakeId("board-row", static_cast<std::uint32_t>(row.kind)), line))
    {
      result.open = BoardChoice{row.site, row.kind};
    }
    y += height;
  }

  if (footer.has_value())
  {
    const float width = (footer->footer.Width() - spacing) * 0.5f;
    const Rect earlier = {footer->footer.left, footer->footer.top, footer->footer.left + width, footer->footer.bottom};
    const Rect later = {earlier.right + spacing, footer->footer.top, footer->footer.right, footer->footer.bottom};
    if (m_firstRow > 0 && _ui.Button(NeuronClient::MakeId("board-sheet-earlier"), earlier, L"‹ Earlier", NeuronClient::Emphasis::Quiet))
    {
      m_firstRow = 0;
    }
    if (shown < _rows.size() && _ui.Button(NeuronClient::MakeId("board-sheet-more"), later, L"More ›", NeuronClient::Emphasis::Quiet))
    {
      m_firstRow = shown;
    }
  }
  // The cross last, so that the keyboard reaches the rows first.
  if (_ui.CloseButton(NeuronClient::MakeId("board-sheet-close"), inner) || _ui.EscapePressed())
  {
    result.close = true;
  }
  return result;
}

} // namespace GameApp
