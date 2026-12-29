#include "pch.h"

#include "EventRail.h"

#include "DesignTokens.h"
#include "SeatText.h"

#include <algorithm>
#include <cmath>
#include <cstddef>
#include <cstdint>
#include <cwctype>
#include <format>
#include <limits>
#include <optional>
#include <span>
#include <ranges>
#include <string>
#include <string_view>
#include <unordered_set>
#include <utility>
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

/// The shape and colour of a section: amber with a diamond for what needs the player (UIDesignSystem.md 2),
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
  case RailHeading::Offer:
    return NeuronClient::Glyph::DiamondOutline;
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
  case RailHeading::Offer:
    return _theme.accent;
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
  card.orderId = _item.orderId;
  card.loss = _item.orderId.has_value();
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
  case RailSection::Chronicle:
    card.heading = RailHeading::News;
    card.tag = _item.headline ? L"While you were away" : L"Log";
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
    card.surveyReady = _item.surveyReady;
    break;
  case RailSection::Offer:
    // Optional (D24): its expiry is drawn as a fact, without a threat's colour (D265).
    card.heading = RailHeading::Offer;
    card.tag = L"Offer";
    card.when = _item.decideBy.has_value() ? L"Expires " + DayClockText(*_item.decideBy, _startSinceMonday) : std::wstring{};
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

OperationsGroup GroupOf(RailHeading _heading) noexcept
{
  switch (_heading)
  {
  case RailHeading::NeedsYou:
    return OperationsGroup::Attention;
  case RailHeading::Offer:
    return OperationsGroup::Offers;
  case RailHeading::Hint:
    return OperationsGroup::Guidance;
  case RailHeading::InFlight:
    return OperationsGroup::Active;
  case RailHeading::ComingUp:
    return OperationsGroup::Upcoming;
  case RailHeading::News:
    return OperationsGroup::Log;
  case RailHeading::NextNews:
    return OperationsGroup::Next;
  }
  return OperationsGroup::Log;
}

std::wstring_view GroupName(OperationsGroup _group) noexcept
{
  switch (_group)
  {
  case OperationsGroup::Attention:
    return L"REQUIRES ATTENTION";
  case OperationsGroup::Offers:
    return L"OFFERS";
  case OperationsGroup::Guidance:
    return L"HINT";
  case OperationsGroup::Active:
    return L"ACTIVE";
  case OperationsGroup::Upcoming:
    return L"UPCOMING";
  case OperationsGroup::Log:
    return L"LOG";
  case OperationsGroup::Next:
    return L"NEXT NEWS";
  }
  return L"";
}

std::uint64_t RailCard::Key() const noexcept
{
  // FNV-1a over the kind, the words and the time: the age is left out, since it grows by the minute.
  constexpr std::uint64_t PRIME = 1099511628211ULL;
  std::uint64_t hash = 14695981039346656037ULL;
  const auto mix = [&hash](std::wstring_view _text)
  {
    for (const wchar_t character : _text)
    {
      hash = (hash ^ static_cast<std::uint64_t>(character)) * PRIME;
    }
    hash = (hash ^ 0xFFu) * PRIME;
  };
  hash = (hash ^ static_cast<std::uint64_t>(heading)) * PRIME;
  if (orderId)
  {
    return NeuronClient::ChildId(hash, *orderId);
  }
  if (jump.kind != RailJump::Kind::None)
  {
    hash = NeuronClient::ChildId(hash, static_cast<std::uint64_t>(jump.kind));
    hash = NeuronClient::ChildId(hash, jump.index);
    hash = NeuronClient::ChildId(hash, jump.body ? 1ULL + jump.body->index : 0ULL);
    hash = NeuronClient::ChildId(hash, jump.to ? 1ULL + jump.to->index : 0ULL);
    if (jump.kind == RailJump::Kind::Opportunity || jump.kind == RailJump::Kind::Answer || jump.kind == RailJump::Kind::Request ||
        surveyReady)
    {
      return hash;
    }
  }
  if (heading == RailHeading::NextNews)
  {
    // The same countdown changes every minute.
    return hash;
  }
  mix(title);
  // An updated arrival time is still the same recommendation.
  if (!surveyReady)
  {
    mix(detail);
  }
  mix(when);
  return hash;
}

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
    // A time to come: its research ends, and nothing is called researched before it is (D313).
    research.title = ResearchLabel(entry.item) + L" research ends";
    research.detail = entry.UnderWay() ? std::wstring(L"Researching now.") : std::wstring(L"Queued at the Lab.");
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

  // Only a survey supplied by the chamberlain can lead an all-clear panel.
  auto hints = ofSection(RailSection::Hint);
  if (cards.empty())
  {
    const auto survey = std::ranges::find(hints, true, &RailItem::surveyReady);
    if (survey != hints.end())
    {
      cards.push_back(CardOf(**survey, now, _base.startSinceMonday));
      hints.erase(survey);
    }
  }

  // What came while the player was away stands over the day's headlines; the chronicle itself ends the Log (D426).
  const std::vector<const RailItem*> chronicle = ofSection(RailSection::Chronicle);
  for (const RailItem* item : chronicle)
  {
    if (item->headline)
    {
      cards.push_back(CardOf(*item, now, _base.startSinceMonday));
    }
  }

  // News: the newest first; a headline stands above the offers, the rest under everything.
  std::vector<const RailItem*> news = ofSection(RailSection::News);
  std::ranges::stable_sort(news, std::ranges::greater{}, [](const RailItem* _item) { return _item->at.value_or(LONG_AGO); });
  for (const RailItem* item : news)
  {
    if (item->headline)
    {
      cards.push_back(CardOf(*item, now, _base.startSinceMonday));
    }
  }
  std::erase_if(news, [](const RailItem* _item) { return _item->headline; });

  // Offers (D265): in a group of their own under what needs the player, the soonest to expire first.
  std::vector<const RailItem*> offers = ofSection(RailSection::Offer);
  std::ranges::stable_sort(offers, {}, [](const RailItem* _item) { return _item->decideBy.value_or(NEVER); });
  for (const RailItem* item : offers)
  {
    cards.push_back(CardOf(*item, now, _base.startSinceMonday));
  }

  // Hints (D182): after what needs the player, in a style of their own, and never in its count.
  for (const RailItem* item : hints)
  {
    cards.push_back(CardOf(*item, now, _base.startSinceMonday));
  }

  // What is due: in flight, then coming up, the soonest first. The builds and the Lab's items are due
  // too, for the next news, but they have no card each: the queue's panel lists them (D180, ADR-047).
  std::vector<RailItem> due;
  due.reserve(_base.rail.size() + _base.queue.size() + _base.research.size());
  for (const RailItem& item : _base.rail)
  {
    if (item.section == RailSection::InFlight || item.section == RailSection::ComingUp)
    {
      due.push_back(item);
    }
  }
  std::ranges::stable_sort(due, {}, [](const RailItem& _item) { return std::pair{_item.section, _item.at.value_or(NEVER)}; });
  const auto firstComingUp = std::ranges::find(due, RailSection::ComingUp, &RailItem::section);
  for (auto item = due.begin(); item != firstComingUp; ++item)
  {
    cards.push_back(CardOf(*item, now, _base.startSinceMonday));
  }
  std::vector<RailItem> jobs;
  for (const BaseQueueEntry& entry : _base.queue)
  {
    RailItem build;
    build.section = RailSection::ComingUp;
    build.title = ModuleLevelName(entry.kind, entry.level) + L" ends";
    build.at = entry.finishes;
    build.jump = {RailJump::Kind::Site, entry.site};
    jobs.push_back(std::move(build));
  }
  // The Lab's queue is set in motion too, and its news is due like a build's (D50, ADR-031).
  for (RailItem& research : ResearchRailItems(_base))
  {
    jobs.push_back(std::move(research));
  }
  std::ranges::stable_sort(jobs, {}, [](const RailItem& _item) { return _item.at.value_or(NEVER); });
  if (!jobs.empty())
  {
    // One card stands for the queue: how many jobs, and when the next ends (D313), never a finished verb for what is
    // still to come. Its panel lists them.
    RailCard queue;
    queue.heading = RailHeading::InFlight;
    queue.tag = L"Construction";
    queue.title = std::format(L"Construction · {} {}", jobs.size(), jobs.size() == 1 ? L"job" : L"jobs");
    if (jobs.front().at.has_value())
    {
      queue.when = L"next ends " + ClockText(*jobs.front().at, now, _base.startSinceMonday);
    }
    queue.jump = {RailJump::Kind::Queue, 0};
    cards.push_back(std::move(queue));
  }
  for (auto item = firstComingUp; item != due.end(); ++item)
  {
    cards.push_back(CardOf(*item, now, _base.startSinceMonday));
  }

  for (const RailItem* item : news | std::views::take(_newsShown))
  {
    cards.push_back(CardOf(*item, now, _base.startSinceMonday));
  }
  for (const RailItem* item : chronicle)
  {
    if (!item->headline)
    {
      cards.push_back(CardOf(*item, now, _base.startSinceMonday));
    }
  }

  // The jobs are due like the rest, for the next news, and so are the ships' landings and a colony's
  // first report (C-03).
  for (RailItem& job : jobs)
  {
    due.push_back(std::move(job));
  }
  due.insert(due.end(), _base.due.begin(), _base.due.end());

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

  // A card that says the same as one before it says nothing new (ADR-047).
  std::unordered_set<std::uint64_t> said;
  std::erase_if(cards, [&said](const RailCard& _card) { return !said.insert(_card.Key()).second; });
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
  // The group's heading names the card's kind (ADR-047), so a card is its title, its detail and its time.
  const float padding = _ui.Pixels(CARD_PADDING_MILLIMETERS) * 0.8f;
  const float textWidth = TextWidthOf(_ui, _card, _widthPixels);
  const TextStyle small = Small(_ui, NeuronClient::FontWeight::Bold);
  const TextStyle regular = Small(_ui, NeuronClient::FontWeight::Regular);
  const float lineHeight = _ui.Measure(L"0", small, textWidth).height;
  const float chip = MarkedNew(_card.Key()) ? _ui.Measure(L"NEW", small, textWidth).width + lineHeight * 0.9f : 0.0f;
  float height = 2.0f * padding;
  height += _ui.Measure(_card.title, {_ui.Body().emPixels, NeuronClient::FontWeight::Bold}, std::max(1.0f, textWidth - chip)).height;
  if (_card.surveyReady)
  {
    height += lineHeight + padding;
  }
  if (!_card.detail.empty())
  {
    height += _ui.Measure(_card.detail, _ui.Body(), textWidth).height;
  }
  height += static_cast<float>(TimeLinesOf(_ui, _card, textWidth, small, regular)) * lineHeight;
  return height;
}

bool EventRail::DrawCard(NeuronClient::Ui& _ui, const Rect& _area, const RailCard& _card, bool _tagged)
{
  const NeuronClient::Theme& theme = _ui.Colors();
  const Color color = _card.loss ? theme.warning : ColorOf(theme, _card.heading);
  const bool decision = _card.heading == RailHeading::NeedsYou;
  const NeuronClient::WidgetId id = NeuronClient::MakeId("rail-card", _card.Key());
  const bool isNew = MarkedNew(_card.Key());

  // A card is a translucent surface over the world; a decision is tinted and outlined in amber, with a
  // bar down its leading edge (D178). A hint (D182) is quieter: no tint, an outline in its own colour.
  // A routine card has the plate's thin steel edge alone (D459), so that what needs the player stands apart.
  const bool hint = _card.heading == RailHeading::Hint;
  const float corner = _ui.Pixels(NeuronClient::CORNER_MILLIMETERS);
  _ui.Plate(_area);
  if (decision)
  {
    _ui.Draw().FillRect(_area, color.WithAlpha(0.12f), corner);
  }
  _ui.PressFill(id, _area);
  if (decision || hint || _card.loss)
  {
    _ui.Draw().StrokeRect(_area, color.WithAlpha(decision || _card.loss ? 0.75f : 0.5f), decision ? 1.5f : 1.0f, corner);
  }
  const float bar = decision || _card.loss || isNew ? _ui.Pixels(CARD_BAR_MILLIMETERS) * 0.6f : 0.0f;
  if (bar > 0.0f)
  {
    const bool highlight = m_emphasis == _card.Key();
    const float share =
      highlight && isNew && m_clock ? NeuronClient::Respond(_ui.Progress(m_emphasisAt, NeuronClient::RULE_MILLISECONDS)) : 1.0f;
    _ui.Draw().FillRect({_area.left, _area.top, _area.left + bar, std::lerp(_area.top, _area.bottom, share)},
                        isNew && !decision && !_card.loss ? theme.accent : color);
    if (highlight && (decision || _card.loss))
    {
      const float left = 1.0f - _ui.Progress(m_emphasisAt, NeuronClient::EMPHASIS_MILLISECONDS);
      if (left > 0.0f)
      {
        _ui.Draw().StrokeRect(_area, color.WithAlpha(left), 2.0f, corner);
      }
    }
  }

  const float padding = _ui.Pixels(CARD_PADDING_MILLIMETERS) * 0.8f;
  const float glyph = _ui.Body().emPixels;
  const float textLeft = _area.left + bar + padding + glyph * 1.6f;
  const float textWidth = TextWidthOf(_ui, _card, _area.Width());
  const float textRight = textLeft + textWidth;
  float y = _area.top + padding;

  const TextStyle smallBold = Small(_ui, NeuronClient::FontWeight::Bold);
  const TextStyle smallRegular = Small(_ui, NeuronClient::FontWeight::Regular);
  _ui.DrawGlyph(_card.loss ? NeuronClient::Glyph::Triangle : GlyphOf(_card.heading),
                {_area.left + bar + padding, y, _area.left + bar + padding + glyph, y + glyph}, color);
  // On the strip a card stands alone, without its group's heading over it: its kind leads its title.
  static_cast<void>(_tagged);

  // The time and the age are kept, always, at the foot of the card (every fact from afar carries its
  // age); the title and the detail have what is left above them, and the detail is cut to one line
  // when it does not fit whole.
  const float lineHeight = _ui.Measure(L"0", smallBold, textWidth).height;
  const int timeLines = TimeLinesOf(_ui, _card, textWidth, smallBold, smallRegular);
  const float actionHeight = _card.surveyReady ? lineHeight + padding : 0.0f;
  const float timeTop = _area.bottom - padding - static_cast<float>(timeLines) * lineHeight - actionHeight;
  if (_card.surveyReady)
  {
    // The entire card remains one keyboard and touch target. Its jump only opens the send sheet.
    const Rect action = {textLeft, timeTop + padding * 0.5f, textRight, _area.bottom - padding * 0.5f};
    _ui.Draw().FillRect(action, theme.raised, corner);
    TextStyle centered = smallBold;
    centered.align = NeuronClient::TextAlign::Center;
    _ui.LabelLine(action, L"Review flight", centered, theme.accent);
  }
  const TextStyle title = {_ui.Body().emPixels, NeuronClient::FontWeight::Bold};
  float titleRight = textRight;
  if (isNew)
  {
    // "NEW" at the end of the title's line, until the card has been on screen a while.
    const float width = _ui.Measure(L"NEW", smallBold, textWidth).width + lineHeight * 0.6f;
    const Rect chip = {textRight - width, y, textRight, y + lineHeight};
    _ui.Draw().FillRect(chip, theme.accent.WithAlpha(0.2f), corner);
    TextStyle centered = smallBold;
    centered.align = NeuronClient::TextAlign::Center;
    _ui.LabelLine(chip, L"NEW", centered, theme.accent);
    titleRight = chip.left - lineHeight * 0.3f;
  }
  const Color ink = _card.heading == RailHeading::News ? theme.mutedText : theme.text;
  const float titleHeight = _ui.Measure(_card.title, title, titleRight - textLeft).height;
  if (y + titleHeight <= timeTop + 0.5f)
  {
    y += _ui.Label({textLeft, y, titleRight, timeTop}, _card.title, title, ink);
  }
  else if (y + lineHeight <= timeTop + 0.5f)
  {
    TextStyle oneLine = title;
    oneLine.singleLine = true;
    _ui.LabelLine({textLeft, y, titleRight, y + lineHeight}, _card.title, oneLine, ink);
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
  const float lineTop = std::max(y, timeTop);
  float x = textLeft;
  float ageTop = lineTop;
  if (!_card.when.empty())
  {
    const NeuronClient::Size size = _ui.Measure(_card.when, smallBold, textWidth);
    if (decision)
    {
      const float inset = lineHeight * 0.2f;
      _ui.Draw().FillRect({x - inset, lineTop - inset * 0.5f, x + size.width + inset, lineTop + lineHeight + inset * 0.5f},
                          color.WithAlpha(0.18f), corner);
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

float EventRail::Width(NeuronClient::Ui& _ui, float _screenWidthPixels, bool _hold)
{
  const float open = _ui.Openness(NeuronClient::MakeId("operations-column"), !m_collapsed, _hold);
  m_inMotion = open != (m_collapsed ? 0.0f : 1.0f);
  return std::lerp(_ui.TargetPixels() + _ui.SpacingPixels(), ColumnWidth(_ui, _screenWidthPixels), open);
}

float EventRail::Height(NeuronClient::Ui& _ui)
{
  const float open = _ui.Openness(NeuronClient::MakeId("operations-strip"), !m_collapsed);
  m_inMotion = open != (m_collapsed ? 0.0f : 1.0f);
  return std::lerp(_ui.TargetPixels() + _ui.SpacingPixels() * 0.5f, StripHeight(_ui), open);
}

std::size_t AttentionCount(std::span<const RailCard> _cards) noexcept
{
  return static_cast<std::size_t>(
    std::ranges::count_if(_cards, [](const RailCard& _card) { return GroupOf(_card.heading) == OperationsGroup::Attention; }));
}

std::size_t OfferCount(std::span<const RailCard> _cards) noexcept
{
  return static_cast<std::size_t>(std::ranges::count(_cards, RailHeading::Offer, &RailCard::heading));
}

std::wstring OffersOpenText(std::size_t _offers)
{
  return _offers == 1 ? std::wstring(L"1 offer is open.") : std::format(L"{} offers are open.", _offers);
}

std::wstring AttentionText(std::size_t _attention)
{
  return _attention == 0 ? std::wstring(L"ALL CLEAR") : std::format(L"{} NEED{} YOU", _attention, _attention == 1 ? L"S" : L"");
}

void EventRail::Prepare(const BaseSnapshot& _base)
{
  const std::vector<RailCard> cards = RailCards(_base);
  const std::size_t attention = AttentionCount(cards);
  if (m_attention.has_value() && attention > *m_attention)
  {
    m_collapsed = false;
    m_attentionRose = true;
    m_pageStart.reset();
    m_first = 0;
  }
  m_attention = attention;
}

bool EventRail::MarkedNew(std::uint64_t _key) const noexcept
{
  if (!m_clock.has_value())
  {
    return false;
  }
  const auto seen = std::ranges::find(m_seenAt, _key, &std::pair<std::uint64_t, double>::first);
  return seen != m_seenAt.end() && *m_clock - seen->second < NeuronClient::MOTION_NEW_ITEM_SECONDS;
}

bool EventRail::ShowCollapsed(NeuronClient::Ui& _ui, const Rect& _area, const std::vector<RailCard>& _cards, RailForm _form)
{
  // Folded, the panel keeps a count for each group that has something, with its shape and colour, so
  // that what requires attention is still seen at a glance (D92); a tap anywhere on it opens it.
  const NeuronClient::Theme& theme = _ui.Colors();
  const float target = _ui.TargetPixels();
  const float spacing = _ui.SpacingPixels();
  const TextStyle bold = Small(_ui, NeuronClient::FontWeight::Bold);
  const float glyph = bold.emPixels;
  _ui.Plate(_area);
  struct Count
  {
    OperationsGroup group;
    NeuronClient::Glyph glyph;
    Color color;
    std::size_t count = 0;
  };
  std::array<Count, 5> counts = {Count{OperationsGroup::Attention, NeuronClient::Glyph::Diamond, theme.needs},
                                 Count{OperationsGroup::Offers, NeuronClient::Glyph::DiamondOutline, theme.accent},
                                 Count{OperationsGroup::Active, NeuronClient::Glyph::Arrow, theme.motion},
                                 Count{OperationsGroup::Upcoming, NeuronClient::Glyph::Clock, theme.mutedText},
                                 Count{OperationsGroup::Log, NeuronClient::Glyph::Ring, theme.accent}};
  for (const RailCard& card : _cards)
  {
    for (Count& count : counts)
    {
      count.count += GroupOf(card.heading) == count.group ? 1 : 0;
    }
  }
  if (_form == RailForm::Column)
  {
    // The open chevron at the top, then each count under its shape.
    float y = _area.top + spacing * 0.5f;
    TextStyle centered = bold;
    centered.align = NeuronClient::TextAlign::Center;
    _ui.LabelLine({_area.left, y, _area.right, y + target}, L"‹", centered, theme.accent);
    y += target;
    const float lineHeight = _ui.Measure(L"0", bold, _area.Width()).height;
    for (const Count& count : counts)
    {
      if (count.count == 0)
      {
        continue;
      }
      const float middle = _area.Center().x;
      _ui.DrawGlyph(count.glyph, {middle - glyph * 0.5f, y, middle + glyph * 0.5f, y + glyph}, count.color);
      y += glyph * 1.2f;
      _ui.LabelLine({_area.left, y, _area.right, y + lineHeight}, std::to_wstring(count.count), centered,
                    count.group == OperationsGroup::Attention ? theme.needs : theme.text);
      y += lineHeight + spacing;
    }
  }
  else
  {
    float x = _area.left + spacing;
    const float middle = _area.Center().y;
    TextStyle title = bold;
    title.emPixels = _ui.Body().emPixels * 1.1f;
    title.trackingEms = NeuronClient::HEADING_TRACKING_EMS;
    const float titleWidth = _ui.Measure(L"OPERATIONS", title, _area.Width()).width + 2.0f;
    _ui.LabelLine({x, _area.top, x + titleWidth, _area.bottom}, L"OPERATIONS", title, theme.text);
    x += titleWidth + spacing;
    for (const Count& count : counts)
    {
      if (count.count == 0)
      {
        continue;
      }
      _ui.DrawGlyph(count.glyph, {x, middle - glyph * 0.5f, x + glyph, middle + glyph * 0.5f}, count.color);
      x += glyph * 1.3f;
      const std::wstring number = std::to_wstring(count.count);
      const float width = _ui.Measure(number, bold, _area.Width()).width + 2.0f;
      _ui.LabelLine({x, _area.top, x + width, _area.bottom}, number, bold,
                    count.group == OperationsGroup::Attention ? theme.needs : theme.text);
      x += width + spacing;
    }
    TextStyle trailing = bold;
    trailing.align = NeuronClient::TextAlign::Trailing;
    _ui.LabelLine({x, _area.top, _area.right - spacing, _area.bottom}, L"▴", trailing, theme.accent);
  }
  return _ui.Area(NeuronClient::MakeId("rail-fold"), _area);
}

std::optional<RailJump> EventRail::Show(NeuronClient::Ui& _ui, const Rect& _area, const BaseSnapshot& _base, RailForm _form)
{
  const NeuronClient::Theme& theme = _ui.Colors();
  Prepare(_base);
  const std::vector<RailCard> cards = RailCards(_base);
  if (m_pageStart)
  {
    const auto first = std::ranges::find(cards, *m_pageStart, &RailCard::Key);
    if (first != cards.end())
    {
      m_first = static_cast<std::size_t>(first - cards.begin());
    }
  }
  m_first = std::min(m_first, cards.empty() ? std::size_t{0} : cards.size() - 1);

  // What is seen for the first time is remembered with the clock; the first frame's cards are not new,
  // since the player has not been told of anything yet. Cards no longer on the panel are forgotten.
  m_marking = false;
  if (m_clock.has_value())
  {
    const bool first = !m_initialized;
    m_initialized = true;
    std::optional<std::uint64_t> highlight;
    std::vector<std::pair<std::uint64_t, double>> seen;
    seen.reserve(cards.size());
    for (const RailCard& card : cards)
    {
      const std::uint64_t key = card.Key();
      const auto known = std::ranges::find(m_seenAt, key, &std::pair<std::uint64_t, double>::first);
      const bool isOld = first || card.jump.kind == RailJump::Kind::Chronicle; // its words change as it is read
      if (!isOld && !highlight && known == m_seenAt.end())
      {
        highlight = key;
      }
      seen.emplace_back(key, known != m_seenAt.end() ? known->second : isOld ? *m_clock - NeuronClient::MOTION_NEW_ITEM_SECONDS : *m_clock);
    }
    m_seenAt = std::move(seen);
    if (m_attentionRose && !cards.empty())
    {
      highlight = cards.front().Key();
    }
    if (highlight)
    {
      m_emphasis = highlight;
      m_emphasisAt = _ui.Now();
    }
    if (!_ui.Animating() || _ui.Now() - m_emphasisAt >= NeuronClient::EMPHASIS_MILLISECONDS)
    {
      m_emphasis.reset();
    }
    m_attentionRose = false;
  }
  for (const RailCard& card : cards)
  {
    m_marking = m_marking || MarkedNew(card.Key());
    if (MarkedNew(card.Key()))
    {
      const auto seen = std::ranges::find(m_seenAt, card.Key(), &std::pair<std::uint64_t, double>::first);
      _ui.WakeAfter(static_cast<std::int64_t>(std::ceil((NeuronClient::MOTION_NEW_ITEM_SECONDS - (*m_clock - seen->second)) * 1000.0)));
    }
  }

  const auto fold = [&]()
  {
    m_collapsed = !m_collapsed;
    static_cast<void>(
      _ui.Openness(NeuronClient::MakeId(_form == RailForm::Column ? "operations-column" : "operations-strip"), !m_collapsed));
  };
  if (m_inMotion)
  {
    _ui.Plate(_area);
    const float target = _ui.TargetPixels();
    const float right = _area.right - _ui.SpacingPixels();
    const Rect handle = {right - 0.9f * target, _area.top, right, _area.top + target};
    if (_ui.Button(NeuronClient::MakeId("rail-fold"), handle,
                   _form == RailForm::Strip ? (m_collapsed ? L"▴" : L"▾") : (m_collapsed ? L"‹" : L"›"), NeuronClient::Emphasis::Quiet))
    {
      fold();
    }
    if (_area.Width() > target * 3.0f)
    {
      const auto count = AttentionCount(cards);
      _ui.LabelLine({_area.left + _ui.SpacingPixels(), handle.top, handle.left, handle.bottom}, AttentionText(count),
                    Small(_ui, NeuronClient::FontWeight::Bold), count > 0 ? theme.needs : theme.positive);
    }
    m_slots.clear();
    return std::nullopt;
  }
  if (m_collapsed)
  {
    m_slots.clear();
    if (ShowCollapsed(_ui, _area, cards, _form))
    {
      fold();
    }
    return std::nullopt;
  }

  // No opaque ground: the world shows between the cards (ADR-047). A hairline separates the panel.
  if (_form == RailForm::Column)
  {
    _ui.Draw().FillRect({_area.left, _area.top, _area.left + 1.0f, _area.bottom}, theme.mutedText.WithAlpha(NeuronClient::HAIRLINE_ALPHA));
  }
  else
  {
    _ui.Draw().FillRect(_area, theme.background.WithAlpha(NeuronClient::SURFACE_CARD_ALPHA));
    _ui.Draw().FillRect({_area.left, _area.top, _area.right, _area.top + 1.0f}, theme.mutedText.WithAlpha(NeuronClient::HAIRLINE_ALPHA));
  }

  const float gap = _ui.Pixels(CARD_GAP_MILLIMETERS) * 0.6f;
  const float side = _ui.SpacingPixels();
  const TextStyle smallBold = Small(_ui, NeuronClient::FontWeight::Bold);
  const TextStyle smallRegular = Small(_ui, NeuronClient::FontWeight::Regular);
  TextStyle groupStyle = smallBold;
  groupStyle.trackingEms = NeuronClient::HEADING_TRACKING_EMS;

  // The heading row: "OPERATIONS", the count of what requires attention in amber, the buttons that
  // page, and the one that folds the panel.
  const float rowHeight = _ui.TargetPixels();
  const Rect header = {_area.left + side, _area.top, _area.right - side, _area.top + rowHeight};
  _ui.Draw().FillRect({_area.left + 1.0f, _area.top, _area.right, header.bottom},
                      theme.background.WithAlpha(NeuronClient::SURFACE_OVERLAY_ALPHA));
  const std::size_t attention = AttentionCount(cards);
  const float buttonWidth = rowHeight * 0.9f;
  const Rect foldButton = {header.right - buttonWidth, header.top, header.right, header.bottom};
  const Rect nextButton = {foldButton.left - buttonWidth, header.top, foldButton.left, header.bottom};
  const Rect previousButton = {nextButton.left - buttonWidth, header.top, nextButton.left, header.bottom};
  // The count runs up to the paging buttons, and to the "previous" one only while it is shown. Where the
  // title and the count do not fit, as on a phone, the title steps down to the body size, and then the
  // count to its short form: the number alone, or "CLEAR".
  const float countRight = m_first > 0 ? previousButton.left : nextButton.left;
  TextStyle title = smallBold;
  title.emPixels = _ui.Body().emPixels * 1.1f;
  title.trackingEms = NeuronClient::HEADING_TRACKING_EMS;
  std::wstring count = AttentionText(attention);
  const auto fits = [&]()
  {
    return header.left + _ui.Measure(L"OPERATIONS", title, header.Width()).width + side +
             _ui.Measure(count, smallRegular, header.Width()).width <=
           countRight;
  };
  if (!fits())
  {
    title = smallBold;
  }
  if (!fits())
  {
    count = attention == 0 ? std::wstring(L"CLEAR") : std::to_wstring(attention);
  }
  _ui.LabelLine({header.left, header.top, header.right, header.bottom}, L"OPERATIONS", title, theme.text);
  const float countLeft = header.left + _ui.Measure(L"OPERATIONS", title, header.Width()).width + side;
  _ui.LabelLine({countLeft, header.top, countRight, header.bottom}, count, smallRegular, attention > 0 ? theme.needs : theme.positive);
  // All clear, with offers open: a line under the heading says so, as the owner chose (D265).
  float below = header.bottom;
  const std::size_t offers = OfferCount(cards);
  if (attention == 0 && offers > 0)
  {
    const float lineHeight = _ui.Measure(L"0", smallRegular, header.Width()).height;
    _ui.Draw().FillRect({_area.left + 1.0f, below, _area.right, below + lineHeight},
                        theme.background.WithAlpha(NeuronClient::SURFACE_OVERLAY_ALPHA));
    _ui.LabelLine({header.left, below, header.right, below + lineHeight}, OffersOpenText(offers), smallRegular, theme.mutedText);
    below += lineHeight;
  }
  if (_ui.Button(NeuronClient::MakeId("rail-fold"), foldButton, _form == RailForm::Strip ? L"▾" : L"›", NeuronClient::Emphasis::Quiet))
  {
    fold();
  }

  // A live snapshot can change while the finger is down. Retain only the old rectangles and
  // identities. Re-read every word and action from the new snapshot, leaving expired slots empty.
  const bool holding =
    std::ranges::any_of(m_slots, [&_ui](const Slot& _slot) { return _ui.Held(NeuronClient::MakeId("rail-card", _slot.key)); });
  if (holding)
  {
    for (const Slot& slot : m_slots)
    {
      const auto card = std::ranges::find(cards, slot.key, &RailCard::Key);
      if (card != cards.end())
      {
        static_cast<void>(DrawCard(_ui, slot.area, *card, _form == RailForm::Strip));
      }
    }
    return std::nullopt;
  }
  m_slots.clear();
  std::optional<RailJump> jump;
  std::size_t shownEnd = m_first;
  const float groupHeight = _ui.Measure(L"0", smallBold, _area.Width()).height * 1.5f;
  if (_form == RailForm::Column)
  {
    const float width = _area.Width() - 2.0f * side;
    float y = below + gap;
    std::optional<OperationsGroup> group;
    for (std::size_t i = m_first; i < cards.size(); ++i)
    {
      const RailCard& card = cards[i];
      const OperationsGroup cardGroup = GroupOf(card.heading);
      // Each group's heading over its first card: its shape, its word, in its colour.
      const bool suggested = i == 0 && card.surveyReady;
      const bool heads = suggested || cardGroup != group;
      const float headingHeight = heads ? groupHeight : 0.0f;
      const float height = CardHeight(_ui, card, width);
      if (y + headingHeight + height > _area.bottom - side && i > m_first)
      {
        break;
      }
      if (heads)
      {
        const Color color = card.loss ? theme.warning : ColorOf(theme, card.heading);
        const float glyph = smallBold.emPixels * 0.8f;
        const float middle = y + headingHeight * 0.55f;
        _ui.DrawGlyph(GlyphOf(card.heading), {_area.left + side, middle - glyph * 0.5f, _area.left + side + glyph, middle + glyph * 0.5f},
                      color);
        _ui.LabelLine({_area.left + side + glyph * 1.6f, y, _area.right - side, y + headingHeight},
                      suggested ? L"SUGGESTED ACTION" : GroupName(cardGroup), groupStyle, color);
        y += headingHeight;
      }
      group = suggested ? std::nullopt : std::optional{cardGroup};
      const Rect cardArea = {_area.left + side, y, _area.right - side, std::min(y + height, _area.bottom - side)};
      m_slots.push_back({card.Key(), cardArea});
      if (DrawCard(_ui, cardArea, card, false))
      {
        jump = card.jump;
      }
      y += height + gap;
      shownEnd = i + 1;
    }
  }
  else
  {
    // The strip: one row of cards of one width. No row of group names on the strip: the height is the
    // phone's, and each card's shape says its group.
    const float top = below;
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
      m_slots.push_back({card.Key(), {x, top, x + cardWidth, bottom}});
      if (DrawCard(_ui, m_slots.back().area, card, true))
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
  m_pageStart = m_first > 0 && m_first < cards.size() ? std::optional<std::uint64_t>{cards[m_first].Key()} : std::nullopt;
  return jump;
}

} // namespace GameApp
