#pragma once

#include "Orbit.h"
#include "Vec2.h"

#include <compare>
#include <cstdint>
#include <optional>
#include <string>
#include <string_view>
#include <vector>

namespace CommonLogic
{

struct GroupId
{
  std::uint16_t index = 0;

  [[nodiscard]] friend constexpr auto operator<=>(const GroupId&, const GroupId&) noexcept = default;
};

struct BodyId
{
  std::uint16_t index = 0;

  [[nodiscard]] friend constexpr auto operator<=>(const BodyId&, const BodyId&) noexcept = default;
};

/// A parent and what is bound to it, moving as one: Oro and its moons, the Vesper cluster, the
/// Pale (D37). Its centre moves on its orbit, round the star or, for a distant moon of another
/// group, round that group's centre (D193, ADR-044); what is bound to it keeps a fixed offset from
/// that centre, so the separation of any two of its bodies never changes.
struct BoundGroup
{
  std::string name;
  Orbit orbit;
  std::optional<GroupId> parent; // the group it orbits; none when it orbits the star
};

/// A place a force can be at, and the only kind of place forces meet apart from the approaches
/// (D37): a settlement, or a rock that could hold one.
struct Body
{
  std::string name;
  GroupId group;
  Vec2 offsetMeters; // from the group's centre, in Arden's frame; it never changes
};

/// The geography of a system: its bound groups and their bodies. It holds where things are and
/// nothing about who holds them, so both halves of the game may read it.
class StarSystem
{
public:
  /// A group on _orbit round the star, or round _parent, a group added before it.
  GroupId AddGroup(std::string _name, Orbit _orbit, std::optional<GroupId> _parent = std::nullopt);
  BodyId AddBody(std::string _name, GroupId _group, Vec2 _offsetMeters);

  [[nodiscard]] std::size_t GroupCount() const noexcept
  {
    return m_groups.size();
  }
  [[nodiscard]] std::size_t BodyCount() const noexcept
  {
    return m_bodies.size();
  }

  [[nodiscard]] const BoundGroup& GroupAt(GroupId _group) const
  {
    return m_groups.at(_group.index);
  }
  [[nodiscard]] const Body& BodyAt(BodyId _body) const
  {
    return m_bodies.at(_body.index);
  }

  [[nodiscard]] std::optional<GroupId> FindGroup(std::string_view _name) const noexcept;
  [[nodiscard]] std::optional<BodyId> FindBody(std::string_view _name) const noexcept;

  [[nodiscard]] Vec2 GroupCenterAt(GroupId _group, double _timeSeconds) const;
  [[nodiscard]] Vec2 BodyPositionAt(BodyId _body, double _timeSeconds) const;

  [[nodiscard]] bool SameGroup(BodyId _a, BodyId _b) const;

  /// The farthest _group's centre ever is from the star: its orbit's radius, and its parent's
  /// farthest for a moon.
  [[nodiscard]] double FarthestFromStarMeters(GroupId _group) const;
  /// The fastest _group's centre ever moves round the star: its own orbital speed, and its parent's
  /// fastest for a moon.
  [[nodiscard]] double FastestSpeedMetersPerSecond(GroupId _group) const;

  /// The listed separation of two bodies of one group: the same at every moment, because the group
  /// is rigid. Empty for bodies of different groups, whose distance is a function of time.
  [[nodiscard]] std::optional<double> SeparationMeters(BodyId _a, BodyId _b) const;

private:
  std::vector<BoundGroup> m_groups;
  std::vector<Body> m_bodies;
};

/// The star systems the build knows: a run is in one of them, and its save says which (ADR-006,
/// ADR-033). The values are saved, so they are never renumbered.
enum class SystemKind : std::uint8_t
{
  Arden = 0, // the Ruler's Desk, the test scenario (MvpPlan section 12, D86)
  Valen = 1  // the overhaul's first playable (D107, ADR-033)
};

inline constexpr std::uint8_t SYSTEM_KIND_COUNT = 2;

/// The geography of _kind, as MakeArden or MakeValen builds it.
[[nodiscard]] StarSystem MakeSystem(SystemKind _kind);

} // namespace CommonLogic
