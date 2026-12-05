#include "pch.h"

#include "RegionsScreen.h"

#include "Catalogue.h"
#include "Fight.h"
#include "Ledger.h"
#include "MapMarks.h"
#include "Order.h"
#include "PlaceView.h"
#include "PlainWords.h"
#include "SeatReading.h"
#include "SeatText.h"

#include <algorithm>
#include <array>
#include <cmath>
#include <cstddef>
#include <cstdint>
#include <cwctype>
#include <format>
#include <iterator>
#include <optional>
#include <span>
#include <string>
#include <string_view>
#include <utility>
#include <vector>

namespace GameApp
{

namespace
{

constexpr std::array<CommonLogic::AcceptedOdds, 4> FIGHT_LIMITS = {CommonLogic::AcceptedOdds::Evens, CommonLogic::AcceptedOdds::ThreeToTwo,
                                                                   CommonLogic::AcceptedOdds::TwoToOne, CommonLogic::AcceptedOdds::Any};

/// The ladder's share of the width when the region stands beside it.
constexpr float LADDER_SHARE = 0.42f;

/// The light badge grows with the logarithm of the delay, from a second to a day (Interface.md 6.1).
constexpr double BADGE_GROWTH_MILLIMETERS = 12.0;
constexpr double SECONDS_PER_DAY = 86'400.0;

/// From this width the Standing orders page sets its sections two abreast.
constexpr double TWO_COLUMNS_MILLIMETERS = 150.0;

[[nodiscard]] CommonLogic::SimDuration LightFrom(const SeatFeed& _feed, const CommonLogic::BriefRegion& _region)
{
  return _feed.LinkTo(_region).Lands(*_feed.system, _feed.now) - _feed.now;
}

[[nodiscard]] bool InRegion(const CommonLogic::BriefRegion& _region, CommonLogic::BodyId _body) noexcept
{
  return _body == _region.governor || std::ranges::any_of(_region.settlements, [_body](const CommonLogic::BriefSettlement& _settlement)
                                                          { return _settlement.body == _body; });
}

/// The seat's own forces last heard in _region: docked at one of its bodies, or bound for one.
[[nodiscard]] std::vector<const CommonLogic::ForceReading*> ForcesIn(const SeatFeed& _feed, const CommonLogic::BriefRegion& _region)
{
  std::vector<const CommonLogic::ForceReading*> forces;
  for (const CommonLogic::ForceReading& reading : _feed.view->OwnForces())
  {
    const CommonLogic::BodyId where = reading.report.flight.has_value() ? reading.report.flight->to : reading.report.body;
    if (InRegion(_region, where))
    {
      forces.push_back(&reading);
    }
  }
  return forces;
}

[[nodiscard]] std::wstring ForceName(const SeatFeed& _feed, const CommonLogic::ForceReading& _reading)
{
  const CommonLogic::BriefForce* force = FindForce(*_feed.brief, _reading.report.force);
  return force != nullptr ? Widen(force->name) : std::format(L"force {}", _reading.report.force.index);
}

/// "The Vesper Guard 3" on a card.
[[nodiscard]] std::wstring ForceShort(const SeatFeed& _feed, const CommonLogic::ForceReading& _reading)
{
  return std::format(L"{} {}", ForceName(_feed, _reading), _reading.report.strengthPoints);
}

/// "The Vesper Guard · strength 3 · at Vesper Works · as of 07:00" in a region.
[[nodiscard]] std::wstring ForceLong(const SeatFeed& _feed, const CommonLogic::ForceReading& _reading)
{
  const std::wstring where = _reading.report.flight.has_value()
                               ? std::format(L"bound for {}", BodyName(*_feed.system, _reading.report.flight->to))
                               : std::format(L"at {}", BodyName(*_feed.system, _reading.report.body));
  std::wstring text = std::format(L"{} · strength {} · {} · as of {}", Capitalized(ForceName(_feed, _reading)),
                                  _reading.report.strengthPoints, where, ClockText(_reading.asOf, _feed.now));
  const CommonLogic::BriefForce* force = FindForce(*_feed.brief, _reading.report.force);
  if (force != nullptr && IsPresumed(force->command, _feed.view->Orders(), _feed.now))
  {
    text += L" · not yet confirmed";
  }
  return text;
}

/// "Materials 120.0 · propellant 50.0 · as of 07:00, 5 min old", or "no report yet".
[[nodiscard]] std::wstring StoresText(const SeatFeed& _feed, const CommonLogic::BriefRegion& _region)
{
  std::wstring figures;
  std::optional<CommonLogic::SimTime> oldest;
  for (const CommonLogic::BriefPool& pool : _region.pools)
  {
    for (const CommonLogic::PoolReading& reading : _feed.view->Pools())
    {
      if (reading.report.pool != pool.pool)
      {
        continue;
      }
      figures +=
        std::format(L"{}{} {}", figures.empty() ? L"" : L" · ",
                    figures.empty() ? Capitalized(std::wstring(ResourceName(pool.resource))) : std::wstring(ResourceName(pool.resource)),
                    TenthsText(reading.report.amountTenths));
      oldest = oldest.has_value() ? std::min(*oldest, reading.asOf) : reading.asOf;
    }
  }
  if (!oldest.has_value())
  {
    return L"No report yet";
  }
  return std::format(L"{} · as of {}, {} old", figures, ClockText(*oldest, _feed.now), DurationText(_feed.now - *oldest));
}

/// A settlement's line: "Vesper Works — on its own: help 4 days 10 h away", and its siege.
[[nodiscard]] std::wstring PlaceText(const SeatFeed& _feed, const CommonLogic::BriefRegion& _region,
                                     const CommonLogic::BriefSettlement& _settlement, std::span<const CommonLogic::BodyId> _helpers)
{
  std::wstring text =
    std::format(L"{} — {}", BodyName(*_feed.system, _settlement.body), PlainBudgetText(BudgetOf(_feed, _region, _settlement, _helpers)));
  if (const CommonLogic::SettlementReading* reading = _feed.view->FindSettlement(_settlement.body);
      reading != nullptr && reading->report.siegeSince.has_value())
  {
    text += std::format(L"; under siege since {}", ClockText(*reading->report.siegeSince, _feed.now));
  }
  return text;
}

/// The shape that leads a place's line: a disc holds without you, a square can be reached, a ring
/// is on its own.
[[nodiscard]] NeuronClient::Glyph PlaceGlyph(const CommonLogic::ResponseBudget& _budget) noexcept
{
  switch (_budget.line)
  {
  case CommonLogic::ResponseLine::HoldsWithoutYou:
    return NeuronClient::Glyph::Disc;
  case CommonLogic::ResponseLine::InReach:
    return NeuronClient::Glyph::Square;
  case CommonLogic::ResponseLine::CannotBeRelieved:
    return NeuronClient::Glyph::Ring;
  }
  return NeuronClient::Glyph::Ring;
}

/// A region's status in words, with its shape and colour (Interface.md 6.1).
struct Status
{
  NeuronClient::Glyph glyph = NeuronClient::Glyph::Shield;
  std::wstring word;
  NeuronClient::Color color;
};

[[nodiscard]] Status StatusOf(const NeuronClient::Ui& _ui, const SeatFeed& _feed, const CommonLogic::BriefRegion& _region)
{
  const NeuronClient::Theme& theme = _ui.Colors();
  for (const CommonLogic::BriefSettlement& settlement : _region.settlements)
  {
    if (const CommonLogic::SettlementReading* reading = _feed.view->FindSettlement(settlement.body);
        reading != nullptr && reading->report.siegeSince.has_value())
    {
      return {NeuronClient::Glyph::Triangle, std::format(L"Under siege: {}", BodyName(*_feed.system, settlement.body)), theme.warning};
    }
  }
  bool anyOpen = false;
  CommonLogic::SituationKind open = CommonLogic::SituationKind::UnknownContactInbound;
  for (const CommonLogic::SituationReading& reading : _feed.view->Situations())
  {
    const CommonLogic::Situation& situation = reading.report.situation;
    if (reading.report.region != _region.region || situation.ended.has_value())
    {
      continue;
    }
    // Raiders come first: a contact heading for the region is what its status is about.
    if (!anyOpen || situation.about.kind == CommonLogic::SituationKind::UnknownContactInbound)
    {
      open = situation.about.kind;
    }
    anyOpen = true;
  }
  if (anyOpen)
  {
    return {NeuronClient::Glyph::Diamond, std::wstring(SituationStatus(open)), theme.needs};
  }
  return {NeuronClient::Glyph::Shield, L"Quiet", theme.standing};
}

/// "Changing to Scout them · in force there 12:05, confirmed here 17:05".
[[nodiscard]] std::wstring InFlightText(const DoctrineChange& _change, CommonLogic::SimTime _now)
{
  const std::wstring_view what =
    _change.kind == CommonLogic::OrderKind::SetAcceptedOdds ? FightLimitName(_change.odds) : AnswerName(_change.response);
  return std::format(L"Changing to {} · in force there {}, confirmed here {}", what, ClockText(_change.inForceThere, _now),
                     ClockText(_change.confirmedHere, _now));
}

/// The light badge: a pill with the delay, longer for a longer delay. Returns its width.
float LightBadge(NeuronClient::Ui& _ui, float _right, float _top, CommonLogic::SimDuration _light, bool _draw)
{
  // Inside a neighbourhood the delay is seconds; at the seat's own place it is none.
  std::wstring text = _light < CommonLogic::SimDuration::Seconds(1) ? std::wstring(L"here") : DurationText(_light);
  const NeuronClient::TextStyle body = _ui.Body();
  const NeuronClient::Size size = _ui.Measure(text, body, 1.0e6f);
  const double seconds = std::max(1.0, _light.InSeconds());
  const double growth = std::clamp(std::log(seconds) / std::log(SECONDS_PER_DAY), 0.0, 1.0);
  const float padding = _ui.SpacingPixels();
  const float width = size.width + 2.0f * padding + _ui.Pixels(BADGE_GROWTH_MILLIMETERS * growth);
  if (_draw)
  {
    const NeuronClient::Rect pill = {_right - width, _top, _right, _top + size.height + padding * 0.5f};
    _ui.Draw().FillRect(pill, _ui.Colors().accent.WithAlpha(0.22f), pill.Height() * 0.5f);
    _ui.Draw().StrokeRect(pill, _ui.Colors().accent.WithAlpha(0.6f), 1.0f, pill.Height() * 0.5f);
    _ui.Draw().Text(text, body, {pill.left + padding, pill.top + padding * 0.25f, pill.right - padding, pill.bottom}, _ui.Colors().text);
  }
  return width;
}

/// A line of text that is measured first and drawn later at its place: its height at _width.
[[nodiscard]] float TextHeight(const NeuronClient::Ui& _ui, std::wstring_view _text, const NeuronClient::TextStyle& _style, float _width)
{
  return _ui.Measure(_text, _style, _width).height;
}

[[nodiscard]] NeuronClient::TextStyle Bold(const NeuronClient::Ui& _ui)
{
  NeuronClient::TextStyle bold = _ui.Body();
  bold.weight = NeuronClient::FontWeight::Bold;
  return bold;
}

} // namespace

std::vector<const CommonLogic::BriefRegion*> RegionsScreen::Ladder(const SeatFeed& _feed)
{
  std::vector<const CommonLogic::BriefRegion*> ladder;
  if (!_feed.Ready())
  {
    return ladder;
  }
  for (const CommonLogic::BriefRegion& region : _feed.brief->regions)
  {
    ladder.push_back(&region);
  }
  std::ranges::stable_sort(ladder, {},
                           [&](const CommonLogic::BriefRegion* _region) { return LightFrom(_feed, *_region).InMilliseconds(); });
  return ladder;
}

RegionsResult RegionsScreen::Show(NeuronClient::Ui& _ui, const NeuronClient::Rect& _area, const SeatFeed& _feed, const SeatOrders& _orders)
{
  RegionsResult result;
  if (!_feed.Ready())
  {
    return result;
  }
  const std::vector<const CommonLogic::BriefRegion*> ladder = Ladder(_feed);
  const CommonLogic::BriefRegion* open = nullptr;
  for (const CommonLogic::BriefRegion* region : ladder)
  {
    if (m_open.has_value() && region->region == *m_open)
    {
      open = region;
    }
  }
  if (open == nullptr)
  {
    m_detail = Detail::None;
  }

  // Esc steps back: from the standing orders to the region, from the region to the ladder.
  if (_ui.EscapePressed())
  {
    m_detail = m_detail == Detail::StandingOrders ? Detail::Region : Detail::None;
    m_detailPage = 0;
  }

  const float spacing = _ui.SpacingPixels();
  if (_ui.Class() == NeuronClient::SizeClass::OneColumn)
  {
    switch (m_detail)
    {
    case Detail::None:
      ShowLadder(_ui, _area, _feed, ladder, result);
      break;
    case Detail::Region:
      ShowRegion(_ui, _area, *open, _feed, true, result);
      break;
    case Detail::StandingOrders:
      ShowStandingOrders(_ui, _area, *open, _feed, _orders, result);
      break;
    }
    return result;
  }

  // Two panes and up: the ladder, and beside it the region or its standing orders. With nothing
  // chosen, the nearest region stands open, as regions-desktop.png draws it.
  if (m_detail == Detail::None && !ladder.empty())
  {
    if (!m_open.has_value() || *m_open != ladder.front()->region)
    {
      ForgetChanges();
    }
    open = ladder.front();
    m_open = open->region;
    m_detail = Detail::Region;
    m_detailPage = 0;
  }
  const float split = _area.left + _area.Width() * LADDER_SHARE;
  ShowLadder(_ui, {_area.left, _area.top, split - spacing, _area.bottom}, _feed, ladder, result);
  const NeuronClient::Rect right = {split + spacing, _area.top, _area.right, _area.bottom};
  // The ladder may have opened a region on this frame.
  for (const CommonLogic::BriefRegion* region : ladder)
  {
    if (m_open.has_value() && region->region == *m_open)
    {
      open = region;
    }
  }
  switch (m_detail)
  {
  case Detail::None:
    _ui.Label(right, L"Choose a region.", _ui.Body(), _ui.Colors().mutedText);
    break;
  case Detail::Region:
    ShowRegion(_ui, right, *open, _feed, false, result);
    break;
  case Detail::StandingOrders:
    ShowStandingOrders(_ui, right, *open, _feed, _orders, result);
    break;
  }
  return result;
}

void RegionsScreen::ShowLadder(NeuronClient::Ui& _ui, const NeuronClient::Rect& _area, const SeatFeed& _feed,
                               const std::vector<const CommonLogic::BriefRegion*>& _ladder, RegionsResult& _result)
{
  const NeuronClient::Theme& theme = _ui.Colors();
  const float spacing = _ui.SpacingPixels();
  const float padding = spacing;
  const NeuronClient::FooterLayout layout = _ui.PinnedFooter(_area);
  const NeuronClient::Rect page = {layout.page.left, layout.page.top, layout.page.right, layout.page.bottom - spacing};
  const float inner = page.Width() - 2.0f * padding;
  const NeuronClient::TextStyle body = _ui.Body();
  const NeuronClient::TextStyle heading = _ui.Heading();
  const std::vector<CommonLogic::BodyId> helpers = DockedHelpers(*_feed.view);

  std::vector<Block> blocks;
  blocks.reserve(_ladder.size() + 1);
  std::wstring intro = L"Nearest first, by how long news takes to reach you.";
  blocks.push_back({TextHeight(_ui, intro, body, page.Width()),
                    [&_ui, intro, &theme](const NeuronClient::Rect& _rect) { _ui.Label(_rect, intro, _ui.Body(), theme.mutedText); }});

  for (std::size_t index = 0; index < _ladder.size(); ++index)
  {
    const CommonLogic::BriefRegion& region = *_ladder[index];
    std::wstring name = Capitalized(Widen(region.name));
    const CommonLogic::SimDuration light = LightFrom(_feed, region);
    Status status = StatusOf(_ui, _feed, region);
    std::vector<std::pair<NeuronClient::Glyph, std::wstring>> places;
    places.reserve(region.settlements.size());
    for (const CommonLogic::BriefSettlement& settlement : region.settlements)
    {
      places.emplace_back(PlaceGlyph(BudgetOf(_feed, region, settlement, helpers)), PlaceText(_feed, region, settlement, helpers));
    }
    std::wstring forces;
    for (const CommonLogic::ForceReading* reading : ForcesIn(_feed, region))
    {
      forces += (forces.empty() ? L"" : L" · ") + ForceShort(_feed, *reading);
    }
    forces = L"Forces: " + (forces.empty() ? std::wstring(L"none") : forces);
    std::wstring stores = L"Stores: " + StoresText(_feed, region);

    const float badge = LightBadge(_ui, 0.0f, 0.0f, light, false);
    const float glyphWidth = body.emPixels * 1.4f;
    float height = 2.0f * padding + TextHeight(_ui, name, heading, inner - badge - spacing) + spacing * 0.5f;
    height += _ui.TagSize(status.word).height + spacing * 0.5f;
    for (const auto& [glyph, text] : places)
    {
      height += TextHeight(_ui, text, body, inner - glyphWidth) + spacing * 0.25f;
    }
    height += TextHeight(_ui, forces, body, inner) + spacing * 0.25f;
    height += TextHeight(_ui, stores, body, inner);

    const bool chosen = m_open.has_value() && *m_open == region.region;
    blocks.push_back({height, [this, &_ui, &_result, &theme, &region, name, light, status, places, forces, stores, chosen, padding, spacing,
                               glyphWidth, index](const NeuronClient::Rect& _rect)
                      {
                        _ui.Draw().FillRect(_rect, chosen ? theme.raised : theme.panel, padding * 0.6f);
                        if (chosen)
                        {
                          _ui.Draw().FillRect({_rect.left, _rect.top, _rect.left + _ui.Pixels(1.0), _rect.bottom}, theme.accent);
                        }
                        // The whole card is the target; what is drawn on it is drawn after.
                        if (_ui.Button(NeuronClient::MakeId("regions-card", index), _rect, L"", NeuronClient::Emphasis::Quiet))
                        {
                          if (!m_open.has_value() || *m_open != region.region)
                          {
                            ForgetChanges();
                          }
                          m_open = region.region;
                          m_detail = Detail::Region;
                          m_detailPage = 0;
                          _result.entryOpened = true;
                        }
                        const float left = _rect.left + padding;
                        const float right = _rect.right - padding;
                        float top = _rect.top + padding;
                        const float badgeWidth = LightBadge(_ui, right, top, light, true);
                        top += _ui.Label({left, top, right - badgeWidth - spacing, _rect.bottom}, name, _ui.Heading(), theme.text) +
                               spacing * 0.5f;
                        const NeuronClient::Size tag = _ui.TagSize(status.word);
                        _ui.Tag({left, top, left + tag.width, top + tag.height}, status.glyph, status.word, status.color);
                        top += tag.height + spacing * 0.5f;
                        for (const auto& [glyph, text] : places)
                        {
                          const float line = _ui.Body().emPixels;
                          _ui.DrawGlyph(glyph, {left, top + line * 0.2f, left + line * 0.8f, top + line}, theme.text);
                          top += _ui.Label({left + glyphWidth, top, right, _rect.bottom}, text, _ui.Body(), theme.text) + spacing * 0.25f;
                        }
                        top += _ui.Label({left, top, right, _rect.bottom}, forces, _ui.Body(), theme.text) + spacing * 0.25f;
                        _ui.Label({left, top, right, _rect.bottom}, stores, _ui.Body(), theme.mutedText);
                      }});
  }
  ShowPaged(_ui, page, blocks, m_ladderPage, NeuronClient::MakeId("regions-ladder"));

  // The tab's one primary action (Interface.md 6.1).
  if (_ui.Button(NeuronClient::MakeId("regions-new-operation"), layout.footer, L"New operation", NeuronClient::Emphasis::Primary))
  {
    _result.newOperation = true;
  }
}

void RegionsScreen::ShowRegion(NeuronClient::Ui& _ui, const NeuronClient::Rect& _area, const CommonLogic::BriefRegion& _region,
                               const SeatFeed& _feed, bool _withBack, RegionsResult& _result)
{
  const NeuronClient::Theme& theme = _ui.Colors();
  const float spacing = _ui.SpacingPixels();
  const float target = _ui.TargetPixels();
  const NeuronClient::TextStyle body = _ui.Body();
  NeuronClient::Rect area = _area;
  if (_withBack)
  {
    const std::wstring back = L"‹ Regions";
    const float width = _ui.Measure(back, body, area.Width()).width + 2.0f * spacing;
    if (_ui.Button(NeuronClient::MakeId("regions-back"), {area.left, area.top, area.left + width, area.top + target}, back,
                   NeuronClient::Emphasis::Quiet))
    {
      m_detail = Detail::None;
    }
    area.top += target + spacing;
  }

  std::wstring name = Capitalized(Widen(_region.name));
  const CommonLogic::SimDuration light = LightFrom(_feed, _region);
  // The blocks are measured at the width they are drawn at, inside the panel's margin.
  const NeuronClient::Rect page = area.Inflated(-spacing);
  const float width = page.Width();
  const NeuronClient::TextStyle heading = _ui.Heading();
  const NeuronClient::TextStyle bold = Bold(_ui);
  std::vector<Block> blocks;

  // The region, its light and its status.
  std::wstring explain =
    light < CommonLogic::SimDuration::Seconds(1)
      ? std::format(L"You are at {}: its news reaches you at once.", Widen(_region.name))
      : std::format(L"News from {} takes {} to reach you, and an order as long to arrive.", Widen(_region.name), DurationText(light));
  Status status = StatusOf(_ui, _feed, _region);
  const float badge = LightBadge(_ui, 0.0f, 0.0f, light, false);
  blocks.push_back({TextHeight(_ui, name, heading, width - badge - spacing) + spacing * 0.5f + TextHeight(_ui, explain, body, width) +
                      spacing * 0.5f + _ui.TagSize(status.word).height,
                    [&_ui, &theme, name, explain, status, light, spacing](const NeuronClient::Rect& _rect)
                    {
                      const float badgeWidth = LightBadge(_ui, _rect.right, _rect.top, light, true);
                      float top = _rect.top +
                                  _ui.Label({_rect.left, _rect.top, _rect.right - badgeWidth - spacing, _rect.bottom}, name, _ui.Heading(),
                                            theme.text) +
                                  spacing * 0.5f;
                      top += _ui.Label({_rect.left, top, _rect.right, _rect.bottom}, explain, _ui.Body(), theme.mutedText) + spacing * 0.5f;
                      const NeuronClient::Size tag = _ui.TagSize(status.word);
                      _ui.Tag({_rect.left, top, _rect.left + tag.width, top + tag.height}, status.glyph, status.word, status.color);
                    }});

  // Its places.
  const std::vector<CommonLogic::BodyId> helpers = DockedHelpers(*_feed.view);
  const float glyphWidth = body.emPixels * 1.4f;
  blocks.push_back({TextHeight(_ui, L"Places", bold, width),
                    [&_ui, &theme](const NeuronClient::Rect& _rect) { _ui.Label(_rect, L"Places", Bold(_ui), theme.text); }});
  for (const CommonLogic::BriefSettlement& settlement : _region.settlements)
  {
    const NeuronClient::Glyph glyph = PlaceGlyph(BudgetOf(_feed, _region, settlement, helpers));
    std::wstring text = PlaceText(_feed, _region, settlement, helpers);
    blocks.push_back({TextHeight(_ui, text, body, width - glyphWidth),
                      [&_ui, &theme, glyph, text, glyphWidth](const NeuronClient::Rect& _rect)
                      {
                        const float line = _ui.Body().emPixels;
                        _ui.DrawGlyph(glyph, {_rect.left, _rect.top + line * 0.2f, _rect.left + line * 0.8f, _rect.top + line}, theme.text);
                        _ui.Label({_rect.left + glyphWidth, _rect.top, _rect.right, _rect.bottom}, text, _ui.Body(), theme.text);
                      }});
  }

  // Its forces, each with a way to send it on an operation.
  blocks.push_back({TextHeight(_ui, L"Forces", bold, width),
                    [&_ui, &theme](const NeuronClient::Rect& _rect) { _ui.Label(_rect, L"Forces", Bold(_ui), theme.text); }});
  std::wstring operation = L"New operation";
  const float operationWidth = _ui.Measure(operation, body, width).width + 3.0f * spacing;
  const std::vector<const CommonLogic::ForceReading*> forces = ForcesIn(_feed, _region);
  if (forces.empty())
  {
    blocks.push_back({TextHeight(_ui, L"None.", body, width),
                      [&_ui, &theme](const NeuronClient::Rect& _rect) { _ui.Label(_rect, L"None.", _ui.Body(), theme.mutedText); }});
  }
  for (const CommonLogic::ForceReading* reading : forces)
  {
    std::wstring text = ForceLong(_feed, *reading);
    const CommonLogic::ForceId force = reading->report.force;
    blocks.push_back({std::max(target, TextHeight(_ui, text, body, width - operationWidth - spacing)),
                      [&_ui, &theme, &_result, text, force, operation, operationWidth, spacing](const NeuronClient::Rect& _rect)
                      {
                        _ui.Label({_rect.left, _rect.top, _rect.right - operationWidth - spacing, _rect.bottom}, text, _ui.Body(),
                                  theme.text);
                        if (_ui.Button(NeuronClient::MakeId("regions-operation", force.index),
                                       {_rect.right - operationWidth, _rect.top, _rect.right, _rect.top + _ui.TargetPixels()}, operation))
                        {
                          _result.compose = force;
                        }
                      }});
  }

  // Its stores.
  std::wstring stores = L"Stores: " + StoresText(_feed, _region);
  blocks.push_back({TextHeight(_ui, stores, body, width),
                    [&_ui, &theme, stores](const NeuronClient::Rect& _rect) { _ui.Label(_rect, stores, _ui.Body(), theme.text); }});

  // Its standing orders, in a line, and the way to their page.
  const KnownDoctrine known = KnownDoctrineOf(_region, *_feed.view);
  std::size_t changed = 0;
  for (std::uint8_t kind = 0; kind < CommonLogic::SITUATION_KIND_COUNT; ++kind)
  {
    const auto situation = static_cast<CommonLogic::SituationKind>(kind);
    changed += known.doctrine.AnswerTo(situation) != CommonLogic::DefaultResponse(situation) ? 1u : 0u;
  }
  std::wstring limit(FightLimitName(known.odds));
  limit[0] = static_cast<wchar_t>(std::towlower(static_cast<wint_t>(limit[0])));
  std::wstring summary =
    std::format(L"{} · fight limit: {}", changed == 0 ? std::wstring(L"all the defaults") : std::format(L"{} changed", changed), limit);
  std::vector<std::wstring> inFlight;
  inFlight.reserve(known.inFlight.size());
  for (const DoctrineChange& change : known.inFlight)
  {
    inFlight.push_back(InFlightText(change, _feed.now));
  }
  std::wstring button = L"Standing orders";
  const float buttonWidth = _ui.Measure(button, body, width).width + 3.0f * spacing;
  float standingHeight = std::max(target, TextHeight(_ui, summary, body, width - buttonWidth - spacing));
  for (const std::wstring& line : inFlight)
  {
    standingHeight += spacing * 0.25f + TextHeight(_ui, line, body, width);
  }
  blocks.push_back({standingHeight, [this, &_ui, &theme, summary, inFlight, button, buttonWidth, spacing](const NeuronClient::Rect& _rect)
                    {
                      _ui.Label({_rect.left, _rect.top, _rect.right - buttonWidth - spacing, _rect.bottom}, L"Standing orders: " + summary,
                                _ui.Body(), theme.text);
                      if (_ui.Button(NeuronClient::MakeId("regions-standing"),
                                     {_rect.right - buttonWidth, _rect.top, _rect.right, _rect.top + _ui.TargetPixels()}, button))
                      {
                        m_detail = Detail::StandingOrders;
                        m_detailPage = 0;
                      }
                      float top =
                        _rect.top +
                        std::max(_ui.TargetPixels(),
                                 _ui.Measure(L"Standing orders: " + summary, _ui.Body(), _rect.Width() - buttonWidth - spacing).height);
                      for (const std::wstring& line : inFlight)
                      {
                        top += spacing * 0.25f;
                        top += _ui.Label({_rect.left, top, _rect.right, _rect.bottom}, line, _ui.Body(), theme.motion);
                      }
                    }});

  _ui.Panel(area);
  ShowPaged(_ui, page, blocks, m_detailPage, NeuronClient::MakeId("regions-region"));
}

void RegionsScreen::ShowStandingOrders(NeuronClient::Ui& _ui, const NeuronClient::Rect& _area, const CommonLogic::BriefRegion& _region,
                                       const SeatFeed& _feed, const SeatOrders& _orders, RegionsResult& _result)
{
  const NeuronClient::Theme& theme = _ui.Colors();
  const float spacing = _ui.SpacingPixels();
  const float target = _ui.TargetPixels();
  const NeuronClient::TextStyle body = _ui.Body();
  const NeuronClient::TextStyle bold = Bold(_ui);
  std::wstring name = Widen(_region.name);
  NeuronClient::Rect area = _area;

  const std::wstring back = std::format(L"‹ {}", Capitalized(name));
  const float backWidth = _ui.Measure(back, body, area.Width()).width + 2.0f * spacing;
  if (_ui.Button(NeuronClient::MakeId("standing-back"), {area.left, area.top, area.left + backWidth, area.top + target}, back,
                 NeuronClient::Emphasis::Quiet))
  {
    m_detail = Detail::Region;
    m_detailPage = 0;
  }
  area.top += target + spacing * 0.5f;

  // What a change costs in time: when it is in force there, and when that is confirmed here.
  CommonLogic::OrderRequest probe;
  probe.kind = CommonLogic::OrderKind::SetStandingAnswer;
  probe.recipient = _region.region;
  const std::optional<CommonLogic::OrderMoments> moments = _orders.Draft(probe);

  // The footer: send the changes, one order each, from one button (Interface.md 6.2).
  const NeuronClient::FooterLayout layout = _ui.PinnedFooter(area, 2);
  const std::size_t count = ChangeCount();
  const std::vector<NeuronClient::Rect> row =
    NeuronClient::Columns({layout.footer.left, layout.footer.top, layout.footer.right, layout.footer.top + target}, 2, spacing);
  if (count > 0)
  {
    const std::wstring send = std::format(L"Send {} change{} to {}", count, count == 1 ? L"" : L"s", name);
    if (_ui.Button(NeuronClient::MakeId("standing-send"), row[0], send, NeuronClient::Emphasis::Primary))
    {
      std::vector<CommonLogic::OrderRequest> requests;
      if (m_pendingOdds.has_value())
      {
        CommonLogic::OrderRequest change;
        change.kind = CommonLogic::OrderKind::SetAcceptedOdds;
        change.recipient = _region.region;
        change.odds = *m_pendingOdds;
        requests.push_back(change);
      }
      for (const std::optional<CommonLogic::Response>& answer : m_pendingAnswers)
      {
        if (answer.has_value())
        {
          CommonLogic::OrderRequest change;
          change.kind = CommonLogic::OrderKind::SetStandingAnswer;
          change.recipient = _region.region;
          change.response = *answer;
          requests.push_back(change);
        }
      }
      std::uint32_t sent = 0;
      for (const CommonLogic::OrderRequest& request : requests)
      {
        if (_orders.Submit(request).has_value())
        {
          ++sent;
        }
      }
      _result.ordersSent += sent;
      m_status = sent == requests.size() ? std::format(L"Sent {} order{} to {}.", sent, sent == 1 ? L"" : L"s", name)
                                         : std::format(L"Sent {} of {} orders; the rest could not be sent.", sent, requests.size());
      ForgetChanges();
    }
    if (_ui.Button(NeuronClient::MakeId("standing-undo"), row[1], L"Undo changes", NeuronClient::Emphasis::Quiet))
    {
      ForgetChanges();
      m_status.clear();
    }
  }
  std::wstring note = m_status;
  if (count > 0 && moments.has_value())
  {
    note = std::format(L"Arrives there {} · confirmed here {}.", ClockText(moments->lands, _feed.now),
                       ClockText(moments->acknowledged, _feed.now));
  }
  else if (note.empty())
  {
    note = L"Choose an option to change it.";
  }
  _ui.Label({layout.footer.left, layout.footer.top + target + spacing * 0.5f, layout.footer.right, layout.footer.bottom}, note, body,
            theme.mutedText);

  // The page: a heading, then the fight limit and one section for each situation.
  const KnownDoctrine known = KnownDoctrineOf(_region, *_feed.view);
  const float width = layout.page.Width();
  std::vector<Block> blocks;
  std::wstring title = std::format(L"{}'s standing orders", Capitalized(name));
  std::wstring explain = std::format(L"What {}'s commanders do when no order from you can arrive in time.", name);
  if (moments.has_value())
  {
    explain += std::format(L" A change reaches {} in {} and is confirmed here {} after that.", name,
                           DurationText(moments->lands - _feed.now), DurationText(moments->acknowledged - moments->lands));
  }
  blocks.push_back({TextHeight(_ui, title, _ui.Heading(), width) + spacing * 0.5f + TextHeight(_ui, explain, body, width),
                    [&_ui, &theme, title, explain, spacing](const NeuronClient::Rect& _rect)
                    {
                      const float top = _rect.top + _ui.Label(_rect, title, _ui.Heading(), theme.text) + spacing * 0.5f;
                      _ui.Label({_rect.left, top, _rect.right, _rect.bottom}, explain, _ui.Body(), theme.mutedText);
                    }});

  // One section: its heading, when it applies, its options and what is changing in it.
  // Sections stand two abreast where the page is wide enough for both.
  const bool twoColumns = width >= _ui.Pixels(TWO_COLUMNS_MILLIMETERS);
  const float sectionWidth = twoColumns ? (width - spacing) * 0.5f : width;
  std::vector<Block> sections;
  const auto section = [&](std::wstring_view _heading, std::wstring _when, std::vector<std::wstring> _labels,
                           std::vector<std::wstring> _lines, std::size_t _default, std::size_t _current,
                           std::optional<std::size_t> _pending, std::vector<std::wstring> _changing, NeuronClient::WidgetId _id,
                           std::function<void(std::size_t)> _choose)
  {
    std::vector<NeuronClient::OptionDesc> measured;
    measured.reserve(_labels.size());
    for (std::size_t index = 0; index < _labels.size(); ++index)
    {
      measured.push_back({_labels[index], _lines[index], index == _default ? L"Default" : L"", NeuronClient::Glyph::None, false});
    }
    if (_pending.has_value())
    {
      _changing.push_back(std::format(L"Changing to {} · not sent yet", _labels[*_pending]));
    }
    if (!twoColumns)
    {
      // On one column a section turns the page an option at a time, so that no block is taller
      // than the page and the first page is not left with the heading alone. The options keep the
      // ids OptionGroup would give them.
      std::wstring headingText(_heading);
      sections.push_back({TextHeight(_ui, headingText, bold, sectionWidth) + spacing * 0.25f + TextHeight(_ui, _when, body, sectionWidth),
                          [&_ui, &theme, spacing, headingText, when = std::move(_when)](const NeuronClient::Rect& _rect)
                          {
                            const float top = _rect.top + _ui.Label(_rect, headingText, Bold(_ui), theme.text) + spacing * 0.25f;
                            _ui.Label({_rect.left, top, _rect.right, _rect.bottom}, when, _ui.Body(), theme.mutedText);
                          }});
      const std::size_t selected = _pending.value_or(_current);
      for (std::size_t index = 0; index < _labels.size(); ++index)
      {
        sections.push_back({_ui.OptionHeight(measured[index], sectionWidth),
                            [&_ui, label = _labels[index], line = _lines[index], badge = index == _default, chosen = index == selected,
                             id = NeuronClient::ChildId(_id, index), index, choose = _choose](const NeuronClient::Rect& _rect)
                            {
                              const NeuronClient::OptionDesc option = {label, line, badge ? L"Default" : L"", NeuronClient::Glyph::None,
                                                                       false};
                              if (_ui.Option(id, _rect, option, chosen))
                              {
                                choose(index);
                              }
                            }});
      }
      for (std::wstring& line : _changing)
      {
        const float lineHeight = TextHeight(_ui, line, body, sectionWidth);
        sections.push_back({lineHeight, [&_ui, &theme, text = std::move(line)](const NeuronClient::Rect& _rect)
                            { _ui.Label(_rect, text, _ui.Body(), theme.motion); }});
      }
      return;
    }
    float height = TextHeight(_ui, _heading, bold, sectionWidth) + spacing * 0.25f + TextHeight(_ui, _when, body, sectionWidth) +
                   spacing * 0.5f + _ui.OptionGroupHeight(measured, sectionWidth);
    for (const std::wstring& line : _changing)
    {
      height += spacing * 0.25f + TextHeight(_ui, line, body, sectionWidth);
    }
    sections.push_back(
      {height, [&_ui, &theme, spacing, heading = std::wstring(_heading), when = std::move(_when), labels = std::move(_labels),
                lines = std::move(_lines), _default, current = _pending.value_or(_current), changing = std::move(_changing), _id,
                choose = std::move(_choose)](const NeuronClient::Rect& _rect)
       {
         float top = _rect.top + _ui.Label(_rect, heading, Bold(_ui), theme.text) + spacing * 0.25f;
         top += _ui.Label({_rect.left, top, _rect.right, _rect.bottom}, when, _ui.Body(), theme.mutedText) + spacing * 0.5f;
         std::vector<NeuronClient::OptionDesc> options;
         options.reserve(labels.size());
         for (std::size_t index = 0; index < labels.size(); ++index)
         {
           options.push_back({labels[index], lines[index], index == _default ? L"Default" : L"", NeuronClient::Glyph::None, false});
         }
         std::optional<std::size_t> selected = current;
         if (const std::optional<std::size_t> chosen =
               _ui.OptionGroup(_id, {_rect.left, top, _rect.right, _rect.bottom}, options, selected);
             chosen.has_value())
         {
           choose(*chosen);
         }
         top += _ui.OptionGroupHeight(options, _rect.Width());
         for (const std::wstring& line : changing)
         {
           top += spacing * 0.25f;
           top += _ui.Label({_rect.left, top, _rect.right, _rect.bottom}, line, _ui.Body(), theme.motion);
         }
       }});
  };

  // When to fight.
  {
    std::vector<std::wstring> labels;
    std::vector<std::wstring> lines;
    labels.reserve(4);
    lines.reserve(4);
    std::size_t current = 0;
    std::size_t fallback = 0;
    std::optional<std::size_t> pending;
    for (std::size_t index = 0; index < FIGHT_LIMITS.size(); ++index)
    {
      labels.emplace_back(FightLimitName(FIGHT_LIMITS[index]));
      lines.emplace_back(FightLimitLine(FIGHT_LIMITS[index]));
      current = FIGHT_LIMITS[index] == known.odds ? index : current;
      fallback = FIGHT_LIMITS[index] == CommonLogic::DEFAULT_ACCEPTED_ODDS ? index : fallback;
      pending = m_pendingOdds == FIGHT_LIMITS[index] ? std::optional<std::size_t>(index) : pending;
    }
    std::vector<std::wstring> changing;
    for (const DoctrineChange& change : known.inFlight)
    {
      if (change.kind == CommonLogic::OrderKind::SetAcceptedOdds)
      {
        changing.push_back(InFlightText(change, _feed.now));
      }
    }
    section(
      L"When to fight",
      std::format(L"How far outnumbered {}'s forces may be and still fight. Worse than this, they refuse battle and stay inside the walls.",
                  name),
      std::move(labels), std::move(lines), fallback, current, pending, std::move(changing), NeuronClient::MakeId("standing-odds"),
      [this, odds = known.odds](std::size_t _chosen)
      {
        m_pendingOdds = FIGHT_LIMITS[_chosen] == odds ? std::nullopt : std::optional<CommonLogic::AcceptedOdds>(FIGHT_LIMITS[_chosen]);
        m_status.clear();
      });
  }

  // One section for each situation of the catalogue.
  for (std::uint8_t kind = 0; kind < CommonLogic::SITUATION_KIND_COUNT; ++kind)
  {
    const auto situation = static_cast<CommonLogic::SituationKind>(kind);
    const std::array<CommonLogic::Response, CommonLogic::RESPONSES_PER_SITUATION> responses = CommonLogic::ResponsesTo(situation);
    const CommonLogic::Response standing = known.doctrine.AnswerTo(situation);
    std::vector<std::wstring> labels;
    std::vector<std::wstring> lines;
    labels.reserve(4);
    lines.reserve(4);
    std::size_t current = 0;
    std::size_t fallback = 0;
    std::optional<std::size_t> pending;
    for (std::size_t index = 0; index < responses.size(); ++index)
    {
      labels.emplace_back(AnswerName(responses[index]));
      lines.emplace_back(AnswerLine(responses[index]));
      current = responses[index] == standing ? index : current;
      fallback = responses[index] == CommonLogic::DefaultResponse(situation) ? index : fallback;
      pending = m_pendingAnswers[kind] == responses[index] ? std::optional<std::size_t>(index) : pending;
    }
    std::vector<std::wstring> changing;
    for (const DoctrineChange& change : known.inFlight)
    {
      if (change.kind == CommonLogic::OrderKind::SetStandingAnswer && CommonLogic::SituationOf(change.response) == situation)
      {
        changing.push_back(InFlightText(change, _feed.now));
      }
    }
    section(SituationHeading(situation), SituationWhen(situation, name), std::move(labels), std::move(lines), fallback, current, pending,
            std::move(changing), NeuronClient::MakeId("standing-answer", kind),
            [this, kind, responses, standing](std::size_t _chosen)
            {
              m_pendingAnswers[kind] =
                responses[_chosen] == standing ? std::nullopt : std::optional<CommonLogic::Response>(responses[_chosen]);
              m_status.clear();
            });
  }

  if (twoColumns)
  {
    for (std::size_t index = 0; index < sections.size(); index += 2)
    {
      const Block* first = &sections[index];
      const Block* second = index + 1 < sections.size() ? &sections[index + 1] : nullptr;
      blocks.push_back({std::max(first->height, second != nullptr ? second->height : 0.0f),
                        [first, second, spacing](const NeuronClient::Rect& _rect)
                        {
                          const float middle = (_rect.left + _rect.right) * 0.5f;
                          first->draw({_rect.left, _rect.top, middle - spacing * 0.5f, _rect.top + first->height});
                          if (second != nullptr)
                          {
                            second->draw({middle + spacing * 0.5f, _rect.top, _rect.right, _rect.top + second->height});
                          }
                        }});
    }
  }
  else
  {
    std::ranges::move(sections, std::back_inserter(blocks));
  }
  ShowPaged(_ui, {layout.page.left, layout.page.top, layout.page.right, layout.page.bottom - spacing}, blocks, m_detailPage,
            NeuronClient::MakeId("standing-page"));
}

void RegionsScreen::ShowPaged(NeuronClient::Ui& _ui, const NeuronClient::Rect& _area, std::span<const Block> _blocks, std::size_t& _page,
                              NeuronClient::WidgetId _id)
{
  const float spacing = _ui.SpacingPixels();
  const float target = _ui.TargetPixels();
  std::vector<float> heights;
  heights.reserve(_blocks.size());
  float total = 0.0f;
  for (const Block& block : _blocks)
  {
    heights.push_back(block.height);
    total += block.height + spacing;
  }

  // A bar to turn the page only when the blocks do not fit on one.
  const bool paged = total - spacing > _area.Height();
  const float bottom = paged ? _area.bottom - target - spacing : _area.bottom;
  const std::vector<std::size_t> pages = NeuronClient::Paginate(heights, bottom - _area.top, spacing);
  _page = std::min(_page, pages.size() - 1);
  if (paged)
  {
    const std::vector<NeuronClient::Rect> bar =
      NeuronClient::Columns({_area.left, _area.bottom - target, _area.right, _area.bottom}, 3, spacing);
    if (_page > 0 && _ui.Button(NeuronClient::ChildId(_id, 0), bar[0], L"‹ Previous", NeuronClient::Emphasis::Quiet))
    {
      --_page;
    }
    NeuronClient::TextStyle centered = _ui.Body();
    centered.align = NeuronClient::TextAlign::Center;
    const std::wstring label = std::format(L"Page {} of {}", _page + 1, pages.size());
    const float labelTop = bar[1].Center().y - _ui.Measure(label, centered, bar[1].Width()).height * 0.5f;
    _ui.Label({bar[1].left, labelTop, bar[1].right, bar[1].bottom}, label, centered, _ui.Colors().mutedText);
    if (_page + 1 < pages.size() && _ui.Button(NeuronClient::ChildId(_id, 1), bar[2], L"More ›", NeuronClient::Emphasis::Quiet))
    {
      ++_page;
    }
    _page = std::min(_page, pages.size() - 1);
  }

  const std::size_t first = pages[_page];
  const std::size_t end = _page + 1 < pages.size() ? pages[_page + 1] : _blocks.size();
  float top = _area.top;
  for (std::size_t index = first; index < end; ++index)
  {
    _blocks[index].draw({_area.left, top, _area.right, top + _blocks[index].height});
    top += _blocks[index].height + spacing;
  }
}

void RegionsScreen::OpenStandingOrders(CommonLogic::PlaceId _region) noexcept
{
  if (m_open != _region)
  {
    ForgetChanges();
  }
  m_open = _region;
  m_detail = Detail::StandingOrders;
  m_detailPage = 0;
}

void RegionsScreen::ForgetChanges() noexcept
{
  m_pendingOdds.reset();
  for (std::optional<CommonLogic::Response>& answer : m_pendingAnswers)
  {
    answer.reset();
  }
}

std::size_t RegionsScreen::ChangeCount() const noexcept
{
  return (m_pendingOdds.has_value() ? 1u : 0u) +
         static_cast<std::size_t>(std::ranges::count_if(m_pendingAnswers, [](const auto& _answer) { return _answer.has_value(); }));
}

} // namespace GameApp
