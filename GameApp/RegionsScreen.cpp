#include "pch.h"

#include "RegionsScreen.h"

#include "Catalogue.h"
#include "Fight.h"
#include "Ledger.h"
#include "Order.h"
#include "PlaceView.h"
#include "SeatReading.h"
#include "SeatText.h"

#include <algorithm>
#include <array>
#include <cstddef>
#include <cstdint>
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

constexpr double BACK_BUTTON_MILLIMETERS = 30.0;
constexpr std::array<CommonLogic::AcceptedOdds, 4> ODDS = {CommonLogic::AcceptedOdds::Evens, CommonLogic::AcceptedOdds::ThreeToTwo,
                                                           CommonLogic::AcceptedOdds::TwoToOne, CommonLogic::AcceptedOdds::Any};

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

[[nodiscard]] std::wstring ForceText(const SeatFeed& _feed, const CommonLogic::ForceReading& _reading)
{
  const CommonLogic::BriefForce* force = FindForce(*_feed.brief, _reading.report.force);
  const std::wstring name = force != nullptr ? Widen(force->name) : std::format(L"force {}", _reading.report.force.index);
  const std::wstring where = _reading.report.flight.has_value()
                               ? std::format(L"bound for {}", BodyName(*_feed.system, _reading.report.flight->to))
                               : std::format(L"at {}", BodyName(*_feed.system, _reading.report.body));
  return std::format(L"{}, {} points, {} (as of {})", Capitalized(name), _reading.report.strengthPoints, where,
                     ClockText(_reading.asOf, _feed.now));
}

[[nodiscard]] std::wstring PoolText(const SeatFeed& _feed, const CommonLogic::BriefPool& _pool)
{
  for (const CommonLogic::PoolReading& reading : _feed.view->Pools())
  {
    if (reading.report.pool == _pool.pool)
    {
      return std::format(L"{} {}, {} a day, figures {} old", Capitalized(std::wstring(ResourceName(_pool.resource))),
                         TenthsText(reading.report.amountTenths), TenthsText(reading.report.ratePerDayTenths),
                         DurationText(_feed.now - reading.asOf));
    }
  }
  return std::format(L"{}: no figures yet", Capitalized(std::wstring(ResourceName(_pool.resource))));
}

[[nodiscard]] std::wstring SettlementText(const SeatFeed& _feed, const CommonLogic::BriefRegion& _region,
                                          const CommonLogic::BriefSettlement& _settlement, std::span<const CommonLogic::BodyId> _helpers)
{
  std::wstring text =
    std::format(L"{}: {}", BodyName(*_feed.system, _settlement.body), BudgetText(BudgetOf(_feed, _region, _settlement, _helpers)));
  if (const CommonLogic::SettlementReading* reading = _feed.view->FindSettlement(_settlement.body);
      reading != nullptr && reading->report.siegeSince.has_value())
  {
    text += std::format(L"; under siege since {}", ClockText(*reading->report.siegeSince, _feed.now));
  }
  return text;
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

std::wstring RegionsScreen::RowText(const SeatFeed& _feed, const CommonLogic::BriefRegion& _region)
{
  std::wstring text = std::format(L"{} · {} of light", Capitalized(Widen(_region.name)), DurationText(LightFrom(_feed, _region)));
  for (const CommonLogic::BriefPool& pool : _region.pools)
  {
    text += L" · ";
    text += PoolText(_feed, pool);
  }
  const std::vector<CommonLogic::BodyId> helpers = DockedHelpers(*_feed.view);
  for (const CommonLogic::BriefSettlement& settlement : _region.settlements)
  {
    text += L" · ";
    text += SettlementText(_feed, _region, settlement, helpers);
  }
  for (const CommonLogic::ForceReading* reading : ForcesIn(_feed, _region))
  {
    text += L" · ";
    text += ForceText(_feed, *reading);
  }
  const KnownDoctrine known = KnownDoctrineOf(_region, *_feed.view);
  text += std::format(L" · accepted odds {}", OddsName(known.odds));
  for (std::uint8_t kind = 0; kind < CommonLogic::SITUATION_KIND_COUNT; ++kind)
  {
    const auto situation = static_cast<CommonLogic::SituationKind>(kind);
    text += std::format(L" · {}: {}", SituationName(situation), ResponseName(known.doctrine.AnswerTo(situation)));
  }
  for (const DoctrineChange& change : known.inFlight)
  {
    text += L" · ";
    text += ChangeText(change, _feed.now);
  }
  return text;
}

RegionsResult RegionsScreen::Show(NeuronClient::Ui& _ui, const NeuronClient::Rect& _area, const SeatFeed& _feed, const SeatOrders& _orders)
{
  RegionsResult result;
  const float spacing = _ui.SpacingPixels();
  if (!_feed.Ready())
  {
    return result;
  }
  const std::vector<const CommonLogic::BriefRegion*> ladder = Ladder(_feed);
  std::vector<std::wstring> rows;
  rows.reserve(ladder.size());
  std::optional<std::size_t> open;
  for (std::size_t index = 0; index < ladder.size(); ++index)
  {
    rows.push_back(RowText(_feed, *ladder[index]));
    if (m_open.has_value() && ladder[index]->region == *m_open)
    {
      open = index;
    }
  }
  m_list.selected = open;

  const auto choose = [&](std::optional<std::size_t> _chosen)
  {
    if (!_chosen.has_value() || *_chosen >= ladder.size())
    {
      return false;
    }
    if (!m_open.has_value() || *m_open != ladder[*_chosen]->region)
    {
      m_status.clear();
    }
    m_open = ladder[*_chosen]->region;
    open = _chosen;
    result.entryOpened = true;
    return true;
  };

  if (_ui.Class() == NeuronClient::SizeClass::OneColumn)
  {
    if (m_entryShown && open.has_value())
    {
      ShowRegion(_ui, _area, *ladder[*open], _feed, _orders, true, result);
      if (_ui.EscapePressed())
      {
        m_entryShown = false;
      }
      return result;
    }
    m_entryShown = false;
    if (choose(_ui.PagedList(NeuronClient::MakeId("regions"), _area, rows, m_list)))
    {
      m_entryShown = true;
    }
    return result;
  }

  const std::vector<NeuronClient::Rect> panes = NeuronClient::Columns(_area, NeuronClient::PaneCount(_ui.Class()), spacing * 2.0f);
  static_cast<void>(choose(_ui.PagedList(NeuronClient::MakeId("regions"), panes.front(), rows, m_list)));
  const NeuronClient::Rect regionArea = {panes[1].left, _area.top, _area.right, _area.bottom};
  if (open.has_value())
  {
    ShowRegion(_ui, regionArea, *ladder[*open], _feed, _orders, false, result);
  }
  else
  {
    _ui.Panel(regionArea);
    _ui.Label(regionArea.Inflated(-spacing), L"Choose a region.", _ui.Body(), _ui.Colors().mutedText);
  }
  return result;
}

void RegionsScreen::ShowRegion(NeuronClient::Ui& _ui, const NeuronClient::Rect& _area, const CommonLogic::BriefRegion& _region,
                               const SeatFeed& _feed, const SeatOrders& _orders, bool _withBack, RegionsResult& _result)
{
  const NeuronClient::Theme& theme = _ui.Colors();
  const float spacing = _ui.SpacingPixels();
  const float target = _ui.TargetPixels();
  _ui.Panel(_area);
  const NeuronClient::Rect inside = _area.Inflated(-spacing);
  float top = inside.top;
  const auto label = [&](std::wstring_view _text, NeuronClient::Color _color)
  { top += _ui.Label({inside.left, top, inside.right, inside.bottom}, _text, _ui.Body(), _color) + spacing * 0.5f; };

  if (_withBack)
  {
    const NeuronClient::Rect back = {inside.left, top, std::min(inside.right, inside.left + _ui.Pixels(BACK_BUTTON_MILLIMETERS)),
                                     top + target};
    if (_ui.Button(NeuronClient::MakeId("regions-back"), back, L"← Regions"))
    {
      m_entryShown = false;
    }
    top = back.bottom + spacing;
  }

  top +=
    _ui.Label({inside.left, top, inside.right, inside.bottom},
              std::format(L"{} — {} of light from the seat", Capitalized(Widen(_region.name)), DurationText(LightFrom(_feed, _region))),
              _ui.Heading(), theme.text) +
    spacing;
  for (const CommonLogic::BriefPool& pool : _region.pools)
  {
    label(PoolText(_feed, pool), theme.text);
  }
  const std::vector<CommonLogic::BodyId> helpers = DockedHelpers(*_feed.view);
  for (const CommonLogic::BriefSettlement& settlement : _region.settlements)
  {
    label(SettlementText(_feed, _region, settlement, helpers), theme.text);
  }
  top += spacing * 0.5f;

  // Its forces, each with a way to send it on an operation.
  for (const CommonLogic::ForceReading* reading : ForcesIn(_feed, _region))
  {
    const float half = (inside.Width() - spacing) * 0.5f;
    const float height = std::max(target, _ui.Measure(ForceText(_feed, *reading), _ui.Body(), half).height);
    _ui.Label({inside.left, top, inside.left + half, top + height}, ForceText(_feed, *reading), _ui.Body(), theme.text);
    if (_ui.Button(NeuronClient::MakeId("regions-operation", reading->report.force.index),
                   {inside.right - half, top, inside.right, top + target}, L"An operation…"))
    {
      _result.compose = reading->report.force;
    }
    top += height + spacing * 0.5f;
  }
  top += spacing * 0.5f;

  // Its doctrine and odds, as the seat knows them, and the changes in flight.
  const KnownDoctrine known = KnownDoctrineOf(_region, *_feed.view);
  std::optional<CommonLogic::OrderRequest> request;
  const float third = (inside.Width() - spacing * 2.0f) / 3.0f;
  for (std::uint8_t kind = 0; kind < CommonLogic::SITUATION_KIND_COUNT; ++kind)
  {
    const auto situation = static_cast<CommonLogic::SituationKind>(kind);
    const CommonLogic::Response standing = known.doctrine.AnswerTo(situation);
    label(std::format(L"{}: {}", Capitalized(std::wstring(SituationName(situation))), ResponseName(standing)), theme.mutedText);
    const std::array<CommonLogic::Response, CommonLogic::RESPONSES_PER_SITUATION> responses = CommonLogic::ResponsesTo(situation);
    for (std::size_t index = 0; index < responses.size(); ++index)
    {
      const float left = inside.left + static_cast<float>(index) * (third + spacing);
      const std::wstring text =
        std::format(L"{}{}", responses[index] == standing ? L"▸ " : L"", Capitalized(std::wstring(ResponseName(responses[index]))));
      if (_ui.Button(NeuronClient::MakeId("regions-standing", std::size_t{kind} * CommonLogic::RESPONSES_PER_SITUATION + index),
                     {left, top, left + third, top + target}, text) &&
          responses[index] != standing)
      {
        CommonLogic::OrderRequest change;
        change.kind = CommonLogic::OrderKind::SetStandingAnswer;
        change.recipient = _region.region;
        change.response = responses[index];
        request = change;
      }
    }
    top += target + spacing * 0.5f;
  }
  label(std::format(L"Accepted odds: {}", OddsName(known.odds)), theme.mutedText);
  const float quarter = (inside.Width() - spacing * 3.0f) / 4.0f;
  for (std::size_t index = 0; index < ODDS.size(); ++index)
  {
    const float left = inside.left + static_cast<float>(index) * (quarter + spacing);
    const std::wstring text = std::format(L"{}{}", ODDS[index] == known.odds ? L"▸ " : L"", OddsName(ODDS[index]));
    if (_ui.Button(NeuronClient::MakeId("regions-odds", index), {left, top, left + quarter, top + target}, text) &&
        ODDS[index] != known.odds)
    {
      CommonLogic::OrderRequest change;
      change.kind = CommonLogic::OrderKind::SetAcceptedOdds;
      change.recipient = _region.region;
      change.odds = ODDS[index];
      request = change;
    }
  }
  top += target + spacing;

  if (request.has_value())
  {
    const std::optional<CommonLogic::OrderMoments> moments = _orders.Draft(*request);
    if (_orders.Submit(*request).has_value())
    {
      ++_result.ordersSent;
      m_status = moments.has_value() ? std::format(L"Sent: in force there {}, confirmed here {}.", ClockText(moments->lands, _feed.now),
                                                   ClockText(moments->acknowledged, _feed.now))
                                     : std::wstring(L"Sent.");
    }
    else
    {
      m_status = L"The order could not be sent.";
    }
  }
  // Read again after sending, so that the change shows on the frame it was sent.
  for (const DoctrineChange& change : KnownDoctrineOf(_region, *_feed.view).inFlight)
  {
    label(ChangeText(change, _feed.now), theme.text);
  }
  if (!m_status.empty())
  {
    label(m_status, theme.text);
  }
}

} // namespace GameApp
