#pragma once

#include "BaseModel.h"
#include "Color.h"
#include "DrawList.h"
#include "Geometry.h"

#include <cstdint>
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

/// A facility's type silhouette and its sign. Colors are supplied by the presentation state; selection,
/// construction and warnings remain separate overlays. The radius is the half extent of the marker.
void DrawFacilityMarker(NeuronClient::DrawList& _draw, ModuleKind _kind, NeuronClient::Point _center, float _radiusPixels,
                        NeuronClient::Color _surface, NeuronClient::Color _ink, NeuronClient::Color _edge);

/// A small schematic footprint behind the marker of an existing facility. This is a representation of
/// that module, not additional buildings or geographic truth. Call only for a built module; steady
/// marker lights do not assert throughput, traffic or connections. The Shield has no build site.
void DrawSurfaceInfrastructure(NeuronClient::DrawList& _draw, ModuleKind _kind, NeuronClient::Point _center, float _radiusPixels,
                               NeuronClient::Color _structure, NeuronClient::Color _light);

/// A "+" in lines, for a free site.
void DrawPlus(NeuronClient::DrawList& _draw, NeuronClient::Point _center, float _sizePixels, float _widthPixels,
              NeuronClient::Color _color);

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

/// A field of faint stars over _area, the same for the same _seed.
void DrawStarField(NeuronClient::DrawList& _draw, const NeuronClient::Rect& _area, float _densityPerSquarePixel, std::uint32_t _seed);

} // namespace GameApp
