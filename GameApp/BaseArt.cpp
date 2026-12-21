#include "pch.h"

#include "BaseArt.h"

#include "DesignTokens.h"

#include <algorithm>
#include <array>
#include <cmath>
#include <cstddef>
#include <cstdint>
#include <initializer_list>
#include <numbers>
#include <optional>
#include <span>
#include <vector>

namespace GameApp
{

SurfaceLook SurfaceFor(std::wstring_view _name) noexcept
{
  // FNV-1a over the name: a seed that is the same on every machine and every run.
  std::uint32_t hash = 2'166'136'261u;
  for (const wchar_t character : _name)
  {
    hash = (hash ^ static_cast<std::uint32_t>(character)) * 16'777'619u;
  }
  using NeuronClient::SurfacePalette;
  SurfaceLook look{static_cast<SurfacePalette>(hash % 4u), hash % NeuronClient::SURFACE_SEED_SPAN};
  if (_name == L"Cradle")
  {
    look.palette = SurfacePalette::IceShell;
  }
  else if (_name == L"Veil")
  {
    look.palette = SurfacePalette::Rust;
  }
  else if (_name == L"Tessaly Reach")
  {
    look.palette = SurfacePalette::Ice;
  }
  else if (_name == L"Marrow")
  {
    look.palette = SurfacePalette::Ash;
  }
  else if (_name == L"Hollin")
  {
    look.palette = SurfacePalette::GasGiant; // a super-Jupiter (D193, D196)
  }
  return look;
}

namespace
{

using NeuronClient::Color;
using NeuronClient::DrawList;
using NeuronClient::Point;

constexpr float FULL_TURN = 2.0f * std::numbers::pi_v<float>;

// A sign's lines are a fourteenth of its box wide, and never under one and a half pixels.
constexpr float SIGN_LINE_SHARE = 1.0f / 14.0f;
constexpr float SIGN_LINE_MINIMUM_PIXELS = 1.5f;

/// Draws the polyline _points, given in a box from -1 to 1 each way (y down), scaled about _center.
void Polyline(DrawList& _draw, Point _center, float _half, float _width, Color _color, std::initializer_list<Point> _points,
              bool _closed = false)
{
  const std::span<const Point> points(_points.begin(), _points.size());
  const auto at = [&](const Point& _point) { return Point{_center.x + _point.x * _half, _center.y + _point.y * _half}; };
  for (std::size_t i = 1; i < points.size(); ++i)
  {
    _draw.Line(at(points[i - 1]), at(points[i]), _width, _color);
  }
  if (_closed && points.size() > 2)
  {
    _draw.Line(at(points.back()), at(points.front()), _width, _color);
  }
}

/// An arc of _radius (in the box's units) about _offset, from _fromTurns to _toTurns of a turn,
/// where 0 is to the right and a quarter is down.
void ArcIn(DrawList& _draw, Point _center, float _half, float _width, Color _color, Point _offset, float _radius, float _fromTurns,
           float _toTurns)
{
  constexpr int SEGMENTS = 12;
  Point previous{};
  for (int i = 0; i <= SEGMENTS; ++i)
  {
    const float turns = _fromTurns + (_toTurns - _fromTurns) * static_cast<float>(i) / static_cast<float>(SEGMENTS);
    const Point point = {_center.x + (_offset.x + _radius * std::cos(turns * FULL_TURN)) * _half,
                         _center.y + (_offset.y + _radius * std::sin(turns * FULL_TURN)) * _half};
    if (i > 0)
    {
      _draw.Line(previous, point, _width, _color);
    }
    previous = point;
  }
}

} // namespace

void DrawDashedRing(DrawList& _draw, Point _center, float _radiusPixels, float _widthPixels, Color _color, std::uint32_t _dashes)
{
  const std::uint32_t dashes = std::max<std::uint32_t>(_dashes, 3);
  const float step = FULL_TURN / static_cast<float>(dashes);
  for (std::uint32_t i = 0; i < dashes; ++i)
  {
    const float from = step * static_cast<float>(i);
    const float to = from + step * 0.55f;
    _draw.Line({_center.x + _radiusPixels * std::cos(from), _center.y + _radiusPixels * std::sin(from)},
               {_center.x + _radiusPixels * std::cos(to), _center.y + _radiusPixels * std::sin(to)}, _widthPixels, _color);
  }
}

void DrawArc(DrawList& _draw, Point _center, float _radiusPixels, float _widthPixels, Color _color, float _share)
{
  const float share = std::clamp(_share, 0.0f, 1.0f);
  if (share <= 0.0f)
  {
    return;
  }
  const int segments = std::max(2, static_cast<int>(std::ceil(48.0f * share)));
  const float start = -0.25f * FULL_TURN;
  Point previous = {_center.x + _radiusPixels * std::cos(start), _center.y + _radiusPixels * std::sin(start)};
  for (int i = 1; i <= segments; ++i)
  {
    const float angle = start + FULL_TURN * share * static_cast<float>(i) / static_cast<float>(segments);
    const Point point = {_center.x + _radiusPixels * std::cos(angle), _center.y + _radiusPixels * std::sin(angle)};
    _draw.Line(previous, point, _widthPixels, _color);
    previous = point;
  }
}

void DrawModuleSign(DrawList& _draw, ModuleKind _kind, Point _center, float _sizePixels, Color _color)
{
  const float half = _sizePixels * 0.5f;
  const float width = std::max(SIGN_LINE_MINIMUM_PIXELS, _sizePixels * SIGN_LINE_SHARE);
  switch (_kind)
  {
  case ModuleKind::Command:
  {
    // A hexagon about a dot.
    Point previous{};
    for (int i = 0; i <= 6; ++i)
    {
      const float angle = FULL_TURN * (static_cast<float>(i) / 6.0f - 0.25f);
      const Point point = {_center.x + 0.8f * half * std::cos(angle), _center.y + 0.8f * half * std::sin(angle)};
      if (i > 0)
      {
        _draw.Line(previous, point, width, _color);
      }
      previous = point;
    }
    _draw.FillCircle(_center, 0.27f * half, _color);
    break;
  }
  case ModuleKind::Mine:
    // A pit narrowing to a point, with the working level across it.
    Polyline(_draw, _center, half, width, _color, {{-0.75f, -0.6f}, {0.75f, -0.6f}, {0.0f, 0.75f}}, true);
    Polyline(_draw, _center, half, width, _color, {{-0.38f, -0.05f}, {0.38f, -0.05f}});
    break;
  case ModuleKind::IceWorks:
    // A snowflake: three bars through the middle.
    for (int i = 0; i < 3; ++i)
    {
      const float angle = FULL_TURN * (static_cast<float>(i) / 6.0f + 0.25f);
      const Point offset = {0.85f * half * std::cos(angle), 0.85f * half * std::sin(angle)};
      _draw.Line({_center.x - offset.x, _center.y - offset.y}, {_center.x + offset.x, _center.y + offset.y}, width, _color);
    }
    break;
  case ModuleKind::Depot:
    // Three crates, two below and one on top.
    Polyline(_draw, _center, half, width, _color, {{-0.8f, 0.05f}, {0.0f, 0.05f}, {0.0f, 0.8f}, {-0.8f, 0.8f}}, true);
    Polyline(_draw, _center, half, width, _color, {{0.0f, 0.05f}, {0.8f, 0.05f}, {0.8f, 0.8f}, {0.0f, 0.8f}}, true);
    Polyline(_draw, _center, half, width, _color, {{-0.4f, -0.7f}, {0.4f, -0.7f}, {0.4f, 0.05f}, {-0.4f, 0.05f}}, true);
    break;
  case ModuleKind::Shipyard:
    // A frame open at the foot, a hull rising in it.
    Polyline(_draw, _center, half, width, _color, {{-0.75f, 0.8f}, {-0.75f, -0.8f}, {0.75f, -0.8f}, {0.75f, 0.8f}});
    Polyline(_draw, _center, half, width, _color, {{-0.32f, 0.55f}, {0.0f, -0.45f}, {0.32f, 0.55f}});
    break;
  case ModuleKind::Array:
    // A dish on its side, its feed pointing out.
    ArcIn(_draw, _center, half, width, _color, {-0.15f, 0.15f}, 0.62f, 0.125f, 0.625f);
    Polyline(_draw, _center, half, width, _color, {{-0.15f, 0.15f}, {0.55f, -0.55f}});
    _draw.FillCircle({_center.x + 0.6f * half, _center.y - 0.6f * half}, 0.14f * half, _color);
    break;
  case ModuleKind::Lab:
    // A flask.
    Polyline(_draw, _center, half, width, _color,
             {{-0.25f, -0.8f}, {-0.25f, -0.2f}, {-0.75f, 0.75f}, {0.75f, 0.75f}, {0.25f, -0.2f}, {0.25f, -0.8f}});
    Polyline(_draw, _center, half, width, _color, {{-0.42f, -0.8f}, {0.42f, -0.8f}});
    Polyline(_draw, _center, half, width, _color, {{-0.45f, 0.2f}, {0.45f, 0.2f}});
    break;
  case ModuleKind::Defenses:
    // The Shield (D198): an energy dome, an arc over a short base line, with a faint arc inside it (D201).
    Polyline(_draw, _center, half, width, _color, {{-0.9f, 0.4f}, {0.9f, 0.4f}});
    ArcIn(_draw, _center, half, width, _color, {0.0f, 0.4f}, 0.78f, 0.5f, 1.0f);
    ArcIn(_draw, _center, half, width, _color.WithAlpha(_color.alpha * 0.4f), {0.0f, 0.4f}, 0.44f, 0.5f, 1.0f);
    break;
  case ModuleKind::Dock:
    // A berth open to the top, with two moorings.
    Polyline(_draw, _center, half, width, _color,
             {{-0.6f, -0.8f}, {-0.6f, 0.35f}, {-0.35f, 0.7f}, {0.35f, 0.7f}, {0.6f, 0.35f}, {0.6f, -0.8f}});
    Polyline(_draw, _center, half, width, _color, {{-0.2f, -0.55f}, {-0.2f, 0.3f}});
    Polyline(_draw, _center, half, width, _color, {{0.2f, -0.55f}, {0.2f, 0.3f}});
    break;
  case ModuleKind::Habitat:
    // A dome on the ground, with its ribs.
    ArcIn(_draw, _center, half, width, _color, {0.0f, 0.45f}, 0.8f, 0.5f, 1.0f);
    Polyline(_draw, _center, half, width, _color, {{-0.95f, 0.45f}, {0.95f, 0.45f}});
    Polyline(_draw, _center, half, width, _color, {{-0.35f, 0.45f}, {-0.35f, -0.25f}});
    Polyline(_draw, _center, half, width, _color, {{0.35f, 0.45f}, {0.35f, -0.25f}});
    break;
  }
}

void DrawPlus(DrawList& _draw, Point _center, float _sizePixels, float _widthPixels, Color _color)
{
  const float half = _sizePixels * 0.5f;
  _draw.Line({_center.x - half, _center.y}, {_center.x + half, _center.y}, _widthPixels, _color);
  _draw.Line({_center.x, _center.y - half}, {_center.x, _center.y + half}, _widthPixels, _color);
}

void DrawMaterialsSign(DrawList& _draw, Point _center, float _sizePixels, Color _color)
{
  // A cube seen from a corner.
  const float half = _sizePixels * 0.5f;
  const float width = std::max(SIGN_LINE_MINIMUM_PIXELS, _sizePixels * SIGN_LINE_SHARE);
  Polyline(_draw, _center, half, width, _color,
           {{0.0f, -0.9f}, {0.8f, -0.45f}, {0.8f, 0.45f}, {0.0f, 0.9f}, {-0.8f, 0.45f}, {-0.8f, -0.45f}}, true);
  Polyline(_draw, _center, half, width, _color, {{-0.8f, -0.45f}, {0.0f, 0.0f}, {0.8f, -0.45f}});
  Polyline(_draw, _center, half, width, _color, {{0.0f, 0.0f}, {0.0f, 0.9f}});
}

void DrawPropellantSign(DrawList& _draw, Point _center, float _sizePixels, Color _color)
{
  // A drop.
  const float half = _sizePixels * 0.5f;
  const float width = std::max(SIGN_LINE_MINIMUM_PIXELS, _sizePixels * SIGN_LINE_SHARE);
  ArcIn(_draw, _center, half, width, _color, {0.0f, 0.3f}, 0.55f, -0.08f, 0.58f);
  Polyline(_draw, _center, half, width, _color, {{-0.53f, 0.16f}, {0.0f, -0.9f}, {0.53f, 0.16f}});
}

namespace
{

/// A direction, in doubles.
struct Direction
{
  double x = 0.0;
  double y = 0.0;
  double z = 0.0;
};

/// What NearBodyFacing takes from a body that no pixel changes, worked out once for a grid of pixels: LitShare asks for
/// 4,096 pixels a frame, and in the tests' build, which is not optimised, that was most of a frame's cost (ADR-020).
struct NearBodyFrame
{
  double focal = 1.0;
  double eye = 0.0;
  double halfWidth = 0.0;
  double halfHeight = 0.0;
  double offsetX = 0.0;
  double offsetY = 0.0;
  Direction right;
  Direction up;
  Direction toward;
  Direction light;
  double lightLength = 0.0;
};

[[nodiscard]] NearBodyFrame FrameOf(const LitNearBody& _near) noexcept
{
  const NeuronClient::NearBodyView& view = _near.view;
  NearBodyFrame frame;
  frame.focal = std::max(1e-6, static_cast<double>(view.focalPixels));
  frame.eye = static_cast<double>(view.distanceRadii);
  frame.halfWidth = _near.viewport.width * 0.5;
  frame.halfHeight = _near.viewport.height * 0.5;
  frame.offsetX = view.axisOffsetPixels[0];
  frame.offsetY = view.axisOffsetPixels[1];
  frame.right = {view.right[0], view.right[1], view.right[2]};
  frame.up = {view.up[0], view.up[1], view.up[2]};
  frame.toward = {view.toward[0], view.toward[1], view.toward[2]};
  std::array<double, 3> light = {};
  for (std::size_t axis = 0; axis < 3; ++axis)
  {
    light[axis] = _near.light[0] * view.right[axis] + _near.light[1] * view.up[axis] + _near.light[2] * view.toward[axis];
  }
  frame.light = {light[0], light[1], light[2]};
  frame.lightLength = std::sqrt(light[0] * light[0] + light[1] * light[1] + light[2] * light[2]);
  return frame;
}

/// NearBodyFacing for the pixel _pixel of a body's frame.
[[nodiscard]] std::optional<float> FacingIn(const NearBodyFrame& _frame, Point _pixel) noexcept
{
  const double across = (static_cast<double>(_pixel.x) - _frame.halfWidth - _frame.offsetX) / _frame.focal;
  const double down = (static_cast<double>(_pixel.y) - _frame.halfHeight - _frame.offsetY) / _frame.focal;
  double rayX = across * _frame.right.x - down * _frame.up.x - _frame.toward.x;
  double rayY = across * _frame.right.y - down * _frame.up.y - _frame.toward.y;
  double rayZ = across * _frame.right.z - down * _frame.up.z - _frame.toward.z;
  const double length = std::sqrt(rayX * rayX + rayY * rayY + rayZ * rayZ);
  rayX /= length;
  rayY /= length;
  rayZ /= length;
  // t^2 + 2 t D ray.y + D^2 - 1 = 0: the nearer root, where the ray first meets the sphere.
  const double b = _frame.eye * rayY;
  const double discriminant = b * b - _frame.eye * _frame.eye + 1.0;
  if (_frame.eye <= 1.0 || discriminant < 0.0 || -b - std::sqrt(discriminant) <= 0.0)
  {
    return std::nullopt;
  }
  const double t = -b - std::sqrt(discriminant);
  const double normalX = rayX * t;
  const double normalY = rayY * t + _frame.eye;
  const double normalZ = rayZ * t;
  const double normalLength = std::sqrt(normalX * normalX + normalY * normalY + normalZ * normalZ);
  if (_frame.lightLength <= 0.0 || normalLength <= 0.0)
  {
    return std::nullopt;
  }
  return static_cast<float>((normalX * _frame.light.x + normalY * _frame.light.y + normalZ * _frame.light.z) /
                            (_frame.lightLength * normalLength));
}

} // namespace

std::optional<float> NearBodyFacing(const LitNearBody& _near, Point _pixel) noexcept
{
  return FacingIn(FrameOf(_near), _pixel);
}

float LitShare(const NeuronClient::Rect& _view, std::span<const LitDisc> _discs, std::span<const NeuronClient::Rect> _solids,
               const LitNearBody* _near) noexcept
{
  constexpr int SAMPLES = 64; // a side of the grid: 4,096 samples, a percent of the view a sample is far finer than the curve needs
  if (_view.Width() <= 0.0f || _view.Height() <= 0.0f)
  {
    return 0.0f;
  }
  const NearBodyFrame frame = _near != nullptr ? FrameOf(*_near) : NearBodyFrame{};
  float lit = 0.0f;
  for (int row = 0; row < SAMPLES; ++row)
  {
    for (int column = 0; column < SAMPLES; ++column)
    {
      const Point at = {_view.left + (static_cast<float>(column) + 0.5f) * _view.Width() / SAMPLES,
                        _view.top + (static_cast<float>(row) + 0.5f) * _view.Height() / SAMPLES};
      float brightest = 0.0f;
      for (const NeuronClient::Rect& solid : _solids)
      {
        if (solid.Contains(at))
        {
          brightest = 1.0f;
        }
      }
      for (const LitDisc& disc : _discs)
      {
        if (disc.radiusPixels <= 0.0f)
        {
          continue;
        }
        // The sphere's normal under the sample, as seen: right, up and toward the viewer. It is day where the light falls.
        const float x = (at.x - disc.center.x) / disc.radiusPixels;
        const float y = (disc.center.y - at.y) / disc.radiusPixels;
        const float z2 = 1.0f - x * x - y * y;
        if (z2 > 0.0f && x * disc.light[0] + y * disc.light[1] + std::sqrt(z2) * disc.light[2] > 0.0f)
        {
          brightest = std::max(brightest, disc.weight);
        }
      }
      // A sample at 1 or over asks the body nothing: it counts 1 either way.
      if (brightest < 1.0f && _near != nullptr && FacingIn(frame, at).value_or(0.0f) > 0.0f)
      {
        brightest = 1.0f;
      }
      lit += std::clamp(brightest, 0.0f, 1.0f);
    }
  }
  return lit / static_cast<float>(SAMPLES * SAMPLES);
}

float SkyBrightness(float _litShare) noexcept
{
  return 1.0f / (1.0f + SKY_DIMMING_GAIN * std::clamp(_litShare, 0.0f, 1.0f));
}

std::optional<Point> SkyPixel(const StationSky& _sky, NeuronClient::Size _viewport, const std::array<float, 3>& _direction) noexcept
{
  // BackdropPS.hlsl's place for a star seen along _direction: the camera looks along -toward, about its axis.
  const NeuronClient::ViewBasis& basis = _sky.basis;
  const auto dot = [&](const std::array<float, 3>& _axis)
  { return _direction[0] * _axis[0] + _direction[1] * _axis[1] + _direction[2] * _axis[2]; };
  const float depth = -dot(basis.toward);
  if (depth <= 0.0f)
  {
    return std::nullopt;
  }
  return Point{_viewport.width * 0.5f + basis.axisOffsetPixels[0] + _sky.focalPixels * dot(basis.right) / depth,
               _viewport.height * 0.5f + basis.axisOffsetPixels[1] - _sky.focalPixels * dot(basis.up) / depth};
}

void DrawStationSky(NeuronClient::Ui& _ui, const NeuronClient::Rect& _area, const StationSky& _sky)
{
  // The tint scales the whole sky, nebula and stars alike, as an exposure does; it is never above the map's.
  const float brightness = std::clamp(_sky.brightness, 0.0f, 1.0f);
  _ui.Draw().SetViewBasis(_sky.basis);
  _ui.Draw().FillBackdrop(_area, _sky.focalPixels, _ui.Pixels(SKY_STAR_CELL_MILLIMETERS), Color{brightness, brightness, brightness, 1.0f},
                          _sky.starFocalPixels);
  _ui.Draw().SetViewBasis({});
}

void DrawDashedOutline(DrawList& _draw, std::span<const Point> _points, float _widthPixels, Color _color, float _dashPixels)
{
  if (_points.size() < 2 || _dashPixels <= 0.0f)
  {
    return;
  }
  for (std::size_t index = 0; index < _points.size(); ++index)
  {
    const Point from = _points[index];
    const Point to = _points[(index + 1) % _points.size()];
    const float length = std::hypot(to.x - from.x, to.y - from.y);
    const int dashes = std::max(1, static_cast<int>(std::round(length / (2.0f * _dashPixels))));
    for (int dash = 0; dash < dashes; ++dash)
    {
      const float a = (static_cast<float>(dash) + 0.25f) / static_cast<float>(dashes);
      const float b = (static_cast<float>(dash) + 0.75f) / static_cast<float>(dashes);
      _draw.Line({from.x + (to.x - from.x) * a, from.y + (to.y - from.y) * a}, {from.x + (to.x - from.x) * b, from.y + (to.y - from.y) * b},
                 _widthPixels, _color);
    }
  }
}

void DrawFacilityMark(NeuronClient::Ui& _ui, std::optional<ModuleKind> _kind, FacilityState _state, Point _center, float _half)
{
  const NeuronClient::Theme& theme = _ui.Colors();
  const std::optional<FacilityFamily> family = _kind.has_value() ? std::optional<FacilityFamily>{FamilyOf(*_kind)} : std::nullopt;
  const std::vector<Point> outline = FacilityOutline(family, _center, _half);
  const std::vector<Point> halo = FacilityOutline(family, _center, _half * 1.16f);
  const bool standing = _state == FacilityState::Operational || _state == FacilityState::OutputLost || _state == FacilityState::Idle;
  const bool faint = _state == FacilityState::Free || _state == FacilityState::NotBuilt;

  // The halo first: a ground a little larger than the shape and darker than any surface, so an edge in
  // the accent colour still reads against lit ice.
  _ui.FillPolygon(halo, Color{0.0f, 0.0f, 0.0f, faint ? 0.30f : 0.50f});
  _ui.FillPolygon(outline,
                  standing ? theme.panel.WithAlpha(NeuronClient::SURFACE_SHEET_ALPHA) : theme.background.WithAlpha(faint ? 0.45f : 0.7f));

  const float edgeWidth = std::max(1.5f, _half * 0.09f);
  const Color edge = _state == FacilityState::OutputLost ? theme.warning
                     : _state == FacilityState::Idle     ? theme.needs
                     : faint                             ? theme.accent.WithAlpha(0.6f)
                                                         : theme.accent;
  if (standing || _state == FacilityState::Building)
  {
    for (std::size_t index = 0; index < outline.size(); ++index)
    {
      _ui.Draw().Line(outline[index], outline[(index + 1) % outline.size()], edgeWidth, edge);
    }
  }
  else
  {
    DrawDashedOutline(_ui.Draw(), outline, edgeWidth, edge, std::max(3.0f, _half * 0.22f));
  }

  const float sign = _half * 0.8f;
  if (!_kind.has_value())
  {
    DrawPlus(_ui.Draw(), _center, _half * 0.6f, edgeWidth, theme.text.WithAlpha(0.8f));
  }
  else
  {
    const Point signAt = family == FacilityFamily::Shield ? Point{_center.x, _center.y - _half * 0.05f} : _center;
    const Color signColor = standing                            ? theme.text
                            : _state == FacilityState::NotBuilt ? theme.text.WithAlpha(NOT_BUILT_SIGN_OPACITY)
                            : _state == FacilityState::Building ? theme.text.WithAlpha(0.75f)
                                                                : theme.mutedText;
    DrawModuleSign(_ui.Draw(), *_kind, signAt, sign, signColor);
  }
}

} // namespace GameApp
