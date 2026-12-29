#pragma once

#include "BaseArt.h"
#include "BaseModel.h"
#include "DrawList.h"
#include "Geometry.h"
#include "MeshLights.h"
#include "MeshView.h"
#include "ModelTable.h"
#include "ShipKind.h"
#include "StationParts.h"
#include "Ui.h"

#include <array>
#include <cstdint>
#include <limits>
#include <numbers>
#include <optional>
#include <span>
#include <vector>

namespace GameApp
{
// A base drawn as a station in orbit round its body (D296, D303, Design/Game/Station.md section 3), from the baked table's
// parts (D297, ADR-072). The station is assembled as Tools/StationModels/README.md section 4 places the parts: the
// keel always, the free sites' collars together above it, and each built module at its family's place, in the order
// from the keel to the mast: Depot, Shipyard, Habitat, Dock, Command, Lab, Array. The site a module stands on does not
// choose its place. A Mine and an Ice works stand on the body below and are not on the station (D296).

/// What a section of the spire is.
enum class StationSectionKind : std::uint8_t
{
  Keel,   // the lifter's berth and the reactor: always there, and no site's
  Collar, // a free site: a length of spine with six stub arms, where the station grows
  Module  // a built module, at its level
};

/// What a section is doing, as the station shows it in light (Design/Game/Station.md section 3, C-17, D207).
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
/// The orbit a station is drawn in (Design/Game/Station.md section 3, D193): Cradle's radius and the station's height above
/// it, in metres. Another base's station stands over its own body's radius (C-20); neither the rules nor the design give
/// a base its own orbit's height, so every station is drawn this high above its body.
inline constexpr double STATION_BODY_RADIUS_METERS = 1'700'000.0;
inline constexpr double STATION_ORBIT_HEIGHT_METERS = 200'000.0;

/// A place on a part along the spire's axis: how far up it stands from the part's foot, and how far it turns about the
/// axis, right-handed, in degrees.
struct StationMark
{
  float heightMeters = 0.0f;
  double turnDegrees = 0.0;
};

/// The station's geometry, read from the parts' files (ADR-077, D318): each stacking part's Top, the height it takes on the
/// spire and the turn from one of it to the next where it repeats; the sockets a part carries another on; and where ships
/// stand. The values here are the seed's, which the files were written with: a loaded table names every one of them, since
/// the loader refuses a file that lacks one (STATION_REQUIRED_NODES), so only a table made by hand, or none, falls back.
struct StationGeometry
{
  StationMark keelTop = {44.0f, 0.0};
  StationMark collarTop = {14.0f, 0.0};
  StationMark buildFrameTop = {20.0f, 0.0}; // the frame as made, stretched to the section it stands round
  // No turn since D357, where the seed had 60 degrees: a Depot's tanks stand in two columns.
  StationMark depotTierTop = {20.0f, 0.0};
  std::array<StationMark, 2> depotTanks = {{{0.0f, 0.0}, {0.0f, 180.0}}}; // a tier's first and second tank
  StationMark shipyardEndTop = {3.0f, 0.0};
  StationMark shipyardBayTop = {42.0f, 0.0};
  StationMark habitatRingTop = {13.0f, 0.0};
  StationMark dockHubTop = {12.0f, 0.0};
  StationMark dockArm = {0.0f, 0.0}; // where a hub carries its arm
  StationMark commandCoreTop = {36.0f, 0.0};
  StationMark commandDeckTop = {12.0f, 0.0};
  StationMark commandCapTop = {8.0f, 0.0};
  StationMark labCoreTop = {24.0f, 0.0};
  std::array<StationMark, 3> labBooms = {{{6.5f, 0.0}, {12.0f, 180.0}, {17.5f, 0.0}}}; // where the drum carries its booms
  StationMark arrayMastTop = {24.0f, 90.0};
  StationMark arrayTipTop = {40.0f, 0.0};
  std::array<float, 3> lock = {0.0f, 15.0f, 36.0f};    // Command's lock, in its core's space: the middle of its face, toward +Z
  std::array<float, 3> berth = {55.0f, 6.0f, 0.0f};    // a Dock arm's berth, in the arm's space: a waiting ship's tail
  std::array<float, 3> berthNose = {1.0f, 0.0f, 0.0f}; // the way a ship at the berth points, unit length
};
/// How far the seat's ship's centre stands out from Command's lock, its belly on the face, in metres.
inline constexpr float SEAT_SHIP_OUT_METERS = 2.4f;

/// The geometry _table names; the seed's where it names none, or there is no table. A point's turn is read from its -Z,
/// to the whole degree where it is within a ten-thousandth of one, so that a turn held in singles reads as it was set.
[[nodiscard]] StationGeometry StationGeometryOf(const NeuronClient::ModelTable* _table) noexcept;

/// The base screen's leaning view, where the screen is wide enough for it (D455): the camera looks down close to the
/// body's horizon and is rolled about its line of sight, so that the station, which stands upright on the body's vertical
/// (D303), crosses the frame from the lower left to the upper right over the ground.
struct StationLean
{
  double aboveHorizonRadians = 0.0; // how far over the body's horizon the camera's axis points
  double rollRadians = 0.0;         // its roll about the axis; below 0 the station's head leans to the right
  double fieldRadians = 0.0;        // its field, from the top of its own view to the bottom
};
inline constexpr StationLean STATION_LEAN = {0.5 * std::numbers::pi / 180.0, -30.0 * std::numbers::pi / 180.0,
                                             28.0 * std::numbers::pi / 180.0};

struct StationPlan
{
  std::vector<StationSection> sections;                   // from the keel up
  std::vector<SurfaceWork> works;                         // in the order of their sites
  float heightMeters = 0.0f;                              // from the keel's foot to the top of the highest section
  float lampShare = 1.0f;                                 // how far its lit lamps are lit: RECOVERY_LAMP_SHARE while it recovers (D284)
  double bodyRadiusMeters = STATION_BODY_RADIUS_METERS;   // the body under it (C-20)
  double orbitHeightMeters = STATION_ORBIT_HEIGHT_METERS; // its orbit's height above that body
  std::optional<double> pitchRadians; // how far its camera looks down, where a screen has chosen it (StationPitchOnLine)
  std::optional<StationLean> lean;    // the camera's leaning view, where a screen has chosen it; it then sets the pitch
  StationGeometry geometry;           // the parts' Tops, sockets and points it was planned by
};

/// Whether a module of _kind stands on the body below rather than on the station (D296).
[[nodiscard]] bool StandsOnSurface(ModuleKind _kind) noexcept;

/// The highest level of _kind the table can show (Tools/StationModels/README.md section 4): a higher level is drawn at
/// it. Nothing for a family the station does not carry.
[[nodiscard]] std::int32_t StationLevelOf(ModuleKind _kind, std::int32_t _level) noexcept;

/// The height a module of _kind at _level takes on the spire: the sum of its parts' Tops as README section 4 stacks them
/// (D318); 0 for what the station does not carry.
[[nodiscard]] float ModuleHeightMeters(ModuleKind _kind, std::int32_t _level, const StationGeometry& _geometry) noexcept;

/// The station of _base: the keel, a collar for each free site, and each built module at its family's place (D303).
/// A new module going up stands at its family's place too, Rising; one only queued leaves its site a collar, Planned;
/// a standing module whose next level goes up is Upgrading. A work on the surface is dark while its output is lost or
/// it goes up. While the base recovers from a sack its lamps are at RECOVERY_LAMP_SHARE (D284). The walls take no site
/// and are not a section.
/// Every height is from _geometry's Tops, which the plan keeps.
[[nodiscard]] StationPlan PlanStation(const BaseSnapshot& _base, const StationGeometry& _geometry);

/// The parts of _plan from _table, turned _turnRadians about the spire's axis (C-17): a standing module and the keel
/// lit at the plan's lamp share, a free collar dark, a planned collar outlined by its lamps' spill, a rising module dark
/// and an upgrading one lit, each of those two inside a build frame stretched to its height. A part the table lacks is
/// left out.
[[nodiscard]] std::vector<NeuronClient::MeshInstance> StationInstances(const NeuronClient::ModelTable& _table, const StationPlan& _plan,
                                                                       double _turnRadians);

/// A ship waiting at the station (C-18, Design/Game/Station.md section 4): one of the base's own, docked here, or the trader's
/// while it calls (D125), which is never sent. The seat's own ship is not one: it stands at Command's lock.
struct StationShip
{
  std::uint32_t ship = 0; // the universe's index, which a SendShip order names
  CommonLogic::ShipKind kind = CommonLogic::ShipKind::Survey;
  std::uint32_t slot = 0; // its place in the order PlaceShips fills; a ship keeps its slot while it waits
};

/// Where a ship waits on the station, before the station is turned, and the ways it leaves: it backs off its berth along
/// away, and its drive takes it along nose.
struct ShipBerth
{
  std::uint32_t ship = 0;
  CommonLogic::ShipKind kind = CommonLogic::ShipKind::Survey;
  std::uint32_t slot = 0;
  NeuronClient::StationPart hull = NeuronClient::StationPart::SurveyShip;
  NeuronClient::MeshTransform world = {};
  std::array<float, 3> away = {1.0f, 0.0f, 0.0f};
  std::array<float, 3> nose = {1.0f, 0.0f, 0.0f};
};

/// The hull of a kind of ship in the baked table (Tools/StationModels/README.md section 5).
[[nodiscard]] NeuronClient::StationPart HullOf(CommonLogic::ShipKind _kind) noexcept;

/// A hull's size, in metres, as the baked table makes it: its length along its nose, and its half-width and half-height
/// across it (README section 5).
struct HullSize
{
  float lengthMeters = 0.0f;
  float halfWidthMeters = 0.0f;
  float halfHeightMeters = 0.0f;
};
[[nodiscard]] HullSize HullSizeOf(NeuronClient::StationPart _hull) noexcept;

/// Where _ships wait on the station of _plan, each at its true scale (D302, README section 4), by its slot, so that a
/// ship keeps its place whoever leaves: the first slots one at each of the Dock's arms, the topmost first, its tail at
/// the arm's berth and its nose out; the next two Command's berths (D97), along the lock's face to either side of the
/// seat's ship, nose out to its side; and the rest in line beyond the arms' ships, an arm at a time,
/// SHIP_LINE_PITCH_METERS apart. Without a Dock every ship waits at Command, each pair further out from the face.
/// Without Command or a Dock there is no berth, and none is placed.
inline constexpr float SHIP_LINE_PITCH_METERS = 130.0f;
[[nodiscard]] std::vector<ShipBerth> PlaceShips(const StationPlan& _plan, std::span<const StationShip> _ships);

/// The slot a ship of _kind takes as it comes to the station of _plan, where _waiting keep theirs: the first one free, in
/// PlaceShips' order, that no hull crosses. Two arms on one side of the Dock stand two hubs apart, so a ship clears the
/// ship beside it, on the next arm of its side and as far out in line, only where their two half-heights together are
/// under that: a Settler beside nothing but a Freighter, and so it waits in line where no arm is clear. Command's berths
/// take neither a Settler nor the Trader while there is a Dock: the one is as long as two of Command's faces, the other is
/// lost against Command's wall. Without a Dock Command's face is the only berth, and the first slot free is taken. It is
/// the view's rule: the simulation holds how many berths there are and not which ship is at which (D97).
[[nodiscard]] std::uint32_t BerthSlotFor(const StationPlan& _plan, std::span<const StationShip> _waiting, CommonLogic::ShipKind _kind);

/// What the Dock's shot frames of its ships (C-18): every arm's first place and Command's two, each as the longest hull,
/// so that the view at the Dock does not move as ships come and go; and any of _ships waiting beyond them, in line.
[[nodiscard]] std::vector<ShipBerth> FramedBerths(const StationPlan& _plan, std::span<const ShipBerth> _ships);

/// The drum round the station's axis that ships sweep whichever way it is turned: how far they reach from the axis,
/// and their lowest and highest points along it, in metres.
struct StationReach
{
  float reachMeters = 0.0f;
  float footMeters = 0.0f;
  float headMeters = 0.0f;
};
/// The drum _ships take together; nothing without a ship.
[[nodiscard]] std::optional<StationReach> ShipsReach(std::span<const ShipBerth> _ships);

/// Where the seat's own ship stands while the seat is docked here (README section 4): at Command's lock, nose up the
/// spire and belly to the lock. Nothing without Command.
[[nodiscard]] std::optional<NeuronClient::MeshTransform> SeatShipAt(const StationPlan& _plan);

/// How a ship leaves its berth (Design/Game/Station.md section 4, D193): it backs off on its thrusters at
/// SHIP_BACK_OFF_MILLI_G for SHIP_BACK_OFF_SECONDS, then its drive takes it along its nose at its kind's thrust
/// (ShipThrustMilliG), each at constant thrust. The screen shows it SHIP_LEAVE_TIME_SCALE times faster than it
/// happens, so the whole of it takes SHIP_LEAVE_SECONDS; then the map has it. No plume or beam is drawn: there is
/// nothing in a vacuum for one to light. A ship arriving does the same backwards.
inline constexpr double SHIP_BACK_OFF_MILLI_G = 20.0;
inline constexpr double SHIP_BACK_OFF_SECONDS = 2.0;
inline constexpr double SHIP_LEAVE_SECONDS = 5.0;
inline constexpr double SHIP_LEAVE_TIME_SCALE = 12.0;
/// Where _berth's ship is, on the unturned station, _seconds of the screen's clock after it began to leave.
[[nodiscard]] NeuronClient::MeshTransform LeavingBerth(const ShipBerth& _berth, double _seconds) noexcept;
/// How long a ship's back-off on its thrusters lasts on the screen's clock: its true time, sped up as the leaving is.
inline constexpr double SHIP_BACK_OFF_SCREEN_SECONDS = SHIP_BACK_OFF_SECONDS / SHIP_LEAVE_TIME_SCALE;

/// A ship leaving its berth or arriving at it, as the base view lets the player hear it on a frame (D329): where it is
/// drawn, whether its drive or its thrusters move it, and its berth.
struct HeardShipMove
{
  std::uint64_t key = 0; // the same move from one frame to the next
  std::array<double, 3> place = {0.0, 0.0, 0.0};
  bool drive = false; // beyond its back-off: its drive, else its thrusters
  bool arriving = false;
  std::array<double, 3> berth = {0.0, 0.0, 0.0};
};

/// A strike on the Shield, where it landed and when, on the screen's clock.
struct HeardStrike
{
  std::int64_t atMilliseconds = 0;
  std::array<double, 3> place = {0.0, 0.0, 0.0};
};

/// What the base view lets the player hear on a frame (D329, ADR-082), in the world its camera sees, the station turned:
/// the ear is the camera; the ships leaving and arriving are heard from where they are drawn, and a strike on the Shield
/// from where it lands. It reads only what the view draws.
struct BaseHearing
{
  std::array<double, 3> ear = {0.0, 0.0, 0.0};
  std::array<double, 3> earForward = {0.0, 0.0, -1.0};
  std::array<double, 3> earUp = {0.0, 1.0, 0.0};
  std::vector<HeardShipMove> moves;
  std::optional<HeardStrike> strike;
};

/// What the camera frames at the Dock (C-18, D302): the point on the axis it looks at, and how far the ships and the
/// section they wait at reach from it across the view and up it, as the camera at the Dock sees them.
struct StationShot
{
  std::array<float, 3> target = {};
  float halfWidthMeters = 1.0f;
  float halfHeightMeters = 1.0f;
};

/// The camera on its way to the Dock (C-18, D302): share 0 at rest, 1 at the Dock, already eased. The camera moves, as
/// a camera does: it goes in toward the shot and round the spire by DOCK_ORBIT_RADIANS times the share, and keeps its
/// focal length, so the stars and every other direction turn with the orbit alone. At the Dock the arms are seen three
/// quarters on, so each hull shows its nose and a flank, and a ship's true length takes less of the width: the camera
/// goes round against the station's turn at rest, so the arms stand about 45 degrees from the screen's plane.
inline constexpr double DOCK_ORBIT_RADIANS = -0.4;

/// The Dock's shot, round _berths and the section they wait at, the Dock or Command without one, on the station turned
/// _turnRadians, seen from the camera gone DOCK_ORBIT_RADIANS round.
[[nodiscard]] StationShot DockShot(const StationPlan& _plan, std::span<const ShipBerth> _berths, double _turnRadians);
struct StationGlide
{
  StationShot shot;
  float share = 0.0f;
  NeuronClient::Rect room; // what of the frame the shot may fill: wider than the station's box, since its ships reach out
};

/// How far beyond the station a siege's raiders hold, in metres (C-17), at their true scale (D302): beyond the Shield's
/// field, and near enough for each hull to be read as a ship beside the spire, by the owner's choice of 18 December
/// 2026 (D358).
inline constexpr double RAIDER_STANDOFF_METERS = 750.0;
/// The camera's field from the top of its own view to the bottom.
inline constexpr double STATION_FIELD_OF_VIEW_DEGREES = 20.0;
/// How high the star stands over the ground under the station, at the moment of its orbit its views are drawn at: the
/// arrival's moment (ARRIVAL_SUN_TOWARD), so that the base screen it hands over to is lit as it was. The map gives the
/// star's bearing (D189); the orbit, which passes into Cradle's shadow and out ten times a day, gives its height, which
/// the map's flat world cannot (Design/Game/Station.md section 3).
inline constexpr double STATION_STAR_ELEVATION_DEGREES = 20.0;

/// How far the station is turned about its axis at rest, so that its depth shows: the base screen's, and the arrival's,
/// which hands over to it (C-19).
inline constexpr double STATION_REST_RADIANS = 20.0 * std::numbers::pi / 180.0;
/// The same in the leaning view (D455), whose camera looks from higher up.
inline constexpr double STATION_LEAN_REST_RADIANS = 35.0 * std::numbers::pi / 180.0;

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

/// The Sun's illuminance at one astronomical unit, outside any air: the solar illuminance constant, 128,000 lux (ADR-078).
inline constexpr double SOLAR_ILLUMINANCE_AT_ONE_AU_LUX = 128'000.0;

/// The star's illuminance at the station, in lux (ADR-078, D193): Valen is the Sun's twin (D199) and Cradle goes with
/// Hollin, CommonLogic::HOLLIN_ORBIT_RADIUS_AU from it, so the Sun's constant over the square of that distance, some 1.35
/// per cent of it. Cradle's own orbit round Hollin, 0.013 AU across, moves it by less than a per cent and is left out.
[[nodiscard]] double StationStarLux() noexcept;

/// The scale of the lamps' lights against the star (ADR-078): a lux is the share of the scene's star light, by its
/// luminance, that one lux is of StationStarLux, so that a lamp of I candela at d metres lights a face as I / d² lux would
/// beside the star; and a light reaches to NeuronClient::MESH_LIGHT_REACH_SHARE of the star's illuminance.
[[nodiscard]] NeuronClient::MeshLightScale StationLightScale() noexcept;

/// A station's lamps' lights, in the space its instances are given in, and which of them light each part (ADR-078).
struct StationLights
{
  std::vector<NeuronClient::MeshLight> lights;
  NeuronClient::MeshLightAssignment assignment;
};
/// The lights of _instances' lit parts at StationLightScale, and after them _more, lights that are no part's lamp; each
/// instance given its lights in turn.
[[nodiscard]] StationLights LightStation(const NeuronClient::ModelTable& _table, std::span<NeuronClient::MeshInstance> _instances,
                                         std::span<const NeuronClient::MeshLight> _more = {});

/// _display's first three parts decoded from display values to light (NeuronClient::LinearFromDisplay), its fourth kept:
/// how a colour authored as the screen shows it enters the mesh pass, which lights in light (C-25, ADR-072).
[[nodiscard]] std::array<float, 4> LinearFromDisplay(const std::array<float, 4>& _display) noexcept;

/// How far below the level the body's horizon lies, seen from the orbit: acos(R / (R + h)), 26.5 degrees for Cradle, and
/// for _plan's body and orbit (C-20): 22.2 degrees for Veil and 31.0 for Marrow at 200 km.
[[nodiscard]] double HorizonDepressionRadians() noexcept;
[[nodiscard]] double HorizonDepressionRadians(const StationPlan& _plan) noexcept;
/// How far the camera looks down: the horizon's depression less half its field, so that the horizon lies on the foot of
/// the camera's own view, under the station, 16.5 degrees for Cradle; or _plan's own pitch, where a screen has chosen it;
/// or its leaning view's, just over the horizon.
[[nodiscard]] double StationPitchRadians() noexcept;
[[nodiscard]] double StationPitchRadians(const StationPlan& _plan) noexcept;

/// Where a station stands in the map's world (C-20, ADR-050): the moment of its orbit the views are drawn at, fixed to the
/// star. Its own axes in the map's world, y straight up from the body's centre through it, z toward where the map's
/// camera stood, and the direction from the body to the star. The map's glide onto the body ends on its disc, and the
/// station is on that disc's limb, 200 km up, at the point where the star stands STATION_STAR_ELEVATION_DEGREES over the
/// level, the one of the two nearer the top of the disc.
struct StationFrame
{
  std::array<float, 3> x = {1.0f, 0.0f, 0.0f};
  std::array<float, 3> y = {0.0f, 1.0f, 0.0f};
  std::array<float, 3> z = {0.0f, 0.0f, 1.0f};
  std::array<float, 3> star = {0.0f, 0.0f, 1.0f};

  /// A direction of the map's world in the station's own axes, and back.
  [[nodiscard]] std::array<float, 3> Local(const std::array<float, 3>& _world) const noexcept;
  [[nodiscard]] std::array<float, 3> World(const std::array<float, 3>& _local) const noexcept;
};

/// The frame of the station on the limb of a body the map sees with its camera's _right, _up and _toward, in the map's
/// world, the star along _star from the body. Where the star stands too near the line of sight for any point of the
/// limb to see it at STATION_STAR_ELEVATION_DEGREES, the point that sees it highest; with the star straight along the
/// line of sight, the top of the disc.
[[nodiscard]] StationFrame StationFrameOn(const std::array<float, 3>& _right, const std::array<float, 3>& _up,
                                          const std::array<float, 3>& _toward, const std::array<float, 3>& _star) noexcept;

/// The map's view of a body as a glide onto it ends, and how far the camera has come from it toward the station (C-20):
/// the map's camera's axes in the station's own frame, its focal length, where its axis meets the screen, and the body's
/// disc as the map draws it, in the frame's pixels. Share 0 is the map's view, 1 the station's at rest.
struct StationApproach
{
  std::array<float, 3> right = {1.0f, 0.0f, 0.0f};
  std::array<float, 3> up = {0.0f, 1.0f, 0.0f};
  std::array<float, 3> toward = {0.0f, 0.0f, 1.0f};
  float focalPixels = 1.0f;
  NeuronClient::Point axis;
  NeuronClient::Point body;
  float bodyRadiusPixels = 1.0f;
  float share = 0.0f;
};

/// The map's view of a body as a glide onto it ends, in the map's world and the frame's pixels (C-20): its camera's
/// axes, focal length and where its axis meets the screen, and the body's disc as the map draws it, with its halo where
/// it has air. Share is how far the camera has come from it toward the station: 0 the map's view, 1 the station's rest.
struct MapHandoff
{
  std::array<float, 3> right = {1.0f, 0.0f, 0.0f};
  std::array<float, 3> up = {0.0f, 1.0f, 0.0f};
  std::array<float, 3> toward = {0.0f, 0.0f, 1.0f};
  float focalPixels = 1.0f;
  NeuronClient::Point axis;
  NeuronClient::Point body;
  float bodyRadiusPixels = 1.0f;
  NeuronClient::ViewBasis bodyBasis;                    // the camera's axes in the body's own frame, which its surface is laid on
  std::array<float, 3> light = {0.0f, 0.0f, 1.0f};      // the star as the camera sees it: right, up and toward the viewer
  std::array<float, 3> star = {0.0f, 0.0f, 1.0f};       // toward the star from the body, in the map's world
  std::array<float, 4> tint = {1.0f, 1.0f, 1.0f, 1.0f}; // the disc's, as the map fades a far place
  std::array<float, 4> halo = {0.0f, 0.0f, 0.0f, 0.0f}; // its air's glow, none without
  float haloScale = 1.0f;                               // the glow's radius over the disc's
  double mapLogScale = 0.0;                             // the map's pose the glide leaves, ln of its metres a millimetre
  double poseLogScale = 0.0;                            // and the body's pose it ends on
  float share = 0.0f;
};

/// The approach's profile (C-20): the eye's log-distance from the station, ln(1 + d / D) with D its distance at rest, comes
/// down from _logSpan at the start to 0 at rest as (1 - u)^a of the approach's time u: fast while far, slowing to rest
/// as it comes near. a is 2, or more where the log-distance is long, so that the station is a tenth of its rest size by
/// APPROACH_TENTH_SHARE of the time and grows to it over the rest.
inline constexpr double APPROACH_TENTH_SHARE = 0.6;
/// How far the camera stands from a station's middle at rest, where the screen has not drawn it yet: a Command 1 station
/// on a tablet's Outpost tab. The approach's speed is matched by its logarithm, so a guess off by half moves it by 6%.
inline constexpr double STATION_REST_DISTANCE_GUESS_METERS = 1'000.0;
[[nodiscard]] double ApproachExponent(double _logSpan) noexcept;
[[nodiscard]] double ApproachLogLeft(double _share, double _logSpan) noexcept;
/// How fast the log-distance falls as the approach starts, per the approach's whole time: the map's leg ends at this
/// speed, so the glide does not stop at the switch.
[[nodiscard]] double ApproachStartSpeed(double _logSpan) noexcept;
/// The approach's log-distance for _handoff's view of a body of _bodyRadiusMeters, and a station whose camera stands
/// _restDistanceMeters from its middle at rest: the eye starts where the true sphere shows at the disc's drawn size.
[[nodiscard]] double ApproachLogSpanOf(const MapHandoff& _handoff, double _bodyRadiusMeters, double _restDistanceMeters) noexcept;

/// The camera of a base's station (Design/Game/Station.md section 3): it looks from near +Z, down by StationPitchRadians,
/// where the arms, the radiators and the booms are seen side on, and it frames the station in a box of the screen. The station's
/// axis stands in the middle of the box and its foot on the box's foot; it fills the box's height or its width,
/// whichever binds, and keeps that whichever way it is turned. The clip transform is the whole frame's, since the mesh
/// pass draws over the whole frame (ADR-072). In a plan's leaning view (D455) the camera is rolled, and the station's
/// outline as it is then seen stands in the middle of the box, filling it as far as it can both ways.
class StationCamera
{
public:
  StationCamera() = default;
  /// _plan framed in _box, a part of _frame, which is the whole frame the mesh pass draws into. With _ships, the drum the
  /// ships waiting at it sweep is framed with it (C-18), so that they never reach over what stands beside the box;
  /// without, the station alone.
  StationCamera(const StationPlan& _plan, const NeuronClient::Rect& _box, const NeuronClient::Rect& _frame,
                std::optional<StationReach> _ships = std::nullopt) noexcept;
  /// The same, gone _glide's share of the way to the Dock: the station's middle's pixel now shows the shot's middle,
  /// and the shot fills the glide's room round it at the end.
  StationCamera(const StationPlan& _plan, const NeuronClient::Rect& _box, const NeuronClient::Rect& _frame,
                std::optional<StationReach> _ships, const StationGlide& _glide) noexcept;
  /// The same, on its approach from the map's view (C-20): the eye comes in from where the body's disc is seen as the map
  /// draws it to the station's rest, closing by the same factor each moment, and the camera turns from the map's axes
  /// to the rest's and its focal length and axis go from the map's to the rest's. At share 1 it is the rest camera.
  StationCamera(const StationPlan& _plan, const NeuronClient::Rect& _box, const NeuronClient::Rect& _frame,
                std::optional<StationReach> _ships, const StationApproach& _approach) noexcept;

  [[nodiscard]] const NeuronClient::ClipTransform& Clip() const noexcept
  {
    return m_clip;
  }
  /// Where the world point _point is drawn, in the frame's pixels.
  [[nodiscard]] NeuronClient::Point ScreenAt(const std::array<float, 3>& _point) const noexcept;
  /// A direction seen as right, up and toward the viewer, in the world: what the mesh pass's light is given in.
  [[nodiscard]] std::array<float, 4> WorldToward(const std::array<float, 3>& _seen) const noexcept;
  /// A direction of the world as this camera sees it: right, up and toward the viewer.
  [[nodiscard]] std::array<float, 3> SeenToward(const std::array<float, 4>& _world) const noexcept;
  /// The direction of the ray through the frame's pixel _screen, in the world, of unit length.
  [[nodiscard]] std::array<float, 3> RayAt(NeuronClient::Point _screen) const noexcept;
  /// Where the body's horizon crosses the screen's column _x, in the frame's pixels: the edge of the cone of rays from
  /// the orbit that touch the body, which is a curve and not a circle on the screen.
  [[nodiscard]] float HorizonAt(float _x) const noexcept;
  /// Where the camera stands in the world.
  [[nodiscard]] const std::array<double, 3>& Eye() const noexcept
  {
    return m_eye;
  }
  /// How far the eye stands from the station's middle, in metres.
  [[nodiscard]] double Distance() const noexcept
  {
    return m_distance;
  }
  /// How many pixels of the screen a radian is, at the middle of the view: the camera's focal length.
  [[nodiscard]] float FocalPixels() const noexcept;
  /// The world point seen at _screen, in the frame's pixels, _beyondMeters farther from the camera than the station's
  /// axis: where a raider standing off is placed to be seen there.
  [[nodiscard]] std::array<float, 3> WorldAt(NeuronClient::Point _screen, double _beyondMeters) const noexcept;
  /// The sky behind the station (D307): the camera's basis, gone _orbitRadians round the spire from its rest, as MeshTurned
  /// turns about Y, its focal length, and where its axis meets the screen. Its brightness is the caller's. A drag turns the
  /// station and not the camera, so the base screen passes 0 and its stars, like Hollin, the limb and the light, stay put;
  /// the orbit is for real camera motion, the glide to the Dock (C-18) and the arrival's free look (C-19). A camera on
  /// its glide has its orbit already: Sky(0) is its sky.
  [[nodiscard]] StationSky Sky(double _orbitRadians) const noexcept;
  /// The body below as this camera sees it from the orbit, for its ground lit from its own normal (ADR-041).
  [[nodiscard]] NeuronClient::NearBodyView NearBody() const noexcept;
  /// The body's centre in the station's own frame, in metres: straight down from the station's foot.
  [[nodiscard]] std::array<double, 3> BodyCenter() const noexcept;
  /// The box the station stands in on the screen, at rest: its axis's foot and head, and the reach of its widest part.
  [[nodiscard]] const NeuronClient::Rect& Bounds() const noexcept
  {
    return m_bounds;
  }

private:
  /// How far up or down the view the body's limb crosses the camera's axis, as a tangent, from this eye.
  [[nodiscard]] double LimbTangent() const noexcept;
  /// The frame's clip from the camera's own, by the box's scale.
  void FrameClip() noexcept;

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
  NeuronClient::Rect m_frame;
  double m_aspect = 1.0;
  double m_pitch = 0.0;                                                      // how far the camera looks down at rest
  double m_field = STATION_FIELD_OF_VIEW_DEGREES * std::numbers::pi / 180.0; // from the top of its own view to the bottom
  bool m_approaching = false;                                                // on its approach from the map (C-20)
  double m_around = 1.0;                              // the station's reach round its middle, which the near and far planes keep
  double m_bodyRadius = STATION_BODY_RADIUS_METERS;   // the body under the station (C-20)
  double m_orbitHeight = STATION_ORBIT_HEIGHT_METERS; // and the station's height above it
};

/// The pitch that puts the horizon, where it crosses the station's axis, on the line Cradle's station at the start puts
/// it on in the same box (C-20, ADR-047): the keel, three free collars and Command 1, over Cradle, at the pitch
/// StationPitchRadians gives. A taller or shorter station, or one over another body, is framed in the box as before and
/// looks down by more or less, so that every station keeps the same strip of its body's limb under it. The horizon's
/// depression is still the orbit's, so the limb's curve and its light do not change; the pitch is the camera's choice.
/// Cradle's start gets StationPitchRadians() itself. Where no pitch in reach puts the horizon on the line, the nearest.
/// A line below _lowest, as in a box that binds the station by its width, is taken as _lowest, so the limb stays in view.
[[nodiscard]] double StationPitchOnLine(const StationPlan& _plan, const NeuronClient::Rect& _box, const NeuronClient::Rect& _frame,
                                        std::optional<StationReach> _ships = std::nullopt,
                                        float _lowest = std::numeric_limits<float>::max());

/// The star as _camera sees it (right, up, toward the viewer): its bearing round the station from _bearing, a light as
/// the camera sees it, such as the map's (D189), and its height over the level STATION_STAR_ELEVATION_DEGREES.
[[nodiscard]] std::array<float, 3> StationStarSeen(const StationCamera& _camera, const std::array<float, 3>& _bearing) noexcept;

/// How the station turns under a drag and comes back to rest (Design/Game/Station.md section 3): a horizontal drag turns it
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
