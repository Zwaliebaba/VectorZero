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

std::int32_t OutpostState::PowerHeldTenths() const noexcept
{
  if (!ground.Has())
  {
    return 0;
  }
  const std::int32_t command =
    std::clamp<std::int32_t>(Level(ModuleKind::Command), 1, static_cast<std::int32_t>(POWER_BY_COMMAND_TENTHS.size()));
  return POWER_BY_COMMAND_TENTHS[static_cast<std::size_t>(command - 1)];
}

std::int32_t OutpostState::PowerUsedTenths() const noexcept
{
  return ground.DrawnTenths(ground.foot);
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

std::optional<ShipRefusal> PartsRefusalFor(const OutpostState& _state) noexcept
{
  if (!_state.atHome)
  {
    return ShipRefusal::NotAtHome;
  }
  if (PartsBatchSize(_state.Level(ModuleKind::Shipyard)) < 1)
  {
    return ShipRefusal::ShipyardTooLow;
  }
  if (_state.shipQueueLength >= SHIPYARD_QUEUE_SLOTS)
  {
    return ShipRefusal::QueueFull;
  }
  return std::nullopt;
}

bool OutpostState::IsLevelResearched(ModuleKind _kind, std::int32_t _level) const noexcept
{
  const std::optional<ResearchItem> needed = ResearchNeededFor(_kind, _level);
  return !needed.has_value() || (static_cast<std::size_t>(*needed) < researched.size() && researched[static_cast<std::size_t>(*needed)]);
}

std::optional<BuildRefusal> RefusalFor(const OutpostState& _state, ModuleKind _kind, std::optional<std::int32_t> _site,
                                       std::optional<std::int32_t> _field) noexcept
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
  // A new works at home takes a field of the ground, and draws power by its distance from the foot
  // (D379, D384; C-58).
  const GroundState& ground = _state.ground;
  if (IsWorks(_kind) && next == 1 && ground.Has())
  {
    const std::int32_t field = _field.value_or(ground.DefaultField());
    if (field < 0 || field >= ground.fieldCount)
    {
      return field == NO_FIELD ? BuildRefusal::FieldTaken : BuildRefusal::NoSuchField;
    }
    if (ground.IsTaken(field))
    {
      return BuildRefusal::FieldTaken;
    }
    if (_state.PowerUsedTenths() + ground.DrawTenths(field, ground.foot) > _state.PowerHeldTenths())
    {
      return BuildRefusal::PowerShort;
    }
  }
  // A level from the fourth up at home needs parts the home holds (D389, D393; C-66).
  if (PartsFor(_kind, next, _state.atHome) > _state.parts)
  {
    return BuildRefusal::PartsShort;
  }
  return std::nullopt;
}

std::optional<BuildRefusal> MoveRefusalFor(const OutpostState& _state, std::int32_t _site, std::int32_t _field) noexcept
{
  const GroundState& ground = _state.ground;
  const std::optional<ModuleKind> kind = _state.ModuleAt(_site);
  const std::optional<std::int32_t> from = ground.FieldOf(_site);
  if (!kind.has_value() || !IsWorks(*kind) || _state.LevelAt(_site) < 1 || !from.has_value())
  {
    return BuildRefusal::NoWorksThere;
  }
  if (_field < 0 || _field >= ground.fieldCount)
  {
    return BuildRefusal::NoSuchField;
  }
  const auto works = std::ranges::find(ground.Works(), _site, &WorksPlace::site);
  if (works != ground.Works().end() && works->moving)
  {
    return BuildRefusal::Moving;
  }
  if (ground.IsTaken(_field))
  {
    return BuildRefusal::FieldTaken;
  }
  const std::int32_t was = ground.DrawTenths(*from, ground.foot);
  const std::int32_t will = ground.DrawTenths(_field, ground.foot);
  if (will > was && _state.PowerUsedTenths() - was + will > _state.PowerHeldTenths())
  {
    return BuildRefusal::PowerShort;
  }
  return std::nullopt;
}

std::optional<BuildRefusal> FootRefusalFor(const OutpostState& _state, std::int32_t _field) noexcept
{
  const GroundState& ground = _state.ground;
  if (_field < 0 || _field >= ground.fieldCount)
  {
    return BuildRefusal::NoSuchField;
  }
  if (ground.footMoving)
  {
    return BuildRefusal::Moving;
  }
  if (_field == ground.foot)
  {
    return BuildRefusal::FieldTaken;
  }
  const std::int32_t will = ground.DrawnTenths(_field);
  if (will > ground.DrawnTenths(ground.foot) && will > _state.PowerHeldTenths())
  {
    return BuildRefusal::PowerShort;
  }
  return std::nullopt;
}

std::optional<BuildRefusal> RunRefusalFor(const OutpostState& _state, std::int32_t _site, std::int32_t _run) noexcept
{
  const std::optional<ModuleKind> kind = _state.ModuleAt(_site);
  if (!kind.has_value() || !IsWorks(*kind) || _state.LevelAt(_site) < 1 || !_state.ground.FieldOf(_site).has_value())
  {
    return BuildRefusal::NoWorksThere;
  }
  if (_run < 0 || static_cast<std::size_t>(_run) >= RUN_LENGTHS)
  {
    return BuildRefusal::NoSuchRun;
  }
  return std::nullopt;
}

std::optional<BuildRefusal> ProspectRefusalFor(const OutpostState& _state, std::int32_t _field, SimTime _now) noexcept
{
  if (!_state.ground.Has() || _field < 0 || _field >= _state.ground.fieldCount)
  {
    return BuildRefusal::NoSuchField;
  }
  if (LooksAt(_state.ground.looks, _state.Level(ModuleKind::Array), _now).held < 1)
  {
    return BuildRefusal::NoLooks;
  }
  return std::nullopt;
}

ReadingWord ReadingWordOf(std::int32_t _thousandths) noexcept
{
  if (_thousandths < READING_WORD_BELOW_THOUSANDTHS[0])
  {
    return ReadingWord::Poor;
  }
  return _thousandths < READING_WORD_BELOW_THOUSANDTHS[1] ? ReadingWord::Fair : ReadingWord::Rich;
}

std::int32_t ReadingOf(std::int32_t _thousandths, std::int32_t _arrayLevel) noexcept
{
  if (_arrayLevel >= READING_FIGURE_ARRAY_LEVEL)
  {
    return _thousandths;
  }
  return READING_WORD_TAKEN_FOR_THOUSANDTHS[static_cast<std::size_t>(ReadingWordOf(_thousandths))];
}

std::int32_t LooksPerDay(std::int32_t _arrayLevel) noexcept
{
  if (_arrayLevel < 1)
  {
    return 0;
  }
  return LOOKS_PER_DAY[static_cast<std::size_t>(std::min<std::int32_t>(_arrayLevel, static_cast<std::int32_t>(LOOKS_PER_DAY.size())) - 1)];
}

std::int32_t LooksHeldAtMost(std::int32_t _arrayLevel) noexcept
{
  return LooksPerDay(_arrayLevel) * LOOKS_HELD_DAY_THOUSANDTHS / 1000;
}

Looks LooksAt(const Looks& _looks, std::int32_t _arrayLevel, SimTime _now) noexcept
{
  const std::int64_t perDay = LooksPerDay(_arrayLevel);
  const std::int32_t most = LooksHeldAtMost(_arrayLevel);
  Looks looks = _looks;
  looks.since = _now;
  if (perDay == 0 || looks.held >= most)
  {
    // Nothing is earned with no Array, nor while it holds all it may.
    looks.held = std::min(looks.held, most);
    looks.progress = perDay == 0 ? looks.progress : 0;
    return looks;
  }
  const std::int64_t day = SimDuration::Days(1).InMilliseconds();
  const std::int64_t progress = _looks.progress + (_now - _looks.since).InMilliseconds() * perDay;
  const std::int64_t earned = progress / day;
  if (earned >= most - looks.held)
  {
    looks.held = most;
    looks.progress = 0;
    return looks;
  }
  looks.held += static_cast<std::int32_t>(earned);
  looks.progress = progress % day;
  return looks;
}

std::int64_t WholeSquareRoot(std::int64_t _value) noexcept
{
  if (_value < 1)
  {
    return 0;
  }
  // Newton's method from above, in integers: it falls to the root and stops there.
  std::int64_t root = _value;
  std::int64_t next = (root + 1) / 2;
  while (next < root)
  {
    root = next;
    next = (root + _value / root) / 2;
  }
  return root;
}

std::int32_t FieldDistance(FieldPlace _from, FieldPlace _to) noexcept
{
  const std::int64_t dx = std::int64_t{_to.x} - _from.x;
  const std::int64_t dy = std::int64_t{_to.y} - _from.y;
  return static_cast<std::int32_t>(WholeSquareRoot(dx * dx + dy * dy));
}

std::span<const WorksPlace> GroundState::Works() const noexcept
{
  return std::span<const WorksPlace>(works).first(
    static_cast<std::size_t>(std::clamp<std::int32_t>(worksCount, 0, static_cast<std::int32_t>(WORKS_CAPACITY))));
}

std::optional<std::int32_t> GroundState::FieldOf(std::int32_t _site) const noexcept
{
  const std::span<const WorksPlace> placed = Works();
  const auto found = std::ranges::find(placed, _site, &WorksPlace::site);
  return found != placed.end() ? std::optional<std::int32_t>{found->field} : std::nullopt;
}

bool GroundState::IsTaken(std::int32_t _field) const noexcept
{
  return std::ranges::any_of(Works(), [_field](const WorksPlace& _works) { return _works.field == _field; });
}

std::int32_t GroundState::DrawTenths(std::int32_t _field, std::int32_t _foot) const noexcept
{
  if (_field < 0 || _field >= fieldCount || _foot < 0 || _foot >= fieldCount)
  {
    return 0;
  }
  const std::int64_t distance = FieldDistance(fields[static_cast<std::size_t>(_field)], fields[static_cast<std::size_t>(_foot)]);
  return POWER_AT_THE_FOOT_TENTHS + static_cast<std::int32_t>(POWER_PER_RADIUS_TENTHS * distance / 1000);
}

std::int32_t GroundState::DrawnTenths(std::int32_t _foot) const noexcept
{
  std::int32_t drawn = 0;
  for (const WorksPlace& placed : Works())
  {
    drawn += DrawTenths(placed.field, _foot);
  }
  return drawn;
}

std::int32_t GroundState::DefaultField() const noexcept
{
  std::int32_t nearest = NO_FIELD;
  std::int32_t nearestDistance = 0;
  for (std::int32_t field = 0; field < std::min<std::int32_t>(fieldCount, static_cast<std::int32_t>(GROUND_FIELD_CAPACITY)); ++field)
  {
    if (IsTaken(field) || foot < 0 || foot >= fieldCount)
    {
      continue;
    }
    const std::int32_t distance = FieldDistance(fields[static_cast<std::size_t>(field)], fields[static_cast<std::size_t>(foot)]);
    if (nearest == NO_FIELD || distance < nearestDistance)
    {
      nearest = field;
      nearestDistance = distance;
    }
  }
  return nearest;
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
