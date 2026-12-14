#pragma once

#include <compare>
#include <cstdint>
#include <string>

namespace NeuronCore
{
class SaveArchive;
}

namespace CommonLogic
{

inline constexpr std::int64_t MILLISECONDS_PER_SECOND = 1'000;
inline constexpr std::int64_t MILLISECONDS_PER_MINUTE = 60 * MILLISECONDS_PER_SECOND;
inline constexpr std::int64_t MILLISECONDS_PER_HOUR = 60 * MILLISECONDS_PER_MINUTE;
inline constexpr std::int64_t MILLISECONDS_PER_DAY = 24 * MILLISECONDS_PER_HOUR;

/// Integer division rounded towards minus infinity, which is what a clock and a pool need for a
/// time or an amount that may be negative. C++ division rounds towards zero.
[[nodiscard]] constexpr std::int64_t FloorDivide(std::int64_t _value, std::int64_t _divisor) noexcept
{
  const std::int64_t quotient = _value / _divisor;
  return (_value % _divisor != 0 && (_value < 0) != (_divisor < 0)) ? quotient - 1 : quotient;
}

/// A span of sim time, in whole milliseconds (MvpPlan 3.2, ADR-004).
class SimDuration
{
public:
  constexpr SimDuration() noexcept = default;

  [[nodiscard]] static constexpr SimDuration Milliseconds(std::int64_t _milliseconds) noexcept
  {
    return SimDuration(_milliseconds);
  }
  [[nodiscard]] static constexpr SimDuration Seconds(std::int64_t _seconds) noexcept
  {
    return SimDuration(_seconds * MILLISECONDS_PER_SECOND);
  }
  [[nodiscard]] static constexpr SimDuration Minutes(std::int64_t _minutes) noexcept
  {
    return SimDuration(_minutes * MILLISECONDS_PER_MINUTE);
  }
  [[nodiscard]] static constexpr SimDuration Hours(std::int64_t _hours) noexcept
  {
    return SimDuration(_hours * MILLISECONDS_PER_HOUR);
  }
  [[nodiscard]] static constexpr SimDuration Days(std::int64_t _days) noexcept
  {
    return SimDuration(_days * MILLISECONDS_PER_DAY);
  }

  /// The smallest whole number of milliseconds that is not shorter than _seconds. Every time the
  /// simulation computes in seconds, a flight or a light delay, enters it through here, so that
  /// what is late is never reported early.
  [[nodiscard]] static SimDuration SecondsRoundedUp(double _seconds) noexcept;

  [[nodiscard]] constexpr std::int64_t InMilliseconds() const noexcept
  {
    return m_milliseconds;
  }
  [[nodiscard]] constexpr double InSeconds() const noexcept
  {
    return static_cast<double>(m_milliseconds) / static_cast<double>(MILLISECONDS_PER_SECOND);
  }
  [[nodiscard]] constexpr double InHours() const noexcept
  {
    return static_cast<double>(m_milliseconds) / static_cast<double>(MILLISECONDS_PER_HOUR);
  }
  [[nodiscard]] constexpr double InDays() const noexcept
  {
    return static_cast<double>(m_milliseconds) / static_cast<double>(MILLISECONDS_PER_DAY);
  }

  [[nodiscard]] friend constexpr SimDuration operator+(SimDuration _a, SimDuration _b) noexcept
  {
    return SimDuration(_a.m_milliseconds + _b.m_milliseconds);
  }
  [[nodiscard]] friend constexpr SimDuration operator-(SimDuration _a, SimDuration _b) noexcept
  {
    return SimDuration(_a.m_milliseconds - _b.m_milliseconds);
  }
  [[nodiscard]] friend constexpr SimDuration operator-(SimDuration _a) noexcept
  {
    return SimDuration(-_a.m_milliseconds);
  }
  [[nodiscard]] friend constexpr SimDuration operator*(SimDuration _a, std::int64_t _factor) noexcept
  {
    return SimDuration(_a.m_milliseconds * _factor);
  }
  [[nodiscard]] friend constexpr SimDuration operator*(std::int64_t _factor, SimDuration _a) noexcept
  {
    return SimDuration(_a.m_milliseconds * _factor);
  }
  constexpr SimDuration& operator+=(SimDuration _other) noexcept
  {
    m_milliseconds += _other.m_milliseconds;
    return *this;
  }
  constexpr SimDuration& operator-=(SimDuration _other) noexcept
  {
    m_milliseconds -= _other.m_milliseconds;
    return *this;
  }

  [[nodiscard]] friend constexpr auto operator<=>(const SimDuration&, const SimDuration&) noexcept = default;

  void Serialize(NeuronCore::SaveArchive& _archive);

private:
  explicit constexpr SimDuration(std::int64_t _milliseconds) noexcept
    : m_milliseconds(_milliseconds)
  {
  }

  std::int64_t m_milliseconds = 0;
};

/// A moment in sim time: whole milliseconds since the run began. It never holds wall time; the
/// one place that maps wall time to sim time is the client's wall-clock seam (MvpPlan 3.2).
class SimTime
{
public:
  constexpr SimTime() noexcept = default;

  /// The moment the run began.
  [[nodiscard]] static constexpr SimTime Start() noexcept
  {
    return {};
  }
  [[nodiscard]] static constexpr SimTime Milliseconds(std::int64_t _sinceStart) noexcept
  {
    return SimTime(_sinceStart);
  }

  [[nodiscard]] constexpr std::int64_t InMilliseconds() const noexcept
  {
    return m_sinceStart;
  }
  /// Seconds since the run began, for the continuous functions of position (Orbit, Flight).
  [[nodiscard]] constexpr double InSeconds() const noexcept
  {
    return static_cast<double>(m_sinceStart) / static_cast<double>(MILLISECONDS_PER_SECOND);
  }

  [[nodiscard]] friend constexpr SimTime operator+(SimTime _time, SimDuration _duration) noexcept
  {
    return SimTime(_time.m_sinceStart + _duration.InMilliseconds());
  }
  [[nodiscard]] friend constexpr SimTime operator+(SimDuration _duration, SimTime _time) noexcept
  {
    return SimTime(_time.m_sinceStart + _duration.InMilliseconds());
  }
  [[nodiscard]] friend constexpr SimTime operator-(SimTime _time, SimDuration _duration) noexcept
  {
    return SimTime(_time.m_sinceStart - _duration.InMilliseconds());
  }
  [[nodiscard]] friend constexpr SimDuration operator-(SimTime _later, SimTime _earlier) noexcept
  {
    return SimDuration::Milliseconds(_later.m_sinceStart - _earlier.m_sinceStart);
  }
  constexpr SimTime& operator+=(SimDuration _duration) noexcept
  {
    m_sinceStart += _duration.InMilliseconds();
    return *this;
  }

  [[nodiscard]] friend constexpr auto operator<=>(const SimTime&, const SimTime&) noexcept = default;

  void Serialize(NeuronCore::SaveArchive& _archive);

private:
  explicit constexpr SimTime(std::int64_t _sinceStart) noexcept
    : m_sinceStart(_sinceStart)
  {
  }

  std::int64_t m_sinceStart = 0;
};

/// The latest whole millisecond that is not after _secondsSinceStart: the moment light left a
/// ship, rounded so that what is old is never reported as new.
[[nodiscard]] SimTime SimTimeRoundedDown(double _secondsSinceStart) noexcept;

/// "Mon 07:00": the weekday and the clock time, to the minute, rounded down. The run's start is
/// _startSinceMonday after midnight at the start of a Monday; the scenario starts at Monday 07:00,
/// which is SimDuration::Hours(7) (MvpPlan 3.2, section 12).
[[nodiscard]] std::string FormatClock(SimTime _time, SimDuration _startSinceMonday);

/// A span for a person to read, rounded down to the last unit shown: "1.28 s" under ten seconds,
/// "45 s" under a minute, "12 min" under an hour, "14 h 29 min" under a day, then "3 days 4 h".
/// A negative span is the same text after a minus sign.
[[nodiscard]] std::string FormatDuration(SimDuration _duration);

/// The first moment after _now that is a whole number of _interval from the start of the run: when a
/// far region's daily summary goes (D51), and a trader calls. A shared rule, so that the client can
/// tell when the summary it waits for is sent (C-03).
[[nodiscard]] constexpr SimTime NextOnTheHour(SimTime _now, SimDuration _interval) noexcept
{
  const std::int64_t interval = _interval.InMilliseconds();
  const std::int64_t since = (_now - SimTime::Start()).InMilliseconds();
  return SimTime::Start() + SimDuration::Milliseconds((since / interval + 1) * interval);
}

} // namespace CommonLogic
