#pragma once

#include "BaseModel.h"
#include "Color.h"
#include "DrawList.h"
#include "Geometry.h"

#include <cstdint>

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

/// The pool's two signs: a box for materials, a drop for propellant.
void DrawMaterialsSign(NeuronClient::DrawList& _draw, NeuronClient::Point _center, float _sizePixels, NeuronClient::Color _color);
void DrawPropellantSign(NeuronClient::DrawList& _draw, NeuronClient::Point _center, float _sizePixels, NeuronClient::Color _color);

/// A field of faint stars over _area, the same for the same _seed.
void DrawStarField(NeuronClient::DrawList& _draw, const NeuronClient::Rect& _area, float _densityPerSquarePixel, std::uint32_t _seed);

} // namespace GameApp
