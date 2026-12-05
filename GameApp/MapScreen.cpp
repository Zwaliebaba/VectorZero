#include "pch.h"

#include "MapScreen.h"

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

constexpr NeuronClient::WidgetId LEGEND_POPOVER = NeuronClient::MakeId("map-legend");
constexpr NeuronClient::WidgetId DETAILS_POPOVER = NeuronClient::MakeId("map-details");
constexpr NeuronClient::WidgetId CHOOSER_POPOVER = NeuronClient::MakeId("map-chooser");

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
/// The compact controls are drawn this size, on a 9 mm target (Interface.md 8.5).
constexpr double CONTROL_VISUAL_MILLIMETERS = 6.0;
/// The legend's popover, and the chooser's, are this wide at most.
constexpr double POPOVER_WIDTH_MILLIMETERS = 75.0;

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
  MapCaption caption; // what the caption line and Details say when it is chosen (Interface.md 8.4)
  std::wstring label; // beside the mark; empty for a body, whose label LabelBodies gives
  int priority = 0;   // the order labels are placed in: contacts, then forces and you (Interface.md 8.3)
  float share = 1.0f; // how much of its colour it keeps: less on the far side, tilted (D59)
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
                    draw.FillSphere(at, half, color, -0.6f, 0.3f, 0.74f);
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

MapResult MapScreen::Show(NeuronClient::Ui& _ui, const NeuronClient::Rect& _area, const SeatFeed& _feed)
{
  const NeuronClient::Theme& theme = _ui.Colors();
  DrawList& draw = _ui.Draw();
  const float spacing = _ui.SpacingPixels();
  const float target = _ui.TargetPixels();
  MapResult result;

  // The caption line: above the map on the desktop, a sheet at its foot on a tablet or a phone
  // (Interface.md 8.6). A phone is too narrow for the line, its age chip and two buttons of 9 mm
  // side by side, so its sheet has two rows: the line, and beneath it the chip and the buttons. It
  // has both whether or not anything is chosen, so that choosing does not move the map.
  const bool captionOnTop = _ui.Class() == NeuronClient::SizeClass::ThreePanes;
  const bool captionTwoRows = _ui.Class() == NeuronClient::SizeClass::OneColumn;
  const float captionHeight = (captionTwoRows ? target * 2.0f : target) + spacing;
  const Rect captionRow = captionOnTop ? Rect{_area.left, _area.top, _area.right, _area.top + captionHeight}
                                       : Rect{_area.left, std::max(_area.top, _area.bottom - captionHeight), _area.right, _area.bottom};
  const Rect map = captionOnTop ? Rect{_area.left, captionRow.bottom, _area.right, std::max(captionRow.bottom + 1.0f, _area.bottom)}
                                : Rect{_area.left, _area.top, _area.right, std::max(_area.top + 1.0f, captionRow.top)};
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
  const bool overlay = _ui.PopoverOpen(LEGEND_POPOVER) || _ui.PopoverOpen(DETAILS_POPOVER) || _ui.PopoverOpen(CHOOSER_POPOVER);

  // ── What is on the map, in Arden's frame ──────────────────────────────────────────────────────
  std::vector<Item> items;
  const float markRadius = _ui.Pixels(MARK_RADIUS_MILLIMETERS);
  const float bodyRadius = _ui.Pixels(BODY_RADIUS_MILLIMETERS);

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
    item.mark = {MapMarkKind::Body, static_cast<std::uint32_t>(index), {}};
    item.worldMeters = system.BodyPositionAt(body, seconds);
    item.shape = MarkShape::Disc;
    item.color = BODY_COLOR;
    item.radiusPixels = bodyRadius;
    item.caption = CaptionForBody(system, body, _feed.location, _feed.now, _feed.delayScaleHundredths);
    item.priority = 3;
    items.push_back(std::move(item));
  }

  {
    Item seat;
    seat.mark = {MapMarkKind::Seat, 0, {}};
    seat.worldMeters = _feed.location.PositionAt(system, seconds);
    seat.shape = MarkShape::Seat;
    seat.color = theme.text;
    seat.radiusPixels = markRadius;
    seat.caption = CaptionForSeat(_feed.location, _feed.now, system);
    seat.label = L"You";
    seat.priority = 2;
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
    const std::wstring name = named != nullptr ? Capitalized(Widen(named->name)) : std::format(L"Force {}", reading.report.force.index);

    Item item;
    item.mark = {MapMarkKind::OwnForce, reading.report.force.index, {}};
    item.worldMeters = place.positionMeters;
    item.shape = place.presumed ? MarkShape::Hollow : MarkShape::Square;
    item.color = theme.accent;
    item.radiusPixels = markRadius;
    item.caption = CaptionForForce(name, reading, place.dockedAt, place.flight.has_value() ? &*place.flight : nullptr, place.presumed,
                                   _feed.now, system);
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
    item.caption = CaptionForContact(track, assessment, _feed.now, system, settlements);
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
  // The first frame shows your own region, the group nearest where you are: the narrowest of the three
  // framings that holds its bodies, as a choice of it would (Interface.md 8.1). A framing asked for before
  // then is shown instead, and a subject asked for is chosen over it below.
  if (!m_placed)
  {
    m_placed = true;
    if (!m_pendingFraming.has_value())
    {
      const CommonLogic::Vec2 you = _feed.location.PositionAt(system, seconds);
      std::optional<CommonLogic::GroupId> nearest;
      double nearestMeters = 0.0;
      for (std::size_t index = 0; index < system.GroupCount(); ++index)
      {
        const CommonLogic::GroupId group{static_cast<std::uint16_t>(index)};
        const double meters = CommonLogic::Distance(you, system.GroupCenterAt(group, seconds));
        if (!nearest.has_value() || meters < nearestMeters)
        {
          nearest = group;
          nearestMeters = meters;
        }
      }
      std::vector<CommonLogic::Vec2> bodies;
      for (std::size_t index = 0; index < system.BodyCount() && nearest.has_value(); ++index)
      {
        const CommonLogic::BodyId body{static_cast<std::uint16_t>(index)};
        if (system.BodyAt(body).group == *nearest)
        {
          bodies.push_back(system.BodyPositionAt(body, seconds));
        }
      }
      m_pendingFraming = bodies.empty() ? FramingKind::Neighborhood : NarrowestFramingHolding(bodies, system, seconds, aspect());
    }
  }

  if (m_pendingFraming.has_value())
  {
    m_camera.Frame(FrameFor(*m_pendingFraming, system, seconds, aspect()), system, seconds);
    m_framing = m_pendingFraming;
    m_pendingFraming.reset();
  }

  // ── Another screen's choice (Interface.md 8.1) ─────────────────────────────────────────────────
  if (m_pendingChoice.has_value())
  {
    const MapSubject subject = *m_pendingChoice;
    m_pendingChoice.reset();
    std::vector<CommonLogic::Vec2> points;
    const std::optional<MapMarkKind> markKind = MarkKindOf(subject.kind);
    if (markKind.has_value())
    {
      const MapMark mark = {*markKind, subject.index, {}};
      if (const Item* item = find(mark); item != nullptr)
      {
        points.push_back(item->worldMeters);
        m_selected = mark;
      }
    }
    else
    {
      m_selected.reset();
      for (std::size_t index = 0; index < system.BodyCount(); ++index)
      {
        const CommonLogic::BodyId body{static_cast<std::uint16_t>(index)};
        if (system.BodyAt(body).group.index == subject.index)
        {
          points.push_back(system.BodyPositionAt(body, seconds));
        }
      }
    }
    if (!points.empty())
    {
      const NeuronClient::Camera now = m_camera.CameraAt(system, seconds, viewport);
      const bool inView = std::ranges::all_of(points,
                                              [&](const CommonLogic::Vec2& _point)
                                              {
                                                const Point at = now.ToScreen({_point.x, _point.y});
                                                return at.x >= 0.0f && at.y >= 0.0f && at.x <= viewport.width && at.y <= viewport.height;
                                              });
      CommonLogic::Vec2 middle;
      for (const CommonLogic::Vec2& point : points)
      {
        middle = middle + point * (1.0 / static_cast<double>(points.size()));
      }
      if (inView)
      {
        m_camera.CenterOn(middle, system, seconds);
        m_framing.reset();
      }
      else
      {
        const FramingKind kind = NarrowestFramingHolding(points, system, seconds, aspect());
        const Framing framing = FrameFor(kind, system, seconds, aspect());
        m_camera.Frame(framing, system, seconds);
        m_framing = kind;
        if (!FramingHolds(framing, points, aspect()))
        {
          // Beyond even the whole system's view: the widest framing, moved to it.
          m_camera.CenterOn(middle, system, seconds);
          m_framing.reset();
        }
      }
    }
  }

  // ── The compact controls at the map's right edge (Interface.md 8.5, 8.7) ───────────────────────
  bool moved = false;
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
  if (_ui.Button(NeuronClient::MakeId("map-zoom-in"), nextControl(), L"+", NeuronClient::Emphasis::Secondary))
  {
    m_camera.Zoom(BUTTON_ZOOM_FACTOR, middle, viewport, system, seconds);
    moved = true;
  }
  if (_ui.Button(NeuronClient::MakeId("map-zoom-out"), nextControl(), L"−", NeuronClient::Emphasis::Secondary))
  {
    m_camera.Zoom(1.0 / BUTTON_ZOOM_FACTOR, middle, viewport, system, seconds);
    moved = true;
  }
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
  if (_ui.Button(NeuronClient::MakeId("map-flat"), nextControl(), m_camera.Flat() ? L"3D" : L"2D", NeuronClient::Emphasis::Secondary))
  {
    m_camera.SetFlat(!m_camera.Flat());
    if (m_framing.has_value())
    {
      m_pendingFraming = m_framing;
    }
  }
  if (const Item* selected = m_selected.has_value() ? find(*m_selected) : nullptr; selected != nullptr)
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
    draw.StrokeCircle(at, ring, 1.5f, theme.text);
    draw.FillCircle(at, 1.5f, theme.text);
    draw.Line({at.x - ring * 1.6f, at.y}, {at.x - ring * 0.6f, at.y}, 1.5f, theme.text);
    draw.Line({at.x + ring * 0.6f, at.y}, {at.x + ring * 1.6f, at.y}, 1.5f, theme.text);
    draw.Line({at.x, at.y - ring * 1.6f}, {at.x, at.y - ring * 0.6f}, 1.5f, theme.text);
    draw.Line({at.x, at.y + ring * 0.6f}, {at.x, at.y + ring * 1.6f}, 1.5f, theme.text);
  }
  const Rect controlColumn = {controlLeft - spacing, map.top, map.right, controlTop};

  // ── The input that moves the view ─────────────────────────────────────────────────────────────
  const auto onMap = [&](Point _point) { return map.Contains(_point) && !controlColumn.Contains(_point) && !overlay; };
  const auto local = [&](Point _window) { return Point{_window.x - map.left, _window.y - map.top}; };
  std::optional<Point> tap;
  for (const NeuronClient::InputEvent& event : _ui.Input())
  {
    switch (event.kind)
    {
    case NeuronClient::InputKind::Wheel:
      if (onMap(event.position))
      {
        m_camera.Wheel(event.wheelNotches, local(event.position), viewport, system, seconds);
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
        m_camera.Zoom(static_cast<double>(event.pinchScale), local(event.position), viewport, system, seconds);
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
      else if (event.key == NeuronClient::Key::F)
      {
        cycleFraming();
      }
      break;
    case NeuronClient::InputKind::Press:
    case NeuronClient::InputKind::LongPress:
      break;
    }
  }
  if (moved)
  {
    m_framing.reset();
  }
  if (m_pendingFraming.has_value())
  {
    m_camera.Frame(FrameFor(*m_pendingFraming, system, seconds, aspect()), system, seconds);
    m_framing = m_pendingFraming;
    m_pendingFraming.reset();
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
  const Point star = paint.ToScreen({});
  if (paint.Shows(star))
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
      m_selected = item.mark; // where it is drawn now
      // The chosen mark has a ring (Interface.md 8.1).
      draw.StrokeCircle(at, item.radiusPixels * 2.2f, 2.0f, theme.text);
    }
  }

  // A touch is matched against the marks of the frame it was made on, as the kit's own targets are.
  std::optional<MapMark> chosenHere;
  if (tap.has_value())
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
    else if (!activated.has_value())
    {
      m_selected.reset();
    }
  }
  else if (activated.has_value() && !overlay)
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
      if (paint.Shows(item.mark.center))
      {
        ordered.push_back(&item);
        m_markVisuals.push_back(Rect{item.mark.center.x, item.mark.center.y, item.mark.center.x, item.mark.center.y}.Inflated(
          item.mark.kind == MapMarkKind::Seat ? item.radiusPixels * 1.3f : item.radiusPixels));
      }
    }
    if (paint.Shows(star))
    {
      m_markVisuals.push_back(Rect{star.x, star.y, star.x, star.y}.Inflated(_ui.Pixels(STAR_RADIUS_MILLIMETERS)));
    }
    const auto chosenFirst = [&](const Item* _item) { return m_selected.has_value() && SameThing(*m_selected, _item->mark) ? 0 : 1; };
    std::ranges::stable_sort(ordered, [&](const Item* _a, const Item* _b)
                             { return std::pair{chosenFirst(_a), _a->priority} < std::pair{chosenFirst(_b), _b->priority}; });

    std::vector<std::optional<Point>> bodyPoints(system.BodyCount());
    std::vector<MapLabel> labels;
    std::vector<std::wstring> texts;
    std::vector<bool> bold;
    for (const Item* item : ordered)
    {
      const bool chosen = chosenFirst(item) == 0;
      if (item->mark.kind == MapMarkKind::Body && !chosen)
      {
        bodyPoints[item->mark.index] = item->mark.center;
        continue;
      }
      MapLabel label;
      label.leftPixels = item->mark.center.x - item->radiusPixels;
      label.rightPixels = item->mark.center.x + item->radiusPixels;
      label.centerYPixels = item->mark.center.y;
      label.halfHeightPixels = item->radiusPixels;
      labels.push_back(std::move(label));
      texts.push_back(item->label.empty() ? item->caption.name : item->label);
      bold.push_back(chosen);
    }
    for (MapLabel& label : LabelBodies(system, bodyPoints, bodyRadius, target))
    {
      texts.push_back(Widen(label.text));
      labels.push_back(std::move(label));
      bold.push_back(false);
    }
    NeuronClient::TextStyle boldStyle = _ui.Body();
    boldStyle.weight = NeuronClient::FontWeight::Bold;
    std::vector<NeuronClient::Size> sizes;
    sizes.reserve(texts.size());
    for (std::size_t index = 0; index < texts.size(); ++index)
    {
      const NeuronClient::Size measured = _ui.Measure(texts[index], bold[index] ? boldStyle : _ui.Body(), map.Width());
      // A pixel to spare, so that the layout does not wrap a line measured to fit exactly.
      sizes.push_back({std::ceil(measured.width) + 1.0f, measured.height});
    }
    // The controls are things a label must not cover either.
    std::vector<Rect> obstacles = m_markVisuals;
    obstacles.push_back(controlColumn);
    // A label with no room is not drawn, and its mark keeps its target, so a tap still names it
    // (Interface.md 8.3): on the map that is a choice, not a defect.
    const NeuronClient::LabelPlacement placed = NeuronClient::PlaceLabels(obstacles, labels, sizes, markRadius, map);
    for (std::size_t index = 0; index < labels.size(); ++index)
    {
      const std::optional<Rect>& rect = placed.rects[index];
      if (rect.has_value())
      {
        draw.Text(texts[index], bold[index] ? boldStyle : _ui.Body(), *rect, labels[index].bodies.empty() ? theme.text : theme.mutedText);
        m_placedLabels.push_back(*rect);
      }
    }
  }

  // ── The scale, and the caption line ─────────────────────────────────────────────────────────────
  ShowScale(_ui, map, camera, m_camera.WidthMeters(), grid);

  if (!captionOnTop)
  {
    _ui.Panel(captionRow);
  }
  const NeuronClient::TextStyle body = _ui.Body();
  NeuronClient::TextStyle strong = body;
  strong.weight = NeuronClient::FontWeight::Bold;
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
    draw.Text(name, strong, {textLeft, textTop, x, textBottom}, theme.text);
    const std::wstring summary = _ui.FitLine(L" · " + caption.summary, body, std::max(0.0f, chipRight - x - 2.0f));
    if (!summary.empty())
    {
      const float summaryLeft = x;
      x += widthOf(summary, body);
      draw.Text(summary, body, {summaryLeft, textTop, x, textBottom}, theme.text);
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
    std::wstring line =
      DayClockText(_feed.now) + L" · " +
      (m_framing.has_value() ? std::wstring(FRAMING_NAMES[static_cast<std::size_t>(*m_framing)]) : std::wstring(L"Free zoom"));
    if (m_camera.Followed().has_value())
    {
      line += L" · moving with " + Widen(system.GroupAt(*m_camera.Followed()).name);
    }
    draw.Text(_ui.FitLine(line, body, std::max(0.0f, textRight - textLeft - 2.0f)), body, {textLeft, textTop, textRight, textBottom},
              theme.mutedText);
  }
  if (_ui.Button(NeuronClient::MakeId("map-legend-button"), legendButton, L"Legend", NeuronClient::Emphasis::Quiet))
  {
    _ui.OpenPopover(LEGEND_POPOVER);
  }
  ShowLegend(_ui, legendButton, map, !camera.LooksStraightDown());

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

  if (chosenHere.has_value())
  {
    m_selected = chosenHere;
    result.chosen = SubjectOf(*chosenHere);
  }
  result.redrawAfterSimSeconds = MapRedrawSeconds(fastest, camera.PixelsPerUnit());
  return result;
}

} // namespace GameApp
