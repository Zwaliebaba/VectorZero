#include "pch.h"

#include "Outpost.h"

#include "SaveArchive.h"

#include <algorithm>
#include <cstddef>

namespace GameLogic
{

namespace
{

// A queued build on disk: its kind, its level and the presence byte of when it is done.
constexpr std::size_t QUEUED_BUILD_BYTES = 1 + 4 + 1;
// A works beyond the first of its kind on disk: its kind, its level and its site (D392).
constexpr std::size_t WORKS_BYTES = 1 + 4 + 1;
// A ModuleBuilt event's value: its kind, and above it the site of a works beyond the first, plus one.
constexpr std::int64_t MODULE_BUILT_SITE_STRIDE = 256;
constexpr std::int64_t MODULE_BUILT_SITE_LIMIT = 128;

[[nodiscard]] constexpr std::size_t IndexOf(CommonLogic::ModuleKind _kind) noexcept
{
  return static_cast<std::size_t>(_kind);
}

[[nodiscard]] constexpr CommonLogic::ModuleKind KindAt(std::size_t _index) noexcept
{
  return static_cast<CommonLogic::ModuleKind>(_index);
}

void SerializeSite(NeuronCore::SaveArchive& _archive, std::int32_t& _site)
{
  auto onDisk = static_cast<std::int8_t>(_site);
  _archive.Value(onDisk);
  _site = std::int32_t{onDisk};
}

} // namespace

std::int64_t ModuleBuiltValue::Encode() const noexcept
{
  return static_cast<std::int64_t>(kind) + (site.has_value() ? MODULE_BUILT_SITE_STRIDE * (std::int64_t{*site} + 1) : 0);
}

std::optional<ModuleBuiltValue> ModuleBuiltValue::Decode(std::int64_t _value) noexcept
{
  if (_value < 0 || _value % MODULE_BUILT_SITE_STRIDE >= CommonLogic::MODULE_KIND_COUNT ||
      _value / MODULE_BUILT_SITE_STRIDE > MODULE_BUILT_SITE_LIMIT)
  {
    return std::nullopt;
  }
  ModuleBuiltValue decoded;
  decoded.kind = static_cast<CommonLogic::ModuleKind>(_value % MODULE_BUILT_SITE_STRIDE);
  if (const std::int64_t site = _value / MODULE_BUILT_SITE_STRIDE; site > 0)
  {
    if (!CommonLogic::IsWorks(decoded.kind))
    {
      return std::nullopt;
    }
    decoded.site = static_cast<std::int32_t>(site - 1);
  }
  return decoded;
}

void QueuedBuild::Serialize(NeuronCore::SaveArchive& _archive, std::uint32_t _format)
{
  _archive.Value(kind);
  _archive.Value(level);
  bool started = done.has_value();
  _archive.Value(started);
  if (_archive.IsReading())
  {
    done.reset();
    if (started && _archive.IsGood())
    {
      done.emplace();
    }
  }
  if (done.has_value())
  {
    done->Serialize(_archive);
  }
  if (_format >= WORKS_UNIVERSE_FORMAT)
  {
    SerializeSite(_archive, site);
  }
  if (static_cast<std::uint8_t>(kind) >= CommonLogic::MODULE_KIND_COUNT)
  {
    _archive.Fail();
  }
}

Outpost::Outpost(const Desc& _desc)
  : m_settlement(_desc.settlement),
    m_fewerSites(_desc.fewerSites),
    m_commandHighestLevel(_desc.commandHighestLevel),
    m_levels(_desc.levels),
    m_extraWorks(_desc.extraWorks),
    m_parts(_desc.parts)
{
  std::ranges::sort(m_extraWorks, {}, &Works::site);
  if (_desc.sites.has_value())
  {
    m_sites = *_desc.sites;
    return;
  }
  m_sites.fill(NO_SITE);
  std::int32_t next = 0;
  for (std::size_t index = 0; index < m_levels.size(); ++index)
  {
    if (m_levels[index] > 0 && CommonLogic::TakesSite(KindAt(index)))
    {
      m_sites[index] = next++;
    }
  }
}

std::optional<std::int32_t> Outpost::SiteOf(CommonLogic::ModuleKind _kind) const noexcept
{
  return State().SiteOf(_kind);
}

std::optional<CommonLogic::ModuleKind> Outpost::ModuleAt(std::int32_t _site) const noexcept
{
  return State().ModuleAt(_site);
}

std::int32_t Outpost::BuildSite(CommonLogic::ModuleKind _kind, std::optional<std::int32_t> _site) const noexcept
{
  if (!CommonLogic::TakesSite(_kind) || IndexOf(_kind) >= m_sites.size())
  {
    return NO_SITE;
  }
  return _site.value_or(m_sites[IndexOf(_kind)]);
}

std::int32_t Outpost::Level(CommonLogic::ModuleKind _kind) const noexcept
{
  const std::size_t index = IndexOf(_kind);
  std::int32_t level = index < m_levels.size() ? m_levels[index] : 0;
  for (const Works& works : m_extraWorks)
  {
    if (works.kind == _kind)
    {
      level = std::max(level, works.level);
    }
  }
  return level;
}

std::int32_t Outpost::QueuedLevel(CommonLogic::ModuleKind _kind) const noexcept
{
  std::int32_t level = FirstQueuedLevel(_kind);
  for (const Works& works : m_extraWorks)
  {
    if (works.kind == _kind)
    {
      const QueuedBuild* const queued = QueuedAt(_kind, works.site);
      level = std::max(level, queued != nullptr ? queued->level : works.level);
    }
  }
  return level;
}

std::vector<Outpost::Working> Outpost::WorkingOf(CommonLogic::ModuleKind _kind) const
{
  const std::size_t index = IndexOf(_kind);
  std::vector<Working> working;
  const auto makes = [&](std::int32_t _site) { return !m_ground.has_value() || !m_ground->MakesNothing(_site); };
  if (index < m_levels.size() && makes(m_sites[index]))
  {
    working.push_back({m_sites[index], m_levels[index]});
  }
  for (const Works& works : m_extraWorks)
  {
    if (works.kind == _kind && makes(works.site))
    {
      working.push_back({works.site, works.level});
    }
  }
  return working;
}

void Outpost::SetGround(Ground _ground)
{
  m_ground = std::move(_ground);
  for (const CommonLogic::ModuleKind kind : {CommonLogic::ModuleKind::Mine, CommonLogic::ModuleKind::IceWorks})
  {
    if (FirstQueuedLevel(kind) > 0)
    {
      static_cast<void>(m_ground->Place(kind, m_sites[IndexOf(kind)]));
    }
  }
  for (const Works& works : m_extraWorks)
  {
    static_cast<void>(m_ground->Place(works.kind, works.site));
  }
}

std::vector<std::int32_t> Outpost::LevelsOf(CommonLogic::ModuleKind _kind) const
{
  const std::size_t index = IndexOf(_kind);
  std::vector<std::int32_t> levels{index < m_levels.size() ? m_levels[index] : 0};
  for (const Works& works : m_extraWorks)
  {
    if (works.kind == _kind)
    {
      levels.push_back(works.level);
    }
  }
  return levels;
}

CommonLogic::OutpostState Outpost::State() const noexcept
{
  CommonLogic::OutpostState state;
  state.levels = m_levels;
  for (std::size_t index = 0; index < m_levels.size(); ++index)
  {
    state.queuedLevels[index] = FirstQueuedLevel(KindAt(index));
  }
  state.sites = m_sites;
  state.queueLength = static_cast<std::int32_t>(m_queue.size());
  state.fewerSites = m_fewerSites;
  state.commandHighestLevel = m_commandHighestLevel;
  for (const Works& works : m_extraWorks)
  {
    if (static_cast<std::size_t>(state.extraWorksCount) >= state.extraWorks.size())
    {
      break;
    }
    const QueuedBuild* const queued = QueuedAt(works.kind, works.site);
    state.extraWorks[static_cast<std::size_t>(state.extraWorksCount++)] = {works.kind, works.level,
                                                                           queued != nullptr ? queued->level : works.level, works.site};
  }
  if (m_ground.has_value())
  {
    state.ground = m_ground->State();
  }
  state.parts = m_parts;
  return state;
}

std::int32_t Outpost::Sites() const noexcept
{
  return State().Sites();
}

std::int32_t Outpost::SitesUsed() const noexcept
{
  return State().SitesUsed();
}

std::int32_t Outpost::StaffHoused() const noexcept
{
  return State().StaffHoused();
}

std::int32_t Outpost::StaffNeeded() const noexcept
{
  return State().StaffNeeded();
}

std::int32_t Outpost::QueueSlots() const noexcept
{
  return State().QueueSlots();
}

std::int32_t Outpost::Crews() const noexcept
{
  return State().Crews();
}

std::int32_t Outpost::BuildsUnderWay() const noexcept
{
  return static_cast<std::int32_t>(std::ranges::count_if(m_queue, [](const QueuedBuild& _build) { return _build.done.has_value(); }));
}

std::int32_t Outpost::HighestLevelOf(CommonLogic::ModuleKind _kind) const noexcept
{
  return State().HighestLevelOf(_kind);
}

std::int32_t Outpost::Enqueue(CommonLogic::ModuleKind _kind, std::optional<std::int32_t> _site, bool _urgent,
                              std::optional<std::int32_t> _field)
{
  const CommonLogic::BuildTarget target = State().TargetOf(_kind, _site);
  QueuedBuild build{_kind, target.queuedLevel + 1, std::nullopt, CommonLogic::TakesSite(_kind) ? target.site : NO_SITE};
  if (m_ground.has_value() && CommonLogic::IsWorks(_kind) && build.level == 1)
  {
    static_cast<void>(m_ground->Place(_kind, build.site, _field));
  }
  if (target.extra && target.queuedLevel == 0)
  {
    // A works of a kind that stands already: a works beyond the first, on a site of its own (D392).
    const Works works{_kind, 0, target.site};
    m_extraWorks.insert(std::ranges::upper_bound(m_extraWorks, works.site, {}, &Works::site), works);
  }
  else if (build.level == 1 && CommonLogic::TakesSite(_kind))
  {
    m_sites[IndexOf(_kind)] = build.site;
  }
  const auto waiting = std::ranges::find_if(m_queue, [](const QueuedBuild& _queued) { return !_queued.done.has_value(); });
  m_queue.insert(_urgent ? waiting : m_queue.end(), build);
  return build.level;
}

void Outpost::StartWaiting(std::uint32_t _self, CommonLogic::SimTime _now, EventQueue& _queue)
{
  std::int32_t underWay = BuildsUnderWay();
  for (QueuedBuild& build : m_queue)
  {
    if (underWay >= Crews())
    {
      return;
    }
    if (build.done.has_value())
    {
      continue;
    }
    build.done = _now + CommonLogic::BuildDuration(build.kind, build.level);
    // A works beyond the first is named by its site; any other build by its kind, as before (D392).
    const ModuleBuiltValue value{build.kind, IsExtra(build) ? std::optional<std::int32_t>{build.site} : std::nullopt};
    static_cast<void>(_queue.Schedule(_now, *build.done, EventKind::ModuleBuilt, _self, value.Encode()));
    ++underWay;
  }
}

std::optional<QueuedBuild> Outpost::Cancel(CommonLogic::ModuleKind _kind, std::optional<std::int32_t> _site)
{
  const std::int32_t site = BuildSite(_kind, _site);
  const auto found = std::ranges::find_if(m_queue, [&](const QueuedBuild& _build) { return _build.kind == _kind && _build.site == site; });
  if (found == m_queue.end())
  {
    return std::nullopt;
  }
  const QueuedBuild build = *found;
  const bool extra = IsExtra(build);
  m_queue.erase(found);
  if (m_ground.has_value() && CommonLogic::IsWorks(_kind) && build.level == 1)
  {
    m_ground->Remove(build.site);
  }
  if (build.level == 1 && extra)
  {
    std::erase_if(m_extraWorks, [&](const Works& _works) { return _works.site == build.site; });
  }
  else if (build.level == 1)
  {
    m_sites[IndexOf(_kind)] = NO_SITE;
    Promote(_kind);
  }
  return build;
}

bool Outpost::Finish(CommonLogic::ModuleKind _kind, std::optional<std::int32_t> _site, CommonLogic::SimTime _now)
{
  const std::int32_t site = BuildSite(_kind, _site);
  const auto found = std::ranges::find_if(m_queue, [&](const QueuedBuild& _build) { return _build.kind == _kind && _build.site == site; });
  if (found == m_queue.end() || found->done != _now)
  {
    return false;
  }
  if (IsExtra(*found))
  {
    const auto works = std::ranges::find(m_extraWorks, site, &Works::site);
    if (works == m_extraWorks.end())
    {
      return false;
    }
    works->level = found->level;
  }
  else
  {
    m_levels[IndexOf(_kind)] = found->level;
  }
  m_queue.erase(found);
  return true;
}

bool Outpost::Lower(CommonLogic::ModuleKind _kind, std::int32_t _level, std::optional<std::int32_t> _site)
{
  const std::size_t index = IndexOf(_kind);
  const std::int32_t site = BuildSite(_kind, _site);
  if (index >= m_levels.size() || _level < 0 || QueuedAt(_kind, site) != nullptr)
  {
    return false;
  }
  if (CommonLogic::IsWorks(_kind) && site != BuildSite(_kind, std::nullopt))
  {
    // A works beyond the first (D392).
    const auto works = std::ranges::find_if(m_extraWorks, [&](const Works& _works) { return _works.kind == _kind && _works.site == site; });
    if (works == m_extraWorks.end() || _level >= works->level)
    {
      return false;
    }
    works->level = _level;
    if (_level == 0)
    {
      m_extraWorks.erase(works);
      if (m_ground.has_value())
      {
        m_ground->Remove(site);
      }
    }
    return true;
  }
  if (_level >= m_levels[index])
  {
    return false;
  }
  m_levels[index] = _level;
  if (_level == 0)
  {
    if (m_ground.has_value() && CommonLogic::IsWorks(_kind))
    {
      m_ground->Remove(site);
    }
    m_sites[index] = NO_SITE;
    Promote(_kind);
  }
  return true;
}

void Outpost::Serialize(NeuronCore::SaveArchive& _archive, std::uint32_t _format)
{
  _archive.Value(m_settlement.index);
  _archive.Value(m_fewerSites);
  _archive.Value(m_commandHighestLevel);
  for (std::int32_t& level : m_levels)
  {
    _archive.Value(level);
  }
  for (std::int32_t& site : m_sites)
  {
    SerializeSite(_archive, site);
  }
  std::uint64_t count = m_queue.size();
  _archive.Count(count, QUEUED_BUILD_BYTES);
  if (_archive.IsReading())
  {
    if (!_archive.IsGood())
    {
      return;
    }
    m_queue.assign(static_cast<std::size_t>(count), QueuedBuild{});
  }
  for (QueuedBuild& build : m_queue)
  {
    build.Serialize(_archive, _format);
  }
  if (_format < WORKS_UNIVERSE_FORMAT)
  {
    // Lifted from before several works (D392, ADR-084): one module of each kind, each build of it on
    // its kind's site.
    if (_archive.IsReading())
    {
      m_extraWorks.clear();
      for (QueuedBuild& build : m_queue)
      {
        build.site = BuildSite(build.kind, std::nullopt);
      }
    }
    return;
  }
  std::uint64_t extras = m_extraWorks.size();
  _archive.Count(extras, WORKS_BYTES);
  if (_archive.IsReading())
  {
    if (!_archive.IsGood())
    {
      return;
    }
    m_extraWorks.assign(static_cast<std::size_t>(extras), Works{});
  }
  for (Works& works : m_extraWorks)
  {
    _archive.Value(works.kind);
    _archive.Value(works.level);
    SerializeSite(_archive, works.site);
    if (!CommonLogic::IsWorks(works.kind))
    {
      _archive.Fail();
    }
  }
  // The ground below the home station (C-58, ADR-086), behind a presence byte.
  bool grounded = m_ground.has_value();
  _archive.Value(grounded);
  if (_archive.IsReading())
  {
    m_ground.reset();
    if (grounded && _archive.IsGood())
    {
      m_ground.emplace();
    }
  }
  if (m_ground.has_value())
  {
    m_ground->Serialize(_archive);
  }
  // The parts the outpost holds (C-66); a lifted save holds none.
  _archive.Value(m_parts);
}

bool Outpost::IsConsistent(CommonLogic::SimTime _now) const
{
  const std::int32_t command = Level(CommonLogic::ModuleKind::Command);
  if (m_fewerSites < 0 || m_fewerSites >= CommonLogic::CommandSites(1) || m_commandHighestLevel < 1 ||
      m_commandHighestLevel > CommonLogic::HighestLevel(CommonLogic::ModuleKind::Command) || command < 1)
  {
    return false;
  }
  for (std::size_t index = 0; index < m_levels.size(); ++index)
  {
    const CommonLogic::ModuleKind kind = KindAt(index);
    const std::int32_t level = m_levels[index];
    if (level < 0 || QueuedLevel(kind) > HighestLevelOf(kind) || (level > 0 && command < CommonLogic::CommandLevelFor(kind)) ||
        (kind != CommonLogic::ModuleKind::Command && QueuedLevel(kind) > CommonLogic::HighestLevelBesideCommand(command)))
    {
      return false;
    }
  }
  if (SitesUsed() > Sites() || StaffNeeded() > StaffHoused() || static_cast<std::int32_t>(m_queue.size()) > QueueSlots() ||
      m_extraWorks.size() > CommonLogic::EXTRA_WORKS_CAPACITY || m_parts < 0)
  {
    return false;
  }
  // A module built or queued has a site of its own, among the outpost's; one neither has none, and
  // nor do Defences (D131).
  for (std::size_t index = 0; index < m_sites.size(); ++index)
  {
    const std::int32_t site = m_sites[index];
    const bool stands = CommonLogic::TakesSite(KindAt(index)) && FirstQueuedLevel(KindAt(index)) > 0;
    if (stands != (site != NO_SITE) || (stands && (site < 0 || site >= Sites())) || (stands && std::ranges::count(m_sites, site) != 1))
    {
      return false;
    }
  }
  // A works beyond the first stands, or is queued, on a site of its own, in the order of their sites,
  // beside a first of its kind (D392).
  for (std::size_t index = 0; index < m_extraWorks.size(); ++index)
  {
    const Works& works = m_extraWorks[index];
    const QueuedBuild* const queued = QueuedAt(works.kind, works.site);
    if (!CommonLogic::IsWorks(works.kind) || works.level < 0 || (queued == nullptr && works.level == 0) ||
        FirstQueuedLevel(works.kind) == 0 || works.site < 0 || works.site >= Sites() || std::ranges::count(m_sites, works.site) != 0 ||
        (index > 0 && m_extraWorks[index - 1].site >= works.site) ||
        (works.level > 0 && command < CommonLogic::CommandLevelFor(works.kind)))
    {
      return false;
    }
  }

  // On the ground, every works that stands or is queued, of its kind on its site, and nothing else
  // (C-58).
  if (m_ground.has_value())
  {
    std::size_t works = 0;
    for (const CommonLogic::ModuleKind kind : {CommonLogic::ModuleKind::Mine, CommonLogic::ModuleKind::IceWorks})
    {
      if (FirstQueuedLevel(kind) > 0)
      {
        const WorksPlacement* const placed = m_ground->PlacementAt(m_sites[IndexOf(kind)]);
        works += 1;
        // A works that stands has had a run, and one only queued has not (C-59).
        if (placed == nullptr || placed->kind != kind || (m_levels[IndexOf(kind)] >= 1) != (placed->run != CommonLogic::NO_RUN))
        {
          return false;
        }
      }
    }
    for (const Works& extra : m_extraWorks)
    {
      const WorksPlacement* const placed = m_ground->PlacementAt(extra.site);
      works += 1;
      if (placed == nullptr || placed->kind != extra.kind || (extra.level >= 1) != (placed->run != CommonLogic::NO_RUN))
      {
        return false;
      }
    }
    // The Array holds no more looks than its level allows (C-60).
    if (works != m_ground->Placements().size() || !m_ground->IsConsistent(_now) ||
        m_ground->LooksHeld().held > CommonLogic::LooksHeldAtMost(Level(CommonLogic::ModuleKind::Array)))
    {
      return false;
    }
  }

  bool waiting = false;
  std::int32_t underWay = 0;
  for (std::size_t index = 0; index < m_queue.size(); ++index)
  {
    const QueuedBuild& build = m_queue[index];
    if (IndexOf(build.kind) >= m_levels.size())
    {
      return false;
    }
    // A build is of the first module of its kind, on its kind's site, or of a works beyond it; one
    // module is built a level at a time.
    const bool repeated =
      std::ranges::any_of(m_queue.begin(), m_queue.begin() + static_cast<std::ptrdiff_t>(index),
                          [&](const QueuedBuild& _earlier) { return _earlier.kind == build.kind && _earlier.site == build.site; });
    const auto works =
      std::ranges::find_if(m_extraWorks, [&](const Works& _works) { return _works.kind == build.kind && _works.site == build.site; });
    const bool first = build.site == BuildSite(build.kind, std::nullopt);
    const std::int32_t level = first ? m_levels[IndexOf(build.kind)] : (works != m_extraWorks.end() ? works->level : -1);
    if (repeated || (!first && works == m_extraWorks.end()) || build.level != level + 1)
    {
      return false;
    }
    if (build.done.has_value())
    {
      if (waiting || *build.done < _now)
      {
        return false;
      }
      ++underWay;
    }
    else
    {
      waiting = true;
    }
  }
  return underWay <= Crews() && (!waiting || underWay == Crews());
}

const QueuedBuild* Outpost::QueuedAt(CommonLogic::ModuleKind _kind, std::int32_t _site) const noexcept
{
  const auto found = std::ranges::find_if(m_queue, [&](const QueuedBuild& _build) { return _build.kind == _kind && _build.site == _site; });
  return found == m_queue.end() ? nullptr : &*found;
}

std::int32_t Outpost::FirstQueuedLevel(CommonLogic::ModuleKind _kind) const noexcept
{
  const std::size_t index = IndexOf(_kind);
  if (index >= m_levels.size())
  {
    return 0;
  }
  const QueuedBuild* const queued = QueuedAt(_kind, BuildSite(_kind, std::nullopt));
  return queued != nullptr ? queued->level : m_levels[index];
}

bool Outpost::IsExtra(const QueuedBuild& _build) const noexcept
{
  return CommonLogic::IsWorks(_build.kind) && _build.site != BuildSite(_build.kind, std::nullopt);
}

void Outpost::Promote(CommonLogic::ModuleKind _kind)
{
  const std::size_t index = IndexOf(_kind);
  if (index >= m_levels.size() || FirstQueuedLevel(_kind) > 0 || m_sites[index] != NO_SITE)
  {
    return;
  }
  const auto next = std::ranges::find(m_extraWorks, _kind, &Works::kind);
  if (next == m_extraWorks.end())
  {
    return;
  }
  m_levels[index] = next->level;
  m_sites[index] = next->site;
  m_extraWorks.erase(next);
}

} // namespace GameLogic
