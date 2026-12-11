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
  std::optional<GroupId> parent;        // the group it orbits; none when it orbits the star
  double primaryRadiusKilometers = 0.0; // the body at its centre it is named for, as Hollin (D199); zero when none is modelled
};

/// A place a force can be at, and the only kind of place forces meet apart from the approaches
/// (D37): a settlement, or a rock that could hold one.
struct Body
{
  std::string name;
  GroupId group;
  Vec2 offsetMeters;             // from the group's centre, in Arden's frame; it never changes
  std::optional<Orbit> orbit;    // a moon of the group's parent body: a circle round the centre instead (D195)
  double radiusKilometers = 0.0; // its true radius (D199); zero when none is modelled
};

/// The geography of a system: its bound groups and their bodies. It holds where things are and
/// nothing about who holds them, so both halves of the game may read it.
class StarSystem
{
public:
  /// A group on _orbit round the star, or round _parent, a group added before it.
  GroupId AddGroup(std::string _name, Orbit _orbit, std::optional<GroupId> _parent = std::nullopt);
  BodyId AddBody(std::string _name, GroupId _group, Vec2 _offsetMeters);
  /// A body on _orbit round its group's centre: a real moon of the group's parent, which moves
  /// within the group (D195, ADR-044).
  BodyId AddOrbitingBody(std::string _name, GroupId _group, const Orbit& _orbit);

  /// True radii, for the map's discs (D199): the star's, the body a group is named for, and a body's.
  /// Zero, the default, is a radius not modelled.
  void SetStarRadius(double _radiusKilometers) noexcept
  {
    m_starRadiusKilometers = _radiusKilometers;
  }
  void SetPrimaryRadius(GroupId _group, double _radiusKilometers)
  {
    m_groups.at(_group.index).primaryRadiusKilometers = _radiusKilometers;
  }
  void SetBodyRadius(BodyId _body, double _radiusKilometers)
  {
    m_bodies.at(_body.index).radiusKilometers = _radiusKilometers;
  }
  [[nodiscard]] double StarRadiusKilometers() const noexcept
  {
    return m_starRadiusKilometers;
  }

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
  /// Where _body is from its group's centre at _timeSeconds: its fixed offset, or where its orbit
  /// round the centre has reached.
  [[nodiscard]] Vec2 BodyOffsetAt(BodyId _body, double _timeSeconds) const;

  [[nodiscard]] bool SameGroup(BodyId _a, BodyId _b) const;

  /// The farthest _group's centre ever is from the star: its orbit's radius, and its parent's
  /// farthest for a moon.
  [[nodiscard]] double FarthestFromStarMeters(GroupId _group) const;
  /// The fastest _group's centre ever moves round the star: its own orbital speed, and its parent's
  /// fastest for a moon.
  [[nodiscard]] double FastestSpeedMetersPerSecond(GroupId _group) const;

  /// The listed separation of two bodies of one group whose offsets are fixed: the same at every
  /// moment. Empty for bodies of different groups, and for a body on an orbit round its group's
  /// centre (D195), whose distance is a function of time.
  [[nodiscard]] std::optional<double> SeparationMeters(BodyId _a, BodyId _b) const;

private:
  std::vector<BoundGroup> m_groups;
  std::vector<Body> m_bodies;
  double m_starRadiusKilometers = 0.0;
};

/// The star systems the build knows: a run is in one of them, and its save says which (ADR-006,
/// ADR-033). The values are saved, so they are never renumbered.
enum class SystemKind : std::uint8_t
{
  Arden = 0,           // the Ruler's Desk, the test scenario (MvpPlan section 12, D86)
  ValenFixedMoons = 1, // Valen as runs saved before D195 hold it: Cradle and Veil at fixed offsets
  Valen = 2,           // the overhaul's first playable (D107, ADR-033), with Cradle and Veil real moons (D195)
  ValenWithSplint = 3  // stage B's runs: Valen with Marrow's second body, Splint (D160, ADR-063)
};

inline constexpr std::uint8_t SYSTEM_KIND_COUNT = 4;

/// Whether _kind is Valen, in either layout: the first week's system (ADR-035).
[[nodiscard]] constexpr bool IsValen(SystemKind _kind) noexcept
{
  return _kind == SystemKind::Valen || _kind == SystemKind::ValenFixedMoons || _kind == SystemKind::ValenWithSplint;
}

/// The geography of _kind, as MakeArden or MakeValen builds it.
[[nodiscard]] StarSystem MakeSystem(SystemKind _kind);

} // namespace CommonLogic
