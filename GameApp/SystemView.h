#pragma once

#include "BaseStation.h"
#include "BodyCard.h"
#include "Framing.h"
#include "MapIntent.h"
#include "MapMarks.h"
#include "MapResult.h"
#include "PerspectiveCamera.h"
#include "SeatFeed.h"
#include "StarSystem.h"
#include "SystemCamera.h"
#include "SystemScene.h"
#include "Ui.h"

#include <cstdint>
#include <optional>
#include <span>
#include <string>
#include <utility>
#include <vector>

namespace GameApp
{

/// The zoom buttons and the + and − keys narrow or widen the view by this factor.
inline constexpr double SYSTEM_VIEW_STEP_FACTOR = 2.0;
/// The scale readout's bar is at most this long, and so, of the 1-2-5 distances, at least 2.5 times
/// less (Game/System-Map.md 2.19, M48).
inline constexpr double SCALE_BAR_MOST_MILLIMETERS = 24.0;

/// The scale readout (M48): the largest 1-2-5 distance whose bar, true at the focus, is at most
/// SCALE_BAR_MOST_MILLIMETERS, and never less than 10,000 km; in words, "200,000 km", "2 million km"
/// or "0.5 AU", and its light time, "0.67 s light", "4.2 min light", "2 h 46 min light", from the
/// game's one light function at the run's delay scale.
struct ScaleReadout
{
  double meters = 0.0;
  double barMillimeters = 0.0;
  std::wstring distance;
  std::wstring light;
};
[[nodiscard]] ScaleReadout ReadScaleReadout(double _metersPerMillimeter, std::int32_t _delayScaleHundredths);

/// A + or − key held zooms on, across the span from the first visit's scale to the widest in this
/// long (M5). The press's step is the least it moves; repeats of the key add nothing.
inline constexpr double SYSTEM_VIEW_HELD_ZOOM_SPAN_SECONDS = 2.5;
/// A held key the view has heard neither repeat nor let go in this long, as when the view was not
/// shown while it was let go, is taken as let go: longer than Windows' longest repeat delay, 1 s.
inline constexpr std::int64_t SYSTEM_VIEW_HELD_KEY_LOST_MILLISECONDS = 1500;
/// A glide onto an outpost ends this many times narrower than the outpost's group framed whole:
/// close enough that the body fills the middle of the map, which the planet screen then takes over.
/// A guess (M29).
inline constexpr double SYSTEM_VIEW_BODY_CLOSE_SHARE = 8.0;
/// Recenter is on its target, and a second Home goes on to the Outpost, within this much of the
/// middle (M22, M47).
inline constexpr double SYSTEM_VIEW_ON_TARGET_MILLIMETERS = 2.0;
/// Once lit, Recenter goes dark again only within this much of the middle (M40).
inline constexpr double SYSTEM_VIEW_BACK_ON_TARGET_MILLIMETERS = 1.0;
/// Level shows once the turn or the tilt is this far off its default, and hides again below the
/// second (M24).
inline constexpr double SYSTEM_VIEW_LEVEL_SHOW_DEGREES = 5.0;
inline constexpr double SYSTEM_VIEW_LEVEL_HIDE_DEGREES = 3.0;

/// The 3D system view (D200, Game/System-Map-Look.md 2.18, ADR-045): the system screen's map. A perspective camera
/// over the system's plane, tilted and turned, shows the star, every body as a lit sphere sized by
/// the rule of 2.18, the orbits as rings that fade by their size, a procedural nebula behind, and
/// compact tags. The seat's own ships, the tracks of its view and its orders in flight are drawn on
/// the plane as the flat map draws them.
///
/// Everything in it comes from what the seat was told, through SeatFeed: the known system, the
/// view and the brief, and nothing else (D58, ADR-016).
///
/// One continuous view (Game/System-Map.md 2.19, D219): zoom, pan, turn and tilt, with no framings. The system
/// screen steers it by zoom steps, Recenter, Level, selection, the legend, the frames of a glide, and
/// what is drawn over it.
class SystemView
{
public:
  /// One frame of a glide between the map and an outpost (M29): the pose between where it starts and
  /// where it ends, at _closeness.
  struct GlideFrame
  {
    CommonLogic::BodyId to;                  // the outpost entered or left
    std::optional<CommonLogic::BodyId> from; // body to body: the outpost the glide leaves
    std::optional<MapPose> map;              // the map's pose; the first visit's composition when none
    double closeness = 0.0;                  // 0 on the map, 1 on the outpost
  };

  /// Draws the view of _feed in _area and handles the input of the frame.
  MapResult Show(NeuronClient::Ui& _ui, const NeuronClient::Rect& _area, const SeatFeed& _feed);

  /// _group is the home group; _outposts are the bodies of the player's bases, the active Outpost first.
  void SetHome(std::optional<CommonLogic::GroupId> _group, std::vector<CommonLogic::BodyId> _outposts = {})
  {
    m_home = _group;
    m_outposts = std::move(_outposts);
  }
  [[nodiscard]] std::optional<CommonLogic::GroupId> Home() const noexcept
  {
    return m_home;
  }
  /// Whether an outpost SetHome was given lies outside the home group: a far colony is held, and the
  /// game opens on the map at band N (D91, D249, ADR-067).
  [[nodiscard]] bool HoldsFarBase(const CommonLogic::StarSystem& _system) const noexcept;
  /// How far _group had faded from live to a far place's look as the last frame drew it, from 0 to 1:
  /// the home group 0, a governed colony's by how late its report is (D250), any other far group 1.
  [[nodiscard]] float GroupFade(CommonLogic::GroupId _group) const noexcept
  {
    return _group.index < m_groupFades.size() ? m_groupFades[_group.index] : 0.0f;
  }

  /// The turn the first visit's composition, and Level in the home group, start on (D203): the line of the group's two
  /// bodies farthest apart, as Cradle and Veil, where they are at _timeSeconds, seen side-on across
  /// the view or up it, whichever draws them farther apart for their size; 0 without a home group.
  [[nodiscard]] double HomeTurn(const CommonLogic::StarSystem& _system, double _timeSeconds) const;

  /// The next frame zooms by one step of the + and − buttons, in or out, about the middle (D187),
  /// eased (Game/System-Map.md 2.19, M8).
  void ZoomStep(bool _in) noexcept
  {
    m_pendingZoom = _in ? 1 : -1;
  }
  /// The next frame glides to centre the selection, else the active Outpost, else the seat's place,
  /// and follows it (M12, M21), keeping the scale, the turn and the tilt. Already on the selection, it
  /// goes on to the active Outpost (M22). A target off the view is reached by an arc (M23).
  void Recenter() noexcept
  {
    m_pendingRecenter = true;
  }
  /// Whether Recenter's target stood more than SYSTEM_VIEW_ON_TARGET_MILLIMETERS from the middle on
  /// the last frame, so that its button lights up (M47).
  [[nodiscard]] bool OffTarget() const noexcept
  {
    return m_offTarget;
  }
  /// The next frame glides the turn and the tilt back to their defaults about the middle, at the
  /// scale it is at (M24).
  void Level() noexcept
  {
    m_pendingLevel = true;
  }
  /// Whether Level is offered: the view is turned or tilted off its default (M24).
  [[nodiscard]] bool LevelShown() const noexcept
  {
    return m_levelShown;
  }
  /// Selects _body without moving the view, or clears the selection (D177).
  void Select(std::optional<CommonLogic::BodyId> _body) noexcept
  {
    m_pendingSelect = _body.has_value() ? std::optional<MapMark>{MapMark{MapMarkKind::Body, _body->index, {}}} : std::nullopt;
  }
  /// Selects _mark, or clears the selection. With _reveal, once no glide is under way, the view
  /// recenters on it if it is off the view (M25).
  void SelectMark(std::optional<MapMark> _mark, bool _reveal = false) noexcept
  {
    m_pendingSelect = _mark;
    m_pendingReveal = _reveal && _mark.has_value();
  }
  /// Selects the contact held most recently in view, and reveals it as SelectMark does: the old-light
  /// hint's subject (M25). Nothing when no contact is held.
  void SelectNewestContact() noexcept
  {
    m_pendingNewestContact = true;
  }
  /// The body selected, counting a selection asked for and not yet drawn.
  [[nodiscard]] std::optional<CommonLogic::BodyId> SelectedBody() const noexcept;
  /// What is selected: a body, a group's primary, the star, a ship of the seat's or a contact,
  /// counting a selection asked for and not yet drawn.
  [[nodiscard]] std::optional<MapMark> Selected() const noexcept
  {
    return m_pendingSelect.has_value() ? *m_pendingSelect : m_selected;
  }

  /// A ship or a contact as the last frame drew it: its name, its line and where it is believed to be.
  struct MarkFacts
  {
    std::wstring name;
    std::wstring line;
    CommonLogic::Vec2 worldMeters;
  };
  /// The facts of the selected ship or contact, as the last frame drew it; none for anything else.
  [[nodiscard]] std::optional<MarkFacts> SelectedFacts() const;

  /// Whether the player has both zoomed and panned the view in this session: the footer then
  /// teaches the next thing (Game/System-Map.md 2.19, M51).
  [[nodiscard]] bool Explored() const noexcept
  {
    return m_zoomed && m_panned;
  }
  /// What the keys reach on the map, as the last frame drew it, in the window: its tags, nearest the
  /// middle first, then its edge pointers (M52).
  struct KeyTarget
  {
    MapMark mark;
    NeuronClient::Rect rect;
  };
  [[nodiscard]] std::vector<KeyTarget> KeyTargets() const;
  /// Enter on a tag or a pointer: the next frame does what a tap on it does (M52).
  void Activate(const MapMark& _mark) noexcept
  {
    m_pendingTap = _mark;
  }
  /// The group at the focus once its moons stand apart from it, as the last frame drew it: the primary
  /// on the view nearest its middle, with none of its moons inside its target. None otherwise, when
  /// the crumb names the system (Game/System-Map.md 2.19, M49, D236).
  [[nodiscard]] std::optional<CommonLogic::GroupId> FocusGroup() const noexcept
  {
    return m_focusGroup;
  }
  /// While a group's primary is selected: the moons, ships and contacts inside its target, as the last
  /// frame drew them, in order of light from the seat (M18, D236).
  [[nodiscard]] const std::vector<CardMember>& Members() const noexcept
  {
    return m_members;
  }

  /// Whether the light layer shows (M56): rings of light travel time from the seat, and on each tag how
  /// long an order there and its answer take. Off at first, and kept for the session.
  [[nodiscard]] bool LightLayer() const noexcept
  {
    return m_lightLayer;
  }
  void SetLightLayer(bool _shown) noexcept
  {
    m_lightLayer = _shown;
  }

  /// Opens the legend beside _anchor, a button the system screen drew.
  void OpenLegend(const NeuronClient::Rect& _anchor) noexcept
  {
    m_legendAnchor = _anchor;
    m_openLegend = true;
  }
  /// Where the system screen draws over the view on this frame: a touch there is not the view's,
  /// and no tag is placed under it.
  void SetCovered(std::vector<NeuronClient::Rect> _covered)
  {
    m_covered = std::move(_covered);
  }
  /// The bodies that stood off the view on the last frame, each with a pointer at the edge, in the
  /// order they were placed: the selection, the home base, then the far places (D176, M50).
  [[nodiscard]] std::span<const CommonLogic::BodyId> EdgePointers() const noexcept
  {
    return m_edgeBodies;
  }
  /// What the last frame's pointers at the edge point at, bodies and marks alike, in the order they
  /// were placed (M50).
  [[nodiscard]] std::vector<MapMark> EdgeMarks() const
  {
    std::vector<MapMark> pointed;
    pointed.reserve(m_drawnEdges.size());
    for (const EdgeTag& edge : m_drawnEdges)
    {
      pointed.push_back(edge.mark);
    }
    return pointed;
  }

  /// The map's view of _body where a glide onto it from _map, or the first visit's composition without one, ends (C-20):
  /// the camera, the body's disc and its light, on the map drawn in _area, as the next frame of the map would draw them.
  /// The station's approach starts from it, and the glide out ends on it.
  [[nodiscard]] MapHandoff HandoffOnto(CommonLogic::BodyId _body, const std::optional<MapPose>& _map, const SeatFeed& _feed,
                                       const NeuronClient::Rect& _area, double _pixelsPerMillimeter);
  /// The next frame draws _frame of a glide (M29).
  void Glide(const GlideFrame& _frame) noexcept
  {
    m_pendingGlide = _frame;
  }
  /// The next frame puts the view on _pose exactly, as the player left it (M27): the end of a glide out.
  void PlacePose(const MapPose& _pose)
  {
    m_pendingPose = _pose;
    // The latches go with the pose (M27, M35): the tags land where they stood.
    if (m_heldMemory.has_value())
    {
      m_sceneMemory = *m_heldMemory;
    }
  }
  /// The next frame puts the view on the first visit's composition (M26).
  void PlaceOpening() noexcept
  {
    m_pendingOpening = true;
  }
  [[nodiscard]] bool Manipulating() const noexcept
  {
    return m_latch.panning || m_latch.twoFingersOnMap.value_or(false);
  }
  /// The pinch that went out to the map is not the map's: two-finger input is ignored until the
  /// fingers lift (M31).
  void SwallowTwoFingers() noexcept
  {
    m_latch.swallowTwoFingers = true;
  }
  /// The turn of the wheel that went out to the map, last heard at _atMilliseconds, is not the map's:
  /// the wheel is ignored until it has been still for WHEEL_GESTURE_QUIET_MILLISECONDS (M31).
  void SwallowWheel(std::int64_t _atMilliseconds) noexcept
  {
    m_latch.swallowWheelSince = _atMilliseconds;
  }
  /// Ends any ease where the view was last drawn, and returns that pose (M29): where a glide in starts.
  [[nodiscard]] MapPose HoldPose()
  {
    m_camera.Hold();
    m_heldMemory = m_sceneMemory;
    return m_camera.Shown();
  }
  /// The monotonic clock, in milliseconds, the next frame eases the view to (M33).
  void SetClock(std::int64_t _milliseconds) noexcept
  {
    m_clockMilliseconds = _milliseconds;
  }

  /// The view now, as a framing: the focus, and the width of the view at it.
  [[nodiscard]] Framing Now(const CommonLogic::StarSystem& _system, double _timeSeconds) const;
  /// The first visit's composition (M26), once a frame has worked it out.
  [[nodiscard]] const std::optional<MapPose>& Opening() const noexcept
  {
    return m_opening;
  }
  /// Where _pose looks at _timeSeconds, as a framing, for the viewport of the last frame.
  [[nodiscard]] Framing ViewOf(const MapPose& _pose, const CommonLogic::StarSystem& _system, double _timeSeconds) const
  {
    return FramingOf(_pose, MillimetersAcross(), _system, _timeSeconds);
  }
  /// The width over the height of the plane in view, as a framing fits it: the viewport's, with its
  /// height foreshortened by the tilt.
  [[nodiscard]] double PlaneAspect() const noexcept;
  /// The direction from _world to the star, as the view sees it: right, up and toward the viewer.
  [[nodiscard]] NeuronClient::ViewVector LightAt(CommonLogic::Vec2 _world) const noexcept;

  /// The size of the view on the last frame, in pixels.
  [[nodiscard]] NeuronClient::Size Viewport() const noexcept
  {
    return m_viewport;
  }
  [[nodiscard]] const SystemCamera& Camera() const noexcept
  {
    return m_camera;
  }
  /// The engine's camera on the view at _timeSeconds, for the viewport of the last frame.
  [[nodiscard]] NeuronClient::PerspectiveCamera CameraAt(const CommonLogic::StarSystem& _system, double _timeSeconds) const
  {
    return m_camera.CameraAt(_system, _timeSeconds, m_viewport, m_pixelsPerMillimeter);
  }
  /// What the last frame drew, as plain data.
  [[nodiscard]] const SystemScene& Scene() const noexcept
  {
    return m_scene;
  }

  /// The wall clock, in seconds, the star is drawn at (D189, ADR-043).
  void SetStarClock(double _seconds) noexcept
  {
    m_starSeconds = _seconds;
  }

private:
  /// A ship of the seat's, a track or the seat aboard a ship, as drawn on the plane.
  struct Mark
  {
    MapMark mark;
    CommonLogic::Vec2 worldMeters;
    MarkShape shape = MarkShape::Square;
    NeuronClient::Color color;
    std::wstring name;
    std::wstring line;
    std::optional<NeuronClient::Point> pixel;          // in the window, while in front of the camera
    ScenePriority priority = ScenePriority::HomeGroup; // where its tag and pointer stand in the order (M44, M50)
    std::optional<CommonLogic::BodyId> bound;          // an own ship in flight: where to
    std::optional<CommonLogic::Flight> flight;         // an own ship in flight: its flight, for its heading and its burn (D412)
    std::optional<CommonLogic::Trip> trip;             // an own ship away shadowing or scouting: its trip, as a flight (D415)
    std::optional<CommonLogic::BodyId> dockedAt;       // an own ship at a body: it is drawn parked beside it (D412)
    // An own ship parked beside its body's disc: the parking orbit's centre and radius in the window,
    // and where on it the ship stands, an angle (D412).
    struct Parking
    {
      NeuronClient::Point center;
      float radius = 0.0f;
      float angle = 0.0f;
    };
    std::optional<Parking> parking;
  };

  /// A pointer at the edge of the view to something off it (D176).
  struct EdgeTag
  {
    MapMark mark;
    NeuronClient::Rect target; // Includes the chevron.
    NeuronClient::Rect rect;
  };

  /// A ship's or a contact's mark as the last frame drew it, for a tap on the next (M16).
  struct DrawnMark
  {
    MapMark mark;
    std::optional<NeuronClient::Point> pixel; // in the window
    CommonLogic::Vec2 worldMeters;
    std::wstring name;
    std::wstring line;
  };

  /// What the last frame drew at _window: an edge pointer, then a mark within half a target, then
  /// the scene's discs, the star and a group's primary included (M15, M16).
  [[nodiscard]] std::optional<MapMark> PickDrawn(NeuronClient::Point _window, float _targetPixels) const;

  /// The home group's view (D203): its turn and its framing, fitted on its discs where they are.
  struct HomeView
  {
    double turn = 0.0;
    Framing framing;
  };
  [[nodiscard]] HomeView HomeGroupView(const CommonLogic::StarSystem& _system, double _timeSeconds) const;
  /// The first visit's composition (M26): D203's view of the home group, or, with no outpost, the
  /// same scale and turn on the seat's body. With a far base held, band N (D249, ADR-067): the home
  /// group's centre, wide enough to hold the farthest far base, at D203's turn.
  [[nodiscard]] MapPose OpeningPose(const SeatFeed& _feed, double _timeSeconds) const;
  /// Works out m_opening for _timeSeconds, unless it was within the last hour: until the player leaves the
  /// map on a pose of their own, it is the group as it stands now that the first visit shows.
  void ComposeOpening(const SeatFeed& _feed, double _timeSeconds);
  /// Close on _body, as a glide onto it ends (M29): anchored on it, at its group's fit over
  /// SYSTEM_VIEW_BODY_CLOSE_SHARE, worked out for this frame's view, turned and tilted as _angles.
  [[nodiscard]] MapPose BodyPose(CommonLogic::BodyId _body, const MapPose& _angles, const CommonLogic::StarSystem& _system,
                                 double _timeSeconds) const;
  /// Where Recenter goes: the anchor and the offset of what it centres (M21, M22).
  /// With _onward, a selection already centred gives way to the Outpost.
  [[nodiscard]] std::optional<MapPose> RecenterPose(const SeatFeed& _feed, double _timeSeconds, bool _onward) const;
  /// Where _mark is on the plane at _timeSeconds, as the last frame drew it.
  [[nodiscard]] std::optional<MapPose> PoseOn(const MapMark& _mark, const SeatFeed& _feed, double _timeSeconds) const;
  /// The default turn where the view is (M24): D203's in the home group, 0 elsewhere.
  [[nodiscard]] double DefaultTurn(const CommonLogic::StarSystem& _system, double _timeSeconds);
  [[nodiscard]] double MillimetersAcross() const noexcept;

  std::optional<CommonLogic::GroupId> m_home;
  std::vector<float> m_groupFades; // each group's GroupFade, as the last frame drew it
  std::vector<CommonLogic::BodyId> m_outposts;
  SystemCamera m_camera;
  SystemScene m_scene;
  SceneMemory m_sceneMemory;               // the latches the last drawn frame left (M35, M40)
  std::optional<SceneMemory> m_heldMemory; // and those of the pose a glide in left from
  NeuronClient::Size m_viewport;
  NeuronClient::Point m_mapOrigin; // the view's top left in the window, as the last frame drew it
  double m_pixelsPerMillimeter = 1.0;
  bool m_placed = false;
  MapIntentLatch m_latch; // who owns the gestures under way (M2, M31)
  std::optional<GlideFrame> m_pendingGlide;
  std::optional<MapPose> m_pendingPose;
  bool m_pendingOpening = false;
  std::optional<MapPose> m_opening; // the first visit's composition
  double m_openingSeconds = 0.0;    // and the sim time it was worked out for
  std::optional<double> m_homeTurn; // D203's turn, as the composition found it
  bool m_pendingLevel = false;
  bool m_levelShown = false;
  bool m_offTarget = false;
  std::int64_t m_clockMilliseconds = 0;
  int m_pendingZoom = 0;
  struct HeldZoom
  {
    NeuronClient::Key key = NeuronClient::Key::Plus;
    std::int64_t sinceMilliseconds = 0;
    std::int64_t heardMilliseconds = 0; // the press or its last repeat
    double logPerSecond = 0.0;
    double appliedLog = 0.0; // of the zoom it owes, what it has asked of the camera so far
  };
  std::optional<HeldZoom> m_heldZoom; // a + or − key down (M5)
  bool m_pendingRecenter = false;
  std::optional<std::optional<MapMark>> m_pendingSelect; // holding none clears
  bool m_pendingReveal = false;
  bool m_pendingNewestContact = false;
  std::optional<MapMark> m_selected;
  std::optional<MapPose> m_tapPose; // the view as it stood when a tap chose the selection (M15)
  std::vector<CardMember> m_members;
  std::optional<CommonLogic::GroupId> m_focusGroup;
  std::optional<MapMark> m_pendingTap; // Enter on a tag (M52)
  bool m_zoomed = false;               // the player has zoomed in this session (M51)
  bool m_panned = false;               // and panned
  NeuronClient::Rect m_legendAnchor;
  bool m_openLegend = false;
  bool m_lightLayer = false; // the player's choice, for the session (M56)
  std::vector<NeuronClient::Rect> m_covered;
  std::vector<CommonLogic::BodyId> m_edgeBodies;
  std::vector<EdgeTag> m_drawnEdges;   // the last frame's pointers, in the window
  std::vector<DrawnMark> m_drawnMarks; // and its marks
  NeuronClient::Point m_drawnOrigin;   // and where the scene it drew stood in the window
  double m_starSeconds = 0.0;
};

} // namespace GameApp
