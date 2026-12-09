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
// An unusually narrow window gives the clock less surrounding space before stock loses a digit.
constexpr double COMPACT_CLOCK_BELOW_MILLIMETERS = 50.0;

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
    return _store.sign + std::max({_store.name, _store.amount + _store.limit, _store.rate});
  case StoreDetail::NoLimit:
    return _store.sign + std::max({_store.name, _store.amount, _store.rate});
  case StoreDetail::NoName:
    return _store.sign + std::max(_store.amount + _store.limit, _store.rate);
  case StoreDetail::Bare:
    return _store.sign + std::max(_store.amount, _store.rate);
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

StorePresentation PresentStore(const GoodReading& _good)
{
  StorePresentation result;
  result.amount = UnitsText(_good.amountTenths);
  result.capacity = UnitsText(_good.limitTenths);
  result.rate = std::format(L"{}{}/day", _good.ratePerDayTenths >= 0 ? L"+" : L"", UnitsText(_good.ratePerDayTenths));
  result.availableTenths = _good.amountTenths > _good.reserveTenths ? _good.amountTenths - _good.reserveTenths : 0;
  if (_good.limitTenths > 0)
  {
    result.utilization =
      static_cast<float>(std::clamp(static_cast<double>(_good.amountTenths) / static_cast<double>(_good.limitTenths), 0.0, 1.0));
  }
  if (_good.amountTenths <= _good.reserveTenths)
  {
    result.condition = StoreStatus::Reserve;
    result.status = _good.amountTenths <= 0 ? L"Stock depleted" : L"Reserve protected";
  }
  else if (_good.limitTenths > 0 && _good.amountTenths >= _good.limitTenths && _good.ratePerDayTenths > 0)
  {
    result.condition = StoreStatus::Full;
    result.status = L"Store full: excess production is lost";
  }
  else if (result.utilization >= NeuronClient::DesignTokens::NEAR_CAPACITY_SHARE && _good.ratePerDayTenths > 0)
  {
    result.condition = StoreStatus::NearCapacity;
    result.status = L"Approaching capacity";
  }
  else if (_good.ratePerDayTenths < 0)
  {
    result.condition = StoreStatus::Depleting;
    result.status = L"Net consumption";
  }
  else
  {
    result.status = L"Within storage limits";
  }
  return result;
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
  const float resourceRow = _ui.TargetPixels() + _ui.SpacingPixels() * 2.0f;
  return _twoRows ? resourceRow + _ui.TargetPixels() + _ui.SpacingPixels() : resourceRow;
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

  const Rect firstRow = {_bar.left + spacing, _bar.top, _bar.right - spacing, m_layout.twoRows ? _bar.top + target + spacing : _bar.bottom};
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

  // The clock stays at the right. Every resource uses three rows: name, stock/capacity, net change,
  // with a thin utilization track. On a narrow display names/icons yield before values or rates.
  float right = secondRow.right;
  const TextStyle label = Styled(_ui, NeuronClient::DesignTokens::LABEL_EM_SHARE, NeuronClient::FontWeight::Bold);
  const TextStyle value = Styled(_ui, NeuronClient::DesignTokens::VALUE_EM_SHARE, NeuronClient::FontWeight::Bold);
  const TextStyle limit = Styled(_ui, NeuronClient::DesignTokens::SUPPORTING_EM_SHARE, NeuronClient::FontWeight::Regular);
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
  const float rateHeight = _ui.Measure(L"0", limit, _bar.Width()).height;
  const std::wstring day = RunDayText(_facts.now, _facts.startSinceMonday);
  const std::wstring clock = ClockTimeText(_facts.now, _facts.startSinceMonday);
  const float clockWidth = std::max(_ui.Measure(day, label, _bar.Width()).width, _ui.Measure(clock, value, _bar.Width()).width) + 2.0f;
  TextStyle trailingLabel = label;
  trailingLabel.align = NeuronClient::TextAlign::Trailing;
  TextStyle trailingValue = value;
  trailingValue.align = NeuronClient::TextAlign::Trailing;
  const float clockTop = rowMiddle - (labelHeight + valueHeight) * 0.5f;
  _ui.LabelLine({right - clockWidth, clockTop, right, clockTop + labelHeight}, day, trailingLabel, theme.mutedText);
  _ui.LabelLine({right - clockWidth, clockTop + labelHeight, right, clockTop + labelHeight + valueHeight}, clock, trailingValue,
                theme.text);
  const float clockGap = _ui.Metrics().Millimeters(_bar.Width()) < COMPACT_CLOCK_BELOW_MILLIMETERS ? spacing * 0.25f : spacing;
  right -= clockWidth + clockGap;
  draw.FillRect({right, secondRow.top + spacing, right + 1.0f, secondRow.bottom - spacing}, theme.mutedText.WithAlpha(0.3f));
  right -= clockGap;

  const std::array<std::wstring_view, 3> names = {L"MATERIALS", L"PROPELLANT", L"PERSONNEL"};
  std::array<StorePresentation, 3> presentations = {PresentStore(_facts.pool.materials), PresentStore(_facts.pool.propellant), {}};
  const std::size_t count = _facts.personnel.has_value() ? 3 : 2;
  if (_facts.personnel.has_value())
  {
    const TopBarPersonnel& personnel = *_facts.personnel;
    StorePresentation& reading = presentations[2];
    reading.amount = std::to_wstring(personnel.committed);
    reading.capacity = std::to_wstring(personnel.housed);
    reading.rate = std::format(L"{} available", std::max(0, personnel.housed - personnel.committed));
    reading.utilization =
      personnel.housed > 0 ? std::clamp(static_cast<float>(personnel.committed) / static_cast<float>(personnel.housed), 0.0f, 1.0f) : 0.0f;
    reading.status = L"Built and queued facilities' commitments";
    reading.condition = personnel.committed > personnel.housed ? StoreStatus::Reserve : StoreStatus::Nominal;
  }
  const float leftmost = m_layout.twoRows ? secondRow.left : x + spacing;
  const float available = std::max(1.0f, right - leftmost);
  const float gap = spacing;
  const float sign = valueHeight * 0.65f;
  std::array<StoreWidths, 3> widths;
  std::array<std::wstring, 3> caps;
  std::array<std::wstring, 3> rates;
  for (std::size_t index = 0; index < count; ++index)
  {
    const StorePresentation& reading = presentations[index];
    caps[index] = L" / " + reading.capacity;
    rates[index] = index == 2 && _ui.Class() == NeuronClient::SizeClass::OneColumn
                     ? std::format(L"{} free", std::max(0, _facts.personnel->housed - _facts.personnel->committed))
                     : reading.rate;
    if (reading.condition == StoreStatus::Full)
    {
      rates[index] += L" · FULL";
    }
    else if (reading.condition == StoreStatus::NearCapacity)
    {
      rates[index] += L" · NEAR LIMIT";
    }
    else if (reading.condition == StoreStatus::Reserve)
    {
      rates[index] += index == 2 ? L" · SHORT" : L" · RESERVE";
    }
    widths[index] = {_ui.Measure(names[index], label, _bar.Width()).width + 2.0f,
                     _ui.Measure(reading.amount, value, _bar.Width()).width + 1.0f,
                     _ui.Measure(caps[index], limit, _bar.Width()).width + 1.0f, sign + spacing * 0.5f,
                     _ui.Measure(rates[index], limit, _bar.Width()).width + 2.0f};
  }
  StoreDetail detail = FitStores(available, std::span<const StoreWidths>(widths.data(), count), gap);
  if (detail == StoreDetail::ValueOnly)
  {
    // Long secondary rate/status wording must not remove every resource's identity. If the stock
    // and signs fit, preserve them and fit the rate text inside its block; activation reveals it whole.
    std::array<StoreWidths, 3> compact = widths;
    for (StoreWidths& width : compact)
    {
      width.rate = 0.0f;
    }
    const StoreDetail compactDetail = FitStores(available, std::span<const StoreWidths>(compact.data(), count), gap);
    if (compactDetail != StoreDetail::ValueOnly)
    {
      widths = compact;
      detail = compactDetail;
    }
  }
  m_layout.storeDetail = detail;
  float requested = 0.0f;
  for (std::size_t index = 0; index < count; ++index)
  {
    requested += StoreWidth(widths[index], detail);
  }
  const float scale = requested > 0.0f ? std::min(1.0f, std::max(1.0f, available - gap * static_cast<float>(count - 1)) / requested) : 1.0f;
  for (std::size_t reverse = count; reverse > 0; --reverse)
  {
    const std::size_t index = reverse - 1;
    const StorePresentation& reading = presentations[index];
    const StoreWidths& width = widths[index];
    const float blockWidth = StoreWidth(width, detail) * scale;
    const Rect block = {std::max(leftmost, right - blockWidth), secondRow.top, right, secondRow.bottom};
    if (index < 2)
    {
      m_layout.stores[index] = block;
    }
    else
    {
      m_layout.personnel = block;
    }
    const bool named = detail == StoreDetail::Full || detail == StoreDetail::NoLimit;
    const bool icon = detail != StoreDetail::ValueOnly && block.Width() > sign * 2.0f;
    const float textLeft = block.left + (icon ? width.sign * scale : 0.0f);
    const float textWidth = std::max(1.0f, block.right - textLeft);
    const float trackHeight = std::max(2.0f, _ui.Pixels(0.4));
    const float contentTop = secondRow.Center().y - (labelHeight * (named ? 1.0f : 0.0f) + valueHeight + rateHeight + trackHeight) * 0.5f;
    float y = contentTop;
    const bool critical = reading.condition == StoreStatus::Reserve &&
                          (index == 2 || (index == 0 ? _facts.pool.materials.amountTenths : _facts.pool.propellant.amountTenths) <= 0);
    const bool caution = reading.condition == StoreStatus::Full || reading.condition == StoreStatus::NearCapacity ||
                         (reading.condition == StoreStatus::Reserve && !critical);
    const Color statusColor = critical ? theme.warning : caution ? theme.needs : theme.operational;
    if (named)
    {
      _ui.LabelLine({textLeft, y, block.right, y + labelHeight}, names[index], label, theme.mutedText);
      y += labelHeight;
    }
    // The full unabridged numbers remain available by tap, touch or keyboard in the detail popover.
    const bool withCap = detail == StoreDetail::Full || detail == StoreDetail::NoName;
    if (withCap && width.amount + width.limit <= textWidth)
    {
      _ui.LabelLine({textLeft, y, textLeft + width.amount, y + valueHeight}, reading.amount, value, theme.text);
      _ui.LabelLine({textLeft + width.amount, y + valueHeight * 0.18f, block.right, y + valueHeight}, caps[index], limit, theme.mutedText);
    }
    else
    {
      _ui.LabelLine({textLeft, y, block.right, y + valueHeight}, reading.amount, value, theme.text);
    }
    y += valueHeight;
    _ui.LabelLine({textLeft, y, block.right, y + rateHeight}, rates[index], limit,
                  critical || caution                           ? statusColor
                  : reading.condition == StoreStatus::Depleting ? theme.needs
                                                                : theme.operational);
    y += rateHeight;
    const Rect track = {textLeft, y + 1.0f, block.right, y + 1.0f + trackHeight};
    draw.FillRect(track, theme.raised);
    draw.FillRect({track.left, track.top, track.left + track.Width() * reading.utilization, track.bottom},
                  critical || caution ? statusColor : theme.accent);
    if (icon)
    {
      const Point center = {block.left + sign * 0.5f, rowMiddle};
      if (index == 0)
      {
        DrawMaterialsSign(draw, center, sign, theme.accent);
      }
      else if (index == 1)
      {
        DrawPropellantSign(draw, center, sign, theme.accent);
      }
      else
      {
        _ui.DrawGlyph(NeuronClient::Glyph::Disc, {center.x - sign * 0.3f, center.y - sign * 0.5f, center.x + sign * 0.3f, center.y},
                      theme.accent);
        draw.StrokeRect({center.x - sign * 0.45f, center.y + sign * 0.12f, center.x + sign * 0.45f, center.y + sign * 0.5f}, theme.accent,
                        1.5f);
      }
    }
    const NeuronClient::WidgetId id = NeuronClient::MakeId("resource-details", index);
    if (_ui.Area(id, block))
    {
      _ui.OpenPopover(id);
    }
    if (_ui.PopoverOpen(id))
    {
      std::wstring explanation;
      if (index < 2)
      {
        const GoodReading& good = index == 0 ? _facts.pool.materials : _facts.pool.propellant;
        explanation =
          std::format(L"{} / {} stored\n{} available for orders\n{} protected reserve\nNet change: {}\n{}\n{}", reading.amount,
                      reading.capacity, UnitsText(reading.availableTenths), UnitsText(good.reserveTenths), reading.rate, reading.status,
                      _facts.pool.reportedAt.has_value()
                        ? L"Last report: " + ClockText(*_facts.pool.reportedAt, _facts.now, _facts.startSinceMonday) + L" · " +
                            DurationText(_facts.now - *_facts.pool.reportedAt) + L" old. Figures are not live."
                        : std::wstring(L"Live local stores. Net production is measured per simulation day."));
        explanation =
          (_facts.tab == SystemTab::SystemMap ? L"Home region stores.\n" : L"Selected outpost's region stores.\n") + explanation;
      }
      else
      {
        explanation =
          std::format(L"{} committed / {} housed\n{}\nCommitments include personnel required by queued facility levels.\nBuild a "
                      L"Habitat to increase housing.",
                      reading.amount, reading.capacity, reading.rate);
      }
      const float popoverWidth = std::max(1.0f, std::min(_ui.Pixels(85.0), _ui.Bounds().Width() - _ui.PopoverPaddingPixels() * 2.0f));
      const float headingHeight = _ui.Measure(names[index], tabText, popoverWidth).height;
      const float explanationHeight = _ui.Measure(explanation, _ui.Body(), popoverWidth).height;
      _ui.Popover(id, block, {popoverWidth, headingHeight + spacing * 0.5f + explanationHeight},
                  [&](NeuronClient::Ui& _inner, const Rect& _content)
                  {
                    _inner.Label({_content.left, _content.top, _content.right, _content.top + headingHeight}, names[index], tabText,
                                 theme.text);
                    _inner.Label({_content.left, _content.top + headingHeight + spacing * 0.5f, _content.right, _content.bottom},
                                 explanation, _inner.Body(), theme.text);
                  });
    }
    right = block.left - gap;
  }
  return result;
}

} // namespace GameApp
