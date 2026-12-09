#include "pch.h"

#include "OutpostCues.h"

#include "SeatText.h"

#include <algorithm>
#include <cmath>
#include <format>
#include <numbers>

namespace GameApp
{

namespace
{

[[nodiscard]] float ProgressBetween(std::optional<CommonLogic::SimTime> _start, CommonLogic::SimTime _finish,
                                    CommonLogic::SimTime _now) noexcept
{
  if (!_start.has_value() || _finish <= *_start)
  {
    return 0.0f;
  }
  return static_cast<float>(std::clamp((_now - *_start).InSeconds() / (_finish - *_start).InSeconds(), 0.0, 1.0));
}

} // namespace

float ProgressOf(const BaseQueueEntry& _entry, CommonLogic::SimTime _now) noexcept
{
  return ProgressBetween(_entry.Start(), _entry.finishes, _now);
}

float ProgressOf(const BaseResearchEntry& _entry, CommonLogic::SimTime _now) noexcept
{
  return ProgressBetween(_entry.Start(), _entry.finishes, _now);
}

float PulseOpacity(std::optional<double> _seconds) noexcept
{
  if (!_seconds.has_value())
  {
    return 1.0f;
  }
  // 0 at whole periods, 1 half a period after: a raised cosine, so the ease has no corners.
  const double phase = std::fmod(*_seconds, PULSE_PERIOD_SECONDS) / PULSE_PERIOD_SECONDS;
  const double rise = 0.5 - 0.5 * std::cos(2.0 * std::numbers::pi * phase);
  return PULSE_LOWEST_OPACITY + (1.0f - PULSE_LOWEST_OPACITY) * static_cast<float>(rise);
}

ModuleMarkState MarkStateOf(std::int32_t _level) noexcept
{
  return _level > 0 ? ModuleMarkState::Built : ModuleMarkState::NotBuilt;
}

std::wstring NotBuiltText(ModuleKind _kind)
{
  return std::format(L"{} · not built", ModuleLabel(_kind));
}

std::wstring QueuePlaceText(std::size_t _place)
{
  // 11th, 12th and 13th take "th", as every number ending in 0 or 4 to 9 does.
  const std::size_t lastTwo = _place % 100;
  const std::size_t last = _place % 10;
  const wchar_t* suffix = lastTwo >= 11 && lastTwo <= 13 ? L"th" : last == 1 ? L"st" : last == 2 ? L"nd" : last == 3 ? L"rd" : L"th";
  return std::format(L"{}{}", _place, suffix);
}

std::wstring HiddenJobsText(std::size_t _hidden)
{
  return _hidden == 0 ? std::wstring() : std::format(L" · {} MORE", _hidden);
}

std::wstring QueueHeadingText(std::size_t _used, std::int32_t _slots, std::size_t _hidden, HeadingLength _length)
{
  std::wstring slots = std::format(L"{} OF {} SLOTS", _used, _slots) + HiddenJobsText(_hidden);
  switch (_length)
  {
  case HeadingLength::Full:
    return L"BUILD QUEUE · " + slots;
  case HeadingLength::Short:
    return L"QUEUE · " + slots;
  case HeadingLength::Bare:
    return slots;
  }
  return slots;
}

std::wstring TimeLeftText(const std::optional<std::wstring>& _upgradeTo, CommonLogic::SimDuration _left)
{
  const std::wstring left = DurationText(_left) + L" left";
  return _upgradeTo.has_value() ? *_upgradeTo + L" · " + left : left;
}

QueueMark QueueMarkOn(const BaseSnapshot& _base, std::uint32_t _site) noexcept
{
  for (std::size_t index = 0; index < _base.queue.size(); ++index)
  {
    const BaseQueueEntry& entry = _base.queue[index];
    if (entry.site == _site)
    {
      return entry.UnderWay() ? QueueMark{true, std::nullopt} : QueueMark{false, index + 1};
    }
  }
  return {};
}

} // namespace GameApp
