#include "pch.h"

#include "Universe.h"

#include "LightDelay.h"
#include "RulersDesk.h"
#include "RunRecorder.h"
#include "TemperamentPreset.h"

#include <algorithm>
#include <array>
#include <cstddef>
#include <cstdint>
#include <expected>
#include <functional>
#include <optional>
#include <ranges>
#include <span>
#include <tuple>
#include <utility>
#include <variant>
#include <vector>

namespace GameLogic
{

namespace
{

// "VZSV" in the first four bytes of the file.
constexpr std::uint32_t SAVE_MAGIC = 0x56535A56;

// The loader reads UNIVERSE_FORMAT and stage A's format, and refuses any other (SB.2).
constexpr std::uint32_t OLDEST_UNIVERSE_FORMAT = STAGE_A_UNIVERSE_FORMAT;

// The smallest a pool can be on disk: amount, rate, since, limit, resource, reserve, base rate, the
// two flags and the two presence bytes of its predicted events.
constexpr std::size_t POOL_BYTES = 8 + 8 + 8 + 8 + 1 + 8 + 8 + 1 + 1 + 1 + 1;

// An outpost: its settlement, its fewer sites, its Command's highest level, a level and a site for each kind of
// module, and the count of its queue.
constexpr std::size_t OUTPOST_BYTES = 2 + 4 + 4 + (4 + 1) * std::size_t{CommonLogic::MODULE_KIND_COUNT} + 8;

// A Shipyard: the count of its queue. A ship: its kind, empire, outpost and body, the presence of its
// flight, its state and errand, the presences of its founding and its force, its origin, the four
// goods of a trader's and whether they changed hands. A survey: its body, time and the presence and
// empire of a settlement, its ship, and the presence of when it was heard (SA.3, ADR-032).
constexpr std::size_t SHIPYARD_BYTES = 8;
constexpr std::size_t SHIP_BYTES = 1 + 1 + 4 + 2 + 1 + 1 + 1 + 1 + 1 + 2 + 4 * 8 + 1;
constexpr std::size_t SURVEY_BYTES = 2 + 8 + 1 + 1 + 4 + 1;
// An empire's research: its empire, a flag for each item, and the count of its queue.
constexpr std::size_t RESEARCH_BYTES = 1 + std::size_t{CommonLogic::RESEARCH_ITEM_COUNT} + 8;
// A colony: its region, its outpost, its temperament and when it was founded; a settler under the
// charter: the ship and its temperament (SB.3).
constexpr std::size_t COLONY_BYTES = 2 + 4 + 1 + 8 + 1 + 1 + 4 + 4 + 2;
constexpr std::size_t CHARTER_BYTES = 4 + 1;
// A new governor on its way: the ship, its temperament and the colony's body (SB.7).
constexpr std::size_t PASSAGE_BYTES = 4 + 1 + 2;
constexpr std::size_t SUPPLY_RULE_BYTES = 2 + 4 + 2;
constexpr std::size_t HAUL_BYTES = 4 + 4 + 1;
constexpr std::size_t GUARD_ORDER_BYTES = 2 + 4 + 4;
constexpr std::size_t ESCORT_BYTES = 4 + 4;
// A governor's request: its kind, region and seat, two times, its state and answer, the raid's contact,
// points and arrival, the project's module and level, the good and whether its condition cleared (SB.6).
constexpr std::size_t REQUEST_BYTES = 1 + 2 + 2 + 8 + 8 + 1 + 1 + 2 + 4 + 8 + 1 + 4 + 1 + 1;

// A governor: its region, the count of its situations, its buy-offs, rationing, its last summary,
// the presence of its next reassessment, and the counts of its purchases and its builds. A convoy:
// two bodies and an empire, two pools, its loads, its thrust, three times, its state, three flags, a
// presence byte and its hold. A route: a convoy, its next time and its interval. A trader's port: its
// body.
constexpr std::size_t GOVERNOR_BYTES = 2 + 8 + 4 + 8 + 1 + 8 + 1 + 8 + 8;
constexpr std::size_t CONVOY_BYTES = 1 + 2 + 2 + 4 + 4 + 8 + 8 + 4 + 3 * 8 + 1 + 3 + 1 + 1;
constexpr std::size_t ROUTE_BYTES = CONVOY_BYTES + 8 + 8;
constexpr std::size_t PORT_BYTES = 2;
constexpr std::size_t BUY_OFF_TALLY_BYTES = 1 + 1 + 2 + 4;

// An operation: its order, its index, its seat and commander, its plan (aim, target, thrust, end,
// date, the presence of its odds, convoy), the presence of its force, its origin, its phase, the two
// times of its leg, its engagement and the presence of its pending step.
constexpr std::size_t OPERATION_BYTES = 8 + 4 + 2 + 2 + (1 + 2 + 4 + 1 + 8 + 1 + 4) + 1 + 2 + 1 + 2 * 8 + 1 + 1;

constexpr std::int64_t PERCENT = 100;

template <typename T>
[[nodiscard]] bool SerializeItems(NeuronCore::SaveArchive& _archive, std::vector<T>& _items, std::size_t _minimumBytesEach)
{
  std::uint64_t count = _items.size();
  _archive.Count(count, _minimumBytesEach);
  if (_archive.IsReading())
  {
    if (!_archive.IsGood())
    {
      return false;
    }
    _items.assign(static_cast<std::size_t>(count), T{});
  }
  for (T& item : _items)
  {
    item.Serialize(_archive);
  }
  return _archive.IsGood();
}

void SerializeOptionalHandle(NeuronCore::SaveArchive& _archive, std::optional<EventHandle>& _handle)
{
  bool present = _handle.has_value();
  _archive.Value(present);
  if (_archive.IsReading())
  {
    _handle.reset();
    if (present && _archive.IsGood())
    {
      _handle.emplace();
    }
  }
  if (_handle.has_value())
  {
    _handle->Serialize(_archive);
  }
}

} // namespace

Universe::Universe(std::uint64_t _seed, std::uint64_t _stream, std::int32_t _delayScaleHundredths)
  : m_delayScaleHundredths(_delayScaleHundredths),
    m_random(_seed, _stream)
{
}

Universe::Universe(CommonLogic::SystemKind _system, std::uint64_t _seed, std::uint64_t _stream, std::int32_t _delayScaleHundredths)
  : m_delayScaleHundredths(_delayScaleHundredths),
    m_random(_seed, _stream),
    m_world(_system)
{
}

bool Universe::StartOpportunities(CommonLogic::SeatId _seat, CommonLogic::PlaceId _region, CommonLogic::BodyId _origin,
                                  CommonLogic::SimTime _firstSessionEnds)
{
  if (_seat.index >= m_world.SeatCount() || _region.index >= m_world.PlaceCount() || m_world.PlaceAt(_region).kind != PlaceKind::Region ||
      _origin.index >= m_world.System().BodyCount())
  {
    return false;
  }
  return m_stream.Start(*this, _seat, _region, _origin, _firstSessionEnds);
}

bool Universe::AdvanceTo(CommonLogic::SimTime _target)
{
  if (_target < m_now)
  {
    return false;
  }

  while (const std::optional<Event> event = m_queue.PopThrough(_target))
  {
    m_now = event->time;
    RunRecorder* const recorder = m_world.Recorder();
    if (recorder != nullptr)
    {
      recorder->EventBegins();
    }
    Fire(*event);
    // A base whose walls lost points in a fight loses as many of its Defences' (D136).
    for (const WallLoss& loss : m_world.TakeWallLosses())
    {
      LowerDefenses(loss);
    }
    // An operation's end condition answers to the engagements of the event that made them.
    const std::vector<Clash> clashes = m_world.TakeClashes();
    if (const std::vector<CommonLogic::ForceId> engaged = m_world.TakeEngaged(); !engaged.empty())
    {
      Engagements(engaged, clashes);
    }
    if (recorder != nullptr)
    {
      recorder->EventEnds(*this, *event);
    }
    ++m_eventsFired;
  }
  m_now = _target;
  return true;
}

std::optional<CommonLogic::OrderMoments> Universe::Draft(CommonLogic::SeatId _seat, const CommonLogic::OrderRequest& _request) const
{
  if (_request.kind == CommonLogic::OrderKind::Operation && !PreviewOperation(_seat, _request).has_value())
  {
    return std::nullopt;
  }
  return m_world.Draft(_seat, _request, m_now, m_delayScaleHundredths);
}

std::optional<std::uint64_t> Universe::Submit(CommonLogic::SeatId _seat, const CommonLogic::OrderRequest& _request)
{
  if (_request.kind == CommonLogic::OrderKind::TakeOpportunity || _request.kind == CommonLogic::OrderKind::DeclineOpportunity)
  {
    // The seat decides now, by the stream's rules (D120, ADR-033); the order carries the decision to
    // the stream's region. The stream's own landing is scheduled first, so at the moment the order
    // lands, the region has already carried it out and its result says what came of it.
    if (!m_stream.IsRunning() || _request.recipient != m_stream.Region() || !Draft(_seat, _request).has_value() ||
        m_stream.Answer(*this, _seat, _request.opportunity, _request.kind == CommonLogic::OrderKind::TakeOpportunity).has_value())
    {
      return std::nullopt;
    }
    return m_world.Submit(_seat, _request, m_now, m_delayScaleHundredths, m_queue);
  }
  if (_request.kind == CommonLogic::OrderKind::AnswerRequest)
  {
    // The seat answers a request it has heard, once, to the governor that drafted it (SB.6); the
    // governor marks it answered when the order lands.
    if (_request.request >= m_requests.size() || m_requests[_request.request].seat != _seat ||
        m_requests[_request.request].state != CommonLogic::RequestState::Open ||
        !CommonLogic::AnswerFits(m_requests[_request.request].kind, _request.answer) ||
        m_requests[_request.request].region != _request.recipient)
    {
      return std::nullopt;
    }
    // Its time over, a request its governor takes is the governor's (D431).
    if (const CommonLogic::GovernorRequest& asked = m_requests[_request.request];
        CommonLogic::IsTakenUnanswered(asked) && !asked.cleared && m_now >= CommonLogic::AnswerUntil(asked) && m_now < asked.raidArrives)
    {
      return std::nullopt;
    }
    const std::optional<std::uint64_t> sent = m_world.Submit(_seat, _request, m_now, m_delayScaleHundredths, m_queue);
    if (sent.has_value())
    {
      m_requests[_request.request].state = CommonLogic::RequestState::Answered;
      m_requests[_request.request].answer = _request.answer;
    }
    return sent;
  }
  if (_request.kind != CommonLogic::OrderKind::Operation)
  {
    return m_world.Submit(_seat, _request, m_now, m_delayScaleHundredths, m_queue);
  }
  std::optional<CommonLogic::OperationPreview> preview = PreviewOperation(_seat, _request);
  if (!preview.has_value())
  {
    return std::nullopt;
  }
  return m_world.Submit(_seat, _request, m_now, m_delayScaleHundredths, m_queue, std::move(preview->expected));
}

std::optional<std::uint32_t> Universe::StoreNear(CommonLogic::EmpireId _empire, CommonLogic::BodyId _body,
                                                 CommonLogic::Resource _resource) const
{
  const CommonLogic::GroupId group = m_world.System().BodyAt(_body).group;
  std::optional<std::uint32_t> nearest;
  for (const Governor& governor : m_governors)
  {
    const Place& place = m_world.PlaceAt(governor.Region());
    if (place.empire != _empire || m_world.System().BodyAt(place.body).group != group)
    {
      continue;
    }
    for (const std::uint32_t pool : place.pools)
    {
      if (PoolResource(pool) != _resource)
      {
        continue;
      }
      if (place.body == _body)
      {
        return pool;
      }
      if (!nearest.has_value())
      {
        nearest = pool;
      }
    }
  }
  return nearest;
}

void Universe::Engagements(std::span<const CommonLogic::ForceId> _engaged, std::span<const Clash> _clashes)
{
  for (std::size_t index = 0; index < m_operations.size(); ++index)
  {
    m_operations[index].Engagements(*this, _engaged, _clashes);
  }
  // The raiders' base falls to a fight that destroys them there.
  m_raiderBases.Fought(*this, _clashes);
}

void Universe::ConvoyLeaves(std::uint32_t _convoy, bool _left)
{
  for (std::size_t index = 0; index < m_operations.size(); ++index)
  {
    if (m_operations[index].Plan().aim == CommonLogic::Aim::Escort && m_operations[index].Plan().convoy == _convoy)
    {
      m_operations[index].ConvoyLeaves(*this, _left);
    }
  }
}

std::uint32_t Universe::AddPool(std::int64_t _amountTenths, std::int64_t _ratePerDayTenths, CommonLogic::Resource _resource,
                                std::int64_t _reserveTenths)
{
  const auto pool = static_cast<std::uint32_t>(m_pools.size());
  PoolState state;
  state.pool = CommonLogic::Pool(_amountTenths, _ratePerDayTenths, m_now);
  state.resource = _resource;
  state.reserveTenths = _reserveTenths;
  state.baseRatePerDayTenths = _ratePerDayTenths;
  m_pools.push_back(state);
  Predict(pool);
  return pool;
}

std::int64_t Universe::PoolAmountTenths(std::uint32_t _pool) const
{
  return m_pools.at(_pool).pool.AmountTenthsAt(m_now);
}

std::int64_t Universe::PoolRatePerDayTenths(std::uint32_t _pool) const
{
  return m_pools.at(_pool).pool.RatePerDayTenths();
}

CommonLogic::Resource Universe::PoolResource(std::uint32_t _pool) const
{
  return m_pools.at(_pool).resource;
}

std::int64_t Universe::PoolReserveTenths(std::uint32_t _pool) const
{
  return m_pools.at(_pool).reserveTenths;
}

std::int64_t Universe::PoolLimitTenths(std::uint32_t _pool) const
{
  return m_pools.at(_pool).pool.LimitTenths();
}

std::optional<std::uint32_t> Universe::StoreOf(CommonLogic::PlaceId _region, CommonLogic::Resource _resource) const
{
  if (_region.index >= m_world.PlaceCount())
  {
    return std::nullopt;
  }
  for (const std::uint32_t pool : m_world.PoolsOf(_region))
  {
    if (pool < m_pools.size() && m_pools[pool].resource == _resource)
    {
      return pool;
    }
  }
  return std::nullopt;
}

std::optional<std::uint32_t> Universe::AddOutpost(const Outpost::Desc& _desc)
{
  if (_desc.settlement.index >= m_world.SettlementCount() ||
      std::ranges::any_of(m_outposts, [&](const Outpost& _outpost) { return _outpost.SettlementOf() == _desc.settlement; }))
  {
    return std::nullopt;
  }
  Outpost outpost(_desc);
  const CommonLogic::PlaceId region = RegionOf(outpost);
  if (!outpost.IsConsistent(m_now) || !StoreOf(region, CommonLogic::Resource::Materials).has_value() ||
      !StoreOf(region, CommonLogic::Resource::Propellant).has_value())
  {
    return std::nullopt;
  }
  const auto index = static_cast<std::uint32_t>(m_outposts.size());
  m_outposts.push_back(std::move(outpost));
  m_shipyards.emplace_back();
  // The home station stands on its ground (D379; C-58).
  if (m_world.SettlementAt(_desc.settlement).kind == CommonLogic::SettlementKind::Home)
  {
    GiveGround(index, CommonLogic::FIRST_RUN);
  }
  UpdateOutput(index);
  UpdateStores(region);
  UpdateDugIn(index);
  ReportOutposts(region);
  return index;
}

std::optional<CommonLogic::BuildRefusal> Universe::BuildRefusalAt(std::uint32_t _outpost, CommonLogic::ModuleKind _kind,
                                                                  std::optional<std::int32_t> _site,
                                                                  std::optional<std::int32_t> _field) const
{
  if (_outpost >= m_outposts.size())
  {
    return CommonLogic::BuildRefusal::NoSuchOutpost;
  }
  const Outpost& outpost = m_outposts[_outpost];
  // The rules, the gates of research among them, are CommonLogic's, so that the client reads them
  // from its report (ADR-031, ADR-034).
  if (const std::optional<CommonLogic::BuildRefusal> refusal = CommonLogic::RefusalFor(StateOf(outpost), _kind, _site, _field))
  {
    return refusal;
  }
  const CommonLogic::ModuleCost cost = CommonLogic::BuildCost(_kind, outpost.State().NextLevel(_kind, _site));
  const CommonLogic::PlaceId region = RegionOf(outpost);
  const auto canPay = [&](CommonLogic::Resource _resource, std::int64_t _priceTenths)
  {
    const std::optional<std::uint32_t> store = StoreOf(region, _resource);
    return _priceTenths <= 0 || (store.has_value() && CanPayAboveReserve(*store, _priceTenths));
  };
  if (!canPay(CommonLogic::Resource::Materials, cost.materialsTenths) || !canPay(CommonLogic::Resource::Propellant, cost.propellantTenths))
  {
    return CommonLogic::BuildRefusal::GoodsShort;
  }
  return std::nullopt;
}

std::expected<std::int32_t, CommonLogic::BuildRefusal> Universe::OrderBuild(std::uint32_t _outpost, CommonLogic::ModuleKind _kind,
                                                                            std::optional<std::int32_t> _site, bool _urgent,
                                                                            std::optional<std::int32_t> _field)
{
  if (const std::optional<CommonLogic::BuildRefusal> refusal = BuildRefusalAt(_outpost, _kind, _site, _field))
  {
    return std::unexpected(*refusal);
  }
  Outpost& outpost = m_outposts[_outpost];
  const CommonLogic::ModuleCost cost = CommonLogic::BuildCost(_kind, outpost.State().NextLevel(_kind, _site));
  const CommonLogic::PlaceId region = RegionOf(outpost);
  Pay(StoreOf(region, CommonLogic::Resource::Materials).value_or(0), cost.materialsTenths);
  Pay(StoreOf(region, CommonLogic::Resource::Propellant).value_or(0), cost.propellantTenths);
  const std::int32_t level = outpost.Enqueue(_kind, _site, _urgent, _field);
  // A level from the fourth up at home spends its parts (D389; C-66), checked as PartsShort above.
  outpost.AddParts(-CommonLogic::PartsFor(_kind, level, StateOf(outpost).atHome));
  outpost.StartWaiting(_outpost, m_now, m_queue);
  ReportOutposts(region);
  return level;
}

std::expected<CommonLogic::ModuleCost, CommonLogic::CancelRefusal>
Universe::CancelBuild(std::uint32_t _outpost, CommonLogic::ModuleKind _kind, std::optional<std::int32_t> _site)
{
  if (_outpost >= m_outposts.size())
  {
    return std::unexpected(CommonLogic::CancelRefusal::NoSuchOutpost);
  }
  Outpost& outpost = m_outposts[_outpost];
  // A build under way has its one completion pending (IsConsistent), found by what it carries, before
  // the build leaves the queue and its site is freed (D392).
  const std::int32_t site = outpost.BuildSite(_kind, _site);
  const auto queued =
    std::ranges::find_if(outpost.Queue(), [&](const QueuedBuild& _build) { return _build.kind == _kind && _build.site == site; });
  std::optional<EventHandle> completion;
  if (queued != outpost.Queue().end() && queued->done.has_value())
  {
    const CommonLogic::SimTime done = *queued->done;
    static_cast<void>(m_queue.AllOf(
      [&](const Event& _event)
      {
        const std::optional<ModuleBuiltValue> built =
          _event.kind == EventKind::ModuleBuilt ? ModuleBuiltValue::Decode(_event.value) : std::nullopt;
        if (built.has_value() && _event.subject == _outpost && built->kind == _kind &&
            outpost.BuildSite(built->kind, built->site) == site && _event.time == done)
        {
          completion = _event.Handle();
          return false;
        }
        return true;
      }));
  }
  const std::optional<QueuedBuild> canceled = outpost.Cancel(_kind, _site);
  if (!canceled.has_value())
  {
    return std::unexpected(CommonLogic::CancelRefusal::NotQueued);
  }
  if (completion.has_value())
  {
    static_cast<void>(m_queue.Cancel(*completion));
  }
  const CommonLogic::ModuleCost refund = CommonLogic::CancelRefund(_kind, canceled->level, canceled->done.has_value());
  // Its parts come back as its goods do (D389; C-66).
  outpost.AddParts(
    CommonLogic::PartsRefund(CommonLogic::PartsFor(_kind, canceled->level, StateOf(outpost).atHome), canceled->done.has_value()));
  const CommonLogic::PlaceId region = RegionOf(outpost);
  if (const std::optional<std::uint32_t> materials = StoreOf(region, CommonLogic::Resource::Materials))
  {
    Refund(*materials, refund.materialsTenths);
  }
  if (const std::optional<std::uint32_t> propellant = StoreOf(region, CommonLogic::Resource::Propellant))
  {
    Refund(*propellant, refund.propellantTenths);
  }
  outpost.StartWaiting(_outpost, m_now, m_queue);
  ReportOutposts(region);
  return refund;
}

void Universe::GiveGround(std::uint32_t _outpost, std::int32_t _run)
{
  // Each home its own stream, so that two empires' homes stand on grounds of their own.
  m_outposts[_outpost].SetGround(Ground::Drawn(m_random.Forked(GROUND_STREAM + _outpost), m_now));
  // An Array that stands already, in a lifted save, starts with half a day's looks (C-60).
  m_outposts[_outpost].GroundOf()->RaiseArray(0, m_outposts[_outpost].Level(CommonLogic::ModuleKind::Array), m_now);
  static_cast<void>(m_queue.Schedule(m_now, m_now + CommonLogic::SimDuration::Minutes(CommonLogic::GROUND_STEP_MINUTES),
                                     EventKind::GroundStep, _outpost, 0));
  // The works that stand are each on a run, as the first expedition, or the lift, left them (C-59).
  // The outpost's own state: a lifted save gives the ground before the Shipyards are read.
  const CommonLogic::OutpostState state = m_outposts[_outpost].State();
  std::vector<std::int32_t> standing;
  for (const WorksPlacement& placed : m_outposts[_outpost].GroundOf()->Placements())
  {
    if (state.LevelAt(placed.site) >= 1)
    {
      standing.push_back(placed.site);
    }
  }
  for (const std::int32_t site : standing)
  {
    static_cast<void>(StartRun(_outpost, site, _run));
  }
}

CommonLogic::SimTime Universe::StartRun(std::uint32_t _outpost, std::int32_t _site, std::int32_t _run)
{
  Ground* const ground = m_outposts[_outpost].GroundOf();
  const CommonLogic::SimTime until = m_now + CommonLogic::SimDuration::Minutes(CommonLogic::RUN_MINUTES[static_cast<std::size_t>(_run)]);
  ground->SetRun(_site, _run, until);
  static_cast<void>(m_queue.Schedule(m_now, until, EventKind::RunEnds, _outpost, until.InMilliseconds()));
  return until;
}

std::expected<CommonLogic::SimTime, CommonLogic::BuildRefusal> Universe::SetRun(std::uint32_t _outpost, std::int32_t _site,
                                                                                std::int32_t _run)
{
  if (_outpost >= m_outposts.size())
  {
    return std::unexpected(CommonLogic::BuildRefusal::NoSuchOutpost);
  }
  if (const std::optional<CommonLogic::BuildRefusal> refusal = CommonLogic::RunRefusalFor(StateOf(m_outposts[_outpost]), _site, _run))
  {
    return std::unexpected(*refusal);
  }
  const CommonLogic::SimTime until = StartRun(_outpost, _site, _run);
  UpdateOutput(_outpost);
  ReportOutposts(RegionOf(m_outposts[_outpost]));
  return until;
}

std::expected<CommonLogic::SimTime, CommonLogic::BuildRefusal> Universe::Prospect(std::uint32_t _outpost, std::int32_t _field)
{
  if (_outpost >= m_outposts.size())
  {
    return std::unexpected(CommonLogic::BuildRefusal::NoSuchOutpost);
  }
  if (const std::optional<CommonLogic::BuildRefusal> refusal =
        CommonLogic::ProspectRefusalFor(StateOf(m_outposts[_outpost]), _field, m_now))
  {
    return std::unexpected(*refusal);
  }
  Ground* const ground = m_outposts[_outpost].GroundOf();
  const std::int32_t level = m_outposts[_outpost].Level(CommonLogic::ModuleKind::Array);
  if (ground == nullptr || !ground->SpendLook(level, m_now))
  {
    return std::unexpected(CommonLogic::BuildRefusal::NoLooks);
  }
  ground->Read(_field, level, m_now);
  ReportOutposts(RegionOf(m_outposts[_outpost]));
  return m_now;
}

bool Universe::SpendSkyLook(CommonLogic::PlaceId _region)
{
  for (std::uint32_t index = 0; index < m_outposts.size(); ++index)
  {
    Ground* const ground = m_outposts[index].GroundOf();
    if (ground != nullptr && RegionOf(m_outposts[index]) == _region)
    {
      if (!ground->SpendLook(m_outposts[index].Level(CommonLogic::ModuleKind::Array), m_now))
      {
        return false;
      }
      ReportOutposts(_region);
      return true;
    }
  }
  return true;
}

std::expected<CommonLogic::SimTime, CommonLogic::BuildRefusal> Universe::MoveWorks(std::uint32_t _outpost, std::int32_t _site,
                                                                                   std::int32_t _field)
{
  Ground* const ground = _outpost < m_outposts.size() ? m_outposts[_outpost].GroundOf() : nullptr;
  if (ground == nullptr)
  {
    return std::unexpected(_outpost < m_outposts.size() ? CommonLogic::BuildRefusal::NoWorksThere
                                                        : CommonLogic::BuildRefusal::NoSuchOutpost);
  }
  if (const std::optional<CommonLogic::BuildRefusal> refusal = CommonLogic::MoveRefusalFor(StateOf(m_outposts[_outpost]), _site, _field))
  {
    return std::unexpected(*refusal);
  }
  const CommonLogic::SimTime until = m_now + CommonLogic::SimDuration::Minutes(CommonLogic::WORKS_MOVE_MINUTES);
  ground->Move(_site, _field, until);
  static_cast<void>(m_queue.Schedule(m_now, until, EventKind::GroundMoveEnds, _outpost, until.InMilliseconds()));
  UpdateOutput(_outpost);
  ReportOutposts(RegionOf(m_outposts[_outpost]));
  return until;
}

std::expected<CommonLogic::SimTime, CommonLogic::BuildRefusal> Universe::MoveFoot(std::uint32_t _outpost, std::int32_t _field)
{
  Ground* const ground = _outpost < m_outposts.size() ? m_outposts[_outpost].GroundOf() : nullptr;
  if (ground == nullptr)
  {
    return std::unexpected(_outpost < m_outposts.size() ? CommonLogic::BuildRefusal::NoSuchField
                                                        : CommonLogic::BuildRefusal::NoSuchOutpost);
  }
  if (const std::optional<CommonLogic::BuildRefusal> refusal = CommonLogic::FootRefusalFor(StateOf(m_outposts[_outpost]), _field))
  {
    return std::unexpected(*refusal);
  }
  // The foot's move is paid as a build is, above the reserves (D45, D384).
  const CommonLogic::PlaceId region = RegionOf(m_outposts[_outpost]);
  const std::int64_t materials = std::int64_t{CommonLogic::FOOT_MOVE_MATERIALS} * CommonLogic::TENTHS_PER_UNIT;
  const std::int64_t propellant = std::int64_t{CommonLogic::FOOT_MOVE_PROPELLANT} * CommonLogic::TENTHS_PER_UNIT;
  const auto canPay = [&](CommonLogic::Resource _resource, std::int64_t _priceTenths)
  {
    const std::optional<std::uint32_t> store = StoreOf(region, _resource);
    return _priceTenths <= 0 || (store.has_value() && CanPayAboveReserve(*store, _priceTenths));
  };
  if (!canPay(CommonLogic::Resource::Materials, materials) || !canPay(CommonLogic::Resource::Propellant, propellant))
  {
    return std::unexpected(CommonLogic::BuildRefusal::GoodsShort);
  }
  Pay(StoreOf(region, CommonLogic::Resource::Materials).value_or(0), materials);
  Pay(StoreOf(region, CommonLogic::Resource::Propellant).value_or(0), propellant);
  const CommonLogic::SimTime until = m_now + CommonLogic::SimDuration::Minutes(CommonLogic::FOOT_MOVE_MINUTES);
  ground->MoveFoot(_field, until);
  static_cast<void>(m_queue.Schedule(m_now, until, EventKind::GroundMoveEnds, _outpost, until.InMilliseconds()));
  UpdateOutput(_outpost);
  ReportOutposts(region);
  return until;
}

void Universe::FireGroundStep(std::uint32_t _outpost)
{
  Ground* const ground = _outpost < m_outposts.size() ? m_outposts[_outpost].GroundOf() : nullptr;
  if (ground == nullptr)
  {
    return;
  }
  ground->Step(m_now);
  static_cast<void>(m_queue.Schedule(m_now, m_now + CommonLogic::SimDuration::Minutes(CommonLogic::GROUND_STEP_MINUTES),
                                     EventKind::GroundStep, _outpost, 0));
  // The works make what their fields hold now (C-59).
  UpdateOutput(_outpost);
}

void Universe::FireGroundMoveEnds(std::uint32_t _outpost)
{
  Ground* const ground = _outpost < m_outposts.size() ? m_outposts[_outpost].GroundOf() : nullptr;
  if (ground != nullptr && ground->EndMoves(m_now))
  {
    UpdateOutput(_outpost);
    ReportOutposts(RegionOf(m_outposts[_outpost]));
  }
}

void Universe::FireRunEnds(std::uint32_t _outpost)
{
  // A run set again before its end leaves its first end's event behind, and that one ends nothing.
  Ground* const ground = _outpost < m_outposts.size() ? m_outposts[_outpost].GroundOf() : nullptr;
  if (ground != nullptr && ground->EndRuns(m_now))
  {
    UpdateOutput(_outpost);
    ReportOutposts(RegionOf(m_outposts[_outpost]));
  }
}

std::optional<std::uint32_t> Universe::HomeOutpostOf(CommonLogic::EmpireId _empire) const
{
  for (std::size_t index = 0; index < m_outposts.size(); ++index)
  {
    const SettlementId settlement = m_outposts[index].SettlementOf();
    if (settlement.index < m_world.SettlementCount() && m_world.SettlementAt(settlement).empire == _empire &&
        m_world.SettlementAt(settlement).kind == CommonLogic::SettlementKind::Home)
    {
      return static_cast<std::uint32_t>(index);
    }
  }
  return std::nullopt;
}

std::int32_t Universe::LabLevelOf(CommonLogic::EmpireId _empire) const
{
  const std::optional<std::uint32_t> home = HomeOutpostOf(_empire);
  return home.has_value() ? m_outposts[*home].Level(CommonLogic::ModuleKind::Lab) : 0;
}

const Research* Universe::ResearchOf(CommonLogic::EmpireId _empire) const noexcept
{
  const auto found = std::ranges::find_if(m_research, [&](const Research& _research) { return _research.Empire() == _empire; });
  return found == m_research.end() ? nullptr : &*found;
}

Research* Universe::ResearchFor(CommonLogic::EmpireId _empire) noexcept
{
  const auto found = std::ranges::find_if(m_research, [&](const Research& _research) { return _research.Empire() == _empire; });
  return found == m_research.end() ? nullptr : &*found;
}

bool Universe::IsUnlocked(CommonLogic::EmpireId _empire, CommonLogic::ResearchItem _item) const noexcept
{
  const Research* const research = ResearchOf(_empire);
  return research != nullptr && research->IsResearched(_item);
}

bool Universe::IsModuleLevelUnlocked(CommonLogic::EmpireId _empire, CommonLogic::ModuleKind _kind, std::int32_t _level) const noexcept
{
  const std::optional<CommonLogic::ResearchItem> needed = CommonLogic::ResearchNeededFor(_kind, _level);
  return !needed.has_value() || IsUnlocked(_empire, *needed);
}

bool Universe::IsResearchDone(CommonLogic::EmpireId _empire) const noexcept
{
  const Research* const research = ResearchOf(_empire);
  return research != nullptr && research->IsTreeDone();
}

std::optional<CommonLogic::ResearchRefusal> Universe::ResearchRefusalFor(CommonLogic::EmpireId _empire,
                                                                         CommonLogic::ResearchItem _item) const
{
  const Research* const research = ResearchOf(_empire);
  const Research none(_empire);
  if (const std::optional<CommonLogic::ResearchRefusal> refusal =
        (research != nullptr ? *research : none).RefusalFor(_item, LabLevelOf(_empire)))
  {
    return refusal;
  }
  // A Lab stands, so the home outpost does.
  const CommonLogic::ModuleCost cost = CommonLogic::ResearchCost(_item);
  const CommonLogic::PlaceId region = RegionOf(m_outposts[HomeOutpostOf(_empire).value_or(0)]);
  const auto canPay = [&](CommonLogic::Resource _resource, std::int64_t _priceTenths)
  {
    const std::optional<std::uint32_t> store = StoreOf(region, _resource);
    return _priceTenths <= 0 || (store.has_value() && CanPayAboveReserve(*store, _priceTenths));
  };
  if (!canPay(CommonLogic::Resource::Materials, cost.materialsTenths) || !canPay(CommonLogic::Resource::Propellant, cost.propellantTenths))
  {
    return CommonLogic::ResearchRefusal::GoodsShort;
  }
  return std::nullopt;
}

std::expected<void, CommonLogic::ResearchRefusal> Universe::OrderResearch(CommonLogic::EmpireId _empire, CommonLogic::ResearchItem _item)
{
  if (const std::optional<CommonLogic::ResearchRefusal> refusal = ResearchRefusalFor(_empire, _item))
  {
    return std::unexpected(*refusal);
  }
  const CommonLogic::ModuleCost cost = CommonLogic::ResearchCost(_item);
  const CommonLogic::PlaceId region = RegionOf(m_outposts[HomeOutpostOf(_empire).value_or(0)]);
  Pay(StoreOf(region, CommonLogic::Resource::Materials).value_or(0), cost.materialsTenths);
  Pay(StoreOf(region, CommonLogic::Resource::Propellant).value_or(0), cost.propellantTenths);
  Research* research = ResearchFor(_empire);
  if (research == nullptr)
  {
    research = &m_research.emplace_back(_empire);
  }
  research->Enqueue(_item);
  research->StartNext(m_now, m_queue);
  ReportResearch(_empire);
  return {};
}

bool Universe::AddResearched(CommonLogic::EmpireId _empire, CommonLogic::ResearchItem _item)
{
  Research* const research = ResearchFor(_empire);
  Research fresh(_empire);
  if (!(research != nullptr ? *research : fresh).AddResearched(_item))
  {
    return false;
  }
  if (research == nullptr)
  {
    m_research.push_back(std::move(fresh));
  }
  // What is researched opens levels the seats judge from their reports (ADR-031).
  ReportOutposts(_empire);
  ReportResearch(_empire);
  return true;
}

std::expected<CommonLogic::ModuleCost, CommonLogic::ResearchCancelRefusal> Universe::CancelResearch(CommonLogic::EmpireId _empire,
                                                                                                    CommonLogic::ResearchItem _item)
{
  Research* const research = ResearchFor(_empire);
  if (research == nullptr)
  {
    return std::unexpected(CommonLogic::ResearchCancelRefusal::NotQueued);
  }
  if (const std::optional<CommonLogic::ResearchCancelRefusal> refusal = research->CancelRefusalFor(_item))
  {
    return std::unexpected(*refusal);
  }
  const QueuedResearch canceled = research->Cancel(_item);
  if (canceled.done.has_value())
  {
    CancelResearchDone(_empire, _item, *canceled.done);
  }
  const CommonLogic::ModuleCost refund = CommonLogic::ResearchRefund(_item, canceled.done.has_value());
  if (const std::optional<std::uint32_t> home = HomeOutpostOf(_empire))
  {
    const CommonLogic::PlaceId region = RegionOf(m_outposts[*home]);
    if (const std::optional<std::uint32_t> materials = StoreOf(region, CommonLogic::Resource::Materials))
    {
      Refund(*materials, refund.materialsTenths);
    }
    if (const std::optional<std::uint32_t> propellant = StoreOf(region, CommonLogic::Resource::Propellant))
    {
      Refund(*propellant, refund.propellantTenths);
    }
  }
  research->StartNext(m_now, m_queue);
  ReportResearch(_empire);
  return refund;
}

void Universe::CancelResearchDone(CommonLogic::EmpireId _empire, CommonLogic::ResearchItem _item, CommonLogic::SimTime _done)
{
  // The item under way has its one completion pending (IsConsistent), found by what it carries.
  std::optional<EventHandle> completion;
  static_cast<void>(m_queue.AllOf(
    [&](const Event& _event)
    {
      if (_event.kind == EventKind::ResearchDone && _event.subject == _empire.index && _event.value == static_cast<std::int64_t>(_item) &&
          _event.time == _done)
      {
        completion = _event.Handle();
        return false;
      }
      return true;
    }));
  if (completion.has_value())
  {
    static_cast<void>(m_queue.Cancel(*completion));
  }
}

bool Universe::HastenResearch(CommonLogic::EmpireId _empire, CommonLogic::SimDuration _by)
{
  // No Lab, no research (D106), and nothing under way, nothing to hasten: the hours are lost.
  Research* const research = ResearchFor(_empire);
  if (LabLevelOf(_empire) < 1 || research == nullptr || research->Queue().empty() || !research->Queue().front().done.has_value() ||
      _by <= CommonLogic::SimDuration{})
  {
    return false;
  }
  const QueuedResearch underWay = research->Queue().front();
  CancelResearchDone(_empire, underWay.item, underWay.done.value_or(m_now));
  const bool hastened = research->Hasten(_by, m_now, m_queue);
  ReportResearch(_empire);
  return hastened;
}

void Universe::FireResearchDone(CommonLogic::EmpireId _empire, CommonLogic::ResearchItem _item)
{
  Research* const research = ResearchFor(_empire);
  if (research == nullptr || !research->Finish(_item, m_now))
  {
    return;
  }
  research->StartNext(m_now, m_queue);
  // What is researched opens levels the seats judge from their reports (ADR-031).
  ReportOutposts(_empire);
  ReportResearch(_empire);
  m_discoverySites.FoundAtHome(*this, _empire, CommonLogic::DiscoveryRecord::Minute);
}

void Universe::FireModuleBuilt(std::uint32_t _outpost, const ModuleBuiltValue& _built)
{
  const CommonLogic::ModuleKind kind = _built.kind;
  if (_outpost >= m_outposts.size() || !m_outposts[_outpost].Finish(kind, _built.site, m_now))
  {
    return;
  }
  switch (kind)
  {
  case CommonLogic::ModuleKind::Mine:
  case CommonLogic::ModuleKind::IceWorks:
  {
    // A works just built starts on the half-day run (C-59).
    const std::int32_t site = m_outposts[_outpost].BuildSite(kind, _built.site);
    const Ground* const ground = m_outposts[_outpost].GroundOf();
    const WorksPlacement* const placed = ground != nullptr ? ground->PlacementAt(site) : nullptr;
    if (placed != nullptr && placed->run == CommonLogic::NO_RUN)
    {
      static_cast<void>(StartRun(_outpost, site, CommonLogic::FIRST_RUN));
    }
    UpdateOutput(_outpost);
    break;
  }
  case CommonLogic::ModuleKind::Depot:
    UpdateStores(RegionOf(m_outposts[_outpost]));
    break;
  case CommonLogic::ModuleKind::Defenses:
    UpdateDugIn(_outpost); // its guard's dug-in points (SA.3, ADR-032)
    if (const Settlement& built = m_world.SettlementAt(m_outposts[_outpost].SettlementOf());
        built.kind == CommonLogic::SettlementKind::Home)
    {
      m_discoverySites.FoundAtHome(*this, built.empire, CommonLogic::DiscoveryRecord::Drill);
    }
    break;
  // Command's sites, staff, slots and crews, Habitat's staff and the tiers the Lab opens (SA.2,
  // ADR-031) are read from the levels as they stand, and so are the Shipyard's ships and the Dock's
  // berths (SA.3). What the Array gives comes with the later tasks of stage A (ADR-029).
  case CommonLogic::ModuleKind::Array:
    // The home's Array earns looks from its new level, and a new one starts with half a day's (C-60).
    if (Ground* const ground = m_outposts[_outpost].GroundOf(); ground != nullptr)
    {
      const std::int32_t level = m_outposts[_outpost].Level(kind);
      ground->RaiseArray(level - 1, level, m_now);
    }
    break;
  case CommonLogic::ModuleKind::Command:
  case CommonLogic::ModuleKind::Habitat:
  case CommonLogic::ModuleKind::Lab:
  case CommonLogic::ModuleKind::Shipyard:
  case CommonLogic::ModuleKind::Dock:
    break;
  }
  m_outposts[_outpost].StartWaiting(_outpost, m_now, m_queue);
  ReportOutposts(RegionOf(m_outposts[_outpost]));
  // A colony's governor that has finished its project asks for a new one (D114, SB.6), and at Command 2
  // asks to found on its group's second body (D245).
  if (Governor* governor = GovernorFor(RegionOf(m_outposts[_outpost])); governor != nullptr)
  {
    governor->AskForANewProject(*this, kind, m_outposts[_outpost].Level(kind));
    governor->AskToFound(*this, kind, m_outposts[_outpost].Level(kind));
  }
}

CommonLogic::OutpostReport Universe::OutpostReportOf(std::uint32_t _outpost) const
{
  CommonLogic::OutpostReport report;
  if (_outpost >= m_outposts.size())
  {
    return report;
  }
  const Outpost& outpost = m_outposts[_outpost];
  report.outpost = _outpost;
  report.body = m_world.SettlementAt(outpost.SettlementOf()).body;
  report.region = RegionOf(outpost);
  report.asOf = m_now;
  report.state = StateOf(outpost);

  // When each build finishes if nothing more is added: those under way when their crews finish
  // them, and those that wait, in order, on the crew that falls idle first.
  std::vector<CommonLogic::SimTime> crews;
  for (const QueuedBuild& build : outpost.Queue())
  {
    if (build.done.has_value())
    {
      crews.push_back(*build.done);
    }
  }
  while (static_cast<std::int32_t>(crews.size()) < outpost.Crews())
  {
    crews.push_back(m_now);
  }
  for (const QueuedBuild& build : outpost.Queue())
  {
    // A works beyond the first of its kind is named by its site (D392).
    const std::int32_t extraSite = build.site != outpost.BuildSite(build.kind, std::nullopt) ? build.site : CommonLogic::NO_SITE;
    CommonLogic::QueuedBuildReport entry{build.kind, build.level, build.done, build.done.value_or(m_now), {}, extraSite};
    if (!build.done.has_value() && !crews.empty())
    {
      const auto idle = std::ranges::min_element(crews);
      *idle = *idle + CommonLogic::BuildDuration(build.kind, build.level);
      entry.finishes = *idle;
    }
    entry.refund = CommonLogic::CancelRefund(build.kind, build.level, build.done.has_value());
    report.queue.push_back(entry);
  }

  // The Shipyard's queue, with when each ship is done if nothing more is ordered: one at a time, in
  // order (SA.3).
  CommonLogic::SimTime shipyardFree = m_now;
  for (const ShipOrder& order : m_shipyards.at(_outpost).queue)
  {
    CommonLogic::QueuedShipReport entry;
    entry.kind = order.kind;
    entry.parts = order.parts;
    if (order.completion.has_value())
    {
      // A handle carries the time its event fires: the ship under way is done then.
      entry.done = order.completion->time;
      shipyardFree = order.completion->time;
    }
    if (!entry.done.has_value())
    {
      shipyardFree = shipyardFree + ShipOrderDuration(order);
    }
    entry.finishes = entry.done.value_or(shipyardFree);
    entry.refund = ShipOrderRefund(order);
    report.ships.push_back(entry);
  }
  // The ships whose berths it holds, docked, flying or founding, and its buoys on watch.
  for (std::uint32_t index = 0; index < m_ships.size(); ++index)
  {
    const Ship& ship = m_ships[index];
    if (ship.outpost != _outpost || ship.kind == CommonLogic::ShipKind::Trader || IsShipLost(index))
    {
      continue;
    }
    CommonLogic::ShipReport entry;
    entry.ship = index;
    entry.kind = ship.kind;
    entry.errand = ship.errand;
    const std::optional<CommonLogic::Flight>& flight = ship.force.has_value() ? m_world.ForceAt(*ship.force).flight : ship.flight;
    entry.body = ship.force.has_value() ? m_world.ForceAt(*ship.force).body : ship.body;
    const auto haul = std::ranges::find(m_hauls, index, &GameLogic::Haul::ship);
    if (ship.state == ShipState::Hauling && haul != m_hauls.end())
    {
      // A freighter hauling flies with its cargo: where it is going, and when it lands, are its convoys' (SB.4).
      const Convoy& convoy = m_convoys[haul->firstConvoy];
      entry.status = CommonLogic::ShipStatus::Flying;
      entry.body = convoy.from;
      entry.to = convoy.Destination();
      entry.ends = convoy.arrival;
      entry.departs = convoy.departure;
    }
    else if (flight.has_value())
    {
      entry.status = CommonLogic::ShipStatus::Flying;
      entry.body = flight->from;
      entry.to = flight->to;
      entry.ends = flight->arrival;
      entry.departs = flight->departure;
    }
    else if (ship.state == ShipState::Founding)
    {
      entry.status = CommonLogic::ShipStatus::Founding;
      entry.ends = ship.foundingDone;
    }
    else if (ship.state == ShipState::Inspecting)
    {
      entry.status = CommonLogic::ShipStatus::Inspecting;
      entry.ends = m_discoverySites.EndsFor(index);
    }
    else if (ship.state == ShipState::Watching)
    {
      entry.status = CommonLogic::ShipStatus::Watching;
      entry.ends = ship.foundingDone;
    }
    report.fleet.push_back(entry);
  }

  for (const CommonLogic::Resource resource : {CommonLogic::Resource::Materials, CommonLogic::Resource::Propellant})
  {
    if (const std::optional<std::uint32_t> store = StoreOf(report.region, resource))
    {
      report.stores.push_back({resource, PoolAmountTenths(*store), PoolLimitTenths(*store), PoolReserveTenths(*store),
                               m_pools[*store].pool.RatePerDayTenths(), StoreIsFull(report.region, resource)});
    }
  }
  return report;
}

CommonLogic::ResearchReport Universe::ResearchReportOf(CommonLogic::EmpireId _empire) const
{
  CommonLogic::ResearchReport report;
  report.empire = _empire;
  report.outpost = HomeOutpostOf(_empire).value_or(0);
  report.asOf = m_now;
  const Research* const research = ResearchOf(_empire);
  if (research == nullptr)
  {
    return report;
  }
  report.researched = research->Researched();
  // One item at a time, in order: each that waits finishes its time after the one before it.
  CommonLogic::SimTime labFree = m_now;
  for (const QueuedResearch& queued : research->Queue())
  {
    CommonLogic::QueuedResearchReport entry;
    entry.item = queued.item;
    entry.done = queued.done;
    labFree = queued.done.value_or(labFree + CommonLogic::ResearchDuration(queued.item));
    entry.finishes = labFree;
    entry.refund = CommonLogic::ResearchRefund(queued.item, queued.done.has_value());
    report.queue.push_back(entry);
  }
  return report;
}

void Universe::ReportResearch(CommonLogic::EmpireId _empire)
{
  if (const std::optional<std::uint32_t> home = HomeOutpostOf(_empire))
  {
    m_world.Broadcast(RegionOf(m_outposts[*home]), ResearchReportOf(_empire), m_now, m_delayScaleHundredths, m_queue);
  }
}

void Universe::ReportOutposts(CommonLogic::PlaceId _region)
{
  for (std::uint32_t index = 0; index < m_outposts.size(); ++index)
  {
    if (RegionOf(m_outposts[index]) == _region)
    {
      m_world.Broadcast(_region, OutpostReportOf(index), m_now, m_delayScaleHundredths, m_queue);
    }
  }
}

// ── Ships and founding (SA.3, ADR-032) ─────────────────────────────────────────────────────────────

bool Universe::IsShipUnlocked(CommonLogic::EmpireId _empire, CommonLogic::ShipKind _kind) const noexcept
{
  const std::optional<CommonLogic::ResearchItem> needed = CommonLogic::ResearchNeededFor(_kind);
  return !needed.has_value() || IsUnlocked(_empire, *needed);
}

std::int32_t Universe::BerthsOf(std::uint32_t _outpost) const
{
  const Outpost& outpost = m_outposts.at(_outpost);
  return CommonLogic::Berths(outpost.Level(CommonLogic::ModuleKind::Command), outpost.Level(CommonLogic::ModuleKind::Dock));
}

std::int32_t Universe::BerthsUsed(std::uint32_t _outpost) const
{
  // A batch of parts takes a slot of the queue and no berth (C-66).
  auto used = static_cast<std::size_t>(
    std::ranges::count_if(m_shipyards.at(_outpost).queue, [](const ShipOrder& _order) { return !_order.IsBatch(); }));
  for (std::uint32_t index = 0; index < m_ships.size(); ++index)
  {
    const Ship& ship = m_ships[index];
    if (ship.outpost == _outpost && ship.kind != CommonLogic::ShipKind::Trader && ship.state != ShipState::Watching && !IsShipLost(index))
    {
      ++used;
    }
  }
  return static_cast<std::int32_t>(used);
}

std::optional<CommonLogic::ShipRefusal> Universe::ShipRefusalAt(std::uint32_t _outpost, CommonLogic::ShipKind _kind) const
{
  using CommonLogic::ShipRefusal;
  if (_outpost >= m_outposts.size())
  {
    return ShipRefusal::NoSuchOutpost;
  }
  // The rules both halves share (ADR-034): the client asks them of the outpost's report.
  if (const std::optional<ShipRefusal> refusal = CommonLogic::ShipRefusalFor(StateOf(m_outposts[_outpost]), _kind))
  {
    return refusal;
  }
  if (!CanPayAboveReserves(RegionOf(m_outposts[_outpost]), CommonLogic::ShipCost(_kind)))
  {
    return ShipRefusal::GoodsShort;
  }
  return std::nullopt;
}

std::expected<std::size_t, CommonLogic::ShipRefusal> Universe::OrderShip(std::uint32_t _outpost, CommonLogic::ShipKind _kind)
{
  if (const std::optional<CommonLogic::ShipRefusal> refusal = ShipRefusalAt(_outpost, _kind))
  {
    return std::unexpected(*refusal);
  }
  Exchange(RegionOf(m_outposts[_outpost]), CommonLogic::ShipCost(_kind), {});
  std::vector<ShipOrder>& queue = m_shipyards[_outpost].queue;
  queue.push_back(ShipOrder{_kind, std::nullopt});
  StartShip(_outpost);
  ReportOutposts(RegionOf(m_outposts[_outpost])); // the Shipyard changed (ADR-034)
  return queue.size() - 1;
}

std::optional<CommonLogic::ShipRefusal> Universe::PartsRefusalAt(std::uint32_t _outpost) const
{
  using CommonLogic::ShipRefusal;
  if (_outpost >= m_outposts.size())
  {
    return ShipRefusal::NoSuchOutpost;
  }
  const CommonLogic::OutpostState state = StateOf(m_outposts[_outpost]);
  if (const std::optional<ShipRefusal> refusal = CommonLogic::PartsRefusalFor(state))
  {
    return refusal;
  }
  const std::int32_t parts = CommonLogic::PartsBatchSize(state.Level(CommonLogic::ModuleKind::Shipyard));
  if (!CanPayAboveReserves(RegionOf(m_outposts[_outpost]), CommonLogic::PartsBatchCost(parts)))
  {
    return ShipRefusal::GoodsShort;
  }
  return std::nullopt;
}

std::expected<std::size_t, CommonLogic::ShipRefusal> Universe::OrderParts(std::uint32_t _outpost)
{
  if (const std::optional<CommonLogic::ShipRefusal> refusal = PartsRefusalAt(_outpost))
  {
    return std::unexpected(*refusal);
  }
  const std::int32_t parts = CommonLogic::PartsBatchSize(m_outposts[_outpost].Level(CommonLogic::ModuleKind::Shipyard));
  Exchange(RegionOf(m_outposts[_outpost]), CommonLogic::PartsBatchCost(parts), {});
  std::vector<ShipOrder>& queue = m_shipyards[_outpost].queue;
  queue.push_back(ShipOrder{CommonLogic::ShipKind::Survey, std::nullopt, parts});
  StartShip(_outpost);
  ReportOutposts(RegionOf(m_outposts[_outpost])); // the Shipyard changed (ADR-034)
  return queue.size() - 1;
}

CommonLogic::SimDuration Universe::ShipOrderDuration(const ShipOrder& _order) noexcept
{
  return _order.IsBatch() ? CommonLogic::PartsBatchDuration() : CommonLogic::ShipBuildDuration(_order.kind);
}

CommonLogic::ModuleCost Universe::ShipOrderRefund(const ShipOrder& _order) noexcept
{
  return _order.IsBatch() ? CommonLogic::PartsBatchCancelRefund(_order.parts, _order.completion.has_value())
                          : CommonLogic::ShipCancelRefund(_order.kind, _order.completion.has_value());
}

std::int64_t Universe::ShipBuiltValue(const ShipOrder& _order) noexcept
{
  // A batch's completion carries its parts, negated, where a ship's carries its kind (C-66).
  return _order.IsBatch() ? -std::int64_t{_order.parts} : static_cast<std::int64_t>(_order.kind);
}

std::expected<CommonLogic::ModuleCost, CommonLogic::ShipCancelRefusal> Universe::CancelShip(std::uint32_t _outpost, std::size_t _place)
{
  if (_outpost >= m_outposts.size())
  {
    return std::unexpected(CommonLogic::ShipCancelRefusal::NoSuchOutpost);
  }
  std::vector<ShipOrder>& queue = m_shipyards[_outpost].queue;
  if (_place >= queue.size())
  {
    return std::unexpected(CommonLogic::ShipCancelRefusal::NoSuchOrder);
  }
  const ShipOrder order = queue[_place];
  if (order.completion.has_value())
  {
    static_cast<void>(m_queue.Cancel(*order.completion));
  }
  queue.erase(queue.begin() + static_cast<std::ptrdiff_t>(_place));
  const CommonLogic::ModuleCost refund = ShipOrderRefund(order);
  Exchange(RegionOf(m_outposts[_outpost]), {}, refund);
  StartShip(_outpost);
  ReportOutposts(RegionOf(m_outposts[_outpost]));
  return refund;
}

std::span<const ShipOrder> Universe::ShipQueue(std::uint32_t _outpost) const
{
  return m_shipyards.at(_outpost).queue;
}

bool Universe::IsShipLost(std::uint32_t _ship) const
{
  const Ship& ship = m_ships.at(_ship);
  return ship.state == ShipState::Gone || (ship.force.has_value() && m_world.ForceAt(*ship.force).strengthPoints <= 0);
}

CommonLogic::Vec2 Universe::ShipPositionAt(std::uint32_t _ship, CommonLogic::SimTime _time) const
{
  const Ship& ship = m_ships.at(_ship);
  if (ship.force.has_value())
  {
    return m_world.ForcePositionAt(*ship.force, _time.InSeconds());
  }
  return CommonLogic::ForcePositionAt(System(), ship.body, ship.flight, _time.InSeconds());
}

std::optional<CommonLogic::SendRefusal> Universe::SendRefusalAt(std::uint32_t _ship, CommonLogic::BodyId _to,
                                                                CommonLogic::ShipErrand _errand, std::int32_t _thrustMilliG) const
{
  using CommonLogic::SendRefusal;
  using CommonLogic::ShipErrand;
  using CommonLogic::ShipKind;
  if (_ship >= m_ships.size() || m_ships[_ship].kind == ShipKind::Trader || IsShipLost(_ship))
  {
    return SendRefusal::NoSuchShip;
  }
  const Ship& ship = m_ships[_ship];
  const std::optional<CommonLogic::BodyId> here =
    ship.force.has_value() ? m_world.DockedAt(*ship.force, m_now)
                           : (ship.state == ShipState::Docked ? std::optional<CommonLogic::BodyId>{ship.body} : std::nullopt);
  const bool destroyed =
    std::ranges::any_of(m_surveys, [_ship](const SurveyRecord& _record)
                        { return _record.ship == _ship && _record.report.guardPoints.has_value() && !_record.heard.has_value(); });
  if (!here.has_value() || destroyed)
  {
    return SendRefusal::NotDocked;
  }
  if (_to.index >= System().BodyCount())
  {
    return SendRefusal::NoSuchBody;
  }
  if (_errand == ShipErrand::Inspect)
  {
    // An inspection is a survey ship's, of the site at the body it is docked at; it flies nowhere, and
    // is paid from above the reserve as a flight is.
    if (ship.kind != ShipKind::Survey)
    {
      return SendRefusal::WrongKind;
    }
    if (const std::optional<SendRefusal> refusal = m_discoverySites.RefusalFor(*this, ship.empire, *here, _to))
    {
      return refusal;
    }
    return CanPayAboveReserves(RegionOf(m_outposts[ship.outpost]), {0, CommonLogic::INSPECTION_PROPELLANT_TENTHS})
             ? std::nullopt
             : std::optional<SendRefusal>{SendRefusal::GoodsShort};
  }
  if (*here == _to)
  {
    // A settler whose founding was prevented there is told again where it is docked (D447).
    if (_errand != ShipErrand::Found || !FoundsWhereDocked(_ship, _to))
    {
      return SendRefusal::AlreadyThere;
    }
    return m_world.HostilesAt(_to, ship.empire, m_now).empty() ? std::nullopt : std::optional<SendRefusal>{SendRefusal::HostilesThere};
  }
  const bool rightKind = _errand == ShipErrand::Move || _errand == ShipErrand::Govern ||
                         (_errand == ShipErrand::Survey && CommonLogic::Surveys(ship.kind)) ||
                         (_errand == ShipErrand::Found && ship.kind == ShipKind::Settler);
  if (!rightKind)
  {
    return SendRefusal::WrongKind;
  }
  if (_errand == ShipErrand::Govern)
  {
    // A new governor sails from home, in any ship of the home base docked there (D113, D157), to the
    // body where a colony of its empire is governed.
    const std::optional<std::uint32_t> home = HomeOutpostOf(ship.empire);
    if (!home.has_value() || ship.outpost != *home || *here != m_world.SettlementAt(m_outposts[*home].SettlementOf()).body)
    {
      return SendRefusal::NotFromHome;
    }
    const std::optional<SettlementId> settled = m_world.SettlementAtBody(_to);
    if (!settled.has_value())
    {
      return SendRefusal::NotAColony;
    }
    const Settlement& settlement = m_world.SettlementAt(*settled);
    const Colony* colony = ColonyOf(settlement.region);
    if (colony == nullptr || settlement.empire != ship.empire || m_outposts[colony->outpost].SettlementOf() != *settled)
    {
      return SendRefusal::NotAColony;
    }
  }
  const Outpost& base = m_outposts[ship.outpost];
  if (_errand == ShipErrand::Found)
  {
    // A settlement outside the home bound group needs the Governor's charter, researched (D90).
    if (FoundsAColony(ship, _to) && !IsUnlocked(ship.empire, CommonLogic::ResearchItem::GovernorsCharter))
    {
      return SendRefusal::OutsideHomeGroup;
    }
    if (m_world.SettlementAtBody(_to).has_value())
    {
      return SendRefusal::Settled;
    }
  }
  if (_errand == ShipErrand::Survey)
  {
    // A survey finds what its empire does not know: not a body with a settlement of its own, nor one
    // it has surveyed already (D233). Who is where raiders fly from changes, so a drone or a buoy may
    // look there again (D432).
    const std::optional<SettlementId> settled = m_world.SettlementAtBody(_to);
    if (settled.has_value() && m_world.SettlementAt(*settled).empire == ship.empire)
    {
      return SendRefusal::Settled;
    }
    const bool surveyed = std::ranges::any_of(m_surveys, [&](const SurveyRecord& _record)
                                              { return _record.report.body == _to && m_ships[_record.ship].empire == ship.empire; });
    const std::vector<CommonLogic::BodyId> raiders = m_world.LoneBodies();
    if (surveyed && !(CommonLogic::SurveysAgain(ship.kind) && std::ranges::find(raiders, _to) != raiders.end()))
    {
      return SendRefusal::Surveyed;
    }
  }
  // A thrust other than its kind's own needs its drive (D425).
  if (const std::optional<CommonLogic::ResearchItem> drive = CommonLogic::DriveNeededFor(ship.kind, _thrustMilliG);
      drive.has_value() && !IsUnlocked(ship.empire, *drive))
  {
    return SendRefusal::DriveNeeded;
  }
  const std::optional<CommonLogic::Flight> flight =
    CommonLogic::IsSendThrust(_thrustMilliG)
      ? CommonLogic::PlanFlight(System(), *here, _to, m_now, {CommonLogic::SendThrustMilliG(ship.kind, _thrustMilliG), std::nullopt})
      : std::nullopt;
  if (!flight.has_value())
  {
    return SendRefusal::NoFlight;
  }
  if (!CanPayAboveReserves(RegionOf(base), SendChargeTenths(_ship, *flight, _to, _errand)))
  {
    return SendRefusal::GoodsShort;
  }
  return std::nullopt;
}

bool Universe::FoundsAColony(const Ship& _ship, CommonLogic::BodyId _to) const
{
  return _ship.kind == CommonLogic::ShipKind::Settler && _ship.outpost < m_outposts.size() &&
         !System().SameGroup(m_world.SettlementAt(m_outposts[_ship.outpost].SettlementOf()).body, _to);
}

CommonLogic::ModuleCost Universe::SendChargeTenths(std::uint32_t _ship, const CommonLogic::Flight& _flight, CommonLogic::BodyId _to,
                                                   CommonLogic::ShipErrand _errand) const
{
  const Ship& ship = m_ships[_ship];
  CommonLogic::ModuleCost charge{0, ShipFlightChargeTenths(ship, _flight)};
  // The colony's cargo is loaded once, when the settler is first sent under the charter (D146).
  const bool loaded = std::ranges::any_of(m_charters, [_ship](const Charter& _charter) { return _charter.ship == _ship; });
  if (_errand == CommonLogic::ShipErrand::Found && FoundsAColony(ship, _to) && !loaded)
  {
    charge.materialsTenths += CommonLogic::COLONY_CARGO_MATERIALS * CommonLogic::TENTHS_PER_UNIT;
    charge.propellantTenths += CommonLogic::COLONY_CARGO_PROPELLANT * CommonLogic::TENTHS_PER_UNIT;
  }
  return charge;
}

std::expected<CommonLogic::SimTime, CommonLogic::SendRefusal> Universe::SendShip(std::uint32_t _ship, CommonLogic::BodyId _to,
                                                                                 CommonLogic::ShipErrand _errand,
                                                                                 CommonLogic::Temperament _temperament,
                                                                                 std::int32_t _thrustMilliG)
{
  if (const std::optional<CommonLogic::SendRefusal> refusal = SendRefusalAt(_ship, _to, _errand, _thrustMilliG))
  {
    return std::unexpected(*refusal);
  }
  if (_errand == CommonLogic::ShipErrand::Inspect)
  {
    return m_discoverySites.Begin(*this, _ship);
  }
  const Ship& ship = m_ships[_ship];
  if (ship.body == _to && _errand == CommonLogic::ShipErrand::Found)
  {
    // Founded where it is docked: the governor aboard is of the temperament now chosen (D156, D447).
    if (const auto charter = std::ranges::find(m_charters, _ship, &Charter::ship); charter != m_charters.end())
    {
      charter->temperament = _temperament;
    }
    const CommonLogic::SimTime done = BeginFounding(_ship);
    ReportOutposts(RegionOf(m_outposts[ship.outpost]));
    return done;
  }
  const CommonLogic::FlightProfile profile{CommonLogic::SendThrustMilliG(ship.kind, _thrustMilliG), std::nullopt};
  const CommonLogic::BodyId here = ship.force.has_value() ? m_world.DockedAt(*ship.force, m_now).value_or(ship.body) : ship.body;
  const std::optional<CommonLogic::Flight> flight = CommonLogic::PlanFlight(System(), here, _to, m_now, profile);
  if (!flight.has_value())
  {
    return std::unexpected(CommonLogic::SendRefusal::NoFlight);
  }
  Exchange(RegionOf(m_outposts[ship.outpost]), SendChargeTenths(_ship, *flight, _to, _errand), {});
  if (_errand == CommonLogic::ShipErrand::Found && FoundsAColony(ship, _to))
  {
    // The governor sails with the settler, of the temperament chosen when it is sent (D156).
    const auto charter = std::ranges::find(m_charters, _ship, &Charter::ship);
    if (charter == m_charters.end())
    {
      m_charters.push_back({_ship, _temperament});
    }
    else
    {
      charter->temperament = _temperament;
    }
  }
  if (_errand == CommonLogic::ShipErrand::Govern)
  {
    // The new governor sails with the ship, of the temperament chosen when it is sent (D156).
    const auto passage = std::ranges::find(m_passages, _ship, &Passage::ship);
    if (passage == m_passages.end())
    {
      m_passages.push_back({_ship, _temperament, _to});
    }
    else
    {
      *passage = {_ship, _temperament, _to};
    }
  }
  const std::uint32_t base = ship.outpost;
  if (ship.force.has_value())
  {
    // A guard ship flies, meets and fights as the force it is. One sent from where a strike flown
    // together left it has left that strike.
    for (Operation& operation : m_operations)
    {
      operation.Release(*this, *ship.force);
    }
    static_cast<void>(m_world.Dispatch(*ship.force, _to, profile, m_now, m_delayScaleHundredths, m_queue));
    const CommonLogic::SimTime arrival = m_world.ForceAt(*ship.force).flight.value_or(*flight).arrival;
    ReportOutposts(RegionOf(m_outposts[base])); // a ship of the base left (ADR-034)
    return arrival;
  }
  Fly(_ship, *flight, _errand);
  ReportOutposts(RegionOf(m_outposts[base]));
  return flight->arrival;
}

std::optional<std::uint32_t> Universe::DispatchTrader(std::uint32_t _outpost, CommonLogic::BodyId _from, const TraderGoods& _goods)
{
  if (_outpost >= m_outposts.size() || _from.index >= System().BodyCount() || _goods.brings.materialsTenths < 0 ||
      _goods.brings.propellantTenths < 0 || _goods.takes.materialsTenths < 0 || _goods.takes.propellantTenths < 0)
  {
    return std::nullopt;
  }
  const Settlement& settlement = m_world.SettlementAt(m_outposts[_outpost].SettlementOf());
  if (_from == settlement.body)
  {
    return std::nullopt;
  }
  const std::optional<CommonLogic::Flight> flight =
    CommonLogic::PlanFlight(System(), _from, settlement.body, m_now, {CommonLogic::TRADER_SHIP_THRUST_MILLI_G, std::nullopt});
  if (!flight.has_value())
  {
    return std::nullopt;
  }
  Ship trader;
  trader.kind = CommonLogic::ShipKind::Trader;
  trader.empire = settlement.empire;
  trader.outpost = _outpost;
  trader.body = _from;
  trader.origin = _from;
  trader.goods = _goods;
  const CommonLogic::ForceId force = TraderForceAt(_from);
  trader.force = force;
  const auto index = static_cast<std::uint32_t>(m_ships.size());
  m_ships.push_back(trader);
  Fly(index, *flight, CommonLogic::ShipErrand::Trade);

  // The ship is seen (D140, ADR-037): a force of the trader empire flies its legs, the same flight
  // planned from the same place at the same moment, so the sensors see it by the rules every contact
  // is seen by. The region it calls at names it at once, so no governor counts it as a threat.
  static_cast<void>(m_world.Dispatch(force, settlement.body, {CommonLogic::TRADER_SHIP_THRUST_MILLI_G, std::nullopt}, m_now,
                                     m_delayScaleHundredths, m_queue));
  m_world.Announce(settlement.region, {force, CommonLogic::TRADER_EMPIRE, m_world.ForceAt(force).strengthPoints, m_now}, m_now,
                   m_delayScaleHundredths, m_queue);
  return index;
}

CommonLogic::ForceId Universe::TraderForceAt(CommonLogic::BodyId _body)
{
  // A trader's ship that has gone home waits there, and is the one called again: the map shows one
  // trader at its port, not one for every call.
  for (const Ship& ship : m_ships)
  {
    if (ship.kind != CommonLogic::ShipKind::Trader || !ship.force.has_value())
    {
      continue;
    }
    const CommonLogic::ForceId force = *ship.force;
    if (m_world.DockedAt(force, m_now) != _body)
    {
      continue;
    }
    const bool calling =
      std::ranges::any_of(m_ships, [&](const Ship& _other) { return _other.force == force && _other.state != ShipState::Gone; });
    if (!calling)
    {
      return force;
    }
  }
  return m_world.AddForce(CommonLogic::TRADER_EMPIRE, CommonLogic::TRADER_SHIP_STRENGTH_POINTS, _body);
}

bool Universe::CanPayAboveReserves(CommonLogic::PlaceId _region, const CommonLogic::ModuleCost& _cost) const
{
  const auto canPay = [&](CommonLogic::Resource _resource, std::int64_t _priceTenths)
  {
    const std::optional<std::uint32_t> store = StoreOf(_region, _resource);
    return _priceTenths <= 0 || (store.has_value() && CanPayAboveReserve(*store, _priceTenths));
  };
  return canPay(CommonLogic::Resource::Materials, _cost.materialsTenths) &&
         canPay(CommonLogic::Resource::Propellant, _cost.propellantTenths);
}

void Universe::Exchange(CommonLogic::PlaceId _region, const CommonLogic::ModuleCost& _cost, const CommonLogic::ModuleCost& _gain)
{
  for (const auto& [resource, cost, gain] : {std::tuple{CommonLogic::Resource::Materials, _cost.materialsTenths, _gain.materialsTenths},
                                             std::tuple{CommonLogic::Resource::Propellant, _cost.propellantTenths, _gain.propellantTenths}})
  {
    if (const std::optional<std::uint32_t> store = StoreOf(_region, resource))
    {
      Pay(*store, cost);
      if (gain > 0)
      {
        Deliver(*store, gain);
      }
    }
  }
}

void Universe::ReportOutposts(CommonLogic::EmpireId _empire)
{
  std::vector<CommonLogic::PlaceId> regions;
  for (const Outpost& outpost : m_outposts)
  {
    const SettlementId settlement = outpost.SettlementOf();
    const CommonLogic::PlaceId region = RegionOf(outpost);
    if (settlement.index < m_world.SettlementCount() && m_world.SettlementAt(settlement).empire == _empire &&
        std::ranges::find(regions, region) == regions.end())
    {
      regions.push_back(region);
      ReportOutposts(region);
    }
  }
}

void Universe::UpdateDugIn(std::uint32_t _outpost)
{
  const Outpost& outpost = m_outposts.at(_outpost);
  m_world.SetDugInPoints(outpost.SettlementOf(), CommonLogic::DefensesDugInPoints(outpost.Level(CommonLogic::ModuleKind::Defenses)));
}

void Universe::LowerDefenses(const WallLoss& _loss)
{
  const auto found = std::ranges::find(m_outposts, _loss.settlement, &Outpost::SettlementOf);
  if (found == m_outposts.end())
  {
    return;
  }
  const auto index = static_cast<std::uint32_t>(found - m_outposts.begin());
  constexpr CommonLogic::ModuleKind DEFENSES = CommonLogic::ModuleKind::Defenses;
  const std::int32_t left = CommonLogic::DefensesDugInPoints(found->Level(DEFENSES)) - _loss.points;
  std::int32_t level = found->Level(DEFENSES);
  while (level > 0 && CommonLogic::DefensesDugInPoints(level) > left)
  {
    --level;
  }
  // The next level, waiting or under way, would stand above what is left: it is canceled, with
  // D126's refund, and the player orders it again at its cost and time.
  const bool queued = found->QueuedLevel(DEFENSES) > found->Level(DEFENSES);
  if (level < found->Level(DEFENSES) && (!queued || CancelBuild(index, DEFENSES).has_value()))
  {
    static_cast<void>(found->Lower(DEFENSES, level));
  }
  UpdateDugIn(index);
  ReportOutposts(RegionOf(*found)); // the outpost changed (ADR-034)
}

void Universe::ReportShipBase(std::uint32_t _ship)
{
  // A ship of the empire's own landed, began a founding or finished one: its base's report says
  // where its ships are (ADR-034). A trader's ship is no base's, and changes its stores only.
  if (_ship < m_ships.size() && m_ships[_ship].kind != CommonLogic::ShipKind::Trader && m_ships[_ship].outpost < m_outposts.size())
  {
    ReportOutposts(RegionOf(m_outposts[m_ships[_ship].outpost]));
  }
}

void Universe::StartShip(std::uint32_t _outpost)
{
  std::vector<ShipOrder>& queue = m_shipyards.at(_outpost).queue;
  if (queue.empty() || queue.front().completion.has_value())
  {
    return;
  }
  ShipOrder& next = queue.front();
  next.completion = m_queue.Schedule(m_now, m_now + ShipOrderDuration(next), EventKind::ShipBuilt, _outpost, ShipBuiltValue(next));
}

std::int64_t Universe::ShipFlightChargeTenths(const Ship& _ship, const CommonLogic::Flight& _flight) noexcept
{
  return CommonLogic::PropellantChargeTenths(_flight, std::max(1, CommonLogic::ShipStrengthPoints(_ship.kind)));
}

void Universe::Fly(std::uint32_t _ship, const CommonLogic::Flight& _flight, CommonLogic::ShipErrand _errand)
{
  Ship& ship = m_ships.at(_ship);
  ship.body = _flight.from;
  ship.flight = _flight;
  ship.state = ShipState::Flying;
  ship.errand = _errand;
  static_cast<void>(m_queue.Schedule(m_now, _flight.arrival, EventKind::ShipArrives, _ship, _flight.arrival.InMilliseconds()));
}

void Universe::FireShipBuilt(std::uint32_t _outpost, EventHandle _event)
{
  if (_outpost >= m_shipyards.size() || m_shipyards[_outpost].queue.empty() || m_shipyards[_outpost].queue.front().completion != _event)
  {
    return;
  }
  std::vector<ShipOrder>& queue = m_shipyards[_outpost].queue;
  const CommonLogic::ShipKind kind = queue.front().kind;
  const std::int32_t parts = queue.front().parts;
  queue.erase(queue.begin());
  if (parts > 0)
  {
    // A batch adds its parts to the home's count, and builds no ship (C-66).
    m_outposts[_outpost].AddParts(parts);
    StartShip(_outpost);
    ReportOutposts(RegionOf(m_outposts[_outpost]));
    return;
  }

  const Settlement& settlement = m_world.SettlementAt(m_outposts[_outpost].SettlementOf());
  Ship built;
  built.kind = kind;
  built.empire = settlement.empire;
  built.outpost = _outpost;
  built.body = settlement.body;
  built.origin = settlement.body;
  if (CommonLogic::ShipStrengthPoints(kind) > 0)
  {
    // A guard ship is a force of its own, with a commander, docked at its base: its point of
    // strength guards the settlement by the rules of section 13 (D123).
    built.force = m_world.AddForce(settlement.empire, CommonLogic::ShipStrengthPoints(kind), settlement.body);
    static_cast<void>(m_world.AddCommand(*built.force));
  }
  m_ships.push_back(built);
  StartShip(_outpost);
  ReportOutposts(RegionOf(m_outposts[_outpost])); // a ship of the base was built (ADR-034)
}

void Universe::FireShipArrives(std::uint32_t _ship, CommonLogic::SimTime _arrival)
{
  if (_ship >= m_ships.size())
  {
    return;
  }
  Ship& ship = m_ships[_ship];
  if (ship.state != ShipState::Flying || !ship.flight.has_value() || ship.flight->arrival != _arrival)
  {
    return;
  }
  ship.body = ship.flight->to;
  ship.flight.reset();
  ship.state = ShipState::Docked;
  const CommonLogic::ShipErrand errand = std::exchange(ship.errand, CommonLogic::ShipErrand::Move);
  switch (errand)
  {
  case CommonLogic::ShipErrand::Move:
    // A freighter loads where it lands, if its region's rule has a cargo for it (SB.4).
    if (ship.kind == CommonLogic::ShipKind::Freighter)
    {
      FreighterDocked(_ship);
    }
    return;
  case CommonLogic::ShipErrand::Survey:
    Survey(_ship);
    return;
  case CommonLogic::ShipErrand::Found:
    // The founding begins if the site is still free and no enemy is there; otherwise the settler
    // stays docked, to be sent again.
    if (!m_world.SettlementAtBody(ship.body).has_value() && m_world.HostilesAt(ship.body, ship.empire, m_now).empty())
    {
      BeginFounding(_ship);
    }
    return;
  case CommonLogic::ShipErrand::Trade:
  {
    Trade(_ship);
    const Ship& trader = m_ships[_ship];
    const CommonLogic::FlightProfile profile{CommonLogic::TRADER_SHIP_THRUST_MILLI_G, std::nullopt};
    const std::optional<CommonLogic::Flight> back = CommonLogic::PlanFlight(System(), trader.body, trader.origin, m_now, profile);
    if (back.has_value())
    {
      // Its force flies the way back with it, as it flew the way in (ADR-037).
      if (trader.force.has_value())
      {
        static_cast<void>(m_world.Dispatch(*trader.force, trader.origin, profile, m_now, m_delayScaleHundredths, m_queue));
      }
      Fly(_ship, *back, CommonLogic::ShipErrand::Leave);
    }
    else
    {
      m_ships[_ship].state = ShipState::Gone;
    }
    return;
  }
  case CommonLogic::ShipErrand::Leave:
    ship.state = ShipState::Gone;
    return;
  case CommonLogic::ShipErrand::Govern:
    GovernorLands(_ship);
    return;
  case CommonLogic::ShipErrand::Inspect:
    // No flight is flown on it: an inspection is made where the ship is docked.
    return;
  }
}

void Universe::GovernorLands(std::uint32_t _ship)
{
  const auto passage = std::ranges::find(m_passages, _ship, &Passage::ship);
  if (passage == m_passages.end())
  {
    return;
  }
  const Passage carried = *passage;
  m_passages.erase(passage);
  // A ship lost on the way loses its governor with it, and the old one keeps the colony (D113).
  if (IsShipLost(_ship))
  {
    return;
  }
  const Ship& ship = m_ships[_ship];
  const std::optional<CommonLogic::BodyId> at =
    ship.force.has_value() ? m_world.DockedAt(*ship.force, m_now)
                           : (ship.state == ShipState::Docked ? std::optional<CommonLogic::BodyId>{ship.body} : std::nullopt);
  const std::optional<SettlementId> settled = m_world.SettlementAtBody(carried.body);
  if (at != carried.body || !settled.has_value())
  {
    return;
  }
  const CommonLogic::PlaceId region = m_world.SettlementAt(*settled).region;
  const auto colony = std::ranges::find(m_colonies, region, &Colony::region);
  if (colony == m_colonies.end() || m_outposts[colony->outpost].SettlementOf() != *settled ||
      m_world.SettlementAt(*settled).empire != ship.empire)
  {
    return;
  }
  // The new governor takes the colony: its temperament's preset replaces the old, and what the old
  // one judged by the old odds is judged again (D113, D156). The plan is the colony's, and stays.
  if (RunRecorder* recorder = m_world.Recorder(); recorder != nullptr)
  {
    recorder->GovernorReplaced(m_world.System(), carried.body, colony->temperament, carried.temperament, ship.kind, m_now);
  }
  colony->temperament = carried.temperament;
  ApplyTemperament(region, carried.temperament);
  if (Governor* governor = GovernorFor(region); governor != nullptr)
  {
    governor->Assess(*this);
  }
}

bool Universe::FoundsWhereDocked(std::uint32_t _ship, CommonLogic::BodyId _here) const
{
  const Ship& ship = m_ships.at(_ship);
  return ship.kind == CommonLogic::ShipKind::Settler && !m_world.SettlementAtBody(_here).has_value() &&
         (!FoundsAColony(ship, _here) || std::ranges::find(m_charters, _ship, &Charter::ship) != m_charters.end());
}

CommonLogic::SimTime Universe::BeginFounding(std::uint32_t _ship)
{
  Ship& ship = m_ships.at(_ship);
  const CommonLogic::SimTime done = m_now + CommonLogic::SimDuration::Days(CommonLogic::FOUND_BUILD_DAYS);
  ship.state = ShipState::Founding;
  ship.errand = CommonLogic::ShipErrand::Found;
  ship.foundingDone = done;
  static_cast<void>(m_queue.Schedule(m_now, done, EventKind::FoundingDone, _ship, done.InMilliseconds()));
  return done;
}

void Universe::FireFoundingDone(std::uint32_t _ship, CommonLogic::SimTime _done)
{
  if (_ship >= m_ships.size() || m_ships[_ship].state != ShipState::Founding || m_ships[_ship].foundingDone != _done)
  {
    return;
  }
  Ship& ship = m_ships[_ship];
  ship.foundingDone.reset();
  ship.errand = CommonLogic::ShipErrand::Move;
  ship.state = ShipState::Docked;
  if (m_world.SettlementAtBody(ship.body).has_value() || !m_world.HostilesAt(ship.body, ship.empire, m_now).empty())
  {
    return;
  }
  const auto charter = std::ranges::find(m_charters, _ship, &Charter::ship);
  if (charter != m_charters.end() && FoundsAColony(ship, ship.body))
  {
    if (FoundColony(_ship))
    {
      m_ships[_ship].state = ShipState::Gone;
      m_discoverySites.Reached(*this, m_ships[_ship].empire, m_ships[_ship].body);
    }
    return;
  }
  if (charter != m_charters.end())
  {
    // A settler sent under the charter that founds at home after all brings its cargo into the home
    // region's stores, which paid for it.
    m_charters.erase(charter);
    Exchange(RegionOf(m_outposts[ship.outpost]), {},
             {CommonLogic::COLONY_CARGO_MATERIALS * CommonLogic::TENTHS_PER_UNIT,
              CommonLogic::COLONY_CARGO_PROPELLANT * CommonLogic::TENTHS_PER_UNIT});
  }

  // The settlement is in its base's region, so it shares the region's stores (D21), and its outpost
  // is a younger base than Cradle: fewer sites, and a lower highest Command (Game/Outpost-Modules.md 3.1, D314).
  const std::optional<SettlementId> settlement =
    AddSettlement(ship.empire, ship.body, RegionOf(m_outposts[ship.outpost]), CommonLogic::SettlementKind::Outpost, {});
  if (!settlement.has_value())
  {
    return;
  }
  Outpost::Desc desc;
  desc.settlement = *settlement;
  desc.fewerSites = CommonLogic::OUTPOST_FEWER_SITES;
  desc.commandHighestLevel = CommonLogic::OUTPOST_COMMAND_HIGHEST_LEVEL;
  desc.levels[static_cast<std::size_t>(CommonLogic::ModuleKind::Command)] = 1;
  static_cast<void>(AddOutpost(desc));
  m_ships[_ship].state = ShipState::Gone;
  // What a settlement at the rack's body hears, where no survey heard it, leaves as it is founded.
  m_discoverySites.Reached(*this, m_ships[_ship].empire, m_ships[_ship].body);
}

bool Universe::FoundColony(std::uint32_t _ship)
{
  const Ship& ship = m_ships.at(_ship);
  const auto charter = std::ranges::find(m_charters, _ship, &Charter::ship);
  if (charter == m_charters.end() || ship.outpost >= m_outposts.size())
  {
    return false;
  }
  const CommonLogic::PlaceId home = RegionOf(m_outposts[ship.outpost]);
  // A region of its own (D37), whose stores start empty but for the settler's cargo (D21, D146).
  const CommonLogic::PlaceId region = AddRegion(ship.empire, ship.body);
  const std::uint32_t materials =
    AddPool(CommonLogic::COLONY_CARGO_MATERIALS * CommonLogic::TENTHS_PER_UNIT, 0, CommonLogic::Resource::Materials);
  const std::uint32_t propellant =
    AddPool(CommonLogic::COLONY_CARGO_PROPELLANT * CommonLogic::TENTHS_PER_UNIT, 0, CommonLogic::Resource::Propellant);
  if (!AssignPool(region, materials) || !AssignPool(region, propellant))
  {
    return false;
  }
  const std::optional<SettlementId> settlement = AddSettlement(ship.empire, ship.body, region, CommonLogic::SettlementKind::Outpost, {});
  if (!settlement.has_value())
  {
    return false;
  }
  // Command 1, sized as Veil (D146).
  Outpost::Desc desc;
  desc.settlement = *settlement;
  desc.fewerSites = CommonLogic::OUTPOST_FEWER_SITES;
  desc.commandHighestLevel = CommonLogic::OUTPOST_COMMAND_HIGHEST_LEVEL;
  desc.levels[static_cast<std::size_t>(CommonLogic::ModuleKind::Command)] = 1;
  // Governed from its first moment, so that what it sees reaches the seat as a far region's does (D145).
  m_world.Govern(region);
  const std::optional<std::uint32_t> outpost = AddOutpost(desc);
  if (!outpost.has_value())
  {
    return false;
  }
  // On the plan every colony starts on, sending its surplus to the region that sent it (D240). Its
  // governor builds by it at once, and then looks at it again every GOVERNOR_LOOKS_EVERY_MINUTES (SB.5).
  CommonLogic::GovernorPlan plan;
  plan.sendTo = home;
  m_colonies.push_back({region, *outpost, charter->temperament, m_now, plan});
  // Its governor's temperament sets its odds and standing answers (D111, SB.6), and it has a lookout
  // of the home's reach from its first moment, so that it sights what comes for it (D246).
  ApplyTemperament(region, charter->temperament);
  static_cast<void>(m_world.AddSensor(ship.empire, ship.body, region, PaleHarborReach(), m_now, m_queue));
  m_charters.erase(charter);
  static_cast<void>(m_queue.Schedule(m_now, m_now + CommonLogic::SimDuration::Minutes(CommonLogic::GOVERNOR_LOOKS_EVERY_MINUTES),
                                     EventKind::GovernorLooks, region.index, 0));
  if (Governor* governor = GovernorFor(region); governor != nullptr)
  {
    governor->BuildByPlan(*this);
  }
  return true;
}

bool Universe::SetPlan(CommonLogic::PlaceId _region, const CommonLogic::GovernorPlan& _plan)
{
  const auto colony = std::ranges::find(m_colonies, _region, &Colony::region);
  if (colony == m_colonies.end() || !CommonLogic::IsValidPlan(_plan) || _plan.sendTo == _region ||
      _plan.sendTo.index >= m_world.PlaceCount())
  {
    return false;
  }
  const Place& to = m_world.PlaceAt(_plan.sendTo);
  if (to.kind != PlaceKind::Region || to.empire != m_world.PlaceAt(_region).empire)
  {
    return false;
  }
  colony->plan = _plan;
  return true;
}

bool Universe::SetSupplyRule(CommonLogic::PlaceId _region, std::int32_t _keepDays, CommonLogic::PlaceId _sendTo)
{
  // A colony's rule is part of its plan (SB.5); every other region of an empire may have one.
  if (_region.index >= m_world.PlaceCount() || ColonyOf(_region) != nullptr || m_world.PlaceAt(_region).kind != PlaceKind::Region)
  {
    return false;
  }
  const auto held = std::ranges::find(m_supplyRules, _region, &SupplyRule::region);
  // Lifted (D260), the region keeps all it makes. Its rule stays listed with the days that lift it, so
  // that its one look stays pending, and where it sent stays as it was: a rule to a colony since lost
  // is lifted too. With no rule, there is nothing to lift.
  if (_keepDays == CommonLogic::SUPPLY_RULE_LIFTED_DAYS)
  {
    if (held != m_supplyRules.end())
    {
      held->keepDays = _keepDays;
    }
    return true;
  }
  if (_sendTo.index >= m_world.PlaceCount() || _sendTo == _region ||
      std::ranges::find(CommonLogic::SUPPLY_KEEP_DAYS_CHOICES, _keepDays) == CommonLogic::SUPPLY_KEEP_DAYS_CHOICES.end())
  {
    return false;
  }
  const Place& region = m_world.PlaceAt(_region);
  const Place& to = m_world.PlaceAt(_sendTo);
  if (region.kind != PlaceKind::Region || to.kind != PlaceKind::Region || to.empire != region.empire)
  {
    return false;
  }
  if (held != m_supplyRules.end())
  {
    held->keepDays = _keepDays;
    held->sendTo = _sendTo;
  }
  else
  {
    // Its governor looks at it from now on, as a colony's does (SB.5).
    m_supplyRules.push_back({_region, _keepDays, _sendTo});
    static_cast<void>(m_queue.Schedule(m_now, m_now + CommonLogic::SimDuration::Minutes(CommonLogic::GOVERNOR_LOOKS_EVERY_MINUTES),
                                       EventKind::GovernorLooks, _region.index, 0));
  }
  ServeFreighters(_region);
  return true;
}

std::optional<std::uint32_t> Universe::DraftRequest(CommonLogic::PlaceId _region, CommonLogic::GovernorRequest _request)
{
  if (ColonyOf(_region) == nullptr)
  {
    return std::nullopt;
  }
  const CommonLogic::EmpireId empire = m_world.PlaceAt(_region).empire;
  std::optional<CommonLogic::SeatId> seat;
  for (std::uint16_t index = 0; index < m_world.SeatCount() && !seat.has_value(); ++index)
  {
    if (m_world.PlaceAt(m_world.SeatPlace(CommonLogic::SeatId{index})).empire == empire)
    {
      seat = CommonLogic::SeatId{index};
    }
  }
  if (!seat.has_value())
  {
    return std::nullopt;
  }
  // Drafted at the colony, it is heard at the seat when its light gets there (D51, D81).
  const CommonLogic::PlaceId seatPlace = m_world.SeatPlace(*seat);
  const CommonLogic::Vec2 emitter = m_world.PlacePositionAt(_region, m_now.InSeconds());
  _request.region = _region;
  _request.seat = *seat;
  _request.drafted = m_now;
  _request.heard =
    CommonLogic::ArrivalAtReceiver(
      emitter, m_now, [&](double _timeSeconds) { return m_world.PlacePositionAt(seatPlace, _timeSeconds); }, m_delayScaleHundredths)
      .arrival;
  _request.state = CommonLogic::RequestState::OnItsWay;
  _request.answer = CommonLogic::RequestAnswer::None;
  const auto index = static_cast<std::uint32_t>(m_requests.size());
  m_requests.push_back(_request);
  static_cast<void>(m_queue.Schedule(m_now, _request.heard, EventKind::RequestHeard, index, 0));
  // Its report leaves the colony now and lands at the seat at the same moment, by the same light (ADR-061).
  TellRequest(index);
  if (CommonLogic::IsTakenUnanswered(_request))
  {
    ScheduleTaking(index);
  }
  if (_request.kind == CommonLogic::RequestKind::Reinforcements)
  {
    for (const HeldGuardOrders& order : m_guardOrders)
    {
      HearForRelief(index, order.region);
    }
  }
  return index;
}

bool Universe::SetGuardOrders(CommonLogic::PlaceId _region, const CommonLogic::GuardOrders& _rule)
{
  using CommonLogic::ResearchItem;
  // The rules are saved after the sites of the missing radio, which every run of the game keeps.
  if (_region.index >= m_world.PlaceCount() || ColonyOf(_region) != nullptr || m_world.PlaceAt(_region).kind != PlaceKind::Region ||
      !CommonLogic::IsValidGuardOrders(_rule) || !m_discoverySites.IsKept())
  {
    return false;
  }
  const CommonLogic::EmpireId empire = m_world.PlaceAt(_region).empire;
  if ((_rule.Relieves() && !IsUnlocked(empire, ResearchItem::ReliefStandingOrder)) ||
      (_rule.escorts > 0 && !IsUnlocked(empire, ResearchItem::ConvoyEscort)))
  {
    return false;
  }
  const auto held = std::ranges::find(m_guardOrders, _region, &HeldGuardOrders::region);
  if (held != m_guardOrders.end())
  {
    held->rule = _rule;
  }
  else
  {
    m_guardOrders.push_back({_region, _rule});
  }
  for (std::uint32_t index = 0; _rule.Relieves() && index < m_requests.size(); ++index)
  {
    const CommonLogic::GovernorRequest& request = m_requests[index];
    if (request.kind == CommonLogic::RequestKind::Reinforcements && request.answer == CommonLogic::RequestAnswer::None &&
        m_world.PlaceAt(request.region).empire == empire)
    {
      HearForRelief(index, _region);
    }
  }
  return true;
}

CommonLogic::GuardOrders Universe::GuardOrdersOf(CommonLogic::PlaceId _region) const
{
  const auto held = std::ranges::find(m_guardOrders, _region, &HeldGuardOrders::region);
  return held == m_guardOrders.end() ? CommonLogic::GuardOrders{} : held->rule;
}

void Universe::HearForRelief(std::uint32_t _request, CommonLogic::PlaceId _region)
{
  const CommonLogic::GovernorRequest& request = m_requests[_request];
  if (m_world.PlaceAt(request.region).empire != m_world.PlaceAt(_region).empire ||
      !m_queue.AllOf([&](const Event& _event)
                     { return _event.kind != EventKind::ReliefHears || _event.subject != _request || _event.value != _region.index; }))
  {
    return;
  }
  const CommonLogic::SimTime heard =
    CommonLogic::ArrivalAtReceiver(
      m_world.PlacePositionAt(request.region, request.drafted.InSeconds()), request.drafted,
      [&](double _timeSeconds) { return m_world.PlacePositionAt(_region, _timeSeconds); }, m_delayScaleHundredths)
      .arrival;
  static_cast<void>(m_queue.Schedule(m_now, std::max({m_now, heard, request.heard}), EventKind::ReliefHears, _request, _region.index));
}

std::vector<std::uint32_t> Universe::GuardsAt(CommonLogic::PlaceId _region, CommonLogic::BodyId _body) const
{
  std::vector<std::uint32_t> guards;
  for (std::uint32_t index = 0; index < m_ships.size(); ++index)
  {
    const Ship& ship = m_ships[index];
    if (ship.kind == CommonLogic::ShipKind::Guard && !IsShipLost(index) && ship.force.has_value() && ship.outpost < m_outposts.size() &&
        RegionOf(m_outposts[ship.outpost]) == _region && m_world.DockedAt(*ship.force, m_now) == _body &&
        std::ranges::find(m_escorts, index, &Escort::guard) == m_escorts.end())
    {
      guards.push_back(index);
    }
  }
  return guards;
}

void Universe::Relieve(std::uint32_t _request, CommonLogic::PlaceId _region)
{
  if (_request >= m_requests.size() || _region.index >= m_world.PlaceCount())
  {
    return;
  }
  CommonLogic::GovernorRequest& request = m_requests[_request];
  const CommonLogic::GuardOrders rule = GuardOrdersOf(_region);
  const Colony* const colony = ColonyOf(request.region);
  if (!rule.Relieves() || request.answer != CommonLogic::RequestAnswer::None || colony == nullptr)
  {
    return;
  }
  const CommonLogic::BodyId from = m_world.PlaceAt(_region).body;
  const CommonLogic::BodyId to = m_world.PlaceAt(request.region).body;
  std::vector<std::uint32_t> guards = GuardsAt(_region, from);
  const auto needed = static_cast<std::size_t>(std::max(1, request.raidPoints));
  if (guards.size() < needed + static_cast<std::size_t>(rule.reliefKeeps))
  {
    return;
  }
  guards.resize(needed);
  const std::optional<CommonLogic::Flight> flight =
    CommonLogic::PlanFlight(System(), from, to, m_now, {CommonLogic::MILLI_G_PER_G, std::nullopt});
  const Settlement& there = m_world.SettlementAt(m_outposts[colony->outpost].SettlementOf());
  if (!flight.has_value() || flight->arrival >= request.raidArrives + CommonLogic::SiegeClock(there.kind))
  {
    return;
  }
  // All of them go or none does: fewer than the raid would be lost one by one.
  const std::int64_t chargeTenths = ShipFlightChargeTenths(m_ships[guards.front()], *flight) * static_cast<std::int64_t>(needed);
  if (!CanPayAboveReserves(_region, {0, chargeTenths}))
  {
    return;
  }
  std::int32_t sent = 0;
  for (const std::uint32_t guard : guards)
  {
    sent += SendShip(guard, to, CommonLogic::ShipErrand::Move).has_value() ? 1 : 0;
  }
  if (sent == 0)
  {
    return;
  }
  request.state = CommonLogic::RequestState::Closed;
  request.answer = CommonLogic::RequestAnswer::Relieved;
  // Home tells the seat what it has done: a colony that asked knows by the ships that come.
  CommonLogic::RequestReport report{_request, request, to, colony->plan, m_now, sent};
  m_world.Tell(_region, m_world.PlacePositionAt(_region, m_now.InSeconds()), request.seat, report, m_now, m_delayScaleHundredths, m_queue);
}

void Universe::SendEscorts(std::uint32_t _freighter, CommonLogic::BodyId _to)
{
  const Ship& freighter = m_ships[_freighter];
  const CommonLogic::PlaceId region = RegionOf(m_outposts[freighter.outpost]);
  const std::int32_t escorts = GuardOrdersOf(region).escorts;
  if (escorts <= 0)
  {
    return;
  }
  const CommonLogic::FlightProfile profile{CommonLogic::FREIGHTER_THRUST_MILLI_G, std::nullopt};
  const std::optional<CommonLogic::Flight> flight = CommonLogic::PlanFlight(System(), freighter.body, _to, m_now, profile);
  std::vector<std::uint32_t> guards = GuardsAt(region, freighter.body);
  guards.resize(std::min(guards.size(), static_cast<std::size_t>(escorts)));
  for (const std::uint32_t guard : guards)
  {
    const Ship& ship = m_ships[guard];
    const CommonLogic::ModuleCost charge{0, flight.has_value() ? ShipFlightChargeTenths(ship, *flight) : 0};
    if (!flight.has_value() || !ship.force.has_value() || !CanPayAboveReserves(region, charge))
    {
      return;
    }
    Exchange(region, charge, {});
    for (Operation& operation : m_operations)
    {
      operation.Release(*this, *ship.force);
    }
    static_cast<void>(m_world.Dispatch(*ship.force, _to, profile, m_now, m_delayScaleHundredths, m_queue));
    m_escorts.push_back({guard, _freighter});
  }
}

std::vector<std::uint32_t> Universe::ReleaseEscorts(std::uint32_t _freighter)
{
  std::vector<std::uint32_t> guards;
  std::erase_if(m_escorts,
                [&](const Escort& _escort)
                {
                  if (_escort.freighter == _freighter)
                  {
                    guards.push_back(_escort.guard);
                  }
                  return _escort.freighter == _freighter;
                });
  return guards;
}

void Universe::SendEscortsHome(std::span<const std::uint32_t> _guards, CommonLogic::BodyId _body)
{
  for (const std::uint32_t guard : _guards)
  {
    const Ship& ship = m_ships[guard];
    const CommonLogic::BodyId home = m_world.SettlementAt(m_outposts[ship.outpost].SettlementOf()).body;
    // One its base cannot pay for stays until it is sent for.
    if (!IsShipLost(guard) && ship.force.has_value() && m_world.DockedAt(*ship.force, m_now) == _body && _body != home)
    {
      static_cast<void>(SendShip(guard, home, CommonLogic::ShipErrand::Move).has_value());
    }
  }
}

void Universe::TellRequest(std::uint32_t _request)
{
  const CommonLogic::GovernorRequest& request = m_requests[_request];
  const Colony* colony = ColonyOf(request.region);
  CommonLogic::RequestReport report{
    _request, request, m_world.PlaceAt(request.region).body, colony != nullptr ? colony->plan : CommonLogic::GovernorPlan{}, {}};
  if (request.answer == CommonLogic::RequestAnswer::Taken)
  {
    report.taken = m_now;
  }
  m_world.Tell(request.region, m_world.PlacePositionAt(request.region, m_now.InSeconds()), request.seat, report, m_now,
               m_delayScaleHundredths, m_queue);
}

void Universe::ScheduleTaking(std::uint32_t _request)
{
  const CommonLogic::GovernorRequest& request = m_requests[_request];
  const CommonLogic::SimTime until = CommonLogic::AnswerUntil(request);
  const CommonLogic::SimTime last =
    CommonLogic::ArrivalAtReceiver(
      m_world.PlacePositionAt(m_world.SeatPlace(request.seat), until.InSeconds()), until,
      [&](double _timeSeconds) { return m_world.PlacePositionAt(request.region, _timeSeconds); }, m_delayScaleHundredths)
      .arrival;
  static_cast<void>(
    m_queue.Schedule(m_now, std::max(m_now, last + CommonLogic::SimDuration::Milliseconds(1)), EventKind::RequestTaken, _request, 0));
}

void Universe::AwaitAnswers()
{
  for (std::uint32_t index = 0; index < m_requests.size(); ++index)
  {
    const CommonLogic::GovernorRequest& request = m_requests[index];
    const bool unanswered = request.state == CommonLogic::RequestState::OnItsWay || request.state == CommonLogic::RequestState::Open;
    if (unanswered && !request.cleared && CommonLogic::IsTakenUnanswered(request) && m_now < request.raidArrives &&
        m_queue.AllOf([index](const Event& _event) { return _event.kind != EventKind::RequestTaken || _event.subject != index; }))
    {
      ScheduleTaking(index);
    }
  }
}

void Universe::ApplyTemperament(CommonLogic::PlaceId _region, CommonLogic::Temperament _temperament)
{
  const CommonLogic::TemperamentPreset preset = CommonLogic::PresetOf(_temperament);
  static_cast<void>(m_world.SetAcceptedOdds(_region, preset.odds));
  static_cast<void>(m_world.SetDoctrine(_region, preset.doctrine));
}

std::optional<SupplyRule> Universe::SupplyRuleOf(CommonLogic::PlaceId _region) const
{
  if (const Colony* colony = ColonyOf(_region); colony != nullptr)
  {
    return SupplyRule{_region, colony->plan.keepDays, colony->plan.sendTo};
  }
  // A lifted rule is none (D260): what it would keep, a reserve, is not what it means.
  const auto held = std::ranges::find(m_supplyRules, _region, &SupplyRule::region);
  return held == m_supplyRules.end() || held->keepDays == CommonLogic::SUPPLY_RULE_LIFTED_DAYS ? std::nullopt
                                                                                               : std::optional<SupplyRule>{*held};
}

bool Universe::IsLookedAt(CommonLogic::PlaceId _region) const
{
  return ColonyOf(_region) != nullptr || std::ranges::find(m_supplyRules, _region, &SupplyRule::region) != m_supplyRules.end();
}

std::int64_t Universe::KeepTenths(CommonLogic::PlaceId _region, CommonLogic::Resource _resource, std::int32_t _keepDays) const
{
  const std::optional<std::uint32_t> store = StoreOf(_region, _resource);
  if (!store.has_value())
  {
    return 0;
  }
  std::int64_t outputPerDayTenths = 0;
  for (const Outpost& outpost : m_outposts)
  {
    if (RegionOf(outpost) == _region)
    {
      outputPerDayTenths += _resource == CommonLogic::Resource::Materials
                              ? CommonLogic::MineMaterialsPerDayTenths(outpost.Level(CommonLogic::ModuleKind::Mine))
                              : CommonLogic::IceWorksPropellantPerDayTenths(outpost.Level(CommonLogic::ModuleKind::IceWorks));
    }
  }
  return std::max(PoolReserveTenths(*store), _keepDays * outputPerDayTenths);
}

void Universe::ServeFreighters(CommonLogic::PlaceId _region)
{
  for (std::uint32_t index = 0; index < m_ships.size(); ++index)
  {
    const Ship& ship = m_ships[index];
    if (ship.kind != CommonLogic::ShipKind::Freighter || ship.state != ShipState::Docked)
    {
      continue;
    }
    const std::optional<SettlementId> at = m_world.SettlementAtBody(ship.body);
    if (at.has_value() && m_world.SettlementAt(*at).region == _region && m_world.SettlementAt(*at).empire == ship.empire)
    {
      FreighterDocked(index);
    }
  }
}

bool Universe::LoadFreighter(std::uint32_t _ship)
{
  const Ship& ship = m_ships.at(_ship);
  const std::optional<SettlementId> at = m_world.SettlementAtBody(ship.body);
  if (ship.kind != CommonLogic::ShipKind::Freighter || ship.state != ShipState::Docked || !at.has_value() ||
      m_world.SettlementAt(*at).empire != ship.empire || ship.outpost >= m_outposts.size())
  {
    return false;
  }
  // A freighter serves its own base's rule: away from it, it loads nothing and comes home (D217). A
  // settlement standing to keeps its freighters in port, and one with an enemy at it loads none.
  const Settlement& here = m_world.SettlementAt(*at);
  const CommonLogic::PlaceId region = here.region;
  if (region != RegionOf(m_outposts[ship.outpost]))
  {
    return false;
  }
  const std::optional<SupplyRule> rule = SupplyRuleOf(region);
  if (!rule.has_value() || here.standingTo || !m_world.HostilesAt(ship.body, ship.empire, m_now).empty())
  {
    return false;
  }
  const CommonLogic::BodyId to = m_world.PlaceAt(rule->sendTo).body;
  const std::optional<SettlementId> there = m_world.SettlementAtBody(to);
  const std::optional<std::uint32_t> materials = StoreOf(region, CommonLogic::Resource::Materials);
  const std::optional<std::uint32_t> propellant = StoreOf(region, CommonLogic::Resource::Propellant);
  const std::optional<std::uint32_t> toMaterials = StoreOf(rule->sendTo, CommonLogic::Resource::Materials);
  const std::optional<std::uint32_t> toPropellant = StoreOf(rule->sendTo, CommonLogic::Resource::Propellant);
  if (!there.has_value() || m_world.SettlementAt(*there).empire != ship.empire || !materials.has_value() || !propellant.has_value() ||
      !toMaterials.has_value() || !toPropellant.has_value())
  {
    return false;
  }
  const std::optional<CommonLogic::Flight> flight =
    CommonLogic::PlanFlight(System(), ship.body, to, m_now, {CommonLogic::FREIGHTER_THRUST_MILLI_G, std::nullopt});
  if (!flight.has_value())
  {
    return false;
  }

  // A full load of what lies above the keep, materials first, its flight paid from above the keep as
  // well: a hull of no strength pays as one point between groups (D215).
  const std::int64_t chargeTenths = ShipFlightChargeTenths(ship, *flight);
  const std::int64_t spareMaterials = PoolAmountTenths(*materials) - KeepTenths(region, CommonLogic::Resource::Materials, rule->keepDays);
  const std::int64_t spareFuel =
    PoolAmountTenths(*propellant) - KeepTenths(region, CommonLogic::Resource::Propellant, rule->keepDays) - chargeTenths;
  const std::int64_t loadTenths = CommonLogic::CONVOY_LOAD_UNITS * CommonLogic::TENTHS_PER_UNIT;
  const std::int64_t materialsTenths = std::clamp<std::int64_t>(spareMaterials, 0, loadTenths);
  const std::int64_t propellantTenths = std::clamp<std::int64_t>(spareFuel, 0, loadTenths - materialsTenths);
  if (spareFuel < 0 || materialsTenths + propellantTenths < loadTenths)
  {
    return false;
  }

  StartHaul(_ship, to, {*materials, *propellant}, {*toMaterials, *toPropellant}, {materialsTenths, propellantTenths}, chargeTenths);
  return true;
}

void Universe::StartHaul(std::uint32_t _ship, CommonLogic::BodyId _to, std::array<std::uint32_t, 2> _from,
                         std::array<std::uint32_t, 2> _into, std::array<std::int64_t, 2> _loadTenths, std::int64_t _chargeTenths)
{
  const Ship& ship = m_ships[_ship];
  Deliver(_from[1], -_chargeTenths);
  // Its escorts leave first, and so land just before it does (ADR-012).
  if (m_world.HostilesAt(ship.body, ship.empire, m_now).empty())
  {
    SendEscorts(_ship, _to);
  }
  const auto first = static_cast<std::uint32_t>(m_convoys.size());
  std::uint8_t count = 0;
  for (const auto& [from, into, amount] : {std::tuple{_from[0], _into[0], _loadTenths[0]}, std::tuple{_from[1], _into[1], _loadTenths[1]}})
  {
    if (amount <= 0)
    {
      continue;
    }
    Convoy convoy;
    convoy.empire = ship.empire;
    convoy.from = ship.body;
    convoy.to = _to;
    convoy.fromPool = from;
    convoy.toPool = into;
    convoy.loadedTenths = amount;
    convoy.cargoTenths = amount;
    convoy.thrustMilliG = CommonLogic::FREIGHTER_THRUST_MILLI_G;
    convoy.departure = m_now;
    // It leaves at once: its cargo is taken now, before anything else this moment can spend it.
    if (const std::optional<std::uint32_t> added = AddConvoy(convoy); added.has_value())
    {
      FireConvoyDeparts(*added, m_now);
      ++count;
    }
  }
  const bool underWay = std::ranges::any_of(std::views::iota(first, first + count),
                                            [&](std::uint32_t _convoy) { return m_convoys[_convoy].state == ConvoyState::InFlight; });
  if (underWay)
  {
    m_hauls.push_back({_ship, first, count});
    m_ships[_ship].state = ShipState::Hauling;
  }
  else
  {
    std::erase_if(m_escorts, [_ship](const Escort& _escort) { return _escort.freighter == _ship; });
  }
  ReportOutposts(RegionOf(m_outposts[ship.outpost])); // its base's report shows it under way (ADR-034)
}

std::expected<CommonLogic::SimTime, CommonLogic::SendRefusal>
Universe::SendCargo(std::uint32_t _ship, CommonLogic::BodyId _to, std::int64_t _materialsTenths, std::int64_t _propellantTenths)
{
  using CommonLogic::SendRefusal;
  const auto refused = [](SendRefusal _refusal) { return std::expected<CommonLogic::SimTime, SendRefusal>{std::unexpect, _refusal}; };
  if (_ship >= m_ships.size() || m_ships[_ship].state == ShipState::Gone || m_ships[_ship].outpost >= m_outposts.size())
  {
    return refused(SendRefusal::NoSuchShip);
  }
  const Ship& ship = m_ships[_ship];
  if (ship.state != ShipState::Docked)
  {
    return refused(SendRefusal::NotDocked);
  }
  if (_to.index >= System().BodyCount())
  {
    return refused(SendRefusal::NoSuchBody);
  }
  if (ship.body == _to)
  {
    return refused(SendRefusal::AlreadyThere);
  }
  // A freighter at its own base carries a cargo to a settlement of its empire in another region (SB.6).
  const CommonLogic::PlaceId region = RegionOf(m_outposts[ship.outpost]);
  const std::optional<SettlementId> at = m_world.SettlementAtBody(ship.body);
  if (ship.kind != CommonLogic::ShipKind::Freighter || !at.has_value() || m_world.SettlementAt(*at).region != region)
  {
    return refused(SendRefusal::WrongKind);
  }
  const std::optional<SettlementId> there = m_world.SettlementAtBody(_to);
  if (!there.has_value() || m_world.SettlementAt(*there).empire != ship.empire || m_world.SettlementAt(*there).region == region)
  {
    return refused(SendRefusal::NoDestination);
  }
  const std::int64_t holdTenths = CommonLogic::CONVOY_LOAD_UNITS * CommonLogic::TENTHS_PER_UNIT;
  if (_materialsTenths < 0 || _propellantTenths < 0 || _materialsTenths + _propellantTenths <= 0 ||
      _materialsTenths + _propellantTenths > holdTenths)
  {
    return refused(SendRefusal::BadLoad);
  }
  const CommonLogic::PlaceId toRegion = m_world.SettlementAt(*there).region;
  const std::optional<std::uint32_t> materials = StoreOf(region, CommonLogic::Resource::Materials);
  const std::optional<std::uint32_t> propellant = StoreOf(region, CommonLogic::Resource::Propellant);
  const std::optional<std::uint32_t> toMaterials = StoreOf(toRegion, CommonLogic::Resource::Materials);
  const std::optional<std::uint32_t> toPropellant = StoreOf(toRegion, CommonLogic::Resource::Propellant);
  const std::optional<CommonLogic::Flight> flight =
    CommonLogic::PlanFlight(System(), ship.body, _to, m_now, {CommonLogic::FREIGHTER_THRUST_MILLI_G, std::nullopt});
  if (!flight.has_value() || !materials.has_value() || !propellant.has_value() || !toMaterials.has_value() || !toPropellant.has_value())
  {
    return refused(SendRefusal::NoFlight);
  }
  // The cargo and the flight come from above the reserves, as the seat's own spending does.
  const std::int64_t chargeTenths = ShipFlightChargeTenths(ship, *flight);
  if (PoolAmountTenths(*materials) - PoolReserveTenths(*materials) < _materialsTenths ||
      PoolAmountTenths(*propellant) - PoolReserveTenths(*propellant) < _propellantTenths + chargeTenths)
  {
    return refused(SendRefusal::GoodsShort);
  }
  StartHaul(_ship, _to, {*materials, *propellant}, {*toMaterials, *toPropellant}, {_materialsTenths, _propellantTenths}, chargeTenths);
  return flight->arrival;
}

void Universe::FreighterDocked(std::uint32_t _ship)
{
  if (LoadFreighter(_ship))
  {
    return;
  }
  // Away from its base it comes home empty, to wait there for the next cargo (D217).
  const Ship& ship = m_ships[_ship];
  if (ship.state != ShipState::Docked || ship.outpost >= m_outposts.size())
  {
    return;
  }
  const CommonLogic::BodyId home = m_world.SettlementAt(m_outposts[ship.outpost].SettlementOf()).body;
  const std::optional<SettlementId> at = m_world.SettlementAtBody(ship.body);
  if (ship.body != home && (!at.has_value() || m_world.SettlementAt(*at).region != RegionOf(m_outposts[ship.outpost])))
  {
    // Its base pays the flight; one it cannot pay waits for the next look there.
    if (const auto sent = SendShip(_ship, home, CommonLogic::ShipErrand::Move); !sent.has_value())
    {
      return;
    }
  }
}

const Colony* Universe::ColonyOf(CommonLogic::PlaceId _region) const noexcept
{
  const auto found = std::ranges::find(m_colonies, _region, &Colony::region);
  return found == m_colonies.end() ? nullptr : &*found;
}

void Universe::Survey(std::uint32_t _ship)
{
  const CommonLogic::SurveyReport report = SurveyedBy(_ship);
  Ship& ship = m_ships.at(_ship);
  if (ship.kind == CommonLogic::ShipKind::SurveyDrone)
  {
    ship.state = ShipState::Gone;
  }
  else if (ship.kind == CommonLogic::ShipKind::PicketBuoy)
  {
    ship.state = ShipState::Watching;
    ship.foundingDone = m_now + CommonLogic::SimDuration::Days(CommonLogic::BUOY_WATCH_DAYS);
    ScheduleLook(_ship);
  }
  TellSurvey(_ship, report);
  // What the first survey of the rack's body hears leaves with its report.
  m_discoverySites.Reached(*this, ship.empire, report.body);
}

void Universe::ScheduleLook(std::uint32_t _ship)
{
  const CommonLogic::SimTime ends = m_ships.at(_ship).foundingDone.value_or(m_now);
  const CommonLogic::SimTime next = std::min(ends, m_now + CommonLogic::SimDuration::Minutes(CommonLogic::BUOY_LOOK_MINUTES));
  static_cast<void>(m_queue.Schedule(m_now, next, EventKind::BuoyLooks, _ship, ends.InMilliseconds()));
}

void Universe::FireBuoyLooks(std::uint32_t _ship)
{
  if (_ship >= m_ships.size() || m_ships[_ship].state != ShipState::Watching)
  {
    return;
  }
  if (m_ships[_ship].foundingDone.value_or(m_now) <= m_now)
  {
    m_ships[_ship].state = ShipState::Gone;
    m_ships[_ship].foundingDone.reset();
    ReportShipBase(_ship);
    return;
  }
  // It tells only what has changed since it last told.
  const CommonLogic::SurveyReport report = SurveyedBy(_ship);
  const auto last = std::ranges::find(m_surveys.rbegin(), m_surveys.rend(), _ship, &SurveyRecord::ship);
  if (last == m_surveys.rend() || last->report.guardPoints != report.guardPoints || last->report.settledBy != report.settledBy)
  {
    TellSurvey(_ship, report);
  }
  ScheduleLook(_ship);
}

CommonLogic::SurveyReport Universe::SurveyedBy(std::uint32_t _ship) const
{
  const Ship& ship = m_ships.at(_ship);
  CommonLogic::SurveyReport report;
  report.by = ship.kind == CommonLogic::ShipKind::SurveyDrone  ? CommonLogic::Surveyor::Drone
              : ship.kind == CommonLogic::ShipKind::PicketBuoy ? CommonLogic::Surveyor::Buoy
                                                               : CommonLogic::Surveyor::Ship;
  report.body = ship.body;
  report.surveyed = m_now;
  if (const std::optional<SettlementId> settled = m_world.SettlementAtBody(ship.body))
  {
    report.settledBy = m_world.SettlementAt(*settled).empire;
  }
  const std::vector<CommonLogic::ForceId> hostiles = m_world.HostilesAt(ship.body, ship.empire, m_now);
  if (!hostiles.empty() && report.settledBy != ship.empire)
  {
    // Whoever holds the body destroys a survey ship, once its report has left (D418). It holds its berth, and
    // takes no order, until a seat hears of it (SurveyHeard, SendRefusalAt).
    report.guardPoints = m_world.StrengthOf(hostiles);
  }
  return report;
}

void Universe::TellSurvey(std::uint32_t _ship, const CommonLogic::SurveyReport& _report)
{
  const CommonLogic::EmpireId empire = m_ships.at(_ship).empire;
  m_surveys.push_back(SurveyRecord{_report, _ship, std::nullopt});

  // The report leaves the body now, and reaches each seat when the light does (S3.2).
  const CommonLogic::Vec2 from = System().BodyPositionAt(_report.body, m_now.InSeconds());
  for (std::size_t index = 0; index < m_world.SeatCount(); ++index)
  {
    const CommonLogic::SeatId seat{static_cast<std::uint16_t>(index)};
    if (m_world.PlaceAt(m_world.SeatPlace(seat)).empire == empire)
    {
      m_world.Tell(std::nullopt, from, seat, _report, m_now, m_delayScaleHundredths, m_queue);
    }
  }
}

void Universe::SurveyHeard(std::size_t _survey)
{
  // THE HOOK FOR SA.4: what a survey finds feeds its opportunities (D120), and the seat knows of the
  // find from this moment, not before. SA.4 adds its call here.
  SurveyRecord& survey = m_surveys.at(_survey);
  survey.heard = m_now;
  // The ship that made it was lost there (D418): its base reports the berth free.
  if (survey.report.by == CommonLogic::Surveyor::Ship && survey.report.guardPoints.has_value() &&
      m_ships[survey.ship].outpost < m_outposts.size())
  {
    m_ships[survey.ship].state = ShipState::Gone;
    ReportOutposts(RegionOf(m_outposts[m_ships[survey.ship].outpost]));
  }
}

void Universe::Trade(std::uint32_t _ship)
{
  Ship& ship = m_ships.at(_ship);
  const CommonLogic::PlaceId region = RegionOf(m_outposts.at(ship.outpost));
  if (CanPayAboveReserves(region, ship.goods.takes))
  {
    Exchange(region, ship.goods.takes, ship.goods.brings);
    ship.traded = true;
  }
  m_stream.Traded(*this, _ship, ship.traded, ship.goods);
  if (ship.traded)
  {
    m_discoverySites.FoundAtHome(*this, ship.empire, CommonLogic::DiscoveryRecord::Half);
  }
}

CommonLogic::OutpostState Universe::StateOf(const Outpost& _outpost) const
{
  CommonLogic::OutpostState state = _outpost.State();
  if (_outpost.SettlementOf().index < m_world.SettlementCount())
  {
    const Settlement& settlement = m_world.SettlementAt(_outpost.SettlementOf());
    state.atHome = settlement.kind == CommonLogic::SettlementKind::Home;
    for (std::size_t index = 0; index < state.researched.size(); ++index)
    {
      state.researched[index] = IsUnlocked(settlement.empire, static_cast<CommonLogic::ResearchItem>(index));
    }
  }
  // What the Shipyard's rules read (SA.3, ADR-034): its queue's length and the berths in use.
  if (&_outpost >= m_outposts.data() && &_outpost < m_outposts.data() + m_outposts.size())
  {
    const auto index = static_cast<std::uint32_t>(&_outpost - m_outposts.data());
    state.shipQueueLength = static_cast<std::int32_t>(m_shipyards.at(index).queue.size());
    state.berthsUsed = BerthsUsed(index);
  }
  return state;
}

CommonLogic::PlaceId Universe::RegionOf(const Outpost& _outpost) const
{
  return _outpost.SettlementOf().index < m_world.SettlementCount() ? m_world.SettlementAt(_outpost.SettlementOf()).region
                                                                   : CommonLogic::PlaceId{UINT16_MAX};
}

std::vector<Share> Universe::SharesOf(const Outpost& _outpost) const
{
  const CommonLogic::PlaceId region = RegionOf(_outpost);
  const std::uint32_t materials = StoreOf(region, CommonLogic::Resource::Materials).value_or(0);
  const std::uint32_t propellant = StoreOf(region, CommonLogic::Resource::Propellant).value_or(0);
  // Every works of a kind adds its level's rate (D392). At home it makes that times its field's
  // richness at the ground's last step, times its run's rate, and nothing with no run going, on the move
  // or under a foot that moves (D378, D384; C-59). A colony's works make the plain rate (D375).
  const Ground* const ground = _outpost.GroundOf();
  const auto made = [&](const Outpost::Working& _works, CommonLogic::ModuleKind _kind, std::int64_t _plain)
  {
    if (ground == nullptr)
    {
      return _plain;
    }
    const WorksPlacement* const placed = ground->PlacementAt(_works.site);
    const std::int64_t richness = placed != nullptr ? ground->SteppedRichnessThousandths(placed->field, GoodOf(_kind)) : 0;
    // To the nearest tenth a day.
    constexpr std::int64_t MILLIONTHS = std::int64_t{1000} * 1000;
    return (_plain * richness * ground->RunRateThousandths(_works.site) + MILLIONTHS / 2) / MILLIONTHS;
  };
  std::int64_t mined = 0;
  std::int64_t melted = 0;
  for (const Outpost::Working& works : _outpost.WorkingOf(CommonLogic::ModuleKind::Mine))
  {
    mined += made(works, CommonLogic::ModuleKind::Mine, CommonLogic::MineMaterialsPerDayTenths(works.level));
  }
  for (const Outpost::Working& works : _outpost.WorkingOf(CommonLogic::ModuleKind::IceWorks))
  {
    melted += made(works, CommonLogic::ModuleKind::IceWorks, CommonLogic::IceWorksPropellantPerDayTenths(works.level));
  }
  // The home's own use of propellant stops with its works (D387): it is used only while one makes.
  const bool inUse = ground == nullptr || !_outpost.WorkingOf(CommonLogic::ModuleKind::Mine).empty() ||
                     !_outpost.WorkingOf(CommonLogic::ModuleKind::IceWorks).empty();
  return {Share{materials, mined}, Share{propellant, melted},
          Share{propellant, inUse ? -CommonLogic::OUTPOST_PROPELLANT_USE_PER_DAY * CommonLogic::TENTHS_PER_UNIT : 0}};
}

void Universe::UpdateOutput(std::uint32_t _outpost)
{
  const SettlementId settlement = m_outposts.at(_outpost).SettlementOf();
  std::vector<Share> touched = m_world.SettlementAt(settlement).shares;
  std::vector<Share> shares = SharesOf(m_outposts[_outpost]);
  touched.insert(touched.end(), shares.begin(), shares.end());
  m_world.SetShares(settlement, std::move(shares));
  for (const Share& share : touched)
  {
    UpdateRate(share.pool);
  }
}

CommonLogic::StoreLimits Universe::StoreLimitsOf(CommonLogic::PlaceId _region, CommonLogic::Resource _resource) const
{
  CommonLogic::StoreLimits limits = CommonLogic::CommandStore(_resource);
  for (const Outpost& outpost : m_outposts)
  {
    if (RegionOf(outpost) == _region)
    {
      const CommonLogic::StoreLimits depot = CommonLogic::DepotStore(_resource, outpost.Level(CommonLogic::ModuleKind::Depot));
      limits.limitTenths += depot.limitTenths;
      limits.reserveTenths += depot.reserveTenths;
    }
  }
  return limits;
}

void Universe::UpdateStores(CommonLogic::PlaceId _region)
{
  for (const CommonLogic::Resource resource : {CommonLogic::Resource::Materials, CommonLogic::Resource::Propellant})
  {
    if (const std::optional<std::uint32_t> store = StoreOf(_region, resource))
    {
      const CommonLogic::StoreLimits limits = StoreLimitsOf(_region, resource);
      PoolState& state = m_pools[*store];
      state.reserveTenths = limits.reserveTenths;
      state.pool.SetLimit(m_now, limits.limitTenths);
      Predict(*store);
    }
  }
}

void Universe::Pay(std::uint32_t _pool, std::int64_t _priceTenths)
{
  if (_priceTenths > 0)
  {
    m_pools.at(_pool).pool.Add(m_now, -_priceTenths);
    Predict(_pool);
  }
}

void Universe::Refund(std::uint32_t _pool, std::int64_t _refundTenths)
{
  if (_refundTenths > 0)
  {
    m_pools.at(_pool).pool.Add(m_now, _refundTenths);
    Predict(_pool);
  }
}

bool Universe::StoreIsFull(CommonLogic::PlaceId _region, CommonLogic::Resource _resource) const
{
  const std::optional<std::uint32_t> store = StoreOf(_region, _resource);
  return store.has_value() && PoolAmountTenths(*store) >= PoolLimitTenths(*store);
}

bool Universe::CanPayAboveReserve(std::uint32_t _pool, std::int64_t _priceTenths) const
{
  return PoolAmountTenths(_pool) - PoolReserveTenths(_pool) >= _priceTenths;
}

std::optional<SettlementId> Universe::AddSettlement(CommonLogic::EmpireId _empire, CommonLogic::BodyId _body, CommonLogic::PlaceId _region,
                                                    CommonLogic::SettlementKind _kind, std::vector<Share> _shares)
{
  if (_region.index >= m_world.PlaceCount())
  {
    return std::nullopt;
  }
  const std::span<const std::uint32_t> kept = m_world.PoolsOf(_region);
  if (!std::ranges::all_of(_shares, [&](const Share& _share) { return std::ranges::binary_search(kept, _share.pool); }))
  {
    return std::nullopt;
  }
  const std::optional<SettlementId> settlement = m_world.AddSettlement(_empire, _body, _region, _kind, std::move(_shares));
  if (settlement.has_value())
  {
    UpdateRates(*settlement);
  }
  return settlement;
}

CommonLogic::PlaceId Universe::AddRegion(CommonLogic::EmpireId _empire, CommonLogic::BodyId _body)
{
  const CommonLogic::PlaceId region = m_world.AddRegion(_empire, _body);
  m_governors.emplace_back(region);
  const CommonLogic::SimTime summary =
    CommonLogic::NextOnTheHour(m_now, CommonLogic::SimDuration::Hours(CommonLogic::SUMMARY_INTERVAL_HOURS));
  static_cast<void>(m_queue.Schedule(m_now, summary, EventKind::Summary, region.index, 0));
  return region;
}

const Governor* Universe::GovernorOf(CommonLogic::PlaceId _region) const noexcept
{
  const auto found = std::ranges::find(m_governors, _region, &Governor::Region);
  return found == m_governors.end() ? nullptr : &*found;
}

Governor* Universe::GovernorFor(CommonLogic::PlaceId _region) noexcept
{
  const auto found = std::ranges::find(m_governors, _region, &Governor::Region);
  return found == m_governors.end() ? nullptr : &*found;
}

Governor* Universe::GovernorOfPool(std::uint32_t _pool) noexcept
{
  for (Governor& governor : m_governors)
  {
    if (std::ranges::binary_search(m_world.PoolsOf(governor.Region()), _pool))
    {
      return &governor;
    }
  }
  return nullptr;
}

void Universe::Assess(CommonLogic::PlaceId _region)
{
  if (Governor* governor = GovernorFor(_region); governor != nullptr)
  {
    governor->Assess(*this);
  }
}

void Universe::AssessAll()
{
  for (std::size_t index = 0; index < m_governors.size(); ++index)
  {
    m_governors[index].Assess(*this);
  }
}

std::optional<std::uint32_t> Universe::AddConvoy(Convoy _convoy)
{
  const std::optional<SettlementId> from = m_world.SettlementAtBody(_convoy.from);
  const std::optional<SettlementId> to = m_world.SettlementAtBody(_convoy.to);
  if (!from.has_value() || !to.has_value() || m_world.SettlementAt(*from).empire != _convoy.empire ||
      m_world.SettlementAt(*to).empire != _convoy.empire || _convoy.loadedTenths < 0 || _convoy.cargoTenths < 0)
  {
    return std::nullopt;
  }
  const auto keeps = [&](SettlementId _settlement, std::uint32_t _pool)
  { return std::ranges::binary_search(m_world.PoolsOf(m_world.SettlementAt(_settlement).region), _pool); };
  if (!keeps(*from, _convoy.fromPool) || !keeps(*to, _convoy.toPool))
  {
    return std::nullopt;
  }
  const std::optional<CommonLogic::Flight> flight = CommonLogic::PlanFlight(m_world.System(), _convoy.from, _convoy.to, _convoy.departure,
                                                                            CommonLogic::FlightProfile{_convoy.thrustMilliG, std::nullopt});
  if (!flight.has_value())
  {
    return std::nullopt;
  }

  const auto index = static_cast<std::uint32_t>(m_convoys.size());
  _convoy.flightArrival = flight->arrival;
  _convoy.arrival = flight->arrival;
  _convoy.stoodOff = false;
  _convoy.turnedBack = false;
  if (_convoy.departure >= m_now)
  {
    _convoy.state = ConvoyState::Waiting;
    m_convoys.push_back(_convoy);
    static_cast<void>(m_queue.Schedule(m_now, _convoy.departure, EventKind::ConvoyDeparts, index, _convoy.departure.InMilliseconds()));
    return index;
  }

  // It left before now: it is loaded and on its way.
  if (_convoy.arrival <= m_now)
  {
    return std::nullopt;
  }
  _convoy.state = ConvoyState::InFlight;
  m_convoys.push_back(_convoy);
  static_cast<void>(m_queue.Schedule(m_now, _convoy.arrival, EventKind::ConvoyArrives, index, _convoy.arrival.InMilliseconds()));
  return index;
}

bool Universe::AddRoute(ConvoyRoute _route)
{
  if (_route.intervalDays <= 0 || _route.next < m_now)
  {
    return false;
  }
  const auto index = static_cast<std::uint32_t>(m_routes.size());
  m_routes.push_back(_route);
  static_cast<void>(m_queue.Schedule(m_now, _route.next, EventKind::RouteDue, index, _route.next.InMilliseconds()));
  return true;
}

void Universe::AddTraderPort(CommonLogic::BodyId _body)
{
  if (IsTraderPort(_body))
  {
    return;
  }
  if (m_traderPorts.empty())
  {
    const CommonLogic::SimTime call =
      CommonLogic::NextOnTheHour(m_now, CommonLogic::SimDuration::Days(CommonLogic::TRADER_CALL_INTERVAL_DAYS));
    static_cast<void>(m_queue.Schedule(m_now, call, EventKind::TraderCalls, 0, 0));
  }
  m_traderPorts.insert(std::ranges::lower_bound(m_traderPorts, _body), _body);
}

bool Universe::IsTraderPort(CommonLogic::BodyId _body) const noexcept
{
  return std::ranges::binary_search(m_traderPorts, _body);
}

std::int32_t Universe::BuyOffsPaidTo(const BuyOffPayee& _payee) const noexcept
{
  const auto tally = std::ranges::find(m_buyOffTallies, _payee, &BuyOffTally::payee);
  return tally == m_buyOffTallies.end() ? 0 : tally->payments;
}

void Universe::CountBuyOff(const BuyOffPayee& _payee)
{
  const auto tally = std::ranges::find(m_buyOffTallies, _payee, &BuyOffTally::payee);
  if (tally == m_buyOffTallies.end())
  {
    m_buyOffTallies.push_back(BuyOffTally{_payee, 1});
    return;
  }
  ++tally->payments;
}

void Universe::Deliver(std::uint32_t _pool, std::int64_t _amountTenths)
{
  m_pools.at(_pool).pool.Add(m_now, _amountTenths);
  Predict(_pool);
  if (Governor* governor = GovernorOfPool(_pool); governor != nullptr && _amountTenths > 0)
  {
    governor->Delivered(*this, _pool);
  }

  // Its governor looks again once the event that delivered it is over.
  if (const Governor* governor = GovernorOfPool(_pool); governor != nullptr)
  {
    static_cast<void>(m_queue.Schedule(m_now, m_now, EventKind::Reassess, governor->Region().index, 0));
  }
}

bool Universe::IsPoolLow(std::uint32_t _pool) const
{
  return m_pools.at(_pool).low;
}

bool Universe::IsPoolEmpty(std::uint32_t _pool) const
{
  return m_pools.at(_pool).empty;
}

bool Universe::ScheduleDelivery(std::uint32_t _pool, CommonLogic::SimTime _time, std::int64_t _amountTenths)
{
  return _pool < m_pools.size() && m_queue.Schedule(m_now, _time, EventKind::PoolDelivery, _pool, _amountTenths).has_value();
}

bool Universe::ScheduleRateChange(std::uint32_t _pool, CommonLogic::SimTime _time, std::int64_t _ratePerDayTenths)
{
  return _pool < m_pools.size() && m_queue.Schedule(m_now, _time, EventKind::PoolRate, _pool, _ratePerDayTenths).has_value();
}

NeuronCore::SaveArchive Universe::Save() const
{
  // Serialize is one function for both directions, so it is not const. Writing reads the fields
  // and changes none, but a copy says so without a cast.
  Universe copy = *this;
  auto archive = NeuronCore::SaveArchive::ForWriting();
  copy.Serialize(archive);
  return archive;
}

std::optional<Universe> Universe::Load(NeuronCore::SaveArchive& _archive)
{
  if (!_archive.IsReading())
  {
    return std::nullopt;
  }

  Universe universe;
  universe.Serialize(_archive);
  if (!_archive.IsGood() || !_archive.AtEnd() || !universe.IsConsistent())
  {
    return std::nullopt;
  }
  // What a guard gains by being dug in is not saved: it is what each outpost's Defences give (SA.3).
  for (std::uint32_t outpost = 0; outpost < universe.m_outposts.size(); ++outpost)
  {
    universe.UpdateDugIn(outpost);
    // A lifted home reports the ground it was given (C-58).
    if (universe.m_loadedFormat < WORKS_UNIVERSE_FORMAT && universe.m_outposts[outpost].GroundOf() != nullptr)
    {
      universe.ReportOutposts(universe.RegionOf(universe.m_outposts[outpost]));
    }
  }
  return universe;
}

std::uint64_t Universe::StateHash() const
{
  return Save().ContentHash();
}

void Universe::PoolState::Serialize(NeuronCore::SaveArchive& _archive)
{
  pool.Serialize(_archive);
  _archive.Value(resource);
  _archive.Value(reserveTenths);
  _archive.Value(baseRatePerDayTenths);
  _archive.Value(low);
  _archive.Value(empty);
  SerializeOptionalHandle(_archive, lowEvent);
  SerializeOptionalHandle(_archive, emptyEvent);
}

void Universe::Serialize(NeuronCore::SaveArchive& _archive)
{
  _archive.Expect(SAVE_MAGIC);
  std::uint32_t version = UNIVERSE_FORMAT;
  _archive.Value(version);
  if (version < OLDEST_UNIVERSE_FORMAT || version > UNIVERSE_FORMAT || (!_archive.IsReading() && version != UNIVERSE_FORMAT))
  {
    _archive.Fail();
  }
  if (!_archive.IsGood())
  {
    return;
  }
  if (_archive.IsReading())
  {
    m_loadedFormat = version;
  }

  m_now.Serialize(_archive);
  _archive.Value(m_delayScaleHundredths);
  m_random.Serialize(_archive);
  m_queue.Serialize(_archive);

  std::uint64_t poolCount = m_pools.size();
  _archive.Count(poolCount, POOL_BYTES);
  if (_archive.IsReading())
  {
    if (!_archive.IsGood())
    {
      return;
    }
    m_pools.assign(static_cast<std::size_t>(poolCount), PoolState{});
  }
  for (PoolState& state : m_pools)
  {
    state.Serialize(_archive);
  }

  m_world.Serialize(_archive, version);
  if (!SerializeItems(_archive, m_governors, GOVERNOR_BYTES) || !SerializeItems(_archive, m_convoys, CONVOY_BYTES) ||
      !SerializeItems(_archive, m_routes, ROUTE_BYTES))
  {
    return;
  }
  std::uint64_t ports = m_traderPorts.size();
  _archive.Count(ports, PORT_BYTES);
  if (_archive.IsReading())
  {
    if (!_archive.IsGood())
    {
      return;
    }
    m_traderPorts.assign(static_cast<std::size_t>(ports), CommonLogic::BodyId{});
  }
  for (CommonLogic::BodyId& port : m_traderPorts)
  {
    _archive.Value(port.index);
  }
  if (!SerializeItems(_archive, m_operations, OPERATION_BYTES))
  {
    return;
  }

  // Universe format 9: the buy-offs paid to each payee (D61, ADR-006).
  std::uint64_t tallies = m_buyOffTallies.size();
  _archive.Count(tallies, BUY_OFF_TALLY_BYTES);
  if (_archive.IsReading())
  {
    if (!_archive.IsGood())
    {
      return;
    }
    m_buyOffTallies.assign(static_cast<std::size_t>(tallies), BuyOffTally{});
  }
  for (BuyOffTally& tally : m_buyOffTallies)
  {
    _archive.Value(tally.payee.empire.index);
    bool hasBase = tally.payee.base.has_value();
    _archive.Value(hasBase);
    std::uint16_t base = tally.payee.base.value_or(CommonLogic::BodyId{}).index;
    _archive.Value(base);
    _archive.Value(tally.payments);
    if (_archive.IsReading())
    {
      tally.payee.base = hasBase ? std::optional<CommonLogic::BodyId>{CommonLogic::BodyId{base}} : std::nullopt;
      if (tally.payments < 1)
      {
        _archive.Fail();
        return;
      }
    }
  }

  // Universe format 12, as SA.4 extends it: the opportunity stream (D120, ADR-033).
  m_stream.Serialize(_archive);
  if (!_archive.IsGood())
  {
    return;
  }

  // Universe format 12: the bases, their modules and their queues (SA.1, ADR-029); from format 15, a
  // queued build's site and the works beyond the first of their kinds (D392, ADR-084).
  std::uint64_t outposts = m_outposts.size();
  _archive.Count(outposts, OUTPOST_BYTES);
  if (_archive.IsReading())
  {
    if (!_archive.IsGood())
    {
      return;
    }
    m_outposts.assign(static_cast<std::size_t>(outposts), Outpost{});
  }
  for (Outpost& outpost : m_outposts)
  {
    outpost.Serialize(_archive, version);
  }
  if (!_archive.IsGood())
  {
    return;
  }
  // Lifted from before the ground (C-58, ADR-086): the home is given the first expedition's.
  if (_archive.IsReading() && version < WORKS_UNIVERSE_FORMAT)
  {
    for (std::uint32_t index = 0; index < m_outposts.size(); ++index)
    {
      const SettlementId settlement = m_outposts[index].SettlementOf();
      if (settlement.index < m_world.SettlementCount() && m_world.SettlementAt(settlement).kind == CommonLogic::SettlementKind::Home)
      {
        GiveGround(index, CommonLogic::LIFTED_RUN);
      }
    }
  }

  // Universe format 12 as SA.3 extends it: the Shipyards' queues, one for each outpost, the ships and
  // the surveys (ADR-032).
  if (!SerializeItems(_archive, m_shipyards, SHIPYARD_BYTES))
  {
    return;
  }
  std::uint64_t ships = m_ships.size();
  _archive.Count(ships, SHIP_BYTES);
  if (_archive.IsReading())
  {
    if (!_archive.IsGood())
    {
      return;
    }
    m_ships.assign(static_cast<std::size_t>(ships), Ship{});
  }
  for (Ship& ship : m_ships)
  {
    ship.Serialize(_archive, m_world.System());
  }
  if (!SerializeItems(_archive, m_surveys, SURVEY_BYTES))
  {
    return;
  }

  // Universe format 12, extended by SA.2: each empire's research and its Lab's queue (ADR-031).
  if (!SerializeItems(_archive, m_research, RESEARCH_BYTES))
  {
    return;
  }

  // Universe format 12, extended by research orders: each place's research reading, a presence byte
  // a place (ADR-031, ADR-006). A save from before them ends here, and its views have none.
  if (!_archive.IsReading() || !_archive.AtEnd())
  {
    m_world.SerializeResearchReadings(_archive);
  }

  // Universe format 14, extended by SB.3: the colonies and the settlers under the charter, at the very
  // end (ADR-006, ADR-054), by SB.4: the supply rules of other regions and the freighters' hauls, and by
  // SB.6: the governors' requests (ADR-059) and the seats' readings of them (ADR-061), and by SB.7: the
  // new governors on their way (ADR-064). It is written only once there is one, and read only when
  // bytes are left there, so a save without any, a lifted stage-A save among them, keeps every byte as
  // it was.
  // D418's raid sources follow the passages the same way, which are written, empty, before them (ADR-090).
  // The raiders' bases follow the raid sources the same way, where the universe keeps them.
  // The sites of the missing radio follow the bases the same way, where the universe keeps them, and
  // the seats' readings of their records with them.
  // What the regions' guard ships do by themselves, and the escorts, follow the chronicles the same way.
  const bool discoverySites = m_discoverySites.IsKept();
  const bool guardOrders = !m_guardOrders.empty();
  const bool raiderBases = m_raiderBases.IsKept() || discoverySites;
  const bool raidSources = m_world.KnowsRaidSources() || raiderBases;
  const bool colonies = !m_colonies.empty() || !m_charters.empty() || !m_supplyRules.empty() || !m_hauls.empty() || !m_requests.empty() ||
                        !m_passages.empty() || raidSources;
  if (_archive.IsReading() ? _archive.IsGood() && !_archive.AtEnd() : colonies)
  {
    // Stage A's saves hold no colonies (SB.2).
    if (version <= STAGE_A_UNIVERSE_FORMAT)
    {
      _archive.Fail();
      return;
    }
    if (!SerializeItems(_archive, m_colonies, COLONY_BYTES) || !SerializeItems(_archive, m_charters, CHARTER_BYTES) ||
        !SerializeItems(_archive, m_supplyRules, SUPPLY_RULE_BYTES) || !SerializeItems(_archive, m_hauls, HAUL_BYTES) ||
        !SerializeItems(_archive, m_requests, REQUEST_BYTES))
    {
      return;
    }
    // The seats' readings of the requests go with them (ADR-061).
    m_world.SerializeRequestReadings(_archive);
    // SB.7's new governors on their way (ADR-064); a save from before them ends here.
    if ((!_archive.IsReading() || (_archive.IsGood() && !_archive.AtEnd())) && !SerializeItems(_archive, m_passages, PASSAGE_BYTES))
    {
      return;
    }
    // The raid sources, last (ADR-090): a save from before them ends here.
    if (_archive.IsReading() ? _archive.IsGood() && !_archive.AtEnd() : raidSources)
    {
      m_world.SerializeRaidSources(_archive);
    }
    // The raiders' bases, last: a save from before them ends here.
    if (_archive.IsReading() ? _archive.IsGood() && !_archive.AtEnd() : raiderBases)
    {
      m_raiderBases.Serialize(_archive);
    }
    // The sites of the missing radio, last: a save from before them ends here.
    if (_archive.IsReading() ? _archive.IsGood() && !_archive.AtEnd() : discoverySites)
    {
      m_discoverySites.Serialize(_archive);
      m_world.SerializeDiscoveries(_archive);
    }
    // The chronicles, last: a save from before them ends here.
    if (_archive.IsReading() ? _archive.IsGood() && !_archive.AtEnd() : m_world.KeepsChronicle() || guardOrders)
    {
      m_world.SerializeChronicles(_archive);
    }
    // The guard ships' rules, last: a save from before them ends here.
    if ((_archive.IsReading() ? _archive.IsGood() && !_archive.AtEnd() : guardOrders) &&
        (!SerializeItems(_archive, m_guardOrders, GUARD_ORDER_BYTES) || !SerializeItems(_archive, m_escorts, ESCORT_BYTES)))
    {
      return;
    }
  }
  if (_archive.IsReading() && _archive.IsGood())
  {
    if (!m_world.KnowsRaidSources())
    {
      m_world.MendRaidSources(m_now);
    }
  }
  if (_archive.IsReading())
  {
    for (const Colony& colony : m_colonies)
    {
      m_world.Govern(colony.region);
    }
    // A lifted home's works make by their fields and their runs from now (C-59), once every store is read.
    if (_archive.IsGood() && version < WORKS_UNIVERSE_FORMAT)
    {
      for (std::uint32_t index = 0; index < m_outposts.size(); ++index)
      {
        if (m_outposts[index].GroundOf() != nullptr)
        {
          UpdateOutput(index);
        }
      }
    }
  }
}

bool Universe::IsConsistent() const
{
  if (m_delayScaleHundredths < 0)
  {
    return false;
  }

  if (!m_world.IsConsistent(m_now))
  {
    return false;
  }

  // A governor reports on stores that exist, and a settlement's shares are of its region's stores.
  const std::size_t poolCount = m_pools.size();
  for (std::size_t place = 0; place < m_world.PlaceCount(); ++place)
  {
    if (std::ranges::any_of(m_world.PoolsOf(CommonLogic::PlaceId{static_cast<std::uint16_t>(place)}),
                            [poolCount](std::uint32_t _pool) { return _pool >= poolCount; }))
    {
      return false;
    }
  }
  for (const Settlement& settlement : m_world.Settlements())
  {
    const std::span<const std::uint32_t> kept = m_world.PoolsOf(settlement.region);
    if (!std::ranges::all_of(settlement.shares, [&](const Share& _share) { return std::ranges::binary_search(kept, _share.pool); }))
    {
      return false;
    }
  }

  // Every event is for something that exists; every sensor has its one next sweep, every message on
  // its way its one delivery, and every order being carried out its one moment of being done.
  const CommonLogic::SimTime now = m_now;
  std::vector<std::uint32_t> sweeps(m_world.SensorCount(), 0);
  std::size_t deliveries = 0;
  std::size_t ordersDone = 0;
  const std::size_t forceCount = m_world.ForceCount();
  const std::size_t settlementCount = m_world.SettlementCount();
  std::vector<std::uint8_t> arrivals(forceCount, 0); // a pending arrival for the force's own flight
  std::vector<std::uint8_t> clocks(settlementCount, 0);
  std::vector<std::uint8_t> resumes(settlementCount, 0);
  std::vector<std::uint8_t> shadowReturns(forceCount, 0); // a pending return for the shadow's own trip
  std::vector<std::uint8_t> convoyArrivals(m_convoys.size(), 0);
  std::vector<std::uint32_t> routesDue(m_routes.size(), 0);
  std::vector<std::uint32_t> summaries(m_governors.size(), 0);
  // Each colony's governor, and each other region's with a supply rule, has one look pending (SB.5, SB.4).
  std::vector<std::uint32_t> looks(m_world.PlaceCount(), 0);
  std::vector<std::vector<std::uint8_t>> buildsDone(m_governors.size());
  for (std::size_t index = 0; index < m_governors.size(); ++index)
  {
    buildsDone[index].assign(m_governors[index].Builds().size(), 0);
  }
  std::size_t traderCalls = 0;
  // For each outpost, the completions pending for each build of its queue.
  std::vector<std::vector<std::uint8_t>> modulesBuilt(m_outposts.size());
  for (std::size_t index = 0; index < m_outposts.size(); ++index)
  {
    modulesBuilt[index].assign(m_outposts[index].Queue().size(), 0);
  }
  // For each Shipyard, its completion pending; for each ship, its arrival and its founding (SA.3).
  std::vector<std::uint8_t> shipsBuilt(m_shipyards.size(), 0);
  std::vector<std::uint8_t> shipArrivals(m_ships.size(), 0);
  std::vector<std::uint8_t> foundings(m_ships.size(), 0);
  std::vector<std::uint8_t> looksPending(m_ships.size(), 0);
  // For each request, its light pending at the seat (SB.6).
  std::vector<std::uint8_t> requestsHeard(m_requests.size(), 0);
  std::vector<std::uint8_t> requestsTaken(m_requests.size(), 0);
  OpportunityStream::PendingEvents opportunityEvents = m_stream.NoEventsYet();
  // For each empire's research, the completions pending of the item under way.
  std::vector<std::uint8_t> researchDone(m_research.size(), 0);
  // For each outpost on its ground, its next step pending (C-58).
  std::vector<std::uint8_t> groundSteps(m_outposts.size(), 0);
  RaiderBases::PendingEvents raiderBaseEvents;
  DiscoverySites::PendingEvents inspectionEvents;
  const auto governorIndex = [this](std::uint32_t _subject) -> std::optional<std::size_t>
  {
    const auto found =
      std::ranges::find(m_governors, _subject, [](const Governor& _governor) { return std::uint32_t{_governor.Region().index}; });
    return found == m_governors.end() ? std::nullopt : std::optional<std::size_t>{static_cast<std::size_t>(found - m_governors.begin())};
  };
  const auto at = [](std::int64_t _milliseconds) { return CommonLogic::SimTime::Milliseconds(_milliseconds); };
  const bool eventsValid = m_queue.AllOf(
    [&](const Event& _event)
    {
      if (_event.time < now)
      {
        return false;
      }
      switch (_event.kind)
      {
      case EventKind::PoolDelivery:
      case EventKind::PoolRate:
      case EventKind::PoolLow:
      case EventKind::PoolEmpty:
        return _event.subject < poolCount;
      case EventKind::SensorSweep:
        return _event.subject < sweeps.size() && ++sweeps[_event.subject] == 1;
      case EventKind::MessageDelivery:
        ++deliveries;
        return _event.subject <= UINT16_MAX && _event.value >= 0 &&
               m_world.IsOnItsWay(CommonLogic::PlaceId{static_cast<std::uint16_t>(_event.subject)},
                                  static_cast<std::uint64_t>(_event.value));
      case EventKind::OrderDone:
        ++ordersDone;
        return _event.subject <= UINT16_MAX && _event.value >= 0 &&
               m_world.IsCarryingOut(CommonLogic::PlaceId{static_cast<std::uint16_t>(_event.subject)},
                                     static_cast<std::uint64_t>(_event.value));
      // These may be stale, for a flight replaced or a clock restarted; they are checked as they fire.
      case EventKind::ForceArrives:
        if (_event.subject < forceCount)
        {
          const std::optional<CommonLogic::Flight>& flight =
            m_world.ForceAt(CommonLogic::ForceId{static_cast<std::uint16_t>(_event.subject)}).flight;
          arrivals[_event.subject] |= static_cast<std::uint8_t>(flight.has_value() && flight->arrival == at(_event.value));
          return true;
        }
        return false;
      case EventKind::SiegeFalls:
        if (_event.subject < settlementCount)
        {
          clocks[_event.subject] |= static_cast<std::uint8_t>(
            m_world.SettlementAt(SettlementId{static_cast<std::uint16_t>(_event.subject)}).siegeSince == at(_event.value));
          return true;
        }
        return false;
      case EventKind::OutputResumes:
        if (_event.subject < settlementCount)
        {
          resumes[_event.subject] |= static_cast<std::uint8_t>(
            m_world.SettlementAt(SettlementId{static_cast<std::uint16_t>(_event.subject)}).outputStoppedUntil == at(_event.value));
          return true;
        }
        return false;
      // A governor's events are for a governor and, where they name one, a situation it raised; an
      // act-by or a decision may since have been overtaken, and is checked as it fires.
      case EventKind::ActBy:
      case EventKind::ResponseApplies:
      case EventKind::Reassess:
      case EventKind::Summary:
      {
        const std::optional<std::size_t> governor = governorIndex(_event.subject);
        if (!governor.has_value() || _event.value < 0)
        {
          return false;
        }
        const std::size_t situations = m_governors[*governor].Situations().size();
        switch (_event.kind)
        {
        case EventKind::ActBy:
          return static_cast<std::uint64_t>(_event.value) < situations;
        case EventKind::ResponseApplies:
          return static_cast<std::uint64_t>(_event.value / RESPONSE_SLOTS) < situations;
        case EventKind::Summary:
          return ++summaries[*governor] == 1;
        default:
          return true;
        }
      }
      case EventKind::ShadowMeets:
        return _event.subject < forceCount;
      case EventKind::ShadowReturns:
        if (_event.subject < forceCount)
        {
          const std::optional<Force::Shadowing>& shadowing =
            m_world.ForceAt(CommonLogic::ForceId{static_cast<std::uint16_t>(_event.subject)}).shadowing;
          shadowReturns[_event.subject] |= static_cast<std::uint8_t>(shadowing.has_value() && shadowing->back == at(_event.value));
          return true;
        }
        return false;
      case EventKind::Scuttle:
        return _event.subject < settlementCount;
      case EventKind::ConvoyDeparts:
        return _event.subject < m_convoys.size();
      case EventKind::ConvoyArrives:
        if (_event.subject < m_convoys.size())
        {
          convoyArrivals[_event.subject] |= static_cast<std::uint8_t>(m_convoys[_event.subject].arrival == at(_event.value));
          return true;
        }
        return false;
      case EventKind::RouteDue:
        return _event.subject < m_routes.size() && m_routes[_event.subject].next == at(_event.value) && ++routesDue[_event.subject] == 1;
      case EventKind::TraderCalls:
        return ++traderCalls == 1;
      // An operation's step is checked against the operation, which holds its handle; a build's
      // completion is of a build not yet finished, once.
      case EventKind::OperationStep:
        return _event.subject < m_operations.size() && _event.value >= 0 && _event.value < OPERATION_STEP_COUNT;
      case EventKind::BuildDone:
      {
        const std::optional<std::size_t> governor = governorIndex(_event.subject);
        if (!governor.has_value() || _event.value < 0 || static_cast<std::uint64_t>(_event.value) >= buildsDone[*governor].size())
        {
          return false;
        }
        const auto build = static_cast<std::size_t>(_event.value);
        return !m_governors[*governor].Builds()[build].finished && ++buildsDone[*governor][build] == 1;
      }
      // A module's completion is of a build under way at its outpost, due then, once.
      case EventKind::ModuleBuilt:
      {
        const std::optional<ModuleBuiltValue> built = ModuleBuiltValue::Decode(_event.value);
        if (_event.subject >= m_outposts.size() || !built.has_value())
        {
          return false;
        }
        // Of the build of the module its value names, by its kind and, for a works beyond the first,
        // its site (D392).
        const Outpost& outpost = m_outposts[_event.subject];
        const std::int32_t site = outpost.BuildSite(built->kind, built->site);
        const std::span<const QueuedBuild> queue = outpost.Queue();
        const auto due = std::ranges::find_if(queue, [&](const QueuedBuild& _build)
                                              { return _build.kind == built->kind && _build.site == site && _build.done == _event.time; });
        return due != queue.end() && ++modulesBuilt[_event.subject][static_cast<std::size_t>(due - queue.begin())] == 1;
      }
      // A ship's completion is of the first ship of its Shipyard, which holds its handle; an arrival
      // and a founding are of a ship flying or founding then, once (SA.3).
      case EventKind::ShipBuilt:
      {
        if (_event.subject >= m_shipyards.size() || m_shipyards[_event.subject].queue.empty())
        {
          return false;
        }
        const ShipOrder& first = m_shipyards[_event.subject].queue.front();
        return first.completion == _event.Handle() && _event.value == ShipBuiltValue(first) && ++shipsBuilt[_event.subject] == 1;
      }
      case EventKind::ShipArrives:
      {
        if (_event.subject >= m_ships.size())
        {
          return false;
        }
        const Ship& ship = m_ships[_event.subject];
        return ship.state == ShipState::Flying && ship.flight.has_value() && ship.flight->arrival == at(_event.value) &&
               _event.time == at(_event.value) && ++shipArrivals[_event.subject] == 1;
      }
      case EventKind::FoundingDone:
      {
        if (_event.subject >= m_ships.size())
        {
          return false;
        }
        const Ship& ship = m_ships[_event.subject];
        return ship.state == ShipState::Founding && ship.foundingDone == at(_event.value) && _event.time == at(_event.value) &&
               ++foundings[_event.subject] == 1;
      }
      // A buoy on watch has its one look pending, no later than its watch ends (D432).
      case EventKind::BuoyLooks:
      {
        if (_event.subject >= m_ships.size())
        {
          return false;
        }
        const Ship& ship = m_ships[_event.subject];
        return ship.state == ShipState::Watching && ship.foundingDone == at(_event.value) && _event.time <= at(_event.value) &&
               ++looksPending[_event.subject] == 1;
      }
      // A region with a rule, a colony's among them, has its one look pending (SB.5, SB.4).
      // A request on its way is heard once, when its light reaches the seat (SB.6).
      case EventKind::RequestHeard:
        return _event.subject < m_requests.size() && m_requests[_event.subject].state == CommonLogic::RequestState::OnItsWay &&
               _event.time == m_requests[_event.subject].heard && ++requestsHeard[_event.subject] == 1;
      // A request its governor takes unanswered is taken once, after the seat's time to answer (D431).
      case EventKind::RequestTaken:
        return _event.subject < m_requests.size() && CommonLogic::IsTakenUnanswered(m_requests[_event.subject]) &&
               m_requests[_event.subject].answer != CommonLogic::RequestAnswer::Taken &&
               _event.time > CommonLogic::AnswerUntil(m_requests[_event.subject]) && ++requestsTaken[_event.subject] == 1;
      // A region that may relieve hears of a request for reinforcements once (D433).
      case EventKind::ReliefHears:
        return _event.subject < m_requests.size() && m_requests[_event.subject].kind == CommonLogic::RequestKind::Reinforcements &&
               std::ranges::any_of(m_guardOrders, [&](const HeldGuardOrders& _order) { return _order.region.index == _event.value; });
      case EventKind::GovernorLooks:
        return _event.subject < looks.size() && IsLookedAt(CommonLogic::PlaceId{static_cast<std::uint16_t>(_event.subject)}) &&
               ++looks[_event.subject] == 1;
      // An item's completion is of the item under way in its empire's Lab, due then, once.
      case EventKind::ResearchDone:
      {
        const auto found =
          std::ranges::find_if(m_research, [&](const Research& _research) { return _research.Empire().index == _event.subject; });
        if (found == m_research.end() || found->Queue().empty())
        {
          return false;
        }
        const QueuedResearch& underWay = found->Queue().front();
        return static_cast<std::int64_t>(underWay.item) == _event.value && underWay.done == _event.time &&
               ++researchDone[static_cast<std::size_t>(found - m_research.begin())] == 1;
      }
      // The stream's events are of opportunities it holds, in the states they are for (ADR-033).
      case EventKind::OpportunityArises:
      case EventKind::OpportunityOffered:
      case EventKind::OpportunityExpires:
      case EventKind::OpportunityAnswerLands:
        return m_stream.Count(_event, opportunityEvents);
      // Each ground has its one next step pending; a move's end is of a ground (C-58).
      case EventKind::GroundStep:
        return _event.subject < groundSteps.size() && m_outposts[_event.subject].GroundOf() != nullptr &&
               ++groundSteps[_event.subject] == 1;
      case EventKind::GroundMoveEnds:
        return _event.subject < m_outposts.size() && m_outposts[_event.subject].GroundOf() != nullptr;
      case EventKind::RunEnds:
        return _event.subject < m_outposts.size() && m_outposts[_event.subject].GroundOf() != nullptr && _event.time == at(_event.value);
      // The raiders' bases' events are of bases the universe keeps: one launch for the base that
      // stands, and the next base's standing once.
      case EventKind::RaidLaunch:
      case EventKind::RaiderBaseStands:
        return m_raiderBases.Count(*this, _event, raiderBaseEvents);
      // An inspection's end is of an inspection under way, once.
      case EventKind::InspectionDone:
        return m_discoverySites.Count(_event, inspectionEvents);
      }
      return false;
    });
  const bool everySensorSweeps = std::ranges::all_of(sweeps, [](std::uint32_t _count) { return _count == 1; });
  const bool everyGovernorSummarizes = std::ranges::all_of(summaries, [](std::uint32_t _count) { return _count == 1; });
  const bool everyColonyLooks = std::ranges::all_of(m_colonies, [&](const Colony& _colony)
                                                    { return _colony.region.index < looks.size() && looks[_colony.region.index] == 1; }) &&
                                std::ranges::all_of(m_supplyRules, [&](const SupplyRule& _rule)
                                                    { return _rule.region.index < looks.size() && looks[_rule.region.index] == 1; });
  const bool everyRouteIsDue = std::ranges::all_of(routesDue, [](std::uint32_t _count) { return _count == 1; });
  const bool everyGroundSteps = std::ranges::all_of(std::views::iota(std::size_t{0}, m_outposts.size()), [&](std::size_t _index)
                                                    { return (m_outposts[_index].GroundOf() != nullptr) == (groundSteps[_index] == 1); });
  const bool everyRequestIsHeard =
    std::ranges::all_of(std::views::iota(std::size_t{0}, m_requests.size()), [&](std::size_t _index)
                        { return (m_requests[_index].state == CommonLogic::RequestState::OnItsWay) == (requestsHeard[_index] == 1); });
  if (!eventsValid || !everySensorSweeps || !everyGovernorSummarizes || !everyColonyLooks || !everyRouteIsDue || !everyRequestIsHeard ||
      !everyGroundSteps || (traderCalls == 1) != !m_traderPorts.empty() || deliveries != m_world.MessagesInFlight() ||
      ordersDone != m_world.OrdersBeingCarriedOut() || !m_raiderBases.IsConsistent(*this, raiderBaseEvents) ||
      !m_discoverySites.IsConsistent(*this, inspectionEvents))
  {
    return false;
  }

  // The opportunity stream offers to a seat, and is carried out by a region, that exist.
  if (m_stream.IsRunning() && (m_stream.Seat().index >= m_world.SeatCount() || m_stream.Region().index >= m_world.PlaceCount() ||
                               m_world.PlaceAt(m_stream.Region()).kind != PlaceKind::Region))
  {
    return false;
  }
  if (!m_stream.IsConsistent(m_now, m_world.System().BodyCount(), opportunityEvents))
  {
    return false;
  }

  // A living force on its way arrives, a running siege runs out and stopped output resumes.
  for (std::size_t index = 0; index < forceCount; ++index)
  {
    const Force& force = m_world.ForceAt(CommonLogic::ForceId{static_cast<std::uint16_t>(index)});
    if (force.strengthPoints > 0 && force.flight.has_value() && force.flight->arrival > m_now && arrivals[index] == 0)
    {
      return false;
    }
    if (force.shadowing.has_value() && shadowReturns[index] == 0)
    {
      return false;
    }
  }
  for (std::size_t index = 0; index < settlementCount; ++index)
  {
    const Settlement& settlement = m_world.SettlementAt(SettlementId{static_cast<std::uint16_t>(index)});
    if ((settlement.siegeSince.has_value() && clocks[index] == 0) ||
        (settlement.outputStoppedUntil.has_value() && *settlement.outputStoppedUntil > m_now && resumes[index] == 0))
    {
      return false;
    }
  }

  // Every governor is of a region, once, and holds itself together; a convoy runs between stores
  // that exist, and one in flight arrives; a trader port is a body, once.
  for (std::size_t index = 0; index < m_governors.size(); ++index)
  {
    const Governor& governor = m_governors[index];
    if (governor.Region().index >= m_world.PlaceCount() || m_world.PlaceAt(governor.Region()).kind != PlaceKind::Region ||
        governorIndex(governor.Region().index) != index || !governor.IsConsistent(m_now))
    {
      return false;
    }
    for (std::size_t build = 0; build < governor.Builds().size(); ++build)
    {
      if (!governor.Builds()[build].finished && buildsDone[index][build] == 0)
      {
        return false;
      }
    }
  }

  // Every outpost is of a settlement, once, keeps its own rules, and has its one completion pending for
  // each build under way; its settlement's shares are what it makes and uses, and its region's
  // stores have the limits and reserves its Command and Depots give them.
  for (std::size_t index = 0; index < m_outposts.size(); ++index)
  {
    const Outpost& outpost = m_outposts[index];
    if (outpost.SettlementOf().index >= settlementCount || !outpost.IsConsistent(m_now) ||
        std::ranges::any_of(m_outposts.begin(), m_outposts.begin() + static_cast<std::ptrdiff_t>(index),
                            [&](const Outpost& _earlier) { return _earlier.SettlementOf() == outpost.SettlementOf(); }))
    {
      return false;
    }
    for (std::size_t build = 0; build < outpost.Queue().size(); ++build)
    {
      if (outpost.Queue()[build].done.has_value() && modulesBuilt[index][build] == 0)
      {
        return false;
      }
    }
    // Works beyond the first of their kinds stand at home only (D392), and the home alone stands on
    // its ground (C-58).
    const bool home = m_world.SettlementAt(outpost.SettlementOf()).kind == CommonLogic::SettlementKind::Home;
    if ((!outpost.Extras().empty() && !home) || (outpost.GroundOf() != nullptr) != home)
    {
      return false;
    }
    const CommonLogic::PlaceId region = RegionOf(outpost);
    const std::optional<std::uint32_t> materials = StoreOf(region, CommonLogic::Resource::Materials);
    const std::optional<std::uint32_t> propellant = StoreOf(region, CommonLogic::Resource::Propellant);
    if (!materials.has_value() || !propellant.has_value())
    {
      return false;
    }
    const std::vector<Share> shares = SharesOf(outpost);
    const std::vector<Share>& held = m_world.SettlementAt(outpost.SettlementOf()).shares;
    if (held.size() != shares.size() || !std::ranges::equal(held, shares, [](const Share& _a, const Share& _b)
                                                            { return _a.pool == _b.pool && _a.ratePerDayTenths == _b.ratePerDayTenths; }))
    {
      return false;
    }
    for (const auto& [store, resource] :
         {std::pair{*materials, CommonLogic::Resource::Materials}, std::pair{*propellant, CommonLogic::Resource::Propellant}})
    {
      const CommonLogic::StoreLimits limits = StoreLimitsOf(region, resource);
      if (m_pools[store].pool.LimitTenths() != limits.limitTenths || m_pools[store].reserveTenths != limits.reserveTenths)
      {
        return false;
      }
    }
  }

  // Every empire's research is of an empire, once, keeps its own rules, and has its one completion
  // pending for the item under way.
  for (std::size_t index = 0; index < m_research.size(); ++index)
  {
    const Research& research = m_research[index];
    if (!research.IsConsistent(m_now) ||
        std::ranges::any_of(m_research.begin(), m_research.begin() + static_cast<std::ptrdiff_t>(index),
                            [&](const Research& _earlier) { return _earlier.Empire() == research.Empire(); }) ||
        (!research.Queue().empty() && researchDone[index] == 0))
    {
      return false;
    }
  }
  // Every outpost has its Shipyard, whose queue is short enough and has its first ship under way and
  // the rest waiting; every ship is of an outpost and at a body, a guard ship is a force, and one
  // flying or founding has its event pending; every survey is of a body, by a ship (SA.3).
  if (m_shipyards.size() != m_outposts.size())
  {
    return false;
  }
  for (std::size_t index = 0; index < m_shipyards.size(); ++index)
  {
    const std::vector<ShipOrder>& queue = m_shipyards[index].queue;
    if (queue.size() > static_cast<std::size_t>(CommonLogic::SHIPYARD_QUEUE_SLOTS) || (!queue.empty() && shipsBuilt[index] != 1) ||
        std::ranges::any_of(queue.begin() + (queue.empty() ? 0 : 1), queue.end(),
                            [](const ShipOrder& _order) { return _order.completion.has_value(); }))
    {
      return false;
    }
  }
  const std::size_t bodyCount = m_world.System().BodyCount();
  for (std::size_t index = 0; index < m_ships.size(); ++index)
  {
    const Ship& ship = m_ships[index];
    const bool guard = ship.kind == CommonLogic::ShipKind::Guard;
    const bool trader = ship.kind == CommonLogic::ShipKind::Trader;
    const bool flying = ship.state == ShipState::Flying;
    const bool founding = ship.state == ShipState::Founding;
    const bool watching = ship.state == ShipState::Watching;
    const bool trading = ship.errand == CommonLogic::ShipErrand::Trade || ship.errand == CommonLogic::ShipErrand::Leave;
    if (ship.outpost >= m_outposts.size() || ship.body.index >= bodyCount || ship.origin.index >= bodyCount ||
        (guard && !ship.force.has_value()) || (ship.force.has_value() && !guard && !trader) ||
        (ship.force.has_value() && ship.force->index >= forceCount) ||
        (guard && (ship.state != ShipState::Docked || ship.flight.has_value())) || flying != ship.flight.has_value() ||
        (founding || watching) != ship.foundingDone.has_value() || (flying && shipArrivals[index] != 1) ||
        (founding && foundings[index] != 1) || (watching && (looksPending[index] != 1 || ship.kind != CommonLogic::ShipKind::PicketBuoy)) ||
        (founding && ship.kind != CommonLogic::ShipKind::Settler) || (flying && trader != trading))
    {
      return false;
    }
  }
  if (!std::ranges::all_of(m_surveys,
                           [&](const SurveyRecord& _survey)
                           {
                             return _survey.report.body.index < bodyCount && _survey.ship < m_ships.size() &&
                                    _survey.report.surveyed <= m_now && (!_survey.heard.has_value() || *_survey.heard <= m_now);
                           }))
  {
    return false;
  }

  // Every operation holds itself together, and a force away scouting is away on one.
  if (!std::ranges::all_of(m_operations, [&](const Operation& _operation) { return _operation.IsConsistent(*this); }))
  {
    return false;
  }
  for (std::size_t index = 0; index < forceCount; ++index)
  {
    const CommonLogic::ForceId force{static_cast<std::uint16_t>(index)};
    if (m_world.ForceAt(force).scoutingUntil.has_value() &&
        std::ranges::none_of(m_operations, [&](const Operation& _operation)
                             { return _operation.Force() == force && _operation.Phase() == OperationPhase::Away; }))
    {
      return false;
    }
  }
  const auto convoyValid = [&](const Convoy& _convoy)
  {
    return _convoy.fromPool < poolCount && _convoy.toPool < poolCount && _convoy.loadedTenths >= 0 && _convoy.cargoTenths >= 0 &&
           _convoy.state <= ConvoyState::Raided && (!_convoy.spareOf.has_value() || _convoy.spareOf->index < m_world.PlaceCount());
  };
  for (std::size_t index = 0; index < m_convoys.size(); ++index)
  {
    if (!convoyValid(m_convoys[index]) || (m_convoys[index].state == ConvoyState::InFlight && convoyArrivals[index] == 0))
    {
      return false;
    }
  }
  if (!std::ranges::all_of(m_routes, [&](const ConvoyRoute& _route) { return convoyValid(_route.pattern) && _route.intervalDays > 0; }) ||
      std::ranges::adjacent_find(m_traderPorts, std::ranges::greater_equal{}) != m_traderPorts.end())
  {
    return false;
  }

  for (std::size_t index = 0; index < poolCount; ++index)
  {
    const PoolState& state = m_pools[index];
    if (state.pool.Since() > m_now || state.resource > CommonLogic::Resource::Propellant || state.reserveTenths < 0)
    {
      return false;
    }
    const auto predicted = [&](const std::optional<EventHandle>& _handle, EventKind _kind)
    {
      if (!_handle.has_value())
      {
        return true;
      }
      const std::optional<Event> event = m_queue.Find(*_handle);
      return event.has_value() && event->kind == _kind && event->subject == index;
    };
    if (!predicted(state.lowEvent, EventKind::PoolLow) || !predicted(state.emptyEvent, EventKind::PoolEmpty))
    {
      return false;
    }
  }

  // A colony is a region with its governor and its own outpost, founded no later than now; a settler
  // under the charter is a settler, listed once, that has not yet founded (SB.3).
  for (std::size_t index = 0; index < m_colonies.size(); ++index)
  {
    const Colony& colony = m_colonies[index];
    // Its plan is one a governor can take, sending its surplus to another region of its empire (SB.5).
    const CommonLogic::PlaceId sendTo = colony.plan.sendTo;
    if (colony.region.index >= m_world.PlaceCount() || GovernorOf(colony.region) == nullptr || colony.outpost >= m_outposts.size() ||
        RegionOf(m_outposts[colony.outpost]) != colony.region || colony.founded > m_now || !CommonLogic::IsValidPlan(colony.plan) ||
        sendTo == colony.region || sendTo.index >= m_world.PlaceCount() || m_world.PlaceAt(sendTo).kind != PlaceKind::Region ||
        m_world.PlaceAt(sendTo).empire != m_world.PlaceAt(colony.region).empire ||
        std::ranges::any_of(m_colonies.begin(), m_colonies.begin() + static_cast<std::ptrdiff_t>(index),
                            [&](const Colony& _earlier) { return _earlier.region == colony.region; }))
    {
      return false;
    }
  }
  for (std::size_t index = 0; index < m_charters.size(); ++index)
  {
    const Charter& charter = m_charters[index];
    if (charter.ship >= m_ships.size() || m_ships[charter.ship].kind != CommonLogic::ShipKind::Settler ||
        m_ships[charter.ship].state == ShipState::Gone ||
        std::ranges::any_of(m_charters.begin(), m_charters.begin() + static_cast<std::ptrdiff_t>(index),
                            [&](const Charter& _earlier) { return _earlier.ship == charter.ship; }))
    {
      return false;
    }
  }

  // A new governor sails in a ship that is not gone, one to a ship, to a body that exists (SB.7).
  for (std::size_t index = 0; index < m_passages.size(); ++index)
  {
    const Passage& passage = m_passages[index];
    if (passage.ship >= m_ships.size() || m_ships[passage.ship].state == ShipState::Gone || passage.body.index >= System().BodyCount() ||
        std::ranges::any_of(m_passages.begin(), m_passages.begin() + static_cast<std::ptrdiff_t>(index),
                            [&](const Passage& _earlier) { return _earlier.ship == passage.ship; }))
    {
      return false;
    }
  }

  // A request is a colony's, to a seat of its empire, drafted no later than now, and heard by now unless
  // it is on its way (SB.6).
  for (const CommonLogic::GovernorRequest& request : m_requests)
  {
    if (ColonyOf(request.region) == nullptr || request.seat.index >= m_world.SeatCount() || request.drafted > m_now ||
        (request.state != CommonLogic::RequestState::OnItsWay && request.heard > m_now) ||
        m_world.PlaceAt(m_world.SeatPlace(request.seat)).empire != m_world.PlaceAt(request.region).empire)
    {
      return false;
    }
  }
  // A place has heard only of requests addressed to its seat, as they were drafted (ADR-061).
  for (std::size_t place = 0; place < m_world.PlaceCount(); ++place)
  {
    const CommonLogic::PlaceId id{static_cast<std::uint16_t>(place)};
    for (const CommonLogic::RequestReading& reading : m_world.PlaceAt(id).view.Requests())
    {
      const std::uint32_t index = reading.report.request;
      if (index >= m_requests.size() || m_world.SeatPlace(m_requests[index].seat) != id ||
          reading.report.about.kind != m_requests[index].kind || reading.report.about.region != m_requests[index].region ||
          reading.received != m_requests[index].heard ||
          (CommonLogic::IsAnsweredWithoutTheSeat(reading.report.about.answer) && m_requests[index].answer != reading.report.about.answer) ||
          reading.told > m_now)
      {
        return false;
      }
    }
  }

  // A supply rule is of a region that is not a colony's, listed once, sending to another region of its
  // empire (SB.4).
  for (std::size_t index = 0; index < m_supplyRules.size(); ++index)
  {
    const SupplyRule& rule = m_supplyRules[index];
    if (rule.region.index >= m_world.PlaceCount() || rule.sendTo.index >= m_world.PlaceCount() || rule.sendTo == rule.region ||
        ColonyOf(rule.region) != nullptr || m_world.PlaceAt(rule.region).kind != PlaceKind::Region ||
        m_world.PlaceAt(rule.sendTo).kind != PlaceKind::Region ||
        m_world.PlaceAt(rule.sendTo).empire != m_world.PlaceAt(rule.region).empire ||
        std::ranges::any_of(m_supplyRules.begin(), m_supplyRules.begin() + static_cast<std::ptrdiff_t>(index),
                            [&](const SupplyRule& _earlier) { return _earlier.region == rule.region; }))
    {
      return false;
    }
  }
  // A guard rule is of a region that is not a colony's, listed once; and an escort is a guard ship flying
  // with a freighter that is hauling, listed once (D433).
  for (std::size_t index = 0; index < m_guardOrders.size(); ++index)
  {
    const CommonLogic::PlaceId region = m_guardOrders[index].region;
    if (region.index >= m_world.PlaceCount() || ColonyOf(region) != nullptr || m_world.PlaceAt(region).kind != PlaceKind::Region ||
        std::ranges::any_of(m_guardOrders.begin(), m_guardOrders.begin() + static_cast<std::ptrdiff_t>(index),
                            [&](const HeldGuardOrders& _earlier) { return _earlier.region == region; }))
    {
      return false;
    }
  }
  for (std::size_t index = 0; index < m_escorts.size(); ++index)
  {
    const Escort& escort = m_escorts[index];
    if (escort.guard >= m_ships.size() || escort.freighter >= m_ships.size() ||
        m_ships[escort.guard].kind != CommonLogic::ShipKind::Guard || m_ships[escort.guard].outpost >= m_outposts.size() ||
        m_ships[escort.freighter].state != ShipState::Hauling ||
        std::ranges::any_of(m_escorts.begin(), m_escorts.begin() + static_cast<std::ptrdiff_t>(index),
                            [&](const Escort& _earlier) { return _earlier.guard == escort.guard; }))
    {
      return false;
    }
  }
  // A haul is of a freighter that is hauling, once, by convoys of its empire of which one at least is
  // still in flight; and every freighter that is hauling has one (SB.4).
  for (std::size_t index = 0; index < m_hauls.size(); ++index)
  {
    const GameLogic::Haul& haul = m_hauls[index];
    const std::uint64_t end = std::uint64_t{haul.firstConvoy} + haul.convoyCount;
    if (haul.ship >= m_ships.size() || m_ships[haul.ship].kind != CommonLogic::ShipKind::Freighter ||
        m_ships[haul.ship].state != ShipState::Hauling || haul.convoyCount < 1 || end > m_convoys.size() ||
        std::ranges::none_of(std::views::iota(haul.firstConvoy, static_cast<std::uint32_t>(end)),
                             [&](std::uint32_t _convoy) { return m_convoys[_convoy].state == ConvoyState::InFlight; }) ||
        std::ranges::any_of(std::views::iota(haul.firstConvoy, static_cast<std::uint32_t>(end)),
                            [&](std::uint32_t _convoy) { return m_convoys[_convoy].empire != m_ships[haul.ship].empire; }) ||
        std::ranges::any_of(m_hauls.begin(), m_hauls.begin() + static_cast<std::ptrdiff_t>(index),
                            [&](const GameLogic::Haul& _earlier) { return _earlier.ship == haul.ship; }))
    {
      return false;
    }
  }
  return std::ranges::all_of(std::views::iota(std::size_t{0}, m_ships.size()),
                             [&](std::size_t _ship)
                             {
                               return m_ships[_ship].state != ShipState::Hauling ||
                                      std::ranges::any_of(m_hauls, [&](const GameLogic::Haul& _haul) { return _haul.ship == _ship; });
                             });
}

void Universe::Fire(const Event& _event)
{
  switch (_event.kind)
  {
  case EventKind::SensorSweep:
    m_world.Sweep(CommonLogic::SensorId{static_cast<std::uint16_t>(_event.subject)}, m_now, m_delayScaleHundredths, m_queue, m_random);
    return;
  case EventKind::MessageDelivery:
  {
    const CommonLogic::PlaceId place{static_cast<std::uint16_t>(_event.subject)};
    // A survey's report reaching a seat is when the seat hears of the find (SA.3).
    std::optional<CommonLogic::SurveyReport> survey;
    std::optional<CommonLogic::PlaceId> strikeFrom; // the region whose ships an operation's word is of
    const std::vector<CommonLogic::Message>& messages = m_world.Messages();
    if (const auto found = std::ranges::lower_bound(messages, static_cast<std::uint64_t>(_event.value), {}, &CommonLogic::Message::id);
        found != messages.end() && found->id == static_cast<std::uint64_t>(_event.value) && found->recipient == place)
    {
      if (const auto* report = std::get_if<CommonLogic::SurveyReport>(&found->payload); report != nullptr)
      {
        survey = *report;
      }
      if (const auto* word = std::get_if<CommonLogic::OperationReport>(&found->payload); word != nullptr)
      {
        const auto strike = std::ranges::find_if(m_operations, [&](const Operation& _operation)
                                                 { return _operation.OrderId() == word->order && _operation.Plan().FliesTogether(); });
        if (strike != m_operations.end())
        {
          strikeFrom = strike->Commander();
        }
      }
    }
    m_world.Deliver(place, static_cast<std::uint64_t>(_event.value), m_now, m_delayScaleHundredths, m_queue);
    Assess(place);
    // Word of a strike's ships has come: their base's list says where they are, and which are lost.
    if (strikeFrom.has_value() && place.index < m_world.PlaceCount() && m_world.PlaceAt(place).kind == PlaceKind::Seat)
    {
      ReportOutposts(*strikeFrom);
    }
    if (survey.has_value() && place.index < m_world.PlaceCount() && m_world.PlaceAt(place).kind == PlaceKind::Seat)
    {
      const auto record = std::ranges::find_if(m_surveys, [&](const SurveyRecord& _record)
                                               { return _record.report == *survey && !_record.heard.has_value(); });
      if (record != m_surveys.end())
      {
        SurveyHeard(static_cast<std::size_t>(record - m_surveys.begin()));
      }
    }
    return;
  }
  case EventKind::OrderDone:
  {
    const CommonLogic::PlaceId place{static_cast<std::uint16_t>(_event.subject)};
    if (place.index >= m_world.PlaceCount())
    {
      return;
    }
    std::vector<CommonLogic::PoolReport> pools;
    for (const std::uint32_t pool : m_world.PoolsOf(place))
    {
      if (pool < m_pools.size())
      {
        pools.push_back({pool, PoolAmountTenths(pool), PoolRatePerDayTenths(pool)});
      }
    }
    const std::optional<CommonLogic::Order> order =
      m_world.CarryOut(place, static_cast<std::uint64_t>(_event.value), m_now, m_delayScaleHundredths, m_queue, pools);
    if (!order.has_value())
    {
      return;
    }
    if (order->kind == CommonLogic::OrderKind::Operation)
    {
      const auto index = static_cast<std::uint32_t>(m_operations.size());
      if (std::optional<Operation> operation = Operation::Begin(*this, *order, index); operation.has_value())
      {
        m_operations.push_back(*operation);
      }
      return;
    }
    if (Governor* governor = GovernorFor(place); governor != nullptr)
    {
      governor->Carry(*this, *order);
    }
    return;
  }
  case EventKind::PoolDelivery:
  case EventKind::PoolRate:
  case EventKind::PoolLow:
  case EventKind::PoolEmpty:
    FirePool(_event);
    if (Governor* governor = GovernorOfPool(_event.subject); governor != nullptr)
    {
      governor->Assess(*this);
    }
    return;
  case EventKind::ForceArrives:
    if (_event.subject <= UINT16_MAX)
    {
      // The operation that flew the force hears first that it arrived, and what it met there.
      const CommonLogic::ForceId force{static_cast<std::uint16_t>(_event.subject)};
      const CommonLogic::SimTime arrival = CommonLogic::SimTime::Milliseconds(_event.value);
      // Whether this is the force's arrival, and not a flight since replaced.
      const std::optional<CommonLogic::Flight> flight =
        force.index < m_world.ForceCount() ? m_world.ForceAt(force).flight : std::optional<CommonLogic::Flight>{};
      const bool lands = flight.has_value() && flight->arrival == arrival;
      // The ships of a strike flown together land at one moment and meet what is there once, as one
      // side: the first to arrive met it for them all.
      if (std::ranges::none_of(m_operations, [&](const Operation& _operation) { return _operation.HasLanded(*this, force, arrival); }))
      {
        m_world.Arrive(force, arrival, m_now, m_delayScaleHundredths, m_queue, m_random);
      }
      const std::vector<CommonLogic::ForceId> engaged = m_world.TakeEngaged();
      const std::vector<Clash> clashes = m_world.TakeClashes();
      for (std::size_t index = 0; index < m_operations.size(); ++index)
      {
        if (m_operations[index].Flies(*this, force))
        {
          m_operations[index].Arrived(*this, arrival, engaged, clashes);
        }
      }
      Engagements(engaged, clashes);
      // A guard ship carrying a new governor lands as its force arrives, or is lost with it (SB.7).
      if (lands)
      {
        const auto carried = std::ranges::find_if(m_passages, [&](const Passage& _passage)
                                                  { return _passage.ship < m_ships.size() && m_ships[_passage.ship].force == force; });
        if (carried != m_passages.end())
        {
          GovernorLands(carried->ship);
        }
        // A raider that lands at a base that fell flies on to the one that stands.
        m_raiderBases.Landed(*this, force);
        // A guard ship back at its base, by whatever flight, is docked there: the base says so, with what
        // the ship took back from the raiders in its stores.
        const auto back = std::ranges::find_if(m_ships, [&](const Ship& _ship)
                                               { return _ship.kind == CommonLogic::ShipKind::Guard && _ship.force == force; });
        if (back != m_ships.end() && back->outpost < m_outposts.size() &&
            m_world.DockedAt(force, m_now) == m_world.SettlementAt(m_outposts[back->outpost].SettlementOf()).body)
        {
          const CommonLogic::PlaceId region = RegionOf(m_outposts[back->outpost]);
          const auto [materials, propellant] = m_world.UnloadCargo(force);
          for (const auto& [resource, amount] :
               {std::pair{CommonLogic::Resource::Materials, materials}, std::pair{CommonLogic::Resource::Propellant, propellant}})
          {
            if (const std::optional<std::uint32_t> store = StoreOf(region, resource); store.has_value() && amount > 0)
            {
              Deliver(*store, amount);
            }
          }
          ReportOutposts(region);
        }
      }
    }
    return;
  case EventKind::SiegeFalls:
    if (_event.subject <= UINT16_MAX)
    {
      FireSiegeFalls(SettlementId{static_cast<std::uint16_t>(_event.subject)}, CommonLogic::SimTime::Milliseconds(_event.value));
    }
    return;
  case EventKind::OutputResumes:
    if (const SettlementId settlement{static_cast<std::uint16_t>(_event.subject)};
        _event.subject <= UINT16_MAX && m_world.ResumeOutput(settlement, CommonLogic::SimTime::Milliseconds(_event.value)))
    {
      UpdateRates(settlement);
    }
    return;
  case EventKind::ActBy:
  case EventKind::ResponseApplies:
  case EventKind::Reassess:
    if (Governor* governor = GovernorFor(CommonLogic::PlaceId{static_cast<std::uint16_t>(_event.subject)}); governor != nullptr)
    {
      if (_event.kind == EventKind::ActBy)
      {
        governor->ActBy(*this, static_cast<std::uint32_t>(_event.value));
      }
      else if (_event.kind == EventKind::ResponseApplies)
      {
        const auto response = static_cast<CommonLogic::Response>(_event.value % RESPONSE_SLOTS);
        if (static_cast<std::uint8_t>(response) < CommonLogic::RESPONSE_COUNT)
        {
          governor->Apply(*this, static_cast<std::uint32_t>(_event.value / RESPONSE_SLOTS), response);
        }
      }
      else
      {
        governor->Assess(*this);
      }
    }
    return;
  case EventKind::ShadowMeets:
    m_world.ShadowMeets(CommonLogic::ForceId{static_cast<std::uint16_t>(_event.subject)}, m_now, m_delayScaleHundredths, m_queue);
    return;
  case EventKind::ShadowReturns:
    m_world.ShadowReturns(CommonLogic::ForceId{static_cast<std::uint16_t>(_event.subject)},
                          CommonLogic::SimTime::Milliseconds(_event.value), m_now, m_delayScaleHundredths, m_queue, m_random);
    return;
  case EventKind::Scuttle:
    FireScuttle(SettlementId{static_cast<std::uint16_t>(_event.subject)}, CommonLogic::SimTime::Milliseconds(_event.value));
    return;
  case EventKind::ConvoyDeparts:
    FireConvoyDeparts(_event.subject, CommonLogic::SimTime::Milliseconds(_event.value));
    return;
  case EventKind::ConvoyArrives:
    FireConvoyArrives(_event.subject, CommonLogic::SimTime::Milliseconds(_event.value));
    return;
  case EventKind::RouteDue:
    FireRouteDue(_event.subject);
    return;
  case EventKind::Summary:
    if (Governor* governor = GovernorFor(CommonLogic::PlaceId{static_cast<std::uint16_t>(_event.subject)}); governor != nullptr)
    {
      governor->Summarize(*this);
      static_cast<void>(m_queue.Schedule(m_now, m_now + CommonLogic::SimDuration::Hours(CommonLogic::SUMMARY_INTERVAL_HOURS),
                                         EventKind::Summary, _event.subject, 0));
    }
    return;
  case EventKind::GovernorLooks:
    // A colony's governor builds by its plan (SB.5); then the freighters docked in a region with a
    // rule load what lies above its keep (SB.4), as the model ships after it builds. It looks again in
    // its time.
    if (Governor* governor = GovernorFor(CommonLogic::PlaceId{static_cast<std::uint16_t>(_event.subject)});
        governor != nullptr && IsLookedAt(governor->Region()))
    {
      const CommonLogic::PlaceId region = governor->Region();
      governor->AskForGoods(*this);
      governor->BuildByPlan(*this);
      ServeFreighters(region);
      static_cast<void>(m_queue.Schedule(m_now, m_now + CommonLogic::SimDuration::Minutes(CommonLogic::GOVERNOR_LOOKS_EVERY_MINUTES),
                                         EventKind::GovernorLooks, _event.subject, 0));
    }
    return;
  case EventKind::TraderCalls:
    for (std::size_t index = 0; index < m_governors.size(); ++index)
    {
      m_governors[index].TraderCalls(*this);
    }
    static_cast<void>(m_queue.Schedule(m_now, m_now + CommonLogic::SimDuration::Days(CommonLogic::TRADER_CALL_INTERVAL_DAYS),
                                       EventKind::TraderCalls, 0, 0));
    return;
  case EventKind::OperationStep:
    if (_event.subject < m_operations.size() && _event.value >= 0 && _event.value < OPERATION_STEP_COUNT)
    {
      m_operations[_event.subject].Step(*this, static_cast<OperationStep>(_event.value), _event.Handle());
    }
    return;
  case EventKind::BuildDone:
    if (Governor* governor = GovernorFor(CommonLogic::PlaceId{static_cast<std::uint16_t>(_event.subject)});
        governor != nullptr && _event.value >= 0 && _event.value <= UINT32_MAX)
    {
      governor->BuildDone(*this, static_cast<std::uint32_t>(_event.value));
    }
    return;
  case EventKind::ModuleBuilt:
    if (const std::optional<ModuleBuiltValue> built = ModuleBuiltValue::Decode(_event.value))
    {
      FireModuleBuilt(_event.subject, *built);
    }
    return;
  case EventKind::ShipBuilt:
    FireShipBuilt(_event.subject, _event.Handle());
    return;
  case EventKind::ShipArrives:
    FireShipArrives(_event.subject, CommonLogic::SimTime::Milliseconds(_event.value));
    ReportShipBase(_event.subject);
    return;
  case EventKind::FoundingDone:
    FireFoundingDone(_event.subject, CommonLogic::SimTime::Milliseconds(_event.value));
    ReportShipBase(_event.subject);
    return;
  case EventKind::ResearchDone:
    if (_event.subject <= UINT8_MAX && _event.value >= 0 && _event.value < CommonLogic::RESEARCH_ITEM_COUNT)
    {
      FireResearchDone(CommonLogic::EmpireId{static_cast<std::uint8_t>(_event.subject)},
                       static_cast<CommonLogic::ResearchItem>(_event.value));
    }
    return;
  case EventKind::RequestHeard:
    // A request's light reaches the seat: it is open there, to answer (D51, SB.6).
    if (_event.subject < m_requests.size() && m_requests[_event.subject].state == CommonLogic::RequestState::OnItsWay)
    {
      m_requests[_event.subject].state = CommonLogic::RequestState::Open;
    }
    return;
  case EventKind::BuoyLooks:
    FireBuoyLooks(_event.subject);
    return;
  case EventKind::ReliefHears:
    Relieve(_event.subject, CommonLogic::PlaceId{static_cast<std::uint16_t>(_event.value)});
    return;
  case EventKind::RequestTaken:
    if (_event.subject < m_requests.size())
    {
      if (Governor* const governor = GovernorFor(m_requests[_event.subject].region); governor != nullptr)
      {
        governor->TakeUnanswered(*this, _event.subject);
      }
    }
    return;
  case EventKind::OpportunityArises:
    m_stream.Arise(*this, _event.subject);
    return;
  case EventKind::OpportunityOffered:
    m_stream.Offer(*this, _event.subject);
    return;
  case EventKind::OpportunityExpires:
    m_stream.Expire(*this, _event.subject);
    return;
  case EventKind::OpportunityAnswerLands:
    m_stream.Land(*this, _event.subject);
    return;
  case EventKind::GroundStep:
    FireGroundStep(_event.subject);
    return;
  case EventKind::GroundMoveEnds:
    FireGroundMoveEnds(_event.subject);
    return;
  case EventKind::RunEnds:
    FireRunEnds(_event.subject);
    return;
  case EventKind::RaidLaunch:
    m_raiderBases.Launch(*this, _event.subject);
    return;
  case EventKind::RaiderBaseStands:
    m_raiderBases.Stand(*this);
    return;
  case EventKind::InspectionDone:
    m_discoverySites.Done(*this, _event.subject, CommonLogic::SimTime::Milliseconds(_event.value));
    ReportShipBase(_event.subject);
    return;
  }
}

void Universe::FireSiegeFalls(SettlementId _settlement, CommonLogic::SimTime _since)
{
  if (!m_world.IsSiegeRunning(_settlement, _since))
  {
    return;
  }

  const Plunder plunder = TakeHalfAboveReserve(m_world.SettlementAt(_settlement).region);
  static_cast<void>(m_world.Sack(_settlement, plunder, m_now, m_delayScaleHundredths, m_queue));
  UpdateRates(_settlement);
}

std::int64_t Universe::SackTakesTenths(std::uint32_t _pool) const
{
  const PoolState& state = m_pools.at(_pool);
  return std::max<std::int64_t>(0, state.pool.AmountTenthsAt(m_now) - state.reserveTenths) / 2;
}

Plunder Universe::SackLootOf(CommonLogic::PlaceId _region) const
{
  Plunder loot;
  for (const std::uint32_t pool : m_world.PoolsOf(_region))
  {
    (m_pools.at(pool).resource == CommonLogic::Resource::Materials ? loot.materialsTenths : loot.propellantTenths) += SackTakesTenths(pool);
  }
  return loot;
}

Plunder Universe::TakeHalfAboveReserve(CommonLogic::PlaceId _region)
{
  Plunder plunder;
  for (const std::uint32_t pool : m_world.PoolsOf(_region))
  {
    const std::int64_t taken = SackTakesTenths(pool);
    if (taken == 0)
    {
      continue;
    }
    Deliver(pool, -taken);
    (m_pools[pool].resource == CommonLogic::Resource::Materials ? plunder.materialsTenths : plunder.propellantTenths) += taken;
  }
  return plunder;
}

void Universe::FireScuttle(SettlementId _settlement, CommonLogic::SimTime _since)
{
  if (!m_world.IsSiegeRunning(_settlement, _since))
  {
    return;
  }
  const Plunder destroyed = TakeHalfAboveReserve(m_world.SettlementAt(_settlement).region);
  static_cast<void>(m_world.Scuttle(_settlement, _since, destroyed, m_now, m_delayScaleHundredths, m_queue));
  UpdateRates(_settlement);
}

void Universe::FireConvoyDeparts(std::uint32_t _convoy, CommonLogic::SimTime _departure)
{
  if (_convoy >= m_convoys.size() || m_convoys[_convoy].state != ConvoyState::Waiting || m_convoys[_convoy].departure != _departure)
  {
    return;
  }
  Convoy& convoy = m_convoys[_convoy];

  // A settlement that stands to keeps its freighters in port (section 13).
  if (const std::optional<SettlementId> from = m_world.SettlementAtBody(convoy.from);
      from.has_value() && m_world.SettlementAt(*from).standingTo)
  {
    return;
  }

  // So does an order, until another lets it go (section 12).
  if (convoy.held)
  {
    return;
  }

  // It loads what there is, up to its load, and flies from now.
  const std::int64_t loaded = std::min(convoy.loadedTenths, PoolAmountTenths(convoy.fromPool));
  convoy.cargoTenths = convoy.loadedTenths > 0 ? convoy.cargoTenths * loaded / convoy.loadedTenths : 0;
  convoy.loadedTenths = loaded;
  Deliver(convoy.fromPool, -loaded);
  const std::optional<CommonLogic::Flight> flight =
    CommonLogic::PlanFlight(m_world.System(), convoy.from, convoy.to, m_now, CommonLogic::FlightProfile{convoy.thrustMilliG, std::nullopt});
  if (!flight.has_value())
  {
    convoy.state = ConvoyState::Delivered;
    Deliver(convoy.fromPool, loaded);
    ConvoyLeaves(_convoy, false);
    return;
  }
  convoy.departure = m_now;
  convoy.flightArrival = flight->arrival;
  convoy.arrival = flight->arrival;

  // A hostile force docked where it leaves takes its cargo as it goes.
  const std::vector<CommonLogic::ForceId> raiders = m_world.HostilesAt(convoy.from, convoy.empire, m_now);
  if (!raiders.empty())
  {
    convoy.state = ConvoyState::Raided;
    m_world.LoadCargo(raiders.front(), m_pools[convoy.fromPool].resource, loaded);
    ConvoyLeaves(_convoy, false);
    return;
  }
  convoy.state = ConvoyState::InFlight;

  // Its escorts leave with it, and so arrive just before it does.
  ConvoyLeaves(_convoy, true);
  static_cast<void>(m_queue.Schedule(m_now, convoy.arrival, EventKind::ConvoyArrives, _convoy, convoy.arrival.InMilliseconds()));
  if (const std::optional<SettlementId> to = m_world.SettlementAtBody(convoy.to); to.has_value())
  {
    Assess(m_world.SettlementAt(*to).region);
  }
}

void Universe::FireConvoyArrives(std::uint32_t _convoy, CommonLogic::SimTime _arrival)
{
  if (_convoy >= m_convoys.size() || m_convoys[_convoy].state != ConvoyState::InFlight || m_convoys[_convoy].arrival != _arrival)
  {
    return;
  }
  Convoy& convoy = m_convoys[_convoy];

  // A hostile force docked where it arrives takes its cargo; otherwise it is delivered, or, for a
  // convoy that turned back, goes back into its own store whole.
  const std::vector<CommonLogic::ForceId> raiders = m_world.HostilesAt(convoy.Destination(), convoy.empire, m_now);
  const std::uint32_t pool = convoy.turnedBack ? convoy.fromPool : convoy.toPool;
  const std::int64_t cargo = convoy.turnedBack ? convoy.loadedTenths : convoy.cargoTenths;
  if (!raiders.empty())
  {
    convoy.state = ConvoyState::Raided;
    m_world.LoadCargo(raiders.front(), m_pools[pool].resource, cargo);
  }
  else
  {
    convoy.state = ConvoyState::Delivered;
    Deliver(pool, cargo);
  }
  const CommonLogic::BodyId landed = convoy.Destination();
  if (const std::optional<SettlementId> to = m_world.SettlementAtBody(convoy.to); to.has_value())
  {
    Assess(m_world.SettlementAt(*to).region);
  }

  // A freighter's haul is done when the last of its convoys has landed: it docks where they did, with
  // every good of its cargo delivered, and takes its next step from there (SB.4).
  const auto haul = std::ranges::find_if(m_hauls, [&](const GameLogic::Haul& _haul)
                                         { return _convoy >= _haul.firstConvoy && _convoy < _haul.firstConvoy + _haul.convoyCount; });
  if (haul == m_hauls.end() || std::ranges::any_of(std::views::iota(haul->firstConvoy, haul->firstConvoy + haul->convoyCount),
                                                   [&](std::uint32_t _other) { return m_convoys[_other].state == ConvoyState::InFlight; }))
  {
    return;
  }
  const std::uint32_t freighter = haul->ship;
  m_hauls.erase(haul);
  m_ships[freighter].state = ShipState::Docked;
  m_ships[freighter].body = landed;
  // Its escorts are free before it takes its next step, so that they fly with a cargo it loads there.
  const std::vector<std::uint32_t> escorts = ReleaseEscorts(freighter);
  FreighterDocked(freighter);
  SendEscortsHome(escorts, landed);
  if (m_ships[freighter].outpost < m_outposts.size())
  {
    ReportOutposts(RegionOf(m_outposts[m_ships[freighter].outpost]));
  }
}

void Universe::FireRouteDue(std::uint32_t _route)
{
  if (_route >= m_routes.size() || m_routes[_route].next != m_now)
  {
    return;
  }
  ConvoyRoute& route = m_routes[_route];
  Convoy convoy = route.pattern;
  convoy.departure = m_now;
  static_cast<void>(AddConvoy(convoy));
  route.next = m_now + CommonLogic::SimDuration::Days(route.intervalDays);
  static_cast<void>(m_queue.Schedule(m_now, route.next, EventKind::RouteDue, _route, route.next.InMilliseconds()));
}

void Universe::ReleaseHeld(CommonLogic::BodyId _body)
{
  for (std::size_t index = 0; index < m_convoys.size(); ++index)
  {
    Convoy& convoy = m_convoys[index];
    if (convoy.state == ConvoyState::Waiting && !convoy.held && convoy.from == _body && convoy.departure <= m_now)
    {
      convoy.departure = m_now;
      static_cast<void>(
        m_queue.Schedule(m_now, m_now, EventKind::ConvoyDeparts, static_cast<std::uint32_t>(index), m_now.InMilliseconds()));
    }
  }
}

void Universe::UpdateRates(SettlementId _settlement)
{
  for (const Share& share : m_world.SettlementAt(_settlement).shares)
  {
    UpdateRate(share.pool);
  }
}

std::int64_t Universe::RateOf(std::uint32_t _pool, bool _rationing) const
{
  std::int64_t rate = m_pools.at(_pool).baseRatePerDayTenths;
  for (const Settlement& settlement : m_world.Settlements())
  {
    const bool stopped = settlement.OutputStoppedAt(m_now);
    const auto emptyStore = [&](std::uint32_t _held) { return _held < m_pools.size() && m_pools[_held].empty; };
    const bool starved = std::ranges::any_of(m_world.PoolsOf(settlement.region), emptyStore);
    const Governor* governor = GovernorOf(settlement.region);
    const bool rationed = _rationing && governor != nullptr && governor->IsRationing();
    for (const Share& share : settlement.shares)
    {
      if (share.pool != _pool)
      {
        continue;
      }
      std::int64_t flowing = share.ratePerDayTenths;
      if (flowing > 0 && (stopped || starved))
      {
        flowing = 0;
      }
      else if (flowing > 0 && settlement.standingTo)
      {
        flowing = flowing * CommonLogic::STAND_TO_OUTPUT_PERCENT / PERCENT;
      }
      if (rationed)
      {
        flowing = flowing * CommonLogic::RATION_PERCENT / PERCENT;
      }
      rate += flowing;
    }
  }
  return rate;
}

void Universe::UpdateRegionOf(std::uint32_t _pool)
{
  for (std::size_t index = 0; index < m_world.PlaceCount(); ++index)
  {
    const std::span<const std::uint32_t> pools = m_world.PoolsOf(CommonLogic::PlaceId{static_cast<std::uint16_t>(index)});
    if (std::ranges::binary_search(pools, _pool))
    {
      for (const std::uint32_t pool : std::vector<std::uint32_t>(pools.begin(), pools.end()))
      {
        UpdateRate(pool);
      }
    }
  }
}

void Universe::UpdateRate(std::uint32_t _pool)
{
  PoolState& state = m_pools.at(_pool);
  const std::int64_t rate = RateOf(_pool, true);
  if (rate != state.pool.RatePerDayTenths())
  {
    state.pool.SetRate(m_now, rate);
    Predict(_pool);
  }
}

void Universe::FirePool(const Event& _event)
{
  if (_event.subject >= m_pools.size())
  {
    return;
  }

  PoolState& state = m_pools[_event.subject];
  switch (_event.kind)
  {
  case EventKind::PoolDelivery:
    state.pool.Add(m_now, _event.value);
    Predict(_event.subject);
    if (Governor* governor = GovernorOfPool(_event.subject); governor != nullptr && _event.value > 0)
    {
      governor->Delivered(*this, _event.subject);
    }
    break;
  case EventKind::PoolRate:
    state.baseRatePerDayTenths = _event.value;
    UpdateRate(_event.subject);
    break;
  case EventKind::PoolLow:
    state.lowEvent.reset();
    state.low = true;
    break;
  case EventKind::PoolEmpty:
    state.emptyEvent.reset();
    state.empty = true;
    UpdateRegionOf(_event.subject);
    break;
  case EventKind::SensorSweep:
  case EventKind::MessageDelivery:
  case EventKind::OrderDone:
  case EventKind::ForceArrives:
  case EventKind::SiegeFalls:
  case EventKind::OutputResumes:
  case EventKind::ActBy:
  case EventKind::ResponseApplies:
  case EventKind::Reassess:
  case EventKind::ShadowMeets:
  case EventKind::ShadowReturns:
  case EventKind::Scuttle:
  case EventKind::ConvoyDeparts:
  case EventKind::ConvoyArrives:
  case EventKind::RouteDue:
  case EventKind::Summary:
  case EventKind::TraderCalls:
  case EventKind::OperationStep:
  case EventKind::BuildDone:
  case EventKind::ModuleBuilt:
  case EventKind::ShipBuilt:
  case EventKind::ShipArrives:
  case EventKind::FoundingDone:
  case EventKind::GovernorLooks:
  case EventKind::RequestHeard:
  case EventKind::ResearchDone:
  case EventKind::OpportunityArises:
  case EventKind::OpportunityOffered:
  case EventKind::OpportunityExpires:
  case EventKind::OpportunityAnswerLands:
  case EventKind::GroundStep:
  case EventKind::GroundMoveEnds:
  case EventKind::RunEnds:
  case EventKind::RaidLaunch:
  case EventKind::RaiderBaseStands:
  case EventKind::InspectionDone:
  case EventKind::RequestTaken:
  case EventKind::BuoyLooks:
  case EventKind::ReliefHears:
    break;
  }
}

void Universe::Predict(std::uint32_t _pool)
{
  PoolState& state = m_pools[_pool];
  for (std::optional<EventHandle>* handle : {&state.lowEvent, &state.emptyEvent})
  {
    if (handle->has_value())
    {
      m_queue.Cancel(**handle);
      handle->reset();
    }
  }

  const std::int64_t amount = state.pool.AmountTenthsAt(m_now);
  const std::int64_t rate = state.pool.RatePerDayTenths();
  const bool wasEmpty = state.empty;
  state.empty = amount == 0;
  ScheduleAlarms(_pool, amount, rate);

  // A store that empties or fills again changes what its region makes; that is worked out once
  // this store's own events are scheduled.
  if (state.empty != wasEmpty)
  {
    UpdateRegionOf(_pool);
  }

  // An outpost's report carries its region's stores, so a change to one is reported (ADR-034).
  for (const Outpost& outpost : m_outposts)
  {
    const CommonLogic::PlaceId region = RegionOf(outpost);
    if (StoreOf(region, state.resource) == _pool)
    {
      ReportOutposts(region);
      return;
    }
  }
}

void Universe::ScheduleAlarms(std::uint32_t _pool, std::int64_t _amount, std::int64_t _rate)
{
  PoolState& state = m_pools[_pool];
  const std::int64_t amount = _amount;
  const std::int64_t rate = _rate;
  if (rate >= 0)
  {
    state.low = false;
    return;
  }

  const std::int64_t alarmLevel = CommonLogic::SUPPLY_ALARM_DAYS * -rate;
  state.low = amount < alarmLevel;
  if (!state.low)
  {
    if (const std::optional<CommonLogic::SimTime> when = state.pool.FirstTimeBelow(alarmLevel))
    {
      state.lowEvent = m_queue.Schedule(m_now, *when, EventKind::PoolLow, _pool, 0);
    }
  }
  if (!state.empty)
  {
    if (const std::optional<CommonLogic::SimTime> when = state.pool.FirstTimeBelow(1))
    {
      state.emptyEvent = m_queue.Schedule(m_now, *when, EventKind::PoolEmpty, _pool, 0);
    }
  }
}

} // namespace GameLogic
