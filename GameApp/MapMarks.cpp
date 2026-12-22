#include "pch.h"

#include "MapMarks.h"

#include "DrawList.h"
#include "Framing.h"
#include "SeatText.h"
#include "ShipKind.h"
#include "Tuning.h"
#include "Units.h"

#include <algorithm>
#include <cmath>
#include <cstddef>
#include <cstdint>
#include <format>
#include <optional>
#include <span>
#include <string>
#include <string_view>
#include <vector>

namespace GameApp
{

std::vector<std::size_t> MarksUnder(std::span<const MapMark> _marks, NeuronClient::Point _point, float _targetPixels)
{
  const float half = _targetPixels * 0.5f;
  std::vector<std::size_t> under;
  for (std::size_t index = 0; index < _marks.size(); ++index)
  {
    const NeuronClient::Point center = _marks[index].center;
    if (std::abs(_point.x - center.x) <= half && std::abs(_point.y - center.y) <= half)
    {
      under.push_back(index);
    }
  }
  std::ranges::stable_sort(under,
                           [&](std::size_t _a, std::size_t _b)
                           {
                             const float a = NeuronClient::Distance(_marks[_a].center, _point);
                             const float b = NeuronClient::Distance(_marks[_b].center, _point);
                             return a < b || (a == b && _a > _b);
                           });
  return under;
}

bool IsTrader(const CommonLogic::PlaceView& _view, CommonLogic::ForceId _contact) noexcept
{
  const CommonLogic::IdentificationReading* known = _view.FindIdentification(_contact);
  return known != nullptr && known->identification.empire == CommonLogic::TRADER_EMPIRE;
}

TrackLook LookOf(CommonLogic::TrackState _state) noexcept
{
  switch (_state)
  {
  case CommonLogic::TrackState::Held:
    return {MarkShape::Disc, true, false, false, L"Held"};
  case CommonLogic::TrackState::OnRails:
    return {MarkShape::Ring, false, true, false, L"On rails"};
  case CommonLogic::TrackState::Bounded:
    return {MarkShape::Dotted, false, false, true, L"Bounded"};
  case CommonLogic::TrackState::Lost:
    return {MarkShape::Cross, false, false, false, L"Lost"};
  }
  return {MarkShape::Cross, false, false, false, L"Lost"};
}

std::wstring TrackCaption(const CommonLogic::TrackAssessment& _assessment, CommonLogic::SimTime _now,
                          CommonLogic::SimDuration _startSinceMonday)
{
  const TrackLook look = LookOf(_assessment.state);
  const std::wstring age = Widen(CommonLogic::FormatDuration(std::max(_now - _assessment.lastSeen, CommonLogic::SimDuration{})));
  switch (_assessment.state)
  {
  case CommonLogic::TrackState::Held:
    if (_assessment.stopTime.has_value() && *_assessment.stopTime > _now)
    {
      return std::format(L"{} · stops {}", look.word, DayClockText(*_assessment.stopTime, _startSinceMonday));
    }
    return std::format(L"{} · seen {} ago", look.word, age);
  case CommonLogic::TrackState::OnRails:
  case CommonLogic::TrackState::Bounded:
    return std::format(L"{} · dark {}", look.word, age);
  case CommonLogic::TrackState::Lost:
    break;
  }
  return std::format(L"{} since {}", look.word, DayClockText(_assessment.lastSeen, _startSinceMonday));
}

bool IsPresumed(CommonLogic::PlaceId _command, std::span<const CommonLogic::OrderRecord> _orders, CommonLogic::SimTime _now)
{
  return std::ranges::any_of(_orders,
                             [&](const CommonLogic::OrderRecord& _record)
                             {
                               return _record.order.recipient == _command && _record.drafted.lands <= _now &&
                                      !_record.acknowledged.has_value() && !_record.resultKnown.has_value() && !_record.lapsed;
                             });
}

FlightEnds EndsOf(const CommonLogic::Flight& _flight, const CommonLogic::StarSystem& _system, double _timeSeconds)
{
  if (!_flight.insideGroup)
  {
    return {_flight.startMeters, _flight.endMeters};
  }
  const CommonLogic::Vec2 group = _system.GroupCenterAt(_system.BodyAt(_flight.from).group, _timeSeconds);
  return {group + _flight.startMeters, group + _flight.endMeters};
}

OwnForcePlace PlaceOwnForce(const CommonLogic::ForceReading& _reading, std::optional<CommonLogic::PlaceId> _command,
                            std::span<const CommonLogic::OrderRecord> _orders, const CommonLogic::StarSystem& _system,
                            CommonLogic::SimTime _now)
{
  const CommonLogic::ForceReport& report = _reading.report;
  std::optional<CommonLogic::Flight> flight;
  if (report.flight.has_value())
  {
    flight = CommonLogic::PlanFlight(_system, report.body, report.flight->to, report.flight->departure, report.flight->profile);
  }

  OwnForcePlace place;
  place.positionMeters = CommonLogic::ForcePositionAt(_system, report.body, flight, _now.InSeconds());
  place.dockedAt = report.body;
  if (flight.has_value() && _now < flight->arrival)
  {
    place.flight = flight;
  }
  else if (flight.has_value())
  {
    place.dockedAt = flight->to;
  }
  if (report.trip.has_value() && _now < report.trip->lands)
  {
    // Away on its trip, as the report heard it leave (D415): no flight is carried while it is.
    place.trip = report.trip;
    place.flight.reset();
    place.positionMeters = report.trip->PositionAt(_system, _now.InSeconds());
    place.dockedAt = report.trip->home;
  }
  else if (report.trip.has_value())
  {
    place.positionMeters = _system.BodyPositionAt(report.trip->home, _now.InSeconds());
    place.dockedAt = report.trip->home;
  }
  place.presumed = _command.has_value() && IsPresumed(*_command, _orders, _now);
  return place;
}

std::optional<FleetShipPlace> PlaceFleetShip(const CommonLogic::ShipReport& _ship, CommonLogic::BodyId _home,
                                             CommonLogic::SimTime _reportAsOf, const CommonLogic::StarSystem& _system,
                                             CommonLogic::SimTime _now)
{
  if (_ship.kind == CommonLogic::ShipKind::Guard || _ship.kind == CommonLogic::ShipKind::Trader)
  {
    return std::nullopt;
  }
  if ((_ship.status == CommonLogic::ShipStatus::Docked || _ship.status == CommonLogic::ShipStatus::Inspecting ||
       _ship.status == CommonLogic::ShipStatus::Watching) &&
      _ship.body != _home && _ship.body.index < _system.BodyCount())
  {
    // Docked away from its base: at the body it is docked at, where the map would otherwise lose it (D411).
    FleetShipPlace place;
    place.bound = _ship.body;
    place.docked = true;
    place.positionMeters = _system.BodyPositionAt(_ship.body, _now.InSeconds());
    return place;
  }
  if (_ship.status != CommonLogic::ShipStatus::Flying || !_ship.departs.has_value())
  {
    return std::nullopt;
  }
  // The flight the server planned at the departure, on the same rules and the same map (ADR-004). The report does not
  // say its thrust, but its landing does (D425): of the thrusts a ship is sent at, the one that lands when it says.
  std::optional<CommonLogic::Flight> flight =
    CommonLogic::PlanFlight(_system, _ship.body, _ship.to, *_ship.departs, {CommonLogic::ShipThrustMilliG(_ship.kind), std::nullopt});
  if (flight.has_value() && _ship.ends.has_value() && flight->arrival != *_ship.ends)
  {
    for (const std::int32_t thrust : CommonLogic::OPERATION_THRUSTS_MILLI_G)
    {
      const std::optional<CommonLogic::Flight> other =
        CommonLogic::PlanFlight(_system, _ship.body, _ship.to, *_ship.departs, {thrust, std::nullopt});
      if (other.has_value() && other->arrival == *_ship.ends)
      {
        flight = other;
        break;
      }
    }
  }
  if (!flight.has_value())
  {
    return std::nullopt;
  }
  FleetShipPlace place;
  place.bound = _ship.to;
  place.positionMeters = CommonLogic::ForcePositionAt(_system, _ship.body, flight, _now.InSeconds());
  if (flight->departure <= _now && _now < flight->arrival)
  {
    place.flight = flight;
  }
  place.unheard = _now >= flight->arrival && _reportAsOf < flight->arrival;
  return place;
}

float ReportLateness(std::optional<CommonLogic::SimTime> _newest, CommonLogic::SimDuration _light, CommonLogic::SimTime _now) noexcept
{
  if (!_newest.has_value())
  {
    return 1.0f;
  }
  const CommonLogic::SimDuration interval = CommonLogic::SimDuration::Hours(CommonLogic::SUMMARY_INTERVAL_HOURS);
  const CommonLogic::SimTime due = *_newest + interval + _light;
  if (_now <= due)
  {
    return 0.0f;
  }
  return static_cast<float>(std::min(1.0, (_now - due).InSeconds() / interval.InSeconds()));
}

double MapRedrawSeconds(double _fastestMetersPerSecond, double _pixelsPerMeter) noexcept
{
  const double pixelsPerSecond = _fastestMetersPerSecond * _pixelsPerMeter;
  if (!(pixelsPerSecond > 0.0))
  {
    return LONGEST_REDRAW_SECONDS;
  }
  return std::clamp(REDRAW_STEP_PIXELS / pixelsPerSecond, SHORTEST_REDRAW_SECONDS, LONGEST_REDRAW_SECONDS);
}

double TrackSpeedMetersPerSecond(const CommonLogic::TrackReport& _report, const CommonLogic::TrackAssessment& _assessment,
                                 CommonLogic::SimTime _now) noexcept
{
  const double age = std::max(0.0, (_now - _report.lightLeft).InSeconds());
  const double speed = _report.velocityMetersPerSecond.Length();
  switch (_assessment.state)
  {
  case CommonLogic::TrackState::Held:
    return speed + _report.accelerationMetersPerSecondSquared.Length() * age;
  case CommonLogic::TrackState::OnRails:
    return speed + _report.accelerationMetersPerSecondSquared.Length() * static_cast<double>(CommonLogic::SENSOR_SWEEP_SECONDS);
  case CommonLogic::TrackState::Bounded:
    return speed + CommonLogic::AccelerationMetersPerSecondSquared(CommonLogic::LOW_BURN_CEILING_MILLI_G) * age;
  case CommonLogic::TrackState::Lost:
    break;
  }
  return 0.0;
}

float FarSideShare(double _depthMeters, double _farEdgeDepthMeters) noexcept
{
  if (!(_farEdgeDepthMeters > 0.0) || !(_depthMeters > 0.0))
  {
    return 1.0f;
  }
  const double dim = static_cast<double>(CommonLogic::MAP_FAR_SIDE_DIM_PERCENT) / 100.0;
  return static_cast<float>(1.0 - dim * std::min(1.0, _depthMeters / _farEdgeDepthMeters));
}

double FarEdgeDepth(const NeuronClient::Camera& _camera) noexcept
{
  if (_camera.LooksStraightDown())
  {
    return 0.0;
  }
  const NeuronClient::WorldPoint top = _camera.ToPlane({_camera.Viewport().width * 0.5f, 0.0f});
  return _camera.Depth(top);
}

EclipticGrid GridFor(const NeuronClient::Camera& _camera)
{
  EclipticGrid grid;
  if (_camera.LooksStraightDown())
  {
    return grid;
  }

  // The part of the plane in view: the screen's corners carried down onto it. Tilted, it is deeper
  // than it is wide, and the squares are sized to the longer of the two.
  const NeuronClient::Size viewport = _camera.Viewport();
  const NeuronClient::WorldPoint nearLeft = _camera.ToPlane({0.0f, viewport.height});
  const NeuronClient::WorldPoint farRight = _camera.ToPlane({viewport.width, 0.0f});
  const ScaleBar square = ScaleBarFor(std::max(farRight.x - nearLeft.x, farRight.y - nearLeft.y) * 0.5);
  grid.spacingMeters = square.meters;
  grid.label = square.label;
  const double spacing = square.meters;
  if (!(spacing > 0.0))
  {
    return grid;
  }
  const double nearDepth = _camera.Depth(nearLeft);
  const double farDepth = _camera.Depth(farRight);
  const double depthSpan = farDepth - nearDepth;

  // Near the edge of the view a line is as strong as the grid gets; at its far edge, a sixth of that.
  constexpr double FARTHEST_SHARE = 1.0 / 6.0;
  const auto share = [&](NeuronClient::WorldPoint _at)
  {
    const double along = depthSpan > 0.0 ? std::clamp((_camera.Depth(_at) - nearDepth) / depthSpan, 0.0, 1.0) : 0.0;
    return static_cast<float>(1.0 - (1.0 - FARTHEST_SHARE) * along);
  };
  const auto addLine = [&](NeuronClient::WorldPoint _from, NeuronClient::WorldPoint _to)
  {
    for (int piece = 0; piece < GRID_PIECES; ++piece)
    {
      const double a = static_cast<double>(piece) / GRID_PIECES;
      const double b = static_cast<double>(piece + 1) / GRID_PIECES;
      const NeuronClient::WorldPoint start = {_from.x + (_to.x - _from.x) * a, _from.y + (_to.y - _from.y) * a};
      const NeuronClient::WorldPoint end = {_from.x + (_to.x - _from.x) * b, _from.y + (_to.y - _from.y) * b};
      const auto clipped = _camera.ClipSegment(start, end, 0.0f);
      if (clipped.has_value())
      {
        const NeuronClient::WorldPoint middle = {(start.x + end.x) * 0.5, (start.y + end.y) * 0.5};
        grid.strokes.push_back({clipped->first, clipped->second, share(middle)});
      }
    }
  };

  const double left = nearLeft.x;
  const double right = farRight.x;
  const double nearest = nearLeft.y;
  const double farthest = farRight.y;
  const auto firstX = static_cast<std::int64_t>(std::ceil(left / spacing));
  const auto lastX = static_cast<std::int64_t>(std::floor(right / spacing));
  const auto firstY = static_cast<std::int64_t>(std::ceil(nearest / spacing));
  const auto lastY = static_cast<std::int64_t>(std::floor(farthest / spacing));
  if (lastX - firstX >= MOST_GRID_LINES || lastY - firstY >= MOST_GRID_LINES)
  {
    return grid;
  }
  for (std::int64_t index = firstX; index <= lastX; ++index)
  {
    const double x = static_cast<double>(index) * spacing;
    addLine({x, nearest}, {x, farthest});
  }
  for (std::int64_t index = firstY; index <= lastY; ++index)
  {
    const double y = static_cast<double>(index) * spacing;
    addLine({left, y}, {right, y});
  }
  return grid;
}

void DrawMarkShape(NeuronClient::DrawList& _draw, MarkShape _shape, NeuronClient::Point _center, float _radius, NeuronClient::Color _color)
{
  const NeuronClient::Rect square = {_center.x - _radius, _center.y - _radius, _center.x + _radius, _center.y + _radius};
  const float stroke = std::max(1.5f, _radius * 0.35f);
  switch (_shape)
  {
  case MarkShape::Disc:
    _draw.FillCircle(_center, _radius, _color);
    break;
  case MarkShape::Ring:
    _draw.StrokeCircle(_center, _radius, stroke, _color);
    break;
  case MarkShape::Dotted:
    _draw.StrokeCircle(_center, _radius, stroke, _color);
    _draw.FillCircle(_center, _radius * 0.35f, _color);
    break;
  case MarkShape::Cross:
    _draw.Line({square.left, square.top}, {square.right, square.bottom}, stroke, _color);
    _draw.Line({square.left, square.bottom}, {square.right, square.top}, stroke, _color);
    break;
  case MarkShape::Square:
    _draw.FillRect(square, _color);
    break;
  case MarkShape::Hollow:
    _draw.StrokeRect(square, _color, stroke);
    break;
  case MarkShape::Seat:
    _draw.StrokeRect(square.Inflated(_radius * 0.3f), _color, stroke);
    _draw.FillCircle(_center, _radius * 0.45f, _color);
    break;
  }
}

void DrawShipGlyph(NeuronClient::DrawList& _draw, NeuronClient::Point _center, float _radius, NeuronClient::Color _color,
                   const ShipGlyph& _glyph)
{
  using NeuronClient::Point;
  const float length = std::hypot(_glyph.nose.x, _glyph.nose.y);
  const Point along = length > 1e-4f ? Point{_glyph.nose.x / length, _glyph.nose.y / length} : Point{0.0f, -1.0f};
  const Point across = {-along.y, along.x};
  const auto at = [&](float _forward, float _side)
  {
    return Point{_center.x + (along.x * _forward + across.x * _side) * _radius,
                 _center.y + (along.y * _forward + across.y * _side) * _radius};
  };
  const Point nose = at(1.45f, 0.0f);
  const Point stern = at(-0.95f, 0.0f);
  const Point portFin = at(-1.05f, -0.78f);
  const Point starboardFin = at(-1.05f, 0.78f);

  // A soft halo, so that a ship reads against the backdrop at any zoom.
  _draw.FillGlow(_center, _radius * 2.6f, _color.WithAlpha(_color.alpha * (_glyph.hollow ? 0.10f : 0.22f)));
  if (_glyph.burning && !_glyph.hollow)
  {
    // The plume, under the hull: a wide glow, its body, and a white-hot core at the nozzle.
    _draw.FillGlow(at(-1.9f, 0.0f), _radius * 2.0f, ENGINE_GLOW_COLOR.WithAlpha(0.5f));
    _draw.Line(at(-1.0f, 0.0f), at(-3.1f, 0.0f), _radius * 0.85f, ENGINE_GLOW_COLOR.WithAlpha(0.45f));
    _draw.Line(at(-1.0f, 0.0f), at(-2.0f, 0.0f), _radius * 0.42f, ENGINE_CORE_COLOR.WithAlpha(0.95f));
  }
  if (_glyph.hollow)
  {
    const float stroke = std::max(1.2f, _radius * 0.22f);
    _draw.Line(nose, portFin, stroke, _color);
    _draw.Line(portFin, stern, stroke, _color);
    _draw.Line(stern, starboardFin, stroke, _color);
    _draw.Line(starboardFin, nose, stroke, _color);
    return;
  }
  // The fins, the hull, its tapered nose, and a light along its spine.
  _draw.Line(at(-0.25f, 0.0f), portFin, _radius * 0.42f, _color);
  _draw.Line(at(-0.25f, 0.0f), starboardFin, _radius * 0.42f, _color);
  _draw.Line(stern, at(0.45f, 0.0f), _radius * 0.95f, _color);
  _draw.Line(at(0.2f, 0.0f), nose, _radius * 0.5f, _color);
  _draw.Line(at(-0.55f, 0.0f), at(0.95f, 0.0f), _radius * 0.2f, ENGINE_CORE_COLOR.WithAlpha(0.55f));
}

} // namespace GameApp
