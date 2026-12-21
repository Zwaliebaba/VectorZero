#pragma once

#include "Camera.h"
#include "Color.h"
#include "Flight.h"
#include "Geometry.h"
#include "Ids.h"
#include "PlaceView.h"
#include "SimTime.h"
#include "StarSystem.h"
#include "Track.h"
#include "Trip.h"
#include "Ui.h"
#include "Vec2.h"

#include <cstddef>
#include <cstdint>
#include <optional>
#include <span>
#include <string>
#include <string_view>
#include <vector>

namespace NeuronClient
{
class DrawList;
}

namespace GameApp
{

// What the map draws and how a finger picks it (MvpPlan 3.5, S5.1), worked out without a window so
// that tests can hold it: where the seat's own ships are believed to be, how each of the four
// states of a track looks, and which marks a touch could mean.

/// What a mark on the map stands for.
enum class MapMarkKind : std::uint8_t
{
  Seat,
  Body,
  OwnForce,
  Track,
  Primary, // a group's primary, as Hollin, by its group's index: the 3D system view selects it (Game/System-Map.md 2.19, M15)
  Star,    // the star: the 3D system view selects it too
  Fleet    // one of the seat's ships that flies as no force, by its ship id, from its base's report (SB.8)
};

/// One mark: what it stands for, which one of those it is (a body's index, a force's or a contact's
/// id), and where it is drawn.
struct MapMark
{
  MapMarkKind kind = MapMarkKind::Body;
  std::uint32_t index = 0;
  NeuronClient::Point center;

  [[nodiscard]] friend constexpr bool operator==(const MapMark&, const MapMark&) noexcept = default;
};

/// The marks a touch at _point could mean: those whose target, a square _targetPixels on a side
/// about the mark, holds the point (MvpPlan 3.9's 9 mm). They are given as indexes into _marks,
/// nearest first, and of two at the same distance the one drawn later, which is on top. One is
/// that mark; two or more open the chooser.
[[nodiscard]] std::vector<std::size_t> MarksUnder(std::span<const MapMark> _marks, NeuronClient::Point _point, float _targetPixels);

/// The shape a mark is drawn in. Each state of a track has its own shape and its own word, so that
/// colour never carries the state alone (MvpPlan 3.10).
enum class MarkShape : std::uint8_t
{
  Disc,   // a body; a held track
  Ring,   // a track on rails, at the head of its corridor
  Dotted, // a bounded track: a ring with a dot, at the centre of its circle
  Cross,  // a lost track, where it was last seen
  Square, // one of the player's own forces
  Hollow, // one of the player's own forces, presumed: an order should have landed and is unheard of
  Seat    // the seat: a square with a dot
};

/// Whether the seat's _view names _contact as a trader's ship (D140, ADR-037): the trader's call told
/// the seat that the contact is of the trader empire. The map draws it as a trader, not a raider.
[[nodiscard]] bool IsTrader(const CommonLogic::PlaceView& _view, CommonLogic::ForceId _contact) noexcept;

/// How a track in one of its four states is drawn (MvpPlan 3.5's table).
struct TrackLook
{
  MarkShape shape = MarkShape::Disc;
  bool course = false;   // held: its course, and once it has turned round, its way to where it stops
  bool corridor = false; // on rails: its line, inside the corridor its age has widened
  bool bound = false;    // bounded: the circle it may be anywhere in
  std::wstring_view word;
};

[[nodiscard]] TrackLook LookOf(CommonLogic::TrackState _state) noexcept;

/// The colours of the marks, on the flat map and the 3D system view alike, all theme tokens (AC-20):
/// a contact in the theme's red, what threatens; one of the seat's own ships in its accent, what can
/// be ordered; and the trader's ship in its steel, neither yours nor an enemy's (D140).
inline constexpr NeuronClient::Color MARK_CONTACT_COLOR = NeuronClient::DEFAULT_THEME.warning;
inline constexpr NeuronClient::Color MARK_SHIP_COLOR = NeuronClient::DEFAULT_THEME.accent;
inline constexpr NeuronClient::Color MARK_TRADER_COLOR = NeuronClient::DEFAULT_THEME.standing;

/// Draws a mark of _shape, _radius about _center.
void DrawMarkShape(NeuronClient::DrawList& _draw, MarkShape _shape, NeuronClient::Point _center, float _radius, NeuronClient::Color _color);

/// The drive's plume, theme tokens as every overlay colour is (AC-20): white-hot at the nozzle in
/// `focus`, and the glow beyond it in `motion`, what is under way (D412).
inline constexpr NeuronClient::Color ENGINE_CORE_COLOR = NeuronClient::DEFAULT_THEME.focus;
inline constexpr NeuronClient::Color ENGINE_GLOW_COLOR = NeuronClient::DEFAULT_THEME.motion;

/// How one of the player's ships is drawn on the map (D412).
struct ShipGlyph
{
  NeuronClient::Point nose = {0.0f, -1.0f}; // the way its nose points, in the window: a unit vector
  bool burning = false;                     // its drive is lit: a plume from the stern
  bool hollow = false;                      // its outline alone: presumed, or not heard since (D93)
};

/// Draws one of the player's ships as a hull about _center, _radius from its middle to its stern: a
/// soft halo, then its plume while it burns, then the hull, its nose along _glyph.nose (D412).
void DrawShipGlyph(NeuronClient::DrawList& _draw, NeuronClient::Point _center, float _radius, NeuronClient::Color _color,
                   const ShipGlyph& _glyph);

/// What is written beside a track's mark: its state's word and how old it is. "Held · seen 4 min
/// ago", "Held · stops Tue 14:05", "On rails · dark 3 h 12 min", "Bounded · dark 5 h 0 min",
/// "Lost since Tue 02:00".
[[nodiscard]] std::wstring TrackCaption(const CommonLogic::TrackAssessment& _assessment, CommonLogic::SimTime _now,
                                        CommonLogic::SimDuration _startSinceMonday);

/// Whether the seat must presume where a force commanded from _command is: an order to it should
/// have landed by _now, and the seat has heard neither its acknowledgement nor its result (MvpPlan
/// 3.5). An order that lapsed has been heard of.
[[nodiscard]] bool IsPresumed(CommonLogic::PlaceId _command, std::span<const CommonLogic::OrderRecord> _orders, CommonLogic::SimTime _now);

/// Where the seat believes one of its own forces is.
struct OwnForcePlace
{
  CommonLogic::Vec2 positionMeters;
  std::optional<CommonLogic::Flight> flight; // the plan it was last heard to fly, until it arrives
  std::optional<CommonLogic::Trip> trip;     // away shadowing or scouting, on the course heard of, until it lands (D415)
  CommonLogic::BodyId dockedAt;              // without a flight: where it is; with one, where it left from
  bool presumed = false;
};

/// One of the seat's own forces at _now: at its last reported place, carried along the plan the
/// seat last heard of (MvpPlan 3.5). With a _command, it is presumed while an order to that command
/// is unheard of. A flight that is over is not carried: the force is at its end. A trip it was heard
/// to leave on carries it until the trip lands, and then it is home (D415).
[[nodiscard]] OwnForcePlace PlaceOwnForce(const CommonLogic::ForceReading& _reading, std::optional<CommonLogic::PlaceId> _command,
                                          std::span<const CommonLogic::OrderRecord> _orders, const CommonLogic::StarSystem& _system,
                                          CommonLogic::SimTime _now);

/// Where the seat believes one of its ships that does not fly as a force is: a survey ship, a settler
/// or a freighter on its convoy (SB.8, D251), or one its base reports docked away from it (D411).
struct FleetShipPlace
{
  CommonLogic::Vec2 positionMeters;
  std::optional<CommonLogic::Flight> flight; // the flight its base last reported, until it should have landed
  CommonLogic::BodyId bound;                 // where that flight lands, or where it is docked
  bool docked = false;                       // the report has it docked at `bound`, away from its base (D411)
  // Its flight should be over and the report is from before it landed: where it is now, the report
  // did not cover, and it is drawn as an outline, "not heard since" (D93).
  bool unheard = false;
};

/// One ship of a base's report at _now, carried along its flight planned again from where and when
/// it left, as a force's is (MvpPlan 3.5). Once the flight should be over it is at its end, and before
/// it leaves, where it waits. A ship the report has docked away from its base's body, _home, is at the
/// body it is docked at (D411). Nothing for a ship docked at _home or founding, a guard ship, which is
/// drawn as the force it flies as, or a flying ship whose report has no departure.
[[nodiscard]] std::optional<FleetShipPlace> PlaceFleetShip(const CommonLogic::ShipReport& _ship, CommonLogic::BodyId _home,
                                                           CommonLogic::SimTime _reportAsOf, const CommonLogic::StarSystem& _system,
                                                           CommonLogic::SimTime _now);

/// How far a governed colony has faded at _now, from none of a far place's fade to all of it (D250):
/// none while its report is on time, that is while a summary sent a day after its newest report
/// (SUMMARY_INTERVAL_HOURS) and the _light from it could not yet have arrived; all of it a further
/// day later. With no report at all, all of it.
[[nodiscard]] float ReportLateness(std::optional<CommonLogic::SimTime> _newest, CommonLogic::SimDuration _light,
                                   CommonLogic::SimTime _now) noexcept;

/// The two ends of _flight in Arden's frame at _timeSeconds: as planned between groups, and inside a
/// group about where the group is then, since its geometry moves with the group.
struct FlightEnds
{
  CommonLogic::Vec2 fromMeters;
  CommonLogic::Vec2 toMeters;
};
[[nodiscard]] FlightEnds EndsOf(const CommonLogic::Flight& _flight, const CommonLogic::StarSystem& _system, double _timeSeconds);

/// How long a map whose fastest mark moves at _fastestMetersPerSecond may wait before it is drawn
/// again at _pixelsPerMeter: until that mark has moved REDRAW_STEP_PIXELS, within the bounds of
/// Framing.h.
[[nodiscard]] double MapRedrawSeconds(double _fastestMetersPerSecond, double _pixelsPerMeter) noexcept;

/// How fast the track's contact is believed to move, or its circle or corridor to grow, at _now.
[[nodiscard]] double TrackSpeedMetersPerSecond(const CommonLogic::TrackReport& _report, const CommonLogic::TrackAssessment& _assessment,
                                               CommonLogic::SimTime _now) noexcept;

/// How much of its colour something at _depthMeters beyond the middle of the view keeps, tilted:
/// all of it on the near side, and less with depth, down to MAP_FAR_SIDE_DIM_PERCENT less at
/// _farEdgeDepthMeters and beyond (D59). With no far edge, as when the view looks straight down, all
/// of it.
[[nodiscard]] float FarSideShare(double _depthMeters, double _farEdgeDepthMeters) noexcept;

/// How far beyond the middle of the view the far edge of _camera's view of the plane lies.
[[nodiscard]] double FarEdgeDepth(const NeuronClient::Camera& _camera) noexcept;

/// One stroke of the ecliptic grid: a piece of a grid line, in pixels, and how much of the grid's
/// colour it is drawn with.
struct GridStroke
{
  NeuronClient::Point from;
  NeuronClient::Point to;
  float share = 1.0f;
};

/// The grid on the plane of the system that the tilted map draws (D59): lines a round distance
/// apart, at whole multiples of it so that they hold still as the view moves, across the part of
/// the plane in view, each cut into pieces that fade from the near edge of the view to the far.
struct EclipticGrid
{
  double spacingMeters = 0.0;
  std::wstring label; // what one square is: "1 AU · 8.32 light-minutes"
  std::vector<GridStroke> strokes;
};

/// A grid line is cut into this many pieces, each of one share, for its fade.
inline constexpr int GRID_PIECES = 12;
/// No grid has more lines than this in either direction.
inline constexpr int MOST_GRID_LINES = 48;

/// The grid for _camera: squares of the scale bar's round length for a view half as wide as the
/// part of the plane in view is long, its width or its depth, whichever is longer: an eighth of it
/// or a little less. Empty when the camera looks straight down: Flat is today's map, with its scale
/// bar.
[[nodiscard]] EclipticGrid GridFor(const NeuronClient::Camera& _camera);

} // namespace GameApp
