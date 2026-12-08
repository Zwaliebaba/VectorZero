#pragma once

#include "Camera.h"
#include "Geometry.h"

#include <optional>

namespace NeuronClient
{

/// A direction in the world, in the world's own unit-free terms: the camera's basis.
struct WorldVector
{
  double x = 0.0;
  double y = 0.0;
  double z = 0.0;
};

/// Where a world point is drawn: its pixel, and its depth in front of the camera, in world units.
/// A point behind the camera has a depth of zero or less, and its pixel is meaningless.
struct Projected
{
  Point pixel;
  double depth = 0.0;
};

/// A perspective camera over the plane z = 0, for the 3D system view (D200, ADR-045). It looks at
/// a focus on the plane, from a tilt off the plane's normal, held between TILT_LEAST_DEGREES and
/// TILT_MOST_DEGREES, and from a turn about the normal through the focus. Its scale is the world
/// units a pixel covers at the focus; the camera stands as far off as that scale asks.
///
/// Everything is worked in double relative to the focus, and narrowed to float only as a pixel, so
/// a point a hundred billion units from the origin still lands on the right pixel when the focus is
/// near it (ADR-017's rule, in 3D).
class PerspectiveCamera
{
public:
  static constexpr double FIELD_OF_VIEW_DEGREES = 30.0; // vertical
  static constexpr double TILT_LEAST_DEGREES = 20.0;
  static constexpr double TILT_MOST_DEGREES = 75.0;
  static constexpr double TILT_DEFAULT_DEGREES = 55.0;

  /// Looks at _focus, with _unitsPerPixel at the focus, on a viewport of _viewportPixels.
  void Frame(WorldPoint _focus, double _unitsPerPixel, Size _viewportPixels) noexcept;

  /// The tilt from the plane's normal, held to [TILT_LEAST_DEGREES, TILT_MOST_DEGREES].
  void SetTilt(double _radians) noexcept;
  /// The turn about the normal: any angle, kept in [0, two pi).
  void SetTurn(double _radians) noexcept;

  [[nodiscard]] Projected Project(WorldPoint _world) const noexcept;

  /// The point of the plane z = 0 drawn at _pixel, or nothing when the ray through it does not meet
  /// the plane in front of the camera.
  [[nodiscard]] std::optional<WorldPoint> ToPlane(Point _pixel) const noexcept;

  /// How many pixels a world unit is at _depth.
  [[nodiscard]] double PixelsPerUnitAt(double _depth) const noexcept;

  /// The world direction (_dx, _dy, _dz) as the viewer sees it: right, up the screen, and toward the
  /// viewer. A light's direction, for shading.
  [[nodiscard]] ViewVector ToView(double _dx, double _dy, double _dz) const noexcept;

  [[nodiscard]] WorldVector Right() const noexcept
  {
    return m_right;
  }
  [[nodiscard]] WorldVector Up() const noexcept
  {
    return m_up;
  }
  /// From the focus toward the camera.
  [[nodiscard]] WorldVector Toward() const noexcept
  {
    return m_toward;
  }
  [[nodiscard]] WorldPoint Focus() const noexcept
  {
    return m_focus;
  }
  [[nodiscard]] double UnitsPerPixel() const noexcept
  {
    return m_unitsPerPixel;
  }
  /// From the camera to the focus, in world units.
  [[nodiscard]] double Distance() const noexcept
  {
    return m_distance;
  }
  [[nodiscard]] double TiltRadians() const noexcept
  {
    return m_tiltRadians;
  }
  [[nodiscard]] double TurnRadians() const noexcept
  {
    return m_turnRadians;
  }
  [[nodiscard]] Size Viewport() const noexcept
  {
    return m_viewport;
  }
  /// The focal length in pixels: a unit at depth d is FocalPixels / d pixels.
  [[nodiscard]] double FocalPixels() const noexcept
  {
    return m_focalPixels;
  }

private:
  void Update() noexcept;

  WorldPoint m_focus;
  double m_unitsPerPixel = 1.0;
  Size m_viewport = {1.0f, 1.0f};
  double m_tiltRadians = TILT_DEFAULT_DEGREES * 0.017453292519943295;
  double m_turnRadians = 0.0;
  // Worked out from the above.
  double m_focalPixels = 1.0;
  double m_distance = 1.0;
  WorldVector m_right = {1.0, 0.0, 0.0};
  WorldVector m_up = {0.0, 1.0, 0.0};
  WorldVector m_toward = {0.0, 0.0, 1.0};
};

} // namespace NeuronClient
