#include "pch.h"

#include "TopBar.h"

#include "BaseArt.h"
#include "DesignTokens.h"
#include "SeatText.h"

#include <algorithm>
#include <array>
#include <cstddef>
#include <cstdint>
#include <cmath>
#include <format>
#include <optional>
#include <span>
#include <string>
#include <string_view>
#include <vector>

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
/// The gear is drawn in a box this wide where the bar has room, and never narrower than the least: on a phone it takes the
/// first row's end after the tabs, and its target is a full 9 mm about its middle, as every target is (Layout.h).
constexpr double GEAR_MOST_MILLIMETERS = 9.0;
constexpr double GEAR_LEAST_MILLIMETERS = 5.0;
/// The gear's menu (D439): its items are this wide, a full target tall each.
constexpr double GAME_MENU_WIDTH_MILLIMETERS = 40.0;

[[nodiscard]] TextStyle Styled(const NeuronClient::Ui& _ui, float _scale, NeuronClient::FontWeight _weight)
{
  TextStyle style = _ui.Body();
  style.emPixels *= _scale;
  style.weight = _weight;
  style.singleLine = true;
  return style;
}

/// The V and a small body crossing its rising stroke.
void DrawMark(NeuronClient::DrawList& _draw, const Rect& _box, Color _color)
{
  const float width = std::max(1.0f, _box.Width() * 0.095f);
  _draw.Line({_box.left, _box.top}, {_box.Center().x, _box.bottom}, width, _color);
  _draw.Line({_box.right, _box.top}, {_box.Center().x, _box.bottom}, width, _color);
  _draw.FillCircle({_box.right - _box.Width() * 0.12f, _box.top + _box.Height() * 0.24f}, width * 1.55f, _color);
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

/// The staff's sign: a head over shoulders, a person from the front.
void DrawStaffSign(NeuronClient::DrawList& _draw, Point _center, float _size, Color _color)
{
  _draw.FillCircle({_center.x, _center.y - _size * 0.2f}, _size * 0.18f, _color);
  _draw.Line({_center.x - _size * 0.28f, _center.y + _size * 0.38f}, {_center.x - _size * 0.18f, _center.y + _size * 0.12f}, 2.0f, _color);
  _draw.Line({_center.x - _size * 0.18f, _center.y + _size * 0.12f}, {_center.x + _size * 0.18f, _center.y + _size * 0.12f}, 2.0f, _color);
  _draw.Line({_center.x + _size * 0.18f, _center.y + _size * 0.12f}, {_center.x + _size * 0.28f, _center.y + _size * 0.38f}, 2.0f, _color);
}

/// The light in the tab shown, rising from its underline: bands, each a little fainter than the one under it (D459).
void LightTab(NeuronClient::DrawList& _draw, const Rect& _area, Color _color)
{
  constexpr int BANDS = 12;
  float top = _area.top;
  for (int band = 0; band < BANDS; ++band)
  {
    const float share = static_cast<float>(band + 1) / static_cast<float>(BANDS);
    const float bottom = std::round(_area.top + _area.Height() * share); // whole pixels, so that no two bands share one
    _draw.FillRect({_area.left, top, _area.right, bottom}, _color.WithAlpha(0.05f + 0.25f * share * share));
    top = bottom;
  }
}

/// The colour of a store's meter and of the word beside its rate.
[[nodiscard]] Color StateColor(const NeuronClient::Theme& _theme, StoreState _state) noexcept
{
  switch (_state)
  {
  case StoreState::Losing:
    return _theme.warning;
  case StoreState::NearFull:
  case StoreState::Draining:
    return _theme.needs;
  case StoreState::Filling:
    return _theme.positive;
  case StoreState::Steady:
    return _theme.mutedText;
  }
  return _theme.mutedText;
}

constexpr std::int64_t MILLISECONDS_PER_DAY = 86'400'000;
constexpr NeuronClient::WidgetId STORE_POPOVER = NeuronClient::MakeId("top-store-popover");
constexpr NeuronClient::WidgetId GAME_MENU = NeuronClient::MakeId("game-menu");

/// An amount on the top bar in whole units, rounded down: what is there to spend (D313). The rate and the detail keep
/// their tenths.
[[nodiscard]] std::wstring WholeUnitsText(std::int64_t _tenths)
{
  const std::int64_t whole = _tenths >= 0 ? _tenths / 10 : -((-_tenths + 9) / 10);
  return std::to_wstring(whole);
}

} // namespace

StoreState StoreStateOf(const GoodReading& _good) noexcept
{
  if (_good.ratePerDayTenths < 0)
  {
    return StoreState::Draining;
  }
  if (_good.ratePerDayTenths == 0)
  {
    return StoreState::Steady;
  }
  if (_good.limitTenths > 0 && _good.amountTenths >= _good.limitTenths)
  {
    return StoreState::Losing;
  }
  if (_good.limitTenths > 0 &&
      static_cast<float>(_good.amountTenths) >= NeuronClient::METER_NEAR_FULL_SHARE * static_cast<float>(_good.limitTenths))
  {
    return StoreState::NearFull;
  }
  return StoreState::Filling;
}

std::wstring StoreRateText(const GoodReading& _good)
{
  switch (StoreStateOf(_good))
  {
  case StoreState::Losing:
    return L"Full";
  case StoreState::Steady:
    return L"Steady";
  default:
    break;
  }
  return std::format(L"{}{}/day", _good.ratePerDayTenths >= 0 ? L"+" : L"-", UnitsText(std::abs(_good.ratePerDayTenths)));
}

std::optional<CommonLogic::SimDuration> TimeToLimit(const GoodReading& _good) noexcept
{
  std::int64_t remaining = 0;
  if (_good.ratePerDayTenths > 0 && _good.limitTenths > 0)
  {
    remaining = _good.limitTenths - _good.amountTenths;
  }
  else if (_good.ratePerDayTenths < 0)
  {
    remaining = _good.amountTenths;
  }
  const std::int64_t rate = std::abs(_good.ratePerDayTenths);
  if (remaining <= 0 || rate == 0)
  {
    return std::nullopt;
  }
  return CommonLogic::SimDuration::Milliseconds((remaining * MILLISECONDS_PER_DAY + rate - 1) / rate);
}

std::vector<std::wstring> StoreDetailLines(std::wstring_view _name, const GoodReading& _good)
{
  std::vector<std::wstring> lines;
  lines.push_back(std::format(L"{} of {} {} held.", UnitsText(_good.amountTenths), UnitsText(_good.limitTenths), _name));
  if (_good.ratePerDayTenths == 0)
  {
    lines.emplace_back(L"Neither made nor used just now.");
  }
  else
  {
    lines.push_back(std::format(L"{} {} a day, made less used.", _good.ratePerDayTenths > 0 ? L"Gains" : L"Loses",
                                UnitsText(std::abs(_good.ratePerDayTenths))));
  }
  const StoreState state = StoreStateOf(_good);
  if (state == StoreState::Losing)
  {
    lines.push_back(std::format(L"Full: what passes {} is lost. Spend it, or build a Depot.", UnitsText(_good.limitTenths)));
  }
  else if (const std::optional<CommonLogic::SimDuration> left = TimeToLimit(_good); left.has_value())
  {
    lines.push_back(std::format(L"{} in {} at this rate.", state == StoreState::Draining ? L"Empty" : L"Full", DurationText(*left)));
  }
  if (_good.reserveTenths > 0)
  {
    lines.push_back(std::format(L"{} is kept in reserve, and no build spends it.", UnitsText(_good.reserveTenths)));
  }
  return lines;
}

std::wstring StaffFreeText(const StaffReading& _staff)
{
  const std::int32_t free = _staff.housed - _staff.needed;
  if (free < 0)
  {
    return std::format(L"{} short", -free);
  }
  return free == 0 ? std::wstring(L"None free") : std::format(L"{} free", free);
}

float StoreWidth(const StoreWidths& _store, StoreDetail _detail) noexcept
{
  switch (_detail)
  {
  case StoreDetail::Rated:
    return _store.sign + std::max(_store.name + _store.rate, _store.amount + _store.limit);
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
  const bool rated = std::ranges::any_of(_stores, [](const StoreWidths& _store) { return _store.rate > 0.0f; });
  for (const StoreDetail detail : {StoreDetail::Rated, StoreDetail::Full, StoreDetail::NoLimit, StoreDetail::NoName, StoreDetail::Bare})
  {
    if (detail == StoreDetail::Rated && !rated)
    {
      continue;
    }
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
  return std::format(L"DAY {}", RunDay(_now, _startSinceMonday));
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

  draw.FillRect(_bar, theme.bar);
  draw.FillRect({_bar.left, _bar.bottom - 1.0f, _bar.right, _bar.bottom}, theme.mutedText.WithAlpha(0.22f));

  const Rect firstRow = {_bar.left + spacing, _bar.top, _bar.right - spacing,
                         m_layout.twoRows ? _bar.top + _bar.Height() * 0.5f : _bar.bottom};
  const Rect secondRow = m_layout.twoRows ? Rect{_bar.left + spacing, firstRow.bottom, _bar.right - spacing, _bar.bottom} : firstRow;

  // The mark and the game's name; on a phone the name gives way to the tabs.
  TextStyle name = Styled(_ui, 1.15f, NeuronClient::FontWeight::Regular);
  name.trackingEms = NeuronClient::NAME_TRACKING_EMS;
  const float markSize = _ui.Body().emPixels * 1.125f;
  const float middle = firstRow.Center().y;
  DrawMark(draw, {firstRow.left, middle - markSize * 0.5f, firstRow.left + markSize, middle + markSize * 0.5f}, theme.champagne);
  float x = firstRow.left + markSize + spacing;
  const bool roomForName = _ui.Class() != NeuronClient::SizeClass::OneColumn;
  if (roomForName)
  {
    const float width = _ui.Measure(L"VECTOR:ZERO", name, _bar.Width()).width + 2.0f;
    const float height = _ui.Measure(L"VECTOR:ZERO", name, _bar.Width()).height;
    _ui.LabelLine({x, middle - height * 0.5f, x + width, middle + height * 0.5f}, L"VECTOR:ZERO", name, theme.text);
    x += width + spacing * 2.0f;
  }

  // The tabs: the one shown is underlined in steel and its words are bright (D175). On two rows the gear keeps its least
  // room at the first row's end.
  const float tabsRight = _facts.gear && m_layout.twoRows ? firstRow.right - _ui.Pixels(GEAR_LEAST_MILLIMETERS) : firstRow.right;
  TextStyle tabText = Styled(_ui, roomForName ? 0.85f : 1.0f, NeuronClient::FontWeight::Bold);
  tabText.trackingEms = roomForName ? NeuronClient::HEADING_TRACKING_EMS : 0.0f;
  const std::array<std::wstring_view, 2> words =
    roomForName ? std::array<std::wstring_view, 2>{L"OUTPOST", L"SYSTEM MAP"} : std::array<std::wstring_view, 2>{L"Outpost", L"System map"};
  for (std::size_t index = 0; index < words.size(); ++index)
  {
    const auto tab = static_cast<SystemTab>(index);
    const float icon = tabText.emPixels;
    const float wordWidth = _ui.Measure(words[index], tabText, _bar.Width()).width + 2.0f;
    const float width = std::max(_ui.Pixels(TAB_WIDTH_MILLIMETERS) * (roomForName ? 1.0f : 0.8f), icon + spacing * 2.5f + wordWidth);
    const Rect area = {x, firstRow.top, std::min(x + width, tabsRight), firstRow.bottom};
    (tab == SystemTab::Outpost ? m_layout.outpostTab : m_layout.mapTab) = area;
    const bool shown = _facts.tab == tab;
    if (shown)
    {
      LightTab(draw, area, theme.accent);
      _ui.Underline(NeuronClient::MakeId("top-underline"), {area.left, area.bottom - _ui.Pixels(0.45), area.right, area.bottom});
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
    if (_ui.Area(NeuronClient::MakeId("top-tab", index), area))
    {
      if (shown)
      {
        result.shownAgain = true;
      }
      else
      {
        result.chosen = tab;
      }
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
      else
      {
        result.shownAgain = true;
      }
    }
  }

  // The gear (D332): at the first row's end on two rows, in what the tabs leave; on one row at its end, beyond the time.
  float right = secondRow.right;
  if (_facts.gear)
  {
    const float most = _ui.Pixels(GEAR_MOST_MILLIMETERS);
    const float width = m_layout.twoRows ? std::clamp(firstRow.right - x, _ui.Pixels(GEAR_LEAST_MILLIMETERS), most) : most;
    const Rect box = {firstRow.right - width, firstRow.top, firstRow.right, firstRow.bottom};
    m_layout.gear = box;
    const bool lit = _facts.settingsOpen || _ui.PopoverOpen(GAME_MENU);
    if (lit)
    {
      LightTab(draw, box, theme.accent);
      _ui.Underline(NeuronClient::MakeId("top-gear-underline"), {box.left, box.bottom - _ui.Pixels(0.45), box.right, box.bottom});
    }
    const float glyph = std::min(width, target) * 0.6f;
    const NeuronClient::Point gearCenter = box.Center();
    _ui.DrawGlyph(NeuronClient::Glyph::Gear,
                  {gearCenter.x - glyph * 0.5f, gearCenter.y - glyph * 0.5f, gearCenter.x + glyph * 0.5f, gearCenter.y + glyph * 0.5f},
                  lit ? theme.text : theme.mutedText);
    if (_ui.Area(TOP_BAR_GEAR, box))
    {
      // The gear closes the Settings page it led to, and opens the menu otherwise.
      if (_facts.settingsOpen)
      {
        result.settings = true;
      }
      else
      {
        _ui.OpenPopover(GAME_MENU);
      }
    }
    // The game's menu (D439): Settings, and Quit game apart from it.
    const float rowStep = target + spacing * 0.5f;
    _ui.Popover(GAME_MENU, box, {_ui.Pixels(GAME_MENU_WIDTH_MILLIMETERS), rowStep + target},
                [&result, target, rowStep](NeuronClient::Ui& _inner, const Rect& _content)
                {
                  const Rect first = {_content.left, _content.top, _content.right, _content.top + target};
                  if (_inner.Button(GAME_MENU_SETTINGS, first, L"Settings", NeuronClient::Emphasis::Quiet))
                  {
                    result.settings = true;
                    _inner.ClosePopover();
                  }
                  const Rect second = {first.left, first.top + rowStep, first.right, first.bottom + rowStep};
                  if (_inner.Button(GAME_MENU_QUIT, second, L"Quit game", NeuronClient::Emphasis::Quiet))
                  {
                    result.quit = true;
                    _inner.ClosePopover();
                  }
                });
    if (!m_layout.twoRows)
    {
      right = box.left - spacing;
    }
  }

  // From the right: the day and the time, then the stores.
  const TextStyle label = Styled(_ui, 0.7f, NeuronClient::FontWeight::Bold);
  const TextStyle value = Styled(_ui, 1.15f, NeuronClient::FontWeight::Bold);
  const TextStyle limit = Styled(_ui, 0.75f, NeuronClient::FontWeight::Regular);
  const float rowMiddle = secondRow.Center().y;
  const float labelHeight = _ui.Measure(L"0", label, _bar.Width()).height;
  const float valueHeight = _ui.Measure(L"0", value, _bar.Width()).height;
  const float meterHeight = std::max(2.0f, _ui.Pixels(NeuronClient::METER_HEIGHT_MILLIMETERS));
  const float top = rowMiddle - (labelHeight + valueHeight + 2.0f * meterHeight) * 0.5f;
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
  right -= stacked(right, RunDayText(_facts.now, _facts.startSinceMonday), ClockTimeText(_facts.now, _facts.startSinceMonday), theme.text);
  right -= spacing * 1.5f;
  draw.FillRect({right, top, right + 1.0f, top + labelHeight + valueHeight}, theme.mutedText.WithAlpha(0.3f));
  right -= spacing * 1.5f;

  // Each store: its sign, its word with its rate beside it, its amount over its limit, and under them a
  // meter of the amount against the limit (D21, D45, ADR-047). Then the staff of the outpost (D98),
  // where it fits beside the stores: a store never leaves the bar (D201), the staff may.
  struct Store
  {
    std::wstring_view name;
    std::wstring amount;
    std::wstring limit;
    std::wstring rate;
    Color rateColor;
    float share = 0.0f;
    Color meterColor;
    std::int64_t figure = 0; // what a change of lights the amount
    int sign = 0;            // 0 materials, 1 propellant, 2 staff
    std::vector<std::wstring> details;
  };
  const auto storeOf = [&](std::wstring_view _name, const GoodReading& _good, int _sign)
  {
    const StoreState state = StoreStateOf(_good);
    Store store{_name,
                WholeUnitsText(_good.amountTenths),
                L" / " + WholeUnitsText(_good.limitTenths),
                StoreRateText(_good),
                StateColor(theme, state),
                _good.limitTenths > 0 ? static_cast<float>(_good.amountTenths) / static_cast<float>(_good.limitTenths) : 0.0f,
                state == StoreState::Losing || state == StoreState::NearFull ? StateColor(theme, state) : theme.accent,
                _good.amountTenths,
                _sign,
                StoreDetailLines(_sign == 0 ? L"materials" : L"propellant", _good)};
    return store;
  };
  // Drawn from the right: the staff by the clock, then the propellant, then the materials.
  std::vector<Store> stores;
  if (_facts.staff.has_value())
  {
    const StaffReading& staff = *_facts.staff;
    const std::int32_t free = staff.housed - staff.needed;
    const Color color = free < 0 ? theme.warning : free == 0 ? theme.needs : theme.positive;
    stores.push_back({L"STAFF",
                      std::to_wstring(staff.needed),
                      L" / " + std::to_wstring(staff.housed),
                      StaffFreeText(staff),
                      color,
                      staff.housed > 0 ? static_cast<float>(staff.needed) / static_cast<float>(staff.housed) : 0.0f,
                      free <= 0 ? color : theme.accent,
                      staff.needed,
                      2,
                      {std::format(L"{} of {} staff assigned, once the queue is done.", staff.needed, staff.housed),
                       free < 0   ? std::format(L"{} more than Command and Habitat house: build a Habitat.", -free)
                       : free > 0 ? std::format(L"{} free for the next module.", free)
                                  : std::wstring(L"None free: the next staffed module needs a Habitat."),
                       std::wstring(L"Staff is a limit, not a good: it is never spent, shipped or lost.")}});
  }
  stores.push_back(storeOf(L"PROPELLANT", _facts.pool.propellant, 1));
  stores.push_back(storeOf(L"MATERIALS", _facts.pool.materials, 0));
  const float leftmost = m_layout.twoRows ? secondRow.left : x + spacing;
  const float sign = valueHeight * 0.8f;
  const TextStyle rateStyle = Styled(_ui, 0.7f, NeuronClient::FontWeight::Bold);
  std::vector<StoreWidths> widths;
  widths.reserve(stores.size());
  for (const Store& store : stores)
  {
    widths.push_back({_ui.Measure(store.name, label, _bar.Width()).width + 2.0f,
                      _ui.Measure(store.amount, value, _bar.Width()).width + 1.0f,
                      _ui.Measure(store.limit, limit, _bar.Width()).width + 1.0f, sign + spacing,
                      _ui.Measure(store.rate, rateStyle, _bar.Width()).width + spacing});
  }
  StoreDetail detail = FitStores(right - leftmost, widths, spacing * 1.5f);
  if (_facts.staff.has_value() && detail >= StoreDetail::NoName)
  {
    // The staff gives way before a store loses its word.
    stores.erase(stores.begin());
    widths.erase(widths.begin());
    detail = FitStores(right - leftmost, widths, spacing * 1.5f);
  }
  m_layout.storeDetail = detail;
  // Equal meter lengths where all the labels and rates fit. A compact bar keeps its measured widths.
  float column = 0.0f;
  for (const StoreWidths& width : widths)
  {
    column = std::max(column, StoreWidth(width, detail));
  }
  const bool equal = detail == StoreDetail::Rated && (column + spacing * 1.5f) * static_cast<float>(stores.size()) <= right - leftmost;
  const float blockTop = top;
  std::vector<Rect> blocks(stores.size());
  for (std::size_t index = 0; index < stores.size(); ++index)
  {
    const Store& store = stores[index];
    const StoreWidths& width = widths[index];
    const float text = (equal ? column : StoreWidth(width, detail)) - (detail == StoreDetail::ValueOnly ? 0.0f : width.sign);
    const float left = right - text;
    // Without its word the amount sits in the middle of the row, over its meter.
    const bool named = detail <= StoreDetail::NoLimit;
    const float valueTop = named ? blockTop + labelHeight : rowMiddle - (valueHeight + 2.0f * meterHeight) * 0.5f;
    if (named)
    {
      _ui.LabelLine({left, blockTop, right, blockTop + labelHeight}, store.name, label, theme.mutedText);
      if (detail == StoreDetail::Rated)
      {
        TextStyle trailing = rateStyle;
        trailing.align = NeuronClient::TextAlign::Trailing;
        _ui.LabelLine({left + width.name, blockTop, right, blockTop + labelHeight}, store.rate, trailing, store.rateColor);
      }
    }

    // A figure that changed is lit for a moment, then eases back (ADR-047).
    const auto slot = static_cast<std::size_t>(store.sign);
    if (_facts.wallSeconds.has_value())
    {
      if (m_lastAmounts[slot] >= 0 && m_lastAmounts[slot] != store.figure)
      {
        m_changedAt[slot] = *_facts.wallSeconds;
      }
      const double since = *_facts.wallSeconds - m_changedAt[slot];
      if (since >= 0.0 && since < NeuronClient::MOTION_CHANGE_FLASH_SECONDS)
      {
        const auto remaining = static_cast<float>(1.0 - since / NeuronClient::MOTION_CHANGE_FLASH_SECONDS);
        const float fade = remaining * remaining * (3.0f - 2.0f * remaining);
        draw.FillRect({left - 2.0f, valueTop, left + width.amount + 2.0f, valueTop + valueHeight}, store.rateColor.WithAlpha(0.22f * fade),
                      _ui.Pixels(NeuronClient::CORNER_MILLIMETERS));
        m_layout.flashing = true;
      }
    }
    if (_ui.ReducedMotion())
    {
      m_changedAt[slot] = -1.0e9;
    }
    m_lastAmounts[slot] = store.figure;

    _ui.LabelLine({left, valueTop, left + width.amount, valueTop + valueHeight}, store.amount, value, theme.text);
    if (detail == StoreDetail::Rated || detail == StoreDetail::Full || detail == StoreDetail::NoName)
    {
      _ui.LabelLine({left + width.amount, valueTop + valueHeight * 0.25f, right, valueTop + valueHeight}, store.limit, limit,
                    theme.mutedText);
    }
    const float meterTop = valueTop + valueHeight + meterHeight * 0.5f;
    _ui.Meter({left, meterTop, right, meterTop + meterHeight}, store.share, store.meterColor);
    blocks[index] = {left, blockTop, right, blockTop + labelHeight + valueHeight + 2.0f * meterHeight};
    right = left;
    if (detail != StoreDetail::ValueOnly)
    {
      const Point center = {left - spacing * 0.5f - sign * 0.5f, rowMiddle};
      if (store.sign == 0)
      {
        DrawMaterialsSign(draw, center, sign, theme.accent);
      }
      else if (store.sign == 1)
      {
        DrawPropellantSign(draw, center, sign, theme.accent);
      }
      else
      {
        DrawStaffSign(draw, center, sign, theme.accent);
      }
      right -= width.sign;
      blocks[index].left = right;
    }
    right -= spacing * 1.5f;
  }

  // A tap on a store says what is behind its figures; nothing on the bar depends on it (ADR-047).
  const TextStyle detailText = _ui.Body();
  const float popoverWidth = std::min(_ui.Pixels(62.0), _bar.Width() - 2.0f * spacing);
  for (std::size_t index = 0; index < stores.size(); ++index)
  {
    const Store& store = stores[index];
    const NeuronClient::WidgetId id = NeuronClient::ChildId(STORE_POPOVER, static_cast<std::uint64_t>(store.sign));
    if (_ui.Area(NeuronClient::ChildId(NeuronClient::MakeId("top-store"), static_cast<std::uint64_t>(store.sign)), blocks[index]))
    {
      _ui.OpenPopover(id);
    }
    if (_ui.PopoverOpen(id))
    {
      float height = _ui.Measure(store.name, label, popoverWidth).height * 1.3f;
      for (const std::wstring& line : store.details)
      {
        height += _ui.Measure(line, detailText, popoverWidth).height + spacing * 0.3f;
      }
      _ui.Popover(id, blocks[index], {popoverWidth, height},
                  [&store, &label, &detailText, spacing](NeuronClient::Ui& _inner, const Rect& _content)
                  {
                    float y = _content.top;
                    _inner.LabelLine({_content.left, y, _content.right, y + _inner.Measure(store.name, label, _content.Width()).height},
                                     store.name, label, store.rateColor);
                    y += _inner.Measure(store.name, label, _content.Width()).height * 1.3f;
                    for (const std::wstring& line : store.details)
                    {
                      y += _inner.Label({_content.left, y, _content.right, _content.bottom}, line, detailText, _inner.Colors().text) +
                           spacing * 0.3f;
                    }
                  });
    }
  }
  // The layout lists the stores materials first, and the staff apart.
  for (std::size_t index = stores.size(); index-- > 0;)
  {
    if (stores[index].sign == 2)
    {
      m_layout.staff = blocks[index];
    }
    else
    {
      m_layout.stores.push_back(blocks[index]);
    }
  }
  return result;
}

} // namespace GameApp
