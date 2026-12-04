#include "pch.h"

#include "SimTime.h"

#include "SaveArchive.h"

#include <array>
#include <cmath>
#include <format>
#include <string_view>

namespace CommonLogic
{

namespace
{

// A time computed in seconds lands on a whole millisecond only up to rounding error. Anything
// within a nanosecond of a millisecond is taken to be on it, so that 1.5 s is 1500 ms and not 1501.
constexpr double ROUNDING_SLACK_MILLISECONDS = 1e-6;

constexpr std::int64_t MINUTES_PER_DAY = MILLISECONDS_PER_DAY / MILLISECONDS_PER_MINUTE;

constexpr std::array<std::string_view, 7> WEEKDAYS = {"Mon", "Tue", "Wed", "Thu", "Fri", "Sat", "Sun"};

} // namespace

SimDuration SimDuration::SecondsRoundedUp(double _seconds) noexcept
{
  const double milliseconds = _seconds * static_cast<double>(MILLISECONDS_PER_SECOND);
  return SimDuration(static_cast<std::int64_t>(std::ceil(milliseconds - ROUNDING_SLACK_MILLISECONDS)));
}

void SimDuration::Serialize(NeuronCore::SaveArchive& _archive)
{
  _archive.Value(m_milliseconds);
}

void SimTime::Serialize(NeuronCore::SaveArchive& _archive)
{
  _archive.Value(m_sinceStart);
}

SimTime SimTimeRoundedDown(double _secondsSinceStart) noexcept
{
  const double milliseconds = _secondsSinceStart * static_cast<double>(MILLISECONDS_PER_SECOND);
  return SimTime::Milliseconds(static_cast<std::int64_t>(std::floor(milliseconds + ROUNDING_SLACK_MILLISECONDS)));
}

std::string FormatClock(SimTime _time, SimDuration _startSinceMonday)
{
  const std::int64_t sinceMonday = _time.InMilliseconds() + _startSinceMonday.InMilliseconds();
  const std::int64_t minutes = FloorDivide(sinceMonday, MILLISECONDS_PER_MINUTE);
  const std::int64_t days = FloorDivide(minutes, MINUTES_PER_DAY);
  const std::int64_t minuteOfDay = minutes - days * MINUTES_PER_DAY;
  const auto weekday = static_cast<std::size_t>(days - FloorDivide(days, 7) * 7);
  return std::format("{} {:02}:{:02}", WEEKDAYS[weekday], minuteOfDay / 60, minuteOfDay % 60);
}

std::string FormatDuration(SimDuration _duration)
{
  const std::int64_t milliseconds = _duration.InMilliseconds();
  if (milliseconds < 0)
  {
    return "-" + FormatDuration(-_duration);
  }

  if (milliseconds < 10 * MILLISECONDS_PER_SECOND)
  {
    const std::int64_t hundredths = milliseconds / 10;
    return std::format("{}.{:02} s", hundredths / 100, hundredths % 100);
  }
  if (milliseconds < MILLISECONDS_PER_MINUTE)
  {
    return std::format("{} s", milliseconds / MILLISECONDS_PER_SECOND);
  }
  if (milliseconds < MILLISECONDS_PER_HOUR)
  {
    return std::format("{} min", milliseconds / MILLISECONDS_PER_MINUTE);
  }
  if (milliseconds < MILLISECONDS_PER_DAY)
  {
    const std::int64_t hours = milliseconds / MILLISECONDS_PER_HOUR;
    const std::int64_t minutes = (milliseconds % MILLISECONDS_PER_HOUR) / MILLISECONDS_PER_MINUTE;
    return minutes == 0 ? std::format("{} h", hours) : std::format("{} h {} min", hours, minutes);
  }

  const std::int64_t days = milliseconds / MILLISECONDS_PER_DAY;
  const std::int64_t hours = (milliseconds % MILLISECONDS_PER_DAY) / MILLISECONDS_PER_HOUR;
  const std::string dayText = days == 1 ? std::string("1 day") : std::format("{} days", days);
  return hours == 0 ? dayText : std::format("{} {} h", dayText, hours);
}

} // namespace CommonLogic
