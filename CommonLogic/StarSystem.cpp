#include "pch.h"

#include "StarSystem.h"

#include "Arden.h"
#include "Valen.h"

#include <stdexcept>
#include <utility>

namespace CommonLogic
{

GroupId StarSystem::AddGroup(std::string _name, Orbit _orbit, std::optional<GroupId> _parent)
{
  if (_parent.has_value() && _parent->index >= m_groups.size())
  {
    throw std::out_of_range("StarSystem::AddGroup: the parent group does not exist");
  }
  const GroupId id{static_cast<std::uint16_t>(m_groups.size())};
  m_groups.push_back({std::move(_name), _orbit, _parent, 0.0});
  return id;
}

BodyId StarSystem::AddBody(std::string _name, GroupId _group, Vec2 _offsetMeters)
{
  if (_group.index >= m_groups.size())
  {
    throw std::out_of_range("StarSystem::AddBody: the group does not exist");
  }
  const BodyId id{static_cast<std::uint16_t>(m_bodies.size())};
  m_bodies.push_back({std::move(_name), _group, _offsetMeters, std::nullopt, 0.0});
  return id;
}

BodyId StarSystem::AddOrbitingBody(std::string _name, GroupId _group, const Orbit& _orbit)
{
  const BodyId id = AddBody(std::move(_name), _group, Vec2{});
  m_bodies.back().orbit = _orbit;
  return id;
}

std::optional<GroupId> StarSystem::FindGroup(std::string_view _name) const noexcept
{
  for (std::size_t index = 0; index < m_groups.size(); ++index)
  {
    if (m_groups[index].name == _name)
    {
      return GroupId{static_cast<std::uint16_t>(index)};
    }
  }
  return std::nullopt;
}

std::optional<BodyId> StarSystem::FindBody(std::string_view _name) const noexcept
{
  for (std::size_t index = 0; index < m_bodies.size(); ++index)
  {
    if (m_bodies[index].name == _name)
    {
      return BodyId{static_cast<std::uint16_t>(index)};
    }
  }
  return std::nullopt;
}

Vec2 StarSystem::GroupCenterAt(GroupId _group, double _timeSeconds) const
{
  // A parent is always added before its moon, so the chain ends.
  const BoundGroup& group = GroupAt(_group);
  const Vec2 own = group.orbit.PositionAt(_timeSeconds);
  return group.parent.has_value() ? GroupCenterAt(*group.parent, _timeSeconds) + own : own;
}

double StarSystem::FarthestFromStarMeters(GroupId _group) const
{
  const BoundGroup& group = GroupAt(_group);
  return group.orbit.radiusMeters + (group.parent.has_value() ? FarthestFromStarMeters(*group.parent) : 0.0);
}

double StarSystem::FastestSpeedMetersPerSecond(GroupId _group) const
{
  const BoundGroup& group = GroupAt(_group);
  return group.orbit.SpeedMetersPerSecond() + (group.parent.has_value() ? FastestSpeedMetersPerSecond(*group.parent) : 0.0);
}

Vec2 StarSystem::BodyPositionAt(BodyId _body, double _timeSeconds) const
{
  return GroupCenterAt(BodyAt(_body).group, _timeSeconds) + BodyOffsetAt(_body, _timeSeconds);
}

Vec2 StarSystem::BodyOffsetAt(BodyId _body, double _timeSeconds) const
{
  const Body& body = BodyAt(_body);
  return body.orbit.has_value() ? body.orbit->PositionAt(_timeSeconds) : body.offsetMeters;
}

bool StarSystem::SameGroup(BodyId _a, BodyId _b) const
{
  return BodyAt(_a).group == BodyAt(_b).group;
}

std::optional<double> StarSystem::SeparationMeters(BodyId _a, BodyId _b) const
{
  if (!SameGroup(_a, _b) || BodyAt(_a).orbit.has_value() || BodyAt(_b).orbit.has_value())
  {
    return std::nullopt;
  }
  return Distance(BodyAt(_a).offsetMeters, BodyAt(_b).offsetMeters);
}

StarSystem MakeSystem(SystemKind _kind)
{
  switch (_kind)
  {
  case SystemKind::Arden:
    return MakeArden();
  case SystemKind::ValenFixedMoons:
    return MakeValenWithFixedMoons();
  case SystemKind::Valen:
    return MakeValen();
  case SystemKind::ValenWithSplint:
    return MakeValenWithSplint();
  }
  throw std::out_of_range("MakeSystem: no such system");
}

} // namespace CommonLogic
