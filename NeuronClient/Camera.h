#pragma once

#include "Geometry.h"

#include <optional>
#include <utility>
#include <vector>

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

  /// The world position drawn at _screen: the inverse of ToScreen, in double.
  [[nodiscard]] WorldPoint ToWorld(Point _screen) const noexcept;

  /// The part of the line from _from to _to that lies within _marginPixels of the viewport, in
  /// pixels, or nothing when none of it does. It is clipped in double before it is narrowed, so a
  /// line whose ends are a hundred billion pixels away still lands on the right pixels, and the
  /// shader never measures a distance to a point it cannot hold.
  [[nodiscard]] std::optional<std::pair<Point, Point>> ClipSegment(WorldPoint _from, WorldPoint _to, float _marginPixels) const noexcept;

  /// The part of the circle of _radiusUnits about _center that can be seen within _marginPixels of
  /// the viewport, as a polyline in pixels that strays from the true circle by at most
  /// _tolerancePixels: consecutive points are joined. Empty when no part of it can be seen. It is
  /// worked out in double, round the point of the circle nearest the view, so an orbit 36 AU across
  /// seen 100 km wide is a short straight run of the right pixels, not a circle the GPU cannot hold.
  [[nodiscard]] std::vector<Point> CirclePolyline(WorldPoint _center, double _radiusUnits, float _marginPixels,
                                                  float _tolerancePixels) const;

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
  [[nodiscard]] Size Viewport() const noexcept
  {
    return m_viewport;
  }

  /// No polyline from CirclePolyline has more points than this.
  static constexpr int MOST_CIRCLE_POINTS = 257;

private:
  struct PixelPoint
  {
    double x = 0.0;
    double y = 0.0;
  };

  /// ToScreen, before it is narrowed to float.
  [[nodiscard]] PixelPoint ToPixelPoint(WorldPoint _world) const noexcept;

  WorldPoint m_center;
  double m_pixelsPerUnit = 1.0;
  Size m_viewport;
};

/// The part of the line from _from to _to inside _rect, or nothing when none of it is. For lines
/// already in pixels and near the screen, such as the chords of Camera::CirclePolyline.
[[nodiscard]] std::optional<std::pair<Point, Point>> ClipToRect(Point _from, Point _to, const Rect& _rect) noexcept;

} // namespace NeuronClient
