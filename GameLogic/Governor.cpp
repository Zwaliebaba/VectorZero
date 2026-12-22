#include "pch.h"

#include "Governor.h"

#include "AnswerComparison.h"
#include "FirstWeek.h"
#include "RunRecorder.h"

#include "LightDelay.h"
#include "RulersDesk.h"
#include "SaveArchive.h"
#include "StarSystem.h"
#include "TemperamentPreset.h"
#include "Track.h"
#include "Tuning.h"
#include "Universe.h"

#include <algorithm>
#include <array>
#include <cstdint>
#include <expected>
#include <optional>
#include <span>
#include <tuple>
#include <vector>

namespace GameLogic
{

using CommonLogic::BodyId;
using CommonLogic::ForceId;
using CommonLogic::Response;
using CommonLogic::SimDuration;
using CommonLogic::SimTime;
using CommonLogic::Situation;
using CommonLogic::SituationKind;
using CommonLogic::SituationSubject;

namespace
{

// The least a situation and a purchase take on disk.
constexpr std::size_t SITUATION_BYTES = 4 + 1 + 4 + 1 + 8 + 1 + 1 + 1 + 1 + 1 + 1;
constexpr std::size_t PURCHASE_BYTES = 4 + 8;
constexpr std::size_t BUILD_BYTES = 8 + 2 + 1 + 2 + 1;

constexpr std::int64_t TENTHS = 10;

/// Past this a buy-off's price stops rising: no store holds it, so it is never paid.
constexpr std::int64_t BUY_OFF_PRICE_CEILING_TENTHS = std::int64_t{1} << 50;

/// Where a band of strength puts a burning contact, never under a point; a dark one shows nothing
/// until it brakes (section 13).
/// The field an order names on the home's ground: its pool, less one; nothing for 0 (C-58).
[[nodiscard]] std::optional<std::int32_t> FieldOf(const CommonLogic::Order& _order) noexcept
{
  // A field past the ground's is refused as no such field.
  return _order.pool == 0 ? std::nullopt
                          : std::optional<std::int32_t>{static_cast<std::int32_t>(std::min<std::uint32_t>(_order.pool, 1000) - 1)};
}

[[nodiscard]] std::int32_t BandPoints(const CommonLogic::TrackReport& _report) noexcept
{
  if (_report.brightness == CommonLogic::Brightness::Coasting)
  {
    return 0;
  }
  return std::max(1, (_report.strengthLowPoints + _report.strengthHighPoints) / 2);
}

/// Whether _view may count the contact of _track as an enemy of _empire: unless it names it, as a
/// shadow's sighting or a trader's call does (D140, ADR-037), as of an empire that is not.
[[nodiscard]] bool MayBeHostile(const CommonLogic::PlaceView& _view, const World& _world, const CommonLogic::Track& _track,
                                CommonLogic::EmpireId _empire)
{
  const CommonLogic::IdentificationReading* known = _view.FindIdentification(_track.contact);
  return known == nullptr || _world.AreHostile(known->identification.empire, _empire);
}

/// The contact of _situation as _view counts it: its band, or nothing where it is not tracked.
[[nodiscard]] std::int32_t ContactPoints(const CommonLogic::PlaceView& _view, const Situation& _situation)
{
  const CommonLogic::Track* track = _situation.contact.has_value() ? _view.Find(*_situation.contact) : nullptr;
  return track != nullptr ? BandPoints(track->Current().report) : 0;
}

[[nodiscard]] bool IsSettlementSituation(SituationKind _kind) noexcept
{
  return _kind == SituationKind::UnknownContactInbound || _kind == SituationKind::SettlementUnderAssault ||
         _kind == SituationKind::SettlementThreatened;
}

/// Who a buy-off pays when _raiders are bought off: the empire and base of the first of them. A
/// raider with no base is paid as its empire's raiders from nowhere (D61).
[[nodiscard]] Universe::BuyOffPayee PayeeOf(const World& _world, const std::vector<ForceId>& _raiders)
{
  const Force& raider = _world.ForceAt(_raiders.front());
  return Universe::BuyOffPayee{raider.empire, raider.home};
}

} // namespace

std::int64_t LootValueTenths(std::int64_t _materialsTenths, std::int64_t _propellantTenths) noexcept
{
  const std::int64_t materials = std::clamp<std::int64_t>(_materialsTenths, 0, BUY_OFF_PRICE_CEILING_TENTHS);
  const std::int64_t propellant = std::clamp<std::int64_t>(_propellantTenths, 0, BUY_OFF_PRICE_CEILING_TENTHS);
  return std::min(BUY_OFF_PRICE_CEILING_TENTHS, materials + propellant * CommonLogic::TRADER_MATERIALS_PER_PROPELLANT);
}

std::int64_t BuyOffPriceTenths(std::int64_t _lootTenths, std::int32_t _paid) noexcept
{
  // The share is counted in whole materials, rounded down, and never asks less than the least price.
  const std::int64_t loot = std::clamp<std::int64_t>(_lootTenths, 0, BUY_OFF_PRICE_CEILING_TENTHS);
  const std::int64_t share = loot * CommonLogic::BUY_OFF_LOOT_SHARE_PERCENT / 100 / TENTHS * TENTHS;
  std::int64_t price = std::max(CommonLogic::BUY_OFF_FIRST_PRICE_MATERIALS * TENTHS, share);
  for (std::int32_t payment = 0; payment < _paid && price < BUY_OFF_PRICE_CEILING_TENTHS; ++payment)
  {
    price = std::min(BUY_OFF_PRICE_CEILING_TENTHS, price * (100 + CommonLogic::BUY_OFF_PRICE_RISE_PERCENT) / 100);
  }
  return price;
}

std::int64_t Governor::PayableTenths(const Universe& _universe) const
{
  std::int64_t materialsTenths = 0;
  std::int64_t propellantTenths = 0;
  for (const std::uint32_t pool : _universe.m_world.PoolsOf(m_region))
  {
    const std::int64_t above = std::max<std::int64_t>(0, _universe.PoolAmountTenths(pool) - _universe.PoolReserveTenths(pool));
    (_universe.PoolResource(pool) == CommonLogic::Resource::Materials ? materialsTenths : propellantTenths) += above;
  }
  return LootValueTenths(materialsTenths, propellantTenths);
}

bool Governor::CanBuyOff(const Universe& _universe) const
{
  // Where there is loot to take, or the stores above their reserves cover the least price (D76).
  const Plunder loot = _universe.SackLootOf(m_region);
  return LootValueTenths(loot.materialsTenths, loot.propellantTenths) > 0 ||
         PayableTenths(_universe) >= CommonLogic::BUY_OFF_FIRST_PRICE_MATERIALS * TENTHS;
}

std::int64_t Governor::PriceToBuyOff(const Universe& _universe, const std::vector<ForceId>& _raiders) const
{
  // The raiders take no more than lies above the reserves: where that is short of the price, the
  // floor of D75 or a price doubled by D61, they take all of it (D76).
  const Plunder loot = _universe.SackLootOf(m_region);
  const std::int64_t price = BuyOffPriceTenths(LootValueTenths(loot.materialsTenths, loot.propellantTenths),
                                               _universe.BuyOffsPaidTo(PayeeOf(_universe.m_world, _raiders)));
  return std::min(price, PayableTenths(_universe));
}

std::int64_t Governor::PayInKind(Universe& _universe, std::int64_t _priceTenths) const
{
  // Materials first, then propellant at the trader's price, rounded up to the tenth of a unit, and
  // no store below its reserve (D76).
  std::int64_t owedTenths = _priceTenths;
  std::int64_t paidTenths = 0;
  for (const CommonLogic::Resource resource : {CommonLogic::Resource::Materials, CommonLogic::Resource::Propellant})
  {
    const std::int64_t rate = resource == CommonLogic::Resource::Materials ? 1 : CommonLogic::TRADER_MATERIALS_PER_PROPELLANT;
    for (const std::uint32_t pool : _universe.m_world.PoolsOf(m_region))
    {
      if (owedTenths <= 0 || _universe.PoolResource(pool) != resource)
      {
        continue;
      }
      const std::int64_t above = std::max<std::int64_t>(0, _universe.PoolAmountTenths(pool) - _universe.PoolReserveTenths(pool));
      const std::int64_t taken = std::min(above, (owedTenths + rate - 1) / rate);
      if (taken > 0)
      {
        _universe.Deliver(pool, -taken);
        owedTenths -= taken * rate;
        paidTenths += taken * rate;
      }
    }
  }
  return paidTenths;
}

std::optional<std::int64_t> Governor::BuyOffQuoteTenths(const Universe& _universe, const Situation& _situation) const
{
  if (_situation.about.kind != SituationKind::SettlementUnderAssault)
  {
    return std::nullopt;
  }
  const World& world = _universe.m_world;
  const CommonLogic::SettlementReading* reading =
    world.PlaceAt(m_region).view.FindSettlement(CommonLogic::BodyId{static_cast<std::uint16_t>(_situation.about.subject)});
  if (reading == nullptr || reading->report.contacts.empty() ||
      !std::ranges::all_of(reading->report.contacts, [&](ForceId _contact) { return world.IsRaider(world.ForceAt(_contact).empire); }))
  {
    return std::nullopt;
  }
  if (!CanBuyOff(_universe))
  {
    return std::nullopt;
  }
  return PriceToBuyOff(_universe, reading->report.contacts);
}

const Situation* Governor::FindOpen(const SituationSubject& _about) const noexcept
{
  const auto found = std::ranges::find_if(m_situations, [&](const Situation& _situation)
                                          { return _situation.about == _about && !_situation.ended.has_value(); });
  return found == m_situations.end() ? nullptr : &*found;
}

void Governor::Assess(Universe& _universe)
{
  const World& world = _universe.m_world;
  const Place& place = world.PlaceAt(m_region);
  const CommonLogic::PlaceView& view = place.view;
  const CommonLogic::StarSystem& system = world.System();
  const SimTime now = _universe.m_now;

  struct Wanted
  {
    SituationSubject about;
    std::optional<ForceId> contact;
  };
  std::vector<Wanted> wanted;
  std::optional<SimTime> reassess;
  const auto soonest = [&](SimTime _time)
  {
    if (_time > now && (!reassess.has_value() || _time < *reassess))
    {
      reassess = _time;
    }
  };

  // A contact the governor knows to be no enemy is no threat; one it cannot name may be.
  const auto threat = [&](const CommonLogic::Track& _track) { return MayBeHostile(view, world, _track, place.empire); };
  const SimDuration reach = SimDuration::Hours(CommonLogic::INBOUND_REACH_HOURS);

  for (const Settlement& settlement : world.Settlements())
  {
    if (settlement.region != m_region)
    {
      continue;
    }
    const CommonLogic::SettlementReading* reading = view.FindSettlement(settlement.body);
    bool threatened = false;
    for (const CommonLogic::Track& track : view.Tracks())
    {
      if (!threat(track))
      {
        continue;
      }
      const CommonLogic::TrackReport& report = track.Current().report;
      const bool arrived =
        reading != nullptr && reading->report.at >= report.lightLeft && std::ranges::binary_search(reading->report.contacts, track.contact);
      soonest(
        CommonLogic::EarliestArrival(CommonLogic::ReportAt(report, now, system, settlement.body, view.Cover()), system, settlement.body) -
        reach);
      if (arrived || !CommonLogic::IsInbound(track, now, system, settlement.body, view.Cover()))
      {
        continue;
      }
      threatened = true;
      if (view.FindIdentification(track.contact) == nullptr)
      {
        wanted.push_back({{SituationKind::UnknownContactInbound, settlement.body.index}, track.contact});
      }
    }
    const bool assault = reading != nullptr && reading->report.siegeSince.has_value();
    if (assault)
    {
      wanted.push_back({{SituationKind::SettlementUnderAssault, settlement.body.index}, std::nullopt});
    }
    if ((threatened || assault) && settlement.body != place.body)
    {
      wanted.push_back({{SituationKind::SettlementThreatened, settlement.body.index}, std::nullopt});
    }
  }

  // A convoy bound here is threatened by a track inbound to where it arrives. It is raised only
  // before the convoy enters the approach; once raised it stands until the threat goes or it lands.
  for (std::size_t index = 0; index < _universe.m_convoys.size(); ++index)
  {
    const Convoy& convoy = _universe.m_convoys[index];
    const std::optional<SettlementId> destination = world.SettlementAtBody(convoy.to);
    if (convoy.state != ConvoyState::InFlight || convoy.turnedBack || !destination.has_value() ||
        world.SettlementAt(*destination).region != m_region)
    {
      continue;
    }
    const SituationSubject about{SituationKind::ConvoyThreatened, static_cast<std::uint32_t>(index)};
    const bool open = FindOpen(about) != nullptr;
    soonest(convoy.EntersApproach());
    if (!open && now >= convoy.EntersApproach())
    {
      continue;
    }
    const auto inbound = [&](const CommonLogic::Track& _track)
    { return threat(_track) && CommonLogic::IsInbound(_track, now, system, convoy.to, view.Cover()); };
    if (std::ranges::any_of(view.Tracks(), inbound))
    {
      wanted.push_back({about, std::nullopt});
    }
  }

  // A store is running low by what it would use without rationing, so that rationing does not end
  // the situation it answers.
  for (const std::uint32_t pool : place.pools)
  {
    const std::int64_t rate = _universe.RateOf(pool, false);
    if (rate < 0 && _universe.PoolAmountTenths(pool) < CommonLogic::SUPPLY_ALARM_DAYS * -rate)
    {
      wanted.push_back({{SituationKind::SupplyLow, pool}, std::nullopt});
    }
  }

  // While a contact threatens, look again: its steady burn will not be reported again.
  const auto byContact = [](const Wanted& _wanted)
  { return _wanted.about.kind == SituationKind::UnknownContactInbound || _wanted.about.kind == SituationKind::ConvoyThreatened; };
  if (std::ranges::any_of(wanted, byContact))
  {
    soonest(now + SimDuration::Minutes(CommonLogic::REASSESS_INTERVAL_MINUTES));
  }

  // Why an inbound situation no longer stands, as the loop above judged it (A-15): the settlement
  // said its contact was there, or the track no longer threatens, or it is unknown no longer.
  const auto whyEnded = [&](const Situation& _situation)
  {
    if (_situation.about.kind != SituationKind::UnknownContactInbound || !_situation.contact.has_value())
    {
      return CommonLogic::SituationEnd::Resolved;
    }
    const CommonLogic::Track* track = view.Find(*_situation.contact);
    if (track == nullptr)
    {
      return CommonLogic::SituationEnd::Lost;
    }
    const BodyId body{static_cast<std::uint16_t>(_situation.about.subject)};
    const CommonLogic::SettlementReading* reading = view.FindSettlement(body);
    if (reading != nullptr && reading->report.at >= track->Current().report.lightLeft &&
        std::ranges::binary_search(reading->report.contacts, track->contact))
    {
      return CommonLogic::SituationEnd::Arrived;
    }
    if (!threat(*track))
    {
      return CommonLogic::SituationEnd::Resolved; // known to be no enemy: no raid
    }
    // Still inbound, it no longer stands because a shadow named it.
    return CommonLogic::NotInboundBecause(*track, now, system, body, view.Cover()).value_or(CommonLogic::SituationEnd::Identified);
  };

  // End what no longer stands; raise what is new.
  for (Situation& situation : m_situations)
  {
    if (situation.ended.has_value())
    {
      continue;
    }
    const bool stands = std::ranges::any_of(wanted, [&](const Wanted& _wanted)
                                            { return _wanted.about == situation.about && _wanted.contact == situation.contact; });
    if (!stands)
    {
      situation.endedBecause = whyEnded(situation);
      End(_universe, situation);
    }
  }
  for (const Wanted& item : wanted)
  {
    const bool open = std::ranges::any_of(
      m_situations, [&](const Situation& _situation)
      { return !_situation.ended.has_value() && _situation.about == item.about && _situation.contact == item.contact; });
    if (!open)
    {
      Open(_universe, item.about, item.contact);
    }
  }

  // Act-by moves with what the view shows, until doctrine or an order has answered, and each move is
  // reported, so that the seat holds the governor's own estimate (the owner's decision of 5 December 2026).
  for (Situation& situation : m_situations)
  {
    if (!situation.ended.has_value() && !situation.applied.has_value() && UpdateActBy(_universe, situation))
    {
      Report(_universe, situation);
    }
  }

  if (reassess.has_value() && (!m_reassess.has_value() || m_reassess->time != *reassess))
  {
    if (m_reassess.has_value())
    {
      static_cast<void>(_universe.m_queue.Cancel(*m_reassess));
    }
    m_reassess = _universe.m_queue.Schedule(now, *reassess, EventKind::Reassess, m_region.index, 0);
  }

  AskOnSighting(_universe);
}

void Governor::AskOnSighting(Universe& _universe)
{
  const Colony* colony = _universe.ColonyOf(m_region);
  if (colony == nullptr)
  {
    return;
  }
  const World& world = _universe.m_world;
  const Place& place = world.PlaceAt(m_region);
  const CommonLogic::PlaceView& view = place.view;
  const CommonLogic::StarSystem& system = world.System();
  const SimTime now = _universe.m_now;
  const Outpost& outpost = _universe.m_outposts[colony->outpost];
  const Settlement& settlement = world.SettlementAt(outpost.SettlementOf());
  const auto asked = [&](CommonLogic::RequestKind _kind, ForceId _contact)
  {
    // A request about a raid carries its strength; a project asked when one is done carries none.
    return std::ranges::any_of(
      _universe.m_requests, [&](const CommonLogic::GovernorRequest& _request)
      { return _request.region == m_region && _request.kind == _kind && _request.raidPoints > 0 && _request.contact == _contact; });
  };
  for (const CommonLogic::Track& track : view.Tracks())
  {
    const CommonLogic::TrackReport& report = track.Current().report;
    // A raid it can count: hostile, or not known to be friendly, inbound, and burning, so its strength shows.
    if (!MayBeHostile(view, world, track, place.empire) || !CommonLogic::IsInbound(track, now, system, settlement.body, view.Cover()) ||
        report.strengthHighPoints == 0)
    {
      continue;
    }
    const bool reinforcementsAsked = asked(CommonLogic::RequestKind::Reinforcements, track.contact);
    const bool projectAsked = asked(CommonLogic::RequestKind::Project, track.contact);
    if (reinforcementsAsked && projectAsked)
    {
      continue;
    }
    // What it foresees, by the stage-B model's reading of the fight, against the raid's band's middle,
    // with its guard as it stands and its walls, at its own odds.
    const std::int32_t raidPoints = CommonLogic::BandPointsOf(report.strengthLowPoints, report.strengthHighPoints);
    const std::vector<ForceId> guard = world.ForcesAt(settlement.body, place.empire, now);
    const std::int32_t walls = settlement.walled ? settlement.dugInPoints : 0;
    const CommonLogic::RaidOutlook outlook = CommonLogic::Foresee(world.StrengthOf(guard), walls, raidPoints, place.odds);
    CommonLogic::GovernorRequest about;
    about.contact = track.contact;
    about.raidPoints = raidPoints;
    about.raidArrives =
      CommonLogic::EarliestArrival(CommonLogic::ReportAt(report, now, system, settlement.body, view.Cover()), system, settlement.body);
    if (!reinforcementsAsked && CommonLogic::AsksForReinforcements(colony->temperament, outlook))
    {
      CommonLogic::GovernorRequest request = about;
      request.kind = CommonLogic::RequestKind::Reinforcements;
      static_cast<void>(_universe.DraftRequest(m_region, request));
    }
    const bool falls = outlook == CommonLogic::RaidOutlook::Siege || outlook == CommonLogic::RaidOutlook::NoDefender;
    const std::int32_t defences = outpost.Level(CommonLogic::ModuleKind::Defenses);
    if (!projectAsked && falls && colony->plan.project != CommonLogic::ModuleKind::Defenses &&
        defences < CommonLogic::HighestLevel(CommonLogic::ModuleKind::Defenses))
    {
      CommonLogic::GovernorRequest request = about;
      request.kind = CommonLogic::RequestKind::Project;
      request.module = CommonLogic::ModuleKind::Defenses;
      request.level = defences + 1;
      static_cast<void>(_universe.DraftRequest(m_region, request));
    }
  }
}

void Governor::TakeUnanswered(Universe& _universe, std::uint32_t _request)
{
  CommonLogic::GovernorRequest& request = _universe.m_requests[_request];
  const Colony* colony = _universe.ColonyOf(m_region);
  if (colony == nullptr || request.state != CommonLogic::RequestState::Open || request.cleared || _universe.m_now >= request.raidArrives)
  {
    return;
  }
  CommonLogic::GovernorPlan plan = colony->plan;
  plan.project = request.module;
  plan.projectLevel = request.level;
  if (!_universe.SetPlan(m_region, plan))
  {
    return;
  }
  request.state = CommonLogic::RequestState::Closed;
  request.answer = CommonLogic::RequestAnswer::Taken;
  _universe.TellRequest(_request);
  BuildByPlan(_universe);
}

void Governor::AskForGoods(Universe& _universe)
{
  if (_universe.ColonyOf(m_region) == nullptr)
  {
    return;
  }
  const std::optional<std::uint32_t> materials = _universe.StoreOf(m_region, CommonLogic::Resource::Materials);
  const std::optional<std::uint32_t> propellant = _universe.StoreOf(m_region, CommonLogic::Resource::Propellant);
  if (!materials.has_value() || !propellant.has_value())
  {
    return;
  }
  const auto below = [&](std::uint32_t _pool) { return _universe.PoolAmountTenths(_pool) < _universe.PoolReserveTenths(_pool); };
  const bool materialsLow = below(*materials);
  const bool low = materialsLow || below(*propellant);
  bool asked = false;
  for (CommonLogic::GovernorRequest& request : _universe.m_requests)
  {
    if (request.region == m_region && request.kind == CommonLogic::RequestKind::Goods && !request.cleared)
    {
      request.cleared = !low;
      asked = asked || low;
    }
  }
  if (low && !asked)
  {
    CommonLogic::GovernorRequest request;
    request.kind = CommonLogic::RequestKind::Goods;
    request.good = materialsLow ? CommonLogic::Resource::Materials : CommonLogic::Resource::Propellant;
    static_cast<void>(_universe.DraftRequest(m_region, request));
  }
}

void Governor::AskForANewProject(Universe& _universe, CommonLogic::ModuleKind _kind, std::int32_t _level)
{
  const Colony* colony = _universe.ColonyOf(m_region);
  if (colony == nullptr || colony->plan.project != _kind || colony->plan.projectLevel != _level)
  {
    return;
  }
  CommonLogic::GovernorRequest request;
  request.kind = CommonLogic::RequestKind::Project;
  request.module = _kind;
  request.level = std::min(_level + 1, CommonLogic::HighestLevel(_kind));
  static_cast<void>(_universe.DraftRequest(m_region, request));
}

void Governor::AskToFound(Universe& _universe, CommonLogic::ModuleKind _kind, std::int32_t _level)
{
  if (_kind != CommonLogic::ModuleKind::Command || _level != CommonLogic::FOUND_ASK_COMMAND_LEVEL || !SecondBody(_universe).has_value())
  {
    return;
  }
  // Splint is on no map before stage B (D248): a colony at Command 2 sooner never asks for it.
  if (SeatSystemAt(_universe.Truth().SystemOf(), _universe.Now()) != _universe.Truth().SystemOf())
  {
    return;
  }
  const bool asked = std::ranges::any_of(_universe.m_requests, [&](const CommonLogic::GovernorRequest& _request)
                                         { return _request.region == m_region && _request.kind == CommonLogic::RequestKind::Found; });
  if (asked)
  {
    return;
  }
  CommonLogic::GovernorRequest request;
  request.kind = CommonLogic::RequestKind::Found;
  static_cast<void>(_universe.DraftRequest(m_region, request));
}

std::optional<BodyId> Governor::SecondBody(const Universe& _universe) const
{
  const Colony* colony = _universe.ColonyOf(m_region);
  if (colony == nullptr || colony->outpost >= _universe.m_outposts.size())
  {
    return std::nullopt;
  }
  const World& world = _universe.m_world;
  const CommonLogic::StarSystem& system = world.System();
  const BodyId own = world.SettlementAt(_universe.m_outposts[colony->outpost].SettlementOf()).body;
  for (std::uint32_t index = 0; index < system.BodyCount(); ++index)
  {
    const BodyId body{static_cast<std::uint16_t>(index)};
    if (body != own && system.SameGroup(own, body) && !world.SettlementAtBody(body).has_value())
    {
      return body;
    }
  }
  return std::nullopt;
}

bool Governor::MayFound(const Universe& _universe) const
{
  return std::ranges::any_of(_universe.m_requests,
                             [&](const CommonLogic::GovernorRequest& _request)
                             {
                               return _request.region == m_region && _request.kind == CommonLogic::RequestKind::Found &&
                                      _request.answer == CommonLogic::RequestAnswer::Granted &&
                                      _request.state == CommonLogic::RequestState::Closed;
                             });
}

bool Governor::HasSettler(const Universe& _universe) const
{
  const Colony* colony = _universe.ColonyOf(m_region);
  if (colony == nullptr)
  {
    return false;
  }
  const std::uint32_t outpost = colony->outpost;
  const std::span<const Ship> ships = _universe.Ships();
  for (std::uint32_t index = 0; index < ships.size(); ++index)
  {
    if (ships[index].kind == CommonLogic::ShipKind::Settler && ships[index].outpost == outpost && !_universe.IsShipLost(index))
    {
      return true;
    }
  }
  return std::ranges::any_of(_universe.ShipQueue(outpost),
                             [](const ShipOrder& _order) { return _order.kind == CommonLogic::ShipKind::Settler; });
}

void Governor::Open(Universe& _universe, const SituationSubject& _about, std::optional<ForceId> _contact)
{
  Situation situation;
  situation.id = static_cast<std::uint32_t>(m_situations.size());
  situation.about = _about;
  situation.contact = _contact;
  situation.opened = _universe.m_now;
  if (_about.kind == SituationKind::ConvoyThreatened && _about.subject < _universe.m_convoys.size())
  {
    const Convoy& convoy = _universe.m_convoys[_about.subject];
    situation.convoy = CommonLogic::ConvoyPassage{convoy.from, convoy.to, convoy.departure};
  }
  const CommonLogic::Track* track = _contact.has_value() ? _universe.m_world.PlaceAt(m_region).view.Find(*_contact) : nullptr;
  if (track != nullptr)
  {
    const CommonLogic::TrackReport& seen = track->Current().report;
    situation.observation = CommonLogic::Observation{seen.lightLeft, seen.positionMeters, seen.brightness, seen.braking};
  }
  // The report that opens it carries its act-by.
  static_cast<void>(UpdateActBy(_universe, situation));
  m_situations.push_back(situation);
  Report(_universe, m_situations.back());
}

bool Governor::UpdateActBy(Universe& _universe, Situation& _situation)
{
  const SimTime now = _universe.m_now;
  std::optional<SimTime> actBy = ActByOf(_universe, _situation);
  // A contact that does not close buys no time: an inbound act-by only ever moves earlier.
  if (_situation.about.kind == SituationKind::UnknownContactInbound && actBy.has_value() && _situation.actBy.has_value())
  {
    actBy = std::min(*actBy, *_situation.actBy);
  }
  if (actBy.has_value())
  {
    actBy = std::max(now, *actBy);
  }
  if (actBy == _situation.actBy)
  {
    return false;
  }
  _situation.actBy = actBy;
  if (actBy.has_value())
  {
    static_cast<void>(_universe.m_queue.Schedule(now, *actBy, EventKind::ActBy, m_region.index, _situation.id));
  }
  return true;
}

void Governor::End(Universe& _universe, Situation& _situation)
{
  _situation.ended = _universe.m_now;
  if (_situation.applied.has_value())
  {
    Undo(_universe, _situation, *_situation.applied);
  }
  Report(_universe, _situation);
}

SimDuration Governor::WordDelay(const Universe& _universe, const Situation& _situation, SimTime _at) const
{
  const World& world = _universe.m_world;
  const double at = _at.InSeconds();
  const CommonLogic::Vec2 governor = world.PlacePositionAt(m_region, at);
  CommonLogic::Vec2 where = governor;
  if (IsSettlementSituation(_situation.about.kind))
  {
    where = world.System().BodyPositionAt(CommonLogic::BodyId{static_cast<std::uint16_t>(_situation.about.subject)}, at);
  }
  else if (_situation.about.kind == SituationKind::ConvoyThreatened)
  {
    const Convoy& convoy = _universe.m_convoys.at(_situation.about.subject);
    const std::optional<CommonLogic::Flight> flight = CommonLogic::PlanFlight(
      world.System(), convoy.from, convoy.to, convoy.departure, CommonLogic::FlightProfile{convoy.thrustMilliG, std::nullopt});
    if (flight.has_value())
    {
      where = CommonLogic::FlightPositionAt(world.System(), *flight, at);
    }
  }
  return CommonLogic::LightDelay(Distance(governor, where), _universe.m_delayScaleHundredths);
}

bool Governor::FallsFirst(const Universe& _universe, CommonLogic::BodyId _settlement) const
{
  // Unguarded before guarded, then the shortest clock, then Arden's order.
  const World& world = _universe.m_world;
  const Place& place = world.PlaceAt(m_region);
  const SimTime now = _universe.m_now;
  const auto rank = [&](const Settlement& _threatened)
  {
    const bool guarded = !world.ForcesAt(_threatened.body, place.empire, now).empty();
    return std::tuple{guarded, CommonLogic::SiegeClock(_threatened.kind).InMilliseconds(), _threatened.body.index};
  };
  const std::optional<SettlementId> here = world.SettlementAtBody(_settlement);
  if (!here.has_value())
  {
    return false;
  }
  const auto mine = rank(world.SettlementAt(*here));
  return std::ranges::none_of(world.Settlements(),
                              [&](const Settlement& _other)
                              {
                                return _other.region == m_region && _other.body != _settlement &&
                                       FindOpen({SituationKind::SettlementThreatened, _other.body.index}) != nullptr && rank(_other) < mine;
                              });
}

std::optional<SimTime> Governor::ActByOf(const Universe& _universe, const Situation& _situation) const
{
  const World& world = _universe.m_world;
  const Place& place = world.PlaceAt(m_region);
  const SimTime now = _universe.m_now;
  const CommonLogic::BodyId body{static_cast<std::uint16_t>(_situation.about.subject)};
  const auto siegeSince = [&]() -> std::optional<SimTime>
  {
    const CommonLogic::SettlementReading* reading = place.view.FindSettlement(body);
    return reading != nullptr ? reading->report.siegeSince : std::nullopt;
  };

  switch (_situation.about.kind)
  {
  case SituationKind::UnknownContactInbound:
  {
    const CommonLogic::Track* track = _situation.contact.has_value() ? place.view.Find(*_situation.contact) : nullptr;
    if (track == nullptr)
    {
      return now;
    }
    const SimTime arrives = CommonLogic::EarliestArrival(
      CommonLogic::ReportAt(track->Current().report, now, world.System(), body, place.view.Cover()), world.System(), body);
    return std::max(now, arrives - SimDuration::Hours(CommonLogic::INBOUND_ACT_BY_HOURS));
  }
  case SituationKind::SettlementUnderAssault:
  {
    const std::optional<SimTime> since = siegeSince();
    return since.has_value() ? *since + SimDuration::Hours(CommonLogic::ASSAULT_ACT_BY_HOURS) : now;
  }
  case SituationKind::SettlementThreatened:
    switch (place.doctrine.AnswerTo(SituationKind::SettlementThreatened))
    {
    case Response::RelieveWhenTheClockStarts:
      return siegeSince();
    case Response::RelieveAtOnce:
      // Where several are threatened at once, the reserve goes to the one that would fall first.
      if (siegeSince().has_value() || FallsFirst(_universe, body))
      {
        return _situation.opened;
      }
      return std::nullopt;
    default:
      return _situation.opened;
    }
  case SituationKind::ConvoyThreatened:
  {
    const Convoy& convoy = _universe.m_convoys.at(_situation.about.subject);
    if (place.doctrine.AnswerTo(SituationKind::ConvoyThreatened) == Response::TurnBack)
    {
      // Early enough that the word lands before the midpoint: the delay is measured from where the
      // convoy will be when the word is given, which is worked out twice.
      const SimTime midpoint = convoy.Midpoint() - SimDuration::Seconds(CommonLogic::TURN_BACK_MARGIN_SECONDS);
      SimTime given = midpoint - WordDelay(_universe, _situation, midpoint);
      given = midpoint - WordDelay(_universe, _situation, given);
      return std::max(now, given);
    }
    return std::max(now, convoy.EntersApproach() - SimDuration::Hours(CommonLogic::CONVOY_ACT_BY_HOURS));
  }
  case SituationKind::SupplyLow:
  {
    // When what is left equals an emergency run's flight and a day more.
    const Universe::PoolState& state = _universe.m_pools.at(_situation.about.subject);
    if (!state.emptyEvent.has_value())
    {
      return now;
    }
    const std::optional<Source> source = SourceFor(_universe, _situation.about.subject);
    const SimDuration margin =
      SimDuration::Days(CommonLogic::SUPPLY_ACT_BY_MARGIN_DAYS) + (source.has_value() ? source->flight : SimDuration::Milliseconds(0));
    return std::max(now, state.emptyEvent->time - margin);
  }
  }
  return now;
}

void Governor::ActBy(Universe& _universe, std::uint32_t _situation)
{
  if (_situation >= m_situations.size())
  {
    return;
  }
  Situation& situation = m_situations[_situation];
  if (situation.ended.has_value() || situation.applied.has_value() || situation.actBy != _universe.m_now)
  {
    return;
  }
  const Place& place = _universe.m_world.PlaceAt(m_region);
  const std::optional<Response> standing = place.doctrine.standing[static_cast<std::uint8_t>(situation.about.kind)];
  Decide(_universe, situation, standing.value_or(DefaultFor(_universe, situation)), false);
}

Response Governor::DefaultFor(const Universe& _universe, const Situation& _situation) const
{
  if (_situation.about.kind != SituationKind::UnknownContactInbound || !Allows(_universe, _situation, Response::Shadow))
  {
    return CommonLogic::DefaultResponse(_situation.about.kind);
  }
  const World& world = _universe.m_world;
  const Place& place = world.PlaceAt(m_region);
  const CommonLogic::BodyId body{static_cast<std::uint16_t>(_situation.about.subject)};
  const std::int32_t own = world.StrengthOf(world.ForcesAt(body, place.empire, _universe.m_now));
  return CommonLogic::Accepts(place.odds, own, ContactPoints(place.view, _situation)) ? Response::StandTo : Response::Shadow;
}

bool Governor::Allows(const Universe& _universe, const Situation& _situation, Response _response) const
{
  const World& world = _universe.m_world;
  const Place& place = world.PlaceAt(m_region);
  const SimTime now = _universe.m_now;
  const CommonLogic::BodyId body{static_cast<std::uint16_t>(_situation.about.subject)};
  const auto guard = [&] { return world.ForcesAt(body, place.empire, now); };
  const auto reserve = [&] { return world.ForcesAt(place.body, place.empire, now); };
  const auto materialsAbove = [&](std::int64_t _tenths)
  {
    const std::optional<std::uint32_t> pool = MaterialsPool(_universe);
    return pool.has_value() && _universe.PoolAmountTenths(*pool) >= _tenths;
  };

  switch (_response)
  {
  case Response::StandTo:
  case Response::Hold:
  case Response::EvacuateAndScuttle:
  case Response::Stay:
  case Response::PressOn:
  case Response::Ration:
    return true;
  case Response::Shadow:
    return _situation.contact.has_value() && !guard().empty();
  case Response::CoverTheApproach:
  {
    // A cover never trades the works for a losing field (the owner's decision of 5 December 2026).
    // It is judged without the dug-in point, which a cover gives up, against the contact as counted:
    // the guard goes out only where it outnumbers the contact, and so holds the field even against
    // the point more that the band allows, a tie going to it as the side there first. Every
    // accepted odds accept that.
    const std::vector<ForceId> forces = guard();
    return !forces.empty() && world.StrengthOf(forces) > ContactPoints(place.view, _situation);
  }
  case Response::BuyThemOff:
  {
    // Only raiders are bought off, at the price of the moment, paid in kind (D63, D75, D76).
    return BuyOffQuoteTenths(_universe, _situation).has_value();
  }
  case Response::RelieveWhenTheClockStarts:
  case Response::RelieveAtOnce:
    return body != place.body && !reserve().empty();
  case Response::StandOff:
  case Response::TurnBack:
  {
    const Convoy& convoy = _universe.m_convoys.at(_situation.about.subject);
    if (convoy.state != ConvoyState::InFlight || convoy.turnedBack)
    {
      return false;
    }
    return _response == Response::StandOff ? !convoy.stoodOff : now < convoy.Midpoint();
  }
  case Response::EmergencyRun:
    return SourceFor(_universe, _situation.about.subject).has_value();
  case Response::Buy:
    return _universe.IsTraderPort(place.body) &&
           materialsAbove(CommonLogic::CONVOY_LOAD_UNITS * CommonLogic::TRADER_MATERIALS_PER_PROPELLANT * TENTHS);
  }
  return false;
}

void Governor::Decide(Universe& _universe, Situation& _situation, Response _response, bool _byOrder)
{
  // A response whose condition does not hold gives way to the default, and relief that cannot go
  // stays.
  Response response = _response;
  if (!Allows(_universe, _situation, response))
  {
    response = DefaultFor(_universe, _situation);
    if (!Allows(_universe, _situation, response))
    {
      response = Response::Stay;
    }
  }
  if (_situation.applied.has_value() && *_situation.applied != response)
  {
    Undo(_universe, _situation, *_situation.applied);
  }
  _situation.applied = response;
  _situation.byOrder = _byOrder;
  const std::uint64_t firstMessage = _universe.m_world.MessagesSent();
  Report(_universe, _situation);
  if (RunRecorder* recorder = _universe.m_world.Recorder(); recorder != nullptr && !_byOrder)
  {
    const bool standingWasDefault =
      !_universe.m_world.PlaceAt(m_region).doctrine.standing[static_cast<std::uint8_t>(_situation.about.kind)].has_value();
    recorder->DoctrineDecided(m_region, _situation, response, standingWasDefault, _universe.m_now, firstMessage,
                              _universe.m_world.MessagesSent());
  }

  // The word travels from the governor to where it acts.
  const SimTime now = _universe.m_now;
  const SimTime lands = now + WordDelay(_universe, _situation, now);
  const std::int64_t value = static_cast<std::int64_t>(_situation.id) * RESPONSE_SLOTS + static_cast<std::int64_t>(response);
  static_cast<void>(_universe.m_queue.Schedule(now, lands, EventKind::ResponseApplies, m_region.index, value));
}

void Governor::Apply(Universe& _universe, std::uint32_t _situation, Response _response)
{
  if (_situation >= m_situations.size())
  {
    return;
  }
  const Situation& situation = m_situations[_situation];
  if (situation.ended.has_value() || situation.applied != _response)
  {
    return;
  }

  World& world = _universe.m_world;
  const Place& place = world.PlaceAt(m_region);
  const SimTime now = _universe.m_now;
  const std::int32_t delay = _universe.m_delayScaleHundredths;
  EventQueue& queue = _universe.m_queue;
  const CommonLogic::BodyId body{static_cast<std::uint16_t>(situation.about.subject)};
  const std::optional<SettlementId> settlement =
    IsSettlementSituation(situation.about.kind) ? world.SettlementAtBody(body) : std::optional<SettlementId>{};

  switch (_response)
  {
  case Response::StandTo:
    if (settlement.has_value())
    {
      world.SetStandingTo(*settlement, true);
      _universe.UpdateRates(*settlement);
    }
    return;
  case Response::Shadow:
    if (situation.contact.has_value())
    {
      static_cast<void>(world.SendShadow(body, place.empire, *situation.contact, m_region, now, delay, queue));
    }
    return;
  case Response::CoverTheApproach:
    world.SetCovering(body, place.empire, true, now);
    return;
  case Response::EvacuateAndScuttle:
    if (settlement.has_value())
    {
      if (const std::optional<SimTime> since = world.SettlementAt(*settlement).siegeSince; since.has_value())
      {
        const SimTime clockOut = *since + CommonLogic::SiegeClock(world.SettlementAt(*settlement).kind);
        const SimTime when = std::max(now, clockOut - SimDuration::Hours(CommonLogic::SCUTTLE_WINDOW_HOURS));
        static_cast<void>(queue.Schedule(now, when, EventKind::Scuttle, settlement->index, since->InMilliseconds()));
      }
    }
    return;
  case Response::BuyThemOff:
  {
    if (!settlement.has_value() || !CanBuyOff(_universe))
    {
      return;
    }
    // The raiders paid are those at the settlement, or, where none is there yet, those reported.
    std::vector<ForceId> raiders = world.AttackersOf(*settlement, now);
    if (const CommonLogic::SettlementReading* reading = place.view.FindSettlement(body); raiders.empty() && reading != nullptr)
    {
      raiders = reading->report.contacts;
    }
    if (raiders.empty())
    {
      return;
    }
    m_buyOffTenths += PayInKind(_universe, PriceToBuyOff(_universe, raiders));
    _universe.CountBuyOff(PayeeOf(world, raiders));
    ++m_buyOffs;
    world.BuyOff(*settlement, now, delay, queue);
    return;
  }
  case Response::RelieveWhenTheClockStarts:
  case Response::RelieveAtOnce:
  {
    // The reserve goes if the odds on arrival are accepted, counting the enemy as the view shows it.
    const std::vector<ForceId> reserve = world.ForcesAt(place.body, place.empire, now);
    if (reserve.empty() || body == place.body)
    {
      return;
    }
    std::int32_t enemy = 0;
    const CommonLogic::SettlementReading* reading = place.view.FindSettlement(body);
    if (reading != nullptr && reading->report.siegeSince.has_value())
    {
      enemy = reading->report.contactPoints;
    }
    else
    {
      for (const CommonLogic::Track& track : place.view.Tracks())
      {
        // Only a contact that may be an enemy weighs against the reserve: not a trader (ADR-037).
        if (MayBeHostile(place.view, world, track, place.empire) &&
            CommonLogic::IsInbound(track, now, world.System(), body, place.view.Cover()))
        {
          enemy += BandPoints(track.Current().report);
        }
      }
    }
    if (!CommonLogic::Accepts(place.odds, world.StrengthOf(reserve), enemy))
    {
      return;
    }
    const std::int32_t thrust = m_rationing ? CommonLogic::LOW_BURN_CEILING_MILLI_G : CommonLogic::WARSHIP_THRUST_CEILING_MILLI_G;
    for (const ForceId force : reserve)
    {
      static_cast<void>(world.Dispatch(force, body, CommonLogic::FlightProfile{thrust, std::nullopt}, now, delay, queue));
    }
    return;
  }
  case Response::StandOff:
  {
    Convoy& convoy = _universe.m_convoys.at(situation.about.subject);
    if (convoy.state == ConvoyState::InFlight && !convoy.stoodOff && !convoy.turnedBack)
    {
      convoy.stoodOff = true;
      convoy.arrival = convoy.arrival + SimDuration::Days(CommonLogic::STAND_OFF_DAYS);
      static_cast<void>(
        queue.Schedule(now, convoy.arrival, EventKind::ConvoyArrives, situation.about.subject, convoy.arrival.InMilliseconds()));
    }
    return;
  }
  case Response::TurnBack:
  {
    Convoy& convoy = _universe.m_convoys.at(situation.about.subject);
    if (convoy.state == ConvoyState::InFlight && !convoy.turnedBack && now < convoy.Midpoint())
    {
      convoy.turnedBack = true;
      convoy.arrival = now + (now - convoy.departure);
      static_cast<void>(
        queue.Schedule(now, convoy.arrival, EventKind::ConvoyArrives, situation.about.subject, convoy.arrival.InMilliseconds()));
    }
    return;
  }
  case Response::Ration:
    if (!m_rationing)
    {
      m_rationing = true;
      for (const std::uint32_t pool : place.pools)
      {
        _universe.UpdateRate(pool);
      }
    }
    return;
  case Response::EmergencyRun:
    if (const std::optional<Source> source = SourceFor(_universe, situation.about.subject); source.has_value())
    {
      const Governor& from = _universe.m_governors[source->governor];
      Convoy run;
      run.empire = place.empire;
      run.from = world.PlaceAt(from.m_region).body;
      run.to = place.body;
      run.fromPool = source->pool;
      run.toPool = situation.about.subject;
      run.loadedTenths = CommonLogic::CONVOY_LOAD_UNITS * TENTHS;
      run.cargoTenths = run.loadedTenths * (3 - CommonLogic::EMERGENCY_RUN_BURNED_THIRDS) / 3;
      run.thrustMilliG = CommonLogic::EMERGENCY_RUN_THRUST_MILLI_G;
      run.departure = now;
      run.spareOf = from.m_region;
      static_cast<void>(_universe.AddConvoy(run));
    }
    return;
  case Response::Buy:
  {
    const std::int64_t priceTenths = CommonLogic::CONVOY_LOAD_UNITS * CommonLogic::TRADER_MATERIALS_PER_PROPELLANT * TENTHS;
    if (const std::optional<std::uint32_t> pool = MaterialsPool(_universe);
        pool.has_value() && _universe.IsTraderPort(place.body) && _universe.PoolAmountTenths(*pool) >= priceTenths)
    {
      _universe.Deliver(*pool, -priceTenths);
      m_purchases.push_back({situation.about.subject, CommonLogic::CONVOY_LOAD_UNITS * TENTHS});
    }
    return;
  }
  case Response::Hold:
  case Response::Stay:
  case Response::PressOn:
    return;
  }
}

void Governor::Undo(Universe& _universe, const Situation& _situation, Response _response)
{
  World& world = _universe.m_world;
  const Place& place = world.PlaceAt(m_region);
  const CommonLogic::BodyId body{static_cast<std::uint16_t>(_situation.about.subject)};
  switch (_response)
  {
  case Response::StandTo:
  {
    // A settlement stands down when no other contact still has it standing to.
    const bool still = std::ranges::any_of(m_situations,
                                           [&](const Situation& _other)
                                           {
                                             return _other.id != _situation.id && !_other.ended.has_value() &&
                                                    _other.about == _situation.about && _other.applied == Response::StandTo;
                                           });
    const std::optional<SettlementId> settlement = world.SettlementAtBody(body);
    if (!still && settlement.has_value())
    {
      world.SetStandingTo(*settlement, false);
      _universe.UpdateRates(*settlement);
      _universe.ReleaseHeld(body);
    }
    return;
  }
  case Response::CoverTheApproach:
  {
    // A contact that has reached the settlement is met by the cover, which the meeting spends; one
    // that turned away or was identified leaves the guard to dig in again.
    const CommonLogic::Track* track = _situation.contact.has_value() ? place.view.Find(*_situation.contact) : nullptr;
    if (track == nullptr || !CommonLogic::IsAt(track->Current().report, world.System(), body))
    {
      world.SetCovering(body, place.empire, false, _universe.m_now);
    }
    return;
  }
  case Response::Ration:
  {
    const bool still =
      std::ranges::any_of(m_situations, [&](const Situation& _other)
                          { return _other.id != _situation.id && !_other.ended.has_value() && _other.applied == Response::Ration; });
    if (!still && m_rationing)
    {
      m_rationing = false;
      for (const std::uint32_t pool : place.pools)
      {
        _universe.UpdateRate(pool);
      }
    }
    return;
  }
  default:
    // What is already in flight stays in flight, and what was paid stays paid.
    return;
  }
}

void Governor::Carry(Universe& _universe, const CommonLogic::Order& _order)
{
  World& world = _universe.m_world;
  bool lapsed = false;
  std::optional<CommonLogic::BuildRefusal> refusal;
  std::optional<CommonLogic::ShipRefusal> shipRefusal;
  std::optional<CommonLogic::SendRefusal> sendRefusal;
  std::optional<CommonLogic::ResearchRefusal> researchRefusal;
  switch (_order.kind)
  {
  case CommonLogic::OrderKind::SetStandingAnswer:
  {
    CommonLogic::Doctrine doctrine = world.PlaceAt(m_region).doctrine;
    doctrine.Stand(_order.response);
    static_cast<void>(world.SetDoctrine(m_region, doctrine));
    break;
  }
  case CommonLogic::OrderKind::SetAcceptedOdds:
    static_cast<void>(world.SetAcceptedOdds(m_region, _order.odds));
    break;
  case CommonLogic::OrderKind::Answer:
  {
    // The answer carries its premise: it is carried out only while that situation stands (D41).
    lapsed = CommonLogic::SituationOf(_order.response) != _order.premise.kind;
    bool answered = false;
    for (Situation& situation : m_situations)
    {
      if (!lapsed && !situation.ended.has_value() && situation.about == _order.premise)
      {
        Decide(_universe, situation, _order.response, true);
        answered = true;
      }
    }
    lapsed = !answered;
    break;
  }
  case CommonLogic::OrderKind::HoldConvoy:
    lapsed = !HoldConvoy(_universe, _order);
    break;
  case CommonLogic::OrderKind::SendFreighter:
    lapsed = !SendFreighter(_universe, _order);
    break;
  case CommonLogic::OrderKind::PointArray:
    lapsed = !PointArray(_universe, _order, refusal);
    break;
  case CommonLogic::OrderKind::Build:
  {
    // An outpost of this region queues the build the seat asked for, if the rules allow it now; the
    // seat drew the outpost as last reported, so a refusal says why (ADR-034).
    // A governed colony's outpost is its governor's: the seat sets the plan, not the builds (D101).
    const bool ours = _order.outpost < _universe.m_outposts.size() && _universe.RegionOf(_universe.m_outposts[_order.outpost]) == m_region;
    const std::optional<std::int32_t> site =
      _order.outpostSite == CommonLogic::NO_SITE ? std::nullopt : std::optional<std::int32_t>{_order.outpostSite};
    const std::expected<std::int32_t, CommonLogic::BuildRefusal> built =
      !ours ? std::expected<std::int32_t, CommonLogic::BuildRefusal>{std::unexpect, CommonLogic::BuildRefusal::NoSuchOutpost}
      : _universe.ColonyOf(m_region) != nullptr
        ? std::expected<std::int32_t, CommonLogic::BuildRefusal>{std::unexpect, CommonLogic::BuildRefusal::Governed}
        : _universe.OrderBuild(_order.outpost, _order.module, site, false, FieldOf(_order));
    if (!built.has_value())
    {
      refusal = built.error();
      lapsed = true;
    }
    break;
  }
  case CommonLogic::OrderKind::MoveWorks:
  case CommonLogic::OrderKind::MoveFoot:
  {
    // The home's ground (C-58, D384): a works, or the foot, moves to the field the seat chose, if the
    // rules allow it now; a refusal says why, as a build's does.
    const bool ours = _order.outpost < _universe.m_outposts.size() && _universe.RegionOf(_universe.m_outposts[_order.outpost]) == m_region;
    const std::int32_t field = FieldOf(_order).value_or(CommonLogic::NO_FIELD);
    const std::expected<CommonLogic::SimTime, CommonLogic::BuildRefusal> moved =
      !ours ? std::expected<CommonLogic::SimTime, CommonLogic::BuildRefusal>{std::unexpect, CommonLogic::BuildRefusal::NoSuchOutpost}
      : _order.kind == CommonLogic::OrderKind::MoveWorks ? _universe.MoveWorks(_order.outpost, _order.outpostSite, field)
                                                         : _universe.MoveFoot(_order.outpost, field);
    if (!moved.has_value())
    {
      refusal = moved.error();
      lapsed = true;
    }
    break;
  }
  case CommonLogic::OrderKind::SetRun:
  {
    // A works at home is set on the run the seat chose (C-59, D378); a refusal says why, as a build's does.
    const bool ours = _order.outpost < _universe.m_outposts.size() && _universe.RegionOf(_universe.m_outposts[_order.outpost]) == m_region;
    const auto run = static_cast<std::int32_t>(std::min(_order.pool, static_cast<std::uint32_t>(CommonLogic::RUN_LENGTHS)));
    const std::expected<CommonLogic::SimTime, CommonLogic::BuildRefusal> set =
      !ours ? std::expected<CommonLogic::SimTime, CommonLogic::BuildRefusal>{std::unexpect, CommonLogic::BuildRefusal::NoSuchOutpost}
            : _universe.SetRun(_order.outpost, _order.outpostSite, run);
    if (!set.has_value())
    {
      refusal = set.error();
      lapsed = true;
    }
    break;
  }
  case CommonLogic::OrderKind::Prospect:
  {
    // A look of the home's Array is spent on the field the seat chose (C-60, D379); a refusal says why.
    const bool ours = _order.outpost < _universe.m_outposts.size() && _universe.RegionOf(_universe.m_outposts[_order.outpost]) == m_region;
    const std::expected<CommonLogic::SimTime, CommonLogic::BuildRefusal> read =
      !ours ? std::expected<CommonLogic::SimTime, CommonLogic::BuildRefusal>{std::unexpect, CommonLogic::BuildRefusal::NoSuchOutpost}
            : _universe.Prospect(_order.outpost, FieldOf(_order).value_or(CommonLogic::NO_FIELD));
    if (!read.has_value())
    {
      refusal = read.error();
      lapsed = true;
    }
    break;
  }
  case CommonLogic::OrderKind::CancelBuild:
  {
    const bool ours = _order.outpost < _universe.m_outposts.size() && _universe.RegionOf(_universe.m_outposts[_order.outpost]) == m_region;
    // A works among several is named by its site (D392).
    const std::optional<std::int32_t> site =
      _order.outpostSite == CommonLogic::NO_SITE ? std::nullopt : std::optional<std::int32_t>{_order.outpostSite};
    lapsed = !ours || _universe.ColonyOf(m_region) != nullptr || !_universe.CancelBuild(_order.outpost, _order.module, site).has_value();
    break;
  }
  case CommonLogic::OrderKind::BuildShip:
  {
    // An outpost's Shipyard of this region takes the ship the seat ordered, if the rules allow it
    // now; a refusal says why, as a build's does (SA.3, ADR-034).
    const bool ours = _order.outpost < _universe.m_outposts.size() && _universe.RegionOf(_universe.m_outposts[_order.outpost]) == m_region;
    const std::expected<std::size_t, CommonLogic::ShipRefusal> ordered =
      ours ? _universe.OrderShip(_order.outpost, _order.shipKind)
           : std::expected<std::size_t, CommonLogic::ShipRefusal>{std::unexpect, CommonLogic::ShipRefusal::NoSuchOutpost};
    if (!ordered.has_value())
    {
      shipRefusal = ordered.error();
      lapsed = true;
    }
    break;
  }
  case CommonLogic::OrderKind::BuildParts:
  {
    // The home's Shipyard takes a batch of parts beside its ships, if the rules allow it now; a
    // refusal says why, as a ship's does (C-66, D389).
    const bool ours = _order.outpost < _universe.m_outposts.size() && _universe.RegionOf(_universe.m_outposts[_order.outpost]) == m_region;
    const std::expected<std::size_t, CommonLogic::ShipRefusal> ordered =
      ours ? _universe.OrderParts(_order.outpost)
           : std::expected<std::size_t, CommonLogic::ShipRefusal>{std::unexpect, CommonLogic::ShipRefusal::NoSuchOutpost};
    if (!ordered.has_value())
    {
      shipRefusal = ordered.error();
      lapsed = true;
    }
    break;
  }
  case CommonLogic::OrderKind::CancelShip:
  {
    const bool ours = _order.outpost < _universe.m_outposts.size() && _universe.RegionOf(_universe.m_outposts[_order.outpost]) == m_region;
    lapsed = !ours || !_universe.CancelShip(_order.outpost, _order.shipPlace).has_value();
    break;
  }
  case CommonLogic::OrderKind::SendShip:
  {
    // A ship of an outpost of this region flies where the seat sent it, if it may now (SA.3).
    const std::span<const Ship> ships = _universe.Ships();
    const bool ours = _order.ship < ships.size() && ships[_order.ship].kind != CommonLogic::ShipKind::Trader &&
                      ships[_order.ship].outpost < _universe.m_outposts.size() &&
                      _universe.RegionOf(_universe.m_outposts[ships[_order.ship].outpost]) == m_region;
    const std::expected<CommonLogic::SimTime, CommonLogic::SendRefusal> sent =
      ours ? _universe.SendShip(_order.ship, _order.site, _order.errand, _order.temperament, _order.thrustMilliG)
           : std::expected<CommonLogic::SimTime, CommonLogic::SendRefusal>{std::unexpect, CommonLogic::SendRefusal::NoSuchShip};
    if (!sent.has_value())
    {
      sendRefusal = sent.error();
      lapsed = true;
    }
    break;
  }
  case CommonLogic::OrderKind::TakeOpportunity:
  {
    // The seat's taking was decided when it was sent, and the stream carried it out as this order
    // landed, just before (ADR-033): it is done if the region could carry it out, and lapsed if not.
    const std::span<const CommonLogic::OpportunityOffer> offers = _universe.m_stream.Opportunities();
    lapsed = _order.opportunity >= offers.size() || offers[_order.opportunity].state != CommonLogic::OpportunityState::Taken;
    break;
  }
  case CommonLogic::OrderKind::DeclineOpportunity:
    // Declined at the seat when it was sent: nothing is left to carry out.
    break;
  case CommonLogic::OrderKind::StartResearch:
  {
    // The empire's Lab queues the item the seat asked for, if the rules allow it now. The Lab stands
    // at home (D89): a region that does not hold the home outpost has none. The seat drew the Lab as
    // last reported, so a refusal says why, as a build's does (ADR-031, ADR-034).
    const CommonLogic::EmpireId empire = world.PlaceAt(m_region).empire;
    const std::expected<void, CommonLogic::ResearchRefusal> ordered =
      HoldsTheLab(_universe, empire)
        ? _universe.OrderResearch(empire, _order.research)
        : std::expected<void, CommonLogic::ResearchRefusal>{std::unexpect, CommonLogic::ResearchRefusal::NoLab};
    if (!ordered.has_value())
    {
      researchRefusal = ordered.error();
      lapsed = true;
    }
    break;
  }
  case CommonLogic::OrderKind::CancelResearch:
  {
    // An item no longer queued, or one a queued item waits on, lapses, as a cancel of a build does.
    const CommonLogic::EmpireId empire = world.PlaceAt(m_region).empire;
    lapsed = !HoldsTheLab(_universe, empire) || !_universe.CancelResearch(empire, _order.research).has_value();
    break;
  }
  case CommonLogic::OrderKind::SetPlan:
    // A colony's governor takes the plan the seat sent (D101), and builds by it at once (SB.5). A
    // region that is not a colony's, or a plan it cannot take, keeps the plan in force: it lapses.
    {
      const Colony* const colony = _universe.ColonyOf(m_region);
      const std::optional<CommonLogic::GovernorPlan> before = colony != nullptr ? std::optional{colony->plan} : std::nullopt;
      lapsed = !_universe.SetPlan(m_region, _order.plan);
      if (!lapsed)
      {
        // Another project than the one in force is the seat's answer to what it was asked to build (D431).
        if (before.has_value() && (before->project != _order.plan.project || before->projectLevel != _order.plan.projectLevel))
        {
          for (CommonLogic::GovernorRequest& request : _universe.m_requests)
          {
            request.cleared = request.cleared || (request.region == m_region && CommonLogic::IsTakenUnanswered(request) &&
                                                  request.state != CommonLogic::RequestState::Closed);
          }
        }
        BuildByPlan(_universe);
      }
      break;
    }
  case CommonLogic::OrderKind::SetSupplyRule:
    // The region keeps so many days and sends the rest (D148, SB.4); a colony's rule is its plan's, so
    // there, and for a rule it cannot take, the order lapses.
    lapsed = !_universe.SetSupplyRule(m_region, _order.plan.keepDays, _order.plan.sendTo);
    break;
  case CommonLogic::OrderKind::SetGuardOrders:
    // What the region's guard ships do by themselves (D433); one it may not order yet lapses.
    lapsed = !_universe.SetGuardOrders(m_region, _order.guards);
    break;
  case CommonLogic::OrderKind::SendCargo:
  {
    // A freighter of an outpost of this region carries the cargo the seat sent, if it may now (SB.6).
    const std::span<const Ship> ships = _universe.Ships();
    const bool ours = _order.ship < ships.size() && ships[_order.ship].outpost < _universe.m_outposts.size() &&
                      _universe.RegionOf(_universe.m_outposts[ships[_order.ship].outpost]) == m_region;
    const std::expected<CommonLogic::SimTime, CommonLogic::SendRefusal> sent =
      ours ? _universe.SendCargo(_order.ship, _order.site, _order.cargoMaterialsTenths, _order.cargoPropellantTenths)
           : std::expected<CommonLogic::SimTime, CommonLogic::SendRefusal>{std::unexpect, CommonLogic::SendRefusal::NoSuchShip};
    if (!sent.has_value())
    {
      sendRefusal = sent.error();
      lapsed = true;
    }
    break;
  }
  case CommonLogic::OrderKind::AnswerRequest:
    // The seat's answer reaches the governor, which marks its request answered (D114, SB.6). It asks
    // again only once the request's condition has cleared.
    if (_order.request < _universe.m_requests.size() && _universe.m_requests[_order.request].region == m_region &&
        _universe.m_requests[_order.request].state == CommonLogic::RequestState::Answered)
    {
      _universe.m_requests[_order.request].state = CommonLogic::RequestState::Closed;
      // Leave to found, granted: the governor sets about it at once (D245).
      if (_universe.m_requests[_order.request].answer == CommonLogic::RequestAnswer::Granted)
      {
        BuildByPlan(_universe);
      }
    }
    else
    {
      lapsed = true;
    }
    break;
  case CommonLogic::OrderKind::BuildStrength:
  case CommonLogic::OrderKind::BuildSensor:
    // A build that starts is answered when it is finished.
    if (StartBuild(_universe, _order))
    {
      Assess(_universe);
      return;
    }
    lapsed = true;
    break;
  case CommonLogic::OrderKind::AskForDetail:
  case CommonLogic::OrderKind::Operation:
    return;
  }
  world.ReportResult(m_region, _order, lapsed, _universe.m_now, _universe.m_delayScaleHundredths, _universe.m_queue, refusal, shipRefusal,
                     sendRefusal, researchRefusal);
  Assess(_universe);
}

bool Governor::HoldsTheLab(const Universe& _universe, CommonLogic::EmpireId _empire) const
{
  const std::optional<std::uint32_t> home = _universe.HomeOutpostOf(_empire);
  return home.has_value() && _universe.RegionOf(_universe.m_outposts[*home]) == m_region;
}

bool Governor::HoldConvoy(Universe& _universe, const CommonLogic::Order& _order)
{
  // A convoy that leaves from one of the region's settlements and is still in port.
  const World& world = _universe.m_world;
  if (_order.convoy >= _universe.m_convoys.size())
  {
    return false;
  }
  Convoy& convoy = _universe.m_convoys[_order.convoy];
  const std::optional<SettlementId> from = world.SettlementAtBody(convoy.from);
  if (convoy.state != ConvoyState::Waiting || !from.has_value() || world.SettlementAt(*from).region != m_region)
  {
    return false;
  }
  convoy.held = _order.hold;
  const SimTime now = _universe.m_now;
  if (!convoy.held && convoy.departure <= now)
  {
    // Let go after its time: it leaves now, unless its settlement still stands to.
    convoy.departure = now;
    static_cast<void>(_universe.m_queue.Schedule(now, now, EventKind::ConvoyDeparts, _order.convoy, now.InMilliseconds()));
  }
  return true;
}

bool Governor::SpareAway(const Universe& _universe) const
{
  return std::ranges::any_of(
    _universe.m_convoys, [&](const Convoy& _convoy)
    { return _convoy.spareOf == m_region && (_convoy.state == ConvoyState::Waiting || _convoy.state == ConvoyState::InFlight); });
}

bool Governor::SendFreighter(Universe& _universe, const CommonLogic::Order& _order)
{
  // The spare freighter, at home, carries a convoy load from one of the region's stores to another
  // settlement of the empire, into its region's store of the same resource.
  const World& world = _universe.m_world;
  const Place& place = world.PlaceAt(m_region);
  const std::optional<SettlementId> to = world.SettlementAtBody(_order.site);
  if (SpareAway(_universe) || !std::ranges::binary_search(place.pools, _order.pool) || !to.has_value() || _order.site == place.body ||
      world.SettlementAt(*to).empire != place.empire)
  {
    return false;
  }
  const CommonLogic::Resource resource = _universe.PoolResource(_order.pool);
  std::optional<std::uint32_t> toPool;
  for (const std::uint32_t pool : world.PoolsOf(world.SettlementAt(*to).region))
  {
    if (!toPool.has_value() && _universe.PoolResource(pool) == resource)
    {
      toPool = pool;
    }
  }
  if (!toPool.has_value() || *toPool == _order.pool)
  {
    return false;
  }
  Convoy run;
  run.empire = place.empire;
  run.from = place.body;
  run.to = _order.site;
  run.fromPool = _order.pool;
  run.toPool = *toPool;
  run.loadedTenths = CommonLogic::CONVOY_LOAD_UNITS * TENTHS;
  run.cargoTenths = run.loadedTenths;
  run.thrustMilliG = CommonLogic::FREIGHTER_THRUST_MILLI_G;
  run.departure = _universe.m_now;
  run.spareOf = m_region;
  return _universe.AddConvoy(run).has_value();
}

bool Governor::StartBuild(Universe& _universe, const CommonLogic::Order& _order)
{
  // At a settlement of the region, paid from its materials above their reserve as the order lands:
  // a point at a yard, one at a time, or a sensor where the region has none.
  const World& world = _universe.m_world;
  const std::optional<SettlementId> site = world.SettlementAtBody(_order.site);
  if (!site.has_value() || world.SettlementAt(*site).region != m_region)
  {
    return false;
  }
  const bool strength = _order.kind == CommonLogic::OrderKind::BuildStrength;
  const bool building = std::ranges::any_of(m_builds, [&](const Build& _build)
                                            { return !_build.finished && _build.kind == _order.kind && _build.site == _order.site; });
  if (building || (strength && !world.SettlementAt(*site).yard) || (!strength && world.SensorAt(_order.site, m_region).has_value()))
  {
    return false;
  }
  const std::int64_t price = (strength ? CommonLogic::BUILD_STRENGTH_COST_MATERIALS : CommonLogic::BUILD_SENSOR_COST_MATERIALS) * TENTHS;
  const std::optional<std::uint32_t> pool = MaterialsPool(_universe);
  if (!pool.has_value() || !_universe.CanPayAboveReserve(*pool, price))
  {
    return false;
  }
  _universe.Deliver(*pool, -price);
  const auto index = static_cast<std::int64_t>(m_builds.size());
  m_builds.push_back({_order.id, _order.seat, _order.kind, _order.site, false});
  const SimTime now = _universe.m_now;
  static_cast<void>(
    _universe.m_queue.Schedule(now, now + CommonLogic::CarryOutDuration(_order.kind), EventKind::BuildDone, m_region.index, index));
  return true;
}

void Governor::BuildDone(Universe& _universe, std::uint32_t _build)
{
  if (_build >= m_builds.size() || m_builds[_build].finished)
  {
    return;
  }
  Build& build = m_builds[_build];
  build.finished = true;
  World& world = _universe.m_world;
  const Place& place = world.PlaceAt(m_region);
  const CommonLogic::EmpireId empire = place.empire;
  const SimTime now = _universe.m_now;

  CommonLogic::DetailReport report;
  report.order = build.order;
  report.asOf = now;
  if (build.kind == CommonLogic::OrderKind::BuildStrength)
  {
    static_cast<void>(world.BuildStrength(build.site, empire, now));
  }
  else
  {
    static_cast<void>(world.AddSensor(empire, build.site, m_region, PaleHarborReach(), now, _universe.m_queue));
  }
  for (const ForceId force : world.ForcesAt(build.site, empire, now))
  {
    report.forces.push_back(world.ForceReportOf(force));
  }
  for (const std::uint32_t pool : world.PoolsOf(m_region))
  {
    report.pools.push_back({pool, _universe.PoolAmountTenths(pool), _universe.PoolRatePerDayTenths(pool)});
  }
  world.Tell(m_region, world.PlacePositionAt(m_region, now.InSeconds()), build.seat, report, now, _universe.m_delayScaleHundredths,
             _universe.m_queue);
  Assess(_universe);
}

bool Governor::PointArray(Universe& _universe, const CommonLogic::Order& _order, std::optional<CommonLogic::BuildRefusal>& _refusal)
{
  // The region's array is the sensor at its governor's settlement, pointed at another region's group; or,
  // with the order's toward naming the governor's own region, at the group of the body it names, when
  // that is another group than its own (C-63): a seat with no region but its home's points at a body.
  World& world = _universe.m_world;
  const CommonLogic::StarSystem& system = world.System();
  const std::optional<CommonLogic::SensorId> array = world.SensorAt(world.PlaceAt(m_region).body, m_region);
  std::optional<CommonLogic::GroupId> group;
  if (_order.toward.index < world.PlaceCount() && world.PlaceAt(_order.toward).kind == PlaceKind::Region && _order.toward != m_region)
  {
    group = system.BodyAt(world.PlaceAt(_order.toward).body).group;
  }
  else if (_order.toward == m_region && _order.site.index < system.BodyCount() &&
           system.BodyAt(_order.site).group != system.BodyAt(world.PlaceAt(m_region).body).group)
  {
    group = system.BodyAt(_order.site).group;
  }
  if (!array.has_value() || !group.has_value())
  {
    return false;
  }
  // At the home it spends a look of its Array on the sky (D379; C-60).
  if (!_universe.SpendSkyLook(m_region))
  {
    _refusal = CommonLogic::BuildRefusal::NoLooks;
    return false;
  }
  world.Point(*array, *group, _universe.m_now + SimDuration::Hours(CommonLogic::POINTED_ARRAY_HOURS));
  return true;
}

void Governor::Delivered(Universe& _universe, std::uint32_t _pool)
{
  if (!m_rationing)
  {
    return;
  }
  const auto rationed = [&](const Situation& _situation)
  { return !_situation.ended.has_value() && _situation.about.kind == SituationKind::SupplyLow && _situation.applied == Response::Ration; };
  const bool here = std::ranges::any_of(m_situations, [&](const Situation& _situation)
                                        { return rationed(_situation) && _situation.about.subject == _pool; });
  const bool elsewhere = std::ranges::any_of(m_situations, [&](const Situation& _situation)
                                             { return rationed(_situation) && _situation.about.subject != _pool; });
  if (!here || elsewhere)
  {
    return;
  }
  m_rationing = false;
  for (const std::uint32_t pool : _universe.m_world.PlaceAt(m_region).pools)
  {
    _universe.UpdateRate(pool);
  }
}

void Governor::TraderCalls(Universe& _universe)
{
  if (!_universe.IsTraderPort(_universe.m_world.PlaceAt(m_region).body))
  {
    return;
  }
  for (const Purchase& purchase : m_purchases)
  {
    _universe.Deliver(purchase.pool, purchase.amountTenths);
  }
  m_purchases.clear();
}

void Governor::Summarize(Universe& _universe)
{
  std::vector<CommonLogic::PoolReport> pools;
  for (const std::uint32_t pool : _universe.m_world.PoolsOf(m_region))
  {
    pools.push_back({pool, _universe.PoolAmountTenths(pool), _universe.PoolRatePerDayTenths(pool)});
  }
  _universe.m_world.SendSummary(m_region, m_lastSummary, std::move(pools), _universe.m_now, _universe.m_delayScaleHundredths,
                                _universe.m_queue);
  m_lastSummary = _universe.m_now;
}

void Governor::Report(Universe& _universe, Situation& _situation)
{
  // Each report carries the price of buying the raiders off as it stands, until the situation ends.
  if (!_situation.ended.has_value())
  {
    _situation.buyOffPriceTenths = BuyOffQuoteTenths(_universe, _situation);
  }
  _universe.m_world.Broadcast(m_region, CommonLogic::SituationReport{m_region, _situation}, _universe.m_now,
                              _universe.m_delayScaleHundredths, _universe.m_queue);
}

std::optional<Governor::Source> Governor::SourceFor(const Universe& _universe, std::uint32_t _pool) const
{
  // The nearest region, by an emergency run's flight, whose store of the same resource holds a
  // convoy load above its reserve and whose spare freighter is at home.
  const World& world = _universe.m_world;
  const CommonLogic::BodyId here = world.PlaceAt(m_region).body;
  const CommonLogic::Resource resource = _universe.PoolResource(_pool);
  const std::int64_t load = CommonLogic::CONVOY_LOAD_UNITS * TENTHS;
  std::optional<Source> best;
  for (std::size_t index = 0; index < _universe.m_governors.size(); ++index)
  {
    const Governor& other = _universe.m_governors[index];
    const Place& place = world.PlaceAt(other.m_region);
    if (other.m_region == m_region || place.empire != world.PlaceAt(m_region).empire)
    {
      continue;
    }
    if (other.SpareAway(_universe))
    {
      continue;
    }
    for (const std::uint32_t pool : place.pools)
    {
      if (_universe.PoolResource(pool) != resource || _universe.PoolAmountTenths(pool) - _universe.PoolReserveTenths(pool) < load)
      {
        continue;
      }
      const std::optional<CommonLogic::Flight> flight =
        CommonLogic::PlanFlight(world.System(), place.body, here, _universe.m_now,
                                CommonLogic::FlightProfile{CommonLogic::EMERGENCY_RUN_THRUST_MILLI_G, std::nullopt});
      if (!flight.has_value())
      {
        continue;
      }
      const SimDuration duration = flight->arrival - flight->departure;
      if (!best.has_value() || duration < best->flight)
      {
        best = Source{index, pool, duration};
      }
    }
  }
  return best;
}

std::optional<std::uint32_t> Governor::MaterialsPool(const Universe& _universe) const
{
  for (const std::uint32_t pool : _universe.m_world.PoolsOf(m_region))
  {
    if (_universe.PoolResource(pool) == CommonLogic::Resource::Materials)
    {
      return pool;
    }
  }
  return std::nullopt;
}

namespace
{

/// What a governor queues next at its colony's outpost (BuildByPlan): a level of a module, on its
/// site, or a ship: a guard ship, or the settler it founds with.
struct PlanBuild
{
  std::optional<CommonLogic::ShipKind> ship;
  CommonLogic::ModuleKind kind = CommonLogic::ModuleKind::Command;
  std::optional<std::int32_t> site;
};

/// The site the next level of _kind goes on: its own for a module that stands or is queued, the
/// lowest free one for a new module, and none for Defences, which take no site (D85, D131).
[[nodiscard]] std::optional<std::int32_t> SiteFor(const CommonLogic::OutpostState& _state, CommonLogic::ModuleKind _kind) noexcept
{
  if (_kind == CommonLogic::ModuleKind::Defenses)
  {
    return std::nullopt;
  }
  if (const std::optional<std::int32_t> own = _state.SiteOf(_kind))
  {
    return own;
  }
  for (std::int32_t site = 0; site < _state.Sites(); ++site)
  {
    if (!_state.ModuleAt(site).has_value())
    {
      return site;
    }
  }
  return std::nullopt;
}

// The economy grow chooses from, in the order of the model's names, which breaks its ties (SB.1's
// DialChoice, D240): Command, Depot, Habitat, Ice works, Mine.
constexpr std::array GROW_KINDS{CommonLogic::ModuleKind::Command, CommonLogic::ModuleKind::Depot, CommonLogic::ModuleKind::Habitat,
                                CommonLogic::ModuleKind::IceWorks, CommonLogic::ModuleKind::Mine};

} // namespace

void Governor::BuildByPlan(Universe& _universe)
{
  using CommonLogic::ModuleKind;
  using CommonLogic::Resource;
  const Colony* colony = _universe.ColonyOf(m_region);
  if (colony == nullptr || colony->outpost >= _universe.m_outposts.size())
  {
    return;
  }
  const CommonLogic::GovernorPlan plan = colony->plan;
  const std::uint32_t outpost = colony->outpost;
  // A sacked colony waits while its output is stopped, and builds again at its next look after.
  if (_universe.m_world.SettlementAt(_universe.m_outposts[outpost].SettlementOf()).OutputStoppedAt(_universe.Now()))
  {
    return;
  }

  // What the plan's supply rule keeps of each good: so many days of the region's own output, never
  // less than the store's reserve (D216), as a freighter keeps it (SB.4). A cost is paid only from
  // what lies above it (D147).
  const auto canPay = [&](const CommonLogic::OutpostState&, const CommonLogic::ModuleCost& _cost)
  {
    const auto pays = [&](Resource _resource, std::int64_t _priceTenths)
    {
      const std::optional<std::uint32_t> store = _universe.StoreOf(m_region, _resource);
      return _priceTenths <= 0 ||
             (store.has_value() &&
              _universe.PoolAmountTenths(*store) - _universe.KeepTenths(m_region, _resource, plan.keepDays) >= _priceTenths);
    };
    return pays(Resource::Materials, _cost.materialsTenths) && pays(Resource::Propellant, _cost.propellantTenths);
  };
  const auto allowed = [](const CommonLogic::OutpostState& _state, ModuleKind _kind)
  { return !CommonLogic::RefusalFor(_state, _kind, SiteFor(_state, _kind)).has_value(); };

  // Leave to found, granted (D245): a settler docked at the colony goes to the second body now, before
  // the stores pay for anything else; one not yet built comes first of the builds below.
  const std::optional<BodyId> second = MayFound(_universe) ? SecondBody(_universe) : std::nullopt;
  if (second.has_value())
  {
    const BodyId own = _universe.m_world.SettlementAt(_universe.m_outposts[outpost].SettlementOf()).body;
    for (std::uint32_t index = 0; index < _universe.m_ships.size(); ++index)
    {
      const Ship& ship = _universe.m_ships[index];
      if (ship.kind != CommonLogic::ShipKind::Settler || ship.outpost != outpost || ship.state != ShipState::Docked || ship.body != own ||
          _universe.IsShipLost(index))
      {
        continue;
      }
      // One settler goes; a flight the stores cannot pay for now is tried again at the next look.
      if (_universe.SendShip(index, *second, CommonLogic::ShipErrand::Found).has_value())
      {
        break;
      }
    }
  }

  // The next build: the project when its next level is allowed, within the project's level, and
  // paid; then the settler leave to found asks for; otherwise the dial's choice, if it is paid.
  // Nothing stops the governor for this look.
  const auto next = [&](const CommonLogic::OutpostState& _state) -> std::optional<PlanBuild>
  {
    const std::int32_t projectNext = _state.QueuedLevel(plan.project) + 1;
    if (projectNext <= plan.projectLevel && allowed(_state, plan.project) &&
        canPay(_state, CommonLogic::BuildCost(plan.project, projectNext)))
    {
      return PlanBuild{std::nullopt, plan.project, SiteFor(_state, plan.project)};
    }
    // After the project the seat set, the settler, and the Shipyard it needs (D245), before the dial's
    // choice: while the stores cannot pay for it, the governor saves for it and builds nothing else;
    // where the rules stand in its way otherwise, a Shipyard level under way or the berths full, the
    // dial's choice goes on.
    if (second.has_value() && !HasSettler(_universe))
    {
      const std::optional<CommonLogic::ShipRefusal> refusal = CommonLogic::ShipRefusalFor(_state, CommonLogic::ShipKind::Settler);
      if (!refusal.has_value())
      {
        return canPay(_state, CommonLogic::ShipCost(CommonLogic::ShipKind::Settler))
                 ? std::optional<PlanBuild>{PlanBuild{CommonLogic::ShipKind::Settler, ModuleKind::Command, std::nullopt}}
                 : std::nullopt;
      }
      if (*refusal == CommonLogic::ShipRefusal::ShipyardTooLow &&
          _state.QueuedLevel(ModuleKind::Shipyard) < CommonLogic::ShipyardLevelFor(CommonLogic::ShipKind::Settler) &&
          allowed(_state, ModuleKind::Shipyard))
      {
        return canPay(_state, CommonLogic::BuildCost(ModuleKind::Shipyard, _state.QueuedLevel(ModuleKind::Shipyard) + 1))
                 ? std::optional<PlanBuild>{PlanBuild{std::nullopt, ModuleKind::Shipyard, SiteFor(_state, ModuleKind::Shipyard)}}
                 : std::nullopt;
      }
    }
    if (plan.dial == CommonLogic::Dial::Arm)
    {
      // Defences while Command allows another level; then guard ships, once the Shipyard can build
      // them (D147). A level queued, or a queue that is full, is waited for.
      const std::optional<CommonLogic::BuildRefusal> defences = CommonLogic::RefusalFor(_state, ModuleKind::Defenses, std::nullopt);
      if (!defences.has_value())
      {
        return canPay(_state, CommonLogic::BuildCost(ModuleKind::Defenses, _state.QueuedLevel(ModuleKind::Defenses) + 1))
                 ? std::optional<PlanBuild>{PlanBuild{std::nullopt, ModuleKind::Defenses, std::nullopt}}
                 : std::nullopt;
      }
      const bool defencesDone =
        *defences == CommonLogic::BuildRefusal::HighestLevel || *defences == CommonLogic::BuildRefusal::NotAllowedYet ||
        *defences == CommonLogic::BuildRefusal::NotResearched || *defences == CommonLogic::BuildRefusal::TooFarAboveCommand;
      if (defencesDone && !CommonLogic::ShipRefusalFor(_state, CommonLogic::ShipKind::Guard).has_value() &&
          canPay(_state, CommonLogic::ShipCost(CommonLogic::ShipKind::Guard)))
      {
        return PlanBuild{CommonLogic::ShipKind::Guard, ModuleKind::Command, std::nullopt};
      }
      return std::nullopt;
    }

    // Grow: the cheapest useful level of the economy, by its cost and then its time (SB.1's DialChoice).
    std::optional<std::tuple<std::int64_t, std::int64_t, ModuleKind>> cheapest;
    const std::optional<std::uint32_t> materials = _universe.StoreOf(m_region, Resource::Materials);
    const std::optional<std::uint32_t> propellant = _universe.StoreOf(m_region, Resource::Propellant);
    for (const ModuleKind kind : GROW_KINDS)
    {
      if (!allowed(_state, kind))
      {
        continue;
      }
      const std::int32_t level = _state.QueuedLevel(kind) + 1;
      // Housing only when it binds, as the home player builds it.
      if (kind == ModuleKind::Habitat && level > 1 && allowed(_state, ModuleKind::Mine))
      {
        continue;
      }
      // A Depot only when a store is within a day and a half of its own output of its limit.
      if (kind == ModuleKind::Depot)
      {
        const auto nearLimit = [&](const std::optional<std::uint32_t>& _store, std::int64_t _outputPerDayTenths)
        {
          return _store.has_value() &&
                 2 * _universe.PoolAmountTenths(*_store) + 3 * _outputPerDayTenths >= 2 * _universe.PoolLimitTenths(*_store);
        };
        if (!nearLimit(materials, CommonLogic::MineMaterialsPerDayTenths(_state.Level(ModuleKind::Mine))) &&
            !nearLimit(propellant, CommonLogic::IceWorksPropellantPerDayTenths(_state.Level(ModuleKind::IceWorks))))
        {
          continue;
        }
      }
      const CommonLogic::ModuleCost cost = CommonLogic::BuildCost(kind, level);
      const std::tuple<std::int64_t, std::int64_t, ModuleKind> option{cost.materialsTenths + cost.propellantTenths,
                                                                      CommonLogic::BuildDuration(kind, level).InMilliseconds(), kind};
      if (!cheapest.has_value() || std::get<0>(option) < std::get<0>(*cheapest) ||
          (std::get<0>(option) == std::get<0>(*cheapest) && std::get<1>(option) < std::get<1>(*cheapest)))
      {
        cheapest = option;
      }
    }
    if (!cheapest.has_value())
    {
      return std::nullopt;
    }
    const ModuleKind kind = std::get<2>(*cheapest);
    if (!canPay(_state, CommonLogic::BuildCost(kind, _state.QueuedLevel(kind) + 1)))
    {
      return std::nullopt;
    }
    return PlanBuild{std::nullopt, kind, SiteFor(_state, kind)};
  };

  // Each build takes a slot of the queue, or a berth and goods, so the looking ends.
  for (;;)
  {
    const std::optional<PlanBuild> build = next(_universe.StateOf(_universe.m_outposts[outpost]));
    if (!build.has_value())
    {
      return;
    }
    const bool queued = build->ship.has_value() ? _universe.OrderShip(outpost, *build->ship).has_value()
                                                : _universe.OrderBuild(outpost, build->kind, build->site).has_value();
    if (!queued)
    {
      return;
    }
  }
}

void Governor::Serialize(NeuronCore::SaveArchive& _archive)
{
  _archive.Value(m_region.index);
  std::uint64_t count = m_situations.size();
  _archive.Count(count, SITUATION_BYTES);
  if (_archive.IsReading())
  {
    if (!_archive.IsGood())
    {
      return;
    }
    m_situations.assign(static_cast<std::size_t>(count), Situation{});
  }
  for (Situation& situation : m_situations)
  {
    situation.Serialize(_archive);
  }
  _archive.Value(m_buyOffs);
  _archive.Value(m_buyOffTenths);
  _archive.Value(m_rationing);
  m_lastSummary.Serialize(_archive);
  bool reassess = m_reassess.has_value();
  _archive.Value(reassess);
  if (_archive.IsReading())
  {
    m_reassess.reset();
    if (reassess && _archive.IsGood())
    {
      m_reassess.emplace();
    }
  }
  if (m_reassess.has_value())
  {
    m_reassess->Serialize(_archive);
  }
  count = m_purchases.size();
  _archive.Count(count, PURCHASE_BYTES);
  if (_archive.IsReading())
  {
    if (!_archive.IsGood())
    {
      return;
    }
    m_purchases.assign(static_cast<std::size_t>(count), Purchase{});
  }
  for (Purchase& purchase : m_purchases)
  {
    _archive.Value(purchase.pool);
    _archive.Value(purchase.amountTenths);
  }
  count = m_builds.size();
  _archive.Count(count, BUILD_BYTES);
  if (_archive.IsReading())
  {
    if (!_archive.IsGood())
    {
      return;
    }
    m_builds.assign(static_cast<std::size_t>(count), Build{});
  }
  for (Build& build : m_builds)
  {
    _archive.Value(build.order);
    _archive.Value(build.seat.index);
    _archive.Value(build.kind);
    _archive.Value(build.site.index);
    _archive.Value(build.finished);
    if (build.kind != CommonLogic::OrderKind::BuildStrength && build.kind != CommonLogic::OrderKind::BuildSensor)
    {
      _archive.Fail();
    }
  }
}

bool Governor::IsConsistent(SimTime _now) const
{
  for (std::size_t index = 0; index < m_situations.size(); ++index)
  {
    const Situation& situation = m_situations[index];
    if (situation.id != index || situation.opened > _now || (situation.ended.has_value() && *situation.ended > _now))
    {
      return false;
    }
  }
  return m_buyOffs >= 0 && m_buyOffTenths >= 0 && m_lastSummary <= _now;
}

} // namespace GameLogic
