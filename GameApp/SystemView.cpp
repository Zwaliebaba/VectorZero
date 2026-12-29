#include "pch.h"

#include "SystemView.h"

#include "BaseArt.h"
#include "BaseModel.h"
#include "BodyCard.h"
#include "Flight.h"
#include "LightDelay.h"
#include "MapCaption.h"
#include "MapTransit.h"
#include "OpportunityRail.h"
#include "RaidRail.h"
#include "SeatText.h"
#include "Trip.h"
#include "Tuning.h"
#include "Units.h"

#include <algorithm>
#include <array>
#include <cmath>
#include <cstddef>
#include <cstdint>
#include <cwctype>
#include <format>
#include <iterator>
#include <limits>
#include <numbers>
#include <optional>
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

/// The star counts as neither before nor behind the side-on view within this share of its distance.
constexpr double SIDE_ON_TOLERANCE = 0.05;
/// The home group's view is fitted on its discs with this much round them, in this many passes, as
/// the drawn sizes follow the scale; seen up the line of its moons only when that parts them this
/// much better than side-on (D203).
constexpr double HOME_FIT_MARGIN = 1.12;
constexpr int HOME_FIT_PASSES = 4;
constexpr double UP_THE_LINE_PREFERENCE = 1.1;
/// And widened by this factor, at most this many times, until every disc is clear in the view.
constexpr double HOME_WIDEN_FACTOR = 1.1;
constexpr int HOME_WIDEN_STEPS = 16;
/// The first visit's composition is worked out at the launch, for the glide onto the base, and again when
/// the map is first opened this much later: the moons have moved on, and the line it is turned to with them.
constexpr double OPENING_STALE_SECONDS = 3'600.0;
/// The home group's first guess has this much round its widest orbit.
constexpr double HOME_GROUP_MARGIN = 1.3;

constexpr NeuronClient::WidgetId LEGEND_POPOVER = NeuronClient::MakeId("system-view-legend");

/// The tags of 2.18: the name in capitals, about 2.9 mm, a line beneath, about 2.3 mm, and at the left
/// a diamond for a place or a thin bar for a ship or a contact.
constexpr double TAG_NAME_MILLIMETERS = 2.9;
constexpr double TAG_LINE_MILLIMETERS = 2.3;
constexpr double TAG_BAR_MILLIMETERS = 0.35;
constexpr double TAG_TEXT_INSET_MILLIMETERS = 3.0;
constexpr float TAG_BAR_INSET_SHARE = 0.55f;
constexpr double TAG_DIAMOND_CENTER_MILLIMETERS = 1.15;
constexpr double TAG_DIAMOND_HALF_MILLIMETERS = 0.95;
constexpr float TAG_DIAMOND_CENTER_SHARE = 0.54f; // down the name's line
/// The overlays are the theme's flat tokens, never a literal (AC-20, D223): the name in `text`, the line
/// in `mutedText`, the diamond in `accent` and the bar in its mark's colour at this much, so amber keeps
/// meaning "requires attention".
constexpr float TAG_BAR_ALPHA = 0.70f;
/// A framed tag (M54): a plate of the ground, an edge in its subject's colour, and its sign at the left.
constexpr float FRAME_PLATE_ALPHA = 0.80f;
constexpr float FRAME_EDGE_ALPHA = 0.75f;
constexpr double FRAME_EDGE_MILLIMETERS = 0.16;
constexpr double FRAME_CORNER_MILLIMETERS = 0.8;
constexpr double FRAME_SIGN_CENTER_MILLIMETERS = 4.1;
constexpr double FRAME_SIGN_RADIUS_MILLIMETERS = 1.5;
constexpr double FRAME_WORDS_LEFT_MILLIMETERS = 7.8;
constexpr double SIGN_STROKE_MILLIMETERS = 0.2;
/// Tag text stands on a dark halo of the theme's `background`, this wide and this opaque (AC-11), so it
/// reads over a star, a cloud or the corona. A halo is the text drawn round itself at this many offsets.
constexpr double TEXT_HALO_MILLIMETERS = 0.3;
constexpr float TEXT_HALO_ALPHA = 0.82f;
constexpr int TEXT_HALO_COPIES = 8;
/// An orbit is a hairline in `accent` (M41), at most this opaque where it is farthest off and where it is
/// nearest, in this many steps between: the plane's tilt read off the rings.
constexpr float RING_FAR_ALPHA = 0.22f;
constexpr float RING_NEAR_ALPHA = 0.66f;
constexpr int RING_SHADES = 12;
constexpr double RING_WIDTH_MILLIMETERS = 0.12;
constexpr float RING_LEAST_CHORD_PIXELS = 4.0f;
/// The arc of its orbit a body has just run, brightest at the body (M55): this long, in this many parts,
/// a line in a faint glow, this far clear of the disc, and farther of the home mark round it.
constexpr double TRAIL_RADIANS = 1.25;
constexpr int TRAIL_PARTS = 72;
constexpr double TRAIL_WIDTH_MILLIMETERS = 0.26;
constexpr double TRAIL_GLOW_MILLIMETERS = 0.9;
constexpr float TRAIL_ALPHA = 0.85f;
constexpr float TRAIL_GLOW_ALPHA = 0.10f;
constexpr double TRAIL_CLEAR_MILLIMETERS = 0.8;
constexpr double TRAIL_CLEAR_OF_HOME_MILLIMETERS = 3.0;
/// The light layer (M56): each ring in this many pieces, every other one drawn, and its words at the
/// first clear of this many places round it, a step apart, out from its top.
constexpr int LIGHT_RING_PIECES = 240;
constexpr double LIGHT_RING_DASH_SHARE = 1.1; // of a piece
constexpr double LIGHT_RING_WIDTH_MILLIMETERS = 0.24;
constexpr float LIGHT_RING_ALPHA = 0.62f;
constexpr int LIGHT_RING_WORD_TRIES = 48;
constexpr double LIGHT_RING_WORD_STEP_RADIANS = 0.13;
constexpr double LIGHT_RING_WORD_ROOM_MILLIMETERS = 1.0;
/// A ship's course (D411): its glow, its line flown and to fly, wider once chosen, and the chevrons along
/// what is left of it that say which way it goes.
constexpr double COURSE_GLOW_MILLIMETERS = 1.6;
constexpr double COURSE_DASH_MILLIMETERS = 1.1;
constexpr double COURSE_FLOWN_MILLIMETERS = 0.26;
constexpr double COURSE_AHEAD_MILLIMETERS = 0.30;
constexpr double COURSE_AHEAD_CHOSEN_MILLIMETERS = 0.42;
constexpr double COURSE_CHEVRON_EVERY_MILLIMETERS = 17.0;
constexpr double COURSE_CHEVRON_MILLIMETERS = 1.1;
constexpr double COURSE_CHEVRON_STROKE_MILLIMETERS = 0.34;
/// A body too small to draw is a point with a ring round it (2.18).
constexpr float POINT_ALPHA = 0.90f;
constexpr float POINT_RING_ALPHA = 0.45f;
constexpr float POINT_RING_SHARE = 2.6f;
/// The map's sky is drawn this bright: the first view looks at a brighter part of the band than it did
/// at 55 degrees of tilt, and its clouds stay within AC-6.
constexpr float SKY_SHARE = 0.94f;
/// The star's light, warm, rising from the edge it lies beyond when it is off the view: a wide faint
/// glow, one under half as wide and a small bright one, each a share of the view's smaller side, about a point
/// this share of the way beyond the edge; faint enough that a body standing in it is never darker than
/// its sky (AC-9, ADR-052).
struct EdgeLight
{
  float share;
  Color color;
};
constexpr std::array EDGE_LIGHTS = {EdgeLight{1.15f, {1.0f, 0.50f, 0.20f, 0.05f}}, EdgeLight{0.44f, {1.0f, 0.62f, 0.30f, 0.09f}},
                                    EdgeLight{0.12f, {1.0f, 0.82f, 0.58f, 0.26f}}};
constexpr float EDGE_LIGHT_BEYOND_SHARE = 0.06f;
/// The star in the legend's sample: the world's colour, not an overlay's.
constexpr Color STAR_SAMPLE_COLOR = {1.0f, 0.839f, 0.588f, 1.0f};
constexpr double MARK_RADIUS_MILLIMETERS = 1.4;
// A ship parked at a body (D412): its orbit's radius beyond the disc's, in mark radii; where on it the
// first ship stands, up and to the right, and how far round each next one stands; and the trail of its
// orbit drawn behind it, fading in parts.
constexpr float PARKING_RADII = 2.2f;
constexpr float PARKING_ANGLE = -0.8f;
constexpr float PARKING_STEP = 0.6f;
constexpr float PARKING_TRAIL_RADIANS = 1.1f;
constexpr int PARKING_TRAIL_PARTS = 3;
constexpr std::size_t PARKING_TRAIL_SAMPLES = 8;
constexpr double EDGE_INSET_MILLIMETERS = 3.0;
constexpr double LEGEND_WIDTH_MILLIMETERS = 75.0;
/// A far place keeps this much of its light and its tag this much of its colour (D176, as the flat map).
constexpr float FAR_FADE = 0.42f;
constexpr float FAR_ALPHA = 0.75f;
constexpr float FAR_TAG_ALPHA = 0.65f;
/// A pointer at the edge tries this many places along it, either side of its own.
constexpr int EDGE_TRIES = 21;
/// A compact pointer whose edge is all drawn over tries this many rows in from it (D204).
constexpr int EDGE_COMPACT_ROWS = 6;
/// A halo where there is air to make one (D194, D196), past a disc this large.
constexpr double HALO_LEAST_MILLIMETERS = 2.4;
constexpr float HALO_SCALE = 1.18f;
/// A ring is drawn as a polyline of this many chords.
constexpr int CIRCLE_SAMPLES = 96;

[[nodiscard]] std::wstring Upper(std::wstring _text)
{
  std::ranges::transform(_text, _text.begin(), [](wchar_t _c) { return static_cast<wchar_t>(std::towupper(_c)); });
  return _text;
}

/// A ship's tag line in flight (C-03, P-03): "to Veil · lands 23:06", the hour as the seat's clocks give it.
[[nodiscard]] std::wstring BoundLine(const CommonLogic::StarSystem& _system, CommonLogic::BodyId _to, CommonLogic::SimTime _lands,
                                     const SeatFeed& _feed)
{
  const std::wstring place = _to.index < _system.BodyCount() ? Widen(_system.BodyAt(_to).name) : std::wstring(L"?");
  return std::format(L"to {} · lands {}", place, ClockText(_lands, _feed.now, _feed.startSinceMonday));
}

/// A shadow's or a scout's tag line on its trip (D415): "shadowing UNKNOWN SHIPS · back 21:40", the
/// contact by its tag on the map, or "scouting Veil · back 21:40".
[[nodiscard]] std::wstring TripLine(const CommonLogic::Trip& _trip, const std::wstring& _contact, const CommonLogic::StarSystem& _system,
                                    const SeatFeed& _feed)
{
  const std::wstring back = ClockText(_trip.lands, _feed.now, _feed.startSinceMonday);
  if (_trip.kind == CommonLogic::TripKind::Shadow)
  {
    return std::format(L"shadowing {} · back {}", _contact, back);
  }
  const std::wstring place = _trip.subject < _system.BodyCount() ? Widen(_system.BodyAt(CommonLogic::BodyId{_trip.subject}).name) : L"?";
  return std::format(L"scouting {} · back {}", place, back);
}

[[nodiscard]] std::wstring Lower(std::wstring _text)
{
  std::ranges::transform(_text, _text.begin(), [](wchar_t _c) { return static_cast<wchar_t>(std::towlower(_c)); });
  return _text;
}

[[nodiscard]] bool SameThing(const MapMark& _a, const MapMark& _b) noexcept
{
  return _a.kind == _b.kind && _a.index == _b.index;
}

[[nodiscard]] MapSubject SubjectOf(const MapMark& _mark) noexcept
{
  switch (_mark.kind)
  {
  case MapMarkKind::Track:
    return MapSubject::OfContact(CommonLogic::ForceId{static_cast<std::uint16_t>(_mark.index)});
  case MapMarkKind::OwnForce:
    return MapSubject::OfForce(CommonLogic::ForceId{static_cast<std::uint16_t>(_mark.index)});
  case MapMarkKind::Body:
    return MapSubject::OfBody(CommonLogic::BodyId{static_cast<std::uint16_t>(_mark.index)});
  case MapMarkKind::Primary:
    return {MapSubject::Kind::Group, _mark.index};
  case MapMarkKind::Fleet:
    return MapSubject::OfShip(_mark.index);
  case MapMarkKind::Seat:
  case MapMarkKind::Star:
    break;
  }
  return MapSubject::OfSeat();
}

/// The view basis a body's surface is laid on: the body's frame is the world's turned so that its
/// pole, the plane's normal, is its y (ADR-045), and each of the camera's axes is given in it.
[[nodiscard]] NeuronClient::ViewBasis BodyBasis(const NeuronClient::PerspectiveCamera& _camera) noexcept
{
  const auto inBody = [](NeuronClient::WorldVector _axis)
  { return std::array{static_cast<float>(_axis.x), static_cast<float>(_axis.z), static_cast<float>(-_axis.y)}; };
  return {inBody(_camera.Right()), inBody(_camera.Up()), inBody(_camera.Toward())};
}

/// The backdrop's basis: the camera's axes in the world, so that the sky turns and tilts with it and
/// does not move with a pan (2.18).
[[nodiscard]] NeuronClient::ViewBasis SkyBasis(const NeuronClient::PerspectiveCamera& _camera) noexcept
{
  const auto inWorld = [](NeuronClient::WorldVector _axis)
  { return std::array{static_cast<float>(_axis.x), static_cast<float>(_axis.y), static_cast<float>(_axis.z)}; };
  return {inWorld(_camera.Right()), inWorld(_camera.Up()), inWorld(_camera.Toward())};
}

/// Draws the plane's world-space lines through the camera, cut at the camera's near side in the world
/// and clipped to the view before anything is narrowed (ADR-017's rule).
class PlanePainter
{
public:
  PlanePainter(DrawList& _draw, const NeuronClient::PerspectiveCamera& _camera, const Rect& _map)
    : m_draw(_draw),
      m_camera(_camera),
      m_map(_map),
      m_nearest(_camera.Distance() * 1.0e-3)
  {
  }

  /// The pixel of the window _world is drawn at, while it is in front of the camera.
  [[nodiscard]] std::optional<Point> ToWindow(CommonLogic::Vec2 _world) const noexcept
  {
    const NeuronClient::Projected drawn = m_camera.Project({_world.x, _world.y, 0.0});
    if (drawn.depth <= m_nearest)
    {
      return std::nullopt;
    }
    return Point{drawn.pixel.x + m_map.left, drawn.pixel.y + m_map.top};
  }

  /// The part of the segment from _from to _to in front of the camera and in the view, in the window.
  [[nodiscard]] std::optional<std::pair<Point, Point>> Segment(CommonLogic::Vec2 _from, CommonLogic::Vec2 _to) const noexcept
  {
    NeuronClient::Projected from = m_camera.Project({_from.x, _from.y, 0.0});
    NeuronClient::Projected to = m_camera.Project({_to.x, _to.y, 0.0});
    if (from.depth <= m_nearest && to.depth <= m_nearest)
    {
      return std::nullopt;
    }
    // Depth is linear along a segment of the world, so the cut at the near side is exact.
    if (from.depth <= m_nearest)
    {
      const double share = (m_nearest - from.depth) / (to.depth - from.depth);
      const CommonLogic::Vec2 cut = _from + (_to - _from) * share;
      from = m_camera.Project({cut.x, cut.y, 0.0});
    }
    else if (to.depth <= m_nearest)
    {
      const double share = (m_nearest - to.depth) / (from.depth - to.depth);
      const CommonLogic::Vec2 cut = _to + (_from - _to) * share;
      to = m_camera.Project({cut.x, cut.y, 0.0});
    }
    return NeuronClient::ClipToRect({from.pixel.x + m_map.left, from.pixel.y + m_map.top},
                                    {to.pixel.x + m_map.left, to.pixel.y + m_map.top}, m_map);
  }

  void Line(CommonLogic::Vec2 _from, CommonLogic::Vec2 _to, float _width, Color _color) const
  {
    if (const auto segment = Segment(_from, _to); segment.has_value())
    {
      m_draw.Line(segment->first, segment->second, _width, _color);
    }
  }

  void Dashed(CommonLogic::Vec2 _from, CommonLogic::Vec2 _to, float _dash, Color _color, float _width = 1.2f) const
  {
    const auto segment = Segment(_from, _to);
    if (!segment.has_value())
    {
      return;
    }
    const float dx = segment->second.x - segment->first.x;
    const float dy = segment->second.y - segment->first.y;
    const float length = std::hypot(dx, dy);
    if (length < 0.01f)
    {
      return;
    }
    const float step = std::max(3.0f, _dash);
    const auto dashes = static_cast<int>(std::ceil(length / (step * 1.8f)));
    for (int dash = 0; dash < dashes; ++dash)
    {
      const float start = static_cast<float>(dash) * step * 1.8f;
      const float end = std::min(length, start + step);
      m_draw.Line({segment->first.x + dx * start / length, segment->first.y + dy * start / length},
                  {segment->first.x + dx * end / length, segment->first.y + dy * end / length}, _width, _color);
    }
  }

  /// A circle of _radiusMeters about _center on the plane.
  void Circle(CommonLogic::Vec2 _center, double _radiusMeters, float _width, Color _color) const
  {
    CommonLogic::Vec2 previous = _center + CommonLogic::Vec2{_radiusMeters, 0.0};
    for (int sample = 1; sample <= CIRCLE_SAMPLES; ++sample)
    {
      const double angle = 2.0 * std::numbers::pi * static_cast<double>(sample) / CIRCLE_SAMPLES;
      const CommonLogic::Vec2 next = _center + CommonLogic::Vec2{_radiusMeters * std::cos(angle), _radiusMeters * std::sin(angle)};
      Line(previous, next, _width, _color);
      previous = next;
    }
  }

private:
  DrawList& m_draw;
  const NeuronClient::PerspectiveCamera& m_camera;
  const Rect& m_map;
  double m_nearest;
};

/// Where a pointer to something off the view stands: on the edge, inset, along the line from the
/// middle of the view toward it.
[[nodiscard]] Point EdgePoint(const NeuronClient::PerspectiveCamera& _camera, CommonLogic::Vec2 _world, const Rect& _map, float _inset)
{
  const NeuronClient::Projected drawn = _camera.Project({_world.x, _world.y, 0.0});
  const float middleX = _map.Width() * 0.5f;
  const float middleY = _map.Height() * 0.5f;
  float dx = drawn.pixel.x - middleX;
  float dy = drawn.pixel.y - middleY;
  if (drawn.depth <= 0.0)
  {
    // Behind the camera the projection turns the direction round.
    const NeuronClient::ViewVector toward = _camera.ToView(_world.x - _camera.Focus().x, _world.y - _camera.Focus().y, 0.0);
    dx = static_cast<float>(toward.right);
    dy = static_cast<float>(-toward.up);
  }
  const float reach = std::max({std::abs(dx) / std::max(middleX - _inset, 1.0f), std::abs(dy) / std::max(middleY - _inset, 1.0f), 1e-6f});
  return {_map.left + middleX + dx / reach, _map.top + middleY + dy / reach};
}

[[nodiscard]] bool Overlaps(const Rect& _a, const Rect& _b) noexcept
{
  return _a.left < _b.right && _b.left < _a.right && _a.top < _b.bottom && _b.top < _a.bottom;
}

/// A diamond _half high and wide from its middle, filled at its heart or open: a place told of live, or by
/// a report (M54).
void DrawDiamond(DrawList& _draw, Point _at, float _half, bool _filled, float _stroke, Color _color)
{
  const std::array corners = {Point{_at.x, _at.y - _half}, Point{_at.x + _half, _at.y}, Point{_at.x, _at.y + _half},
                              Point{_at.x - _half, _at.y}};
  for (std::size_t each = 0; each < corners.size(); ++each)
  {
    _draw.Line(corners[each], corners[(each + 1) % corners.size()], _stroke, _color);
  }
  if (_filled)
  {
    _draw.FillCircle(_at, _half * 0.5f, _color);
  }
}

/// A disc a ring is cut at: its centre and its radius, in pixels.
struct Cover
{
  Point center;
  float radiusPixels;
};

/// The pieces of the segment from _from to _to outside every one of _covers, as fractions along it,
/// in order, into _out (AC-19: a ring is drawn over the world, and stops where a body stands on it).
void Uncovered(Point _from, Point _to, std::span<const Cover> _covers, std::vector<std::pair<float, float>>& _out)
{
  _out.clear();
  const float dx = _to.x - _from.x;
  const float dy = _to.y - _from.y;
  const float a = dx * dx + dy * dy;
  std::vector<std::pair<float, float>> inside;
  if (a > 0.0f)
  {
    for (const Cover& cover : _covers)
    {
      const float ox = _from.x - cover.center.x;
      const float oy = _from.y - cover.center.y;
      const float b = ox * dx + oy * dy;
      const float c = ox * ox + oy * oy - cover.radiusPixels * cover.radiusPixels;
      const float root = b * b - a * c;
      if (cover.radiusPixels <= 0.0f || root <= 0.0f)
      {
        continue;
      }
      const float half = std::sqrt(root);
      const float enter = std::max((-b - half) / a, 0.0f);
      const float leave = std::min((-b + half) / a, 1.0f);
      if (enter < leave)
      {
        inside.emplace_back(enter, leave);
      }
    }
  }
  std::ranges::sort(inside);
  float at = 0.0f;
  for (const auto& [enter, leave] : inside)
  {
    if (enter > at)
    {
      _out.emplace_back(at, enter);
    }
    at = std::max(at, leave);
  }
  if (at < 1.0f)
  {
    _out.emplace_back(at, 1.0f);
  }
}

} // namespace

std::vector<SystemView::KeyTarget> SystemView::KeyTargets() const
{
  std::vector<std::pair<float, KeyTarget>> tags;
  const Point middle = {m_drawnOrigin.x + m_viewport.width * 0.5f, m_drawnOrigin.y + m_viewport.height * 0.5f};
  for (const SceneTag& tag : m_scene.tags)
  {
    if (tag.disc >= m_scene.discs.size() || tag.roomless)
    {
      continue;
    }
    const SceneDisc& disc = m_scene.discs[tag.disc];
    std::optional<MapMark> mark;
    if (disc.kind == SceneDiscKind::Body && disc.body.has_value())
    {
      mark = MapMark{MapMarkKind::Body, disc.body->index, {}};
    }
    else if (disc.kind == SceneDiscKind::Primary && disc.group.has_value())
    {
      mark = MapMark{MapMarkKind::Primary, disc.group->index, {}};
    }
    else if (disc.kind == SceneDiscKind::Star)
    {
      mark = MapMark{MapMarkKind::Star, 0, {}};
    }
    if (!mark.has_value())
    {
      continue;
    }
    const Rect rect = {tag.rect.left + m_drawnOrigin.x, tag.rect.top + m_drawnOrigin.y, tag.rect.right + m_drawnOrigin.x,
                       tag.rect.bottom + m_drawnOrigin.y};
    const Point at = {disc.pixel.x + m_drawnOrigin.x, disc.pixel.y + m_drawnOrigin.y};
    tags.push_back({std::hypot(at.x - middle.x, at.y - middle.y), KeyTarget{*mark, rect}});
  }
  std::ranges::stable_sort(tags, {}, &std::pair<float, KeyTarget>::first);
  std::vector<KeyTarget> targets;
  targets.reserve(tags.size() + m_drawnEdges.size());
  for (const auto& [apart, target] : tags)
  {
    targets.push_back(target);
  }
  for (const EdgeTag& edge : m_drawnEdges)
  {
    targets.push_back({edge.mark, edge.target});
  }
  return targets;
}

ScaleReadout ReadScaleReadout(double _metersPerMillimeter, std::int32_t _delayScaleHundredths)
{
  // The 1-2-5 distances from 10,000 km: in kilometres below a tenth of an AU, in AU from it.
  constexpr double KILOMETER = 1'000.0;
  constexpr double MILLION_KILOMETERS = 1.0e9;
  constexpr double TENTH_AU = CommonLogic::METERS_PER_AU * 0.1;
  constexpr std::array<double, 3> STEPS = {1.0, 2.0, 5.0};
  constexpr std::array<double, 4> METER_DECADES = {1.0e7, 1.0e8, 1.0e9, 1.0e10}; // 10,000 km up to a tenth of an AU
  constexpr std::array<double, 5> AU_DECADES = {0.1, 1.0, 10.0, 100.0, 1000.0};
  ScaleReadout readout;
  const auto consider = [&](double _meters)
  {
    if (readout.meters == 0.0 || _meters / _metersPerMillimeter <= SCALE_BAR_MOST_MILLIMETERS)
    {
      readout.meters = _meters;
    }
  };
  for (const double decade : METER_DECADES)
  {
    for (const double step : STEPS)
    {
      if (step * decade < TENTH_AU)
      {
        consider(step * decade);
      }
    }
  }
  double au = 0.0;
  for (const double decade : AU_DECADES)
  {
    for (const double step : STEPS)
    {
      const double before = readout.meters;
      consider(step * decade * CommonLogic::METERS_PER_AU);
      if (readout.meters != before)
      {
        au = step * decade;
      }
    }
  }
  readout.barMillimeters = readout.meters / _metersPerMillimeter;
  if (readout.meters >= TENTH_AU)
  {
    readout.distance = std::format(L"{:g} AU", au);
  }
  else if (readout.meters >= MILLION_KILOMETERS)
  {
    readout.distance = std::format(L"{:.0f} million km", readout.meters / MILLION_KILOMETERS);
  }
  else
  {
    std::wstring digits = std::format(L"{:.0f}", readout.meters / KILOMETER);
    for (std::ptrdiff_t at = std::ssize(digits) - 3; at > 0; at -= 3)
    {
      digits.insert(static_cast<std::size_t>(at), 1, L',');
    }
    readout.distance = digits + L" km";
  }
  const double seconds = CommonLogic::ScaledLightSeconds(readout.meters, _delayScaleHundredths);
  if (seconds < 10.0)
  {
    readout.light = std::format(L"{:.2g} s light", seconds);
  }
  else if (seconds < 60.0)
  {
    readout.light = std::format(L"{:.0f} s light", seconds);
  }
  else if (seconds < 600.0)
  {
    readout.light = std::format(L"{:.1f} min light", seconds / 60.0);
  }
  else if (seconds < 3'600.0)
  {
    readout.light = std::format(L"{:.0f} min light", seconds / 60.0);
  }
  else
  {
    const auto minutes = static_cast<std::int64_t>(std::round(seconds / 60.0));
    readout.light = std::format(L"{} h {} min light", minutes / 60, minutes % 60);
  }
  return readout;
}

std::optional<CommonLogic::BodyId> SystemView::SelectedBody() const noexcept
{
  const std::optional<MapMark> selected = Selected();
  if (selected.has_value() && selected->kind == MapMarkKind::Body)
  {
    return CommonLogic::BodyId{static_cast<std::uint16_t>(selected->index)};
  }
  return std::nullopt;
}

std::optional<SystemView::MarkFacts> SystemView::SelectedFacts() const
{
  const std::optional<MapMark> selected = Selected();
  if (!selected.has_value() ||
      (selected->kind != MapMarkKind::Track && selected->kind != MapMarkKind::OwnForce && selected->kind != MapMarkKind::Fleet))
  {
    return std::nullopt;
  }
  const auto drawn = std::ranges::find_if(m_drawnMarks, [&](const DrawnMark& _drawn) { return SameThing(_drawn.mark, *selected); });
  if (drawn == m_drawnMarks.end())
  {
    return std::nullopt;
  }
  return MarkFacts{drawn->name, drawn->line, drawn->worldMeters};
}

std::optional<MapMark> SystemView::PickDrawn(Point _window, float _targetPixels) const
{
  if (const auto edge = std::ranges::find_if(m_drawnEdges, [&](const EdgeTag& _edge) { return _edge.target.Contains(_window); });
      edge != m_drawnEdges.end())
  {
    return edge->mark;
  }
  // A mark on the plane before a body under it: it is the smaller target.
  const DrawnMark* nearest = nullptr;
  float nearestPixels = _targetPixels * 0.5f;
  for (const DrawnMark& mark : m_drawnMarks)
  {
    if (mark.pixel.has_value())
    {
      const float apart = std::hypot(mark.pixel->x - _window.x, mark.pixel->y - _window.y);
      if (apart <= nearestPixels)
      {
        nearest = &mark;
        nearestPixels = apart;
      }
    }
  }
  if (nearest != nullptr)
  {
    return nearest->mark;
  }
  if (const std::optional<std::size_t> picked = m_scene.Pick({_window.x - m_drawnOrigin.x, _window.y - m_drawnOrigin.y}, _targetPixels);
      picked.has_value())
  {
    const SceneDisc& disc = m_scene.discs[*picked];
    switch (disc.kind)
    {
    case SceneDiscKind::Body:
      if (disc.body.has_value())
      {
        return MapMark{MapMarkKind::Body, disc.body->index, {}};
      }
      break;
    case SceneDiscKind::Primary:
      if (disc.group.has_value())
      {
        return MapMark{MapMarkKind::Primary, disc.group->index, {}};
      }
      break;
    case SceneDiscKind::Star:
      return MapMark{MapMarkKind::Star, 0, {}};
    }
  }
  // A visible tag can lie entirely outside its disc's touch radius. It has the same subject as
  // the keyboard target on the retained frame. An actual mark under the finger always wins.
  for (const KeyTarget& tag : KeyTargets())
  {
    if (tag.rect.Contains(_window))
    {
      return tag.mark;
    }
  }
  return std::nullopt;
}

double SystemView::MillimetersAcross() const noexcept
{
  return m_viewport.width > 0.0f ? static_cast<double>(m_viewport.width) / std::max(m_pixelsPerMillimeter, 1e-6) : 1.0;
}

double SystemView::PlaneAspect() const noexcept
{
  if (!(m_viewport.width > 0.0f) || !(m_viewport.height > 0.0f))
  {
    return 1.0;
  }
  return static_cast<double>(m_viewport.width) / static_cast<double>(m_viewport.height) * std::cos(m_camera.TiltRadians());
}

Framing SystemView::Now(const CommonLogic::StarSystem& _system, double _timeSeconds) const
{
  const CommonLogic::Vec2 focus = m_camera.FocusAt(_system, _timeSeconds);
  return {{focus.x, focus.y}, m_camera.MetersPerMillimeter() * MillimetersAcross()};
}

MapPose SystemView::OpeningPose(const SeatFeed& _feed, double _timeSeconds) const
{
  MapPose pose;
  pose.tiltRadians = NeuronClient::PerspectiveCamera::TILT_DEFAULT_DEGREES * std::numbers::pi / 180.0;
  pose.logScale = std::log(m_camera.WidestMetersPerMillimeter());
  const CommonLogic::StarSystem& system = *_feed.system;
  if (!m_home.has_value() || m_home->index >= system.GroupCount())
  {
    return pose;
  }
  const HomeView home = HomeGroupView(system, _timeSeconds);
  pose.turnRadians = home.turn;
  pose.logScale = home.framing.widthMeters > 0.0 ? std::log(home.framing.widthMeters / MillimetersAcross()) : pose.logScale;
  if (HoldsFarBase(system))
  {
    // Band N (D249): round the home group's centre, a disc out to the farthest far base, with a quarter to
    // spare. A disc fits whatever the turn, so the framing holds at D203's turn as at any other.
    const CommonLogic::Vec2 center = system.GroupCenterAt(*m_home, _timeSeconds);
    double reachMeters = 0.0;
    for (const CommonLogic::BodyId outpost : m_outposts)
    {
      if (outpost.index < system.BodyCount() && system.BodyAt(outpost).group != *m_home)
      {
        reachMeters = std::max(reachMeters, CommonLogic::Distance(system.BodyPositionAt(outpost, _timeSeconds), center));
      }
    }
    const double widthMeters = 2.0 * reachMeters * FRAMING_MARGIN * std::max(1.0, PlaneAspect());
    const double perMillimeter = ClampSystemScale(widthMeters / MillimetersAcross(), m_camera.WidestMetersPerMillimeter());
    pose.logScale = std::max(pose.logScale, std::log(perMillimeter));
    pose.anchor = {MapAnchorKind::Group, m_home->index}; // followed at any scale (D323)
    return pose;
  }
  if (m_outposts.empty() && _feed.location.body.index < system.BodyCount() && !_feed.location.flight.has_value())
  {
    // No outpost: the seat's place, in the middle, at the composition's scale and turn (D219).
    pose.anchor = {MapAnchorKind::Body, _feed.location.body.index};
    return pose;
  }
  // Anchored on the home group, which the camera follows at any scale (M12, D323), so that the
  // composition moves with it.
  const CommonLogic::Vec2 focus = {home.framing.center.x, home.framing.center.y};
  pose.anchor = {MapAnchorKind::Group, m_home->index};
  pose.offsetMeters = focus - system.GroupCenterAt(*m_home, _timeSeconds);
  return pose;
}

void SystemView::ComposeOpening(const SeatFeed& _feed, double _timeSeconds)
{
  if (m_opening.has_value() && std::abs(_timeSeconds - m_openingSeconds) < OPENING_STALE_SECONDS)
  {
    return;
  }
  m_opening = OpeningPose(_feed, _timeSeconds);
  m_openingSeconds = _timeSeconds;
  m_homeTurn = m_opening->turnRadians;
}

bool SystemView::HoldsFarBase(const CommonLogic::StarSystem& _system) const noexcept
{
  return m_home.has_value() &&
         std::ranges::any_of(m_outposts, [&](CommonLogic::BodyId _outpost)
                             { return _outpost.index < _system.BodyCount() && _system.BodyAt(_outpost).group != *m_home; });
}

MapPose SystemView::BodyPose(CommonLogic::BodyId _body, const MapPose& _angles, const CommonLogic::StarSystem& _system,
                             double _timeSeconds) const
{
  MapPose pose = _angles;
  if (_body.index >= _system.BodyCount())
  {
    return pose;
  }
  const double aspect = static_cast<double>(std::max(m_viewport.width, 1.0f)) / static_cast<double>(std::max(m_viewport.height, 1.0f)) *
                        std::cos(_angles.tiltRadians);
  const Framing group = FrameGroupFor(_system.BodyAt(_body).group, _system, _timeSeconds, aspect);
  const double width = std::max(CommonLogic::MAP_NARROWEST_VIEW_METERS, group.widthMeters / SYSTEM_VIEW_BODY_CLOSE_SHARE);
  pose.logScale = std::log(ClampSystemScale(width / MillimetersAcross(), m_camera.WidestMetersPerMillimeter()));
  pose.anchor = {MapAnchorKind::Body, _body.index};
  pose.offsetMeters = {};
  return pose;
}

MapHandoff SystemView::HandoffOnto(CommonLogic::BodyId _body, const std::optional<MapPose>& _map, const SeatFeed& _feed, const Rect& _area,
                                   double _pixelsPerMillimeter)
{
  MapHandoff handoff;
  if (_feed.system == nullptr || _body.index >= _feed.system->BodyCount())
  {
    return handoff;
  }
  const CommonLogic::StarSystem& system = *_feed.system;
  const double seconds = _feed.now.InSeconds();
  // The view the map will be drawn in, as Show sets it.
  m_pixelsPerMillimeter = std::max(_pixelsPerMillimeter, 1e-6);
  m_viewport = {_area.Width(), _area.Height()};
  m_mapOrigin = {_area.left, _area.top};
  m_camera.SetReach(FarthestKnownMeters(system));
  m_camera.SetViewport(m_viewport, m_pixelsPerMillimeter);
  // The pose the glide ends on, from the map's pose as the glide works it out (M29).
  if (!_map.has_value() && _feed.view != nullptr && _feed.brief != nullptr)
  {
    ComposeOpening(_feed, seconds);
  }
  SystemCamera on = m_camera;
  const MapPose left = _map.value_or(m_opening.value_or(m_camera.Shown()));
  const MapPose pose = BodyPose(_body, left, system, seconds);
  handoff.mapLogScale = left.logScale;
  handoff.poseLogScale = pose.logScale;
  on.Place(pose);
  const NeuronClient::PerspectiveCamera camera = on.CameraAt(system, seconds, m_viewport, m_pixelsPerMillimeter);
  const auto narrow = [](NeuronClient::WorldVector _axis)
  { return std::array{static_cast<float>(_axis.x), static_cast<float>(_axis.y), static_cast<float>(_axis.z)}; };
  handoff.right = narrow(camera.Right());
  handoff.up = narrow(camera.Up());
  handoff.toward = narrow(camera.Toward());
  handoff.focalPixels = static_cast<float>(camera.FocalPixels());
  handoff.axis = _area.Center();
  handoff.bodyBasis = BodyBasis(camera);

  // The disc as SystemScene sizes it and Show draws it.
  const CommonLogic::Vec2 at = system.BodyPositionAt(_body, seconds);
  const NeuronClient::Projected drawn = camera.Project({at.x, at.y, 0.0});
  handoff.body = {drawn.pixel.x + _area.left, drawn.pixel.y + _area.top};
  const double metersPerMillimeter = camera.UnitsPerPixel() * m_pixelsPerMillimeter;
  const double radiusMillimeters = SceneRadiusMillimeters(system.BodyAt(_body).radiusKilometers, metersPerMillimeter);
  handoff.bodyRadiusPixels =
    drawn.depth > 0.0 ? static_cast<float>(radiusMillimeters * m_pixelsPerMillimeter * camera.Distance() / drawn.depth) : 0.0f;
  const double length = std::hypot(at.x, at.y);
  if (length > 0.0)
  {
    const NeuronClient::ViewVector light = camera.ToView(-at.x / length, -at.y / length, 0.0);
    handoff.light = {static_cast<float>(light.right), static_cast<float>(light.up), static_cast<float>(light.toward)};
    handoff.star = {static_cast<float>(-at.x / length), static_cast<float>(-at.y / length), 0.0f};
  }
  const std::uint16_t group = system.BodyAt(_body).group.index;
  const float away = group < m_groupFades.size() ? m_groupFades[group] : 0.0f;
  const float fade = std::lerp(1.0f, FAR_FADE, away);
  const double least = SCENE_POINT_LEAST_MILLIMETERS * m_pixelsPerMillimeter;
  const double most = SCENE_SPHERE_MOST_MILLIMETERS * m_pixelsPerMillimeter;
  const double grown = std::clamp((static_cast<double>(handoff.bodyRadiusPixels) - least) / std::max(most - least, 1e-9), 0.0, 1.0);
  const auto sphere = static_cast<float>(grown * grown * (3.0 - 2.0 * grown));
  handoff.tint = {fade, fade, fade, std::lerp(1.0f, FAR_ALPHA, away) * sphere};
  const SurfaceLook look = SurfaceFor(Widen(system.BodyAt(_body).name));
  using NeuronClient::SurfacePalette;
  const std::array<float, 4> air = look.palette == SurfacePalette::Rust       ? std::array{0.65f, 0.35f, 0.19f, 0.12f}
                                   : look.palette == SurfacePalette::Ice      ? std::array{0.45f, 0.65f, 0.85f, 0.08f}
                                   : look.palette == SurfacePalette::GasGiant ? std::array{0.85f, 0.76f, 0.60f, 0.10f}
                                                                              : std::array{0.0f, 0.0f, 0.0f, 0.0f};
  if (air[3] > 0.0f && away <= 0.0f && handoff.bodyRadiusPixels > static_cast<float>(HALO_LEAST_MILLIMETERS * m_pixelsPerMillimeter))
  {
    handoff.halo = {air[0], air[1], air[2], air[3] * sphere};
    handoff.haloScale = HALO_SCALE;
  }
  return handoff;
}

std::optional<MapPose> SystemView::PoseOn(const MapMark& _mark, const SeatFeed& _feed, double _timeSeconds) const
{
  const CommonLogic::StarSystem& system = *_feed.system;
  MapPose pose = m_camera.Target();
  pose.offsetMeters = {};
  switch (_mark.kind)
  {
  case MapMarkKind::Body:
    if (_mark.index >= system.BodyCount())
    {
      return std::nullopt;
    }
    pose.anchor = {MapAnchorKind::Body, static_cast<std::uint16_t>(_mark.index)};
    return pose;
  case MapMarkKind::Primary:
    if (_mark.index >= system.GroupCount())
    {
      return std::nullopt;
    }
    pose.anchor = {MapAnchorKind::Group, static_cast<std::uint16_t>(_mark.index)};
    return pose;
  case MapMarkKind::Star:
    pose.anchor = {};
    return pose;
  case MapMarkKind::Seat:
    if (!_feed.location.flight.has_value() && _feed.location.body.index < system.BodyCount())
    {
      pose.anchor = {MapAnchorKind::Body, _feed.location.body.index};
      return pose;
    }
    pose.anchor = {};
    pose.offsetMeters = _feed.location.PositionAt(system, _timeSeconds);
    return pose;
  case MapMarkKind::OwnForce:
  case MapMarkKind::Fleet:
  case MapMarkKind::Track:
    break;
  }
  // A ship or a contact: where the last frame drew it.
  const auto drawn = std::ranges::find_if(m_drawnMarks, [&](const DrawnMark& _drawn) { return SameThing(_drawn.mark, _mark); });
  if (drawn == m_drawnMarks.end())
  {
    return std::nullopt;
  }
  pose.anchor = {};
  pose.offsetMeters = drawn->worldMeters;
  return pose;
}

std::optional<MapPose> SystemView::RecenterPose(const SeatFeed& _feed, double _timeSeconds, bool _onward) const
{
  const CommonLogic::StarSystem& system = *_feed.system;
  const MapPose& at = m_camera.Target();
  const auto onIt = [&](const MapPose& _pose)
  {
    const CommonLogic::Vec2 apart = (MapAnchorAt(_pose.anchor, system, _timeSeconds) + _pose.offsetMeters) -
                                    (MapAnchorAt(at.anchor, system, _timeSeconds) + at.offsetMeters);
    return apart.Length() / std::exp(at.logScale) <= SYSTEM_VIEW_ON_TARGET_MILLIMETERS;
  };
  // The selection, else the active Outpost, else the seat's place (decided item 5); already on the
  // selection, the Outpost (M22).
  std::vector<MapMark> order;
  if (m_selected.has_value())
  {
    order.push_back(*m_selected);
  }
  if (!m_outposts.empty())
  {
    order.push_back({MapMarkKind::Body, m_outposts.front().index, {}});
  }
  order.push_back({MapMarkKind::Seat, 0, {}});
  std::optional<MapPose> first;
  for (std::size_t index = 0; index < order.size(); ++index)
  {
    const std::optional<MapPose> pose = PoseOn(order[index], _feed, _timeSeconds);
    if (!pose.has_value())
    {
      continue;
    }
    if (!first.has_value())
    {
      first = pose;
    }
    if (_onward && index == 0 && m_selected.has_value() && onIt(*pose))
    {
      continue; // already on the selection: on to the Outpost
    }
    return pose;
  }
  return first;
}

double SystemView::DefaultTurn(const CommonLogic::StarSystem& _system, double _timeSeconds)
{
  // In the home group: the view anchored on it, or on one of its bodies, or following it.
  const MapAnchor anchor = m_camera.Target().anchor;
  const bool home = m_home.has_value() && ((anchor.kind == MapAnchorKind::Group && anchor.index == m_home->index) ||
                                           (anchor.kind == MapAnchorKind::Body && anchor.index < _system.BodyCount() &&
                                            _system.BodyAt(CommonLogic::BodyId{anchor.index}).group == *m_home));
  if (!home)
  {
    return 0.0;
  }
  if (!m_homeTurn.has_value())
  {
    m_homeTurn = HomeTurn(_system, _timeSeconds);
  }
  return *m_homeTurn;
}

NeuronClient::ViewVector SystemView::LightAt(CommonLogic::Vec2 _world) const noexcept
{
  const double length = std::hypot(_world.x, _world.y);
  if (!(length > 0.0))
  {
    return {0.0, 0.0, 1.0};
  }
  // A direction turns only with the tilt and the turn, not with the focus or the scale.
  NeuronClient::PerspectiveCamera camera;
  camera.SetTilt(m_camera.TiltRadians());
  camera.SetTurn(m_camera.TurnRadians());
  camera.Frame({}, 1.0, {1.0f, 1.0f});
  return camera.ToView(-_world.x / length, -_world.y / length, 0.0);
}

SystemView::HomeView SystemView::HomeGroupView(const CommonLogic::StarSystem& _system, double _timeSeconds) const
{
  HomeView view;
  if (!m_home.has_value() || m_home->index >= _system.GroupCount())
  {
    return view;
  }
  const CommonLogic::Vec2 center = _system.GroupCenterAt(*m_home, _timeSeconds);
  struct Placed
  {
    CommonLogic::Vec2 at;
    double kilometers = 0.0;
  };
  // The group's primary, as Hollin, and its bodies, where they are now.
  std::vector<Placed> placed;
  placed.push_back({center, _system.GroupAt(*m_home).primaryRadiusKilometers});
  double orbit = CommonLogic::MAP_NARROWEST_VIEW_METERS;
  for (std::size_t index = 0; index < _system.BodyCount(); ++index)
  {
    const CommonLogic::BodyId body{static_cast<std::uint16_t>(index)};
    if (_system.BodyAt(body).group == *m_home)
    {
      placed.push_back({_system.BodyPositionAt(body, _timeSeconds), _system.BodyAt(body).radiusKilometers});
      orbit = std::max(orbit, CommonLogic::Distance(center, placed.back().at));
    }
  }
  // The two bodies farthest apart, as Cradle and Veil, which start at one phase on one line (D203).
  std::optional<std::pair<std::size_t, std::size_t>> pair;
  for (std::size_t first = 1; first < placed.size(); ++first)
  {
    for (std::size_t second = first + 1; second < placed.size(); ++second)
    {
      if (!pair.has_value() || CommonLogic::Distance(placed[first].at, placed[second].at) >
                                 CommonLogic::Distance(placed[pair->first].at, placed[pair->second].at))
      {
        pair = std::pair{first, second};
      }
    }
  }
  const double aspect = PlaneAspect();
  const double foreshortening = std::max(std::cos(m_camera.TiltRadians()), 0.05); // the plane's depth, drawn
  const double across = MillimetersAcross();
  // The orbits round the centre, as a first guess at the scale.
  view.framing = FramePoints(std::array{center + CommonLogic::Vec2{-orbit, 0.0}, center + CommonLogic::Vec2{orbit, 0.0},
                                        center + CommonLogic::Vec2{0.0, -orbit}, center + CommonLogic::Vec2{0.0, orbit}},
                             aspect, HOME_GROUP_MARGIN);
  if (!pair.has_value() || !(CommonLogic::Distance(placed[pair->first].at, placed[pair->second].at) > 0.0))
  {
    return view;
  }
  const CommonLogic::Vec2 line = placed[pair->second].at - placed[pair->first].at;
  const CommonLogic::Vec2 star = CommonLogic::Vec2{} - center;

  // A view at _turn: the camera's right on the plane is (cos t, -sin t) and its up (sin t, cos t).
  // Fitted on the drawn discs where they are, and scored by how far apart the two are drawn for
  // their drawn radii.
  const auto fit = [&](double _turn)
  {
    const CommonLogic::Vec2 right = {std::cos(_turn), -std::sin(_turn)};
    const CommonLogic::Vec2 up = {std::sin(_turn), std::cos(_turn)};
    const auto dot = [](CommonLogic::Vec2 _a, CommonLogic::Vec2 _b) { return _a.x * _b.x + _a.y * _b.y; };
    double width = view.framing.widthMeters;
    Framing framed = view.framing;
    for (int pass = 0; pass < HOME_FIT_PASSES; ++pass)
    {
      const double scale = width / across;
      std::vector<CommonLogic::Vec2> corners;
      for (const Placed& each : placed)
      {
        // A disc's reach on the plane: its drawn radius across, and more in depth, foreshortened.
        const double reach = SceneRadiusMillimeters(each.kilometers, scale) * scale;
        const CommonLogic::Vec2 turned = {dot(each.at, right), dot(each.at, up)};
        corners.push_back(turned + CommonLogic::Vec2{-reach, -reach / foreshortening});
        corners.push_back(turned + CommonLogic::Vec2{reach, reach / foreshortening});
      }
      const Framing fitted = FramePoints(corners, aspect, HOME_FIT_MARGIN);
      width = fitted.widthMeters;
      framed = {{fitted.center.x * right.x + fitted.center.y * up.x, fitted.center.x * right.y + fitted.center.y * up.y}, width};
    }
    // Then seen through the camera itself, as perspective draws the near side larger and the screen
    // draws over the map's edges: widened a step at a time until every disc is in the view and clear
    // of what is drawn over it.
    double score = 0.0;
    for (int step = 0; step < HOME_WIDEN_STEPS; ++step)
    {
      const double scale = framed.widthMeters / across;
      NeuronClient::PerspectiveCamera camera;
      camera.SetTilt(m_camera.TiltRadians());
      camera.SetTurn(_turn);
      camera.Frame({framed.center.x, framed.center.y, 0.0}, scale / m_pixelsPerMillimeter, m_viewport);
      bool clear = true;
      std::vector<std::pair<NeuronClient::Point, float>> drawn;
      for (const Placed& each : placed)
      {
        const NeuronClient::Projected at = camera.Project({each.at.x, each.at.y, 0.0});
        const float radius =
          at.depth > 0.0
            ? static_cast<float>(SceneRadiusMillimeters(each.kilometers, scale) * m_pixelsPerMillimeter * camera.Distance() / at.depth)
            : 0.0f;
        drawn.emplace_back(at.pixel, radius);
        const NeuronClient::Rect disc = {at.pixel.x - radius, at.pixel.y - radius, at.pixel.x + radius, at.pixel.y + radius};
        const bool inside =
          at.depth > 0.0 && disc.left >= 0.0f && disc.top >= 0.0f && disc.right <= m_viewport.width && disc.bottom <= m_viewport.height;
        const bool uncovered = std::ranges::none_of(
          m_covered,
          [&](const NeuronClient::Rect& _covered)
          {
            const NeuronClient::Rect here = {_covered.left - m_mapOrigin.x, _covered.top - m_mapOrigin.y, _covered.right - m_mapOrigin.x,
                                             _covered.bottom - m_mapOrigin.y};
            return here.left < disc.right && disc.left < here.right && here.top < disc.bottom && disc.top < here.bottom;
          });
        clear = clear && inside && uncovered;
      }
      const auto [first, firstRadius] = drawn[pair->first];
      const auto [second, secondRadius] = drawn[pair->second];
      score = std::hypot(first.x - second.x, first.y - second.y) / std::max(firstRadius + secondRadius, 1e-3f);
      if (clear)
      {
        break;
      }
      framed.widthMeters *= HOME_WIDEN_FACTOR;
    }
    return std::pair{framed, score};
  };
  // Two ways to see the line: across the view, side-on, or up it. Across, the star is kept on the
  // viewer's side, its light on the faces in view, or on the left where it lies on the line; up it,
  // the star is kept below, before the viewer, as mockup 4 has it.
  const auto toward = [&](double _turn) { return -std::sin(_turn) * star.x - std::cos(_turn) * star.y; };
  double sideOn = std::atan2(-line.y, line.x);
  const double rightOfIt = std::cos(sideOn) * star.x - std::sin(sideOn) * star.y;
  const bool sideways = std::abs(toward(sideOn)) < star.Length() * SIDE_ON_TOLERANCE;
  if ((!sideways && toward(sideOn) < 0.0) || (sideways && rightOfIt > 0.0))
  {
    sideOn += std::numbers::pi;
  }
  double upIt = std::atan2(line.x, line.y);
  if (toward(upIt) < 0.0)
  {
    upIt += std::numbers::pi;
  }
  const auto [sideFraming, sideScore] = fit(sideOn);
  const auto [upFraming, upScore] = fit(upIt);
  const bool up = upScore > sideScore * UP_THE_LINE_PREFERENCE;
  view.turn = up ? upIt : sideOn;
  view.framing = up ? upFraming : sideFraming;
  return view;
}

double SystemView::HomeTurn(const CommonLogic::StarSystem& _system, double _timeSeconds) const
{
  return HomeGroupView(_system, _timeSeconds).turn;
}

MapResult SystemView::Show(NeuronClient::Ui& _ui, const Rect& _area, const SeatFeed& _feed)
{
  MapResult result;
  const NeuronClient::Theme& theme = _ui.Colors();
  DrawList& draw = _ui.Draw();
  const float target = _ui.TargetPixels();
  m_pixelsPerMillimeter = std::max(static_cast<double>(_ui.Pixels(1.0)), 1e-6);
  const Rect map = _area;
  const NeuronClient::Size viewport = {map.Width(), map.Height()};
  m_viewport = viewport;
  m_mapOrigin = {map.left, map.top};
  if (_feed.system != nullptr)
  {
    m_camera.SetReach(FarthestKnownMeters(*_feed.system));
  }
  m_camera.SetViewport(viewport, m_pixelsPerMillimeter);
  if (_feed.view == nullptr || _feed.system == nullptr || _feed.brief == nullptr || viewport.width <= 1.0f || viewport.height <= 1.0f)
  {
    draw.FillRect(map, theme.background);
    _ui.Label(map, L"The map has no view to draw yet.", _ui.Body(), theme.mutedText);
    return result;
  }
  const CommonLogic::StarSystem& system = *_feed.system;
  const CommonLogic::PlaceView& view = *_feed.view;
  const CommonLogic::SeatBrief& brief = *_feed.brief;
  const double seconds = _feed.now.InSeconds();
  const double perMillimeter = m_pixelsPerMillimeter;
  const float markRadius = _ui.Pixels(MARK_RADIUS_MILLIMETERS);

  // ── What was asked between frames, and the input that moves the view ──────────────────────────
  if (!m_placed)
  {
    // The first visit with no glide onto it: the composition, at once (M26).
    m_placed = true;
    if (!m_pendingGlide.has_value() && !m_pendingPose.has_value())
    {
      m_pendingOpening = true;
    }
  }
  if (m_pendingOpening)
  {
    ComposeOpening(_feed, seconds);
  }
  if (m_pendingSelect.has_value())
  {
    m_selected = *m_pendingSelect;
    m_pendingSelect.reset();
    m_tapPose.reset();
  }
  // A button pressed on the last frame: a step about the middle, eased (Game/System-Map.md 2.19, M5, M8).
  if (m_pendingZoom != 0)
  {
    m_camera.ZoomBy((m_pendingZoom > 0 ? 1.0 : -1.0) * std::log(SYSTEM_VIEW_STEP_FACTOR), std::nullopt);
    m_pendingZoom = 0;
    m_zoomed = true;
  }
  // The arrows pan while no control holds the keyboard focus (D202).
  _ui.ClaimArrows();
  // Each event is applied at the time it happened: the ease is moved to it first (M9).
  const auto advanceTo = [&](std::int64_t _at) { static_cast<void>(m_camera.Advance(_at, system, seconds)); };
  // A held + or − zooms on at its rate, from the press, by no less than the press's step (M5).
  if (m_heldZoom.has_value() && m_clockMilliseconds - m_heldZoom->heardMilliseconds > SYSTEM_VIEW_HELD_KEY_LOST_MILLISECONDS)
  {
    m_heldZoom.reset();
  }
  const auto holdTo = [&](std::int64_t _at)
  {
    if (!m_heldZoom.has_value())
    {
      return;
    }
    HeldZoom& held = *m_heldZoom;
    const double wanted =
      std::max(std::log(SYSTEM_VIEW_STEP_FACTOR),
               held.logPerSecond * static_cast<double>(std::max<std::int64_t>(_at - held.sinceMilliseconds, 0)) / 1000.0);
    if (wanted > held.appliedLog)
    {
      m_camera.ZoomBy((held.key == NeuronClient::Key::Plus ? 1.0 : -1.0) * (wanted - held.appliedLog), std::nullopt);
      held.appliedLog = wanted;
    }
  };
  MapIntentContext context;
  context.map = map;
  context.covered = m_covered;
  context.overlay = _ui.PopoverOpen(LEGEND_POPOVER);
  context.keyboardFocused = _ui.KeyboardFocus().has_value();
  context.clockMilliseconds = m_clockMilliseconds;
  MapIntents read = ReadMapIntents(_ui.WorldInput(), context, m_latch);
  m_latch = read.latch;
  bool tapped = false;
  std::optional<MapMark> tappedMark;
  int cycle = 0; // PageDown and PageUp, summed: read once the marks are known (M50)
  for (const MapIntent& intent : read.intents)
  {
    if (intent.kind != MapIntentKind::Tap && intent.kind != MapIntentKind::Recenter && intent.kind != MapIntentKind::ZoomKeyUp)
    {
      advanceTo(intent.atMilliseconds);
    }
    switch (intent.kind)
    {
    case MapIntentKind::ZoomBy:
      m_zoomed = true;
      m_camera.WheelBy(intent.amount, intent.about ? std::optional<Point>{intent.at} : std::nullopt, system, seconds);
      break;
    case MapIntentKind::Drag:
      m_panned = true;
      m_camera.Drag({intent.at.x - intent.delta.x, intent.at.y - intent.delta.y}, intent.delta, system, seconds);
      break;
    case MapIntentKind::Pinch:
      m_zoomed = true;
      m_camera.Pinch(intent.at, intent.delta, intent.amount, system, seconds);
      break;
    case MapIntentKind::Twist:
      m_camera.Twist(intent.amount);
      break;
    case MapIntentKind::TiltDrag:
      m_camera.TiltDrag(intent.amount);
      break;
    case MapIntentKind::TurnBy:
      m_camera.TurnBy(intent.amount);
      break;
    case MapIntentKind::TiltBy:
      m_camera.TiltBy(intent.amount);
      break;
    case MapIntentKind::PanBy:
      m_panned = true;
      m_camera.PanBy(intent.delta, system, seconds);
      break;
    case MapIntentKind::Tap:
      tapped = true;
      tappedMark = PickDrawn(intent.at, target);
      break;
    case MapIntentKind::Recenter:
      m_pendingRecenter = true;
      break;
    case MapIntentKind::Cycle:
      cycle += intent.amount > 0.0 ? 1 : -1;
      break;
    case MapIntentKind::ZoomKeyUp:
      if (m_heldZoom.has_value() && intent.key == m_heldZoom->key)
      {
        advanceTo(intent.atMilliseconds);
        holdTo(intent.atMilliseconds);
        m_heldZoom.reset();
      }
      break;
    case MapIntentKind::ZoomKey:
      // A press steps; held, it zooms on at the rate that crosses from the first visit's scale to the
      // widest in SYSTEM_VIEW_HELD_ZOOM_SPAN_SECONDS. A repeat adds nothing (M5).
      if (intent.repeat)
      {
        if (m_heldZoom.has_value() && m_heldZoom->key == intent.key)
        {
          holdTo(intent.atMilliseconds);
          m_heldZoom->heardMilliseconds = intent.atMilliseconds;
        }
        break;
      }
      {
        m_zoomed = true;
        const double opening = m_opening.has_value() ? m_opening->logScale : OpeningPose(_feed, seconds).logScale;
        const double span = std::max(std::log(m_camera.WidestMetersPerMillimeter()) - opening, std::log(SYSTEM_VIEW_STEP_FACTOR));
        m_heldZoom = HeldZoom{intent.key, intent.atMilliseconds, intent.atMilliseconds, span / SYSTEM_VIEW_HELD_ZOOM_SPAN_SECONDS, 0.0};
        holdTo(intent.atMilliseconds);
      }
      break;
    }
  }
  static_cast<void>(m_camera.Advance(m_clockMilliseconds, system, seconds));
  holdTo(m_clockMilliseconds);
  if (const std::optional<MapMark> entered = std::exchange(m_pendingTap, std::nullopt); entered.has_value() && !tapped)
  {
    tapped = true;
    tappedMark = entered;
  }
  if (tapped)
  {
    // A tap selects what it hit, any body, the star or a group's primary included, and moves nothing
    // (M15); on nothing, it clears the selection. The selection tapped again with the view as it was
    // when the first tap chose it is tapped again; with the view moved, it is a first tap.
    const MapPose shownNow = m_camera.Shown();
    result.again = tappedMark.has_value() && m_selected.has_value() && SameThing(*tappedMark, *m_selected) && m_tapPose.has_value() &&
                   *m_tapPose == shownNow;
    m_selected = tappedMark;
    m_tapPose = tappedMark.has_value() ? std::optional<MapPose>{shownNow} : std::nullopt;
    if (tappedMark.has_value() && tappedMark->kind != MapMarkKind::Star)
    {
      result.chosen = SubjectOf(*tappedMark);
    }
  }
  const auto inView = [&](const MapPose& _pose)
  {
    const CommonLogic::Vec2 world = MapAnchorAt(_pose.anchor, system, seconds) + _pose.offsetMeters;
    const NeuronClient::Projected drawn = CameraAt(system, seconds).Project({world.x, world.y, 0.0});
    return drawn.depth > 0.0 && drawn.pixel.x >= 0.0f && drawn.pixel.y >= 0.0f && drawn.pixel.x <= viewport.width &&
           drawn.pixel.y <= viewport.height;
  };
  if (m_pendingReveal && !m_pendingGlide.has_value() && !m_pendingPose.has_value() && !m_pendingOpening)
  {
    // A jump from the rail: once the view is where the player left it, a subject off the view is
    // recentered on, by an arc (M25).
    m_pendingReveal = false;
    if (const std::optional<MapPose> on = m_selected.has_value() ? PoseOn(*m_selected, _feed, seconds) : std::nullopt;
        on.has_value() && !inView(*on))
    {
      m_pendingRecenter = true;
    }
  }
  if (std::exchange(m_pendingRecenter, false))
  {
    // Centred on what it finds, followed there, at the scale, turn and tilt the view is going to
    // (M12, M21, M22); by an arc when that is off the view (M23).
    if (std::optional<MapPose> pose = RecenterPose(_feed, seconds, true); pose.has_value())
    {
      const MapPose& now = m_camera.Target();
      pose->logScale = now.logScale;
      pose->turnRadians = now.turnRadians;
      pose->tiltRadians = now.tiltRadians;
      if (inView(*pose))
      {
        const CommonLogic::Vec2 world = MapAnchorAt(pose->anchor, system, seconds) + pose->offsetMeters;
        const Point at = CameraAt(system, seconds).Project({world.x, world.y, 0.0}).pixel;
        const double half = std::max(1.0, 0.5 * std::hypot(static_cast<double>(viewport.width), static_cast<double>(viewport.height)));
        const double distance = NeuronClient::Distance(at, {viewport.width * 0.5f, viewport.height * 0.5f});
        const auto duration = std::llround(240.0 + 240.0 * std::clamp(distance / half, 0.0, 1.0));
        m_camera.TravelTo(*pose, m_clockMilliseconds, duration, system, seconds);
      }
      else
      {
        m_camera.ArcTo(*pose, m_clockMilliseconds, system, seconds);
      }
    }
  }
  if (std::exchange(m_pendingLevel, false))
  {
    // The turn and the tilt back to their defaults about the middle, at the scale it is at (M24).
    MapPose pose = m_camera.Target();
    pose.turnRadians = DefaultTurn(system, seconds);
    pose.tiltRadians = NeuronClient::PerspectiveCamera::TILT_DEFAULT_DEGREES * std::numbers::pi / 180.0;
    m_camera.TravelTo(pose, m_clockMilliseconds, 360, system, seconds);
  }
  float diagramAlpha = 1.0f;
  if (m_pendingGlide.has_value())
  {
    // A frame of the system screen's glide (M29): never written to the map's pose, which it is given.
    const GlideFrame& glide = *m_pendingGlide;
    if (!glide.map.has_value() && !glide.from.has_value())
    {
      ComposeOpening(_feed, seconds);
    }
    const MapPose mapPose = glide.map.value_or(m_opening.value_or(m_camera.Shown()));
    const MapPose from = glide.from.has_value() ? BodyPose(*glide.from, mapPose, system, seconds) : mapPose;
    m_camera.Place(PoseBetween(from, BodyPose(glide.to, mapPose, system, seconds), glide.closeness, system, seconds));
    // The map's annotations recede with the camera, so reversing the glide retraces the fade.
    // Between two outposts the map is only a passing view of the world.
    const float left = static_cast<float>(std::clamp(1.0 - glide.closeness, 0.0, 1.0));
    diagramAlpha = glide.from.has_value() ? 0.0f : left * left * (3.0f - 2.0f * left);
    m_pendingGlide.reset();
  }
  if (std::exchange(m_pendingOpening, false) && m_opening.has_value())
  {
    m_camera.Place(*m_opening);
  }
  if (m_pendingPose.has_value())
  {
    // The map as the player left it, exactly (M27, M29).
    m_camera.Place(*m_pendingPose);
    m_pendingPose.reset();
  }
  if (_ui.ReducedMotion() && m_camera.Moving())
  {
    m_camera.Place(m_camera.Target());
  }
  result.moving = m_camera.Advance(m_clockMilliseconds, system, seconds) || m_heldZoom.has_value() || m_pendingReveal;
  {
    // Level is offered while the view is turned or tilted off its default, and hides once nearly back (M24).
    const MapPose& shown = m_camera.Shown();
    const double off =
      std::max(std::abs(ShorterTurn(shown.turnRadians - DefaultTurn(system, seconds))),
               std::abs(shown.tiltRadians - NeuronClient::PerspectiveCamera::TILT_DEFAULT_DEGREES * std::numbers::pi / 180.0)) *
      180.0 / std::numbers::pi;
    m_levelShown = m_levelShown ? off >= SYSTEM_VIEW_LEVEL_HIDE_DEGREES : off > SYSTEM_VIEW_LEVEL_SHOW_DEGREES;
    // Recenter lights up once its target is off the middle (M47).
    const std::optional<MapPose> recenter = RecenterPose(_feed, seconds, false);
    if (recenter.has_value())
    {
      const CommonLogic::Vec2 apart =
        (MapAnchorAt(recenter->anchor, system, seconds) + recenter->offsetMeters) - m_camera.FocusAt(system, seconds);
      // Lit beyond 2 mm, dark again within 1 mm (M40).
      const double apartMillimeters = apart.Length() / m_camera.MetersPerMillimeter();
      m_offTarget = apartMillimeters > (m_offTarget ? SYSTEM_VIEW_BACK_ON_TARGET_MILLIMETERS : SYSTEM_VIEW_ON_TARGET_MILLIMETERS);
    }
    else
    {
      m_offTarget = false;
    }
  }

  // ── What is on the plane: the seat's ships, the tracks of its view, and the seat aboard a ship ──
  // The contacts with a decision open on the rail, and the places where an offer is open (M44).
  std::vector<std::uint32_t> deciding;
  {
    const auto situations = view.Situations();
    for (const RailItem& item : RaidRailItems(_feed, _feed.startSinceMonday))
    {
      if (item.section == RailSection::Decision && item.jump.kind == RailJump::Kind::Answer && item.jump.index < situations.size() &&
          situations[item.jump.index].report.situation.contact.has_value())
      {
        deciding.push_back(situations[item.jump.index].report.situation.contact->index);
      }
    }
  }
  const std::vector<CommonLogic::BodyId> offered = OpenOfferPlaces(_feed);
  std::vector<Mark> marks;
  std::vector<std::optional<CommonLogic::Flight>> plans;
  // An own ship in flight: its course, drawn under the marks (D411, D412).
  struct Course
  {
    MapMark mark;
    FlightEnds ends;
    CommonLogic::Flight flight;
    CommonLogic::Vec2 shipMeters;
  };
  std::vector<Course> courses;
  // A shadow's or a scout's trip out and back along one line, drawn as a course is (D415).
  struct TripCourse
  {
    MapMark mark;
    CommonLogic::Trip trip;
    CommonLogic::Vec2 shipMeters;
  };
  std::vector<TripCourse> tripCourses;
  // A contact as its mark on the map is named (C-06, D397): what a shadow's tag says it is shadowing.
  const auto contactTag = [&](CommonLogic::ForceId _contact)
  {
    if (IsTrader(view, _contact))
    {
      return std::wstring(L"TRADER'S SHIP");
    }
    if (const std::optional<RaidTag> raid = RaidWords(_feed, _contact); raid.has_value())
    {
      return raid->name;
    }
    return std::format(L"CONTACT {}", _contact.index);
  };
  std::vector<CommonLogic::BodyId> settlements;
  for (const CommonLogic::BriefRegion& region : brief.regions)
  {
    for (const CommonLogic::BriefSettlement& settlement : region.settlements)
    {
      settlements.push_back(settlement.body);
    }
  }
  if (_feed.location.flight.has_value())
  {
    Mark seat;
    seat.mark = {MapMarkKind::Seat, 0, {}};
    seat.worldMeters = _feed.location.PositionAt(system, seconds);
    seat.shape = MarkShape::Seat;
    seat.color = theme.text;
    seat.name = L"YOU";
    seat.line = CaptionForSeat(_feed.location, _feed.now, system, _feed.startSinceMonday).summary;
    seat.priority = ScenePriority::Seat;
    marks.push_back(std::move(seat));
  }
  for (const CommonLogic::ForceReading& reading : view.OwnForces())
  {
    // A force last heard at no strength is no ship: a shadow that has rejoined its guard (D415).
    if (reading.report.strengthPoints <= 0)
    {
      continue;
    }
    const auto named =
      std::ranges::find_if(brief.forces, [&](const CommonLogic::BriefForce& _force) { return _force.force == reading.report.force; });
    const std::optional<CommonLogic::PlaceId> command =
      named != brief.forces.end() ? std::optional<CommonLogic::PlaceId>{named->command} : std::nullopt;
    const OwnForcePlace place = PlaceOwnForce(reading, command, view.Orders(), system, _feed.now);
    const std::wstring name =
      named != brief.forces.end() ? Capitalized(Widen(named->name)) : std::format(L"Force {}", reading.report.force.index);
    Mark mark;
    mark.mark = {MapMarkKind::OwnForce, reading.report.force.index, {}};
    mark.worldMeters = place.positionMeters;
    mark.shape = place.presumed ? MarkShape::Hollow : MarkShape::Square;
    mark.color = MARK_SHIP_COLOR;
    mark.name = Upper(name);
    // In flight, where it is bound and when it lands (C-03); an order to it not yet confirmed says so first.
    // Away on its trip, what it looks at and when it is back (D415).
    mark.line = place.presumed             ? std::wstring(L"not yet confirmed")
                : place.flight.has_value() ? BoundLine(system, place.flight->to, place.flight->arrival, _feed)
                : place.trip.has_value()   ? TripLine(*place.trip, contactTag(CommonLogic::ForceId{place.trip->subject}), system, _feed)
                                           : std::wstring(L"your ship");
    const bool away = place.flight.has_value() || place.trip.has_value();
    mark.priority = away ? ScenePriority::Ship : ScenePriority::OwnPlace;
    mark.bound = place.flight.has_value() ? std::optional<CommonLogic::BodyId>{place.flight->to} : std::nullopt;
    mark.flight = place.flight;
    mark.trip = place.trip;
    mark.dockedAt = away ? std::nullopt : std::optional<CommonLogic::BodyId>{place.dockedAt};
    if (place.trip.has_value())
    {
      tripCourses.push_back({mark.mark, *place.trip, place.positionMeters});
    }
    marks.push_back(std::move(mark));
    plans.push_back(place.flight);
  }
  // The seat's survey ships, settlers and freighters, from its bases' last reports, carried along the
  // flights those reports gave (SB.8, D251), and where one is docked away from its base (D411). A guard
  // ship is the force above.
  for (const CommonLogic::OutpostReading& base : view.Outposts())
  {
    for (const CommonLogic::ShipReport& ship : base.report.fleet)
    {
      const std::optional<FleetShipPlace> place = PlaceFleetShip(ship, base.report.body, base.report.asOf, system, _feed.now);
      if (!place.has_value())
      {
        continue;
      }
      Mark mark;
      mark.mark = {MapMarkKind::Fleet, ship.ship, {}};
      mark.worldMeters = place->positionMeters;
      // Where its base's report did not cover it, an outline (D93).
      mark.shape = place->unheard ? MarkShape::Hollow : MarkShape::Square;
      mark.color = MARK_SHIP_COLOR;
      mark.name = Upper(ShipLabel(ship.kind));
      // In flight, where it is bound and when it lands, as its base reported it (C-03); once it should have
      // landed and no report says so, not heard since (D93).
      mark.line = place->unheard              ? L"not heard since " + ClockText(base.report.asOf, _feed.now, _feed.startSinceMonday)
                  : place->flight.has_value() ? BoundLine(system, place->bound, ship.ends.value_or(place->flight->arrival), _feed)
                  : place->docked             ? L"docked at " + Widen(system.BodyAt(place->bound).name)
                                              : std::wstring(L"your ship");
      mark.priority = place->flight.has_value() ? ScenePriority::Ship : ScenePriority::OwnPlace;
      mark.bound = place->flight.has_value() ? std::optional<CommonLogic::BodyId>{place->bound} : std::nullopt;
      mark.flight = place->flight;
      // Docked away, or where it should have landed: parked beside that body (D412).
      mark.dockedAt = place->docked || place->unheard ? std::optional<CommonLogic::BodyId>{place->bound} : std::nullopt;
      if (place->flight.has_value())
      {
        // Its course from where it left to where it lands, as a guard ship's journey is drawn (D411).
        courses.push_back({mark.mark, EndsOf(*place->flight, system, seconds), *place->flight, place->positionMeters});
      }
      marks.push_back(std::move(mark));
      plans.push_back(place->flight);
    }
  }
  double fastest = 0.0;
  struct TrackDrawn
  {
    CommonLogic::TrackReport report;
    CommonLogic::TrackAssessment assessment;
    Color color;
    bool spent = false; // its raid is over: no course or corridor is drawn (C-06)
  };
  std::vector<TrackDrawn> tracks;
  std::optional<std::pair<std::uint32_t, CommonLogic::SimTime>> newest; // the contact held most recently in view
  for (const CommonLogic::Track& track : view.Tracks())
  {
    const CommonLogic::TrackAssessment assessment = view.Assess(track, _feed.now, system);
    const bool trader = IsTrader(view, track.contact);
    Mark mark;
    mark.mark = {MapMarkKind::Track, track.contact.index, {}};
    mark.worldMeters = assessment.positionMeters;
    mark.shape = LookOf(assessment.state).shape;
    mark.color = trader ? MARK_TRADER_COLOR : MARK_CONTACT_COLOR;
    const MapCaption caption = CaptionForContact(track, assessment, _feed.now, system, settlements, _feed.startSinceMonday);
    mark.name = Upper(trader ? std::wstring(L"Trader's ship") : caption.name);
    // In words and times: what it could reach and when, or how it went dark and how long ago (M44).
    mark.line = caption.tagLine.empty() ? std::wstring(LookOf(assessment.state).word) : caption.tagLine;
    // A raid is told in words (C-06): "RAIDERS", inbound for a place, then besieging it.
    const std::optional<RaidTag> raid = trader ? std::nullopt : RaidWords(_feed, track.contact);
    if (raid.has_value())
    {
      mark.name = raid->name;
      if (!raid->line.empty())
      {
        mark.line = raid->line;
      }
    }
    mark.priority = std::ranges::find(deciding, track.contact.index) != deciding.end() ? ScenePriority::Decision : ScenePriority::HomeGroup;
    marks.push_back(std::move(mark));
    tracks.push_back(
      {track.Current().report, assessment, trader ? MARK_TRADER_COLOR : MARK_CONTACT_COLOR, raid.has_value() && raid->spent});
    if (m_pendingNewestContact && assessment.state == CommonLogic::TrackState::Held &&
        (!newest.has_value() || assessment.lastSeen > newest->second))
    {
      newest = std::pair{track.contact.index, assessment.lastSeen};
    }
    fastest = std::max(fastest, TrackSpeedMetersPerSecond(track.Current().report, assessment, _feed.now));
  }
  if (std::exchange(m_pendingNewestContact, false) && newest.has_value())
  {
    // The old-light hint's subject (M25).
    m_selected = MapMark{MapMarkKind::Track, newest->first, {}};
    m_tapPose.reset();
    m_pendingReveal = true;
  }
  if (m_selected.has_value() &&
      (m_selected->kind == MapMarkKind::OwnForce || m_selected->kind == MapMarkKind::Fleet || m_selected->kind == MapMarkKind::Track ||
       m_selected->kind == MapMarkKind::Seat) &&
      std::ranges::none_of(marks, [&](const Mark& _mark) { return SameThing(_mark.mark, *m_selected); }))
  {
    m_selected.reset();
  }
  if (cycle != 0)
  {
    // PageDown and PageUp step the selection through the one order (M50): the contacts with a decision
    // open, the own ships in flight, the seat's place, then the bodies by light from the seat.
    std::vector<MapMark> order;
    for (const ScenePriority priority : {ScenePriority::Decision, ScenePriority::Ship})
    {
      for (const Mark& mark : marks)
      {
        if (mark.priority == priority)
        {
          order.push_back(mark.mark);
        }
      }
    }
    if (_feed.location.flight.has_value())
    {
      order.push_back({MapMarkKind::Seat, 0, {}});
    }
    else if (_feed.location.body.index < system.BodyCount())
    {
      order.push_back({MapMarkKind::Body, _feed.location.body.index, {}});
    }
    const CommonLogic::Vec2 from = _feed.location.PositionAt(system, seconds);
    std::vector<std::pair<double, std::uint16_t>> bodies;
    for (std::size_t each = 0; each < system.BodyCount(); ++each)
    {
      const auto index = static_cast<std::uint16_t>(each);
      const bool docked = !_feed.location.flight.has_value() && _feed.location.body.index == index;
      if (!docked)
      {
        bodies.emplace_back(CommonLogic::Distance(from, system.BodyPositionAt(CommonLogic::BodyId{index}, seconds)), index);
      }
    }
    std::ranges::stable_sort(bodies, {}, &std::pair<double, std::uint16_t>::first);
    for (const auto& [meters, index] : bodies)
    {
      order.push_back({MapMarkKind::Body, index, {}});
    }
    if (!order.empty())
    {
      const auto at = m_selected.has_value()
                        ? std::ranges::find_if(order, [&](const MapMark& _mark) { return SameThing(_mark, *m_selected); })
                        : order.end();
      const auto count = static_cast<std::ptrdiff_t>(order.size());
      const std::ptrdiff_t next = at != order.end() ? ((at - order.begin() + cycle) % count + count) % count
                                  : cycle > 0       ? (cycle - 1) % count
                                                    : ((count + cycle) % count + count) % count;
      m_selected = order[static_cast<std::size_t>(next)];
      m_tapPose.reset();
      m_pendingReveal = true;
      result.chosen = SubjectOf(*m_selected);
    }
  }
  const std::vector<MapTransmission> transmissions = ReadMapTransmissions(view, brief, _feed.now);
  const std::vector<MapJourney> journeys = ReadMapJourneys(view, brief, system, _feed.now);

  // ── The scene, from the known system (D58), and what a tap means in it ───────────────────────
  NeuronClient::TextStyle nameStyle = _ui.Body();
  nameStyle.emPixels = _ui.Pixels(TAG_NAME_MILLIMETERS);
  nameStyle.weight = NeuronClient::FontWeight::Bold;
  nameStyle.singleLine = true;
  NeuronClient::TextStyle lineStyle = _ui.Body();
  lineStyle.emPixels = _ui.Pixels(TAG_LINE_MILLIMETERS);
  lineStyle.singleLine = true;
  const std::optional<CommonLogic::BodyId> home = !m_outposts.empty() ? std::optional<CommonLogic::BodyId>{m_outposts.front()}
                                                  : _feed.location.body.index < system.BodyCount()
                                                    ? std::optional<CommonLogic::BodyId>{_feed.location.body}
                                                    : std::nullopt;
  // How far each group has faded from live to a far place's look (D176): the home group not at all,
  // a governed colony's by how late its report is (D250), any other far group all the way.
  m_groupFades.assign(system.GroupCount(), m_home.has_value() ? 1.0f : 0.0f);
  if (m_home.has_value() && m_home->index < m_groupFades.size())
  {
    m_groupFades[m_home->index] = 0.0f;
    for (const CommonLogic::OutpostReading& base : view.Outposts())
    {
      const CommonLogic::GroupId group = system.BodyAt(base.report.body).group;
      if (group == *m_home || group.index >= m_groupFades.size())
      {
        continue;
      }
      const double meters =
        CommonLogic::Distance(system.BodyPositionAt(base.report.body, seconds), _feed.location.PositionAt(system, seconds));
      const float late =
        ReportLateness(NewestReportOf(view, base.report.body), CommonLogic::LightDelay(meters, _feed.delayScaleHundredths), _feed.now);
      m_groupFades[group.index] = std::min(m_groupFades[group.index], late);
    }
  }
  const auto farness = [this](const SceneDisc& _disc)
  {
    return _disc.kind != SceneDiscKind::Star && _disc.group.has_value() && _disc.group->index < m_groupFades.size()
             ? m_groupFades[_disc.group->index]
             : 0.0f;
  };
  NeuronClient::PerspectiveCamera camera;
  const CommonLogic::Vec2 seatMeters = _feed.location.PositionAt(system, seconds);
  const float clusterHalf = _ui.TargetPixels() * 0.5f;
  // The discs of _scene that are moons huddled into the primary at _primary: drawn, but listed on
  // its card rather than picked out by a finger (M18, D236).
  const auto huddledInto = [&](const SystemScene& _scene, std::size_t _primary)
  {
    std::vector<std::size_t> moons;
    for (std::size_t index = 0; index < _scene.discs.size(); ++index)
    {
      if (_scene.discs[index].primary == _primary && _scene.Huddled(index, _ui.TargetPixels()))
      {
        moons.push_back(index);
      }
    }
    return moons;
  };
  // Where the ship of marks[_index] is parked, if it is at a body (D412): on a short orbit about _center,
  // the body's pixel, beyond its disc as _discs drew it; each further ship at that body a step farther round.
  const auto parkingOf = [&](std::size_t _index, Point _center, std::span<const SceneDisc> _discs) -> std::optional<Mark::Parking>
  {
    const std::optional<CommonLogic::BodyId> body = marks[_index].dockedAt;
    if (!body.has_value())
    {
      return std::nullopt;
    }
    const auto disc = std::ranges::find_if(_discs, [&](const SceneDisc& _disc)
                                           { return _disc.kind == SceneDiscKind::Body && _disc.body == body && _disc.depth > 0.0; });
    if (disc == _discs.end())
    {
      return std::nullopt;
    }
    const auto before = std::span<const Mark>(marks).first(_index);
    const auto already = static_cast<float>(std::ranges::count_if(before, [&](const Mark& _other) { return _other.dockedAt == body; }));
    Mark::Parking parking;
    parking.center = _center;
    parking.radius = std::max(disc->radiusPixels, markRadius) + markRadius * PARKING_RADII;
    parking.angle = PARKING_ANGLE + PARKING_STEP * already;
    return parking;
  };
  const auto onParking = [](const Mark::Parking& _parking)
  {
    return Point{_parking.center.x + std::cos(_parking.angle) * _parking.radius,
                 _parking.center.y + std::sin(_parking.angle) * _parking.radius};
  };
  std::vector<std::size_t> markOf; // the scene's marks, each the index of its mark in marks
  const auto chosenDisc = [&](const SceneDisc& _disc)
  {
    if (!m_selected.has_value())
    {
      return false;
    }
    switch (m_selected->kind)
    {
    case MapMarkKind::Body:
      return _disc.kind == SceneDiscKind::Body && _disc.body.has_value() && _disc.body->index == m_selected->index;
    case MapMarkKind::Primary:
      return _disc.kind == SceneDiscKind::Primary && _disc.group.has_value() && _disc.group->index == m_selected->index;
    case MapMarkKind::Star:
      return _disc.kind == SceneDiscKind::Star;
    default:
      return false;
    }
  };
  // The light layer's line (M56): how long an order there takes from the seat, and until its answer is back.
  const auto signalLine = [&](CommonLogic::Vec2 _at)
  {
    const CommonLogic::SimDuration way = CommonLogic::LightDelay(CommonLogic::Distance(seatMeters, _at), _feed.delayScaleHundredths);
    return L"order " + DurationText(way) + L" · answer " + DurationText(way + way);
  };
  // The home base's line, under siege or recovering as it may be (C-06), and whether it is neither.
  const std::wstring homeLine = home.has_value() ? HomeBaseLine(_feed, *home) : std::wstring(L"home base · live");
  const bool homeWell = homeLine == L"home base · live";
  // What the screen says on a disc's tag (M44), from the same functions as its card.
  const auto describe = [&](const SystemScene& _scene, std::size_t _index) -> std::optional<SceneWords>
  {
    const SceneDisc& disc = _scene.discs[_index];
    const bool chosen = chosenDisc(disc);
    SceneWords words;
    words.priority = ScenePriority::Selection;
    words.always = true;
    if (disc.kind == SceneDiscKind::Star)
    {
      return chosen ? std::optional<SceneWords>{words} : std::nullopt;
    }
    const bool homeGroup = m_home.has_value() && disc.group == m_home;
    // The seat's own place keeps its words, and so does a home base in trouble (C-06).
    const bool seatHere = !_feed.location.flight.has_value() && disc.body == _feed.location.body;
    const bool troubled = disc.body == home && !homeWell;
    const bool signalled = m_lightLayer && (disc.kind == SceneDiscKind::Primary || (!seatHere && !troubled));
    if (signalled)
    {
      words.lines = {signalLine(disc.worldMeters), std::wstring{}};
    }
    if (disc.kind == SceneDiscKind::Primary)
    {
      // A cluster's tag: "· YOU" while the seat is inside it, and the contacts inside it with a
      // decision open; where one word fits, the decision (M44).
      const auto within = [&](CommonLogic::Vec2 _world)
      {
        const NeuronClient::Projected drawn = camera.Project({_world.x, _world.y, 0.0});
        return drawn.depth > 0.0 && std::abs(drawn.pixel.x - disc.pixel.x) <= clusterHalf &&
               std::abs(drawn.pixel.y - disc.pixel.y) <= clusterHalf;
      };
      const bool docked =
        !_feed.location.flight.has_value() && std::ranges::any_of(huddledInto(_scene, _index), [&](std::size_t _moon)
                                                                  { return _scene.discs[_moon].body == _feed.location.body; });
      const bool seatInside = docked || (_feed.location.flight.has_value() && within(seatMeters));
      std::size_t contacts = 0;
      for (const Mark& mark : marks)
      {
        contacts += mark.mark.kind == MapMarkKind::Track && mark.priority == ScenePriority::Decision && within(mark.worldMeters) ? 1 : 0;
      }
      const std::wstring name = Upper(disc.name);
      const std::wstring you = seatInside ? std::wstring(L" · YOU") : std::wstring{};
      const std::wstring decision = contacts > 0 ? std::format(L" · {} contact{}", contacts, contacts == 1 ? L"" : L"s") : std::wstring{};
      if (!you.empty() || !decision.empty())
      {
        words.names = {name + you + decision, name + (decision.empty() ? you : decision)};
      }
      words.priority = chosen ? ScenePriority::Selection : homeGroup ? ScenePriority::HomeGroup : ScenePriority::FarPlace;
      words.always = chosen || homeGroup;
      return words;
    }
    if (!disc.body.has_value() || !m_home.has_value())
    {
      return std::nullopt;
    }
    const BodyCard card = ReadBodyCard(system, *disc.body, view, brief, _feed.location, _feed.now, _feed.delayScaleHundredths, *m_home,
                                       m_outposts, _feed.startSinceMonday);
    const bool seat = disc.body == home || (!_feed.location.flight.has_value() && disc.body == _feed.location.body);
    words.priority = chosen         ? ScenePriority::Selection
                     : seat         ? ScenePriority::Seat
                     : card.hasBase ? ScenePriority::OwnPlace
                     : card.isFar   ? ScenePriority::FarPlace
                                    : ScenePriority::HomeGroup;
    words.always = chosen || !card.isFar;
    words.framed = chosen || (seat && !_scene.Huddled(_index, _ui.TargetPixels()));
    if (signalled)
    {
      return words;
    }
    if (card.isFar)
    {
      // Distance · light · the age of the newest report, and an open offer or an own ship bound there
      // (D176, ADR-040); shorter where it has no room.
      std::wstring age = card.report;
      if (!age.empty())
      {
        age[0] = static_cast<wchar_t>(std::towlower(age[0]));
      }
      std::wstring extras;
      if (std::ranges::find(offered, *disc.body) != offered.end())
      {
        extras += L" · offer open";
      }
      if (std::ranges::any_of(marks, [&](const Mark& _mark) { return _mark.bound == disc.body; }))
      {
        extras += L" · your ship bound";
      }
      words.lines = {card.distance + L" · " + card.light + L" light · " + age + extras, age + extras, std::wstring{}};
    }
    else if (!card.hasBase && card.surveyLine.empty() && !card.live)
    {
      // A body of the home group no survey has reached is seen live, and is not a report (D81).
      words.lines = {L"Live · not surveyed", std::wstring{}};
    }
    return words;
  };
  const auto build = [&]
  {
    camera = m_camera.CameraAt(system, seconds, viewport, perMillimeter);
    SceneInput input;
    input.system = &system;
    input.timeSeconds = seconds;
    input.camera = &camera;
    input.pixelsPerMillimeter = perMillimeter;
    input.starName = CommonLogic::IsValen(brief.system) ? L"Valen" : L"Arden";
    input.home = home;
    input.homeLine = homeLine;
    input.seatMeters = seatMeters;
    input.delayScaleHundredths = _feed.delayScaleHundredths;
    input.memory = &m_sceneMemory;
    if (!_ui.ReducedMotion())
    {
      input.clockSeconds = static_cast<double>(m_clockMilliseconds) / 1000.0;
    }
    if (!_feed.location.flight.has_value() && _feed.location.body.index < system.BodyCount())
    {
      input.docked = _feed.location.body;
    }
    for (const Rect& covered : m_covered)
    {
      input.covered.push_back({covered.left - map.left, covered.top - map.top, covered.right - map.left, covered.bottom - map.top});
    }
    input.measure = [&](std::wstring_view _text, bool _name) { return _ui.Measure(_text, _name ? nameStyle : lineStyle, viewport.width); };
    input.describe = describe;
    // The plane's marks, tagged in the same pass by the same order (M44).
    markOf.clear();
    for (std::size_t index = 0; index < marks.size(); ++index)
    {
      const Mark& mark = marks[index];
      const NeuronClient::Projected drawn = camera.Project({mark.worldMeters.x, mark.worldMeters.y, 0.0});
      if (drawn.depth <= 0.0)
      {
        continue;
      }
      const bool chosen = m_selected.has_value() && SameThing(*m_selected, mark.mark);
      SceneMarkTag tag;
      tag.key = (static_cast<std::uint32_t>(mark.mark.kind) << 16U) | (mark.mark.index & 0xFFFFU);
      tag.pixel = drawn.pixel;
      // A parked ship is tagged where it is parked, beside its disc as the last frame drew it (D412).
      if (const std::optional<Mark::Parking> parking = parkingOf(index, drawn.pixel, m_scene.discs); parking.has_value())
      {
        tag.pixel = onParking(*parking);
      }
      tag.radiusPixels = markRadius;
      tag.names = {mark.name};
      tag.lines = {mark.line, std::wstring{}};
      tag.priority = chosen ? ScenePriority::Selection : mark.priority;
      tag.always = chosen;
      tag.framed = chosen || mark.priority == ScenePriority::Ship || mark.priority == ScenePriority::Decision;
      input.marks.push_back(std::move(tag));
      markOf.push_back(index);
    }
    m_scene = BuildSystemScene(input);
    m_sceneMemory = m_scene.memory;
  };
  build();
  const PlanePainter paint(draw, camera, map);
  for (Mark& mark : marks)
  {
    mark.pixel = paint.ToWindow(mark.worldMeters);
  }
  // A ship at a body is parked on a short orbit beside its disc, so that the body stays in sight and two
  // ships there stand apart (D412).
  for (std::size_t index = 0; index < marks.size(); ++index)
  {
    Mark& mark = marks[index];
    if (!mark.pixel.has_value())
    {
      continue;
    }
    if (const std::optional<Mark::Parking> parking = parkingOf(index, *mark.pixel, m_scene.discs); parking.has_value())
    {
      mark.pixel = onParking(*parking);
      mark.parking = parking;
    }
  }

  // Pointers at the edge to far places and contacts off the view (D176), laid out before a tap is
  // read so that a tap on one reaches it.
  const float inset = _ui.Pixels(EDGE_INSET_MILLIMETERS);
  std::vector<EdgeTag> edges;
  std::vector<std::pair<std::wstring, std::wstring>> edgeWords;
  std::vector<std::pair<Point, Point>> edgeTips; // each chevron, and the way it points
  std::vector<Rect> sceneTags;                   // and the discs drawn as spheres
  sceneTags.reserve(m_scene.tags.size() + m_scene.discs.size() + 1);
  for (const SceneTag& tag : m_scene.tags)
  {
    if (!tag.roomless) // a tag fading out of its room holds none (D228)
    {
      sceneTags.push_back({tag.rect.left + map.left, tag.rect.top + map.top, tag.rect.right + map.left, tag.rect.bottom + map.top});
    }
  }
  for (const SceneDisc& disc : m_scene.discs)
  {
    // A pointer is not laid over a body drawn as a sphere.
    if (disc.depth > 0.0 && !disc.point)
    {
      sceneTags.push_back({disc.pixel.x + map.left - disc.radiusPixels, disc.pixel.y + map.top - disc.radiusPixels,
                           disc.pixel.x + map.left + disc.radiusPixels, disc.pixel.y + map.top + disc.radiusPixels});
    }
  }
  if (m_scene.starEdge.has_value() && m_scene.starEdge->tagged)
  {
    const Rect& rect = m_scene.starEdge->rect;
    sceneTags.push_back({rect.left + map.left, rect.top + map.top, rect.right + map.left, rect.bottom + map.top});
  }
  m_edgeBodies.clear();
  const auto offView = [&](std::optional<Point> _pixel) { return !_pixel.has_value() || !map.Contains(*_pixel); };
  const auto addEdge = [&](const MapMark& _mark, CommonLogic::Vec2 _world, const std::wstring& _name, const std::wstring& _line)
  {
    // The chevron stands at the edge, toward what it points at, and the tag beside it, inward; the
    // two move together, a step at a time along the edge, until the tag is clear of the screen's
    // overlays, the scene's tags and discs, and the other pointers.
    const Point tip = EdgePoint(camera, _world, map, inset);
    const float dx = tip.x - (map.left + map.right) * 0.5f;
    const float dy = tip.y - (map.top + map.bottom) * 0.5f;
    const float length = std::max(std::hypot(dx, dy), 1e-3f);
    const Point direction = {dx / length, dy / length};
    const NeuronClient::Size name = _ui.Measure(_name, nameStyle, viewport.width);
    const float room = markRadius * 3.0f;
    const bool upright = std::abs(tip.x - map.left) < inset * 1.5f || std::abs(tip.x - map.right) < inset * 1.5f;
    const bool right = tip.x > (map.left + map.right) * 0.5f;
    const bool below = tip.y > (map.top + map.bottom) * 0.5f;
    const auto clear = [&](const Rect& _rect)
    {
      const bool inside = _rect.left >= map.left && _rect.right <= map.right && _rect.top >= map.top && _rect.bottom <= map.bottom;
      return inside && std::ranges::none_of(m_covered, [&](const Rect& _covered) { return Overlaps(_covered, _rect); }) &&
             std::ranges::none_of(sceneTags, [&](const Rect& _tag) { return Overlaps(_tag, _rect); }) &&
             std::ranges::none_of(edges, [&](const EdgeTag& _other) { return Overlaps(_other.target, _rect); });
    };
    // The chevron is kept clear as the tag is.
    const float tipSize = markRadius * 1.6f;
    const auto place = [&](Point _chevron, const Rect& _rect, std::wstring _shownLine)
    {
      const Rect both = {std::min(_rect.left, _chevron.x - tipSize), std::min(_rect.top, _chevron.y - tipSize),
                         std::max(_rect.right, _chevron.x + tipSize), std::max(_rect.bottom, _chevron.y + tipSize)};
      if (!clear(both))
      {
        return false;
      }
      edges.push_back({_mark, both, _rect});
      edgeWords.emplace_back(_name, std::move(_shownLine));
      edgeTips.emplace_back(_chevron, direction);
      return true;
    };
    // The full tag, near the true place along its edge.
    {
      const NeuronClient::Size line = _ui.Measure(_line, lineStyle, viewport.width);
      const float width = std::max(name.width, line.width) + _ui.Pixels(TAG_TEXT_INSET_MILLIMETERS * 2.0);
      const float height = name.height + line.height;
      for (int step = 0; step < EDGE_TRIES; ++step)
      {
        const int away = (step + 1) / 2; // 0, 1, 1, 2, 2, ...: one way, then the other
        const float shift = static_cast<float>(away) * (step % 2 == 0 ? 1.0f : -1.0f) * (upright ? height : width * 0.5f);
        const Point chevron = upright ? Point{tip.x, std::clamp(tip.y + shift, map.top + inset, map.bottom - inset)}
                                      : Point{std::clamp(tip.x + shift, map.left + inset, map.right - inset), tip.y};
        Rect rect;
        if (upright)
        {
          const float left = right ? chevron.x - room - width : chevron.x + room;
          rect = {left, chevron.y - height * 0.5f, left + width, chevron.y + height * 0.5f};
        }
        else
        {
          const float left = std::clamp(chevron.x - width * 0.5f, map.left + inset, std::max(map.left + inset, map.right - inset - width));
          const float top = below ? chevron.y - room - height : chevron.y + room;
          rect = {left, top, left + width, top + height};
        }
        if (place(chevron, rect, _line))
        {
          return true;
        }
      }
    }
    // Where it has no clear place, the compact one, the name alone (D204): the distance and the light
    // are on the card a tap on the pointer opens. It may stand anywhere along any edge, or rows in
    // from one, as the top is all drawn over by the title and the controls, nearest the true place
    // first; its chevron still points the true way.
    const float width = name.width + _ui.Pixels(TAG_TEXT_INSET_MILLIMETERS * 2.0);
    const float height = name.height;
    enum class Edge : std::uint8_t
    {
      Top,
      Bottom,
      Left,
      Right
    };
    struct Spot
    {
      Point chevron;
      Edge edge = Edge::Top;
      float rank = 0.0f;
    };
    std::vector<Spot> spots;
    const float stepAcross = std::max(width * 0.5f, 1.0f);
    const float stepDown = std::max(height, 1.0f);
    const int across = static_cast<int>((map.Width() - inset * 2.0f) / stepAcross) + 1;
    const int down = static_cast<int>((map.Height() - inset * 2.0f) / stepDown) + 1;
    for (int row = 0; row < EDGE_COMPACT_ROWS; ++row)
    {
      const float inY = static_cast<float>(row) * height * 1.2f;
      const float inX = static_cast<float>(row) * width * 0.5f;
      for (int index = 0; index < across; ++index)
      {
        const float x = map.left + inset + static_cast<float>(index) * stepAcross;
        spots.push_back({{x, map.top + inset + inY}, Edge::Top});
        spots.push_back({{x, map.bottom - inset - inY}, Edge::Bottom});
      }
      for (int index = 0; index < down; ++index)
      {
        const float y = map.top + inset + static_cast<float>(index) * stepDown;
        spots.push_back({{map.left + inset + inX, y}, Edge::Left});
        spots.push_back({{map.right - inset - inX, y}, Edge::Right});
      }
    }
    for (Spot& spot : spots)
    {
      spot.rank = std::hypot(spot.chevron.x - tip.x, spot.chevron.y - tip.y);
    }
    std::ranges::stable_sort(spots, {}, &Spot::rank);
    for (const Spot& spot : spots)
    {
      Rect rect;
      switch (spot.edge)
      {
      case Edge::Top:
      case Edge::Bottom:
      {
        const float left =
          std::clamp(spot.chevron.x - width * 0.5f, map.left + inset, std::max(map.left + inset, map.right - inset - width));
        const float top = spot.edge == Edge::Bottom ? spot.chevron.y - room - height : spot.chevron.y + room;
        rect = {left, top, left + width, top + height};
        break;
      }
      case Edge::Left:
      case Edge::Right:
      {
        const float left = spot.edge == Edge::Right ? spot.chevron.x - room - width : spot.chevron.x + room;
        rect = {left, spot.chevron.y - height * 0.5f, left + width, spot.chevron.y + height * 0.5f};
        break;
      }
      }
      if (place(spot.chevron, rect, std::wstring{}))
      {
        return true;
      }
    }
    return false;
  };
  // In the one order (M50): the selection, the home base, the contacts with a decision open, the far
  // places, then the other contacts. Each is pointed at once.
  std::vector<MapMark> pointed;
  const auto pointAtDisc = [&](const SceneDisc& _disc)
  {
    if (_disc.kind == SceneDiscKind::Star)
    {
      return; // its light at the edge points at it (M42)
    }
    const MapMark mark = _disc.kind == SceneDiscKind::Body && _disc.body.has_value()
                           ? MapMark{MapMarkKind::Body, _disc.body->index, {}}
                           : MapMark{MapMarkKind::Primary, _disc.group.value_or(CommonLogic::GroupId{}).index, {}};
    if (!offView(paint.ToWindow(_disc.worldMeters)) ||
        std::ranges::any_of(pointed, [&](const MapMark& _other) { return SameThing(_other, mark); }))
    {
      return;
    }
    pointed.push_back(mark);
    if (addEdge(mark, _disc.worldMeters, Upper(_disc.name),
                m_lightLayer ? signalLine(_disc.worldMeters)
                             : SceneDistanceText(CommonLogic::Distance(seatMeters, _disc.worldMeters), _feed.delayScaleHundredths)) &&
        _disc.body.has_value())
    {
      m_edgeBodies.push_back(*_disc.body);
    }
  };
  const auto pointAtMark = [&](const Mark& _mark)
  {
    if (!offView(_mark.pixel) || std::ranges::any_of(pointed, [&](const MapMark& _other) { return SameThing(_other, _mark.mark); }))
    {
      return;
    }
    pointed.push_back(_mark.mark);
    static_cast<void>(addEdge(_mark.mark, _mark.worldMeters, _mark.name, _mark.line));
  };
  if (m_selected.has_value())
  {
    for (const SceneDisc& disc : m_scene.discs)
    {
      if (chosenDisc(disc))
      {
        pointAtDisc(disc);
      }
    }
    for (const Mark& mark : marks)
    {
      if (SameThing(mark.mark, *m_selected))
      {
        pointAtMark(mark);
      }
    }
  }
  for (const SceneDisc& disc : m_scene.discs)
  {
    if (!m_outposts.empty() && disc.kind == SceneDiscKind::Body && disc.body == m_outposts.front())
    {
      pointAtDisc(disc);
    }
  }
  for (const Mark& mark : marks)
  {
    if (mark.priority == ScenePriority::Decision)
    {
      pointAtMark(mark);
    }
  }
  for (std::size_t index = 0; index < m_scene.discs.size(); ++index)
  {
    // A moon inside its primary's target goes where its primary goes, and is not pointed at alone.
    const SceneDisc& disc = m_scene.discs[index];
    if (disc.kind == SceneDiscKind::Body && disc.body.has_value() && m_home.has_value() && disc.group != m_home &&
        !m_scene.Huddled(index, _ui.TargetPixels()))
    {
      pointAtDisc(disc);
    }
  }
  for (const Mark& mark : marks)
  {
    if (mark.mark.kind == MapMarkKind::Track)
    {
      pointAtMark(mark);
    }
  }

  // What a tap on the next frame reads: what this one drew (M16).
  m_drawnEdges = edges;
  m_drawnMarks.clear();
  for (const Mark& mark : marks)
  {
    m_drawnMarks.push_back({mark.mark, mark.pixel, mark.worldMeters, mark.name, mark.line});
  }
  // The group the crumb names (M49).
  m_focusGroup.reset();
  {
    float nearest = std::numeric_limits<float>::max();
    for (std::size_t index = 0; index < m_scene.discs.size(); ++index)
    {
      const SceneDisc& disc = m_scene.discs[index];
      const bool onView = disc.depth > 0.0 && disc.pixel.x >= 0.0f && disc.pixel.y >= 0.0f && disc.pixel.x <= viewport.width &&
                          disc.pixel.y <= viewport.height;
      if (disc.kind != SceneDiscKind::Primary || !disc.group.has_value() || !onView)
      {
        continue;
      }
      const float apart = std::hypot(disc.pixel.x - viewport.width * 0.5f, disc.pixel.y - viewport.height * 0.5f);
      if (apart < nearest)
      {
        nearest = apart;
        m_focusGroup = huddledInto(m_scene, index).empty() ? disc.group : std::nullopt;
      }
    }
  }
  // A selected primary's cluster: the moons, ships and contacts inside its target, by light from the
  // seat (M18).
  m_members.clear();
  if (m_selected.has_value() && m_selected->kind == MapMarkKind::Primary)
  {
    const auto primary = std::ranges::find_if(
      m_scene.discs, [&](const SceneDisc& _disc)
      { return _disc.kind == SceneDiscKind::Primary && _disc.group.has_value() && _disc.group->index == m_selected->index; });
    if (primary != m_scene.discs.end())
    {
      const std::size_t primaryIndex = static_cast<std::size_t>(primary - m_scene.discs.begin());
      const CommonLogic::Vec2 seat = _feed.location.PositionAt(system, seconds);
      std::vector<std::pair<double, CardMember>> inside;
      for (const std::size_t moon : huddledInto(m_scene, primaryIndex))
      {
        const SceneDisc& disc = m_scene.discs[moon];
        if (disc.body.has_value())
        {
          inside.push_back({CommonLogic::Distance(seat, disc.worldMeters), {MapMark{MapMarkKind::Body, disc.body->index, {}}, disc.name}});
        }
      }
      const Point at = {primary->pixel.x + map.left, primary->pixel.y + map.top};
      const float half = _ui.TargetPixels() * 0.5f;
      for (const DrawnMark& drawn : m_drawnMarks)
      {
        if ((drawn.mark.kind == MapMarkKind::OwnForce || drawn.mark.kind == MapMarkKind::Fleet || drawn.mark.kind == MapMarkKind::Track) &&
            drawn.pixel.has_value() && std::abs(drawn.pixel->x - at.x) <= half && std::abs(drawn.pixel->y - at.y) <= half)
        {
          inside.push_back({CommonLogic::Distance(seat, drawn.worldMeters), {drawn.mark, Capitalized(Lower(drawn.name))}});
        }
      }
      std::ranges::stable_sort(inside, {}, &std::pair<double, CardMember>::first);
      for (auto& [meters, member] : inside)
      {
        m_members.push_back(std::move(member));
      }
    }
  }
  m_drawnOrigin = {map.left, map.top};

  // ── The view, back to front: the sky, the rings, the bodies far to near, the plane's marks ─────
  draw.FillRect(map, theme.background);
  draw.SetViewBasis(SkyBasis(camera));
  draw.FillBackdrop(map, static_cast<float>(camera.FocalPixels()), static_cast<float>(SKY_STAR_CELL_MILLIMETERS * m_pixelsPerMillimeter),
                    Color{SKY_SHARE, SKY_SHARE, SKY_SHARE, 1.0f});
  draw.SetViewBasis({});
  if (m_scene.starEdge.has_value() && m_scene.starEdge->glow > 0.0f)
  {
    // Off the view, the star's light rises from the edge it lies beyond, under the rings and the
    // bodies, as it fades in past the corona's reach (M42).
    const Point at = {m_scene.starEdge->pixel.x + map.left, m_scene.starEdge->pixel.y + map.top};
    const float glow = m_scene.starEdge->glow;
    const float span = std::min(viewport.width, viewport.height);
    const Point beyond = {at.x + (at.x - map.Center().x) * EDGE_LIGHT_BEYOND_SHARE,
                          at.y + (at.y - map.Center().y) * EDGE_LIGHT_BEYOND_SHARE};
    for (const EdgeLight& light : EDGE_LIGHTS)
    {
      draw.FillGlow(beyond, span * light.share, light.color.WithAlpha(light.color.alpha * glow));
    }
  }
  // ── 1, the world (AC-19): the bodies far to near, the star with its corona among them ────────────
  const float ringWidth = std::max(1.0f, _ui.Pixels(RING_WIDTH_MILLIMETERS));
  std::vector<Cover> covers;
  // A point mark where a body is too small to draw, and how opaque, drawn with the diagram.
  std::vector<std::pair<Point, float>> points;
  const NeuronClient::ViewBasis bodyBasis = BodyBasis(camera);
  // A far place, outside the home group, is drawn faded, as last reported: what the seat knows of it
  // is as old as its light (D176, D193).
  const float findable = static_cast<float>(SCENE_FINDABLE_MILLIMETERS * perMillimeter);
  for (const SceneDisc& disc : m_scene.discs)
  {
    // Every body is drawn where it is, a moon over its primary where they meet (D236): nothing appears
    // or goes as the view zooms.
    if (disc.depth <= 0.0)
    {
      continue;
    }
    const Point at = {disc.pixel.x + map.left, disc.pixel.y + map.top};
    const float reach = disc.kind == SceneDiscKind::Star
                          ? disc.radiusPixels * SCENE_CORONA_REACH_SHARE + _ui.Pixels(SCENE_CORONA_REACH_MILLIMETERS)
                          : std::max(disc.radiusPixels, findable * POINT_RING_SHARE);
    if (at.x + reach < map.left || at.x - reach > map.right || at.y + reach < map.top || at.y - reach > map.bottom)
    {
      continue;
    }
    if (disc.kind == SceneDiscKind::Star)
    {
      // The star is its own light (D189): its photosphere, then its glow added over it and round it.
      draw.FillPhotosphere(at, disc.radiusPixels, Color{1.0f, 1.0f, 1.0f, 1.0f}, m_starSeconds);
      draw.AddCorona(at, disc.radiusPixels, reach, Color{1.0f, 1.0f, 1.0f, 1.0f}, 1.0f, m_starSeconds);
      covers.push_back({at, disc.radiusPixels + ringWidth});
      result.starShown = true;
      continue;
    }
    const float away = farness(disc);
    const float fade = std::lerp(1.0f, FAR_FADE, away);
    // The point mark and the sphere cross-fade by the drawn radius (M39).
    if (disc.sphere < 0.99f)
    {
      points.emplace_back(at, std::lerp(1.0f, FAR_TAG_ALPHA, away) * (1.0f - disc.sphere));
    }
    // Drawn down to nothing, not to a cutoff: a cutoff is a step, and a sphere at 5% that vanishes in
    // one 1.10x step of the zoom is a pop (M36, AC-17).
    if (disc.sphere <= 0.0f)
    {
      continue;
    }
    const float sphereAlpha = disc.sphere;
    // A ring stops at the disc, by a gap that opens as the disc fades in, so nothing pops (AC-17).
    covers.push_back({at, (disc.radiusPixels + ringWidth) * std::clamp(sphereAlpha * 2.0f - 0.5f, 0.0f, 1.0f)});
    const SurfaceLook look = SurfaceFor(disc.name);
    using NeuronClient::SurfacePalette;
    const Color air = look.palette == SurfacePalette::Rust       ? Color{0.65f, 0.35f, 0.19f, 0.12f}
                      : look.palette == SurfacePalette::Ice      ? Color{0.45f, 0.65f, 0.85f, 0.08f}
                      : look.palette == SurfacePalette::GasGiant ? Color{0.85f, 0.76f, 0.60f, 0.10f}
                                                                 : Color{0.0f, 0.0f, 0.0f, 0.0f};
    if (air.alpha > 0.0f && away <= 0.0f && disc.radiusPixels > _ui.Pixels(HALO_LEAST_MILLIMETERS))
    {
      draw.FillGlow(at, disc.radiusPixels * HALO_SCALE, air.WithAlpha(air.alpha * sphereAlpha));
    }
    draw.SetViewBasis(bodyBasis);
    draw.FillSurface(at, disc.radiusPixels, look.palette, look.seed,
                     Color{fade, fade, fade, std::lerp(1.0f, FAR_ALPHA, away) * sphereAlpha}, static_cast<float>(disc.light.right),
                     static_cast<float>(disc.light.up), static_cast<float>(disc.light.toward));
    draw.SetViewBasis({});
  }

  // ── 2, the diagram (AC-19): flat theme tokens over the world, never lit ──────────────────────────
  // Each ring once, as hairline polylines cut where they leave the view (M41) and where a body stands.
  const DrawList::Mark diagram = draw.Here();
  const float leastChord = RING_LEAST_CHORD_PIXELS;
  std::vector<Point> piece;
  std::vector<std::pair<float, float>> open;
  for (const SceneRing& ring : m_scene.rings)
  {
    // Fainter far off and stronger near, by where on the screen it stands between its own top and foot.
    float ringTop = map.bottom;
    float ringFoot = map.top;
    for (const std::vector<Point>& run : ring.runs)
    {
      for (const Point& at : run)
      {
        ringTop = std::min(ringTop, std::max(at.y + map.top, map.top));
        ringFoot = std::max(ringFoot, std::min(at.y + map.top, map.bottom));
      }
    }
    int shade = -1;
    Color color = theme.accent;
    for (const std::vector<Point>& run : ring.runs)
    {
      piece.clear();
      for (std::size_t index = 1; index < run.size(); ++index)
      {
        const Point from = {run[index - 1].x + map.left, run[index - 1].y + map.top};
        const Point to = {run[index].x + map.left, run[index].y + map.top};
        const float nearness = std::clamp((from.y - ringTop) / std::max(ringFoot - ringTop, 1.0f), 0.0f, 1.0f);
        if (const int now = static_cast<int>(nearness * static_cast<float>(RING_SHADES)); now != shade)
        {
          draw.Polyline(piece, ringWidth, color, leastChord);
          if (!piece.empty())
          {
            const Point last = piece.back();
            piece.assign(1, last);
          }
          shade = now;
          color =
            theme.accent.WithAlpha(theme.accent.alpha * ring.alpha *
                                   std::lerp(RING_FAR_ALPHA, RING_NEAR_ALPHA, static_cast<float>(now) / static_cast<float>(RING_SHADES)));
        }
        const auto segment = NeuronClient::ClipToRect(from, to, map);
        if (!segment.has_value())
        {
          draw.Polyline(piece, ringWidth, color, leastChord);
          piece.clear();
          continue;
        }
        const auto [start, end] = *segment;
        Uncovered(start, end, covers, open);
        for (const auto& [enter, leave] : open)
        {
          const Point a = enter <= 0.0f ? start : Point{start.x + (end.x - start.x) * enter, start.y + (end.y - start.y) * enter};
          const Point b = leave >= 1.0f ? end : Point{start.x + (end.x - start.x) * leave, start.y + (end.y - start.y) * leave};
          if (piece.empty() || piece.back().x != a.x || piece.back().y != a.y)
          {
            draw.Polyline(piece, ringWidth, color, leastChord);
            piece.assign(1, a);
          }
          piece.push_back(b);
        }
        if (open.empty() || open.back().second < 1.0f || end.x != to.x || end.y != to.y)
        {
          draw.Polyline(piece, ringWidth, color, leastChord);
          piece.clear();
        }
      }
      draw.Polyline(piece, ringWidth, color, leastChord);
    }
  }
  const auto covered = [&](Point _at)
  {
    return std::ranges::any_of(covers,
                               [&](const Cover& _cover) { return NeuronClient::Distance(_at, _cover.center) < _cover.radiusPixels; });
  };
  // Behind each body, the arc of its orbit it has just run, brightest at the body: which way it goes
  // round (M55), in the home's colour for the home body.
  for (const SceneRing& ring : m_scene.rings)
  {
    const auto mover = std::ranges::find_if(m_scene.discs, [&](const SceneDisc& _disc) { return SceneKeyOf(_disc) == ring.mover; });
    if (ring.trailAlpha <= 0.0f || mover == m_scene.discs.end() || mover->depth <= 0.0)
    {
      continue;
    }
    const bool atHome = mover->kind == SceneDiscKind::Body && home.has_value() && mover->body == home;
    const Color tone = atHome ? theme.home : theme.accent;
    const Point middle = {mover->pixel.x + map.left, mover->pixel.y + map.top};
    const float clear = std::max(mover->radiusPixels + _ui.Pixels(atHome ? TRAIL_CLEAR_OF_HOME_MILLIMETERS : TRAIL_CLEAR_MILLIMETERS),
                                 findable * POINT_RING_SHARE);
    std::optional<Point> from;
    for (int part = 0; part <= TRAIL_PARTS; ++part)
    {
      const double share = static_cast<double>(part) / TRAIL_PARTS;
      const double angle = ring.moverRadians + ring.behindRadians * TRAIL_RADIANS * share;
      const std::optional<Point> at =
        paint.ToWindow(ring.centerMeters + CommonLogic::Vec2{std::cos(angle), std::sin(angle)} * ring.radiusMeters);
      if (from.has_value() && at.has_value() && !covered(*at) && NeuronClient::Distance(*at, middle) > clear)
      {
        if (const auto cut = NeuronClient::ClipToRect(*from, *at, map); cut.has_value())
        {
          const std::array<Point, 2> chord = {cut->first, cut->second};
          const float left = 1.0f - static_cast<float>(share);
          draw.Polyline(chord, _ui.Pixels(TRAIL_GLOW_MILLIMETERS), tone.WithAlpha(TRAIL_GLOW_ALPHA * left * ring.trailAlpha));
          draw.Polyline(chord, _ui.Pixels(TRAIL_WIDTH_MILLIMETERS), tone.WithAlpha(TRAIL_ALPHA * left * left * ring.trailAlpha));
        }
      }
      from = at;
    }
  }
  if (m_lightLayer)
  {
    // How far a signal from the seat has gone after a round time (M56), dashed, under every tag.
    const auto underTag = [&](Point _at)
    {
      return std::ranges::any_of(sceneTags, [&](const Rect& _tag) { return _tag.Contains(_at); }) ||
             std::ranges::any_of(edges, [&](const EdgeTag& _edge) { return _edge.target.Contains(_at); });
    };
    const auto around = [&](double _angle, double _radius)
    { return seatMeters + CommonLogic::Vec2{std::cos(_angle), std::sin(_angle)} * _radius; };
    const double acrossMeters = m_camera.MetersPerMillimeter() * viewport.width / perMillimeter;
    std::vector<Rect> worded;
    for (const SceneLightRing& ring : SceneLightRings(acrossMeters, _feed.delayScaleHundredths))
    {
      const Color tone = theme.home.WithAlpha(LIGHT_RING_ALPHA * ring.alpha);
      constexpr double PIECE_RADIANS = 2.0 * std::numbers::pi / LIGHT_RING_PIECES;
      for (int each = 0; each < LIGHT_RING_PIECES; each += 2)
      {
        const double start = PIECE_RADIANS * each;
        const CommonLogic::Vec2 from = around(start, ring.radiusMeters);
        if (const std::optional<Point> on = paint.ToWindow(from); on.has_value() && !covered(*on) && !underTag(*on))
        {
          paint.Line(from, around(start + PIECE_RADIANS * LIGHT_RING_DASH_SHARE, ring.radiusMeters),
                     _ui.Pixels(LIGHT_RING_WIDTH_MILLIMETERS), tone);
        }
      }
      // Its time, on it, at the first clear place out from its top.
      const std::wstring words = SceneLightRingText(ring.milliseconds);
      const NeuronClient::Size size = _ui.Measure(words, lineStyle, viewport.width);
      for (int attempt = 0; attempt < LIGHT_RING_WORD_TRIES; ++attempt)
      {
        const int steps = (attempt + 1) / 2; // one way, then the other
        const double aside = LIGHT_RING_WORD_STEP_RADIANS * steps * (attempt % 2 == 0 ? 1.0 : -1.0);
        const std::optional<Point> at = paint.ToWindow(around(std::numbers::pi * 0.5 - camera.TurnRadians() + aside, ring.radiusMeters));
        if (!at.has_value())
        {
          continue;
        }
        const Rect rect = {at->x - size.width * 0.5f, at->y - size.height * 0.5f, at->x + size.width * 0.5f, at->y + size.height * 0.5f};
        const Rect room = rect.Inflated(_ui.Pixels(LIGHT_RING_WORD_ROOM_MILLIMETERS));
        const auto meets = [&](const Rect& _other) { return Overlaps(room, _other); };
        if (room.left < map.left || room.right > map.right || room.top < map.top || room.bottom > map.bottom ||
            std::ranges::any_of(m_covered, meets) || std::ranges::any_of(sceneTags, meets) || std::ranges::any_of(worded, meets) ||
            std::ranges::any_of(edges, [&](const EdgeTag& _edge) { return meets(_edge.target); }))
        {
          continue;
        }
        draw.FillRect(rect.Inflated(_ui.Pixels(LIGHT_RING_WORD_ROOM_MILLIMETERS * 0.5)),
                      theme.background.WithAlpha(FRAME_PLATE_ALPHA * ring.alpha), _ui.Pixels(FRAME_CORNER_MILLIMETERS));
        draw.Text(words, lineStyle, {rect.left, rect.top, rect.right + 4.0f, rect.bottom}, theme.home.WithAlpha(ring.alpha));
        worded.push_back(room);
        break;
      }
    }
  }
  // The point marks of bodies too small to draw, cross-faded with their spheres (M39).
  for (const auto& [at, pointAlpha] : points)
  {
    draw.FillCircle(at, findable, theme.text.WithAlpha(POINT_ALPHA * pointAlpha));
    draw.StrokeCircle(at, findable * POINT_RING_SHARE, 1.0f, theme.text.WithAlpha(POINT_RING_ALPHA * pointAlpha));
  }

  // Home belongs to the first outpost in the report. Recenter can follow a different active outpost.
  if (!view.Outposts().empty())
  {
    for (const SceneDisc& disc : m_scene.discs)
    {
      if (disc.body != view.Outposts().front().report.body || disc.depth <= 0.0 || disc.sphere <= 0.0f)
      {
        continue;
      }
      const Point at = {map.left + disc.pixel.x, map.top + disc.pixel.y};
      const float size = _ui.Pixels(1.2);
      const float radius = disc.radiusPixels + size;
      const float stroke = std::max(1.0f, _ui.Pixels(0.23));
      // Ease out before the moon shares its primary's tap target (D236). Keep the YOU tag.
      float visibility = disc.sphere;
      if (disc.primary.has_value())
      {
        const SceneDisc& primary = m_scene.discs[*disc.primary];
        if (primary.depth > 0.0)
        {
          const float apart = std::max(std::abs(disc.pixel.x - primary.pixel.x), std::abs(disc.pixel.y - primary.pixel.y));
          const float free = std::clamp(apart / _ui.TargetPixels() - 0.5f, 0.0f, 1.0f);
          visibility *= free * free * (3.0f - 2.0f * free);
        }
      }
      if (visibility <= 0.0f)
      {
        continue;
      }
      const Color cyan = theme.home.WithAlpha(visibility);
      // Leave space for the house at the top. The four selection corners remain outside the arcs.
      constexpr float PI = std::numbers::pi_v<float>;
      for (int quadrant = 0; quadrant < 4; ++quadrant)
      {
        std::array<Point, 17> arc;
        for (std::size_t step = 0; step < arc.size(); ++step)
        {
          const float angle = (static_cast<float>(quadrant) + 0.14f + 0.72f * static_cast<float>(step) / 16.0f) * PI * 0.5f;
          arc[step] = {at.x + radius * std::cos(angle), at.y + radius * std::sin(angle)};
        }
        draw.Polyline(arc, stroke * 1.9f, cyan);
      }
      draw.FillGlow(at, radius * 1.9f, theme.home.WithAlpha(0.13f * visibility));
      // Three ticks out from it, and the house where the fourth would be.
      for (const Point way : {Point{1.0f, 0.0f}, Point{-1.0f, 0.0f}, Point{0.0f, 1.0f}})
      {
        const float inner = radius + size * 0.5f;
        const float outer = radius + size * 1.5f;
        draw.Line({at.x + way.x * inner, at.y + way.y * inner}, {at.x + way.x * outer, at.y + way.y * outer}, stroke,
                  cyan.WithAlpha(0.7f * visibility));
      }
      const float top = at.y - radius;
      draw.Line({at.x - size, top}, {at.x, top - size}, stroke, cyan);
      draw.Line({at.x, top - size}, {at.x + size, top}, stroke, cyan);
      draw.StrokeRect({at.x - size * 0.64f, top, at.x + size * 0.64f, top + size * 0.8f}, cyan, stroke);
    }
  }

  // The seat's orders in flight, at light speed, and its ships' courses, on the plane.
  for (const MapTransmission& transmission : transmissions)
  {
    if (transmission.path.has_value())
    {
      paint.Dashed(transmission.path->sentFromMeters, transmission.path->landsAtMeters, _ui.Pixels(1.2), theme.motion.WithAlpha(0.30f));
      if (const std::optional<Point> at = paint.ToWindow(transmission.positionMeters); at.has_value() && map.Contains(*at))
      {
        draw.FillCircle(*at, markRadius * 0.5f, theme.motion.WithAlpha(0.8f));
      }
      if (transmission.phase == TransmissionPhase::InTransit && _feed.delayScaleHundredths > 0)
      {
        fastest =
          std::max(fastest, CommonLogic::SPEED_OF_LIGHT_METERS_PER_SECOND * 100.0 / static_cast<double>(_feed.delayScaleHundredths));
      }
    }
  }
  for (const MapJourney& journey : journeys)
  {
    courses.push_back({{MapMarkKind::OwnForce, journey.force.index, {}}, journey.ends, journey.flight, journey.positionMeters});
  }
  // An own ship's line: a faint glow along the whole of it, dashed where the ship has flown, bright ahead
  // of it with a chevron now and then that says which way it goes. Chosen, brighter (D411, D412).
  const auto drawCourse = [&](CommonLogic::Vec2 _from, CommonLogic::Vec2 _ship, CommonLogic::Vec2 _to, bool _chosen)
  {
    paint.Line(_from, _to, _ui.Pixels(COURSE_GLOW_MILLIMETERS), MARK_SHIP_COLOR.WithAlpha(_chosen ? 0.18f : 0.11f));
    paint.Dashed(_from, _ship, _ui.Pixels(COURSE_DASH_MILLIMETERS), MARK_SHIP_COLOR.WithAlpha(_chosen ? 0.9f : 0.75f),
                 _ui.Pixels(COURSE_FLOWN_MILLIMETERS));
    paint.Line(_ship, _to, _ui.Pixels(_chosen ? COURSE_AHEAD_CHOSEN_MILLIMETERS : COURSE_AHEAD_MILLIMETERS),
               MARK_SHIP_COLOR.WithAlpha(_chosen ? 1.0f : 0.85f));
    const auto ahead = paint.Segment(_ship, _to);
    if (!ahead.has_value())
    {
      return;
    }
    const float length = NeuronClient::Distance(ahead->first, ahead->second);
    const float every = _ui.Pixels(COURSE_CHEVRON_EVERY_MILLIMETERS);
    const float size = _ui.Pixels(COURSE_CHEVRON_MILLIMETERS);
    // The last one leaves the landing's ring clear.
    const auto count = static_cast<int>(length / every);
    for (int each = 0; each < count; ++each)
    {
      const float along = every * (static_cast<float>(each) + 0.7f);
      const Point way = {(ahead->second.x - ahead->first.x) / length, (ahead->second.y - ahead->first.y) / length};
      const Point tip = {ahead->first.x + way.x * along, ahead->first.y + way.y * along};
      for (const float side : {-1.0f, 1.0f})
      {
        draw.Line({tip.x - (way.x + way.y * side) * size, tip.y - (way.y - way.x * side) * size}, tip,
                  _ui.Pixels(COURSE_CHEVRON_STROKE_MILLIMETERS), MARK_SHIP_COLOR);
      }
    }
  };
  // Each own ship's course, with a tick where its drive turns, and a ring where it lands.
  for (const Course& course : courses)
  {
    const bool chosen = m_selected.has_value() && SameThing(*m_selected, course.mark);
    const CommonLogic::Vec2 from = course.ends.fromMeters;
    const CommonLogic::Vec2 to = course.ends.toMeters;
    drawCourse(from, course.shipMeters, to, chosen);
    const std::optional<Point> landing = paint.ToWindow(to);
    const auto tick = [&](double _elapsedSeconds)
    {
      // Where the drive turns: the flip to brake on a burn to the midpoint, or each end of a coast.
      if (course.flight.distanceMeters <= 0.0 || !landing.has_value())
      {
        return;
      }
      const double share = std::clamp(course.flight.DistanceCoveredMetersAt(_elapsedSeconds) / course.flight.distanceMeters, 0.0, 1.0);
      const std::optional<Point> at = paint.ToWindow(from + (to - from) * share);
      if (!at.has_value() || !map.Contains(*at))
      {
        return;
      }
      const float dx = landing->x - at->x;
      const float dy = landing->y - at->y;
      const float apart = std::hypot(dx, dy);
      if (apart < 1.0f)
      {
        return;
      }
      const Point across = {-dy / apart * markRadius * 0.9f, dx / apart * markRadius * 0.9f};
      draw.Line({at->x - across.x, at->y - across.y}, {at->x + across.x, at->y + across.y}, 1.5f,
                MARK_SHIP_COLOR.WithAlpha(chosen ? 0.9f : 0.6f));
    };
    tick(course.flight.burnSeconds);
    if (course.flight.coastSeconds > 0.0)
    {
      tick(course.flight.burnSeconds + course.flight.coastSeconds);
    }
    if (landing.has_value() && map.Contains(*landing))
    {
      draw.StrokeCircle(*landing, markRadius * 1.7f, chosen ? 2.0f : 1.4f, MARK_SHIP_COLOR.WithAlpha(chosen ? 1.0f : 0.7f));
      draw.FillCircle(*landing, markRadius * 0.4f, MARK_SHIP_COLOR.WithAlpha(chosen ? 1.0f : 0.7f));
    }
  }
  // Each trip out and back (D415), in the same look along its one line from home: dashed where it has
  // flown on this leg, bright ahead of it to where the leg ends, a tick where its drive turns over, a
  // small ring where it comes to rest and turns for home, and the ring where it lands, at home.
  for (const TripCourse& course : tripCourses)
  {
    const bool chosen = m_selected.has_value() && SameThing(*m_selected, course.mark);
    const CommonLogic::Trip& trip = course.trip;
    const CommonLogic::Vec2 homeMeters = system.BodyPositionAt(trip.home, seconds);
    const CommonLogic::Vec2 pass = homeMeters + trip.direction * trip.passMeters;
    const CommonLogic::Vec2 rest = homeMeters + trip.direction * (2.0 * trip.passMeters);
    const CommonLogic::TripPhase phase = trip.PhaseAt(seconds);
    const bool homeward = phase == CommonLogic::TripPhase::HomeAccelerating || phase == CommonLogic::TripPhase::HomeBraking;
    drawCourse(homeward ? rest : homeMeters, course.shipMeters, homeward ? homeMeters : rest, chosen);
    const std::optional<Point> homeAt = paint.ToWindow(homeMeters);
    const std::optional<Point> passAt = paint.ToWindow(pass);
    const std::optional<Point> restAt = paint.ToWindow(rest);
    if (homeAt.has_value() && passAt.has_value() && restAt.has_value() && map.Contains(*passAt))
    {
      const float dx = restAt->x - homeAt->x;
      const float dy = restAt->y - homeAt->y;
      const float apart = std::hypot(dx, dy);
      if (apart >= 1.0f)
      {
        const Point across = {-dy / apart * markRadius * 0.9f, dx / apart * markRadius * 0.9f};
        draw.Line({passAt->x - across.x, passAt->y - across.y}, {passAt->x + across.x, passAt->y + across.y}, 1.5f,
                  MARK_SHIP_COLOR.WithAlpha(chosen ? 0.9f : 0.6f));
      }
    }
    if (restAt.has_value() && map.Contains(*restAt))
    {
      draw.StrokeCircle(*restAt, markRadius * 0.8f, chosen ? 1.6f : 1.2f, MARK_SHIP_COLOR.WithAlpha(chosen ? 0.9f : 0.6f));
    }
    if (homeAt.has_value() && map.Contains(*homeAt))
    {
      draw.StrokeCircle(*homeAt, markRadius * 1.7f, chosen ? 2.0f : 1.4f, MARK_SHIP_COLOR.WithAlpha(chosen ? 1.0f : 0.7f));
      draw.FillCircle(*homeAt, markRadius * 0.4f, MARK_SHIP_COLOR.WithAlpha(chosen ? 1.0f : 0.7f));
    }
  }
  for (const TrackDrawn& track : tracks)
  {
    const TrackLook look = LookOf(track.assessment.state);
    if (look.bound && track.assessment.uncertaintyMeters > 0.0)
    {
      paint.Circle(track.assessment.positionMeters, track.assessment.uncertaintyMeters, 1.0f, track.color.WithAlpha(0.6f));
    }
    if (track.spent)
    {
      continue; // a raid that is over: its line is retired, and its mark keeps its state (C-06)
    }
    const bool stops =
      track.assessment.stopMeters.has_value() && track.assessment.stopTime.has_value() && *track.assessment.stopTime > _feed.now;
    if (look.course && stops)
    {
      paint.Line(track.assessment.positionMeters, *track.assessment.stopMeters, 1.5f, track.color.WithAlpha(0.65f));
    }
    else if (look.course)
    {
      // Its course as projected, a little way ahead: a tenth of the view's width.
      const double age = std::max(0.0, (_feed.now - track.report.lightLeft).InSeconds());
      const CommonLogic::Vec2 velocity = track.report.velocityMetersPerSecond + track.report.accelerationMetersPerSecondSquared * age;
      const double speed = velocity.Length();
      if (speed > 0.0)
      {
        const double ahead = Now(system, seconds).widthMeters * 0.1;
        paint.Line(track.assessment.positionMeters, track.assessment.positionMeters + velocity * (ahead / speed), 1.5f,
                   track.color.WithAlpha(0.65f));
      }
    }
    if (look.corridor)
    {
      // On rails: its line from where it was last seen, inside the corridor its age has widened.
      paint.Line(track.report.positionMeters, track.assessment.positionMeters, 1.0f, track.color.WithAlpha(0.8f));
      const CommonLogic::Vec2 along = track.assessment.positionMeters - track.report.positionMeters;
      const double length = along.Length();
      if (length > 0.0 && track.assessment.uncertaintyMeters > 0.0)
      {
        const CommonLogic::Vec2 across = CommonLogic::Vec2{-along.y, along.x} * (track.assessment.uncertaintyMeters / length);
        paint.Line(track.report.positionMeters, track.assessment.positionMeters + across, 1.0f, track.color.WithAlpha(0.45f));
        paint.Line(track.report.positionMeters, track.assessment.positionMeters - across, 1.0f, track.color.WithAlpha(0.45f));
      }
    }
  }
  for (const std::optional<CommonLogic::Flight>& plan : plans)
  {
    if (plan.has_value())
    {
      fastest = std::max(fastest, plan->PeakSpeedMetersPerSecond());
    }
  }
  for (const TripCourse& course : tripCourses)
  {
    fastest = std::max(fastest, course.trip.PeakSpeedMetersPerSecond());
  }
  for (std::size_t index = 0; index < system.GroupCount(); ++index)
  {
    fastest = std::max(fastest, system.FastestSpeedMetersPerSecond(CommonLogic::GroupId{static_cast<std::uint16_t>(index)}));
  }
  for (const Mark& mark : marks)
  {
    if (!mark.pixel.has_value() || !map.Contains(*mark.pixel))
    {
      continue;
    }
    const bool ownShip = (mark.mark.kind == MapMarkKind::OwnForce || mark.mark.kind == MapMarkKind::Fleet) &&
                         (mark.shape == MarkShape::Square || mark.shape == MarkShape::Hollow);
    if (!ownShip)
    {
      DrawMarkShape(draw, mark.shape, *mark.pixel, markRadius, mark.color);
      continue;
    }
    // One of the player's ships, as a hull (D412): in flight its nose along its course, and turned back
    // once it brakes, its drive lit while it burns; parked, on its short orbit, nose along it.
    ShipGlyph glyph;
    glyph.hollow = mark.shape == MarkShape::Hollow;
    if (mark.flight.has_value())
    {
      const FlightEnds ends = EndsOf(*mark.flight, system, seconds);
      const std::optional<Point> from = paint.ToWindow(ends.fromMeters);
      const std::optional<Point> to = paint.ToWindow(ends.toMeters);
      const CommonLogic::DrivePhase phase = mark.flight->PhaseAt(seconds);
      const bool braking = phase == CommonLogic::DrivePhase::Braking;
      if (from.has_value() && to.has_value())
      {
        const float sign = braking ? -1.0f : 1.0f;
        glyph.nose = {(to->x - from->x) * sign, (to->y - from->y) * sign};
      }
      glyph.burning = braking || phase == CommonLogic::DrivePhase::Accelerating;
    }
    else if (mark.trip.has_value())
    {
      // On its trip it burns all the way (D415): nose out, about to brake beyond the pass, nose home,
      // and about again to brake for home.
      const CommonLogic::Vec2 homeMeters = system.BodyPositionAt(mark.trip->home, seconds);
      const std::optional<Point> from = paint.ToWindow(homeMeters);
      const std::optional<Point> to = paint.ToWindow(homeMeters + mark.trip->direction * (2.0 * mark.trip->passMeters));
      const CommonLogic::TripPhase phase = mark.trip->PhaseAt(seconds);
      const bool outward = phase == CommonLogic::TripPhase::Accelerating || phase == CommonLogic::TripPhase::HomeBraking;
      if (from.has_value() && to.has_value())
      {
        const float sign = outward ? 1.0f : -1.0f;
        glyph.nose = {(to->x - from->x) * sign, (to->y - from->y) * sign};
      }
      glyph.burning = phase != CommonLogic::TripPhase::Docked && phase != CommonLogic::TripPhase::Landed;
    }
    else if (mark.parking.has_value())
    {
      const Mark::Parking& parking = *mark.parking;
      // Its orbit behind it, fading out: where it has come from round the body.
      for (int part = 0; part < PARKING_TRAIL_PARTS; ++part)
      {
        std::array<Point, PARKING_TRAIL_SAMPLES> arc{};
        const float start = parking.angle - PARKING_TRAIL_RADIANS +
                            PARKING_TRAIL_RADIANS * static_cast<float>(part) / static_cast<float>(PARKING_TRAIL_PARTS);
        const float span = PARKING_TRAIL_RADIANS / static_cast<float>(PARKING_TRAIL_PARTS) * 0.92f;
        for (std::size_t sample = 0; sample < arc.size(); ++sample)
        {
          const float angle = start + span * static_cast<float>(sample) / static_cast<float>(arc.size() - 1);
          arc[sample] = {parking.center.x + std::cos(angle) * parking.radius, parking.center.y + std::sin(angle) * parking.radius};
        }
        draw.Polyline(arc, 1.2f, mark.color.WithAlpha(0.08f + 0.12f * static_cast<float>(part)));
      }
      glyph.nose = {-std::sin(parking.angle), std::cos(parking.angle)};
    }
    DrawShipGlyph(draw, *mark.pixel, markRadius, mark.color, glyph);
  }

  // ── Tags: the scene's, the marks' among them, then the pointers at the edge ────────────────────
  const float barWidth = _ui.Pixels(TAG_BAR_MILLIMETERS);
  const float textInset = _ui.Pixels(TAG_TEXT_INSET_MILLIMETERS);
  const float haloPixels = _ui.Pixels(TEXT_HALO_MILLIMETERS);
  // Each copy of the halo is this opaque, so where two of them lie over each other, as they do
  // round most of a glyph, the halo is TEXT_HALO_ALPHA.
  const float haloCopyAlpha = 1.0f - std::sqrt(1.0f - TEXT_HALO_ALPHA);
  const auto haloText = [&](std::wstring_view _text, const NeuronClient::TextStyle& _style, const Rect& _rect, Color _color)
  {
    const Color halo = theme.background.WithAlpha(haloCopyAlpha * _color.alpha);
    for (int copy = 0; copy < TEXT_HALO_COPIES; ++copy)
    {
      const float angle = static_cast<float>(copy) * (2.0f * std::numbers::pi_v<float> / TEXT_HALO_COPIES);
      const float dx = std::cos(angle) * haloPixels;
      const float dy = std::sin(angle) * haloPixels;
      draw.Text(_text, _style, {_rect.left + dx, _rect.top + dy, _rect.right + dx, _rect.bottom + dy}, halo);
    }
    draw.Text(_text, _style, _rect, _color);
  };
  // What stands at a tag's left: a diamond, filled where what is said of the place is live and open where it
  // is a report; a bar for a ship or a contact; or, on a framed tag, the sign of what it is (M54).
  enum class Sign : std::uint8_t
  {
    None,
    Live,
    Report,
    Bar
  };
  enum class Subject : std::uint8_t
  {
    Body,
    Home,
    Ship,
    Contact
  };
  const auto drawFramed = [&](const SceneTag& _tag, const Rect& _rect, Color _tone, Color _nameColor, Color _lineColor, Subject _subject)
  {
    const float nameHeight = _ui.Measure(_tag.name, nameStyle, viewport.width).height;
    const float margin = _ui.Pixels(SCENE_FRAME_FOOT_MILLIMETERS * 0.5);
    const float corner = _ui.Pixels(FRAME_CORNER_MILLIMETERS);
    const float stroke = std::max(1.0f, _ui.Pixels(SIGN_STROKE_MILLIMETERS));
    const Color tone = _tone.WithAlpha(_tag.alpha);
    draw.FillRect(_rect, theme.background.WithAlpha(FRAME_PLATE_ALPHA * _tag.alpha), corner);
    draw.StrokeRect(_rect, _tone.WithAlpha(FRAME_EDGE_ALPHA * _tag.alpha), std::max(1.0f, _ui.Pixels(FRAME_EDGE_MILLIMETERS)), corner);
    const Point at = {_rect.left + _ui.Pixels(FRAME_SIGN_CENTER_MILLIMETERS), _rect.Center().y};
    const float size = _ui.Pixels(FRAME_SIGN_RADIUS_MILLIMETERS);
    switch (_subject)
    {
    case Subject::Ship:
      DrawShipGlyph(draw, at, size, tone, {{1.0f, -0.25f}, false, false});
      break;
    case Subject::Home:
      draw.StrokeCircle(at, size * 1.35f, stroke, tone);
      draw.FillCircle(at, size * 0.55f, tone);
      draw.Line({at.x - size * 2.0f, at.y}, {at.x - size * 0.95f, at.y}, stroke, tone);
      draw.Line({at.x + size * 0.95f, at.y}, {at.x + size * 2.0f, at.y}, stroke, tone);
      break;
    case Subject::Contact:
      DrawMarkShape(draw, MarkShape::Dotted, at, size, tone);
      break;
    case Subject::Body:
      draw.StrokeCircle(at, size, stroke, tone);
      break;
    }
    const float left = _rect.left + _ui.Pixels(FRAME_WORDS_LEFT_MILLIMETERS);
    draw.Text(_tag.name, nameStyle, {left, _rect.top + margin, _rect.right, _rect.top + margin + nameHeight},
              _nameColor.WithAlpha(_nameColor.alpha * _tag.alpha));
    if (!_tag.line.empty())
    {
      draw.Text(_tag.line, lineStyle, {left, _rect.top + margin + nameHeight, _rect.right, _rect.bottom},
                _lineColor.WithAlpha(_lineColor.alpha * _tag.alpha));
    }
  };
  const auto drawTag =
    [&](const Rect& _rect, const std::wstring& _name, const std::wstring& _line, Color _nameColor, float _alpha, Sign _sign)
  {
    const float nameHeight = _ui.Measure(_name, nameStyle, viewport.width).height;
    if (_sign == Sign::Bar)
    {
      const float left = _rect.left + textInset * TAG_BAR_INSET_SHARE;
      draw.FillRect({left, _rect.top, left + barWidth, _rect.bottom}, _nameColor.WithAlpha(TAG_BAR_ALPHA * _alpha));
    }
    else if (_sign != Sign::None)
    {
      const Point at = {_rect.left + _ui.Pixels(TAG_DIAMOND_CENTER_MILLIMETERS), _rect.top + nameHeight * TAG_DIAMOND_CENTER_SHARE};
      DrawDiamond(draw, at, _ui.Pixels(TAG_DIAMOND_HALF_MILLIMETERS), _sign == Sign::Live, _ui.Pixels(SIGN_STROKE_MILLIMETERS),
                  theme.accent.WithAlpha(_alpha * _nameColor.alpha));
    }
    haloText(_name, nameStyle, {_rect.left + textInset, _rect.top, _rect.right, _rect.top + nameHeight},
             _nameColor.WithAlpha(_nameColor.alpha * _alpha));
    if (!_line.empty())
    {
      haloText(_line, lineStyle, {_rect.left + textInset, _rect.top + nameHeight, _rect.right, _rect.bottom},
               theme.mutedText.WithAlpha(theme.mutedText.alpha * _alpha));
    }
  };
  for (const SceneTag& tag : m_scene.tags)
  {
    // A disc's tag or a mark's, placed together by the one order (M44).
    const Mark* mark = tag.mark.has_value() && *tag.mark < markOf.size() ? &marks[markOf[*tag.mark]] : nullptr;
    const SceneDisc* disc = tag.disc < m_scene.discs.size() ? &m_scene.discs[tag.disc] : nullptr;
    if (mark == nullptr && disc == nullptr)
    {
      continue;
    }
    const Rect rect = {tag.rect.left + map.left, tag.rect.top + map.top, tag.rect.right + map.left, tag.rect.bottom + map.top};
    if (tag.leader || (disc != nullptr && disc->sphere > 0.0f))
    {
      // From the tag to the edge of what it names.
      const Point at = disc != nullptr ? Point{disc->pixel.x + map.left, disc->pixel.y + map.top} : mark->pixel.value_or(Point{});
      const Point from = {std::clamp(at.x, rect.left, rect.right), std::clamp(at.y, rect.top, rect.bottom)};
      const float apart = std::hypot(at.x - from.x, at.y - from.y);
      const float r = disc != nullptr ? std::max(disc->radiusPixels, findable) : markRadius;
      if (apart > r)
      {
        draw.Line(from, {at.x + (from.x - at.x) / apart * r, at.y + (from.y - at.y) / apart * r}, 1.0f,
                  theme.accent.WithAlpha(0.6f * tag.alpha * (tag.leader ? 1.0f : disc->sphere)));
      }
    }
    const float away = disc != nullptr ? farness(*disc) : 0.0f;
    const Color color = mark != nullptr ? mark->color
                        : away > 0.0f   ? theme.text.WithAlpha(std::lerp(theme.text.alpha, FAR_TAG_ALPHA, away))
                                        : theme.text;
    if (tag.framed && mark != nullptr)
    {
      const Subject subject = mark->mark.kind == MapMarkKind::Track ? Subject::Contact : Subject::Ship;
      drawFramed(tag, rect, mark->color, mark->color, theme.mutedText, subject);
    }
    else if (tag.framed && home.has_value() && disc->body == home)
    {
      // Its line is in the home's colour while all is well there, and a warning's when it is not (C-06).
      drawFramed(tag, rect, theme.home, theme.text, homeWell ? theme.home : theme.warning, Subject::Home);
    }
    else if (tag.framed)
    {
      drawFramed(tag, rect, theme.accent, theme.text, theme.mutedText, Subject::Body);
    }
    else
    {
      const Sign sign = mark != nullptr                        ? Sign::Bar
                        : disc->kind == SceneDiscKind::Star    ? Sign::None
                        : away > 0.0f || disc->group != m_home ? Sign::Report
                                                               : Sign::Live;
      drawTag(rect, tag.name, tag.line, color, tag.alpha, sign);
    }
  }
  if (m_scene.starEdge.has_value() && m_scene.starEdge->tagged)
  {
    const Rect& rect = m_scene.starEdge->rect;
    haloText(m_scene.starEdge->text, lineStyle,
             {rect.left + map.left, rect.top + map.top, rect.right + map.left + 2.0f, rect.bottom + map.top}, theme.text);
  }
  for (std::size_t index = 0; index < edges.size(); ++index)
  {
    const EdgeTag& edge = edges[index];
    const Color color = edge.mark.kind == MapMarkKind::Track ? MARK_CONTACT_COLOR : theme.text;
    drawTag(edge.rect, edgeWords[index].first, edgeWords[index].second, color, 1.0f,
            edge.mark.kind == MapMarkKind::Body || edge.mark.kind == MapMarkKind::Primary ? Sign::Report : Sign::Bar);
    // The chevron beside the tag, pointing the way to what is off the view.
    const auto [at, way] = edgeTips[index];
    const float size = markRadius * 1.2f;
    const Point apex = {at.x + way.x * size, at.y + way.y * size};
    const Point across = {-way.y * size, way.x * size};
    draw.Line({at.x - way.x * size + across.x, at.y - way.y * size + across.y}, apex, 1.8f, color);
    draw.Line({at.x - way.x * size - across.x, at.y - way.y * size - across.y}, apex, 1.8f, color);
  }

  // The chosen thing is framed by four corners (D178).
  if (m_selected.has_value())
  {
    std::optional<std::pair<Point, float>> frame;
    if (m_selected->kind == MapMarkKind::Body)
    {
      const auto disc = std::ranges::find_if(m_scene.discs, [&](const SceneDisc& _disc)
                                             { return _disc.body.has_value() && _disc.body->index == m_selected->index; });
      if (disc != m_scene.discs.end() && disc->depth > 0.0)
      {
        frame =
          std::pair{Point{disc->pixel.x + map.left, disc->pixel.y + map.top}, std::max(disc->radiusPixels, findable * POINT_RING_SHARE)};
      }
    }
    else if (m_selected->kind == MapMarkKind::Primary || m_selected->kind == MapMarkKind::Star)
    {
      const auto disc = std::ranges::find_if(m_scene.discs,
                                             [&](const SceneDisc& _disc)
                                             {
                                               return m_selected->kind == MapMarkKind::Star
                                                        ? _disc.kind == SceneDiscKind::Star
                                                        : _disc.kind == SceneDiscKind::Primary && _disc.group.has_value() &&
                                                            _disc.group->index == m_selected->index;
                                             });
      if (disc != m_scene.discs.end() && disc->depth > 0.0)
      {
        frame =
          std::pair{Point{disc->pixel.x + map.left, disc->pixel.y + map.top}, std::max(disc->radiusPixels, findable * POINT_RING_SHARE)};
      }
    }
    else if (const auto mark = std::ranges::find_if(marks, [&](const Mark& _mark) { return SameThing(_mark.mark, *m_selected); });
             mark != marks.end() && mark->pixel.has_value())
    {
      frame = std::pair{*mark->pixel, markRadius};
    }
    if (frame.has_value() && map.Contains(frame->first))
    {
      const float half = frame->second + _ui.Pixels(2.0);
      if (diagramAlpha == 1.0f)
      {
        const auto id =
          NeuronClient::ChildId(NeuronClient::MakeId("map-selection", static_cast<std::uint64_t>(m_selected->kind)), m_selected->index);
        _ui.Selection(id, {frame->first.x - half, frame->first.y - half, frame->first.x + half, frame->first.y + half});
      }
      const float arm = half * 0.35f;
      for (const float sx : {-1.0f, 1.0f})
      {
        for (const float sy : {-1.0f, 1.0f})
        {
          const Point tip = {frame->first.x + sx * half, frame->first.y + sy * half};
          draw.Line(tip, {tip.x - sx * arm, tip.y}, 2.0f, theme.needs);
          draw.Line(tip, {tip.x, tip.y - sy * arm}, 2.0f, theme.needs);
        }
      }
    }
  }

  if (diagramAlpha < 1.0f)
  {
    draw.FadeSince(diagram, diagramAlpha);
  }

  // ── The legend, and when to draw again ─────────────────────────────────────────────────────────
  if (std::exchange(m_openLegend, false))
  {
    _ui.OpenPopover(LEGEND_POPOVER);
  }
  if (_ui.PopoverOpen(LEGEND_POPOVER))
  {
    struct Row
    {
      int sample; // 0 the star, 1 a body, 2 a point, 3 a ring, 4 a mark, 5 a course, 6 an order, 7 a ship, 8 a diamond, open, 9 filled
      MarkShape shape;
      Color color;
      std::wstring_view words;
    };
    const std::array rows = {
      Row{0, MarkShape::Disc, STAR_SAMPLE_COLOR, L"The star. Off the view, its light rises at the edge it lies beyond."},
      Row{1, MarkShape::Disc, theme.text, L"A body, drawn larger than true and lit from the star. A bigger body is always drawn bigger."},
      Row{2, MarkShape::Disc, theme.text.WithAlpha(POINT_ALPHA), L"A body too small to draw at this zoom."},
      Row{3, MarkShape::Disc, theme.accent, L"An orbit, brighter where its body has just been."},
      Row{9, MarkShape::Disc, theme.accent, L"A place you hear from live."},
      Row{8, MarkShape::Disc, theme.accent, L"A place as last reported, or as charted."},
      Row{7, MarkShape::Square, MARK_SHIP_COLOR,
          L"One of your ships, nose first along its course and turned about to brake, its drive lit while it burns; an outline until "
          L"an order to it is confirmed."},
      Row{4, MarkShape::Disc, MARK_CONTACT_COLOR, L"A contact in sight."},
      Row{4, MarkShape::Ring, MARK_CONTACT_COLOR, L"A contact on rails, dark along its line."},
      Row{4, MarkShape::Dotted, MARK_CONTACT_COLOR, L"A contact bounded: somewhere in its circle."},
      Row{4, MarkShape::Cross, MARK_CONTACT_COLOR, L"A contact lost, where it was last seen."},
      Row{4, MarkShape::Disc, MARK_TRADER_COLOR, L"The trader's ship."},
      Row{5, MarkShape::Disc, MARK_SHIP_COLOR,
          L"A ship's course: dashed where it has flown, a tick where it turns to brake, a ring where it lands."},
      Row{6, MarkShape::Disc, theme.motion, L"An order on its way, at the speed of light."},
      Row{6, MarkShape::Disc, theme.home, L"With Light on: how far an order from you has gone after that time."},
    };
    const float spacing = _ui.SpacingPixels();
    const NeuronClient::TextStyle body = _ui.Body();
    NeuronClient::TextStyle strong = body;
    strong.singleLine = true;
    strong.weight = NeuronClient::FontWeight::Bold;
    const float sample = markRadius * 2.0f;
    const float width = std::min(map.Width() - 2.0f * spacing, _ui.Pixels(LEGEND_WIDTH_MILLIMETERS));
    const float wordsWidth = std::max(1.0f, width - sample * 3.0f);
    float height = _ui.Measure(L"Legend", strong, width).height + spacing * 0.5f;
    for (const Row& row : rows)
    {
      height += std::max(sample, _ui.Measure(row.words, body, wordsWidth).height) + spacing * 0.4f;
    }
    _ui.Popover(LEGEND_POPOVER, m_legendAnchor, {width, height},
                [&](NeuronClient::Ui& _inner, const Rect& _content)
                {
                  DrawList& legend = _inner.Draw();
                  float top = _content.top + _inner.Label(_content, L"Legend", strong, _inner.Colors().text) + spacing * 0.5f;
                  for (const Row& row : rows)
                  {
                    const float rowHeight = std::max(sample, _inner.Measure(row.words, body, wordsWidth).height);
                    const Point at = {_content.left + sample, top + rowHeight * 0.5f};
                    const float half = sample * 0.5f;
                    switch (row.sample)
                    {
                    case 0:
                      legend.FillGlow(at, half * 1.6f, EDGE_LIGHTS.back().color.WithAlpha(0.6f));
                      legend.FillCircle(at, half * 0.8f, row.color);
                      break;
                    case 1:
                      legend.FillSphere(at, half, Color{0.70f, 0.75f, 0.82f, 1.0f}, -0.6f, 0.3f, 0.74f);
                      break;
                    case 2:
                      legend.FillCircle(at, half * 0.35f, row.color);
                      legend.StrokeCircle(at, half * 0.9f, 1.0f, row.color.WithAlpha(0.45f));
                      break;
                    case 3:
                      legend.StrokeCircle(at, half, 1.0f, row.color.WithAlpha(1.0f));
                      break;
                    case 4:
                      DrawMarkShape(legend, row.shape, at, half, row.color);
                      break;
                    case 5:
                      legend.Line({at.x - sample, at.y}, {at.x + sample * 0.6f, at.y}, 1.5f, row.color.WithAlpha(0.8f));
                      legend.StrokeCircle({at.x + sample * 0.8f, at.y}, half * 0.5f, 1.4f, row.color.WithAlpha(0.8f));
                      break;
                    case 8:
                    case 9:
                      DrawDiamond(legend, at, half * 0.7f, row.sample == 9, 1.4f, row.color);
                      break;
                    case 7:
                      DrawShipGlyph(legend, at, half * 0.7f, row.color, {{1.0f, 0.0f}, true, false});
                      break;
                    default:
                      for (int dash = 0; dash < 3; ++dash)
                      {
                        const float left = at.x - sample + static_cast<float>(dash) * sample * 0.75f;
                        legend.Line({left, at.y}, {left + sample * 0.4f, at.y}, 1.2f, row.color);
                      }
                      break;
                    }
                    _inner.Label({_content.left + sample * 3.0f, top, _content.right, top + rowHeight}, row.words, body,
                                 _inner.Colors().text);
                    top += rowHeight + spacing * 0.4f;
                  }
                });
  }
  result.redrawAfterSimSeconds = MapRedrawSeconds(fastest, 1.0 / std::max(camera.UnitsPerPixel(), 1e-12));
  // A tag fading in or out of its room asks for the frames that move it on (D228).
  result.moving = result.moving || m_scene.fading;
  return result;
}

} // namespace GameApp
