#include "pch.h"

#include "BaseFixture.h"

#include "Module.h"
#include "OutpostState.h"
#include "SeatText.h"
#include "Tuning.h"
#include "Units.h"

#include <algorithm>
#include <cmath>
#include <cstddef>
#include <cstdint>
#include <format>
#include <limits>
#include <optional>
#include <vector>

namespace GameApp
{

namespace
{

using CommonLogic::SimDuration;
using CommonLogic::SimTime;

// The layout of Game/Outpost-Modules.md 3.1: Cradle to Veil, and the raider's base half an AU out at 1 g (D122).
constexpr double CRADLE_VEIL_METERS = 400'000.0 * CommonLogic::METERS_PER_KILOMETER;
constexpr double RAIDER_BASE_METERS = 0.5 * CommonLogic::METERS_PER_AU;

// The day-3 fixture's stores, in tenths: the fixture's, not a computed history.
constexpr std::int64_t WEEK_ONE_MATERIALS_TENTHS = 640;
constexpr std::int64_t WEEK_ONE_PROPELLANT_TENTHS = 380;

[[nodiscard]] constexpr std::size_t IndexOf(ModuleKind _kind) noexcept
{
  return static_cast<std::size_t>(_kind);
}

/// Accelerate to the midpoint and brake: 2√(d/a) (MvpPlan 3.3).
[[nodiscard]] SimDuration FlightTime(double _meters, double _thrustG)
{
  return SimDuration::SecondsRoundedUp(2.0 * std::sqrt(_meters / (_thrustG * CommonLogic::ACCELERATION_PER_G_METERS_PER_SECOND_SQUARED)));
}

[[nodiscard]] SimDuration LightTime(double _meters)
{
  return SimDuration::SecondsRoundedUp(_meters / CommonLogic::SPEED_OF_LIGHT_METERS_PER_SECOND);
}

/// How far a ship that accelerates to the midpoint of _meters and brakes has still to go, _elapsed
/// into its flight.
[[nodiscard]] double RemainingMeters(double _meters, double _thrustG, SimDuration _elapsed)
{
  const double acceleration = _thrustG * CommonLogic::ACCELERATION_PER_G_METERS_PER_SECOND_SQUARED;
  const double total = FlightTime(_meters, _thrustG).InSeconds();
  const double t = std::clamp(_elapsed.InSeconds(), 0.0, total);
  const double travelled = t <= total / 2.0 ? 0.5 * acceleration * t * t : _meters - 0.5 * acceleration * (total - t) * (total - t);
  return std::max(0.0, _meters - travelled);
}

} // namespace

BaseFixture::BaseFixture(Moment _moment)
  : m_moment(_moment)
{
  m_sites.fill(CommonLogic::NO_SITE);
  const auto stand = [this](ModuleKind _kind, std::int32_t _level, std::int32_t _site)
  {
    m_levels[IndexOf(_kind)] = _level;
    m_sites[IndexOf(_kind)] = _site;
  };
  m_feed.SetNames({L"Cradle", L"Home base · moon of Hollin · home group", {{L"Veil", LightTime(CRADLE_VEIL_METERS), std::nullopt}}});

  if (_moment == Moment::Start)
  {
    // D94 and D128: Command on site 0, the Mine and the Ice works on sites 1 and 2.
    stand(ModuleKind::Command, 1, 0);
    stand(ModuleKind::Mine, 1, 1);
    stand(ModuleKind::IceWorks, 1, 2);
    m_materials = CommonLogic::Pool(CommonLogic::START_MATERIALS * CommonLogic::TENTHS_PER_UNIT, 0, m_now);
    m_propellant = CommonLogic::Pool(CommonLogic::START_PROPELLANT * CommonLogic::TENTHS_PER_UNIT, 0, m_now);
    UpdateStores();
    m_story.push_back({RailSection::News, L"Outpost founded on Cradle", L"Mine 1 and Ice works 1 are running.", SimTime{}, {}, {}, {}});
    Publish();
    return;
  }

  // Day 3 at 19:00, the evening the raider scout is sighted (D122): a base as the tuning model's
  // normal player has it then, with Habitat 1 under way for nine minutes and Mine 4 behind it.
  m_now = SimTime{} + SimDuration::Days(2) + SimDuration::Hours(12);
  stand(ModuleKind::Command, 2, 0);
  stand(ModuleKind::Mine, 3, 1);
  stand(ModuleKind::IceWorks, 2, 2);
  stand(ModuleKind::Lab, 1, 3);
  stand(ModuleKind::Shipyard, 2, 4);
  stand(ModuleKind::Array, 1, 5);
  m_sites[IndexOf(ModuleKind::Habitat)] = 6;
  m_queue.push_back({ModuleKind::Habitat, 1, m_now - SimDuration::Minutes(9) + CommonLogic::BuildDuration(ModuleKind::Habitat, 1)});
  m_queue.push_back({ModuleKind::Mine, 4, std::nullopt});
  m_materials = CommonLogic::Pool(WEEK_ONE_MATERIALS_TENTHS, 0, m_now);
  m_propellant = CommonLogic::Pool(WEEK_ONE_PROPELLANT_TENTHS, 0, m_now);
  UpdateStores();

  const SimTime command2 = SimTime{} + SimDuration::Days(1) + SimDuration::Hours(6) + SimDuration::Minutes(55);
  m_story.push_back({RailSection::News, L"Command 2 finished", L"Seven build sites, and the Dock is allowed.", command2, {}, {}, {}});
  m_story.back().jump = {RailJump::Kind::Site, 0};

  // The raider scout of D122: launched half an AU out at 10:00 on day 3, at 1 g, held by Command's
  // own sensor since. Its arrival and the age of its light are the flight rules'.
  const SimTime launch = SimTime{} + SimDuration::Days(2) + SimDuration::Hours(3);
  const SimTime arrival = launch + FlightTime(RAIDER_BASE_METERS, 1.0);
  RailItem scout;
  scout.section = RailSection::Decision;
  scout.title = L"Raider scout inbound";
  scout.detail = std::format(L"Burning hard towards Hollin. Earliest at Cradle {}.", DayClockText(arrival));
  scout.decideBy = arrival;
  scout.lightLeft = m_now - LightTime(RemainingMeters(RAIDER_BASE_METERS, 1.0, m_now - launch));
  scout.at = launch + LightTime(RAIDER_BASE_METERS);
  m_story.push_back(std::move(scout));

  // The survey ship's arrival at Veil, as Veil's light brought it.
  const SimTime atVeil = SimTime{} + SimDuration::Hours(4) + FlightTime(CRADLE_VEIL_METERS, 1.0);
  RailItem surveyed;
  surveyed.section = RailSection::News;
  surveyed.title = L"Survey ship at Veil";
  surveyed.detail = L"Veil is surveyed: two fewer sites than Cradle.";
  surveyed.at = atVeil;
  surveyed.lightLeft = atVeil;
  surveyed.jump = {RailJump::Kind::Place, 0};
  m_story.push_back(std::move(surveyed));
  Publish();
}

CommonLogic::OutpostState BaseFixture::State() const
{
  CommonLogic::OutpostState state;
  state.levels = m_levels;
  state.queuedLevels = m_levels;
  for (const Build& build : m_queue)
  {
    state.queuedLevels[IndexOf(build.kind)] = build.level;
  }
  state.sites = m_sites;
  state.queueLength = static_cast<std::int32_t>(m_queue.size());
  state.atHome = true; // Cradle is the home base, where the Lab stands (D89); nothing is researched yet
  return state;
}

CommonLogic::StoreLimits BaseFixture::Limits(CommonLogic::Resource _resource) const noexcept
{
  CommonLogic::StoreLimits limits = CommonLogic::CommandStore(_resource);
  const CommonLogic::StoreLimits depot = CommonLogic::DepotStore(_resource, m_levels[IndexOf(ModuleKind::Depot)]);
  limits.limitTenths += depot.limitTenths;
  limits.reserveTenths += depot.reserveTenths;
  return limits;
}

void BaseFixture::UpdateStores()
{
  m_materials.SetLimit(m_now, Limits(CommonLogic::Resource::Materials).limitTenths);
  m_propellant.SetLimit(m_now, Limits(CommonLogic::Resource::Propellant).limitTenths);
  m_materials.SetRate(m_now, CommonLogic::MineMaterialsPerDayTenths(m_levels[IndexOf(ModuleKind::Mine)]));
  m_propellant.SetRate(m_now, CommonLogic::IceWorksPropellantPerDayTenths(m_levels[IndexOf(ModuleKind::IceWorks)]) -
                                CommonLogic::OUTPOST_PROPELLANT_USE_PER_DAY * CommonLogic::TENTHS_PER_UNIT);
}

void BaseFixture::StartWaiting()
{
  const std::int32_t crews = CommonLogic::CommandCrews(m_levels[IndexOf(ModuleKind::Command)]);
  for (Build& build : m_queue)
  {
    const auto underWay = std::ranges::count_if(m_queue, [](const Build& _build) { return _build.done.has_value(); });
    if (static_cast<std::int32_t>(underWay) >= crews)
    {
      return;
    }
    if (!build.done.has_value())
    {
      build.done = m_now + CommonLogic::BuildDuration(build.kind, build.level);
    }
  }
}

void BaseFixture::Finish(const Build& _build)
{
  m_levels[IndexOf(_build.kind)] = _build.level;
  UpdateStores();
}

void BaseFixture::AdvanceTo(SimTime _now)
{
  if (_now < m_now)
  {
    return;
  }
  while (true)
  {
    const auto next =
      std::ranges::min_element(m_queue, {}, [](const Build& _build)
                               { return _build.done.value_or(SimTime::Milliseconds(std::numeric_limits<std::int64_t>::max())); });
    if (next == m_queue.end() || !next->done.has_value() || *next->done > _now)
    {
      break;
    }
    m_now = *next->done;
    const Build finished = *next;
    m_queue.erase(next);
    Finish(finished);
    StartWaiting();
    Publish();
  }
  m_now = _now;
}

CommonLogic::OutpostReport BaseFixture::Report() const
{
  CommonLogic::OutpostReport report;
  report.asOf = m_now;
  report.state = State();

  // When each build finishes if nothing more is added, on the crew that falls idle first.
  std::vector<SimTime> crews;
  for (const Build& build : m_queue)
  {
    if (build.done.has_value())
    {
      crews.push_back(*build.done);
    }
  }
  while (static_cast<std::int32_t>(crews.size()) < report.state.Crews())
  {
    crews.push_back(m_now);
  }
  for (const Build& build : m_queue)
  {
    CommonLogic::QueuedBuildReport entry{build.kind, build.level, build.done, build.done.value_or(m_now),
                                         CommonLogic::CancelRefund(build.kind, build.level, build.done.has_value())};
    if (!build.done.has_value() && !crews.empty())
    {
      const auto idle = std::ranges::min_element(crews);
      *idle = *idle + CommonLogic::BuildDuration(build.kind, build.level);
      entry.finishes = *idle;
    }
    report.queue.push_back(entry);
  }

  for (const auto& [resource, pool] :
       {std::pair{CommonLogic::Resource::Materials, &m_materials}, std::pair{CommonLogic::Resource::Propellant, &m_propellant}})
  {
    const CommonLogic::StoreLimits limits = Limits(resource);
    const std::int64_t amount = pool->AmountTenthsAt(m_now);
    report.stores.push_back(
      {resource, amount, limits.limitTenths, limits.reserveTenths, pool->RatePerDayTenths(), amount >= limits.limitTenths});
  }
  return report;
}

void BaseFixture::Publish()
{
  m_feed.Read(Report(), m_now);
}

BaseSnapshot BaseFixture::Snapshot() const
{
  BaseSnapshot snapshot = m_feed.Snapshot(m_now);
  snapshot.rail.insert(snapshot.rail.end(), m_story.begin(), m_story.end());
  return snapshot;
}

std::vector<SiteOffer> BaseFixture::Offers(std::uint32_t _site) const
{
  std::vector<SiteOffer> offers = m_feed.Offers(_site, m_now);
  // The fixture holds one module of each kind (ADR-030): a second works is shown as the first's (D392).
  const CommonLogic::OutpostState state = State();
  for (SiteOffer& offer : offers)
  {
    const std::optional<std::int32_t> site = CommonLogic::OrderSiteFor(
      state, offer.kind, _site != WALLS ? std::optional<std::int32_t>{static_cast<std::int32_t>(_site)} : std::nullopt);
    if (state.TargetOf(offer.kind, site).extra)
    {
      offer.standsOnSite = static_cast<std::uint32_t>(state.SiteOf(offer.kind).value_or(0));
    }
  }
  return offers;
}

bool BaseFixture::Enqueue(std::uint32_t _site, ModuleKind _kind)
{
  const CommonLogic::OutpostState state = State();
  const bool isNew = state.QueuedLevel(_kind) == 0;
  const std::optional<std::int32_t> site =
    CommonLogic::OrderSiteFor(state, _kind, _site != WALLS ? std::optional<std::int32_t>{static_cast<std::int32_t>(_site)} : std::nullopt);
  // The fixture holds one module of each kind (ADR-030): it builds no works beyond the first (D392).
  if (CommonLogic::RefusalFor(state, _kind, site).has_value() || state.TargetOf(_kind, site).extra)
  {
    return false;
  }
  const std::int32_t level = state.QueuedLevel(_kind) + 1;
  const CommonLogic::ModuleCost cost = CommonLogic::BuildCost(_kind, level);
  if (m_materials.AmountTenthsAt(m_now) - Limits(CommonLogic::Resource::Materials).reserveTenths < cost.materialsTenths ||
      m_propellant.AmountTenthsAt(m_now) - Limits(CommonLogic::Resource::Propellant).reserveTenths < cost.propellantTenths)
  {
    return false;
  }
  m_materials.Add(m_now, -cost.materialsTenths);
  m_propellant.Add(m_now, -cost.propellantTenths);
  if (isNew && site.has_value())
  {
    m_sites[IndexOf(_kind)] = *site;
  }
  m_queue.push_back({_kind, level, std::nullopt});
  StartWaiting();
  Publish();
  return true;
}

bool BaseFixture::Cancel(ModuleKind _kind)
{
  const auto found = std::ranges::find(m_queue, _kind, &Build::kind);
  if (found == m_queue.end())
  {
    return false;
  }
  // D126: all of it while it waits, half once a crew has it; what passes a store's limit is lost (D127).
  const CommonLogic::ModuleCost refund = CommonLogic::CancelRefund(found->kind, found->level, found->done.has_value());
  m_materials.Add(m_now, refund.materialsTenths);
  m_propellant.Add(m_now, refund.propellantTenths);
  if (found->level == 1)
  {
    m_sites[IndexOf(_kind)] = CommonLogic::NO_SITE;
  }
  m_queue.erase(found);
  StartWaiting();
  Publish();
  return true;
}

BaseOrders BaseFixture::Orders()
{
  BaseOrders orders;
  orders.offers = [this](std::uint32_t _site) { return Offers(_site); };
  orders.board = [this] { return m_feed.Board(m_now); };
  orders.enqueue = [this](std::uint32_t _site, ModuleKind _kind) { return Enqueue(_site, _kind); };
  orders.cancel = [this](ModuleKind _kind) { return Cancel(_kind); };
  return orders;
}

} // namespace GameApp
