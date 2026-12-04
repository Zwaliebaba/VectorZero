#include "pch.h"

#include "Universe.h"

#include <algorithm>
#include <cstdint>
#include <span>
#include <vector>

namespace GameLogic
{

namespace
{

// "VZSV" in the first four bytes of the file.
constexpr std::uint32_t SAVE_MAGIC = 0x56535A56;

// The save format's version (ADR-006). A loader refuses any other; there is no migration in the
// MVP, and a new version starts a new run.
constexpr std::uint32_t SAVE_VERSION = 4;

// The smallest a pool can be on disk: amount, rate, since, resource, reserve, base rate, the two
// flags and the two presence bytes of its predicted events.
constexpr std::size_t POOL_BYTES = 8 + 8 + 8 + 1 + 8 + 8 + 1 + 1 + 1 + 1;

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

bool Universe::AdvanceTo(CommonLogic::SimTime _target)
{
  if (_target < m_now)
  {
    return false;
  }

  while (const std::optional<Event> event = m_queue.PopThrough(_target))
  {
    m_now = event->time;
    Fire(*event);
    ++m_eventsFired;
  }
  m_now = _target;
  return true;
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
  std::uint32_t version = SAVE_VERSION;
  _archive.Value(version);
  if (version != SAVE_VERSION)
  {
    _archive.Fail();
  }
  if (!_archive.IsGood())
  {
    return;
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

  m_world.Serialize(_archive);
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
      }
      return false;
    });
  const bool everySensorSweeps = std::ranges::all_of(sweeps, [](std::uint32_t _count) { return _count == 1; });
  if (!eventsValid || !everySensorSweeps || deliveries != m_world.MessagesInFlight() || ordersDone != m_world.OrdersBeingCarriedOut())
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
  return true;
}

void Universe::Fire(const Event& _event)
{
  switch (_event.kind)
  {
  case EventKind::SensorSweep:
    m_world.Sweep(CommonLogic::SensorId{static_cast<std::uint16_t>(_event.subject)}, m_now, m_delayScaleHundredths, m_queue, m_random);
    return;
  case EventKind::MessageDelivery:
    m_world.Deliver(CommonLogic::PlaceId{static_cast<std::uint16_t>(_event.subject)}, static_cast<std::uint64_t>(_event.value), m_now,
                    m_delayScaleHundredths, m_queue);
    return;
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
    m_world.CarryOut(place, static_cast<std::uint64_t>(_event.value), m_now, m_delayScaleHundredths, m_queue, pools);
    return;
  }
  case EventKind::PoolDelivery:
  case EventKind::PoolRate:
  case EventKind::PoolLow:
  case EventKind::PoolEmpty:
    FirePool(_event);
    return;
  case EventKind::ForceArrives:
    if (_event.subject <= UINT16_MAX)
    {
      m_world.Arrive(CommonLogic::ForceId{static_cast<std::uint16_t>(_event.subject)}, CommonLogic::SimTime::Milliseconds(_event.value),
                     m_now, m_queue, m_random);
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
  }
}

void Universe::FireSiegeFalls(SettlementId _settlement, CommonLogic::SimTime _since)
{
  if (!m_world.IsSiegeRunning(_settlement, _since))
  {
    return;
  }

  // Half of what each store holds above its reserve, rounded down to the tenth.
  Plunder plunder;
  for (const std::uint32_t pool : m_world.PoolsOf(m_world.SettlementAt(_settlement).region))
  {
    PoolState& state = m_pools[pool];
    const std::int64_t taken = std::max<std::int64_t>(0, state.pool.AmountTenthsAt(m_now) - state.reserveTenths) / 2;
    if (taken == 0)
    {
      continue;
    }
    state.pool.Add(m_now, -taken);
    Predict(pool);
    (state.resource == CommonLogic::Resource::Materials ? plunder.materialsTenths : plunder.propellantTenths) += taken;
  }
  static_cast<void>(m_world.Sack(_settlement, plunder, m_now, m_delayScaleHundredths, m_queue));
  UpdateRates(_settlement);
}

void Universe::UpdateRates(SettlementId _settlement)
{
  for (const Share& share : m_world.SettlementAt(_settlement).shares)
  {
    UpdateRate(share.pool);
  }
}

void Universe::UpdateRate(std::uint32_t _pool)
{
  PoolState& state = m_pools.at(_pool);
  std::int64_t rate = state.baseRatePerDayTenths;
  for (const Settlement& settlement : m_world.Settlements())
  {
    const bool stopped = settlement.OutputStoppedAt(m_now);
    for (const Share& share : settlement.shares)
    {
      if (share.pool == _pool && (share.ratePerDayTenths < 0 || !stopped))
      {
        rate += share.ratePerDayTenths;
      }
    }
  }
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
    break;
  case EventKind::SensorSweep:
  case EventKind::MessageDelivery:
  case EventKind::OrderDone:
  case EventKind::ForceArrives:
  case EventKind::SiegeFalls:
  case EventKind::OutputResumes:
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
  state.empty = amount == 0;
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
