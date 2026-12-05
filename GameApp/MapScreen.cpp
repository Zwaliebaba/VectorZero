#include "pch.h"

#include "MapScreen.h"

#include "Camera.h"
#include "Flight.h"
#include "MapLabels.h"
#include "SeatText.h"
#include "Tuning.h"
#include "Units.h"

#include <algorithm>
#include <array>
#include <cmath>
#include <cstddef>
#include <cstdint>
#include <format>
#include <optional>
#include <span>
#include <string>
#include <string_view>
#include <utility>
#include <vector>

namespace GameApp
{

namespace
{

using NeuronClient::Color;
using NeuronClient::DrawList;
using NeuronClient::Point;
using NeuronClient::Rect;

constexpr std::array<std::wstring_view, 3> FRAMING_NAMES = {L"Home", L"Home and Vesper", L"Whole system"};
constexpr std::array<FramingKind, 3> FRAMING_KINDS = {FramingKind::Neighborhood, FramingKind::TwoRegions, FramingKind::WholeSystem};

/// The zoom buttons halve or double the width of the view.
constexpr double BUTTON_ZOOM_FACTOR = 2.0;

constexpr double STAR_RADIUS_MILLIMETERS = 2.5;
constexpr double BODY_RADIUS_MILLIMETERS = 1.2;
constexpr double MARK_RADIUS_MILLIMETERS = 1.4;
/// A held contact's course, drawn ahead of it, when it has not turned round.
constexpr double COURSE_TICK_MILLIMETERS = 6.0;
/// A chord of a circle strays from it by at most this.
constexpr float CIRCLE_TOLERANCE_PIXELS = 0.25f;
/// A circle drawn whole by the shapes pipeline is never larger than this; a larger one is drawn as
/// the part of it in view, worked out in double.
constexpr float LARGEST_WHOLE_CIRCLE_PIXELS = 4'096.0f;
/// The chooser is no wider than this.
constexpr double CHOOSER_WIDTH_MILLIMETERS = 80.0;

constexpr Color CONTACT_COLOR = {0.95f, 0.45f, 0.35f, 1.0f};
constexpr Color GRID_COLOR = {0.45f, 0.55f, 0.75f, 0.35f};
/// A mark's shadow is this many times as wide as the mark, and drawn in its colour at this strength:
/// on the dark of space a shadow has to be lighter than what it falls on to be seen at all.
constexpr float SHADOW_WIDTH_SHARE = 2.0f;
constexpr float SHADOW_STRENGTH = 0.3f;
constexpr Color STAR_COLOR = {1.0f, 0.85f, 0.45f, 1.0f};
constexpr Color BODY_COLOR = {0.70f, 0.75f, 0.82f, 1.0f};

[[nodiscard]] bool SameThing(const MapMark& _a, const MapMark& _b) noexcept
{
  return _a.kind == _b.kind && _a.index == _b.index;
}

[[nodiscard]] NeuronClient::WidgetId IdOf(const MapMark& _mark) noexcept
{
  return NeuronClient::MakeId("map-mark", (static_cast<std::uint64_t>(_mark.kind) << 32) | _mark.index);
}

/// One thing the map draws a mark for, with what it says about it.
struct Item
{
  MapMark mark;
  CommonLogic::Vec2 worldMeters;
  MarkShape shape = MarkShape::Disc;
  Color color;
  float radiusPixels = 0.0f;
  std::wstring name;
  std::wstring caption; // beside the mark, after its name; empty for a body, whose label is its name
  std::wstring detail;  // above the map, when it is chosen
  float share = 1.0f;   // how much of its colour it keeps: less on the far side, tilted (D59)
};

/// Draws the screen's world-space lines and circles, clipped in double to the map before anything
/// is narrowed (ADR-017).
class Painter
{
public:
  Painter(DrawList& _draw, const NeuronClient::Camera& _camera, const Rect& _map)
    : m_draw(_draw),
      m_camera(_camera),
      m_map(_map),
      m_farEdgeDepth(FarEdgeDepth(_camera))
  {
  }

  [[nodiscard]] Point ToScreen(CommonLogic::Vec2 _world) const noexcept
  {
    const Point local = m_camera.ToScreen({_world.x, _world.y});
    return {local.x + m_map.left, local.y + m_map.top};
  }

  [[nodiscard]] bool Shows(Point _point) const noexcept
  {
    return m_map.Contains(_point);
  }

  void Line(CommonLogic::Vec2 _from, CommonLogic::Vec2 _to, float _widthPixels, Color _color) const
  {
    const auto clipped = m_camera.ClipSegment({_from.x, _from.y}, {_to.x, _to.y}, 0.0f);
    if (clipped.has_value())
    {
      m_draw.Line(Shift(clipped->first), Shift(clipped->second), _widthPixels, _color);
    }
  }

  void Circle(CommonLogic::Vec2 _center, double _radiusMeters, float _widthPixels, Color _color,
              std::optional<Color> _fill = std::nullopt) const
  {
    const float radius = m_camera.ToPixels(_radiusMeters);
    const Point center = ToScreen(_center);
    const Rect whole = {center.x - radius, center.y - radius, center.x + radius, center.y + radius};
    if (m_camera.LooksStraightDown() && radius <= LARGEST_WHOLE_CIRCLE_PIXELS && whole.left >= m_map.left && whole.right <= m_map.right &&
        whole.top >= m_map.top && whole.bottom <= m_map.bottom)
    {
      if (_fill.has_value())
      {
        m_draw.FillCircle(center, radius, *_fill);
      }
      m_draw.StrokeCircle(center, radius, _widthPixels, _color);
      return;
    }
    const std::vector<Point> points = m_camera.CirclePolyline({_center.x, _center.y}, _radiusMeters, _widthPixels, CIRCLE_TOLERANCE_PIXELS);
    for (std::size_t index = 1; index < points.size(); ++index)
    {
      const auto clipped = NeuronClient::ClipToRect(Shift(points[index - 1]), Shift(points[index]), m_map);
      if (clipped.has_value())
      {
        m_draw.Line(clipped->first, clipped->second, _widthPixels, _color);
      }
    }
  }

  /// How much of its colour something at _world keeps: less beyond the middle of a tilted view.
  [[nodiscard]] float Share(CommonLogic::Vec2 _world) const noexcept
  {
    return FarSideShare(m_camera.Depth({_world.x, _world.y}), m_farEdgeDepth);
  }

  /// The shadow on the plane of a mark of _radius drawn over (x, y) at a height z: a disc on the
  /// plane, seen at the tilt, wider than the mark, in its _color and faint. Today every z is zero, so
  /// it lies under the mark and shows round its edge (ADR-021). Looking straight down there is none.
  void Shadow(CommonLogic::Vec2 _world, float _radius, Color _color) const
  {
    if (m_camera.LooksStraightDown())
    {
      return;
    }
    const Point at = ToScreen(_world);
    const float halfWidth = _radius * SHADOW_WIDTH_SHARE;
    const float halfHeight = halfWidth * static_cast<float>(std::sin(m_camera.ElevationRadians()));
    // A capsule as long as the disc is wide and as thick as it is seen deep: an ellipse, near enough.
    m_draw.Line({at.x - (halfWidth - halfHeight), at.y}, {at.x + (halfWidth - halfHeight), at.y}, halfHeight * 2.0f,
                _color.WithAlpha(_color.alpha * SHADOW_STRENGTH));
  }

private:
  [[nodiscard]] Point Shift(Point _local) const noexcept
  {
    return {_local.x + m_map.left, _local.y + m_map.top};
  }

  DrawList& m_draw;
  const NeuronClient::Camera& m_camera;
  Rect m_map;
  double m_farEdgeDepth = 0.0;
};

void DrawShape(DrawList& _draw, MarkShape _shape, Point _center, float _radius, Color _color)
{
  const Rect square = {_center.x - _radius, _center.y - _radius, _center.x + _radius, _center.y + _radius};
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

/// How long light takes from the seat to _where at _now, as a person reads it.
[[nodiscard]] std::wstring LightFromSeat(const SeatFeed& _feed, CommonLogic::Vec2 _where)
{
  const CommonLogic::Vec2 seat = _feed.location.PositionAt(*_feed.system, _feed.now.InSeconds());
  const double seconds = CommonLogic::Distance(seat, _where) / CommonLogic::SPEED_OF_LIGHT_METERS_PER_SECOND;
  return Widen(CommonLogic::FormatDuration(CommonLogic::SimDuration::SecondsRoundedUp(seconds)));
}

/// A moment as the seat screens write one, with its day: "Tue 12:05".
[[nodiscard]] std::wstring Clock(CommonLogic::SimTime _time)
{
  return DayClockText(_time);
}

/// The run starts this long after Monday 00:00 (MvpPlan 3.2).
constexpr CommonLogic::SimDuration START_SINCE_MONDAY = CommonLogic::SimDuration::Hours(RUN_START_HOUR);

/// What a flight says on the map: "bound for Vesper Works, arrives Tue 14:05".
[[nodiscard]] std::wstring Bound(const SeatFeed& _feed, const CommonLogic::Flight& _flight)
{
  return std::format(L"bound for {}, arrives {}", BodyName(*_feed.system, _flight.to), Clock(_flight.arrival));
}

/// The scale: looking straight down, a bar of a round length and the light-time across it; tilted,
/// where a bar would be true in only one direction, what one square of the grid is (D59).
void ShowScale(NeuronClient::Ui& _ui, const Rect& _map, const NeuronClient::Camera& _camera, double _widthMeters, const EclipticGrid& _grid)
{
  const NeuronClient::Theme& theme = _ui.Colors();
  DrawList& draw = _ui.Draw();
  const float spacing = _ui.SpacingPixels();
  const float barY = _map.bottom - spacing * 2.0f;
  if (!_camera.LooksStraightDown())
  {
    if (!_grid.label.empty())
    {
      const std::wstring text = L"Grid squares: " + _grid.label;
      const float height = _ui.Measure(text, _ui.Body(), _map.Width()).height;
      draw.Text(text, _ui.Body(), {_map.left + spacing, barY - height, _map.right, barY}, theme.text);
    }
    return;
  }
  const ScaleBar bar = ScaleBarFor(_widthMeters);
  const float barPixels = _camera.ToPixels(bar.meters);
  draw.Line({_map.left + spacing, barY}, {_map.left + spacing + barPixels, barY}, 2.0f, theme.text);
  draw.Line({_map.left + spacing, barY - spacing}, {_map.left + spacing, barY}, 2.0f, theme.text);
  draw.Line({_map.left + spacing + barPixels, barY - spacing}, {_map.left + spacing + barPixels, barY}, 2.0f, theme.text);
  const float barTextHeight = _ui.Measure(bar.label, _ui.Body(), _map.Width()).height;
  draw.Text(bar.label, _ui.Body(), {_map.left + spacing, barY - spacing - barTextHeight, _map.right, barY - spacing}, theme.text);
}

} // namespace

double MapScreen::Show(NeuronClient::Ui& _ui, const NeuronClient::Rect& _area, const SeatFeed& _feed)
{
  const NeuronClient::Theme& theme = _ui.Colors();
  DrawList& draw = _ui.Draw();
  const float spacing = _ui.SpacingPixels();
  const float target = _ui.TargetPixels();

  // Two rows of buttons above the map: the framings, then the zoom.
  const Rect framingRow = {_area.left, _area.top, _area.right, _area.top + target};
  const Rect zoomRow = {_area.left, framingRow.bottom + spacing * 0.5f, _area.right, framingRow.bottom + spacing * 0.5f + target};
  const Rect map = {_area.left, zoomRow.bottom + spacing, _area.right, std::max(zoomRow.bottom + spacing + 1.0f, _area.bottom)};
  const NeuronClient::Size viewport = {map.Width(), map.Height()};

  if (_feed.view == nullptr || _feed.system == nullptr)
  {
    _ui.Label(map, L"The map has no view to draw yet.", _ui.Body(), theme.mutedText);
    return LONGEST_REDRAW_SECONDS;
  }
  const CommonLogic::StarSystem& system = *_feed.system;
  const CommonLogic::PlaceView& view = *_feed.view;
  const double seconds = _feed.now.InSeconds();
  const bool choosing = !m_choices.empty();

  // ── What is on the map, in Arden's frame ──────────────────────────────────────────────────────
  std::vector<Item> items;
  const float markRadius = _ui.Pixels(MARK_RADIUS_MILLIMETERS);
  const float bodyRadius = _ui.Pixels(BODY_RADIUS_MILLIMETERS);

  for (std::size_t index = 0; index < system.BodyCount(); ++index)
  {
    const CommonLogic::BodyId body{static_cast<std::uint16_t>(index)};
    const CommonLogic::Vec2 position = system.BodyPositionAt(body, seconds);
    Item item;
    item.mark = {MapMarkKind::Body, static_cast<std::uint32_t>(index), {}};
    item.worldMeters = position;
    item.shape = MarkShape::Disc;
    item.color = BODY_COLOR;
    item.radiusPixels = bodyRadius;
    item.name = BodyName(system, body);
    item.detail = std::format(L"{} · {} · light from the seat {}", item.name, Widen(system.GroupAt(system.BodyAt(body).group).name),
                              LightFromSeat(_feed, position));
    items.push_back(std::move(item));
  }

  {
    Item seat;
    seat.mark = {MapMarkKind::Seat, 0, {}};
    seat.worldMeters = _feed.location.PositionAt(system, seconds);
    seat.shape = MarkShape::Seat;
    seat.color = theme.text;
    seat.radiusPixels = markRadius;
    seat.name = L"The seat";
    seat.caption = L"";
    const bool flying = _feed.location.flight.has_value() && _feed.now < _feed.location.flight->arrival;
    seat.detail = flying ? std::format(L"The seat · aboard, {}", Bound(_feed, *_feed.location.flight))
                         : std::format(L"The seat · at {}", BodyName(system, _feed.location.body));
    items.push_back(std::move(seat));
  }

  std::vector<std::optional<CommonLogic::Flight>> plans;
  for (const CommonLogic::ForceReading& reading : view.OwnForces())
  {
    // The brief names the force and the command an order to it is sent to (ADR-016).
    const CommonLogic::BriefForce* named = nullptr;
    if (_feed.brief != nullptr)
    {
      const auto found = std::ranges::find_if(_feed.brief->forces,
                                              [&](const CommonLogic::BriefForce& _force) { return _force.force == reading.report.force; });
      named = found != _feed.brief->forces.end() ? &*found : nullptr;
    }
    const std::optional<CommonLogic::PlaceId> command =
      named != nullptr ? std::optional<CommonLogic::PlaceId>{named->command} : std::nullopt;
    const OwnForcePlace place = PlaceOwnForce(reading, command, view.Orders(), system, _feed.now);

    Item item;
    item.mark = {MapMarkKind::OwnForce, reading.report.force.index, {}};
    item.worldMeters = place.positionMeters;
    item.shape = place.presumed ? MarkShape::Hollow : MarkShape::Square;
    item.color = theme.accent;
    item.radiusPixels = markRadius;
    item.name = named != nullptr ? Widen(named->name) : std::format(L"Force {}", reading.report.force.index);
    item.caption = place.presumed ? L"presumed" : L"";
    std::wstring detail = std::format(L"{} · {} points · as of {}", item.name, reading.report.strengthPoints, Clock(reading.asOf));
    if (place.flight.has_value())
    {
      detail += L" · " + Bound(_feed, *place.flight);
    }
    else
    {
      detail += L" · at " + BodyName(system, place.dockedAt);
    }
    if (place.presumed)
    {
      detail += L" · presumed: an order to it should have landed, and has not been acknowledged";
    }
    item.detail = std::move(detail);
    items.push_back(std::move(item));
    plans.push_back(place.flight);
  }

  std::vector<std::pair<const CommonLogic::Track*, CommonLogic::TrackAssessment>> tracks;
  for (const CommonLogic::Track& track : view.Tracks())
  {
    const CommonLogic::TrackAssessment assessment = view.Assess(track, _feed.now, system);
    const CommonLogic::TrackReading& current = track.Current();
    const TrackLook look = LookOf(assessment.state);

    Item item;
    item.mark = {MapMarkKind::Track, track.contact.index, {}};
    item.worldMeters = assessment.positionMeters;
    item.shape = look.shape;
    item.color = CONTACT_COLOR;
    item.radiusPixels = markRadius;
    item.name = std::format(L"Contact {}", track.contact.index);
    item.caption = TrackCaption(assessment, _feed.now, START_SINCE_MONDAY);
    std::wstring detail = std::format(L"{} · {} · its light left it {}, heard {}", item.name, item.caption, Clock(current.report.lightLeft),
                                      Clock(current.received));
    if (current.report.strengthHighPoints > 0)
    {
      detail += std::format(L" · strength {} to {}", current.report.strengthLowPoints, current.report.strengthHighPoints);
    }
    item.detail = std::move(detail);
    items.push_back(std::move(item));
    tracks.emplace_back(&track, assessment);
  }

  const auto find = [&](const MapMark& _mark) -> const Item*
  {
    const auto found = std::ranges::find_if(items, [&](const Item& _item) { return SameThing(_item.mark, _mark); });
    return found != items.end() ? &*found : nullptr;
  };
  if (m_selected.has_value() && find(*m_selected) == nullptr)
  {
    m_selected.reset();
  }

  // ── The buttons and the input that moves the view ─────────────────────────────────────────────
  if (m_pendingFraming.has_value())
  {
    // Tilted, the plane in view is deeper than the map is tall, by the sine of the tilt.
    const double aspect =
      static_cast<double>(viewport.width) / std::max(1.0, static_cast<double>(viewport.height)) * std::sin(m_camera.ElevationRadians());
    m_camera.Frame(FrameFor(*m_pendingFraming, system, seconds, aspect), system, seconds);
    m_framing = m_pendingFraming;
    m_pendingFraming.reset();
  }

  bool moved = false;
  const std::vector<Rect> framingButtons = NeuronClient::Columns(framingRow, FRAMING_KINDS.size(), spacing * 0.5f);
  for (std::size_t index = 0; index < FRAMING_KINDS.size(); ++index)
  {
    // The framing the view is on is named in the line above the map, not only by its colour.
    if (_ui.Button(NeuronClient::MakeId("map-framing", index), framingButtons[index], FRAMING_NAMES[index]))
    {
      m_pendingFraming = FRAMING_KINDS[index];
    }
  }
  const std::vector<Rect> zoomButtons = NeuronClient::Columns(zoomRow, 4, spacing * 0.5f);
  const Point middle = {viewport.width * 0.5f, viewport.height * 0.5f};
  if (_ui.Button(NeuronClient::MakeId("map-zoom-in"), zoomButtons[0], L"Zoom in"))
  {
    m_camera.Zoom(BUTTON_ZOOM_FACTOR, middle, viewport, system, seconds);
    moved = true;
  }
  if (_ui.Button(NeuronClient::MakeId("map-zoom-out"), zoomButtons[1], L"Zoom out"))
  {
    m_camera.Zoom(1.0 / BUTTON_ZOOM_FACTOR, middle, viewport, system, seconds);
    moved = true;
  }
  // The button names what it does: "Flat" looks straight down, "Tilt" goes back (D59).
  if (_ui.Button(NeuronClient::MakeId("map-flat"), zoomButtons[2], m_camera.Flat() ? L"Tilt" : L"Flat"))
  {
    m_camera.SetFlat(!m_camera.Flat());
  }
  if (const Item* selected = m_selected.has_value() ? find(*m_selected) : nullptr; selected != nullptr)
  {
    if (_ui.Button(NeuronClient::MakeId("map-centre"), zoomButtons[3], L"Centre on it"))
    {
      m_camera.CenterOn(selected->worldMeters, system, seconds);
      moved = true;
    }
  }

  const auto local = [&](Point _window) { return Point{_window.x - map.left, _window.y - map.top}; };
  std::optional<Point> tap;
  for (const NeuronClient::InputEvent& event : _ui.Input())
  {
    switch (event.kind)
    {
    case NeuronClient::InputKind::Wheel:
      if (map.Contains(event.position) && !choosing)
      {
        m_camera.Wheel(event.wheelNotches, local(event.position), viewport, system, seconds);
        moved = true;
      }
      break;
    case NeuronClient::InputKind::PanStart:
      m_panning = map.Contains(event.position) && !choosing;
      break;
    case NeuronClient::InputKind::Pan:
      if (m_panning)
      {
        m_camera.Pan(event.delta, viewport, system, seconds);
        moved = true;
      }
      break;
    case NeuronClient::InputKind::Pinch:
      if (map.Contains(event.position) && !choosing)
      {
        m_camera.Pan(event.delta, viewport, system, seconds);
        m_camera.Zoom(static_cast<double>(event.pinchScale), local(event.position), viewport, system, seconds);
        moved = true;
      }
      break;
    case NeuronClient::InputKind::PanEnd:
    case NeuronClient::InputKind::Cancel:
      m_panning = false;
      break;
    case NeuronClient::InputKind::Tap:
      tap = event.position;
      break;
    case NeuronClient::InputKind::Press:
    case NeuronClient::InputKind::LongPress:
    case NeuronClient::InputKind::KeyDown:
      break;
    }
  }
  if (moved)
  {
    m_framing.reset();
  }
  m_camera.Settle(system, seconds);
  const NeuronClient::Camera camera = m_camera.CameraAt(system, seconds, viewport);
  const Painter paint(draw, camera, map);

  // ── The map, back to front: the grid, orbits, Arden, plans and tracks' geometry, then the marks ──
  const EclipticGrid grid = GridFor(camera);
  for (const GridStroke& stroke : grid.strokes)
  {
    draw.Line({stroke.from.x + map.left, stroke.from.y + map.top}, {stroke.to.x + map.left, stroke.to.y + map.top}, 1.0f,
              GRID_COLOR.WithAlpha(GRID_COLOR.alpha * stroke.share));
  }
  for (std::size_t index = 0; index < system.GroupCount(); ++index)
  {
    const CommonLogic::BoundGroup& group = system.GroupAt(CommonLogic::GroupId{static_cast<std::uint16_t>(index)});
    paint.Circle({}, group.orbit.radiusMeters, 1.0f, theme.mutedText.WithAlpha(0.5f));
  }
  if (const Point star = paint.ToScreen({}); paint.Shows(star))
  {
    // Arden is its own light: a sphere lit from the viewer, darker at its rim.
    draw.FillSphere(star, _ui.Pixels(STAR_RADIUS_MILLIMETERS), STAR_COLOR, 0.0f, 0.0f, 1.0f);
  }

  for (const std::optional<CommonLogic::Flight>& plan : plans)
  {
    if (plan.has_value())
    {
      const FlightEnds ends = EndsOf(*plan, system, seconds);
      paint.Line(ends.fromMeters, ends.toMeters, 1.5f, theme.accent.WithAlpha(0.6f * paint.Share(ends.toMeters)));
    }
  }

  double fastest = 0.0;
  for (std::size_t index = 0; index < system.GroupCount(); ++index)
  {
    fastest = std::max(fastest, system.GroupAt(CommonLogic::GroupId{static_cast<std::uint16_t>(index)}).orbit.SpeedMetersPerSecond());
  }
  for (const auto& [track, assessment] : tracks)
  {
    const CommonLogic::TrackReport& report = track->Current().report;
    const TrackLook look = LookOf(assessment.state);
    const double age = std::max(0.0, (_feed.now - report.lightLeft).InSeconds());
    fastest = std::max(fastest, TrackSpeedMetersPerSecond(report, assessment, _feed.now));
    const float share = paint.Share(assessment.positionMeters);
    const auto contact = [&](float _alpha) { return CONTACT_COLOR.WithAlpha(_alpha * share); };
    if (look.course)
    {
      if (assessment.stopMeters.has_value() && assessment.stopTime.has_value() && *assessment.stopTime > _feed.now)
      {
        paint.Line(assessment.positionMeters, *assessment.stopMeters, 1.5f, contact(0.8f));
      }
      else
      {
        const CommonLogic::Vec2 velocity = report.velocityMetersPerSecond + report.accelerationMetersPerSecondSquared * age;
        const double speed = velocity.Length();
        const Point at = paint.ToScreen(assessment.positionMeters);
        if (speed > 0.0 && paint.Shows(at))
        {
          // Its course as projected: the way a point a view's width ahead of it is drawn.
          const Point toward = paint.ToScreen(assessment.positionMeters + velocity * (m_camera.WidthMeters() / speed));
          const float dx = toward.x - at.x;
          const float dy = toward.y - at.y;
          const float length = std::sqrt(dx * dx + dy * dy);
          if (length > 0.0f)
          {
            const float tick = _ui.Pixels(COURSE_TICK_MILLIMETERS);
            draw.Line(at, {at.x + dx / length * tick, at.y + dy / length * tick}, 1.5f, contact(0.8f));
          }
        }
      }
    }
    if (look.corridor)
    {
      paint.Line(report.positionMeters, assessment.positionMeters, 1.0f, contact(0.8f));
      const CommonLogic::Vec2 along = assessment.positionMeters - report.positionMeters;
      const double length = along.Length();
      if (length > 0.0 && camera.ToPixels(assessment.uncertaintyMeters) >= 1.0f)
      {
        const CommonLogic::Vec2 across = CommonLogic::Vec2{-along.y, along.x} * (assessment.uncertaintyMeters / length);
        paint.Line(report.positionMeters, assessment.positionMeters + across, 1.0f, contact(0.45f));
        paint.Line(report.positionMeters, assessment.positionMeters - across, 1.0f, contact(0.45f));
      }
    }
    if (look.bound && assessment.uncertaintyMeters > 0.0)
    {
      paint.Circle(assessment.positionMeters, assessment.uncertaintyMeters, 1.0f, contact(0.6f), contact(0.08f));
    }
  }
  for (const std::optional<CommonLogic::Flight>& plan : plans)
  {
    if (plan.has_value())
    {
      fastest = std::max(fastest, plan->PeakSpeedMetersPerSecond());
    }
  }

  // The marks, each with its 9 mm target, the farthest first so that a nearer one is drawn over it.
  // Of those off the map none is drawn or touched.
  for (Item& item : items)
  {
    item.share = paint.Share(item.worldMeters);
  }
  std::ranges::stable_sort(items,
                           [&](const Item& _a, const Item& _b) {
                             return camera.Depth({_a.worldMeters.x, _a.worldMeters.y}) > camera.Depth({_b.worldMeters.x, _b.worldMeters.y});
                           });
  std::vector<MapMark> marks;
  std::optional<MapMark> activated;
  for (Item& item : items)
  {
    const Point at = paint.ToScreen(item.worldMeters);
    item.mark.center = at;
    if (!paint.Shows(at))
    {
      continue;
    }
    marks.push_back(item.mark);
    // The kit's mark takes the touch and draws the focus; the shape over it says what it is.
    if (_ui.Mark(IdOf(item.mark), at, item.radiusPixels, Color{0.0f, 0.0f, 0.0f, 0.0f}))
    {
      activated = item.mark;
    }
    const Color color = item.color.WithAlpha(item.color.alpha * item.share);
    if (item.mark.kind == MapMarkKind::Body)
    {
      // A body is a sphere lit from Arden, at the middle of the system (D59).
      const CommonLogic::Vec2 toArden = CommonLogic::Vec2{} - item.worldMeters;
      const NeuronClient::ViewVector light = camera.ToView(toArden.x, toArden.y, 0.0);
      draw.FillSphere(at, item.radiusPixels, color, static_cast<float>(light.right), static_cast<float>(light.up),
                      static_cast<float>(light.toward));
    }
    else
    {
      paint.Shadow(item.worldMeters, item.radiusPixels, color);
      DrawShape(draw, item.shape, at, item.radiusPixels, color);
    }
    if (m_selected.has_value() && SameThing(*m_selected, item.mark))
    {
      draw.StrokeCircle(at, item.radiusPixels * 2.2f, 2.0f, theme.focus);
    }
  }

  // A touch is matched against the marks of the frame it was made on, as the kit's own targets are.
  if (!choosing)
  {
    if (tap.has_value() && map.Contains(*tap))
    {
      const std::vector<std::size_t> under = MarksUnder(m_marks, *tap, target);
      if (under.size() > 1)
      {
        for (const std::size_t index : under)
        {
          m_choices.push_back(m_marks[index]);
        }
      }
      else if (under.size() == 1)
      {
        m_selected = m_marks[under.front()];
      }
      else if (!activated.has_value())
      {
        m_selected.reset();
      }
    }
    else if (activated.has_value())
    {
      m_selected = activated; // Enter on a mark the keys gave the focus to
    }
  }
  m_marks = std::move(marks);

  // ── Labels: each mark's name, and for a ship or a track what it is doing ─────────────────────────
  {
    std::vector<std::optional<Point>> bodyPoints(system.BodyCount());
    std::vector<MapLabel> labels;
    std::vector<std::wstring> texts;
    for (const Item& item : items)
    {
      if (!paint.Shows(item.mark.center))
      {
        continue;
      }
      if (item.mark.kind == MapMarkKind::Body)
      {
        bodyPoints[item.mark.index] = item.mark.center;
        continue;
      }
      MapLabel label;
      label.leftPixels = item.mark.center.x - item.radiusPixels;
      label.rightPixels = item.mark.center.x + item.radiusPixels;
      label.centerYPixels = item.mark.center.y;
      label.halfHeightPixels = item.radiusPixels;
      labels.push_back(std::move(label));
      texts.push_back(item.caption.empty() ? item.name : item.name + L" · " + item.caption);
    }
    // Tracks and ships first, so that where there is room for only one, it goes to them.
    const std::size_t markLabels = labels.size();
    for (MapLabel& label : LabelBodies(system, bodyPoints, bodyRadius, target))
    {
      texts.push_back(Widen(label.text));
      labels.push_back(std::move(label));
    }
    std::vector<NeuronClient::Size> sizes;
    sizes.reserve(texts.size());
    for (const std::wstring& text : texts)
    {
      const NeuronClient::Size measured = _ui.Measure(text, _ui.Body(), map.Width());
      // A pixel to spare, so that the layout does not wrap a line measured to fit exactly.
      sizes.push_back({std::ceil(measured.width) + 1.0f, measured.height});
    }
    // Every drawn mark, and Arden, is something a label must not cover (ADR-021).
    std::vector<Rect> markRects;
    markRects.reserve(items.size() + 1);
    for (const Item& item : items)
    {
      if (paint.Shows(item.mark.center))
      {
        markRects.push_back(
          Rect{item.mark.center.x, item.mark.center.y, item.mark.center.x, item.mark.center.y}.Inflated(item.radiusPixels));
      }
    }
    if (const Point star = paint.ToScreen({}); paint.Shows(star))
    {
      markRects.push_back(Rect{star.x, star.y, star.x, star.y}.Inflated(_ui.Pixels(STAR_RADIUS_MILLIMETERS)));
    }
    // A label with no room is not drawn, and its mark keeps its target, so a tap still names it
    // (Interface.md 8.3): on the map that is a choice, not a defect.
    const NeuronClient::LabelPlacement placed = NeuronClient::PlaceLabels(markRects, labels, sizes, markRadius, map);
    for (std::size_t index = 0; index < labels.size(); ++index)
    {
      const std::optional<Rect>& rect = placed.rects[index];
      if (rect.has_value())
      {
        draw.Text(texts[index], _ui.Body(), *rect, index < markLabels ? theme.text : theme.mutedText);
      }
    }
  }

  // ── The scale, the line above the map, and the chooser over everything ─────────────────────────
  ShowScale(_ui, map, camera, m_camera.WidthMeters(), grid);

  std::wstring status;
  if (const Item* selected = m_selected.has_value() ? find(*m_selected) : nullptr; selected != nullptr)
  {
    status = selected->detail;
  }
  else
  {
    status =
      std::format(L"{} · {}", Clock(_feed.now),
                  m_framing.has_value() ? std::wstring(FRAMING_NAMES[static_cast<std::size_t>(*m_framing)]) : std::wstring(L"Free zoom"));
    if (m_camera.Followed().has_value())
    {
      status += L" · moving with " + Widen(system.GroupAt(*m_camera.Followed()).name);
    }
  }
  _ui.Label({map.left + spacing, map.top + spacing, map.right - spacing, map.bottom}, status, _ui.Body(), theme.text);

  if (!m_choices.empty())
  {
    const float width = std::min(map.Width() - 2.0f * spacing, _ui.Pixels(CHOOSER_WIDTH_MILLIMETERS));
    const float rowStep = target + spacing * 0.5f;
    const float heading = _ui.Measure(L"Which one?", _ui.Heading(), width).height;
    const float height = std::min(map.Height(), heading + spacing * 2.0f + rowStep * static_cast<float>(m_choices.size() + 1));
    const Point center = map.Center();
    const Rect panel = {center.x - width * 0.5f, center.y - height * 0.5f, center.x + width * 0.5f, center.y + height * 0.5f};
    _ui.Panel(panel);
    float top = panel.top + spacing;
    top += _ui.Label({panel.left + spacing, top, panel.right - spacing, panel.bottom}, L"Which one?", _ui.Heading(), theme.text) +
           spacing * 0.5f;
    std::optional<MapMark> chosen;
    bool close = _ui.EscapePressed();
    for (std::size_t index = 0; index < m_choices.size() && top + target <= panel.bottom; ++index)
    {
      const Item* item = find(m_choices[index]);
      const std::wstring label = item != nullptr ? (item->caption.empty() ? item->name : item->name + L" · " + item->caption) : L"(gone)";
      if (_ui.Button(NeuronClient::ChildId(NeuronClient::MakeId("map-choice"), index),
                     {panel.left + spacing, top, panel.right - spacing, top + target}, label) &&
          item != nullptr)
      {
        chosen = m_choices[index];
      }
      top += rowStep;
    }
    if (top + target <= panel.bottom + spacing &&
        _ui.Button(NeuronClient::MakeId("map-choice-close"), {panel.left + spacing, top, panel.right - spacing, top + target}, L"Close"))
    {
      close = true;
    }
    if (chosen.has_value())
    {
      m_selected = chosen;
      close = true;
    }
    if (close)
    {
      m_choices.clear();
    }
  }
  else if (_ui.EscapePressed())
  {
    m_selected.reset();
  }

  return MapRedrawSeconds(fastest, camera.PixelsPerUnit());
}

} // namespace GameApp
