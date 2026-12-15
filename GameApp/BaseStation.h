#pragma once

#include "BaseArt.h"
#include "BaseModel.h"
#include "DrawList.h"
#include "Geometry.h"
#include "MeshView.h"
#include "ModelTable.h"
#include "Ui.h"

#include <array>
#include <cstdint>
#include <numbers>
#include <optional>
#include <vector>

namespace GameApp
{

// A base drawn as a station in orbit round its body (D296, D303, Design/3DPlan.md section 3), from the baked table's
// parts (D297, ADR-072). The station is assembled as Tools/StationModels/README.md section 4 places the parts: the
// keel always, the free sites' collars together above it, and each built module at its family's place, in the order
// from the keel to the mast: Depot, Shipyard, Habitat, Dock, Command, Lab, Array. The site a module stands on does not
// choose its place. A Mine and an Ice works stand on the body below and are not on the station (D296).

/// What a section of the spire is.
enum class StationSectionKind : std::uint8_t
{
  Keel,   // the lifter's berth and the reactor: always there, and no site's
  Collar, // a free site: an open ring where the station grows
  Module  // a built module, at its level
};

/// What a section is doing, as the station shows it in light (Design/3DPlan.md section 3, C-17, D207).
enum class StationState : std::uint8_t
{
  Standing, // a module lit, two lights a level; a free collar dark; the keel lit
  Planned,  // a collar whose site has a module queued that waits for a crew: the lamps' spill outlines it
  Rising,   // a new module going up on its site: drawn dark at its family's place, inside a frame of struts
  Upgrading // a standing module's next level going up: lit, inside a frame of struts
};

/// One section of a base's station, from its foot up. Heights are in metres along the spire.
struct StationSection
{
  StationSectionKind kind = StationSectionKind::Keel;
  StationState state = StationState::Standing;
  ModuleKind module = ModuleKind::Command; // a Module's family
  std::int32_t level = 0;                  // a Module's level, within what the table can make
  std::optional<std::uint32_t> site;       // the site it stands for; the keel has none
  float footMeters = 0.0f;
  float heightMeters = 0.0f;
  float coreMeters = 0.0f;  // the half-width of its body, where a callout's hairline ends
  float reachMeters = 0.0f; // how far any of its parts reaches from the axis, whichever way it is turned
};

/// A module that stands on the body below and not on the station: a Mine or an Ice works (D296).
struct SurfaceWork
{
  std::uint32_t site = 0;
  ModuleKind module = ModuleKind::Mine;
  std::int32_t level = 0;
  bool lit = true; // its lights are on: standing, its output not lost, and not going up
};

/// How far a base's lamps are lit while it recovers from a sack, until its output returns (D284).
inline constexpr float RECOVERY_LAMP_SHARE = 0.25f;

/// The station a base's snapshot makes, and the works below it.
struct StationPlan
{
  std::vector<StationSection> sections; // from the keel up
  std::vector<SurfaceWork> works;       // in the order of their sites
  float heightMeters = 0.0f;            // from the keel's foot to the top of the highest section
  float lampShare = 1.0f;               // how far its lit lamps are lit: RECOVERY_LAMP_SHARE while it recovers (D284)
};

/// Whether a module of _kind stands on the body below rather than on the station (D296).
[[nodiscard]] bool StandsOnSurface(ModuleKind _kind) noexcept;

/// The highest level of _kind the table can show (Tools/StationModels/README.md section 4): a higher level is drawn at
/// it. Nothing for a family the station does not carry.
[[nodiscard]] std::int32_t StationLevelOf(ModuleKind _kind, std::int32_t _level) noexcept;

/// The height a module of _kind at _level takes on the spire, by the README's table; 0 for what the station does not
/// carry.
[[nodiscard]] float ModuleHeightMeters(ModuleKind _kind, std::int32_t _level) noexcept;

/// The station of _base: the keel, a collar for each free site, and each built module at its family's place (D303).
/// A new module going up stands at its family's place too, Rising; one only queued leaves its site a collar, Planned;
/// a standing module whose next level goes up is Upgrading. A work on the surface is dark while its output is lost or
/// it goes up. While the base recovers from a sack its lamps are at RECOVERY_LAMP_SHARE (D284). The walls take no site
/// and are not a section.
[[nodiscard]] StationPlan PlanStation(const BaseSnapshot& _base);

/// The parts of _plan from _table, turned _turnRadians about the spire's axis (C-17): a standing module and the keel
/// lit at the plan's lamp share, a free collar dark, a planned collar outlined by its lamps' spill, a rising module dark
/// and an upgrading one lit, each of those two inside a build frame stretched to its height. A part the table lacks is
/// left out.
[[nodiscard]] std::vector<NeuronClient::MeshInstance> StationInstances(const NeuronClient::ModelTable& _table, const StationPlan& _plan,
                                                                       double _turnRadians);

/// The orbit the station is drawn in (Design/3DPlan.md section 3, D193): Cradle's radius and the station's height above
/// it, in metres. Every base is drawn at this geometry for now; a body of its own radius is C-20's.
inline constexpr double STATION_BODY_RADIUS_METERS = 1'700'000.0;
inline constexpr double STATION_ORBIT_HEIGHT_METERS = 200'000.0;
/// How far beyond the station a siege's raiders hold, in metres (C-17): past the reach of a station's guns and of the
/// Shield's field, close enough to strike it, at their true scale (D302).
inline constexpr double RAIDER_STANDOFF_METERS = 3'000.0;
/// The camera's field from the top of its own view to the bottom.
inline constexpr double STATION_FIELD_OF_VIEW_DEGREES = 20.0;
/// How high the star stands over the ground under the station, at the moment of its orbit its views are drawn at: the
/// arrival's moment (ARRIVAL_SUN_TOWARD), so that the base screen it hands over to is lit as it was. The map gives the
/// star's bearing (D189); the orbit, which passes into Cradle's shadow and out ten times a day, gives its height, which
/// the map's flat world cannot (Design/3DPlan.md section 3).
inline constexpr double STATION_STAR_ELEVATION_DEGREES = 20.0;

/// How far the station is turned about its axis at rest, so that its depth shows: the base screen's, and the arrival's,
/// which hands over to it (C-19).
inline constexpr double STATION_REST_RADIANS = 20.0 * std::numbers::pi / 180.0;

/// The station's light (ADR-072): the star, the fill from the ice below (StationIceFill), and what reaches every face, as
/// much as the planets' night side keeps (ADR-041). The star's is the light the body's ground is drawn in, so the hull and
/// the ice are seen at one exposure. A dark station is lit by the first two alone, reflected sunlight, and has no ambient
/// (C-19). They are authored as the screen shows them, and decoded to light where they enter the mesh pass (C-25).
inline constexpr std::array<float, 4> STATION_STAR_COLOR = {1.00f, 0.96f, 0.90f, 0.0f};
inline constexpr std::array<float, 4> STATION_AMBIENT = {0.035f, 0.035f, 0.04f, 0.0f};

/// The ice of Cradle as it is drawn (PlanetPS.hlsl's ice shell), its mean colour over the face of Cradle's disc lit full
/// on: what it gives back of the star's light, measured from the preview's mirror of the shader (ADR-072).
inline constexpr std::array<float, 3> ICE_MEAN_COLOR = {0.835f, 0.818f, 0.791f};
/// The light the ice below gives a face of normal n, as a share of what it gives a face looking straight down, is
/// 1 - LINEAR - SQUARE + LINEAR c + SQUARE c^2, c the cosine between n and straight down, never below 0: a fit to the
/// integral over the ice from 200 km up, which fills the cone out to the horizon 26.5 degrees below the level, to within
/// 0.015 (ADR-072).
inline constexpr float ICE_FILL_LINEAR = 0.507f;
inline constexpr float ICE_FILL_SQUARE = 0.219f;

/// The fill from the ice below, for the mesh pass (ADR-072): MeshScene's fillToward is straight down, its fourth part
/// ICE_FILL_LINEAR, and fillColor the light on a face looking straight down, its fourth part ICE_FILL_SQUARE. The ice
/// is lit as the ground under the station sees the star, _starToward in the world, and it fills (R / (R + h))^2 of a face
/// looking down's hemisphere; nothing while the star is below the level there.
struct StationFill
{
  std::array<float, 4> toward = {0.0f, -1.0f, 0.0f, ICE_FILL_LINEAR};
  std::array<float, 4> color = {0.0f, 0.0f, 0.0f, ICE_FILL_SQUARE};
};
[[nodiscard]] StationFill StationIceFill(const std::array<float, 4>& _starToward) noexcept;

/// _display's first three parts decoded from display values to light (NeuronClient::LinearFromDisplay), its fourth kept:
/// how a colour authored as the screen shows it enters the mesh pass, which lights in light (C-25, ADR-072).
[[nodiscard]] std::array<float, 4> LinearFromDisplay(const std::array<float, 4>& _display) noexcept;

/// The six materials the station's parts are drawn in, from the theme's colours (Ui.h), as the bench had them (ADR-072):
/// hull, panel, glass, lamp, truss and accent; decoded to light, so a face lit full shows the theme's colour (C-25).
[[nodiscard]] std::array<std::array<float, 4>, 6> StationMaterials(const NeuronClient::Theme& _theme) noexcept;

/// How far below the level the body's horizon lies, seen from the orbit: acos(R / (R + h)), 26.5 degrees for Cradle.
[[nodiscard]] double HorizonDepressionRadians() noexcept;
/// How far the camera looks down: the horizon's depression less half its field, so that the horizon lies on the foot of
/// the camera's own view, under the station, 16.5 degrees for Cradle.
[[nodiscard]] double StationPitchRadians() noexcept;

/// The camera of a base's station (Design/3DPlan.md section 3): it looks from near +Z, down by StationPitchRadians,
/// where the arms, the radiators and the booms are seen side on, and it frames the station in a box of the screen. The station's
/// axis stands in the middle of the box and its foot on the box's foot; it fills the box's height or its width,
/// whichever binds, and keeps that whichever way it is turned. The clip transform is the whole frame's, since the mesh
/// pass draws over the whole frame (ADR-072).
class StationCamera
{
public:
  StationCamera() = default;
  /// _plan framed in _box, a part of _frame, which is the whole frame the mesh pass draws into.
  StationCamera(const StationPlan& _plan, const NeuronClient::Rect& _box, const NeuronClient::Rect& _frame) noexcept;

  [[nodiscard]] const NeuronClient::ClipTransform& Clip() const noexcept
  {
    return m_clip;
  }
  /// Where the world point _point is drawn, in the frame's pixels.
  [[nodiscard]] NeuronClient::Point ScreenAt(const std::array<float, 3>& _point) const noexcept;
  /// A direction seen as right, up and toward the viewer, in the world: what the mesh pass's light is given in.
  [[nodiscard]] std::array<float, 4> WorldToward(const std::array<float, 3>& _seen) const noexcept;
  /// Where the body's horizon crosses the screen's column _x, in the frame's pixels: the edge of the cone of rays from
  /// the orbit that touch the body, which is a curve and not a circle on the screen.
  [[nodiscard]] float HorizonAt(float _x) const noexcept;
  /// Where the camera stands in the world.
  [[nodiscard]] const std::array<double, 3>& Eye() const noexcept
  {
    return m_eye;
  }
  /// How many pixels of the screen a radian is, at the middle of the view: the camera's focal length.
  [[nodiscard]] float FocalPixels() const noexcept;
  /// The world point seen at _screen, in the frame's pixels, _beyondMeters farther from the camera than the station's
  /// axis: where a raider standing off is placed to be seen there.
  [[nodiscard]] std::array<float, 3> WorldAt(NeuronClient::Point _screen, double _beyondMeters) const noexcept;
  /// The sky behind the station (D307): the camera's basis, gone _orbitRadians round the spire from its rest, as MeshTurned
  /// turns about Y, its focal length, and where its axis meets the screen. Its brightness is the caller's. A drag turns the
  /// station and not the camera, so the base screen passes 0 and its stars, like Hollin, the limb and the light, stay put;
  /// the orbit is for real camera motion, the glide to the Dock (C-18) and the arrival's free look (C-19).
  [[nodiscard]] StationSky Sky(double _orbitRadians) const noexcept;
  /// The body below as this camera sees it from the orbit, for its ground lit from its own normal (ADR-041).
  [[nodiscard]] NeuronClient::NearBodyView NearBody() const noexcept;
  /// The box the station stands in on the screen, at rest: its axis's foot and head, and the reach of its widest part.
  [[nodiscard]] const NeuronClient::Rect& Bounds() const noexcept
  {
    return m_bounds;
  }

private:
  NeuronClient::ClipTransform m_view = {}; // the camera's own, for the box alone
  NeuronClient::ClipTransform m_clip = {}; // the frame's
  NeuronClient::Rect m_bounds;
  std::array<double, 3> m_eye = {0.0, 0.0, 1.0};
  double m_distance = 1.0; // from the eye to the station's middle, along the view
  std::array<float, 3> m_right = {1.0f, 0.0f, 0.0f};
  std::array<float, 3> m_up = {0.0f, 1.0f, 0.0f};
  std::array<float, 3> m_toward = {0.0f, 0.0f, 1.0f};
  // The box's pixels from the camera's: x = m_centerX + m_scaleX * ndcX, y = m_footY - m_scaleY * (ndcY - m_footNdc).
  float m_centerX = 0.0f;
  float m_footY = 0.0f;
  float m_scaleX = 1.0f;
  float m_scaleY = 1.0f;
  float m_footNdc = 0.0f;
  NeuronClient::Point m_frameMiddle; // the middle of the frame, which is the viewport the sky is drawn on
};

/// The star as _camera sees it (right, up, toward the viewer): its bearing round the station from _bearing, a light as
/// the camera sees it, such as the map's (D189), and its height over the level STATION_STAR_ELEVATION_DEGREES.
[[nodiscard]] std::array<float, 3> StationStarSeen(const StationCamera& _camera, const std::array<float, 3>& _bearing) noexcept;

/// How the station turns under a drag and comes back to rest (Design/3DPlan.md section 3): a horizontal drag turns it
/// about its axis; let go, it holds its turn for STATION_HOLD_MILLISECONDS and then eases back over
/// STATION_EASE_MILLISECONDS. Without a clock it comes back at once. It changes nothing that can be tapped.
inline constexpr std::int64_t STATION_HOLD_MILLISECONDS = 3'000;
inline constexpr std::int64_t STATION_EASE_MILLISECONDS = 600;
/// Frames drawn after the station comes to rest, as the bench draws (ADR-072), before the screen stops asking.
inline constexpr std::uint32_t STATION_SETTLE_FRAMES = 4;
/// How often a frame is asked for while the station eases: the display's pace, as the system screen's glide.
inline constexpr std::int64_t STATION_FRAME_MILLISECONDS = 16;

class StationTurn
{
public:
  /// A drag of _radians while the finger is down.
  void Drag(double _radians) noexcept;
  /// The finger lifted at _nowMilliseconds, or at a moment not known.
  void Release(std::optional<std::int64_t> _nowMilliseconds) noexcept;
  /// Moves the ease on to _nowMilliseconds.
  void Advance(std::optional<std::int64_t> _nowMilliseconds) noexcept;

  /// How far the station is turned from its rest.
  [[nodiscard]] double Radians() const noexcept
  {
    return m_radians;
  }
  [[nodiscard]] bool Dragging() const noexcept
  {
    return m_dragging;
  }
  /// When the next frame is due, in milliseconds from _nowMilliseconds: soon while it eases or settles, at the end of the
  /// hold while it holds, and nothing once it rests.
  [[nodiscard]] std::optional<std::int64_t> NextFrameMilliseconds(std::optional<std::int64_t> _nowMilliseconds) noexcept;

private:
  double m_radians = 0.0;
  double m_releasedRadians = 0.0;
  bool m_dragging = false;
  std::optional<std::int64_t> m_releasedAt;
  std::uint32_t m_settleLeft = 0;
};

} // namespace GameApp
