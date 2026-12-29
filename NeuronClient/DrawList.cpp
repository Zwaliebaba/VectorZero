#include "pch.h"

#include "DrawList.h"

#include <algorithm>
#include <cmath>

namespace NeuronClient
{

void DrawList::Clear() noexcept
{
  m_shapes.clear();
  m_texts.clear();
  m_batches.clear();
  m_meshPasses.clear();
  m_meshes.clear();
  m_meshLights.clear();
  m_meshLightIndices.clear();
  m_terrains.clear();
  m_terrainSites.clear();
  m_terrainMarks.clear();
  m_bases.clear(); // no allocation: an index the list does not hold is the identity (BasisAt)
  m_basis = 0;
}

ViewBasis DrawList::BasisAt(std::size_t _index) const noexcept
{
  return _index < m_bases.size() ? m_bases[_index] : ViewBasis{};
}

void DrawList::SetViewBasis(const ViewBasis& _basis)
{
  if (m_bases.empty())
  {
    m_bases.emplace_back(); // the identity is index 0, as every batch drawn before it took it to be
  }
  const auto found = std::ranges::find(m_bases, _basis);
  if (found != m_bases.end())
  {
    m_basis = static_cast<std::size_t>(found - m_bases.begin());
    return;
  }
  m_bases.push_back(_basis);
  m_basis = m_bases.size() - 1;
}

void DrawList::FadeSince(const Mark& _mark, float _alpha) noexcept
{
  const float alpha = std::clamp(_alpha, 0.0f, 1.0f);
  // A shape's colour is premultiplied, so all four of its parts scale; a text's is not, so its alpha alone.
  for (std::size_t index = _mark.shapes; index < m_shapes.size(); ++index)
  {
    for (float& part : m_shapes[index].color)
    {
      part *= alpha;
    }
  }
  for (std::size_t index = _mark.texts; index < m_texts.size(); ++index)
  {
    m_texts[index].color.alpha *= alpha;
  }
}

void DrawList::FillBackdrop(const Rect& _rect, float _focalPixels, float _starCellPixels, Color _color, float _starFocalPixels)
{
  if (_rect.Width() <= 0.0f || _rect.Height() <= 0.0f || _color.alpha <= 0.0f)
  {
    return;
  }
  ShapeInstance shape;
  shape.x0 = _rect.left;
  shape.y0 = _rect.top;
  shape.x1 = _rect.right;
  shape.y1 = _rect.bottom;
  // The backdrop pipeline reads the focal length from the radius and a star cell's side from the
  // thickness, which a rectangle that fills itself does not need.
  shape.radius = std::max(_focalPixels, 1.0f);
  shape.thickness = std::max(_starCellPixels, 1.0f);
  shape.padding = _starFocalPixels > 0.0f ? _starFocalPixels : shape.radius;
  shape.kind = ShapeKind::Backdrop;
  shape.color = {_color.red * _color.alpha, _color.green * _color.alpha, _color.blue * _color.alpha, _color.alpha};
  m_shapes.push_back(shape);
  Extend(BatchKind::Backdrop, m_shapes.size() - 1);
}

void DrawList::FillRect(const Rect& _rect, Color _color, float _cornerRadiusPixels)
{
  StrokeRect(_rect, _color, 0.0f, _cornerRadiusPixels);
}

void DrawList::StrokeRect(const Rect& _rect, Color _color, float _thicknessPixels, float _cornerRadiusPixels)
{
  ShapeInstance shape;
  shape.x0 = _rect.left;
  shape.y0 = _rect.top;
  shape.x1 = _rect.right;
  shape.y1 = _rect.bottom;
  shape.radius = std::clamp(_cornerRadiusPixels, 0.0f, std::min(_rect.Width(), _rect.Height()) * 0.5f);
  shape.thickness = std::max(0.0f, _thicknessPixels);
  shape.kind = ShapeKind::Box;
  AddShape(shape, _color);
}

void DrawList::FillGradient(const Rect& _rect, Color _color, float _bottomShare, float _cornerRadiusPixels)
{
  if (_rect.Width() <= 0.0f || _rect.Height() <= 0.0f || _color.alpha <= 0.0f)
  {
    return;
  }
  ShapeInstance shape;
  shape.x0 = _rect.left;
  shape.y0 = _rect.top;
  shape.x1 = _rect.right;
  shape.y1 = _rect.bottom;
  shape.radius = std::clamp(_cornerRadiusPixels, 0.0f, std::min(_rect.Width(), _rect.Height()) * 0.5f);
  shape.padding = std::clamp(_bottomShare, 0.0f, 1.0f);
  shape.kind = ShapeKind::GradientBox;
  AddShape(shape, _color);
}

void DrawList::FillPlanet(Point _center, float _radiusPixels, PlanetMaterial _material, Color _color, float _lightRight, float _lightUp,
                          float _lightToward)
{
  if (_radiusPixels <= 0.0f || _color.alpha <= 0.0f)
  {
    return;
  }
  FillSphere(_center, _radiusPixels, _color, _lightRight, _lightUp, _lightToward);
  const auto material = static_cast<std::uint32_t>(_material);
  const std::uint32_t side = _lightToward >= 0.0f ? 0u : 1u;
  m_shapes.back().kind = static_cast<ShapeKind>(4u + 2u * std::min(material, 2u) + side);
}

void DrawList::FillSurface(Point _center, float _radiusPixels, SurfacePalette _palette, std::uint32_t _seed, Color _color,
                           float _lightRight, float _lightUp, float _lightToward)
{
  if (_radiusPixels <= 0.0f || _color.alpha <= 0.0f)
  {
    return;
  }
  float length = std::sqrt(_lightRight * _lightRight + _lightUp * _lightUp + _lightToward * _lightToward);
  if (!(length > 0.0f))
  {
    _lightRight = 0.0f;
    _lightUp = 0.0f;
    _lightToward = 1.0f;
    length = 1.0f;
  }
  ShapeInstance shape;
  shape.x0 = _center.x - _radiusPixels;
  shape.y0 = _center.y - _radiusPixels;
  shape.x1 = _center.x + _radiusPixels;
  shape.y1 = _center.y + _radiusPixels;
  // The planets pipeline reads the palette and the seed from the radius, which it does not need: the
  // quad gives the disc (PlanetPS.hlsl).
  shape.radius = static_cast<float>(static_cast<std::uint32_t>(_palette) * SURFACE_SEED_SPAN + _seed % SURFACE_SEED_SPAN);
  shape.thickness = _lightRight / length;
  shape.padding = _lightUp / length;
  shape.kind = _lightToward >= 0.0f ? ShapeKind::SurfaceFront : ShapeKind::SurfaceBehind;
  shape.color = {_color.red * _color.alpha, _color.green * _color.alpha, _color.blue * _color.alpha, _color.alpha};
  m_shapes.push_back(shape);
  Extend(BatchKind::Surfaces, m_shapes.size() - 1);
}

void DrawList::FillSurfaceNear(const Rect& _area, const NearBodyView& _view, SurfacePalette _palette, std::uint32_t _seed, Color _color,
                               float _lightRight, float _lightUp, float _lightToward)
{
  if (_area.Width() <= 0.0f || _area.Height() <= 0.0f || _color.alpha <= 0.0f || !(_view.focalPixels > 0.0f) ||
      !(_view.distanceRadii > 1.0f))
  {
    return;
  }
  float length = std::sqrt(_lightRight * _lightRight + _lightUp * _lightUp + _lightToward * _lightToward);
  if (!(length > 0.0f))
  {
    _lightRight = 0.0f;
    _lightUp = 0.0f;
    _lightToward = 1.0f;
    length = 1.0f;
  }
  // The planets pipeline builds each pixel's ray from the basis: its right and up are sent a pixel long, so a pixel's
  // offset from the axis times them is the ray's part across the view, and the body's distance rides with them.
  const ViewBasis previous = BasisAt(m_basis);
  const float perPixel = 1.0f / _view.focalPixels;
  const auto scaled = [perPixel](const std::array<float, 3>& _axis)
  { return std::array<float, 3>{_axis[0] * perPixel, _axis[1] * perPixel, _axis[2] * perPixel}; };
  SetViewBasis({scaled(_view.right), scaled(_view.up), _view.toward, _view.axisOffsetPixels, _view.distanceRadii});
  ShapeInstance shape;
  shape.x0 = _area.left;
  shape.y0 = _area.top;
  shape.x1 = _area.right;
  shape.y1 = _area.bottom;
  const std::uint32_t palette = static_cast<std::uint32_t>(_palette) + (_view.relief ? SURFACE_RELIEF_SPAN : 0u);
  shape.radius = static_cast<float>(palette * SURFACE_SEED_SPAN + _seed % SURFACE_SEED_SPAN);
  shape.thickness = _lightRight / length;
  shape.padding = _lightUp / length;
  shape.kind = _lightToward >= 0.0f ? ShapeKind::SurfaceNearFront : ShapeKind::SurfaceNearBehind;
  shape.color = {_color.red * _color.alpha, _color.green * _color.alpha, _color.blue * _color.alpha, _color.alpha};
  m_shapes.push_back(shape);
  Extend(BatchKind::Surfaces, m_shapes.size() - 1);
  SetViewBasis(previous);
}

void DrawList::FillCircle(Point _center, float _radiusPixels, Color _color)
{
  StrokeCircle(_center, _radiusPixels, 0.0f, _color);
}

void DrawList::FillSphere(Point _center, float _radiusPixels, Color _color, float _lightRight, float _lightUp, float _lightToward)
{
  // The shader rebuilds the light's part towards the viewer from the other two, so they are sent
  // as a unit vector; a light of no length is taken as straight at the viewer.
  float length = std::sqrt(_lightRight * _lightRight + _lightUp * _lightUp + _lightToward * _lightToward);
  if (!(length > 0.0f))
  {
    _lightRight = 0.0f;
    _lightUp = 0.0f;
    _lightToward = 1.0f;
    length = 1.0f;
  }
  ShapeInstance shape;
  shape.x0 = _center.x - _radiusPixels;
  shape.y0 = _center.y - _radiusPixels;
  shape.x1 = _center.x + _radiusPixels;
  shape.y1 = _center.y + _radiusPixels;
  shape.radius = _radiusPixels;
  shape.thickness = _lightRight / length;
  shape.padding = _lightUp / length;
  shape.kind = _lightToward >= 0.0f ? ShapeKind::SphereFront : ShapeKind::SphereBehind;
  AddShape(shape, _color);
}

void DrawList::FillGlow(Point _center, float _radiusPixels, Color _color)
{
  ShapeInstance shape;
  shape.x0 = _center.x - _radiusPixels;
  shape.y0 = _center.y - _radiusPixels;
  shape.x1 = _center.x + _radiusPixels;
  shape.y1 = _center.y + _radiusPixels;
  shape.radius = _radiusPixels;
  shape.kind = ShapeKind::Glow;
  AddShape(shape, _color);
}

namespace
{

/// Wall-clock seconds into the star's period, which a float holds to a fraction of a millisecond.
[[nodiscard]] float StarPhaseSeconds(double _seconds) noexcept
{
  const double into = std::fmod(_seconds, STAR_PERIOD_SECONDS);
  return static_cast<float>(into < 0.0 ? into + STAR_PERIOD_SECONDS : into);
}

} // namespace

void DrawList::FillPhotosphere(Point _center, float _radiusPixels, Color _color, double _seconds)
{
  if (_radiusPixels <= 0.0f || _color.alpha <= 0.0f)
  {
    return;
  }
  ShapeInstance shape;
  shape.x0 = _center.x - _radiusPixels;
  shape.y0 = _center.y - _radiusPixels;
  shape.x1 = _center.x + _radiusPixels;
  shape.y1 = _center.y + _radiusPixels;
  shape.radius = _radiusPixels;
  // The stars pipeline reads the time from the thickness, which a disc does not need (StarPS.hlsl).
  shape.thickness = StarPhaseSeconds(_seconds);
  shape.kind = ShapeKind::Photosphere;
  shape.color = {_color.red * _color.alpha, _color.green * _color.alpha, _color.blue * _color.alpha, _color.alpha};
  m_shapes.push_back(shape);
  Extend(BatchKind::Stars, m_shapes.size() - 1);
}

void DrawList::AddCorona(Point _center, float _radiusPixels, float _reachPixels, Color _color, float _strength, double _seconds)
{
  if (_radiusPixels <= 0.0f || _reachPixels <= _radiusPixels || _strength <= 0.0f || _color.alpha <= 0.0f)
  {
    return;
  }
  ShapeInstance shape;
  shape.x0 = _center.x - _reachPixels;
  shape.y0 = _center.y - _reachPixels;
  shape.x1 = _center.x + _reachPixels;
  shape.y1 = _center.y + _reachPixels;
  shape.radius = _radiusPixels;
  shape.thickness = StarPhaseSeconds(_seconds);
  shape.kind = ShapeKind::Corona;
  shape.padding = std::min(_strength, 1.0f);
  shape.color = {_color.red * _color.alpha, _color.green * _color.alpha, _color.blue * _color.alpha, _color.alpha};
  m_shapes.push_back(shape);
  Extend(BatchKind::Coronas, m_shapes.size() - 1);
}

void DrawList::StrokeCircle(Point _center, float _radiusPixels, float _thicknessPixels, Color _color)
{
  const Rect box = {_center.x - _radiusPixels, _center.y - _radiusPixels, _center.x + _radiusPixels, _center.y + _radiusPixels};
  StrokeRect(box, _color, _thicknessPixels, _radiusPixels);
}

void DrawList::Line(Point _from, Point _to, float _widthPixels, Color _color)
{
  ShapeInstance shape;
  shape.x0 = _from.x;
  shape.y0 = _from.y;
  shape.x1 = _to.x;
  shape.y1 = _to.y;
  shape.radius = std::max(0.0f, _widthPixels) * 0.5f;
  shape.kind = ShapeKind::Segment;
  AddShape(shape, _color);
}

void DrawList::Polyline(std::span<const Point> _points, float _widthPixels, Color _color, float _leastChordPixels)
{
  if (_points.size() < 2 || _color.alpha <= 0.0f)
  {
    return;
  }
  ShapeInstance shape;
  shape.radius = std::max(0.0f, _widthPixels) * 0.5f;
  shape.kind = ShapeKind::Chord;
  Point from = _points.front();
  for (std::size_t index = 1; index < _points.size(); ++index)
  {
    const Point to = _points[index];
    const bool last = index + 1 == _points.size();
    if (!last && std::hypot(to.x - from.x, to.y - from.y) < _leastChordPixels)
    {
      continue;
    }
    if (to.x == from.x && to.y == from.y)
    {
      continue;
    }
    shape.x0 = from.x;
    shape.y0 = from.y;
    shape.x1 = to.x;
    shape.y1 = to.y;
    AddShape(shape, _color);
    from = to;
  }
}

void DrawList::Text(std::wstring_view _text, const TextStyle& _style, const Rect& _bounds, Color _color)
{
  if (_text.empty() || _color.alpha <= 0.0f)
  {
    return;
  }
  m_texts.push_back({std::wstring(_text), _style, _bounds, _color});
  Extend(BatchKind::Text, m_texts.size() - 1);
}

void DrawList::Append(const DrawList& _other)
{
  const std::size_t before = m_basis;
  for (const Batch& batch : _other.m_batches)
  {
    SetViewBasis(_other.BasisAt(batch.basis));
    for (std::size_t index = batch.first; index < batch.first + batch.count; ++index)
    {
      if (batch.kind == BatchKind::Meshes)
      {
        const MeshPass& pass = _other.m_meshPasses[index];
        DrawMeshes(pass.scene, std::span(_other.m_meshes).subspan(pass.first, pass.count),
                   std::span(_other.m_meshLights).subspan(pass.firstLight, pass.lightCount),
                   std::span(_other.m_meshLightIndices).subspan(pass.firstLightIndex, pass.lightIndexCount), pass.frame);
      }
      else if (batch.kind == BatchKind::Terrain)
      {
        const TerrainPass& pass = _other.m_terrains[index];
        DrawTerrain(pass.view, pass.area, std::span(_other.m_terrainSites).subspan(pass.firstSite, pass.siteCount),
                    std::span(_other.m_terrainMarks).subspan(pass.firstMark, pass.markCount), pass.rimPixels);
      }
      else if (batch.kind != BatchKind::Text)
      {
        m_shapes.push_back(_other.m_shapes[index]);
        Extend(batch.kind, m_shapes.size() - 1);
      }
      else
      {
        m_texts.push_back(_other.m_texts[index]);
        Extend(BatchKind::Text, m_texts.size() - 1);
      }
    }
  }
  // What is drawn after the appended list is laid on the basis that was in force before it.
  m_basis = before;
}

void DrawList::DrawMeshes(const MeshScene& _scene, std::span<const MeshInstance> _instances, std::span<const MeshLight> _lights,
                          std::span<const std::uint32_t> _lightIndices, const MeshTransform& _frame)
{
  if (_instances.empty())
  {
    return;
  }
  m_meshPasses.push_back({_scene, m_meshes.size(), _instances.size(), m_meshLights.size(), _lights.size(), m_meshLightIndices.size(),
                          _lightIndices.size(), _frame});
  m_meshes.insert(m_meshes.end(), _instances.begin(), _instances.end());
  m_meshLights.insert(m_meshLights.end(), _lights.begin(), _lights.end());
  m_meshLightIndices.insert(m_meshLightIndices.end(), _lightIndices.begin(), _lightIndices.end());
  Extend(BatchKind::Meshes, m_meshPasses.size() - 1);
}

void DrawList::DrawTerrain(const TerrainView& _view, const TerrainArea& _area, std::span<const std::array<float, 2>> _sites,
                           std::span<const TerrainMark> _marks, float _rimPixels)
{
  if (_area.widthPixels == 0 || _area.heightPixels == 0)
  {
    return;
  }
  m_terrains.push_back({_view, _area, _rimPixels, m_terrainSites.size(), _sites.size(), m_terrainMarks.size(), _marks.size()});
  m_terrainSites.insert(m_terrainSites.end(), _sites.begin(), _sites.end());
  m_terrainMarks.insert(m_terrainMarks.end(), _marks.begin(), _marks.end());
  Extend(BatchKind::Terrain, m_terrains.size() - 1);
}

void DrawList::AddShape(const ShapeInstance& _shape, Color _color)
{
  if (_color.alpha <= 0.0f)
  {
    return;
  }
  ShapeInstance shape = _shape;
  shape.color = {_color.red * _color.alpha, _color.green * _color.alpha, _color.blue * _color.alpha, _color.alpha};
  m_shapes.push_back(shape);
  Extend(BatchKind::Shapes, m_shapes.size() - 1);
}

void DrawList::Extend(BatchKind _kind, std::size_t _index)
{
  if (!m_batches.empty() && m_batches.back().kind == _kind && m_batches.back().basis == m_basis)
  {
    ++m_batches.back().count;
    return;
  }
  m_batches.push_back({_kind, _index, 1, m_basis});
}

} // namespace NeuronClient
