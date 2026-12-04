#include "pch.h"

#include "Camera.h"

namespace NeuronClient
{

void Camera::Frame(WorldPoint _center, double _widthUnits, Size _viewportPixels) noexcept
{
  m_center = _center;
  m_viewport = _viewportPixels;
  m_pixelsPerUnit = _widthUnits > 0.0 ? static_cast<double>(_viewportPixels.width) / _widthUnits : 1.0;
}

Point Camera::ToScreen(WorldPoint _world) const noexcept
{
  const double x = (_world.x - m_center.x) * m_pixelsPerUnit + static_cast<double>(m_viewport.width) * 0.5;
  const double y = (m_center.y - _world.y) * m_pixelsPerUnit + static_cast<double>(m_viewport.height) * 0.5;
  return {static_cast<float>(x), static_cast<float>(y)};
}

} // namespace NeuronClient
