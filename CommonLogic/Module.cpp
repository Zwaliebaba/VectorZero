#include "pch.h"

#include "Module.h"

#include "Tuning.h"

#include <array>
#include <cstddef>
#include <span>

namespace CommonLogic
{

namespace
{

[[nodiscard]] std::span<const ModuleLevelTuning> LevelsOf(ModuleKind _kind) noexcept
{
  switch (_kind)
  {
  case ModuleKind::Command:
    return COMMAND_LEVELS;
  case ModuleKind::Mine:
    return MINE_LEVELS;
  case ModuleKind::IceWorks:
    return ICE_WORKS_LEVELS;
  case ModuleKind::Depot:
    return DEPOT_LEVELS;
  case ModuleKind::Habitat:
    return HABITAT_LEVELS;
  case ModuleKind::Lab:
    return LAB_LEVELS;
  case ModuleKind::Shipyard:
    return SHIPYARD_LEVELS;
  case ModuleKind::Array:
    return ARRAY_LEVELS;
  case ModuleKind::Defenses:
    return DEFENSES_LEVELS;
  case ModuleKind::Dock:
    return DOCK_LEVELS;
  }
  return {};
}

/// The entry of _table for _level, counted from 1, or _none outside it.
template <typename T, std::size_t Size> [[nodiscard]] T AtLevel(const std::array<T, Size>& _table, std::int32_t _level, T _none) noexcept
{
  return _level >= 1 && static_cast<std::size_t>(_level) <= Size ? _table[static_cast<std::size_t>(_level - 1)] : _none;
}

/// The tuning of _level of _kind, or nothing for a level that is not one.
[[nodiscard]] const ModuleLevelTuning* LevelTuning(ModuleKind _kind, std::int32_t _level) noexcept
{
  const std::span<const ModuleLevelTuning> levels = LevelsOf(_kind);
  return _level >= 1 && static_cast<std::size_t>(_level) <= levels.size() ? &levels[static_cast<std::size_t>(_level - 1)] : nullptr;
}

[[nodiscard]] StoreLimits InTenths(StoreTuning _store) noexcept
{
  return {_store.limit * TENTHS_PER_UNIT, _store.reserve * TENTHS_PER_UNIT};
}

} // namespace

std::string_view ModuleName(ModuleKind _kind) noexcept
{
  switch (_kind)
  {
  case ModuleKind::Command:
    return "Command";
  case ModuleKind::Mine:
    return "Mine";
  case ModuleKind::IceWorks:
    return "Ice works";
  case ModuleKind::Depot:
    return "Depot";
  case ModuleKind::Habitat:
    return "Habitat";
  case ModuleKind::Lab:
    return "Lab";
  case ModuleKind::Shipyard:
    return "Shipyard";
  case ModuleKind::Array:
    return "Array";
  case ModuleKind::Defenses:
    return "Shield"; // its name on screen (D198); the identifier keeps the SDK's spelling of the old one (R11)
  case ModuleKind::Dock:
    return "Dock";
  }
  return "?";
}

std::int32_t HighestLevel(ModuleKind _kind) noexcept
{
  return static_cast<std::int32_t>(LevelsOf(_kind).size());
}

SimDuration BuildDuration(ModuleKind _kind, std::int32_t _level) noexcept
{
  const ModuleLevelTuning* const level = LevelTuning(_kind, _level);
  return level == nullptr ? SimDuration{} : SimDuration::Minutes(AtLevel(BUILD_STEP_MINUTES, level->step, std::int64_t{0}));
}

ModuleCost BuildCost(ModuleKind _kind, std::int32_t _level) noexcept
{
  const ModuleLevelTuning* const level = LevelTuning(_kind, _level);
  return level == nullptr ? ModuleCost{} : ModuleCost{level->costMaterials * TENTHS_PER_UNIT, level->costPropellant * TENTHS_PER_UNIT};
}

ModuleCost CancelRefund(ModuleKind _kind, std::int32_t _level, bool _underWay) noexcept
{
  const ModuleCost cost = BuildCost(_kind, _level);
  if (!_underWay)
  {
    return cost;
  }
  return {cost.materialsTenths * UNDER_WAY_REFUND_PERCENT / 100, cost.propellantTenths * UNDER_WAY_REFUND_PERCENT / 100};
}

std::int32_t PartsFor(ModuleKind _kind, std::int32_t _level, bool _atHome) noexcept
{
  if (!_atHome || _kind == ModuleKind::Defenses || _level < PARTS_FROM_LEVEL)
  {
    return 0;
  }
  return _level - PARTS_FROM_LEVEL + 1;
}

std::int32_t PartsRefund(std::int32_t _parts, bool _underWay) noexcept
{
  return _underWay ? static_cast<std::int32_t>(_parts * UNDER_WAY_REFUND_PERCENT / 100) : _parts;
}

std::int32_t CommandLevelFor(ModuleKind _kind) noexcept
{
  return _kind == ModuleKind::Dock ? DOCK_COMMAND_LEVEL : 1;
}

bool IsStaffed(ModuleKind _kind) noexcept
{
  return _kind != ModuleKind::Command && _kind != ModuleKind::Habitat;
}

bool TakesSite(ModuleKind _kind) noexcept
{
  return _kind != ModuleKind::Defenses;
}

std::int32_t StaffFor(ModuleKind _kind, std::int32_t _level) noexcept
{
  if (!IsStaffed(_kind) || _level < 1)
  {
    return 0;
  }
  return (_level + MODULE_LEVELS_PER_STAFF - 1) / MODULE_LEVELS_PER_STAFF;
}

std::int32_t CommandSites(std::int32_t _commandLevel) noexcept
{
  return AtLevel(COMMAND_SITES, _commandLevel, 0);
}

std::int32_t CommandStaff(std::int32_t _commandLevel) noexcept
{
  return AtLevel(COMMAND_STAFF, _commandLevel, 0);
}

std::int32_t CommandQueueSlots(std::int32_t _commandLevel) noexcept
{
  return AtLevel(COMMAND_QUEUE_SLOTS, _commandLevel, 0);
}

std::int32_t CommandCrews(std::int32_t _commandLevel) noexcept
{
  return AtLevel(COMMAND_CREWS, _commandLevel, 0);
}

std::int32_t HighestLevelBesideCommand(std::int32_t _commandLevel) noexcept
{
  return _commandLevel + MODULE_LEVELS_ABOVE_COMMAND;
}

std::int32_t HabitatStaff(std::int32_t _level) noexcept
{
  return AtLevel(HABITAT_STAFF, _level, 0);
}

std::int64_t MineMaterialsPerDayTenths(std::int32_t _level) noexcept
{
  return AtLevel(MINE_MATERIALS_PER_DAY, _level, std::int64_t{0}) * TENTHS_PER_UNIT;
}

std::int64_t IceWorksPropellantPerDayTenths(std::int32_t _level) noexcept
{
  return AtLevel(ICE_WORKS_PROPELLANT_PER_DAY, _level, std::int64_t{0}) * TENTHS_PER_UNIT;
}

StoreLimits CommandStore(Resource _resource) noexcept
{
  return InTenths(_resource == Resource::Materials ? COMMAND_MATERIALS_STORE : COMMAND_PROPELLANT_STORE);
}

StoreLimits DepotStore(Resource _resource, std::int32_t _level) noexcept
{
  return InTenths(AtLevel(_resource == Resource::Materials ? DEPOT_MATERIALS_STORE : DEPOT_PROPELLANT_STORE, _level, StoreTuning{0, 0}));
}

} // namespace CommonLogic
