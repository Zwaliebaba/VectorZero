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

[[nodiscard]] constexpr std::size_t IndexOf(CommonLogic::ModuleKind _kind) noexcept
{
  return static_cast<std::size_t>(_kind);
}

[[nodiscard]] constexpr CommonLogic::ModuleKind KindAt(std::size_t _index) noexcept
{
  return static_cast<CommonLogic::ModuleKind>(_index);
}

} // namespace

void QueuedBuild::Serialize(NeuronCore::SaveArchive& _archive)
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
  if (static_cast<std::uint8_t>(kind) >= CommonLogic::MODULE_KIND_COUNT)
  {
    _archive.Fail();
  }
}

Outpost::Outpost(const Desc& _desc)
  : m_settlement(_desc.settlement),
    m_fewerSites(_desc.fewerSites),
    m_commandHighestLevel(_desc.commandHighestLevel),
    m_levels(_desc.levels)
{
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
  const std::size_t index = IndexOf(_kind);
  if (index >= m_sites.size() || m_sites[index] == NO_SITE)
  {
    return std::nullopt;
  }
  return m_sites[index];
}

std::optional<CommonLogic::ModuleKind> Outpost::ModuleAt(std::int32_t _site) const noexcept
{
  if (_site == NO_SITE)
  {
    return std::nullopt;
  }
  for (std::size_t index = 0; index < m_sites.size(); ++index)
  {
    if (m_sites[index] == _site)
    {
      return KindAt(index);
    }
  }
  return std::nullopt;
}

std::int32_t Outpost::Level(CommonLogic::ModuleKind _kind) const noexcept
{
  const std::size_t index = IndexOf(_kind);
  return index < m_levels.size() ? m_levels[index] : 0;
}

std::int32_t Outpost::QueuedLevel(CommonLogic::ModuleKind _kind) const noexcept
{
  const QueuedBuild* const queued = Queued(_kind);
  return queued != nullptr ? queued->level : Level(_kind);
}

std::int32_t Outpost::Sites() const noexcept
{
  return CommonLogic::CommandSites(Level(CommonLogic::ModuleKind::Command)) - m_fewerSites;
}

std::int32_t Outpost::SitesUsed() const noexcept
{
  std::int32_t used = 0;
  for (std::size_t index = 0; index < m_levels.size(); ++index)
  {
    if (CommonLogic::TakesSite(KindAt(index)) && QueuedLevel(KindAt(index)) > 0)
    {
      ++used;
    }
  }
  return used;
}

std::int32_t Outpost::StaffHoused() const noexcept
{
  return CommonLogic::CommandStaff(Level(CommonLogic::ModuleKind::Command)) +
         CommonLogic::HabitatStaff(Level(CommonLogic::ModuleKind::Habitat));
}

std::int32_t Outpost::StaffNeeded() const noexcept
{
  std::int32_t staff = 0;
  for (std::size_t index = 0; index < m_levels.size(); ++index)
  {
    staff += CommonLogic::StaffFor(KindAt(index), QueuedLevel(KindAt(index)));
  }
  return staff;
}

std::int32_t Outpost::QueueSlots() const noexcept
{
  return CommonLogic::CommandQueueSlots(Level(CommonLogic::ModuleKind::Command));
}

std::int32_t Outpost::Crews() const noexcept
{
  return CommonLogic::CommandCrews(Level(CommonLogic::ModuleKind::Command));
}

std::int32_t Outpost::BuildsUnderWay() const noexcept
{
  return static_cast<std::int32_t>(std::ranges::count_if(m_queue, [](const QueuedBuild& _build) { return _build.done.has_value(); }));
}

std::int32_t Outpost::HighestLevelOf(CommonLogic::ModuleKind _kind) const noexcept
{
  return _kind == CommonLogic::ModuleKind::Command ? std::min(m_commandHighestLevel, CommonLogic::HighestLevel(_kind))
                                                   : CommonLogic::HighestLevel(_kind);
}

std::optional<CommonLogic::BuildRefusal> Outpost::RefusalFor(CommonLogic::ModuleKind _kind,
                                                             std::optional<std::int32_t> _site) const noexcept
{
  using CommonLogic::BuildRefusal;
  if (IndexOf(_kind) >= m_levels.size())
  {
    return BuildRefusal::HighestLevel;
  }
  const std::int32_t command = Level(CommonLogic::ModuleKind::Command);
  const std::int32_t next = QueuedLevel(_kind) + 1;
  if (next > HighestLevelOf(_kind))
  {
    return BuildRefusal::HighestLevel;
  }
  if (next == 1 && command < CommonLogic::CommandLevelFor(_kind))
  {
    return BuildRefusal::NotAllowedYet;
  }
  if (_kind != CommonLogic::ModuleKind::Command && next > CommonLogic::HighestLevelBesideCommand(command))
  {
    return BuildRefusal::TooFarAboveCommand;
  }
  if (Queued(_kind) != nullptr)
  {
    return BuildRefusal::AlreadyQueued;
  }
  if (static_cast<std::int32_t>(m_queue.size()) >= QueueSlots())
  {
    return BuildRefusal::QueueFull;
  }
  // Defences take no site, and a site given with them is ignored (D131).
  if (CommonLogic::TakesSite(_kind))
  {
    if (next == 1 && SitesUsed() >= Sites())
    {
      return BuildRefusal::NoFreeSite;
    }
    if (next == 1)
    {
      if (!_site.has_value())
      {
        return BuildRefusal::SiteNeeded;
      }
      if (*_site < 0 || *_site >= Sites())
      {
        return BuildRefusal::SiteOutOfRange;
      }
      if (ModuleAt(*_site).has_value())
      {
        return BuildRefusal::SiteOccupied;
      }
    }
    else if (_site.has_value() && *_site != m_sites[IndexOf(_kind)])
    {
      return BuildRefusal::NotItsSite;
    }
  }
  if (StaffNeeded() - CommonLogic::StaffFor(_kind, next - 1) + CommonLogic::StaffFor(_kind, next) > StaffHoused())
  {
    return BuildRefusal::StaffShort;
  }
  return std::nullopt;
}

std::int32_t Outpost::Enqueue(CommonLogic::ModuleKind _kind, std::optional<std::int32_t> _site, bool _urgent)
{
  const QueuedBuild build{_kind, QueuedLevel(_kind) + 1, std::nullopt};
  if (build.level == 1 && CommonLogic::TakesSite(_kind))
  {
    m_sites[IndexOf(_kind)] = _site.value_or(NO_SITE);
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
    static_cast<void>(_queue.Schedule(_now, *build.done, EventKind::ModuleBuilt, _self, static_cast<std::int64_t>(build.kind)));
    ++underWay;
  }
}

std::optional<QueuedBuild> Outpost::Cancel(CommonLogic::ModuleKind _kind)
{
  const auto found = std::ranges::find_if(m_queue, [&](const QueuedBuild& _build) { return _build.kind == _kind; });
  if (found == m_queue.end())
  {
    return std::nullopt;
  }
  const QueuedBuild build = *found;
  m_queue.erase(found);
  if (build.level == 1)
  {
    m_sites[IndexOf(_kind)] = NO_SITE;
  }
  return build;
}

bool Outpost::Finish(CommonLogic::ModuleKind _kind, CommonLogic::SimTime _now)
{
  const auto found = std::ranges::find_if(m_queue, [&](const QueuedBuild& _build) { return _build.kind == _kind; });
  if (found == m_queue.end() || found->done != _now)
  {
    return false;
  }
  m_levels[IndexOf(_kind)] = found->level;
  m_queue.erase(found);
  return true;
}

void Outpost::Serialize(NeuronCore::SaveArchive& _archive)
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
    auto onDisk = static_cast<std::int8_t>(site);
    _archive.Value(onDisk);
    site = std::int32_t{onDisk};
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
    build.Serialize(_archive);
  }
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
  if (SitesUsed() > Sites() || StaffNeeded() > StaffHoused() || static_cast<std::int32_t>(m_queue.size()) > QueueSlots())
  {
    return false;
  }
  // A module built or queued has a site of its own, among the outpost's; one neither has none, and
  // nor do Defences (D131).
  for (std::size_t index = 0; index < m_sites.size(); ++index)
  {
    const std::int32_t site = m_sites[index];
    const bool stands = CommonLogic::TakesSite(KindAt(index)) && QueuedLevel(KindAt(index)) > 0;
    if (stands != (site != NO_SITE) || (stands && (site < 0 || site >= Sites())) || (stands && std::ranges::count(m_sites, site) != 1))
    {
      return false;
    }
  }

  bool waiting = false;
  std::int32_t underWay = 0;
  for (std::size_t index = 0; index < m_queue.size(); ++index)
  {
    const QueuedBuild& build = m_queue[index];
    const bool kindRepeated = std::ranges::any_of(m_queue.begin(), m_queue.begin() + static_cast<std::ptrdiff_t>(index),
                                                  [&](const QueuedBuild& _earlier) { return _earlier.kind == build.kind; });
    if (IndexOf(build.kind) >= m_levels.size() || kindRepeated || build.level != Level(build.kind) + 1)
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

const QueuedBuild* Outpost::Queued(CommonLogic::ModuleKind _kind) const noexcept
{
  const auto found = std::ranges::find_if(m_queue, [&](const QueuedBuild& _build) { return _build.kind == _kind; });
  return found == m_queue.end() ? nullptr : &*found;
}

} // namespace GameLogic
