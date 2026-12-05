#include "pch.h"

#include "BriefingScreen.h"

#include "AnswerComparison.h"
#include "BriefingText.h"
#include "Catalogue.h"
#include "DelayBar.h"
#include "Glossary.h"
#include "Ledger.h"
#include "OperationPlan.h"
#include "Order.h"
#include "SeatReading.h"
#include "SeatText.h"
#include "Tuning.h"

#include <algorithm>
#include <array>
#include <cmath>
#include <format>
#include <span>
#include <string_view>
#include <utility>

namespace GameApp
{

namespace
{

using CommonLogic::BriefingCard;
using CommonLogic::BriefingGroup;
using CommonLogic::CardKind;
using NeuronClient::Color;
using NeuronClient::Emphasis;
using NeuronClient::Glyph;
using NeuronClient::Rect;

constexpr double CARD_PADDING_MILLIMETERS = 2.4;
constexpr double LINK_MILLIMETERS = 60.0;
constexpr double BUTTON_MILLIMETERS = 45.0;
constexpr double EXPLAIN_MILLIMETERS = 9.0;
constexpr double LEDGER_COLUMNS_MILLIMETERS = 150.0;
constexpr double SWIPE_MILLIMETERS = 8.0;
constexpr float HEADLINE_EMS = 2.0f;
constexpr float CHIP_FILL_ALPHA = 0.16f;
constexpr std::array<float, 4> LEDGER_COLUMN_SHARES = {0.16f, 0.16f, 0.38f, 0.30f};

/// The groups, as the list heads them (Interface.md 5.1) and as the glossary knows them.
constexpr std::array<std::wstring_view, 5> GROUP_NAMES = {L"Needs you", L"Yours to change", L"In motion", L"Handled for you",
                                                          L"Worth a look"};

/// The aims of the MVP's scenario (Interface.md 10.4, MvpPlan 12).
constexpr std::wstring_view AIMS_LINE = L"Aims: find and strike the raiders' base · bring the Farpoint consignment home";
constexpr std::wstring_view AIMS_TEXT =
  L"1. Find and strike the raiders' base. Raiders have hit shipping near Vesper twice this month. Their base is within 1 AU of Vesper "
  L"Works.\n2. Bring the Farpoint consignment home. Convoy P-2 carries it, due at Halla Saturday 18:00.\nYou may also found an outpost at "
  L"Ashfall, a surveyed rock near Vesper.\nA visit is a few minutes, a few times a day. Read the Briefing, decide what needs you, set what "
  L"you can in advance, and go.";

[[nodiscard]] Glyph TagGlyph(const BriefingCard& _card, const CardText& _text) noexcept
{
  if (_text.overdue || _text.lastTransmission)
  {
    return Glyph::Triangle;
  }
  switch (_card.group)
  {
  case BriefingGroup::NeedsYou:
  case BriefingGroup::YoursToChange:
    return Glyph::Diamond;
  case BriefingGroup::InMotion:
    return Glyph::Arrow;
  case BriefingGroup::HandledForYou:
    return Glyph::Shield;
  case BriefingGroup::WorthALook:
    return Glyph::Disc;
  }
  return Glyph::None;
}

[[nodiscard]] Color TagColor(const BriefingCard& _card, const CardText& _text, const NeuronClient::Theme& _theme) noexcept
{
  if (_text.overdue || _text.lastTransmission)
  {
    return _theme.warning;
  }
  switch (_card.group)
  {
  case BriefingGroup::NeedsYou:
  case BriefingGroup::YoursToChange:
    return _theme.needs;
  case BriefingGroup::InMotion:
    return _theme.motion;
  case BriefingGroup::HandledForYou:
    return _theme.standing;
  case BriefingGroup::WorthALook:
    return _theme.accent;
  }
  return _theme.text;
}

[[nodiscard]] float HeightOf(NeuronClient::Ui& _ui, std::wstring_view _text, const NeuronClient::TextStyle& _style, float _width)
{
  return _ui.Measure(_text, _style, std::max(1.0f, _width)).height;
}

[[nodiscard]] NeuronClient::TextStyle Bold(const NeuronClient::Ui& _ui)
{
  NeuronClient::TextStyle style = _ui.Body();
  style.weight = NeuronClient::FontWeight::Bold;
  return style;
}

/// A rounded chip of text in a card's top right: "Change by 09:48".
void DrawChip(NeuronClient::Ui& _ui, const Rect& _rect, std::wstring_view _text, Color _color)
{
  _ui.Draw().FillRect(_rect, _color.WithAlpha(CHIP_FILL_ALPHA), _rect.Height() * 0.5f);
  NeuronClient::TextStyle style = Bold(_ui);
  style.align = NeuronClient::TextAlign::Center;
  const float height = _ui.Measure(_text, style, _rect.Width()).height;
  _ui.Draw().Text(_text, style, {_rect.left, _rect.Center().y - height * 0.5f, _rect.right, _rect.Center().y + height * 0.5f}, _color);
}

/// A block of wrapped text.
[[nodiscard]] BriefingScreen::Block TextBlock(NeuronClient::Ui& _ui, std::wstring _text, NeuronClient::TextStyle _style, Color _color,
                                              float _width)
{
  const float height = HeightOf(_ui, _text, _style, _width);
  return {height, [&_ui, text = std::move(_text), _style, _color](const Rect& _rect) { _ui.Label(_rect, text, _style, _color); }};
}

/// The light-age of a situation's first reading (Interface.md 5.6): when its light left there, when
/// it reached the seat, and the light between; nothing under a minute.
struct LightAge
{
  CommonLogic::SimTime seen;
  CommonLogic::SimTime heard;
  CommonLogic::SimDuration light;
};

[[nodiscard]] std::optional<LightAge> LightAgeOf(const SeatFeed& _feed, std::size_t _situation)
{
  const std::span<const CommonLogic::SituationReading> readings = _feed.view->Situations();
  if (_situation >= readings.size())
  {
    return std::nullopt;
  }
  const CommonLogic::SituationReading& reading = readings[_situation];
  const CommonLogic::Situation& situation = reading.report.situation;
  const CommonLogic::SimTime seen = situation.observation.has_value() ? situation.observation->lightLeft : situation.opened;
  const CommonLogic::BriefRegion* region = FindRegion(*_feed.brief, reading.report.region);
  if (region == nullptr)
  {
    return std::nullopt;
  }
  const CommonLogic::SimDuration light = _feed.LinkTo(*region).Lands(*_feed.system, _feed.now) - _feed.now;
  if (light < CommonLogic::SimDuration::Minutes(1))
  {
    return std::nullopt;
  }
  return LightAge{seen, reading.received, light};
}

/// The rows of a ledger, as four columns or, when narrow, one line each.
[[nodiscard]] BriefingScreen::Block LedgerBlock(NeuronClient::Ui& _ui, const std::vector<LedgerRowText>& _rows, float _width)
{
  const NeuronClient::Theme& theme = _ui.Colors();
  const float spacing = _ui.SpacingPixels();
  const NeuronClient::TextStyle body = _ui.Body();
  const bool narrow = _width < _ui.Pixels(LEDGER_COLUMNS_MILLIMETERS);
  std::vector<std::wstring> lines;
  float height = 0.0f;
  if (narrow)
  {
    for (const LedgerRowText& row : _rows)
    {
      std::wstring line = row.there.empty() ? row.here : std::format(L"{} there · {} here", row.there, row.here);
      line += L" — " + row.what;
      if (!row.mark.empty())
      {
        line += L" — " + row.mark;
      }
      height += HeightOf(_ui, line, body, _width) + spacing * 0.5f;
      lines.push_back(std::move(line));
    }
    return {height, [&_ui, lines = lines, spacing, body, theme](const Rect& _rect)
            {
              float top = _rect.top;
              for (const std::wstring& line : lines)
              {
                top += _ui.Label({_rect.left, top, _rect.right, _rect.bottom}, line, body, theme.text) + spacing * 0.5f;
              }
            }};
  }
  const auto columnWidth = [_width, spacing](std::size_t _column) { return _width * LEDGER_COLUMN_SHARES[_column] - spacing; };
  height += HeightOf(_ui, L"There", Bold(_ui), columnWidth(0)) + spacing * 0.5f;
  for (const LedgerRowText& row : _rows)
  {
    float rowHeight = 0.0f;
    for (const auto& [column, text] : {std::pair{0, &row.there}, std::pair{1, &row.here}, std::pair{2, &row.what}, std::pair{3, &row.mark}})
    {
      rowHeight = std::max(rowHeight, HeightOf(_ui, *text, body, columnWidth(static_cast<std::size_t>(column))));
    }
    height += rowHeight + spacing * 0.5f;
  }
  return {height, [&_ui, rows = _rows, spacing, body, theme](const Rect& _rect)
          {
            std::array<float, LEDGER_COLUMN_SHARES.size() + 1> edges{};
            edges[0] = _rect.left;
            for (std::size_t column = 0; column < LEDGER_COLUMN_SHARES.size(); ++column)
            {
              edges[column + 1] = edges[column] + _rect.Width() * LEDGER_COLUMN_SHARES[column];
            }
            float top = _rect.top;
            NeuronClient::TextStyle heading = body;
            heading.weight = NeuronClient::FontWeight::Bold;
            const std::array<std::wstring_view, 4> headers = {L"There", L"Here", L"What", L"Known"};
            float headerHeight = 0.0f;
            for (std::size_t column = 0; column < headers.size(); ++column)
            {
              headerHeight = std::max(headerHeight, _ui.Label({edges[column], top, edges[column + 1] - spacing, _rect.bottom},
                                                              headers[column], heading, theme.mutedText));
            }
            top += headerHeight + spacing * 0.5f;
            for (const LedgerRowText& row : rows)
            {
              float rowHeight = 0.0f;
              const std::array<const std::wstring*, 4> cells = {&row.there, &row.here, &row.what, &row.mark};
              for (std::size_t column = 0; column < cells.size(); ++column)
              {
                rowHeight = std::max(rowHeight, _ui.Label({edges[column], top, edges[column + 1] - spacing, _rect.bottom}, *cells[column],
                                                          body, column == 3 && row.mark == L"known" ? theme.mutedText : theme.text));
              }
              top += rowHeight + spacing * 0.5f;
            }
          }};
}

/// "a", "a and b", "a, b and c".
[[nodiscard]] std::wstring Listed(std::span<const std::wstring> _items)
{
  std::wstring listed;
  for (std::size_t index = 0; index < _items.size(); ++index)
  {
    listed += std::format(L"{}{}", index == 0 ? L"" : (index + 1 == _items.size() ? L" and " : L", "), _items[index]);
  }
  return listed;
}

/// A raid card's send note (Interface.md 5.4, the owner's decision of 5 December 2026): how many
/// orders, one each for which places, and when they arrive; a time per place only where they differ.
[[nodiscard]] std::wstring SendNote(const CommonLogic::BriefingCard& _card, const SeatFeed& _feed, const SeatOrders& _orders,
                                    const CommonLogic::OrderRequest& _request, std::wstring_view _region)
{
  const std::span<const CommonLogic::SituationReading> readings = _feed.view->Situations();
  std::vector<std::wstring> places;
  std::vector<std::pair<std::wstring, CommonLogic::SimTime>> lands;
  places.reserve(_card.situations.size());
  lands.reserve(_card.situations.size());
  for (const std::size_t index : _card.situations)
  {
    if (index >= readings.size())
    {
      continue;
    }
    places.push_back(SubjectText(*_feed.system, readings[index].report.situation.about, _feed.view));
    CommonLogic::OrderRequest each = _request;
    each.premise = readings[index].report.situation.about;
    if (const std::optional<CommonLogic::OrderMoments> moments = _orders.Draft(each); moments.has_value())
    {
      lands.emplace_back(places.back(), moments->lands);
    }
  }
  std::wstring note = std::format(L"Sends {} orders, one each for {}.", places.size(), Listed(places));
  if (lands.empty())
  {
    return note;
  }
  const bool together = std::ranges::all_of(lands, [&lands](const std::pair<std::wstring, CommonLogic::SimTime>& _each)
                                            { return _each.second == lands.front().second; });
  if (together)
  {
    return note + std::format(L" All arrive at {} at {}.", _region, ClockText(lands.front().second, _feed.now));
  }
  std::vector<std::wstring> each;
  each.reserve(lands.size());
  for (const auto& [place, at] : lands)
  {
    each.push_back(std::format(L"{} at {}", place, ClockText(at, _feed.now)));
  }
  return note + std::format(L" They arrive at {}.", Listed(each));
}

} // namespace

BriefingScreen::CardKey BriefingScreen::KeyOf(const BriefingCard& _card) noexcept
{
  return {static_cast<std::uint8_t>(_card.kind), _card.region.index, _card.situations.empty() ? SIZE_MAX : _card.situations.front(),
          _card.order, _card.lastTransmission};
}

float BriefingScreen::ShowBlocks(NeuronClient::Ui& _ui, NeuronClient::WidgetId _id, const Rect& _area, const std::vector<Block>& _blocks,
                                 std::size_t& _first)
{
  const float spacing = _ui.SpacingPixels() * 0.5f;
  float total = 0.0f;
  for (const Block& block : _blocks)
  {
    total += block.height + spacing;
  }
  if (_blocks.empty())
  {
    return 0.0f;
  }

  // A swipe up, or the wheel turned towards the player, brings the next block to the top.
  int turn = 0;
  for (const NeuronClient::InputEvent& event : _ui.Input())
  {
    if (event.kind == NeuronClient::InputKind::Wheel && _area.Contains(event.position))
    {
      turn += event.wheelNotches < 0.0f ? 1 : -1;
    }
    else if (event.kind == NeuronClient::InputKind::PanEnd)
    {
      const NeuronClient::Point start = {event.position.x - event.total.x, event.position.y - event.total.y};
      if (_area.Contains(start) && std::abs(event.total.y) >= _ui.Pixels(SWIPE_MILLIMETERS) &&
          std::abs(event.total.y) > std::abs(event.total.x))
      {
        turn += event.total.y < 0.0f ? 1 : -1;
      }
    }
  }

  const float barHeight = total > _area.Height() ? _ui.TargetPixels() + spacing * 0.5f : 0.0f;
  const NeuronClient::WidgetId up = NeuronClient::ChildId(_id, 1);
  const NeuronClient::WidgetId down = NeuronClient::ChildId(_id, 2);
  const float page = _area.Height() - barHeight;
  _first = std::min(_first, _blocks.size() - 1);
  if (barHeight == 0.0f)
  {
    _first = 0;
  }

  // The block after the last that fits whole on a page starting at _start: the next page's first.
  const auto nextPage = [&](std::size_t _start)
  {
    float used = 0.0f;
    std::size_t next = _start;
    for (; next < _blocks.size(); ++next)
    {
      if (next != _start && used + _blocks[next].height > page)
      {
        break;
      }
      used += _blocks[next].height + spacing;
    }
    return next;
  };
  // The first block of the page that ends just before _start: as many as fit, back from it.
  const auto previousPage = [&](std::size_t _start)
  {
    float used = 0.0f;
    std::size_t back = _start;
    while (back > 0 && (back == _start || used + _blocks[back - 1].height <= page))
    {
      used += _blocks[back - 1].height + spacing;
      --back;
    }
    return back;
  };
  // A turn is a page: what was below the page comes to its top, or what was above it.
  for (; turn > 0 && nextPage(_first) < _blocks.size(); --turn)
  {
    _first = nextPage(_first);
  }
  for (; turn < 0 && _first > 0; ++turn)
  {
    _first = previousPage(_first);
  }

  float top = _area.top;
  const std::size_t end = nextPage(_first);
  for (std::size_t index = _first; index < end; ++index)
  {
    const Block& block = _blocks[index];
    block.draw({_area.left, top, _area.right, top + block.height});
    top += block.height + spacing;
  }

  if (barHeight > 0.0f)
  {
    const float width = std::min(_ui.Pixels(BUTTON_MILLIMETERS), _area.Width() * 0.5f);
    const Rect upRect = {_area.left, _area.bottom - _ui.TargetPixels(), _area.left + width, _area.bottom};
    const Rect downRect = {_area.right - width, _area.bottom - _ui.TargetPixels(), _area.right, _area.bottom};
    if (_first > 0 && _ui.Button(up, upRect, L"▴ Back up", Emphasis::Quiet))
    {
      _first = previousPage(_first);
    }
    if (end < _blocks.size() && _ui.Button(down, downRect, L"More ▾", Emphasis::Quiet))
    {
      _first = end;
    }
  }
  return total;
}

BriefingResult BriefingScreen::Show(NeuronClient::Ui& _ui, const Rect& _area, const SeatFeed& _feed, const SeatOrders& _orders)
{
  BriefingResult result;
  const NeuronClient::Theme& theme = _ui.Colors();
  const float spacing = _ui.SpacingPixels();
  if (!_feed.Ready())
  {
    _ui.Label(_area, L"The seat has nothing to read yet.", _ui.Body(), theme.mutedText);
    return result;
  }
  const CommonLogic::Briefing briefing = ReadSeatBriefing(_feed);

  // A card asked for by a row of What's coming opens, in place of the list on a phone.
  if (m_pendingOpen.has_value())
  {
    const std::span<const CommonLogic::SituationReading> readings = _feed.view->Situations();
    for (const BriefingCard& card : briefing.cards)
    {
      const bool standsFor =
        card.region == m_pendingOpen->first &&
        std::ranges::any_of(card.situations, [&](std::size_t _index)
                            { return _index < readings.size() && readings[_index].report.situation.id == m_pendingOpen->second; });
      if (standsFor)
      {
        m_open = KeyOf(card);
        m_opened.insert(KeyOf(card));
        m_cardShown = true;
        result.cardOpened = true;
        result.chosen = card;
        break;
      }
    }
    m_pendingOpen.reset();
  }
  if (m_pendingContact.has_value())
  {
    const auto card = std::ranges::find_if(briefing.cards, [this](const BriefingCard& _card) { return _card.contact == m_pendingContact; });
    if (card != briefing.cards.end())
    {
      m_open = KeyOf(*card);
      m_opened.insert(KeyOf(*card));
      m_cardShown = true;
      result.cardOpened = true;
      result.chosen = *card;
    }
    m_pendingContact.reset();
  }

  // The opened card, wherever it stands now; a card that has gone closes.
  const BriefingCard* open = nullptr;
  if (m_open.has_value())
  {
    for (const BriefingCard& card : briefing.cards)
    {
      if (KeyOf(card) == *m_open)
      {
        open = &card;
      }
    }
    if (open == nullptr)
    {
      m_open.reset();
      m_cardShown = false;
      m_comparing = false;
    }
  }

  if (_ui.Class() == NeuronClient::SizeClass::OneColumn)
  {
    if (m_cardShown && open != nullptr)
    {
      result.shown = *open;
      ShowCard(_ui, _area, *open, _feed, _orders, true, result);
      if (_ui.EscapePressed())
      {
        if (m_comparing)
        {
          m_comparing = false;
        }
        else
        {
          m_cardShown = false;
        }
      }
      return result;
    }
    m_cardShown = false;
    ShowList(_ui, _area, briefing, _feed, true, result);
    if (m_open.has_value() && result.cardOpened)
    {
      m_cardShown = true;
    }
    return result;
  }

  // From two panes up the headline spans both panes, and the opened card stands beside the list.
  const Headline headline = HeadlineOf(briefing, _feed, UnopenedOf(briefing));
  NeuronClient::TextStyle big = _ui.Heading();
  big.emPixels = _ui.Body().emPixels * HEADLINE_EMS;
  float top = _area.top;
  const Rect headlineArea = {_area.left, top, _area.right, _area.bottom};
  top += _ui.Label(headlineArea, headline.title, big, theme.text);
  top += _ui.Label({_area.left, top, _area.right, _area.bottom}, headline.line, _ui.Body(), theme.mutedText) + spacing;
  result.headlineShown = Rect{_area.left, _area.top, _area.right, top};
  if (headline.quiet)
  {
    result.quietShown = Rect{_area.left, _area.top, _area.right, top};
  }
  const std::vector<Rect> panes = NeuronClient::Columns({_area.left, top, _area.right, _area.bottom}, 2, spacing * 2.0f);
  ShowList(_ui, panes[0], briefing, _feed, false, result);
  if (open == nullptr && !m_open.has_value() && !briefing.cards.empty())
  {
    // With nothing opened, the first card of the highest group is shown (Interface.md 5.12).
    open = &briefing.cards.front();
  }
  if (open != nullptr)
  {
    result.shown = *open;
    ShowCard(_ui, panes[1], *open, _feed, _orders, false, result);
    if (_ui.EscapePressed())
    {
      if (m_comparing)
      {
        m_comparing = false;
      }
      else
      {
        m_open.reset();
      }
    }
  }
  return result;
}

std::size_t BriefingScreen::UnopenedOf(const CommonLogic::Briefing& _briefing) const
{
  return static_cast<std::size_t>(std::ranges::count_if(
    _briefing.cards,
    [this](const BriefingCard& _card) {
      return (_card.group == BriefingGroup::InMotion || _card.group == BriefingGroup::HandledForYou) && !m_opened.contains(KeyOf(_card));
    }));
}

void BriefingScreen::ShowList(NeuronClient::Ui& _ui, const Rect& _area, const CommonLogic::Briefing& _briefing, const SeatFeed& _feed,
                              bool _withHeadline, BriefingResult& _result)
{
  const NeuronClient::Theme& theme = _ui.Colors();
  const float spacing = _ui.SpacingPixels();
  const float padding = _ui.Pixels(CARD_PADDING_MILLIMETERS);
  const float width = _area.Width();
  const float inner = width - padding * 2.0f;
  std::vector<Block> blocks;

  const Headline headline = HeadlineOf(_briefing, _feed, UnopenedOf(_briefing));
  if (_withHeadline)
  {
    NeuronClient::TextStyle big = _ui.Heading();
    big.emPixels = _ui.Body().emPixels * HEADLINE_EMS;
    Block title = TextBlock(_ui, headline.title, big, theme.text, width);
    title.draw = [&_result, draw = std::move(title.draw)](const Rect& _rect)
    {
      _result.headlineShown = _rect;
      draw(_rect);
    };
    blocks.push_back(std::move(title));
    if (!headline.line.empty())
    {
      blocks.push_back(TextBlock(_ui, headline.line, _ui.Body(), theme.mutedText, width));
    }
  }

  // The aims, said once: folded to one line, cut with "…" where it is narrow, opening to the whole.
  const std::wstring aims(m_aimsOpen ? AIMS_TEXT : AIMS_LINE);
  const float aimsHeight = (m_aimsOpen ? HeightOf(_ui, aims, _ui.Body(), inner) : HeightOf(_ui, L"Ag", _ui.Body(), inner)) + padding * 2.0f;
  blocks.push_back({aimsHeight, [this, &_ui, aims = aims, padding, theme, open = m_aimsOpen](const Rect& _rect)
                    {
                      _ui.Panel(_rect);
                      if (_ui.Button(NeuronClient::MakeId("briefing-aims"), _rect, L"", Emphasis::Quiet))
                      {
                        m_aimsOpen = !m_aimsOpen;
                      }
                      if (open)
                      {
                        _ui.Label(_rect.Inflated(-padding), aims, _ui.Body(), theme.text);
                      }
                      else
                      {
                        static_cast<void>(_ui.LabelLine(_rect.Inflated(-padding), aims, _ui.Body(), theme.text));
                      }
                    }});

  // When the Briefing is quiet: two suggestions, offered and not pressed (5.7).
  if (headline.quiet)
  {
    blocks.push_back({_ui.TargetPixels(), [&_ui, &_result](const Rect& _rect)
                      {
                        const std::vector<Rect> cells = NeuronClient::Columns(_rect, 2, _ui.SpacingPixels());
                        if (_ui.Button(NeuronClient::MakeId("briefing-plan"), cells[0], L"Plan an operation"))
                        {
                          _result.compose = true;
                        }
                        if (_ui.Button(NeuronClient::MakeId("briefing-regions"), cells[1], L"Look at your regions", Emphasis::Quiet))
                        {
                          _result.openRegions = true;
                        }
                        _result.quietShown = _rect;
                      }});
  }

  // A "Yours to change" card whose standing order was kept reads as handled, first in that group.
  const auto shownGroupOf = [this](const BriefingCard& _card)
  { return _card.group == BriefingGroup::YoursToChange && m_kept.contains(KeyOf(_card)) ? BriefingGroup::HandledForYou : _card.group; };
  std::vector<std::size_t> order(_briefing.cards.size());
  for (std::size_t index = 0; index < order.size(); ++index)
  {
    order[index] = index;
  }
  std::ranges::stable_sort(order, {}, [&](std::size_t _index) { return shownGroupOf(_briefing.cards[_index]); });

  std::optional<BriefingGroup> group;
  std::optional<Block> heading; // a group's heading, drawn as one block with its first card so a page never ends on it
  for (const std::size_t index : order)
  {
    const BriefingCard& card = _briefing.cards[index];
    const CardKey key = KeyOf(card);
    const BriefingGroup shownGroup = shownGroupOf(card);
    const bool kept = shownGroup != card.group;
    if (group != shownGroup)
    {
      group = shownGroup;
      const std::wstring_view name = GROUP_NAMES[static_cast<std::size_t>(shownGroup)];
      const float explain = _ui.Pixels(EXPLAIN_MILLIMETERS);
      heading = Block{_ui.TargetPixels(), [&_ui, &_result, name, explain, shownGroup, theme](const Rect& _rect)
                      {
                        NeuronClient::TextStyle style = Bold(_ui);
                        const float textWidth = _ui.Measure(name, style, _rect.Width()).width;
                        const float height = _ui.Measure(name, style, _rect.Width()).height;
                        _ui.Label({_rect.left, _rect.Center().y - height * 0.5f, _rect.right, _rect.bottom}, name, style, theme.mutedText);
                        // The "?" is drawn just after the heading, centered in its target, which may reach back over the
                        // heading's end: the heading is not a target itself.
                        const float mark = _ui.Measure(L"?", _ui.Body(), _rect.Width()).width;
                        const float middle = _rect.left + textWidth + _ui.SpacingPixels() * 0.5f + mark * 0.5f;
                        const float left = std::max(_rect.left, middle - explain * 0.5f);
                        if (Explain(_ui, NeuronClient::MakeId("briefing-explain", static_cast<std::uint64_t>(shownGroup)),
                                    {left, _rect.top, left + explain, _rect.bottom}, name))
                        {
                          _result.openGlossary = true;
                        }
                      }};
    }
    CardText text = CardTextOf(card, _feed);
    if (kept)
    {
      text.tag = L"Handled for you";
    }
    const float chipWidth = text.chip.empty() ? 0.0f : _ui.Measure(text.chip, Bold(_ui), inner).width + _ui.Body().emPixels;
    const float line = HeightOf(_ui, L"Ag", _ui.Body(), inner);
    const float height = padding * 2.0f + line + spacing * 0.25f + HeightOf(_ui, text.title, _ui.Heading(), inner) +
                         (text.body.empty() ? 0.0f : spacing * 0.25f + HeightOf(_ui, text.body, _ui.Body(), inner));
    const bool selected = m_open == key;
    const std::span<const CommonLogic::SituationReading> readings = _feed.view->Situations();
    const bool siege = std::ranges::any_of(card.situations,
                                           [&](std::size_t _situation)
                                           {
                                             return _situation < readings.size() && readings[_situation].report.situation.about.kind ==
                                                                                      CommonLogic::SituationKind::SettlementUnderAssault;
                                           });
    blocks.push_back({height, [this, &_ui, &_result, &card, text = text, key, index, padding, chipWidth, line, selected, kept, siege,
                               spacing, theme](const Rect& _rect)
                      {
                        _ui.Draw().FillRect(_rect, selected ? theme.raised : theme.panel, _ui.Pixels(1.2));
                        if (selected)
                        {
                          _ui.Draw().StrokeRect(_rect, theme.accent, 1.5f, _ui.Pixels(1.2));
                        }
                        if (_ui.Button(NeuronClient::MakeId("briefing-card", index), _rect, L"", Emphasis::Quiet))
                        {
                          m_open = key;
                          m_opened.insert(key);
                          _result.cardOpened = true;
                          _result.chosen = card;
                        }
                        const Rect inside = _rect.Inflated(-padding);
                        const Color color = kept ? theme.standing : TagColor(card, text, theme);
                        _ui.Tag({inside.left, inside.top, inside.right - chipWidth, inside.top + line},
                                kept ? Glyph::Shield : TagGlyph(card, text), text.tag, color);
                        if (chipWidth > 0.0f)
                        {
                          DrawChip(_ui, {inside.right - chipWidth, inside.top, inside.right, inside.top + line}, text.chip, color);
                        }
                        float top = inside.top + line + spacing * 0.25f;
                        top += _ui.Label({inside.left, top, inside.right, inside.bottom}, text.title, _ui.Heading(), theme.text) +
                               spacing * 0.25f;
                        _ui.Label({inside.left, top, inside.right, inside.bottom}, text.body, _ui.Body(), theme.text);
                        if (card.group == BriefingGroup::YoursToChange || card.group == BriefingGroup::HandledForYou)
                        {
                          _result.standingShown = _rect;
                        }
                        if (card.kind == CardKind::Raid && !_result.raidRow.has_value())
                        {
                          _result.raidRow = _rect;
                        }
                        if (card.group == BriefingGroup::InMotion && !_result.inMotionRow.has_value())
                        {
                          _result.inMotionRow = _rect;
                        }
                        if (siege && !_result.siegeRow.has_value())
                        {
                          _result.siegeRow = _rect;
                        }
                      }});
    if (heading.has_value())
    {
      const float above = heading->height + spacing * 0.5f;
      Block first = std::move(blocks.back());
      const float joined = above + first.height;
      blocks.back() = {joined, [above, title = std::move(*heading), body = std::move(first)](const Rect& _rect)
                       {
                         title.draw({_rect.left, _rect.top, _rect.right, _rect.top + title.height});
                         body.draw({_rect.left, _rect.top + above, _rect.right, _rect.bottom});
                       }};
      heading.reset();
    }
  }
  if (_briefing.cards.empty())
  {
    blocks.push_back(TextBlock(_ui, L"Nothing has reached you yet.", _ui.Body(), theme.mutedText, width));
  }
  static_cast<void>(ShowBlocks(_ui, NeuronClient::MakeId("briefing-list"), _area, blocks, m_listFirst));
}

void BriefingScreen::ShowCard(NeuronClient::Ui& _ui, const Rect& _area, const BriefingCard& _card, const SeatFeed& _feed,
                              const SeatOrders& _orders, bool _withBack, BriefingResult& _result)
{
  const NeuronClient::Theme& theme = _ui.Colors();
  const float spacing = _ui.SpacingPixels();
  const float target = _ui.TargetPixels();
  const float padding = _ui.Pixels(CARD_PADDING_MILLIMETERS);
  Rect area = _area;
  _result.cardShown = _area;

  // The answer chosen, the fold and the page are the card's: another card starts afresh.
  if (m_shown != KeyOf(_card))
  {
    m_shown = KeyOf(_card);
    m_chosen.reset();
    m_whyOpen = false;
    m_makeStanding = false;
    m_perPlaceOpen = false;
    m_perPlace.clear();
    m_comparing = false;
    m_cardFirst = 0;
  }

  if (_withBack)
  {
    const Rect back = {area.left, area.top, std::min(area.right, area.left + _ui.Pixels(BUTTON_MILLIMETERS)), area.top + target};
    if (_ui.Button(NeuronClient::MakeId("briefing-back"), back, m_comparing ? L"‹ Back to the card" : L"‹ Briefing", Emphasis::Quiet))
    {
      if (m_comparing)
      {
        m_comparing = false;
      }
      else
      {
        m_cardShown = false;
      }
      return;
    }
    area.top = back.bottom + spacing;
  }
  if (m_comparing)
  {
    ShowComparison(_ui, area, _card, _feed);
    return;
  }

  const CardText text = CardTextOf(_card, _feed);
  const bool decision = (_card.group == BriefingGroup::NeedsYou || _card.group == BriefingGroup::YoursToChange) &&
                        (_card.kind == CardKind::Raid || _card.kind == CardKind::Situation);
  const bool needs = _card.group == BriefingGroup::NeedsYou;
  const std::span<const CommonLogic::SituationReading> readings = _feed.view->Situations();
  const CommonLogic::SituationReading* reading =
    !_card.situations.empty() && _card.situations.front() < readings.size() ? &readings[_card.situations.front()] : nullptr;
  const CommonLogic::BriefRegion* region = FindRegion(*_feed.brief, _card.region);

  // The footer, pinned to the card's foot: the primary button and what it will do.
  std::vector<Block> blocks;
  Rect content = area;
  std::optional<NeuronClient::FooterLayout> footer;
  if (decision && reading != nullptr && region != nullptr)
  {
    footer = _ui.PinnedFooter(area, 2);
    content = footer->page;
  }
  _ui.Panel(content);
  const Rect inside = content.Inflated(-padding);
  const float width = inside.Width();
  const float line = HeightOf(_ui, L"Ag", _ui.Body(), width);

  // 1. Tag, chip and title.
  const Color tagColor = TagColor(_card, text, theme);
  const Glyph tagGlyph = TagGlyph(_card, text);
  const float chipWidth = text.chip.empty() ? 0.0f : _ui.Measure(text.chip, Bold(_ui), width).width + _ui.Body().emPixels;
  blocks.push_back({line + spacing * 0.25f + HeightOf(_ui, text.title, _ui.Heading(), width),
                    [&_ui, text = text, tagColor, tagGlyph, chipWidth, line, spacing, theme](const Rect& _rect)
                    {
                      _ui.Tag({_rect.left, _rect.top, _rect.right - chipWidth, _rect.top + line}, tagGlyph, text.tag, tagColor);
                      if (chipWidth > 0.0f)
                      {
                        DrawChip(_ui, {_rect.right - chipWidth, _rect.top, _rect.right, _rect.top + line}, text.chip, tagColor);
                      }
                      _ui.Label({_rect.left, _rect.top + line + spacing * 0.25f, _rect.right, _rect.bottom}, text.title, _ui.Heading(),
                                theme.text);
                    }});

  if (!decision || reading == nullptr || region == nullptr)
  {
    // Every other card: its sentence, then what its kind has.
    if (!text.body.empty())
    {
      blocks.push_back(TextBlock(_ui, text.body, _ui.Body(), theme.text, width));
    }
    if (_card.kind == CardKind::Operation)
    {
      if (const CommonLogic::OrderRecord* record = _feed.view->FindOrder(_card.order); record != nullptr)
      {
        for (const CommonLogic::Expectation& mark : record->expected)
        {
          const std::wstring row = mark.heard.has_value()
                                     ? std::format(L"● It {} — heard {}{}", MomentName(mark.moment), ClockText(*mark.heard, _feed.now),
                                                   mark.failed ? L": it could not be done" : L"")
                                     : std::format(L"○ It {} — due here {}{}", MomentName(mark.moment), ClockText(mark.due, _feed.now),
                                                   mark.due < _feed.now ? L" · Overdue" : L"");
          blocks.push_back(TextBlock(_ui, row, _ui.Body(), theme.text, width));
        }
      }
    }
    if (_card.kind == CardKind::LastTransmission)
    {
      const std::span<const CommonLogic::LastTransmissionReading> last = _feed.view->LastTransmissions();
      if (_card.lastTransmission < last.size())
      {
        const CommonLogic::LastTransmission& transmission = last[_card.lastTransmission].transmission;
        blocks.push_back(TextBlock(
          _ui,
          std::format(L"Heard {}: {} points came; {} materials and {} propellant were taken; {} points of the garrison were lost.",
                      ClockText(last[_card.lastTransmission].received, _feed.now), transmission.attackerPoints,
                      TenthsText(transmission.materialsTakenTenths), TenthsText(transmission.propellantTakenTenths),
                      transmission.garrisonLostPoints),
          _ui.Body(), theme.text, width));
      }
    }
    if ((_card.kind == CardKind::RaidOver || _card.kind == CardKind::Situation) && region != nullptr)
    {
      for (const std::size_t index : _card.situations)
      {
        if (index >= readings.size())
        {
          continue;
        }
        const CommonLogic::Situation& situation = readings[index].report.situation;
        if (situation.applied.has_value())
        {
          blocks.push_back(
            TextBlock(_ui,
                      std::format(L"Why: {} '{}' for {} in {}.", situation.byOrder ? L"your order" : L"your standing order",
                                  AnswerName(*situation.applied),
                                  SituationTitle(situation.about.kind, SubjectText(*_feed.system, situation.about, _feed.view),
                                                 RegionName(_feed, _card.region)),
                                  RegionName(_feed, _card.region)),
                      _ui.Body(), theme.text, width));
        }
      }
    }
    // A report's two clocks, read-only, and the way to its standing orders and its figures.
    if (_card.kind == CardKind::Situation && reading != nullptr)
    {
      if (const std::optional<CommonLogic::Ledger> ledger = LedgerOf(_feed, _card.situations.front()); ledger.has_value())
      {
        const CommonLogic::DelayBar bar = CommonLogic::DelayBarModel(*ledger, _feed.now, std::nullopt, false);
        const std::wstring there = SubjectText(*_feed.system, reading->report.situation.about, _feed.view);
        const std::wstring here = WhereText(_feed);
        const bool keyed = _ui.Class() == NeuronClient::SizeClass::OneColumn;
        blocks.push_back({DelayBarView::Height(_ui, width, bar, {there, here}, keyed),
                          [this, &_ui, bar = bar, there = there, here = here, keyed](const Rect& _rect)
                          { static_cast<void>(m_bar.Show(_ui, NeuronClient::MakeId("briefing-bar"), _rect, bar, {there, here}, keyed)); }});
      }
      blocks.push_back({target, [this, &_ui, &_result, region = _card.region](const Rect& _rect)
                        {
                          const float buttonWidth = std::min(_ui.Pixels(BUTTON_MILLIMETERS), (_rect.Width() - _ui.SpacingPixels()) * 0.5f);
                          const Rect change = {_rect.left, _rect.top, _rect.left + buttonWidth, _rect.bottom};
                          _result.changeStandingShown = change;
                          if (_ui.Button(NeuronClient::MakeId("briefing-change"), change, L"Change standing orders"))
                          {
                            _result.openRegions = true;
                            _result.standingOrdersOf = region;
                          }
                          const float left = _rect.left + buttonWidth + _ui.SpacingPixels();
                          if (_ui.Button(NeuronClient::MakeId("briefing-compare"), {left, _rect.top, left + buttonWidth, _rect.bottom},
                                         L"Compare outcomes"))
                          {
                            m_comparing = true;
                          }
                        }});
    }
    m_cardHeight = ShowBlocks(_ui, NeuronClient::MakeId("briefing-card-page"), inside, blocks, m_cardFirst);
    return;
  }

  // The decision card (Interface.md 5.4).
  const CommonLogic::Situation& situation = reading->report.situation;
  const KnownDoctrine known = KnownDoctrineOf(*region, *_feed.view);
  const CommonLogic::SituationKind kind = situation.about.kind;
  const CommonLogic::Response standing = known.doctrine.AnswerTo(kind);
  const std::wstring regionName = RegionName(_feed, _card.region);
  const std::wstring place = SubjectText(*_feed.system, situation.about, _feed.view);
  const CommonLogic::CompareInputs inputs = CommonLogic::CompareInputsFor(*_feed.view, situation, region->governor, known.odds);
  const std::array<CommonLogic::AnswerComparison, CommonLogic::RESPONSES_PER_SITUATION> compared = CommonLogic::CompareAnswers(inputs);
  const std::array<CommonLogic::Response, CommonLogic::RESPONSES_PER_SITUATION> responses = CommonLogic::ResponsesTo(kind);
  if (!needs && !m_chosen.has_value())
  {
    // On "Yours to change", the standing order is chosen when the card opens.
    for (std::size_t index = 0; index < responses.size(); ++index)
    {
      if (responses[index] == standing)
      {
        m_chosen = index;
      }
    }
  }

  // 2. The situation, in a sentence or two, with its light-age chip.
  std::wstring sentence;
  if (_card.kind == CardKind::Raid)
  {
    if (inputs.enemyLowPoints.has_value() && inputs.enemyHighPoints.has_value())
    {
      sentence = std::format(L"Strength {} to {}", *inputs.enemyLowPoints, *inputs.enemyHighPoints);
      if (situation.observation.has_value() && situation.observation->brightness == CommonLogic::Brightness::HardBurn)
      {
        sentence += L", burning hard";
      }
      if (situation.observation.has_value())
      {
        sentence += std::format(L", seen {} there", ClockText(situation.observation->lightLeft, _feed.now));
      }
      sentence += L". ";
    }
    std::wstring reach;
    for (std::size_t index = 0; index < _card.situations.size(); ++index)
    {
      if (_card.situations[index] >= readings.size())
      {
        continue;
      }
      const CommonLogic::Situation& each = readings[_card.situations[index]].report.situation;
      const CommonLogic::ArrivalBound arrival = CommonLogic::ArrivalBoundOf(*_feed.view, each, *_feed.system);
      reach += std::format(L"{}{} from {}", reach.empty() ? L"" : (index + 1 == _card.situations.size() ? L" and " : L", "),
                           SubjectText(*_feed.system, each.about, _feed.view), ClockText(arrival.at, _feed.now));
    }
    sentence += std::format(L"Could reach {}.", reach);
  }
  else
  {
    sentence = text.body;
  }
  blocks.push_back(TextBlock(_ui, sentence, _ui.Body(), theme.text, width));
  if (const std::optional<LightAge> age = LightAgeOf(_feed, _card.situations.front()); age.has_value())
  {
    const std::wstring chip = std::format(L"{} old", DurationText(age->light));
    const NeuronClient::Size size = _ui.TimeChipSize(chip);
    const std::wstring said =
      std::format(L"Seen there at {}. Heard here at {}. News from {} takes {} to reach you.", ClockText(age->seen, _feed.now),
                  ClockText(age->heard, _feed.now), regionName, DurationText(age->light));
    blocks.push_back({size.height, [&_ui, &_result, chip = chip, said = said, size](const Rect& _rect)
                      {
                        const Rect visual = {_rect.left, _rect.top, _rect.left + size.width, _rect.bottom};
                        const NeuronClient::WidgetId popover = NeuronClient::MakeId("briefing-age-popover");
                        if (_ui.TimeChip(NeuronClient::MakeId("briefing-age"), visual, chip))
                        {
                          _ui.OpenPopover(popover);
                        }
                        const float popoverWidth = std::min(_ui.Pixels(LINK_MILLIMETERS), _ui.Bounds().Width() * 0.8f);
                        _ui.Popover(popover, visual, {popoverWidth, _ui.Measure(said, _ui.Body(), popoverWidth).height},
                                    [said = said](NeuronClient::Ui& _inner, const Rect& _inside)
                                    { _inner.Label(_inside, said, _inner.Body(), _inner.Colors().text); });
                        _result.chipShown = visual;
                      }});
  }

  // 3. Why it is yours to change, and what you have there: folded under one link on a phone.
  std::wstring why;
  if (!needs && _card.decideBy.has_value())
  {
    why = std::format(L"This came up with less than {} hours' warning, which is shorter than the time between visits, so {}'s standing "
                      L"order handles it. You can still change that order until {}.",
                      CommonLogic::SHORT_WINDOW_HOURS, regionName, ClockText(*_card.decideBy, _feed.now));
  }
  std::wstring have = HaveThereText(_feed, situation, region->governor);
  if (!_card.help.empty() && _card.help.front() < readings.size())
  {
    have += std::format(L" Help: standing orders {}.",
                        AnswerVerb(known.doctrine.AnswerTo(readings[_card.help.front()].report.situation.about.kind)));
  }
  const bool phone = _ui.Class() == NeuronClient::SizeClass::OneColumn;
  if (phone && !m_whyOpen)
  {
    const std::wstring link = needs ? L"What you have there ›" : L"Why is this yours to change? ›";
    blocks.push_back(
      {target, [this, &_ui, link = link](const Rect& _rect)
       {
         if (_ui.Button(NeuronClient::MakeId("briefing-why"),
                        {_rect.left, _rect.top, std::min(_rect.right, _rect.left + _ui.Pixels(LINK_MILLIMETERS)), _rect.bottom}, link,
                        Emphasis::Quiet))
         {
           m_whyOpen = true;
         }
       }});
  }
  else
  {
    if (!why.empty())
    {
      blocks.push_back(TextBlock(_ui, why, _ui.Body(), theme.mutedText, width));
    }
    blocks.push_back(TextBlock(_ui, have, _ui.Body(), theme.text, width));
  }

  // 4 and 5. The question and the answers.
  blocks.push_back(TextBlock(_ui, QuestionOf(kind, place, regionName), Bold(_ui), theme.text, width));
  std::array<std::wstring, CommonLogic::RESPONSES_PER_SITUATION> details;
  std::array<NeuronClient::OptionDesc, CommonLogic::RESPONSES_PER_SITUATION> options;
  std::array<bool, CommonLogic::RESPONSES_PER_SITUATION> wouldNotFight{};
  for (std::size_t index = 0; index < responses.size(); ++index)
  {
    const CommonLogic::Response response = responses[index];
    const auto comparison = std::ranges::find(compared, response, &CommonLogic::AnswerComparison::response);
    const bool chosen = m_chosen == index;
    std::optional<std::wstring> now;
    if (comparison != compared.end())
    {
      now = NowLine(*comparison, inputs, place, !chosen);
    }
    if (chosen)
    {
      details[index] = std::format(L"Does: {}\nRisk: {}", AnswerDoes(response, place, regionName), AnswerRisk(response, place, regionName));
      if (now.has_value())
      {
        details[index] += L"\n" + *now;
      }
    }
    else
    {
      details[index] = now.value_or(std::wstring(AnswerLine(response)));
    }
    wouldNotFight[index] = now.has_value();
    options[index] = {AnswerName(response), details[index], response == standing ? L"Standing order" : L"",
                      response == standing ? Glyph::Shield : Glyph::None, true};
  }
  // One block an answer, so that a page never holds part of the group and every answer is whole
  // on some page above the pinned footer.
  for (std::size_t index = 0; index < responses.size(); ++index)
  {
    blocks.push_back(
      {_ui.OptionHeight(options[index], width),
       [this, &_ui, &_result, option = options[index], index, stays = wouldNotFight[index]](const Rect& _rect)
       {
         if (_ui.Option(NeuronClient::ChildId(NeuronClient::MakeId("briefing-answers"), index), _rect, option, m_chosen == index))
         {
           m_chosen = index;
         }
         if (stays)
         {
           _result.wouldNotFight = _rect;
         }
         // The drill's coach mark points at the answers: the answers drawn on this page together.
         const Rect shown = _result.answersShown.value_or(_rect);
         _result.answersShown = Rect{std::min(shown.left, _rect.left), std::min(shown.top, _rect.top), std::max(shown.right, _rect.right),
                                     std::max(shown.bottom, _rect.bottom)};
       }});
    if (index == 0)
    {
      // The question and its first answer are one block, so that a page never ends on the question.
      Block answer = std::move(blocks.back());
      blocks.pop_back();
      Block question = std::move(blocks.back());
      const float below = question.height + spacing * 0.5f;
      const float joined = below + answer.height;
      blocks.back() = {joined, [below, asked = std::move(question), first = std::move(answer)](const Rect& _rect)
                       {
                         asked.draw({_rect.left, _rect.top, _rect.right, _rect.top + asked.height});
                         first.draw({_rect.left, _rect.top + below, _rect.right, _rect.bottom});
                       }};
    }
  }

  // 5a. A raid that needs you: a different answer for one place (Interface.md 5.4). Each place
  // follows the answer chosen above until one of its own is chosen.
  const bool perPlace = needs && _card.kind == CardKind::Raid && _card.situations.size() > 1;
  if (perPlace && !m_perPlaceOpen)
  {
    blocks.push_back(
      {target, [this, &_ui](const Rect& _rect)
       {
         if (_ui.Button(NeuronClient::MakeId("briefing-per-place"),
                        {_rect.left, _rect.top, std::min(_rect.right, _rect.left + _ui.Pixels(LINK_MILLIMETERS)), _rect.bottom},
                        L"Different answer for one place…", Emphasis::Quiet))
         {
           m_perPlaceOpen = true;
         }
       }});
  }
  else if (perPlace)
  {
    std::vector<std::wstring_view> names;
    names.reserve(responses.size());
    for (const CommonLogic::Response response : responses)
    {
      names.push_back(AnswerName(response));
    }
    for (std::size_t slot = 0; slot < _card.situations.size(); ++slot)
    {
      const std::size_t index = _card.situations[slot];
      if (index >= readings.size())
      {
        continue;
      }
      const std::wstring name = SubjectText(*_feed.system, readings[index].report.situation.about, _feed.view);
      const auto own = m_perPlace.find(index);
      const std::wstring said = own != m_perPlace.end() || !m_chosen.has_value() ? name : std::format(L"{} (as above)", name);
      // The place's name and its answers are one block, so that a page never parts them.
      const float named = HeightOf(_ui, said, _ui.Body(), width);
      blocks.push_back({named + target, [this, &_ui, names = names, said = said, named, index, slot, theme](const Rect& _rect)
                        {
                          _ui.Label(_rect, said, _ui.Body(), theme.mutedText);
                          const auto found = m_perPlace.find(index);
                          std::size_t selected = found != m_perPlace.end() ? found->second : m_chosen.value_or(names.size());
                          if (_ui.Choice(NeuronClient::ChildId(NeuronClient::MakeId("briefing-place-answer"), slot),
                                         {_rect.left, _rect.top + named, _rect.right, _rect.bottom}, names, selected))
                          {
                            m_perPlace[index] = selected;
                          }
                        }});
    }
  }

  // 6. If you do nothing.
  std::wstring nothing;
  if (needs)
  {
    nothing = std::format(L"If you don't decide by {}, standing orders will {} at {}{}.",
                          _card.decideBy.has_value() ? ClockText(*_card.decideBy, _feed.now) : std::wstring(L"then"), AnswerVerb(standing),
                          place, situation.actBy.has_value() ? L" at " + ClockText(*situation.actBy, _feed.now) : std::wstring());
  }
  else
  {
    std::wstring clauses;
    for (std::size_t index = 0; index < _card.situations.size(); ++index)
    {
      if (_card.situations[index] >= readings.size())
      {
        continue;
      }
      const CommonLogic::Situation& each = readings[_card.situations[index]].report.situation;
      clauses += std::format(L"{}at {}{}", clauses.empty() ? L"" : L" and ", SubjectText(*_feed.system, each.about, _feed.view),
                             each.actBy.has_value() ? L" at " + ClockText(*each.actBy, _feed.now) : std::wstring());
    }
    nothing = std::format(L"If you do nothing: standing orders {} {}.", AnswerVerb(standing), clauses);
  }
  {
    const float bar = _ui.Pixels(1.0);
    const float textHeight = HeightOf(_ui, nothing, _ui.Body(), width - bar * 3.0f);
    blocks.push_back({textHeight, [&_ui, nothing = nothing, bar = bar, theme](const Rect& _rect)
                      {
                        _ui.Draw().FillRect({_rect.left, _rect.top, _rect.left + bar, _rect.bottom}, theme.standing);
                        _ui.Label({_rect.left + bar * 3.0f, _rect.top, _rect.right, _rect.bottom}, nothing, _ui.Body(), theme.text);
                      }});
  }

  // 7. The delay bar.
  if (const std::optional<CommonLogic::Ledger> ledger = LedgerOf(_feed, _card.situations.front()); ledger.has_value())
  {
    const CommonLogic::DelayBar bar = CommonLogic::DelayBarModel(*ledger, _feed.now, _card.decideBy, !needs);
    const std::wstring here = WhereText(_feed);
    blocks.push_back({DelayBarView::Height(_ui, width, bar, {place, here}, phone),
                      [this, &_ui, &_result, bar = bar, place = place, here = here, phone](const Rect& _rect)
                      {
                        static_cast<void>(m_bar.Show(_ui, NeuronClient::MakeId("briefing-bar"), _rect, bar, {place, here}, phone));
                        _result.barShown = _rect;
                      }});
  }

  // 8. Make it standing, on "Needs you".
  if (needs)
  {
    const std::wstring label = std::format(L"Also make this {}'s standing order", regionName);
    blocks.push_back({target, [this, &_ui, label = label](const Rect& _rect)
                      {
                        static_cast<void>(_ui.Toggle(NeuronClient::MakeId("briefing-make-standing"), _rect, label, m_makeStanding,
                                                     NeuronClient::ToggleLook::Switch));
                      }});
  }

  // 10. Compare outcomes, and the map.
  blocks.push_back({target, [this, &_ui, &_result](const Rect& _rect)
                    {
                      const float buttonWidth = std::min(_ui.Pixels(BUTTON_MILLIMETERS), (_rect.Width() - _ui.SpacingPixels()) * 0.5f);
                      if (_ui.Button(NeuronClient::MakeId("briefing-compare"),
                                     {_rect.left, _rect.top, _rect.left + buttonWidth, _rect.bottom}, L"Compare outcomes"))
                      {
                        m_comparing = true;
                      }
                      const float left = _rect.left + buttonWidth + _ui.SpacingPixels();
                      if (_ui.Button(NeuronClient::MakeId("briefing-map"), {left, _rect.top, left + buttonWidth, _rect.bottom},
                                     L"Show on map", Emphasis::Quiet))
                      {
                        _result.showOnMap = true;
                      }
                    }});

  m_cardHeight = ShowBlocks(_ui, NeuronClient::MakeId("briefing-card-page"), inside, blocks, m_cardFirst);

  // 9. The primary button, which says what it will send. A decision card has its footer pinned above.
  if (!footer.has_value())
  {
    return;
  }
  const Rect foot = footer.value_or(NeuronClient::FooterLayout{}).footer;
  const Rect primary = {foot.left, foot.top, foot.right, foot.top + target};
  const Rect note = {foot.left, primary.bottom + spacing * 0.5f, foot.right, foot.bottom};
  const std::optional<CommonLogic::Response> chosen =
    m_chosen.has_value() && *m_chosen < responses.size() ? std::optional(responses[*m_chosen]) : std::nullopt;
  CommonLogic::OrderRequest request;
  request.recipient = region->region;
  request.premise = situation.about;
  std::wstring label;
  std::wstring below;
  if (needs)
  {
    if (!chosen.has_value())
    {
      label = L"Choose an answer";
    }
    else
    {
      label = std::format(L"Send: {}", AnswerName(*chosen));
      request.kind = CommonLogic::OrderKind::Answer;
      request.response = *chosen;
      if (_card.situations.size() > 1)
      {
        below = SendNote(_card, _feed, _orders, request, regionName);
      }
      else if (const std::optional<CommonLogic::OrderMoments> moments = _orders.Draft(request); moments.has_value())
      {
        below = std::format(L"Arrives there {}. You hear the result from {}.", ClockText(moments->lands, _feed.now),
                            ClockText(moments->resultKnown, _feed.now));
      }
    }
  }
  else if (chosen == standing)
  {
    label = L"Keep standing orders";
    below = L"Keeping sends nothing.";
  }
  else if (chosen.has_value())
  {
    label = std::format(L"Change standing order to: {}", AnswerName(*chosen));
    request.kind = CommonLogic::OrderKind::SetStandingAnswer;
    request.response = *chosen;
    if (const std::optional<CommonLogic::OrderMoments> moments = _orders.Draft(request); moments.has_value())
    {
      below = std::format(L"Arrives at {} {}, before standing orders act. It applies to this raid and to every one after it.", regionName,
                          ClockText(moments->lands, _feed.now));
    }
  }
  if (needs && !chosen.has_value())
  {
    // Disabled until an answer is chosen: drawn, and not a target.
    _ui.Draw().FillRect(primary, theme.raised, _ui.Pixels(1.2));
    NeuronClient::TextStyle style = Bold(_ui);
    style.align = NeuronClient::TextAlign::Center;
    const float height = _ui.Measure(label, style, primary.Width()).height;
    _ui.Draw().Text(label, style, {primary.left, primary.Center().y - height * 0.5f, primary.right, primary.Center().y + height * 0.5f},
                    theme.mutedText);
  }
  else if (_ui.Button(NeuronClient::MakeId("briefing-send"), primary, label, Emphasis::Primary) && chosen.has_value())
  {
    if (!needs && chosen == standing)
    {
      m_kept.insert(KeyOf(_card));
      m_open.reset();
      m_cardShown = false;
    }
    else if (needs)
    {
      // One order per threatened place, each with its own premise, so that each lapses on its own (D41).
      for (const std::size_t index : _card.situations)
      {
        if (index < readings.size())
        {
          CommonLogic::OrderRequest each = request;
          each.premise = readings[index].report.situation.about;
          if (const auto own = m_perPlace.find(index); own != m_perPlace.end() && own->second < responses.size())
          {
            each.response = responses[own->second];
          }
          if (_orders.Submit(each).has_value())
          {
            ++_result.ordersSent;
          }
        }
      }
      if (m_makeStanding)
      {
        request.kind = CommonLogic::OrderKind::SetStandingAnswer;
        request.premise = situation.about;
        if (_orders.Submit(request).has_value())
        {
          ++_result.ordersSent;
        }
      }
      m_open.reset();
      m_cardShown = false;
    }
    else if (_orders.Submit(request).has_value())
    {
      ++_result.ordersSent;
      m_open.reset();
      m_cardShown = false;
    }
  }
  if (!below.empty())
  {
    _ui.Label(note, below, _ui.Body(), theme.mutedText);
  }
}

void BriefingScreen::ShowComparison(NeuronClient::Ui& _ui, const Rect& _area, const BriefingCard& _card, const SeatFeed& _feed)
{
  const NeuronClient::Theme& theme = _ui.Colors();
  const std::span<const CommonLogic::SituationReading> readings = _feed.view->Situations();
  const CommonLogic::BriefRegion* region = FindRegion(*_feed.brief, _card.region);
  _ui.Panel(_area);
  const Rect inside = _area.Inflated(-_ui.Pixels(CARD_PADDING_MILLIMETERS));
  const float width = inside.Width();
  std::vector<Block> blocks;
  blocks.push_back(TextBlock(_ui, L"Compare outcomes", _ui.Heading(), theme.text, width));

  // 1. The clocks, as the ledger's rows, for each place the card stands for.
  for (const std::size_t index : _card.situations)
  {
    if (index >= readings.size())
    {
      continue;
    }
    const CommonLogic::Situation& situation = readings[index].report.situation;
    const std::wstring subject = SubjectText(*_feed.system, situation.about, _feed.view);
    blocks.push_back(TextBlock(_ui,
                               std::format(L"{}: {}", RegionName(_feed, _card.region),
                                           SituationTitle(situation.about.kind, subject, RegionName(_feed, _card.region))),
                               Bold(_ui), theme.text, width));
    if (const std::optional<CommonLogic::Ledger> ledger = LedgerOf(_feed, index); ledger.has_value())
    {
      blocks.push_back(LedgerBlock(_ui, LedgerText(*ledger, _feed.now, subject), width));
    }
  }

  // 2. The answers side by side: what the rules compute, and nothing else.
  if (!_card.situations.empty() && _card.situations.front() < readings.size() && region != nullptr)
  {
    const CommonLogic::Situation& situation = readings[_card.situations.front()].report.situation;
    const KnownDoctrine known = KnownDoctrineOf(*region, *_feed.view);
    const CommonLogic::CompareInputs inputs = CommonLogic::CompareInputsFor(*_feed.view, situation, region->governor, known.odds);
    const std::wstring place = SubjectText(*_feed.system, situation.about, _feed.view);
    std::wstring fixed;
    if (const std::optional<CommonLogic::Ledger> ledger = LedgerOf(_feed, _card.situations.front()); ledger.has_value())
    {
      for (const CommonLogic::LedgerRow& row : ledger->rows)
      {
        if ((row.event == CommonLogic::LedgerEvent::Arrived || row.event == CommonLogic::LedgerEvent::Falls) && row.there.has_value())
        {
          fixed += std::format(L"{}{} {}", fixed.empty() ? L"" : L"; ",
                               row.event == CommonLogic::LedgerEvent::Arrived ? L"they could arrive from" : L"it can fall from",
                               ClockText(*row.there, _feed.now));
        }
      }
    }
    for (const CommonLogic::AnswerComparison& answer : CommonLogic::CompareAnswers(inputs))
    {
      std::wstring rows =
        std::format(L"{}\nWhat leaves: {}", AnswerName(answer.response),
                    answer.leavingPoints > 0 ? std::format(L"{} point{}", answer.leavingPoints, answer.leavingPoints == 1 ? L"" : L"s")
                                             : std::wstring(L"nothing"));
      if (answer.ownPoints.has_value())
      {
        std::wstring band = L"a strength not seen";
        if (inputs.enemyLowPoints.has_value() && inputs.enemyHighPoints.has_value())
        {
          band = std::format(L"{} to {}", *inputs.enemyLowPoints, *inputs.enemyHighPoints);
        }
        rows += std::format(L"\nThe odds now: {}{} against {}", *answer.ownPoints, answer.dugIn ? L" (dug in)" : L"", band);
        rows += std::format(L", your limit {}", FightLimitPhrase(inputs.limit));
        if (answer.wouldFight.has_value())
        {
          rows += *answer.wouldFight ? L": would fight" : L": would refuse";
        }
      }
      if (answer.priceMaterials.has_value())
      {
        rows += std::format(L"\nWhat it costs: {} materials", *answer.priceMaterials);
      }
      else if (answer.response == CommonLogic::Response::StandTo)
      {
        rows += std::format(L"\nWhat it costs: a quarter of {}'s output until it ends", place);
      }
      if (!fixed.empty())
      {
        rows += L"\nWhat it cannot change: " + fixed;
      }
      blocks.push_back(TextBlock(_ui, rows, _ui.Body(), theme.text, width));
    }
  }
  static_cast<void>(ShowBlocks(_ui, NeuronClient::MakeId("briefing-compare-page"), inside, blocks, m_cardFirst));
}

} // namespace GameApp
