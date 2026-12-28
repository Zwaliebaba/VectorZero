#include "pch.h"

#include "World.h"

#include "RunRecorder.h"

#include "Arden.h"
#include "LightDelay.h"
#include "SaveArchive.h"
#include "Tuning.h"
#include "Units.h"

#include <algorithm>
#include <array>
#include <cmath>
#include <cstddef>
#include <cstdint>
#include <limits>
#include <numbers>
#include <optional>
#include <span>
#include <string>
#include <utility>
#include <variant>
#include <vector>

namespace GameLogic
{

using CommonLogic::Brightness;
using CommonLogic::DrivePhase;
using CommonLogic::ForceId;
using CommonLogic::PlaceId;
using CommonLogic::SimDuration;
using CommonLogic::SimTime;
using CommonLogic::Vec2;

namespace
{

// A body's or a group's velocity is the change of its position over this interval, centred on the
// moment asked for. Their motion round Arden is a circle of a period of years, so over a second it
// is a straight line.
constexpr double VELOCITY_INTERVAL_SECONDS = 1.0;

// The least each saved item takes on disk, so that a damaged count is refused before it allocates.
constexpr std::size_t FORCE_BYTES = 1 + 4 + 2 + 1 + 1 + 1 + 1 + 1 + 1 + 8 + 8 + 1 + 1 + 1;
constexpr std::size_t SENSOR_BYTES = 1 + 2 + 2 + 3 * 8 + 8 + 1;
constexpr std::size_t SIGHTING_BYTES = 2 + 1 + 1;
constexpr std::size_t PLACE_BYTES = 1 + 1 + 2 + 1 + 8 + 1 + CommonLogic::SITUATION_KIND_COUNT;
constexpr std::size_t SETTLEMENT_BYTES = 2 + 1 + 2 + 1 + 8 + 1 + 1 + 1 + 1;
constexpr std::size_t RAIDER_BYTES = 1;
constexpr std::size_t SHARE_BYTES = 4 + 8;
constexpr std::size_t HOSTILE_BYTES = 1 + 1;
constexpr std::size_t SEAT_BYTES = 2;
constexpr std::size_t MESSAGE_BYTES = 8 + 1 + 2 + 8 + 16 + 8 + 1;
constexpr std::size_t ORDER_BYTES = 8 + 1 + 2 + 2 + 8 + (1 + 2 + 4 + 1 + 8 + 1 + 4) + 2 + 4 + 1 + 4 + 2 + 4;

[[nodiscard]] Vec2 BodyVelocityAt(const CommonLogic::StarSystem& _system, CommonLogic::BodyId _body, double _timeSeconds)
{
  const double half = VELOCITY_INTERVAL_SECONDS * 0.5;
  return (_system.BodyPositionAt(_body, _timeSeconds + half) - _system.BodyPositionAt(_body, _timeSeconds - half)) *
         (1.0 / VELOCITY_INTERVAL_SECONDS);
}

[[nodiscard]] Vec2 GroupVelocityAt(const CommonLogic::StarSystem& _system, CommonLogic::GroupId _group, double _timeSeconds)
{
  const double half = VELOCITY_INTERVAL_SECONDS * 0.5;
  return (_system.GroupCenterAt(_group, _timeSeconds + half) - _system.GroupCenterAt(_group, _timeSeconds - half)) *
         (1.0 / VELOCITY_INTERVAL_SECONDS);
}

[[nodiscard]] bool Burning(DrivePhase _phase) noexcept
{
  return _phase == DrivePhase::Accelerating || _phase == DrivePhase::Braking;
}

// Before anything: a force that has been where it is since the run began was there first.
constexpr SimTime ALWAYS = SimTime::Milliseconds(std::numeric_limits<std::int64_t>::min());

// A force that withdraws, falls back or goes home burns all the way, as warships do (section 12).
constexpr CommonLogic::FlightProfile WITHDRAWAL_PROFILE{CommonLogic::MILLI_G_PER_G, std::nullopt};

template <typename T> void SerializeOptional(NeuronCore::SaveArchive& _archive, std::optional<T>& _value, auto&& _serializeValue)
{
  bool present = _value.has_value();
  _archive.Value(present);
  if (_archive.IsReading())
  {
    _value.reset();
    if (present && _archive.IsGood())
    {
      _value.emplace();
    }
  }
  if (_value.has_value())
  {
    _serializeValue(*_value);
  }
}

// A shadow's and a scout's presence byte: away on its stored timer alone, as every one was before
// D415, or on a trip, whose bytes follow its own (ADR-006, ADR-088).
constexpr std::uint8_t AWAY_ON_TIMER = 1;
constexpr std::uint8_t AWAY_ON_TRIP = 2;

/// SerializeOptional for a shadow's or a scout's state, whose presence byte is 2 when _trip goes with
/// it: then the trip follows it. On reading, _trip is set only by a byte of 2.
template <typename T>
void SerializeAway(NeuronCore::SaveArchive& _archive, std::optional<T>& _value, std::optional<CommonLogic::Trip>& _trip,
                   auto&& _serializeValue)
{
  const bool onTrip = _value.has_value() && _trip.has_value();
  auto present = static_cast<std::uint8_t>(onTrip ? AWAY_ON_TRIP : _value.has_value() ? AWAY_ON_TIMER : 0);
  _archive.Value(present);
  if (_archive.IsReading())
  {
    _value.reset();
    if (present > AWAY_ON_TRIP)
    {
      _archive.Fail();
    }
    if (present != 0 && _archive.IsGood())
    {
      _value.emplace();
    }
  }
  if (!_value.has_value())
  {
    return;
  }
  _serializeValue(*_value);
  if (present == AWAY_ON_TRIP)
  {
    // Written only with a trip; read into a new one.
    if (!_trip.has_value())
    {
      _trip.emplace();
    }
    _trip->Serialize(_archive);
  }
}

/// Reads or writes a count, and on reading sizes _items to it.
template <typename T>
[[nodiscard]] bool SerializeCount(NeuronCore::SaveArchive& _archive, std::vector<T>& _items, std::size_t _minimumBytesEach)
{
  std::uint64_t count = _items.size();
  _archive.Count(count, _minimumBytesEach);
  if (_archive.IsReading())
  {
    if (!_archive.IsGood())
    {
      return false;
    }
    _items.assign(static_cast<std::size_t>(count), T{});
  }
  return true;
}

/// A lone group's least size in a save: an empty name's 32-bit length, and its orbit's three doubles.
constexpr std::size_t LONE_GROUP_BYTES = 4 + 3 * 8; // format 12's; format 13 adds the parent's two bytes
// A lone group's parent in format 13: a group's index, or this for the star (D193, ADR-044).
constexpr std::uint16_t STAR_PARENT = 0xFFFF;
// The first universe format whose lone groups name what they orbit.
constexpr std::uint32_t MOONS_FORMAT = 13;

} // namespace

World::World()
  : World(CommonLogic::SystemKind::Arden)
{
}

World::World(CommonLogic::SystemKind _system)
  : m_systemKind(_system),
    m_system(CommonLogic::MakeSystem(_system))
{
}

ForceId World::AddForce(CommonLogic::EmpireId _empire, std::int32_t _strengthPoints, CommonLogic::BodyId _body)
{
  const ForceId force{static_cast<std::uint16_t>(m_forces.size())};
  Force added;
  added.empire = _empire;
  added.strengthPoints = _strengthPoints;
  added.body = _body;
  m_forces.push_back(added);
  return force;
}

std::optional<ForceId> World::AddForceInFlight(CommonLogic::EmpireId _empire, std::int32_t _strengthPoints, CommonLogic::BodyId _from,
                                               CommonLogic::BodyId _to, SimTime _departure, const CommonLogic::FlightProfile& _profile,
                                               SimTime _now, EventQueue& _queue)
{
  const std::optional<CommonLogic::Flight> flight = CommonLogic::PlanFlight(m_system, _from, _to, _departure, _profile);
  if (!flight.has_value())
  {
    return std::nullopt;
  }
  const ForceId force = AddForce(_empire, _strengthPoints, _from);
  m_forces[force.index].flight = flight;
  if (flight->arrival >= _now)
  {
    static_cast<void>(_queue.Schedule(_now, flight->arrival, EventKind::ForceArrives, force.index, flight->arrival.InMilliseconds()));
  }
  return force;
}

PlaceId World::AddRegion(CommonLogic::EmpireId _empire, CommonLogic::BodyId _body)
{
  const PlaceId place{static_cast<std::uint16_t>(m_places.size())};
  Place region;
  region.kind = PlaceKind::Region;
  region.empire = _empire;
  region.body = _body;
  region.view.SetCover(CoverOf(_empire));
  m_places.push_back(std::move(region));
  return place;
}

std::optional<CommonLogic::SeatId> World::AddSeat(CommonLogic::EmpireId _empire, CommonLogic::BodyId _body, std::optional<ForceId> _aboard,
                                                  SimTime _now)
{
  if (_aboard.has_value() && _aboard->index >= m_forces.size())
  {
    return std::nullopt;
  }
  const PlaceId place{static_cast<std::uint16_t>(m_places.size())};
  Place seat;
  seat.kind = PlaceKind::Seat;
  seat.empire = _empire;
  seat.body = _body;
  seat.aboard = _aboard;
  seat.view.SetCover(CoverOf(_empire)); // a seat knows its empire's sensors, as every region does
  for (std::size_t index = 0; index < m_forces.size(); ++index)
  {
    if (m_forces[index].empire == _empire)
    {
      seat.view.Receive(ForceReportOf(ForceId{static_cast<std::uint16_t>(index)}), _now, _now);
    }
  }
  m_places.push_back(std::move(seat));

  const CommonLogic::SeatId id{static_cast<std::uint16_t>(m_seats.size())};
  m_seats.push_back(place);
  return id;
}

std::optional<CommonLogic::SensorId> World::AddSensor(CommonLogic::EmpireId _empire, CommonLogic::BodyId _body, PlaceId _region,
                                                      const CommonLogic::SensorReach& _reach, SimTime _now, EventQueue& _queue)
{
  if (_region.index >= m_places.size() || m_places[_region.index].kind != PlaceKind::Region || m_places[_region.index].empire != _empire)
  {
    return std::nullopt;
  }

  const CommonLogic::SensorId sensor{static_cast<std::uint16_t>(m_sensors.size())};
  if (!_queue.Schedule(_now, _now, EventKind::SensorSweep, sensor.index, 0).has_value())
  {
    return std::nullopt;
  }
  m_sensors.push_back(Sensor{_empire, _body, _region, _reach, {}, std::nullopt});

  const std::vector<CommonLogic::SensorCover> cover = CoverOf(_empire);
  for (Place& place : m_places)
  {
    if (place.empire == _empire)
    {
      place.view.SetCover(cover);
    }
  }
  return sensor;
}

std::optional<PlaceId> World::AddCommand(ForceId _force)
{
  if (_force.index >= m_forces.size())
  {
    return std::nullopt;
  }
  const PlaceId place{static_cast<std::uint16_t>(m_places.size())};
  Place command;
  command.kind = PlaceKind::Command;
  command.empire = m_forces[_force.index].empire;
  command.body = m_forces[_force.index].body;
  command.aboard = _force;
  command.view.SetCover(CoverOf(command.empire));
  m_places.push_back(std::move(command));
  return place;
}

bool World::AssignPool(PlaceId _region, std::uint32_t _pool)
{
  if (_region.index >= m_places.size() || m_places[_region.index].kind != PlaceKind::Region)
  {
    return false;
  }
  std::vector<std::uint32_t>& pools = m_places[_region.index].pools;
  const auto place = std::ranges::lower_bound(pools, _pool);
  if (place == pools.end() || *place != _pool)
  {
    pools.insert(place, _pool);
  }
  return true;
}

CommonLogic::ForceReport World::ForceReportOf(ForceId _force) const
{
  const Force& force = m_forces.at(_force.index);
  CommonLogic::ForceReport report;
  report.force = _force;
  report.strengthPoints = force.strengthPoints;
  report.body = force.body;
  if (force.flight.has_value())
  {
    report.flight = CommonLogic::FlightPlan{force.flight->to, force.flight->departure, force.flight->profile};
  }
  report.trip = force.trip;
  return report;
}

std::vector<CommonLogic::SensorCover> World::CoverOf(CommonLogic::EmpireId _empire) const
{
  std::vector<CommonLogic::SensorCover> cover;
  for (const Sensor& sensor : m_sensors)
  {
    if (sensor.empire == _empire)
    {
      cover.push_back({sensor.body, sensor.reach});
    }
  }
  return cover;
}

ForceState World::ForceStateAt(ForceId _force, double _timeSeconds) const
{
  const Force& force = m_forces.at(_force.index);
  if (force.previousLeg.has_value() && force.flight.has_value() && _timeSeconds < force.flight->departure.InSeconds())
  {
    return LegStateAt(force.previousLeg->from, force.previousLeg, _timeSeconds);
  }
  return LegStateAt(force.body, force.flight, _timeSeconds);
}

ForceState World::LegStateAt(CommonLogic::BodyId _docked, const std::optional<CommonLogic::Flight>& _leg, double _timeSeconds) const
{
  ForceState state;

  const auto docked = [&](CommonLogic::BodyId _body, DrivePhase _phase)
  {
    state.positionMeters = m_system.BodyPositionAt(_body, _timeSeconds);
    state.velocityMetersPerSecond = BodyVelocityAt(m_system, _body, _timeSeconds);
    state.phase = _phase;
    return state;
  };
  if (!_leg.has_value())
  {
    return docked(_docked, DrivePhase::Docked);
  }

  const CommonLogic::Flight& flight = *_leg;
  const DrivePhase phase = flight.PhaseAt(_timeSeconds);
  if (phase == DrivePhase::Docked)
  {
    return docked(flight.from, DrivePhase::Docked);
  }
  if (phase == DrivePhase::Arrived || _timeSeconds >= flight.arrival.InSeconds())
  {
    return docked(flight.to, DrivePhase::Arrived);
  }

  const Vec2 line = flight.insideGroup ? flight.BurnLineMeters() : flight.endMeters - flight.startMeters;
  const double length = line.Length();
  const Vec2 direction = length > 0.0 ? line * (1.0 / length) : Vec2{};
  state.phase = phase;
  state.positionMeters = CommonLogic::FlightPositionAt(m_system, flight, _timeSeconds);
  state.velocityMetersPerSecond = direction * flight.SpeedMetersPerSecondAt(_timeSeconds);
  if (flight.insideGroup)
  {
    state.velocityMetersPerSecond = state.velocityMetersPerSecond + flight.frameVelocityMetersPerSecond +
                                    GroupVelocityAt(m_system, m_system.BodyAt(flight.from).group, _timeSeconds);
  }
  if (phase == DrivePhase::Accelerating)
  {
    state.accelerationMetersPerSecondSquared = direction * flight.accelerationMetersPerSecondSquared;
  }
  else if (phase == DrivePhase::Braking)
  {
    state.accelerationMetersPerSecondSquared = direction * -flight.accelerationMetersPerSecondSquared;
  }
  state.brightness = Burning(phase) ? CommonLogic::BrightnessOf(flight.profile.thrustMilliG) : Brightness::Coasting;
  return state;
}

Vec2 World::ForcePositionAt(ForceId _force, double _timeSeconds) const
{
  const Force& force = m_forces.at(_force.index);
  if (force.previousLeg.has_value() && force.flight.has_value() && _timeSeconds < force.flight->departure.InSeconds())
  {
    return CommonLogic::ForcePositionAt(m_system, force.previousLeg->from, force.previousLeg, _timeSeconds);
  }
  return CommonLogic::ForcePositionAt(m_system, force.body, force.flight, _timeSeconds);
}

Vec2 World::PlacePositionAt(PlaceId _place, double _timeSeconds) const
{
  const Place& place = m_places.at(_place.index);
  if (place.aboard.has_value())
  {
    return ForcePositionAt(*place.aboard, _timeSeconds);
  }
  return m_system.BodyPositionAt(place.body, _timeSeconds);
}

CommonLogic::TrackReport World::Observe(CommonLogic::SensorId _sensor, ForceId _force, SimTime _lightLeft, const ForceState& _state,
                                        NeuronCore::Random& _random)
{
  CommonLogic::TrackReport report;
  report.contact = _force;
  report.sensor = _sensor;
  report.inView = true;
  report.lightLeft = _lightLeft;
  report.positionMeters = _state.positionMeters;
  report.velocityMetersPerSecond = _state.velocityMetersPerSecond;
  report.accelerationMetersPerSecondSquared = _state.accelerationMetersPerSecondSquared;
  report.brightness = _state.brightness;
  report.braking = _state.phase == DrivePhase::Braking;

  if (_state.brightness != Brightness::Coasting)
  {
    Force& force = m_forces[_force.index];
    if (!force.strengthOffsetPoints.has_value())
    {
      force.strengthOffsetPoints = static_cast<std::int32_t>(_random.Below(3)) - 1;
    }
    const std::int32_t seen = force.strengthPoints + *force.strengthOffsetPoints;
    report.strengthLowPoints = std::max(seen - 1, 1);
    report.strengthHighPoints = std::max(seen + 1, 1);
  }
  return report;
}

void World::Sweep(CommonLogic::SensorId _sensor, SimTime _now, std::int32_t _delayScaleHundredths, EventQueue& _queue,
                  NeuronCore::Random& _random)
{
  if (_sensor.index >= m_sensors.size())
  {
    return;
  }

  const CommonLogic::EmpireId empire = m_sensors[_sensor.index].empire;
  const CommonLogic::BodyId body = m_sensors[_sensor.index].body;
  const PlaceId region = m_sensors[_sensor.index].region;
  const CommonLogic::SensorReach reach = m_sensors[_sensor.index].reach;
  const Vec2 sensorMeters = m_system.BodyPositionAt(body, _now.InSeconds());

  // A force docked at a body for as long as its light is on the way is where the body is, so the
  // light reaching the sensor now left every such force at one moment and place. One solve per body
  // per sweep serves them all, and gives the same bits as a solve for each, because it evaluates
  // the same positions at the same times. It notes the earliest time it evaluated, so that a force
  // that arrived while its light was on the way is still solved on its own. A docked force is also
  // dark, and where its body was when the light left, which is all it takes to pass over one that is
  // out of reach.
  struct BodySolve
  {
    CommonLogic::LightDeparture departure;
    double earliestSeconds = 0.0;
    Vec2 emittedMeters; // where the body was at the departure's moment, as rounded
  };
  struct ForceDeparture
  {
    CommonLogic::LightDeparture departure;
    const BodySolve* dockedAt = nullptr; // set when the force was docked there all the while
  };
  const double nowSeconds = _now.InSeconds();
  std::vector<std::optional<BodySolve>> byBody(m_system.BodyCount());
  const auto solveFor = [&](CommonLogic::BodyId _body) -> const BodySolve&
  {
    std::optional<BodySolve>& solve = byBody.at(_body.index);
    if (!solve.has_value())
    {
      double earliestSeconds = nowSeconds;
      const auto bodyAt = [this, _body, &earliestSeconds](double _timeSeconds)
      {
        earliestSeconds = std::min(earliestSeconds, _timeSeconds);
        return m_system.BodyPositionAt(_body, _timeSeconds);
      };
      const CommonLogic::LightDeparture departure = CommonLogic::RetardedPosition(sensorMeters, _now, bodyAt, _delayScaleHundredths);
      solve.emplace(BodySolve{departure, earliestSeconds, m_system.BodyPositionAt(_body, departure.emitted.InSeconds())});
    }
    return *solve;
  };
  const auto departureFrom = [&](ForceId _force)
  {
    const auto docked = [](const BodySolve& _solve) { return ForceDeparture{_solve.departure, &_solve}; };
    const Force& subject = m_forces[_force.index];
    if (!subject.flight.has_value())
    {
      return docked(solveFor(subject.body));
    }
    // Before it leaves, it has been at its start since its last leg arrived, if it flew one.
    const CommonLogic::Flight& flight = *subject.flight;
    if (nowSeconds < flight.departure.InSeconds())
    {
      const BodySolve& solve = solveFor(flight.from);
      if (!subject.previousLeg.has_value() || solve.earliestSeconds >= subject.previousLeg->arrival.InSeconds())
      {
        return docked(solve);
      }
    }
    else if (nowSeconds >= flight.arrival.InSeconds())
    {
      const BodySolve& solve = solveFor(flight.to);
      if (solve.earliestSeconds >= flight.arrival.InSeconds())
      {
        return docked(solve);
      }
    }
    return ForceDeparture{CommonLogic::RetardedPosition(
      sensorMeters, _now, [this, _force](double _timeSeconds) { return ForcePositionAt(_force, _timeSeconds); }, _delayScaleHundredths)};
  };
  // A pointed array sees farther along one line (section 12): within the cone it is pointed in.
  std::optional<Vec2> pointedAlong;
  if (const std::optional<Pointing>& pointing = m_sensors[_sensor.index].pointing; pointing.has_value() && _now < pointing->until)
  {
    const Vec2 line = m_system.GroupCenterAt(pointing->toward, nowSeconds) - sensorMeters;
    if (line.Length() > 0.0)
    {
      pointedAlong = line * (1.0 / line.Length());
    }
  }
  const double cosineOfCone = std::cos(CommonLogic::POINTED_ARRAY_HALF_ANGLE_DEGREES * std::numbers::pi / 180.0);
  const auto reachTowards = [&](CommonLogic::Brightness _brightness, Vec2 _at)
  {
    const double base = CommonLogic::ReachMeters(reach, _brightness);
    if (!pointedAlong.has_value())
    {
      return base;
    }
    const Vec2 offset = _at - sensorMeters;
    const double length = offset.Length();
    const bool within = length > 0.0 && (offset.x * pointedAlong->x + offset.y * pointedAlong->y) >= cosineOfCone * length;
    return within ? base * static_cast<double>(CommonLogic::POINTED_ARRAY_REACH_FACTOR) : base;
  };
  const double coastingReachMeters = CommonLogic::ReachMeters(reach, CommonLogic::Brightness::Coasting) *
                                     (pointedAlong.has_value() ? static_cast<double>(CommonLogic::POINTED_ARRAY_REACH_FACTOR) : 1.0);

  std::vector<Sighting> previous = std::move(m_sensors[_sensor.index].inView);
  std::vector<Sighting> inView;
  inView.reserve(previous.size());
  auto before = previous.begin();

  for (std::size_t index = 0; index < m_forces.size(); ++index)
  {
    const ForceId force{static_cast<std::uint16_t>(index)};
    if (m_forces[index].empire == empire)
    {
      continue;
    }
    while (before != previous.end() && before->force < force)
    {
      ++before;
    }
    const Sighting* seenBefore = before != previous.end() && before->force == force ? &*before : nullptr;

    // Where the light that reaches the sensor now left the force, and how the force was then.
    const auto [departure, dockedAt] = departureFrom(force);
    ForceState state;
    bool visible = false;
    if (dockedAt == nullptr || (coastingReachMeters > 0.0 && Distance(sensorMeters, dockedAt->emittedMeters) <= coastingReachMeters))
    {
      state = ForceStateAt(force, departure.emitted.InSeconds());
      const double reachMeters = reachTowards(state.brightness, state.positionMeters);
      visible = reachMeters > 0.0 && Distance(sensorMeters, state.positionMeters) <= reachMeters;
    }

    if (!visible)
    {
      if (seenBefore != nullptr)
      {
        CommonLogic::TrackReport gone = seenBefore->lastSeen;
        gone.inView = false;
        Send(gone, sensorMeters, std::nullopt, region, _now, _delayScaleHundredths, _queue);
      }
      continue;
    }

    const CommonLogic::TrackReport report = Observe(_sensor, force, departure.emitted, state, _random);
    const bool changed =
      seenBefore == nullptr || seenBefore->reportedBrightness != report.brightness || seenBefore->reportedBraking != report.braking;
    if (changed)
    {
      Send(report, sensorMeters, std::nullopt, region, _now, _delayScaleHundredths, _queue);
    }
    inView.push_back(Sighting{force, report, report.brightness, report.braking});
  }

  m_sensors[_sensor.index].inView = std::move(inView);
  static_cast<void>(
    _queue.Schedule(_now, _now + SimDuration::Seconds(CommonLogic::SENSOR_SWEEP_SECONDS), EventKind::SensorSweep, _sensor.index, 0));
}

void World::Send(const CommonLogic::MessagePayload& _payload, Vec2 _fromMeters, std::optional<PlaceId> _sender, PlaceId _recipient,
                 SimTime _now, std::int32_t _delayScaleHundredths, EventQueue& _queue)
{
  CommonLogic::Message message;
  message.id = m_nextMessageId++;
  message.sender = _sender;
  message.recipient = _recipient;
  message.emitted = _now;
  message.emittedMeters = _fromMeters;
  message.arrival = CommonLogic::ArrivalAtReceiver(
                      _fromMeters, _now, [this, _recipient](double _timeSeconds) { return PlacePositionAt(_recipient, _timeSeconds); },
                      _delayScaleHundredths)
                      .arrival;
  message.payload = _payload;

  if (_queue.Schedule(_now, message.arrival, EventKind::MessageDelivery, _recipient.index, static_cast<std::int64_t>(message.id))
        .has_value())
  {
    if (m_recorder != nullptr)
    {
      m_recorder->MessageSent(message, m_system);
    }
    m_messages.push_back(message);
  }
}

void World::Deliver(PlaceId _place, std::uint64_t _messageId, SimTime _now, std::int32_t _delayScaleHundredths, EventQueue& _queue)
{
  const auto found = std::ranges::lower_bound(m_messages, _messageId, {}, &CommonLogic::Message::id);
  if (found == m_messages.end() || found->id != _messageId || found->recipient != _place)
  {
    return;
  }
  // Moved out, because erasing it would leave a reference dangling.
  CommonLogic::Message message = std::move(*found);
  m_messages.erase(found);

  const Vec2 here = PlacePositionAt(_place, _now.InSeconds());
  Place& place = m_places[_place.index];

  if (const auto* order = std::get_if<CommonLogic::Order>(&message.payload))
  {
    // An order lands: it is acknowledged at once, and done when it has been carried out.
    if (order->seat.index >= m_seats.size())
    {
      return;
    }
    const auto carried = std::ranges::lower_bound(m_carrying, order->id, {}, &CommonLogic::Order::id);
    m_carrying.insert(carried, *order);
    Send(CommonLogic::Acknowledgement{order->id}, here, _place, m_seats[order->seat.index], _now, _delayScaleHundredths, _queue);
    static_cast<void>(_queue.Schedule(_now, _now, EventKind::OrderDone, _place.index, static_cast<std::int64_t>(order->id)));
    return;
  }

  // The first a region hears of a contact may show where it lit its drive (D418).
  const auto* first = std::get_if<CommonLogic::TrackReport>(&message.payload);
  const std::optional<CommonLogic::RaidSourceReport> source =
    first != nullptr && place.kind == PlaceKind::Region && place.view.Find(first->contact) == nullptr ? RaidSourceSeen(*first)
                                                                                                      : std::nullopt;
  place.view.Receive(message, _now);
  if (source.has_value())
  {
    Broadcast(_place, *source, _now, _delayScaleHundredths, _queue);
  }
  if (place.kind == PlaceKind::Seat && m_recorder != nullptr)
  {
    m_recorder->Believed(message, _now, m_system);
  }
  if (place.kind != PlaceKind::Region)
  {
    return;
  }

  // A region passes on at once what has a clock, or answers one: a settlement's news, a last
  // transmission, what a shadow saw (D51). A track change it passes on at once only to a seat it is
  // near; a far seat reads it in the day's summary (S4.10).
  const bool track = std::holds_alternative<CommonLogic::TrackReport>(message.payload);
  const bool urgent = std::holds_alternative<CommonLogic::LastTransmission>(message.payload) ||
                      std::holds_alternative<CommonLogic::SettlementReport>(message.payload) ||
                      std::holds_alternative<CommonLogic::Identification>(message.payload);
  if (!track && !urgent)
  {
    return;
  }
  const CommonLogic::EmpireId empire = place.empire;
  for (const PlaceId seat : m_seats)
  {
    if (m_places[seat.index].empire == empire && (urgent || !IsFar(_place, seat, _now, _delayScaleHundredths)))
    {
      Send(message.payload, here, _place, seat, _now, _delayScaleHundredths, _queue);
    }
  }
}

std::vector<CommonLogic::BodyId> World::LoneBodies() const
{
  // Valen's raids alone: the Ruler's Desk stays as it is (D86).
  std::vector<CommonLogic::BodyId> bodies;
  if (CommonLogic::IsValen(m_systemKind))
  {
    for (std::size_t body = CommonLogic::MakeSystem(m_systemKind).BodyCount(); body < m_system.BodyCount(); ++body)
    {
      bodies.push_back(CommonLogic::BodyId{static_cast<std::uint16_t>(body)});
    }
  }
  return bodies;
}

std::optional<CommonLogic::RaidSourceReport> World::RaidSourceAt(CommonLogic::BodyId _body, ForceId _contact, SimTime _lit) const
{
  const CommonLogic::BoundGroup& group = m_system.GroupAt(m_system.BodyAt(_body).group);
  if (!group.parent.has_value())
  {
    return std::nullopt;
  }
  return CommonLogic::RaidSourceReport{_body, _contact, _lit, *group.parent, group.orbit};
}

std::optional<CommonLogic::RaidSourceReport> World::RaidSourceSeen(const CommonLogic::TrackReport& _report) const
{
  if (!_report.inView || _report.braking || _report.brightness == CommonLogic::Brightness::Coasting)
  {
    return std::nullopt;
  }
  constexpr double WITHIN_METERS = CommonLogic::RAID_SOURCE_SEEN_WITHIN_KILOMETERS * CommonLogic::METERS_PER_KILOMETER;
  std::optional<CommonLogic::BodyId> nearest;
  double nearestMeters = WITHIN_METERS;
  for (const CommonLogic::BodyId body : LoneBodies())
  {
    const double meters = Distance(m_system.BodyPositionAt(body, _report.lightLeft.InSeconds()), _report.positionMeters);
    if (meters <= nearestMeters)
    {
      nearest = body;
      nearestMeters = meters;
    }
  }
  return nearest.has_value() ? RaidSourceAt(*nearest, _report.contact, _report.lightLeft) : std::nullopt;
}

void World::MendRaidSources(SimTime _now)
{
  const std::vector<CommonLogic::BodyId> bodies = LoneBodies();
  for (Place& place : m_places)
  {
    if (place.kind != PlaceKind::Seat)
    {
      continue;
    }
    for (const CommonLogic::Track& track : place.view.Tracks())
    {
      if (track.contact.index >= m_forces.size())
      {
        continue;
      }
      const Force& force = m_forces[track.contact.index];
      for (const CommonLogic::BodyId body : bodies)
      {
        const std::optional<CommonLogic::Flight>& left =
          force.previousLeg.has_value() && force.previousLeg->from == body ? force.previousLeg : force.flight;
        if (!left.has_value() || left->from != body || left->profile.burnEachEnd.has_value() || left->departure > _now)
        {
          continue;
        }
        if (const std::optional<CommonLogic::RaidSourceReport> source = RaidSourceAt(body, track.contact, left->departure))
        {
          CommonLogic::Message message;
          message.payload = *source;
          place.view.Receive(message, left->departure);
        }
      }
    }
  }
}

void World::Govern(PlaceId _region)
{
  const auto at = std::ranges::lower_bound(m_governed, _region.index, {}, &PlaceId::index);
  if (at == m_governed.end() || at->index != _region.index)
  {
    m_governed.insert(at, _region);
  }
}

bool World::IsFar(PlaceId _region, PlaceId _seatPlace, SimTime _now, std::int32_t _delayScaleHundredths) const
{
  if (std::ranges::binary_search(m_governed, _region.index, {}, &PlaceId::index))
  {
    return true;
  }
  const double nowSeconds = _now.InSeconds();
  const double meters = Distance(PlacePositionAt(_region, nowSeconds), PlacePositionAt(_seatPlace, nowSeconds));
  return CommonLogic::ScaledLightSeconds(meters, _delayScaleHundredths) > static_cast<double>(CommonLogic::SUMMARY_DELAY_SECONDS);
}

void World::Broadcast(PlaceId _region, const CommonLogic::MessagePayload& _payload, SimTime _now, std::int32_t _delayScaleHundredths,
                      EventQueue& _queue)
{
  const Place& region = m_places.at(_region.index);
  const Vec2 here = PlacePositionAt(_region, _now.InSeconds());
  for (const PlaceId seat : m_seats)
  {
    if (m_places[seat.index].empire == region.empire)
    {
      Send(_payload, here, _region, seat, _now, _delayScaleHundredths, _queue);
    }
  }
}

void World::SendSummary(PlaceId _region, SimTime _since, std::vector<CommonLogic::PoolReport> _pools, SimTime _now,
                        std::int32_t _delayScaleHundredths, EventQueue& _queue)
{
  const Place& region = m_places.at(_region.index);
  CommonLogic::Summary summary;
  summary.asOf = _now;
  summary.pools = std::move(_pools);
  for (const CommonLogic::Track& track : region.view.Tracks())
  {
    for (const CommonLogic::TrackReading& reading : track.readings)
    {
      if (reading.received > _since)
      {
        summary.tracks.push_back(reading.report);
      }
    }
  }
  // Every seat of the empire hears the region's stores once a day (the owner's decision of
  // 5 December 2026, D60). A seat the region is near has heard its tracks at once (D51), so only a
  // far seat is sent them again.
  CommonLogic::Summary storesOnly;
  storesOnly.asOf = summary.asOf;
  storesOnly.pools = summary.pools;
  const Vec2 here = PlacePositionAt(_region, _now.InSeconds());
  for (const PlaceId seat : m_seats)
  {
    if (m_places[seat.index].empire == region.empire)
    {
      Send(IsFar(_region, seat, _now, _delayScaleHundredths) ? summary : storesOnly, here, _region, seat, _now, _delayScaleHundredths,
           _queue);
    }
  }
}

std::optional<CommonLogic::OrderMoments> World::Draft(CommonLogic::SeatId _seat, const CommonLogic::OrderRequest& _request, SimTime _now,
                                                      std::int32_t _delayScaleHundredths) const
{
  if (_seat.index >= m_seats.size() || _request.recipient.index >= m_places.size())
  {
    return std::nullopt;
  }
  const PlaceId seatPlace = m_seats[_seat.index];
  const Place& seat = m_places[seatPlace.index];
  const Place& recipient = m_places[_request.recipient.index];
  if (recipient.kind == PlaceKind::Seat || recipient.empire != seat.empire ||
      (CommonLogic::IsForGovernors(_request.kind) && recipient.kind != PlaceKind::Region))
  {
    return std::nullopt;
  }
  // A plan is one a governor can take (SB.5), and a supply rule one too or one that lifts it (D260):
  // where its surplus goes, the governor checks.
  if ((_request.kind == CommonLogic::OrderKind::SetPlan && !CommonLogic::IsValidPlan(_request.plan)) ||
      (_request.kind == CommonLogic::OrderKind::SetSupplyRule && !CommonLogic::IsValidSupplyRule(_request.plan)) ||
      (_request.kind == CommonLogic::OrderKind::SetGuardOrders && !CommonLogic::IsValidGuardOrders(_request.guards)))
  {
    return std::nullopt;
  }
  // An operation goes to the commander of its force; a founding, to the governor who pays for it, and
  // a strike a base's ships fly together, to the governor of the base's region.
  if (_request.kind == CommonLogic::OrderKind::Operation &&
      recipient.kind !=
        (_request.operation.aim == CommonLogic::Aim::Found || _request.operation.FliesTogether() ? PlaceKind::Region : PlaceKind::Command))
  {
    return std::nullopt;
  }

  // The seat knows where it is itself, and where a body must be. A force it knows only from the last
  // report it heard, so the moments for one are estimates.
  CommonLogic::BodyId docked = recipient.body;
  std::optional<CommonLogic::Flight> believed;
  if (recipient.aboard.has_value())
  {
    const CommonLogic::ForceReading* reading = seat.view.FindForce(*recipient.aboard);
    if (reading == nullptr)
    {
      return std::nullopt;
    }
    docked = reading->report.body;
    if (const std::optional<CommonLogic::FlightPlan>& plan = reading->report.flight; plan.has_value())
    {
      believed = CommonLogic::PlanFlight(m_system, docked, plan->to, plan->departure, plan->profile);
      if (!believed.has_value())
      {
        return std::nullopt;
      }
    }
  }

  const auto seatAt = [this, seatPlace](double _timeSeconds) { return PlacePositionAt(seatPlace, _timeSeconds); };
  const auto recipientAt = [this, docked, &believed](double _timeSeconds)
  { return CommonLogic::ForcePositionAt(m_system, docked, believed, _timeSeconds); };

  CommonLogic::OrderMoments moments;
  moments.estimated = recipient.aboard.has_value();
  moments.lands = CommonLogic::ArrivalAtReceiver(seatAt(_now.InSeconds()), _now, recipientAt, _delayScaleHundredths).arrival;
  moments.acknowledged =
    CommonLogic::ArrivalAtReceiver(recipientAt(moments.lands.InSeconds()), moments.lands, seatAt, _delayScaleHundredths).arrival;
  moments.done = moments.lands + CommonLogic::CarryOutDuration(_request.kind);
  moments.resultKnown =
    CommonLogic::ArrivalAtReceiver(recipientAt(moments.done.InSeconds()), moments.done, seatAt, _delayScaleHundredths).arrival;
  moments.path =
    CommonLogic::OrderPath{seatAt(_now.InSeconds()), recipientAt(moments.lands.InSeconds()), seatAt(moments.acknowledged.InSeconds())};
  return moments;
}

std::optional<std::uint64_t> World::Submit(CommonLogic::SeatId _seat, const CommonLogic::OrderRequest& _request, SimTime _now,
                                           std::int32_t _delayScaleHundredths, EventQueue& _queue,
                                           std::vector<CommonLogic::Expectation> _expected)
{
  const std::optional<CommonLogic::OrderMoments> moments = Draft(_seat, _request, _now, _delayScaleHundredths);
  if (!moments.has_value())
  {
    return std::nullopt;
  }

  CommonLogic::Order order;
  order.id = m_nextOrderId++;
  order.kind = _request.kind;
  order.seat = _seat;
  order.recipient = _request.recipient;
  order.sent = _now;
  order.response = _request.response;
  order.odds = _request.odds;
  order.premise = _request.premise;
  order.operation = _request.operation;
  order.site = _request.site;
  order.convoy = _request.convoy;
  order.hold = _request.hold;
  order.pool = _request.pool;
  order.toward = _request.toward;
  order.outpost = _request.outpost;
  order.module = _request.module;
  order.outpostSite = _request.outpostSite;
  order.shipKind = _request.shipKind;
  order.ship = _request.ship;
  order.shipPlace = _request.shipPlace;
  order.errand = _request.errand;
  // A research order's item and an opportunity share their place on disk (ADR-031): each kind keeps
  // only its own, so what is saved reads back the same.
  const bool researchOrder =
    _request.kind == CommonLogic::OrderKind::StartResearch || _request.kind == CommonLogic::OrderKind::CancelResearch;
  order.opportunity = researchOrder ? 0 : _request.opportunity;
  order.research = researchOrder ? _request.research : CommonLogic::ResearchItem::SettlerShip;
  order.temperament = _request.kind == CommonLogic::OrderKind::SendShip ? _request.temperament : CommonLogic::Temperament::Steady;
  order.thrustMilliG = _request.kind == CommonLogic::OrderKind::SendShip && CommonLogic::IsSendThrust(_request.thrustMilliG)
                         ? _request.thrustMilliG
                         : CommonLogic::OWN_THRUST;
  order.pool = _request.kind == CommonLogic::OrderKind::SendShip ? 0 : order.pool; // its place on disk is the thrust's (D425)
  if (_request.kind == CommonLogic::OrderKind::SendShip)
  {
    order.opportunity = 0;
  }
  // A plan's fields take the places of fields it does not use (ADR-056): it keeps only its own.
  if (_request.kind == CommonLogic::OrderKind::SetPlan || _request.kind == CommonLogic::OrderKind::SetSupplyRule)
  {
    order.plan = _request.plan;
    order.opportunity = 0;
    order.toward = {};
    order.module = CommonLogic::ModuleKind::Command;
    order.outpostSite = CommonLogic::NO_SITE;
    order.shipPlace = 0;
  }
  // An answer to a request keeps only its request and its answer, in the places of the opportunity
  // and the convoy (ADR-059).
  if (_request.kind == CommonLogic::OrderKind::AnswerRequest)
  {
    order.request = _request.request;
    order.answer = _request.answer;
    order.opportunity = 0;
    order.convoy = 0;
  }
  // A cargo keeps its load, in the places of the pool and the convoy (ADR-060).
  if (_request.kind == CommonLogic::OrderKind::SendCargo)
  {
    order.cargoMaterialsTenths = _request.cargoMaterialsTenths;
    order.cargoPropellantTenths = _request.cargoPropellantTenths;
    order.pool = 0;
    order.convoy = 0;
  }
  // A guard rule keeps only its numbers, in the places of the pool and the ship's in a queue (D433).
  if (_request.kind == CommonLogic::OrderKind::SetGuardOrders)
  {
    order.guards = _request.guards;
    order.pool = 0;
    order.shipPlace = 0;
  }
  const PlaceId seatPlace = m_seats[_seat.index];
  m_places[seatPlace.index].view.Record(order, *moments, std::move(_expected));
  Send(order, PlacePositionAt(seatPlace, _now.InSeconds()), seatPlace, _request.recipient, _now, _delayScaleHundredths, _queue);
  return order.id;
}

std::optional<CommonLogic::Order> World::CarryOut(PlaceId _place, std::uint64_t _orderId, SimTime _now, std::int32_t _delayScaleHundredths,
                                                  EventQueue& _queue, std::span<const CommonLogic::PoolReport> _pools)
{
  const auto carried = std::ranges::lower_bound(m_carrying, _orderId, {}, &CommonLogic::Order::id);
  if (carried == m_carrying.end() || carried->id != _orderId || carried->recipient != _place)
  {
    return std::nullopt;
  }
  CommonLogic::Order order = *carried;
  m_carrying.erase(carried);
  if (order.kind != CommonLogic::OrderKind::AskForDetail)
  {
    return order;
  }

  // A governor reports the forces of its empire docked in its group, and its stores; a commander
  // reports its own force.
  const Place& place = m_places[_place.index];
  CommonLogic::DetailReport report;
  report.order = order.id;
  report.asOf = _now;
  report.pools.assign(_pools.begin(), _pools.end());
  if (place.aboard.has_value())
  {
    report.forces.push_back(ForceReportOf(*place.aboard));
  }
  else
  {
    const CommonLogic::GroupId group = m_system.BodyAt(place.body).group;
    for (std::size_t index = 0; index < m_forces.size(); ++index)
    {
      const ForceId force{static_cast<std::uint16_t>(index)};
      const Force& truth = m_forces[index];
      if (truth.empire != place.empire)
      {
        continue;
      }
      CommonLogic::BodyId at = truth.body;
      if (truth.flight.has_value())
      {
        const DrivePhase phase = ForceStateAt(force, _now.InSeconds()).phase;
        if (phase != DrivePhase::Docked && phase != DrivePhase::Arrived)
        {
          continue;
        }
        at = phase == DrivePhase::Docked ? truth.flight->from : truth.flight->to;
      }
      if (m_system.BodyAt(at).group == group)
      {
        report.forces.push_back(ForceReportOf(force));
      }
    }
  }

  Send(report, PlacePositionAt(_place, _now.InSeconds()), _place, m_seats.at(order.seat.index), _now, _delayScaleHundredths, _queue);
  return std::nullopt;
}

void World::ReportResult(PlaceId _place, const CommonLogic::Order& _order, bool _lapsed, SimTime _now, std::int32_t _delayScaleHundredths,
                         EventQueue& _queue, std::optional<CommonLogic::BuildRefusal> _refusal,
                         std::optional<CommonLogic::ShipRefusal> _shipRefusal, std::optional<CommonLogic::SendRefusal> _sendRefusal,
                         std::optional<CommonLogic::ResearchRefusal> _researchRefusal)
{
  if (_order.seat.index >= m_seats.size())
  {
    return;
  }
  Send(CommonLogic::OrderResult{_order.id, _lapsed, _refusal, _shipRefusal, _sendRefusal, _researchRefusal},
       PlacePositionAt(_place, _now.InSeconds()), _place, m_seats[_order.seat.index], _now, _delayScaleHundredths, _queue);
}

bool World::IsCarryingOut(PlaceId _place, std::uint64_t _orderId) const noexcept
{
  const auto carried = std::ranges::lower_bound(m_carrying, _orderId, {}, &CommonLogic::Order::id);
  return carried != m_carrying.end() && carried->id == _orderId && carried->recipient == _place;
}

bool World::IsOnItsWay(PlaceId _place, std::uint64_t _messageId) const noexcept
{
  const auto found = std::ranges::lower_bound(m_messages, _messageId, {}, &CommonLogic::Message::id);
  return found != m_messages.end() && found->id == _messageId && found->recipient == _place;
}

std::optional<SettlementId> World::AddSettlement(CommonLogic::EmpireId _empire, CommonLogic::BodyId _body, PlaceId _region,
                                                 CommonLogic::SettlementKind _kind, std::vector<Share> _shares)
{
  if (_body.index >= m_system.BodyCount() || _region.index >= m_places.size() || m_places[_region.index].kind != PlaceKind::Region ||
      m_places[_region.index].empire != _empire || SettlementAtBody(_body).has_value())
  {
    return std::nullopt;
  }
  const SettlementId settlement{static_cast<std::uint16_t>(m_settlements.size())};
  Settlement added;
  added.body = _body;
  added.empire = _empire;
  added.region = _region;
  added.kind = _kind;
  added.shares = std::move(_shares);
  m_settlements.push_back(std::move(added));
  return settlement;
}

void World::SetHostile(CommonLogic::EmpireId _a, CommonLogic::EmpireId _b)
{
  if (_a == _b)
  {
    return;
  }
  const std::pair pair{std::min(_a, _b), std::max(_a, _b)};
  const auto place = std::ranges::lower_bound(m_hostile, pair);
  if (place == m_hostile.end() || *place != pair)
  {
    m_hostile.insert(place, pair);
  }
}

bool World::AreHostile(CommonLogic::EmpireId _a, CommonLogic::EmpireId _b) const noexcept
{
  return std::ranges::binary_search(m_hostile, std::pair{std::min(_a, _b), std::max(_a, _b)});
}

void World::SetRaider(CommonLogic::EmpireId _empire)
{
  const auto place = std::ranges::lower_bound(m_raiders, _empire);
  if (place == m_raiders.end() || *place != _empire)
  {
    m_raiders.insert(place, _empire);
  }
}

bool World::IsRaider(CommonLogic::EmpireId _empire) const noexcept
{
  return std::ranges::binary_search(m_raiders, _empire);
}

bool World::SetDoctrine(PlaceId _region, const CommonLogic::Doctrine& _doctrine)
{
  if (_region.index >= m_places.size() || m_places[_region.index].kind != PlaceKind::Region)
  {
    return false;
  }
  m_places[_region.index].doctrine = _doctrine;
  return true;
}

std::vector<ForceId> World::ForcesAt(CommonLogic::BodyId _body, CommonLogic::EmpireId _empire, SimTime _time) const
{
  std::vector<ForceId> forces;
  for (std::size_t index = 0; index < m_forces.size(); ++index)
  {
    const ForceId force{static_cast<std::uint16_t>(index)};
    if (m_forces[index].empire == _empire && !m_forces[index].inside && DockedAt(force, _time) == _body)
    {
      forces.push_back(force);
    }
  }
  return forces;
}

std::vector<ForceId> World::HostilesAt(CommonLogic::BodyId _body, CommonLogic::EmpireId _empire, SimTime _time) const
{
  std::vector<ForceId> forces;
  for (std::size_t index = 0; index < m_forces.size(); ++index)
  {
    const ForceId force{static_cast<std::uint16_t>(index)};
    if (AreHostile(m_forces[index].empire, _empire) && !m_forces[index].inside && DockedAt(force, _time) == _body)
    {
      forces.push_back(force);
    }
  }
  return forces;
}

std::int32_t World::StrengthOf(std::span<const ForceId> _forces) const
{
  std::int32_t points = 0;
  for (const ForceId force : _forces)
  {
    points += std::max(0, m_forces.at(force.index).strengthPoints);
  }
  return points;
}

bool World::SetHome(ForceId _force, CommonLogic::BodyId _home)
{
  if (_force.index >= m_forces.size() || _home.index >= m_system.BodyCount())
  {
    return false;
  }
  m_forces[_force.index].home = _home;
  return true;
}

bool World::SetAcceptedOdds(PlaceId _region, CommonLogic::AcceptedOdds _odds)
{
  if (_region.index >= m_places.size() || m_places[_region.index].kind != PlaceKind::Region)
  {
    return false;
  }
  m_places[_region.index].odds = _odds;
  return true;
}

bool World::SetAcceptedOdds(ForceId _force, CommonLogic::AcceptedOdds _odds)
{
  if (_force.index >= m_forces.size())
  {
    return false;
  }
  m_forces[_force.index].odds = _odds;
  return true;
}

CommonLogic::BodyId World::AddLoneBody(std::string _name, const CommonLogic::Orbit& _orbit, std::optional<CommonLogic::GroupId> _parent)
{
  const CommonLogic::GroupId group = m_system.AddGroup(_name, _orbit, _parent);
  return m_system.AddBody(std::move(_name), group, {});
}

std::optional<SettlementId> World::SettlementAtBody(CommonLogic::BodyId _body) const noexcept
{
  const auto found = std::ranges::find(m_settlements, _body, &Settlement::body);
  if (found == m_settlements.end())
  {
    return std::nullopt;
  }
  return SettlementId{static_cast<std::uint16_t>(found - m_settlements.begin())};
}

std::optional<CommonLogic::BodyId> World::DockedAt(ForceId _force, SimTime _time) const
{
  const Force& force = m_forces.at(_force.index);
  if (force.strengthPoints <= 0 || (force.shadowing.has_value() && _time < force.shadowing->back) ||
      (force.scoutingUntil.has_value() && _time < *force.scoutingUntil))
  {
    return std::nullopt;
  }
  if (!force.flight.has_value() || _time < force.flight->departure)
  {
    return force.body;
  }
  if (_time >= force.flight->arrival)
  {
    return force.flight->to;
  }
  return std::nullopt;
}

SimTime World::DockedSince(ForceId _force, SimTime _time) const
{
  const Force& force = m_forces.at(_force.index);
  if (!force.flight.has_value())
  {
    return ALWAYS;
  }
  if (_time < force.flight->departure)
  {
    return force.previousLeg.has_value() ? force.previousLeg->arrival : ALWAYS;
  }
  return force.flight->arrival;
}

bool World::Dispatch(ForceId _force, CommonLogic::BodyId _to, const CommonLogic::FlightProfile& _profile, SimTime _now,
                     std::int32_t _delayScaleHundredths, EventQueue& _queue)
{
  if (_force.index >= m_forces.size())
  {
    return false;
  }
  // Only a docked force can be launched.
  const std::optional<CommonLogic::BodyId> at = DockedAt(_force, _now);
  if (!at.has_value() || !Launch(_force, _to, _profile, _now, _queue))
  {
    return false;
  }

  // A settlement tells its region when an enemy leaves it.
  const bool changed = UpdateSiege(*at, _now, _queue);
  const std::optional<SettlementId> settlement = SettlementAtBody(*at);
  if (settlement.has_value() && (changed || AreHostile(m_forces[_force.index].empire, m_settlements[settlement->index].empire)))
  {
    ReportFromSettlement(*at, false, {}, _now, _delayScaleHundredths, _queue);
  }
  return true;
}

void World::Announce(PlaceId _region, const CommonLogic::Identification& _identification, SimTime _now, std::int32_t _delayScaleHundredths,
                     EventQueue& _queue)
{
  if (_region.index >= m_places.size() || m_places[_region.index].kind != PlaceKind::Region)
  {
    return;
  }
  Send(_identification, PlacePositionAt(_region, _now.InSeconds()), std::nullopt, _region, _now, _delayScaleHundredths, _queue);
}

bool World::Launch(ForceId _force, CommonLogic::BodyId _to, const CommonLogic::FlightProfile& _profile, SimTime _now, EventQueue& _queue)
{
  if (_force.index >= m_forces.size() || _to.index >= m_system.BodyCount())
  {
    return false;
  }
  const std::optional<CommonLogic::BodyId> at = DockedAt(_force, _now);
  if (!at.has_value())
  {
    return false;
  }
  const std::optional<CommonLogic::Flight> flight = CommonLogic::PlanFlight(m_system, *at, _to, _now, _profile);
  if (!flight.has_value())
  {
    return false;
  }

  // A leg it has flown is kept for the light still on its way; one it has not yet begun is replaced.
  Force& force = m_forces[_force.index];
  if (force.flight.has_value() && _now >= force.flight->departure)
  {
    force.previousLeg = force.flight;
    force.body = *at;
  }
  force.flight = flight;
  force.inside = false;
  force.covering = false;
  static_cast<void>(_queue.Schedule(_now, flight->arrival, EventKind::ForceArrives, _force.index, flight->arrival.InMilliseconds()));
  return true;
}

void World::Arrive(ForceId _force, SimTime _arrival, SimTime _now, std::int32_t _delayScaleHundredths, EventQueue& _queue,
                   NeuronCore::Random& _random)
{
  if (_force.index >= m_forces.size())
  {
    return;
  }
  const Force& force = m_forces[_force.index];
  if (force.strengthPoints <= 0 || !force.flight.has_value() || force.flight->arrival != _arrival)
  {
    return;
  }
  Engage(force.flight->to, _force, _now, _delayScaleHundredths, _queue, _random);
}

std::int32_t World::CountedPoints(std::span<const ForceId> _forces) const
{
  std::int32_t counted = 0;
  for (const ForceId force : _forces)
  {
    const Force& truth = m_forces[force.index];
    if (truth.strengthPoints > 0)
    {
      counted += std::max(1, truth.strengthPoints + truth.strengthOffsetPoints.value_or(0));
    }
  }
  return counted;
}

CommonLogic::AcceptedOdds World::OddsOf(std::span<const ForceId> _forces, CommonLogic::BodyId _body) const
{
  if (_forces.empty())
  {
    return CommonLogic::DEFAULT_ACCEPTED_ODDS;
  }
  const CommonLogic::EmpireId empire = m_forces[_forces.front().index].empire;
  const CommonLogic::GroupId group = m_system.BodyAt(_body).group;
  CommonLogic::AcceptedOdds regional = CommonLogic::DEFAULT_ACCEPTED_ODDS;
  const auto region = std::ranges::find_if(
    m_places, [&](const Place& _place)
    { return _place.kind == PlaceKind::Region && _place.empire == empire && m_system.BodyAt(_place.body).group == group; });
  if (region != m_places.end())
  {
    regional = region->odds;
  }

  // The lower the value, the more cautious: no force of the side is made to fight at odds it refuses.
  CommonLogic::AcceptedOdds odds = CommonLogic::AcceptedOdds::Any;
  for (const ForceId force : _forces)
  {
    odds = std::min(odds, m_forces[force.index].odds.value_or(regional));
  }
  return odds;
}

std::optional<CommonLogic::BodyId> World::FallBackFrom(ForceId _force, CommonLogic::BodyId _body, bool _sameRegion, SimTime _now) const
{
  const Force& force = m_forces[_force.index];
  const std::optional<SettlementId> here = SettlementAtBody(_body);

  std::optional<CommonLogic::BodyId> to;
  if (force.home.has_value() && *force.home != _body)
  {
    to = force.home;
  }
  else
  {
    const double nowSeconds = _now.InSeconds();
    const Vec2 hereMeters = m_system.BodyPositionAt(_body, nowSeconds);
    double nearestMeters = 0.0;
    for (const Settlement& settlement : m_settlements)
    {
      const bool sameRegion = here.has_value() && settlement.region == m_settlements[here->index].region;
      if (settlement.empire != force.empire || settlement.body == _body || (_sameRegion && !sameRegion))
      {
        continue;
      }
      const double meters = Distance(hereMeters, m_system.BodyPositionAt(settlement.body, nowSeconds));
      if (!to.has_value() || meters < nearestMeters)
      {
        to = settlement.body;
        nearestMeters = meters;
      }
    }
  }
  return to;
}

void World::Withdraw(ForceId _force, CommonLogic::BodyId _body, bool _sameRegion, SimTime _now, EventQueue& _queue)
{
  const Force& force = m_forces[_force.index];
  if (force.strengthPoints <= 0)
  {
    return;
  }
  const std::optional<SettlementId> here = SettlementAtBody(_body);
  const std::optional<CommonLogic::BodyId> to = FallBackFrom(_force, _body, _sameRegion, _now);

  if (to.has_value() && Launch(_force, *to, WITHDRAWAL_PROFILE, _now, _queue))
  {
    return;
  }
  if (here.has_value() && m_settlements[here->index].empire == force.empire)
  {
    m_forces[_force.index].inside = true;
  }
}

void World::Engage(CommonLogic::BodyId _body, ForceId _newcomer, SimTime _now, std::int32_t _delayScaleHundredths, EventQueue& _queue,
                   NeuronCore::Random& _random)
{
  struct Side
  {
    CommonLogic::EmpireId empire;
    std::vector<ForceId> forces; // in the order of their ids
    SimTime since = ALWAYS;      // when its first force came
    std::int32_t points = 0;
  };
  const auto gather = [&]
  {
    std::vector<Side> sides;
    for (std::size_t index = 0; index < m_forces.size(); ++index)
    {
      const ForceId force{static_cast<std::uint16_t>(index)};
      if (m_forces[index].inside || DockedAt(force, _now) != _body)
      {
        continue;
      }
      auto side = std::ranges::find(sides, m_forces[index].empire, &Side::empire);
      if (side == sides.end())
      {
        side = sides.insert(sides.end(), Side{m_forces[index].empire, {}, DockedSince(force, _now), 0});
      }
      side->forces.push_back(force);
      side->since = std::min(side->since, DockedSince(force, _now));
      side->points += m_forces[index].strengthPoints;
    }
    std::ranges::sort(sides, {}, &Side::empire);
    return sides;
  };
  const auto withdrawAll = [&](const Side& _side, bool _sameRegion)
  {
    for (const ForceId force : _side.forces)
    {
      Withdraw(force, _body, _sameRegion, _now, _queue);
    }
  };
  const auto applyLosses = [&](const Side& _side, std::int32_t _left)
  {
    std::int32_t loss = _side.points - _left;
    for (const ForceId force : _side.forces)
    {
      const std::int32_t taken = std::min(loss, m_forces[force.index].strengthPoints);
      m_forces[force.index].strengthPoints -= taken;
      loss -= taken;
    }
  };

  const CommonLogic::EmpireId arriving = m_forces.at(_newcomer.index).empire;
  const std::optional<SettlementId> settlement = SettlementAtBody(_body);
  const auto owns = [&](const Side& _side) { return settlement.has_value() && m_settlements[settlement->index].empire == _side.empire; };
  // D136: the dug-in points a base's walls lose come off at once, and the Universe takes as many from
  // its Defences. A settlement with no base has no walls, and its dug-in point is never lost.
  const auto loseWalls = [&](std::int32_t _points)
  {
    Settlement& place = m_settlements[settlement->index];
    if (place.walled && _points > 0)
    {
      place.dugInPoints -= _points;
      m_wallLosses.push_back({*settlement, _points});
    }
  };

  // A side none of whose forces has anywhere to fall back to, and that is not at its own settlement,
  // is cornered: it accepts battle at any odds, and is destroyed if it loses the field.
  const auto cornered = [&](const Side& _side)
  {
    return !owns(_side) &&
           std::ranges::none_of(_side.forces, [&](ForceId _force) { return FallBackFrom(_force, _body, false, _now).has_value(); });
  };

  std::vector<CommonLogic::EmpireId> enemies;
  std::vector<ForceId> involved;                     // every force that met an enemy here
  bool guarded = false;                              // a force of the settlement's own stood outside its walls
  std::optional<CommonLogic::SettlementFight> fight; // the last its own met here, for its report
  for (const Side& side : gather())
  {
    if (AreHostile(arriving, side.empire))
    {
      enemies.push_back(side.empire);
    }
    guarded = guarded || owns(side);
  }
  bool fought = false;

  for (const CommonLogic::EmpireId enemy : enemies)
  {
    const std::vector<Side> sides = gather();
    const auto mine = std::ranges::find(sides, arriving, &Side::empire);
    const auto theirs = std::ranges::find(sides, enemy, &Side::empire);
    if (mine == sides.end())
    {
      break;
    }
    if (theirs == sides.end())
    {
      continue;
    }

    // The side there first holds the field on a tie; at one moment, the settlement's own, and then
    // the lower empire. A guard at its own settlement that was there first is dug in.
    const bool mineFirst =
      mine->since != theirs->since ? mine->since < theirs->since : owns(*mine) || (!owns(*theirs) && mine->empire < theirs->empire);
    const Side& first = mineFirst ? *mine : *theirs;
    const Side& second = mineFirst ? *theirs : *mine;
    involved.insert(involved.end(), first.forces.begin(), first.forces.end());
    involved.insert(involved.end(), second.forces.begin(), second.forces.end());

    // A guard covering the approach has come out to meet the enemy, and is not dug in.
    // The cover is spent in meeting it.
    const bool covering = std::ranges::any_of(first.forces, [&](ForceId _force) { return m_forces[_force.index].covering; });
    const bool dugIn = owns(first) && !covering;
    const std::int32_t dugInPoints = settlement.has_value() ? m_settlements[settlement->index].dugInPoints : CommonLogic::DUG_IN_POINTS;
    for (const ForceId force : first.forces)
    {
      m_forces[force.index].covering = false;
    }

    const auto met = [&](bool _fought, bool _firstHolds)
    {
      m_clashes.push_back({first.forces, second.forces, first.points, second.points, StrengthOf(first.forces), StrengthOf(second.forces),
                           CountedPoints(first.forces), CountedPoints(second.forces), _fought, _firstHolds});
      m_clashes.back().body = _body;
      if (!owns(first) && !owns(second))
      {
        return;
      }
      const Side& own = owns(first) ? first : second;
      const Side& raiders = owns(first) ? second : first;
      const Settlement& place = m_settlements[settlement->index];
      const bool walls = dugIn && place.walled;
      const std::int32_t raiderPoints = _fought ? raiders.points : CountedPoints(raiders.forces);
      fight = CommonLogic::SettlementFight{.at = _now,
                                           .guardPoints = own.points,
                                           .guardLeft = StrengthOf(own.forces),
                                           .wallPoints = walls ? dugInPoints : 0,
                                           .wallsLeft = walls ? place.dugInPoints : 0,
                                           .raiderPoints = raiderPoints,
                                           .raidersLeft = _fought ? StrengthOf(raiders.forces) : raiderPoints,
                                           .fought = _fought,
                                           .held = _firstHolds == owns(first)};
    };

    // D434: raiders at a base of theirs who are not its newcomers did not see a strike that ran dark
    // coming, and are caught cold by it as it lands.
    const std::optional<CommonLogic::Flight>& landed = m_forces[_newcomer.index].flight;
    const bool caughtCold = !settlement.has_value() && IsRaider(first.empire) && second.empire == arriving && landed.has_value() &&
                            landed->arrival == _now && landed->coastSeconds > 0.0;
    const std::int32_t surprisePoints = caughtCold ? CommonLogic::CAUGHT_COLD_POINTS : 0;

    // The newcomer decides first whether to fight what it finds; then the side that was there.
    const std::int32_t firstCounted = CommonLogic::EffectivePoints(CountedPoints(first.forces), dugIn, dugInPoints);
    if (!cornered(second) && !CommonLogic::Accepts(OddsOf(second.forces, _body), second.points + surprisePoints, firstCounted))
    {
      met(false, true);
      withdrawAll(second, false);
      continue;
    }
    if (!cornered(first) &&
        !CommonLogic::Accepts(OddsOf(first.forces, _body), CommonLogic::EffectivePoints(first.points, dugIn, dugInPoints),
                              CountedPoints(second.forces)))
    {
      met(false, false);
      if (!owns(first) || covering)
      {
        withdrawAll(first, false);
      }
      else if (m_guardRule == CommonLogic::GuardRule::InsideTheWalls)
      {
        for (const ForceId force : first.forces)
        {
          m_forces[force.index].inside = true;
        }
      }
      else
      {
        withdrawAll(first, true);
      }
      continue;
    }

    fought = true;
    const std::int32_t die = CommonLogic::ThrowDie(_random);
    const bool walled = dugIn && settlement.has_value() && m_settlements[settlement->index].walled;
    const CommonLogic::FightResult result =
      CommonLogic::Fight({.points = first.points, .dugIn = dugIn, .thereFirst = true, .dugInPoints = dugInPoints, .walled = walled},
                         {.points = second.points, .dugInPoints = 0, .surprisePoints = surprisePoints}, die);
    applyLosses(first, result.firstLeft);
    applyLosses(second, result.secondLeft);
    if (dugIn)
    {
      // D136: a guard's losses fall on its ships first, and what they cannot take on its walls.
      loseWalls(std::clamp(result.firstLoss - first.points, 0, dugInPoints));
    }
    const Side& loser = result.firstHolds ? second : first;
    const bool destroyed = cornered(loser);
    if (destroyed)
    {
      for (const ForceId force : loser.forces)
      {
        m_forces[force.index].strengthPoints = 0;
      }
    }
    else
    {
      withdrawAll(loser, false);
    }
    met(true, result.firstHolds);
    if (destroyed)
    {
      TakeCargo(loser.forces, result.firstHolds ? first.forces : second.forces, m_clashes.back());
    }
  }

  // D135: a base's walls defend it alone when no guard of its own stood outside them, dug in and
  // there first, counting their dug-in points. The raider decides first, at its odds; each point the
  // walls lose in a fight costs the base a level of Defences (D136), and walls the raider has beaten
  // stay breached while the siege lasts.
  if (settlement.has_value() && !guarded)
  {
    const Settlement& place = m_settlements[settlement->index];
    const std::int32_t wallPoints = place.dugInPoints;
    const std::vector<Side> sides = gather();
    const auto raider = std::ranges::find(sides, arriving, &Side::empire);
    if (place.walled && wallPoints > 0 && !place.siegeSince.has_value() && AreHostile(arriving, place.empire) && raider != sides.end())
    {
      involved.insert(involved.end(), raider->forces.begin(), raider->forces.end());
      CommonLogic::SettlementFight stand{.at = _now, .wallPoints = wallPoints, .wallsLeft = wallPoints};
      if (!CommonLogic::Accepts(OddsOf(raider->forces, _body), raider->points, wallPoints))
      {
        stand.raiderPoints = CountedPoints(raider->forces);
        stand.raidersLeft = stand.raiderPoints;
        stand.held = true;
        withdrawAll(*raider, false);
      }
      else
      {
        fought = true;
        const std::int32_t die = CommonLogic::ThrowDie(_random);
        const CommonLogic::FightResult result = CommonLogic::Fight({wallPoints, false, true, 0}, {raider->points, false, false}, die);
        applyLosses(*raider, result.secondLeft);
        loseWalls(wallPoints - result.firstLeft);
        stand.wallsLeft = result.firstLeft;
        stand.raiderPoints = raider->points;
        stand.raidersLeft = result.secondLeft;
        stand.fought = true;
        stand.held = result.firstHolds;
        if (result.firstHolds)
        {
          withdrawAll(*raider, false);
        }
      }
      fight = stand;
    }
  }

  m_engaged.insert(m_engaged.end(), involved.begin(), involved.end());
  const bool changed = UpdateSiege(_body, _now, _queue);
  const std::optional<SettlementId> here = SettlementAtBody(_body);
  if (here.has_value() && (changed || !involved.empty() || AreHostile(arriving, m_settlements[here->index].empire)))
  {
    std::ranges::sort(involved);
    ReportFromSettlement(_body, fought, involved, _now, _delayScaleHundredths, _queue, fight);
  }
}

bool World::UpdateSiege(CommonLogic::BodyId _body, SimTime _now, EventQueue& _queue)
{
  const std::optional<SettlementId> found = SettlementAtBody(_body);
  if (!found.has_value())
  {
    return false;
  }
  Settlement& settlement = m_settlements[found->index];

  bool attackers = false;
  bool defenders = false;
  for (std::size_t index = 0; index < m_forces.size(); ++index)
  {
    const Force& force = m_forces[index];
    if (force.inside || DockedAt(ForceId{static_cast<std::uint16_t>(index)}, _now) != _body)
    {
      continue;
    }
    attackers = attackers || AreHostile(force.empire, settlement.empire);
    defenders = defenders || force.empire == settlement.empire;
  }

  if (attackers && !defenders)
  {
    if (settlement.siegeSince.has_value())
    {
      return false;
    }
    settlement.siegeSince = _now;
    static_cast<void>(
      _queue.Schedule(_now, _now + CommonLogic::SiegeClock(settlement.kind), EventKind::SiegeFalls, found->index, _now.InMilliseconds()));
    return true;
  }

  // Relief drove the attacker off, or the attacker left: the clock restarts, and with no attacker
  // left, those inside come out.
  const bool changed = settlement.siegeSince.has_value();
  settlement.siegeSince.reset();
  if (attackers)
  {
    return changed;
  }
  for (std::size_t index = 0; index < m_forces.size(); ++index)
  {
    Force& force = m_forces[index];
    if (force.inside && force.empire == settlement.empire && DockedAt(ForceId{static_cast<std::uint16_t>(index)}, _now) == _body)
    {
      force.inside = false;
    }
  }
  return changed;
}

void World::ReportFromSettlement(CommonLogic::BodyId _body, bool _fought, std::span<const ForceId> _involved, SimTime _now,
                                 std::int32_t _delayScaleHundredths, EventQueue& _queue,
                                 const std::optional<CommonLogic::SettlementFight>& _fight)
{
  const std::optional<SettlementId> found = SettlementAtBody(_body);
  if (!found.has_value())
  {
    return;
  }
  const Settlement& settlement = m_settlements[found->index];
  CommonLogic::SettlementReport report;
  report.settlement = _body;
  report.at = _now;
  report.siegeSince = settlement.siegeSince;
  report.fought = _fought;
  report.fight = _fight;
  for (std::size_t index = 0; index < m_forces.size(); ++index)
  {
    const ForceId force{static_cast<std::uint16_t>(index)};
    const Force& truth = m_forces[index];
    const bool here = DockedAt(force, _now) == _body;
    if (truth.empire == settlement.empire)
    {
      if (here || std::ranges::binary_search(_involved, force))
      {
        report.forces.push_back(ForceReportOf(force));
      }
    }
    else if (here && !truth.inside)
    {
      report.contacts.push_back(force);
    }
  }
  report.contactPoints = CountedPoints(report.contacts);
  Send(report, m_system.BodyPositionAt(_body, _now.InSeconds()), std::nullopt, settlement.region, _now, _delayScaleHundredths, _queue);
}

bool World::IsSiegeRunning(SettlementId _settlement, SimTime _since) const noexcept
{
  return _settlement.index < m_settlements.size() && m_settlements[_settlement.index].siegeSince == _since;
}

std::vector<ForceId> World::AttackersOf(SettlementId _settlement, SimTime _now) const
{
  const Settlement& settlement = m_settlements.at(_settlement.index);
  std::vector<ForceId> attackers;
  for (std::size_t index = 0; index < m_forces.size(); ++index)
  {
    const ForceId force{static_cast<std::uint16_t>(index)};
    if (!m_forces[index].inside && AreHostile(m_forces[index].empire, settlement.empire) && DockedAt(force, _now) == settlement.body)
    {
      attackers.push_back(force);
    }
  }
  return attackers;
}

SimTime World::Sack(SettlementId _settlement, const Plunder& _plunder, SimTime _now, std::int32_t _delayScaleHundredths, EventQueue& _queue)
{
  const std::vector<ForceId> attackers = AttackersOf(_settlement, _now);
  Settlement& settlement = m_settlements.at(_settlement.index);
  const CommonLogic::BodyId body = settlement.body;

  // The garrison inside is lost with the settlement, or when a home is plundered.
  std::int32_t garrisonLostPoints = 0;
  for (std::size_t index = 0; index < m_forces.size(); ++index)
  {
    Force& force = m_forces[index];
    if (force.inside && force.empire == settlement.empire && DockedAt(ForceId{static_cast<std::uint16_t>(index)}, _now) == body)
    {
      garrisonLostPoints += force.strengthPoints;
      force.strengthPoints = 0;
      force.inside = false;
    }
  }

  // The raiders load what they took, all of it aboard the first of them.
  if (!attackers.empty())
  {
    Force& carrier = m_forces[attackers.front().index];
    carrier.cargoMaterialsTenths += _plunder.materialsTenths;
    carrier.cargoPropellantTenths += _plunder.propellantTenths;
  }

  const SimTime resumes = _now + SimDuration::Days(CommonLogic::SACK_OUTPUT_STOP_DAYS);
  settlement.outputStoppedUntil = resumes;
  static_cast<void>(_queue.Schedule(_now, resumes, EventKind::OutputResumes, _settlement.index, resumes.InMilliseconds()));

  CommonLogic::LastTransmission transmission;
  transmission.settlement = body;
  transmission.fell = _now;
  transmission.attackerPoints = CountedPoints(attackers);
  transmission.materialsTakenTenths = _plunder.materialsTenths;
  transmission.propellantTakenTenths = _plunder.propellantTenths;
  transmission.garrisonLostPoints = garrisonLostPoints;
  transmission.plundered = settlement.kind == CommonLogic::SettlementKind::Home;
  Send(transmission, m_system.BodyPositionAt(body, _now.InSeconds()), std::nullopt, settlement.region, _now, _delayScaleHundredths, _queue);

  // A home cannot fall: its clock restarts with the raiders still there. Anywhere else they go, and
  // from a base's home too, once, with what they took (D167): the overhaul's bases alone, as D135's
  // walls are, so Arden's homes keep their siege.
  settlement.siegeSince.reset();
  if (settlement.kind != CommonLogic::SettlementKind::Home || settlement.walled)
  {
    for (const ForceId attacker : attackers)
    {
      Withdraw(attacker, body, false, _now, _queue);
    }
  }
  static_cast<void>(UpdateSiege(body, _now, _queue));
  ReportFromSettlement(body, false, {}, _now, _delayScaleHundredths, _queue);
  return resumes;
}

void World::SetStandingTo(SettlementId _settlement, bool _standingTo)
{
  m_settlements.at(_settlement.index).standingTo = _standingTo;
}

void World::SetCovering(CommonLogic::BodyId _body, CommonLogic::EmpireId _empire, bool _covering, SimTime _now)
{
  for (const ForceId force : ForcesAt(_body, _empire, _now))
  {
    m_forces[force.index].covering = _covering;
  }
}

std::optional<CommonLogic::SensorId> World::SensorAt(CommonLogic::BodyId _body, PlaceId _region) const noexcept
{
  for (std::size_t index = 0; index < m_sensors.size(); ++index)
  {
    if (m_sensors[index].body == _body && m_sensors[index].region == _region)
    {
      return CommonLogic::SensorId{static_cast<std::uint16_t>(index)};
    }
  }
  return std::nullopt;
}

void World::Tell(std::optional<PlaceId> _sender, Vec2 _fromMeters, CommonLogic::SeatId _seat, const CommonLogic::MessagePayload& _payload,
                 SimTime _now, std::int32_t _delayScaleHundredths, EventQueue& _queue)
{
  if (_seat.index < m_seats.size())
  {
    Send(_payload, _fromMeters, _sender, m_seats[_seat.index], _now, _delayScaleHundredths, _queue);
  }
}

void World::SetOperationOdds(ForceId _force, std::optional<CommonLogic::AcceptedOdds> _odds)
{
  m_forces.at(_force.index).odds = _odds;
}

bool World::SendScout(ForceId _force, const CommonLogic::Trip& _trip, SimTime _now, std::int32_t _delayScaleHundredths, EventQueue& _queue)
{
  if (_force.index >= m_forces.size())
  {
    return false;
  }
  const std::optional<CommonLogic::BodyId> at = DockedAt(_force, _now);
  if (!at.has_value() || _trip.home != *at)
  {
    return false;
  }

  // It leaves from where it is docked, which is where it comes back to; the flight it arrived on,
  // if any, stays as it was, so that it is docked there again once it is back.
  Force& force = m_forces[_force.index];
  force.scoutingUntil = _trip.lands;
  force.trip = _trip;
  force.inside = false;
  force.covering = false;

  // A settlement tells its region when an enemy leaves it, as for any departure.
  const bool changed = UpdateSiege(*at, _now, _queue);
  const std::optional<SettlementId> settlement = SettlementAtBody(*at);
  if (settlement.has_value() && (changed || AreHostile(force.empire, m_settlements[settlement->index].empire)))
  {
    ReportFromSettlement(*at, false, {}, _now, _delayScaleHundredths, _queue);
  }
  return true;
}

void World::ScoutReturns(ForceId _force, SimTime _now, std::int32_t _delayScaleHundredths, EventQueue& _queue, NeuronCore::Random& _random)
{
  if (_force.index >= m_forces.size() || !m_forces[_force.index].scoutingUntil.has_value())
  {
    return;
  }
  Force& force = m_forces[_force.index];
  force.scoutingUntil.reset();
  force.trip.reset();
  const std::optional<CommonLogic::BodyId> at = DockedAt(_force, _now);
  if (at.has_value() && !HostilesAt(*at, force.empire, _now).empty())
  {
    Engage(*at, _force, _now, _delayScaleHundredths, _queue, _random);
  }
}

std::vector<CommonLogic::Identification> World::LookAt(CommonLogic::BodyId _body, CommonLogic::EmpireId _empire, SimTime _now) const
{
  std::vector<CommonLogic::Identification> seen;
  for (std::size_t index = 0; index < m_forces.size(); ++index)
  {
    const ForceId force{static_cast<std::uint16_t>(index)};
    if (m_forces[index].empire != _empire && DockedAt(force, _now) == _body)
    {
      seen.push_back({force, m_forces[index].empire, m_forces[index].strengthPoints, _now});
    }
  }
  return seen;
}

void World::SetYard(SettlementId _settlement, bool _yard)
{
  m_settlements.at(_settlement.index).yard = _yard;
}

void World::SetShares(SettlementId _settlement, std::vector<Share> _shares)
{
  m_settlements.at(_settlement.index).shares = std::move(_shares);
}

void World::SetDugInPoints(SettlementId _settlement, std::int32_t _points)
{
  m_settlements.at(_settlement.index).dugInPoints = _points;
  m_settlements[_settlement.index].walled = true;
}

ForceId World::BuildStrength(CommonLogic::BodyId _body, CommonLogic::EmpireId _empire, SimTime _now)
{
  const std::vector<ForceId> there = ForcesAt(_body, _empire, _now);
  if (!there.empty())
  {
    m_forces[there.front().index].strengthPoints += CommonLogic::BUILD_STRENGTH_POINTS;
    return there.front();
  }
  const ForceId built = AddForce(_empire, CommonLogic::BUILD_STRENGTH_POINTS, _body);
  static_cast<void>(AddCommand(built));
  return built;
}

void World::Point(CommonLogic::SensorId _sensor, CommonLogic::GroupId _group, SimTime _until)
{
  m_sensors.at(_sensor.index).pointing = Pointing{_group, _until};
}

std::optional<ForceId> World::SendShadow(CommonLogic::BodyId _body, CommonLogic::EmpireId _empire, ForceId _contact, PlaceId _region,
                                         SimTime _now, std::int32_t _delayScaleHundredths, EventQueue& _queue)
{
  const std::vector<ForceId> guard = ForcesAt(_body, _empire, _now);
  if (guard.empty() || _contact.index >= m_forces.size())
  {
    return std::nullopt;
  }

  // The first a 1 g flight from the body reaches where the contact truly is, minute by minute.
  const double thrust = CommonLogic::AccelerationMetersPerSecondSquared(CommonLogic::MILLI_G_PER_G);
  const SimDuration minute = SimDuration::Seconds(60);
  const SimTime giveUp = _now + SimDuration::Hours(CommonLogic::SHADOW_SEARCH_HOURS);
  std::optional<SimTime> meets;
  for (SimTime at = _now + minute; at <= giveUp; at = at + minute)
  {
    const double flown = (at - _now).InSeconds();
    const double gap = Distance(ForcePositionAt(_contact, at.InSeconds()), m_system.BodyPositionAt(_body, at.InSeconds()));
    if (0.5 * thrust * flown * flown >= gap)
    {
      meets = at;
      break;
    }
  }
  // Its trip passes where the contact truly is at the meeting, or, unmet, where it is at the search's
  // end, as far towards it as 1 g takes it (D415). It is back when the trip lands.
  const SimTime passes = meets.value_or(giveUp);
  const std::optional<CommonLogic::Trip> trip =
    CommonLogic::PlanTrip(m_system, CommonLogic::TripKind::Shadow, _contact.index, _body, _now, passes,
                          ForcePositionAt(_contact, passes.InSeconds()), CommonLogic::MILLI_G_PER_G);
  if (!trip.has_value())
  {
    return std::nullopt;
  }
  const SimTime back = trip->lands;

  // A point splits off the first force of the guard; a force of a single point goes itself.
  const ForceId of = guard.front();
  ForceId shadow = of;
  if (m_forces[of.index].strengthPoints > CommonLogic::SHADOW_POINTS)
  {
    m_forces[of.index].strengthPoints -= CommonLogic::SHADOW_POINTS;
    shadow = AddForce(_empire, CommonLogic::SHADOW_POINTS, _body);
  }
  m_forces[shadow.index].shadowing = Force::Shadowing{of, _contact, _region, back};
  m_forces[shadow.index].trip = trip;
  if (meets.has_value())
  {
    static_cast<void>(_queue.Schedule(_now, *meets, EventKind::ShadowMeets, shadow.index, meets->InMilliseconds()));
  }
  static_cast<void>(_queue.Schedule(_now, back, EventKind::ShadowReturns, shadow.index, back.InMilliseconds()));

  // The settlement tells its region the shadow has left, and its course: the seat cannot work out where
  // the contact truly was (D415).
  const std::array<ForceId, 2> involved = {std::ranges::min(of, shadow, {}, &ForceId::index),
                                           std::ranges::max(of, shadow, {}, &ForceId::index)};
  ReportFromSettlement(_body, false, involved, _now, _delayScaleHundredths, _queue);
  return shadow;
}

void World::ShadowMeets(ForceId _shadow, SimTime _now, std::int32_t _delayScaleHundredths, EventQueue& _queue)
{
  if (_shadow.index >= m_forces.size())
  {
    return;
  }
  const std::optional<Force::Shadowing>& trip = m_forces[_shadow.index].shadowing;
  if (!trip.has_value())
  {
    return;
  }
  const Force::Shadowing shadowing = *trip;
  const Force& contact = m_forces.at(shadowing.contact.index);
  const CommonLogic::Identification seen{shadowing.contact, contact.empire, std::max(0, contact.strengthPoints), _now};
  Send(seen, ForcePositionAt(shadowing.contact, _now.InSeconds()), std::nullopt, shadowing.region, _now, _delayScaleHundredths, _queue);
}

void World::ShadowReturns(ForceId _shadow, SimTime _back, SimTime _now, std::int32_t _delayScaleHundredths, EventQueue& _queue,
                          NeuronCore::Random& _random)
{
  if (_shadow.index >= m_forces.size())
  {
    return;
  }
  Force& shadow = m_forces[_shadow.index];
  if (!shadow.shadowing.has_value() || shadow.shadowing->back != _back)
  {
    return;
  }
  const ForceId of = shadow.shadowing->of;
  const bool hadCourse = shadow.trip.has_value();
  shadow.shadowing.reset();
  shadow.trip.reset();
  const CommonLogic::BodyId body = shadow.body;

  // It rejoins the force it came from if that is still there and nothing hostile is; otherwise it
  // comes back as a force of its own, and meets what is there.
  const bool quiet = HostilesAt(body, shadow.empire, _now).empty();
  if (quiet && of != _shadow && DockedAt(of, _now) == body && !m_forces[of.index].inside)
  {
    m_forces[of.index].strengthPoints += shadow.strengthPoints;
    shadow.strengthPoints = 0;
  }
  else if (!quiet)
  {
    Engage(body, _shadow, _now, _delayScaleHundredths, _queue, _random);
    return;
  }
  // One whose seat heard it leave on its course hears that it has landed (D415).
  if (hadCourse)
  {
    const std::array<ForceId, 2> involved = {std::ranges::min(of, _shadow, {}, &ForceId::index),
                                             std::ranges::max(of, _shadow, {}, &ForceId::index)};
    ReportFromSettlement(body, false, involved, _now, _delayScaleHundredths, _queue);
  }
}

void World::BuyOff(SettlementId _settlement, SimTime _now, std::int32_t _delayScaleHundredths, EventQueue& _queue)
{
  const CommonLogic::BodyId body = m_settlements.at(_settlement.index).body;
  for (const ForceId attacker : AttackersOf(_settlement, _now))
  {
    Withdraw(attacker, body, false, _now, _queue);
  }
  static_cast<void>(UpdateSiege(body, _now, _queue));
  ReportFromSettlement(body, false, {}, _now, _delayScaleHundredths, _queue);
}

std::optional<SimTime> World::Scuttle(SettlementId _settlement, SimTime _since, const Plunder& _destroyed, SimTime _now,
                                      std::int32_t _delayScaleHundredths, EventQueue& _queue)
{
  if (!IsSiegeRunning(_settlement, _since))
  {
    return std::nullopt;
  }
  const std::vector<ForceId> attackers = AttackersOf(_settlement, _now);
  Settlement& settlement = m_settlements[_settlement.index];
  const CommonLogic::BodyId body = settlement.body;

  // The garrison leaves for the region's nearest other settlement.
  std::vector<ForceId> garrison;
  for (std::size_t index = 0; index < m_forces.size(); ++index)
  {
    const ForceId force{static_cast<std::uint16_t>(index)};
    if (m_forces[index].inside && m_forces[index].empire == settlement.empire && DockedAt(force, _now) == body)
    {
      garrison.push_back(force);
    }
  }
  for (const ForceId force : garrison)
  {
    m_forces[force.index].inside = false;
    Withdraw(force, body, true, _now, _queue);
  }

  const SimTime resumes = _now + SimDuration::Days(CommonLogic::SACK_OUTPUT_STOP_DAYS);
  settlement.outputStoppedUntil = resumes;
  static_cast<void>(_queue.Schedule(_now, resumes, EventKind::OutputResumes, _settlement.index, resumes.InMilliseconds()));

  CommonLogic::LastTransmission transmission;
  transmission.settlement = body;
  transmission.fell = _now;
  transmission.attackerPoints = CountedPoints(attackers);
  transmission.materialsTakenTenths = _destroyed.materialsTenths;
  transmission.propellantTakenTenths = _destroyed.propellantTenths;
  transmission.scuttled = true;
  Send(transmission, m_system.BodyPositionAt(body, _now.InSeconds()), std::nullopt, settlement.region, _now, _delayScaleHundredths, _queue);

  // The prize is the bare site: the raiders go home with nothing.
  settlement.siegeSince.reset();
  for (const ForceId attacker : attackers)
  {
    Withdraw(attacker, body, false, _now, _queue);
  }
  static_cast<void>(UpdateSiege(body, _now, _queue));
  ReportFromSettlement(body, false, garrison, _now, _delayScaleHundredths, _queue);
  return resumes;
}

void World::TakeCargo(std::span<const ForceId> _from, std::span<const ForceId> _to, Clash& _clash)
{
  // Losses fall on a side's first force first, so its last is the likeliest to bring it home.
  const auto standing = [&](ForceId _force) { return m_forces[_force.index].strengthPoints > 0; };
  const auto carrier = std::ranges::find_if(_to.rbegin(), _to.rend(), standing);
  if (carrier == _to.rend())
  {
    return;
  }
  for (const ForceId force : _from)
  {
    const auto [materials, propellant] = UnloadCargo(force);
    _clash.materialsTenths += materials;
    _clash.propellantTenths += propellant;
  }
  m_forces[carrier->index].cargoMaterialsTenths += _clash.materialsTenths;
  m_forces[carrier->index].cargoPropellantTenths += _clash.propellantTenths;
}

std::pair<std::int64_t, std::int64_t> World::UnloadCargo(ForceId _force)
{
  Force& force = m_forces.at(_force.index);
  return {std::exchange(force.cargoMaterialsTenths, 0), std::exchange(force.cargoPropellantTenths, 0)};
}

void World::LoadCargo(ForceId _raider, CommonLogic::Resource _resource, std::int64_t _amountTenths)
{
  Force& raider = m_forces.at(_raider.index);
  (_resource == CommonLogic::Resource::Materials ? raider.cargoMaterialsTenths : raider.cargoPropellantTenths) += _amountTenths;
}

bool World::ResumeOutput(SettlementId _settlement, SimTime _until)
{
  if (_settlement.index >= m_settlements.size() || m_settlements[_settlement.index].outputStoppedUntil != _until)
  {
    return false;
  }
  m_settlements[_settlement.index].outputStoppedUntil.reset();
  return true;
}

CommonLogic::ResponseBudget World::ResponseBudgetOf(SettlementId _settlement, CommonLogic::SeatId _seat, SimTime _now,
                                                    std::int32_t _delayScaleHundredths) const
{
  const Settlement& settlement = m_settlements.at(_settlement.index);
  const std::vector<CommonLogic::SensorCover> cover = CoverOf(settlement.empire);
  std::vector<CommonLogic::BodyId> helpers;
  for (std::size_t index = 0; index < m_forces.size(); ++index)
  {
    if (m_forces[index].empire != settlement.empire || m_forces[index].inside)
    {
      continue;
    }
    if (const std::optional<CommonLogic::BodyId> docked = DockedAt(ForceId{static_cast<std::uint16_t>(index)}, _now))
    {
      helpers.push_back(*docked);
    }
  }

  CommonLogic::ResponseInputs inputs;
  inputs.settlement = settlement.body;
  inputs.kind = settlement.kind;
  inputs.governor = m_places.at(settlement.region.index).body;
  inputs.cover = cover;
  inputs.helpers = helpers;
  inputs.seatMeters = PlacePositionAt(m_seats.at(_seat.index), _now.InSeconds());
  return CommonLogic::AssessResponse(m_system, inputs, _now, _delayScaleHundredths);
}

void World::SerializeResearchReadings(NeuronCore::SaveArchive& _archive)
{
  for (Place& place : m_places)
  {
    place.view.SerializeResearch(_archive);
  }
}

void World::SerializeRequestReadings(NeuronCore::SaveArchive& _archive)
{
  for (Place& place : m_places)
  {
    place.view.SerializeRequests(_archive);
  }
}

void World::SerializeRaidSources(NeuronCore::SaveArchive& _archive)
{
  for (Place& place : m_places)
  {
    place.view.SerializeRaidSources(_archive);
  }
}

void World::SerializeDiscoveries(NeuronCore::SaveArchive& _archive)
{
  for (Place& place : m_places)
  {
    place.view.SerializeDiscoveries(_archive);
  }
}

bool World::KeepChronicle(CommonLogic::SeatId _seat)
{
  return _seat.index < m_seats.size() && m_places.at(m_seats[_seat.index].index).view.KeepChronicle();
}

void World::SerializeChronicles(NeuronCore::SaveArchive& _archive)
{
  for (Place& place : m_places)
  {
    place.view.SerializeChronicle(_archive);
  }
}

bool World::KeepsChronicle() const noexcept
{
  return std::ranges::any_of(m_places, [](const Place& _place) { return _place.view.Chronicled() != nullptr; });
}

bool World::KnowsRaidSources() const noexcept
{
  return std::ranges::any_of(m_places, [](const Place& _place) { return !_place.view.RaidSources().empty(); });
}

void World::Serialize(NeuronCore::SaveArchive& _archive, std::uint32_t _format)
{
  // The system the world is in, which the loader builds afresh (SA.4, ADR-033; universe format 12).
  _archive.Value(m_systemKind);
  if (_archive.IsReading())
  {
    if (!_archive.IsGood() || static_cast<std::uint8_t>(m_systemKind) >= CommonLogic::SYSTEM_KIND_COUNT)
    {
      _archive.Fail();
      return;
    }
    m_system = CommonLogic::MakeSystem(m_systemKind);
  }

  // The groups added to the build's system, each a lone body at its centre: the raiders' base
  // (section 14, AddLoneBody). They are saved before anything that names a body (ADR-006, universe format 7).
  const std::size_t builtGroups = CommonLogic::MakeSystem(m_systemKind).GroupCount();
  std::uint64_t lone = m_system.GroupCount() - builtGroups;
  _archive.Count(lone, LONE_GROUP_BYTES);
  if (!_archive.IsGood() || (_archive.IsReading() && m_system.GroupCount() != builtGroups))
  {
    _archive.Fail();
    return;
  }
  for (std::uint64_t index = 0; index < lone; ++index)
  {
    if (_archive.IsReading())
    {
      std::string name;
      CommonLogic::Orbit orbit;
      _archive.Value(name);
      _archive.Value(orbit.radiusMeters);
      _archive.Value(orbit.periodSeconds);
      _archive.Value(orbit.phaseAtStartRadians);
      // Format 12 knew no moons: its lone groups orbit the star, prograde.
      std::uint16_t parent = STAR_PARENT;
      if (_format >= MOONS_FORMAT)
      {
        _archive.Value(parent);
      }
      const bool moon = parent != STAR_PARENT;
      if (!_archive.IsGood() || !std::isfinite(orbit.radiusMeters) || !std::isfinite(orbit.periodSeconds) ||
          !std::isfinite(orbit.phaseAtStartRadians) || orbit.radiusMeters <= 0.0 || orbit.periodSeconds == 0.0 ||
          (_format < MOONS_FORMAT && orbit.periodSeconds < 0.0) || (moon && parent >= m_system.GroupCount()))
      {
        _archive.Fail();
        return;
      }
      static_cast<void>(
        AddLoneBody(std::move(name), orbit, moon ? std::optional<CommonLogic::GroupId>{CommonLogic::GroupId{parent}} : std::nullopt));
      continue;
    }
    const CommonLogic::GroupId group{static_cast<std::uint16_t>(builtGroups + index)};
    CommonLogic::BoundGroup saved = m_system.GroupAt(group);
    _archive.Value(saved.name);
    _archive.Value(saved.orbit.radiusMeters);
    _archive.Value(saved.orbit.periodSeconds);
    _archive.Value(saved.orbit.phaseAtStartRadians);
    std::uint16_t parent = saved.parent.has_value() ? saved.parent->index : STAR_PARENT;
    _archive.Value(parent);
  }

  if (!SerializeCount(_archive, m_forces, FORCE_BYTES))
  {
    return;
  }
  for (Force& force : m_forces)
  {
    _archive.Value(force.empire.index);
    _archive.Value(force.strengthPoints);
    _archive.Value(force.body.index);

    // A flight is saved as what planned it, and planned again on loading: the plan is a function of
    // these, within one build (ADR-005).
    std::optional<CommonLogic::Flight> planned = force.flight;
    SerializeOptional(_archive, planned,
                      [&](CommonLogic::Flight& _flight)
                      {
                        _archive.Value(_flight.to.index);
                        _flight.departure.Serialize(_archive);
                        _archive.Value(_flight.profile.thrustMilliG);
                        SerializeOptional(_archive, _flight.profile.burnEachEnd, [&](SimDuration& _burn) { _burn.Serialize(_archive); });
                      });
    if (_archive.IsReading() && _archive.IsGood())
    {
      force.flight.reset();
      if (planned.has_value())
      {
        if (force.body.index >= m_system.BodyCount() || planned->to.index >= m_system.BodyCount())
        {
          _archive.Fail();
          return;
        }
        force.flight = CommonLogic::PlanFlight(m_system, force.body, planned->to, planned->departure, planned->profile);
        if (!force.flight.has_value())
        {
          _archive.Fail();
          return;
        }
      }
    }
    SerializeOptional(_archive, force.strengthOffsetPoints, [&](std::int32_t& _offset) { _archive.Value(_offset); });

    // The leg before, saved the same way; it ended where the flight leaves from.
    std::optional<CommonLogic::Flight> previous = force.previousLeg;
    SerializeOptional(_archive, previous,
                      [&](CommonLogic::Flight& _flight)
                      {
                        _archive.Value(_flight.from.index);
                        _flight.departure.Serialize(_archive);
                        _archive.Value(_flight.profile.thrustMilliG);
                        SerializeOptional(_archive, _flight.profile.burnEachEnd, [&](SimDuration& _burn) { _burn.Serialize(_archive); });
                      });
    if (_archive.IsReading() && _archive.IsGood())
    {
      force.previousLeg.reset();
      if (previous.has_value())
      {
        if (previous->from.index >= m_system.BodyCount())
        {
          _archive.Fail();
          return;
        }
        force.previousLeg = CommonLogic::PlanFlight(m_system, previous->from, force.body, previous->departure, previous->profile);
        if (!force.previousLeg.has_value())
        {
          _archive.Fail();
          return;
        }
      }
    }
    SerializeOptional(_archive, force.home, [&](CommonLogic::BodyId& _home) { _archive.Value(_home.index); });
    SerializeOptional(_archive, force.odds, [&](CommonLogic::AcceptedOdds& _odds) { _archive.Value(_odds); });
    _archive.Value(force.inside);
    _archive.Value(force.cargoMaterialsTenths);
    _archive.Value(force.cargoPropellantTenths);
    _archive.Value(force.covering);
    // A trip goes with the shadowing or the scouting it belongs to (D415).
    std::optional<CommonLogic::Trip> shadowTrip;
    std::optional<CommonLogic::Trip> scoutTrip;
    if (!_archive.IsReading() && force.trip.has_value())
    {
      (force.trip->kind == CommonLogic::TripKind::Shadow ? shadowTrip : scoutTrip) = force.trip;
    }
    SerializeAway(_archive, force.shadowing, shadowTrip,
                  [&](Force::Shadowing& _shadowing)
                  {
                    _archive.Value(_shadowing.of.index);
                    _archive.Value(_shadowing.contact.index);
                    _archive.Value(_shadowing.region.index);
                    _shadowing.back.Serialize(_archive);
                  });
    SerializeAway(_archive, force.scoutingUntil, scoutTrip, [&](SimTime& _time) { _time.Serialize(_archive); });
    if (_archive.IsReading())
    {
      if (shadowTrip.has_value() && scoutTrip.has_value())
      {
        _archive.Fail();
        return;
      }
      force.trip = shadowTrip.has_value() ? shadowTrip : scoutTrip;
    }
  }

  if (!SerializeCount(_archive, m_sensors, SENSOR_BYTES))
  {
    return;
  }
  for (Sensor& sensor : m_sensors)
  {
    _archive.Value(sensor.empire.index);
    _archive.Value(sensor.body.index);
    _archive.Value(sensor.region.index);
    _archive.Value(sensor.reach.hardBurnMeters);
    _archive.Value(sensor.reach.lowBurnMeters);
    _archive.Value(sensor.reach.coastingMeters);
    if (!SerializeCount(_archive, sensor.inView, SIGHTING_BYTES))
    {
      return;
    }
    for (Sighting& sighting : sensor.inView)
    {
      _archive.Value(sighting.force.index);
      sighting.lastSeen.Serialize(_archive);
      _archive.Value(sighting.reportedBrightness);
      _archive.Value(sighting.reportedBraking);
    }
    SerializeOptional(_archive, sensor.pointing,
                      [&](Pointing& _pointing)
                      {
                        _archive.Value(_pointing.toward.index);
                        _pointing.until.Serialize(_archive);
                      });
  }

  if (!SerializeCount(_archive, m_places, PLACE_BYTES))
  {
    return;
  }
  for (Place& place : m_places)
  {
    _archive.Value(place.kind);
    _archive.Value(place.empire.index);
    _archive.Value(place.body.index);
    SerializeOptional(_archive, place.aboard, [&](ForceId& _force) { _archive.Value(_force.index); });
    if (!SerializeCount(_archive, place.pools, 4))
    {
      return;
    }
    for (std::uint32_t& pool : place.pools)
    {
      _archive.Value(pool);
    }
    _archive.Value(place.odds);
    place.doctrine.Serialize(_archive);
    place.view.Serialize(_archive);
  }

  if (!SerializeCount(_archive, m_seats, SEAT_BYTES))
  {
    return;
  }
  for (PlaceId& seat : m_seats)
  {
    _archive.Value(seat.index);
  }

  if (!SerializeCount(_archive, m_messages, MESSAGE_BYTES))
  {
    return;
  }
  for (CommonLogic::Message& message : m_messages)
  {
    message.Serialize(_archive);
  }
  _archive.Value(m_nextMessageId);

  if (!SerializeCount(_archive, m_carrying, ORDER_BYTES))
  {
    return;
  }
  for (CommonLogic::Order& order : m_carrying)
  {
    order.Serialize(_archive);
  }
  _archive.Value(m_nextOrderId);

  if (!SerializeCount(_archive, m_settlements, SETTLEMENT_BYTES))
  {
    return;
  }
  for (Settlement& settlement : m_settlements)
  {
    _archive.Value(settlement.body.index);
    _archive.Value(settlement.empire.index);
    _archive.Value(settlement.region.index);
    _archive.Value(settlement.kind);
    if (!SerializeCount(_archive, settlement.shares, SHARE_BYTES))
    {
      return;
    }
    for (Share& share : settlement.shares)
    {
      _archive.Value(share.pool);
      _archive.Value(share.ratePerDayTenths);
    }
    SerializeOptional(_archive, settlement.outputStoppedUntil, [&](SimTime& _time) { _time.Serialize(_archive); });
    SerializeOptional(_archive, settlement.siegeSince, [&](SimTime& _time) { _time.Serialize(_archive); });
    _archive.Value(settlement.standingTo);
    _archive.Value(settlement.yard);
  }

  if (!SerializeCount(_archive, m_hostile, HOSTILE_BYTES))
  {
    return;
  }
  for (auto& [a, b] : m_hostile)
  {
    _archive.Value(a.index);
    _archive.Value(b.index);
  }
  if (!SerializeCount(_archive, m_raiders, RAIDER_BYTES))
  {
    return;
  }
  for (CommonLogic::EmpireId& raider : m_raiders)
  {
    _archive.Value(raider.index);
  }
  _archive.Value(m_guardRule);
}

bool World::IsConsistent(SimTime _now) const
{
  const std::size_t bodies = m_system.BodyCount();
  const auto forceExists = [this](ForceId _force) { return _force.index < m_forces.size(); };
  const auto placeExists = [this](PlaceId _place) { return _place.index < m_places.size(); };

  // Where raiders fly from is a body added to Valen, a moon of a group before it (D418).
  const std::vector<CommonLogic::BodyId> loneBodies = LoneBodies();
  for (const Place& place : m_places)
  {
    if (!std::ranges::all_of(place.view.RaidSources(),
                             [&](const CommonLogic::RaidSourceReading& _source)
                             {
                               return std::ranges::find(loneBodies, _source.report.body) != loneBodies.end() &&
                                      _source.report.parent.index < m_system.GroupCount() && forceExists(_source.report.contact) &&
                                      _source.report.lit <= _now && _source.received <= _now;
                             }))
    {
      return false;
    }
    // What a chronicle tells of happened at a body, and was heard by now.
    if (const CommonLogic::Chronicle* chronicle = place.view.Chronicled();
        chronicle != nullptr && !std::ranges::all_of(chronicle->Entries(), [&](const CommonLogic::ChronicleEntry& _entry)
                                                     { return _entry.body.index < bodies && _entry.heard <= _now; }))
    {
      return false;
    }
    // A record of the missing radio was found at a body, and heard no sooner than it was found.
    if (!std::ranges::all_of(place.view.Discoveries(),
                             [&](const CommonLogic::DiscoveryReading& _discovery) {
                               return _discovery.report.body.index < bodies && _discovery.report.observed <= _discovery.received &&
                                      _discovery.received <= _now;
                             }))
    {
      return false;
    }
  }

  for (const Force& force : m_forces)
  {
    if (force.body.index >= bodies || force.strengthPoints < 0 || force.cargoMaterialsTenths < 0 || force.cargoPropellantTenths < 0)
    {
      return false;
    }
    if ((force.home.has_value() && force.home->index >= bodies) || (force.odds.has_value() && *force.odds > CommonLogic::AcceptedOdds::Any))
    {
      return false;
    }
    // The leg before ended where the flight leaves from, before it left.
    if (force.previousLeg.has_value() && (!force.flight.has_value() || force.previousLeg->arrival > force.flight->departure))
    {
      return false;
    }
    // A shadow names forces and a region that exist.
    if (force.shadowing.has_value() &&
        (!forceExists(force.shadowing->of) || !forceExists(force.shadowing->contact) || !placeExists(force.shadowing->region)))
    {
      return false;
    }
    // A trip leaves from the force's body and lands when the shadow or the scout it is is back (D415).
    if (force.trip.has_value())
    {
      const CommonLogic::Trip& trip = *force.trip;
      const bool shadow = trip.kind == CommonLogic::TripKind::Shadow;
      const std::optional<SimTime> back =
        shadow ? (force.shadowing.has_value() ? std::optional{force.shadowing->back} : std::nullopt) : force.scoutingUntil;
      if (trip.home != force.body || back != trip.lands || trip.departure > _now ||
          (shadow ? !forceExists(ForceId{trip.subject}) : trip.subject >= bodies))
      {
        return false;
      }
    }
  }

  for (std::size_t index = 0; index < m_sensors.size(); ++index)
  {
    const Sensor& sensor = m_sensors[index];
    if (sensor.body.index >= bodies || !placeExists(sensor.region) || m_places[sensor.region.index].kind != PlaceKind::Region ||
        m_places[sensor.region.index].empire != sensor.empire)
    {
      return false;
    }
    const auto outOfOrder = [](const Sighting& _a, const Sighting& _b) { return _a.force >= _b.force; };
    if (std::ranges::adjacent_find(sensor.inView, outOfOrder) != sensor.inView.end() ||
        (sensor.pointing.has_value() && sensor.pointing->toward.index >= m_system.GroupCount()))
    {
      return false;
    }
    for (const Sighting& sighting : sensor.inView)
    {
      if (sighting.reportedBrightness > Brightness::HardBurn || sighting.lastSeen.brightness > Brightness::HardBurn)
      {
        return false;
      }
      if (!forceExists(sighting.force) || sighting.lastSeen.contact != sighting.force || sighting.lastSeen.sensor.index != index ||
          sighting.lastSeen.lightLeft > _now)
      {
        return false;
      }
    }
  }

  for (const Place& place : m_places)
  {
    if (place.kind > PlaceKind::Command || place.body.index >= bodies || (place.aboard.has_value() && !forceExists(*place.aboard)) ||
        place.odds > CommonLogic::AcceptedOdds::Any)
    {
      return false;
    }
  }

  // Each settlement is at a body no other is at, in a region of its own empire, and a clock that
  // has started started in the past.
  for (std::size_t index = 0; index < m_settlements.size(); ++index)
  {
    const Settlement& settlement = m_settlements[index];
    if (settlement.body.index >= bodies || !placeExists(settlement.region) || m_places[settlement.region.index].kind != PlaceKind::Region ||
        m_places[settlement.region.index].empire != settlement.empire || settlement.kind > CommonLogic::SettlementKind::Home ||
        (settlement.siegeSince.has_value() && *settlement.siegeSince > _now))
    {
      return false;
    }
    if (SettlementAtBody(settlement.body) != SettlementId{static_cast<std::uint16_t>(index)})
    {
      return false;
    }
  }
  const auto unordered = [](const auto& _a, const auto& _b) { return _a >= _b; };
  if (std::ranges::any_of(m_hostile, [](const auto& _pair) { return _pair.first >= _pair.second; }) ||
      std::ranges::adjacent_find(m_hostile, unordered) != m_hostile.end() ||
      std::ranges::adjacent_find(m_raiders, unordered) != m_raiders.end() || m_guardRule > CommonLogic::GuardRule::Withdraw)
  {
    return false;
  }
  for (const PlaceId seat : m_seats)
  {
    if (!placeExists(seat) || m_places[seat.index].kind != PlaceKind::Seat)
    {
      return false;
    }
  }

  std::uint64_t previousId = 0;
  for (std::size_t index = 0; index < m_messages.size(); ++index)
  {
    const CommonLogic::Message& message = m_messages[index];
    const bool ordered = index == 0 || message.id > previousId;
    const bool senderExists = !message.sender.has_value() || placeExists(*message.sender);
    if (!ordered || message.id >= m_nextMessageId || !placeExists(message.recipient) || !senderExists || message.emitted > _now ||
        message.arrival < _now)
    {
      return false;
    }
    previousId = message.id;
  }

  // An order on its way or being carried out was sent by a seat that exists, to a place that
  // exists, and has an id already given out; those being carried out are in the order of their ids.
  const auto orderValid = [&](const CommonLogic::Order& _order)
  { return _order.seat.index < m_seats.size() && placeExists(_order.recipient) && _order.id < m_nextOrderId && _order.sent <= _now; };
  for (const CommonLogic::Message& message : m_messages)
  {
    if (const auto* order = std::get_if<CommonLogic::Order>(&message.payload); order != nullptr && !orderValid(*order))
    {
      return false;
    }
  }
  const auto outOfOrder = [](const CommonLogic::Order& _a, const CommonLogic::Order& _b) { return _a.id >= _b.id; };
  return std::ranges::all_of(m_carrying, orderValid) && std::ranges::adjacent_find(m_carrying, outOfOrder) == m_carrying.end();
}

} // namespace GameLogic
