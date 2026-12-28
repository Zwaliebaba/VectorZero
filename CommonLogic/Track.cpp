#include "pch.h"

#include "Track.h"

#include "SaveArchive.h"
#include "Tuning.h"
#include "Units.h"

#include <algorithm>
#include <cmath>

namespace CommonLogic
{

namespace
{

// A body's or a group's velocity is the change of its position over this interval, centred on the
// moment asked for. Their motion round Arden is a circle of a period of years, so over a second it
// is a straight line.
constexpr double VELOCITY_INTERVAL_SECONDS = 1.0;

// A contact moving relative to a settlement more slowly than this is at rest there. It is a
// tolerance for the arithmetic of the velocity above, not a value a playtest would change.
constexpr double AT_REST_METERS_PER_SECOND = 1.0;

// A contact reported closer than this to a settlement is at it: docked there, arriving, or leaving.
// The same kind of tolerance as the one above.
constexpr double AT_BODY_METERS = 1000.0;
// How often EarliestLanding reckons again to where the settlement will be: each round leaves a small share of the error
// before it, the settlement's speed over the contact's.
constexpr int LANDING_ROUNDS = 4;

[[nodiscard]] double Dot(Vec2 _a, Vec2 _b) noexcept
{
  return _a.x * _b.x + _a.y * _b.y;
}

[[nodiscard]] Vec2 BodyVelocityAt(const StarSystem& _system, BodyId _body, double _timeSeconds)
{
  const double half = VELOCITY_INTERVAL_SECONDS * 0.5;
  return (_system.BodyPositionAt(_body, _timeSeconds + half) - _system.BodyPositionAt(_body, _timeSeconds - half)) *
         (1.0 / VELOCITY_INTERVAL_SECONDS);
}

/// Whether a contact seen like _report was at rest beside _settlement: it must then speed up before it brakes.
[[nodiscard]] bool SeenAtRest(const TrackReport& _report, const StarSystem& _system, BodyId _settlement)
{
  const Vec2 relative = _report.velocityMetersPerSecond - BodyVelocityAt(_system, _settlement, _report.lightLeft.InSeconds());
  return relative.Length() < AT_REST_METERS_PER_SECOND && _report.accelerationMetersPerSecondSquared.Length() == 0.0;
}

/// The least time a warship takes over _meters and stops: from rest, or from the best speed it could have.
[[nodiscard]] double LeastSecondsOver(double _meters, bool _fromRest) noexcept
{
  const double thrust = AccelerationMetersPerSecondSquared(WARSHIP_THRUST_CEILING_MILLI_G);
  return _fromRest ? 2.0 * std::sqrt(_meters / thrust) : std::sqrt(2.0 * _meters / thrust);
}

[[nodiscard]] Vec2 GroupVelocityAt(const StarSystem& _system, GroupId _group, double _timeSeconds)
{
  const double half = VELOCITY_INTERVAL_SECONDS * 0.5;
  return (_system.GroupCenterAt(_group, _timeSeconds + half) - _system.GroupCenterAt(_group, _timeSeconds - half)) *
         (1.0 / VELOCITY_INTERVAL_SECONDS);
}

/// The frame a braking contact is coming to rest in. A flight between groups comes to rest in
/// Arden's frame and one inside a group in the group's (ADR-004), and braking points straight
/// against the velocity in that frame, so it is the frame, of Arden's and each group's, in which
/// the velocity lies most nearly against the thrust.
[[nodiscard]] Vec2 RestFrameVelocity(const TrackReport& _report, const StarSystem& _system)
{
  const Vec2 against = _report.accelerationMetersPerSecondSquared * -1.0;
  const double time = _report.lightLeft.InSeconds();
  const auto alignment = [&](Vec2 _frame)
  {
    const Vec2 relative = _report.velocityMetersPerSecond - _frame;
    const double length = relative.Length() * against.Length();
    return length > 0.0 ? Dot(relative, against) / length : -1.0;
  };

  Vec2 best;
  double bestAlignment = alignment(best);
  for (std::size_t group = 0; group < _system.GroupCount(); ++group)
  {
    const Vec2 frame = GroupVelocityAt(_system, GroupId{static_cast<std::uint16_t>(group)}, time);
    const double candidate = alignment(frame);
    if (candidate > bestAlignment)
    {
      best = frame;
      bestAlignment = candidate;
    }
  }
  return best;
}

/// Whether _position is inside the reach of any sensor of _cover for a contact of _brightness.
[[nodiscard]] bool Covered(Vec2 _position, Brightness _brightness, double _timeSeconds, const StarSystem& _system,
                           std::span<const SensorCover> _cover)
{
  return std::ranges::any_of(_cover,
                             [&](const SensorCover& _sensor)
                             {
                               const double reach = ReachMeters(_sensor.reach, _brightness);
                               return reach > 0.0 && Distance(_system.BodyPositionAt(_sensor.body, _timeSeconds), _position) <= reach;
                             });
}

} // namespace

void TrackReading::Serialize(NeuronCore::SaveArchive& _archive)
{
  report.Serialize(_archive);
  received.Serialize(_archive);
}

const TrackReading& Track::Current() const
{
  const auto later = [](const TrackReading& _a, const TrackReading& _b)
  {
    if (_a.report.inView != _b.report.inView)
    {
      return _b.report.inView;
    }
    return _a.report.lightLeft < _b.report.lightLeft;
  };
  return *std::ranges::max_element(readings, later);
}

void Track::Serialize(NeuronCore::SaveArchive& _archive)
{
  _archive.Value(contact.index);

  // A reading is at least its report: two ids, a flag, a time, six coordinates, two flags of
  // brightness and braking, two strengths; and the time it was received.
  constexpr std::size_t READING_BYTES = 2 + 2 + 1 + 8 + 6 * 8 + 1 + 1 + 4 + 4 + 8;
  std::uint64_t count = readings.size();
  _archive.Count(count, READING_BYTES);
  if (_archive.IsReading())
  {
    if (!_archive.IsGood())
    {
      return;
    }
    readings.assign(static_cast<std::size_t>(count), TrackReading{});
  }
  for (TrackReading& reading : readings)
  {
    reading.Serialize(_archive);
  }
}

TrackAssessment AssessTrack(const TrackReport& _report, SimTime _at, const StarSystem& _system, std::span<const SensorCover> _cover)
{
  TrackAssessment assessment;
  assessment.lastSeen = _report.lightLeft;

  const double age = std::max(0.0, (_at - _report.lightLeft).InSeconds());
  const Vec2 position = _report.positionMeters;
  const Vec2 velocity = _report.velocityMetersPerSecond;
  const Vec2 acceleration = _report.accelerationMetersPerSecondSquared;

  if (_report.inView)
  {
    assessment.state = TrackState::Held;
    const double thrust = acceleration.Length();
    if (_report.braking && thrust > 0.0)
    {
      const Vec2 frame = RestFrameVelocity(_report, _system);
      const double toRest = (velocity - frame).Length() / thrust;
      assessment.stopMeters = position + velocity * toRest + acceleration * (0.5 * toRest * toRest);
      assessment.stopTime = _report.lightLeft + SimDuration::SecondsRoundedUp(toRest);
      if (age >= toRest)
      {
        assessment.positionMeters = *assessment.stopMeters + frame * (age - toRest);
        return assessment;
      }
    }
    assessment.positionMeters = position + velocity * age + acceleration * (0.5 * age * age);
    return assessment;
  }

  const double atSeconds = _at.InSeconds();
  const Vec2 line = position + velocity * age;
  if (Covered(line, Brightness::LowBurn, atSeconds, _system, _cover))
  {
    assessment.state = TrackState::OnRails;
    assessment.positionMeters = line;
    assessment.uncertaintyMeters = acceleration.Length() * static_cast<double>(SENSOR_SWEEP_SECONDS) * age;
    return assessment;
  }
  if (Covered(line, Brightness::HardBurn, atSeconds, _system, _cover))
  {
    assessment.state = TrackState::Bounded;
    assessment.positionMeters = line;
    assessment.uncertaintyMeters = 0.5 * AccelerationMetersPerSecondSquared(LOW_BURN_CEILING_MILLI_G) * age * age;
    return assessment;
  }
  assessment.state = TrackState::Lost;
  assessment.positionMeters = position;
  return assessment;
}

SimTime EarliestArrival(const TrackReport& _report, const StarSystem& _system, BodyId _settlement)
{
  const double seen = _report.lightLeft.InSeconds();
  const double distance = Distance(_report.positionMeters, _system.BodyPositionAt(_settlement, seen));
  return _report.lightLeft + SimDuration::SecondsRoundedUp(LeastSecondsOver(distance, SeenAtRest(_report, _system, _settlement)));
}

SimTime EarliestLanding(const TrackReport& _report, const StarSystem& _system, BodyId _settlement)
{
  const double seen = _report.lightLeft.InSeconds();
  const bool atRest = SeenAtRest(_report, _system, _settlement);
  double seconds = 0.0;
  for (int round = 0; round < LANDING_ROUNDS; ++round)
  {
    const Vec2 there = _system.BodyPositionAt(_settlement, seen + seconds);
    seconds = LeastSecondsOver(Distance(_report.positionMeters, there), atRest);
  }
  return std::min(EarliestArrival(_report, _system, _settlement), _report.lightLeft + SimDuration::SecondsRoundedUp(std::floor(seconds)));
}

bool MovingAway(const TrackReport& _report, const StarSystem& _system, BodyId _settlement)
{
  const double seen = _report.lightLeft.InSeconds();
  const Vec2 relative = _report.velocityMetersPerSecond - BodyVelocityAt(_system, _settlement, seen);
  const Vec2 toward = _system.BodyPositionAt(_settlement, seen) - _report.positionMeters;
  return relative.Length() >= AT_REST_METERS_PER_SECOND && Dot(relative, toward) < 0.0;
}

bool CourseLeadsInto(const TrackReport& _report, const StarSystem& _system, BodyId _settlement, SimTime _now)
{
  const GroupId group = _system.BodyAt(_settlement).group;
  const bool moon = _system.BodyAt(_settlement).orbit.has_value();
  if (_report.brightness == Brightness::Coasting)
  {
    return false;
  }
  const Vec2 velocity = _report.velocityMetersPerSecond;
  const Vec2 line = velocity.Length() >= AT_REST_METERS_PER_SECOND ? velocity : _report.accelerationMetersPerSecondSquared;
  const double length = line.Length();
  if (length == 0.0)
  {
    return false;
  }
  const Vec2 direction = line * (1.0 / length);
  const double toleranceMeters = COURSE_TOLERANCE_KILOMETERS * METERS_PER_KILOMETER;
  const SimDuration step = SimDuration::Hours(COURSE_STEP_HOURS);
  const SimTime last = _now + SimDuration::Days(COURSE_LOOKAHEAD_DAYS);
  for (SimTime at = _now; at <= last; at = at + step)
  {
    const Vec2 target = moon ? _system.BodyPositionAt(_settlement, at.InSeconds()) : _system.GroupCenterAt(group, at.InSeconds());
    const Vec2 offset = target - _report.positionMeters;
    const double along = Dot(offset, direction);
    if (along > 0.0 && (offset - direction * along).Length() <= toleranceMeters)
    {
      return true;
    }
  }
  return false;
}

bool IsAt(const TrackReport& _report, const StarSystem& _system, BodyId _settlement)
{
  return Distance(_report.positionMeters, _system.BodyPositionAt(_settlement, _report.lightLeft.InSeconds())) < AT_BODY_METERS;
}

TrackReport ReportAt(const TrackReport& _report, SimTime _now, const StarSystem& _system, BodyId _settlement,
                     std::span<const SensorCover> _cover)
{
  if (_now <= _report.lightLeft)
  {
    return _report;
  }
  const TrackAssessment assessment = AssessTrack(_report, _now, _system, _cover);
  const double age = (_now - _report.lightLeft).InSeconds();
  TrackReport projected = _report;
  projected.lightLeft = _now;
  projected.positionMeters = assessment.positionMeters;
  if (assessment.state == TrackState::Held)
  {
    // Its burn goes on as it was seen, until a braking contact comes to rest.
    const bool stopped = assessment.stopTime.has_value() && *assessment.stopTime <= _now;
    projected.velocityMetersPerSecond =
      stopped ? RestFrameVelocity(_report, _system) : _report.velocityMetersPerSecond + _report.accelerationMetersPerSecondSquared * age;
    if (stopped)
    {
      projected.accelerationMetersPerSecondSquared = Vec2{};
    }
    return projected;
  }

  // Out of view it may be anywhere in its corridor or circle: as near the settlement as that allows.
  const Vec2 toward = _system.BodyPositionAt(_settlement, _now.InSeconds()) - assessment.positionMeters;
  const double distance = toward.Length();
  if (distance > 0.0)
  {
    projected.positionMeters = assessment.positionMeters + toward * (std::min(distance, assessment.uncertaintyMeters) / distance);
  }
  return projected;
}

bool IsInbound(const Track& _track, SimTime _now, const StarSystem& _system, BodyId _settlement, std::span<const SensorCover> _cover)
{
  return !NotInboundBecause(_track, _now, _system, _settlement, _cover).has_value();
}

std::optional<SituationEnd> NotInboundBecause(const Track& _track, SimTime _now, const StarSystem& _system, BodyId _settlement,
                                              std::span<const SensorCover> _cover)
{
  const TrackReport& seen = _track.Current().report;
  const TrackAssessment assessment = AssessTrack(seen, _now, _system, _cover);
  if (assessment.state == TrackState::Lost)
  {
    return SituationEnd::Lost;
  }
  // The line of a contact at rest at its own base drifts within a day's reach of a settlement again and
  // again, for months after it landed: unseen for longer than any flight takes, it is not on its way.
  if (assessment.state != TrackState::Held && _now - seen.lightLeft > SimDuration::Days(INBOUND_UNSEEN_DAYS))
  {
    return SituationEnd::Lost;
  }
  // A bounded contact is judged where its last seen line has carried it, not at the nearest point of
  // its circle: the circle grows without end, and would in time bring a contact sitting at its own
  // base within a day of any settlement, and then to it (C-08).
  TrackReport report = ReportAt(seen, _now, _system, _settlement, _cover);
  if (assessment.state == TrackState::Bounded)
  {
    report.positionMeters = assessment.positionMeters;
  }
  if (IsAt(report, _system, _settlement))
  {
    return SituationEnd::Arrived;
  }
  // A dark contact is judged on the line it was last seen on, which may carry it past the settlement
  // while it brakes unseen: that it no longer threatens says only that it was lost from view.
  const SituationEnd notBound = assessment.state == TrackState::Held ? SituationEnd::TurnedAway : SituationEnd::Lost;
  if (MovingAway(report, _system, _settlement))
  {
    return notBound;
  }
  if (EarliestArrival(report, _system, _settlement) - _now < SimDuration::Hours(INBOUND_REACH_HOURS) ||
      CourseLeadsInto(report, _system, _settlement, _now))
  {
    return std::nullopt;
  }
  return notBound; // bound elsewhere, or no longer within reach
}

} // namespace CommonLogic
