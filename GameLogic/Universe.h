#pragma once

#include "EventQueue.h"
#include "Pool.h"
#include "Random.h"
#include "SaveArchive.h"
#include "SimTime.h"
#include "Tuning.h"
#include "World.h"

#include <cstdint>
#include <optional>
#include <vector>

namespace GameLogic
{

/// The simulation, run by events (MvpPlan 3.5, 3.6): the clock, the event queue, the generator,
/// the pools, and the world with the views of its places. The orders of the seat join it in the
/// stage that needs them.
///
/// State is held in integers and changes only inside events (ADR-005). Running straight to a time,
/// and saving, loading and catching up to the same time, give the same state, bit for bit, within
/// one build on one machine.
class Universe
{
public:
  /// A new run at sim time 0. The seed and the stream start the run's one generator.
  Universe(std::uint64_t _seed, std::uint64_t _stream, std::int32_t _delayScaleHundredths = CommonLogic::LIGHT_DELAY_SCALE_HUNDREDTHS);

  [[nodiscard]] CommonLogic::SimTime Now() const noexcept
  {
    return m_now;
  }
  [[nodiscard]] std::int32_t DelayScaleHundredths() const noexcept
  {
    return m_delayScaleHundredths;
  }
  [[nodiscard]] std::size_t PendingEventCount() const noexcept
  {
    return m_queue.Size();
  }
  /// How many events have fired since this universe was built or loaded. A measure (S3.8), not
  /// state: it is not saved, and a loaded universe starts it again at zero.
  [[nodiscard]] std::uint64_t EventsFired() const noexcept
  {
    return m_eventsFired;
  }

  /// Fires every event due at or before _target, in order, each at its own time, then sets the
  /// clock to _target. A target in the past changes nothing and returns false.
  bool AdvanceTo(CommonLogic::SimTime _target);

  // ── Pools (MvpPlan 3.6) ─────────────────────────────────────────────────────────────────────────

  /// A new pool, as of now. Its threshold events are scheduled at once.
  std::uint32_t AddPool(std::int64_t _amountTenths, std::int64_t _ratePerDayTenths);

  [[nodiscard]] std::size_t PoolCount() const noexcept
  {
    return m_pools.size();
  }
  [[nodiscard]] std::int64_t PoolAmountTenths(std::uint32_t _pool) const;
  [[nodiscard]] std::int64_t PoolRatePerDayTenths(std::uint32_t _pool) const;

  /// The supply alarm: the pool is falling and would last fewer than SUPPLY_ALARM_DAYS.
  [[nodiscard]] bool IsPoolLow(std::uint32_t _pool) const;

  /// The pool has run dry. It stays at zero, whatever its rate, until something is delivered.
  [[nodiscard]] bool IsPoolEmpty(std::uint32_t _pool) const;

  /// A delivery of _amountTenths at _time, or a withdrawal if it is negative. False, and nothing
  /// scheduled, for a time in the past or a pool that does not exist.
  bool ScheduleDelivery(std::uint32_t _pool, CommonLogic::SimTime _time, std::int64_t _amountTenths);

  /// A change of the pool's rate at _time, on the same terms.
  bool ScheduleRateChange(std::uint32_t _pool, CommonLogic::SimTime _time, std::int64_t _ratePerDayTenths);

  // ── The world and what each place knows (MvpPlan 3.4, 3.5) ─────────────────────────────────────

  [[nodiscard]] const CommonLogic::StarSystem& System() const noexcept
  {
    return m_world.System();
  }

  CommonLogic::ForceId AddForce(CommonLogic::EmpireId _empire, std::int32_t _strengthPoints, CommonLogic::BodyId _body)
  {
    return m_world.AddForce(_empire, _strengthPoints, _body);
  }
  std::optional<CommonLogic::ForceId> AddForceInFlight(CommonLogic::EmpireId _empire, std::int32_t _strengthPoints,
                                                       CommonLogic::BodyId _from, CommonLogic::BodyId _to, CommonLogic::SimTime _departure,
                                                       const CommonLogic::FlightProfile& _profile)
  {
    return m_world.AddForceInFlight(_empire, _strengthPoints, _from, _to, _departure, _profile);
  }
  CommonLogic::PlaceId AddRegion(CommonLogic::EmpireId _empire, CommonLogic::BodyId _body)
  {
    return m_world.AddRegion(_empire, _body);
  }
  std::optional<CommonLogic::SeatId> AddSeat(CommonLogic::EmpireId _empire, CommonLogic::BodyId _body,
                                             std::optional<CommonLogic::ForceId> _aboard = std::nullopt)
  {
    return m_world.AddSeat(_empire, _body, _aboard, m_now);
  }
  std::optional<CommonLogic::PlaceId> AddCommand(CommonLogic::ForceId _force)
  {
    return m_world.AddCommand(_force);
  }
  bool AssignPool(CommonLogic::PlaceId _region, std::uint32_t _pool)
  {
    return _pool < m_pools.size() && m_world.AssignPool(_region, _pool);
  }

  /// A sensor that sweeps from now on, every SENSOR_SWEEP_SECONDS.
  std::optional<CommonLogic::SensorId> AddSensor(CommonLogic::EmpireId _empire, CommonLogic::BodyId _body, CommonLogic::PlaceId _region,
                                                 const CommonLogic::SensorReach& _reach)
  {
    return m_world.AddSensor(_empire, _body, _region, _reach, m_now, m_queue);
  }

  /// What the seat knows. This, and nothing else of the universe, is what the client half reads.
  [[nodiscard]] const CommonLogic::PlaceView& View(CommonLogic::SeatId _seat) const
  {
    return m_world.PlaceAt(m_world.SeatPlace(_seat)).view;
  }

  // ── Orders (MvpPlan 3.5) ────────────────────────────────────────────────────────────────────────

  /// The four moments _request would have if _seat sent it now, from what the seat knows.
  [[nodiscard]] std::optional<CommonLogic::OrderMoments> Draft(CommonLogic::SeatId _seat, const CommonLogic::OrderRequest& _request) const
  {
    return m_world.Draft(_seat, _request, m_now, m_delayScaleHundredths);
  }

  /// Sends _request from _seat now. Its id, or nothing when it cannot be drafted.
  std::optional<std::uint64_t> Submit(CommonLogic::SeatId _seat, const CommonLogic::OrderRequest& _request)
  {
    return m_world.Submit(_seat, _request, m_now, m_delayScaleHundredths, m_queue);
  }

  /// The truth, for GameLogic and its tests: the regions' commanders read their own views from it.
  [[nodiscard]] const World& Truth() const noexcept
  {
    return m_world;
  }

  // ── Saving (ADR-006) ────────────────────────────────────────────────────────────────────────────

  [[nodiscard]] NeuronCore::SaveArchive Save() const;

  /// The universe a save holds, or nothing when the archive is not one this build wrote: a wrong
  /// magic number, another version, a value out of range, or bytes left over.
  [[nodiscard]] static std::optional<Universe> Load(NeuronCore::SaveArchive& _archive);

  /// A hash of the whole state, which is the hash of its save.
  [[nodiscard]] std::uint64_t StateHash() const;

private:
  struct PoolState
  {
    CommonLogic::Pool pool;
    bool low = false;
    bool empty = false;
    std::optional<EventHandle> lowEvent;
    std::optional<EventHandle> emptyEvent;

    void Serialize(NeuronCore::SaveArchive& _archive);
  };

  Universe() = default;

  void Serialize(NeuronCore::SaveArchive& _archive);

  /// What a loaded universe must satisfy beyond its bytes reading cleanly: no event in the past or
  /// for a pool that does not exist, and every predicted event still pending.
  [[nodiscard]] bool IsConsistent() const;

  void Fire(const Event& _event);
  void FirePool(const Event& _event);

  /// Recomputes the pool's alarm and reschedules its threshold events, cancelling those it had.
  /// Called inside an event, and when the pool is added; never between events.
  void Predict(std::uint32_t _pool);

  CommonLogic::SimTime m_now;
  std::int32_t m_delayScaleHundredths = CommonLogic::LIGHT_DELAY_SCALE_HUNDREDTHS;
  NeuronCore::Random m_random;
  EventQueue m_queue;
  std::vector<PoolState> m_pools;
  World m_world;
  std::uint64_t m_eventsFired = 0;
};

} // namespace GameLogic
