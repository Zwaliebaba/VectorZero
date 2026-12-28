#include "pch.h"

#include "ChamberlainHint.h"

#include "Flight.h"
#include "Order.h"
#include "OutpostReport.h"
#include "PlaceView.h"
#include "Pool.h"
#include "Report.h"
#include "RequestDraft.h"
#include "ResearchReport.h"
#include "Situation.h"
#include "Tuning.h"
#include "Vec2.h"

#include <algorithm>
#include <cstddef>
#include <cstdint>
#include <optional>
#include <span>
#include <vector>

namespace CommonLogic
{

namespace
{

/// Whether _record's order was not refused or lapsed when it landed: so far as the seat knows, carried out.
[[nodiscard]] bool Carried(const OrderRecord& _record)
{
  return !_record.lapsed && !_record.refusal.has_value() && !_record.shipRefusal.has_value() && !_record.sendRefusal.has_value() &&
         !_record.researchRefusal.has_value();
}

/// The first order the seat sent that passes _test and was not refused or lapsed when it landed. A
/// refused order was never carried out, so a hint it would have done stays.
template <typename Test> [[nodiscard]] const OrderRecord* FirstSent(const PlaceView& _view, Test _test)
{
  for (const OrderRecord& record : _view.Orders())
  {
    if (Carried(record) && _test(record.order))
    {
      return &record;
    }
  }
  return nullptr;
}

/// Whether the seat sent an order that passes _test and that was not refused or lapsed when it landed.
template <typename Test> [[nodiscard]] bool SentOrder(const PlaceView& _view, Test _test)
{
  return FirstSent(_view, _test) != nullptr;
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

/// Where the next level of _kind goes: its own site when it stands or is queued, else a free one, and
/// none for the walls, which take no site (D131).
[[nodiscard]] std::int32_t SiteFor(const OutpostState& _state, ModuleKind _kind)
{
  if (!TakesSite(_kind))
  {
    return NO_SITE;
  }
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

/// The first docked survey ship of the home outpost, wherever it is docked.
[[nodiscard]] const ShipReport* DockedSurveyShip(const OutpostReport& _home)
{
  for (const ShipReport& ship : _home.fleet)
  {
    if (ship.kind == ShipKind::Survey && ship.status == ShipStatus::Docked)
    {
      return &ship;
    }
  }
  return nullptr;
}

/// How many survey sends the seat has made, not refused.
[[nodiscard]] std::size_t SurveySends(const PlaceView& _view)
{
  std::size_t sends = 0;
  for (const OrderRecord& record : _view.Orders())
  {
    if (!record.lapsed && !record.sendRefusal.has_value() && record.order.kind == OrderKind::SendShip &&
        record.order.errand == ShipErrand::Survey)
    {
      ++sends;
    }
  }
  return sends;
}

/// Whether _item is done for the research hint: a StartResearch for it sent and not refused, or it
/// queued or researched by the seat's latest research report (D190).
[[nodiscard]] bool ResearchDone(const PlaceView& _view, const OutpostState& _state, ResearchItem _item)
{
  const auto index = static_cast<std::size_t>(_item);
  if (_state.researched[index])
  {
    return true;
  }
  if (const ResearchReading* reading = _view.Research(); reading != nullptr)
  {
    const std::vector<ResearchItem> queued = reading->report.QueuedItems();
    if (reading->report.researched[index] || std::ranges::find(queued, _item) != queued.end())
    {
      return true;
    }
  }
  return SentOrder(_view, [_item](const Order& _order) { return _order.kind == OrderKind::StartResearch && _order.research == _item; });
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

/// Whether _body lies outside the bound group of _home: another group, which a colony is founded in.
[[nodiscard]] bool Far(const StarSystem& _system, BodyId _home, BodyId _body)
{
  return _home.index < _system.BodyCount() && _body.index < _system.BodyCount() && !_system.SameGroup(_home, _body);
}

/// The seat's first send of a settler to found in another group, not refused or lapsed: the far
/// founding SB.11's hints anchor on, which the view keeps however the colony fares since.
[[nodiscard]] const OrderRecord* FirstFarFounding(const PlaceView& _view, const StarSystem& _system, BodyId _home)
{
  return FirstSent(_view,
                   [&](const Order& _order) {
                     return _order.kind == OrderKind::SendShip && _order.errand == ShipErrand::Found && Far(_system, _home, _order.site);
                   });
}

/// Whether _item is researched, by the home outpost's state or the latest research report.
[[nodiscard]] bool Researched(const PlaceView& _view, const OutpostState& _state, ResearchItem _item)
{
  const auto index = static_cast<std::size_t>(_item);
  const ResearchReading* reading = _view.Research();
  return _state.researched[index] || (reading != nullptr && reading->report.researched[index]);
}

/// The first docked ship of _kind among the home outpost's, wherever it is docked.
[[nodiscard]] const ShipReport* DockedShip(const OutpostReport& _home, ShipKind _kind)
{
  const auto ship = std::ranges::find_if(_home.fleet, [_kind](const ShipReport& _ship)
                                         { return _ship.kind == _kind && _ship.status == ShipStatus::Docked; });
  return ship != _home.fleet.end() ? &*ship : nullptr;
}

/// Where the charter's settler founds: Marrow, by the owner's choice (D448), while the seat has no base there and
/// raiders are not known to fly from it. Otherwise the nearest body to _from at _now in another group than the
/// home's, with no base of the seat's, surveyed if any such is.
[[nodiscard]] std::optional<BodyId> FoundTarget(const PlaceView& _view, const StarSystem& _system, BodyId _home, BodyId _from, SimTime _now)
{
  const double seconds = _now.InSeconds();
  const Vec2 here = _system.BodyPositionAt(_from, seconds);
  const std::span<const OutpostReading> outposts = _view.Outposts();
  const auto open = [&](BodyId _body)
  {
    const bool held = std::ranges::any_of(outposts, [_body](const OutpostReading& _base) { return _base.report.body == _body; });
    return Far(_system, _home, _body) && !held && _view.FindRaidSource(_body) == nullptr;
  };
  if (const std::optional<BodyId> marrow = _system.FindBody("Marrow"); marrow.has_value() && open(*marrow))
  {
    return marrow;
  }
  for (const bool surveyedOnly : {true, false})
  {
    std::optional<BodyId> nearest;
    double nearestMeters = 0.0;
    for (std::size_t index = 0; index < _system.BodyCount(); ++index)
    {
      const BodyId body{static_cast<std::uint16_t>(index)};
      if (!open(body) || (surveyedOnly && _view.FindSurvey(body) == nullptr))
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
    if (nearest.has_value())
    {
      return nearest;
    }
  }
  return std::nullopt;
}

/// Whether the home outpost's stores hold _materialsTenths and _propellantTenths above their reserves at
/// _now: each carried from its report at its rate, never past its limit, as the base view carries it
/// (BaseFeed::StoreAt). A base at home reports when something changes there, not every day.
[[nodiscard]] bool HomeHolds(const OutpostReport& _home, SimTime _now, std::int64_t _materialsTenths, std::int64_t _propellantTenths)
{
  const auto holds = [&](Resource _resource, std::int64_t _tenths)
  {
    const StoreReport* store = _home.Store(_resource);
    if (store == nullptr)
    {
      return false;
    }
    const Pool pool(store->amountTenths, store->ratePerDayTenths, _home.asOf, store->limitTenths);
    return pool.AmountTenthsAt(std::max(_now, _home.asOf)) - store->reserveTenths >= _tenths;
  };
  return holds(Resource::Materials, _materialsTenths) && holds(Resource::Propellant, _propellantTenths);
}

/// _module's next level for the hint _kind, or what the client's own rules of the queue say it needs
/// first (RefusalFor): Command where its level gates it or no site is free for what it needs, a
/// Habitat where its staff do not fit. Each is a wait while its own level is queued already.
[[nodiscard]] ChamberlainHint NextLevel(HintKind _kind, const OutpostState& _state, ModuleKind _module)
{
  ModuleKind module = _module;
  for (std::size_t step = 0; step < MODULE_KIND_COUNT; ++step)
  {
    if (_state.QueuedLevel(module) > _state.Level(module))
    {
      break;
    }
    const std::optional<BuildRefusal> refusal = RefusalFor(_state, module, SiteFor(_state, module));
    if (refusal == BuildRefusal::NotAllowedYet || refusal == BuildRefusal::TooFarAboveCommand || refusal == BuildRefusal::NoFreeSite)
    {
      module = ModuleKind::Command;
    }
    else if (refusal == BuildRefusal::StaffShort && module != ModuleKind::Habitat)
    {
      module =
        FirstFreeSite(_state) != NO_SITE || _state.SiteOf(ModuleKind::Habitat).has_value() ? ModuleKind::Habitat : ModuleKind::Command;
    }
    else
    {
      break;
    }
  }
  ChamberlainHint hint = ModuleHint(_kind, _state, module);
  hint.waiting = _state.QueuedLevel(module) > _state.Level(module);
  // A level from the fourth up at home that only lacks parts: the Shipyard makes them first (D389; C-66), a
  // wait while it cannot.
  if (!hint.waiting && RefusalFor(_state, module, SiteFor(_state, module)) == BuildRefusal::PartsShort)
  {
    hint.point = HintPoint::Parts;
    hint.site = _state.SiteOf(ModuleKind::Shipyard).value_or(NO_SITE);
    hint.waiting = PartsRefusalFor(_state).has_value();
  }
  return hint;
}

/// The items the seat knows are researched: by the home outpost's state or the latest research report.
[[nodiscard]] ResearchedItems KnownResearched(const PlaceView& _view, const OutpostState& _state)
{
  const ResearchReading* reading = _view.Research();
  ResearchedItems researched = _state.researched;
  for (std::size_t index = 0; index < researched.size(); ++index)
  {
    researched[index] = researched[index] || (reading != nullptr && reading->report.researched[index]);
  }
  return researched;
}

/// The first of _items not yet done, as a research step of the hint _kind: where the client's rules of
/// the queue say it can be queued, a wait where they refuse it for another reason, or the Lab level
/// they say it needs. Nothing once every item is done.
[[nodiscard]] std::optional<ChamberlainHint> ResearchStep(HintKind _kind, const PlaceView& _view, const OutpostState& _state,
                                                          std::span<const ResearchItem> _items)
{
  const ResearchReading* reading = _view.Research();
  const std::vector<ResearchItem> queued = reading != nullptr ? reading->report.QueuedItems() : std::vector<ResearchItem>{};
  const ResearchState research{KnownResearched(_view, _state), queued};
  for (const ResearchItem item : _items)
  {
    if (ResearchDone(_view, _state, item))
    {
      continue;
    }
    const std::optional<ResearchRefusal> refusal = ResearchRefusalFor(research, item, _state.Level(ModuleKind::Lab));
    if (refusal == ResearchRefusal::NoLab || refusal == ResearchRefusal::LabTooLow)
    {
      return NextLevel(_kind, _state, ModuleKind::Lab);
    }
    ChamberlainHint hint;
    hint.kind = _kind;
    hint.point = HintPoint::Research;
    hint.site = SiteFor(_state, ModuleKind::Lab);
    hint.research = item;
    hint.waiting = refusal.has_value();
    return hint;
  }
  return std::nullopt;
}

/// A wait on the Lab while _item, queued, is researched.
[[nodiscard]] ChamberlainHint ResearchWait(HintKind _kind, const OutpostState& _state, ResearchItem _item)
{
  ChamberlainHint hint;
  hint.kind = _kind;
  hint.point = HintPoint::Research;
  hint.site = SiteFor(_state, ModuleKind::Lab);
  hint.research = _item;
  hint.waiting = true;
  return hint;
}

/// The dug-in hint's step now (D135, D136): Defences 1, which needs no research (D133) and rises while
/// the rest is researched; then the Guard branch to Dug-in defences; then Defences up to
/// DUG_IN_DEFENSES_LEVEL, each level waited for while it rises.
[[nodiscard]] ChamberlainHint DugInStep(const PlaceView& _view, const OutpostState& _state)
{
  if (_state.QueuedLevel(ModuleKind::Defenses) < 1)
  {
    return NextLevel(HintKind::DugIn, _state, ModuleKind::Defenses);
  }
  if (const std::optional<ChamberlainHint> step = ResearchStep(HintKind::DugIn, _view, _state, DUG_IN_RESEARCH); step.has_value())
  {
    return *step;
  }
  if (!Researched(_view, _state, ResearchItem::DugInDefenses))
  {
    return ResearchWait(HintKind::DugIn, _state, ResearchItem::DugInDefenses);
  }
  return NextLevel(HintKind::DugIn, _state, ModuleKind::Defenses);
}

/// The threats the seat heard of in _region, unknown contacts inbound, by when each opened.
[[nodiscard]] std::vector<std::size_t> ThreatsIn(std::span<const SituationReading> _situations, PlaceId _region)
{
  std::vector<std::size_t> threats;
  for (std::size_t index = 0; index < _situations.size(); ++index)
  {
    if (_situations[index].report.situation.about.kind == SituationKind::UnknownContactInbound &&
        _situations[index].report.region == _region)
    {
      threats.push_back(index);
    }
  }
  std::ranges::stable_sort(threats, {}, [&](std::size_t _index) { return _situations[_index].report.situation.opened; });
  return threats;
}

/// What the charter needs now (D90, D108): Reach's research in order, each where the client's own rules
/// of the queue say it can be queued, or the Lab they say it needs; then a settler, the Shipyard
/// level it needs, built, and sent to found, the build and the send each waiting while the home
/// stores do not hold their goods.
[[nodiscard]] std::optional<ChamberlainHint> CharterNeed(const PlaceView& _view, const StarSystem& _system, const OutpostReport& _home,
                                                         SimTime _now)
{
  const OutpostState& state = _home.state;
  if (const std::optional<ChamberlainHint> step = ResearchStep(HintKind::Charter, _view, state, REACH_RESEARCH); step.has_value())
  {
    return step;
  }
  if (!Researched(_view, state, ResearchItem::GovernorsCharter))
  {
    return ResearchWait(HintKind::Charter, state, ResearchItem::GovernorsCharter);
  }
  if (state.Level(ModuleKind::Shipyard) < ShipyardLevelFor(ShipKind::Settler))
  {
    return NextLevel(HintKind::Charter, state, ModuleKind::Shipyard);
  }
  ChamberlainHint hint;
  hint.kind = HintKind::Charter;
  hint.site = SiteFor(state, ModuleKind::Shipyard);
  hint.shipKind = ShipKind::Settler;
  if (const ShipReport* settler = DockedShip(_home, ShipKind::Settler); settler != nullptr)
  {
    const std::optional<BodyId> target = FoundTarget(_view, _system, _home.body, settler->body, _now);
    if (!target.has_value())
    {
      return std::nullopt;
    }
    hint.point = HintPoint::Send;
    hint.ship = settler->ship;
    hint.from = settler->body;
    hint.to = *target;
    hint.errand = ShipErrand::Found;
    // The goods the send takes from home (D45): the flight's propellant, and the colony's cargo unless it is
    // aboard already. A settler founding where it is docked flies nowhere (D447).
    if (!_view.CarriesColonyCargo(settler->ship, _system, _home.body))
    {
      hint.materialsTenths = COLONY_CARGO_MATERIALS * TENTHS_PER_UNIT;
      hint.propellantTenths = COLONY_CARGO_PROPELLANT * TENTHS_PER_UNIT;
    }
    if (const std::optional<Flight> flight =
          PlanFlight(_system, settler->body, *target, _now, {ShipThrustMilliG(ShipKind::Settler), std::nullopt});
        settler->body != *target && flight.has_value())
    {
      hint.propellantTenths += PropellantChargeTenths(*flight, std::max(1, ShipStrengthPoints(ShipKind::Settler)));
    }
    hint.waiting = !HomeHolds(_home, _now, hint.materialsTenths, hint.propellantTenths);
    return hint;
  }
  const bool building = std::ranges::any_of(_home.ships, [](const QueuedShipReport& _ship) { return _ship.kind == ShipKind::Settler; });
  hint.point = building ? HintPoint::ShipQueue : HintPoint::Ship;
  // A settler the stores cannot pay for is refused (ShipRefusal::GoodsShort): until they can, a wait.
  if (!building)
  {
    const ModuleCost cost = ShipCost(ShipKind::Settler);
    hint.waiting = !HomeHolds(_home, _now, cost.materialsTenths, cost.propellantTenths);
  }
  return hint;
}

/// The charter's step now: what it needs, or while that waits, on research, a level or the stores, the
/// next level of the Ice Works up to CHARTER_ICE_WORKS_LEVEL (D261), for the propellant the settler and
/// its send take from home.
[[nodiscard]] std::optional<ChamberlainHint> CharterStep(const PlaceView& _view, const StarSystem& _system, const OutpostReport& _home,
                                                         SimTime _now)
{
  const std::optional<ChamberlainHint> need = CharterNeed(_view, _system, _home, _now);
  if (need.has_value() && need->waiting && _home.state.Level(ModuleKind::IceWorks) < CHARTER_ICE_WORKS_LEVEL)
  {
    // Parts already being made for it are waited for, as the level itself would be.
    const bool making = std::ranges::any_of(_home.ships, [](const QueuedShipReport& _ship) { return _ship.parts > 0; });
    if (const ChamberlainHint ice = NextLevel(HintKind::Charter, _home.state, ModuleKind::IceWorks);
        !ice.waiting && !(ice.point == HintPoint::Parts && making))
    {
      return ice;
    }
  }
  return need;
}

/// What _reading says _kind's good is on its field: ore for a Mine, ice for an Ice works.
[[nodiscard]] std::int32_t ReadingOfGood(const FieldReading& _reading, ModuleKind _kind)
{
  return _kind == ModuleKind::IceWorks ? _reading.iceThousandths : _reading.oreThousandths;
}

/// The first run's step (D378; C-63): the first built works, in the order of its sites, whose run has
/// ended or ends within FIRST_RUN_AHEAD_HOURS of _now, to be set on the half-day run. Done once a run is
/// set, by this hint or any other way.
[[nodiscard]] std::optional<ChamberlainHint> FirstRunStep(const PlaceView& _view, const OutpostState& _state, SimTime _now)
{
  if (SentOrder(_view, [](const Order& _order) { return _order.kind == OrderKind::SetRun; }))
  {
    return std::nullopt;
  }
  for (const WorksPlace& works : _state.ground.Works())
  {
    const std::optional<ModuleKind> kind = _state.ModuleAt(works.site);
    if (works.run == NO_RUN || !kind.has_value() || _state.LevelAt(works.site) < 1 ||
        (works.runUntil.has_value() && *works.runUntil > _now + SimDuration::Hours(FIRST_RUN_AHEAD_HOURS)))
    {
      continue;
    }
    ChamberlainHint hint;
    hint.kind = HintKind::FirstRun;
    hint.point = HintPoint::Run;
    hint.module = *kind;
    hint.site = works.site;
    hint.field = works.field;
    hint.run = FIRST_RUN;
    return hint;
  }
  return std::nullopt;
}

/// The field the first look is for (C-63): the field of a works that has no reading, in the order of
/// their sites, else the free field nearest the foot that has none, the lowest first among those as
/// near. NO_FIELD when every field has one.
[[nodiscard]] std::int32_t FirstLookField(const GroundState& _ground)
{
  const auto unread = [&](std::int32_t _field)
  { return _field >= 0 && _field < _ground.fieldCount && !_ground.readings[static_cast<std::size_t>(_field)].has_value(); };
  for (const WorksPlace& works : _ground.Works())
  {
    if (unread(works.field))
    {
      return works.field;
    }
  }
  if (_ground.foot < 0 || _ground.foot >= _ground.fieldCount)
  {
    return NO_FIELD;
  }
  const FieldPlace foot = _ground.fields[static_cast<std::size_t>(_ground.foot)];
  std::int32_t nearest = NO_FIELD;
  std::int32_t nearestDistance = 0;
  for (std::int32_t field = 0; field < _ground.fieldCount; ++field)
  {
    if (!unread(field) || _ground.IsTaken(field))
    {
      continue;
    }
    const std::int32_t distance = FieldDistance(_ground.fields[static_cast<std::size_t>(field)], foot);
    if (nearest == NO_FIELD || distance < nearestDistance)
    {
      nearest = field;
      nearestDistance = distance;
    }
  }
  return nearest;
}

/// The first look's step (D379; C-63): once the Array holds a look at _now, the field FirstLookField
/// names. Done once a look is spent.
[[nodiscard]] std::optional<ChamberlainHint> FirstLookStep(const PlaceView& _view, const OutpostState& _state, SimTime _now)
{
  if (SentOrder(_view, [](const Order& _order) { return _order.kind == OrderKind::Prospect; }))
  {
    return std::nullopt;
  }
  const GroundState& ground = _state.ground;
  const std::int32_t array = _state.Level(ModuleKind::Array);
  if (array < 1 || LooksAt(ground.looks, array, std::max(_now, ground.looks.since)).held < 1)
  {
    return std::nullopt;
  }
  const std::int32_t field = FirstLookField(ground);
  if (field == NO_FIELD)
  {
    return std::nullopt;
  }
  ChamberlainHint hint;
  hint.kind = HintKind::FirstLook;
  hint.point = HintPoint::Look;
  hint.field = field;
  return hint;
}

/// The first move's step (D384; C-63): the first built works standing still, in the order of its sites,
/// whose field has a reading, and the read field it may move to that holds the most of its good, once
/// that is FIRST_MOVE_GAIN_HUNDREDTHS of its own reading. Done once a works is moved.
[[nodiscard]] std::optional<ChamberlainHint> FirstMoveStep(const PlaceView& _view, const OutpostState& _state)
{
  if (SentOrder(_view, [](const Order& _order) { return _order.kind == OrderKind::MoveWorks; }))
  {
    return std::nullopt;
  }
  const GroundState& ground = _state.ground;
  for (const WorksPlace& works : ground.Works())
  {
    const std::optional<ModuleKind> kind = _state.ModuleAt(works.site);
    if (works.moving || !kind.has_value() || _state.LevelAt(works.site) < 1 || works.field < 0 || works.field >= ground.fieldCount)
    {
      continue;
    }
    const std::optional<FieldReading>& own = ground.readings[static_cast<std::size_t>(works.field)];
    if (!own.has_value())
    {
      continue;
    }
    const std::int32_t enough = ReadingOfGood(*own, *kind) * FIRST_MOVE_GAIN_HUNDREDTHS / 100;
    std::int32_t best = NO_FIELD;
    std::int32_t bestReading = 0;
    for (std::int32_t field = 0; field < ground.fieldCount; ++field)
    {
      const std::optional<FieldReading>& reading = ground.readings[static_cast<std::size_t>(field)];
      const std::int32_t holds = reading.has_value() ? ReadingOfGood(*reading, *kind) : 0;
      if (reading.has_value() && holds >= enough && (best == NO_FIELD || holds > bestReading) &&
          !MoveRefusalFor(_state, works.site, field).has_value())
      {
        best = field;
        bestReading = holds;
      }
    }
    if (best != NO_FIELD)
    {
      ChamberlainHint hint;
      hint.kind = HintKind::FirstMove;
      hint.point = HintPoint::Move;
      hint.module = *kind;
      hint.site = works.site;
      hint.field = best;
      return hint;
    }
  }
  return std::nullopt;
}

} // namespace

std::optional<BodyId> NextSurveyTarget(const PlaceView& _view, const StarSystem& _system, BodyId _from, BodyId _home, SimTime _now)
{
  if (_from.index >= _system.BodyCount())
  {
    return std::nullopt;
  }
  const double seconds = _now.InSeconds();
  const Vec2 here = _system.BodyPositionAt(_from, seconds);
  std::optional<BodyId> nearest;
  double nearestMeters = 0.0;
  for (std::size_t index = 0; index < _system.BodyCount(); ++index)
  {
    const BodyId body{static_cast<std::uint16_t>(index)};
    if (body == _from || body == _home || _view.FindSurvey(body) != nullptr || _view.FindRaidSource(body) != nullptr)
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

  // Shield 1 against the first threat (D261): from when it is heard, until the seat has sent its build,
  // or overtaken by the level standing or queued. The fight takes the level down (D136), not the order.
  if (FirstThreat(situations).has_value() && !SentBuild(_view, ModuleKind::Defenses) && state.QueuedLevel(ModuleKind::Defenses) < 1)
  {
    pending.push_back(NextLevel(HintKind::Shield, state, ModuleKind::Defenses));
  }

  // The ground's first run (C-63), before the first session's builds: a works whose run has ended makes
  // nothing until one is set. From its trigger until a run is set, whatever set it.
  if (const std::optional<ChamberlainHint> run = state.ground.Has() ? FirstRunStep(_view, state, _now) : std::nullopt; run.has_value())
  {
    pending.push_back(*run);
  }

  // D184's first build, reordered by D262: a Shipyard, then Array 1 behind it, so that something new is
  // done every step of the first session. Each is done by its order, or overtaken by the level
  // standing or queued.
  const bool shipyardDone = SentBuild(_view, ModuleKind::Shipyard) || state.QueuedLevel(ModuleKind::Shipyard) >= 1;
  const bool arrayDone = SentBuild(_view, ModuleKind::Array) || state.QueuedLevel(ModuleKind::Array) >= 1;
  if (!shipyardDone)
  {
    pending.push_back(ModuleHint(HintKind::FirstBuild, state, ModuleKind::Shipyard));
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
    const ShipReport* docked = DockedSurveyShip(home);
    // Measured from where the ship is docked: one moved to a body first cannot be sent to that body again.
    const std::optional<BodyId> target = docked != nullptr ? NextSurveyTarget(_view, _system, docked->body, home.body, _now) : std::nullopt;
    // A batch of parts stands in the queue as a survey ship's kind, and is none (C-66).
    const bool queued =
      std::ranges::any_of(home.ships, [](const QueuedShipReport& _ship) { return _ship.kind == ShipKind::Survey && _ship.parts == 0; });
    // One sent somewhere without surveying is on its way: there is nothing to build, and nothing to send until it lands.
    const auto away = std::ranges::find_if(home.fleet, [](const ShipReport& _ship)
                                           { return _ship.kind == ShipKind::Survey && _ship.status == ShipStatus::Flying; });
    if (docked != nullptr && target.has_value())
    {
      hint.point = HintPoint::Send;
      hint.ship = docked->ship;
      hint.from = docked->body;
      hint.to = *target;
      hint.errand = ShipErrand::Survey;
    }
    else if (away != home.fleet.end())
    {
      hint.point = HintPoint::Send;
      hint.ship = away->ship;
      hint.from = away->body;
      hint.to = away->to;
      hint.errand = ShipErrand::Survey;
      hint.waiting = true;
    }
    else
    {
      hint.point = queued || docked != nullptr ? HintPoint::ShipQueue : HintPoint::Ship;
    }
    pending.push_back(hint);
  }

  // Array 1 behind the Shipyard, as the queue's second; then a Lab once the Shipyard stands, and Mine 2
  // once the Array stands, each taking the slot the build before it frees (D262); then the Lab's first
  // research, once it stands.
  if (shipyardDone && !arrayDone)
  {
    pending.push_back(ModuleHint(HintKind::Array, state, ModuleKind::Array));
  }
  const bool labDone = SentBuild(_view, ModuleKind::Lab) || state.QueuedLevel(ModuleKind::Lab) >= 1;
  if (arrayDone && shipyardStands && !labDone)
  {
    pending.push_back(ModuleHint(HintKind::Lab, state, ModuleKind::Lab));
  }
  const bool mineDone = SentBuild(_view, ModuleKind::Mine) || state.QueuedLevel(ModuleKind::Mine) >= 2;
  if (labDone && state.Level(ModuleKind::Array) >= 1 && !mineDone)
  {
    pending.push_back(ModuleHint(HintKind::Mine, state, ModuleKind::Mine));
  }
  // The research step queues two (D190): the settler ship, then the guard ship behind it. The hint
  // names the first not yet done, and leaves once both are.
  const bool labStands = state.Level(ModuleKind::Lab) >= 1;
  if (labStands)
  {
    for (const ResearchItem item : FIRST_SESSION_RESEARCH)
    {
      if (!ResearchDone(_view, state, item))
      {
        ChamberlainHint hint;
        hint.kind = HintKind::Research;
        hint.point = HintPoint::Research;
        hint.site = SiteFor(state, ModuleKind::Lab);
        hint.research = item;
        pending.push_back(hint);
        break;
      }
    }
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

  // The survey ship on to the next body (D192): once the seat has heard its first survey, and the
  // ship is docked again, until a second survey send.
  if (!_view.Surveys().empty() && SurveySends(_view) == 1)
  {
    if (const ShipReport* docked = DockedSurveyShip(home); docked != nullptr)
    {
      if (const std::optional<BodyId> target = NextSurveyTarget(_view, _system, docked->body, home.body, _now); target.has_value())
      {
        ChamberlainHint hint;
        hint.kind = HintKind::SurveyOnward;
        hint.point = HintPoint::Send;
        hint.ship = docked->ship;
        hint.from = docked->body;
        hint.to = *target;
        hint.errand = ShipErrand::Survey;
        pending.push_back(hint);
      }
    }
  }

  // The ground's first look and first move (C-63), each from its trigger until its order is sent, whatever
  // sent it.
  if (state.ground.Has())
  {
    for (const std::optional<ChamberlainHint>& step : {FirstLookStep(_view, state, _now), FirstMoveStep(_view, state)})
    {
      if (step.has_value())
      {
        pending.push_back(*step);
      }
    }
  }

  // Stage B's firsts (SB.11, ADR-070). The charter and the first request wait for a week into the run,
  // so that stage A's week keeps D184's hints alone.
  const bool stageB = _now >= SimTime::Start() + SimDuration::Days(STAGE_B_FROM_DAYS);

  // The walls for the raid after the scout (D261), from stage B until Dug-in defences is researched and
  // Defences stand at DUG_IN_DEFENSES_LEVEL, or the second threat heard at home has ended: the raid they
  // were for has been met. It ends when the raid fights or turns away, and the base's report of a level
  // lost in that fight (D136) is heard with it, at home where no light is crossed. Before it, nothing at
  // home fights to take a standing level down, so the hint never comes back. Not when it is answered:
  // doctrine applies at its act-by, hours before the raid lands.
  const std::vector<std::size_t> homeThreats = ThreatsIn(situations, home.region);
  const bool raidMet = homeThreats.size() >= 2 && situations[homeThreats[1]].report.situation.ended.has_value();
  const bool dugIn = Researched(_view, state, ResearchItem::DugInDefenses) && state.Level(ModuleKind::Defenses) >= DUG_IN_DEFENSES_LEVEL;
  if (stageB && !raidMet && !dugIn)
  {
    pending.push_back(DugInStep(_view, state));
  }
  const std::span<const RequestReading> requests = _view.Requests();
  if (stageB && !requests.empty())
  {
    // The first request heard, until the seat answers a request, this one or any other (D261). Several
    // may be heard between two visits: the hint waits for the seat, not for the next request. One its
    // governor has in hand, or took, is not the seat's to answer (D431).
    const RequestReading& first = *std::ranges::min_element(requests, {}, &RequestReading::received);
    const RequestStanding standing = StandingOf(_view, first.report, _now);
    if (standing != RequestStanding::WithGovernor && standing != RequestStanding::Taken &&
        !SentOrder(_view, [](const Order& _order) { return _order.kind == OrderKind::AnswerRequest; }))
    {
      ChamberlainHint hint;
      hint.kind = HintKind::FirstRequest;
      hint.point = HintPoint::Request;
      hint.request = first.report.request;
      hint.to = first.report.body;
      pending.push_back(hint);
    }
  }

  // The charter, until a settler is sent to found in another group or a base there is heard of.
  const OrderRecord* founding = FirstFarFounding(_view, _system, home.body);
  const bool heldFar =
    std::ranges::any_of(outposts, [&](const OutpostReading& _base) { return Far(_system, home.body, _base.report.body); });
  if (stageB && founding == nullptr && !heldFar)
  {
    if (const std::optional<ChamberlainHint> hint = CharterStep(_view, _system, home, _now); hint.has_value())
    {
      pending.push_back(*hint);
    }
  }

  // The first colony's first report: from when it is heard until the seat sets the colony's plan, or
  // FIRST_FAR_REPORT_HINT_SUMMARIES daily summaries after the founding the first far send planned.
  if (founding != nullptr)
  {
    const auto colony =
      std::ranges::find_if(outposts, [founding](const OutpostReading& _base) { return _base.report.body == founding->order.site; });
    if (colony != outposts.end())
    {
      const PlaceId region = colony->report.region;
      const bool planSet =
        SentOrder(_view, [region](const Order& _order) { return _order.kind == OrderKind::SetPlan && _order.recipient == region; });
      const std::optional<Flight> flight =
        PlanFlight(_system, home.body, founding->order.site, founding->drafted.lands, {ShipThrustMilliG(ShipKind::Settler), std::nullopt});
      const bool past = flight.has_value() && _now >= flight->arrival + SimDuration::Days(FOUND_BUILD_DAYS) +
                                                        SimDuration::Hours(SUMMARY_INTERVAL_HOURS * FIRST_FAR_REPORT_HINT_SUMMARIES);
      if (!planSet && !past)
      {
        ChamberlainHint hint;
        hint.kind = HintKind::FirstFarReport;
        hint.point = HintPoint::Outpost;
        hint.to = colony->report.body;
        hint.region = region;
        pending.push_back(hint);
      }
    }
  }

  // The seat's first cargo between groups: from when it is sent until it lands, as its flight was
  // planned from when the order reached the freighter's base. The governors' own convoys, by the
  // supply rule, leave the seat no record, and are not hinted.
  if (const OrderRecord* cargo = FirstSent(_view, [](const Order& _order) { return _order.kind == OrderKind::SendCargo; });
      cargo != nullptr)
  {
    const auto base =
      std::ranges::find_if(outposts, [cargo](const OutpostReading& _held) { return _held.report.region == cargo->order.recipient; });
    if (base != outposts.end())
    {
      const std::optional<Flight> flight = PlanFlight(_system, base->report.body, cargo->order.site, cargo->drafted.lands,
                                                      {ShipThrustMilliG(ShipKind::Freighter), std::nullopt});
      if (flight.has_value() && _now < flight->arrival)
      {
        ChamberlainHint hint;
        hint.kind = HintKind::FirstConvoy;
        hint.point = HintPoint::Outpost;
        hint.ship = cargo->order.ship;
        hint.from = base->report.body;
        hint.to = cargo->order.site;
        hint.at = flight->arrival;
        hint.materialsTenths = cargo->order.cargoMaterialsTenths;
        hint.propellantTenths = cargo->order.cargoPropellantTenths;
        pending.push_back(hint);
      }
    }
  }
  return pending;
}

std::optional<ExpeditionShort> ExpeditionShortAt(const PlaceView& _view, const StarSystem& _system, SimTime _now)
{
  const std::span<const OutpostReading> outposts = _view.Outposts();
  if (outposts.empty())
  {
    return std::nullopt;
  }
  const OutpostReport& home = outposts.front().report;
  const bool heldFar =
    std::ranges::any_of(outposts, [&](const OutpostReading& _base) { return Far(_system, home.body, _base.report.body); });
  if (FirstFarFounding(_view, _system, home.body) != nullptr || heldFar)
  {
    return std::nullopt;
  }
  const std::optional<ChamberlainHint> need = CharterNeed(_view, _system, home, _now);
  if (!need.has_value() || need->point != HintPoint::Send || !need->waiting)
  {
    return std::nullopt;
  }
  // What each store lacks: the goods less what it holds above its reserve, carried as HomeHolds carries it.
  const auto shortOf = [&](Resource _resource, std::int64_t _tenths) -> std::int64_t
  {
    const StoreReport* store = home.Store(_resource);
    if (store == nullptr)
    {
      return _tenths;
    }
    const Pool pool(store->amountTenths, store->ratePerDayTenths, home.asOf, store->limitTenths);
    return std::max<std::int64_t>(0, _tenths - (pool.AmountTenthsAt(std::max(_now, home.asOf)) - store->reserveTenths));
  };
  return ExpeditionShort{need->to, need->ship, shortOf(Resource::Materials, need->materialsTenths),
                         shortOf(Resource::Propellant, need->propellantTenths)};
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
