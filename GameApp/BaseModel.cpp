#include "pch.h"

#include "BaseModel.h"

#include <algorithm>
#include <cstdint>
#include <format>
#include <string>
#include <string_view>

namespace GameApp
{

std::wstring_view ModuleName(ModuleKind _kind) noexcept
{
  switch (_kind)
  {
  case ModuleKind::Command:
    return L"Command";
  case ModuleKind::Mine:
    return L"Mine";
  case ModuleKind::IceWorks:
    return L"Ice works";
  case ModuleKind::Depot:
    return L"Depot";
  case ModuleKind::Shipyard:
    return L"Shipyard";
  case ModuleKind::Array:
    return L"Array";
  case ModuleKind::Lab:
    return L"Lab";
  case ModuleKind::Defenses:
    return L"Defences";
  case ModuleKind::Dock:
    return L"Dock";
  case ModuleKind::Habitat:
    return L"Habitat";
  }
  return L"Module";
}

std::wstring ModuleLevelName(ModuleKind _kind, std::uint32_t _level)
{
  return std::format(L"{} {}", ModuleName(_kind), _level);
}

std::wstring UnitsText(std::int64_t _tenths)
{
  const std::int64_t magnitude = _tenths < 0 ? -_tenths : _tenths;
  const std::wstring sign = _tenths < 0 ? L"-" : L"";
  if (magnitude % 10 == 0)
  {
    return std::format(L"{}{}", sign, magnitude / 10);
  }
  return std::format(L"{}{}.{}", sign, magnitude / 10, magnitude % 10);
}

std::uint32_t BaseSnapshot::SitesUsed() const noexcept
{
  return static_cast<std::uint32_t>(std::ranges::count_if(sites, [](const BaseSite& _site) { return _site.module.has_value(); }));
}

const BaseQueueEntry* BaseSnapshot::QueuedOn(std::uint32_t _site) const noexcept
{
  const auto found = std::ranges::find(queue, _site, &BaseQueueEntry::site);
  return found == queue.end() ? nullptr : &*found;
}

} // namespace GameApp
