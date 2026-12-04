#include "pch.h"

#include "Pool.h"

#include "SaveArchive.h"

#include <algorithm>

namespace CommonLogic
{

Pool::Pool(std::int64_t _amountTenths, std::int64_t _ratePerDayTenths, SimTime _since) noexcept
  : m_amountTenths(std::max<std::int64_t>(0, _amountTenths)),
    m_ratePerDayTenths(_ratePerDayTenths),
    m_since(_since)
{
}

std::int64_t Pool::AmountTenthsAt(SimTime _time) const noexcept
{
  const std::int64_t elapsed = (_time - m_since).InMilliseconds();
  return std::max<std::int64_t>(0, m_amountTenths + FloorDivide(m_ratePerDayTenths * elapsed, MILLISECONDS_PER_DAY));
}

void Pool::SetRate(SimTime _time, std::int64_t _ratePerDayTenths) noexcept
{
  Rebase(_time);
  m_ratePerDayTenths = _ratePerDayTenths;
}

void Pool::Add(SimTime _time, std::int64_t _deltaTenths) noexcept
{
  Rebase(_time);
  m_amountTenths = std::max<std::int64_t>(0, m_amountTenths + _deltaTenths);
}

std::optional<SimTime> Pool::FirstTimeBelow(std::int64_t _levelTenths) const noexcept
{
  if (m_amountTenths < _levelTenths)
  {
    return m_since;
  }
  if (m_ratePerDayTenths >= 0)
  {
    return std::nullopt;
  }

  // amount + floor(rate * e / day) < level  <=>  rate * e < (level - amount) * day, for a whole
  // level; with the rate negative that is e > (amount - level) * day / -rate.
  const std::int64_t elapsed = (m_amountTenths - _levelTenths) * MILLISECONDS_PER_DAY / -m_ratePerDayTenths + 1;
  return m_since + SimDuration::Milliseconds(elapsed);
}

void Pool::Serialize(NeuronCore::SaveArchive& _archive)
{
  _archive.Value(m_amountTenths);
  _archive.Value(m_ratePerDayTenths);
  m_since.Serialize(_archive);
  if (m_amountTenths < 0)
  {
    _archive.Fail();
  }
}

void Pool::Rebase(SimTime _time) noexcept
{
  m_amountTenths = AmountTenthsAt(_time);
  m_since = _time;
}

} // namespace CommonLogic
