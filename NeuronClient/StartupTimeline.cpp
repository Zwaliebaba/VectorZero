#include "pch.h"

#include "StartupTimeline.h"

#include <format>

namespace NeuronClient
{

namespace
{

constexpr double FILETIME_TICKS_PER_MILLISECOND = 10'000.0;

[[nodiscard]] std::uint64_t Ticks(const FILETIME& _time) noexcept
{
  return (static_cast<std::uint64_t>(_time.dwHighDateTime) << 32) | _time.dwLowDateTime;
}

} // namespace

double StartupTimeline::SinceProcessStart() noexcept
{
  FILETIME created = {};
  FILETIME exited = {};
  FILETIME kernel = {};
  FILETIME user = {};
  if (GetProcessTimes(GetCurrentProcess(), &created, &exited, &kernel, &user) == FALSE)
  {
    return 0.0;
  }
  // The system's clock, at its finest, against the moment the kernel stamped on the process when it made it.
  FILETIME now = {};
  GetSystemTimePreciseAsFileTime(&now);
  const std::uint64_t from = Ticks(created);
  const std::uint64_t to = Ticks(now);
  return to > from ? static_cast<double>(to - from) / FILETIME_TICKS_PER_MILLISECOND : 0.0;
}

void StartupTimeline::Mark(std::wstring_view _name)
{
  MarkAt(_name, SinceProcessStart());
}

void StartupTimeline::MarkAt(std::wstring_view _name, double _atMilliseconds)
{
  m_entries.push_back({std::wstring(_name), _atMilliseconds, false});
}

void StartupTimeline::AddPart(std::wstring_view _name, double _milliseconds)
{
  m_entries.push_back({std::wstring(_name), _milliseconds, true});
}

void StartupTimeline::AddFigure(std::wstring_view _name, double _value, std::wstring_view _unit)
{
  m_entries.push_back({std::wstring(_name), _value, true, std::wstring(_unit)});
}

std::vector<std::wstring> StartupTimeline::Lines() const
{
  std::vector<std::wstring> lines;
  lines.reserve(m_entries.size());
  double before = 0.0;
  for (const Entry& entry : m_entries)
  {
    if (entry.part)
    {
      lines.push_back(std::format(L"Vector:Zero startup:   {:<26} {:>9.1f} {}\n", entry.name, entry.milliseconds, entry.unit));
      continue;
    }
    lines.push_back(std::format(L"Vector:Zero startup: {:<28} at {:>9.1f} ms, +{:.1f} ms\n", entry.name, entry.milliseconds,
                                entry.milliseconds - before));
    before = entry.milliseconds;
  }
  return lines;
}

void StartupTimeline::Report() const
{
  for (const std::wstring& line : Lines())
  {
    OutputDebugStringW(line.c_str());
  }
}

} // namespace NeuronClient
