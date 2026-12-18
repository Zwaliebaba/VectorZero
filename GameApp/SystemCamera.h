#pragma once

#include "Framing.h"
#include "Geometry.h"
#include "PerspectiveCamera.h"
#include "StarSystem.h"
#include "Vec2.h"

#include <cstdint>
#include <optional>

namespace GameApp
{

/// The 3D system view's scale, in metres per millimetre of screen at the focus (D200, Game/System-Map-Look.md
/// 2.18): from close on a moon to the full system with Tessaly's ring and room round it.
inline constexpr double SYSTEM_VIEW_CLOSEST_METERS_PER_MILLIMETER = 1.0e6;
inline constexpr double SYSTEM_VIEW_WIDEST_METERS_PER_MILLIMETER = 3.5e10;
/// What the widest view holds across the view, however narrow: the full system with room round it,
/// 118 AU, as the widest scale holds it across a 508 mm desktop. A view narrower than that, as a
/// phone's, widens further, so that the full system fits it too (ADR-045).
inline constexpr double SYSTEM_VIEW_WIDEST_ACROSS_METERS = SYSTEM_VIEW_WIDEST_METERS_PER_MILLIMETER * 508.0;
/// The widest view holds the known system's farthest orbit × this, across both of the map's
/// dimensions at the least foreshortened tilt, so that it never changes as the player tilts and the
/// system fits every viewport (Game/System-Map.md 2.19, M43).
inline constexpr double SYSTEM_VIEW_WIDEST_REACH_MARGIN = 1.15;
/// Narrower than this the focus moves with the group nearest it, as the flat map's does (ADR-017);
/// wider, the view keeps the group it followed, or the star (D323, M12).
inline constexpr double SYSTEM_VIEW_FOLLOW_BELOW_METERS_PER_MILLIMETER = 1.0e8;
/// A wheel notch away from the player narrows the view by this factor (Game/System-Map.md 2.19, M5).
inline constexpr double SYSTEM_VIEW_WHEEL_NOTCH_FACTOR = 1.5;
/// A discrete input eases the view toward where it asked, by 1 − exp(−dt / this) (M8): 95% of a
/// step in about 240 ms.
inline constexpr double SYSTEM_VIEW_EASE_MILLISECONDS = 80.0;
/// The ease snaps onto its target when it is this near, so that the motion ends (M8).
inline constexpr double SYSTEM_VIEW_SNAP_LOG_SCALE = 1.0e-4;
inline constexpr double SYSTEM_VIEW_SNAP_PIXELS = 0.05;
inline constexpr double SYSTEM_VIEW_SNAP_RADIANS = 1.0e-4;
/// A frame later than this after the last, as after a sleep, lands the ease on its target (M33).
inline constexpr std::int64_t SYSTEM_VIEW_LONGEST_STEP_MILLISECONDS = 2'000;
/// A finger near the horizon holds the plane at most this many camera distances from the focus (M10).
inline constexpr double SYSTEM_VIEW_PIVOT_REACH_DISTANCES = 4.0;
/// A drag of d mm moves the focus by at most this × d × the scale, whatever the tilt (M11).
inline constexpr double SYSTEM_VIEW_PAN_GAIN_MOST = 3.0;
/// The focus stays within the known system's farthest body × this (M11).
inline constexpr double SYSTEM_VIEW_FOCUS_BOUND_MARGIN = 1.15;
/// A drag this far in all frees the focus from the body it follows (M12).
inline constexpr double SYSTEM_VIEW_RELEASE_BODY_MILLIMETERS = 2.0;
/// A glide to a target off the view arcs out until both ends fit with this much round them (M23).
inline constexpr double SYSTEM_VIEW_ARC_MARGIN = 1.3;
/// It runs this long at least and at most, and this much longer for each ln-unit of scale it covers
/// out and back: proposed values (M23).
inline constexpr std::int64_t SYSTEM_VIEW_ARC_LEAST_MILLISECONDS = 450;
inline constexpr std::int64_t SYSTEM_VIEW_ARC_MOST_MILLISECONDS = 1'200;
inline constexpr double SYSTEM_VIEW_ARC_MILLISECONDS_PER_LOG = 75.0;
/// Its first and last this-many milliseconds change the scale by at most this many ln-units a
/// second, so that the fade bands are not crossed within a frame (M23).
inline constexpr std::int64_t SYSTEM_VIEW_ARC_GENTLE_MILLISECONDS = 300;
inline constexpr double SYSTEM_VIEW_ARC_GENTLE_LOG_PER_SECOND = 4.5;

/// What the focus is held relative to (Game/System-Map.md 2.19, M1): the star, a group's centre or a body.
enum class MapAnchorKind : std::uint8_t
{
  Star,
  Group,
  Body
};

struct MapAnchor
{
  MapAnchorKind kind = MapAnchorKind::Star;
  std::uint16_t index = 0; // the group's or the body's

  [[nodiscard]] friend constexpr bool operator==(const MapAnchor&, const MapAnchor&) noexcept = default;
};

/// One pose of the map's camera (M1). The focus is the anchor where it is at the frame's sim time,
/// plus the offset, so a pose kept while the bodies move still looks at the same thing.
struct MapPose
{
  double logScale = 0.0; // ln of the metres per millimetre at the focus
  MapAnchor anchor;
  CommonLogic::Vec2 offsetMeters;
  double turnRadians = 0.0;
  double tiltRadians = NeuronClient::PerspectiveCamera::TILT_DEFAULT_DEGREES * 0.017453292519943295;

  [[nodiscard]] friend bool operator==(const MapPose& _a, const MapPose& _b) noexcept
  {
    return _a.logScale == _b.logScale && _a.anchor == _b.anchor && _a.offsetMeters.x == _b.offsetMeters.x &&
           _a.offsetMeters.y == _b.offsetMeters.y && _a.turnRadians == _b.turnRadians && _a.tiltRadians == _b.tiltRadians;
  }
};

/// The 3D system view's camera (ADR-045, ADR-049): the only thing that writes its pose. It holds
/// the pose shown and the pose asked for. A discrete input, a button, a key or the wheel, moves the
/// target, and the shown pose eases toward it on a monotonic clock (M8). A gesture, a drag, a pinch,
/// a twist or a tilt, moves both at once and is never eased. Everything is worked in double, relative
/// to the anchor, and turned into a position only when a frame is drawn, by
/// NeuronClient::PerspectiveCamera.
class SystemCamera
{
public:
  SystemCamera() noexcept;

  /// The view the next calls work in: its size in pixels and its pixels a millimetre. The widest
  /// scale is held so that the view still holds the full system. A change of size keeps the scale,
  /// the anchor and the offset, so the middle stays on the same point (M13).
  void SetViewport(NeuronClient::Size _viewport, double _pixelsPerMillimeter) noexcept;
  /// The known system's farthest body from the star, in metres, that the widest scale fits (M43).
  /// Until it is set, the widest holds SYSTEM_VIEW_WIDEST_ACROSS_METERS across.
  void SetReach(double _farthestMeters) noexcept;
  [[nodiscard]] double WidestMetersPerMillimeter() const noexcept
  {
    return m_widestMetersPerMillimeter;
  }

  // ── Placed at once: a framing, a glide's frame, a pose restored ──────────────────────────────

  /// Looks at _focus with _metersPerMillimeter at it, the scale held to the view's range, at once.
  void Frame(CommonLogic::Vec2 _focus, double _metersPerMillimeter, const CommonLogic::StarSystem& _system, double _timeSeconds);
  /// Turns and tilts the view at once, the tilt held to the camera's range.
  void SetAngles(double _turnRadians, double _tiltRadians) noexcept;
  /// Puts the view on _pose exactly, shown and asked for (M27).
  void Place(const MapPose& _pose) noexcept;
  /// Ends any ease where the view is: what is asked for becomes what is shown (M29).
  void Hold() noexcept;

  // ── Discrete input, eased (M5, M8) ─────────────────────────────────────────────────────────────

  /// Narrows the view by e^_logDelta, widening it when negative, held to the range with the
  /// overflow discarded (M7). About _pivot, a pixel of the view, the plane under it stays under it;
  /// without one, the middle stays where it is (M10).
  void ZoomBy(double _logDelta, std::optional<NeuronClient::Point> _pivot) noexcept;
  /// A turn of the wheel by _logDelta (D220, D323, M10): about _pivot both ways, the focus of a step
  /// out held inside M11's bound, or about the middle without one. A step out that reaches the widest
  /// scale lands on the full system, centred on the star; at the widest and centred, it is discarded. A
  /// notch against the ease under way moves its target, never past the shown scale the old way (M9).
  void WheelBy(double _logDelta, std::optional<NeuronClient::Point> _pivot, const CommonLogic::StarSystem& _system, double _timeSeconds);
  /// Turns the view about the middle by _radians.
  void TurnBy(double _radians) noexcept;
  /// Tilts the view by _radians, held to the camera's range.
  void TiltBy(double _radians) noexcept;
  /// Moves the plane by _deltaPixels at the middle, as an arrow key does.
  void PanBy(NeuronClient::Point _deltaPixels, const CommonLogic::StarSystem& _system, double _timeSeconds);
  /// Glides to _pose: its anchor, offset, turn and tilt, and its scale.
  void EaseTo(const MapPose& _pose, const CommonLogic::StarSystem& _system, double _timeSeconds);
  /// Glides to _pose along an arc from _milliseconds of the monotonic clock (M23): out until both
  /// ends fit, never past the widest, across, and back in to _pose's scale, in the time the scale it
  /// covers takes. Any input meanwhile stops it where the view is.
  void TravelTo(const MapPose& _pose, std::int64_t _milliseconds, std::int64_t _duration, const CommonLogic::StarSystem& _system,
                double _timeSeconds);
  void ArcTo(const MapPose& _pose, std::int64_t _milliseconds, const CommonLogic::StarSystem& _system, double _timeSeconds);
  /// How long the arc under way runs in all, or nothing when none is.
  [[nodiscard]] std::optional<std::int64_t> ArcMilliseconds() const noexcept
  {
    return m_arc.has_value() ? std::optional<std::int64_t>{m_arc->durationMilliseconds} : std::nullopt;
  }
  /// The widest scale the arc under way reaches, as ln of metres a millimetre.
  [[nodiscard]] std::optional<double> ArcPeakLogScale() const noexcept
  {
    return m_arc.has_value() ? std::optional<double>{m_arc->peakLogScale} : std::nullopt;
  }

  // ── Gestures, at once (M8, M10, M11) ───────────────────────────────────────────────────────────

  /// A finger at _from moved by _deltaPixels: the plane under it follows it.
  void Drag(NeuronClient::Point _from, NeuronClient::Point _deltaPixels, const CommonLogic::StarSystem& _system, double _timeSeconds);
  /// Two fingers whose midpoint moved by _deltaPixels to _centroid, and whose spread grew by
  /// _pinchScale: the plane under them stays under them (D220, M10).
  void Pinch(NeuronClient::Point _centroid, NeuronClient::Point _deltaPixels, double _pinchScale, const CommonLogic::StarSystem& _system,
             double _timeSeconds);
  /// Turns the view about the middle by _radians, at once.
  void Twist(double _radians) noexcept;
  /// Tilts the view by _radians, at once.
  void TiltDrag(double _radians) noexcept;

  // ── Time ───────────────────────────────────────────────────────────────────────────────────────

  /// Moves the shown pose toward the target to _milliseconds of the monotonic clock (M33): a step
  /// back changes nothing, and a step longer than SYSTEM_VIEW_LONGEST_STEP_MILLISECONDS lands on the
  /// target. Then the anchor follows what the view is narrow enough to follow (M12). Returns whether
  /// the view is still moving.
  bool Advance(std::int64_t _milliseconds, const CommonLogic::StarSystem& _system, double _timeSeconds);
  [[nodiscard]] bool Moving() const noexcept;

  // ── What it shows ──────────────────────────────────────────────────────────────────────────────

  [[nodiscard]] const MapPose& Shown() const noexcept
  {
    return m_shown;
  }
  [[nodiscard]] const MapPose& Target() const noexcept
  {
    return m_target;
  }
  [[nodiscard]] CommonLogic::Vec2 FocusAt(const CommonLogic::StarSystem& _system, double _timeSeconds) const;
  [[nodiscard]] double MetersPerMillimeter() const noexcept;
  [[nodiscard]] double TiltRadians() const noexcept
  {
    return m_shown.tiltRadians;
  }
  [[nodiscard]] double TurnRadians() const noexcept
  {
    return m_shown.turnRadians;
  }
  /// The group the view moves with, when it is anchored on one.
  [[nodiscard]] std::optional<CommonLogic::GroupId> Followed() const noexcept;

  /// The engine's camera on this view at _timeSeconds.
  [[nodiscard]] NeuronClient::PerspectiveCamera CameraAt(const CommonLogic::StarSystem& _system, double _timeSeconds,
                                                         NeuronClient::Size _viewport, double _pixelsPerMillimeter) const;

private:
  /// A zoom about a pixel under way: the point of the plane under it, from the anchor, stays under
  /// it while the scale eases (D220).
  struct Pivot
  {
    NeuronClient::Point pixel;
    CommonLogic::Vec2 pointMeters;
  };

  /// A glide along an arc (M23), both ends on the destination's anchor.
  struct Arc
  {
    MapPose from;
    MapPose to;
    double peakLogScale = 0.0;
    std::int64_t startMilliseconds = 0;
    std::int64_t durationMilliseconds = 0;
    bool travel = false;
    int sharpness = 1; // each leg's scale follows smoothstep to this power
  };
  /// The pose _arc shows _elapsedMilliseconds in.
  [[nodiscard]] static MapPose ArcPose(const Arc& _arc, std::int64_t _elapsedMilliseconds) noexcept;
  /// Ends an arc where the view is, so that what comes next starts from there.
  void StopArc() noexcept;

  /// Where the plane under _pixel is from the focus, per metre a millimetre of scale, for _pose's
  /// turn and tilt, held to SYSTEM_VIEW_PIVOT_REACH_DISTANCES near the horizon (M10).
  [[nodiscard]] CommonLogic::Vec2 UnderPixel(NeuronClient::Point _pixel, const MapPose& _pose) const noexcept;
  /// The target's offset from the pivot, at the target's scale and angles.
  void ResolvePivot() noexcept;
  /// Leaves the pivot, keeping where the target ends.
  void DropPivot() noexcept;
  void UpdateWidest() noexcept;
  /// The shown pose becomes the target.
  void Land() noexcept;
  /// Re-expresses both poses on _anchor, keeping where each looks (M12).
  void Rebase(MapAnchor _anchor, const CommonLogic::StarSystem& _system, double _timeSeconds);
  /// Asks for _logScale, about _pivot, a pixel of the view, whose plane point stays under it; without one,
  /// the middle stays where it is.
  void ZoomTo(double _logScale, std::optional<NeuronClient::Point> _pivot) noexcept;
  /// Whether the view is too wide to follow the group nearest it, as shown or as asked for (D323).
  [[nodiscard]] bool Wide() const noexcept;
  /// The anchor the shown pose should have: its body; the group nearest when the view is narrow, shown
  /// and asked for; otherwise what it already follows, a group or the star (D323).
  void Follow(const CommonLogic::StarSystem& _system, double _timeSeconds);
  /// Holds _pose's focus inside the known system (M11).
  void Bound(MapPose& _pose, const CommonLogic::StarSystem& _system, double _timeSeconds) const;
  [[nodiscard]] double ClampLogScale(double _logScale) const noexcept;

  MapPose m_shown;
  MapPose m_target;
  std::optional<Pivot> m_pivot;
  /// A wheel's flick turned back while its ease was under way (M9, D323): the scale its notches ask for,
  /// beyond the limit, the shown scale when it turned, at which the target waits; which way it now turns;
  /// and when it last turned. Kept while the target waits there and the wheel turns on the same way.
  struct Flick
  {
    double asked = 0.0;
    double limit = 0.0;
    bool in = false;
    std::int64_t atMilliseconds = 0;
  };
  std::optional<Flick> m_flick;
  std::optional<Arc> m_arc;
  std::optional<std::int64_t> m_clockMilliseconds;
  double m_dragMillimeters = 0.0; // dragged since the view was anchored on a body, or on a group when wide
  double m_widestMetersPerMillimeter = SYSTEM_VIEW_WIDEST_METERS_PER_MILLIMETER;
  double m_reachMeters = 0.0; // the known system's farthest body from the star (M43)
  NeuronClient::Size m_viewport = {1.0f, 1.0f};
  double m_pixelsPerMillimeter = 1.0;
};

/// Where _anchor is at _timeSeconds: the star at the origin, a group's centre or a body. One the
/// system does not hold is at the origin.
[[nodiscard]] CommonLogic::Vec2 MapAnchorAt(MapAnchor _anchor, const CommonLogic::StarSystem& _system, double _timeSeconds);

/// _metersPerMillimeter held to the view's range, whose widest is _widest.
/// The known system's farthest body from the star, in metres, at any time: its groups' orbits are
/// circles and their bodies keep their offsets.
[[nodiscard]] double FarthestKnownMeters(const CommonLogic::StarSystem& _system);

[[nodiscard]] double ClampSystemScale(double _metersPerMillimeter, double _widest = SYSTEM_VIEW_WIDEST_METERS_PER_MILLIMETER) noexcept;

/// The pose part way between _from and _to at _closeness, from 0 at _from to 1 at _to, both ends
/// exact (M29): the scale changes by the same factor in each equal step, the focus comes to _to's as
/// the width does, so the body being closed on drifts to the middle and never races across a narrow
/// view, and the turn takes the shorter way. It is anchored as _to is.
[[nodiscard]] MapPose PoseBetween(const MapPose& _from, const MapPose& _to, double _closeness, const CommonLogic::StarSystem& _system,
                                  double _timeSeconds);

/// The scale of an arc's leg at _share of it, 0 to 1, rising from 0 to 1: smoothstep to _sharpness.
[[nodiscard]] double ArcLeg(double _share, int _sharpness) noexcept;

/// The pose part way between _from and _to at _closeness, from 0 at _from to 1 at _to, each end
/// exact (M29): the scale changes by the same factor in each equal step, the focus comes to _to's as
/// the width does, so the body being closed on drifts to the middle and never races across a narrow
/// view, and the turn takes the shorter way. It is anchored as _to is.
[[nodiscard]] MapPose PoseBetween(const MapPose& _from, const MapPose& _to, double _closeness, const CommonLogic::StarSystem& _system,
                                  double _timeSeconds);

/// An arc's leg at _share of its time, 0 to 1: smoothstep to _sharpness, from 0 to 1 (M23).
[[nodiscard]] double ArcLeg(double _share, int _sharpness) noexcept;

/// _radians in (−pi, pi]: the shorter way round.
[[nodiscard]] double ShorterTurn(double _radians) noexcept;

/// Where _pose looks at _timeSeconds, and how wide the view is there, for a view _millimetersAcross.
[[nodiscard]] Framing FramingOf(const MapPose& _pose, double _millimetersAcross, const CommonLogic::StarSystem& _system,
                                double _timeSeconds);

} // namespace GameApp
