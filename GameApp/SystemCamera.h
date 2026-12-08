#pragma once

#include "Geometry.h"
#include "PerspectiveCamera.h"
#include "StarSystem.h"
#include "Vec2.h"

#include <optional>

namespace GameApp
{

/// The 3D system view's scale, in metres per millimetre of screen at the focus (D200, Overhaul
/// 2.18): from close on a moon to the full system with Tessaly's ring and room round it.
inline constexpr double SYSTEM_VIEW_CLOSEST_METERS_PER_MILLIMETER = 1.0e6;
inline constexpr double SYSTEM_VIEW_WIDEST_METERS_PER_MILLIMETER = 3.5e10;
/// What the widest view holds across the view, however narrow: the full system with room round it,
/// 118 AU, as the widest scale holds it across a 508 mm desktop. A view narrower than that, as a
/// phone's, widens further, so that the full system fits it too (ADR-045).
inline constexpr double SYSTEM_VIEW_WIDEST_ACROSS_METERS = SYSTEM_VIEW_WIDEST_METERS_PER_MILLIMETER * 508.0;
/// Narrower than this the focus moves with the group nearest it, as the flat map's does (ADR-017).
inline constexpr double SYSTEM_VIEW_FOLLOW_BELOW_METERS_PER_MILLIMETER = 1.0e8;
/// A wheel notch away from the player narrows the view by this factor.
inline constexpr double SYSTEM_VIEW_WHEEL_NOTCH_FACTOR = 1.5;

/// The state of the 3D system view's camera (ADR-045): its focus on the plane, its scale, its tilt
/// and its turn. The focus is held in double as an offset from what it follows, a group's centre or
/// the star, and turned into a position only when a frame is drawn, by NeuronClient::PerspectiveCamera.
class SystemCamera
{
public:
  /// Looks at _focus with _metersPerMillimeter at it, the scale held to the view's range.
  void Frame(CommonLogic::Vec2 _focus, double _metersPerMillimeter, const CommonLogic::StarSystem& _system, double _timeSeconds);

  /// Narrows the view by _factor about _pivot, a pixel of the view, so that the point of the plane
  /// under it stays under it; a factor under one widens it. The scale stops at its range.
  void Zoom(double _factor, NeuronClient::Point _pivot, NeuronClient::Size _viewport, double _pixelsPerMillimeter,
            const CommonLogic::StarSystem& _system, double _timeSeconds);
  /// Zooms by the wheel's _notches about _pivot: SYSTEM_VIEW_WHEEL_NOTCH_FACTOR each notch away.
  void Wheel(float _notches, NeuronClient::Point _pivot, NeuronClient::Size _viewport, double _pixelsPerMillimeter,
             const CommonLogic::StarSystem& _system, double _timeSeconds);
  /// Moves the focus so that the point of the plane under a finger that moved by _deltaPixels follows it.
  void Pan(NeuronClient::Point _from, NeuronClient::Point _deltaPixels, NeuronClient::Size _viewport, double _pixelsPerMillimeter,
           const CommonLogic::StarSystem& _system, double _timeSeconds);

  /// The view is _millimeters across: the widest scale is held so that it still holds the full system.
  void FitWidest(double _millimeters) noexcept;
  [[nodiscard]] double WidestMetersPerMillimeter() const noexcept
  {
    return m_widestMetersPerMillimeter;
  }

  /// Turns the view about the focus by _radians.
  void Turn(double _radians) noexcept;
  /// Tilts the view by _radians, held to the camera's range.
  void Tilt(double _radians) noexcept;
  /// The tilt to its default and the turn to none, keeping the focus and the scale.
  void Level() noexcept;

  /// Follows whatever group the focus is nearest when the view is narrow enough, and nothing when it
  /// is wider. The screen calls it once a frame, so a view that drifts nearer another group follows it.
  void Settle(const CommonLogic::StarSystem& _system, double _timeSeconds);

  [[nodiscard]] CommonLogic::Vec2 FocusAt(const CommonLogic::StarSystem& _system, double _timeSeconds) const;
  [[nodiscard]] double MetersPerMillimeter() const noexcept
  {
    return m_metersPerMillimeter;
  }
  [[nodiscard]] double TiltRadians() const noexcept
  {
    return m_camera.TiltRadians();
  }
  [[nodiscard]] double TurnRadians() const noexcept
  {
    return m_camera.TurnRadians();
  }
  [[nodiscard]] std::optional<CommonLogic::GroupId> Followed() const noexcept
  {
    return m_followed;
  }

  /// The engine's camera on this view at _timeSeconds.
  [[nodiscard]] NeuronClient::PerspectiveCamera CameraAt(const CommonLogic::StarSystem& _system, double _timeSeconds,
                                                         NeuronClient::Size _viewport, double _pixelsPerMillimeter) const;

private:
  [[nodiscard]] CommonLogic::Vec2 AnchorAt(const CommonLogic::StarSystem& _system, double _timeSeconds) const;
  void MoveFocus(CommonLogic::Vec2 _focus, const CommonLogic::StarSystem& _system, double _timeSeconds);

  std::optional<CommonLogic::GroupId> m_followed;
  CommonLogic::Vec2 m_offsetMeters; // the focus, from the star or from the followed group's centre
  double m_metersPerMillimeter = SYSTEM_VIEW_WIDEST_METERS_PER_MILLIMETER;
  double m_widestMetersPerMillimeter = SYSTEM_VIEW_WIDEST_METERS_PER_MILLIMETER;
  NeuronClient::PerspectiveCamera m_camera; // holds the tilt and the turn
};

/// _metersPerMillimeter held to the view's range, whose widest is _widest.
[[nodiscard]] double ClampSystemScale(double _metersPerMillimeter, double _widest = SYSTEM_VIEW_WIDEST_METERS_PER_MILLIMETER) noexcept;

} // namespace GameApp
