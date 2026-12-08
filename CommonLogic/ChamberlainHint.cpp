#include "pch.h"

#include "ChamberlainHint.h"

#include "Order.h"
#include "OutpostReport.h"
#include "PlaceView.h"
#include "Report.h"
#include "Situation.h"
#include "Vec2.h"

#include <cstddef>
#include <cstdint>
#include <optional>
#include <span>
#include <vector>

namespace CommonLogic
{

namespace
{

/// Whether the seat sent an order that passes _test and that was not refused or lapsed when it
/// landed. A refused order was never carried out, so a hint it would have done stays.
template <typename Test> [[nodiscard]] bool SentOrder(const PlaceView& _view, Test _test)
{
  for (const OrderRecord& record : _view.Orders())
  {
    if (!record.lapsed && !record.refusal.has_value() && !record.shipRefusal.has_value() && !record.sendRefusal.has_value() &&
        _test(record.order))
    {
      return true;
    }
  }
  return false;
}

[[nodiscard]] bool SentBuild(const PlaceView& _view, ModuleKind _kind)
{
  return SentOrder(_view, [_kind](const Order& _order) { return _order.kind == OrderKind::Build && _order.module == _kind; });
}

/// The first site of the outpost with nothing on it or queued for it.
[[nodiscard]] std::int32_t FirstFreeSite(const OutpostState& _state)
{
  for (std::int32_t site = 0; site < _state.Sites(); ++site)
  {
    if (!_state.ModuleAt(site).has_value())
    {
      return site;
    }
  }
  return NO_SITE;
}

/// Where the next level of _kind goes: its own site when it stands or is queued, else a free one.
[[nodiscard]] std::int32_t SiteFor(const OutpostState& _state, ModuleKind _kind)
{
  return _state.SiteOf(_kind).value_or(FirstFreeSite(_state));
}

[[nodiscard]] ChamberlainHint ModuleHint(HintKind _kind, const OutpostState& _state, ModuleKind _module)
{
  ChamberlainHint hint;
  hint.kind = _kind;
  hint.point = HintPoint::Module;
  hint.module = _module;
  hint.site = SiteFor(_state, _module);
  return hint;
}

/// The body of the home group nearest _home at _now that the seat has no survey of: where the first
/// survey ship goes (D184: Veil, from Cradle).
[[nodiscard]] std::optional<BodyId> SurveyTarget(const PlaceView& _view, const StarSystem& _system, BodyId _home, SimTime _now)
{
  if (_home.index >= _system.BodyCount())
  {
    return std::nullopt;
  }
  const double seconds = _now.InSeconds();
  const Vec2 here = _system.BodyPositionAt(_home, seconds);
  std::optional<BodyId> nearest;
  double nearestMeters = 0.0;
  for (std::size_t index = 0; index < _system.BodyCount(); ++index)
  {
    const BodyId body{static_cast<std::uint16_t>(index)};
    if (body == _home || !_system.SameGroup(body, _home) || _view.FindSurvey(body) != nullptr)
    {
      continue;
    }
    const double meters = Distance(here, _system.BodyPositionAt(body, seconds));
    if (!nearest.has_value() || meters < nearestMeters)
    {
      nearest = body;
      nearestMeters = meters;
    }
  }
  return nearest;
}

/// The first threat the seat heard of: the earliest-opened unknown contact inbound, by its index
/// in the view's situations.
[[nodiscard]] std::optional<std::size_t> FirstThreat(std::span<const SituationReading> _situations)
{
  std::optional<std::size_t> first;
  for (std::size_t index = 0; index < _situations.size(); ++index)
  {
    const Situation& situation = _situations[index].report.situation;
    if (situation.about.kind == SituationKind::UnknownContactInbound &&
        (!first.has_value() || situation.opened < _situations[*first].report.situation.opened))
    {
      first = index;
    }
  }
  return first;
}

} // namespace

std::vector<ChamberlainHint> PendingHintsAt(const PlaceView& _view, const StarSystem& _system, SimTime _now)
{
  std::vector<ChamberlainHint> pending;
  const std::span<const OutpostReading> outposts = _view.Outposts();
  if (outposts.empty())
  {
    return pending;
  }
  const OutpostReport& home = outposts.front().report;
  const OutpostState& state = home.state;

  // The first threat and its old light (D118): from the first unknown contact inbound heard, until
  // the seat has answered anything since, or the threat is done with.
  const std::span<const SituationReading> situations = _view.Situations();
  if (const std::optional<std::size_t> first = FirstThreat(situations); first.has_value())
  {
    const Situation& threat = situations[*first].report.situation;
    const SimTime heard = threat.opened;
    const bool answered =
      SentOrder(_view, [heard](const Order& _order)
                { return (_order.kind == OrderKind::Answer || _order.kind == OrderKind::SetStandingAnswer) && _order.sent >= heard; });
    const bool over = threat.applied.has_value() || threat.ended.has_value();
    if (!answered && !over)
    {
      ChamberlainHint hint;
      hint.kind = HintKind::Threat;
      hint.point = HintPoint::Situation;
      hint.situation = static_cast<std::uint32_t>(*first);
      hint.situationKind = threat.about.kind;
      hint.region = situations[*first].report.region;
      pending.push_back(hint);
    }
    // Old light leaves once the seat has acted on anything since it was seen, or the contact's
    // threat has ended.
    const bool actedSince = SentOrder(_view, [heard](const Order& _order) { return _order.sent >= heard; });
    if (!actedSince && !threat.ended.has_value() && threat.contact.has_value())
    {
      ChamberlainHint hint;
      hint.kind = HintKind::OldLight;
      hint.point = HintPoint::Contact;
      hint.contact = *threat.contact;
      pending.push_back(hint);
    }
  }

  // D184's first build: Mine 2, then a Shipyard. Each half is done by its order, or overtaken by the
  // level standing or queued.
  const bool mineDone = SentBuild(_view, ModuleKind::Mine) || state.QueuedLevel(ModuleKind::Mine) >= 2;
  const bool shipyardDone = SentBuild(_view, ModuleKind::Shipyard) || state.QueuedLevel(ModuleKind::Shipyard) >= 1;
  const bool firstBuildDone = mineDone && shipyardDone;
  if (!firstBuildDone)
  {
    pending.push_back(ModuleHint(HintKind::FirstBuild, state, mineDone ? ModuleKind::Shipyard : ModuleKind::Mine));
  }

  const bool shipyardStands = state.Level(ModuleKind::Shipyard) >= 1;
  // A survey ship, built and sent: done by the send.
  if (shipyardStands &&
      !SentOrder(_view, [](const Order& _order) { return _order.kind == OrderKind::SendShip && _order.errand == ShipErrand::Survey; }))
  {
    ChamberlainHint hint;
    hint.kind = HintKind::SurveyShip;
    hint.site = SiteFor(state, ModuleKind::Shipyard);
    hint.shipKind = ShipKind::Survey;
    const std::optional<BodyId> target = SurveyTarget(_view, _system, home.body, _now);
    const ShipReport* docked = nullptr;
    for (const ShipReport& ship : home.fleet)
    {
      if (ship.kind == ShipKind::Survey && ship.status == ShipStatus::Docked)
      {
        docked = &ship;
        break;
      }
    }
    bool queued = false;
    for (const QueuedShipReport& ship : home.ships)
    {
      queued = queued || ship.kind == ShipKind::Survey;
    }
    if (docked != nullptr && target.has_value())
    {
      hint.point = HintPoint::Send;
      hint.ship = docked->ship;
      hint.to = *target;
    }
    else
    {
      hint.point = queued || docked != nullptr ? HintPoint::ShipQueue : HintPoint::Ship;
    }
    pending.push_back(hint);
  }

  // Array 1, then a Lab, once the first build is done and the Shipyard stands, which frees the queue;
  // then the Lab's first research, once it stands, until anything is researched (D184's order).
  const bool queueFree = firstBuildDone && shipyardStands;
  if (queueFree && !SentBuild(_view, ModuleKind::Array) && state.QueuedLevel(ModuleKind::Array) < 1)
  {
    pending.push_back(ModuleHint(HintKind::Array, state, ModuleKind::Array));
  }
  if (queueFree && !SentBuild(_view, ModuleKind::Lab) && state.QueuedLevel(ModuleKind::Lab) < 1)
  {
    pending.push_back(ModuleHint(HintKind::Lab, state, ModuleKind::Lab));
  }
  const bool labStands = state.Level(ModuleKind::Lab) >= 1;
  bool researched = false;
  for (const bool item : state.researched)
  {
    researched = researched || item;
  }
  if (labStands && !researched)
  {
    ChamberlainHint hint;
    hint.kind = HintKind::Research;
    hint.point = HintPoint::Research;
    hint.site = SiteFor(state, ModuleKind::Lab);
    pending.push_back(hint);
  }

  // The standing answer for unknown ships, D184's last step: once the Lab stands, until one is set.
  if (labStands && !SentOrder(_view, [](const Order& _order) { return _order.kind == OrderKind::SetStandingAnswer; }))
  {
    ChamberlainHint hint;
    hint.kind = HintKind::StandingAnswer;
    hint.point = HintPoint::Standing;
    hint.situationKind = SituationKind::UnknownContactInbound;
    hint.region = home.region;
    pending.push_back(hint);
  }
  return pending;
}

std::vector<ChamberlainHint> ChamberlainHintsAt(const PlaceView& _view, const StarSystem& _system, SimTime _now)
{
  std::vector<ChamberlainHint> shown = PendingHintsAt(_view, _system, _now);
  if (shown.size() > MAX_SHOWN_HINTS)
  {
    shown.resize(MAX_SHOWN_HINTS);
  }
  return shown;
}

} // namespace CommonLogic
