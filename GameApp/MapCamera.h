#pragma once

#include "Camera.h"
#include "Framing.h"
#include "Geometry.h"
#include "StarSystem.h"
#include "Vec2.h"

#include <optional>

namespace GameApp
{

/// The view of the map, for free zoom (MvpPlan S5.2): its centre and its width across the map, in
/// metres, between MAP_NARROWEST_VIEW_METERS and MAP_WIDEST_VIEW_METERS, and whether it is tilted
/// (S5.4). A zoom or a pan works on the point of the plane under the finger, tilted or flat.
///
/// The centre is held in double as an offset from what the view is fixed to, and turned into a
/// position in Arden's frame only when a frame is drawn, by NeuronClient::Camera, which subtracts
/// it before anything is narrowed to float. A view wider than MAP_FOLLOW_GROUP_BELOW_VIEW_METERS is
/// fixed to Arden; a narrower one to the centre of the bound group nearest it, and moves with it
/// (ADR-017). Changing what it is fixed to keeps the centre where it is at that moment, so nothing
/// on the screen jumps.
class MapCamera
{
public:
  /// Puts the view on _framing, a framing worked out at _timeSeconds.
  void Frame(const Framing& _framing, const CommonLogic::StarSystem& _system, double _timeSeconds);

  /// Narrows the view by _factor about _pivot, a point of a map of _viewport pixels, so that what is
  /// under the pivot stays there; a factor under one widens it. The width stops at its limits, and
  /// the pivot still holds when it does.
  void Zoom(double _factor, NeuronClient::Point _pivot, NeuronClient::Size _viewport, const CommonLogic::StarSystem& _system,
            double _timeSeconds);

  /// Narrows the view by the wheel's _notches about _pivot: MAP_WHEEL_NOTCH_ZOOM_PERCENT for each
  /// notch away from the player, and as much wider for each towards. Fractions of a notch, which a
  /// precise touchpad sends, zoom by as much of a notch.
  void Wheel(float _notches, NeuronClient::Point _pivot, NeuronClient::Size _viewport, const CommonLogic::StarSystem& _system,
             double _timeSeconds);

  /// Moves the view so that the point of the plane under a finger that moved by _deltaPixels follows
  /// it.
  void Pan(NeuronClient::Point _deltaPixels, NeuronClient::Size _viewport, const CommonLogic::StarSystem& _system, double _timeSeconds);

  /// Puts the middle of the view on _center, a point of the plane, keeping the width.
  void CenterOn(CommonLogic::Vec2 _center, const CommonLogic::StarSystem& _system, double _timeSeconds)
  {
    MoveCenter(_center, _system, _timeSeconds);
  }

  /// Fixes the view to whatever its width and position call for at _timeSeconds. The screen calls
  /// it once a frame, so that a view that drifts nearer another group starts following that one.
  void Settle(const CommonLogic::StarSystem& _system, double _timeSeconds);

  /// Where the centre of the view is at _timeSeconds, in Arden's frame.
  [[nodiscard]] CommonLogic::Vec2 CenterAt(const CommonLogic::StarSystem& _system, double _timeSeconds) const;

  [[nodiscard]] double WidthMeters() const noexcept
  {
    return m_widthMeters;
  }

  /// Whether the view looks straight down at the plane (Flat), or at it tilted from
  /// MAP_TILT_ELEVATION_DEGREES (D59, ADR-021). It opens tilted. Changing it keeps the centre and the
  /// width, so the point in the middle of the view stays there.
  void SetFlat(bool _flat) noexcept
  {
    m_flat = _flat;
  }
  [[nodiscard]] bool Flat() const noexcept
  {
    return m_flat;
  }
  /// How far above the plane the view looks from: half pi when flat.
  [[nodiscard]] double ElevationRadians() const noexcept;

  /// The group the view moves with, or nothing when it is fixed to Arden.
  [[nodiscard]] std::optional<CommonLogic::GroupId> Followed() const noexcept
  {
    return m_followed;
  }

  /// The engine's camera on this view at _timeSeconds, for a map of _viewport pixels.
  [[nodiscard]] NeuronClient::Camera CameraAt(const CommonLogic::StarSystem& _system, double _timeSeconds,
                                              NeuronClient::Size _viewport) const;

private:
  [[nodiscard]] CommonLogic::Vec2 AnchorAt(const CommonLogic::StarSystem& _system, double _timeSeconds) const;
  void MoveCenter(CommonLogic::Vec2 _center, const CommonLogic::StarSystem& _system, double _timeSeconds);

  std::optional<CommonLogic::GroupId> m_followed;
  CommonLogic::Vec2 m_offsetMeters; // the centre, from Arden or from the followed group's centre
  double m_widthMeters = 1.0e12;
  bool m_flat = false;
};

/// _widthMeters held to the limits of free zoom.
[[nodiscard]] double ClampViewWidth(double _widthMeters) noexcept;

} // namespace GameApp
