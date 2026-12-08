#include "pch.h"

#include "MapScreen.h"

#include "BaseArt.h"
#include "BodyCard.h"
#include "Camera.h"
#include "Flight.h"
#include "MapCaption.h"
#include "MapLabels.h"
#include "SeatText.h"
#include "Tuning.h"
#include "Units.h"

#include <algorithm>
#include <array>
#include <cmath>
#include <cstddef>
#include <cstdint>
#include <cwctype>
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
// In the system screen's form (D176), the inner system is the star and the orbits of the groups that
// can be on the map, with this much round them, and the view widens no further than this many times it.
constexpr double INNER_SYSTEM_MARGIN = 1.25;
constexpr double HOME_WIDEST_SHARE = 1.5;
/// A far place keeps this much of its colour: faded, as last reported (D93, D176).
constexpr float FAR_FADE = 0.42f;

constexpr NeuronClient::WidgetId LEGEND_POPOVER = NeuronClient::MakeId("map-legend");
constexpr NeuronClient::WidgetId DETAILS_POPOVER = NeuronClient::MakeId("map-details");
constexpr NeuronClient::WidgetId COMMAND_CHOOSER = NeuronClient::MakeId("map-command-chooser");
constexpr NeuronClient::WidgetId CHOOSER_POPOVER = NeuronClient::MakeId("map-chooser");

/// The star's corona (D189, ADR-043) reaches this many radii of its disc, and this much more, scaled with
/// the star as the star is scaled with the map (D197), at this strength.
constexpr float CORONA_REACH_SHARE = 2.4f;
constexpr double CORONA_REACH_MILLIMETERS = 6.0;
constexpr float CORONA_STRENGTH = 1.0f;
/// A label's plate where the corona would show through the usual one, so that its text stays legible.
constexpr float CORONA_PLATE_ALPHA = 0.96f;
constexpr double BODY_RADIUS_MILLIMETERS = 1.2;
constexpr double MARK_RADIUS_MILLIMETERS = 1.4;
constexpr float PLANET_ATMOSPHERE_SCALE = 1.18f;
constexpr double PLANET_TEXT_CLEARANCE_MILLIMETERS = 1.0;
constexpr int SIGNAL_LABEL_SEARCH_RINGS = 8;
/// A held contact's course, drawn ahead of it, when it has not turned round.
constexpr double COURSE_TICK_MILLIMETERS = 6.0;
/// A chord of a circle strays from it by at most this.
constexpr float CIRCLE_TOLERANCE_PIXELS = 0.25f;
/// A circle drawn whole by the shapes pipeline is never larger than this; a larger one is drawn as
/// the part of it in view, worked out in double.
constexpr float LARGEST_WHOLE_CIRCLE_PIXELS = 4'096.0f;
/// The compact controls are drawn this size, on a 9 mm target (Interface.md 8.5).
constexpr double CONTROL_VISUAL_MILLIMETERS = 6.0;
/// The legend's popover, and the chooser's, are this wide at most.
constexpr double POPOVER_WIDTH_MILLIMETERS = 75.0;

constexpr Color CONTACT_COLOR = {0.827f, 0.553f, 0.502f, 1.0f};
constexpr Color SHIP_COLOR = {0.580f, 0.765f, 0.894f, 1.0f};
constexpr Color TRADER_COLOR = {0.694f, 0.753f, 0.796f, 1.0f}; // the theme's steel: neither yours nor an enemy's
constexpr Color GRID_COLOR = {0.40f, 0.57f, 0.71f, 0.085f};
/// A mark's shadow is this many times as wide as the mark, and drawn in its colour at this strength:
/// on the dark of space a shadow has to be lighter than what it falls on to be seen at all.
constexpr float SHADOW_WIDTH_SHARE = 2.0f;
constexpr float SHADOW_STRENGTH = 0.3f;
constexpr Color BODY_COLOR = {0.70f, 0.75f, 0.82f, 1.0f};

[[nodiscard]] bool SameThing(const MapMark& _a, const MapMark& _b) noexcept
{
  return _a.kind == _b.kind && _a.index == _b.index;
}

[[nodiscard]] NeuronClient::WidgetId IdOf(const MapMark& _mark) noexcept
{
  return NeuronClient::MakeId("map-mark", (static_cast<std::uint64_t>(_mark.kind) << 32) | _mark.index);
}

/// World geometry is below the map controls, without reordering surrounding screen text.
class MapLayers
{
public:
  explicit MapLayers(DrawList& _page)
    : m_page(_page),
      m_before(std::move(_page))
  {
    m_page.Clear();
  }
  ~MapLayers()
  {
    m_before.Append(m_world);
    m_before.Append(m_page);
    m_page = std::move(m_before);
  }
  DrawList& World() noexcept
  {
    return m_world;
  }

private:
  DrawList& m_page;
  DrawList m_before;
  DrawList m_world;
};

void Envelope(DrawList& _draw, Point _at, float _radius, Color _color)
{
  const Rect box{_at.x - _radius, _at.y - _radius * 0.65f, _at.x + _radius, _at.y + _radius * 0.65f};
  _draw.StrokeRect(box, _color, 1.2f);
  _draw.Line({box.left, box.top}, {_at.x, _at.y + _radius * 0.1f}, 1.2f, _color);
  _draw.Line({box.right, box.top}, {_at.x, _at.y + _radius * 0.1f}, 1.2f, _color);
}

void CourseArrow(DrawList& _draw, Point _at, Point _toward, float _radius, Color _color, bool _ship = false)
{
  const float dx = _toward.x - _at.x;
  const float dy = _toward.y - _at.y;
  const float length = std::hypot(dx, dy);
  if (length < 0.01f)
  {
    return;
  }
  const Point along{dx / length * _radius, dy / length * _radius};
  const Point across{-along.y * 0.6f, along.x * 0.6f};
  const Point nose{_at.x + along.x, _at.y + along.y};
  const Point left{_at.x - along.x + across.x, _at.y - along.y + across.y};
  const Point right{_at.x - along.x - across.x, _at.y - along.y - across.y};
  _draw.Line(left, nose, 1.8f, _color);
  _draw.Line(nose, right, 1.8f, _color);
  if (_ship)
  {
    _draw.Line(right, left, 1.8f, _color);
  }
}

void BrokenLine(DrawList& _draw, Point _from, Point _to, const Rect& _clip, Color _color, float _dash)
{
  const auto segment = NeuronClient::ClipToRect(_from, _to, _clip);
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
  const float stride = step * 1.8f;
  const auto dashCount = static_cast<std::size_t>(std::ceil(length / stride));
  for (std::size_t dash = 0; dash < dashCount; ++dash)
  {
    const float offset = static_cast<float>(dash) * stride;
    const float end = std::min(length, offset + step);
    _draw.Line({segment->first.x + dx * offset / length, segment->first.y + dy * offset / length},
               {segment->first.x + dx * end / length, segment->first.y + dy * end / length}, 1.2f, _color);
  }
}

/// One thing the map draws a mark for, with what it says about it.
struct Item
{
  MapMark mark;
  CommonLogic::Vec2 worldMeters;
  MarkShape shape = MarkShape::Disc;
  Color color;
  float radiusPixels = 0.0f;
  MapCaption caption; // what the caption line and Details say when it is chosen (Interface.md 8.4)
  std::wstring label; // beside the mark; empty for a body, whose label LabelBodies gives
  int priority = 0;   // the order labels are placed in: contacts, then forces and you (Interface.md 8.3)
  bool clustered = false;
  bool groupRepresentative = false;
  Point anchor;
  float share = 1.0f; // how much of its colour it keeps: less on the far side, tilted (D59)
  float fade = 1.0f;  // a far place's, in the system screen's form (D176)
  std::wstring line;  // the boxed label's second line, in the system screen's form (D178)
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

  void Signal(CommonLogic::Vec2 _from, CommonLogic::Vec2 _to, Color _color, float _dash) const
  {
    const auto clipped = m_camera.ClipSegment({_from.x, _from.y}, {_to.x, _to.y}, 0.0f);
    if (clipped.has_value())
    {
      BrokenLine(m_draw, Shift(clipped->first), Shift(clipped->second), m_map, _color, _dash);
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

/// What a mark on the map stands for, as another screen names it.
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
  case MapMarkKind::Seat:
    break;
  }
  return MapSubject::OfSeat();
}

/// The kind of mark a subject has on the map, or nothing for a group, which has none.
[[nodiscard]] std::optional<MapMarkKind> MarkKindOf(MapSubject::Kind _kind) noexcept
{
  switch (_kind)
  {
  case MapSubject::Kind::Contact:
    return MapMarkKind::Track;
  case MapSubject::Kind::Force:
    return MapMarkKind::OwnForce;
  case MapSubject::Kind::Body:
    return MapMarkKind::Body;
  case MapSubject::Kind::Seat:
    return MapMarkKind::Seat;
  case MapSubject::Kind::Group:
    break;
  }
  return std::nullopt;
}

/// One row of the legend (Interface.md 8.2, 8.7): a drawn sample and its words.
struct LegendRow
{
  enum class Sample : std::uint8_t
  {
    Shape,
    Sphere,
    SolidLine,
    DashedLine,
    Envelope,
    Ship,
    Shadow,
    Grid
  };
  Sample sample = Sample::Shape;
  MarkShape shape = MarkShape::Disc;
  bool contact = false; // in the contacts' colour, else the player's
  std::wstring_view words;
};

/// The legend's rows: those of Interface.md 8.2, and the tilted view's of 8.7 when tilted.
[[nodiscard]] std::vector<LegendRow> LegendRows(bool _tilted)
{
  using Sample = LegendRow::Sample;
  std::vector<LegendRow> rows = {
    {Sample::Shape, MarkShape::Square, false, L"Your force, where it was last heard"},
    {Sample::Shape, MarkShape::Hollow, false, L"Your force, not yet confirmed where an order sent it"},
    {Sample::Shape, MarkShape::Seat, false, L"You, where you are"},
    {Sample::Shape, MarkShape::Disc, true, L"Ships in sight"},
    {Sample::Shape, MarkShape::Ring, true, L"Dark, course known: on its line, inside the wedge"},
    {Sample::Shape, MarkShape::Dotted, true, L"Dark, area known: somewhere in the circle"},
    {Sample::Shape, MarkShape::Cross, true, L"Lost since the time shown, last seen here"},
    {Sample::SolidLine, MarkShape::Disc, true, L"A course in sight"},
    {Sample::SolidLine, MarkShape::Disc, false, L"Your force's plan"},
    {Sample::Ship, MarkShape::Hollow, false, L"Moving ship: estimated along its last received plan"},
    {Sample::Envelope, MarkShape::Hollow, false, L"Faint envelope: command traveling; arrival is not confirmed receipt"},
    {Sample::DashedLine, MarkShape::Disc, true, L"A dark contact's line"},
    {Sample::Sphere, MarkShape::Disc, false, L"A body"},
  };
  if (_tilted)
  {
    rows.push_back({Sample::Shadow, MarkShape::Square, false, L"Under a mark: where it is on the plane"});
    rows.push_back({Sample::Grid, MarkShape::Disc, false, L"Grid: one square is the length shown below"});
  }
  return rows;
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

/// The legend (Interface.md 8.2, 8.7): a popover of drawn samples and their words, beside the
/// "Legend" button, while it is open.
void ShowLegend(NeuronClient::Ui& _ui, const Rect& _anchor, const Rect& _map, bool _tilted)
{
  const std::vector<LegendRow> rows = LegendRows(_tilted);
  const float spacing = _ui.SpacingPixels();
  const NeuronClient::TextStyle body = _ui.Body();
  NeuronClient::TextStyle strong = body;
  strong.singleLine = true;
  strong.weight = NeuronClient::FontWeight::Bold;
  const float sample = _ui.Pixels(MARK_RADIUS_MILLIMETERS) * 2.0f;
  const float width = std::min(_map.Width() - 2.0f * spacing, _ui.Pixels(POPOVER_WIDTH_MILLIMETERS));
  const float wordsWidth = std::max(1.0f, width - sample * 3.0f);
  float height = _ui.Measure(L"Legend", strong, width).height + spacing * 0.5f;
  for (const LegendRow& row : rows)
  {
    height += std::max(sample, _ui.Measure(row.words, body, wordsWidth).height) + spacing * 0.4f;
  }
  _ui.Popover(LEGEND_POPOVER, _anchor, {width, height},
              [&](NeuronClient::Ui& _inner, const Rect& _content)
              {
                DrawList& draw = _inner.Draw();
                const NeuronClient::Theme& theme = _inner.Colors();
                float top = _content.top + _inner.Label(_content, L"Legend", strong, theme.text) + spacing * 0.5f;
                for (const LegendRow& row : rows)
                {
                  const float rowHeight = std::max(sample, _inner.Measure(row.words, body, wordsWidth).height);
                  const Point at = {_content.left + sample, top + rowHeight * 0.5f};
                  const Color color = row.contact ? CONTACT_COLOR : (row.sample == LegendRow::Sample::Sphere ? BODY_COLOR : theme.accent);
                  const float half = sample * 0.5f;
                  switch (row.sample)
                  {
                  case LegendRow::Sample::Shape:
                    DrawShape(draw, row.shape, at, half, color);
                    break;
                  case LegendRow::Sample::Sphere:
                    draw.FillPlanet(at, half, NeuronClient::PlanetMaterial::Ocean, Color{1, 1, 1, 1}, -0.6f, 0.3f, 0.74f);
                    break;
                  case LegendRow::Sample::Envelope:
                    Envelope(draw, at, half, theme.motion.WithAlpha(0.30f));
                    break;
                  case LegendRow::Sample::Ship:
                    CourseArrow(draw, at, {at.x + sample, at.y}, half, theme.accent, true);
                    break;
                  case LegendRow::Sample::SolidLine:
                    draw.Line({at.x - sample, at.y}, {at.x + sample, at.y}, 1.5f, color);
                    break;
                  case LegendRow::Sample::DashedLine:
                    for (int dash = 0; dash < 3; ++dash)
                    {
                      const float left = at.x - sample + static_cast<float>(dash) * sample * 0.75f;
                      draw.Line({left, at.y}, {left + sample * 0.4f, at.y}, 1.5f, color);
                    }
                    break;
                  case LegendRow::Sample::Shadow:
                    draw.Line({at.x - half, at.y}, {at.x + half, at.y}, half, theme.accent.WithAlpha(SHADOW_STRENGTH));
                    DrawShape(draw, MarkShape::Square, at, half * 0.6f, theme.accent);
                    break;
                  case LegendRow::Sample::Grid:
                    draw.Line({at.x - sample, at.y - half}, {at.x + sample, at.y - half}, 1.0f, GRID_COLOR);
                    draw.Line({at.x - sample, at.y + half}, {at.x + sample, at.y + half}, 1.0f, GRID_COLOR);
                    draw.Line({at.x - half, at.y - sample}, {at.x - half, at.y + sample}, 1.0f, GRID_COLOR);
                    draw.Line({at.x + half, at.y - sample}, {at.x + half, at.y + sample}, 1.0f, GRID_COLOR);
                    break;
                  }
                  _inner.Label({_content.left + sample * 3.0f, top, _content.right, top + rowHeight}, row.words, body, theme.text);
                  top += rowHeight + spacing * 0.4f;
                }
              });
}

} // namespace

Framing MapScreen::HomeFraming(HomeView _view, const CommonLogic::StarSystem& _system, double _timeSeconds,
                               NeuronClient::Size _viewport) const
{
  const double aspect =
    static_cast<double>(_viewport.width) / std::max(1.0, static_cast<double>(_viewport.height)) * std::sin(m_camera.ElevationRadians());
  if (!m_home.has_value() || m_home->index >= _system.GroupCount())
  {
    return FramePoints(std::array{CommonLogic::Vec2{}}, aspect);
  }
  if (_view == HomeView::HomeGroup)
  {
    Framing framing = FrameGroupFor(*m_home, _system, _timeSeconds, aspect);
    if (m_oneColumn)
    {
      framing.widthMeters *= HOME_GROUP_PHONE_ROOM;
    }
    return framing;
  }
  // The inner system: the star, and the orbits round it out to the farthest any group that can be on
  // the map comes from it, so Marrow, a moon of Hollin, as well as Hollin (D193). A group farther than
  // the widest view round the home group's orbit can never be drawn, only pointed to at the edge, as
  // Tessaly is (D176).
  const double homeRadius = _system.GroupAt(*m_home).orbit.radiusMeters;
  double radius = homeRadius;
  for (std::size_t index = 0; index < _system.GroupCount(); ++index)
  {
    const double orbit = _system.FarthestFromStarMeters(CommonLogic::GroupId{static_cast<std::uint16_t>(index)});
    if (orbit <= homeRadius * INNER_SYSTEM_MARGIN * HOME_WIDEST_SHARE)
    {
      radius = std::max(radius, orbit);
    }
  }
  const std::array points = {CommonLogic::Vec2{-radius, 0.0}, CommonLogic::Vec2{radius, 0.0}, CommonLogic::Vec2{0.0, -radius},
                             CommonLogic::Vec2{0.0, radius}};
  return FramePoints(points, aspect, INNER_SYSTEM_MARGIN);
}

double MapZoom(double _homeWidthMeters, double _viewWidthMeters, double _largest) noexcept
{
  if (!(_homeWidthMeters > 0.0) || !(_viewWidthMeters > 0.0))
  {
    return 1.0;
  }
  return std::clamp(_homeWidthMeters / _viewWidthMeters, MAP_ZOOM_SMALLEST, std::max(_largest, MAP_ZOOM_SMALLEST));
}

double DiscRadiusMillimeters(double _radiusKilometers, double _zoom) noexcept
{
  // The gain puts the reference radius, the Sun's, at STAR_HOME_RADIUS_MILLIMETERS at a zoom of 1.
  const double gain = DISC_CAP_MILLIMETERS * std::atanh(STAR_HOME_RADIUS_MILLIMETERS / DISC_CAP_MILLIMETERS);
  const double share = std::pow(std::max(_radiusKilometers, 1.0) / DISC_REFERENCE_RADIUS_KILOMETERS, DISC_EXPONENT);
  return DISC_CAP_MILLIMETERS * std::tanh(gain * share * std::max(_zoom, 0.0) / DISC_CAP_MILLIMETERS);
}

float HitRadiusPixels(float _discPixels, float _targetPixels) noexcept
{
  return std::max(_discPixels, _targetPixels * 0.5f);
}

MapResult MapScreen::Show(NeuronClient::Ui& _ui, const NeuronClient::Rect& _area, const SeatFeed& _feed)
{
  const NeuronClient::Theme& theme = _ui.Colors();
  m_oneColumn = _ui.Class() == NeuronClient::SizeClass::OneColumn;
  MapLayers layers(_ui.Draw());
  DrawList& draw = layers.World();
  const float spacing = _ui.SpacingPixels();
  const float target = _ui.TargetPixels();
  MapResult result;
  const CommonLogic::SeatBrief emptyBrief;
  const CommonLogic::SeatBrief& brief = _feed.brief != nullptr ? *_feed.brief : emptyBrief;
  const std::vector<MapTransmission> transmissions =
    _feed.view != nullptr ? ReadMapTransmissions(*_feed.view, brief, _feed.now) : std::vector<MapTransmission>{};
  const std::vector<MapJourney> journeys = _feed.view != nullptr && _feed.system != nullptr
                                             ? ReadMapJourneys(*_feed.view, brief, *_feed.system, _feed.now)
                                             : std::vector<MapJourney>{};
  // Confined to one group (SA.8), the map has no inspector and no toolbar: no signals, ships, framings
  // or transit list of the Ruler's Desk, only the group, its tracks and the camera's own controls.
  const bool confined = m_home.has_value();
  const bool inspector = !confined && _area.Width() >= _ui.Pixels(210.0);
  const float inspectorWidth = inspector ? _ui.Pixels(75.0) : 0.0f;
  const Rect chart{_area.left, _area.top, _area.right - inspectorWidth, _area.bottom};
  const bool compactToolbar = chart.Width() < _ui.Pixels(150.0);
  const Rect toolbar{chart.left, chart.top, chart.right,
                     confined ? chart.top - spacing : chart.top + (compactToolbar ? target * 2.0f + spacing : target)};
  Rect transitButton;
  if (!confined)
  {
    _ui.Panel(toolbar);
    const float actionsWidth = compactToolbar ? toolbar.Width() : _ui.Pixels(91.0);
    const float togglesRight = compactToolbar ? toolbar.right : toolbar.right - actionsWidth - spacing;
    const auto toggles = NeuronClient::Columns({toolbar.left, toolbar.top, togglesRight, toolbar.top + target}, 2, spacing);
    _ui.Toggle(NeuronClient::MakeId("map-signals"), toggles[0], std::format(L"Signals {}", transmissions.size()), m_showCommands);
    _ui.Toggle(NeuronClient::MakeId("map-ships"), toggles[1], std::format(L"Ships {}", journeys.size()), m_showShips);
    const float actionsTop = compactToolbar ? toolbar.top + target + spacing : toolbar.top;
    const auto actions =
      NeuronClient::Columns({toolbar.right - actionsWidth, actionsTop, toolbar.right, toolbar.bottom}, 4, spacing * 0.25f);
    transitButton = actions[3];
    if (_ui.Button(NeuronClient::MakeId("map-local"), actions[0], L"Local", NeuronClient::Emphasis::Quiet))
    {
      m_frameLocal = true;
      m_pendingChoice.reset();
    }
    if (_ui.Button(NeuronClient::MakeId("map-system"), actions[1], L"System", NeuronClient::Emphasis::Quiet))
    {
      m_pendingChoice.reset();
      m_localGroup.reset();
      m_pendingFraming = FramingKind::WholeSystem;
    }
    if (_ui.Button(NeuronClient::MakeId("map-fit"), actions[2], L"Fit activity", NeuronClient::Emphasis::Quiet))
    {
      m_fitActivity = true;
      m_pendingChoice.reset();
    }
    if (_ui.Button(NeuronClient::MakeId("map-transit-list"), transitButton, L"Transit", NeuronClient::Emphasis::Quiet) && !inspector)
    {
      m_transitOpen = !m_transitOpen;
      if (m_transitOpen)
      {
        _ui.OpenPopover(NeuronClient::MakeId("map-transit"));
      }
      else
      {
        _ui.ClosePopover();
      }
    }
    if (inspector && m_transitOpen)
    {
      m_transitOpen = false;
      _ui.ClosePopover();
    }
  }
  const Rect plotArea{chart.left, toolbar.bottom + spacing, chart.right, chart.bottom};

  // The caption line: above the map on the desktop, a sheet at its foot on a tablet or a phone
  // (Interface.md 8.6). A phone is too narrow for the line, its age chip and two buttons of 9 mm
  // side by side, so its sheet has two rows: the line, and beneath it the chip and the buttons. It
  // has both whether or not anything is chosen, so that choosing does not move the map.
  const bool captionOnTop = _ui.Class() == NeuronClient::SizeClass::ThreePanes;
  const bool captionTwoRows = _ui.Class() == NeuronClient::SizeClass::OneColumn;
  const float captionHeight = confined ? 0.0f : (captionTwoRows ? target * 2.0f : target) + spacing;
  const Rect captionRow = captionOnTop
                            ? Rect{plotArea.left, plotArea.top, plotArea.right, plotArea.top + captionHeight}
                            : Rect{plotArea.left, std::max(plotArea.top, plotArea.bottom - captionHeight), plotArea.right, plotArea.bottom};
  const Rect chartMap = captionOnTop
                          ? Rect{plotArea.left, captionRow.bottom, plotArea.right, std::max(captionRow.bottom + 1.0f, plotArea.bottom)}
                          : Rect{plotArea.left, plotArea.top, plotArea.right, std::max(plotArea.top + 1.0f, captionRow.top)};
  const float scaleHeight = confined ? 0.0f : target * 1.5f + spacing * 2.0f;
  const Rect scaleRow{chartMap.left, std::max(chartMap.top, chartMap.bottom - scaleHeight), chartMap.right, chartMap.bottom};
  const Rect map{chartMap.left, chartMap.top, chartMap.right, std::max(chartMap.top + 1.0f, scaleRow.top)};
  const NeuronClient::Size viewport = {map.Width(), map.Height()};

  if (_feed.view == nullptr || _feed.system == nullptr)
  {
    _ui.Label(map, L"The map has no view to draw yet.", _ui.Body(), theme.mutedText);
    return result;
  }
  const CommonLogic::StarSystem& system = *_feed.system;
  const CommonLogic::PlaceView& view = *_feed.view;
  const double seconds = _feed.now.InSeconds();
  // While a popover of the map is open, a touch on the map is the popover's, not a mark's.
  const bool overlay = _ui.PopoverOpen(LEGEND_POPOVER) || _ui.PopoverOpen(DETAILS_POPOVER) || _ui.PopoverOpen(CHOOSER_POPOVER) ||
                       _ui.PopoverOpen(COMMAND_CHOOSER) || m_transitOpen;

  // ── What is on the map, in Arden's frame ──────────────────────────────────────────────────────
  std::vector<Item> items;
  const float markRadius = _ui.Pixels(MARK_RADIUS_MILLIMETERS);
  const float bodyRadius = _ui.Pixels(BODY_RADIUS_MILLIMETERS);
  const float planetTextClearance = _ui.Pixels(PLANET_TEXT_CLEARANCE_MILLIMETERS);
  const auto labelRadius = [planetTextClearance](const Item& _item)
  {
    if (_item.mark.kind == MapMarkKind::Body)
    {
      return _item.radiusPixels * PLANET_ATMOSPHERE_SCALE + planetTextClearance;
    }
    return _item.mark.kind == MapMarkKind::Seat ? _item.radiusPixels * 1.3f : _item.radiusPixels;
  };

  std::vector<CommonLogic::BodyId> settlements;
  if (_feed.brief != nullptr)
  {
    for (const CommonLogic::BriefRegion& region : _feed.brief->regions)
    {
      for (const CommonLogic::BriefSettlement& settlement : region.settlements)
      {
        settlements.push_back(settlement.body);
      }
    }
  }

  for (std::size_t index = 0; index < system.BodyCount(); ++index)
  {
    const CommonLogic::BodyId body{static_cast<std::uint16_t>(index)};
    Item item;
    if (confined)
    {
      // The system screen's form (D176): the home group live, every other group faded, as last reported.
      if (system.BodyAt(body).group != *m_home)
      {
        item.fade = FAR_FADE;
      }
      if (_feed.brief != nullptr)
      {
        const BodyCard card = ReadBodyCard(system, body, *_feed.view, *_feed.brief, _feed.location, _feed.now, _feed.delayScaleHundredths,
                                           *m_home, m_outposts, _feed.startSinceMonday);
        item.line = card.mapLine;
        if (card.isFar)
        {
          item.caption.summary = card.distance + L" · " + card.light + L" light";
        }
      }
    }
    item.mark = {MapMarkKind::Body, static_cast<std::uint32_t>(index), {}};
    item.worldMeters = system.BodyPositionAt(body, seconds);
    item.shape = MarkShape::Disc;
    item.color = BODY_COLOR;
    item.radiusPixels = bodyRadius;
    const std::wstring farLine = item.caption.summary;
    item.caption = CaptionForBody(system, body, _feed.location, _feed.now, _feed.delayScaleHundredths);
    if (!farLine.empty())
    {
      item.caption.summary = farLine;
    }
    item.priority = 3;
    items.push_back(std::move(item));
  }

  // Confined (SA.8), a seat docked at a body is at its base, and its mark would only stand on the
  // body's and make a tap on the body a choice between the two. Aboard a ship it is drawn.
  if (!confined || _feed.location.flight.has_value())
  {
    Item seat;
    seat.mark = {MapMarkKind::Seat, 0, {}};
    seat.worldMeters = _feed.location.PositionAt(system, seconds);
    seat.shape = MarkShape::Seat;
    seat.color = theme.text;
    seat.radiusPixels = markRadius;
    seat.caption = CaptionForSeat(_feed.location, _feed.now, system, _feed.startSinceMonday);
    seat.label = L"You";
    seat.priority = 2;
    items.push_back(std::move(seat));
  }

  std::vector<std::optional<CommonLogic::Flight>> plans;
  for (const CommonLogic::ForceReading& reading : view.OwnForces())
  {
    if (!m_showShips)
    {
      continue;
    }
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
    const std::wstring name = named != nullptr ? Capitalized(Widen(named->name)) : std::format(L"Force {}", reading.report.force.index);

    Item item;
    item.mark = {MapMarkKind::OwnForce, reading.report.force.index, {}};
    item.worldMeters = place.positionMeters;
    item.shape = place.presumed ? MarkShape::Hollow : MarkShape::Square;
    item.color = SHIP_COLOR;
    item.radiusPixels = markRadius;
    item.caption = CaptionForForce(name, reading, place.dockedAt, place.flight.has_value() ? &*place.flight : nullptr, place.presumed,
                                   _feed.now, system, _feed.startSinceMonday);
    item.label = place.presumed ? name + L" · not yet confirmed" : name;
    item.priority = 2;
    items.push_back(std::move(item));
    plans.push_back(place.flight);
  }

  std::vector<std::pair<const CommonLogic::Track*, CommonLogic::TrackAssessment>> tracks;
  for (const CommonLogic::Track& track : view.Tracks())
  {
    const CommonLogic::TrackAssessment assessment = view.Assess(track, _feed.now, system);
    Item item;
    item.mark = {MapMarkKind::Track, track.contact.index, {}};
    item.worldMeters = assessment.positionMeters;
    item.shape = LookOf(assessment.state).shape;
    item.color = CONTACT_COLOR;
    item.radiusPixels = markRadius;
    item.caption = CaptionForContact(track, assessment, _feed.now, system, settlements, _feed.startSinceMonday);
    if (IsTrader(view, track.contact))
    {
      // The trader's ship (D140, ADR-037): named, in a neutral colour, and with no card to open,
      // since it threatens nothing. Its shape still says what its track's state is.
      item.color = TRADER_COLOR;
      item.caption.name = L"Trader's ship";
      item.caption.hasCard = false;
      item.caption.details = L"A trader's ship, calling at your base to trade. It fights no one. " + item.caption.summary + L".";
    }
    item.label = item.caption.name + L" · " + std::wstring(StateWords(assessment.state));
    item.priority = 1;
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

  // Tilted, the plane in view is deeper than the map is tall, by the sine of the tilt.
  const auto aspect = [&]
  {
    return static_cast<double>(viewport.width) / std::max(1.0, static_cast<double>(viewport.height)) *
           std::sin(m_camera.ElevationRadians());
  };
  if (!m_placed)
  {
    m_placed = true;
    m_frameLocal = !m_pendingFraming.has_value();
  }
  if (m_frameLocal)
  {
    const auto anchor =
      m_selected.has_value() && find(*m_selected) != nullptr ? find(*m_selected)->worldMeters : _feed.location.PositionAt(system, seconds);
    std::optional<CommonLogic::GroupId> nearest;
    double nearestMeters = 0.0;
    for (std::size_t index = 0; index < system.GroupCount(); ++index)
    {
      const CommonLogic::GroupId group{static_cast<std::uint16_t>(index)};
      const double meters = CommonLogic::Distance(anchor, system.GroupCenterAt(group, seconds));
      if (!nearest.has_value() || meters < nearestMeters)
      {
        nearest = group;
        nearestMeters = meters;
      }
    }
    if (confined)
    {
      nearest = m_home;
    }
    if (nearest.has_value())
    {
      m_camera.Frame(FrameGroupFor(*nearest, system, seconds, aspect()), system, seconds);
      m_localGroup = nearest;
      m_framing.reset();
    }
    m_frameLocal = false;
  }
  if (m_fitActivity)
  {
    std::vector<CommonLogic::Vec2> points;
    points.reserve(items.size() + transmissions.size() * 2 + journeys.size() * 2);
    for (const auto& item : items)
    {
      points.push_back(item.worldMeters);
    }
    for (const auto& value : transmissions)
    {
      if (value.path.has_value())
      {
        points.push_back(value.path->sentFromMeters);
        points.push_back(value.path->landsAtMeters);
      }
    }
    for (const auto& value : journeys)
    {
      points.push_back(value.ends.fromMeters);
      points.push_back(value.ends.toMeters);
    }
    m_camera.Frame(FramePoints(points, aspect(), 1.45), system, seconds);
    m_localGroup.reset();
    m_framing.reset();
    m_fitActivity = false;
  }

  if (m_pendingFraming.has_value())
  {
    m_camera.Frame(FrameFor(*m_pendingFraming, system, seconds, aspect()), system, seconds);
    m_localGroup.reset();
    m_framing = m_pendingFraming;
    m_pendingFraming.reset();
  }

  // Selection frames real local geometry; choosing an individual force retains the user's zoom.
  if (m_pendingChoice.has_value())
  {
    const MapSubject subject = *m_pendingChoice;
    m_pendingChoice.reset();
    m_selectedOrder.reset();
    const auto markKind = MarkKindOf(subject.kind);
    if (!markKind.has_value() || subject.kind == MapSubject::Kind::Body)
    {
      const CommonLogic::GroupId group = subject.kind == MapSubject::Kind::Body
                                           ? system.BodyAt(CommonLogic::BodyId{static_cast<std::uint16_t>(subject.index)}).group
                                           : CommonLogic::GroupId{static_cast<std::uint16_t>(subject.index)};
      m_camera.Frame(FrameGroupFor(group, system, seconds, aspect()), system, seconds);
      m_localGroup = group;
      m_framing.reset();
      m_selected = markKind.has_value() ? std::optional<MapMark>{{*markKind, subject.index, {}}} : std::nullopt;
    }
    else
    {
      const MapMark mark{*markKind, subject.index, {}};
      if (const Item* item = find(mark); item != nullptr)
      {
        m_selected = mark;
        const auto current = m_camera.CameraAt(system, seconds, viewport);
        const auto projected = current.ToScreen({item->worldMeters.x, item->worldMeters.y});
        if (viewport.width > 0 && (projected.x < 0 || projected.x > viewport.width || projected.y < 0 || projected.y > viewport.height))
        {
          std::optional<CommonLogic::GroupId> nearest;
          double apart = 0;
          for (std::size_t index = 0; index < system.GroupCount(); ++index)
          {
            const CommonLogic::GroupId group{static_cast<std::uint16_t>(index)};
            const double meters = CommonLogic::Distance(item->worldMeters, system.GroupCenterAt(group, seconds));
            if (!nearest.has_value() || meters < apart)
            {
              nearest = group;
              apart = meters;
            }
          }
          std::vector<CommonLogic::Vec2> context{item->worldMeters};
          for (std::size_t index = 0; index < system.BodyCount() && nearest.has_value(); ++index)
          {
            const CommonLogic::BodyId body{static_cast<std::uint16_t>(index)};
            if (system.BodyAt(body).group == *nearest)
            {
              context.push_back(system.BodyPositionAt(body, seconds));
            }
          }
          m_camera.Frame(FramePoints(context, aspect(), 1.65), system, seconds);
        }
        else
        {
          m_camera.CenterOn(item->worldMeters, system, seconds);
        }
        m_framing.reset();
      }
    }
  }

  // What the system screen asked between frames (ADR-040).
  bool moved = false;
  if (m_pendingSelect.has_value())
  {
    if (*m_pendingSelect < 0)
    {
      m_selected.reset();
    }
    else
    {
      m_selected = MapMark{MapMarkKind::Body, static_cast<std::uint32_t>(*m_pendingSelect), {}};
    }
    m_selectedOrder.reset();
    m_pendingSelect.reset();
  }
  if (m_pendingZoom != 0)
  {
    m_camera.Zoom(m_pendingZoom > 0 ? BUTTON_ZOOM_FACTOR : 1.0 / BUTTON_ZOOM_FACTOR, {viewport.width * 0.5f, viewport.height * 0.5f},
                  viewport, system, seconds);
    m_pendingZoom = 0;
    moved = true;
  }
  if (m_pendingRecenter)
  {
    const Item* selected = m_selected.has_value() ? find(*m_selected) : nullptr;
    m_camera.CenterOn(selected != nullptr  ? selected->worldMeters
                      : m_home.has_value() ? system.GroupCenterAt(*m_home, seconds)
                                           : CommonLogic::Vec2{},
                      system, seconds);
    m_pendingRecenter = false;
    moved = true;
  }

  // Compact controls keep nine-millimetre targets.
  const float control = _ui.Pixels(CONTROL_VISUAL_MILLIMETERS);
  const float controlLeft = map.right - spacing - control;
  float controlTop = map.top + spacing;
  const auto nextControl = [&]
  {
    const Rect visual = {controlLeft, controlTop, controlLeft + control, controlTop + control};
    controlTop += target;
    return visual;
  };
  const Point middle = {viewport.width * 0.5f, viewport.height * 0.5f};
  const auto cycleFraming = [&]
  {
    const std::size_t next = m_framing.has_value() ? (static_cast<std::size_t>(*m_framing) + 1) % FRAMING_KINDS.size() : 0;
    m_pendingFraming = FRAMING_KINDS[next];
  };
  if (!confined && _ui.Button(NeuronClient::MakeId("map-zoom-in"), nextControl(), L"+", NeuronClient::Emphasis::Secondary))
  {
    m_camera.Zoom(BUTTON_ZOOM_FACTOR, middle, viewport, system, seconds);
    moved = true;
  }
  if (!confined && _ui.Button(NeuronClient::MakeId("map-zoom-out"), nextControl(), L"−", NeuronClient::Emphasis::Secondary))
  {
    m_camera.Zoom(1.0 / BUTTON_ZOOM_FACTOR, middle, viewport, system, seconds);
    moved = true;
  }
  if (!confined)
  {
    // The framing button cycles Home, Home and Vesper and the whole system; the caption names the one shown.
    const Rect visual = nextControl();
    if (_ui.Button(NeuronClient::MakeId("map-framing"), visual, L"", NeuronClient::Emphasis::Secondary))
    {
      cycleFraming();
    }
    _ui.DrawGlyph(NeuronClient::Glyph::Square, visual.Inflated(-control * 0.3f), theme.text);
  }
  // Flat and tilted (D59): the button names what it does.
  if (!confined &&
      _ui.Button(NeuronClient::MakeId("map-flat"), nextControl(), m_camera.Flat() ? L"3D" : L"2D", NeuronClient::Emphasis::Secondary))
  {
    m_camera.SetFlat(!m_camera.Flat());
    if (m_framing.has_value())
    {
      m_pendingFraming = m_framing;
    }
  }
  if (const Item* selected = m_selected.has_value() && !confined ? find(*m_selected) : nullptr; selected != nullptr)
  {
    // Centre on it: a ring with a dot and four ticks.
    const Rect visual = nextControl();
    if (_ui.Button(NeuronClient::MakeId("map-centre"), visual, L"", NeuronClient::Emphasis::Secondary))
    {
      m_camera.CenterOn(selected->worldMeters, system, seconds);
      moved = true;
    }
    const Point at = visual.Center();
    const float ring = control * 0.22f;
    DrawList& controls = _ui.Draw();
    controls.StrokeCircle(at, ring, 1.5f, theme.text);
    controls.FillCircle(at, 1.5f, theme.text);
    controls.Line({at.x - ring * 1.6f, at.y}, {at.x - ring * 0.6f, at.y}, 1.5f, theme.text);
    controls.Line({at.x + ring * 0.6f, at.y}, {at.x + ring * 1.6f, at.y}, 1.5f, theme.text);
    controls.Line({at.x, at.y - ring * 1.6f}, {at.x, at.y - ring * 0.6f}, 1.5f, theme.text);
    controls.Line({at.x, at.y + ring * 0.6f}, {at.x, at.y + ring * 1.6f}, 1.5f, theme.text);
  }
  const Rect controlColumn = confined ? Rect{} : Rect{controlLeft - spacing, map.top, map.right, controlTop};

  // ── The input that moves the view ─────────────────────────────────────────────────────────────
  const auto onMap = [&](Point _point)
  {
    return map.Contains(_point) && !controlColumn.Contains(_point) && !overlay &&
           std::ranges::none_of(m_covered, [&](const Rect& _covered) { return _covered.Contains(_point); });
  };
  const auto local = [&](Point _window) { return Point{_window.x - map.left, _window.y - map.top}; };
  // On the Desk the wheel and a pinch zoom about the pointer (S5.2). On the system map every zoom
  // keeps the middle of the map where it is, in and out (D187).
  const auto zoomPivot = [&](Point _window) { return confined ? middle : local(_window); };
  std::optional<Point> tap;
  for (const NeuronClient::InputEvent& event : _ui.Input())
  {
    switch (event.kind)
    {
    case NeuronClient::InputKind::Wheel:
      if (onMap(event.position))
      {
        m_camera.Wheel(event.wheelNotches, zoomPivot(event.position), viewport, system, seconds);
        moved = true;
      }
      break;
    case NeuronClient::InputKind::PanStart:
      m_panning = onMap(event.position);
      break;
    case NeuronClient::InputKind::Pan:
      if (m_panning)
      {
        m_camera.Pan(event.delta, viewport, system, seconds);
        moved = true;
      }
      break;
    case NeuronClient::InputKind::Pinch:
      if (onMap(event.position))
      {
        m_camera.Pan(event.delta, viewport, system, seconds);
        m_camera.Zoom(static_cast<double>(event.pinchScale), zoomPivot(event.position), viewport, system, seconds);
        moved = true;
      }
      break;
    case NeuronClient::InputKind::PanEnd:
    case NeuronClient::InputKind::Cancel:
      m_panning = false;
      break;
    case NeuronClient::InputKind::Tap:
      if (onMap(event.position))
      {
        tap = event.position;
      }
      break;
    case NeuronClient::InputKind::KeyDown:
      // + and - zoom, and F cycles the framings, as the cluster's buttons do (Interface.md 8.5).
      if (event.key == NeuronClient::Key::Plus || event.key == NeuronClient::Key::Minus)
      {
        m_camera.Zoom(event.key == NeuronClient::Key::Plus ? BUTTON_ZOOM_FACTOR : 1.0 / BUTTON_ZOOM_FACTOR, middle, viewport, system,
                      seconds);
        moved = true;
      }
      else if (event.key == NeuronClient::Key::F && !confined)
      {
        cycleFraming();
      }
      break;
    case NeuronClient::InputKind::Press:
    case NeuronClient::InputKind::LongPress:
    case NeuronClient::InputKind::Twist: // the 2D map neither turns nor tilts (ADR-045)
    case NeuronClient::InputKind::Tilt:
      break;
    }
  }
  if (moved)
  {
    m_framing.reset();
    m_localGroup.reset();
    m_homeView.reset();
  }
  if (m_pendingHomeView.has_value() && confined)
  {
    m_camera.Frame(HomeFraming(*m_pendingHomeView, system, seconds, viewport), system, seconds);
    m_localGroup.reset();
    m_framing.reset();
    m_homeView = m_pendingHomeView;
    m_pendingHomeView.reset();
  }
  if (m_pendingFraming.has_value())
  {
    m_camera.Frame(FrameFor(*m_pendingFraming, system, seconds, aspect()), system, seconds);
    m_localGroup.reset();
    m_framing = m_pendingFraming;
    m_pendingFraming.reset();
  }
  if (m_pendingView.has_value())
  {
    // The system screen's zoom (D100, ADR-037) puts the view where its glide has reached.
    m_camera.Frame(*m_pendingView, system, seconds);
    m_localGroup.reset();
    m_framing.reset();
    m_homeView.reset();
    m_pendingView.reset();
  }
  else if (confined)
  {
    // In the system screen's form, the view widens no further than the inner system and a margin (D176).
    const double widest = HomeFraming(HomeView::InnerSystem, system, seconds, viewport).widthMeters * HOME_WIDEST_SHARE;
    if (m_camera.WidthMeters() > widest)
    {
      const CommonLogic::Vec2 center = m_camera.CenterAt(system, seconds);
      m_camera.Frame({{center.x, center.y}, widest}, system, seconds);
    }
  }
  m_camera.Settle(system, seconds);
  const NeuronClient::Camera camera = m_camera.CameraAt(system, seconds, viewport);
  m_viewport = viewport;
  // Every disc's size comes from DiscRadiusMillimeters (D199), and the star's is worked out once here for
  // its drawing, its mark and every rect that keeps clear of it. The zoom is against the home framing
  // (D197): the inner system in the system screen's form and the neighbourhood, the first of its
  // framings, in the Desk's.
  const double homeWidthMeters = confined ? HomeFraming(HomeView::InnerSystem, system, seconds, viewport).widthMeters
                                          : FrameFor(FramingKind::Neighborhood, system, seconds, aspect()).widthMeters;
  const double zoom = MapZoom(homeWidthMeters, m_camera.WidthMeters(), m_oneColumn ? MAP_ZOOM_LARGEST_PHONE : MAP_ZOOM_LARGEST);
  const double starKilometers = system.StarRadiusKilometers() > 0.0 ? system.StarRadiusKilometers() : UNMODELLED_STAR_RADIUS_KILOMETERS;
  const double starMillimeters = DiscRadiusMillimeters(starKilometers, zoom);
  const float starRadius = _ui.Pixels(starMillimeters);
  const Painter paint(draw, camera, map);
  draw.FillRect(map, theme.background);
  // Fixed distant decoration, independent of hidden simulation objects.
  std::uint32_t starSeed = 7'919;
  for (std::size_t index = 0; index < 240; ++index)
  {
    starSeed = starSeed * 1'664'525u + 1'013'904'223u;
    const float x = map.left + static_cast<float>(starSeed & 0xFFFFu) / 65'535.0f * map.Width();
    starSeed = starSeed * 1'664'525u + 1'013'904'223u;
    const float y = map.top + static_cast<float>(starSeed & 0xFFFFu) / 65'535.0f * map.Height();
    draw.FillCircle({x, y}, _ui.Pixels(index % 17 == 0 ? 0.18 : 0.08), theme.mutedText.WithAlpha(index % 17 == 0 ? 0.8f : 0.30f));
  }
  // At AU scales a group is one illustrative world with an explicit world count. Opening it
  // returns to its real local arrangement; routes and the cluster anchor retain true coordinates.
  for (std::size_t groupIndex = 0; groupIndex < system.GroupCount(); ++groupIndex)
  {
    const CommonLogic::GroupId group{static_cast<std::uint16_t>(groupIndex)};
    std::vector<Item*> bodies;
    for (auto& item : items)
    {
      if (item.mark.kind == MapMarkKind::Body &&
          system.BodyAt(CommonLogic::BodyId{static_cast<std::uint16_t>(item.mark.index)}).group == group)
      {
        bodies.push_back(&item);
      }
    }
    if (bodies.size() < 2)
    {
      continue;
    }
    // A group with a modelled primary, as Hollin, is one world only when all its moons are within a
    // target of the primary's centre, and it is drawn there, at the primary's size (D199). Otherwise
    // the primary is drawn at its centre and the moons apart round it.
    const bool hasPrimary = system.GroupAt(group).primaryRadiusKilometers > 0.0;
    const CommonLogic::Vec2 centerMeters = system.GroupCenterAt(group, seconds);
    const Point first = paint.ToScreen(hasPrimary ? centerMeters : bodies.front()->worldMeters);
    const bool collapsed = std::ranges::all_of(bodies,
                                               [&](const Item* _body)
                                               {
                                                 const Point at = paint.ToScreen(_body->worldMeters);
                                                 return std::hypot(at.x - first.x, at.y - first.y) < target;
                                               });
    if (collapsed)
    {
      bodies.front()->groupRepresentative = true;
      if (hasPrimary)
      {
        bodies.front()->worldMeters = centerMeters;
      }
      bodies.front()->label = Widen(system.GroupAt(group).name) + std::format(L" · {} worlds", bodies.size());
      for (std::size_t index = 1; index < bodies.size(); ++index)
      {
        bodies[index]->clustered = true;
      }
    }
  }
  // Every body's disc by its true radius, as the star's (D199). A group drawn as one world is the size
  // of the body it is named for, as Hollin is, or of its largest body. Discs that meet keep their
  // sizes: no body is ever shrunk alone.
  for (Item& item : items)
  {
    if (item.mark.kind != MapMarkKind::Body || item.clustered || item.mark.index >= system.BodyCount())
    {
      continue;
    }
    const CommonLogic::BodyId body{static_cast<std::uint16_t>(item.mark.index)};
    double kilometers = system.BodyAt(body).radiusKilometers;
    if (item.groupRepresentative)
    {
      const CommonLogic::GroupId group = system.BodyAt(body).group;
      kilometers = system.GroupAt(group).primaryRadiusKilometers;
      for (std::size_t other = 0; kilometers <= 0.0 && other < system.BodyCount(); ++other)
      {
        const CommonLogic::Body& member = system.BodyAt(CommonLogic::BodyId{static_cast<std::uint16_t>(other)});
        kilometers = member.group == group ? std::max(kilometers, member.radiusKilometers) : kilometers;
      }
    }
    item.radiusPixels = _ui.Pixels(DiscRadiusMillimeters(kilometers > 0.0 ? kilometers : UNMODELLED_BODY_RADIUS_KILOMETERS, zoom));
  }

  std::vector<Item*> displayedWorlds;
  for (auto& item : items)
  {
    item.anchor = paint.ToScreen(item.worldMeters);
    item.mark.center = item.anchor;
    if (item.mark.kind != MapMarkKind::Body || item.clustered || !map.Contains(item.anchor))
    {
      continue;
    }
    if (item.groupRepresentative)
    {
      const auto clear = [&](Point _at)
      {
        if (!map.Inflated(-item.radiusPixels - spacing).Contains(_at))
        {
          return false;
        }
        const Point sun = paint.ToScreen({});
        if (std::hypot(_at.x - sun.x, _at.y - sun.y) < item.radiusPixels + starRadius + spacing)
        {
          return false;
        }
        return std::ranges::none_of(displayedWorlds,
                                    [&](const Item* _other) {
                                      return std::hypot(_at.x - _other->mark.center.x, _at.y - _other->mark.center.y) <
                                             item.radiusPixels + _other->radiusPixels + target;
                                    });
      };
      if (!clear(item.mark.center))
      {
        bool placed = false;
        for (int ring = 1; ring <= 10 && !placed; ++ring)
        {
          for (int step = 0; step < 12; ++step)
          {
            const float angle = static_cast<float>(step) * 0.5235988f;
            const float distance = target * static_cast<float>(ring);
            const Point candidate{item.anchor.x + std::cos(angle) * distance, item.anchor.y + std::sin(angle) * distance};
            if (clear(candidate))
            {
              item.mark.center = candidate;
              placed = true;
              break;
            }
          }
        }
      }
    }
    displayedWorlds.push_back(&item);
  }

  // ── The map, back to front: the grid, orbits, Arden, plans and tracks' geometry, then the marks ──
  const EclipticGrid grid = GridFor(camera);
  for (const GridStroke& stroke : grid.strokes)
  {
    draw.Line({stroke.from.x + map.left, stroke.from.y + map.top}, {stroke.to.x + map.left, stroke.to.y + map.top}, 1.0f,
              GRID_COLOR.WithAlpha(GRID_COLOR.alpha * stroke.share));
  }
  for (std::size_t index = 0; index < system.GroupCount(); ++index)
  {
    // Each orbit round what it orbits: the star, or a moon's parent where that is now (D193).
    const CommonLogic::BoundGroup& group = system.GroupAt(CommonLogic::GroupId{static_cast<std::uint16_t>(index)});
    const CommonLogic::Vec2 around = group.parent.has_value() ? system.GroupCenterAt(*group.parent, seconds) : CommonLogic::Vec2{};
    paint.Circle(around, group.orbit.radiusMeters, 1.0f, theme.mutedText.WithAlpha(0.20f));
  }
  // A real moon of a group's parent circles the group's centre on its own ring (D195).
  for (std::size_t index = 0; index < system.BodyCount(); ++index)
  {
    const CommonLogic::Body& body = system.BodyAt(CommonLogic::BodyId{static_cast<std::uint16_t>(index)});
    if (body.orbit.has_value())
    {
      paint.Circle(system.GroupCenterAt(body.group, seconds), body.orbit->radiusMeters, 1.0f, theme.mutedText.WithAlpha(0.20f));
    }
  }
  const Point star = paint.ToScreen({});
  const float coronaReach =
    starRadius * CORONA_REACH_SHARE + _ui.Pixels(CORONA_REACH_MILLIMETERS * starMillimeters / STAR_HOME_RADIUS_MILLIMETERS);
  if (paint.Shows(star))
  {
    // The star is its own light (D189): its photosphere, then its corona added over it and round it,
    // before the marks and the labels, which cover it.
    draw.FillPhotosphere(star, starRadius, Color{1.0f, 1.0f, 1.0f, 1.0f}, m_starSeconds);
    draw.AddCorona(star, starRadius, coronaReach, Color{1.0f, 1.0f, 1.0f, 1.0f}, CORONA_STRENGTH, m_starSeconds);
    result.starShown = true;
  }
  // A group's primary, as Hollin, at its centre, when its bodies are drawn apart rather than as one
  // world (D199): its moons go round it, and it is drawn by the same rule, larger than any of them.
  std::vector<std::pair<Point, float>> primaries;
  for (std::size_t index = 0; index < system.GroupCount(); ++index)
  {
    const CommonLogic::GroupId group{static_cast<std::uint16_t>(index)};
    const double kilometers = system.GroupAt(group).primaryRadiusKilometers;
    const bool asOne =
      std::ranges::any_of(items,
                          [&](const Item& _item)
                          {
                            return _item.groupRepresentative && _item.mark.index < system.BodyCount() &&
                                   system.BodyAt(CommonLogic::BodyId{static_cast<std::uint16_t>(_item.mark.index)}).group == group;
                          });
    const CommonLogic::Vec2 centerMeters = system.GroupCenterAt(group, seconds);
    const Point center = paint.ToScreen(centerMeters);
    if (kilometers <= 0.0 || asOne || !paint.Shows(center))
    {
      continue;
    }
    const float radius = _ui.Pixels(DiscRadiusMillimeters(kilometers, zoom));
    const NeuronClient::ViewVector light = camera.ToView(-centerMeters.x, -centerMeters.y, 0.0);
    if (confined)
    {
      const SurfaceLook look = SurfaceFor(Widen(system.GroupAt(group).name));
      draw.FillSurface(center, radius, look.palette, look.seed, Color{1.0f, 1.0f, 1.0f, 1.0f}, static_cast<float>(light.right),
                       static_cast<float>(light.up), static_cast<float>(light.toward));
    }
    else
    {
      draw.FillSphere(center, radius, Color{0.80f, 0.70f, 0.55f, 1.0f}, static_cast<float>(light.right), static_cast<float>(light.up),
                      static_cast<float>(light.toward));
    }
    primaries.emplace_back(center, radius);
  }

  bool commandActivated = false;
  if (tap.has_value() && MarksUnder(m_marks, *tap, target).empty())
  {
    float nearest = target * 0.5f;
    const RouteTarget* route = nullptr;
    std::vector<std::uint64_t> matches;
    for (const auto& candidate : m_routeTargets)
    {
      const float dx = candidate.to.x - candidate.from.x;
      const float dy = candidate.to.y - candidate.from.y;
      const float fraction =
        std::clamp(((tap->x - candidate.from.x) * dx + (tap->y - candidate.from.y) * dy) / std::max(1.0f, dx * dx + dy * dy), 0.0f, 1.0f);
      const float distance = std::hypot(tap->x - candidate.from.x - dx * fraction, tap->y - candidate.from.y - dy * fraction);
      if (distance < target * 0.5f && candidate.order.has_value())
      {
        matches.push_back(*candidate.order);
      }
      if (distance < nearest)
      {
        nearest = distance;
        route = &candidate;
      }
    }
    if (route != nullptr)
    {
      commandActivated = true;
      if (route->order.has_value())
      {
        m_selectedOrder = route->order;
        m_selected.reset();
        if (matches.size() > 1)
        {
          m_commandChoices = std::move(matches);
          m_chooserAnchor = *tap;
          _ui.OpenPopover(COMMAND_CHOOSER);
        }
      }
      else if (route->force.has_value())
      {
        Choose(MapSubject::OfForce(*route->force));
      }
      else if (route->contact.has_value())
      {
        Choose(MapSubject::OfContact(*route->contact));
      }
    }
  }
  m_routeTargets.clear();
  const auto routeTarget = [&](CommonLogic::Vec2 _from, CommonLogic::Vec2 _to, std::optional<std::uint64_t> _order,
                               std::optional<CommonLogic::ForceId> _force, std::optional<CommonLogic::ForceId> _contact = std::nullopt)
  {
    const auto clipped = camera.ClipSegment({_from.x, _from.y}, {_to.x, _to.y}, 0.0f);
    if (clipped.has_value())
    {
      m_routeTargets.push_back({{clipped->first.x + map.left, clipped->first.y + map.top},
                                {clipped->second.x + map.left, clipped->second.y + map.top},
                                _order,
                                _force,
                                _contact});
    }
  };
  // Endpoints beyond the viewport retain labelled, pickable edge markers. Offsets are presentation
  // only: every route still terminates at the projected world coordinate.
  std::vector<Rect> edgeLabels;
  // The leader lines from the edge to the pointers' boxes, which no body's label may cross either.
  std::vector<Rect> edgeLeaders;
  const auto overlaps = [](const Rect& _a, const Rect& _b)
  { return _a.left < _b.right && _a.right > _b.left && _a.top < _b.bottom && _a.bottom > _b.top; };
  const auto edgeMarker =
    [&](CommonLogic::Vec2 _world, std::wstring_view _label, NeuronClient::WidgetId _id, Color _color, std::wstring_view _line = {})
  {
    // A far place's pointer is a box of two lines, its name over its distance and light (D176).
    const bool boxed = !_line.empty();
    NeuronClient::TextStyle nameStyle = _ui.Body();
    nameStyle.singleLine = true;
    nameStyle.weight = boxed ? NeuronClient::FontWeight::Bold : NeuronClient::FontWeight::Regular;
    NeuronClient::TextStyle lineStyle = nameStyle;
    lineStyle.weight = NeuronClient::FontWeight::Regular;
    lineStyle.emPixels *= 0.78f;
    const float rowHeight = boxed ? target * 1.4f : target;
    const Point projected = paint.ToScreen(_world);
    if (map.Contains(projected))
    {
      return false;
    }
    const Rect safe = map.Inflated(-target * 0.6f);
    const Point center = safe.Center();
    const float dx = projected.x - center.x;
    const float dy = projected.y - center.y;
    const float factor =
      1.0f / std::max({std::abs(dx) / std::max(1.0f, safe.Width() * 0.5f), std::abs(dy) / std::max(1.0f, safe.Height() * 0.5f), 1.0f});
    Point at{center.x + dx * factor, center.y + dy * factor};
    const float width =
      boxed ? std::min(std::max(_ui.Measure(_label, nameStyle, map.Width()).width, _ui.Measure(_line, lineStyle, map.Width()).width) +
                         spacing * 4.0f + markRadius * 2.0f,
                       safe.Width() * 0.6f)
            : std::min(_ui.Pixels(42.0), safe.Width() * 0.46f);
    const float preferredLeft = std::clamp(at.x - width * 0.5f, safe.left, safe.right - width);
    const float preferredTop = std::clamp(at.y - rowHeight * 0.5f, safe.top, safe.bottom - rowHeight);
    Rect label{preferredLeft, preferredTop, preferredLeft + width, preferredTop + rowHeight};
    const auto blocked = [&](const Rect& _candidate)
    {
      if (overlaps(_candidate, controlColumn) ||
          std::ranges::any_of(m_covered, [&](const Rect& _covered) { return overlaps(_candidate, _covered); }))
      {
        return true;
      }
      if (std::ranges::any_of(edgeLabels, [&](const Rect& _other) { return overlaps(_candidate, _other.Inflated(spacing * 0.25f)); }))
      {
        return true;
      }
      const Point sun = paint.ToScreen({});
      if (map.Contains(sun) && overlaps(_candidate, Rect{sun.x, sun.y, sun.x, sun.y}.Inflated(starRadius + spacing)))
      {
        return true;
      }
      // Nor over a group's primary drawn at its centre, as Hollin (D199).
      if (std::ranges::any_of(primaries,
                              [&](const std::pair<Point, float>& _primary)
                              {
                                return overlaps(_candidate,
                                                Rect{_primary.first.x, _primary.first.y, _primary.first.x, _primary.first.y}.Inflated(
                                                  _primary.second + spacing));
                              }))
      {
        return true;
      }
      return std::ranges::any_of(
        items,
        [&](const Item& _item)
        {
          return _item.mark.kind == MapMarkKind::Body && !_item.clustered && _item.radiusPixels > 0 &&
                 overlaps(_candidate, Rect{_item.mark.center.x, _item.mark.center.y, _item.mark.center.x, _item.mark.center.y}.Inflated(
                                        labelRadius(_item) + spacing));
        });
    };
    // Search along the nearest edge first, then the other columns. World symbols and controls
    // are obstacles too: an indicator must not disappear behind a planet after it was placed.
    const std::array<float, 3> columns = {preferredLeft, preferredLeft < safe.Center().x ? safe.right - width : safe.left,
                                          safe.Center().x - width * 0.5f};
    const auto rows = static_cast<std::size_t>(std::ceil(safe.Height() / rowHeight));
    bool placed = false;
    for (const float left : columns)
    {
      for (std::size_t step = 0; step <= rows * 2; ++step)
      {
        const std::size_t rowOffset = (step + 1) / 2;
        const float delta = static_cast<float>(rowOffset) * (step % 2 == 0 ? 1.0f : -1.0f);
        const float top = std::clamp(preferredTop + delta * (rowHeight + spacing * 0.25f), safe.top, safe.bottom - rowHeight);
        const Rect candidate{left, top, left + width, top + rowHeight};
        if (!blocked(candidate))
        {
          label = candidate;
          placed = true;
          break;
        }
      }
      if (placed)
      {
        break;
      }
    }
    if (!placed)
    {
      // A packed narrow view keeps a pickable bearing; the complete transit registry remains
      // available. Do not lay unreadable text over worlds merely to fill the edge.
      label = Rect{at.x, at.y, at.x, at.y}.Inflated(target * 0.5f);
    }
    else
    {
      edgeLabels.push_back(label);
    }
    const bool activated = _ui.Button(_id, label, L"", NeuronClient::Emphasis::Quiet);
    DrawList& overlayDraw = _ui.Draw();
    const Point leader{std::clamp(at.x, label.left, label.right), std::clamp(at.y, label.top, label.bottom)};
    if (std::hypot(leader.x - at.x, leader.y - at.y) > target * 0.5f)
    {
      overlayDraw.Line(at, leader, 1.0f, _color.WithAlpha(0.25f));
      edgeLeaders.push_back({std::min(at.x, leader.x), std::min(at.y, leader.y), std::max(at.x, leader.x), std::max(at.y, leader.y)});
    }
    overlayDraw.FillRect(label, theme.background.WithAlpha(0.94f), _ui.Pixels(0.4));
    const Point arrow{placed ? label.left + spacing : label.Center().x, label.Center().y};
    CourseArrow(overlayDraw, arrow, {arrow.x + dx, arrow.y + dy}, markRadius * 0.6f, _color);
    if (placed && boxed)
    {
      overlayDraw.StrokeRect(label, theme.mutedText.WithAlpha(0.35f), 1.0f);
      const float nameHeight = _ui.Measure(_label, nameStyle, label.Width()).height;
      const float lineHeight = _ui.Measure(_line, lineStyle, label.Width()).height;
      const float top = label.Center().y - (nameHeight + lineHeight) * 0.5f;
      overlayDraw.Text(_ui.FitLine(_label, nameStyle, label.Width() - spacing * 3.0f), nameStyle,
                       {label.left + spacing * 2.0f, top, label.right, top + nameHeight}, _color);
      overlayDraw.Text(_ui.FitLine(_line, lineStyle, label.Width() - spacing * 3.0f), lineStyle,
                       {label.left + spacing * 2.0f, top + nameHeight, label.right, top + nameHeight + lineHeight}, theme.mutedText);
    }
    else if (placed)
    {
      NeuronClient::TextStyle style = _ui.Body();
      style.singleLine = true;
      overlayDraw.Text(_ui.FitLine(_label, style, label.Width() - spacing * 3.0f), style,
                       {label.left + spacing * 2.0f, label.Center().y - style.emPixels * 0.65f, label.right, label.bottom}, _color);
    }
    return activated;
  };

  for (const auto& item : items)
  {
    if (item.mark.kind == MapMarkKind::Track && edgeMarker(item.worldMeters, item.label, IdOf(item.mark), item.color))
    {
      Choose(SubjectOf(item.mark));
      commandActivated = true;
    }
  }
  // A far place off the map keeps a pointer at its edge, with its distance and light (D176); a tap on
  // it selects it, as a tap on its mark would.
  m_edgeBodies.clear();
  std::optional<MapMark> pointedAt;
  if (confined)
  {
    for (const auto& item : items)
    {
      if (item.mark.kind != MapMarkKind::Body || item.fade >= 1.0f || item.clustered || map.Contains(paint.ToScreen(item.worldMeters)))
      {
        continue;
      }
      m_edgeBodies.push_back(CommonLogic::BodyId{static_cast<std::uint16_t>(item.mark.index)});
      std::wstring name = item.caption.name;
      std::ranges::transform(name, name.begin(), [](wchar_t _c) { return static_cast<wchar_t>(std::towupper(_c)); });
      if (edgeMarker(item.worldMeters, name, IdOf(item.mark), theme.text, item.caption.summary))
      {
        pointedAt = item.mark;
        commandActivated = true;
      }
    }
  }

  if (m_showShips)
  {
    for (const MapJourney& journey : journeys)
    {
      const bool selectedRoute = !m_selectedOrder.has_value() && m_selected.has_value() && m_selected->kind == MapMarkKind::OwnForce &&
                                 m_selected->index == journey.force.index;
      paint.Line(journey.ends.fromMeters, journey.ends.toMeters, selectedRoute ? 2.8f : 1.5f,
                 SHIP_COLOR.WithAlpha(selectedRoute ? 1.0f : 0.55f));
      routeTarget(journey.ends.fromMeters, journey.ends.toMeters, std::nullopt, journey.force);
      if (edgeMarker(journey.ends.toMeters,
                     journey.destination + L" · " + ClockText(journey.flight.arrival, _feed.now, _feed.startSinceMonday),
                     NeuronClient::MakeId("map-ship-edge", journey.force.index), SHIP_COLOR))
      {
        Choose(MapSubject::OfForce(journey.force));
        commandActivated = true;
      }
      const Point toward = paint.ToScreen(journey.ends.toMeters);
      for (int step = 1; step <= 4; ++step)
      {
        const auto point = journey.ends.fromMeters + (journey.ends.toMeters - journey.ends.fromMeters) * (static_cast<double>(step) / 5.0);
        const Point at = paint.ToScreen(point);
        if (map.Inflated(-markRadius * 2.0f).Contains(at))
        {
          CourseArrow(draw, at, toward, markRadius * 0.6f, SHIP_COLOR.WithAlpha(0.8f));
        }
      }
      const Point reported = paint.ToScreen(journey.reportedMeters);
      const Point estimated = paint.ToScreen(journey.positionMeters);
      if (journey.estimated && map.Inflated(-markRadius).Contains(reported) &&
          std::hypot(reported.x - estimated.x, reported.y - estimated.y) > target)
      {
        if (_ui.Mark(NeuronClient::MakeId("map-reported-force", journey.force.index), reported, markRadius, Color{0, 0, 0, 0}))
        {
          Choose(MapSubject::OfForce(journey.force));
        }
        DrawShape(draw, MarkShape::Square, reported, markRadius * 0.7f, theme.mutedText.WithAlpha(0.75f));
      }
    }
  }

  const MapTransmission* selectedTransmission = nullptr;
  DrawList commandGlyphs;
  std::vector<Rect> signalVisuals;
  std::vector<Rect> signalLabels;
  struct SignalCluster
  {
    Point at;
    std::vector<const MapTransmission*> values;
  };
  std::vector<SignalCluster> clusters;
  for (const MapTransmission& transmission : transmissions)
  {
    if (m_selectedOrder == transmission.order)
    {
      selectedTransmission = &transmission;
    }
    if (!m_showCommands || !transmission.path.has_value())
    {
      continue;
    }
    const auto& path = *transmission.path;
    const bool chosen = m_selectedOrder == transmission.order;
    const Color signal = theme.motion.WithAlpha(chosen ? 0.62f : 0.24f);
    paint.Signal(path.sentFromMeters, path.landsAtMeters, signal, _ui.Pixels(chosen ? 1.8 : 1.2));
    routeTarget(path.sentFromMeters, path.landsAtMeters, transmission.order, std::nullopt);
    if (chosen)
    {
      paint.Signal(path.landsAtMeters, path.confirmationAtMeters, theme.motion.WithAlpha(0.16f), _ui.Pixels(0.8));
    }
    const Point at = paint.ToScreen(transmission.positionMeters);
    if (map.Inflated(-markRadius).Contains(at))
    {
      const auto nearbyCluster = std::ranges::find_if(clusters, [&](const SignalCluster& _cluster)
                                                      { return std::hypot(at.x - _cluster.at.x, at.y - _cluster.at.y) < target * 0.7f; });
      if (nearbyCluster != clusters.end())
      {
        nearbyCluster->values.push_back(&transmission);
      }
      else
      {
        clusters.push_back({at, {&transmission}});
      }
    }
    if (edgeMarker(path.landsAtMeters, transmission.recipient + L" · " + ClockText(transmission.arrival, _feed.now, _feed.startSinceMonday),
                   NeuronClient::MakeId("map-signal-edge", transmission.order), theme.motion.WithAlpha(0.8f)))
    {
      m_selectedOrder = transmission.order;
      m_selected.reset();
      commandActivated = true;
    }
  }
  // Reserve every signal's target before placing any count, including later clusters.
  signalVisuals.reserve(clusters.size() * 2);
  signalLabels.reserve(clusters.size());
  for (const auto& cluster : clusters)
  {
    signalVisuals.push_back(Rect{cluster.at.x, cluster.at.y, cluster.at.x, cluster.at.y}.Inflated(target * 0.5f));
  }
  for (const auto& cluster : clusters)
  {
    const bool chosen =
      std::ranges::any_of(cluster.values, [&](const MapTransmission* _value) { return m_selectedOrder == _value->order; });
    for (std::size_t index = 0; index < std::min(std::size_t{3}, cluster.values.size()); ++index)
    {
      const float offset = static_cast<float>(index) * markRadius * 0.45f;
      Envelope(commandGlyphs, {cluster.at.x + offset, cluster.at.y - offset}, markRadius, theme.motion.WithAlpha(chosen ? 0.48f : 0.27f));
    }
    const Rect visual = Rect{cluster.at.x, cluster.at.y, cluster.at.x, cluster.at.y}.Inflated(target * 0.5f);
    bool activated =
      _ui.Button(NeuronClient::MakeId("map-command", cluster.values.front()->order), visual, L"", NeuronClient::Emphasis::Quiet);
    if (cluster.values.size() > 1)
    {
      NeuronClient::TextStyle style = _ui.Body();
      style.singleLine = true;
      const std::wstring count = std::format(L"{} signals", cluster.values.size());
      const auto size = _ui.Measure(count, style, map.Width());
      std::vector<Rect> obstacles = signalVisuals;
      obstacles.insert(obstacles.end(), edgeLabels.begin(), edgeLabels.end());
      obstacles.push_back(controlColumn);
      obstacles.push_back(Rect{star.x, star.y, star.x, star.y}.Inflated(starRadius + spacing));
      for (const Item& item : items)
      {
        if (item.mark.kind == MapMarkKind::Body && !item.clustered)
        {
          obstacles.push_back(
            Rect{item.mark.center.x, item.mark.center.y, item.mark.center.x, item.mark.center.y}.Inflated(labelRadius(item)));
        }
      }
      std::optional<Rect> countRect;
      for (int ring = 0; ring < SIGNAL_LABEL_SEARCH_RINGS && !countRect.has_value(); ++ring)
      {
        const float radius = target * (0.5f + static_cast<float>(ring));
        const std::array labels{MapLabel{"", cluster.at.x - radius, cluster.at.x + radius, cluster.at.y, {}, radius}};
        const std::array sizes{NeuronClient::Size{std::ceil(size.width) + 1.0f, size.height}};
        countRect = NeuronClient::PlaceLabels(obstacles, labels, sizes, markRadius, map).rects.front();
      }
      if (countRect.has_value())
      {
        const Point end{std::clamp(cluster.at.x, countRect->left, countRect->right),
                        std::clamp(cluster.at.y, countRect->top, countRect->bottom)};
        commandGlyphs.Line(cluster.at, end, 1.0f, theme.motion.WithAlpha(0.25f));
        commandGlyphs.Text(count, style, *countRect, theme.motion);
        signalLabels.push_back(*countRect);
        signalVisuals.push_back(*countRect);
        const bool labelActivated = _ui.Button(NeuronClient::MakeId("map-command-label", cluster.values.front()->order), *countRect, L"",
                                               NeuronClient::Emphasis::Quiet);
        activated = activated || labelActivated;
      }
    }
    if (activated)
    {
      m_selectedOrder = cluster.values.front()->order;
      m_selected.reset();
      commandActivated = true;
      if (cluster.values.size() > 1)
      {
        m_commandChoices.clear();
        for (const auto* value : cluster.values)
        {
          m_commandChoices.push_back(value->order);
        }
        m_chooserAnchor = cluster.at;
        _ui.OpenPopover(COMMAND_CHOOSER);
      }
    }
  }
  if (selectedTransmission == nullptr && !transmissions.empty())
  {
    selectedTransmission = &transmissions.front();
  }
  std::optional<Rect> inset;
  if (m_showCommands && selectedTransmission != nullptr && selectedTransmission->path.has_value() && map.Width() > _ui.Pixels(60.0))
  {
    const auto& path = *selectedTransmission->path;
    const Point from = paint.ToScreen(path.sentFromMeters);
    const Point to = paint.ToScreen(path.landsAtMeters);
    if (map.Contains(from) && map.Contains(to) && std::hypot(to.x - from.x, to.y - from.y) < target * 2.0f)
    {
      const float width = std::min(map.Width() * 0.75f, _ui.Pixels(82.0));
      const float height = target * 3.0f + spacing;
      const float detailTop = map.top + spacing;
      const std::array<Rect, 2> candidates{
        {{map.left + spacing, detailTop, map.left + spacing + width, detailTop + height},
         {map.left + spacing, map.bottom - spacing - height, map.left + spacing + width, map.bottom - spacing}}};
      for (const Rect& candidate : candidates)
      {
        const bool clear =
          candidate.top >= map.top && candidate.bottom <= map.bottom &&
          std::ranges::none_of(signalLabels, [&](const Rect& _label) { return overlaps(candidate, _label.Inflated(spacing)); }) &&
          std::ranges::none_of(items,
                               [&](const Item& _item)
                               {
                                 const Point at = _item.mark.kind == MapMarkKind::Body ? _item.mark.center : _item.anchor;
                                 return candidate.Inflated(labelRadius(_item) + spacing).Contains(at);
                               });
        if (clear)
        {
          inset = candidate;
          break;
        }
      }
      if (inset.has_value())
      {
        draw.Line({inset->Center().x, inset->bottom}, {from.x + (to.x - from.x) * 0.5f, from.y + (to.y - from.y) * 0.5f}, 1.0f,
                  theme.motion.WithAlpha(0.25f));
        _ui.Panel(*inset, true);
        const Rect inside = inset->Inflated(-spacing);
        _ui.LabelLine({inside.left, inside.top, inside.right, inside.top + target},
                      L"Signal link detail · " + selectedTransmission->recipient, _ui.Body(), theme.text);
        const Point left{inside.left + target * 0.5f, inside.Center().y};
        const Point right{inside.right - target * 0.5f, left.y};
        BrokenLine(_ui.Draw(), left, right, *inset, theme.motion.WithAlpha(0.30f), _ui.Pixels(1.2));
        DrawShape(_ui.Draw(), MarkShape::Seat, left, markRadius, theme.accent);
        DrawShape(_ui.Draw(), MarkShape::Ring, right, markRadius, theme.mutedText);
        Envelope(_ui.Draw(), {left.x + (right.x - left.x) * static_cast<float>(selectedTransmission->progress), left.y}, markRadius,
                 theme.motion.WithAlpha(0.30f));
        const std::wstring status = selectedTransmission->phase == TransmissionPhase::InTransit
                                      ? L"Arrives " + ClockText(selectedTransmission->arrival, _feed.now, _feed.startSinceMonday)
                                      : L"Awaiting confirmation";
        _ui.LabelLine({inside.left, inside.bottom - target, inside.right, inside.bottom}, status, _ui.Body(), theme.text);
      }
    }
  }

  double fastest = 0.0;
  if (m_showCommands && _feed.delayScaleHundredths > 0 &&
      std::ranges::any_of(transmissions, [](const MapTransmission& _value) { return _value.phase == TransmissionPhase::InTransit; }))
  {
    fastest = CommonLogic::SPEED_OF_LIGHT_METERS_PER_SECOND * 100.0 / static_cast<double>(_feed.delayScaleHundredths);
  }
  for (std::size_t index = 0; index < system.GroupCount(); ++index)
  {
    fastest = std::max(fastest, system.FastestSpeedMetersPerSecond(CommonLogic::GroupId{static_cast<std::uint16_t>(index)}));
  }
  for (const auto& [track, assessment] : tracks)
  {
    const CommonLogic::TrackReport& report = track->Current().report;
    const TrackLook look = LookOf(assessment.state);
    const double age = std::max(0.0, (_feed.now - report.lightLeft).InSeconds());
    fastest = std::max(fastest, TrackSpeedMetersPerSecond(report, assessment, _feed.now));
    const float share = paint.Share(assessment.positionMeters);
    const Color drawn = IsTrader(view, track->contact) ? TRADER_COLOR : CONTACT_COLOR;
    const auto contact = [&](float _alpha) { return drawn.WithAlpha(_alpha * share); };
    if (look.course)
    {
      if (assessment.stopMeters.has_value() && assessment.stopTime.has_value() && *assessment.stopTime > _feed.now)
      {
        const bool selectedCourse = !m_selectedOrder.has_value() && m_selected.has_value() && m_selected->kind == MapMarkKind::Track &&
                                    m_selected->index == track->contact.index;
        paint.Line(assessment.positionMeters, *assessment.stopMeters, selectedCourse ? 2.5f : 1.5f, contact(selectedCourse ? 1.0f : 0.65f));
        routeTarget(assessment.positionMeters, *assessment.stopMeters, std::nullopt, std::nullopt, track->contact);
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
    if (item.clustered)
    {
      continue;
    }
    Point at = item.mark.kind == MapMarkKind::Body ? item.mark.center : item.anchor;
    if (item.groupRepresentative && std::hypot(at.x - item.anchor.x, at.y - item.anchor.y) > 1.0f)
    {
      const float dx = item.anchor.x - at.x;
      const float dy = item.anchor.y - at.y;
      const float length = std::hypot(dx, dy);
      draw.Line(item.anchor, {at.x + dx / length * item.radiusPixels, at.y + dy / length * item.radiusPixels}, 1.0f,
                theme.accent.WithAlpha(0.35f));
      draw.StrokeCircle(item.anchor, _ui.Pixels(0.6), 1.2f, theme.accent);
    }
    if (item.mark.kind != MapMarkKind::Body && paint.Shows(at))
    {
      const auto clear = [&](Point _candidate)
      {
        if (!map.Inflated(-target * 0.5f).Contains(_candidate))
        {
          return false;
        }
        if (std::ranges::any_of(edgeLabels, [&](const Rect& _label) { return _label.Inflated(target * 0.5f).Contains(_candidate); }))
        {
          return false;
        }
        if (std::ranges::any_of(signalLabels, [&](const Rect& _label) { return _label.Inflated(target * 0.5f).Contains(_candidate); }))
        {
          return false;
        }
        for (const auto& body : items)
        {
          if (body.mark.kind != MapMarkKind::Body || body.clustered)
          {
            continue;
          }
          const Point center = body.mark.center;
          if (std::hypot(_candidate.x - center.x, _candidate.y - center.y) < body.radiusPixels + target * 0.6f)
          {
            return false;
          }
        }
        return std::ranges::none_of(marks,
                                    [&](const MapMark& _other) {
                                      return _other.kind != MapMarkKind::Body &&
                                             std::hypot(_candidate.x - _other.center.x, _candidate.y - _other.center.y) < target;
                                    });
      };
      if (!clear(at))
      {
        bool placed = false;
        for (int ring = 1; ring <= 7 && !placed; ++ring)
        {
          for (int step = 0; step < 12; ++step)
          {
            const float angle = static_cast<float>(step) * 0.5235988f;
            const float distance = target * static_cast<float>(ring);
            const Point candidate{at.x + std::cos(angle) * distance, at.y + std::sin(angle) * distance};
            if (clear(candidate))
            {
              at = candidate;
              placed = true;
              break;
            }
          }
        }
      }
      if (std::hypot(at.x - item.anchor.x, at.y - item.anchor.y) > 1.0f)
      {
        draw.Line(item.anchor, at, 1.0f, item.color.WithAlpha(0.35f));
        draw.StrokeCircle(item.anchor, _ui.Pixels(0.5), 1.0f, item.color.WithAlpha(0.6f));
      }
    }
    item.mark.center = at;
    if (!paint.Shows(at))
    {
      continue;
    }
    marks.push_back(item.mark);
    // The kit's mark takes the touch and draws the focus; the shape over it says what it is.
    if (_ui.Mark(IdOf(item.mark), at, HitRadiusPixels(item.radiusPixels, target), Color{0.0f, 0.0f, 0.0f, 0.0f}))
    {
      activated = item.mark;
    }
    const Color color = item.color.WithAlpha(item.color.alpha * item.share * item.fade);
    if (item.mark.kind == MapMarkKind::Body)
    {
      // A body is a sphere lit from the star, at the middle of the system (D59, D189). Its terminator
      // faces the star on the screen: a mark moved off its place to keep clear of another keeps the
      // world's light, turned to point from where it is drawn to where the star is.
      const CommonLogic::Vec2 toArden = CommonLogic::Vec2{} - item.worldMeters;
      NeuronClient::ViewVector light = camera.ToView(toArden.x, toArden.y, 0.0);
      const double across = std::hypot(light.right, light.up);
      const double bearing = std::hypot(static_cast<double>(star.x - at.x), static_cast<double>(star.y - at.y));
      if (across > 0.0 && bearing > 0.5)
      {
        light.right = static_cast<double>(star.x - at.x) / bearing * across;
        light.up = static_cast<double>(at.y - star.y) / bearing * across;
      }
      const auto material =
        item.mark.index >= 6 ? NeuronClient::PlanetMaterial::Ice : static_cast<NeuronClient::PlanetMaterial>(item.mark.index % 3u);
      Color air = material == NeuronClient::PlanetMaterial::Rock ? Color{0.65f, 0.35f, 0.19f, 0.16f} : Color{0.24f, 0.56f, 0.91f, 0.30f};
      // A group drawn as one world is drawn as its primary when that is a gas giant, as Hollin is (D196);
      // otherwise as its first body.
      SurfaceLook look = SurfaceFor(item.caption.name);
      if (item.groupRepresentative && item.mark.index < system.BodyCount())
      {
        const CommonLogic::BodyId body{static_cast<std::uint16_t>(item.mark.index)};
        const SurfaceLook primary = SurfaceFor(Widen(system.GroupAt(system.BodyAt(body).group).name));
        if (primary.palette == NeuronClient::SurfacePalette::GasGiant)
        {
          look = primary;
        }
      }
      if (confined)
      {
        // A halo only where there is air to make one (D194): a faint ochre round Rust, a fainter blue
        // round Ice, cream round a gas giant (D196), and none round an ice shell or bare rock.
        using NeuronClient::SurfacePalette;
        air = look.palette == SurfacePalette::Rust       ? Color{0.65f, 0.35f, 0.19f, 0.12f}
              : look.palette == SurfacePalette::Ice      ? Color{0.45f, 0.65f, 0.85f, 0.08f}
              : look.palette == SurfacePalette::GasGiant ? Color{0.85f, 0.76f, 0.60f, 0.10f}
                                                         : Color{0.0f, 0.0f, 0.0f, 0.0f};
      }
      if (item.radiusPixels > bodyRadius * 2.0f && item.fade >= 1.0f && air.alpha > 0.0f)
      {
        draw.FillGlow(at, item.radiusPixels * PLANET_ATMOSPHERE_SCALE, air);
        draw.StrokeCircle(at, item.radiusPixels + 1.0f, 1.8f, air);
      }
      const float lit = item.share * item.fade;
      if (confined)
      {
        // The system screen's bodies have their procedural surfaces, as the outpost draws them (D181).
        draw.FillSurface(at, item.radiusPixels, look.palette, look.seed, Color{lit, lit, lit, item.fade < 1.0f ? 0.75f : 1.0f},
                         static_cast<float>(light.right), static_cast<float>(light.up), static_cast<float>(light.toward));
      }
      else
      {
        draw.FillPlanet(at, item.radiusPixels, material, Color{lit, lit, lit, item.fade < 1.0f ? 0.75f : 1.0f},
                        static_cast<float>(light.right), static_cast<float>(light.up), static_cast<float>(light.toward));
      }
    }
    else
    {
      paint.Shadow(item.worldMeters, item.radiusPixels, color);
      const auto journey =
        std::ranges::find_if(journeys, [&](const MapJourney& _value)
                             { return item.mark.kind == MapMarkKind::OwnForce && _value.force.index == item.mark.index; });
      if (journey != journeys.end())
      {
        CourseArrow(draw, at, paint.ToScreen(journey->ends.toMeters), item.radiusPixels * 1.3f, color, true);
        if (!journey->estimated)
        {
          draw.FillCircle(at, item.radiusPixels * 0.4f, color);
        }
      }
      else
      {
        DrawShape(draw, item.shape, at, item.radiusPixels, color);
      }
    }
    if (m_selected.has_value() && SameThing(*m_selected, item.mark))
    {
      m_selected = item.mark; // where it is drawn now
      if (confined)
      {
        // In the system screen's form the chosen body is framed by four corners (D178).
        const float half = item.radiusPixels + _ui.Pixels(2.0);
        const float arm = half * 0.35f;
        const Color corner = theme.needs;
        for (const float sx : {-1.0f, 1.0f})
        {
          for (const float sy : {-1.0f, 1.0f})
          {
            const Point tip{at.x + sx * half, at.y + sy * half};
            draw.Line(tip, {tip.x - sx * arm, tip.y}, 1.5f, corner);
            draw.Line(tip, {tip.x, tip.y - sy * arm}, 1.5f, corner);
          }
        }
      }
      else
      {
        // The chosen mark has a ring (Interface.md 8.1).
        draw.StrokeCircle(at, item.radiusPixels + _ui.Pixels(1.0), 1.5f, theme.accent);
      }
    }
  }

  _ui.Draw().Append(commandGlyphs);

  // A touch is matched against the marks of the frame it was made on, as the kit's own targets are.
  std::optional<MapMark> chosenHere = pointedAt;
  if (tap.has_value() && !commandActivated)
  {
    const std::vector<std::size_t> under = MarksUnder(m_marks, *tap, target);
    if (under.size() > 1)
    {
      m_choices.clear();
      for (const std::size_t index : under)
      {
        m_choices.push_back(m_marks[index]);
      }
      m_chooserAnchor = *tap;
      _ui.OpenPopover(CHOOSER_POPOVER);
    }
    else if (under.size() == 1)
    {
      chosenHere = m_marks[under.front()];
    }
    else if (activated.has_value())
    {
      chosenHere = activated;
    }
    else
    {
      m_selected.reset();
      m_selectedOrder.reset();
    }
  }
  else if (activated.has_value() && !overlay && !commandActivated)
  {
    chosenHere = activated; // Enter on a mark the keys gave the focus to
  }
  m_marks = std::move(marks);

  // ── Labels: the chosen first, then contacts, then your forces and you, then bodies (8.3) ────────
  m_placedLabels.clear();
  m_markVisuals.clear();
  {
    std::vector<const Item*> ordered;
    for (const Item& item : items)
    {
      if (!item.clustered && paint.Shows(item.mark.center))
      {
        ordered.push_back(&item);
        m_markVisuals.push_back(
          Rect{item.mark.center.x, item.mark.center.y, item.mark.center.x, item.mark.center.y}.Inflated(labelRadius(item)));
      }
    }
    if (paint.Shows(star))
    {
      m_markVisuals.push_back(Rect{star.x, star.y, star.x, star.y}.Inflated(starRadius));
    }
    for (const auto& [center, radius] : primaries)
    {
      m_markVisuals.push_back(Rect{center.x, center.y, center.x, center.y}.Inflated(radius));
    }
    const auto chosenFirst = [&](const Item* _item) { return m_selected.has_value() && SameThing(*m_selected, _item->mark) ? 0 : 1; };
    std::ranges::stable_sort(ordered, [&](const Item* _a, const Item* _b)
                             { return std::pair{chosenFirst(_a), _a->priority} < std::pair{chosenFirst(_b), _b->priority}; });

    std::vector<std::optional<Point>> bodyPoints(system.BodyCount());
    std::vector<MapLabel> labels;
    std::vector<std::wstring> texts;
    std::vector<std::wstring> lines; // the boxed label's second line, in the system screen's form
    std::vector<bool> you;           // the "You" badge of D169 goes on this label
    std::vector<bool> bold;
    // Docked, the seat is a badge on its base's label rather than a mark of its own (D169); on its
    // group's, when the group is drawn as one.
    const std::optional<CommonLogic::BodyId> dockedAt =
      confined && !_feed.location.flight.has_value() ? std::optional<CommonLogic::BodyId>{_feed.location.body} : std::nullopt;
    const auto carriesYou = [&](const Item* _item)
    {
      if (!dockedAt.has_value() || _item->mark.kind != MapMarkKind::Body || dockedAt->index >= system.BodyCount())
      {
        return false;
      }
      const CommonLogic::BodyId body{static_cast<std::uint16_t>(_item->mark.index)};
      return body == *dockedAt || (_item->groupRepresentative && system.BodyAt(body).group == system.BodyAt(*dockedAt).group);
    };
    for (const Item* item : ordered)
    {
      const bool chosen = chosenFirst(item) == 0;
      if (item->mark.kind == MapMarkKind::Body && !chosen && item->radiusPixels <= bodyRadius * 2.0f && !confined)
      {
        bodyPoints[item->mark.index] = item->mark.center;
        continue;
      }
      MapLabel label;
      const float radius = labelRadius(*item);
      label.leftPixels = item->mark.center.x - radius;
      label.rightPixels = item->mark.center.x + radius;
      label.centerYPixels = item->mark.center.y;
      label.halfHeightPixels = radius;
      labels.push_back(std::move(label));
      std::wstring text = item->label.empty() ? item->caption.name : item->label;
      std::wstring line = item->line;
      if (confined && item->groupRepresentative)
      {
        // A group drawn as one world: its name, and whether it is the home group, live.
        const CommonLogic::GroupId group = system.BodyAt(CommonLogic::BodyId{static_cast<std::uint16_t>(item->mark.index)}).group;
        text = Widen(system.GroupAt(group).name);
        line = group == m_home ? (dockedAt.has_value() ? L"Home group · live" : L"Home group") : item->line;
      }
      else if (confined && item->mark.kind == MapMarkKind::Track)
      {
        line = item->caption.age;
      }
      texts.push_back(std::move(text));
      lines.push_back(confined ? std::move(line) : std::wstring{});
      you.push_back(carriesYou(item));
      bold.push_back(chosen || confined);
    }
    if (map.Contains(star))
    {
      labels.push_back({"", star.x - starRadius, star.x + starRadius, star.y, {}, starRadius});
      const bool valen = _feed.brief != nullptr && CommonLogic::IsValen(_feed.brief->system);
      texts.push_back(valen ? L"Valen" : L"Arden");
      lines.push_back(confined ? L"System primary" : L"");
      you.push_back(false);
      bold.push_back(confined);
    }
    for (MapLabel& label : LabelBodies(system, bodyPoints, bodyRadius, target))
    {
      texts.push_back(Widen(label.text));
      labels.push_back(std::move(label));
      lines.emplace_back();
      you.push_back(false);
      bold.push_back(false);
    }
    if (confined)
    {
      // The system screen's labels are names in capitals (D178).
      for (std::wstring& text : texts)
      {
        std::ranges::transform(text, text.begin(), [](wchar_t _c) { return static_cast<wchar_t>(std::towupper(_c)); });
      }
    }
    NeuronClient::TextStyle labelStyle = _ui.Body();
    labelStyle.singleLine = true;
    NeuronClient::TextStyle boldStyle = labelStyle;
    boldStyle.weight = NeuronClient::FontWeight::Bold;
    NeuronClient::TextStyle lineStyle = labelStyle;
    lineStyle.emPixels = labelStyle.emPixels * 0.78f;
    const float boxPadding = confined ? _ui.Pixels(1.2) : 0.0f;
    const NeuronClient::Size badge = _ui.Measure(L"YOU", lineStyle, map.Width());
    const float badgeWidth = badge.width + boxPadding * 2.0f;
    std::vector<NeuronClient::Size> sizes;
    sizes.reserve(texts.size());
    for (std::size_t index = 0; index < texts.size(); ++index)
    {
      NeuronClient::Size measured = _ui.Measure(texts[index], bold[index] ? boldStyle : labelStyle, map.Width());
      if (you[index])
      {
        measured.width += boxPadding + badgeWidth;
      }
      if (!lines[index].empty())
      {
        const NeuronClient::Size second = _ui.Measure(lines[index], lineStyle, map.Width());
        measured.width = std::max(measured.width, second.width);
        measured.height += second.height;
      }
      // A pixel to spare, so that the layout does not wrap a line measured to fit exactly; a boxed
      // label has its padding and the bar at its left.
      sizes.push_back({std::ceil(measured.width) + 1.0f + boxPadding * 3.0f, measured.height + boxPadding * 2.0f});
    }
    // The controls are things a label must not cover either.
    std::vector<Rect> obstacles = m_markVisuals;
    obstacles.insert(obstacles.end(), signalVisuals.begin(), signalVisuals.end());
    obstacles.push_back(controlColumn);
    obstacles.insert(obstacles.end(), m_covered.begin(), m_covered.end());
    for (const auto& edge : edgeLabels)
    {
      obstacles.push_back(edge);
    }
    obstacles.insert(obstacles.end(), edgeLeaders.begin(), edgeLeaders.end());
    if (inset.has_value())
    {
      obstacles.push_back(*inset);
    }
    // A label with no room is not drawn, and its mark keeps its target, so a tap still names it
    // (Interface.md 8.3): on the map that is a choice, not a defect. On the system map a label may
    // step above or below past a neighbour's mark before it is left off (D191).
    const NeuronClient::LabelPlacement placed = NeuronClient::PlaceLabels(obstacles, labels, sizes, markRadius, map, confined);
    for (std::size_t index = 0; index < labels.size(); ++index)
    {
      const std::optional<Rect>& rect = placed.rects[index];
      if (rect.has_value())
      {
        const Point attachment{(labels[index].leftPixels + labels[index].rightPixels) * 0.5f, labels[index].centerYPixels};
        const Point end{std::clamp(attachment.x, rect->left, rect->right), std::clamp(attachment.y, rect->top, rect->bottom)};
        if (std::hypot(end.x - attachment.x, end.y - attachment.y) > _ui.Pixels(3.0))
        {
          const float dx = end.x - attachment.x;
          const float dy = end.y - attachment.y;
          const float length = std::hypot(dx, dy);
          const float radius = std::min(labels[index].halfHeightPixels, length);
          draw.Line({attachment.x + dx / length * radius, attachment.y + dy / length * radius}, end, 1.0f, theme.accent.WithAlpha(0.25f));
        }
        if (confined)
        {
          // A box with a bar at its left, the name, and its line beneath (D178). Over the star's corona
          // the box is all but opaque, so that the corona under it cannot wash its text out (D189).
          const Point nearest{std::clamp(star.x, rect->left, rect->right), std::clamp(star.y, rect->top, rect->bottom)};
          const bool overCorona = result.starShown && std::hypot(nearest.x - star.x, nearest.y - star.y) < coronaReach;
          draw.FillRect(*rect, theme.background.WithAlpha(overCorona ? CORONA_PLATE_ALPHA : 0.82f));
          draw.FillRect({rect->left, rect->top, rect->left + 2.0f, rect->bottom}, you[index] ? theme.accent : theme.needs.WithAlpha(0.8f));
          const float left = rect->left + boxPadding * 2.0f;
          const float nameHeight = _ui.Measure(texts[index], boldStyle, map.Width()).height;
          const float nameWidth = _ui.Measure(texts[index], boldStyle, map.Width()).width;
          draw.Text(texts[index], boldStyle, {left, rect->top + boxPadding, rect->right, rect->top + boxPadding + nameHeight}, theme.text);
          if (you[index])
          {
            const Rect pill{left + nameWidth + boxPadding, rect->top + boxPadding + (nameHeight - badge.height) * 0.5f,
                            left + nameWidth + boxPadding + badgeWidth, rect->top + boxPadding + (nameHeight + badge.height) * 0.5f};
            draw.FillRect(pill, theme.accent, pill.Height() * 0.5f);
            draw.Text(L"YOU", lineStyle, {pill.left + boxPadding, pill.top, pill.right, pill.bottom}, theme.accentText);
          }
          if (!lines[index].empty())
          {
            draw.Text(lines[index], lineStyle, {left, rect->top + boxPadding + nameHeight, rect->right, rect->bottom}, theme.mutedText);
          }
        }
        else
        {
          draw.Text(texts[index], bold[index] ? boldStyle : labelStyle, *rect, labels[index].bodies.empty() ? theme.text : theme.mutedText);
        }
        m_placedLabels.push_back(*rect);
      }
    }
  }

  m_placedLabels.insert(m_placedLabels.end(), edgeLabels.begin(), edgeLabels.end());
  m_placedLabels.insert(m_placedLabels.end(), signalLabels.begin(), signalLabels.end());

  // ── The scale, and the caption line ─────────────────────────────────────────────────────────────
  m_gridLabel = grid.label;
  const NeuronClient::TextStyle body = _ui.Body();
  NeuronClient::TextStyle strong = body;
  strong.singleLine = true;
  strong.weight = NeuronClient::FontWeight::Bold;
  if (confined)
  {
    // The system screen draws its own scale line, legend button and card (D178); the map draws the
    // legend it asks for.
    if (std::exchange(m_openLegend, false))
    {
      _ui.OpenPopover(LEGEND_POPOVER);
    }
    ShowLegend(_ui, m_legendAnchor, map, !camera.LooksStraightDown());
  }
  else
  {
    _ui.Panel(scaleRow);
    ShowScale(_ui, {scaleRow.left, scaleRow.top, scaleRow.right, scaleRow.bottom - target * 0.55f}, camera, m_camera.WidthMeters(), grid);

    _ui.LabelLine({scaleRow.left + spacing, scaleRow.bottom - target * 0.65f, scaleRow.right, scaleRow.bottom},
                  L"Symbols enhanced · leaders show positions", _ui.Body(), theme.mutedText);
    _ui.Panel(captionRow);
    // "Details" and "Legend" are quiet buttons at the line's right end.
    const float buttonWidth = std::max(target * 2.0f, _ui.Measure(L"Details", body, captionRow.Width()).width + spacing * 2.0f);
    const float lineTop = captionRow.top + spacing * 0.5f;
    const float buttonTop = captionTwoRows ? lineTop + target : lineTop;
    const Rect legendButton = {captionRow.right - buttonWidth, buttonTop, captionRow.right, buttonTop + target};
    const Rect detailsButton = {legendButton.left - spacing - buttonWidth, legendButton.top, legendButton.left - spacing,
                                legendButton.bottom};
    const Item* selected = m_selected.has_value() ? find(*m_selected) : nullptr;
    const float textLeft = captionRow.left + spacing;
    const float textRight =
      captionTwoRows ? captionRow.right - spacing : (selected != nullptr ? detailsButton.left : legendButton.left) - spacing;
    const float textTop = lineTop + (target - _ui.Measure(L"Ag", body, captionRow.Width()).height) * 0.5f;
    const float textBottom = lineTop + target;
    if (selected != nullptr)
    {
      const MapCaption& caption = selected->caption;
      // One line, never wrapped (Interface.md 8.4): the name first, then the age chip, then as much
      // of the summary as fits between them, cut with "…"; Details holds the whole of it. Each piece is
      // laid out at the width it measures, fitted two pixels short for the rounding, so the chip follows
      // what is drawn and nothing reaches the buttons. On a phone the chip is on the row beneath.
      const auto widthOf = [&](const std::wstring& _text, const NeuronClient::TextStyle& _style)
      { return _text.empty() ? 0.0f : std::ceil(_ui.Measure(_text, _style, textRight - textLeft).width) + 1.0f; };
      const NeuronClient::Size chip = caption.age.empty() ? NeuronClient::Size{} : _ui.TimeChipSize(caption.age);
      const bool chipFits = !caption.age.empty() && (captionTwoRows ? chip.width <= detailsButton.left - spacing - textLeft
                                                                    : chip.width + spacing <= textRight - textLeft);
      const float chipRight = chipFits && !captionTwoRows ? textRight - chip.width - spacing : textRight;
      const std::wstring name = _ui.FitLine(caption.name, strong, std::max(0.0f, chipRight - textLeft - 2.0f));
      float x = textLeft + widthOf(name, strong);
      _ui.Draw().Text(name, strong, {textLeft, textTop, x, textBottom}, theme.text);
      const std::wstring summary = _ui.FitLine(L" · " + caption.summary, body, std::max(0.0f, chipRight - x - 2.0f));
      if (!summary.empty())
      {
        const float summaryLeft = x;
        x += widthOf(summary, body);
        _ui.Draw().Text(summary, body, {summaryLeft, textTop, x, textBottom}, theme.text);
      }
      if (chipFits)
      {
        const float chipLeft = captionTwoRows ? textLeft : x + spacing;
        const Rect chipRect = {chipLeft, legendButton.top + (target - chip.height) * 0.5f, chipLeft + chip.width,
                               legendButton.top + (target + chip.height) * 0.5f};
        if (_ui.TimeChip(NeuronClient::MakeId("map-age"), chipRect, caption.age))
        {
          _ui.OpenPopover(DETAILS_POPOVER);
        }
      }
      if (_ui.Button(NeuronClient::MakeId("map-details-button"), detailsButton, L"Details", NeuronClient::Emphasis::Quiet))
      {
        _ui.OpenPopover(DETAILS_POPOVER);
      }
      const float width = std::min(map.Width() - 2.0f * spacing, _ui.Pixels(POPOVER_WIDTH_MILLIMETERS));
      const float detailsHeight = _ui.Measure(caption.name, strong, width).height + spacing * 0.5f +
                                  _ui.Measure(caption.details, body, width).height + (caption.hasCard ? spacing + target : 0.0f);
      bool openCard = false;
      _ui.Popover(
        DETAILS_POPOVER, detailsButton, {width, detailsHeight},
        [&](NeuronClient::Ui& _inner, const Rect& _content)
        {
          float top = _content.top;
          top += _inner.Label(_content, caption.name, strong, _inner.Colors().text) + spacing * 0.5f;
          top += _inner.Label({_content.left, top, _content.right, _content.bottom}, caption.details, body, _inner.Colors().text) + spacing;
          if (caption.hasCard)
          {
            const float cardWidth =
              std::min(_content.Width(), _inner.Measure(L"Open its card", body, _content.Width()).width + spacing * 3.0f);
            openCard = _inner.Button(NeuronClient::MakeId("map-open-card"), {_content.left, top, _content.left + cardWidth, top + target},
                                     L"Open its card", NeuronClient::Emphasis::Secondary);
          }
        });
      if (openCard && selected->mark.kind == MapMarkKind::Track)
      {
        result.openCard = CommonLogic::ForceId{static_cast<std::uint16_t>(selected->mark.index)};
        _ui.ClosePopover();
      }
    }
    else
    {
      // Nothing chosen: the time and the framing the view is on (Interface.md 8.5).
      std::wstring line = DayClockText(_feed.now, _feed.startSinceMonday) + L" · " +
                          (m_framing.has_value()      ? std::wstring(FRAMING_NAMES[static_cast<std::size_t>(*m_framing)])
                           : m_localGroup.has_value() ? L"Local · " + Widen(system.GroupAt(*m_localGroup).name)
                                                      : std::wstring(L"Free zoom"));
      if (m_camera.Followed().has_value())
      {
        line += L" · moving with " + Widen(system.GroupAt(*m_camera.Followed()).name);
      }
      _ui.Draw().Text(_ui.FitLine(line, body, std::max(0.0f, textRight - textLeft - 2.0f)), body,
                      {textLeft, textTop, textRight, textBottom}, theme.mutedText);
    }
    if (_ui.Button(NeuronClient::MakeId("map-legend-button"), legendButton, L"Legend", NeuronClient::Emphasis::Quiet))
    {
      _ui.OpenPopover(LEGEND_POPOVER);
    }
    ShowLegend(_ui, legendButton, map, !camera.LooksStraightDown());
  }

  // ── The chooser, where two marks or more were under one touch ───────────────────────────────────
  if (!m_choices.empty())
  {
    const float width = std::min(map.Width() - 2.0f * spacing, _ui.Pixels(POPOVER_WIDTH_MILLIMETERS));
    const float rowStep = target + spacing * 0.5f;
    const float height = _ui.Measure(L"Which one?", strong, width).height + spacing * 0.5f + rowStep * static_cast<float>(m_choices.size());
    std::optional<MapMark> picked;
    const Rect anchor = Rect{m_chooserAnchor.x, m_chooserAnchor.y, m_chooserAnchor.x, m_chooserAnchor.y}.Inflated(target * 0.5f);
    const bool open = _ui.Popover(
      CHOOSER_POPOVER, anchor, {width, height},
      [&](NeuronClient::Ui& _inner, const Rect& _content)
      {
        float top = _content.top;
        top += _inner.Label(_content, L"Which one?", strong, _inner.Colors().text) + spacing * 0.5f;
        for (std::size_t index = 0; index < m_choices.size(); ++index)
        {
          const Item* item = find(m_choices[index]);
          const std::wstring label = item == nullptr ? std::wstring(L"(gone)") : item->label.empty() ? item->caption.name : item->label;
          if (_inner.Button(NeuronClient::ChildId(NeuronClient::MakeId("map-choice"), index),
                            {_content.left, top, _content.right, top + target}, label, NeuronClient::Emphasis::Quiet) &&
              item != nullptr)
          {
            picked = m_choices[index];
          }
          top += rowStep;
        }
      });
    if (picked.has_value())
    {
      chosenHere = picked;
      _ui.ClosePopover();
    }
    if (!open || picked.has_value())
    {
      m_choices.clear();
    }
  }
  else if (_ui.EscapePressed() && !overlay)
  {
    m_selected.reset();
  }

  if (!m_commandChoices.empty())
  {
    const Rect anchor = Rect{m_chooserAnchor.x, m_chooserAnchor.y, m_chooserAnchor.x, m_chooserAnchor.y}.Inflated(target * 0.5f);
    std::optional<std::uint64_t> picked;
    const bool open =
      _ui.Popover(COMMAND_CHOOSER, anchor, {std::min(_ui.Pixels(85), map.Width() - spacing * 2), std::min(_ui.Pixels(100), map.Height())},
                  [&](NeuronClient::Ui& _inner, const Rect& _content)
                  {
                    Rect list = _content;
                    list.top += _inner.Label(list, L"Overlapping signals", _inner.Heading(), theme.text) + spacing;
                    std::vector<std::wstring> rows;
                    std::vector<std::uint64_t> ids;
                    for (const auto id : m_commandChoices)
                    {
                      const auto found = std::ranges::find(transmissions, id, &MapTransmission::order);
                      if (found != transmissions.end())
                      {
                        rows.push_back(found->title + L" → " + found->recipient);
                        ids.push_back(id);
                      }
                    }
                    const auto choice = _inner.PagedList(NeuronClient::MakeId("map-command-choices"), list, rows, m_commandChoiceList);
                    if (choice.has_value() && *choice < ids.size())
                    {
                      picked = ids[*choice];
                    }
                  });
    if (picked.has_value())
    {
      m_selectedOrder = picked;
      m_selected.reset();
      _ui.ClosePopover();
    }
    if (!open || picked.has_value())
    {
      m_commandChoices.clear();
    }
  }

  if (chosenHere.has_value())
  {
    m_selectedOrder.reset();
    m_selected = chosenHere;
    result.chosen = SubjectOf(*chosenHere);
    if (const Item* item = find(*chosenHere); item != nullptr && item->groupRepresentative)
    {
      const auto group = system.BodyAt(CommonLogic::BodyId{static_cast<std::uint16_t>(item->mark.index)}).group;
      Choose(MapSubject::OfGroup(group));
      result.chosen = MapSubject::OfGroup(group);
    }
  }
  const auto showInspector = [&](NeuronClient::Ui& _inner, const Rect& _panel)
  {
    _inner.Panel(_panel);
    Rect content = _panel.Inflated(-spacing);
    const auto order =
      m_selectedOrder.has_value() ? std::ranges::find(transmissions, *m_selectedOrder, &MapTransmission::order) : transmissions.end();
    const Item* subject = m_selected.has_value() ? find(*m_selected) : nullptr;
    if (order != transmissions.end() || subject != nullptr)
    {
      const float width = _inner.Pixels(25);
      if (_inner.Button(NeuronClient::MakeId("map-inspector-overview"),
                        {content.right - width, content.top, content.right, content.top + target}, L"Overview",
                        NeuronClient::Emphasis::Quiet))
      {
        m_selectedOrder.reset();
        m_selected.reset();
      }
    }
    if (order != transmissions.end())
    {
      _inner.LabelLine({content.left, content.top, content.right - _inner.Pixels(26), content.top + target}, L"Command", _inner.Heading(),
                       theme.text);
      content.top += target + spacing;
      content.top += _inner.Label(content, order->title + L" → " + order->recipient, strong, theme.text) + spacing * 0.5f;
      std::wstring detail = L"Sent " + ClockText(order->sent, _feed.now, _feed.startSinceMonday);
      if (order->phase == TransmissionPhase::InTransit)
      {
        detail += L"\nArrives " + ClockText(order->arrival, _feed.now, _feed.startSinceMonday) + L" · " +
                  DurationText(order->arrival - _feed.now) + L" remaining";
      }
      else
      {
        detail += L"\nArrival expected · awaiting confirmation";
      }
      detail += L"\nExpected confirmation " + ClockText(order->confirmation, _feed.now, _feed.startSinceMonday);
      if (order->estimated)
      {
        detail += L"\nRecipient position estimated";
      }
      content.top += _inner.Label(content, detail, body, theme.mutedText) + spacing;
      if (order->path.has_value() &&
          _inner.Button(NeuronClient::MakeId("map-fit-selected"), {content.left, content.top, content.right, content.top + target},
                        L"Fit selected route", NeuronClient::Emphasis::Secondary))
      {
        const std::array<CommonLogic::Vec2, 2> points = {order->path->sentFromMeters, order->path->landsAtMeters};
        m_camera.Frame(FramePoints(points, aspect(), 1.65), system, seconds);
        m_localGroup.reset();
        m_framing.reset();
      }
      content.top += target + spacing;
    }
    else if (subject != nullptr)
    {
      _inner.LabelLine({content.left, content.top, content.right - _inner.Pixels(26), content.top + target}, L"Object", _inner.Heading(),
                       theme.text);
      content.top += target + spacing;
      content.top += _inner.Label(content, subject->caption.name, strong, theme.text) + spacing * 0.5f;
      content.top += _inner.Label(content, subject->caption.summary, body, theme.mutedText) + spacing * 0.5f;
      if (!subject->caption.age.empty())
      {
        content.top += _inner.Label(content, L"Report " + subject->caption.age, body, theme.mutedText) + spacing;
      }
      const auto journey =
        std::ranges::find_if(journeys, [&](const MapJourney& _value)
                             { return subject->mark.kind == MapMarkKind::OwnForce && _value.force.index == subject->mark.index; });
      if (journey != journeys.end())
      {
        content.top += _inner.Label(content,
                                    L"To " + journey->destination + L"\nArrives " +
                                      ClockText(journey->flight.arrival, _feed.now, _feed.startSinceMonday) + L" · " +
                                      DurationText(journey->flight.arrival - _feed.now) + L" remaining" +
                                      (journey->estimated ? L"\nEstimated position" : L"\nReported position"),
                                    body, theme.motion) +
                       spacing;
      }
      const auto buttons =
        NeuronClient::Columns({content.left, content.top, content.right, content.top + target}, subject->caption.hasCard ? 2 : 1, spacing);
      if (_inner.Button(NeuronClient::MakeId("map-inspector-details"), buttons[0], L"Details", NeuronClient::Emphasis::Quiet))
      {
        _inner.OpenPopover(DETAILS_POPOVER);
      }
      if (subject->caption.hasCard &&
          _inner.Button(NeuronClient::MakeId("map-inspector-open"), buttons[1], L"Open decision", NeuronClient::Emphasis::Secondary))
      {
        result.openCard = CommonLogic::ForceId{static_cast<std::uint16_t>(subject->mark.index)};
        _inner.ClosePopover();
        m_transitOpen = false;
      }
      content.top += target + spacing;
    }
    else
    {
      content.top += _inner.Label(content, L"System overview", _inner.Heading(), theme.text) + spacing;
      content.top += _inner.Label(content, L"Select a world, ship, signal or route to inspect it.", body, theme.mutedText) + spacing;
    }
    // The full transit registry remains available below the selection, on every screen size.
    if (content.bottom - content.top >= target * 3.0f)
    {
      ShowTransit(_inner, content, _feed, transmissions, journeys);
    }
  };
  if (inspector)
  {
    showInspector(_ui, {chart.right + spacing, _area.top, _area.right, _area.bottom});
  }
  else if (m_transitOpen)
  {
    const float width = std::min(_ui.Pixels(85.0), _ui.Bounds().Width() - spacing * 4.0f);
    const bool open = _ui.Popover(NeuronClient::MakeId("map-transit"), transitButton,
                                  {width, std::min(_ui.Pixels(145.0), _ui.Bounds().Height() - target * 4.0f)}, showInspector);
    if (!open)
    {
      m_transitOpen = false;
    }
  }
  result.redrawAfterSimSeconds = MapRedrawSeconds(fastest, camera.PixelsPerUnit());
  return result;
}

void MapScreen::ShowTransit(NeuronClient::Ui& _ui, const Rect& _area, const SeatFeed& _feed,
                            std::span<const MapTransmission> _transmissions, std::span<const MapJourney> _journeys)
{
  const float spacing = _ui.SpacingPixels();
  _ui.Panel(_area);
  Rect content = _area.Inflated(-spacing);
  content.top += _ui.Label(content, L"In transit", _ui.Heading(), _ui.Colors().text) + spacing;
  content.top += _ui.Label(content, std::format(L"Commands {} · Ships {}", _transmissions.size(), _journeys.size()), _ui.Body(),
                           _ui.Colors().mutedText) +
                 spacing;
  std::vector<std::wstring> rows;
  for (const MapTransmission& value : _transmissions)
  {
    std::wstring row = value.title + L" → " + value.recipient;
    row += value.phase == TransmissionPhase::InTransit
             ? L"\nIn transit · arrives " + ClockText(value.arrival, _feed.now, _feed.startSinceMonday)
             : L"\nArrival expected · awaiting confirmation";

    if (value.estimated)
    {
      row += L"\nRecipient position estimated";
    }
    rows.push_back(std::move(row));
  }
  for (const MapJourney& value : _journeys)
  {
    rows.push_back(
      value.name + L" → " + value.destination + L"\nArrives " + ClockText(value.flight.arrival, _feed.now, _feed.startSinceMonday) +
      (value.estimated ? L"\nEstimated · report " : L"\nReported ") + ClockText(value.asOf, _feed.now, _feed.startSinceMonday));
  }
  if (rows.empty())
  {
    _ui.Label(content, L"No commands or ships in transit.", _ui.Body(), _ui.Colors().mutedText);
    return;
  }
  // Rows disappear as confirmations arrive: keep selection attached to an identity, not its old index.
  const auto previousSelection = m_transitList.selected;
  m_transitList.selected.reset();
  if (m_selectedOrder.has_value())
  {
    const auto selected = std::ranges::find(_transmissions, *m_selectedOrder, &MapTransmission::order);
    if (selected != _transmissions.end())
    {
      m_transitList.selected = static_cast<std::size_t>(selected - _transmissions.begin());
    }
    else
    {
      m_selectedOrder.reset();
    }
  }
  else if (m_selected.has_value() && m_selected->kind == MapMarkKind::OwnForce)
  {
    const auto selected =
      std::ranges::find_if(_journeys, [&](const MapJourney& _journey) { return _journey.force.index == m_selected->index; });
    if (selected != _journeys.end())
    {
      m_transitList.selected = _transmissions.size() + static_cast<std::size_t>(selected - _journeys.begin());
    }
  }
  m_transitList.revealSelection = previousSelection != m_transitList.selected;
  const auto chosen = _ui.PagedList(NeuronClient::MakeId("map-transit-rows"), content, rows, m_transitList);
  if (chosen.has_value())
  {
    if (*chosen < _transmissions.size())
    {
      const MapTransmission& value = _transmissions[*chosen];
      m_selectedOrder = value.order;
      m_selected.reset();
      m_showCommands = true;
      if (value.path.has_value() && _feed.system != nullptr)
      {
        m_camera.CenterOn(value.positionMeters, *_feed.system, _feed.now.InSeconds());
        m_framing.reset();
      }
    }
    else
    {
      const std::size_t index = *chosen - _transmissions.size();
      if (index < _journeys.size())
      {
        m_selectedOrder.reset();
        m_showShips = true;
        Choose(MapSubject::OfForce(_journeys[index].force));
      }
    }
  }
}

} // namespace GameApp
