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
  const double thrust = AccelerationMetersPerSecondSquared(WARSHIP_THRUST_CEILING_MILLI_G);
  const Vec2 relative = _report.velocityMetersPerSecond - BodyVelocityAt(_system, _settlement, seen);
  const bool atRest = relative.Length() < AT_REST_METERS_PER_SECOND && _report.accelerationMetersPerSecondSquared.Length() == 0.0;
  const double seconds = atRest ? 2.0 * std::sqrt(distance / thrust) : std::sqrt(2.0 * distance / thrust);
  return _report.lightLeft + SimDuration::SecondsRoundedUp(seconds);
}

} // namespace CommonLogic
