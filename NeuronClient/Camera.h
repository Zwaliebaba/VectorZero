#pragma once

#include "Geometry.h"

namespace NeuronClient
{

/// A position in the world, in whatever unit the caller works in. Double, because the game's world
/// is 36 AU across and must still resolve a metre (MvpPlan 3.3).
struct WorldPoint
{
  double x = 0.0;
  double y = 0.0;
};

/// Maps world positions to the screen. It keeps its centre and scale in double, subtracts the
/// centre before anything is narrowed, and only then converts to the float pixels the GPU takes, so
/// precision is lost on the distance from the centre of the view and never on the distance from
/// the origin of the world.
class Camera
{
public:
  /// Centres the view on _center with _widthUnits of the world across the viewport. World y points
  /// up; screen y points down.
  void Frame(WorldPoint _center, double _widthUnits, Size _viewportPixels) noexcept;

  [[nodiscard]] Point ToScreen(WorldPoint _world) const noexcept;

  /// A world length in pixels.
  [[nodiscard]] float ToPixels(double _units) const noexcept
  {
    return static_cast<float>(_units * m_pixelsPerUnit);
  }

  [[nodiscard]] WorldPoint Center() const noexcept
  {
    return m_center;
  }
  [[nodiscard]] double PixelsPerUnit() const noexcept
  {
    return m_pixelsPerUnit;
  }

private:
  WorldPoint m_center;
  double m_pixelsPerUnit = 1.0;
  Size m_viewport;
};

} // namespace NeuronClient
