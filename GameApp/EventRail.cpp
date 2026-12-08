#include "pch.h"

#include "EventRail.h"

#include "SeatText.h"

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

constexpr double CARD_PADDING_MILLIMETERS = 2.5;
constexpr double CARD_BAR_MILLIMETERS = 0.9;
constexpr double CARD_GAP_MILLIMETERS = 2.0;
constexpr double STRIP_CARD_WIDTH_MILLIMETERS = 58.0;
constexpr double COLUMN_WIDTH_MILLIMETERS = 82.0;
constexpr float COLUMN_SHARE_OF_SCREEN = 0.3f;
constexpr double STRIP_CARD_HEIGHT_MILLIMETERS = 34.0;
constexpr float SWIPE_MILLIMETERS = 8.0f;
constexpr SimTime NEVER = SimTime::Milliseconds(std::numeric_limits<std::int64_t>::max());
constexpr SimTime LONG_AGO = SimTime::Milliseconds(std::numeric_limits<std::int64_t>::min());

[[nodiscard]] std::wstring_view HeadingName(RailHeading _heading) noexcept
{
  switch (_heading)
  {
  case RailHeading::NeedsYou:
    return L"NEEDS YOU";
  case RailHeading::News:
    return L"NEWS";
  case RailHeading::InFlight:
    return L"IN FLIGHT";
  case RailHeading::ComingUp:
    return L"COMING UP";
  case RailHeading::NextNews:
    return L"NEXT NEWS";
  case RailHeading::Hint:
    return L"HINT";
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
    card.when = _item.at.has_value() ? L"Due " + ClockText(*_item.at, _now, _startSinceMonday) : std::wstring{};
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

} // namespace

std::vector<RailItem> ResearchRailItems(const BaseSnapshot& _base)
{
  std::vector<RailItem> items;
  std::optional<std::uint32_t> lab;
  for (std::uint32_t site = 0; site < _base.sites.size(); ++site)
  {
    if (_base.sites[site].kind == ModuleKind::Lab)
    {
      lab = site;
    }
  }
  for (const BaseResearchEntry& entry : _base.research)
  {
    RailItem research;
    research.section = RailSection::ComingUp;
    research.title = ResearchLabel(entry.item) + L" researched";
    research.detail = entry.UnderWay() ? std::wstring(L"Researching now.") : std::wstring(L"Waiting in the Lab's queue.");
    research.at = entry.finishes;
    if (lab.has_value())
    {
      research.jump = {RailJump::Kind::Site, *lab};
    }
    items.push_back(std::move(research));
  }
  return items;
}

std::vector<RailCard> RailCards(const BaseSnapshot& _base, std::size_t _newsShown)
{
  const SimTime now = _base.now;
  const auto ofSection = [&_base](RailSection _section)
  {
    std::vector<const RailItem*> items;
    for (const RailItem& item : _base.rail)
    {
      if (item.section == _section)
      {
        items.push_back(&item);
      }
    }
    return items;
  };

  std::vector<RailCard> cards;
  cards.reserve(_base.rail.size() + _base.queue.size() + 3); // the items, the builds, two stores and the next news

  // Decisions: the nearest decide-by first, then those without one, each kept in the model's order;
  // then what is being lost now.
  std::vector<const RailItem*> decisions = ofSection(RailSection::Decision);
  std::ranges::stable_sort(decisions, {}, [](const RailItem* _item) { return _item->decideBy.value_or(NEVER); });
  for (const RailItem* item : decisions)
  {
    cards.push_back(CardOf(*item, now, _base.startSinceMonday));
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
    if (_base.pool.reportedAt.has_value())
    {
      card.age = AgeText(*_base.pool.reportedAt, now);
    }
    cards.push_back(std::move(card));
  };
  storeFull(_base.pool.materials, L"materials");
  storeFull(_base.pool.propellant, L"propellant");

  // Hints (D182): after what needs the player, in a style of their own, and never in its count.
  for (const RailItem* item : ofSection(RailSection::Hint))
  {
    cards.push_back(CardOf(*item, now, _base.startSinceMonday));
  }

  // News: the newest first.
  std::vector<const RailItem*> news = ofSection(RailSection::News);
  std::ranges::stable_sort(news, std::ranges::greater{}, [](const RailItem* _item) { return _item->at.value_or(LONG_AGO); });
  for (const RailItem* item : news | std::views::take(_newsShown))
  {
    cards.push_back(CardOf(*item, now, _base.startSinceMonday));
  }

  // In flight, then coming up: the soonest first. The queue's builds are coming up as they end.
  std::vector<RailItem> due;
  due.reserve(_base.rail.size() + _base.queue.size());
  for (const RailItem& item : _base.rail)
  {
    if (item.section == RailSection::InFlight || item.section == RailSection::ComingUp)
    {
      due.push_back(item);
    }
  }
  for (const BaseQueueEntry& entry : _base.queue)
  {
    RailItem build;
    build.section = RailSection::ComingUp;
    build.title = ModuleLevelName(entry.kind, entry.level) + L" finished";
    build.detail = entry.UnderWay() ? std::wstring(L"Building now.") : std::wstring(L"Waiting in the queue.");
    build.at = entry.finishes;
    build.jump = {RailJump::Kind::Site, entry.site};
    due.push_back(std::move(build));
  }
  // The Lab's queue is set in motion too, and its news is due like a build's (D50, ADR-031).
  for (RailItem& research : ResearchRailItems(_base))
  {
    due.push_back(std::move(research));
  }
  std::ranges::stable_sort(due, {}, [](const RailItem& _item) { return std::pair{_item.section, _item.at.value_or(NEVER)}; });
  for (const RailItem& item : due)
  {
    cards.push_back(CardOf(item, now, _base.startSinceMonday));
  }

  // The next news: the soonest of what is due after now.
  const RailItem* soonest = nullptr;
  for (const RailItem& item : due)
  {
    if (item.at.has_value() && *item.at > now && (soonest == nullptr || *item.at < *soonest->at))
    {
      soonest = &item;
    }
  }
  RailCard next;
  next.heading = RailHeading::NextNews;
  next.tag = L"Next news";
  if (soonest != nullptr)
  {
    next.title = soonest->title;
    next.when = ClockText(*soonest->at, now, _base.startSinceMonday);
    next.detail = std::format(L"In {}.", DurationText(*soonest->at - now));
    next.jump = soonest->jump;
  }
  else
  {
    next.title = L"Nothing is due";
    next.detail = L"Queue a build or research, and the rail says when it is done.";
  }
  cards.push_back(std::move(next));
  return cards;
}

float EventRail::StripHeight(const NeuronClient::Ui& _ui) noexcept
{
  return _ui.TargetPixels() + _ui.Pixels(STRIP_CARD_HEIGHT_MILLIMETERS + CARD_GAP_MILLIMETERS);
}

float EventRail::ColumnWidth(const NeuronClient::Ui& _ui, float _screenWidthPixels) noexcept
{
  return std::min(_ui.Pixels(COLUMN_WIDTH_MILLIMETERS), _screenWidthPixels * COLUMN_SHARE_OF_SCREEN);
}

float EventRail::CardHeight(const NeuronClient::Ui& _ui, const RailCard& _card, float _widthPixels) const
{
  const float padding = _ui.Pixels(CARD_PADDING_MILLIMETERS);
  const float textWidth = TextWidthOf(_ui, _card, _widthPixels);
  const TextStyle small = Small(_ui, NeuronClient::FontWeight::Bold);
  const TextStyle regular = Small(_ui, NeuronClient::FontWeight::Regular);
  // Only a decision carries its tag as a line of its own in the column; any other card's section
  // heading names it.
  // Every card carries its kind on a line of its own, as the system map's rail draws it (D178).
  float height = 2.0f * padding + _ui.Measure(HeadingName(_card.heading), small, textWidth).height;
  height += _ui.Measure(_card.title, {_ui.Body().emPixels, NeuronClient::FontWeight::Bold}, textWidth).height;
  if (!_card.detail.empty())
  {
    height += _ui.Measure(_card.detail, _ui.Body(), textWidth).height;
  }
  const float lineHeight = _ui.Measure(L"0", small, textWidth).height;
  height += static_cast<float>(TimeLinesOf(_ui, _card, textWidth, small, regular)) * lineHeight + lineHeight * 0.3f;
  return height;
}

bool EventRail::DrawCard(NeuronClient::Ui& _ui, const Rect& _area, const RailCard& _card, std::size_t _index, bool _tagged)
{
  const NeuronClient::Theme& theme = _ui.Colors();
  const Color color = _card.loss ? theme.warning : ColorOf(theme, _card.heading);
  const bool decision = _card.heading == RailHeading::NeedsYou;
  const NeuronClient::WidgetId id = NeuronClient::MakeId("rail-card", _index);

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
  const float timeTop = _area.bottom - padding - static_cast<float>(timeLines) * lineHeight;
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
  // The card is one target: a tap anywhere on it jumps.
  const bool activated = _ui.Area(id, _area);
  return activated && _card.jump.kind != RailJump::Kind::None;
}

std::optional<RailJump> EventRail::Show(NeuronClient::Ui& _ui, const Rect& _area, const BaseSnapshot& _base, RailForm _form)
{
  const NeuronClient::Theme& theme = _ui.Colors();
  const std::vector<RailCard> cards = RailCards(_base);
  m_first = std::min(m_first, cards.empty() ? std::size_t{0} : cards.size() - 1);

  _ui.Draw().FillRect(_area, theme.panel.WithAlpha(0.92f));
  if (_form == RailForm::Column)
  {
    _ui.Draw().FillRect({_area.left, _area.top, _area.left + 1.0f, _area.bottom}, theme.mutedText.WithAlpha(0.28f));
  }
  else
  {
    _ui.Draw().FillRect({_area.left, _area.top, _area.right, _area.top + 1.0f}, theme.mutedText.WithAlpha(0.28f));
  }

  const float gap = _ui.Pixels(CARD_GAP_MILLIMETERS);
  const float side = _ui.SpacingPixels();
  const TextStyle smallBold = Small(_ui, NeuronClient::FontWeight::Bold);
  const TextStyle smallRegular = Small(_ui, NeuronClient::FontWeight::Regular);

  // The heading row: "◆ EVENTS", the count of decisions in amber, and the buttons that page.
  const float rowHeight = _ui.TargetPixels();
  const Rect header = {_area.left + side, _area.top, _area.right - side, _area.top + rowHeight};
  const float glyph = smallBold.emPixels;
  _ui.DrawGlyph(NeuronClient::Glyph::Diamond,
                {header.left, header.Center().y - glyph * 0.5f, header.left + glyph, header.Center().y + glyph * 0.5f}, theme.needs);
  TextStyle title = smallBold;
  title.emPixels = _ui.Body().emPixels * 1.25f;
  _ui.LabelLine({header.left + glyph * 1.6f, header.top, header.right, header.bottom}, L"EVENTS", title, theme.text);
  const auto decisions = static_cast<std::size_t>(std::ranges::count(cards, RailHeading::NeedsYou, &RailCard::heading));
  const std::wstring count = std::format(L"{} {}", decisions, decisions == 1 ? L"DECISION" : L"DECISIONS");

  // The paging buttons sit at the right of the heading; the count stands just left of them.
  const float buttonWidth = rowHeight;
  const Rect nextButton = {header.right - buttonWidth, header.top, header.right, header.bottom};
  const Rect previousButton = {nextButton.left - buttonWidth, header.top, nextButton.left, header.bottom};
  const float countLeft = header.left + glyph * 1.6f + _ui.Measure(L"EVENTS", title, header.Width()).width + side;
  _ui.LabelLine({countLeft, header.top, previousButton.left, header.bottom}, count, smallRegular,
                decisions > 0 ? theme.needs : theme.mutedText);

  std::optional<RailJump> jump;
  std::size_t shownEnd = m_first;
  if (_form == RailForm::Column)
  {
    const float width = _area.Width() - 2.0f * side;
    float y = header.bottom;
    for (std::size_t i = m_first; i < cards.size(); ++i)
    {
      const RailCard& card = cards[i];
      // No heading over a section: each card names its kind (D178).
      const float headingHeight = 0.0f;
      const float height = CardHeight(_ui, card, width);
      if (y + headingHeight + height > _area.bottom - side && i > m_first)
      {
        break;
      }
      const Rect cardArea = {_area.left + side, y, _area.right - side, std::min(y + height, _area.bottom - side)};
      if (DrawCard(_ui, cardArea, card, i, false))
      {
        jump = card.jump;
      }
      y += height + gap;
      shownEnd = i + 1;
    }
  }
  else
  {
    // The strip: one row of cards of one width, the section's name above each first card of it.
    // No row of section names on the strip: the height is the phone's, and each card says its section
    // in its own first line.
    const float headingHeight = 0.0f;
    const float top = header.bottom;
    const float bottom = _area.bottom - gap;
    const float cardWidth = std::min(_ui.Pixels(STRIP_CARD_WIDTH_MILLIMETERS), _area.Width() - 2.0f * side);
    float x = _area.left + side;
    for (std::size_t i = m_first; i < cards.size(); ++i)
    {
      if (x + cardWidth > _area.right - side + 0.5f && i > m_first)
      {
        break;
      }
      const RailCard& card = cards[i];
      if (DrawCard(_ui, {x, top + headingHeight, x + cardWidth, bottom}, card, i, true))
      {
        jump = card.jump;
      }
      x += cardWidth + gap;
      shownEnd = i + 1;
    }
  }

  // Paging: the buttons, a swipe across the strip or the column, or the wheel over it.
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
    // Back by as many as a page held, as near as can be known: one page's worth before this one.
    const std::size_t page = std::max<std::size_t>(1, shownEnd - m_first);
    m_first = m_first > page ? m_first - page : 0;
  }
  return jump;
}

} // namespace GameApp
