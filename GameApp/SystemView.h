#pragma once

#include "Framing.h"
#include "MapMarks.h"
#include "MapScreen.h"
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

/// The views of the system view's framing menu (D178, D200): the full system, out to Tessaly's ring;
/// the inner system, round the star out past the home group's orbit; and the home group framed whole.
enum class SystemFraming : std::uint8_t
{
  FullSystem,
  InnerSystem,
  HomeGroup
};

/// The zoom buttons and the + and − keys narrow or widen the view by this factor.
inline constexpr double SYSTEM_VIEW_STEP_FACTOR = 2.0;
/// Q and E turn the view by this much a press, and R and F tilt it by this much (2.18).
inline constexpr double SYSTEM_VIEW_TURN_STEP_DEGREES = 15.0;
inline constexpr double SYSTEM_VIEW_TILT_STEP_DEGREES = 5.0;
/// An arrow key pans the view by this share of its shorter side (D202).
inline constexpr float SYSTEM_VIEW_ARROW_STEP_SHARE = 0.1f;
/// A tilt drag the height of the view tilts it by this much.
inline constexpr double SYSTEM_VIEW_TILT_PER_HEIGHT_DEGREES = 60.0;
/// The full system's framing has this much round the farthest orbit.
inline constexpr double FULL_SYSTEM_MARGIN = 1.15;
/// The star's glow reaches this many radii of its disc, and this much more (2.18: a strong glow,
/// several radii, always visible).
inline constexpr float SYSTEM_VIEW_CORONA_REACH_SHARE = 6.0f;
inline constexpr double SYSTEM_VIEW_CORONA_REACH_MILLIMETERS = 6.0;

/// The 3D system view (D200, Overhaul 2.18, ADR-045): the system screen's map. A perspective camera
/// over the system's plane, tilted and turned, shows the star, every body as a lit sphere sized by
/// the rule of 2.18, the orbits as rings that fade by their size, a procedural nebula behind, and
/// compact tags. The seat's own ships, the tracks of its view and its orders in flight are drawn on
/// the plane as the flat map draws them.
///
/// Everything in it comes from what the seat was told, through SeatFeed: the known system, the
/// view and the brief, and nothing else (D58, ADR-016).
///
/// It keeps the calls the system screen made on the flat map's confined form (D176, D177, D178), so
/// the screen steers it the same way: framings, zoom steps, recenter, selection, the legend, a
/// glide's place, and what is drawn over it.
class SystemView
{
public:
  /// Draws the view of _feed in _area and handles the input of the frame.
  MapResult Show(NeuronClient::Ui& _ui, const NeuronClient::Rect& _area, const SeatFeed& _feed);

  /// _group is the home group; _outposts are the bodies of the player's bases, the home first.
  void SetHome(std::optional<CommonLogic::GroupId> _group, std::vector<CommonLogic::BodyId> _outposts = {})
  {
    m_home = _group;
    m_outposts = std::move(_outposts);
  }
  [[nodiscard]] std::optional<CommonLogic::GroupId> Home() const noexcept
  {
    return m_home;
  }

  /// The next frame puts the view on _framing, level.
  void FrameHome(SystemFraming _framing) noexcept
  {
    m_pendingFraming = _framing;
  }
  /// The framing the view is on, or nothing once it has been zoomed, panned or glided.
  [[nodiscard]] std::optional<SystemFraming> ShownFraming() const noexcept
  {
    return m_framing;
  }
  /// The view _framing puts the camera on at _timeSeconds, for the viewport of the last frame.
  [[nodiscard]] Framing HomeFraming(SystemFraming _framing, const CommonLogic::StarSystem& _system, double _timeSeconds) const;
  /// The turn the home group's framing, and recenter, start on (D203): the line of the group's two
  /// bodies farthest apart, as Cradle and Veil, where they are at _timeSeconds, seen side-on across
  /// the view or up it, whichever draws them farther apart for their size; 0 without a home group.
  [[nodiscard]] double HomeTurn(const CommonLogic::StarSystem& _system, double _timeSeconds) const;

  /// The next frame zooms by one step of the + and − buttons, in or out, about the middle (D187),
  /// eased (Overhaul 2.19, M8).
  void ZoomStep(bool _in) noexcept
  {
    m_pendingZoom = _in ? 1 : -1;
  }
  /// The next frame starts a glide onto the selected body, or the home group when none is, which it
  /// then follows (M12), and levels the view to its default tilt (2.18) and the home group's turn (D203).
  void Recenter() noexcept
  {
    m_pendingRecenter = true;
  }
  /// Selects _body without moving the view, or clears the selection (D177).
  void Select(std::optional<CommonLogic::BodyId> _body) noexcept
  {
    m_pendingSelect = _body.has_value() ? std::optional<std::int32_t>{_body->index} : std::optional<std::int32_t>{-1};
  }
  /// The body selected, counting a selection asked for and not yet drawn.
  [[nodiscard]] std::optional<CommonLogic::BodyId> SelectedBody() const noexcept;
  /// What is selected: a body, a ship of the seat's or a contact.
  [[nodiscard]] std::optional<MapMark> Selected() const noexcept
  {
    return m_selected;
  }

  /// Opens the legend beside _anchor, a button the system screen drew.
  void OpenLegend(const NeuronClient::Rect& _anchor) noexcept
  {
    m_legendAnchor = _anchor;
    m_openLegend = true;
  }
  /// What a centimetre of the screen is at the focus, on the last frame: "1 cm ≈ 0.25 AU · 2 min light".
  [[nodiscard]] const std::wstring& ScaleLabel() const noexcept
  {
    return m_scaleLabel;
  }
  /// Where the system screen draws over the view on this frame: a touch there is not the view's,
  /// and no tag is placed under it.
  void SetCovered(std::vector<NeuronClient::Rect> _covered)
  {
    m_covered = std::move(_covered);
  }
  /// The far places, bodies outside the home group, that stood off the view on the last frame, each
  /// with a pointer at the edge (D176).
  [[nodiscard]] std::span<const CommonLogic::BodyId> EdgePointers() const noexcept
  {
    return m_edgeBodies;
  }

  /// The next frame puts the view on _view, as the system screen's glide asks (D100, ADR-037): its
  /// centre is the focus and its width the width of the view at the focus.
  void Place(const Framing& _view) noexcept
  {
    m_pendingView = _view;
  }
  /// The next frame puts the view on _pose exactly, as the player left it (M27): the end of a glide out.
  void PlacePose(const MapPose& _pose) noexcept
  {
    m_pendingPose = _pose;
  }
  /// Ends any ease where the view was last drawn, and returns that pose (M29): where a glide in starts.
  [[nodiscard]] MapPose HoldPose() noexcept
  {
    m_camera.Hold();
    return m_camera.Shown();
  }
  /// The monotonic clock, in milliseconds, the next frame eases the view to (M33).
  void SetClock(std::int64_t _milliseconds) noexcept
  {
    m_clockMilliseconds = _milliseconds;
  }

  /// The view now, as a framing: the focus, and the width of the view at it.
  [[nodiscard]] Framing Now(const CommonLogic::StarSystem& _system, double _timeSeconds) const;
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
    std::optional<NeuronClient::Point> pixel; // in the window, while in front of the camera
  };

  /// A pointer at the edge of the view to something off it (D176).
  struct EdgeTag
  {
    MapMark mark;
    NeuronClient::Rect rect;
  };

  /// A ship's or a contact's mark as the last frame drew it, for a tap on the next (M16).
  struct DrawnMark
  {
    MapMark mark;
    std::optional<NeuronClient::Point> pixel; // in the window
  };

  /// What a tap reads on the last frame: a thing to select, or a group whose primary it hit.
  struct Pick
  {
    std::optional<MapMark> mark;
    std::optional<CommonLogic::GroupId> group;
  };
  /// What the last frame drew at _window: an edge pointer, then a mark within half a target, then
  /// the scene's discs (M16).
  [[nodiscard]] Pick PickDrawn(NeuronClient::Point _window, float _targetPixels) const;

  /// The home group's view (D203): its turn and its framing, fitted on its discs where they are.
  struct HomeView
  {
    double turn = 0.0;
    Framing framing;
  };
  [[nodiscard]] HomeView HomeGroupView(const CommonLogic::StarSystem& _system, double _timeSeconds) const;
  void FrameOn(const Framing& _view, const CommonLogic::StarSystem& _system, double _timeSeconds);
  [[nodiscard]] double MillimetersAcross() const noexcept;

  std::optional<CommonLogic::GroupId> m_home;
  std::vector<CommonLogic::BodyId> m_outposts;
  SystemCamera m_camera;
  SystemScene m_scene;
  NeuronClient::Size m_viewport;
  NeuronClient::Point m_mapOrigin; // the view's top left in the window, as the last frame drew it
  double m_pixelsPerMillimeter = 1.0;
  bool m_placed = false;
  bool m_panning = false;
  std::optional<SystemFraming> m_pendingFraming;
  std::optional<SystemFraming> m_framing;
  std::optional<Framing> m_pendingView;
  std::optional<MapPose> m_pendingPose;
  std::int64_t m_clockMilliseconds = 0;
  int m_pendingZoom = 0;
  bool m_pendingRecenter = false;
  std::optional<std::int32_t> m_pendingSelect; // -1 clears
  std::optional<MapMark> m_selected;
  NeuronClient::Rect m_legendAnchor;
  bool m_openLegend = false;
  std::wstring m_scaleLabel;
  std::vector<NeuronClient::Rect> m_covered;
  std::vector<CommonLogic::BodyId> m_edgeBodies;
  std::vector<EdgeTag> m_drawnEdges;   // the last frame's pointers, in the window
  std::vector<DrawnMark> m_drawnMarks; // and its marks
  NeuronClient::Point m_drawnOrigin;   // and where the scene it drew stood in the window
  double m_starSeconds = 0.0;
};

} // namespace GameApp
