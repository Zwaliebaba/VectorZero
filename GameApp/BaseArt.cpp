#include "pch.h"

#include "BaseArt.h"

#include <algorithm>
#include <cmath>
#include <cstddef>
#include <cstdint>
#include <initializer_list>
#include <numbers>
#include <span>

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
    // A wall with battlements.
    Polyline(_draw, _center, half, width, _color,
             {{-0.8f, 0.75f},
              {-0.8f, -0.6f},
              {-0.45f, -0.6f},
              {-0.45f, -0.25f},
              {-0.15f, -0.25f},
              {-0.15f, -0.6f},
              {0.15f, -0.6f},
              {0.15f, -0.25f},
              {0.45f, -0.25f},
              {0.45f, -0.6f},
              {0.8f, -0.6f},
              {0.8f, 0.75f}},
             true);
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

void DrawStarField(DrawList& _draw, const NeuronClient::Rect& _area, float _densityPerSquarePixel, std::uint32_t _seed)
{
  // A small linear congruential generator: the same field for the same area and seed, frame after frame.
  std::uint32_t state = _seed * 2'654'435'761u + 1u;
  const auto next = [&state]
  {
    state = state * 1'664'525u + 1'013'904'223u;
    return static_cast<float>(state >> 8) / static_cast<float>(1u << 24);
  };
  const float area = std::max(0.0f, _area.Width()) * std::max(0.0f, _area.Height());
  const auto count = static_cast<std::uint32_t>(std::min(area * _densityPerSquarePixel, 2'000.0f));
  for (std::uint32_t i = 0; i < count; ++i)
  {
    const Point at = {_area.left + next() * _area.Width(), _area.top + next() * _area.Height()};
    const float brightness = 0.25f + 0.55f * next() * next();
    const float radius = 0.6f + 1.1f * next() * next();
    _draw.FillCircle(at, radius, Color{0.85f, 0.9f, 1.0f, brightness});
  }
}

} // namespace GameApp
