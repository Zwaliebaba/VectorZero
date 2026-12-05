#include "pch.h"

#include "DelayBarView.h"

#include "SeatText.h"

#include <algorithm>
#include <cmath>
#include <cstdint>
#include <format>
#include <optional>
#include <string>
#include <utility>

namespace GameApp
{

namespace
{

using CommonLogic::DelayMarkKind;
using NeuronClient::Color;
using NeuronClient::Glyph;
using NeuronClient::Point;
using NeuronClient::Rect;

constexpr double MARK_MILLIMETERS = 2.5;
constexpr double GAP_MILLIMETERS = 1.0;
constexpr double POPOVER_MILLIMETERS = 70.0;
constexpr double DASH_MILLIMETERS = 1.2;
constexpr double HATCH_MILLIMETERS = 1.5;
constexpr float LANE_PIXELS = 1.5f;
constexpr float LIGHT_PIXELS = 2.0f;
constexpr float BRACKET_PIXELS = 3.0f;

[[nodiscard]] Glyph GlyphOf(DelayMarkKind _kind) noexcept
{
  switch (_kind)
  {
  case DelayMarkKind::OrderArrives:
  case DelayMarkKind::DecideBy:
  case DelayMarkKind::ChangeBy:
    return Glyph::Diamond;
  case DelayMarkKind::ResultHeard:
    return Glyph::Disc;
  case DelayMarkKind::StandingOrdersAct:
    return Glyph::Shield;
  case DelayMarkKind::CouldArrive:
    return Glyph::Triangle;
  case DelayMarkKind::CanFall:
    return Glyph::Arrow;
  case DelayMarkKind::Now:
    return Glyph::None;
  }
  return Glyph::None;
}

[[nodiscard]] Color ColorOf(DelayMarkKind _kind, const NeuronClient::Theme& _theme) noexcept
{
  switch (_kind)
  {
  case DelayMarkKind::OrderArrives:
  case DelayMarkKind::ResultHeard:
    return _theme.motion;
  case DelayMarkKind::StandingOrdersAct:
    return _theme.standing;
  case DelayMarkKind::CouldArrive:
  case DelayMarkKind::DecideBy:
  case DelayMarkKind::ChangeBy:
    return _theme.needs;
  case DelayMarkKind::CanFall:
    return _theme.warning;
  case DelayMarkKind::Now:
    return _theme.text;
  }
  return _theme.text;
}

/// What a mark means, under its two clocks in its popover (Interface.md 2.1, 10.1).
[[nodiscard]] std::wstring_view Meaning(DelayMarkKind _kind) noexcept
{
  switch (_kind)
  {
  case DelayMarkKind::Now:
    return L"Now, where you are.";
  case DelayMarkKind::OrderArrives:
    return L"When an order sent now reaches the place it is for.";
  case DelayMarkKind::ResultHeard:
    return L"The earliest you can know what that order did.";
  case DelayMarkKind::StandingOrdersAct:
    return L"The moment the commander there stops waiting for you and does what the standing order says.";
  case DelayMarkKind::CouldArrive:
    return L"The soonest the ships can be there.";
  case DelayMarkKind::DecideBy:
  case DelayMarkKind::ChangeBy:
    return L"The last moment an order can leave you and still arrive before standing orders act.";
  case DelayMarkKind::CanFall:
    return L"The soonest the place can fall.";
  }
  return {};
}

/// A dashed line, as segments of _dash with gaps of the same.
void DashedLine(NeuronClient::DrawList& _draw, Point _from, Point _to, float _dash, float _width, Color _color)
{
  const float length = std::hypot(_to.x - _from.x, _to.y - _from.y);
  if (length <= 0.0f || _dash <= 0.0f)
  {
    return;
  }
  const auto pieces = static_cast<int>(length / _dash);
  for (int piece = 0; piece < pieces; piece += 2)
  {
    const float start = static_cast<float>(piece) * _dash / length;
    const float end = std::min(1.0f, static_cast<float>(piece + 1) * _dash / length);
    _draw.Line({_from.x + (_to.x - _from.x) * start, _from.y + (_to.y - _from.y) * start},
               {_from.x + (_to.x - _from.x) * end, _from.y + (_to.y - _from.y) * end}, _width, _color);
  }
}

/// The bar's caption, and its layout under it in _area.
struct Laid
{
  std::wstring caption;
  float captionHeight = 0.0f;
  float line = 0.0f;
  DelayBarDesc desc;
  DelayBarLayout layout;
};

[[nodiscard]] Laid LayOut(NeuronClient::Ui& _ui, const Rect& _area, const CommonLogic::DelayBar& _bar, const DelayBarCaptions& _captions,
                          bool _keyed)
{
  Laid laid;
  const NeuronClient::TextStyle body = _ui.Body();
  laid.line = _ui.Measure(L"Ag", body, _area.Width()).height;
  laid.caption = std::format(L"There · {}  ·  Here · {}", _captions.there, _captions.here);
  laid.captionHeight = _ui.Measure(laid.caption, body, _area.Width()).height;
  const float top = _area.top + laid.captionHeight + _ui.SpacingPixels() * 0.5f;
  laid.desc.area = {_area.left, top, _area.right, top};
  laid.desc.lineHeightPixels = laid.line;
  laid.desc.markPixels = _ui.Pixels(MARK_MILLIMETERS);
  laid.desc.gapPixels = _ui.Pixels(GAP_MILLIMETERS);
  laid.desc.keyed = _keyed;
  laid.layout = LayOutDelayBar(_bar, laid.desc, [&_ui, &body](std::wstring_view _text) { return _ui.Measure(_text, body, 1.0e6f).width; });
  return laid;
}

} // namespace

float DelayBarView::Height(NeuronClient::Ui& _ui, float _widthPixels, const CommonLogic::DelayBar& _bar, const DelayBarCaptions& _captions,
                           bool _keyed)
{
  const Laid laid = LayOut(_ui, {0.0f, 0.0f, _widthPixels, 0.0f}, _bar, _captions, _keyed);
  return laid.layout.area.bottom + _ui.SpacingPixels() * 0.5f + laid.line * static_cast<float>(laid.layout.key.size());
}

float DelayBarView::Show(NeuronClient::Ui& _ui, NeuronClient::WidgetId _id, const Rect& _area, const CommonLogic::DelayBar& _bar,
                         const DelayBarCaptions& _captions, bool _keyed)
{
  const NeuronClient::Theme& theme = _ui.Colors();
  NeuronClient::DrawList& draw = _ui.Draw();
  const NeuronClient::TextStyle body = _ui.Body();
  const float spacing = _ui.SpacingPixels();
  Laid laid = LayOut(_ui, _area, _bar, _captions, _keyed);
  const float line = laid.line;
  const DelayBarDesc& desc = laid.desc;
  float top = _area.top;

  // The lanes' names, once, above the bar.
  _ui.Label({_area.left, top, _area.right, _area.bottom}, laid.caption, body, theme.mutedText);
  m_layout = std::move(laid.layout);
  const DelayBarLayout& layout = m_layout;

  // The lanes, standing orders' stretch of the there-lane, and the decide-by bracket.
  draw.Line({layout.plotLeft, layout.thereY}, {layout.plotRight, layout.thereY}, LANE_PIXELS, theme.mutedText);
  draw.Line({layout.plotLeft, layout.hereY}, {layout.plotRight, layout.hereY}, LANE_PIXELS, theme.mutedText);
  if (layout.standingFromX.has_value())
  {
    const float hatch = _ui.Pixels(HATCH_MILLIMETERS);
    const float half = desc.markPixels * 0.3f;
    const int strokes = static_cast<int>((layout.plotRight - *layout.standingFromX) / std::max(hatch, 1.0f));
    for (int stroke = 0; stroke < strokes; ++stroke)
    {
      const float x = *layout.standingFromX + hatch * static_cast<float>(stroke);
      draw.Line({x, layout.thereY + half}, {x + hatch * 0.7f, layout.thereY - half}, LANE_PIXELS, theme.standing);
    }
  }
  if (layout.byToX.has_value())
  {
    const float nowX = layout.plotLeft;
    draw.Line({nowX, layout.hereY}, {*layout.byToX, layout.hereY}, BRACKET_PIXELS, theme.needs);
  }
  for (const DelayBarTick& tick : layout.ticks)
  {
    draw.Line({tick.x, layout.hereY}, {tick.x, layout.hereY + desc.markPixels * 0.4f}, 1.0f, theme.mutedText);
    if (tick.rect.has_value())
    {
      draw.Text(tick.text, body, *tick.rect, theme.mutedText);
    }
  }

  // The lines of light: solid for the order, dashed for standing orders heard here.
  for (const DelayBarLine& light : layout.lines)
  {
    if (light.dashed)
    {
      DashedLine(draw, light.from, light.to, _ui.Pixels(DASH_MILLIMETERS), LIGHT_PIXELS, ColorOf(light.kind, theme));
    }
    else
    {
      draw.Line(light.from, light.to, light.kind == DelayMarkKind::Now ? LANE_PIXELS : LIGHT_PIXELS, ColorOf(light.kind, theme));
    }
  }

  // The marks, each a target, and their labels.
  std::optional<DelayMarkKind> tapped;
  for (const DelayBarMark& mark : layout.marks)
  {
    if (_ui.Mark(NeuronClient::ChildId(_id, static_cast<std::uint64_t>(mark.kind)), mark.at, desc.markPixels * 0.5f,
                 theme.background.WithAlpha(0.0f)))
    {
      tapped = mark.kind;
    }
    _ui.DrawGlyph(mark.offScale ? Glyph::Arrow : GlyphOf(mark.kind), mark.visual, ColorOf(mark.kind, theme));
  }
  for (const DelayBarLabel& label : layout.labels)
  {
    NeuronClient::TextStyle style = body;
    style.weight = label.kind == DelayMarkKind::Now ? NeuronClient::FontWeight::Bold : NeuronClient::FontWeight::Regular;
    draw.Text(label.text, style, label.rect, ColorOf(label.kind, theme));
  }
  top = layout.area.bottom + spacing * 0.5f;

  // On a phone, the key: one line per mark, led by its shape.
  for (const DelayBarKeyLine& key : layout.key)
  {
    const float glyph = body.emPixels * 0.85f;
    _ui.DrawGlyph(GlyphOf(key.kind), {_area.left, top + (line - glyph) * 0.5f, _area.left + glyph, top + (line + glyph) * 0.5f},
                  ColorOf(key.kind, theme));
    const float left = _area.left + glyph + spacing * 0.5f;
    top += _ui.Label({left, top, _area.right, _area.bottom}, key.text, body, ColorOf(key.kind, theme));
  }

  // A tapped mark opens a popover: the moment in both clocks, and what it means.
  const NeuronClient::WidgetId popover = NeuronClient::ChildId(_id, 0xFFFF'0000ULL);
  if (tapped.has_value())
  {
    m_popoverKind = *tapped;
    _ui.OpenPopover(popover);
  }
  const auto model = std::ranges::find(_bar.marks, m_popoverKind, &CommonLogic::DelayMark::kind);
  const auto placed = std::ranges::find(layout.marks, m_popoverKind, &DelayBarMark::kind);
  if (_ui.PopoverOpen(popover) && model != _bar.marks.end() && placed != layout.marks.end())
  {
    const std::wstring clocks = model->there.has_value() ? std::format(L"There {}{} · heard here {}", model->earliest ? L"from " : L"",
                                                                       ClockText(*model->there, _bar.now), ClockText(model->here, _bar.now))
                                                         : std::format(L"Here {}", ClockText(model->here, _bar.now));
    const std::wstring meaning(Meaning(m_popoverKind));
    const float width = std::min(_ui.Pixels(POPOVER_MILLIMETERS), _ui.Bounds().Width() * 0.8f);
    NeuronClient::TextStyle bold = body;
    bold.weight = NeuronClient::FontWeight::Bold;
    const float height = _ui.Measure(clocks, bold, width).height + spacing * 0.5f + _ui.Measure(meaning, body, width).height;
    _ui.Popover(popover, placed->visual, {width, height},
                [&](NeuronClient::Ui& _inner, const Rect& _inside)
                {
                  const float used = _inner.Label(_inside, clocks, bold, theme.text) + spacing * 0.5f;
                  _inner.Label({_inside.left, _inside.top + used, _inside.right, _inside.bottom}, meaning, body, theme.text);
                });
  }
  return top - _area.top;
}

} // namespace GameApp
