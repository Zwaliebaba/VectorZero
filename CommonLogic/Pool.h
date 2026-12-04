#pragma once

#include "SimTime.h"

#include <cstdint>
#include <optional>

namespace NeuronCore
{
class SaveArchive;
}

namespace CommonLogic
{

/// What a store holds. The values are saved.
enum class Resource : std::uint8_t
{
  Materials = 0,
  Propellant = 1
};

/// A region's store of one resource, in tenths of a unit: an amount, a rate per day, and the time
/// of the last event that changed either (MvpPlan 3.6). Between events the amount is a formula of
/// time; it is only ever rebased inside an event, so a run that is saved and reloaded computes the
/// same amounts as one that was not.
class Pool
{
public:
  Pool() noexcept = default;
  Pool(std::int64_t _amountTenths, std::int64_t _ratePerDayTenths, SimTime _since) noexcept;

  /// The amount at _time, rounded down to the tenth: the amount at the last event plus the rate
  /// for the whole time since, and never less than zero. A pool that has run dry stays dry, at any
  /// rate, until something is added.
  [[nodiscard]] std::int64_t AmountTenthsAt(SimTime _time) const noexcept;

  [[nodiscard]] std::int64_t RatePerDayTenths() const noexcept
  {
    return m_ratePerDayTenths;
  }
  [[nodiscard]] SimTime Since() const noexcept
  {
    return m_since;
  }

  /// Rebases at _time, then changes the rate.
  void SetRate(SimTime _time, std::int64_t _ratePerDayTenths) noexcept;

  /// Rebases at _time, then adds _deltaTenths, which may be negative. The amount never goes under
  /// zero: a withdrawal of more than there is takes what there is.
  void Add(SimTime _time, std::int64_t _deltaTenths) noexcept;

  /// The first whole millisecond at which the amount is below _levelTenths: the pool's last event
  /// if it already is, and nothing if it never will be at the present rate.
  [[nodiscard]] std::optional<SimTime> FirstTimeBelow(std::int64_t _levelTenths) const noexcept;

  void Serialize(NeuronCore::SaveArchive& _archive);

  [[nodiscard]] friend bool operator==(const Pool&, const Pool&) noexcept = default;

private:
  void Rebase(SimTime _time) noexcept;

  std::int64_t m_amountTenths = 0;
  std::int64_t m_ratePerDayTenths = 0;
  SimTime m_since;
};

} // namespace CommonLogic
