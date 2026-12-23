#include "pch.h"

#include "RaiderBases.h"

#include "RaidPlan.h"
#include "SaveArchive.h"
#include "Tuning.h"
#include "Units.h"
#include "Universe.h"
#include "Valen.h"
#include "World.h"

#include <algorithm>
#include <array>
#include <cmath>
#include <numbers>
#include <vector>

namespace GameLogic
{

namespace
{

using CommonLogic::BodyId;
using CommonLogic::ForceId;
using CommonLogic::SimDuration;
using CommonLogic::SimTime;

constexpr std::int32_t DEGREES_PER_TURN = 360;
constexpr double RADIANS_PER_DEGREE = std::numbers::pi / 180.0;
constexpr std::uint8_t STANDS_FLAG = 1;
constexpr std::uint8_t RAIDS_RECUR_FLAG = 2;
constexpr std::uint8_t NOT_KEPT_FLAG = 4;
constexpr std::int32_t APART_STEP_DEGREES = 5;

/// The raids of the bases, and the raiders that move between them, burn all the way.
constexpr CommonLogic::FlightProfile RAIDER_PROFILE{CommonLogic::RECURRING_RAID_THRUST_MILLI_G, std::nullopt};

/// Which base _body is, counted from 1 for the first; 0 for a body that is none of _bases.
[[nodiscard]] std::int32_t OrdinalOf(const std::vector<BodyId>& _bases, BodyId _body)
{
  const auto found = std::ranges::find(_bases, _body);
  return found == _bases.end() ? 0 : static_cast<std::int32_t>(found - _bases.begin()) + 1;
}

/// How far apart two bearings are, in degrees, the short way round.
[[nodiscard]] double ApartDegrees(double _degrees, double _otherDegrees)
{
  return std::abs(std::remainder(_degrees - _otherDegrees, static_cast<double>(DEGREES_PER_TURN)));
}

/// A bearing for a new moon of _parent at _now, in whole degrees: drawn evenly, by one draw of _random,
/// from those at least RAIDER_BASE_APART_DEGREES from every moon _parent has, each a group of its own.
/// Where no bearing is that far from them all, from those APART_STEP_DEGREES nearer, and so on.
[[nodiscard]] std::int32_t DrawBearing(const CommonLogic::StarSystem& _system, CommonLogic::GroupId _parent, SimTime _now,
                                       NeuronCore::Random& _random)
{
  std::vector<double> taken;
  for (std::size_t index = 0; index < _system.GroupCount(); ++index)
  {
    const CommonLogic::BoundGroup& group = _system.GroupAt(CommonLogic::GroupId{static_cast<std::uint16_t>(index)});
    if (group.parent == _parent)
    {
      const CommonLogic::Vec2 position = group.orbit.PositionAt(_now.InSeconds());
      taken.push_back(std::atan2(position.y, position.x) / RADIANS_PER_DEGREE);
    }
  }
  for (std::int32_t apart = CommonLogic::RAIDER_BASE_APART_DEGREES;; apart = std::max(0, apart - APART_STEP_DEGREES))
  {
    std::array<std::int32_t, DEGREES_PER_TURN> open{};
    std::uint32_t count = 0;
    for (std::int32_t degrees = 0; degrees < DEGREES_PER_TURN; ++degrees)
    {
      if (std::ranges::all_of(taken, [&](double _taken) { return ApartDegrees(degrees, _taken) >= apart; }))
      {
        open[count++] = degrees;
      }
    }
    if (count > 0)
    {
      return open[_random.Below(count)];
    }
  }
}

} // namespace

bool RaiderBases::Keep(Universe& _universe, BodyId _base, bool _stands, std::optional<SimTime> _firstRaid)
{
  const std::vector<BodyId> bases = _universe.Truth().LoneBodies();
  if (m_kept || OrdinalOf(bases, _base) == 0)
  {
    return false;
  }
  m_kept = true;
  m_raidsRecur = _firstRaid.has_value();
  const SimTime now = _universe.Now();
  if (!_stands)
  {
    static_cast<void>(
      _universe.m_queue.Schedule(now, now + SimDuration::Days(CommonLogic::RAIDER_BASE_FOLLOWS_DAYS), EventKind::RaiderBaseStands, 0, 0));
    return true;
  }
  m_standing = _base;
  if (_firstRaid.has_value())
  {
    ScheduleRaid(_universe, *_firstRaid);
  }
  return true;
}

bool RaiderBases::StartRaids(Universe& _universe, SimTime _firstRaid)
{
  if (!m_kept || m_raidsRecur)
  {
    return false;
  }
  m_raidsRecur = true;
  ScheduleRaid(_universe, _firstRaid);
  return true;
}

void RaiderBases::ScheduleRaid(Universe& _universe, SimTime _firstRaid) const
{
  if (!m_standing.has_value())
  {
    return; // the base that follows schedules its own as it stands
  }
  const SimTime now = _universe.Now();
  SimTime raid = _firstRaid;
  while (raid < now)
  {
    raid += SimDuration::Days(CommonLogic::RECURRING_RAID_INTERVAL_DAYS);
  }
  static_cast<void>(_universe.m_queue.Schedule(now, raid, EventKind::RaidLaunch, m_standing->index, 0));
}

void RaiderBases::Launch(Universe& _universe, std::uint32_t _subject)
{
  // A launch of a base that fell since it was scheduled is no launch.
  if (!m_raidsRecur || !m_standing.has_value() || m_standing->index != _subject)
  {
    return;
  }
  const BodyId base = *m_standing;
  const SimTime now = _universe.Now();
  static_cast<void>(_universe.m_queue.Schedule(now, now + SimDuration::Days(CommonLogic::RECURRING_RAID_INTERVAL_DAYS),
                                               EventKind::RaidLaunch, base.index, 0));

  // The home alone: its siege is long and it cannot be lost, where a colony falls in days, and to
  // raids that recur it would fall to a ruler who is away.
  const World& world = _universe.Truth();
  const std::span<const Settlement> settlements = world.Settlements();
  const auto home = std::ranges::find_if(
    settlements, [&](const Settlement& _settlement)
    { return _settlement.kind == CommonLogic::SettlementKind::Home && world.AreHostile(_settlement.empire, RAIDER_EMPIRE); });
  // Nor for a home that has nothing to take: one under siege already, or that recovers from a sack.
  if (home == settlements.end() || home->siegeSince.has_value() || home->OutputStoppedAt(now))
  {
    return;
  }
  Raid raid;
  raid.start = now;
  raid.strengthPoints = CommonLogic::RECURRING_RAID_STRENGTH_POINTS +
                        (OrdinalOf(world.LoneBodies(), base) - 1) * CommonLogic::RECURRING_RAID_STRENGTH_STEP_POINTS;
  raid.target = home->body;
  raid.behavior = RaidBehavior::Burn;
  raid.thrustMilliG = CommonLogic::RECURRING_RAID_THRUST_MILLI_G;
  raid.odds = CommonLogic::DEFAULT_ACCEPTED_ODDS;
  // A new force, made as it leaves: the base's guard stays as it is.
  static_cast<void>(FlyRaid(_universe, base, raid));
}

void RaiderBases::Stand(Universe& _universe)
{
  const World& world = _universe.Truth();
  const std::vector<BodyId> fallen = world.LoneBodies();
  if (!m_kept || m_standing.has_value() || fallen.empty())
  {
    return;
  }
  // A lone moon of what the last base was a moon of, Hollin, retrograde as that was (D193).
  const CommonLogic::StarSystem& system = world.System();
  const std::optional<CommonLogic::GroupId> parent = system.GroupAt(system.BodyAt(fallen.back()).group).parent;
  if (!parent.has_value())
  {
    return;
  }
  const SimTime now = _universe.Now();
  const auto ordinal = static_cast<std::int32_t>(fallen.size()) + 1;
  const double distanceAu = ordinal == 2 ? CommonLogic::SECOND_RAIDER_BASE_FROM_HOLLIN_AU : CommonLogic::LATER_RAIDER_BASE_FROM_HOLLIN_AU;
  // The bearing is drawn on a fork of the run's generator, which leaves the run's dice as they were.
  NeuronCore::Random random = _universe.m_random.Forked(BEARING_STREAM);
  const double bearingRadians = DrawBearing(system, *parent, now, random) * RADIANS_PER_DEGREE;
  CommonLogic::Orbit orbit = CommonLogic::Orbit::Circular(
    distanceAu * CommonLogic::METERS_PER_AU, CommonLogic::HOLLIN_GRAVITATIONAL_PARAMETER_CUBIC_METERS_PER_SECOND_SQUARED, 0.0, true);
  // It is at its bearing now, not at the run's start.
  orbit.phaseAtStartRadians =
    std::remainder(bearingRadians - 2.0 * std::numbers::pi * now.InSeconds() / orbit.periodSeconds, 2.0 * std::numbers::pi);

  RaidPlan plan;
  plan.base.guardPoints = CommonLogic::FIRST_WEEK_RAIDER_BASE_GUARD_POINTS + (ordinal - 1) * CommonLogic::RAIDER_BASE_GUARD_STEP_POINTS;
  const BodyId base = ApplyRaidPlan(_universe, plan, orbit, parent).base;
  m_standing = base;

  // The raiders left make it their home: those away come back to it, and those waiting at a base
  // that fell fly to it now.
  for (std::size_t index = 0; index < world.ForceCount(); ++index)
  {
    const ForceId force{static_cast<std::uint16_t>(index)};
    const std::optional<BodyId> home = world.ForceAt(force).home;
    if (world.ForceAt(force).strengthPoints <= 0 || world.ForceAt(force).empire != RAIDER_EMPIRE || !home.has_value() ||
        OrdinalOf(fallen, *home) == 0)
    {
      continue;
    }
    static_cast<void>(_universe.SetHome(force, base));
    if (world.DockedAt(force, now) == home)
    {
      static_cast<void>(_universe.Dispatch(force, base, RAIDER_PROFILE));
    }
  }

  // What the last base held is worth a flight: a few leave for it now and come home again (Landed). It
  // attacks nobody, and its drives are how the seat learns that this base is here, as the scout's were (D418).
  Raid scavengers;
  scavengers.start = now;
  scavengers.strengthPoints = CommonLogic::RAIDER_BASE_SCAVENGER_POINTS;
  scavengers.target = fallen.back();
  scavengers.behavior = RaidBehavior::Burn;
  scavengers.thrustMilliG = CommonLogic::RECURRING_RAID_THRUST_MILLI_G;
  static_cast<void>(FlyRaid(_universe, base, scavengers));

  if (m_raidsRecur)
  {
    static_cast<void>(_universe.m_queue.Schedule(now, now + SimDuration::Days(CommonLogic::RECURRING_RAID_INTERVAL_DAYS),
                                                 EventKind::RaidLaunch, base.index, 0));
  }
}

void RaiderBases::Fought(Universe& _universe, std::span<const Clash> _clashes)
{
  if (!m_standing.has_value())
  {
    return;
  }
  const BodyId base = *m_standing;
  const World& world = _universe.Truth();
  const SimTime now = _universe.Now();
  const bool lost = std::ranges::any_of(_clashes,
                                        [&](const Clash& _clash)
                                        {
                                          const std::vector<ForceId>& losers = _clash.firstHolds ? _clash.second : _clash.first;
                                          return _clash.fought && _clash.body == base && !losers.empty() &&
                                                 world.ForceAt(losers.front()).empire == RAIDER_EMPIRE;
                                        });
  if (!lost || !world.ForcesAt(base, RAIDER_EMPIRE, now).empty())
  {
    return;
  }
  // It has fallen. Raiders away still come home to it, and the next base stands later. The first to fall
  // tells what they kept count of (DiscoverySites::BaseFell).
  m_standing.reset();
  _universe.m_discoverySites.BaseFell(_universe, base);
  static_cast<void>(
    _universe.m_queue.Schedule(now, now + SimDuration::Days(CommonLogic::RAIDER_BASE_FOLLOWS_DAYS), EventKind::RaiderBaseStands, 0, 0));
}

void RaiderBases::Landed(Universe& _universe, ForceId _force) const
{
  const World& world = _universe.Truth();
  if (!m_standing.has_value() || _force.index >= world.ForceCount())
  {
    return;
  }
  const Force& force = world.ForceAt(_force);
  const std::optional<BodyId> at = world.DockedAt(_force, _universe.Now());
  if (force.strengthPoints <= 0 || force.empire != RAIDER_EMPIRE || force.home != m_standing || !at.has_value() || at == m_standing ||
      OrdinalOf(world.LoneBodies(), *at) == 0)
  {
    return;
  }
  static_cast<void>(_universe.Dispatch(_force, *m_standing, RAIDER_PROFILE));
}

bool RaiderBases::Count(const Universe& _universe, const Event& _event, PendingEvents& _pending) const
{
  if (!m_kept)
  {
    return false;
  }
  if (_event.kind == EventKind::RaiderBaseStands)
  {
    return ++_pending.stands == 1;
  }
  if (!m_raidsRecur)
  {
    return false;
  }
  // A launch may be of a base that has fallen since, and is checked as it fires.
  if (_event.subject > UINT16_MAX || OrdinalOf(_universe.Truth().LoneBodies(), BodyId{static_cast<std::uint16_t>(_event.subject)}) == 0)
  {
    return false;
  }
  return !m_standing.has_value() || m_standing->index != _event.subject || ++_pending.launches == 1;
}

bool RaiderBases::IsConsistent(const Universe& _universe, const PendingEvents& _pending) const
{
  if (!m_kept)
  {
    return !m_standing.has_value() && !m_raidsRecur;
  }
  // The base that stands is the last that was added, and the next stands once, only when none does.
  const std::vector<BodyId> bases = _universe.Truth().LoneBodies();
  if (bases.empty() || (m_standing.has_value() && *m_standing != bases.back()))
  {
    return false;
  }
  return (_pending.stands == 1) == !m_standing.has_value() && (_pending.launches == 1) == (m_raidsRecur && m_standing.has_value());
}

void RaiderBases::Serialize(NeuronCore::SaveArchive& _archive)
{
  auto flags =
    static_cast<std::uint8_t>(!m_kept ? NOT_KEPT_FLAG : (m_standing.has_value() ? STANDS_FLAG : 0) | (m_raidsRecur ? RAIDS_RECUR_FLAG : 0));
  _archive.Value(flags);
  if (!_archive.IsGood() || flags > NOT_KEPT_FLAG)
  {
    _archive.Fail();
    return;
  }
  // A universe that keeps none writes so only where a later section follows this one.
  if (flags == NOT_KEPT_FLAG)
  {
    return;
  }
  std::uint16_t body = m_standing.has_value() ? m_standing->index : std::uint16_t{0};
  const bool stands = (flags & STANDS_FLAG) != 0;
  if (stands)
  {
    _archive.Value(body);
  }
  if (_archive.IsReading())
  {
    m_kept = true;
    m_raidsRecur = (flags & RAIDS_RECUR_FLAG) != 0;
    m_standing = stands ? std::optional<BodyId>{BodyId{body}} : std::nullopt;
  }
}

} // namespace GameLogic
