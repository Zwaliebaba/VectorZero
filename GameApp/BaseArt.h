#pragma once

#include "BaseModel.h"
#include "Color.h"
#include "DrawList.h"
#include "Geometry.h"
#include "OutpostCues.h"
#include "Ui.h"

#include <array>
#include <cstdint>
#include <optional>
#include <span>
#include <string_view>

namespace GameApp
{

/// The procedural drawings of the base view (ADR-030): everything is drawn with the shapes pipeline's
/// lines, circles and lit spheres, and nothing is loaded.

/// A ring of _dashes dashes about _center.
void DrawDashedRing(NeuronClient::DrawList& _draw, NeuronClient::Point _center, float _radiusPixels, float _widthPixels,
                    NeuronClient::Color _color, std::uint32_t _dashes);

/// An arc from the top, clockwise, over _share of the full turn, as lines.
void DrawArc(NeuronClient::DrawList& _draw, NeuronClient::Point _center, float _radiusPixels, float _widthPixels,
             NeuronClient::Color _color, float _share);

/// The module's sign in a box of _sizePixels about _center: a hexagon for Command, a pick for the
/// Mine, a snowflake for the Ice works, and so on, in lines of _color.
void DrawModuleSign(NeuronClient::DrawList& _draw, ModuleKind _kind, NeuronClient::Point _center, float _sizePixels,
                    NeuronClient::Color _color);

/// A "+" in lines, for a free site.
void DrawPlus(NeuronClient::DrawList& _draw, NeuronClient::Point _center, float _sizePixels, float _widthPixels,
              NeuronClient::Color _color);

/// A polygon's edges as dashes, about _dashPixels long with gaps as long, each edge on its own.
void DrawDashedOutline(NeuronClient::DrawList& _draw, std::span<const NeuronClient::Point> _points, float _widthPixels,
                       NeuronClient::Color _color, float _dashPixels);

/// A site's mark on the outpost screen (ADR-047): the shape of _kind's family, or a free site's circle
/// with no kind, drawn for _state: a dark halo under it so it reads on a lit surface, a filled shape and
/// a solid edge while it stands, a dashed edge while it is planned or not built, the edge in the
/// warning colour while its output is lost, and the module's sign inside. The selection and the
/// queue's ring are drawn by the caller, over it.
void DrawFacilityMark(NeuronClient::Ui& _ui, std::optional<ModuleKind> _kind, FacilityState _state, NeuronClient::Point _center,
                      float _half);

/// The pool's two signs: a box for materials, a drop for propellant.
void DrawMaterialsSign(NeuronClient::DrawList& _draw, NeuronClient::Point _center, float _sizePixels, NeuronClient::Color _color);
void DrawPropellantSign(NeuronClient::DrawList& _draw, NeuronClient::Point _center, float _sizePixels, NeuronClient::Color _color);

/// How a body's procedural surface looks (D181): its palette, and the seed that lays out its land.
struct SurfaceLook
{
  NeuronClient::SurfacePalette palette = NeuronClient::SurfacePalette::Ash;
  std::uint32_t seed = 0;
};

/// The look of the body named _name: Cradle an ice shell (D194), Veil rust, Tessaly Reach ice, Marrow ash
/// and Hollin a gas giant (D196) in Valen; any other body one of the first four palettes and a seed from
/// its name, the same every time. A placeholder until
/// the art pass after G0 (D173).
[[nodiscard]] SurfaceLook SurfaceFor(std::wstring_view _name) noexcept;

/// A star cell of the sky, on a side: the same count of stars per millimetre on every device (D223, ADR-052), 2.5 mm,
/// small and sparsely filled so the stars fall nearly at random, as the approved mockup's (D226). The system map and
/// the station's views share it, so their stars are one sky.
inline constexpr double SKY_STAR_CELL_MILLIMETERS = 2.5;

/// The sky behind a station's view (D307): the system map's nebula and stars (BackdropPS.hlsl, ADR-052), laid on the
/// view's camera by direction, so they move as the camera turns or glides and never with the screen. The base screen
/// fills it from its StationCamera; the arrival (C-19) fills it from its own camera and draws it the same way.
struct StationSky
{
  NeuronClient::ViewBasis basis; // the camera's right, up and toward in the sky's frame, and where its axis meets the screen
  float focalPixels = 1.0f;      // the camera's focal length: how many pixels a radian is at its axis
  float brightness = 1.0f;       // SkyBrightness of what the view holds lit: 1 is the system map's, and never more
  float starFocalPixels = 0.0f;  // focal length at the widest angle of a zoom, zero for the camera's own
};

/// A sunlit sphere seen in a view, for LitShare: its disc on the screen, the light as seen (right, up, toward the
/// viewer), and how bright it is drawn, 1 for full.
struct LitDisc
{
  NeuronClient::Point center;
  float radiusPixels = 0.0f;
  std::array<float, 3> light = {0.0f, 0.0f, 1.0f};
  float weight = 1.0f;
};

/// A body seen from close above it, as FillSurfaceNear draws it (C-19, ADR-041), for LitShare: its camera, the light as
/// that camera sees it (right, up, toward the viewer), and the viewport its axis offset is measured from.
struct LitNearBody
{
  NeuronClient::NearBodyView view;
  std::array<float, 3> light = {0.0f, 0.0f, 1.0f};
  NeuronClient::Size viewport;
};

/// Where the ray of the pixel _pixel meets the body _near.view stands over, as PlanetPS.hlsl's near surface follows it:
/// the cosine of the star's angle from the ground's own normal there, below 0 on the night side. Nothing where the ray
/// passes over the horizon.
[[nodiscard]] std::optional<float> NearBodyFacing(const LitNearBody& _near, NeuronClient::Point _pixel) noexcept;

/// The share of _view that is lit, 0 to 1: the day side of each disc, at its weight, each of _solids, the boxes a lit
/// station takes on the screen, in full, and the day side of _near, a body seen from close, in full: its night side
/// hides stars and lights nothing. Where they overlap the brightest counts, once. Sampled on a fixed grid.
[[nodiscard]] float LitShare(const NeuronClient::Rect& _view, std::span<const LitDisc> _discs, std::span<const NeuronClient::Rect> _solids,
                             const LitNearBody* _near = nullptr) noexcept;

/// How bright the stars are drawn while _litShare of the view is lit (D193, D307): an eye or a camera sets its exposure
/// by the light of the whole view, so the stars' fixed light reads as 1 / (1 + SKY_DIMMING_GAIN * share) of the dark
/// sky's. 1, the system map's, at none; a quarter with the whole view lit; never above 1 (ADR-052).
inline constexpr float SKY_DIMMING_GAIN = 3.0f;
[[nodiscard]] float SkyBrightness(float _litShare) noexcept;

/// Where the sky's direction _direction is drawn on a viewport of _viewport, as BackdropPS.hlsl places a star: nothing
/// while it lies behind the camera.
[[nodiscard]] std::optional<NeuronClient::Point> SkyPixel(const StationSky& _sky, NeuronClient::Size _viewport,
                                                          const std::array<float, 3>& _direction) noexcept;

/// The sky over _area, opaque, its stars SKY_STAR_CELL_MILLIMETERS apart on every device.
void DrawStationSky(NeuronClient::Ui& _ui, const NeuronClient::Rect& _area, const StationSky& _sky);

} // namespace GameApp
