#include "pch.h"

#include "OutpostState.h"

#include "Tuning.h"

#include <algorithm>
#include <cstddef>
#include <cstdint>
#include <optional>
#include <span>

namespace CommonLogic
{

// Every site but Command's, the first Mine's and the first Ice works' can hold an extra works, and no more (D392).
static_assert(EXTRA_WORKS_CAPACITY >= static_cast<std::size_t>(COMMAND_SITES.back() - 3));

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
  std::int32_t level = index < levels.size() ? levels[index] : 0;
  for (const ExtraWorks& works : Extras())
  {
    if (works.kind == _kind)
    {
      level = std::max(level, works.level);
    }
  }
  return level;
}

std::int32_t OutpostState::QueuedLevel(ModuleKind _kind) const noexcept
{
  const std::size_t index = IndexOf(_kind);
  std::int32_t level = index < queuedLevels.size() ? queuedLevels[index] : 0;
  for (const ExtraWorks& works : Extras())
  {
    if (works.kind == _kind)
    {
      level = std::max(level, works.queuedLevel);
    }
  }
  return level;
}

std::span<const ExtraWorks> OutpostState::Extras() const noexcept
{
  const auto count = static_cast<std::size_t>(std::clamp(extraWorksCount, 0, static_cast<std::int32_t>(extraWorks.size())));
  return std::span<const ExtraWorks>(extraWorks.data(), count);
}

std::int32_t OutpostState::CountOf(ModuleKind _kind) const noexcept
{
  const std::size_t index = IndexOf(_kind);
  std::int32_t count = index < queuedLevels.size() && queuedLevels[index] > 0 ? 1 : 0;
  for (const ExtraWorks& works : Extras())
  {
    if (works.kind == _kind && works.queuedLevel > 0)
    {
      ++count;
    }
  }
  return count;
}

std::int32_t OutpostState::LevelAt(std::int32_t _site) const noexcept
{
  if (_site == NO_SITE)
  {
    return 0;
  }
  for (std::size_t index = 0; index < sites.size(); ++index)
  {
    if (sites[index] == _site)
    {
      return levels[index];
    }
  }
  const auto found = std::ranges::find(Extras(), _site, &ExtraWorks::site);
  return found != Extras().end() ? found->level : 0;
}

std::int32_t OutpostState::QueuedLevelAt(std::int32_t _site) const noexcept
{
  if (_site == NO_SITE)
  {
    return 0;
  }
  for (std::size_t index = 0; index < sites.size(); ++index)
  {
    if (sites[index] == _site)
    {
      return queuedLevels[index];
    }
  }
  const auto found = std::ranges::find(Extras(), _site, &ExtraWorks::site);
  return found != Extras().end() ? found->queuedLevel : 0;
}

BuildTarget OutpostState::TargetOf(ModuleKind _kind, std::optional<std::int32_t> _site) const noexcept
{
  const std::size_t index = IndexOf(_kind);
  if (index >= levels.size())
  {
    return {};
  }
  const BuildTarget first{levels[index], queuedLevels[index], queuedLevels[index] > 0 ? sites[index] : _site.value_or(NO_SITE)};
  if (!IsWorks(_kind) || queuedLevels[index] == 0)
  {
    return first;
  }
  // A works: named by its site, or, with none given, the one of its kind alone (D392).
  if (!_site.has_value())
  {
    const bool alone = std::ranges::none_of(Extras(), [&](const ExtraWorks& _works) { return _works.kind == _kind; });
    BuildTarget target = first;
    target.named = alone;
    return target;
  }
  if (*_site == sites[index])
  {
    return first;
  }
  const auto found =
    std::ranges::find_if(Extras(), [&](const ExtraWorks& _works) { return _works.kind == _kind && _works.site == *_site; });
  if (found != Extras().end())
  {
    return {found->level, found->queuedLevel, found->site, true};
  }
  return {0, 0, *_site, true};
}

std::int32_t OutpostState::NextLevel(ModuleKind _kind, std::optional<std::int32_t> _site) const noexcept
{
  return TargetOf(_kind, _site).queuedLevel + 1;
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
  const auto found = std::ranges::find(Extras(), _site, &ExtraWorks::site);
  return found != Extras().end() ? std::optional<ModuleKind>{found->kind} : std::nullopt;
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
  return used + static_cast<std::int32_t>(std::ranges::count_if(Extras(), [](const ExtraWorks& _works) { return _works.queuedLevel > 0; }));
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
  for (const ExtraWorks& works : Extras())
  {
    staff += StaffFor(works.kind, works.queuedLevel);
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
  // The module the order names: of a works, the one on its site, or a new one beyond the first (D392).
  const BuildTarget target = _state.TargetOf(_kind, _site);
  const std::int32_t next = target.queuedLevel + 1;
  if (next > _state.HighestLevelOf(_kind))
  {
    return BuildRefusal::HighestLevel;
  }
  if (next == 1 && command < CommandLevelFor(_kind))
  {
    return BuildRefusal::NotAllowedYet;
  }
  // Research gates a level, and the Lab, and a second works of a kind, stand at home only (SA.2,
  // ADR-031; D392).
  if (!_state.IsLevelResearched(_kind, next))
  {
    return BuildRefusal::NotResearched;
  }
  if ((AtHomeOnly(_kind) || (next == 1 && target.extra)) && !_state.atHome)
  {
    return BuildRefusal::NotAtHome;
  }
  if (_kind != ModuleKind::Command && next > HighestLevelBesideCommand(command))
  {
    return BuildRefusal::TooFarAboveCommand;
  }
  if (target.queuedLevel != target.level)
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
    if (!target.named)
    {
      return BuildRefusal::SiteNeeded;
    }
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
    else if (_site.has_value() && *_site != target.site)
    {
      return BuildRefusal::NotItsSite;
    }
  }
  if (_state.StaffNeeded() - StaffFor(_kind, target.queuedLevel) + StaffFor(_kind, next) > _state.StaffHoused())
  {
    return BuildRefusal::StaffShort;
  }
  return std::nullopt;
}

std::optional<std::int32_t> OrderSiteFor(const OutpostState& _state, ModuleKind _kind, std::optional<std::int32_t> _tapped) noexcept
{
  if (!IsWorks(_kind))
  {
    return _state.QueuedLevel(_kind) == 0 ? _tapped : std::nullopt;
  }
  if (!_tapped.has_value() || _state.CountOf(_kind) == 0)
  {
    return _tapped;
  }
  const std::optional<ModuleKind> held = _state.ModuleAt(*_tapped);
  if (held == _kind || (!held.has_value() && _state.atHome))
  {
    return _tapped;
  }
  return _state.SiteOf(_kind);
}

} // namespace CommonLogic
