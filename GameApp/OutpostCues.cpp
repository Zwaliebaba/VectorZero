#include "pch.h"

#include "OutpostCues.h"

#include "Module.h"
#include "SeatText.h"
#include "TopBar.h"

#include <algorithm>
#include <array>
#include <cmath>
#include <format>
#include <numbers>

namespace GameApp
{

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

FacilityFamily FamilyOf(ModuleKind _kind) noexcept
{
  switch (_kind)
  {
  case ModuleKind::Command:
    return FacilityFamily::Command;
  case ModuleKind::Mine:
  case ModuleKind::IceWorks:
    return FacilityFamily::Production;
  case ModuleKind::Depot:
  case ModuleKind::Dock:
    return FacilityFamily::Storage;
  case ModuleKind::Defenses:
    return FacilityFamily::Shield;
  case ModuleKind::Habitat:
  case ModuleKind::Lab:
  case ModuleKind::Shipyard:
  case ModuleKind::Array:
    return FacilityFamily::Support;
  }
  return FacilityFamily::Support;
}

FacilityState FacilityStateOf(const BaseSnapshot& _base, std::uint32_t _site) noexcept
{
  std::optional<ModuleKind> kind;
  std::int32_t level = 0;
  if (_site == WALLS)
  {
    kind = ModuleKind::Defenses;
    level = _base.walls;
  }
  else if (_site < _base.sites.size())
  {
    kind = _base.sites[_site].kind;
    level = _base.sites[_site].level;
  }
  const bool standing = kind.has_value() && MarkStateOf(level) == ModuleMarkState::Built;
  if (standing)
  {
    const GoodReading* output = *kind == ModuleKind::Mine       ? &_base.pool.materials
                                : *kind == ModuleKind::IceWorks ? &_base.pool.propellant
                                                                : nullptr;
    return output != nullptr && StoreStateOf(*output) == StoreState::Losing ? FacilityState::OutputLost : FacilityState::Operational;
  }
  const QueueMark queued = QueueMarkOn(_base, _site);
  if (queued.ring)
  {
    return FacilityState::Building;
  }
  if (queued.place.has_value())
  {
    return FacilityState::Planned;
  }
  return _site == WALLS ? FacilityState::NotBuilt : FacilityState::Free;
}

std::vector<NeuronClient::Point> FacilityOutline(std::optional<FacilityFamily> _family, NeuronClient::Point _center, float _half)
{
  using NeuronClient::Point;
  const float pi = std::numbers::pi_v<float>;
  std::vector<Point> points;
  const auto around = [&](int _corners, float _radius, float _startRadians)
  {
    points.reserve(static_cast<std::size_t>(_corners));
    for (int corner = 0; corner < _corners; ++corner)
    {
      const float angle = _startRadians + 2.0f * pi * static_cast<float>(corner) / static_cast<float>(_corners);
      points.push_back({_center.x + _radius * std::cos(angle), _center.y + _radius * std::sin(angle)});
    }
  };
  if (!_family.has_value() || *_family == FacilityFamily::Support)
  {
    around(24, _half, -0.5f * pi);
    return points;
  }
  switch (*_family)
  {
  case FacilityFamily::Command:
    around(6, _half * 1.12f, -0.5f * pi); // a hexagon, a point up
    break;
  case FacilityFamily::Production:
    around(4, _half * 1.18f, -0.5f * pi); // a diamond
    break;
  case FacilityFamily::Storage:
    around(4, _half * 1.2f, -0.25f * pi); // a square, its sides level
    break;
  case FacilityFamily::Shield:
  {
    // A dome: a half ellipse over a flat base, the base a little below the middle, its top as high as
    // the other shapes' tops.
    const float base = _center.y + _half * 0.6f;
    const float across = _half * 1.15f;
    const float up = _half * 1.6f;
    constexpr int ARC_POINTS = 16;
    points.reserve(ARC_POINTS + 1);
    for (int step = 0; step <= ARC_POINTS; ++step)
    {
      const float angle = pi + pi * static_cast<float>(step) / static_cast<float>(ARC_POINTS);
      points.push_back({_center.x + across * std::cos(angle), base + up * std::sin(angle)});
    }
    break;
  }
  case FacilityFamily::Support:
    break;
  }
  return points;
}

std::wstring FacilityStatusText(FacilityState _state)
{
  return _state == FacilityState::OutputLost ? std::wstring(L"Store full · output lost") : std::wstring();
}

std::wstring FacilitySubtitle(const BaseSnapshot& _base, std::uint32_t _site)
{
  const FacilityState state = FacilityStateOf(_base, _site);
  const std::wstring where = _site == WALLS ? std::wstring(L"Round the base") : std::format(L"Site {}", _site + 1);
  switch (state)
  {
  case FacilityState::Free:
    return L"Free site";
  case FacilityState::NotBuilt:
    return where + L" · on no site";
  case FacilityState::Planned:
    return where + L" · queued";
  case FacilityState::Building:
    return where + L" · building";
  case FacilityState::OutputLost:
    return where + L" · store full, output lost";
  case FacilityState::Operational:
    break;
  }
  const ModuleKind kind = _site == WALLS ? ModuleKind::Defenses : _base.sites[_site].kind.value_or(ModuleKind::Command);
  const std::int32_t level = _site == WALLS ? _base.walls : _base.sites[_site].level;
  std::wstring line = where + L" · operational";
  if (kind == ModuleKind::Mine)
  {
    line += std::format(L" · {} materials a day", UnitsText(CommonLogic::MineMaterialsPerDayTenths(level)));
  }
  else if (kind == ModuleKind::IceWorks)
  {
    line += std::format(L" · {} propellant a day", UnitsText(CommonLogic::IceWorksPropellantPerDayTenths(level)));
  }
  const std::int32_t staff = CommonLogic::StaffFor(kind, level);
  if (staff > 0)
  {
    line += std::format(L" · {} staff", staff);
  }
  const QueueMark queued = QueueMarkOn(_base, _site);
  if (queued.ring)
  {
    line += L" · upgrading";
  }
  else if (queued.place.has_value())
  {
    line += L" · upgrade queued";
  }
  return line;
}

float NightShareAt(NeuronClient::Point _at, NeuronClient::Point _center, float _radius, std::array<float, 3> _light) noexcept
{
  if (!(_radius > 0.0f))
  {
    return 0.0f;
  }
  const float x = (_at.x - _center.x) / _radius;
  const float y = -(_at.y - _center.y) / _radius;
  const float z = std::sqrt(std::clamp(1.0f - x * x - y * y, 0.0f, 1.0f));
  const float length = std::sqrt(_light[0] * _light[0] + _light[1] * _light[1] + _light[2] * _light[2]);
  if (!(length > 0.0f))
  {
    return 0.0f;
  }
  const float facing = (x * _light[0] + y * _light[1] + z * _light[2]) / length;
  // smoothstep(-0.18, 0.45, facing), as the shader's daylight.
  const float t = std::clamp((facing + 0.18f) / 0.63f, 0.0f, 1.0f);
  return 1.0f - t * t * (3.0f - 2.0f * t);
}

std::vector<NeuronClient::Point> SiteLightOffsets(std::uint32_t _site, std::int32_t _level)
{
  std::vector<NeuronClient::Point> offsets;
  if (_level <= 0)
  {
    return offsets;
  }
  const std::size_t count = std::min<std::size_t>(SITE_LIGHTS_MOST, 2 * static_cast<std::size_t>(_level));
  offsets.reserve(count);
  // A small hash of the site and the light's index, so the same site lays out the same lights.
  std::uint32_t state = 0x9E3779B9u ^ (_site * 0x85EBCA6Bu);
  const auto next = [&state]()
  {
    state ^= state << 13;
    state ^= state >> 17;
    state ^= state << 5;
    return static_cast<float>(state & 0xFFFFu) / 65535.0f;
  };
  const float pi = std::numbers::pi_v<float>;
  for (std::size_t light = 0; light < count; ++light)
  {
    const float angle = 2.0f * pi * (static_cast<float>(light) + next() * 0.7f) / static_cast<float>(count);
    const float distance = 1.45f + next() * 0.9f;
    offsets.push_back({distance * std::cos(angle), distance * std::sin(angle)});
  }
  return offsets;
}

float DockedShipAngle(std::size_t _index, std::size_t _count, CommonLogic::SimTime _now) noexcept
{
  const double pi = std::numbers::pi;
  const double period = NeuronClient::MOTION_ORBIT_PERIOD_SECONDS;
  const double turn = std::fmod(_now.InSeconds(), period) / period;
  const double apart = _count > 1 ? (0.5 * pi) / static_cast<double>(_count - 1) : 0.0;
  const double angle = 0.75 * pi + apart * static_cast<double>(_index) + 2.0 * pi * turn;
  return static_cast<float>(std::fmod(angle, 2.0 * pi));
}

} // namespace GameApp
