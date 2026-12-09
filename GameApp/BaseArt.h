#pragma once

#include "BaseModel.h"
#include "Color.h"
#include "DrawList.h"
#include "Geometry.h"
#include "OutpostCues.h"
#include "Ui.h"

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

/// A field of faint stars over _area, the same for the same _seed.
void DrawStarField(NeuronClient::DrawList& _draw, const NeuronClient::Rect& _area, float _densityPerSquarePixel, std::uint32_t _seed);

} // namespace GameApp
