#pragma once

#include "Color.h"
#include "Geometry.h"
#include "MeshLights.h"
#include "MeshView.h"
#include "TerrainView.h"
#include "TextStyle.h"

#include <array>
#include <cstddef>
#include <cstdint>
#include <span>
#include <string>
#include <string_view>
#include <vector>

namespace NeuronClient
{

/// What the shapes pixel shader measures its signed distance to.
enum class ShapeKind : std::uint32_t
{
  Box = 0,          // a rectangle with rounded corners; a circle is a box whose corner radius is half its size
  Segment = 1,      // a line between two points with round ends
  SphereFront = 2,  // a lit sphere, its light on the viewer's side of it
  SphereBehind = 3, // a lit sphere, its light beyond it
  OceanFront = 4,
  OceanBehind = 5,
  RockFront = 6,
  RockBehind = 7,
  IceFront = 8,
  IceBehind = 9,
  GradientBox = 10,
  Glow = 11,
  // 12 was the star of ShapePS.hlsl, which the stars pipeline replaced (ADR-043).
  SurfaceFront = 13,      // a body's procedural surface (PlanetPS.hlsl), its light on the viewer's side
  SurfaceBehind = 14,     // the same, its light beyond it
  Photosphere = 15,       // the star's surface (StarPS.hlsl), drawn by the stars pipeline
  Corona = 16,            // the star's corona (StarPS.hlsl), drawn by the additive pipeline
  Backdrop = 17,          // the 3D system view's nebula and starfield (BackdropPS.hlsl), over a whole rectangle
  Chord = 18,             // a line between two points with flat ends, its length half-open: a polyline's pieces meet without overlapping
  SurfaceNearFront = 19,  // a body's procedural surface seen from close above it (PlanetPS.hlsl): each pixel's ray meets the
                          // sphere under the eye, and the ground is lit from its own normal; its light on the viewer's side
  SurfaceNearBehind = 20, // the same, its light beyond the view
  GroundHeights = 21,     // the heights of such a ground, drawn once into an image by the renderer alone (D463)
};

/// Illustrative spherical material; it changes no world geometry or physics.
enum class PlanetMaterial : std::uint8_t
{
  Ocean,
  Rock,
  Ice
};

/// The colours of a procedural surface (PlanetPS.hlsl): which land, sea, cloud and air a body has.
enum class SurfacePalette : std::uint8_t
{
  IceShell, // an ice-shelled moon over a tidally warmed ocean (D194): bright ice, reddish-brown lineae and chaos, no air
  Rust,     // dust plains and dark basins, a faint ochre haze
  Ice,      // blue-white plains and cracks, a faint haze at most
  Ash,      // grey rock, no air
  GasGiant  // no surface: banded cloud decks, storm ovals, a strong limb darkening (D196)
};

/// The seeds a procedural surface takes: one less than the span the shader unpacks them by.
inline constexpr std::uint32_t SURFACE_SEED_SPAN = 4096;
/// What a near surface's palette carries on top of its own number, where its ground has relief (NearBodyView::relief).
inline constexpr std::uint32_t SURFACE_RELIEF_SPAN = 8;

/// The star's animation (StarPS.hlsl) repeats over this many seconds of the wall clock: the caller
/// sends its time into the period, and every motion turns a whole number of times in it (ADR-043).
inline constexpr double STAR_PERIOD_SECONDS = 3600.0;

/// One shape as the shapes pipeline reads it (Shader/ShapeVS.hlsl). Its layout is the shader's.
struct ShapeInstance
{
  float x0 = 0.0f; // Box: the top left corner. Segment: one end.
  float y0 = 0.0f;
  float x1 = 0.0f; // Box: the bottom right corner. Segment: the other end.
  float y1 = 0.0f;
  float radius = 0.0f;    // Box: the corner radius. Segment: half the line's width. Sphere: its radius.
  float thickness = 0.0f; // zero for a filled shape; otherwise the width of its outline. Sphere: the light's rightward part.
  ShapeKind kind = ShapeKind::Box;
  float padding =
    0.0f; // Sphere: light's upward part (toward sign from kind). GradientBox: bottom brightness. Backdrop: star grid focal length.

  std::array<float, 4> color = {}; // premultiplied
};
static_assert(sizeof(ShapeInstance) == 48, "ShapeInstance is read by ShapeVS.hlsl as a 48-byte record");

/// One glyph as the text pipeline reads it (Shader/TextVS.hlsl): a rectangle of the screen, on
/// whole pixels, filled from a rectangle of the same size in the glyph atlas.
struct GlyphInstance
{
  float x = 0.0f;
  float y = 0.0f;
  float width = 0.0f;
  float height = 0.0f;
  float atlasX = 0.0f;
  float atlasY = 0.0f;
  float padding0 = 0.0f;
  float padding1 = 0.0f;
  std::array<float, 4> color = {}; // premultiplied
};
static_assert(sizeof(GlyphInstance) == 48, "GlyphInstance is read by TextVS.hlsl as a 48-byte record");

/// A piece of text to lay out: its top left is the top left of _bounds, and it wraps at the width of
/// _bounds.
struct TextItem
{
  std::wstring text;
  TextStyle style;
  Rect bounds;
  Color color;
};

enum class BatchKind : std::uint8_t
{
  Shapes,
  Text,
  Surfaces, // shapes drawn by the planets pipeline (PlanetPS.hlsl), from the same instances
  Stars,    // photospheres, drawn by the stars pipeline (StarPS.hlsl), from the same instances
  Coronas,  // coronas, drawn by StarPS.hlsl with additive blending, from the same instances
  Backdrop, // the nebula and starfield, drawn by BackdropPS.hlsl, from the same instances
  Meshes,   // solids from the baked table, drawn by the mesh pipeline with a depth buffer (ADR-072): first and count name passes
  Terrain   // the ground on a slant, drawn by the terrain pipeline (ADR-102): first and count name terrains
};

/// What a mesh pass is seen and lit by (ADR-072), as Shader/MeshVS.hlsl and MeshPS.hlsl read it: its layout is theirs.
/// Directions are unit vectors in the world, toward the light. A colour's fourth value is not read, but for the fill's,
/// whose fourth values are its terms. The star's fourth value is the look: above 0 for the lit rooms (MeshPS.hlsl), which
/// the renderer sets where a launch asks for them (Renderer::SetLitRooms), and 0 for the look as built. The ambient's
/// fourth value is the same for the wear of the hulls (Renderer::SetWear, D458).
/// The colours and lights it carries are light, not display values: the game decodes what it authored as the screen
/// shows it, and the pass draws through the back buffer's sRGB view, which encodes what it gives (C-25, ADR-072). The
/// glow's colour alone is a display value, since MeshGlowPS.hlsl rounds the glow to the screen's levels before it
/// decodes it.
struct MeshScene
{
  ClipTransform clip = {};                            // the world to clip space
  std::array<float, 4> starToward = {};               // the one directional light: the star
  std::array<float, 4> starColor = {};                // its colour, times its strength
  std::array<float, 4> fillToward = {};               // the ground's fill: straight down, toward the body; the fourth, its linear term
  std::array<float, 4> fillColor = {};                // the fill on a face looking straight down; the fourth, its square term (MeshPS.hlsl)
  std::array<float, 4> ambient = {};                  // what reaches every face; the fourth, above 0 for the wear
  std::array<std::array<float, 4>, 6> materials = {}; // hull, panel, glass, lamp, truss, accent
  // The glow (C-21, Shader/MeshGlowPS.hlsl): the faint light of a thin shell of plasma held by a dipole field along
  // the world's +Y. Parts of the glow material are drawn by it, added over the solids; MeshVS and MeshPS read none of it.
  std::array<float, 4> eye = {}; // the camera's place in the world; the fourth, the shell's radius

  std::array<float, 4> glowColor = {}; // the colour of the shell's emission line; the fourth, how bright the shell is at rest
  std::array<float, 4> glowField = {}; // the field's middle, on its axis; the fourth, the seconds the plasma has drifted
  std::array<float, 4> glowStrike = {-1.0f, -1.0f, -1.0f, -1.0f}; // where the shell was struck; the fourth, seconds since, below 0 none
};
static_assert(sizeof(MeshScene) == 304, "MeshScene is read by MeshVS.hlsl, MeshPS.hlsl and MeshGlowPS.hlsl as a 304-byte constant buffer");

/// One pass of the mesh pipeline: a scene, and a run of the list's mesh instances drawn under it, hidden by each other
/// through a depth buffer that is cleared for the pass; and its lamps' lights (ADR-078), a run of the list's lights, with a
/// run of light indices that each instance's lightFirst counts from.
struct MeshPass
{
  MeshScene scene;
  std::size_t first = 0;
  std::size_t count = 0;
  std::size_t firstLight = 0;
  std::size_t lightCount = 0;
  std::size_t firstLightIndex = 0;
  std::size_t lightIndexCount = 0;
  MeshTransform frame = MESH_IDENTITY; // the station's place in the world, which its instances and lights are given in
};

/// One terrain (ADR-102): a view of the ground over an area of the screen, and runs of the list's sites, where the ground
/// lies level, and marks, which are laid on it.
struct TerrainPass
{
  TerrainView view;
  TerrainArea area;
  float rimPixels = 0.0f; // half the width of a patch's rim
  std::size_t firstSite = 0;
  std::size_t siteCount = 0;
  std::size_t firstMark = 0;
  std::size_t markCount = 0;
};

/// The view's frame, for the pixel shaders that lay a surface or a sky on a direction (ADR-045): the
/// view's right, up and toward-the-viewer, each in the frame the surfaces are laid on, whose y is a
/// body's pole. The identity, the default, lays them on the view itself, as every screen but the 3D
/// system view does. The backdrop also reads where the view's axis meets the screen, in pixels right of
/// and below the viewport's middle: zero for a camera centred on the viewport, as the system view's is,
/// and the station camera's own place on the screen behind a station (D307).
struct ViewBasis
{
  std::array<float, 3> right = {1.0f, 0.0f, 0.0f};
  std::array<float, 3> up = {0.0f, 1.0f, 0.0f};
  std::array<float, 3> toward = {0.0f, 0.0f, 1.0f};
  std::array<float, 2> axisOffsetPixels = {0.0f, 0.0f};
  float bodyDistanceRadii = 0.0f; // a near surface's (FillSurfaceNear): how far the eye stands from the body's centre, in radii

  [[nodiscard]] friend bool operator==(const ViewBasis&, const ViewBasis&) noexcept = default;
};

/// A camera close above a body, for FillSurfaceNear: its right, up and toward-the-viewer in the frame whose +y is the
/// straight line from the body's centre up through the eye, where its axis meets the screen (pixels right of and below
/// the viewport's middle), how many pixels a radian is at its axis, and how far the eye stands from the body's centre.
struct NearBodyView
{
  std::array<float, 3> right = {1.0f, 0.0f, 0.0f};
  std::array<float, 3> up = {0.0f, 1.0f, 0.0f};
  std::array<float, 3> toward = {0.0f, 0.0f, 1.0f};
  std::array<float, 2> axisOffsetPixels = {0.0f, 0.0f};
  float focalPixels = 1.0f;
  float distanceRadii = 2.0f;
  bool relief = false; // the ground's ranges and craters, where the renderer draws them (Renderer::SetRelief, D463)
};

/// A run of consecutive shapes, or of consecutive text items, drawn with one pipeline.
struct Batch
{
  BatchKind kind = BatchKind::Shapes;
  std::size_t first = 0;
  std::size_t count = 0;
  std::size_t basis = 0; // an index into the list's bases; 0 is the identity
};

/// What a frame draws, in the order it is drawn: later things cover earlier ones. Shapes and text
/// interleave freely; consecutive things of one kind share a batch. All sizes are in pixels.
class DrawList
{
public:
  void Clear() noexcept;

  /// Where the list has reached: what FadeSince fades from.
  struct Mark
  {
    std::size_t shapes = 0;
    std::size_t texts = 0;
  };
  [[nodiscard]] Mark Here() const noexcept
  {
    return {m_shapes.size(), m_texts.size()};
  }
  /// The shapes and texts drawn since _mark at _alpha of their own opacity: a group of panels fading in or out as one.
  void FadeSince(const Mark& _mark, float _alpha) noexcept;

  void FillRect(const Rect& _rect, Color _color, float _cornerRadiusPixels = 0.0f);
  void StrokeRect(const Rect& _rect, Color _color, float _thicknessPixels, float _cornerRadiusPixels = 0.0f);
  /// One shape: its hue shades vertically from full strength to _bottomShare, with constant alpha.
  void FillGradient(const Rect& _rect, Color _color, float _bottomShare, float _cornerRadiusPixels = 0.0f);
  void FillCircle(Point _center, float _radiusPixels, Color _color);
  void FillGlow(Point _center, float _radiusPixels, Color _color);
  void StrokeCircle(Point _center, float _radiusPixels, float _thicknessPixels, Color _color);
  /// A sphere of _radiusPixels about _center, shaded by a light from the unit direction _light as
  /// the viewer sees it (right, up, towards the viewer), with a little light everywhere so that its
  /// dark side still shows. A light straight at the viewer gives a full disc darkening at its rim.
  void FillSphere(Point _center, float _radiusPixels, Color _color, float _lightRight, float _lightUp, float _lightToward);
  /// A body's procedural surface (D181, ADR-041): land, sea and cloud from noise, in _palette's colours
  /// and laid out by _seed, lit as FillSphere lights. _color tints it. Drawn by the planets pipeline.
  void FillSurface(Point _center, float _radiusPixels, SurfacePalette _palette, std::uint32_t _seed, Color _color, float _lightRight,
                   float _lightUp, float _lightToward);
  /// A star's photosphere (D189, ADR-043): a disc of _radiusPixels about _center, limb-darkened and
  /// granulated, at _seconds of the wall clock into STAR_PERIOD_SECONDS. _color tints it. Drawn by the
  /// stars pipeline.
  void FillPhotosphere(Point _center, float _radiusPixels, Color _color, double _seconds);
  /// A star's corona (D189, ADR-043), added to what is under it out to _reachPixels about _center,
  /// from the limb of a disc of _radiusPixels, at _strength from 0 to 1. Drawn by the additive pipeline,
  /// so it brightens and never covers: a label drawn after it on a plate stays legible.
  void AddCorona(Point _center, float _radiusPixels, float _reachPixels, Color _color, float _strength, double _seconds);
  /// The 3D system view's nebula and starfield over _rect (ADR-045), seen through a camera whose focal
  /// length is _focalPixels and whose frame is the view basis in force, with a star in some cells of
  /// _starCellPixels on a side (ADR-052). Through a zoom, hold _starFocalPixels at the shortest focal length
  /// so that the star grid stays fixed on the sky. Zero uses the camera's own focal length.
  void FillBackdrop(const Rect& _rect, float _focalPixels, float _starCellPixels, Color _color, float _starFocalPixels = 0.0f);
  /// A body's procedural surface seen from close above it (C-19, ADR-041), over _area: the eye stands _view.distanceRadii
  /// radii from the body's centre, straight above it along the frame's +y, and every pixel whose ray meets the sphere is
  /// the ground there, in _palette's colours laid out by _seed, lit from the ground's own normal by the light _lightRight,
  /// _lightUp, _lightToward as the view sees it: Lambert's law, a sharp terminator and a black night, since such a body
  /// has no air. The pixels past its horizon are left as they were. Drawn by the planets pipeline, on a basis of its own.
  void FillSurfaceNear(const Rect& _area, const NearBodyView& _view, SurfacePalette _palette, std::uint32_t _seed, Color _color,
                       float _lightRight, float _lightUp, float _lightToward);
  /// What is drawn after this is laid on _basis, until it is set again (ADR-045).
  void SetViewBasis(const ViewBasis& _basis);
  /// The bases set since the list was cleared; index 0 is the identity once any is set.
  [[nodiscard]] const std::vector<ViewBasis>& Bases() const noexcept
  {
    return m_bases;
  }
  /// The basis a batch's index names: the identity for 0, and for any index the list does not hold,
  /// as after Clear, which allocates nothing.
  [[nodiscard]] ViewBasis BasisAt(std::size_t _index) const noexcept;
  void FillPlanet(Point _center, float _radiusPixels, PlanetMaterial _material, Color _color, float _lightRight, float _lightUp,
                  float _lightToward);
  void Line(Point _from, Point _to, float _widthPixels, Color _color);
  /// A line through _points in order, drawn once: its pieces have flat ends and own the pixels from
  /// their start up to their end, so a translucent line is as bright at its joints as between them
  /// (ADR-051). Pieces shorter than _leastChordPixels are merged into the next.
  void Polyline(std::span<const Point> _points, float _widthPixels, Color _color, float _leastChordPixels = 0.0f);
  void Text(std::wstring_view _text, const TextStyle& _style, const Rect& _bounds, Color _color);
  /// Solids from the baked table (ADR-072): _instances seen and lit by _scene, over what was drawn before them and
  /// under what is drawn after. They hide each other by depth; nothing else in the list has a depth. They are lit too by
  /// _lights, each instance by those of _lightIndices its lightFirst and lightCount name (MeshLights.h, ADR-078). The
  /// instances and lights are in the station's own space, which _frame, a turn and a move, puts in the world: the shadow
  /// maps are kept in that space, so that a drag that turns the station makes none (ADR-078).
  void DrawMeshes(const MeshScene& _scene, std::span<const MeshInstance> _instances, std::span<const MeshLight> _lights = {},
                  std::span<const std::uint32_t> _lightIndices = {}, const MeshTransform& _frame = MESH_IDENTITY);

  /// The ground of a small body seen on a slant (ADR-102), over what was drawn before it: _view's over _area, level at
  /// _sites, with _marks laid on it and their rims _rimPixels to either side. Its picture is drawn once and kept, so a list
  /// holds one: a second is not drawn.
  void DrawTerrain(const TerrainView& _view, const TerrainArea& _area, std::span<const std::array<float, 2>> _sites,
                   std::span<const TerrainMark> _marks, float _rimPixels);

  /// Adds everything _other draws after what this list draws, in its order (ADR-022).
  void Append(const DrawList& _other);

  [[nodiscard]] const std::vector<ShapeInstance>& Shapes() const noexcept
  {
    return m_shapes;
  }
  [[nodiscard]] const std::vector<TextItem>& Texts() const noexcept
  {
    return m_texts;
  }
  [[nodiscard]] const std::vector<Batch>& Batches() const noexcept
  {
    return m_batches;
  }
  [[nodiscard]] const std::vector<MeshPass>& MeshPasses() const noexcept
  {
    return m_meshPasses;
  }
  [[nodiscard]] const std::vector<MeshInstance>& Meshes() const noexcept
  {
    return m_meshes;
  }
  [[nodiscard]] const std::vector<MeshLight>& MeshLights() const noexcept
  {
    return m_meshLights;
  }
  [[nodiscard]] const std::vector<std::uint32_t>& MeshLightIndices() const noexcept
  {
    return m_meshLightIndices;
  }

  [[nodiscard]] const std::vector<TerrainPass>& Terrains() const noexcept
  {
    return m_terrains;
  }
  [[nodiscard]] const std::vector<std::array<float, 2>>& TerrainSites() const noexcept
  {
    return m_terrainSites;
  }
  [[nodiscard]] const std::vector<TerrainMark>& TerrainMarks() const noexcept
  {
    return m_terrainMarks;
  }

private:
  void AddShape(const ShapeInstance& _shape, Color _color);
  void Extend(BatchKind _kind, std::size_t _index);

  std::vector<ShapeInstance> m_shapes;
  std::vector<TextItem> m_texts;
  std::vector<Batch> m_batches;
  std::vector<MeshPass> m_meshPasses;
  std::vector<MeshInstance> m_meshes;
  std::vector<MeshLight> m_meshLights;
  std::vector<std::uint32_t> m_meshLightIndices;
  std::vector<TerrainPass> m_terrains;
  std::vector<std::array<float, 2>> m_terrainSites;
  std::vector<TerrainMark> m_terrainMarks;
  std::vector<ViewBasis> m_bases; // empty until a basis is set: then the identity at 0, and the rest
  std::size_t m_basis = 0;
};

} // namespace NeuronClient
