#include "pch.h"

#include "KnownSystem.h"

#include "StrikeReport.h"
#include "Tuning.h"

#include <algorithm>
#include <span>
#include <string>

namespace GameApp
{

namespace
{

// MvpPlan section 14's radius for the raiders' base.
constexpr double RAIDER_BASE_RADIUS_KILOMETERS = 250.0;

} // namespace

const CommonLogic::StarSystem& KnownSystem::Of(CommonLogic::SystemKind _kind, const CommonLogic::PlaceView* _view,
                                               CommonLogic::SimTime _now)
{
  // Not before stage B: its map gains Splint then, whose id comes before the raiders' base's.
  const bool shown =
    _view != nullptr && _now >= CommonLogic::SimTime::Start() + CommonLogic::SimDuration::Days(CommonLogic::STAGE_B_FROM_DAYS);
  const std::span<const CommonLogic::RaidSourceReading> sources =
    shown ? _view->RaidSources() : std::span<const CommonLogic::RaidSourceReading>{};
  const auto isSurveyed = [&](const CommonLogic::RaidSourceReading& _source) { return _view->FindSurvey(_source.report.body) != nullptr; };
  const auto surveyed = static_cast<std::size_t>(std::ranges::count_if(sources, isSurveyed));
  const auto hasFallen = [&](const CommonLogic::RaidSourceReading& _source) { return BaseFellAt(*_view, _source.report.body); };
  const auto fallen = static_cast<std::size_t>(std::ranges::count_if(sources, hasFallen));
  if (_kind == m_kind && sources.size() == m_sources && surveyed == m_surveyed && fallen == m_fallen)
  {
    return m_system;
  }
  m_kind = _kind;
  m_sources = sources.size();
  m_surveyed = surveyed;
  m_fallen = fallen;
  m_system = CommonLogic::MakeSystem(_kind);
  for (const CommonLogic::RaidSourceReading& source : sources)
  {
    // A body whose id would not be the run's own is left off the map.
    if (source.report.body.index != m_system.BodyCount() || source.report.parent.index >= m_system.GroupCount())
    {
      continue;
    }
    const std::string name(hasFallen(source) ? FALLEN_BASE_NAME : isSurveyed(source) ? RAIDER_BASE_NAME : "Raid source");
    const CommonLogic::GroupId group = m_system.AddGroup(name, source.report.orbit, source.report.parent);
    m_system.SetBodyRadius(m_system.AddBody(name, group, {}), RAIDER_BASE_RADIUS_KILOMETERS);
  }
  return m_system;
}

} // namespace GameApp
