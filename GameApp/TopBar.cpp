#include "pch.h"

#include "TopBar.h"

#include "BaseArt.h"
#include "SeatText.h"

#include <algorithm>
#include <array>
#include <cstddef>
#include <cstdint>
#include <format>
#include <span>
#include <string>

namespace GameApp
{

namespace
{

using NeuronClient::Color;
using NeuronClient::Point;
using NeuronClient::Rect;
using NeuronClient::TextStyle;

/// The tabs are this wide at least, so that each is an easy target.
constexpr double TAB_WIDTH_MILLIMETERS = 30.0;

[[nodiscard]] TextStyle Styled(const NeuronClient::Ui& _ui, float _scale, NeuronClient::FontWeight _weight)
{
  TextStyle style = _ui.Body();
  style.emPixels *= _scale;
  style.weight = _weight;
  style.singleLine = true;
  return style;
}

/// The mark of the game: a V of two strokes, in the colour of what needs the player.
void DrawMark(NeuronClient::DrawList& _draw, const Rect& _box, Color _color)
{
  const float width = 3.0f;
  _draw.Line({_box.left, _box.top}, {_box.Center().x, _box.bottom}, width, _color);
  _draw.Line({_box.right, _box.top}, {_box.Center().x, _box.bottom}, width, _color);
}

/// The outpost's tab: four squares, a base's sites from above.
void DrawSitesIcon(NeuronClient::DrawList& _draw, const Rect& _box, Color _color)
{
  const float half = _box.Width() * 0.42f;
  for (const float sx : {0.0f, 1.0f})
  {
    for (const float sy : {0.0f, 1.0f})
    {
      const float left = _box.left + sx * (_box.Width() - half);
      const float top = _box.top + sy * (_box.Height() - half);
      _draw.StrokeRect({left, top, left + half, top + half}, _color, 1.5f);
    }
  }
}

/// The map's tab: an orbit and the body on it.
void DrawOrbitIcon(NeuronClient::DrawList& _draw, const Rect& _box, Color _color)
{
  const Point center = _box.Center();
  const float radius = _box.Width() * 0.42f;
  _draw.StrokeCircle(center, radius, 1.5f, _color);
  _draw.FillCircle(center, radius * 0.3f, _color);
  _draw.FillCircle({center.x + radius * 0.7f, center.y - radius * 0.7f}, radius * 0.25f, _color);
}

} // namespace

float StoreWidth(const StoreWidths& _store, StoreDetail _detail) noexcept
{
  switch (_detail)
  {
  case StoreDetail::Full:
    return _store.sign + std::max(_store.name, _store.amount + _store.limit);
  case StoreDetail::NoLimit:
    return _store.sign + std::max(_store.name, _store.amount);
  case StoreDetail::NoName:
    return _store.sign + _store.amount + _store.limit;
  case StoreDetail::Bare:
    return _store.sign + _store.amount;
  case StoreDetail::ValueOnly:
    return _store.amount;
  }
  return _store.amount;
}

StoreDetail FitStores(float _available, std::span<const StoreWidths> _stores, float _gap) noexcept
{
  for (const StoreDetail detail : {StoreDetail::Full, StoreDetail::NoLimit, StoreDetail::NoName, StoreDetail::Bare})
  {
    // The gaps are the ones between the stores; the first stands after the clock's divider already.
    float total = _stores.empty() ? 0.0f : -_gap;
    for (const StoreWidths& store : _stores)
    {
      total += StoreWidth(store, detail) + _gap;
    }
    if (total <= _available)
    {
      return detail;
    }
  }
  return StoreDetail::ValueOnly;
}

std::wstring RunDayText(CommonLogic::SimTime _now, CommonLogic::SimDuration _startSinceMonday)
{
  const auto day = static_cast<std::int64_t>(((_now - CommonLogic::SimTime{}) + _startSinceMonday).InDays()) + 1;
  return std::format(L"DAY {}", day);
}

std::wstring ClockTimeText(CommonLogic::SimTime _now, CommonLogic::SimDuration _startSinceMonday)
{
  // FormatClock reads "Mon 07:00"; the bar has the day of the run beside it, so the time alone.
  const std::wstring clock = Widen(CommonLogic::FormatClock(_now, _startSinceMonday));
  const std::size_t space = clock.rfind(L' ');
  return space == std::wstring::npos ? clock : clock.substr(space + 1);
}

float TopBar::Height(const NeuronClient::Ui& _ui, bool _twoRows) noexcept
{
  const float row = _ui.TargetPixels() + _ui.SpacingPixels();
  return _twoRows ? row * 2.0f : row + _ui.SpacingPixels() * 0.5f;
}

TopBarResult TopBar::Show(NeuronClient::Ui& _ui, const Rect& _bar, const TopBarFacts& _facts)
{
  TopBarResult result;
  const NeuronClient::Theme& theme = _ui.Colors();
  const float spacing = _ui.SpacingPixels();
  const float target = _ui.TargetPixels();
  NeuronClient::DrawList& draw = _ui.Draw();
  m_layout = {};
  m_layout.twoRows = _bar.Height() > target * 1.8f + spacing;

  draw.FillRect(_bar, theme.background);
  draw.FillRect({_bar.left, _bar.bottom - 1.0f, _bar.right, _bar.bottom}, theme.mutedText.WithAlpha(0.22f));

  const Rect firstRow = {_bar.left + spacing, _bar.top, _bar.right - spacing,
                         m_layout.twoRows ? _bar.top + _bar.Height() * 0.5f : _bar.bottom};
  const Rect secondRow = m_layout.twoRows ? Rect{_bar.left + spacing, firstRow.bottom, _bar.right - spacing, _bar.bottom} : firstRow;

  // The mark and the game's name; on a phone the name gives way to the tabs.
  const TextStyle name = Styled(_ui, 1.25f, NeuronClient::FontWeight::Bold);
  const float markSize = name.emPixels * 0.9f;
  const float middle = firstRow.Center().y;
  DrawMark(draw, {firstRow.left, middle - markSize * 0.5f, firstRow.left + markSize, middle + markSize * 0.5f}, theme.needs);
  float x = firstRow.left + markSize + spacing;
  const bool roomForName = _ui.Class() != NeuronClient::SizeClass::OneColumn;
  if (roomForName)
  {
    const float width = _ui.Measure(L"VECTOR:ZERO", name, _bar.Width()).width + 2.0f;
    const float height = _ui.Measure(L"VECTOR:ZERO", name, _bar.Width()).height;
    _ui.LabelLine({x, middle - height * 0.5f, x + width, middle + height * 0.5f}, L"VECTOR:ZERO", name, theme.text);
    x += width + spacing * 2.0f;
  }

  // The tabs: the one shown is underlined in amber and its words are bright (D175).
  const TextStyle tabText = Styled(_ui, 1.0f, NeuronClient::FontWeight::Bold);
  const std::array<std::wstring_view, 2> words = {L"Outpost", L"System map"};
  for (std::size_t index = 0; index < words.size(); ++index)
  {
    const auto tab = static_cast<SystemTab>(index);
    const float icon = tabText.emPixels;
    const float wordWidth = _ui.Measure(words[index], tabText, _bar.Width()).width + 2.0f;
    const float width = std::max(_ui.Pixels(TAB_WIDTH_MILLIMETERS) * (roomForName ? 1.0f : 0.8f), icon + spacing * 2.5f + wordWidth);
    const Rect area = {x, firstRow.top, std::min(x + width, firstRow.right), firstRow.bottom};
    (tab == SystemTab::Outpost ? m_layout.outpostTab : m_layout.mapTab) = area;
    const bool shown = _facts.tab == tab;
    if (shown)
    {
      draw.FillRect(area, theme.panel.WithAlpha(0.6f));
      draw.FillRect({area.left, area.bottom - 3.0f, area.right, area.bottom}, theme.needs);
    }
    const Color color = shown ? theme.text : theme.mutedText;
    const Rect iconBox = {area.left + spacing, area.Center().y - icon * 0.5f, area.left + spacing + icon, area.Center().y + icon * 0.5f};
    if (tab == SystemTab::Outpost)
    {
      DrawSitesIcon(draw, iconBox, color);
    }
    else
    {
      DrawOrbitIcon(draw, iconBox, color);
    }
    const float textHeight = _ui.Measure(words[index], tabText, _bar.Width()).height;
    _ui.LabelLine({iconBox.right + spacing * 0.5f, area.Center().y - textHeight * 0.5f, area.right, area.Center().y + textHeight * 0.5f},
                  words[index], tabText, color);
    if (_ui.Area(NeuronClient::MakeId("top-tab", index), area) && !shown)
    {
      result.chosen = tab;
    }
    x = area.right;
  }
  // The keys: 1 for the outpost, 2 for the map.
  for (const NeuronClient::InputEvent& event : _ui.Input())
  {
    if (event.kind == NeuronClient::InputKind::KeyDown && event.key == NeuronClient::Key::Number &&
        (event.number == 1 || event.number == 2))
    {
      const SystemTab tab = event.number == 1 ? SystemTab::Outpost : SystemTab::SystemMap;
      if (tab != _facts.tab)
      {
        result.chosen = tab;
      }
    }
  }

  // From the right: "Briefing" where it is offered, the day and the time, then the stores.
  float right = secondRow.right;
  const TextStyle label = Styled(_ui, 0.7f, NeuronClient::FontWeight::Bold);
  const TextStyle value = Styled(_ui, 1.15f, NeuronClient::FontWeight::Bold);
  const TextStyle limit = Styled(_ui, 0.75f, NeuronClient::FontWeight::Regular);
  const float rowMiddle = secondRow.Center().y;
  if (_facts.offersBriefing)
  {
    const float width = std::max(target * 2.2f, _ui.Measure(L"Briefing", tabText, _bar.Width()).width + spacing * 2.0f);
    if (_ui.Button(NeuronClient::MakeId("top-briefing"), {right - width, rowMiddle - target * 0.5f, right, rowMiddle + target * 0.5f},
                   L"Briefing", NeuronClient::Emphasis::Quiet))
    {
      result.briefing = true;
    }
    right -= width + spacing;
  }
  const float labelHeight = _ui.Measure(L"0", label, _bar.Width()).height;
  const float valueHeight = _ui.Measure(L"0", value, _bar.Width()).height;
  const float top = rowMiddle - (labelHeight + valueHeight) * 0.5f;
  const auto stacked = [&](float _right, std::wstring_view _over, std::wstring_view _under, Color _color)
  {
    const float width = std::max(_ui.Measure(_over, label, _bar.Width()).width, _ui.Measure(_under, value, _bar.Width()).width) + 2.0f;
    TextStyle overStyle = label;
    overStyle.align = NeuronClient::TextAlign::Trailing;
    TextStyle underStyle = value;
    underStyle.align = NeuronClient::TextAlign::Trailing;
    _ui.LabelLine({_right - width, top, _right, top + labelHeight}, _over, overStyle, theme.mutedText);
    _ui.LabelLine({_right - width, top + labelHeight, _right, top + labelHeight + valueHeight}, _under, underStyle, _color);
    return width;
  };
  right -= stacked(right, RunDayText(_facts.now, _facts.startSinceMonday), ClockTimeText(_facts.now, _facts.startSinceMonday), theme.needs);
  right -= spacing * 1.5f;
  draw.FillRect({right, top, right + 1.0f, top + labelHeight + valueHeight}, theme.mutedText.WithAlpha(0.3f));
  right -= spacing * 1.5f;

  // Each store: its sign, its name over its amount, and its limit beside (D21, D45).
  struct Store
  {
    std::wstring_view name;
    const GoodReading* good;
    bool materials;
  };
  const std::array<Store, 2> stores = {Store{L"PROPELLANT", &_facts.pool.propellant, false},
                                       Store{L"MATERIALS", &_facts.pool.materials, true}};
  const float leftmost = m_layout.twoRows ? secondRow.left : x + spacing;
  // Both stores stay on the bar, whatever its width (D201): the detail is chosen for the two together.
  const float sign = valueHeight * 0.8f;
  std::array<std::wstring, 2> amounts;
  std::array<std::wstring, 2> caps;
  std::array<StoreWidths, 2> widths;
  for (std::size_t index = 0; index < stores.size(); ++index)
  {
    amounts[index] = UnitsText(stores[index].good->amountTenths);
    caps[index] = L" / " + UnitsText(stores[index].good->limitTenths);
    widths[index] = {_ui.Measure(stores[index].name, label, _bar.Width()).width + 2.0f,
                     _ui.Measure(amounts[index], value, _bar.Width()).width + 1.0f,
                     _ui.Measure(caps[index], limit, _bar.Width()).width + 1.0f, sign + spacing};
  }
  const StoreDetail detail = FitStores(right - leftmost, widths, spacing * 1.5f);
  m_layout.storeDetail = detail;
  for (std::size_t index = 0; index < stores.size(); ++index)
  {
    const Store& store = stores[index];
    const StoreWidths& width = widths[index];
    const float text = StoreWidth(width, detail) - (detail == StoreDetail::ValueOnly ? 0.0f : width.sign);
    const float left = right - text;
    // Without its word the amount sits in the middle of the row.
    const bool named = detail == StoreDetail::Full || detail == StoreDetail::NoLimit;
    const float valueTop = named ? top + labelHeight : rowMiddle - valueHeight * 0.5f;
    if (named)
    {
      _ui.LabelLine({left, top, right, top + labelHeight}, store.name, label, theme.mutedText);
    }
    _ui.LabelLine({left, valueTop, left + width.amount, valueTop + valueHeight}, amounts[index], value, theme.text);
    if (detail == StoreDetail::Full || detail == StoreDetail::NoName)
    {
      _ui.LabelLine({left + width.amount, valueTop + valueHeight * 0.25f, right, valueTop + valueHeight}, caps[index], limit,
                    theme.mutedText);
    }
    right = left;
    if (detail != StoreDetail::ValueOnly)
    {
      const Point center = {left - spacing * 0.5f - sign * 0.5f, rowMiddle};
      if (store.materials)
      {
        DrawMaterialsSign(draw, center, sign, theme.needs);
      }
      else
      {
        DrawPropellantSign(draw, center, sign, theme.needs);
      }
      right -= width.sign;
    }
    right -= spacing * 1.5f;
  }
  return result;
}

} // namespace GameApp
