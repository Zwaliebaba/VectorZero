#pragma once

#include "Geometry.h"

#include <numbers>
#include <optional>
#include <utility>
#include <vector>

namespace NeuronClient
{

/// A position in the world, in whatever unit the caller works in. Double, because the game's world
/// is 36 AU across and must still resolve a metre (MvpPlan 3.3). z is the height above the plane of
/// x and y, and is zero for anything that lies in it.
struct WorldPoint
{
  double x = 0.0;
  double y = 0.0;
  double z = 0.0;
};

/// A direction as the viewer sees it: to the right on the screen, up the screen, and out of the
/// screen towards the viewer.
struct ViewVector
{
  double right = 0.0;
  double up = 0.0;
  double toward = 0.0;
};

/// Maps world positions to the screen by an orthographic projection, so that a thing is drawn the
/// same size near or far. It keeps its centre and scale in double, subtracts the centre before
/// anything is narrowed, and only then converts to the float pixels the GPU takes, so precision is
/// lost on the distance from the centre of the view and never on the distance from the origin of
/// the world (ADR-017).
///
/// The camera looks at the plane z = 0 from above at an elevation: straight down at a right angle,
/// which is the default and draws the plane as a map, or tilted towards the viewer at a smaller
/// angle, with the world's x across the screen and its y going up and away (ADR-021). It never
/// turns about the vertical.
class Camera
{
public:
  /// Centres the view on _center with _widthUnits of the world across the viewport. World y points
  /// up the screen; screen y points down.
  void Frame(WorldPoint _center, double _widthUnits, Size _viewportPixels) noexcept;

  /// Looks at the plane from _radians above it: half pi looks straight down. A value outside
  /// (0, half pi] is held to it, a tenth of a degree being the least.
  void SetElevation(double _radians) noexcept;

  [[nodiscard]] Point ToScreen(WorldPoint _world) const noexcept;

  /// The point at height _z drawn at _screen: the inverse of ToScreen, in double, for a touch or a
  /// pivot. On the plane, z is zero.
  [[nodiscard]] WorldPoint ToPlane(Point _screen, double _z = 0.0) const noexcept;

  /// ToPlane at z = 0: the point of the plane drawn at _screen.
  [[nodiscard]] WorldPoint ToWorld(Point _screen) const noexcept
  {
    return ToPlane(_screen);
  }

  /// How far _world lies beyond the centre of the view, away from the viewer, in world units:
  /// negative on the near side. Looking straight down, it is how far below the centre it is.
  [[nodiscard]] double Depth(WorldPoint _world) const noexcept;

  /// The world direction (_dx, _dy, _dz) as the viewer sees it. A light's direction, for shading.
  [[nodiscard]] ViewVector ToView(double _dx, double _dy, double _dz) const noexcept;

  /// The part of the line from _from to _to that lies within _marginPixels of the viewport, in
  /// pixels, or nothing when none of it does. It is clipped in double before it is narrowed, so a
  /// line whose ends are a hundred billion pixels away still lands on the right pixels, and the
  /// shader never measures a distance to a point it cannot hold.
  [[nodiscard]] std::optional<std::pair<Point, Point>> ClipSegment(WorldPoint _from, WorldPoint _to, float _marginPixels) const noexcept;

  /// The part of the circle of _radiusUnits about _center, in the level plane at _center's height,
  /// that can be seen within _marginPixels of the viewport, as a polyline in pixels that strays from
  /// the projected circle by at most _tolerancePixels: consecutive points are joined. Empty when no
  /// part of it can be seen. Tilted, the circle is drawn as the ellipse it projects to. It is worked
  /// out in double, round the point of the circle nearest the view, so an orbit 36 AU across seen
  /// 100 km wide is a short straight run of the right pixels, not a circle the GPU cannot hold.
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
  [[nodiscard]] double ElevationRadians() const noexcept
  {
    return m_elevationRadians;
  }
  /// Whether the camera looks straight down, so that a circle in the plane is drawn as a circle.
  [[nodiscard]] bool LooksStraightDown() const noexcept
  {
    return m_cosElevation == 0.0;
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
  double m_elevationRadians = std::numbers::pi / 2.0; // straight down
  double m_sinElevation = 1.0;
  double m_cosElevation = 0.0;
};

/// The part of the line from _from to _to inside _rect, or nothing when none of it is. For lines
/// already in pixels and near the screen, such as the chords of Camera::CirclePolyline.
[[nodiscard]] std::optional<std::pair<Point, Point>> ClipToRect(Point _from, Point _to, const Rect& _rect) noexcept;

} // namespace NeuronClient
