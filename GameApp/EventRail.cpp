#include "pch.h"

#include "EventRail.h"

#include "SeatText.h"
#include "OutpostCues.h"

#include <algorithm>
#include <cstddef>
#include <cstdint>
#include <cwctype>
#include <format>
#include <limits>
#include <optional>
#include <ranges>
#include <string>
#include <vector>

namespace GameApp
{

namespace
{

using CommonLogic::SimTime;
using NeuronClient::Color;
using NeuronClient::Rect;
using NeuronClient::TextStyle;

constexpr double CARD_PADDING_MILLIMETERS = NeuronClient::DesignTokens::PANEL_PADDING_MILLIMETERS;
constexpr double CARD_BAR_MILLIMETERS = 0.9;
constexpr double CARD_GAP_MILLIMETERS = NeuronClient::DesignTokens::COMPACT_GAP_MILLIMETERS;
constexpr double STRIP_CARD_WIDTH_MILLIMETERS = 58.0;
constexpr double COLUMN_WIDTH_MILLIMETERS = 82.0;
constexpr float COLUMN_SHARE_OF_SCREEN = 0.25f;
constexpr double STRIP_CARD_HEIGHT_MILLIMETERS = 30.0;
constexpr float SWIPE_MILLIMETERS = 8.0f;
constexpr SimTime NEVER = SimTime::Milliseconds(std::numeric_limits<std::int64_t>::max());
constexpr SimTime LONG_AGO = SimTime::Milliseconds(std::numeric_limits<std::int64_t>::min());

[[nodiscard]] std::wstring_view HeadingName(RailHeading _heading) noexcept
{
  switch (_heading)
  {
  case RailHeading::NeedsYou:
    return L"REQUIRES ATTENTION";
  case RailHeading::News:
    return L"INTELLIGENCE & LOG";
  case RailHeading::InFlight:
    return L"ACTIVE OPERATIONS";
  case RailHeading::ComingUp:
    return L"UPCOMING OPERATIONS";
  case RailHeading::NextNews:
    return L"NEXT NEWS";
  case RailHeading::Hint:
    return L"GUIDANCE";
  }
  return L"";
}

/// The shape and colour of a section: amber with a diamond for what needs the player (Interface.md 4),
/// the accent with a ring for news, motion with an arrow for what is under way, muted with a clock
/// for what is due.
[[nodiscard]] NeuronClient::Glyph GlyphOf(RailHeading _heading) noexcept
{
  switch (_heading)
  {
  case RailHeading::NeedsYou:
    return NeuronClient::Glyph::Diamond;
  case RailHeading::News:
    return NeuronClient::Glyph::Ring;
  case RailHeading::InFlight:
    return NeuronClient::Glyph::Arrow;
  case RailHeading::ComingUp:
  case RailHeading::NextNews:
    return NeuronClient::Glyph::Clock;
  case RailHeading::Hint:
    return NeuronClient::Glyph::Ring;
  }
  return NeuronClient::Glyph::None;
}

[[nodiscard]] Color ColorOf(const NeuronClient::Theme& _theme, RailHeading _heading) noexcept
{
  switch (_heading)
  {
  case RailHeading::NeedsYou:
    return _theme.needs;
  case RailHeading::News:
    return _theme.accent;
  case RailHeading::InFlight:
    return _theme.motion;
  case RailHeading::ComingUp:
  case RailHeading::NextNews:
    return _theme.mutedText;
  case RailHeading::Hint:
    return _theme.standing;
  }
  return _theme.text;
}

[[nodiscard]] TextStyle Small(const NeuronClient::Ui& _ui, NeuronClient::FontWeight _weight)
{
  // Never smaller than body text (MvpPlan 3.9): what is small here is only set apart by weight and case.
  TextStyle style = _ui.Body();
  style.weight = _weight;
  style.singleLine = true;
  return style;
}

/// "Seen 4 min ago", for a fact whose light left somewhere else at _lightLeft.
[[nodiscard]] std::wstring AgeText(SimTime _lightLeft, SimTime _now)
{
  const CommonLogic::SimDuration age = _now >= _lightLeft ? _now - _lightLeft : CommonLogic::SimDuration{};
  return std::format(L"Seen {} ago", DurationText(age));
}

[[nodiscard]] RailCard CardOf(const RailItem& _item, SimTime _now, CommonLogic::SimDuration _startSinceMonday)
{
  RailCard card;
  card.title = _item.title;
  card.detail = _item.detail;
  card.jump = _item.jump;
  card.at = _item.section == RailSection::Decision ? _item.decideBy : _item.at;
  card.progress = _item.progress;
  if (_item.lightLeft.has_value())
  {
    card.age = AgeText(*_item.lightLeft, _now);
  }
  switch (_item.section)
  {
  case RailSection::Decision:
    card.heading = RailHeading::NeedsYou;
    card.tag = _item.decideBy.has_value() ? L"Decide" : L"Your choice";
    card.when = _item.decideBy.has_value() ? (_item.expires ? L"Expires " : (_item.changeBy ? L"Change by " : L"Decide by ")) +
                                               DayClockText(*_item.decideBy, _startSinceMonday)
                                           : std::wstring(L"No deadline");
    break;
  case RailSection::News:
    card.heading = RailHeading::News;
    card.tag = L"News";
    card.when = _item.at.has_value() ? ClockText(*_item.at, _now, _startSinceMonday) : std::wstring{};
    break;
  case RailSection::InFlight:
    card.heading = RailHeading::InFlight;
    card.tag = L"In flight";
    card.when = _item.at.has_value()
                  ? (*_item.at > _now ? std::format(L"{} left", DurationText(*_item.at - _now)) : std::wstring(L"Awaiting report"))
                  : std::wstring{};
    break;
  case RailSection::ComingUp:
    card.heading = RailHeading::ComingUp;
    card.tag = L"Coming up";
    card.when = _item.at.has_value() ? L"Due " + ClockText(*_item.at, _now, _startSinceMonday) : std::wstring{};
    break;
  case RailSection::Hint:
    card.heading = RailHeading::Hint;
    card.tag = L"Hint";
    break;
  }
  return card;
}

/// The width a card's text has: the card less its bar, its padding, its shape and, when it jumps,
/// its chevron.
[[nodiscard]] float TextWidthOf(const NeuronClient::Ui& _ui, const RailCard& _card, float _cardWidthPixels)
{
  const float padding = _ui.Pixels(CARD_PADDING_MILLIMETERS);
  const float glyph = _ui.Body().emPixels;
  const float chevron = _card.jump.kind != RailJump::Kind::None ? glyph : 0.0f;
  return std::max(1.0f, _cardWidthPixels - _ui.Pixels(CARD_BAR_MILLIMETERS) - 2.0f * padding - glyph * 1.6f - chevron);
}

/// How many lines the time and the age take: one when they fit side by side, two when they do not.
[[nodiscard]] int TimeLinesOf(const NeuronClient::Ui& _ui, const RailCard& _card, float _textWidthPixels, const TextStyle& _bold,
                              const TextStyle& _regular)
{
  if (_card.when.empty() && _card.age.empty())
  {
    return 0;
  }
  if (_card.when.empty() || _card.age.empty())
  {
    return 1;
  }
  const float gap = _ui.Measure(L"0", _bold, _textWidthPixels).height * 0.8f;
  const float both =
    _ui.Measure(_card.when, _bold, _textWidthPixels).width + gap + _ui.Measure(_card.age, _regular, _textWidthPixels).width;
  return both <= _textWidthPixels ? 1 : 2;
}

/// Stable across countdown changes and paging; the exact reported moment distinguishes equal titles.
[[nodiscard]] std::uint64_t IdentityOf(const RailCard& _card) noexcept
{
  std::uint64_t hash = 14695981039346656037ULL;
  const auto add = [&hash](std::uint64_t _value) { hash = (hash ^ _value) * 1099511628211ULL; };
  for (const wchar_t character : _card.title)
  {
    add(static_cast<std::uint32_t>(character));
  }
  add(static_cast<std::uint8_t>(_card.heading));
  add(static_cast<std::uint64_t>(_card.at.value_or(SimTime{}).InMilliseconds()));
  add(static_cast<std::uint8_t>(_card.jump.kind));
  add(_card.jump.index);
  add(_card.jump.body.has_value() ? static_cast<std::uint64_t>(_card.jump.body->index) + 1 : 0);
  return hash;
}

[[nodiscard]] bool SameEvent(const RailCard& _a, const RailCard& _b) noexcept
{
  return _a.heading == _b.heading && _a.title == _b.title && _a.detail == _b.detail && _a.at == _b.at && _a.jump == _b.jump &&
         _a.age == _b.age && _a.when == _b.when;
}

[[nodiscard]] std::wstring SummaryOf(const std::vector<RailCard>& _cards)
{
  const auto count = [&_cards](RailHeading _heading) { return std::ranges::count(_cards, _heading, &RailCard::heading); };
  const auto attention = count(RailHeading::NeedsYou);
  const auto active = count(RailHeading::InFlight);
  const auto queued = count(RailHeading::ComingUp);
  if (attention == 0 && active == 0 && queued == 0)
  {
    return L"No pending operations";
  }
  return std::format(L"{} attention · {} active · {} queued", attention, active, queued);
}

[[nodiscard]] std::wstring NextNewsOf(const std::vector<RailCard>& _cards, SimTime _now, CommonLogic::SimDuration _start)
{
  std::optional<SimTime> next;
  for (const RailCard& card : _cards)
  {
    if ((card.heading == RailHeading::InFlight || card.heading == RailHeading::ComingUp) && card.at.has_value() && *card.at > _now &&
        (!next.has_value() || *card.at < *next))
    {
      next = card.at;
    }
  }
  return next.has_value() ? L"Next news " + ClockText(*next, _now, _start) : std::wstring{};
}

} // namespace

std::vector<RailItem> OperationRailItems(const BaseSnapshot& _base)
{
  std::vector<RailItem> items;
  items.reserve(_base.queue.size() + _base.research.size() + _base.shipQueue.size());
  const auto siteOf = [&_base](ModuleKind _kind) -> std::optional<std::uint32_t>
  {
    for (std::uint32_t site = 0; site < _base.sites.size(); ++site)
    {
      if (_base.sites[site].kind == _kind)
      {
        return site;
      }
    }
    return std::nullopt;
  };
  const auto itemFor = [&_base](std::wstring _title, std::wstring _detail, SimTime _finishes, bool _active, RailJump _jump)
  {
    RailItem item;
    item.section = _active ? RailSection::InFlight : RailSection::ComingUp;
    item.title = std::move(_title);
    item.detail = std::move(_detail);
    item.at = _finishes;
    item.lightLeft = _base.pool.reportedAt;
    item.jump = _jump;
    return item;
  };
  for (const BaseQueueEntry& entry : _base.queue)
  {
    RailItem item =
      itemFor(ModuleLevelName(entry.kind, entry.level), entry.UnderWay() ? L"Construction in progress" : L"Waiting for construction crew",
              entry.finishes, entry.UnderWay(), {RailJump::Kind::Site, entry.site, {}});
    if (entry.UnderWay())
    {
      item.progress = ProgressOf(entry, _base.now);
    }
    items.push_back(std::move(item));
  }
  const std::optional<std::uint32_t> lab = siteOf(ModuleKind::Lab);
  for (const BaseResearchEntry& entry : _base.research)
  {
    const RailJump jump = lab.has_value() ? RailJump{RailJump::Kind::Site, *lab, {}} : RailJump{};
    RailItem item = itemFor(L"Research: " + ResearchLabel(entry.item), entry.UnderWay() ? L"Research in progress" : L"Waiting in Lab",
                            entry.finishes, entry.UnderWay(), jump);
    if (entry.UnderWay())
    {
      item.progress = ProgressOf(entry, _base.now);
    }
    items.push_back(std::move(item));
  }
  const std::optional<std::uint32_t> shipyard = siteOf(ModuleKind::Shipyard);
  for (const BaseShipQueueEntry& entry : _base.shipQueue)
  {
    const RailJump jump = shipyard.has_value() ? RailJump{RailJump::Kind::Site, *shipyard, {}} : RailJump{};
    // The ship report has a finish but no start/duration. Do not invent a completion percentage.
    items.push_back(itemFor(L"Build: " + ShipLabel(entry.kind), entry.UnderWay() ? L"Building in Shipyard" : L"Waiting in Shipyard",
                            entry.finishes, entry.UnderWay(), jump));
  }
  return items;
}

std::vector<RailItem> ResearchRailItems(const BaseSnapshot& _base)
{
  BaseSnapshot research;
  research.now = _base.now;
  research.pool.reportedAt = _base.pool.reportedAt;
  research.research = _base.research;
  research.sites = _base.sites;
  return OperationRailItems(research);
}

std::vector<RailCard> RailCards(const BaseSnapshot& _base, std::size_t _newsShown)
{
  const SimTime now = _base.now;
  std::vector<RailCard> cards;
  cards.reserve(_base.rail.size() + _base.queue.size() + _base.research.size() + _base.shipQueue.size() + 2);
  const auto append = [&cards](RailCard _card)
  {
    if (!std::ranges::any_of(cards, [&_card](const RailCard& _held) { return SameEvent(_held, _card); }))
    {
      cards.push_back(std::move(_card));
    }
  };
  for (const RailItem& item : _base.rail)
  {
    append(CardOf(item, now, _base.startSinceMonday));
  }
  const auto storeFull = [&](const GoodReading& _good, std::wstring_view _name)
  {
    if (_good.limitTenths <= 0 || _good.amountTenths < _good.limitTenths || _good.ratePerDayTenths <= 0)
    {
      return;
    }
    RailCard card;
    card.heading = RailHeading::NeedsYou;
    card.tag = L"Store full";
    card.title = std::format(L"{} store full", Capitalized(std::wstring(_name)));
    card.detail = std::format(L"What passes {} is lost. Spend it, or build a Depot.", UnitsText(_good.limitTenths));
    card.loss = true;
    // Capacity warnings lead to the existing Depot, or a free site where its offer can be inspected.
    for (std::uint32_t site = 0; site < _base.sites.size(); ++site)
    {
      if (_base.sites[site].kind == ModuleKind::Depot)
      {
        card.jump = {RailJump::Kind::Site, site, {}};
        break;
      }
      if (!_base.sites[site].kind.has_value() && _base.QueuedOn(site) == nullptr && card.jump.kind == RailJump::Kind::None)
      {
        card.jump = {RailJump::Kind::Site, site, {}};
      }
    }
    if (_base.pool.reportedAt.has_value())
    {
      card.age = AgeText(*_base.pool.reportedAt, now);
    }
    append(std::move(card));
  };
  storeFull(_base.pool.materials, L"materials");
  storeFull(_base.pool.propellant, L"propellant");

  const auto storeDepleted = [&](const GoodReading& _good, std::wstring_view _name, ModuleKind _production)
  {
    if (_good.amountTenths > 0 || _good.ratePerDayTenths >= 0)
    {
      return;
    }
    RailCard card;
    card.heading = RailHeading::NeedsYou;
    card.tag = L"Store depleted";
    card.title = std::format(L"{} depleted", Capitalized(std::wstring(_name)));
    card.detail = std::format(L"No stock available. Net change: {}/day. Inspect production and orders.", UnitsText(_good.ratePerDayTenths));
    card.loss = true;
    card.critical = true;
    for (std::uint32_t site = 0; site < _base.sites.size(); ++site)
    {
      if (_base.sites[site].kind == _production)
      {
        card.jump = {RailJump::Kind::Site, site, {}};
        break;
      }
      if (!_base.sites[site].kind.has_value() && _base.QueuedOn(site) == nullptr && card.jump.kind == RailJump::Kind::None)
      {
        card.jump = {RailJump::Kind::Site, site, {}};
      }
    }
    if (_base.pool.reportedAt.has_value())
    {
      card.age = AgeText(*_base.pool.reportedAt, now);
    }
    append(std::move(card));
  };
  storeDepleted(_base.pool.materials, L"materials", ModuleKind::Mine);
  storeDepleted(_base.pool.propellant, L"propellant", ModuleKind::IceWorks);

  for (const RailItem& item : OperationRailItems(_base))
  {
    append(CardOf(item, now, _base.startSinceMonday));
  }

  const auto rank = [](RailHeading _heading)
  {
    switch (_heading)
    {
    case RailHeading::NeedsYou:
      return 0;
    case RailHeading::InFlight:
      return 1;
    case RailHeading::ComingUp:
      return 2;
    case RailHeading::Hint:
      return 3;
    case RailHeading::News:
      return 4;
    case RailHeading::NextNews:
      return 5;
    }
    return 5;
  };
  std::ranges::stable_sort(cards,
                           [&](const RailCard& _a, const RailCard& _b)
                           {
                             if (_a.heading != _b.heading)
                             {
                               return rank(_a.heading) < rank(_b.heading);
                             }
                             if (_a.critical != _b.critical)
                             {
                               return _a.critical;
                             }
                             if (_a.heading == RailHeading::News)
                             {
                               return _a.at.value_or(LONG_AGO) > _b.at.value_or(LONG_AGO);
                             }
                             // Decisions keep their exact deadline. Warnings have no clock and follow decisions with one.
                             return _a.at.value_or(NEVER) < _b.at.value_or(NEVER);
                           });
  std::size_t news = 0;
  std::erase_if(cards, [&news, _newsShown](const RailCard& _card) { return _card.heading == RailHeading::News && news++ >= _newsShown; });
  return cards;
}

void EventRail::Prepare(const BaseSnapshot& _base)
{
  m_cards = RailCards(_base);
  m_prepared = true;
  std::vector<std::uint64_t> attention;
  for (const RailCard& card : m_cards)
  {
    if (card.heading == RailHeading::NeedsYou)
    {
      const std::uint64_t identity = IdentityOf(card);
      if (std::ranges::find(m_attention, identity) == m_attention.end())
      {
        // A new decision is revealed once. Its changing countdown does not repeatedly reopen the panel.
        m_first = 0;
        m_collapsed = false;
      }
      attention.push_back(identity);
    }
  }
  m_attention = std::move(attention);
}

float EventRail::HeaderHeight(const NeuronClient::Ui& _ui) noexcept
{
  return _ui.TargetPixels() + _ui.SpacingPixels();
}

float EventRail::Height(const NeuronClient::Ui& _ui, const BaseSnapshot& _base, RailForm _form, float _widthPixels,
                        float _availableHeightPixels) const
{
  const float header = HeaderHeight(_ui);
  if (m_collapsed)
  {
    return std::min(header, _availableHeightPixels);
  }
  if (_form == RailForm::Strip)
  {
    return std::min(StripHeight(_ui), _availableHeightPixels);
  }
  const float side = _ui.SpacingPixels();
  const float gap = _ui.Pixels(CARD_GAP_MILLIMETERS);
  float height = header + side;
  const std::vector<RailCard> fallback = m_prepared ? std::vector<RailCard>{} : RailCards(_base);
  const std::vector<RailCard>& cards = m_prepared ? m_cards : fallback;
  for (const RailCard& card : cards)
  {
    height += CardHeight(_ui, card, std::max(1.0f, _widthPixels - side * 2.0f)) + gap;
  }
  // Reserve paging/next-news footer only while expanded. It also names the earliest actual due time.
  return std::min(height + _ui.TargetPixels(), _availableHeightPixels);
}

float EventRail::StripHeight(const NeuronClient::Ui& _ui) noexcept
{
  return HeaderHeight(_ui) + _ui.TargetPixels() + _ui.Pixels(STRIP_CARD_HEIGHT_MILLIMETERS + CARD_GAP_MILLIMETERS);
}

float EventRail::ColumnWidth(const NeuronClient::Ui& _ui, float _screenWidthPixels) noexcept
{
  return std::min(_ui.Pixels(COLUMN_WIDTH_MILLIMETERS), _screenWidthPixels * COLUMN_SHARE_OF_SCREEN);
}

float EventRail::CardHeight(const NeuronClient::Ui& _ui, const RailCard& _card, float _widthPixels) const
{
  const float padding = _ui.Pixels(CARD_PADDING_MILLIMETERS);
  const float textWidth = TextWidthOf(_ui, _card, _widthPixels);
  const TextStyle bold = Small(_ui, NeuronClient::FontWeight::Bold);
  const TextStyle regular = Small(_ui, NeuronClient::FontWeight::Regular);
  const float line = _ui.Measure(L"0", regular, textWidth).height;
  float height = padding * 2.0f + line; // the semantic section label
  height += std::min(_ui.Measure(_card.title, {_ui.Body().emPixels, NeuronClient::FontWeight::Bold}, textWidth).height, line * 2.0f);
  if (!_card.detail.empty())
  {
    const bool expanded = _card.heading == RailHeading::NeedsYou || _card.heading == RailHeading::Hint;
    height += std::min(_ui.Measure(_card.detail, _ui.Body(), textWidth).height, line * (expanded ? 3.0f : 1.0f));
  }
  height += static_cast<float>(TimeLinesOf(_ui, _card, textWidth, bold, regular)) * line + line * 0.3f;
  if (_card.progress.has_value())
  {
    height += _ui.Pixels(2.0);
  }
  return std::max(height, _ui.TargetPixels());
}

bool EventRail::DrawCard(NeuronClient::Ui& _ui, const Rect& _area, const RailCard& _card, std::size_t _index, bool _tagged)
{
  const NeuronClient::Theme& theme = _ui.Colors();
  const Color color = _card.loss ? theme.warning : ColorOf(theme, _card.heading);
  const bool decision = _card.heading == RailHeading::NeedsYou;
  const NeuronClient::WidgetId id = NeuronClient::MakeId("rail-card", IdentityOf(_card));
  static_cast<void>(_index);

  // An outlined card on the dark of the rail; a decision tinted and outlined in amber (D178).
  // A hint (D182) is quieter than a decision: no tint, an outline in its own colour.
  const bool hint = _card.heading == RailHeading::Hint;
  _ui.Draw().FillRect(_area, decision ? color.WithAlpha(0.10f) : theme.background.WithAlpha(0.55f));
  _ui.Draw().StrokeRect(_area,
                        decision ? color.WithAlpha(0.75f)
                        : hint   ? color.WithAlpha(0.5f)
                                 : theme.mutedText.WithAlpha(0.25f),
                        decision ? 1.5f : 1.0f);
  const float bar = decision ? _ui.Pixels(CARD_BAR_MILLIMETERS) * 0.6f : 0.0f;
  if (decision)
  {
    _ui.Draw().FillRect({_area.left, _area.top, _area.left + bar, _area.bottom}, color, 0.0f);
  }

  const float padding = _ui.Pixels(CARD_PADDING_MILLIMETERS);
  const float glyph = _ui.Body().emPixels;
  const float textLeft = _area.left + bar + padding + glyph * 1.6f;
  const float textWidth = TextWidthOf(_ui, _card, _area.Width());
  const float textRight = textLeft + textWidth;
  float y = _area.top + padding;

  const TextStyle smallBold = Small(_ui, NeuronClient::FontWeight::Bold);
  const TextStyle smallRegular = Small(_ui, NeuronClient::FontWeight::Regular);
  _ui.DrawGlyph(_card.loss ? NeuronClient::Glyph::Triangle : GlyphOf(_card.heading),
                {_area.left + bar + padding, y, _area.left + bar + padding + glyph, y + glyph}, color);
  static_cast<void>(_tagged);
  y += _ui.Label({textLeft, y, textRight, _area.bottom}, HeadingName(_card.heading), smallBold, color);

  // The time and the age are kept, always, at the foot of the card (every fact from afar carries its
  // age); the title and the detail have what is left above them, and the detail is cut to one line
  // when it does not fit whole.
  const float lineHeight = _ui.Measure(L"0", smallBold, textWidth).height;
  const int timeLines = TimeLinesOf(_ui, _card, textWidth, smallBold, smallRegular);
  const float progressSpace = _card.progress.has_value() ? _ui.Pixels(2.0) : 0.0f;
  const float timeTop = _area.bottom - padding - progressSpace - static_cast<float>(timeLines) * lineHeight;
  const TextStyle title = {_ui.Body().emPixels, NeuronClient::FontWeight::Bold};
  const float titleHeight = _ui.Measure(_card.title, title, textWidth).height;
  if (y + titleHeight <= timeTop + 0.5f)
  {
    y += _ui.Label({textLeft, y, textRight, timeTop}, _card.title, title, theme.text);
  }
  else if (y + lineHeight <= timeTop + 0.5f)
  {
    TextStyle oneLine = title;
    oneLine.singleLine = true;
    _ui.LabelLine({textLeft, y, textRight, y + lineHeight}, _card.title, oneLine, theme.text);
    y += lineHeight;
  }
  if (!_card.detail.empty())
  {
    const float detailHeight = _ui.Measure(_card.detail, _ui.Body(), textWidth).height;
    if (y + detailHeight <= timeTop + 0.5f)
    {
      y += _ui.Label({textLeft, y, textRight, timeTop}, _card.detail, _ui.Body(), theme.mutedText);
    }
    else if (y + lineHeight <= timeTop + 0.5f)
    {
      _ui.LabelLine({textLeft, y, textRight, y + lineHeight}, _card.detail, smallRegular, theme.mutedText);
      y += lineHeight;
    }
  }

  // The time line: a decision's deadline as an amber chip, otherwise the time in muted text; the age
  // of a fact from afar beside it, or under it when there is no room.
  const float lineTop = std::max(y + lineHeight * 0.15f, timeTop);
  float x = textLeft;
  float ageTop = lineTop;
  if (!_card.when.empty())
  {
    const NeuronClient::Size size = _ui.Measure(_card.when, smallBold, textWidth);
    if (decision)
    {
      const float inset = lineHeight * 0.2f;
      _ui.Draw().FillRect({x - inset, lineTop - inset * 0.5f, x + size.width + inset, lineTop + lineHeight + inset * 0.5f},
                          color.WithAlpha(0.18f), _ui.Pixels(0.8));
    }
    _ui.LabelLine({x, lineTop, textRight, lineTop + lineHeight}, _card.when, smallBold, decision ? color : theme.mutedText);
    if (timeLines == 2)
    {
      ageTop = lineTop + lineHeight;
    }
    else
    {
      x += size.width + lineHeight * 0.8f;
    }
  }
  if (!_card.age.empty())
  {
    _ui.LabelLine({x, ageTop, textRight, ageTop + lineHeight}, _card.age, smallRegular, theme.mutedText);
  }

  if (_card.jump.kind != RailJump::Kind::None)
  {
    // The chevron that says a tap goes somewhere.
    const float cx = _area.right - padding - glyph * 0.35f;
    const float cy = (_area.top + _area.bottom) * 0.5f;
    const float s = glyph * 0.3f;
    _ui.Draw().Line({cx - s * 0.5f, cy - s}, {cx + s * 0.5f, cy}, 2.0f, theme.accent);
    _ui.Draw().Line({cx + s * 0.5f, cy}, {cx - s * 0.5f, cy + s}, 2.0f, theme.accent);
  }
  if (_card.progress.has_value())
  {
    const float height = _ui.Pixels(0.7);
    const Rect track = {textLeft, _area.bottom - padding - height, textRight, _area.bottom - padding};
    _ui.Draw().FillRect(track, theme.raised);
    _ui.Draw().FillRect({track.left, track.top, track.left + track.Width() * std::clamp(*_card.progress, 0.0f, 1.0f), track.bottom},
                        theme.needs);
  }
  // Passive log entries have no inert button; relevant entries remain full, focusable targets.
  return _card.jump.kind != RailJump::Kind::None && _ui.Area(id, _area);
}

std::optional<RailJump> EventRail::Show(NeuronClient::Ui& _ui, const Rect& _area, const BaseSnapshot& _base, RailForm _form)
{
  if (!m_prepared)
  {
    Prepare(_base);
  }
  m_prepared = false;
  const NeuronClient::Theme& theme = _ui.Colors();
  const std::vector<RailCard>& cards = m_cards;
  m_first = std::min(m_first, cards.empty() ? std::size_t{0} : cards.size() - 1);
  const float gap = _ui.Pixels(CARD_GAP_MILLIMETERS);
  const float side = _ui.SpacingPixels();
  const TextStyle bold = Small(_ui, NeuronClient::FontWeight::Bold);
  const TextStyle regular = Small(_ui, NeuronClient::FontWeight::Regular);
  const float line = _ui.Measure(L"0", regular, _area.Width()).height;
  const float row = HeaderHeight(_ui);
  const Rect header = {_area.left + side, _area.top, _area.right - side, std::min(_area.top + row, _area.bottom)};
  const float glyph = _ui.Body().emPixels;
  _ui.Draw().FillRect(header, theme.panel.WithAlpha(0.85f));
  _ui.DrawGlyph(NeuronClient::Glyph::Lines,
                {header.left + side * 0.5f, header.top + side * 0.5f, header.left + side * 0.5f + glyph, header.top + side * 0.5f + glyph},
                theme.mutedText);
  const float textLeft = header.left + glyph + side;
  const float textRight = header.right - _ui.TargetPixels();
  const float top = header.Center().y - line;
  _ui.LabelLine({textLeft, top, textRight, top + line}, L"OPERATIONS", bold, theme.text);
  const bool needsAttention = !m_attention.empty();
  const std::wstring next = NextNewsOf(cards, _base.now, _base.startSinceMonday);
  const std::wstring summary =
    m_collapsed && !next.empty() ? std::format(L"{} attention · {}", m_attention.size(), next) : SummaryOf(cards);
  _ui.LabelLine({textLeft, top + line, header.right - side * 0.5f, top + line * 2.0f}, summary, regular,
                needsAttention ? theme.needs : theme.mutedText);
  const Rect fold = {textRight, header.top, header.right, header.top + _ui.TargetPixels()};
  _ui.LabelLine(fold, m_collapsed ? L"+" : L"−", bold, theme.accent);
  if (_ui.Area(NeuronClient::MakeId("operations-fold"), header))
  {
    m_collapsed = !m_collapsed;
  }
  if (m_collapsed || _area.bottom <= header.bottom + line)
  {
    return std::nullopt;
  }

  // Cards float over the world. The rail itself has no full-height opaque surface.
  const Rect footer = {_area.left + side, std::max(header.bottom, _area.bottom - _ui.TargetPixels()), _area.right - side, _area.bottom};
  const Rect nextButton = {footer.right - _ui.TargetPixels(), footer.top, footer.right, footer.bottom};
  const Rect previousButton = {nextButton.left - _ui.TargetPixels(), footer.top, nextButton.left, footer.bottom};
  _ui.LabelLine({footer.left, footer.top, previousButton.left, footer.bottom}, next, regular, theme.mutedText);

  std::optional<RailJump> jump;
  std::size_t shownEnd = m_first;
  if (_form == RailForm::Column)
  {
    const float width = std::max(1.0f, _area.Width() - 2.0f * side);
    float y = header.bottom + gap;
    for (std::size_t index = m_first; index < cards.size(); ++index)
    {
      const RailCard& card = cards[index];
      const float height = CardHeight(_ui, card, width);
      if (y + height > footer.top - gap && index > m_first)
      {
        break;
      }
      const Rect cardArea = {_area.left + side, y, _area.right - side, std::min(y + height, footer.top - gap)};
      // A tiny viewport never creates a target through the footer or draws text beyond it.
      if (cardArea.Height() < line * 3.0f)
      {
        break;
      }
      if (DrawCard(_ui, cardArea, card, index, true))
      {
        jump = card.jump;
      }
      y += height + gap;
      shownEnd = index + 1;
    }
  }
  else
  {
    const float cardWidth = std::min(_ui.Pixels(STRIP_CARD_WIDTH_MILLIMETERS), _area.Width() - 2.0f * side);
    float x = _area.left + side;
    for (std::size_t index = m_first; index < cards.size(); ++index)
    {
      if (x + cardWidth > _area.right - side + 0.5f && index > m_first)
      {
        break;
      }
      const Rect cardArea = {x, header.bottom + gap, x + cardWidth, footer.top - gap};
      if (cardArea.Height() < line * 3.0f)
      {
        break;
      }
      if (DrawCard(_ui, cardArea, cards[index], index, true))
      {
        jump = cards[index].jump;
      }
      x += cardWidth + gap;
      shownEnd = index + 1;
    }
  }

  const bool more = shownEnd < cards.size();
  int turn = 0;
  if (m_first > 0 && _ui.Button(NeuronClient::MakeId("rail-previous"), previousButton, _form == RailForm::Strip ? L"‹" : L"▲",
                                NeuronClient::Emphasis::Quiet))
  {
    turn = -1;
  }
  if (more &&
      _ui.Button(NeuronClient::MakeId("rail-next"), nextButton, _form == RailForm::Strip ? L"›" : L"▼", NeuronClient::Emphasis::Quiet))
  {
    turn = 1;
  }
  const float swipe = _ui.Pixels(SWIPE_MILLIMETERS);
  for (const NeuronClient::InputEvent& event : _ui.Input())
  {
    if (event.kind == NeuronClient::InputKind::PanEnd &&
        _area.Contains({event.position.x - event.total.x, event.position.y - event.total.y}))
    {
      const float along = _form == RailForm::Strip ? event.total.x : event.total.y;
      turn = along < -swipe ? 1 : along > swipe ? -1 : turn;
    }
    if (event.kind == NeuronClient::InputKind::Wheel && _area.Contains(event.position))
    {
      turn = event.wheelNotches > 0.0f ? -1 : 1;
    }
  }
  if (turn > 0 && more)
  {
    m_first = shownEnd;
  }
  else if (turn < 0 && m_first > 0)
  {
    const std::size_t page = std::max<std::size_t>(1, shownEnd - m_first);
    m_first = m_first > page ? m_first - page : 0;
  }
  return jump;
}

} // namespace GameApp
