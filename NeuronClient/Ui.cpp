#include "pch.h"

#include "Ui.h"

#include <algorithm>
#include <cmath>
#include <cstdlib>

namespace NeuronClient
{

namespace
{

constexpr double SPACING_MILLIMETERS = 2.0;
constexpr double CORNER_MILLIMETERS = 1.2;
constexpr double ROW_PADDING_MILLIMETERS = 2.0;
constexpr double PAGE_SWIPE_MILLIMETERS = 8.0; // a pan shorter than this on a list does not turn the page
constexpr float HEADING_SCALE = 1.35f;
constexpr float FOCUS_RING_PIXELS = 2.0f;
constexpr float TAB_UNDERLINE_PIXELS = 3.0f;
constexpr float MARK_PRESSED_RING_PIXELS = 2.0f;

} // namespace

Ui::Ui(TextMeasure _measure, Theme _theme)
  : m_measure(std::move(_measure)),
    m_theme(_theme)
{
}

void Ui::Begin(const FrameDesc& _frame, DrawList& _draw)
{
  m_frame = _frame;
  m_draw = &_draw;
  m_targets.clear();
  m_lists.clear();
  m_pageTurns.clear();
  m_activated.clear();
  m_longPressed.reset();
  m_number.reset();
  m_escape = false;
  m_anotherFrame = false;

  for (const InputEvent& event : m_frame.input)
  {
    Resolve(event);
  }
  if (!m_activated.empty() || !m_pageTurns.empty())
  {
    m_anotherFrame = true;
  }
}

void Ui::End()
{
  m_previousTargets.swap(m_targets);
  m_previousLists.swap(m_lists);
  m_draw = nullptr;
}

void Ui::Resolve(const InputEvent& _event)
{
  switch (_event.kind)
  {
  case InputKind::Press:
    m_pressed = HitTest(m_previousTargets, _event.position);
    break;
  case InputKind::Tap:
  {
    m_pressed.reset();
    const std::optional<WidgetId> tapped = HitTest(m_previousTargets, _event.position);
    if (tapped.has_value())
    {
      m_activated.push_back(*tapped);
      m_focused = tapped;
      m_keyboardFocus = false;
    }
    break;
  }
  case InputKind::LongPress:
    m_pressed.reset();
    m_longPressed = HitTest(m_previousTargets, _event.position);
    break;
  case InputKind::PanStart:
    m_pressed.reset();
    m_panList = ListAt(_event.position);
    break;
  case InputKind::Pan:
  case InputKind::Pinch:
    break;
  case InputKind::PanEnd:
  {
    // A swipe up, or to the left, brings the next page, as turning a page of a book does.
    const float threshold = Pixels(PAGE_SWIPE_MILLIMETERS);
    const float dx = _event.total.x;
    const float dy = _event.total.y;
    if (std::abs(dy) >= std::abs(dx) && std::abs(dy) >= threshold)
    {
      TurnPage(m_panList, dy < 0.0f ? 1 : -1);
    }
    else if (std::abs(dx) > std::abs(dy) && std::abs(dx) >= threshold)
    {
      TurnPage(m_panList, dx < 0.0f ? 1 : -1);
    }
    m_panList.reset();
    break;
  }
  case InputKind::Cancel:
    m_pressed.reset();
    m_panList.reset();
    break;
  case InputKind::Wheel:
  {
    // A precise touchpad sends fractions of a notch; a page turns per whole notch.
    m_wheelNotches += _event.wheelNotches;
    const std::optional<WidgetId> list = ListAt(_event.position);
    while (m_wheelNotches >= 1.0f)
    {
      TurnPage(list, -1);
      m_wheelNotches -= 1.0f;
    }
    while (m_wheelNotches <= -1.0f)
    {
      TurnPage(list, 1);
      m_wheelNotches += 1.0f;
    }
    break;
  }
  case InputKind::KeyDown:
    switch (_event.key)
    {
    case Key::Tab:
    case Key::Down:
    case Key::Right:
      MoveFocus(1);
      break;
    case Key::Up:
    case Key::Left:
      MoveFocus(-1);
      break;
    case Key::Enter:
      if (m_focused.has_value() &&
          std::ranges::any_of(m_previousTargets, [this](const HitTarget& _target) { return _target.id == *m_focused; }))
      {
        m_activated.push_back(*m_focused);
      }
      break;
    case Key::PageDown:
      TurnPage(ListWithFocus(), 1);
      break;
    case Key::PageUp:
      TurnPage(ListWithFocus(), -1);
      break;
    case Key::Escape:
      m_escape = true;
      break;
    case Key::Number:
      m_number = _event.number;
      break;
    }
    break;
  }
}

void Ui::MoveFocus(int _step)
{
  if (m_previousTargets.empty())
  {
    return;
  }
  const auto count = static_cast<std::ptrdiff_t>(m_previousTargets.size());
  std::ptrdiff_t index = _step > 0 ? -1 : 0;
  if (m_focused.has_value())
  {
    const auto found = std::ranges::find_if(m_previousTargets, [this](const HitTarget& _target) { return _target.id == *m_focused; });
    if (found != m_previousTargets.end())
    {
      index = found - m_previousTargets.begin();
    }
  }
  index = ((index + _step) % count + count) % count;
  m_focused = m_previousTargets[static_cast<std::size_t>(index)].id;
  m_keyboardFocus = true;
  m_anotherFrame = true;
}

void Ui::TurnPage(std::optional<WidgetId> _list, int _pages)
{
  if (!_list.has_value())
  {
    return;
  }
  for (auto& [list, pages] : m_pageTurns)
  {
    if (list == *_list)
    {
      pages += _pages;
      return;
    }
  }
  m_pageTurns.emplace_back(*_list, _pages);
}

std::optional<WidgetId> Ui::ListAt(Point _point) const noexcept
{
  for (const ListArea& list : m_previousLists)
  {
    if (list.area.Contains(_point))
    {
      return list.id;
    }
  }
  return std::nullopt;
}

std::optional<WidgetId> Ui::ListWithFocus() const noexcept
{
  if (m_focused.has_value())
  {
    for (const HitTarget& target : m_previousTargets)
    {
      if (target.id == *m_focused)
      {
        if (const std::optional<WidgetId> list = ListAt(target.visual.Center()); list.has_value())
        {
          return list;
        }
      }
    }
  }
  if (m_previousLists.empty())
  {
    return std::nullopt;
  }
  return m_previousLists.front().id;
}

int Ui::PageTurnsFor(WidgetId _list) const noexcept
{
  for (const auto& [list, pages] : m_pageTurns)
  {
    if (list == _list)
    {
      return pages;
    }
  }
  return 0;
}

float Ui::SpacingPixels() const noexcept
{
  return Pixels(SPACING_MILLIMETERS);
}

TextStyle Ui::Body() const noexcept
{
  return {Pixels(MINIMUM_BODY_EM_MILLIMETERS), FontWeight::Regular, TextAlign::Leading};
}

TextStyle Ui::Heading() const noexcept
{
  return {Pixels(MINIMUM_BODY_EM_MILLIMETERS) * HEADING_SCALE, FontWeight::Bold, TextAlign::Leading};
}

SizeClass Ui::Class() const noexcept
{
  return SizeClassFor(m_frame.viewport.width, m_frame.metrics);
}

Size Ui::Measure(std::wstring_view _text, const TextStyle& _style, float _maxWidthPixels) const
{
  if (_text.empty())
  {
    return {0.0f, 0.0f};
  }
  return m_measure(_text, _style, _maxWidthPixels);
}

void Ui::Panel(const Rect& _area)
{
  m_draw->FillRect(_area, m_theme.panel, Pixels(CORNER_MILLIMETERS));
}

float Ui::Label(const Rect& _area, std::wstring_view _text, const TextStyle& _style, Color _color)
{
  const Size size = Measure(_text, _style, _area.Width());
  m_draw->Text(_text, _style, {_area.left, _area.top, _area.right, _area.top + size.height}, _color);
  return size.height;
}

bool Ui::Button(WidgetId _id, const Rect& _visual, std::wstring_view _label)
{
  AddTarget(_id, _visual);
  const bool pressed = IsPressed(_id);
  m_draw->FillRect(_visual, pressed ? m_theme.pressed : m_theme.raised, Pixels(CORNER_MILLIMETERS));
  // Pressed is also a heavier outline, not only a lighter fill.
  m_draw->StrokeRect(_visual, m_theme.mutedText, pressed ? 2.0f : 1.0f, Pixels(CORNER_MILLIMETERS));
  TextStyle style = Body();
  style.align = TextAlign::Center;
  DrawCentered(_visual, _label, style, m_theme.text);
  DrawFocus(_id, _visual);
  return IsActivated(_id);
}

bool Ui::Toggle(WidgetId _id, const Rect& _visual, std::wstring_view _label, bool& _on)
{
  AddTarget(_id, _visual);
  const bool activated = IsActivated(_id);
  if (activated)
  {
    _on = !_on;
  }

  const float box = std::min(_visual.Height(), Body().emPixels * 1.2f);
  const float boxTop = _visual.Center().y - box * 0.5f;
  const Rect boxRect = {_visual.left, boxTop, _visual.left + box, boxTop + box};
  m_draw->FillRect(boxRect, IsPressed(_id) ? m_theme.pressed : m_theme.raised, box * 0.2f);
  m_draw->StrokeRect(boxRect, m_theme.mutedText, 1.0f, box * 0.2f);
  if (_on)
  {
    // A tick, not only a fill: on and off differ in shape.
    const float inset = box * 0.25f;
    m_draw->FillRect(boxRect.Inflated(-inset * 0.5f), m_theme.accent, box * 0.15f);
    m_draw->Line({boxRect.left + inset, boxRect.top + box * 0.55f}, {boxRect.left + box * 0.45f, boxRect.bottom - inset}, 2.0f,
                 m_theme.accentText);
    m_draw->Line({boxRect.left + box * 0.45f, boxRect.bottom - inset}, {boxRect.right - inset, boxRect.top + inset}, 2.0f,
                 m_theme.accentText);
  }
  const Rect text = {boxRect.right + SpacingPixels(), _visual.top, _visual.right, _visual.bottom};
  DrawCentered(text, _label, Body(), m_theme.text);
  DrawFocus(_id, _visual);
  return activated;
}

bool Ui::Choice(WidgetId _id, const Rect& _area, std::span<const std::wstring_view> _options, std::size_t& _selected)
{
  const std::vector<Rect> cells = Columns(_area, _options.size(), SpacingPixels() * 0.5f);
  bool changed = false;
  for (std::size_t index = 0; index < _options.size(); ++index)
  {
    const WidgetId option = ChildId(_id, index);
    AddTarget(option, cells[index]);
    if (IsActivated(option) && _selected != index)
    {
      _selected = index;
      changed = true;
    }
  }
  for (std::size_t index = 0; index < _options.size(); ++index)
  {
    const WidgetId option = ChildId(_id, index);
    const bool chosen = index == _selected;
    const Color fill = chosen ? m_theme.accent : (IsPressed(option) ? m_theme.pressed : m_theme.raised);
    m_draw->FillRect(cells[index], fill, Pixels(CORNER_MILLIMETERS));
    TextStyle style = Body();
    style.align = TextAlign::Center;
    style.weight = chosen ? FontWeight::Bold : FontWeight::Regular;
    DrawCentered(cells[index], _options[index], style, chosen ? m_theme.accentText : m_theme.text);
    DrawFocus(option, cells[index]);
  }
  return changed;
}

bool Ui::Tabs(WidgetId _id, const Rect& _area, std::span<const std::wstring_view> _labels, std::size_t& _selected)
{
  const std::vector<Rect> cells = Columns(_area, _labels.size(), 0.0f);
  bool changed = false;
  for (std::size_t index = 0; index < _labels.size(); ++index)
  {
    const WidgetId tab = ChildId(_id, index);
    AddTarget(tab, cells[index]);
    if (IsActivated(tab) && _selected != index)
    {
      _selected = index;
      changed = true;
    }
  }
  m_draw->FillRect(_area, m_theme.panel);
  for (std::size_t index = 0; index < _labels.size(); ++index)
  {
    const WidgetId tab = ChildId(_id, index);
    const bool chosen = index == _selected;
    if (IsPressed(tab))
    {
      m_draw->FillRect(cells[index], m_theme.pressed);
    }
    TextStyle style = Body();
    style.align = TextAlign::Center;
    style.weight = chosen ? FontWeight::Bold : FontWeight::Regular;
    DrawCentered(cells[index], _labels[index], style, chosen ? m_theme.text : m_theme.mutedText);
    if (chosen)
    {
      const Rect& cell = cells[index];
      m_draw->FillRect({cell.left, cell.bottom - TAB_UNDERLINE_PIXELS, cell.right, cell.bottom}, m_theme.accent);
    }
    DrawFocus(tab, cells[index]);
  }
  return changed;
}

bool Ui::Mark(WidgetId _id, Point _center, float _radiusPixels, Color _color)
{
  const Rect visual = {_center.x - _radiusPixels, _center.y - _radiusPixels, _center.x + _radiusPixels, _center.y + _radiusPixels};
  AddTarget(_id, visual);
  m_draw->FillCircle(_center, _radiusPixels, _color);
  if (IsPressed(_id))
  {
    m_draw->StrokeCircle(_center, _radiusPixels + MARK_PRESSED_RING_PIXELS * 2.0f, MARK_PRESSED_RING_PIXELS, m_theme.text);
  }
  DrawFocus(_id, visual);
  return IsActivated(_id);
}

std::optional<std::size_t> Ui::PagedList(WidgetId _id, const Rect& _area, std::span<const std::wstring> _rows, ListState& _state)
{
  m_lists.push_back({_id, _area});

  const float gap = SpacingPixels() * 0.5f;
  const float padding = Pixels(ROW_PADDING_MILLIMETERS);
  const float barHeight = TargetPixels();
  const Rect rowsArea = {_area.left, _area.top, _area.right, _area.bottom - barHeight - gap};
  const float textWidth = std::max(1.0f, rowsArea.Width() - 2.0f * padding);

  std::vector<float> heights;
  heights.reserve(_rows.size());
  for (const std::wstring& row : _rows)
  {
    const float textHeight = Measure(row, Body(), textWidth).height;
    heights.push_back(std::max(TargetPixels(), textHeight + 2.0f * padding));
  }
  const std::vector<std::size_t> pages = Paginate(heights, rowsArea.Height(), gap);
  const std::size_t pageCount = pages.size();

  // Turn the page asked for in the input of this frame, before the targets on it are drawn.
  const std::vector<Rect> bar = Columns({_area.left, _area.bottom - barHeight, _area.right, _area.bottom}, 3, gap);
  const WidgetId previous = ChildId(_id, 0xFFFF'FFFF'0000'0001ULL);
  const WidgetId next = ChildId(_id, 0xFFFF'FFFF'0000'0002ULL);
  int turn = PageTurnsFor(_id);
  if (IsActivated(previous))
  {
    --turn;
  }
  if (IsActivated(next))
  {
    ++turn;
  }
  const auto lastPage = static_cast<std::ptrdiff_t>(pageCount) - 1;
  _state.page = static_cast<std::size_t>(std::clamp(static_cast<std::ptrdiff_t>(_state.page) + turn, std::ptrdiff_t{0}, lastPage));

  std::optional<std::size_t> activatedRow;
  const std::size_t first = pages[_state.page];
  const std::size_t end = _state.page + 1 < pageCount ? pages[_state.page + 1] : _rows.size();
  float top = rowsArea.top;
  for (std::size_t row = first; row < end; ++row)
  {
    const Rect visual = {rowsArea.left, top, rowsArea.right, top + heights[row]};
    const WidgetId rowId = ChildId(_id, row);
    AddTarget(rowId, visual);
    if (IsActivated(rowId))
    {
      activatedRow = row;
      _state.selected = row;
    }
    const bool selected = _state.selected == row;
    const Color fill = selected ? m_theme.pressed : (IsPressed(rowId) ? m_theme.raised : m_theme.panel);
    m_draw->FillRect(visual, fill, Pixels(CORNER_MILLIMETERS));
    if (selected)
    {
      // Selection is a bar at the leading edge as well as a lighter fill.
      m_draw->FillRect({visual.left, visual.top, visual.left + padding * 0.5f, visual.bottom}, m_theme.accent, padding * 0.25f);
    }
    const Rect text = {visual.left + padding, visual.top + padding, visual.right - padding, visual.bottom - padding};
    m_draw->Text(_rows[row], Body(), text, m_theme.text);
    DrawFocus(rowId, visual);
    top += heights[row] + gap;
  }

  if (_state.page > 0)
  {
    Button(previous, bar[0], L"Previous");
  }
  std::wstring label = L"Page " + std::to_wstring(_state.page + 1) + L" of " + std::to_wstring(pageCount);
  TextStyle centered = Body();
  centered.align = TextAlign::Center;
  DrawCentered(bar[1], label, centered, m_theme.mutedText);
  if (_state.page + 1 < pageCount)
  {
    Button(next, bar[2], L"Next");
  }
  return activatedRow;
}

void Ui::AddTarget(WidgetId _id, const Rect& _visual)
{
  m_targets.push_back({_id, _visual, TargetFor(_visual, TargetPixels())});
}

void Ui::DrawFocus(WidgetId _id, const Rect& _visual)
{
  if (m_keyboardFocus && m_focused == _id)
  {
    m_draw->StrokeRect(_visual.Inflated(FOCUS_RING_PIXELS * 1.5f), m_theme.focus, FOCUS_RING_PIXELS, Pixels(CORNER_MILLIMETERS));
  }
}

void Ui::DrawCentered(const Rect& _visual, std::wstring_view _text, const TextStyle& _style, Color _color)
{
  const Size size = Measure(_text, _style, _visual.Width());
  const float top = _visual.Center().y - size.height * 0.5f;
  m_draw->Text(_text, _style, {_visual.left, top, _visual.right, top + size.height}, _color);
}

} // namespace NeuronClient
