#include "pch.h"

#include "OutpostState.h"

#include "Tuning.h"

#include <algorithm>
#include <cstddef>
#include <cstdint>
#include <optional>

namespace CommonLogic
{

namespace
{

[[nodiscard]] constexpr std::size_t IndexOf(ModuleKind _kind) noexcept
{
  return static_cast<std::size_t>(_kind);
}

[[nodiscard]] constexpr ModuleKind KindAt(std::size_t _index) noexcept
{
  return static_cast<ModuleKind>(_index);
}

} // namespace

std::int32_t OutpostState::Level(ModuleKind _kind) const noexcept
{
  const std::size_t index = IndexOf(_kind);
  return index < levels.size() ? levels[index] : 0;
}

std::int32_t OutpostState::QueuedLevel(ModuleKind _kind) const noexcept
{
  const std::size_t index = IndexOf(_kind);
  return index < queuedLevels.size() ? queuedLevels[index] : 0;
}

std::optional<std::int32_t> OutpostState::SiteOf(ModuleKind _kind) const noexcept
{
  const std::size_t index = IndexOf(_kind);
  if (index >= sites.size() || sites[index] == NO_SITE)
  {
    return std::nullopt;
  }
  return sites[index];
}

std::optional<ModuleKind> OutpostState::ModuleAt(std::int32_t _site) const noexcept
{
  if (_site == NO_SITE)
  {
    return std::nullopt;
  }
  for (std::size_t index = 0; index < sites.size(); ++index)
  {
    if (sites[index] == _site)
    {
      return KindAt(index);
    }
  }
  return std::nullopt;
}

std::int32_t OutpostState::Sites() const noexcept
{
  return CommandSites(Level(ModuleKind::Command)) - fewerSites;
}

std::int32_t OutpostState::SitesUsed() const noexcept
{
  std::int32_t used = 0;
  for (std::size_t index = 0; index < queuedLevels.size(); ++index)
  {
    if (TakesSite(KindAt(index)) && queuedLevels[index] > 0)
    {
      ++used;
    }
  }
  return used;
}

std::int32_t OutpostState::StaffHoused() const noexcept
{
  return CommandStaff(Level(ModuleKind::Command)) + HabitatStaff(Level(ModuleKind::Habitat));
}

std::int32_t OutpostState::StaffNeeded() const noexcept
{
  std::int32_t staff = 0;
  for (std::size_t index = 0; index < queuedLevels.size(); ++index)
  {
    staff += StaffFor(KindAt(index), queuedLevels[index]);
  }
  return staff;
}

std::int32_t OutpostState::QueueSlots() const noexcept
{
  return CommandQueueSlots(Level(ModuleKind::Command));
}

std::int32_t OutpostState::Crews() const noexcept
{
  return CommandCrews(Level(ModuleKind::Command));
}

std::int32_t OutpostState::HighestLevelOf(ModuleKind _kind) const noexcept
{
  return _kind == ModuleKind::Command ? std::min(commandHighestLevel, HighestLevel(_kind)) : HighestLevel(_kind);
}

std::int32_t OutpostState::Berths() const noexcept
{
  return CommonLogic::Berths(Level(ModuleKind::Command), Level(ModuleKind::Dock));
}

std::optional<ShipRefusal> ShipRefusalFor(const OutpostState& _state, ShipKind _kind) noexcept
{
  if (!IsBuiltAtShipyard(_kind))
  {
    return ShipRefusal::NotBuiltHere;
  }
  if (const std::optional<ResearchItem> needed = ResearchNeededFor(_kind);
      needed.has_value() &&
      (static_cast<std::size_t>(*needed) >= _state.researched.size() || !_state.researched[static_cast<std::size_t>(*needed)]))
  {
    return ShipRefusal::NotResearched;
  }
  if (_state.Level(ModuleKind::Shipyard) < ShipyardLevelFor(_kind))
  {
    return ShipRefusal::ShipyardTooLow;
  }
  if (_state.shipQueueLength >= SHIPYARD_QUEUE_SLOTS)
  {
    return ShipRefusal::QueueFull;
  }
  if (_state.berthsUsed >= _state.Berths())
  {
    return ShipRefusal::NoFreeBerth;
  }
  return std::nullopt;
}

bool OutpostState::IsLevelResearched(ModuleKind _kind, std::int32_t _level) const noexcept
{
  const std::optional<ResearchItem> needed = ResearchNeededFor(_kind, _level);
  return !needed.has_value() || (static_cast<std::size_t>(*needed) < researched.size() && researched[static_cast<std::size_t>(*needed)]);
}

std::optional<BuildRefusal> RefusalFor(const OutpostState& _state, ModuleKind _kind, std::optional<std::int32_t> _site) noexcept
{
  if (IndexOf(_kind) >= _state.levels.size())
  {
    return BuildRefusal::HighestLevel;
  }
  const std::int32_t command = _state.Level(ModuleKind::Command);
  const std::int32_t next = _state.QueuedLevel(_kind) + 1;
  if (next > _state.HighestLevelOf(_kind))
  {
    return BuildRefusal::HighestLevel;
  }
  if (next == 1 && command < CommandLevelFor(_kind))
  {
    return BuildRefusal::NotAllowedYet;
  }
  // Research gates a level, and the Lab stands at home only (SA.2, ADR-031).
  if (!_state.IsLevelResearched(_kind, next))
  {
    return BuildRefusal::NotResearched;
  }
  if (_kind == ModuleKind::Lab && !_state.atHome)
  {
    return BuildRefusal::NotAtHome;
  }
  if (_kind != ModuleKind::Command && next > HighestLevelBesideCommand(command))
  {
    return BuildRefusal::TooFarAboveCommand;
  }
  if (_state.QueuedLevel(_kind) != _state.Level(_kind))
  {
    return BuildRefusal::AlreadyQueued;
  }
  if (_state.queueLength >= _state.QueueSlots())
  {
    return BuildRefusal::QueueFull;
  }
  // Defences take no site, and a site given with them is ignored (D131).
  if (TakesSite(_kind))
  {
    if (next == 1 && _state.SitesUsed() >= _state.Sites())
    {
      return BuildRefusal::NoFreeSite;
    }
    if (next == 1)
    {
      if (!_site.has_value())
      {
        return BuildRefusal::SiteNeeded;
      }
      if (*_site < 0 || *_site >= _state.Sites())
      {
        return BuildRefusal::SiteOutOfRange;
      }
      if (_state.ModuleAt(*_site).has_value())
      {
        return BuildRefusal::SiteOccupied;
      }
    }
    else if (_site.has_value() && *_site != _state.sites[IndexOf(_kind)])
    {
      return BuildRefusal::NotItsSite;
    }
  }
  if (_state.StaffNeeded() - StaffFor(_kind, next - 1) + StaffFor(_kind, next) > _state.StaffHoused())
  {
    return BuildRefusal::StaffShort;
  }
  return std::nullopt;
}

} // namespace CommonLogic
