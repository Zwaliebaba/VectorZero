#include "pch.h"

#include "BaseScreen.h"

#include "Arrival.h"
#include "BaseArt.h"
#include "DesignTokens.h"
#include "OutpostCues.h"
#include "SeatText.h"
#include "StationParts.h"
#include "TopBar.h"

#include <algorithm>
#include <array>
#include <cmath>
#include <cstddef>
#include <cstdint>
#include <cwctype>
#include <format>
#include <limits>
#include <numbers>
#include <initializer_list>
#include <iterator>
#include <optional>
#include <string>
#include <string_view>
#include <utility>
#include <vector>

namespace GameApp
{

namespace
{

using CommonLogic::SimTime;
using NeuronClient::Color;
using NeuronClient::Point;
using NeuronClient::Rect;
using NeuronClient::TextStyle;

constexpr double PANEL_PADDING_MILLIMETERS = NeuronClient::PANEL_PADDING_MILLIMETERS;
/// The share of the spire over which a lamp comes on as the light passes it: the arrival's (C-19).
constexpr float CLIMB_RAMP_SHARE = 0.15f;
constexpr double QUEUE_WIDTH_MILLIMETERS = 80.0;
constexpr double SHEET_WIDTH_MILLIMETERS = 105.0;
constexpr float SHEET_SHARE_OF_MAIN = 0.58f;
constexpr double STATION_ROOM_BESIDE_SHEET_MILLIMETERS = 120.0; // narrower than this, a sheet takes the rail's place (D440)
constexpr float BODY_SHARE_OF_SQUARE = 0.45f;                   // the body's radius against the side of the square it has
constexpr double BODY_LARGEST_RADIUS_MILLIMETERS = 85.0;        // on a large desktop the body stops growing
constexpr float DOCKED_ORBIT_SHARE = 1.16f; // the old body's outermost ring, which the body's area keeps clear of the stats
constexpr int BODY_CLEARING_STEPS = 24;     // halvings of the search for the body's left edge beside the title

// The light falls from the upper left and a little towards the viewer, as on the map's spheres. Inside
// the system screen it falls from the star instead, exactly as the map has it (D189, D193).
constexpr float LIGHT_RIGHT = -0.55f;
constexpr float LIGHT_UP = 0.45f;
constexpr float LIGHT_TOWARD = 0.70f;
constexpr NeuronClient::WidgetId UPGRADE_PICKER = NeuronClient::MakeId("base-upgrade-picker");
constexpr NeuronClient::WidgetId LIGHT_NOTE = NeuronClient::MakeId("base-light-note");
constexpr double NOTE_WIDTH_MILLIMETERS = 70.0; // a note's popover, as wide as the kit's (UIDesignSystem 6.5)

// The base as its station (D296, D303, Design/Game/Station.md section 3). The body's limb fills the foot of the area, its
// disc far larger than the area and its centre below it.
constexpr float LIMB_SHARE = 0.17f;                      // of the area's height, kept under the station for the limb and its works
constexpr float LIMB_LARGEST_RADIUS_PIXELS = 1.0e6f;     // a limb flatter than this is drawn as this
constexpr double LIMB_LEAST_MILLIMETERS = 5.0;           // of the limb that always stands above the area's foot
constexpr double STATION_MARK_MILLIMETERS = 5.0;         // a callout's mark, half its size: a full target and a little more
constexpr double STATION_CALLOUT_GAP_MILLIMETERS = 1.2;  // between a mark, its label, the station and the next mark
constexpr double MARK_ROW_GAP_MILLIMETERS = 0.6;         // between the marks of a phone's rows (D465)
constexpr double MARK_ROWS_LEAST_VIEW_MILLIMETERS = 7.0; // the least height over them that is still worth keeping clear
constexpr double STATION_LEAST_WIDTH_MILLIMETERS = 14.0; // the narrowest the station is drawn between its callouts
constexpr double STATION_LABEL_AREA_MILLIMETERS = 180.0; // the narrowest area that keeps the columns of labels (D324)
constexpr float STATION_MARK_DRAWN_SHARE = 1.25f;        // how far a mark's shape and halo reach, of its half-size
constexpr double STATION_HAIRLINE_MILLIMETERS = 0.18;    // a callout's line to what it names
constexpr std::size_t STATION_MOST_COLUMNS = 4;          // of marks on one side of the station
constexpr float SURFACE_WORK_SHARE = 0.32f;              // how far a work on the surface stands from the axis, of the station's box
constexpr float SURFACE_WORK_STEP = 0.5f;                // a further works on a side stands this much of the share farther out
// A work on the surface is a point of light some 850 km off: these are pixels, not millimetres, so it does not grow with
// the screen's density.
constexpr float SURFACE_WORK_BELOW_PIXELS = 2.0f;
// The leaning view (D455).
constexpr double LEAN_LEAST_ROOM_MILLIMETERS = 60.0;            // a room narrower or lower than this keeps the upright station
constexpr double LEAN_MARGIN_MILLIMETERS = 3.0;                 // between the station's outline and its room's edge
constexpr float LEAN_WORK_SHARE = 0.14f;                        // how far in from the room's side a work stands, of the room's width
constexpr float LEAN_WORK_STEP = 0.12f;                         // a further works on a side stands this much farther in
constexpr std::array<float, 2> LEAN_WORK_DOWN = {0.62f, 0.55f}; // left and right: from the horizon there to the room's foot
constexpr float TAG_MARK_SHARE = 0.30f;                         // a tag's mark, half its size, of a touch target
constexpr float TAG_PLATE_ALPHA = 0.80f;
constexpr double TAG_CORNER_MILLIMETERS = 0.5;
constexpr double TAG_NODE_MILLIMETERS = 0.8;         // half the square a leader ends in
constexpr double TAG_ELBOW_MILLIMETERS = 2.5;        // how far a leader runs level from its tag
constexpr double TAG_LEAST_LEADER_MILLIMETERS = 7.0; // a tag stands no nearer what it names
constexpr double TAG_WIDTH_STEP_MILLIMETERS = 4.0;
constexpr float STATION_BODY_COST = 400.0f; // what a tag over a section's body costs its place, and over its arms or a ship
constexpr float STATION_REACH_COST = 30.0f;
constexpr float SHIP_COST = 300.0f;
constexpr int SIDE_SHADE_BANDS = 48;              // the shade's fade, in steps too small to see
constexpr float SIDE_SHADE_ALPHA = 0.80f;         // muted words over it read at 4.5:1 on the brightest ice (D463)
constexpr float SIDE_SHADE_FULL_SHARE = 0.70f;    // of its width at its full strength, before it fades
constexpr float SIDE_SHADE_PAST_SPACINGS = 14.0f; // how far past the panels it reaches
constexpr float RAIL_SHADE_ALPHA = 0.80f;         // the same, under the rail's headings
constexpr float SURFACE_WORK_LAMP_PIXELS = 1.5f;
constexpr float SURFACE_WORK_GLOW_PIXELS = 5.0f;
// A siege (C-17): where its raiders are seen, as shares of the station's box across and down, and how often its fire
// lands on a built Shield. One strike in six seconds keeps the screen at the drift's pace (D306) but for the second
// each strike is seen.
constexpr std::array<std::array<float, 2>, 3> SIEGE_RAIDER_PLACES = {{{0.10f, 0.08f}, {0.94f, 0.20f}, {0.09f, 0.90f}}};
// The same round the leaning station (D455), which leaves the box's upper left and lower right free.
constexpr std::array<std::array<float, 2>, 3> SIEGE_RAIDER_PLACES_LEANING = {{{0.12f, 0.08f}, {0.95f, 0.62f}, {0.40f, 0.04f}}};
constexpr std::int64_t SIEGE_STRIKE_MILLISECONDS = 6'000;
// A raid on its way (D427): the first is seen on the side of the siege's second raider, the next across from it. Each
// moves with the time it has left from far out, high in the box, to just short of where a siege's raider stands.
constexpr std::size_t INBOUND_SHOWN = 2;
constexpr std::array<float, 2> INBOUND_FAR_PLACE = {0.70f, 0.03f};
constexpr std::array<float, 2> INBOUND_NEAR_PLACE = {0.90f, 0.17f};
constexpr float INBOUND_STAR_MILLIMETERS = 0.6f;
constexpr float INBOUND_RING_STARS = 3.5f;          // the ring round it, in the star's size
constexpr float INBOUND_LABEL_FROM = 0.86f;         // of the box from its far side, where a label starts: beside the station's panels
constexpr float INBOUND_LABEL_FROM_LEANING = 0.62f; // the same beside the leaning station, whose head is at the other side
constexpr float INBOUND_FAR_SHARE = 0.55f;          // of the star's size, when first seen
constexpr float SIEGE_STRIKE_LOWEST = 0.2f;         // of the capsule's straight length: strikes land between this and its mirror
constexpr float TITLE_NAME_EMS = 1.9f;              // the base's name in the title block: about half its 3.8 em of before D313
constexpr float FIGURE_CELL_LINES = 2.0f;           // a figure's cell in the title block: its word over its value, in body lines (D459)
constexpr float TITLE_NAME_LINES = 2.0f;            // the height the name's line takes, in body lines, LIVE beside it
constexpr float HOLLIN_SHADE = 0.55f;               // how bright Hollin is drawn behind the station, and so how much it lights the view
// The ships at the station (C-18): the glide to the Dock and back, how long the trader's ship is seen at a berth after
// it docks (D125), and the index it is known by there, which no ship of the base's has.
constexpr std::int64_t DOCK_GLIDE_MILLISECONDS = 1'200;
// The least a ship's name in the Ships panel is set at, of the body's size, to stay whole in a narrow row (C-18).
constexpr float SHIP_NAME_LEAST = 0.7f;
constexpr CommonLogic::SimDuration TRADER_AT_DOCK = CommonLogic::SimDuration::Hours(1);
constexpr std::uint32_t TRADER_SHIP = std::numeric_limits<std::uint32_t>::max();
// A ship's move is followed only from a snapshot this close in the game's time to the last one the screen drew: a
// screen that was away does not replay what it missed. A screen at rest draws no frame until something changes, so the
// game's time is the measure, not the screen's clock.
constexpr CommonLogic::SimDuration SHIP_MOVE_GAP = CommonLogic::SimDuration::Minutes(10);

/// The body's radius in the area it is given, as the body was drawn before the station: what the body's area keeps clear
/// of the stats (ADR-047), and where Hollin stands in the developer's view.
/// The map's view of the body, in the station's own frame (C-20).
[[nodiscard]] StationApproach ApproachFrom(const MapHandoff& _handoff, const StationFrame& _frame) noexcept
{
  StationApproach approach;
  approach.right = _frame.Local(_handoff.right);
  approach.up = _frame.Local(_handoff.up);
  approach.toward = _frame.Local(_handoff.toward);
  approach.focalPixels = _handoff.focalPixels;
  approach.axis = _handoff.axis;
  approach.body = _handoff.body;
  approach.bodyRadiusPixels = _handoff.bodyRadiusPixels;
  approach.share = _handoff.share;
  return approach;
}

/// The camera's axes in the body's own frame, which the map lays its surface on: carried from the map's camera's axes,
/// _handoff's, to _axes, a camera's in the map's world.
[[nodiscard]] NeuronClient::ViewBasis BodyBasisFor(const MapHandoff& _handoff, const std::array<std::array<float, 3>, 3>& _axes) noexcept
{
  const NeuronClient::ViewBasis& map = _handoff.bodyBasis;
  const auto carried = [&](const std::array<float, 3>& _world)
  {
    const auto dot = [&](const std::array<float, 3>& _axis) { return _axis[0] * _world[0] + _axis[1] * _world[1] + _axis[2] * _world[2]; };
    const float across = dot(_handoff.right);
    const float along = dot(_handoff.up);
    const float out = dot(_handoff.toward);
    std::array<float, 3> body = {};
    for (std::size_t axis = 0; axis < 3; ++axis)
    {
      body[axis] = across * map.right[axis] + along * map.up[axis] + out * map.toward[axis];
    }
    return body;
  };
  NeuronClient::ViewBasis basis;
  basis.right = carried(_axes[0]);
  basis.up = carried(_axes[1]);
  basis.toward = carried(_axes[2]);
  return basis;
}

[[nodiscard]] float BodyRadius(const NeuronClient::Ui& _ui, const Rect& _area) noexcept
{
  const float side = std::max(1.0f, std::min(_area.Width(), _area.Height()));
  return std::min(side * BODY_SHARE_OF_SQUARE, _ui.Pixels(BODY_LARGEST_RADIUS_MILLIMETERS));
}

/// How far the docked ships' orbit, drawn round the body in _area, stands clear of _keep: negative where it
/// reaches into it.
[[nodiscard]] float Clearance(const NeuronClient::Ui& _ui, const Rect& _area, const Rect& _keep) noexcept
{
  const Point center = _area.Center();
  const float dx = std::max({_keep.left - center.x, 0.0f, center.x - _keep.right});
  const float dy = std::max({_keep.top - center.y, 0.0f, center.y - _keep.bottom});
  return std::hypot(dx, dy) - BodyRadius(_ui, _area) * DOCKED_ORBIT_SHARE;
}

/// The left edge for the body's area that keeps what is drawn round the body _gap clear of _keep, moving it
/// right from _area.left no further than it must. The body is centred in its area and never grows as the area
/// narrows, so the clearance only grows as the edge moves right, and halving finds the least move. Where the
/// body already stands clear, the edge does not move.
[[nodiscard]] float LeftClearOf(const NeuronClient::Ui& _ui, const Rect& _area, const Rect& _keep, float _gap) noexcept
{
  if (Clearance(_ui, _area, _keep) >= _gap)
  {
    return _area.left;
  }
  float blocked = _area.left;
  float clear = std::max(_area.left, _area.right - 1.0f);
  for (int step = 0; step < BODY_CLEARING_STEPS; ++step)
  {
    const float middle = 0.5f * (blocked + clear);
    if (Clearance(_ui, {middle, _area.top, _area.right, _area.bottom}, _keep) >= _gap)
    {
      clear = middle;
    }
    else
    {
      blocked = middle;
    }
  }
  return clear;
}

[[nodiscard]] TextStyle BoldBody(const NeuronClient::Ui& _ui)
{
  return {_ui.Body().emPixels, NeuronClient::FontWeight::Bold, NeuronClient::TextAlign::Leading, true};
}

[[nodiscard]] TextStyle OneLine(const NeuronClient::Ui& _ui)
{
  TextStyle style = _ui.Body();
  style.singleLine = true;
  return style;
}

/// Where a name and the status beside it are drawn in a row (C-18): the name whole and at its own width, from the left.
struct NamedLine
{
  Rect name;
  Rect status;
  bool below = false; // the status on a line of its own under the name
};

/// A name and its status in _row, apart: the status to the right of the name, aligned to the row's end, where it fits
/// whole; where it does not and _twoLines, on its own line under the name, if the row has the height; and otherwise
/// beside the name, where it is cut short. The name is cut only where it is wider than the row itself.
[[nodiscard]] NamedLine LayOutNamed(const NeuronClient::Ui& _ui, const Rect& _row, std::wstring_view _name, const TextStyle& _nameStyle,
                                    std::wstring_view _status, const TextStyle& _statusStyle, bool _twoLines)
{
  constexpr float UNWRAPPED = 1.0e7f;
  const float gap = _ui.SpacingPixels();
  const NeuronClient::Size name = _ui.Measure(_name, _nameStyle, UNWRAPPED);
  const NeuronClient::Size status = _ui.Measure(_status, _statusStyle, UNWRAPPED);
  const float nameWidth = std::min(_row.Width(), std::ceil(name.width) + 1.0f);
  NamedLine line;
  line.name = {_row.left, _row.top, _row.left + nameWidth, _row.bottom};
  const float room = _row.right - (line.name.right + gap);
  if (status.width <= room || !_twoLines || name.height + status.height > _row.Height())
  {
    line.status = {std::min(_row.right, line.name.right + gap), _row.top, _row.right, _row.bottom};
    return line;
  }
  const float top = _row.Center().y - (name.height + status.height) * 0.5f;
  line.name = {_row.left, top, _row.left + nameWidth, top + name.height};
  line.status = {_row.left, top + name.height, _row.right, top + name.height + status.height};
  line.below = true;
  return line;
}

/// "+6/day", as the rules compute the rate (per day, not per hour).
[[nodiscard]] std::wstring RateText(std::int64_t _ratePerDayTenths)
{
  return std::format(L"{}{}/day", _ratePerDayTenths >= 0 ? L"+" : L"", UnitsText(_ratePerDayTenths));
}

/// How far along a build is, from 0 to 1.
[[nodiscard]] float Progress(const BaseQueueEntry& _entry, SimTime _now) noexcept
{
  const std::optional<SimTime> start = _entry.Start();
  if (!start.has_value() || _entry.finishes <= *start)
  {
    return 0.0f;
  }
  const double done = (_now - *start).InSeconds() / (_entry.finishes - *start).InSeconds();
  return static_cast<float>(std::clamp(done, 0.0, 1.0));
}

/// How far along an item of the Lab's queue is, from 0 to 1.
[[nodiscard]] float Progress(const BaseResearchEntry& _entry, SimTime _now) noexcept
{
  const std::optional<SimTime> start = _entry.Start();
  if (!start.has_value() || _entry.finishes <= *start)
  {
    return 0.0f;
  }
  const double done = (_now - *start).InSeconds() / (_entry.finishes - *start).InSeconds();
  return static_cast<float>(std::clamp(done, 0.0, 1.0));
}

// The job under way (D201): its arc twice the old 3 pixels at the least, and heavier with the mark on a
// dense screen, over a dim full track; its head a bright dot in a soft glow that pulses with LIVE.
constexpr float ACTIVE_ARC_LEAST_PIXELS = 6.0f;
// LIVE's dot in the outpost's title, as large as the top bar chip's (D201): 1.6 mm across, and never under
// the word's x-height, about half its em.
constexpr double LIVE_DOT_MILLIMETERS = 1.6;
constexpr float LIVE_DOT_LEAST_EM = 0.55f;
constexpr float ACTIVE_ARC_SHARE = 0.14f; // of the mark's radius

/// The ring of the job under way just outside a mark of _mark radius about _center, _progress of the way
/// round from the top, its head at _pulse of its full brightness.
void DrawActiveRing(NeuronClient::DrawList& _draw, Point _center, float _mark, Color _color, Color _head, Color _shade, float _progress,
                    float _pulse)
{
  const float width = std::max(ACTIVE_ARC_LEAST_PIXELS, _mark * ACTIVE_ARC_SHARE);
  const float radius = _mark + width;
  // The track is dark under the arc, so that the ring reads on a bright surface as on space.
  _draw.StrokeCircle(_center, radius, width, _shade.WithAlpha(0.6f));
  _draw.StrokeCircle(_center, radius, width * 0.3f, _color.WithAlpha(0.35f));
  DrawArc(_draw, _center, radius, width, _color, _progress);
  const float angle = (std::clamp(_progress, 0.0f, 1.0f) - 0.25f) * 2.0f * std::numbers::pi_v<float>;
  const Point head = {_center.x + radius * std::cos(angle), _center.y + radius * std::sin(angle)};
  _draw.FillGlow(head, width * 2.6f, _color.WithAlpha(0.6f * _pulse));
  _draw.FillCircle(head, width * 0.95f, _shade);
  _draw.FillCircle(head, width * 0.7f, _head.WithAlpha(0.55f + 0.45f * _pulse));
}

/// The room "+ Queue" takes at the end of a section's heading (D459).
[[nodiscard]] float QueueChipWidth(const NeuronClient::Ui& _ui)
{
  const NeuronClient::Size word = _ui.Measure(L"Queue", BoldBody(_ui), 1.0e6f);
  return word.width + word.height * 0.6f + _ui.SpacingPixels() * 2.4f;
}

/// One line of text _height tall in the middle of _area.
[[nodiscard]] Rect CenteredLine(const Rect& _area, float _height) noexcept
{
  return {_area.left, _area.Center().y - _height * 0.5f, _area.right, _area.Center().y + _height * 0.5f};
}

/// A job's place in the queue on a small pill: at the lower right of its mark, or, in a row of the
/// queue, under its sign (D201).
void DrawQueuePlace(NeuronClient::Ui& _ui, Point _at, float _mark, std::size_t _place, bool _under = false)
{
  const NeuronClient::Theme& theme = _ui.Colors();
  TextStyle style = {_ui.Body().emPixels * 0.72f, NeuronClient::FontWeight::Bold, NeuronClient::TextAlign::Center, true};
  const std::wstring text = QueuePlaceText(_place);
  const NeuronClient::Size size = _ui.Measure(text, style, _mark * 4.0f);
  const float width = size.width + _ui.Pixels(1.2);
  const float height = size.height + _ui.Pixels(0.3);
  const Point center = _under ? Point{_at.x, _at.y + _mark * 0.95f} : Point{_at.x + _mark * 0.74f, _at.y + _mark * 0.74f};
  const Rect pill = {center.x - width * 0.5f, center.y - height * 0.5f, center.x + width * 0.5f, center.y + height * 0.5f};
  _ui.Draw().FillRect(pill, theme.raised, height * 0.5f);
  _ui.Draw().StrokeRect(pill, theme.mutedText.WithAlpha(0.7f), 1.0f, height * 0.5f);
  _ui.LabelLine(pill, text, style, theme.text);
}

/// What a row of the queue builds: "Upgrading Mine 1", or a new module on its site.
[[nodiscard]] std::wstring QueueLine(const BaseQueueEntry& _entry)
{
  std::wstring what = _entry.level > 1       ? std::format(L"Upgrading {}", ModuleLevelName(_entry.kind, _entry.level - 1))
                      : _entry.site == WALLS ? std::wstring(L"New, round the base")
                                             : std::format(L"New, on site {}", _entry.site + 1);
  return what;
}

/// Sends _plan to the colony's governor: with the answer to _request when the sheet was opened from it
/// and it is still unanswered (SB.9), or else alone.
[[nodiscard]] bool SendPlan(const BaseOrders& _orders, const CommonLogic::GovernorPlan& _plan, std::optional<std::uint32_t> _request)
{
  if (_request.has_value())
  {
    if (const std::optional<RequestCard> card = _orders.RequestCardFor(*_request);
        card.has_value() && card->answerable && card->drafted.has_value() && card->drafted->kind == CommonLogic::OrderKind::SetPlan)
    {
      CommonLogic::OrderRequest order = *card->drafted;
      order.plan = _plan;
      return _orders.SendForRequest(*_request, order);
    }
  }
  return _orders.SetPlan(_plan);
}

/// The site of the base's built Lab, where research is ordered (ADR-031); nothing without one.
[[nodiscard]] std::optional<std::uint32_t> LabSite(const BaseSnapshot& _base)
{
  for (std::uint32_t site = 0; site < _base.sites.size(); ++site)
  {
    if (_base.sites[site].kind == ModuleKind::Lab && _base.sites[site].level >= 1)
    {
      return site;
    }
  }
  return std::nullopt;
}

/// The band the Shield's coils keep out of, about the Dock's sections, where the docked ships stand out past them.
[[nodiscard]] std::optional<std::array<float, 2>> ShieldDockBand(const StationPlan& _plan)
{
  std::optional<std::array<float, 2>> dock;
  for (const StationSection& section : _plan.sections)
  {
    if (section.kind == StationSectionKind::Module && section.module == ModuleKind::Dock)
    {
      dock = std::array<float, 2>{section.footMeters - SHIELD_DOCK_CLEARANCE_METERS,
                                  section.footMeters + section.heightMeters + SHIELD_DOCK_CLEARANCE_METERS};
    }
  }
  return dock;
}

/// Whether the queue panel has its Research section (D313): while there is a Lab, or research in its queue.
[[nodiscard]] bool ResearchSectionShown(const BaseSnapshot& _base)
{
  return LabSite(_base).has_value() || !_base.research.empty();
}
/// The first of _labels a button of _width holds on one line, or the last where none fits.
[[nodiscard]] std::wstring FittingLabel(const NeuronClient::Ui& _ui, float _width, std::initializer_list<std::wstring> _labels)
{
  for (const std::wstring& label : _labels)
  {
    if (_ui.Measure(label, _ui.Body(), 1.0e7f).width <= _width)
    {
      return label;
    }
  }
  return _labels.size() == 0 ? std::wstring{} : *std::prev(_labels.end());
}

} // namespace

/// The id of a job's touch target in the queue panel.
NeuronClient::WidgetId BaseScreen::JobId(const QueueRow& _row) noexcept
{
  return NeuronClient::MakeId(_row.research ? "base-queue-research-row" : "base-queue-row",
                              static_cast<std::uint64_t>((_row.finishes - CommonLogic::SimTime::Start()).InMilliseconds()));
}

std::vector<BaseScreen::QueueRow> BaseScreen::QueueRows(const BaseSnapshot& _base, bool _landscape)
{
  std::vector<QueueRow> rows;
  // The builds, up to three in landscape (D180).
  const std::size_t builds = std::min<std::size_t>(_base.queue.size(), 3);
  for (std::size_t index = 0; index < builds; ++index)
  {
    const BaseQueueEntry& entry = _base.queue[index];
    const BaseSite* held = entry.site < _base.sites.size() ? &_base.sites[entry.site] : nullptr;
    QueueRow row;
    row.sign = entry.kind;
    row.title = ModuleLevelName(entry.kind, entry.level);
    row.state = !entry.UnderWay()                           ? std::wstring(L"queued")
                : held != nullptr && held->kind.has_value() ? std::wstring(L"Upgrade in progress")
                                                            : std::wstring(L"Construction in progress");
    row.underWay = entry.UnderWay();
    row.finishes = entry.finishes;
    row.progress = Progress(entry, _base.now);
    row.site = entry.site;
    if (const SentBuild* sent = _base.SentFor(entry.site); sent != nullptr && sent->cancels)
    {
      row.state = L"Cancel sent · " + SentText(sent->lands, sent->known, _base.now, _base.startSinceMonday);
    }
    rows.push_back(std::move(row));
  }
  // Then what is sent and not heard of yet, each a row that no slot holds (D464); in portrait only over an empty queue.
  for (const SentBuild& sent : _base.sentBuilds)
  {
    if (sent.cancels || rows.size() >= 3 || (!_landscape && !_base.queue.empty()))
    {
      continue;
    }
    QueueRow row;
    row.sign = sent.kind;
    row.title = ModuleLevelName(sent.kind, sent.level);
    row.state = sent.SoonHeard(_base.now) ? std::wstring(L"Awaiting reply")
                                          : L"Sent · " + SentText(sent.lands, sent.known, _base.now, _base.startSinceMonday);
    row.finishes = sent.known;
    row.site = sent.site;
    row.sent = true;
    rows.push_back(std::move(row));
  }
  // The Lab's queue, a row an item, after the builds (ADR-031). Its slots are the Lab's, not the build queue's, and its
  // own section of the panel counts them (D313); a tap opens the Lab's sheet on its research.
  std::optional<std::uint32_t> lab;
  for (std::uint32_t site = 0; site < _base.sites.size(); ++site)
  {
    if (_base.sites[site].kind == ModuleKind::Lab)
    {
      lab = site;
    }
  }
  for (std::size_t place = 0; place < _base.research.size(); ++place)
  {
    const BaseResearchEntry& entry = _base.research[place];
    QueueRow row;
    row.sign = ModuleKind::Lab;
    row.title = ResearchLabel(entry.item);
    row.state = entry.UnderWay() ? std::wstring(L"Research in progress") : std::wstring(L"queued");
    row.underWay = entry.UnderWay();
    row.finishes = entry.finishes;
    row.progress = Progress(entry, _base.now);
    row.site = lab;
    row.research = true;
    rows.push_back(std::move(row));
  }
  // The phone's strip has room for one a section: what finishes first of the builds, and of the research (D313).
  if (!_landscape)
  {
    std::vector<QueueRow> firsts;
    for (const bool research : {false, true})
    {
      const QueueRow* first = nullptr;
      for (const QueueRow& row : rows)
      {
        if (row.research == research && (first == nullptr || row.finishes < first->finishes))
        {
          first = &row;
        }
      }
      if (first != nullptr)
      {
        firsts.push_back(*first);
      }
    }
    rows = std::move(firsts);
  }
  return rows;
}

void BaseScreen::OpenSend(const SendRequest& _request) noexcept
{
  m_sheet.Close();
  m_answer.Close();
  m_offer.Close();
  m_request.Close();
  m_plan.Close();
  m_supply.Close();
  m_guards.Close();
  m_board.Close();
  m_ground.Close();
  m_selected.reset();
  m_send.Open(_request);
  m_sendAnswers.reset();
}

void BaseScreen::FaceStar(float _right, float _up, float _toward) noexcept
{
  const float length = std::sqrt(_right * _right + _up * _up + _toward * _toward);
  if (length > 0.0f)
  {
    m_starLight = std::array<float, 3>{_right / length, _up / length, _toward / length};
  }
}

void BaseScreen::Jump(const RailJump& _jump) noexcept
{
  m_markQueue = false;
  m_markPlace.reset();
  m_hintSheet = _jump.fromHint ? std::optional<RailJump>{_jump} : std::nullopt;
  switch (_jump.kind)
  {
  case RailJump::Kind::Site:
    m_selected = _jump.index;
    m_answer.Close();
    m_offer.Close();
    m_request.Close();
    m_plan.Close();
    m_supply.Close();
    m_guards.Close();
    m_board.Close();
    m_ground.Close();
    m_send.Close();
    m_sheet.Open(_jump.index, _jump.module);
    break;
  case RailJump::Kind::Answer:
    // A decision opens its answer sheet where the site sheet would stand (ADR-036).
    m_selected.reset();
    m_sheet.Close();
    m_offer.Close();
    m_request.Close();
    m_plan.Close();
    m_supply.Close();
    m_guards.Close();
    m_board.Close();
    m_ground.Close();
    m_send.Close();
    m_answer.Open(_jump.index);
    break;
  case RailJump::Kind::Opportunity:
    // An offer opens its sheet where the site sheet would stand (D120, ADR-033).
    m_selected.reset();
    m_sheet.Close();
    m_answer.Close();
    m_request.Close();
    m_plan.Close();
    m_supply.Close();
    m_guards.Close();
    m_board.Close();
    m_ground.Close();
    m_send.Close();
    m_offer.Open(_jump.index);
    break;
  case RailJump::Kind::Request:
    // A governor's request opens its sheet where the site sheet would stand (SB.6, ADR-062).
    m_selected.reset();
    m_sheet.Close();
    m_answer.Close();
    m_offer.Close();
    m_send.Close();
    m_plan.Close();
    m_supply.Close();
    m_guards.Close();
    m_board.Close();
    m_ground.Close();
    m_request.Open(_jump.index);
    break;
  case RailJump::Kind::Queue:
    m_markQueue = true;
    break;
  case RailJump::Kind::Ship:
    // A hint's ship: its send sheet, where the sheet would stand (SA.7), its sends to the body the hint
    // names first (C-04).
    m_selected.reset();
    OpenSend({_jump.index, std::nullopt, _jump.to});
    break;
  case RailJump::Kind::Standing:
    // A hint's standing answer, alone on the answer sheet (SA.7).
    m_selected.reset();
    m_sheet.Close();
    m_offer.Close();
    m_request.Close();
    m_plan.Close();
    m_supply.Close();
    m_guards.Close();
    m_board.Close();
    m_ground.Close();
    m_send.Close();
    m_answer.OpenStanding(static_cast<CommonLogic::SituationKind>(_jump.index));
    break;
  case RailJump::Kind::Ground:
    // A ground's first (C-63): the ground's sheet, on the field the hint names.
    OpenGround();
    m_ground.Select(static_cast<std::int32_t>(_jump.index));
    break;
  case RailJump::Kind::Strike:
  case RailJump::Kind::Discovery:
  case RailJump::Kind::Chronicle:
  case RailJump::Kind::Map:
    // The system screen takes the map; the base on its own has none.
    break;
  case RailJump::Kind::Place:
    // Another body of the group has no planet screen until the zoom of SA.8; the chip that names it
    // is marked instead.
    m_markPlace = _jump.index;
    break;
  case RailJump::Kind::None:
    break;
  }
}

bool BaseScreen::HintPrompts() const noexcept
{
  if (!m_hintSheet.has_value())
  {
    return false;
  }
  // The sheets a hint opens to act on: a site's, a ship's send, a standing answer (SA.7) and the ground's
  // on a field (C-63). A hint that opens a card's sheet, a decision's or a request's, leaves its orders
  // the card's.
  switch (m_hintSheet->kind)
  {
  case RailJump::Kind::Site:
    return m_sheet.Site() == m_hintSheet->index;
  case RailJump::Kind::Ship:
  {
    const std::optional<SendRequest>& sending = m_send.Request();
    return sending.has_value() && sending->ship == m_hintSheet->index;
  }
  case RailJump::Kind::Standing:
    return m_answer.StandingKind() == static_cast<CommonLogic::SituationKind>(m_hintSheet->index);
  case RailJump::Kind::Ground:
    return m_ground.IsOpen() && m_ground.Field() == std::optional<std::int32_t>{static_cast<std::int32_t>(m_hintSheet->index)};
  case RailJump::Kind::None:
  case RailJump::Kind::Queue:
  case RailJump::Kind::Place:
  case RailJump::Kind::Answer:
  case RailJump::Kind::Opportunity:
  case RailJump::Kind::Map:
  case RailJump::Kind::Request:
  case RailJump::Kind::Strike:
  case RailJump::Kind::Discovery:
  case RailJump::Kind::Chronicle:
    break;
  }
  return false;
}

BaseScreenResult BaseScreen::Show(NeuronClient::Ui& _ui, const Rect& _area, const BaseSnapshot& _base, const BaseOrders& _orders)
{
  // A sheet the hint opened that has since closed, or opened on something else, is no longer the hint's.
  if (!HintPrompts())
  {
    m_hintSheet.reset();
  }
  // The queue's edge, lit by a card's jump to it, goes at the next touch: no panel keeps a focus edge when nothing is
  // focused (D313). A jump in this frame lights it again.
  if (std::ranges::any_of(_ui.Input(), [](const NeuronClient::InputEvent& _event)
                          { return _event.kind == NeuronClient::InputKind::Tap || _event.kind == NeuronClient::InputKind::Press; }))
  {
    m_markQueue = false;
  }
  if (m_groundSite.has_value() && m_sheet.Site() != m_groundSite)
  {
    m_groundSite.reset();
  }
  BaseScreenResult result;
  const NeuronClient::Theme& theme = _ui.Colors();
  m_layout = {};
  m_pulsing = false;
  // While a settler founds here the station stands dark and nothing can be ordered (C-20): no sheet opens.
  const bool founding = _base.foundingEnds.has_value();
  if (founding)
  {
    m_sheet.Close();
    m_answer.Close();
    m_offer.Close();
    m_request.Close();
    m_plan.Close();
    m_supply.Close();
    m_guards.Close();
    m_board.Close();
    m_ground.Close();
    m_send.Close();
    m_selected.reset();
  }

  // Landscape: two panes or more and wider than tall. Otherwise the phone's, or a portrait tablet's.
  const bool landscape = _ui.Class() != NeuronClient::SizeClass::OneColumn && _area.Width() >= _area.Height();
  m_layout.landscape = landscape;

  _ui.Draw().FillRect(_area, theme.background);

  const float spacing = _ui.SpacingPixels();
  const float target = _ui.TargetPixels();
  // Inside the system screen its top bar is the system screen's, which both tabs share (D175).
  const float topHeight = m_offersSystem ? 0.0f : landscape ? target + spacing * 1.5f : 2.0f * target + spacing;
  const Rect topBar = {_area.left, _area.top, _area.right, _area.top + topHeight};
  Rect main = {_area.left, topBar.bottom, _area.right, _area.bottom};
  // The Operations panel (ADR-047): read first, since it opens by itself when something new requires
  // attention, and folded it gives the world its room.
  m_reducedMotion = _ui.ReducedMotion();
  if (m_reducedMotion)
  {
    m_climbFrom.reset();
  }
  // Completion is a reported level change. A progress meter reaching its end carries no evidence.
  if (!_ui.Animating() || _ui.Now() - m_completedAt >= NeuronClient::EMPHASIS_MILLISECONDS)
  {
    m_completedSite.reset();
  }
  if (_ui.Animating())
  {
    for (std::size_t site = 0; site < std::min(_base.sites.size(), m_previousSites.size()); ++site)
    {
      const BaseSite& current = _base.sites[site];
      if (current.kind && current.level > m_previousSites[site].level)
      {
        m_completedSite = site;
        m_completedAt = _ui.Now();
        break;
      }
    }
  }
  m_previousSites = _base.sites;
  m_rail.Prepare(_base);
  m_rail.SetClock(m_clockMilliseconds ? std::optional<double>{static_cast<double>(*m_clockMilliseconds) / 1000.0} : m_pulseSeconds);
  // A site's sheet and a decision's answer sheet share one place, and a site tapped closes the others.
  if (m_sheet.Site().has_value())
  {
    m_answer.Close();
    m_offer.Close();
    m_request.Close();
    m_plan.Close();
    m_supply.Close();
    m_guards.Close();
    m_board.Close();
    m_ground.Close();
    m_send.Close();
  }
  // The ground takes the whole of the screen below the top bar, on every size (D442).
  if (m_ground.IsOpen())
  {
    const GroundView ground = _orders.Ground();
    if (ground.Has())
    {
      ShowGround(_ui, main, _base, ground, _orders, result);
      m_layout.topBar = topBar;
      if (!m_offersSystem)
      {
        ShowTopBar(_ui, topBar, _base);
      }
      return result;
    }
    m_ground.Close();
  }
  const bool sheetOpen = m_sheet.Site().has_value() || m_answer.IsOpen() || m_offer.Opportunity().has_value() ||
                         m_request.Request().has_value() || m_send.Request().has_value() || m_plan.IsOpen() || m_supply.IsOpen() ||
                         m_guards.IsOpen() || m_board.IsOpen();
  // On a tablet an open sheet takes the Operations rail's place, its open column, and the rail comes back when the
  // sheet closes (D311): the station keeps the middle of the screen at its size with no sheet. So does a sheet on three
  // panes that would leave the middle too little room beside it, as on a 13-inch laptop (D440).
  const float columnWidth = EventRail::ColumnWidth(_ui, _area.Width());
  const float besideRail = _area.Width() - columnWidth;
  const float leftBesideSheet = besideRail - std::min(_ui.Pixels(QUEUE_WIDTH_MILLIMETERS), besideRail * 0.3f) -
                                std::min(_ui.Pixels(SHEET_WIDTH_MILLIMETERS), besideRail * SHEET_SHARE_OF_MAIN);
  const bool sheetOverRail =
    landscape && sheetOpen &&
    (_ui.Class() == NeuronClient::SizeClass::TwoPanes || leftBesideSheet < _ui.Pixels(STATION_ROOM_BESIDE_SHEET_MILLIMETERS));
  Rect railArea;
  if (sheetOverRail)
  {
    railArea = {_area.right - columnWidth, topBar.bottom, _area.right, _area.bottom};
    main.right = railArea.left;
  }
  else if (landscape)
  {
    railArea = {_area.right - m_rail.Width(_ui, _area.Width()), topBar.bottom, _area.right, _area.bottom};
    main.right = railArea.left;
    if (m_rail.Collapsed() && !m_rail.InMotion())
    {
      railArea.bottom = std::min(railArea.bottom, railArea.top + _ui.TargetPixels() * 6.0f);
    }
  }
  else
  {
    railArea = {_area.left, _area.bottom - m_rail.Height(_ui), _area.right, _area.bottom};
    main.bottom = railArea.top;
  }
  m_layout.topBar = topBar;
  m_layout.rail = railArea;

  // The build queue: the lower left in landscape, a band above the rail in portrait.
  const float rowHeight = target + spacing * 0.5f;
  const float headingHeight = _ui.Measure(L"0", BoldBody(_ui), main.Width()).height * 1.5f;
  const float padding = _ui.Pixels(PANEL_PADDING_MILLIMETERS);
  // The phone's queue shows the build that ends first; the heading counts the rest.
  const std::size_t rows = std::min<std::size_t>(_base.queue.size(), landscape ? 4 : 1);
  const float emptyLine = _ui.Measure(L"0", _ui.Body(), main.Width()).height;
  const float queueHeight = 2.0f * padding + headingHeight + (rows == 0 ? emptyLine : static_cast<float>(rows) * rowHeight);
  Rect queueArea;
  Rect bodyArea = main;
  if (landscape)
  {
    const float width = std::min(_ui.Pixels(QUEUE_WIDTH_MILLIMETERS), main.Width() * 0.4f);
    queueArea = {main.left + spacing, main.bottom - spacing - queueHeight, main.left + spacing + width, main.bottom - spacing};
  }
  else
  {
    queueArea = {main.left + spacing, main.bottom - spacing - queueHeight, main.right - spacing, main.bottom - spacing * 0.5f};
    bodyArea.bottom = queueArea.top - spacing * 0.5f;
  }
  m_layout.queue = queueArea;

  // The ships strip (SA.3), while the base has a ship: above the queue, a row a ship in landscape
  // and one row in portrait, whose heading counts the rest.
  std::optional<Rect> shipsArea;
  if (!_base.ships.empty())
  {
    const std::size_t shipRows = std::min<std::size_t>(_base.ships.size(), landscape ? 3 : 1);
    const float height = 2.0f * padding + headingHeight + static_cast<float>(shipRows) * rowHeight;
    shipsArea = Rect{queueArea.left, queueArea.top - spacing * 0.5f - height, queueArea.right, queueArea.top - spacing * 0.5f};
    if (!landscape)
    {
      bodyArea.bottom = shipsArea->top - spacing * 0.5f;
    }
  }
  m_layout.ships = shipsArea;

  // The sheet: in the rail's place on a tablet (D311) and wherever the middle is short of room (D440), beside the body in
  // landscape on a desktop, over the lower screen in portrait.
  std::optional<Rect> sheetArea;
  if (sheetOpen)
  {
    if (sheetOverRail)
    {
      sheetArea = railArea;
    }
    else if (landscape)
    {
      const float width = std::min(_ui.Pixels(SHEET_WIDTH_MILLIMETERS), main.Width() * SHEET_SHARE_OF_MAIN);
      sheetArea = Rect{main.right - spacing - width, main.top + spacing, main.right - spacing, main.bottom - spacing};
      bodyArea.right = sheetArea->left;
    }
    else
    {
      sheetArea =
        Rect{_area.left + spacing * 0.5f, topBar.bottom + spacing * 0.5f, _area.right - spacing * 0.5f, _area.bottom - spacing * 0.5f};
    }
  }
  m_layout.sheet = sheetArea;

  // The summary of the outpost: a panel at the upper left in landscape, a line under the bar otherwise.
  Rect summaryArea;
  if (landscape)
  {
    const float lineHeight = _ui.Measure(L"0", _ui.Body(), main.Width()).height;
    summaryArea = {main.left + spacing, main.top + spacing,
                   main.left + spacing + std::min(_ui.Pixels(QUEUE_WIDTH_MILLIMETERS), main.Width() * 0.4f),
                   main.top + spacing + 2.0f * padding + headingHeight + (_base.powerHeldTenths > 0 ? 5.0f : 4.0f) * lineHeight};
  }
  else
  {
    const float lineHeight = _ui.Measure(L"0", _ui.Body(), main.Width()).height;
    summaryArea = {main.left + spacing, main.top + spacing * 0.5f, main.right - spacing, main.top + spacing * 0.5f + lineHeight};
    bodyArea.top = summaryArea.bottom;
  }

  // Standing orders at rest (P-12, C-09): on the home base, one line names the standing answer to
  // unknown ships and opens it alone on the answer sheet, with no threat needed.
  std::wstring standing;
  if (m_offersSystem && _base.home)
  {
    if (const std::optional<AnswerOffer> offer = _orders.StandingOfferFor(CommonLogic::SituationKind::UnknownContactInbound);
        offer.has_value())
    {
      const auto chosen = std::ranges::find_if(offer->choices, [](const AnswerChoice& _choice) { return _choice.standing; });
      standing = chosen != offer->choices.end() ? chosen->name : std::wstring{};
    }
  }
  std::optional<Rect> standingArea;
  if (!standing.empty() && !landscape)
  {
    standingArea = Rect{summaryArea.left, summaryArea.bottom, summaryArea.right, summaryArea.bottom + target};
    bodyArea.top = standingArea->bottom;
  }

  // Inside the system screen, the owner's frame (D179, D180): the name and its stats at the upper
  // left, the queue and the ships as panels at the lower left, and the body between them and the rail.
  // In portrait the stats are the one line under the bar, and the panels a band above the rail.
  if (m_offersSystem)
  {
    const float queuePanel = QueuePanelHeight(_ui, _base, landscape);
    const float shipsPanel = ShipsPanelHeight(_ui, _base, landscape);
    if (landscape)
    {
      const float width = std::min(_ui.Pixels(QUEUE_WIDTH_MILLIMETERS), main.Width() * 0.3f);
      summaryArea = {main.left + spacing * 1.5f, main.top + spacing, main.left + spacing * 1.5f + width,
                     main.top + spacing + TitleHeight(_ui, _base)};
      if (!standing.empty())
      {
        standingArea = Rect{summaryArea.left, summaryArea.bottom, summaryArea.right, summaryArea.bottom + target};
      }
      queueArea = {main.left + spacing, main.bottom - spacing - queuePanel, main.left + spacing + width, main.bottom - spacing};
      shipsArea = Rect{queueArea.left, queueArea.top - spacing * 0.5f - shipsPanel, queueArea.right, queueArea.top - spacing * 0.5f};
      bodyArea.left = std::min(main.left + width * 0.6f, bodyArea.right - 1.0f);
      // The body reaches under the panels at the lower left, which are drawn over it, but never under the stats,
      // which are not: on a tablet's two panes it would hide their values.
      bodyArea.left = LeftClearOf(
        _ui, bodyArea,
        standingArea.has_value() ? Rect{summaryArea.left, summaryArea.top, summaryArea.right, standingArea->bottom} : summaryArea, spacing);
    }
    else
    {
      // One strip: the queue, and the ships beside it.
      const float strip = std::max(queuePanel, shipsPanel);
      const float split = main.left + (main.Width() - spacing) * 0.62f;
      queueArea = {main.left + spacing * 0.5f, main.bottom - spacing * 0.5f - strip, split, main.bottom - spacing * 0.5f};
      shipsArea = Rect{split + spacing * 0.5f, queueArea.top, main.right - spacing * 0.5f, queueArea.bottom};
      bodyArea.bottom = std::max(bodyArea.top + 1.0f, queueArea.top - spacing * 0.5f);
    }
    m_layout.queue = queueArea;
    m_layout.ships = shipsArea;
    m_layout.title = landscape ? std::optional<Rect>{summaryArea} : std::nullopt;
  }

  // The base is its station, and there is no other base screen (D308): the client gives every screen the table, or
  // does not start. Without one, nothing of the base is drawn.
  if (m_station != nullptr)
  {
    // In landscape the station stands to the right of the panels at the left: the stats, the queue and the ships.
    float clearRight = bodyArea.left;
    if (landscape)
    {
      clearRight = std::max({clearRight, summaryArea.right, queueArea.right, shipsArea.has_value() ? shipsArea->right : clearRight,
                             standingArea.has_value() ? standingArea->right : clearRight});
    }
    result.jump = ShowStation(_ui, _area, bodyArea, clearRight, _base);
    // A Mine or an Ice works tapped at home opens the ground, on the field it stands on (D440); where the station has no
    // ground, its sheet.
    if (const std::optional<std::uint32_t> works = std::exchange(m_tappedWorks, std::nullopt);
        works.has_value() && !OpenGroundAt(*works, _orders))
    {
      m_sheet.Open(*works);
    }
    result.redrawAfterMilliseconds = m_turn.NextFrameMilliseconds(m_clockMilliseconds);
    if (m_climbing)
    {
      result.redrawAfterMilliseconds =
        std::min(result.redrawAfterMilliseconds.value_or(STATION_FRAME_MILLISECONDS), STATION_FRAME_MILLISECONDS);
    }
    // D306: while a built Shield's glow is in view the screen draws fifteen frames a second for its drift, and every
    // frame while a strike on it is seen; neither without a clock to drift or age by.
    if (m_clockMilliseconds.has_value())
    {
      const std::optional<double> shield = SecondsToNextFrame(PaceOf(m_shieldStruck, true, m_shieldOnScreen && !m_reducedMotion));
      if (shield.has_value())
      {
        const std::int64_t due = std::max(STATION_FRAME_MILLISECONDS, static_cast<std::int64_t>(std::llround(*shield * 1000.0)));
        result.redrawAfterMilliseconds = std::min(result.redrawAfterMilliseconds.value_or(due), due);
      }
    }
    if (bodyArea.bottom < _area.bottom)
    {
      // The limb goes no lower than the body's area: below it, under the queue and the rail, the same sky as behind it.
      const Rect below = {_area.left, bodyArea.bottom, _area.right, _area.bottom};
      _ui.Draw().FillRect(below, theme.background);
      DrawStationSky(_ui, below, m_sky);
    }
  }
  // On a glide from the map the panels come in with the marks, over the last fifth of the approach, and going out they
  // leave over its first (C-20): the frame's bar and the rail stand throughout.
  const NeuronClient::DrawList::Mark panels = _ui.Draw().Here();
  if (m_offersSystem && founding)
  {
    // Only the frame's bar and rail stand, and one plain line where the stats are.
    m_layout.queue = {};
    m_layout.ships.reset();
    m_layout.title.reset();
    _ui.Label(summaryArea, std::format(L"Founding · ends {}", ClockText(*_base.foundingEnds, _base.now, _base.startSinceMonday)),
              _ui.Body(), theme.text);
  }
  else if (m_offersSystem)
  {
    if (landscape)
    {
      ShowTitle(_ui, summaryArea, _base);
    }
    else
    {
      ShowSummary(_ui, summaryArea, _base, true);
    }
    ShowShipsPanel(_ui, *shipsArea, _base);
    ShowQueuePanel(_ui, queueArea, _base);
    if (standingArea.has_value() && ShowStandingLine(_ui, *standingArea, standing))
    {
      Jump({RailJump::Kind::Standing, static_cast<std::uint32_t>(CommonLogic::SituationKind::UnknownContactInbound)});
    }
  }
  else
  {
    ShowSummary(_ui, summaryArea, _base, !landscape);
    ShowQueue(_ui, queueArea, _base);
    if (shipsArea.has_value())
    {
      ShowShips(_ui, *shipsArea, _base);
    }
  }
  if (m_handoff.has_value())
  {
    _ui.Draw().FadeSince(panels, std::clamp((m_handoff->share - 0.8f) / 0.2f, 0.0f, 1.0f));
  }
  if (const std::optional<RailJump> jump =
        sheetOverRail ? std::nullopt : m_rail.Show(_ui, railArea, _base, landscape ? RailForm::Column : RailForm::Strip);
      jump.has_value())
  {
    // On a planet screen of the system screen, a jump may land elsewhere: the system screen routes it.
    if (m_offersSystem)
    {
      result.jump = jump;
    }
    else
    {
      Jump(*jump);
    }
  }
  if (!m_offersSystem)
  {
    ShowTopBar(_ui, topBar, _base);
  }

  const std::optional<std::uint32_t> sheetSite = m_sheet.Site();
  const std::optional<std::uint32_t> answering = m_answer.Situation();
  const std::optional<CommonLogic::SituationKind> standingKind = m_answer.StandingKind();
  const std::optional<std::uint32_t> offering = m_offer.Opportunity();
  const std::optional<SendRequest> sending = m_send.Request();
  const std::optional<std::uint32_t> requesting = m_request.Request();
  if (sheetArea.has_value() && sheetSite.has_value())
  {
    const std::uint32_t site = *sheetSite;
    const std::vector<SiteOffer> offers = _orders.Offers(site);
    // A built Shipyard's sheet offers its ships too (SA.3).
    const bool shipyard = site < _base.sites.size() && _base.sites[site].kind == ModuleKind::Shipyard;
    const std::vector<ShipOffer> ships = shipyard ? _orders.ShipOffers() : std::vector<ShipOffer>{};
    // And a built Lab's, its research (ADR-031).
    const bool lab = site < _base.sites.size() && _base.sites[site].kind == ModuleKind::Lab;
    const std::vector<ResearchOffer> research = lab ? _orders.ResearchOffers() : std::vector<ResearchOffer>{};
    const SiteSheetResult sheet = m_sheet.Show(_ui, *sheetArea, _base, offers, ships, research);
    result.refused = sheet.startResearch || sheet.cancelResearch || sheet.orderShip || sheet.orderParts || sheet.cancelShip ||
                     sheet.enqueue || sheet.cancel || sheet.setRun;
    bool leaves = sheet.close;
    if (sheet.setRun.has_value() && _orders.SetRun(site, *sheet.setRun))
    {
      result.queued = true;
    }
    if (sheet.startResearch.has_value() && _orders.StartResearch(*sheet.startResearch))
    {
      result.queued = true;
    }
    if (sheet.cancelResearch.has_value() && _orders.CancelResearch(*sheet.cancelResearch))
    {
      result.queued = true;
    }
    if (sheet.orderShip.has_value() && _orders.OrderShip(*sheet.orderShip))
    {
      result.queued = true;
    }
    if (sheet.orderParts && _orders.OrderParts())
    {
      result.queued = true;
    }
    if (sheet.cancelShip.has_value() && _orders.CancelShip(*sheet.cancelShip))
    {
      result.queued = true;
    }
    if (sheet.enqueue.has_value())
    {
      result.queued = _orders.Enqueue(site, *sheet.enqueue);
      leaves = leaves || result.queued;
    }
    if (sheet.cancel.has_value() && _orders.CancelAt(site, *sheet.cancel))
    {
      result.queued = true;
      leaves = true;
    }
    if (leaves)
    {
      // A sheet the ground opened for a works' next level goes back to the ground (D440).
      const bool fromGround = m_groundSite == site;
      m_sheet.Close();
      m_selected.reset();
      if (fromGround)
      {
        static_cast<void>(OpenGroundAt(site, _orders));
      }
    }
    // The works' Ground tab (D417): the ground, on the field the works stands on.
    if (sheet.ground && !OpenGroundAt(site, _orders))
    {
      OpenGround();
    }
  }
  else if (sheetArea.has_value() && answering.has_value())
  {
    const std::uint32_t situation = *answering;
    const std::optional<AnswerOffer> offer = _orders.AnswerOfferFor(situation);
    if (!offer.has_value())
    {
      // Answered, ended, or no longer the seat's to answer: the sheet has nothing to ask.
      m_answer.Close();
    }
    else
    {
      const AnswerSheetResult sheet = m_answer.Show(_ui, *sheetArea, _base, *offer);
      result.refused = sheet.answer || sheet.standing;
      if (sheet.answer.has_value() && _orders.Answer(situation, *sheet.answer))
      {
        result.queued = true;
        m_answer.Close();
      }
      if (sheet.standing.has_value() && _orders.Standing(situation, *sheet.standing))
      {
        result.queued = true;
      }
      if (sheet.close)
      {
        m_answer.Close();
      }
    }
  }
  else if (sheetArea.has_value() && standingKind.has_value())
  {
    const std::optional<AnswerOffer> offer = _orders.StandingOfferFor(*standingKind);
    if (!offer.has_value())
    {
      m_answer.Close();
    }
    else
    {
      const AnswerSheetResult sheet = m_answer.Show(_ui, *sheetArea, _base, *offer);
      result.refused = sheet.answer || sheet.standing;
      if (sheet.standing.has_value() && _orders.SetStanding(*sheet.standing))
      {
        result.queued = true;
        m_answer.Close();
      }
      if (sheet.close)
      {
        m_answer.Close();
      }
    }
  }
  else if (sheetArea.has_value() && offering.has_value())
  {
    const std::uint32_t opportunity = *offering;
    const std::optional<OpportunityCard> card = _orders.OpportunityCardFor(opportunity);
    if (!card.has_value())
    {
      m_offer.Close();
    }
    else
    {
      const OfferSheetResult sheet = m_offer.Show(_ui, *sheetArea, _base, *card);
      result.refused = sheet.answer.has_value();
      if (sheet.answer.has_value() && _orders.AnswerOpportunity(opportunity, *sheet.answer))
      {
        result.queued = true;
        m_offer.Close();
      }
      if (sheet.close)
      {
        m_offer.Close();
      }
    }
  }
  else if (sheetArea.has_value() && requesting.has_value())
  {
    const std::uint32_t request = *requesting;
    const std::optional<RequestCard> card = _orders.RequestCardFor(request);
    if (!card.has_value())
    {
      m_request.Close();
    }
    else
    {
      const RequestSheetResult sheet = m_request.Show(_ui, *sheetArea, _base, *card);
      result.refused = sheet.send || sheet.refuse || sheet.grant;
      if ((sheet.send.has_value() && _orders.SendForRequest(request, *sheet.send)) ||
          (sheet.refuse && _orders.AnswerRequest(request, CommonLogic::RequestAnswer::Refused)) ||
          (sheet.grant && _orders.AnswerRequest(request, CommonLogic::RequestAnswer::Granted)))
      {
        result.queued = true;
        m_request.Close();
      }
      else if (sheet.alterShip.has_value())
      {
        // Alter opens the drafted ship's send sheet; what it sends answers the request (D243).
        OpenSend(*sheet.alterShip);
        m_sendAnswers = request;
      }
      else if (sheet.alterPlan.has_value() && _base.plan.has_value())
      {
        // Alter on a project opens the colony's plan sheet with it; the plan it sends answers the request (SB.9).
        m_request.Close();
        m_plan.OpenAnswering(*_base.plan, *sheet.alterPlan, request);
      }
      if (sheet.close)
      {
        m_request.Close();
      }
    }
  }
  else if (sheetArea.has_value() && m_plan.IsOpen())
  {
    // A governed colony's plan (SB.9): sent whole to its governor.
    if (!_base.plan.has_value())
    {
      m_plan.Close();
    }
    else
    {
      const PlanSheetResult sheet = m_plan.Show(_ui, *sheetArea, *_base.plan, _orders.PlanLands());
      result.refused = sheet.send.has_value();
      if (sheet.send.has_value() && SendPlan(_orders, *sheet.send, m_plan.Answering()))
      {
        result.queued = true;
        m_plan.Close();
      }
      if (sheet.close)
      {
        m_plan.Close();
      }
    }
  }
  else if (sheetArea.has_value() && m_supply.IsOpen())
  {
    // Home's supply rule (SB.4, ADR-057): sent to its own region.
    if (!_base.supply.has_value())
    {
      m_supply.Close();
    }
    else
    {
      const SupplySheetResult sheet = m_supply.Show(_ui, *sheetArea, *_base.supply, _orders.SupplyRuleLands());
      result.refused = sheet.send.has_value();
      if (sheet.send.has_value() && _orders.SetSupplyRule(sheet.send->keepDays, sheet.send->sendTo))
      {
        result.queued = true;
        m_supply.Close();
      }
      if (sheet.close)
      {
        m_supply.Close();
      }
    }
  }
  else if (sheetArea.has_value() && m_guards.IsOpen())
  {
    // What home's guard ships do by themselves (D433, ADR-100): sent to its own region.
    if (!_base.guards.has_value())
    {
      m_guards.Close();
    }
    else
    {
      const GuardSheetResult sheet = m_guards.Show(_ui, *sheetArea, *_base.guards, _orders.GuardOrdersLand());
      result.refused = sheet.send.has_value();
      if (sheet.send.has_value() && _orders.SetGuardOrders(*sheet.send))
      {
        result.queued = true;
        m_guards.Close();
      }
      if (sheet.close)
      {
        m_guards.Close();
      }
    }
  }
  else if (sheetArea.has_value() && m_board.IsOpen())
  {
    // The board (Game/Station-Work.md): a row it opens goes to its site's sheet, on that module's next level.
    const std::vector<BoardRow> boardRows = _orders.Board();
    const BoardSheetResult sheet = m_board.Show(_ui, *sheetArea, _base, boardRows);
    if (sheet.open.has_value())
    {
      m_board.Close();
      if (sheet.open->site != WALLS)
      {
        m_selected = sheet.open->site;
      }
      m_sheet.Open(sheet.open->site, sheet.open->kind);
    }
    if (sheet.ground)
    {
      OpenGround();
    }
    if (sheet.close)
    {
      m_board.Close();
    }
  }
  else if (sheetArea.has_value() && sending.has_value())
  {
    const std::vector<SendOption> options = _orders.SendOptions(*sending);
    const SendSheetResult sheet = m_send.Show(_ui, *sheetArea, _base, options, _orders.sendThrusts);
    result.refused = sheet.send.has_value();
    if (sheet.send.has_value() &&
        _orders.SendShip(sheet.send->ship, sheet.send->to, sheet.send->errand,
                         sheet.send->temperament.value_or(CommonLogic::Temperament::Steady), sheet.send->thrustMilliG))
    {
      result.queued = true;
      m_send.Close();
      if (m_sendAnswers.has_value())
      {
        static_cast<void>(_orders.AnswerRequest(*m_sendAnswers, CommonLogic::RequestAnswer::Sent));
        m_sendAnswers.reset();
      }
    }
    if (sheet.close)
    {
      m_send.Close();
    }
  }
  result.refused = result.refused && !result.queued;
  result.sheetOpen = m_sheet.Site().has_value() || m_answer.IsOpen() || m_offer.Opportunity().has_value() ||
                     m_request.Request().has_value() || m_send.Request().has_value() || m_plan.IsOpen() || m_supply.IsOpen() ||
                     m_guards.IsOpen() || m_board.IsOpen() || m_ground.IsOpen();
  if (m_offersSystem)
  {
    result.system = WentOut(_ui);
  }
  result.pulsing = m_pulsing;
  // D306: the glide to the Dock and a ship leaving or arriving are drawn at the display's pace, then the view rests. A
  // tap on this frame may have opened the Ships panel or a ship's send sheet, so this is asked last.
  if (m_station != nullptr && m_clockMilliseconds.has_value() &&
      (m_glide != (AtDock() ? 1.0 : 0.0) || !m_shipMoves.empty() || m_reachSince.has_value()))
  {
    result.redrawAfterMilliseconds = STATION_FRAME_MILLISECONDS;
  }
  return result;
}

void BaseScreen::ShowGround(NeuronClient::Ui& _ui, const Rect& _area, const BaseSnapshot& _base, const GroundView& _ground,
                            const BaseOrders& _orders, BaseScreenResult& _result)
{
  // The next level of the works on the field selected, as its own sheet would offer it.
  std::optional<SiteOffer> upgrade;
  const auto selected =
    std::ranges::find_if(_ground.fields, [this](const GroundField& _field) { return _field.index == m_ground.Field(); });
  const std::optional<GroundWorks> works = selected != _ground.fields.end() ? selected->works : std::nullopt;
  if (works.has_value() && works->site >= 0)
  {
    const std::vector<SiteOffer> offers = _orders.Offers(static_cast<std::uint32_t>(works->site));
    const auto offer = std::ranges::find(offers, works->kind, &SiteOffer::kind);
    upgrade = offer != offers.end() ? std::optional<SiteOffer>{*offer} : std::nullopt;
  }
  const GroundSheetResult sheet = m_ground.Show(_ui, _area, _base, _ground, upgrade, m_station);
  _result.queued = (sheet.act.has_value() && _orders.GroundAct(sheet.act->field, sheet.act->action)) ||
                   (sheet.upgrade.has_value() && upgrade.has_value() && _orders.Enqueue(*sheet.upgrade, upgrade->kind));
  _result.refused = (sheet.act.has_value() || sheet.upgrade.has_value()) && !_result.queued;
  if (sheet.works.has_value())
  {
    // The works' own sheet, on the build queued there, over the station; closed, it goes back to the ground.
    const std::uint32_t site = *sheet.works;
    m_ground.Close();
    m_selected = site;
    m_groundSite = site;
    m_sheet.Open(site, site < _base.sites.size() ? _base.sites[site].kind : std::nullopt);
  }
  // A pinch out goes up to the station, as the way back does.
  if (sheet.close || WentOut(_ui).has_value())
  {
    m_ground.Close();
  }
  _result.sheetOpen = m_sheet.Site().has_value() || m_ground.IsOpen();
}

std::optional<OutToSystem> BaseScreen::WentOut(const NeuronClient::Ui& _ui) noexcept
{
  // D165: the base has one zoom, so a pinch that closes past PINCH_OUT_TO_SYSTEM_SHARE of where it
  // started, or the wheel turned towards the player, is a pinch out past its widest. It goes out once
  // a gesture, and never scales the base on the way.
  std::optional<OutToSystem> out;
  for (const NeuronClient::InputEvent& event : _ui.WorldInput())
  {
    switch (event.kind)
    {
    case NeuronClient::InputKind::Press:
    case NeuronClient::InputKind::PanEnd:
    case NeuronClient::InputKind::Cancel:
      m_pinchShare = 1.0f;
      m_wentOut = false;
      break;
    case NeuronClient::InputKind::Pinch:
      m_pinchShare *= event.pinchScale > 0.0f ? event.pinchScale : 1.0f;
      if (!m_wentOut && m_pinchShare <= PINCH_OUT_TO_SYSTEM_SHARE)
      {
        m_wentOut = true;
        out = OutToSystem{OutGesture::Pinch, event.timeMilliseconds};
      }
      break;
    case NeuronClient::InputKind::Wheel:
      // Notches count within one turn of the wheel: after WHEEL_GESTURE_QUIET_MILLISECONDS with none,
      // the count starts again (M32). A notch whose time is not known is taken as the same turn.
      if (event.timeMilliseconds > 0 && m_wheelMilliseconds > 0 &&
          event.timeMilliseconds - m_wheelMilliseconds > NeuronClient::WHEEL_GESTURE_QUIET_MILLISECONDS)
      {
        m_wheelNotches = 0.0f;
      }
      m_wheelMilliseconds = event.timeMilliseconds;
      if (event.wheelNotches > 0.0f)
      {
        m_wheelNotches = 0.0f;
        break;
      }
      m_wheelNotches -= event.wheelNotches;
      if (m_wheelNotches >= WHEEL_OUT_TO_SYSTEM_NOTCHES)
      {
        m_wheelNotches = 0.0f;
        out = OutToSystem{OutGesture::Wheel, event.timeMilliseconds};
      }
      break;
    case NeuronClient::InputKind::Tap:
    case NeuronClient::InputKind::LongPress:
    case NeuronClient::InputKind::PanStart:
    case NeuronClient::InputKind::Pan:
    case NeuronClient::InputKind::Twist:
    case NeuronClient::InputKind::Tilt:
    case NeuronClient::InputKind::TwoFingersUp:
    case NeuronClient::InputKind::KeyDown:
    case NeuronClient::InputKind::KeyUp:
      break;
    }
  }
  return out;
}

void BaseScreen::ShowTopBar(NeuronClient::Ui& _ui, const Rect& _bar, const BaseSnapshot& _base)
{
  const NeuronClient::Theme& theme = _ui.Colors();
  const float spacing = _ui.SpacingPixels();
  const float target = _ui.TargetPixels();
  _ui.Draw().FillGradient(_bar, theme.panel, 0.7f);
  _ui.Draw().FillRect({_bar.left, _bar.bottom - 1.0f, _bar.right, _bar.bottom}, theme.mutedText.WithAlpha(0.28f));

  const TextStyle bold = BoldBody(_ui);
  const TextStyle regular = OneLine(_ui);
  const float lineHeight = _ui.Measure(L"0", regular, _bar.Width()).height;
  const bool twoRows = _bar.Height() > 1.8f * target;
  const Rect firstRow = {_bar.left + spacing, _bar.top, _bar.right - spacing, twoRows ? _bar.top + target : _bar.bottom};

  // The time alone, with the day of the run under it, as the top bar counts it.
  const std::wstring clock = ClockTimeText(_base.now, _base.startSinceMonday);
  const std::wstring dayText = std::format(L"day {}", RunDay(_base.now, _base.startSinceMonday));
  // A pixel or two over the measure, so that trailing text is never cut to "…" by rounding.
  const float clockWidth = std::max(_ui.Measure(clock, bold, _bar.Width()).width, _ui.Measure(dayText, regular, _bar.Width()).width) + 2.0f;
  const float clockRight = firstRow.right;
  const float textTop = firstRow.Center().y - lineHeight;
  TextStyle boldRight = bold;
  boldRight.align = NeuronClient::TextAlign::Trailing;
  TextStyle regularRight = regular;
  regularRight.align = NeuronClient::TextAlign::Trailing;
  _ui.LabelLine({clockRight - clockWidth, textTop, clockRight, textTop + lineHeight}, clock, boldRight, theme.text);
  _ui.LabelLine({clockRight - clockWidth, textTop + lineHeight, clockRight, textTop + 2.0f * lineHeight}, dayText, regularRight,
                theme.mutedText);

  // The place, and what it is.
  const float placeRight = clockRight - clockWidth - spacing;
  Rect poolArea;
  if (twoRows)
  {
    _ui.LabelLine({firstRow.left, textTop, placeRight, textTop + lineHeight}, _base.place, bold, theme.text);
    _ui.LabelLine({firstRow.left, textTop + lineHeight, placeRight, textTop + 2.0f * lineHeight}, _base.placeLine, regular,
                  theme.mutedText);
    poolArea = {_bar.left + spacing, firstRow.bottom, _bar.right - spacing, _bar.bottom - spacing * 0.5f};
  }
  else
  {
    const float placeWidth = std::min(placeRight - firstRow.left, std::max(_ui.Measure(_base.place, bold, _bar.Width()).width,
                                                                           _ui.Measure(_base.placeLine, regular, _bar.Width()).width));
    _ui.LabelLine({firstRow.left, textTop, firstRow.left + placeWidth, textTop + lineHeight}, _base.place, bold, theme.text);
    _ui.LabelLine({firstRow.left, textTop + lineHeight, firstRow.left + placeWidth, textTop + 2.0f * lineHeight}, _base.placeLine, regular,
                  theme.mutedText);
    poolArea = {firstRow.left + placeWidth + spacing * 2.0f, firstRow.Center().y - target * 0.5f, placeRight,
                firstRow.Center().y + target * 0.5f};
  }
  ShowPool(_ui, poolArea, _base);
}

void BaseScreen::ShowPool(NeuronClient::Ui& _ui, const Rect& _area, const BaseSnapshot& _base)
{
  // The pool (D21, D45), right-aligned in _area: each good's amount, its limit and its rate, then
  // whether it is live or how old the report is (D81). Pieces that do not fit are left out from the
  // rate inwards, never the age.
  const NeuronClient::Theme& theme = _ui.Colors();
  const float spacing = _ui.SpacingPixels();
  const TextStyle bold = BoldBody(_ui);
  const TextStyle regular = OneLine(_ui);
  const float lineHeight = _ui.Measure(L"0", regular, _area.Width()).height;
  const float top = _area.Center().y - lineHeight * 0.5f;
  const float sign = lineHeight * 0.75f;

  const bool live = !_base.pool.reportedAt.has_value();
  const std::wstring ageWord =
    live ? std::wstring(L"LIVE") : std::format(L"Reported {} ago", DurationText(_base.now - *_base.pool.reportedAt));
  const float ageWidth = _ui.Measure(ageWord, bold, _area.Width()).width + sign * 1.6f + spacing;

  struct Piece
  {
    std::wstring amount;
    std::wstring limit;
    std::wstring rate;
    bool materials = true;
  };
  const std::array<Piece, 2> pieces = {
    Piece{UnitsText(_base.pool.materials.amountTenths), L"/ " + UnitsText(_base.pool.materials.limitTenths),
          RateText(_base.pool.materials.ratePerDayTenths), true},
    Piece{UnitsText(_base.pool.propellant.amountTenths), L"/ " + UnitsText(_base.pool.propellant.limitTenths),
          RateText(_base.pool.propellant.ratePerDayTenths), false}};
  const auto widthOf = [&](const Piece& _piece, bool _withRate)
  {
    float width = sign + spacing * 0.5f + _ui.Measure(_piece.amount, bold, _area.Width()).width + spacing * 0.5f +
                  _ui.Measure(_piece.limit, regular, _area.Width()).width;
    if (_withRate)
    {
      width += spacing * 0.5f + _ui.Measure(_piece.rate, regular, _area.Width()).width;
    }
    return width + spacing * 1.5f;
  };
  bool withRate = true;
  float total = ageWidth + widthOf(pieces[0], true) + widthOf(pieces[1], true);
  if (total > _area.Width())
  {
    withRate = false;
    total = ageWidth + widthOf(pieces[0], false) + widthOf(pieces[1], false);
  }

  float x = std::max(_area.left, _area.right - total);
  for (const Piece& piece : pieces)
  {
    const Point center = {x + sign * 0.5f, top + lineHeight * 0.5f};
    if (piece.materials)
    {
      DrawMaterialsSign(_ui.Draw(), center, sign, theme.text);
    }
    else
    {
      DrawPropellantSign(_ui.Draw(), center, sign, theme.text);
    }
    x += sign + spacing * 0.5f;
    const float amountWidth = _ui.Measure(piece.amount, bold, _area.Width()).width;
    _ui.LabelLine({x, top, x + amountWidth + 1.0f, top + lineHeight}, piece.amount, bold, theme.text);
    x += amountWidth + spacing * 0.5f;
    const float limitWidth = _ui.Measure(piece.limit, regular, _area.Width()).width;
    _ui.LabelLine({x, top, x + limitWidth + 1.0f, top + lineHeight}, piece.limit, regular, theme.mutedText);
    x += limitWidth;
    if (withRate)
    {
      x += spacing * 0.5f;
      const float rateWidth = _ui.Measure(piece.rate, regular, _area.Width()).width;
      _ui.LabelLine({x, top, x + rateWidth + 1.0f, top + lineHeight}, piece.rate, regular, theme.mutedText);
      x += rateWidth;
    }
    x += spacing * 1.5f;
  }

  // Live: a filled disc and the word, in the accent. Reported: a ring and the age, muted.
  const Color ageColor = live ? theme.accent : theme.mutedText;
  const Rect chip = {x - spacing * 0.5f, top - lineHeight * 0.2f, x + ageWidth - spacing * 0.5f, top + lineHeight * 1.2f};
  _ui.Draw().StrokeRect(chip, ageColor.WithAlpha(0.6f), 1.0f, chip.Height() * 0.5f);
  // LIVE's dot is yellow and pulses slowly (D201); the word and the chip stay as they were.
  _ui.DrawGlyph(live ? NeuronClient::Glyph::Disc : NeuronClient::Glyph::Ring,
                {x + spacing * 0.2f, top + (lineHeight - sign) * 0.5f, x + spacing * 0.2f + sign * 0.8f, top + (lineHeight + sign) * 0.5f},
                live ? theme.needs.WithAlpha(PulseOpacity(m_pulseSeconds)) : ageColor);
  m_pulsing = m_pulsing || live;
  _ui.LabelLine({x + sign * 1.4f, top, chip.right, top + lineHeight}, ageWord, bold, ageColor);
}

void BaseScreen::ShowSummary(NeuronClient::Ui& _ui, const Rect& _area, const BaseSnapshot& _base, bool _oneLine)
{
  const NeuronClient::Theme& theme = _ui.Colors();
  const std::wstring sites = std::format(L"{} of {} used", _base.SitesUsed(), _base.sites.size());
  const std::wstring staff = std::format(L"{} of {}", _base.staffNeeded, _base.staffHoused);
  std::wstring light;
  std::wstring lightLabel;
  if (!_base.nearPlaces.empty())
  {
    lightLabel = L"Light to " + _base.nearPlaces.front().name;
    light = DurationText(_base.nearPlaces.front().light);
  }
  const bool placeMarked = m_markPlace.has_value() && *m_markPlace == 0;

  if (_oneLine)
  {
    // Under the system screen's bar, which names no place, the line starts with the outpost's. Where the line is wider
    // than its room, it gives up its last parts whole rather than end in a cut word.
    std::vector<std::wstring> parts;
    if (m_offersSystem)
    {
      parts.push_back(_base.place);
    }
    parts.push_back(std::format(L"Command {}", _base.commandLevel));
    if (_base.pool.reportedAt.has_value())
    {
      parts.push_back(DurationText(_base.now - *_base.pool.reportedAt) + L" old");
    }
    parts.push_back(std::format(L"sites {}/{}", _base.SitesUsed(), _base.sites.size()));
    parts.push_back(std::format(L"staff {}/{}", _base.staffNeeded, _base.staffHoused));
    if (!light.empty())
    {
      parts.push_back(std::format(L"{} {}", _base.nearPlaces.front().name, light));
    }
    const auto join = [&parts]()
    {
      std::wstring line;
      for (const std::wstring& part : parts)
      {
        line += line.empty() ? part : L" · " + part;
      }
      return line;
    };
    std::wstring line = join();
    while (parts.size() > 1 && _ui.Measure(line, OneLine(_ui), std::numeric_limits<float>::max()).width > _area.Width())
    {
      parts.pop_back();
      line = join();
    }
    _ui.LabelLine(_area, line, OneLine(_ui), placeMarked ? theme.accent : theme.mutedText);
    // The line opens the board, which shows what holds the sites and the staff (Game/Station-Work.md).
    if (_base.foundingEnds == std::nullopt && _ui.Area(NeuronClient::MakeId("base-board"), _area))
    {
      OpenBoard();
    }
    return;
  }

  _ui.Panel(_area, false);
  const float padding = _ui.Pixels(PANEL_PADDING_MILLIMETERS);
  const Rect inner = _area.Inflated(-padding);
  const TextStyle bold = BoldBody(_ui);
  const TextStyle regular = OneLine(_ui);
  const float lineHeight = _ui.Measure(L"0", regular, inner.Width()).height;
  float y = inner.top;
  std::wstring heading = _base.place + L" outpost";
  std::ranges::transform(heading, heading.begin(), [](wchar_t _c) { return static_cast<wchar_t>(std::towupper(_c)); });
  _ui.LabelLine({inner.left, y, inner.right, y + lineHeight * 1.5f}, heading, bold, theme.mutedText);
  y += lineHeight * 1.5f;
  TextStyle right = bold;
  right.align = NeuronClient::TextAlign::Trailing;
  const auto row = [&](std::wstring_view _label, std::wstring_view _value, bool _marked)
  {
    if (_marked)
    {
      _ui.Draw().StrokeRect({inner.left - padding * 0.5f, y, inner.right + padding * 0.5f, y + lineHeight}, theme.accent, 2.0f,
                            _ui.Pixels(0.5));
    }
    _ui.LabelLine({inner.left, y, inner.right, y + lineHeight}, _label, regular, theme.mutedText);
    _ui.LabelLine({inner.left, y, inner.right, y + lineHeight}, _value, right, theme.text);
    y += lineHeight;
  };
  row(L"Command", std::format(L"level {}", _base.commandLevel), false);
  const float budgets = y;
  row(L"Build sites", sites, false);
  row(L"Staffing", staff, false);
  if (_base.foundingEnds == std::nullopt && _ui.Area(NeuronClient::MakeId("base-board"), {inner.left, budgets, inner.right, y}))
  {
    OpenBoard();
  }
  // Where the station stands on its ground, the power opens the ground (C-61).
  if (_base.powerHeldTenths > 0)
  {
    const float power = y;
    // It opens the ground, so it carries the chevron the standing orders' line does (D313, D417).
    const std::wstring_view opens = _base.foundingEnds == std::nullopt ? L" ›" : L"";
    row(L"Power", std::format(L"{} / {}{}", UnitsText(_base.powerUsedTenths), UnitsText(_base.powerHeldTenths), opens), false);
    if (_base.foundingEnds == std::nullopt && _ui.Area(NeuronClient::MakeId("base-ground"), {inner.left, power, inner.right, y}))
    {
      OpenGround();
    }
  }
  if (!light.empty())
  {
    row(lightLabel, light, placeMarked);
  }
}

BaseScreen::SiteWords BaseScreen::WordsOf(const NeuronClient::Ui& _ui, const BaseSnapshot& _base, std::uint32_t _site) const
{
  const NeuronClient::Theme& theme = _ui.Colors();
  const BaseSite& held = _base.sites[_site];
  const BaseQueueEntry* queued = _base.QueuedOn(_site);
  SiteWords words{{}, {}, theme.mutedText};
  if (m_offersSystem)
  {
    // The owner's mockup (D179): the label beside the mark says its name and level; a free site "Build site 04".
    const FacilityState state = FacilityStateOf(_base, _site);
    if (queued == nullptr && state == FacilityState::OutputLost)
    {
      words.status = FacilityStatusText(state);
      words.statusColor = theme.warning;
    }
    if (held.kind.has_value())
    {
      words.name = std::format(L"{}  LV {}", ModuleLabel(*held.kind), held.level);
    }
    else if (queued != nullptr)
    {
      words.name = std::format(L"{}  LV {}", ModuleLabel(queued->kind), queued->level);
    }
    else
    {
      words.name = std::format(L"Build site {:02}", _site + 1);
    }
  }
  else if (held.kind.has_value() && MarkStateOf(held.level) == ModuleMarkState::NotBuilt)
  {
    words.name = NotBuiltText(*held.kind);
  }
  else if (held.kind.has_value())
  {
    words.name = ModuleLevelName(*held.kind, held.level);
  }
  else
  {
    words.name = queued != nullptr ? ModuleLevelName(queued->kind, queued->level) : std::wstring(L"+ Build");
  }
  // A works whose run has ended says so on every screen: it makes nothing until a run is set (D378).
  if (queued == nullptr && FacilityStateOf(_base, _site) == FacilityState::Idle)
  {
    words.status = FacilityStatusText(FacilityState::Idle);
    words.statusColor = theme.needs;
  }
  if (queued != nullptr)
  {
    // Only the job under way has the time it has left under its label; one that waits says it is queued (D201).
    if (QueueMarkOn(_base, _site).ring)
    {
      const std::optional<std::wstring> upgradeTo =
        held.kind.has_value() ? std::optional<std::wstring>{ModuleLevelName(queued->kind, queued->level)} : std::nullopt;
      words.status = TimeLeftText(upgradeTo, queued->finishes - _base.now);
      words.statusColor = theme.accent;
    }
    else
    {
      words.status = L"queued";
    }
  }
  AddOrderWords(_ui, _base, _site, words);
  return words;
}

void BaseScreen::AddOrderWords(const NeuronClient::Ui& _ui, const BaseSnapshot& _base, std::uint32_t _site, SiteWords& _words)
{
  if (const SentBuild* sent = _base.SentFor(_site); sent != nullptr)
  {
    // What was sent, and when it lands: nothing here says it is done before the outpost does (D464).
    _words.status = sent->cancels ? std::wstring(L"Cancel sent") : std::format(L"{} sent", ModuleLabel(sent->kind));
    if (!sent->SoonHeard(_base.now))
    {
      _words.status += L" · " + SentText(sent->lands, sent->known, _base.now, _base.startSinceMonday);
    }
    _words.statusColor = _ui.Colors().motion;
  }
  else if (const RefusedBuild* refused = _base.RefusedOn(_site); refused != nullptr && _base.QueuedOn(_site) == nullptr)
  {
    _words.status = std::format(L"{} was not built", ModuleLabel(refused->kind));
    _words.statusColor = _ui.Colors().needs;
  }
}

void BaseScreen::DrawOrderBadge(NeuronClient::Ui& _ui, const BaseSnapshot& _base, std::uint32_t _site, Point _at, float _mark) const
{
  const bool sent = _base.SentFor(_site) != nullptr;
  if (!sent && (_base.RefusedOn(_site) == nullptr || _base.QueuedOn(_site) != nullptr))
  {
    return;
  }
  const NeuronClient::Theme& theme = _ui.Colors();
  const Color ink = sent ? theme.motion : theme.needs;
  const float badge = std::max(_mark * 0.42f, _ui.Body().emPixels * 0.42f);
  const Point at = {_at.x - _mark * 0.78f, _at.y + _mark * 0.7f};
  _ui.Draw().FillCircle(at, badge * 1.3f, theme.background);
  _ui.Draw().StrokeCircle(at, badge * 1.3f, 1.0f, ink);
  _ui.DrawGlyph(sent ? NeuronClient::Glyph::Arrow : NeuronClient::Glyph::Triangle,
                {at.x - badge * 0.8f, at.y - badge * 0.8f, at.x + badge * 0.8f, at.y + badge * 0.8f}, ink);
}

void BaseScreen::DrawSiteMark(NeuronClient::Ui& _ui, const BaseSnapshot& _base, std::uint32_t _site, Point _at, float _mark,
                              float _lineHeight, bool _badge)
{
  const NeuronClient::Theme& theme = _ui.Colors();
  const BaseSite& held = _base.sites[_site];
  const BaseQueueEntry* queued = _base.QueuedOn(_site);
  TextStyle boldCenter = BoldBody(_ui);
  boldCenter.align = NeuronClient::TextAlign::Center;

  // The mark: a dark disc in an accent ring for a module, a dashed ring with a "+" for a free site.
  if (m_selected == _site)
  {
    _ui.Draw().FillGlow(_at, _mark * 1.8f, theme.accent.WithAlpha(0.35f));
    _ui.Draw().StrokeCircle(_at, _mark * 1.35f, 2.0f, theme.accent);
  }
  if (m_offersSystem)
  {
    // The owner's mockup (D179), its marks shaped by family (ADR-047): the shape says what stands on the
    // site, its fill and edge what state it is in; a free site a faint dashed outline with a "+".
    const FacilityState state = FacilityStateOf(_base, _site);
    const std::optional<ModuleKind> shown = held.kind.has_value() ? held.kind
                                            : queued != nullptr   ? std::optional<ModuleKind>{queued->kind}
                                                                  : std::nullopt;
    DrawFacilityMark(_ui, shown, state, _at, _mark * 1.05f);
    if (_badge && held.kind.has_value() && MarkStateOf(held.level) == ModuleMarkState::Built)
    {
      // With no label to say "LV 2", the level in a small disc at the upper right, as the developer's view has it (D304).
      const float badge = std::max(_mark * 0.36f, _lineHeight * 0.5f);
      const Point badgeAt = {_at.x + _mark * 0.82f, _at.y - _mark * 0.82f};
      _ui.Draw().FillCircle(badgeAt, badge, theme.accent);
      _ui.LabelLine({badgeAt.x - badge, badgeAt.y - _lineHeight * 0.5f, badgeAt.x + badge, badgeAt.y + _lineHeight * 0.5f},
                    std::to_wstring(held.level), boldCenter, theme.accentText);
    }
  }
  else if (held.kind.has_value() && MarkStateOf(held.level) == ModuleMarkState::NotBuilt)
  {
    // A module that is not built (D201): a dashed circle, its sign faint, a small "+".
    _ui.Draw().FillCircle(_at, _mark, theme.background.WithAlpha(0.55f));
    DrawDashedRing(_ui.Draw(), _at, _mark, 2.0f, theme.mutedText, 14);
    DrawModuleSign(_ui.Draw(), *held.kind, _at, _mark * 0.95f, theme.text.WithAlpha(NOT_BUILT_SIGN_OPACITY));
    const float plus = std::max(_mark * 0.3f, _lineHeight * 0.4f);
    const Point plusAt = {_at.x + _mark * 0.74f, _at.y - _mark * 0.74f};
    _ui.Draw().FillCircle(plusAt, plus, theme.raised);
    _ui.Draw().StrokeCircle(plusAt, plus, 1.0f, theme.accent);
    DrawPlus(_ui.Draw(), plusAt, plus * 1.1f, 1.5f, theme.accent);
  }
  else if (held.kind.has_value())
  {
    _ui.Draw().FillCircle({_at.x, _at.y + _mark * 0.18f}, _mark * 1.05f, Color{0.0f, 0.0f, 0.0f, 0.35f});
    _ui.Draw().FillCircle(_at, _mark, theme.background);
    _ui.Draw().StrokeCircle(_at, _mark, 2.0f, theme.accent);
    DrawModuleSign(_ui.Draw(), *held.kind, _at, _mark * 0.95f, theme.text);
    // The level, in a small disc at the upper right.
    const float badge = std::max(_mark * 0.36f, _lineHeight * 0.5f);
    const Point badgeAt = {_at.x + _mark * 0.74f, _at.y - _mark * 0.74f};
    _ui.Draw().FillCircle(badgeAt, badge, theme.accent);
    _ui.LabelLine({badgeAt.x - badge, badgeAt.y - _lineHeight * 0.5f, badgeAt.x + badge, badgeAt.y + _lineHeight * 0.5f},
                  std::to_wstring(held.level), boldCenter, theme.accentText);
  }
  else
  {
    _ui.Draw().FillCircle(_at, _mark, theme.background.WithAlpha(0.55f));
    DrawDashedRing(_ui.Draw(), _at, _mark, 2.0f, theme.accent, 14);
    if (queued != nullptr)
    {
      DrawModuleSign(_ui.Draw(), queued->kind, _at, _mark * 0.95f, theme.mutedText);
    }
    else
    {
      DrawPlus(_ui.Draw(), _at, _mark * 0.7f, 2.5f, theme.accent);
    }
  }
  // Only the job under way has a ring; one that waits carries no badge, and its label says "queued" (D313).
  if (queued != nullptr && QueueMarkOn(_base, _site).ring)
  {
    DrawActiveRing(_ui.Draw(), _at, _mark, theme.accent, theme.text, theme.background, Progress(*queued, _base.now),
                   PulseOpacity(m_pulseSeconds));
    m_pulsing = true;
  }
}

std::wstring BaseScreen::WallsName(const BaseSnapshot& _base) const
{
  const bool wallsBuilt = MarkStateOf(_base.walls) == ModuleMarkState::Built;
  return !wallsBuilt      ? NotBuiltText(ModuleKind::Defenses)
         : m_offersSystem ? std::format(L"{}  LV {}", ModuleLabel(ModuleKind::Defenses), _base.walls)
                          : ModuleLevelName(ModuleKind::Defenses, _base.walls);
}

BaseScreen::SiteWords BaseScreen::WallsWords(const NeuronClient::Ui& _ui, const BaseSnapshot& _base) const
{
  // As a site's: the time left while its job is under way, and "queued" while it waits its turn (D313).
  const NeuronClient::Theme& theme = _ui.Colors();
  SiteWords words{WallsName(_base), {}, theme.mutedText};
  if (const BaseQueueEntry* queued = _base.QueuedOn(WALLS); queued != nullptr)
  {
    if (QueueMarkOn(_base, WALLS).ring)
    {
      const bool built = MarkStateOf(_base.walls) == ModuleMarkState::Built;
      words.status = TimeLeftText(built ? std::optional<std::wstring>{ModuleLevelName(queued->kind, queued->level)} : std::nullopt,
                                  queued->finishes - _base.now);
      words.statusColor = theme.accent;
    }
    else
    {
      words.status = L"queued";
    }
  }
  AddOrderWords(_ui, _base, WALLS, words);
  return words;
}

void BaseScreen::DrawWallsMark(NeuronClient::Ui& _ui, const BaseSnapshot& _base, Point _at, float _mark, float _lineHeight, bool _badge)
{
  const NeuronClient::Theme& theme = _ui.Colors();
  TextStyle boldCenter = BoldBody(_ui);
  boldCenter.align = NeuronClient::TextAlign::Center;
  if (m_selected == WALLS)
  {
    _ui.Draw().StrokeCircle(_at, _mark * 1.35f, 2.0f, theme.accent);
  }
  const bool wallsBuilt = MarkStateOf(_base.walls) == ModuleMarkState::Built;
  if (m_offersSystem)
  {
    // The Shield's dome (ADR-047), its level in the label beside it as a site's is.
    DrawFacilityMark(_ui, ModuleKind::Defenses, FacilityStateOf(_base, WALLS), _at, _mark * 1.05f);
    if (!wallsBuilt)
    {
      // D201's small "+" of a module that is not built, on the dome's shoulder.
      const float plus = std::max(_mark * 0.3f, _lineHeight * 0.4f);
      const Point plusAt = {_at.x + _mark * 0.9f, _at.y - _mark * 0.6f};
      _ui.Draw().FillCircle(plusAt, plus, theme.raised);
      _ui.Draw().StrokeCircle(plusAt, plus, 1.0f, theme.accent);
      DrawPlus(_ui.Draw(), plusAt, plus * 1.1f, 1.5f, theme.accent);
    }
  }
  else if (wallsBuilt)
  {
    _ui.Draw().FillCircle(_at, _mark, theme.background);
    _ui.Draw().StrokeCircle(_at, _mark, 2.0f, theme.accent);
    DrawModuleSign(_ui.Draw(), ModuleKind::Defenses, _at, _mark * 0.95f, theme.text);
  }
  else
  {
    // Not built (D201): a dashed circle, the sign faint, and a small "+" where a level's badge would be.
    _ui.Draw().FillCircle(_at, _mark, theme.background.WithAlpha(0.55f));
    DrawDashedRing(_ui.Draw(), _at, _mark, 2.0f, theme.mutedText, 14);
    DrawModuleSign(_ui.Draw(), ModuleKind::Defenses, _at, _mark * 0.95f, theme.text.WithAlpha(NOT_BUILT_SIGN_OPACITY));
    const float plus = std::max(_mark * 0.3f, _lineHeight * 0.4f);
    const Point plusAt = {_at.x + _mark * 0.74f, _at.y - _mark * 0.74f};
    _ui.Draw().FillCircle(plusAt, plus, theme.raised);
    _ui.Draw().StrokeCircle(plusAt, plus, 1.0f, theme.accent);
    DrawPlus(_ui.Draw(), plusAt, plus * 1.1f, 1.5f, theme.accent);
  }
  if (wallsBuilt && (!m_offersSystem || _badge))
  {
    const float badge = std::max(_mark * 0.36f, _lineHeight * 0.5f);
    const Point badgeAt = {_at.x + _mark * 0.74f, _at.y - _mark * 0.74f};
    _ui.Draw().FillCircle(badgeAt, badge, theme.accent);
    _ui.LabelLine({badgeAt.x - badge, badgeAt.y - _lineHeight * 0.5f, badgeAt.x + badge, badgeAt.y + _lineHeight * 0.5f},
                  std::to_wstring(_base.walls), boldCenter, theme.accentText);
  }
}

void BaseScreen::DrawWallsQueue(NeuronClient::Ui& _ui, const BaseSnapshot& _base, Point _at, float _mark)
{
  const NeuronClient::Theme& theme = _ui.Colors();
  const BaseQueueEntry* wallsQueued = _base.QueuedOn(WALLS);
  const QueueMark wallsMark = QueueMarkOn(_base, WALLS);
  if (wallsQueued != nullptr && wallsMark.ring)
  {
    DrawActiveRing(_ui.Draw(), _at, _mark, theme.accent, theme.text, theme.background, Progress(*wallsQueued, _base.now),
                   PulseOpacity(m_pulseSeconds));
    m_pulsing = true;
  }
}

void BaseScreen::ReadStationDrag(const NeuronClient::Ui& _ui, const Rect& _region)
{
  // A drag that starts on the station turns it, and only one that starts there: not one on a sheet, a panel or the
  // rail, which scroll or are dragged themselves. A pinch and the wheel are WentOut's, and a tap is a mark's.
  const auto onPanel = [&](Point _at)
  {
    const auto inside = [_at](const Rect& _rect) { return _rect.Contains(_at); };
    return (m_layout.sheet.has_value() && inside(*m_layout.sheet)) || inside(m_layout.queue) ||
           (m_layout.ships.has_value() && inside(*m_layout.ships)) || inside(m_layout.rail) || inside(m_layout.topBar) ||
           (m_layout.title.has_value() && inside(*m_layout.title));
  };
  for (const NeuronClient::InputEvent& event : _ui.WorldInput())
  {
    switch (event.kind)
    {
    case NeuronClient::InputKind::PanStart:
      m_stationDrag = _region.Contains(event.position) && !onPanel(event.position);
      break;
    case NeuronClient::InputKind::Pan:
      if (m_stationDrag && _region.Width() > 0.0f)
      {
        // A drag across the station's whole region is half a turn, and the near side goes with the finger.
        m_turn.Drag(static_cast<double>(event.delta.x) / static_cast<double>(_region.Width()) * std::numbers::pi);
      }
      break;
    case NeuronClient::InputKind::PanEnd:
    case NeuronClient::InputKind::Cancel:
    case NeuronClient::InputKind::Pinch:
      if (m_stationDrag || m_turn.Dragging())
      {
        m_turn.Release(m_reducedMotion ? std::nullopt : m_clockMilliseconds);
      }
      m_stationDrag = false;
      break;
    case NeuronClient::InputKind::Press:
    case NeuronClient::InputKind::Tap:
    case NeuronClient::InputKind::LongPress:
    case NeuronClient::InputKind::Wheel:
    case NeuronClient::InputKind::Twist:
    case NeuronClient::InputKind::Tilt:
    case NeuronClient::InputKind::TwoFingersUp:
    case NeuronClient::InputKind::KeyDown:
    case NeuronClient::InputKind::KeyUp:
      break;
    }
  }
}

void BaseScreen::ShowSiege(const BaseSnapshot& _base, const Rect& _box, bool _leaning, const StationCamera& _camera, double _turnRadians,
                           std::vector<NeuronClient::MeshInstance>& _instances)
{
  // A siege's raiders standing off beyond the station at their true scale (D302), at RAIDER_STANDOFF_METERS, placed to
  // be seen round the spire at the edges of its box, clear of its modules and of the Shield's coils, each nose toward
  // the station's axis. They do not turn with the station: a drag turns the station, not the raiders.
  if (!_base.siegeSince.has_value())
  {
    return;
  }
  const std::optional<std::size_t> raider = m_station->Find(static_cast<std::uint32_t>(NeuronClient::StationPart::Raider));
  if (!raider.has_value())
  {
    return;
  }
  std::vector<std::array<float, 3>> standing;
  for (const std::array<float, 2>& seen : _leaning ? SIEGE_RAIDER_PLACES_LEANING : SIEGE_RAIDER_PLACES)
  {
    const Point at = {_box.left + _box.Width() * seen[0], _box.top + _box.Height() * seen[1]};
    const std::array<float, 3> world = _camera.WorldAt(at, RAIDER_STANDOFF_METERS);
    standing.push_back(world);
    // A hull's nose is its own -Z: turned about +Y until it points at the axis.
    const double heading = std::atan2(static_cast<double>(world[0]), static_cast<double>(world[2]));
    // Given in the station's space, as every instance of the pass is, and moving against it, as they are no part of it.
    NeuronClient::MeshInstance instance;
    instance.part = static_cast<std::uint32_t>(*raider);
    instance.world = NeuronClient::MeshThen(NeuronClient::MeshThen(NeuronClient::MeshTurned(NeuronClient::MeshAxis::Y, heading),
                                                                   NeuronClient::MeshMoved(world[0], world[1], world[2])),
                                            NeuronClient::MeshTurned(NeuronClient::MeshAxis::Y, -_turnRadians));
    // No light of their own (D358): a raider's lamps and windows stay dark, and the star and Hollin light its hull.
    instance.lamp = 0.0f;
    instance.flags = NeuronClient::MESH_INSTANCE_MOVES;
    _instances.push_back(instance);
  }

  // Their fire is not drawn: in vacuum a slug or a beam is not seen on its way (D193). Where it lands on a built Shield
  // the field's glow brightens (C-21): once every SIEGE_STRIKE_MILLISECONDS at most, from each raider in turn, on the
  // side it fires from, by the clock; with no clock, nothing lands.
  if (_base.walls <= 0 || !m_clockMilliseconds.has_value())
  {
    return;
  }
  if (m_strike.has_value() && *m_clockMilliseconds - m_strike->atMilliseconds < SIEGE_STRIKE_MILLISECONDS)
  {
    return;
  }
  const std::array<float, 3>& from = standing[m_siegeStrikes % standing.size()];
  const double around = std::atan2(static_cast<double>(from[2]), static_cast<double>(from[0]));
  const double golden = 0.6180339887 * static_cast<double>(m_siegeStrikes);
  const float height = SIEGE_STRIKE_LOWEST + (1.0f - 2.0f * SIEGE_STRIKE_LOWEST) * static_cast<float>(golden - std::floor(golden));
  StrikeShield(around, height, *m_clockMilliseconds);
  ++m_siegeStrikes;
}

void BaseScreen::ShowShield(const BaseSnapshot& _base, const StationPlan& _plan, const StationCamera& _camera, double _turnRadians,
                            NeuronClient::MeshScene& _scene, std::vector<NeuronClient::MeshInstance>& _instances)
{
  // The Shield, once built (C-21, D305): its field's glow round the station and a coil a level, which keep out of the
  // Dock's band, where the docked ships stand out past them. The level shown is the highest the coils count.
  m_shieldOnScreen = false;
  m_shieldStruck = false;
  if (_base.walls <= 0)
  {
    return;
  }
  const int level = std::min(_base.walls, SHIELD_TOP_LEVEL);
  const std::optional<std::array<float, 2>> dock = ShieldDockBand(_plan);
  const NeuronClient::MeshTransform turned = NeuronClient::MeshTurned(NeuronClient::MeshAxis::Y, _turnRadians);
  for (const NeuronClient::MeshInstance& instance : PlaceShield(*m_station, _plan.heightMeters, level, dock))
  {
    // In the station's own space, as the pass takes it; seen where its turn puts it.
    const NeuronClient::ModelPart& part = m_station->parts[instance.part];
    const bool field = part.partId == static_cast<std::uint32_t>(NeuronClient::StationPart::ShieldField);
    m_shieldOnScreen = m_shieldOnScreen || (field && PartInView(_scene.clip, NeuronClient::MeshThen(instance.world, turned), part));
    _instances.push_back(instance);
  }

  // Its plasma drifts by the clock and a strike ages by it; without a clock it stands still, as the station's ease does.
  const double seconds = static_cast<double>(m_clockMilliseconds.value_or(0)) / 1000.0;
  std::optional<ShieldStrike> strike;
  if (m_strike.has_value() && m_clockMilliseconds.has_value())
  {
    const double since = static_cast<double>(*m_clockMilliseconds - m_strike->atMilliseconds) / 1000.0;
    strike =
      ShieldStrike{ShieldPointAt(ShieldShapeOf(m_station), _plan.heightMeters, m_strike->aroundRadians, m_strike->heightShare), since};
    m_shieldStruck = since >= 0.0 && since < SHIELD_STRIKE_SECONDS;
  }
  SetShieldGlow(_scene, ShieldShapeOf(m_station), _camera.Eye(), _plan.heightMeters, level, m_reducedMotion ? 0.0 : seconds, strike);
}

std::optional<StationReach> BaseScreen::EaseShipsReach(std::optional<StationReach> _target, const StationPlan& _plan) noexcept
{
  const auto same = [](const std::optional<StationReach>& _a, const std::optional<StationReach>& _b)
  {
    return _a.has_value() == _b.has_value() && (!_a.has_value() || (_a->reachMeters == _b->reachMeters &&
                                                                    _a->footMeters == _b->footMeters && _a->headMeters == _b->headMeters));
  };
  if (!m_reachKnown || !m_clockMilliseconds.has_value() || m_reducedMotion)
  {
    // The first frame, or no clock to ease by: as it is.
    m_reachKnown = true;
    m_reachTo = _target;
    m_reachShown = _target;
    m_reachSince.reset();
    return m_reachShown;
  }
  if (!same(_target, m_reachTo))
  {
    m_reachFrom = m_reachShown;
    m_reachTo = _target;
    m_reachSince = m_clockMilliseconds;
  }
  if (!m_reachSince.has_value())
  {
    return m_reachShown;
  }
  const double share =
    std::clamp(static_cast<double>(*m_clockMilliseconds - *m_reachSince) / static_cast<double>(DOCK_GLIDE_MILLISECONDS), 0.0, 1.0);
  if (share >= 1.0)
  {
    m_reachShown = m_reachTo;
    m_reachSince.reset();
    return m_reachShown;
  }
  // No ship is a drum on the axis at the station's middle, which frames nothing the station does not.
  const float middle = 0.5f * _plan.heightMeters;
  const StationReach from = m_reachFrom.value_or(StationReach{0.0f, middle, middle});
  const StationReach to = m_reachTo.value_or(StationReach{0.0f, middle, middle});
  const auto eased = static_cast<float>(share * share * (3.0 - 2.0 * share));
  m_reachShown =
    StationReach{from.reachMeters + (to.reachMeters - from.reachMeters) * eased,
                 from.footMeters + (to.footMeters - from.footMeters) * eased, from.headMeters + (to.headMeters - from.headMeters) * eased};
  return m_reachShown;
}

bool BaseScreen::AtDock() const noexcept
{
  const std::optional<SendRequest>& sending = m_send.Request();
  return m_dockOpen || (sending.has_value() && sending->ship.has_value());
}

float BaseScreen::DockShare() const noexcept
{
  // Eased in and out, as a camera's move starts and stops.
  const double share = std::clamp(m_glide, 0.0, 1.0);
  return static_cast<float>(share * share * (3.0 - 2.0 * share));
}

void BaseScreen::AdvanceGlide() noexcept
{
  const double target = AtDock() ? 1.0 : 0.0;
  if (!m_clockMilliseconds.has_value() || m_reducedMotion)
  {
    m_glide = target;
    m_glideAt.reset();
    return;
  }
  const std::int64_t since = m_glideAt.has_value() ? std::max<std::int64_t>(0, *m_clockMilliseconds - *m_glideAt) : 0;
  m_glideAt = m_clockMilliseconds;
  const double step = static_cast<double>(since) / static_cast<double>(DOCK_GLIDE_MILLISECONDS);
  m_glide = target > m_glide ? std::min(target, m_glide + step) : std::max(target, m_glide - step);
}

std::vector<ShipBerth> BaseScreen::ReadBerths(const BaseSnapshot& _base, const StationPlan& _plan)
{
  std::vector<StationShip> ships;
  std::vector<std::uint32_t> flyingHere;
  for (const BaseShip& ship : _base.ships)
  {
    if (ship.status == CommonLogic::ShipStatus::Docked && ship.place == _base.place)
    {
      ships.push_back({ship.ship, ship.kind});
    }
    else if (ship.status == CommonLogic::ShipStatus::Flying && ship.toPlace == _base.place)
    {
      flyingHere.push_back(ship.ship);
    }
  }
  if (_base.traderDocked.has_value() && _base.now < *_base.traderDocked + TRADER_AT_DOCK)
  {
    ships.push_back({TRADER_SHIP, CommonLogic::ShipKind::Trader});
  }
  // The ships that were here keep their slots, so none moves to another berth when one leaves; a new one takes the
  // first slot free that no hull crosses (BerthSlotFor).
  std::vector<StationShip> waiting;
  for (StationShip& ship : ships)
  {
    if (const auto found = std::ranges::find(m_berths, ship.ship, &ShipBerth::ship); found != m_berths.end())
    {
      ship.slot = found->slot;
      waiting.push_back(ship);
    }
  }
  for (StationShip& ship : ships)
  {
    if (!std::ranges::contains(m_berths, ship.ship, &ShipBerth::ship))
    {
      ship.slot = BerthSlotFor(_plan, waiting, ship.kind);
      waiting.push_back(ship);
    }
  }
  std::vector<ShipBerth> berths = PlaceShips(_plan, ships);

  // What left or came since the last frame, while the clock runs and the last frame was just now.
  if (!m_clockMilliseconds.has_value() || m_reducedMotion)
  {
    m_shipMoves.clear();
  }
  else
  {
    const std::int64_t now = *m_clockMilliseconds;
    std::erase_if(m_shipMoves, [&](const ShipMove& _move)
                  { return static_cast<double>(now - _move.startMilliseconds) >= SHIP_LEAVE_SECONDS * 1'000.0; });
    if (m_berthsNow.has_value() && *m_berthsNow <= _base.now && _base.now <= *m_berthsNow + SHIP_MOVE_GAP)
    {
      const auto has = [](std::span<const ShipBerth> _in, std::uint32_t _ship)
      { return std::ranges::contains(_in, _ship, &ShipBerth::ship); };
      for (const ShipBerth& before : m_berths)
      {
        // A ship gone from its berth that the report has flying left it; the trader leaves when its call is over.
        const bool flying = std::ranges::any_of(_base.ships, [&](const BaseShip& _ship)
                                                { return _ship.ship == before.ship && _ship.status == CommonLogic::ShipStatus::Flying; });
        if (!has(berths, before.ship) && (flying || before.ship == TRADER_SHIP))
        {
          m_shipMoves.push_back({before, now, false});
        }
      }
      for (const ShipBerth& after : berths)
      {
        if (!has(m_berths, after.ship) && (std::ranges::contains(m_flyingHere, after.ship) || after.ship == TRADER_SHIP))
        {
          m_shipMoves.push_back({after, now, true});
        }
      }
    }
  }
  m_berths = berths;
  m_flyingHere = std::move(flyingHere);
  m_berthsNow = _base.now;
  return berths;
}

void BaseScreen::ShowDockedShips(NeuronClient::Ui& _ui, const BaseSnapshot& _base, const StationPlan& _plan,
                                 std::span<const ShipBerth> _berths, const StationCamera& _camera, double _turnRadians,
                                 std::vector<NeuronClient::MeshInstance>& _instances)
{
  const NeuronClient::MeshTransform turned = NeuronClient::MeshTurned(NeuronClient::MeshAxis::Y, _turnRadians);
  const auto add = [&](NeuronClient::StationPart _hull, const NeuronClient::MeshTransform& _world) -> const NeuronClient::MeshInstance*
  {
    const std::optional<std::size_t> found = m_station->Find(static_cast<std::uint32_t>(_hull));
    if (!found.has_value())
    {
      return nullptr;
    }
    // In the station's own space, which its turn puts in the world (ShowStation).
    NeuronClient::MeshInstance instance;
    instance.part = static_cast<std::uint32_t>(*found);
    instance.world = _world;
    instance.lamp = 1.0f;                                    // its running lights
    instance.flags = NeuronClient::MESH_INSTANCE_HIGHLIGHTS; // a finish as the station's, for its wear to break up (D458)
    _instances.push_back(instance);
    return &_instances.back();
  };

  // The seat's own ship at Command's lock, while the seat is here; it is not sent from the base (section 4).
  if (_base.seatDocked)
  {
    if (const std::optional<NeuronClient::MeshTransform> lock = SeatShipAt(_plan); lock.has_value())
    {
      static_cast<void>(add(NeuronClient::StationPart::SeatShip, *lock));
    }
  }

  // Those leaving and arriving, on the screen's clock; one arriving is not yet at its berth.
  const double now = static_cast<double>(m_clockMilliseconds.value_or(0));
  for (const ShipMove& move : m_shipMoves)
  {
    const double seconds = (now - static_cast<double>(move.startMilliseconds)) / 1'000.0;
    // A ship under way moves against the station: it casts no shadow from the lamps that stand still, and its own lights'
    // maps are made every frame it moves (ADR-078).
    if (add(move.berth.hull, LeavingBerth(move.berth, move.arriving ? SHIP_LEAVE_SECONDS - seconds : seconds)) != nullptr)
    {
      _instances.back().flags |= NeuronClient::MESH_INSTANCE_MOVES;
    }
  }

  // Those at their berths. Each of the base's own takes a touch round what it covers on the screen, a full target at the
  // least, and opens its send sheet as its row in the Ships panel does; the trader's is not the base's to send.
  const float target = _ui.TargetPixels();
  for (const ShipBerth& berth : _berths)
  {
    if (std::ranges::any_of(m_shipMoves, [&](const ShipMove& _move) { return _move.arriving && _move.berth.ship == berth.ship; }))
    {
      continue;
    }
    const NeuronClient::MeshInstance* instance = add(berth.hull, berth.world);
    if (instance == nullptr || berth.ship == TRADER_SHIP)
    {
      continue;
    }
    const NeuronClient::ModelPart& part = m_station->parts[instance->part];
    Rect covers = {std::numeric_limits<float>::max(), std::numeric_limits<float>::max(), std::numeric_limits<float>::lowest(),
                   std::numeric_limits<float>::lowest()};
    for (std::size_t corner = 0; corner < 8; ++corner)
    {
      const std::array<float, 3> local = {(corner & 1U) != 0 ? part.boundsMax[0] : part.boundsMin[0],
                                          (corner & 2U) != 0 ? part.boundsMax[1] : part.boundsMin[1],
                                          (corner & 4U) != 0 ? part.boundsMax[2] : part.boundsMin[2]};
      const Point at = _camera.ScreenAt(NeuronClient::MeshPointAt(turned, NeuronClient::MeshPointAt(instance->world, local)));
      covers = {std::min(covers.left, at.x), std::min(covers.top, at.y), std::max(covers.right, at.x), std::max(covers.bottom, at.y)};
    }
    const Point middle = covers.Center();
    const float halfWidth = std::max(covers.Width(), target) * 0.5f;
    const float halfHeight = std::max(covers.Height(), target) * 0.5f;
    const Rect touch = {middle.x - halfWidth, middle.y - halfHeight, middle.x + halfWidth, middle.y + halfHeight};
    m_layout.dockShips.push_back({berth.ship, touch});
  }
  // The last touch laid takes a tap where two overlap, so the smaller go last: a ship seen inside another's box, a short
  // hull before a long one beyond it, keeps its own.
  std::vector<BaseLayout::DockShip> touches = m_layout.dockShips;
  std::ranges::stable_sort(touches, std::ranges::greater{},
                           [](const BaseLayout::DockShip& _ship) { return _ship.touch.Width() * _ship.touch.Height(); });
  for (const BaseLayout::DockShip& ship : touches)
  {
    if (_ui.Area(NeuronClient::MakeId("base-dock-ship", ship.ship), ship.touch))
    {
      OpenSend({ship.ship, std::nullopt});
    }
  }
}

std::optional<RailJump> BaseScreen::ShowInbound(NeuronClient::Ui& _ui, const BaseSnapshot& _base, const Rect& _region, float _areaTop,
                                                const Rect& _box, bool _leaning, std::span<const Rect> _marks, float _seen)
{
  const NeuronClient::Theme& theme = _ui.Colors();
  std::optional<RailJump> jump;
  if (_seen <= 0.0f)
  {
    return jump;
  }
  const float line = _ui.Measure(L"0", _ui.Body(), _box.Width()).height;
  const float target = _ui.TargetPixels();
  for (std::size_t index = 0; index < std::min(_base.inbound.size(), INBOUND_SHOWN); ++index)
  {
    const InboundRaid& raid = _base.inbound[index];
    // How far along it is by the time it has left. Its true distance would hold it all but still until its last hour.
    const double way = (raid.reaches - raid.sighted).InSeconds();
    const double gone = (_base.now - raid.sighted).InSeconds();
    const float along = way > 0.0 ? static_cast<float>(std::clamp(gone / way, 0.0, 1.0)) : 1.0f;
    const float across = std::lerp(INBOUND_FAR_PLACE[0], INBOUND_NEAR_PLACE[0], along);
    const float down = std::lerp(INBOUND_FAR_PLACE[1], INBOUND_NEAR_PLACE[1], along);
    // The leaning station's head stands at the upper right, so the first to come is seen across from it.
    const bool right = (index == 0) != _leaning;
    const Point at = {_box.left + _box.Width() * (right ? across : 1.0f - across), _box.top + _box.Height() * down};

    const float star = std::max(2.0f, _ui.Pixels(INBOUND_STAR_MILLIMETERS)) * std::lerp(INBOUND_FAR_SHARE, 1.0f, along);
    // A drive braking toward the station is its brightest light; a ship that coasts is a dim point. The ring tells
    // either from the stars.
    if (raid.burning)
    {
      _ui.Draw().FillGlow(at, star * 8.0f, theme.warning.WithAlpha(0.8f * _seen));
    }
    _ui.Draw().FillCircle(at, star, (raid.burning ? theme.text : theme.warning).WithAlpha((raid.burning ? 1.0f : 0.8f) * _seen));
    _ui.Draw().StrokeCircle(at, star * INBOUND_RING_STARS, std::max(1.0f, _ui.Pixels(STATION_HAIRLINE_MILLIMETERS)),
                            theme.warning.WithAlpha(0.8f * _seen));

    const std::wstring hour = ClockText(raid.reaches, _base.now, _base.startSinceMonday);
    const std::wstring when = raid.reaches > _base.now ? L"here from " + hour : std::wstring(L"due since ") + hour;
    TextStyle nameStyle = BoldBody(_ui);
    TextStyle whenStyle = OneLine(_ui);
    nameStyle.align = NeuronClient::TextAlign::Center;
    whenStyle.align = NeuronClient::TextAlign::Center;
    const float width =
      std::max(_ui.Measure(raid.name, nameStyle, _region.Width()).width, _ui.Measure(when, whenStyle, _region.Width()).width) + 2.0f;
    // Beside the station and clear of the marks: under its star, or over it; the station's own share of its box is kept
    // free. Where neither has room, as on a phone, one line on its pill over the station.
    const float free = _box.Width() * (_leaning ? INBOUND_LABEL_FROM_LEANING : INBOUND_LABEL_FROM);
    const float left = right ? std::max(at.x - width * 0.5f, _box.left + free) : std::min(at.x + width * 0.5f, _box.right - free) - width;
    const auto clear = [&](const Rect& _label)
    {
      return _label.left >= _region.left && _label.right <= _region.right && _label.top >= _region.top - line &&
             std::ranges::none_of(_marks,
                                  [&](const Rect& _mark) {
                                    return _label.left < _mark.right && _mark.left < _label.right && _label.top < _mark.bottom &&
                                           _mark.top < _label.bottom;
                                  });
    };
    const float off = star * (INBOUND_RING_STARS + 1.0f);
    const std::array<Rect, 2> places = {
      {{left, at.y + off, left + width, at.y + off + line * 2.0f}, {left, at.y - off - line * 2.0f, left + width, at.y - off}}};
    Rect label;
    if (const bool under = clear(places[0]); under || clear(places[1]))
    {
      label = under ? places[0] : places[1];
      _ui.LabelLine({label.left, label.top, label.right, label.top + line}, raid.name, nameStyle, theme.warning.WithAlpha(_seen));
      _ui.LabelLine({label.left, label.top + line, label.right, label.bottom}, when, whenStyle, theme.text.WithAlpha(_seen));
    }
    else
    {
      const std::wstring both = raid.name + L" " + hour;
      const float pad = line * 0.2f;
      const float wide = std::min(_ui.Measure(both, nameStyle, _region.Width()).width + pad * 2.0f, _region.Width());
      const float from = std::clamp(_box.Center().x - wide * 0.5f, _region.left, _region.right - wide);
      // Its first line stands above the region, as far as the screen's own area goes: never under the bar over it.
      const float top = std::max(_region.top - line * 0.75f, _areaTop) + line * 1.1f * static_cast<float>(index);
      label = {from, top, from + wide, top + line};
      _ui.Draw().FillRect(label, theme.background.WithAlpha(0.82f * _seen), _ui.Pixels(0.8));
      _ui.LabelLine(label, both, nameStyle, theme.warning.WithAlpha(_seen));
    }

    // Its star and its label each take a touch.
    const auto widened = [target](const Rect& _what)
    {
      const float wide = std::max(0.0f, target - _what.Width()) * 0.5f;
      const float tall = std::max(0.0f, target - _what.Height()) * 0.5f;
      return Rect{_what.left - wide, _what.top - tall, _what.right + wide, _what.bottom + tall};
    };
    const Rect touch = widened({at.x - star, at.y - star, at.x + star, at.y + star});
    m_layout.inbound.push_back({raid.contact, at, touch, label});
    const bool onLabel = _ui.Area(NeuronClient::MakeId("base-inbound-label", raid.contact), widened(label));
    if (_ui.Area(NeuronClient::MakeId("base-inbound", raid.contact), touch) || onLabel)
    {
      jump = RailJump{RailJump::Kind::Map, raid.contact + 1};
    }
  }
  return jump;
}

void BaseScreen::Hear(const StationPlan& _plan, const StationCamera& _camera, double _turnRadians)
{
  // In the world the camera sees: the station's own space, turned as the mesh pass turns it.
  const NeuronClient::MeshTransform turned = NeuronClient::MeshTurned(NeuronClient::MeshAxis::Y, _turnRadians);
  const auto worldOf = [&](const NeuronClient::MeshTransform& _local)
  {
    const NeuronClient::MeshTransform world = NeuronClient::MeshThen(_local, turned);
    return std::array<double, 3>{world[3], world[7], world[11]};
  };
  const auto direction = [](const std::array<float, 4>& _toward) { return std::array<double, 3>{_toward[0], _toward[1], _toward[2]}; };
  m_hearing.ear = _camera.Eye();
  m_hearing.earForward = direction(_camera.WorldToward({0.0f, 0.0f, -1.0f}));
  m_hearing.earUp = direction(_camera.WorldToward({0.0f, 1.0f, 0.0f}));
  if (!m_clockMilliseconds.has_value())
  {
    return;
  }
  const std::int64_t now = *m_clockMilliseconds;
  // The ships leaving and arriving (C-18), where they are drawn: a ship leaving backs off on its thrusters, then its drive
  // takes it; one arriving does the same backwards, its thrusters bringing it to its berth.
  for (const ShipMove& move : m_shipMoves)
  {
    const double seconds = static_cast<double>(now - move.startMilliseconds) / 1'000.0;
    const double along = move.arriving ? SHIP_LEAVE_SECONDS - seconds : seconds;
    HeardShipMove heard;
    heard.key = NeuronClient::ChildId(NeuronClient::ChildId(move.berth.ship, static_cast<std::uint64_t>(move.startMilliseconds)),
                                      move.arriving ? 1U : 0U);
    heard.place = worldOf(LeavingBerth(move.berth, along));
    heard.drive = along >= SHIP_BACK_OFF_SCREEN_SECONDS;
    heard.arriving = move.arriving;
    heard.berth = worldOf(move.berth.world);
    m_hearing.moves.push_back(heard);
  }
  // A strike on the Shield, while its light lasts (C-21).
  if (m_station != nullptr && m_strike.has_value() && now - m_strike->atMilliseconds >= 0 &&
      static_cast<double>(now - m_strike->atMilliseconds) < SHIELD_STRIKE_SECONDS * 1'000.0)
  {
    const std::array<float, 3> point =
      ShieldPointAt(ShieldShapeOf(m_station), _plan.heightMeters, m_strike->aroundRadians, m_strike->heightShare);
    NeuronClient::MeshTransform at = NeuronClient::MESH_IDENTITY;
    at[3] = point[0];
    at[7] = point[1];
    at[11] = point[2];
    m_hearing.strike = HeardStrike{m_strike->atMilliseconds, worldOf(at)};
  }
}

void BaseScreen::ShadeSides(NeuronClient::Ui& _ui, const Rect& _sky, float _leftUntil, float _rightFrom, float _share)
{
  const Color ground = _ui.Colors().background;
  const float wide = _leftUntil - _sky.left;
  // One piece at its full strength, then bands that fade it out. Whole pixels, so that no two pieces share one.
  float from = std::round(_sky.left + std::max(0.0f, wide) * SIDE_SHADE_FULL_SHARE);
  const float fading = _leftUntil - from;
  if (wide > 0.0f)
  {
    _ui.Draw().FillRect({_sky.left, _sky.top, from, _sky.bottom}, ground.WithAlpha(SIDE_SHADE_ALPHA * _share));
  }
  for (int band = 0; band < SIDE_SHADE_BANDS && wide > 0.0f; ++band)
  {
    const float left = 1.0f - (static_cast<float>(band) + 0.5f) / static_cast<float>(SIDE_SHADE_BANDS);
    const float until =
      std::round(_leftUntil - fading * static_cast<float>(SIDE_SHADE_BANDS - band - 1) / static_cast<float>(SIDE_SHADE_BANDS));
    _ui.Draw().FillRect({from, _sky.top, until, _sky.bottom},
                        ground.WithAlpha(SIDE_SHADE_ALPHA * left * left * (3.0f - 2.0f * left) * _share));
    from = until;
  }
  if (_sky.right > _rightFrom)
  {
    _ui.Draw().FillRect({_rightFrom, _sky.top, _sky.right, _sky.bottom}, ground.WithAlpha(RAIL_SHADE_ALPHA * _share));
  }
}

std::vector<TagObstacle> BaseScreen::StationObstacles(const StationPlan& _plan, std::span<const ShipBerth> _ships,
                                                      const StationCamera& _camera, double _turnRadians)
{
  // Rounds along the station's axis, as wide as each section's body and as its arms reach, and one on each ship.
  std::vector<TagObstacle> obstacles;
  const float pixelsPerMeter = _camera.FocalPixels() / static_cast<float>(std::max(1.0, _camera.Distance()));
  constexpr int ALONG = 4;
  for (const StationSection& section : _plan.sections)
  {
    for (int step = 0; step <= ALONG; ++step)
    {
      const float height = section.footMeters + section.heightMeters * static_cast<float>(step) / static_cast<float>(ALONG);
      const Point at = _camera.ScreenAt({0.0f, height, 0.0f});
      obstacles.push_back({at, section.coreMeters * pixelsPerMeter, STATION_BODY_COST});
      obstacles.push_back({at, section.reachMeters * pixelsPerMeter * 0.8f, STATION_REACH_COST});
    }
  }
  const NeuronClient::MeshTransform turned = NeuronClient::MeshTurned(NeuronClient::MeshAxis::Y, _turnRadians);
  for (const ShipBerth& ship : _ships)
  {
    const NeuronClient::MeshTransform world = NeuronClient::MeshThen(ship.world, turned);
    const HullSize size = HullSizeOf(ship.hull);
    for (const float along : {-0.33f, 0.0f, 0.33f})
    {
      obstacles.push_back({_camera.ScreenAt(NeuronClient::MeshPointAt(world, {0.0f, 0.0f, along * size.lengthMeters})),
                           std::max(size.halfWidthMeters, size.lengthMeters / 6.0f) * pixelsPerMeter, SHIP_COST});
    }
  }
  return obstacles;
}

const std::vector<StationTagPlace>& BaseScreen::TagPlaces(std::span<const StationTag> _tags, const Rect& _region,
                                                          std::span<const TagObstacle> _obstacles, const NeuronClient::Ui& _ui)
{
  // Placed again only when something they are placed by has changed, since it is a search.
  std::vector<float> by = {_region.left, _region.top, _region.right, _region.bottom};
  for (const StationTag& tag : _tags)
  {
    by.insert(by.end(), {tag.target.x, tag.target.y, tag.size.width, tag.size.height});
  }
  for (const TagObstacle& obstacle : _obstacles)
  {
    by.insert(by.end(), {obstacle.at.x, obstacle.at.y, obstacle.radius, obstacle.cost});
  }
  if (by != m_tagsPlacedBy)
  {
    m_tagPlaces =
      PlaceStationTags(_tags, _region, _obstacles, _ui.Pixels(STATION_CALLOUT_GAP_MILLIMETERS), _ui.Pixels(TAG_LEAST_LEADER_MILLIMETERS));
    m_tagsPlacedBy = std::move(by);
  }
  return m_tagPlaces;
}

std::optional<RailJump> BaseScreen::ShowStation(NeuronClient::Ui& _ui, const Rect& _sky, const Rect& _area, float _clearRight,
                                                const BaseSnapshot& _base)
{
  m_hearing = {};
  const NeuronClient::Theme& theme = _ui.Colors();
  const float spacing = _ui.SpacingPixels();
  const std::array<float, 3> bearing = m_starLight.value_or(std::array<float, 3>{LIGHT_RIGHT, LIGHT_UP, LIGHT_TOWARD});
  StationPlan plan = PlanStation(_base, StationGeometryOf(m_station));

  // The callouts, from the top of the station down, and to one side and the other in turn (Design/Game/Station.md section
  // 3): each site's, at its section, its collar or its work on the surface, and the walls', at the keel. The works on
  // the surface are lowest.
  struct Callout
  {
    std::uint32_t site = 0; // or WALLS
    std::optional<std::size_t> section;
    std::optional<std::size_t> work;
    bool left = false;
    SiteWords words;
    float slot = 0.0f; // its height in its column
    Point target;
    Point at;
    Rect label;
    Point leaves; // where its leader leaves its tag, in the leaning view
  };
  // A screen with room for it has the leaning view (D455), each callout a tag of a few words close to what it names; a
  // phone, and any narrower room, has the upright station between its marks.
  const Rect clearRegion = [&]
  {
    const Rect inner = _area.Inflated(-spacing * 0.5f);
    return Rect{std::max(inner.left, _clearRight + spacing), inner.top, inner.right, inner.bottom};
  }();
  const bool leaning = _ui.Class() != NeuronClient::SizeClass::OneColumn &&
                       clearRegion.Width() >= _ui.Pixels(LEAN_LEAST_ROOM_MILLIMETERS) &&
                       clearRegion.Height() >= _ui.Pixels(LEAN_LEAST_ROOM_MILLIMETERS);
  std::vector<Callout> callouts;
  for (std::size_t section = plan.sections.size(); section-- > 0;)
  {
    if (plan.sections[section].site.has_value())
    {
      callouts.push_back({*plan.sections[section].site, section, std::nullopt});
    }
    else if (!_base.foundingEnds.has_value())
    {
      // The keel, which is no site's: the walls' callout stands there, the Shield round the station's foot. A base still
      // being founded has none (C-20).
      callouts.push_back({WALLS, section, std::nullopt});
    }
  }
  for (std::size_t work = 0; work < plan.works.size(); ++work)
  {
    callouts.push_back({plan.works[work].site, std::nullopt, work});
  }
  for (std::size_t index = 0; index < callouts.size(); ++index)
  {
    callouts[index].left = index % 2 == 0;
  }

  // A mark is a full target (MINIMUM_TARGET_MILLIMETERS). On the desktop its label stands beside it, on the side away
  // from the station. On a tablet and a phone there are no columns of labels, so the station is drawn larger: the mark's
  // shape, its level's badge and its arc say what it is, its label shows while it is selected, and its sheet names it
  // (D304, MvpPlan 3.9). A tablet with its keyboard on is laid out in three panes (ADR-048), but its area is a tablet's,
  // and the columns would leave the station a third of its width: the labels stand only in a desktop's area (D324).
  const bool labelColumns =
    _ui.Class() == NeuronClient::SizeClass::ThreePanes && _area.Width() >= _ui.Pixels(STATION_LABEL_AREA_MILLIMETERS);
  // On a phone the marks stand in rows at the foot of the view, so that the station has the rest of it to itself (D465).
  const float cellGap = _ui.Pixels(MARK_ROW_GAP_MILLIMETERS);
  const Rect whole = _area.Inflated(-spacing * 0.5f);
  const auto perRow = static_cast<std::size_t>(std::max(1.0f, std::floor((whole.Width() + cellGap) / (_ui.TargetPixels() + cellGap))));
  const std::size_t markRows = (callouts.size() + perRow - 1) / perRow;
  const float rowsHeight = static_cast<float>(markRows) * (_ui.TargetPixels() + cellGap);
  const bool inRows = m_offersSystem && !leaning && _ui.Class() == NeuronClient::SizeClass::OneColumn &&
                      whole.Height() - rowsHeight >= _ui.Pixels(MARK_ROWS_LEAST_VIEW_MILLIMETERS);
  const float mark = inRows    ? _ui.TargetPixels() * 0.5f / STATION_MARK_DRAWN_SHARE
                     : leaning ? _ui.TargetPixels() * TAG_MARK_SHARE
                               : std::max(_ui.TargetPixels() * 0.5f, _ui.Pixels(STATION_MARK_MILLIMETERS));
  const TextStyle bold = BoldBody(_ui);
  TextStyle boldCenter = bold;
  boldCenter.align = NeuronClient::TextAlign::Center;
  TextStyle regularCenter = OneLine(_ui);
  regularCenter.align = NeuronClient::TextAlign::Center;
  const float lineHeight = _ui.Measure(L"0", bold, _area.Width()).height;
  const float labelPad = _ui.Pixels(1.0);
  const float gap = _ui.Pixels(STATION_CALLOUT_GAP_MILLIMETERS);
  std::array<float, 2> labelWidths = {0.0f, 0.0f}; // left, right
  for (Callout& callout : callouts)
  {
    callout.words = callout.site == WALLS ? WallsWords(_ui, _base) : WordsOf(_ui, _base, callout.site);
    const float width =
      std::max(_ui.Measure(callout.words.name, bold, _area.Width()).width,
               callout.words.status.empty() ? 0.0f : _ui.Measure(callout.words.status, regularCenter, _area.Width()).width) +
      2.0f * labelPad + _ui.Pixels(1.0);
    float& widest = labelWidths[callout.left ? 0 : 1];
    widest = std::max(widest, width);
  }

  // Where the station and its callouts stand: in landscape to the right of the panels at the left, where that leaves
  // the station room, and otherwise the whole area, under the panels. A side whose marks do not fit one above the other
  // takes a second column, and a third, outward from the station; its labels then give way, as on one column, and so
  // do they where there is no room for them beside the station.
  const float limbTop = _area.bottom - _area.Height() * LIMB_SHARE;
  const float leastSpire = _ui.Pixels(STATION_LEAST_WIDTH_MILLIMETERS);
  const float labelHeight = 2.0f * lineHeight + labelPad;
  // A family's shape and its halo reach past the mark's square (DrawFacilityMark), so marks are spaced by what is drawn.
  const float drawn = mark * STATION_MARK_DRAWN_SHARE;
  const float step = 2.0f * drawn + gap; // from one column of marks to the next
  const auto core = [&](bool _labels) { return std::max(2.0f * drawn, _labels ? labelHeight : 0.0f); };
  // The height _columns columns of one side take at the most, the side's callouts dealt to them in turn from the top.
  const auto stackHeight = [&](bool _left, std::size_t _columns, bool _labels)
  {
    std::vector<float> heights(_columns, -gap);
    std::size_t dealt = 0;
    for (const Callout& callout : callouts)
    {
      if (callout.left == _left)
      {
        heights[dealt++ % _columns] += core(_labels) + gap;
      }
    }
    return *std::ranges::max_element(heights);
  };
  const auto columnWidth = [&](bool _left, std::size_t _columns, bool _labels)
  { return static_cast<float>(_columns) * step + gap + (_labels ? labelWidths[_left ? 0 : 1] + gap : 0.0f); };
  Rect region = _area.Inflated(-spacing * 0.5f);
  bool labels = false;
  std::array<std::size_t, 2> columns = {1, 1}; // left, right
  bool oneSide = false;                        // every mark to the left of the station
  if (leaning)
  {
    region = clearRegion;
  }
  else if (inRows)
  {
    region = {whole.left, whole.top, whole.right, whole.bottom - rowsHeight};
  }
  else
  {
    const Rect& clear = clearRegion;
    // Each way in turn: the clear region with labels, without, and with every mark on one side of the station, as when
    // a sheet leaves a narrow room; then the whole area.
    struct Try
    {
      Rect region;
      bool labels = false;
      bool oneSide = false;
    };
    const std::array<Try, 5> tries = {
      {{clear, labelColumns, false}, {clear, false, false}, {clear, false, true}, {region, labelColumns, false}, {region, false, false}}};
    bool found = false;
    const auto sides = [&](bool _oneSide)
    {
      for (std::size_t index = 0; index < callouts.size(); ++index)
      {
        callouts[index].left = _oneSide || index % 2 == 0;
      }
    };
    for (const Try& attempt : tries)
    {
      sides(attempt.oneSide);
      const Rect& candidate = attempt.region;
      const bool withLabels = attempt.labels;
      std::array<std::size_t, 2> wanted = {1, 1};
      bool stacks = true;
      for (const bool left : {true, false})
      {
        std::size_t& count = wanted[left ? 0 : 1];
        while (count < STATION_MOST_COLUMNS && stackHeight(left, count, withLabels) > candidate.Height())
        {
          ++count;
        }
        stacks = stacks && stackHeight(left, count, withLabels) <= candidate.Height() && (!withLabels || count == 1);
      }
      const float right = attempt.oneSide ? gap : columnWidth(false, wanted[1], withLabels);
      // With every mark on one side, as beside an open sheet, the station may be a quarter as narrow.
      const float least = attempt.oneSide ? leastSpire * 0.25f : leastSpire;
      if (stacks && candidate.Width() - columnWidth(true, wanted[0], withLabels) - right >= least)
      {
        region = candidate;
        labels = withLabels;
        columns = wanted;
        oneSide = attempt.oneSide;
        found = true;
        break;
      }
    }
    if (!found)
    {
      sides(false);
      // No way fits with the station at its least width: the whole area, no labels, and as many columns as the marks
      // need, the station as narrow as they leave it. Marks never stand on one another.
      for (const bool left : {true, false})
      {
        std::size_t& count = columns[left ? 0 : 1];
        while (count < STATION_MOST_COLUMNS && stackHeight(left, count, false) > region.Height())
        {
          ++count;
        }
      }
    }
  }
  ReadStationDrag(_ui, region);
  if (m_reducedMotion && !m_turn.Dragging())
  {
    m_turn = {};
  }
  m_turn.Advance(m_clockMilliseconds);

  const float leftColumns = columnWidth(true, columns[0], labels);
  const Rect spireBox =
    leaning  ? region.Inflated(-_ui.Pixels(LEAN_MARGIN_MILLIMETERS))
    : inRows ? Rect{region.left, region.top + spacing, region.right, region.bottom - region.Height() * LIMB_SHARE}
             : Rect{region.left + leftColumns, region.top + mark,
                    std::max(region.left + leftColumns + 1.0f, region.right - (oneSide ? gap : columnWidth(false, columns[1], labels))),
                    std::max(region.top + mark + 1.0f, limbTop - spacing)};
  // The ships at the station (C-18), and the camera at rest and on its way to the Dock, where they wait large (D302).
  // The glide moves the camera, so the light, Hollin and the sky stay where they are in the world and are seen from
  // where it has gone; the body's limb, 200 km below, does not move for a few hundred metres of it.
  const std::vector<ShipBerth> berths = ReadBerths(_base, plan);
  AdvanceGlide();
  std::vector<ShipBerth> waiting = berths;
  waiting.reserve(berths.size() + m_shipMoves.size());
  for (const ShipMove& move : m_shipMoves)
  {
    waiting.push_back(move.berth);
  }
  // At rest the camera frames the station and the ships waiting at it, and no more: a station with none is framed as it
  // was before it had ships. When one comes or goes the frame eases to its new size over the glide's time. At the Dock
  // the shot frames the Dock's places, empty or not, so the view there stays put as ships come and go.
  const std::optional<StationReach> settled = ShipsReach(waiting);
  const std::optional<StationReach> ships = EaseShipsReach(settled, plan);
  // The camera looks down by what puts the horizon where Cradle's station at the start has it in this box, so every
  // station, taller or shorter, over whichever body, keeps the same strip of the limb under it (C-20, ADR-047). Where
  // the box binds the station by its width, that line can fall below the area: the limb then stands on the area's foot.
  plan.pitchRadians = StationPitchOnLine(plan, spireBox, _ui.Bounds(), ships, _area.bottom - _ui.Pixels(LIMB_LEAST_MILLIMETERS));
  // The upright camera of the same box: a star given by its bearing as the map's camera sees it is read level.
  const StationCamera upright(plan, spireBox, _ui.Bounds(), ships);
  if (leaning)
  {
    plan.lean = STATION_LEAN;
  }
  const double restTurn = leaning ? STATION_LEAN_REST_RADIANS : STATION_REST_RADIANS;
  const std::vector<ShipBerth> places = FramedBerths(plan, waiting);
  const StationCamera rest(plan, spireBox, _ui.Bounds(), ships);
  m_restDistance = rest.Distance();
  // On a glide from the map, the camera comes from the map's view of the body to its rest (C-20); otherwise it rests,
  // or goes to the Dock.
  const std::optional<StationApproach> approach = m_handoff.has_value() && m_stationFrame.has_value()
                                                    ? std::optional<StationApproach>{ApproachFrom(*m_handoff, *m_stationFrame)}
                                                    : std::nullopt;
  const StationCamera camera =
    approach.has_value() ? StationCamera(plan, spireBox, _ui.Bounds(), ships, *approach)
                         : StationCamera(plan, spireBox, _ui.Bounds(), ships, {DockShot(plan, places, restTurn), DockShare(), region});
  const bool atRest = DockShare() <= 0.0f && !approach.has_value();
  // The marks come as the approach comes to rest.
  const float arrived = approach.has_value() ? std::clamp((approach->share - 0.8f) / 0.2f, 0.0f, 1.0f) : 1.0f;
  // The star where it truly stands over the station: where the station stands in the map's world (C-20), or the map's
  // bearing, and the orbit's height (D189, D193), fixed in the world, and seen from where the camera has gone.
  const auto starHere = [&]
  {
    const std::array<float, 3> local = m_stationFrame->Local(m_stationFrame->star);
    return std::array<float, 4>{local[0], local[1], local[2], 0.0f};
  };
  const std::array<float, 3> light =
    rest.SeenToward(m_stationFrame.has_value() ? starHere() : upright.WorldToward(StationStarSeen(upright, bearing)));
  m_layout.station = rest.Bounds();
  const float axisX = rest.ScreenAt({0.0f, 0.0f, 0.0f}).x;
  const Point bodyCenter = _area.Center();
  const float bodyRadius = BodyRadius(_ui, _area);
  m_sky = camera.Sky(0.0);
  if (m_stationFrame.has_value())
  {
    // The map's sky, seen from where the station stands in its world (D307, C-20).
    m_sky.basis.right = m_stationFrame->World(m_sky.basis.right);
    m_sky.basis.up = m_stationFrame->World(m_sky.basis.up);
    m_sky.basis.toward = m_stationFrame->World(m_sky.basis.toward);
  }
  if (approach.has_value())
  {
    // The map lays its sky about the frame's middle, and not its camera's axis; the approach comes from there.
    const Point middle = _ui.Bounds().Center();
    const float gone = 1.0f - approach->share;
    m_sky.basis.axisOffsetPixels[0] -= gone * (approach->axis.x - middle.x);
    m_sky.basis.axisOffsetPixels[1] -= gone * (approach->axis.y - middle.y);
  }
  const std::array<float, 4> worldLight = rest.WorldToward(light);
  const std::array<float, 3> seenLight = camera.SeenToward(worldLight);
  Point hollinCenter = {bodyCenter.x + bodyRadius * 1.45f, bodyCenter.y - bodyRadius * 1.25f};
  if (!atRest)
  {
    const Rect frame = _ui.Bounds();
    const std::array<float, 3> ray = rest.RayAt(hollinCenter);
    hollinCenter = SkyPixel(m_sky, {frame.Width(), frame.Height()}, m_stationFrame.has_value() ? m_stationFrame->World(ray) : ray)
                     .value_or(hollinCenter);
    hollinCenter = {hollinCenter.x + frame.left, hollinCenter.y + frame.top};
  }

  // The body below, lit from the star as the map lights it (D189, ADR-041), with its halo where it has air (D194). Its
  // limb is where the orbit's geometry puts it (D193): from 200 km above a moon of 1,700 km the horizon lies 26.5 degrees
  // below the level and the disc spans 127 degrees, so across the screen the limb is a gentle curve. The shader draws a
  // disc, so the disc is the circle through the horizon at the axis and at the area's farther edge.
  const float horizonTop = rest.HorizonAt(axisX);
  const float edge = std::max(axisX - _area.left, _area.right - axisX);
  const float sag = std::max(0.5f, rest.HorizonAt(axisX + edge) - horizonTop);
  const float limbRadius = std::min((edge * edge + sag * sag) / (2.0f * sag), LIMB_LARGEST_RADIUS_PIXELS);
  const Point limbCenter = {axisX, horizonTop + limbRadius};
  m_layout.body = {limbCenter.x - limbRadius, limbCenter.y - limbRadius, limbCenter.x + limbRadius, limbCenter.y + limbRadius};
  if (leaning)
  {
    // The leaning view's limb runs across the area at a slant, with the ground below it down to the area's foot.
    const float highest = std::min(rest.HorizonAt(_area.left), rest.HorizonAt(_area.right));
    m_layout.body = {_area.left, std::clamp(highest, _area.top, _area.bottom), _area.right, _area.bottom};
  }

  // The system map's sky, laid on the station's camera (D307), dimmed by what of the view is lit: the ice's day side,
  // Hollin's at the brightness it is drawn, and the station's sections (D193). A drag turns the station and not the
  // camera, so the sky stays put with Hollin, the limb and the light.
  LitNearBody ice = {camera.NearBody(), seenLight, NeuronClient::Size{_ui.Bounds().Width(), _ui.Bounds().Height()}};
  ice.view.relief = leaning; // the leaning view sees the ground from close enough for its ranges and craters (D463)
  {
    std::vector<LitDisc> discs;
    if (!m_offersSystem)
    {
      discs.push_back({hollinCenter, bodyRadius * 1.6f, seenLight, HOLLIN_SHADE});
    }
    std::vector<Rect> sections;
    for (const StationSection& section : plan.sections)
    {
      const Point foot = camera.ScreenAt({-section.coreMeters, section.footMeters, 0.0f});
      const Point head = camera.ScreenAt({section.coreMeters, section.footMeters + section.heightMeters, 0.0f});
      sections.push_back({std::min(foot.x, head.x), std::min(foot.y, head.y), std::max(foot.x, head.x), std::max(foot.y, head.y)});
    }
    m_sky.brightness = SkyBrightness(LitShare(_sky, discs, sections, &ice));
    if (approach.has_value())
    {
      // From the map's, which is never dimmed.
      m_sky.brightness = 1.0f + (m_sky.brightness - 1.0f) * approach->share;
    }
    DrawStationSky(_ui, _sky, m_sky);
  }

  // Hollin, as the body view draws it, where there is no system map to show it (D196).
  if (!m_offersSystem)
  {
    const SurfaceLook hollin = SurfaceFor(L"Hollin");
    _ui.Draw().FillSurface(hollinCenter, bodyRadius * 1.6f, hollin.palette, hollin.seed,
                           Color{HOLLIN_SHADE, HOLLIN_SHADE, HOLLIN_SHADE, 1.0f}, seenLight[0], seenLight[1], seenLight[2]);
  }
  const SurfaceLook look = SurfaceFor(_base.place);
  if (!leaning && (look.palette == NeuronClient::SurfacePalette::Rust || look.palette == NeuronClient::SurfacePalette::Ice))
  {
    _ui.Draw().FillGlow(limbCenter, limbRadius * 1.04f, theme.accent.WithAlpha(0.12f * arrived));
  }
  // The ice below, each pixel lit from the ground's own normal (ADR-041): bright toward the star, through a sharp
  // terminator to the black of the night side where the view turns from it.
  _ui.Draw().FillSurfaceNear(_sky, ice.view, look.palette, look.seed, Color{1.0f, 1.0f, 1.0f, 1.0f}, seenLight[0], seenLight[1],
                             seenLight[2]);
  if (approach.has_value() && m_handoff.has_value() && m_stationFrame.has_value())
  {
    // From far off the body is the map's disc, as the map draws it, and it gives way to the ground below as the camera
    // comes down to it (C-20).
    const float distance = ice.view.distanceRadii;
    const float distant = std::clamp((distance - 1.6f) / 2.4f, 0.0f, 1.0f);
    if (distant > 0.0f && distance > 1.0f)
    {
      const std::array<double, 3> middle = camera.BodyCenter();
      const Point at = camera.ScreenAt({static_cast<float>(middle[0]), static_cast<float>(middle[1]), static_cast<float>(middle[2])});
      const float radius = camera.FocalPixels() * std::tan(std::asin(1.0f / distance));
      const StationSky seen = camera.Sky(0.0);
      const StationFrame& place = *m_stationFrame;
      const NeuronClient::ViewBasis basis =
        BodyBasisFor(*m_handoff, {place.World(seen.basis.right), place.World(seen.basis.up), place.World(seen.basis.toward)});
      const std::array<float, 4>& halo = m_handoff->halo;
      if (halo[3] > 0.0f)
      {
        _ui.Draw().FillGlow(at, radius * m_handoff->haloScale, Color{halo[0], halo[1], halo[2], halo[3] * distant});
      }
      const std::array<float, 4>& tint = m_handoff->tint;
      _ui.Draw().SetViewBasis(basis);
      _ui.Draw().FillSurface(at, radius, look.palette, look.seed, Color{tint[0], tint[1], tint[2], tint[3] * distant}, seenLight[0],
                             seenLight[1], seenLight[2]);
      _ui.Draw().SetViewBasis({});
    }
  }

  // The station over it, from the baked table (ADR-072): lit by the same star, a little light given back from the body
  // below, and as much everywhere as the planets' night side keeps (ADR-041).
  NeuronClient::MeshScene scene;
  scene.clip = camera.Clip();
  // Reflections need the eye even when there is no Shield to supply it.
  const auto& eye = camera.Eye();
  scene.eye = {static_cast<float>(eye[0]), static_cast<float>(eye[1]), static_cast<float>(eye[2]), 0.0f};
  scene.starToward = worldLight;
  scene.starColor = LinearFromDisplay(STATION_STAR_COLOR);
  const StationFill fill = StationIceFill(scene.starToward);
  scene.fillToward = fill.toward;
  scene.fillColor = fill.color;
  scene.ambient = LinearFromDisplay(STATION_AMBIENT);
  scene.materials = m_station->palette;
  const double turnRadians = restTurn + m_turn.Radians();
  // The parts, the ships and the Shield in the station's own space, which its turn puts in the world: the lamps' shadow
  // maps are kept in that space, so a drag that turns the station makes none (ADR-078).
  std::vector<NeuronClient::MeshInstance> instances = StationInstances(*m_station, plan, 0.0);
  // A base still being founded stands dark, lit by the star and the ice alone, with no lamp and no ambient; one founded
  // less than a day ago has its light climb from Command both ways the first time it is drawn, as the arrival's does
  // (C-19, C-20).
  {
    float lockHeight = 0.0f;
    for (const StationSection& section : plan.sections)
    {
      if (section.kind == StationSectionKind::Module && section.module == ModuleKind::Command)
      {
        lockHeight = section.footMeters + section.heightMeters * 0.5f;
      }
    }
    const float span = std::max(1.0f, std::max(lockHeight, plan.heightMeters - lockHeight));
    const std::optional<std::int64_t> climbed = m_climbFrom.has_value() && m_clockMilliseconds.has_value()
                                                  ? std::optional<std::int64_t>{*m_clockMilliseconds - *m_climbFrom}
                                                  : std::nullopt;
    const bool dark = _base.foundingEnds.has_value();
    m_climbing = !dark && climbed.has_value() && *climbed < ARRIVAL_CLIMB_MILLISECONDS * 2;
    if (dark || m_climbing)
    {
      const float reached = climbed.has_value()
                              ? span * (1.0f + CLIMB_RAMP_SHARE) * static_cast<float>(std::max<std::int64_t>(0, *climbed)) /
                                  static_cast<float>(ARRIVAL_CLIMB_MILLISECONDS)
                              : 0.0f;
      for (NeuronClient::MeshInstance& instance : instances)
      {
        // The part's foot is the fourth column of its second row: its height up the spire.
        const float behind = reached - std::abs(instance.world[7] - lockHeight);
        const float share = dark ? 0.0f : std::clamp(behind / (span * CLIMB_RAMP_SHARE), 0.0f, 1.0f);
        instance.lamp *= share * share * (3.0f - 2.0f * share);
      }
      const float lit = dark ? 0.0f : std::clamp(reached / (span * (1.0f + CLIMB_RAMP_SHARE)), 0.0f, 1.0f);
      for (std::size_t channel = 0; channel < 3; ++channel)
      {
        scene.ambient[channel] *= lit;
      }
    }
  }
  ShowDockedShips(_ui, _base, plan, berths, camera, turnRadians, instances);
  ShowSiege(_base, spireBox, leaning, camera, turnRadians, instances);
  ShowShield(_base, plan, camera, turnRadians, scene, instances);
  Hear(plan, camera, turnRadians);
  // The lamps' lights (ADR-078), each part lit by those that reach it; the lamp's share is each instance's.
  const StationLights lit = LightStation(*m_station, instances);
  _ui.Draw().DrawMeshes(scene, instances, lit.lights, lit.assignment.indices,
                        NeuronClient::MeshTurned(NeuronClient::MeshAxis::Y, turnRadians));
  if (leaning)
  {
    ShadeSides(_ui, _sky, _clearRight + spacing * SIDE_SHADE_PAST_SPACINGS, _area.right, arrived);
  }

  // The works on the surface (D296), small and lit on the limb below the station, each to the side of its callout and
  // clear of the marks beside the station. A further works on a side stands half a step farther out (D392).
  std::vector<Point> works(plan.works.size());
  std::array<std::int32_t, 2> onSide = {};
  for (const Callout& callout : callouts)
  {
    if (!callout.work.has_value())
    {
      continue;
    }
    const auto nth = static_cast<float>(onSide[callout.left ? 0 : 1]++);
    if (leaning)
    {
      // On the ground either side of the station, the nearer to the middle the farther the work is on its side.
      const float in = LEAN_WORK_SHARE + LEAN_WORK_STEP * nth;
      const float at = region.left + region.Width() * (callout.left ? in : 1.0f - in);
      const float ground = std::max(rest.HorizonAt(at), region.top);
      works[*callout.work] = {at, ground + (region.bottom - ground) * (callout.left ? LEAN_WORK_DOWN[0] : LEAN_WORK_DOWN[1])};
      continue;
    }
    const float out = 1.0f + SURFACE_WORK_STEP * nth;
    const float x = axisX + (callout.left ? -1.0f : 1.0f) * spireBox.Width() * SURFACE_WORK_SHARE * out;
    works[*callout.work] = {x, rest.HorizonAt(x) + SURFACE_WORK_BELOW_PIXELS};
  }
  const Color lamp = {1.0f, 0.88f, 0.66f, 1.0f};
  for (std::size_t index = 0; index < works.size(); ++index)
  {
    // A work on the limb is some 850 km away: its lamps are a point of light and their glow, the same few pixels at
    // every size class, whatever the screen's density. Its lights are out while its output is lost or it goes up, and
    // at the recovery's share after a sack (C-17, D284).
    const Point work = works[index];
    if (arrived < 1.0f)
    {
      break;
    }
    if (!plan.works[index].lit)
    {
      _ui.Draw().FillCircle(work, SURFACE_WORK_LAMP_PIXELS, theme.mutedText.WithAlpha(0.35f));
      continue;
    }
    _ui.Draw().FillGlow(work, SURFACE_WORK_GLOW_PIXELS, lamp.WithAlpha(0.45f * plan.lampShare));
    _ui.Draw().FillCircle(work, SURFACE_WORK_LAMP_PIXELS, lamp.WithAlpha(std::max(0.35f, plan.lampShare)));
  }

  // Each callout's target, which turning does not move: a section's is on the axis at its middle, out by its body on
  // the callout's side; a work's is the work.
  const auto targetOf = [&](const Callout& _callout, const StationCamera& _seenBy)
  {
    if (_callout.work.has_value())
    {
      return works[*_callout.work];
    }
    const StationSection& section = plan.sections[_callout.section.value_or(0)];
    const float middle = section.footMeters + section.heightMeters * 0.5f;
    // A built Shield's callout ends on the rim of its coil nearest the keel, the structure the player sees (D313). The
    // coil is a ring about the axis, so neither a turn nor the camera's place round the station moves its rim off it.
    if (_callout.site == WALLS && _base.walls > 0)
    {
      if (const std::optional<std::array<float, 3>> rim =
            ShieldCoilRim(*m_station, plan.heightMeters, std::min(_base.walls, SHIELD_TOP_LEVEL), ShieldDockBand(plan), middle,
                          _callout.left ? -1.0f : 1.0f);
          rim.has_value())
      {
        return _seenBy.ScreenAt(*rim);
      }
    }
    const Point axis = _seenBy.ScreenAt({0.0f, middle, 0.0f});
    if (leaning)
    {
      return axis;
    }
    const float out = _seenBy.ScreenAt({section.coreMeters, middle, 0.0f}).x - axis.x;
    return Point{axis.x + (_callout.left ? -out : out), axis.y};
  };
  for (Callout& callout : callouts)
  {
    callout.target = targetOf(callout, camera);
    if (callout.site == WALLS)
    {
      m_layout.wallsTarget = callout.target;
    }
  }

  if (leaning)
  {
    // The tags are placed by the frame the station settles in, and not by its ease or the glide to the Dock, so that none
    // moves while the camera does; their leaders follow the camera.
    const StationCamera still(plan, spireBox, _ui.Bounds(), settled);
    std::vector<StationTag> tags;
    for (const Callout& callout : callouts)
    {
      // A status counts down, so its width is taken in whole steps: a tag keeps its place from one minute to the next.
      const float words =
        std::max(_ui.Measure(callout.words.name, bold, _area.Width()).width,
                 callout.words.status.empty() ? 0.0f : _ui.Measure(callout.words.status, regularCenter, _area.Width()).width);
      const float widthStep = _ui.Pixels(TAG_WIDTH_STEP_MILLIMETERS);
      tags.push_back({targetOf(callout, still),
                      {std::ceil(words / widthStep) * widthStep + 2.0f * drawn + 3.0f * labelPad,
                       std::max(_ui.TargetPixels(), 2.0f * lineHeight + labelPad)}});
    }
    const std::vector<StationTagPlace>& tagPlaces = TagPlaces(tags, region, StationObstacles(plan, waiting, still, restTurn), _ui);
    for (std::size_t index = 0; index < callouts.size(); ++index)
    {
      Callout& callout = callouts[index];
      callout.label = tagPlaces[index].plate;
      callout.leaves = tagPlaces[index].end;
      callout.left = callout.leaves.x > callout.label.Center().x;
      callout.at = {callout.label.left + labelPad + drawn, callout.label.Center().y};
    }
  }

  // The marks in rows, from the top of the station down and left to right, as many in each row as in the last or one more.
  if (inRows)
  {
    const std::size_t each = (callouts.size() + markRows - 1) / markRows;
    const float cell = region.Width() / static_cast<float>(each);
    for (std::size_t index = 0; index < callouts.size(); ++index)
    {
      const std::size_t row = index / each;
      const float rowTop = region.bottom + cellGap + static_cast<float>(row) * (_ui.TargetPixels() + cellGap);
      callouts[index].at = {region.left + (static_cast<float>(index % each) + 0.5f) * cell, rowTop + _ui.TargetPixels() * 0.5f};
    }
  }

  // The marks in columns beside the station, each as near its target's height as the marks above and below it let it
  // be, and none outside the region.
  const float coreHeight = core(labels); // the mark and its label, without the ships
  for (Callout& callout : callouts)
  {
    callout.slot = coreHeight;
  }
  for (const bool left : {true, false})
  {
    if (leaning || inRows)
    {
      break;
    }
    std::vector<Callout*> side;
    for (Callout& callout : callouts)
    {
      if (callout.left == left)
      {
        side.push_back(&callout);
      }
    }
    std::ranges::stable_sort(side, {}, [](const Callout* _callout) { return _callout->target.y; });
    const std::size_t count = columns[left ? 0 : 1];
    for (std::size_t columnIndex = 0; columnIndex < count; ++columnIndex)
    {
      std::vector<Callout*> column;
      for (std::size_t index = columnIndex; index < side.size(); index += count)
      {
        column.push_back(side[index]);
      }
      if (column.empty())
      {
        continue;
      }
      // The top of each slot: first pushed down below the one above, then pulled up above the one below and the foot,
      // and never above the region's top: a column too tall for the region runs on below it rather than over itself.
      std::vector<float> tops(column.size());
      float floor = region.top;
      for (std::size_t index = 0; index < column.size(); ++index)
      {
        tops[index] = std::max(column[index]->target.y - coreHeight * 0.5f, floor);
        floor = tops[index] + column[index]->slot + gap;
      }
      float ceiling = region.bottom;
      for (std::size_t index = column.size(); index-- > 0;)
      {
        tops[index] = std::min(tops[index], ceiling - column[index]->slot);
        ceiling = tops[index] - gap;
      }
      floor = region.top;
      for (std::size_t index = 0; index < column.size(); ++index)
      {
        tops[index] = std::max(tops[index], floor);
        floor = tops[index] + column[index]->slot + gap;
      }
      const float out = static_cast<float>(columnIndex) * step;
      const float markX = left ? spireBox.left - gap - drawn - out : spireBox.right + gap + drawn + out;
      for (std::size_t index = 0; index < column.size(); ++index)
      {
        Callout& callout = *column[index];
        callout.at = {markX, tops[index] + coreHeight * 0.5f};
        if (labels)
        {
          const float width = labelWidths[left ? 0 : 1];
          const float height = (callout.words.status.empty() ? 1.0f : 2.0f) * lineHeight + labelPad;
          const float right = left ? callout.at.x - drawn - gap : callout.at.x + drawn + gap + width;
          callout.label = {right - width, callout.at.y - height * 0.5f, right, callout.at.y + height * 0.5f};
        }
      }
    }
  }

  // The hairlines, over the station: from each mark's edge to what it names, with a dot where it ends. They fade as the
  // camera goes to the Dock (C-18), where what they name is out of the view or far from its mark.
  const float hairline = std::max(1.0f, _ui.Pixels(STATION_HAIRLINE_MILLIMETERS));
  const float seen = std::min(1.0f - DockShare(), arrived);
  std::vector<Rect> marks;
  for (const Callout& callout : callouts)
  {
    marks.push_back({callout.at.x - drawn, callout.at.y - drawn, callout.at.x + drawn, callout.at.y + drawn});
    if (labels || leaning)
    {
      marks.push_back(callout.label);
    }
  }
  const std::optional<RailJump> jump = ShowInbound(_ui, _base, region, _sky.top, spireBox, leaning, marks, seen);
  for (const Callout& callout : callouts)
  {
    if (seen <= 0.0f)
    {
      break;
    }
    if (leaning)
    {
      // An elbowed leader, level as it leaves the tag, to a small square on what it names.
      const Color leader = theme.accent.WithAlpha((m_selected == callout.site ? 1.0f : 0.6f) * seen);
      const float half = _ui.Pixels(TAG_NODE_MILLIMETERS);
      const float turnOut = _ui.Pixels(TAG_ELBOW_MILLIMETERS);
      const Point elbow = {callout.leaves.x + (callout.left ? turnOut : -turnOut), callout.leaves.y};
      _ui.Draw().Line(callout.leaves, elbow, hairline, leader);
      _ui.Draw().Line(elbow, callout.target, hairline, leader);
      _ui.Draw().StrokeRect({callout.target.x - half, callout.target.y - half, callout.target.x + half, callout.target.y + half}, leader,
                            hairline);
      continue;
    }
    if (inRows)
    {
      // Only the mark in hand is joined to what it names: eight lines from one row would cross the station.
      if (m_selected == callout.site)
      {
        _ui.Draw().Line({callout.at.x, callout.at.y - mark}, callout.target, hairline, theme.accent.WithAlpha(seen));
        _ui.Draw().FillCircle(callout.target, hairline * 2.0f, theme.accent.WithAlpha(seen));
      }
      continue;
    }
    const Point from = {callout.at.x + (callout.left ? mark : -mark), callout.at.y};
    _ui.Draw().Line(from, callout.target, hairline, theme.mutedText.WithAlpha(0.75f * seen));
    _ui.Draw().FillCircle(callout.target, hairline * 2.0f, theme.text.WithAlpha(0.85f * seen));
  }

  m_layout.siteMarks.assign(_base.sites.size(), Rect{});
  m_layout.siteLabels.assign(_base.sites.size(), Rect{});
  m_layout.siteTargets.assign(_base.sites.size(), Point{});
  // At the Dock the ships take the view, and the marks give way past half of the glide (C-18): the Ships panel brings
  // them back.
  for (const Callout& callout : callouts)
  {
    if (seen < 0.5f)
    {
      break;
    }
    const Point at = callout.at;
    const float half = inRows ? _ui.TargetPixels() * 0.5f : mark;
    const Rect markRect = leaning ? callout.label : Rect{at.x - half, at.y - half, at.x + half, at.y + half};
    const bool walls = callout.site == WALLS;
    const bool selected = m_selected == callout.site;
    if (leaning)
    {
      _ui.Draw().FillRect(markRect, theme.background.WithAlpha(TAG_PLATE_ALPHA), _ui.Pixels(TAG_CORNER_MILLIMETERS));
      _ui.Draw().StrokeRect(markRect, theme.accent.WithAlpha(selected ? 1.0f : 0.35f), hairline, _ui.Pixels(TAG_CORNER_MILLIMETERS));
    }
    if (walls)
    {
      m_layout.walls = markRect;
      DrawWallsMark(_ui, _base, at, mark, lineHeight, !labels && !leaning);
    }
    else
    {
      m_layout.siteMarks[callout.site] = markRect;
      m_layout.siteTargets[callout.site] = callout.target;
      DrawSiteMark(_ui, _base, callout.site, at, mark, lineHeight, !labels && !leaning);
    }
    DrawOrderBadge(_ui, _base, callout.site, at, mark);
    // Without columns of labels, a selected mark's label stands beside it, toward the station (D304).
    Rect label = callout.label;
    if (m_completedSite == callout.site)
    {
      const float left = 1.0f - _ui.Progress(m_completedAt, NeuronClient::EMPHASIS_MILLISECONDS);
      _ui.Draw().StrokeCircle(at, mark * 1.4f, _ui.Pixels(0.3), theme.positive.WithAlpha(left));
    }
    if (selected)
    {
      _ui.Selection(NeuronClient::MakeId("station-selection", callout.site), markRect);
    }
    if (!labels && !leaning && selected)
    {
      const float width =
        std::max(_ui.Measure(callout.words.name, bold, _area.Width()).width,
                 callout.words.status.empty() ? 0.0f : _ui.Measure(callout.words.status, regularCenter, _area.Width()).width) +
        2.0f * labelPad + _ui.Pixels(1.0);
      const float height = (callout.words.status.empty() ? 1.0f : 2.0f) * lineHeight + labelPad;
      const float left = callout.left ? at.x + mark * 1.5f + gap : at.x - mark * 1.5f - gap - width;
      label = {left, at.y - height * 0.5f, left + width, at.y + height * 0.5f};
      if (inRows)
      {
        // Over the rows, above its own mark as near as the edges let it.
        const float x = std::clamp(at.x - width * 0.5f, region.left, std::max(region.left, region.right - width));
        label = {x, region.bottom - height, x + width, region.bottom};
      }
      else if (label.left < region.left || label.right > region.right)
      {
        // No room beside it: above it, kept inside the body's area, which reaches past the region beside the stats.
        const float x = std::clamp(at.x - width * 0.5f, _area.left, std::max(_area.left, _area.right - width));
        const float bottom = at.y - drawn - gap;
        label = {x, bottom - height, x + width, bottom};
      }
    }
    if (labels || leaning || selected)
    {
      const bool muted = walls && MarkStateOf(_base.walls) != ModuleMarkState::Built;
      // The desktop's columns of labels are plain text beside their marks (D313); a label shown for a selected mark,
      // where there are no columns, stands on its pill over the station.
      if (!labels && !leaning)
      {
        _ui.Draw().FillRect(label, theme.background.WithAlpha(0.82f), _ui.Pixels(0.8));
      }
      // Plain text reads from its mark: a column's label is set against the side its mark is on.
      TextStyle nameStyle = boldCenter;
      TextStyle statusStyle = regularCenter;
      if (labels)
      {
        const bool markRight = label.Center().x < at.x;
        nameStyle.align = markRight ? NeuronClient::TextAlign::Trailing : NeuronClient::TextAlign::Leading;
        statusStyle.align = nameStyle.align;
      }
      if (leaning)
      {
        // Beside the mark on its plate, one line or two, in the plate's middle.
        nameStyle.align = NeuronClient::TextAlign::Leading;
        statusStyle.align = NeuronClient::TextAlign::Leading;
        const float height = (callout.words.status.empty() ? 1.0f : 2.0f) * lineHeight + labelPad;
        label = {at.x + drawn + labelPad, at.y - height * 0.5f, label.right, at.y + height * 0.5f};
      }
      const std::wstring& name = callout.words.name;
      _ui.LabelLine({label.left, label.top + labelPad * 0.5f, label.right, label.top + labelPad * 0.5f + lineHeight}, name, nameStyle,
                    name == L"+ Build" || name.starts_with(L"Build site") ? theme.accent
                    : muted                                               ? theme.mutedText
                                                                          : theme.text);
      if (!callout.words.status.empty())
      {
        _ui.LabelLine({label.left, label.top + labelPad * 0.5f + lineHeight, label.right, label.bottom}, callout.words.status, statusStyle,
                      callout.words.statusColor);
      }
      if (!walls && !leaning)
      {
        m_layout.siteLabels[callout.site] = label;
      }
    }
    if (walls)
    {
      DrawWallsQueue(_ui, _base, at, mark);
    }

    // The mark and its label each take a touch, so a finger on either opens the sheet.
    const bool hasLabel = !leaning && label.Width() > 0.0f; // the leaning view's tag is one target, its plate
    const bool tapped = walls ? _ui.Area(NeuronClient::MakeId("base-walls"), markRect) ||
                                  (hasLabel && _ui.Area(NeuronClient::MakeId("base-walls-label"), label))
                              : _ui.Area(NeuronClient::MakeId("base-site", callout.site), markRect) ||
                                  (hasLabel && _ui.Area(NeuronClient::MakeId("base-site-label", callout.site), label));
    if (tapped && !_base.foundingEnds.has_value())
    {
      m_selected = callout.site;
      const BaseSite* held = walls ? nullptr : &_base.sites[callout.site];
      if (held != nullptr && held->kind.has_value() && CommonLogic::IsWorks(*held->kind) && held->run.has_value())
      {
        m_tappedWorks = callout.site;
      }
      else
      {
        m_sheet.Open(callout.site);
      }
      m_markQueue = false;
      m_markPlace.reset();
    }
  }
  return jump;
}

void BaseScreen::ShowQueue(NeuronClient::Ui& _ui, const Rect& _area, const BaseSnapshot& _base)
{
  const NeuronClient::Theme& theme = _ui.Colors();
  _ui.Panel(_area, m_markQueue);
  const float padding = _ui.Pixels(PANEL_PADDING_MILLIMETERS);
  const float spacing = _ui.SpacingPixels();
  const Rect inner = _area.Inflated(-padding);
  const TextStyle bold = BoldBody(_ui);
  const TextStyle regular = OneLine(_ui);
  const float lineHeight = _ui.Measure(L"0", regular, inner.Width()).height;
  const float headingHeight = lineHeight * 1.5f;

  float y = inner.top + headingHeight;
  const float rowHeight = _ui.TargetPixels() + spacing * 0.5f;
  // The rows the band has room for, as the loop below draws them; the heading says how many it leaves
  // out (D205), which on a phone is all but the first (ADR-030).
  const auto fits = static_cast<std::size_t>(std::max(0.0f, std::floor((inner.bottom + 1.0f - y) / rowHeight)));
  const std::size_t listed = std::min(_base.queue.size(), fits);
  // The longest heading that fits, so that "1 MORE" is never what is cut.
  const std::size_t hidden = _base.queue.size() - listed;
  std::wstring heading = QueueHeadingText(_base.queue.size(), _base.queueSlots, hidden);
  for (const HeadingLength length : {HeadingLength::Short, HeadingLength::Bare})
  {
    if (_ui.Measure(heading, bold, inner.Width() * 4.0f).width <= inner.Width())
    {
      break;
    }
    heading = QueueHeadingText(_base.queue.size(), _base.queueSlots, hidden, length);
  }
  _ui.LabelLine({inner.left, inner.top, inner.right, inner.top + headingHeight}, heading, bold, theme.mutedText);
  if (_base.queue.empty())
  {
    _ui.LabelLine({inner.left, y, inner.right, y + lineHeight}, L"Empty. Tap a site to build.", regular, theme.mutedText);
    return;
  }

  TextStyle boldRight = bold;
  boldRight.align = NeuronClient::TextAlign::Trailing;
  TextStyle regularRight = regular;
  regularRight.align = NeuronClient::TextAlign::Trailing;
  for (std::size_t i = 0; i < _base.queue.size() && y + rowHeight <= inner.bottom + 1.0f; ++i)
  {
    const BaseQueueEntry& entry = _base.queue[i];
    const Rect row = {inner.left, y, inner.right, y + rowHeight - spacing * 0.25f};
    const bool building = entry.UnderWay();
    if (building)
    {
      _ui.Draw().FillRect(row, theme.raised, _ui.Pixels(0.8));
    }
    const float ring = std::min(row.Height() * 0.8f, _ui.TargetPixels() * 0.8f);
    const Point ringAt = {row.left + spacing * 0.5f + ring * 0.5f, row.Center().y};
    if (building)
    {
      // How far along it is, as the ring on its site has it (D201).
      DrawActiveRing(_ui.Draw(), ringAt, ring * 0.42f, theme.accent, theme.text, theme.background, Progress(entry, _base.now),
                     PulseOpacity(m_pulseSeconds));
      m_pulsing = true;
    }
    DrawModuleSign(_ui.Draw(), entry.kind, ringAt, ring * 0.5f, theme.text);
    if (!building)
    {
      // One that waits has no ring, only its place in the queue (D201).
      DrawQueuePlace(_ui, ringAt, ring * 0.5f, i + 1, true);
    }

    const float textLeft = ringAt.x + ring * 0.5f + spacing;
    // By the last word from a far base a job can be over already (D429).
    const bool over = entry.finishes <= _base.now;
    const std::wstring when = over ? std::wstring(L"done") : DurationText(entry.finishes - _base.now);
    const std::wstring whenLine = over       ? std::wstring(L"by now")
                                  : building ? std::wstring(L"left")
                                             : L"ends " + ClockText(entry.finishes, _base.now, _base.startSinceMonday);
    const float whenWidth =
      std::max(_ui.Measure(when, bold, inner.Width()).width, _ui.Measure(whenLine, regular, inner.Width()).width) + 2.0f;
    const float textTop = row.Center().y - lineHeight;
    const float right = row.right - spacing * 0.5f;
    const std::wstring what = QueueLine(entry);
    _ui.LabelLine({textLeft, textTop, right - whenWidth - spacing, textTop + lineHeight}, ModuleLevelName(entry.kind, entry.level), bold,
                  theme.text);
    _ui.LabelLine({textLeft, textTop + lineHeight, right - whenWidth - spacing, textTop + 2.0f * lineHeight}, what, regular,
                  theme.mutedText);
    _ui.LabelLine({right - whenWidth, textTop, right, textTop + lineHeight}, when, boldRight, theme.text);
    _ui.LabelLine({right - whenWidth, textTop + lineHeight, right, textTop + 2.0f * lineHeight}, whenLine, regularRight, theme.mutedText);
    if (_ui.Area(NeuronClient::MakeId("base-queue-row", entry.site), row))
    {
      Jump({RailJump::Kind::Site, entry.site});
    }
    y += rowHeight;
  }
}

void BaseScreen::ShowShips(NeuronClient::Ui& _ui, const Rect& _area, const BaseSnapshot& _base)
{
  const NeuronClient::Theme& theme = _ui.Colors();
  _ui.Panel(_area, m_send.Request().has_value() || m_dockOpen);
  const float padding = _ui.Pixels(PANEL_PADDING_MILLIMETERS);
  const float spacing = _ui.SpacingPixels();
  const Rect inner = _area.Inflated(-padding);
  const TextStyle bold = BoldBody(_ui);
  const TextStyle regular = OneLine(_ui);
  const float lineHeight = _ui.Measure(L"0", regular, inner.Width()).height;
  const float headingHeight = lineHeight * 1.5f;
  const std::size_t docked = static_cast<std::size_t>(std::ranges::count(_base.ships, CommonLogic::ShipStatus::Docked, &BaseShip::status));
  const Rect heading = {inner.left, inner.top, inner.right, inner.top + headingHeight};
  _ui.LabelLine(heading, std::format(L"SHIPS · {} OF {} DOCKED", docked, _base.ships.size()), bold, theme.mutedText);
  // The heading opens the panel, and the camera goes to the Dock (C-18); again, and it comes back.
  m_layout.shipsHeading = heading;
  if (_ui.Area(NeuronClient::MakeId("base-ships-heading"), heading))
  {
    m_dockOpen = !m_dockOpen;
  }
  float y = inner.top + headingHeight;
  const float rowHeight = _ui.TargetPixels() + spacing * 0.5f;
  for (std::size_t i = 0; i < _base.ships.size() && y + rowHeight <= inner.bottom + 1.0f; ++i)
  {
    const BaseShip& ship = _base.ships[i];
    const Rect row = {inner.left, y, inner.right, y + rowHeight - spacing * 0.25f};
    m_layout.shipRows.push_back(row);
    const bool sendable = ship.status == CommonLogic::ShipStatus::Docked;
    std::wstring where;
    switch (ship.status)
    {
    case CommonLogic::ShipStatus::Docked:
      where = L"Docked at " + ship.place + L" · tap to send";
      break;
    case CommonLogic::ShipStatus::Flying:
      where = ship.ends.has_value()
                ? std::format(L"To {} · lands {}", ship.toPlace, ClockText(*ship.ends, _base.now, _base.startSinceMonday))
                : L"To " + ship.toPlace;
      break;
    case CommonLogic::ShipStatus::Founding:
      where = ship.ends.has_value()
                ? std::format(L"Founding on {} · ends {}", ship.place, ClockText(*ship.ends, _base.now, _base.startSinceMonday))
                : L"Founding on " + ship.place;
      break;
    case CommonLogic::ShipStatus::Inspecting:
      where = ship.ends.has_value()
                ? std::format(L"Inspecting at {} · ends {}", ship.place, ClockText(*ship.ends, _base.now, _base.startSinceMonday))
                : L"Inspecting at " + ship.place;
      break;
    case CommonLogic::ShipStatus::Watching:
      where = ship.ends.has_value()
                ? std::format(L"Watching {} · until {}", ship.place, ClockText(*ship.ends, _base.now, _base.startSinceMonday))
                : L"Watching " + ship.place;
      break;
    }
    const float textTop = row.Center().y - lineHeight;
    const float left = row.left + spacing * 0.5f;
    _ui.LabelLine({left, textTop, row.right, textTop + lineHeight}, ShipLabel(ship.kind), bold, sendable ? theme.text : theme.mutedText);
    _ui.LabelLine({left, textTop + lineHeight, row.right, textTop + 2.0f * lineHeight}, where, regular, theme.mutedText);
    if (m_send.Request().has_value() && m_send.Request()->ship == ship.ship)
    {
      _ui.Draw().StrokeRect(row, theme.accent, 1.0f);
      _ui.Selection(NeuronClient::MakeId("selected-ship", ship.ship), row);
    }
    if (sendable && _ui.Area(NeuronClient::MakeId("base-ship-row", ship.ship), row))
    {
      OpenSend({ship.ship, std::nullopt});
    }
    y += rowHeight;
  }
}

float BaseScreen::TitleHeight(const NeuronClient::Ui& _ui, const BaseSnapshot& _base) const
{
  const float line = _ui.Measure(L"0", _ui.Body(), 1000.0f).height;
  // The line of where and what it is, the name with LIVE beside it, a rule, the figures in one row (D459), the light to
  // the nearest place, and the age of the last word from a base where the seat is not (D429).
  const float stats = 1.1f + (_base.pool.reportedAt.has_value() ? 1.1f : 0.0f);
  return line * 0.9f + line * TITLE_NAME_LINES + line * 0.6f + std::max(line * FIGURE_CELL_LINES, _ui.TargetPixels()) + line * stats;
}

void BaseScreen::ShowTitle(NeuronClient::Ui& _ui, const Rect& _area, const BaseSnapshot& _base)
{
  const NeuronClient::Theme& theme = _ui.Colors();
  const float spacing = _ui.SpacingPixels();
  const float line = _ui.Measure(L"0", _ui.Body(), _area.Width()).height;
  TextStyle small = OneLine(_ui);
  small.emPixels *= 0.72f;
  small.weight = NeuronClient::FontWeight::Bold;
  TextStyle big = BoldBody(_ui);
  big.emPixels *= TITLE_NAME_EMS;
  big.weight = NeuronClient::FontWeight::Regular;
  big.trackingEms = NeuronClient::NAME_TRACKING_EMS;
  TextStyle regular = OneLine(_ui);
  TextStyle right = regular;
  right.align = NeuronClient::TextAlign::Trailing;
  const auto upper = [](std::wstring _text)
  {
    std::ranges::transform(_text, _text.begin(), [](wchar_t _c) { return static_cast<wchar_t>(std::towupper(_c)); });
    return _text;
  };

  // One line of where it is and what it is: its group, that it is the home group, and its kind (D313).
  float y = _area.top;
  const float bar = line * 0.8f;
  _ui.Draw().FillRect({_area.left, y + line * 0.38f, _area.left + bar, y + line * 0.5f}, theme.needs);
  const std::wstring kind = _base.home ? L"Home outpost" : L"Outpost";
  const std::wstring crumb = upper(_base.group.empty() ? kind : _base.group + (_base.home ? L" · Home group · " : L" · ") + kind);
  _ui.LabelLine({_area.left + bar + spacing * 0.5f, y, _area.right, y + line * 0.9f}, crumb, small, theme.mutedText);
  y += line * 0.9f;

  // The name, and LIVE beside it while the seat is there: its pool is as it stands, not a report (D81).
  const float nameRow = std::max(_ui.Measure(L"0", big, _area.Width()).height, line * TITLE_NAME_LINES);
  const std::wstring name = upper(_base.place);
  const float nameWidth = std::min(_ui.Measure(name, big, _area.Width()).width + 2.0f, _area.Width());
  _ui.LabelLine({_area.left, y, _area.right, y + nameRow}, name, big, theme.text);
  if (!_base.pool.reportedAt.has_value())
  {
    // Its dot is yellow and pulses slowly (D201), as large as the top bar's: LIVE_DOT_MILLIMETERS across, and
    // never under the word's x-height. The word and the border stay as they were.
    const float dot = std::max(_ui.Pixels(LIVE_DOT_MILLIMETERS) * 0.5f, small.emPixels * LIVE_DOT_LEAST_EM * 0.5f);
    const float pad = spacing * 0.45f;
    const float wordLeft = pad + 2.0f * dot + pad * 0.8f;
    const float width = wordLeft + _ui.Measure(L"LIVE", small, _area.Width()).width + pad * 1.5f;
    const float badgeTop = y + (nameRow - line * 1.1f) * 0.5f;
    const Rect badge = {_area.left + nameWidth + spacing, badgeTop, _area.left + nameWidth + spacing + width, badgeTop + line * 1.1f};
    _ui.Draw().FillRect(badge, theme.accent.WithAlpha(0.12f));
    _ui.Draw().StrokeRect(badge, theme.accent.WithAlpha(0.7f), 1.0f);
    _ui.Draw().FillCircle({badge.left + pad + dot, badge.Center().y}, dot, theme.needs.WithAlpha(PulseOpacity(m_pulseSeconds)));
    m_pulsing = true;
    _ui.LabelLine({badge.left + wordLeft, badge.top, badge.right, badge.bottom}, L"LIVE", small, theme.accent);
  }
  y += nameRow;
  _ui.Draw().FillRect({_area.left, y + line * 0.2f, _area.right, y + line * 0.2f + 1.0f}, theme.mutedText.WithAlpha(0.3f));
  y += line * 0.6f;

  // The stats (D179): the last report, where the seat is not here, and the light to the nearest place of the group.
  const auto row = [&](std::wstring_view _label, const std::wstring& _value)
  {
    _ui.LabelLine({_area.left, y, _area.right, y + line * 1.1f}, _label, regular, theme.mutedText);
    _ui.LabelLine({_area.left, y, _area.right, y + line * 1.1f}, _value, right, theme.text);
    y += line * 1.1f;
  };
  if (_base.pool.reportedAt.has_value())
  {
    row(L"Last report", DurationText(_base.now - *_base.pool.reportedAt) + L" old");
  }
  ShowFigures(_ui, {_area.left, y, _area.right, y + std::max(line * FIGURE_CELL_LINES, _ui.TargetPixels())}, _base);
  y += std::max(line * FIGURE_CELL_LINES, _ui.TargetPixels());
  if (!_base.nearPlaces.empty())
  {
    // What light delay is, in a note its row opens when tapped or clicked, the same on every device (D313).
    const NearPlace& nearest = _base.nearPlaces.front();
    const Rect lightRow = {_area.left, y, _area.right, y + line * 1.1f};
    row(L"Light to " + nearest.name, DurationText(nearest.light));
    m_layout.lightNote = lightRow;
    if (_ui.Area(NeuronClient::MakeId("base-light-row"), lightRow))
    {
      _ui.OpenPopover(LIGHT_NOTE);
    }
    const std::wstring note = std::format(L"Light takes {} to cross from here to {}. What you see of {} is that old, and an order "
                                          L"you send there takes as long to arrive.",
                                          DurationText(nearest.light), nearest.name, nearest.name);
    const float width = std::min(_ui.Pixels(NOTE_WIDTH_MILLIMETERS), _ui.Bounds().Width() * 0.8f);
    _ui.Popover(LIGHT_NOTE, lightRow, {width, _ui.Measure(note, _ui.Body(), width).height},
                [&note](NeuronClient::Ui& _inner, const Rect& _inside)
                { _inner.Label(_inside, note, _inner.Body(), _inner.Colors().text); });
  }
}

void BaseScreen::ShowFigures(NeuronClient::Ui& _ui, const Rect& _area, const BaseSnapshot& _base)
{
  // Command's level, the sites and the staff, and the power where the station stands on its ground, side by side: a word
  // over its figure (D459).
  const NeuronClient::Theme& theme = _ui.Colors();
  TextStyle word = OneLine(_ui);
  word.emPixels *= 0.72f;
  word.weight = NeuronClient::FontWeight::Bold;
  const TextStyle figure = BoldBody(_ui);
  const bool founding = _base.foundingEnds.has_value();
  struct Cell
  {
    std::wstring word;
    std::wstring figure;
    float width = 0.0f;
  };
  std::vector<Cell> cells = {{L"COMMAND", std::to_wstring(_base.commandLevel)},
                             {L"SITES", std::format(L"{} / {}", _base.SitesUsed(), _base.sites.size())},
                             {L"STAFF", std::format(L"{} / {}", _base.staffNeeded, _base.staffHoused)}};
  if (_base.powerHeldTenths > 0)
  {
    // It opens the ground, so it carries the chevron the standing orders' line does (D313, D417).
    cells.push_back(
      {founding ? L"POWER" : L"POWER ›", std::format(L"{} / {}", UnitsText(_base.powerUsedTenths), UnitsText(_base.powerHeldTenths))});
  }
  float total = 0.0f;
  for (Cell& cell : cells)
  {
    cell.width = std::max(_ui.Measure(cell.word, word, 1.0e6f).width, _ui.Measure(cell.figure, figure, 1.0e6f).width) + 1.0f;
    total += cell.width;
  }
  // What the words leave is the room between them, the same each time; where they leave too little, each gives a part.
  const float least = _ui.SpacingPixels();
  const float gaps = static_cast<float>(cells.size() - 1);
  const float room = std::max(least, std::min((_area.Width() - total) / gaps, least * 3.0f));
  const float share = std::min(1.0f, (_area.Width() - room * gaps) / total);
  const float wordHeight = _ui.Measure(L"0", word, _area.Width()).height;
  const float figureHeight = _ui.Measure(L"0", figure, _area.Width()).height;
  const float top = _area.Center().y - (wordHeight + figureHeight) * 0.5f;
  std::vector<Rect> places;
  float x = _area.left;
  for (const Cell& cell : cells)
  {
    const float right = x + cell.width * share;
    if (!places.empty())
    {
      _ui.Draw().FillRect({x - room * 0.5f, top, x - room * 0.5f + 1.0f, top + wordHeight + figureHeight},
                          theme.mutedText.WithAlpha(NeuronClient::HAIRLINE_ALPHA));
    }
    _ui.LabelLine({x, top, right, top + wordHeight}, cell.word, word, theme.mutedText);
    _ui.LabelLine({x, top + wordHeight, right, top + wordHeight + figureHeight}, cell.figure, figure, theme.text);
    places.push_back({x - room * 0.5f, _area.top, right + room * 0.5f, _area.bottom});
    x = right + room;
  }
  if (founding)
  {
    return;
  }
  // The sites and the staff open the board, which shows what holds them, and the power opens the ground (C-61).
  m_layout.budgets = Rect{places[1].left, _area.top, places[2].right, _area.bottom};
  if (_ui.Area(NeuronClient::MakeId("base-board"), *m_layout.budgets))
  {
    OpenBoard();
  }
  if (places.size() > 3)
  {
    m_layout.power = places[3];
    if (_ui.Area(NeuronClient::MakeId("base-ground"), places[3]))
    {
      OpenGround();
    }
  }
}

bool BaseScreen::ShowStandingLine(NeuronClient::Ui& _ui, const Rect& _row, std::wstring_view _answer)
{
  const NeuronClient::Theme& theme = _ui.Colors();
  TextStyle regular = OneLine(_ui);
  TextStyle right = regular;
  right.align = NeuronClient::TextAlign::Trailing;
  _ui.LabelLine(_row, L"Standing orders", regular, theme.mutedText);
  // A setting, not a link: its value in the text's colour, with the chevron that opens it (D313).
  _ui.LabelLine(_row, std::wstring(_answer) + L" ›", right, theme.text);
  return _ui.Area(NeuronClient::MakeId("base-standing-orders"), _row);
}

float BaseScreen::QueuePanelHeight(const NeuronClient::Ui& _ui, const BaseSnapshot& _base, bool _landscape) const
{
  const float padding = _ui.Pixels(PANEL_PADDING_MILLIMETERS) * (_landscape ? 1.0f : 0.5f);
  const float target = _ui.TargetPixels();
  // Each section: its heading, its rows and its action, or its line saying it is full (D313).
  // On a phone a section's job is in its heading's line, so a busy base leaves the station the room an idle one does (D465).
  const std::size_t rows = _landscape ? QueueRows(_base, true).size() : 0;
  const float sections = ResearchSectionShown(_base) ? 2.0f : 1.0f;
  // A section's heading and its action share a line (D459, D465). A governed colony's plan takes a line of its own.
  const float lines = sections + (_base.plan.has_value() ? 1.0f : 0.0f);
  return padding * 1.5f + lines * (target + padding * 0.5f) + static_cast<float>(rows) * (target * 1.25f + padding * 0.5f);
}

void BaseScreen::ShowQueuePanel(NeuronClient::Ui& _ui, const Rect& _area, const BaseSnapshot& _base)
{
  const NeuronClient::Theme& theme = _ui.Colors();
  const bool compact = !m_layout.landscape;
  const float padding = _ui.Pixels(PANEL_PADDING_MILLIMETERS) * (compact ? 0.5f : 1.0f);
  const float spacing = _ui.SpacingPixels();
  const float target = _ui.TargetPixels();
  NeuronClient::DrawList& draw = _ui.Draw();
  _ui.Plate(_area, m_markQueue);
  const Rect inner = _area.Inflated(-padding);
  const float line = _ui.Measure(L"0", _ui.Body(), inner.Width()).height;
  TextStyle title = BoldBody(_ui);
  title.emPixels *= compact ? 0.9f : 1.0f;
  title.trackingEms = compact ? 0.0f : NeuronClient::HEADING_TRACKING_EMS;
  TextStyle small = OneLine(_ui);
  small.emPixels *= 0.8f;
  TextStyle smallRight = small;
  smallRight.align = NeuronClient::TextAlign::Trailing;
  // On a phone the action is its plus alone, a full target (D465).
  const float chip = compact ? target : QueueChipWidth(_ui);
  const TextStyle bold = BoldBody(_ui);
  TextStyle boldRight = bold;
  boldRight.align = NeuronClient::TextAlign::Trailing;

  // Two sections, Construction and the Lab's Research, each with its slots used of all it has, its rows and its own
  // action; a section whose slots are full says so in its action's place (D313). Off the phone the action stands on the
  // heading's own line, over the rows, so that an empty section is one line (D459). The rows listed: on a phone the first
  // of each, and the heading says how many more (D205). Where the name and the count do not both fit, "SLOTS" goes,
  // then the name shortens, and the count of the rest stays.
  float y = inner.top;
  const std::vector<QueueRow> queueRows = QueueRows(_base, m_layout.landscape);
  const auto section = [&](bool _research, std::wstring _name, std::wstring_view _shortName, std::size_t _used, std::int32_t _slots)
  {
    const auto listed = static_cast<std::size_t>(
      std::ranges::count_if(queueRows, [_research](const QueueRow& _row) { return _row.research == _research && !_row.sent; }));
    // On a phone the count alone says how many wait behind the one its line shows (D465).
    const std::wstring more = compact ? std::wstring() : HiddenJobsText(_used - std::min(_used, listed));
    // The name, its count beside it, and at the line's end the room its action takes.
    const std::wstring held = std::format(L"{} / {}", _used, _slots) + more;
    const float room = inner.Width() - chip - spacing;
    const auto wide = [&](const std::wstring& _word)
    { return _ui.Measure(_word, title, 1.0e6f).width + spacing + _ui.Measure(held, small, 1.0e6f).width; };
    if (wide(_name) > room)
    {
      _name = _shortName;
    }
    const float nameWidth = std::min(_ui.Measure(_name, title, 1.0e6f).width + 1.0f, room);
    // On a phone the job under way, or the one that finishes first, stands under the name in the same line's height.
    const auto job = compact ? std::ranges::find(queueRows, _research, &QueueRow::research) : queueRows.end();
    const float headingFoot = job != queueRows.end() ? y + target * 0.5f : y + target;
    _ui.LabelLine(CenteredLine({inner.left, y, inner.left + nameWidth, headingFoot}, line), _name, title, theme.text);
    _ui.LabelLine(
      CenteredLine({inner.left + nameWidth + spacing, y, inner.left + room, headingFoot}, small.emPixels * line / title.emPixels), held,
      small, theme.mutedText);
    if (job != queueRows.end())
    {
      const QueueRow& first = *job;
      const Rect row = {inner.left, y, inner.left + room, y + target};
      std::wstring state = first.sent                   ? first.state
                           : first.finishes > _base.now ? DurationText(first.finishes - _base.now)
                                                        : TimeLeftText(std::nullopt, first.finishes - _base.now);
      // Where the hours and the minutes do not fit beside the name, the hours alone.
      const float left = room - _ui.Measure(first.title, small, 1.0e6f).width - spacing;
      if (!first.sent && first.finishes - _base.now >= CommonLogic::SimDuration::Hours(1) &&
          _ui.Measure(state, smallRight, 1.0e6f).width > left)
      {
        state = std::format(L"{} h", static_cast<std::int64_t>(std::ceil((first.finishes - _base.now).InSeconds() / 3600.0)));
      }
      const Rect under = {row.left, headingFoot, row.right, row.bottom - spacing * 0.3f};
      const NamedLine named = LayOutNamed(_ui, under, first.title, small, state, smallRight, false);
      _ui.LabelLine(named.name, first.title, small, theme.text);
      if (named.status.Width() > 0.0f)
      {
        _ui.LabelLine(named.status, state, smallRight, first.sent ? theme.motion : theme.mutedText);
      }
      if (first.underWay)
      {
        draw.FillRect({row.left, row.bottom - 2.0f, row.right, row.bottom}, theme.mutedText.WithAlpha(0.3f));
        draw.FillRect({row.left, row.bottom - 2.0f, row.left + row.Width() * first.progress, row.bottom}, theme.accent);
      }
      if (_ui.Area(JobId(first), row) && first.site.has_value())
      {
        Jump({RailJump::Kind::Site, *first.site});
      }
    }
    y += target + padding * 0.5f;
  };
  const auto listJobs = [&](bool _research)
  {
    if (compact)
    {
      return;
    }
    // Each job: its sign, its name and level, its state, the time left, and how far along it is. A tap opens its site's
    // sheet, which has Cancel (D180); a research row opens the Lab's sheet on its research, which has Cancel (ADR-031).
    // A running timer is in the text's colour and its bar in the accent: amber is for what needs the player (D313).
    for (std::size_t index = 0; index < queueRows.size(); ++index)
    {
      const QueueRow& entry = queueRows[index];
      if (entry.research != _research)
      {
        continue;
      }
      const Rect row = {inner.left, y, inner.right, y + target * 1.25f};
      const bool building = entry.underWay;
      draw.FillRect(row, building ? theme.accent.WithAlpha(0.08f) : theme.background.WithAlpha(0.4f));
      draw.StrokeRect(row, building ? theme.accent.WithAlpha(0.5f) : theme.mutedText.WithAlpha(0.25f), 1.0f);
      draw.FillRect({row.left, row.top, row.left + 2.0f, row.bottom}, building     ? theme.accent
                                                                      : entry.sent ? theme.motion
                                                                                   : theme.mutedText);
      const float icon = row.Height() * 0.62f;
      const Rect box = {row.left + spacing, row.Center().y - icon * 0.5f, row.left + spacing + icon, row.Center().y + icon * 0.5f};
      draw.StrokeRect(box, theme.mutedText.WithAlpha(0.5f), 1.0f);
      DrawModuleSign(draw, entry.sign, box.Center(), icon * 0.6f, building ? theme.accent : theme.text);
      const float textLeft = box.right + spacing;
      const std::wstring left = TimeLeftText(std::nullopt, entry.finishes - _base.now);
      const std::wstring leftShort = entry.finishes > _base.now ? DurationText(entry.finishes - _base.now) : left;
      const std::wstring ends = L"ends " + ClockText(entry.finishes, _base.now, _base.startSinceMonday);
      const float top = row.top + spacing * 0.4f;
      const Rect first = {textLeft, top, row.right - spacing, top + line};
      const Rect second = {textLeft, top + line, row.right - spacing, top + line * 1.9f};
      // Laid out as the Ships panel's rows are (C-18): the name whole, and beside it the time left on the job under way,
      // its state under them. Where the name and its time do not both fit, as on a phone, the time takes the state's
      // line. A waiting job's end stands beside its state, or after it on the one line where both do not fit.
      if (building)
      {
        const NamedLine beside = LayOutNamed(_ui, first, entry.title, bold, leftShort, boldRight, false);
        _ui.LabelLine(beside.name, entry.title, bold, theme.text);
        if (_ui.Measure(leftShort, boldRight, inner.Width() * 4.0f).width <= beside.status.Width())
        {
          _ui.LabelLine(beside.status, leftShort, boldRight, theme.text);
          _ui.LabelLine(second, entry.state, small, theme.mutedText);
        }
        else
        {
          _ui.LabelLine(second, left, small, theme.text);
        }
      }
      else if (entry.sent)
      {
        _ui.LabelLine(first, entry.title, bold, theme.text);
        _ui.LabelLine(second, entry.state, small, theme.motion);
      }
      else
      {
        _ui.LabelLine(first, entry.title, bold, theme.text);
        const NamedLine named = LayOutNamed(_ui, second, entry.state, small, ends, smallRight, false);
        if (_ui.Measure(ends, smallRight, inner.Width() * 4.0f).width <= named.status.Width())
        {
          _ui.LabelLine(named.name, entry.state, small, theme.mutedText);
          _ui.LabelLine(named.status, ends, smallRight, theme.mutedText);
        }
        else
        {
          _ui.LabelLine(second, entry.state + L" · " + ends, small, theme.mutedText);
        }
      }
      if (building)
      {
        const float barTop = row.bottom - spacing * 0.6f;
        draw.FillRect({textLeft, barTop, row.right - spacing, barTop + 2.0f}, theme.mutedText.WithAlpha(0.3f));
        draw.FillRect({textLeft, barTop, textLeft + (row.right - spacing - textLeft) * entry.progress, barTop + 2.0f}, theme.accent);
      }
      if (_ui.Area(JobId(entry), row) && entry.site.has_value())
      {
        Jump({RailJump::Kind::Site, *entry.site});
      }
      y = row.bottom + padding * 0.5f;
    }
  };
  // An action drawn dashed, with its plus (D180), and on a heading's line a small plate of its own (D459); true when it
  // is tapped.
  const auto action = [&](const Rect& _button, const char* _id)
  {
    const float corner = _ui.Pixels(NeuronClient::CORNER_MILLIMETERS);
    const Rect plate = {_button.left, _button.top + target * 0.12f, _button.right, _button.bottom - target * 0.12f};
    draw.FillRect(plate, theme.accent.WithAlpha(0.12f), corner);
    _ui.PressFill(NeuronClient::MakeId(_id), plate);
    draw.StrokeRect(plate, theme.accent.WithAlpha(0.5f), 1.0f, corner);
    if (compact)
    {
      DrawPlus(draw, plate.Center(), line * 0.5f, 2.0f, theme.accent);
      return _ui.Area(NeuronClient::MakeId(_id), _button);
    }
    DrawPlus(draw, {plate.left + spacing * 0.8f + line * 0.3f, plate.Center().y}, line * 0.5f, 2.0f, theme.accent);
    _ui.LabelLine(CenteredLine({plate.left + spacing * 1.4f + line * 0.6f, plate.top, plate.right, plate.bottom}, line), L"Queue", bold,
                  theme.text);
    return _ui.Area(NeuronClient::MakeId(_id), _button);
  };
  // In an action's place, while its slots are full: a muted line, which does nothing.
  const auto full = [&](const Rect& _button)
  {
    TextStyle trailing = OneLine(_ui);
    trailing.align = NeuronClient::TextAlign::Trailing;
    _ui.LabelLine(CenteredLine(_button, line), L"Full", trailing, theme.mutedText);
  };

  section(false, L"CONSTRUCTION", L"BUILD", _base.queue.size(), _base.queueSlots);
  // A section's action stands at the end of its heading's line.
  const auto place = [&](float _headingTop) { return Rect{inner.right - chip, _headingTop, inner.right, _headingTop + target}; };
  Rect button = place(inner.top);
  if (_base.plan.has_value())
  {
    button = {inner.left, y, inner.right, y + target};
    y = button.bottom + padding * 0.5f;
  }
  listJobs(false);
  bool picker = false;
  if (_base.plan.has_value())
  {
    // A governed colony's builds are its governor's (D101): in place of "+ Queue construction", its plan
    // in a line, as confirmed or, while a change is on its way, as sent, and a tap opens it (SB.9).
    const ColonyPlan& plan = *_base.plan;
    const CommonLogic::GovernorPlan& shown = plan.sent.value_or(plan.inForce);
    const std::wstring dial = shown.dial == CommonLogic::Dial::Arm ? L"Plan: Arm" : L"Plan: Grow";
    const std::wstring project = std::format(L" · {} {}", ModuleLabel(shown.project), shown.projectLevel);
    const std::wstring sent = plan.sent.has_value() ? L" · sent" : L"";
    // As much of it as the button has room for: a phone's narrow panel drops the days first.
    std::wstring label = std::format(L"{}{} · keep {} d{}", dial, project, shown.keepDays, sent);
    for (const std::wstring& shorter : {std::format(L"{}{}{}", dial, project, sent), std::format(L"{}{}", dial, sent)})
    {
      if (_ui.Measure(label, _ui.Body(), button.Width() - spacing).height <= button.Height())
      {
        break;
      }
      label = shorter;
    }
    m_layout.plan = button;
    if (_ui.Button(NeuronClient::MakeId("base-plan"), button, label, NeuronClient::Emphasis::Secondary))
    {
      m_selected.reset();
      m_sheet.Close();
      m_answer.Close();
      m_offer.Close();
      m_request.Close();
      m_send.Close();
      m_supply.Close();
      m_guards.Close();
      m_board.Close();
      m_ground.Close();
      m_plan.Open(plan);
    }
  }
  else if (std::cmp_greater_equal(_base.queue.size(), _base.queueSlots))
  {
    full(button);
  }
  else
  {
    m_layout.queueConstruction = button;
    picker = true;
    if (action(button, "base-queue-construction"))
    {
      QueueConstruction(_ui, _base);
    }
  }

  // The Lab's research, while there is a Lab: its action opens the Lab's sheet, where research is ordered (ADR-031).
  if (ResearchSectionShown(_base))
  {
    const float headingTop = y;
    section(true, L"RESEARCH", L"RESEARCH", _base.research.size(), CommonLogic::RESEARCH_QUEUE_SLOTS);
    listJobs(true);
    const Rect researchButton = place(headingTop);
    if (std::cmp_greater_equal(_base.research.size(), CommonLogic::RESEARCH_QUEUE_SLOTS))
    {
      full(researchButton);
    }
    else if (const std::optional<std::uint32_t> lab = LabSite(_base); lab.has_value())
    {
      m_layout.queueResearch = researchButton;
      if (action(researchButton, "base-queue-research"))
      {
        Jump({RailJump::Kind::Site, *lab});
      }
    }
  }
  if (!picker)
  {
    return;
  }
  // The picker of upgrades, when no site is free.
  const float rowStep = target + spacing * 0.5f;
  std::vector<std::uint32_t> built;
  for (std::uint32_t site = 0; site < _base.sites.size(); ++site)
  {
    if (_base.sites[site].kind.has_value())
    {
      built.push_back(site);
    }
  }
  const float width = std::max(button.Width(), _ui.Pixels(50.0));
  _ui.Popover(UPGRADE_PICKER, button, {width, rowStep * static_cast<float>(std::max<std::size_t>(built.size(), 1))},
              [&](NeuronClient::Ui& _inner, const Rect& _content)
              {
                for (std::size_t index = 0; index < built.size(); ++index)
                {
                  const BaseSite& held = _base.sites[built[index]];
                  const float top = _content.top + rowStep * static_cast<float>(index);
                  const ModuleKind kind = held.kind.value_or(ModuleKind::Command);
                  if (_inner.Button(NeuronClient::MakeId("base-upgrade-option", index), {_content.left, top, _content.right, top + target},
                                    std::format(L"{} → {}", ModuleLevelName(kind, held.level), held.level + 1),
                                    NeuronClient::Emphasis::Quiet))
                  {
                    m_selected = built[index];
                    m_sheet.Open(built[index]);
                    _inner.ClosePopover();
                  }
                }
              });
}

void BaseScreen::QueueConstruction(NeuronClient::Ui& _ui, const BaseSnapshot& _base)
{
  for (std::uint32_t site = 0; site < _base.sites.size(); ++site)
  {
    if (!_base.sites[site].kind.has_value() && _base.QueuedOn(site) == nullptr)
    {
      m_selected = site;
      m_sheet.Open(site);
      m_markQueue = false;
      m_markPlace.reset();
      return;
    }
  }
  _ui.OpenPopover(UPGRADE_PICKER);
}

float BaseScreen::ShipsPanelHeight(const NeuronClient::Ui& _ui, const BaseSnapshot& _base, bool _landscape) const
{
  const float padding = _ui.Pixels(PANEL_PADDING_MILLIMETERS) * (_landscape ? 1.0f : 0.5f);
  const float line = _ui.Measure(L"0", _ui.Body(), 1000.0f).height;
  // With no ship it is its heading alone, a count of none (D180).
  const std::size_t rows =
    std::min<std::size_t>(_base.ships.size(), _landscape ? 2 : 1) + (SupplyRow(_base) ? 1 : 0) + (GuardsRow(_base) ? 1 : 0);
  return padding * 2.0f + line * 1.4f + static_cast<float>(rows) * (_ui.TargetPixels() + padding * 0.25f);
}

void BaseScreen::ShowShipsPanel(NeuronClient::Ui& _ui, const Rect& _area, const BaseSnapshot& _base)
{
  const NeuronClient::Theme& theme = _ui.Colors();
  const float padding = _ui.Pixels(PANEL_PADDING_MILLIMETERS) * (m_layout.landscape ? 1.0f : 0.5f);
  const float spacing = _ui.SpacingPixels();
  const float target = _ui.TargetPixels();
  NeuronClient::DrawList& draw = _ui.Draw();
  _ui.Plate(_area, m_send.Request().has_value() || m_dockOpen);
  const Rect inner = _area.Inflated(-padding);
  const float line = _ui.Measure(L"0", _ui.Body(), inner.Width()).height;
  TextStyle title = BoldBody(_ui);
  title.trackingEms = m_layout.landscape ? NeuronClient::HEADING_TRACKING_EMS : 0.0f;
  TextStyle small = OneLine(_ui);
  small.emPixels *= 0.8f;
  TextStyle smallRight = small;
  smallRight.align = NeuronClient::TextAlign::Trailing;
  const std::size_t docked = static_cast<std::size_t>(std::ranges::count(_base.ships, CommonLogic::ShipStatus::Docked, &BaseShip::status));
  // The heading: its title whole, and its count beside it, cut short where it does not fit (C-18).
  const Rect heading = {inner.left, inner.top, inner.right, inner.top + line * 1.4f};
  // On a phone the count stands whole without its word (D313).
  const std::wstring count = _base.ships.empty()  ? std::wstring(L"NONE")
                             : m_layout.landscape ? std::format(L"{} / {} DOCKED", docked, _base.ships.size())
                                                  : std::format(L"{} / {}", docked, _base.ships.size());
  const NamedLine headingLine = LayOutNamed(_ui, heading, L"SHIPS", title, count, smallRight, false);
  _ui.LabelLine(headingLine.name, L"SHIPS", title, theme.text);
  if (headingLine.status.Width() > 0.0f)
  {
    _ui.LabelLine(headingLine.status, count, smallRight, theme.mutedText);
  }
  // The heading opens the panel, and the camera goes to the Dock (C-18); again, and it comes back.
  m_layout.shipsHeading = heading;
  if (_ui.Area(NeuronClient::MakeId("base-ships-heading"), heading))
  {
    m_dockOpen = !m_dockOpen;
  }
  float y = inner.top + line * 1.4f;
  const std::size_t rows = std::min<std::size_t>(_base.ships.size(), m_layout.landscape ? 2 : 1);
  for (std::size_t index = 0; index < rows; ++index)
  {
    const BaseShip& ship = _base.ships[index];
    const Rect row = {inner.left, y, inner.right, y + target};
    m_layout.shipRows.push_back(row);
    const bool sendable = ship.status == CommonLogic::ShipStatus::Docked;
    draw.StrokeRect(row, theme.mutedText.WithAlpha(0.25f), 1.0f);
    const std::wstring where = ship.status == CommonLogic::ShipStatus::Docked       ? L"Docked at " + ship.place + L" · tap to send"
                               : ship.status == CommonLogic::ShipStatus::Flying     ? L"To " + ship.toPlace
                               : ship.status == CommonLogic::ShipStatus::Inspecting ? L"Inspecting at " + ship.place
                               : ship.status == CommonLogic::ShipStatus::Watching   ? L"Watching " + ship.place
                                                                                    : L"Founding on " + ship.place;
    // The ship's name whole, and where it is beside it; under it where it does not fit, and cut
    // short where neither does (C-18).
    const std::wstring name = ShipLabel(ship.kind);
    const Rect inside = {row.left + spacing, row.top, row.right - spacing, row.bottom};
    // A name wider than the row, as on a phone's narrow column, is set a little smaller to stay whole, to SHIP_NAME_LEAST
    // of its size; only past that is it cut.
    TextStyle nameStyle = BoldBody(_ui);
    const float nameWidth = _ui.Measure(name, nameStyle, 1.0e7f).width;
    if (nameWidth > inside.Width() && nameWidth > 0.0f)
    {
      nameStyle.emPixels *= std::max(SHIP_NAME_LEAST, std::floor(inside.Width() / nameWidth * 100.0f) / 100.0f);
    }
    const NamedLine named = LayOutNamed(_ui, inside, name, nameStyle, where, smallRight, true);
    _ui.LabelLine(named.name, name, nameStyle, sendable ? theme.text : theme.mutedText);
    if (named.status.Width() > 0.0f)
    {
      _ui.LabelLine(named.status, where, named.below ? small : smallRight, theme.mutedText);
    }
    if (m_send.Request().has_value() && m_send.Request()->ship == ship.ship)
    {
      _ui.Draw().StrokeRect(row, theme.accent, 1.0f);
      _ui.Selection(NeuronClient::MakeId("selected-ship", ship.ship), row);
    }
    if (sendable && _ui.Area(NeuronClient::MakeId("base-ship-row", ship.ship), row))
    {
      OpenSend({ship.ship, std::nullopt});
    }
    y = row.bottom + padding * 0.25f;
  }
  // Home's supply rule, under its ships: its freighters carry what the rule sends (SB.4, ADR-057).
  if (SupplyRow(_base) && _base.supply.has_value())
  {
    const SupplyRuleKnown& supply = *_base.supply;
    // A rule sent to lift it shows none (D260).
    std::optional<CommonLogic::GovernorPlan> shown = supply.sent.has_value() ? supply.sent : supply.inForce;
    if (shown.has_value() && shown->keepDays == CommonLogic::SUPPLY_RULE_LIFTED_DAYS)
    {
      shown.reset();
    }
    const Rect button = {inner.left, y, inner.right, y + target};
    m_layout.supplyRule = button;
    const std::wstring sent = supply.sent.has_value() ? L" · sent" : L"";
    const std::wstring label =
      FittingLabel(_ui, button.Width() - spacing * 2.0f,
                   {shown.has_value() ? std::format(L"Supply rule: keep {} d{}", shown->keepDays, sent) : L"Supply rule: none" + sent,
                    supply.sent.has_value() ? std::wstring(L"Supply: sent")
                    : shown.has_value()     ? std::format(L"Supply: {} d", shown->keepDays)
                                            : std::wstring(L"Supply: none")});
    if (_ui.Button(NeuronClient::MakeId("base-supply-rule"), button, label, NeuronClient::Emphasis::Secondary))
    {
      m_selected.reset();
      m_sheet.Close();
      m_answer.Close();
      m_offer.Close();
      m_request.Close();
      m_send.Close();
      m_plan.Close();
      m_board.Close();
      m_ground.Close();
      m_guards.Close();
      m_supply.Open(supply);
    }
    y = button.bottom + padding * 0.25f;
  }
  // What its guard ships do by themselves, under that (D433, ADR-100).
  if (GuardsRow(_base) && _base.guards.has_value())
  {
    const GuardOrdersKnown& guards = *_base.guards;
    const CommonLogic::GuardOrders& shown = guards.Chosen();
    const Rect button = {inner.left, y, inner.right, y + target};
    m_layout.guardOrders = button;
    const std::wstring_view given = shown.Relieves()    ? (shown.escorts > 0 ? L"relief, escort" : L"relief")
                                    : shown.escorts > 0 ? L"escort"
                                                        : L"no orders";
    const std::wstring label = FittingLabel(_ui, button.Width() - spacing * 2.0f,
                                            {std::format(L"Guards: {}{}", given, guards.sent.has_value() ? L" · sent" : L""),
                                             guards.sent.has_value()                 ? std::wstring(L"Guards: sent")
                                             : shown.Relieves() && shown.escorts > 0 ? std::wstring(L"Guards: both")
                                             : shown.Relieves() || shown.escorts > 0 ? std::format(L"Guards: {}", given)
                                                                                     : std::wstring(L"Guards: none")});
    if (_ui.Button(NeuronClient::MakeId("base-guard-orders"), button, label, NeuronClient::Emphasis::Secondary))
    {
      m_selected.reset();
      m_sheet.Close();
      m_answer.Close();
      m_offer.Close();
      m_request.Close();
      m_send.Close();
      m_plan.Close();
      m_supply.Close();
      m_board.Close();
      m_ground.Close();
      m_guards.Open(guards);
    }
  }
}

void BaseScreen::OpenBoard() noexcept
{
  m_selected.reset();
  m_sheet.Close();
  m_answer.Close();
  m_offer.Close();
  m_request.Close();
  m_send.Close();
  m_plan.Close();
  m_supply.Close();
  m_guards.Close();
  m_ground.Close();
  m_board.Open();
}

void BaseScreen::OpenGround() noexcept
{
  m_selected.reset();
  m_sheet.Close();
  m_answer.Close();
  m_offer.Close();
  m_request.Close();
  m_send.Close();
  m_plan.Close();
  m_supply.Close();
  m_guards.Close();
  m_board.Close();
  m_ground.Open();
}

bool BaseScreen::OpenGroundAt(std::uint32_t _site, const BaseOrders& _orders)
{
  const GroundView below = _orders.Ground();
  const auto field = std::ranges::find_if(below.fields, [_site](const GroundField& _field)
                                          { return _field.works.has_value() && _field.works->site == static_cast<std::int32_t>(_site); });
  if (field == below.fields.end())
  {
    return false;
  }
  OpenGround();
  m_ground.Select(field->index);
  return true;
}

bool BaseScreen::SupplyRow(const BaseSnapshot& _base) noexcept
{
  return _base.home && _base.supply.has_value();
}

bool BaseScreen::GuardsRow(const BaseSnapshot& _base) noexcept
{
  return _base.home && _base.guards.has_value();
}

} // namespace GameApp
