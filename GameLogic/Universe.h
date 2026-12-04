#pragma once

#include "EventQueue.h"
#include "Pool.h"
#include "Random.h"
#include "SaveArchive.h"
#include "SimTime.h"
#include "Tuning.h"

#include <cstdint>
#include <optional>
#include <vector>

namespace GameLogic
{

/// The simulation, run by events (MvpPlan 3.5, 3.6). This is the stage 1 skeleton: the clock, the
/// event queue, the generator and the pools. The truth of the world, the views of each place and
/// the orders of the seat join it in the stages that need them.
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

  /// Recomputes the pool's alarm and reschedules its threshold events, cancelling those it had.
  /// Called inside an event, and when the pool is added; never between events.
  void Predict(std::uint32_t _pool);

  CommonLogic::SimTime m_now;
  std::int32_t m_delayScaleHundredths = CommonLogic::LIGHT_DELAY_SCALE_HUNDREDTHS;
  NeuronCore::Random m_random;
  EventQueue m_queue;
  std::vector<PoolState> m_pools;
};

} // namespace GameLogic
