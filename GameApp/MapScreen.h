#pragma once

#include "Framing.h"
#include "MapCamera.h"
#include "MapMarks.h"
#include "MapSubject.h"
#include "MapTransit.h"
#include "PlaceView.h"
#include "SeatFeed.h"
#include "SimTime.h"
#include "StarSystem.h"
#include "Ui.h"

#include <cstdint>
#include <optional>
#include <span>
#include <string>
#include <utility>
#include <vector>

namespace GameApp
{

/// Every disc on the map, the star's and every body's, is sized by one rule from its true radius
/// (D199): a compressed, strictly increasing curve of the radius, times the map's zoom, softly capped.
/// Bigger is always drawn bigger, at every zoom.
///
/// The zoom is the home framing's width over the view's (D197), held between MAP_ZOOM_SMALLEST and
/// MAP_ZOOM_LARGEST. Holding the zoom, not each disc, is the floor: far out every disc shrinks by the
/// same factor, so no two are flattened to one size.
inline constexpr double MAP_ZOOM_SMALLEST = 0.2;
inline constexpr double MAP_ZOOM_LARGEST = 6.0;
/// On a phone the zoom is held lower, so that the home group's framing fits Hollin, its moons and
/// their labels on the narrow map, clear of the far places' pointers at its edge (D199).
inline constexpr double MAP_ZOOM_LARGEST_PHONE = 2.0;
/// On a phone the home group's framing has this much more room round its moons' rings, so that a
/// moon at the ring's edge keeps room for its label (D199).
inline constexpr double HOME_GROUP_PHONE_ROOM = 1.5;
/// The curve is (radius / DISC_REFERENCE_RADIUS_KILOMETERS) ^ DISC_EXPONENT: 0.3 turns the Sun's 8.9
/// times Hollin's radius into 1.9 times its disc, and Hollin's 46 times Cradle's into 3.2 times.
inline constexpr double DISC_REFERENCE_RADIUS_KILOMETERS = 696'000.0;
inline constexpr double DISC_EXPONENT = 0.3;
/// The star is STAR_HOME_RADIUS_MILLIMETERS at the home framing, and no disc is larger than
/// DISC_CAP_MILLIMETERS: the cap is soft, a hyperbolic tangent, so that two discs near it keep their order.
inline constexpr double STAR_HOME_RADIUS_MILLIMETERS = 9.0;
inline constexpr double DISC_CAP_MILLIMETERS = 18.0;
/// A star or a body whose radius is not modelled, as in Arden.
inline constexpr double UNMODELLED_STAR_RADIUS_KILOMETERS = 696'000.0;
inline constexpr double UNMODELLED_BODY_RADIUS_KILOMETERS = 1'000.0;

/// The map's zoom for a view _viewWidthMeters across, where the home framing is _homeWidthMeters
/// across, held between MAP_ZOOM_SMALLEST and _largest. Either width not positive gives 1.
[[nodiscard]] double MapZoom(double _homeWidthMeters, double _viewWidthMeters, double _largest = MAP_ZOOM_LARGEST) noexcept;

/// The radius in millimetres of the disc for a thing _radiusKilometers in true radius, at _zoom.
[[nodiscard]] double DiscRadiusMillimeters(double _radiusKilometers, double _zoom) noexcept;

/// What a mark answers a touch over: its disc, or half a target, whichever is larger (Interface.md 8.3).
[[nodiscard]] float HitRadiusPixels(float _discPixels, float _targetPixels) noexcept;

/// What a frame of the map asks of the screens round it.
struct MapResult
{
  double redrawAfterSimSeconds = LONGEST_REDRAW_SECONDS; // how much sim time may pass before it must be drawn again
  std::optional<MapSubject> chosen;                      // the player chose this on the map in this frame
  std::optional<CommonLogic::ForceId> openCard;          // "Open its card" was pressed for this contact
  bool starShown = false;                                // the star was drawn: its surface animates (ADR-043)
  bool moving = false;                                   // the system view still eases to where it was asked (Overhaul 2.19, M34)
  bool again = false; // the 3D system view: the selection tapped again, the view not moved since the tap that chose it (M15)
};

/// The map of beliefs (MvpPlan 3.10, S5.1, S5.2): Arden's orbits and bodies, the seat, the seat's
/// own forces along the plans it last heard of, and the tracks of its view in their four states.
/// It opens on one of the three fixed framings of S2.5; the wheel, a pinch and two buttons zoom it
/// freely from MAP_NARROWEST_VIEW_METERS to MAP_WIDEST_VIEW_METERS across, and a drag pans it.
/// Every mark has a 9 mm target; a touch that two or more targets hold opens a chooser that names
/// them, and the one chosen is described above the map.
///
/// In the redesign (Interface.md 8, S4.17) it follows the selection: Choose shows what another
/// screen chose, and the result says what the player chose here. One line names the chosen thing,
/// with "Details" and "Legend" in popovers; a cluster of small buttons at the map's right edge zooms,
/// cycles the framings, tilts and centres. On the desktop the line is above the map; on a tablet or a
/// phone it is a sheet at its foot.
class MapScreen
{
public:
  /// Draws the map of _feed in _area and handles the input of the frame. It reads the seat's view,
  /// where the seat is, the client's Arden and clock, and the names of the brief's forces, and
  /// nothing else (MvpPlan 3.5). Returns how many seconds of sim time may pass before it must be
  /// drawn again.
  MapResult Show(NeuronClient::Ui& _ui, const NeuronClient::Rect& _area, const SeatFeed& _feed);

  /// The next frame chooses _subject and frames it (Interface.md 8.1): the view keeps its width and
  /// moves to it when it is in view, and otherwise changes to the narrowest of the three framings
  /// that holds it. A group has no mark: its bodies are framed and nothing is chosen.
  void Choose(const MapSubject& _subject) noexcept
  {
    m_pendingChoice = _subject;
  }

  /// Where the labels were drawn on the last frame, for a test that none covers a mark.
  [[nodiscard]] std::span<const NeuronClient::Rect> PlacedLabels() const noexcept
  {
    return m_placedLabels;
  }
  /// Label exclusion bounds on the last frame, including planetary atmosphere and clearance.
  [[nodiscard]] std::span<const NeuronClient::Rect> MarkVisuals() const noexcept
  {
    return m_markVisuals;
  }

  /// Puts the map in the system screen's form (SA.8, D176, D178, ADR-040). _group, the home group, is
  /// drawn live; every other group is drawn faded, as last reported, and a far place off the map keeps
  /// a pointer at its edge. The labels are boxed, each with a line of what it is. The view widens no
  /// further than the inner system. The Ruler's Desk's toolbar, inspector, fixed framings, caption
  /// and controls are gone: the system screen draws its own and steers the map through the calls
  /// below. _outposts are the bodies of the player's bases, the home first; the seat docked at one is
  /// a "You" badge on it (D169).
  void SetHome(std::optional<CommonLogic::GroupId> _group, std::vector<CommonLogic::BodyId> _outposts = {})
  {
    m_home = _group;
    m_outposts = std::move(_outposts);
  }
  [[nodiscard]] std::optional<CommonLogic::GroupId> Home() const noexcept
  {
    return m_home;
  }

  /// The views of the framing menu (D178): the inner system, round the star out past the home group's
  /// orbit, and the home group framed whole.
  enum class HomeView : std::uint8_t
  {
    InnerSystem,
    HomeGroup
  };
  /// The next frame puts the view on _view.
  void FrameHome(HomeView _view) noexcept
  {
    m_pendingHomeView = _view;
  }
  /// The home view the map is on, or nothing once it has been zoomed or panned.
  [[nodiscard]] std::optional<HomeView> ShownHomeView() const noexcept
  {
    return m_homeView;
  }
  /// The next frame zooms by one step of the + and - buttons, in or out.
  void ZoomStep(bool _in) noexcept
  {
    m_pendingZoom = _in ? 1 : -1;
  }
  /// The next frame centres on the selected body, or the home group when none is.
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
  [[nodiscard]] std::optional<CommonLogic::BodyId> SelectedBody() const noexcept
  {
    if (m_pendingSelect.has_value())
    {
      return *m_pendingSelect < 0 ? std::nullopt
                                  : std::optional<CommonLogic::BodyId>{CommonLogic::BodyId{static_cast<std::uint16_t>(*m_pendingSelect)}};
    }
    if (m_selected.has_value() && m_selected->kind == MapMarkKind::Body)
    {
      return CommonLogic::BodyId{static_cast<std::uint16_t>(m_selected->index)};
    }
    return std::nullopt;
  }
  /// Opens the legend beside _anchor, a button the system screen drew.
  void OpenLegend(const NeuronClient::Rect& _anchor) noexcept
  {
    m_legendAnchor = _anchor;
    m_openLegend = true;
  }
  /// What one square of the grid was on the last frame: "0.25 AU · 2 min 5 s".
  [[nodiscard]] const std::wstring& GridLabel() const noexcept
  {
    return m_gridLabel;
  }
  /// Where the system screen draws over the map on this frame: a touch there is not the map's, and
  /// no label is placed under it.
  void SetCovered(std::vector<NeuronClient::Rect> _covered)
  {
    m_covered = std::move(_covered);
  }
  /// The view _view puts the map on at _timeSeconds, for a map of _viewport.
  [[nodiscard]] Framing HomeFraming(HomeView _view, const CommonLogic::StarSystem& _system, double _timeSeconds,
                                    NeuronClient::Size _viewport) const;
  /// The far places that stood at the edge of the map on the last frame, as pointers (D176).
  [[nodiscard]] std::span<const CommonLogic::BodyId> EdgePointers() const noexcept
  {
    return m_edgeBodies;
  }

  /// The next frame puts the view on _view, as the system screen's zoom asks (D100, ADR-037).
  void Place(const Framing& _view) noexcept
  {
    m_pendingView = _view;
  }

  /// The size of the map on the last frame, in pixels, inside the area it was given.
  [[nodiscard]] NeuronClient::Size Viewport() const noexcept
  {
    return m_viewport;
  }

  /// The next frame puts the view on _kind.
  void Frame(FramingKind _kind) noexcept
  {
    m_pendingFraming = _kind;
  }

  /// The fixed framing the view is on, or nothing once it has been zoomed or panned freely.
  [[nodiscard]] std::optional<FramingKind> Framed() const noexcept
  {
    return m_framing;
  }

  [[nodiscard]] const MapCamera& View() const noexcept
  {
    return m_camera;
  }

  /// The mark described above the map, if any.
  [[nodiscard]] std::optional<MapMark> Selected() const noexcept
  {
    return m_selected;
  }

  [[nodiscard]] std::optional<std::uint64_t> SelectedOrder() const noexcept
  {
    return m_selectedOrder;
  }

  /// The wall clock, in seconds, the star is drawn at (D189, ADR-043): its surface boils and its corona
  /// drifts as it rises. The map's owner holds it still when nothing has happened for a while.
  void SetStarClock(double _seconds) noexcept
  {
    m_starSeconds = _seconds;
  }

  /// Whether the chooser is open, and what it offers.
  [[nodiscard]] std::span<const MapMark> Choices() const noexcept
  {
    return m_choices;
  }

private:
  struct RouteTarget
  {
    NeuronClient::Point from;
    NeuronClient::Point to;
    std::optional<std::uint64_t> order;
    std::optional<CommonLogic::ForceId> force;
    std::optional<CommonLogic::ForceId> contact;
  };
  std::vector<RouteTarget> m_routeTargets;
  std::vector<std::uint64_t> m_commandChoices;
  NeuronClient::Ui::ListState m_commandChoiceList;
  void ShowTransit(NeuronClient::Ui& _ui, const NeuronClient::Rect& _area, const SeatFeed& _feed,
                   std::span<const MapTransmission> _transmissions, std::span<const MapJourney> _journeys);

  std::optional<CommonLogic::GroupId> m_home;
  double m_starSeconds = 0.0;
  std::vector<CommonLogic::BodyId> m_outposts;
  std::optional<HomeView> m_pendingHomeView;
  std::optional<HomeView> m_homeView;
  int m_pendingZoom = 0;
  bool m_pendingRecenter = false;
  std::optional<std::int32_t> m_pendingSelect; // -1 clears
  NeuronClient::Rect m_legendAnchor;
  bool m_openLegend = false;
  std::wstring m_gridLabel;
  std::vector<CommonLogic::BodyId> m_edgeBodies;
  std::vector<NeuronClient::Rect> m_covered;
  std::optional<Framing> m_pendingView;
  NeuronClient::Size m_viewport;
  bool m_oneColumn = false; // the map is on a phone's one column, as the last frame drew it (D199)
  std::optional<CommonLogic::GroupId> m_localGroup;
  bool m_frameLocal = false;
  bool m_fitActivity = false;
  bool m_showCommands = true;
  bool m_showShips = true;
  bool m_transitOpen = false;
  std::optional<std::uint64_t> m_selectedOrder;
  NeuronClient::Ui::ListState m_transitList;
  MapCamera m_camera;
  std::optional<FramingKind> m_pendingFraming;
  std::optional<FramingKind> m_framing;
  std::vector<MapMark> m_marks;   // as drawn on the last frame, which is what a touch is matched against
  std::vector<MapMark> m_choices; // the chooser is open while this holds anything
  std::optional<MapMark> m_selected;
  std::optional<MapSubject> m_pendingChoice;
  bool m_placed = false; // the first frame, which frames your own region, has been drawn
  std::vector<NeuronClient::Rect> m_placedLabels;
  std::vector<NeuronClient::Rect> m_markVisuals;
  NeuronClient::Point m_chooserAnchor; // where the touch that opened the chooser was
  bool m_panning = false;
};

} // namespace GameApp
