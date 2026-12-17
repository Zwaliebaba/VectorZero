#include "pch.h"
#include "MapIntent.h"
#include "SystemCamera.h"

#include <algorithm>
#include <cmath>
#include <cstdint>
#include <numbers>
#include <optional>
#include <span>
#include <vector>

namespace GameApp
{

MapIntents ReadMapIntents(std::span<const NeuronClient::InputEvent> _events, const MapIntentContext& _context, MapIntentLatch _latch)
{
  using NeuronClient::InputKind;
  using NeuronClient::Key;
  using NeuronClient::Point;
  MapIntents read;
  const NeuronClient::Rect& map = _context.map;
  const auto onMap = [&](Point _point)
  {
    return map.Contains(_point) && !_context.overlay &&
           std::ranges::none_of(_context.covered, [&](const NeuronClient::Rect& _covered) { return _covered.Contains(_point); });
  };
  const auto local = [&](Point _window) { return Point{_window.x - map.left, _window.y - map.top}; };
  // An event that does not say when it happened is taken as the frame's (M9).
  const auto eventAt = [&](const NeuronClient::InputEvent& _event)
  { return _event.timeMilliseconds > 0 ? std::min(_event.timeMilliseconds, _context.clockMilliseconds) : _context.clockMilliseconds; };
  const auto add = [&](MapIntentKind _kind, const NeuronClient::InputEvent& _event) -> MapIntent&
  {
    MapIntent& intent = read.intents.emplace_back();
    intent.kind = _kind;
    intent.atMilliseconds = eventAt(_event);
    return intent;
  };
  const double degrees = std::numbers::pi / 180.0;

  for (const NeuronClient::InputEvent& event : _events)
  {
    const bool twoFingers = event.kind == InputKind::Pinch || event.kind == InputKind::Twist || event.kind == InputKind::Tilt;
    if (twoFingers && _latch.swallowTwoFingers)
    {
      continue; // the rest of the pinch that went out to the map (M31)
    }
    if (event.kind == InputKind::Wheel && _latch.swallowWheelSince.has_value())
    {
      // The rest of the turn of the wheel that went out to the map, until the wheel is still (M31).
      const std::int64_t at = eventAt(event);
      if (at - *_latch.swallowWheelSince <= NeuronClient::WHEEL_GESTURE_QUIET_MILLISECONDS)
      {
        _latch.swallowWheelSince = at;
        continue;
      }
      _latch.swallowWheelSince.reset();
    }
    if (twoFingers && !_latch.twoFingersOnMap.has_value())
    {
      _latch.twoFingersOnMap = onMap(event.position); // the gesture is whose it started on
    }
    const bool twoFingersOnMap = _latch.twoFingersOnMap.value_or(false);
    switch (event.kind)
    {
    case InputKind::Press: // a press starts from no fingers down
    case InputKind::TwoFingersUp:
      _latch.swallowTwoFingers = false;
      _latch.twoFingersOnMap.reset();
      break;
    case InputKind::Wheel:
      // Either way about the cursor, so that a notch out and a notch back in leave the map where it was
      // (D220, D323, M10).
      if (onMap(event.position) && event.wheelNotches != 0.0f)
      {
        const double notches = static_cast<double>(event.wheelNotches);
        MapIntent& intent = add(MapIntentKind::ZoomBy, event);
        intent.amount = notches * std::log(SYSTEM_VIEW_WHEEL_NOTCH_FACTOR);
        intent.about = true;
        intent.at = local(event.position);
      }
      break;
    case InputKind::PanStart:
      _latch.panning = onMap(event.position);
      break;
    case InputKind::Pan:
      if (_latch.panning)
      {
        MapIntent& intent = add(MapIntentKind::Drag, event);
        intent.at = local(event.position);
        intent.delta = event.delta;
      }
      break;
    case InputKind::PanEnd:
    case InputKind::Cancel:
      _latch.panning = false;
      break;
    case InputKind::Pinch:
      // The plane under the fingers stays under them (M6, M10).
      if (twoFingersOnMap)
      {
        MapIntent& intent = add(MapIntentKind::Pinch, event);
        intent.at = local(event.position);
        intent.delta = event.delta;
        intent.amount = static_cast<double>(event.pinchScale);
      }
      break;
    case InputKind::Twist:
      // Two fingers turned, or the right button dragged across: the view turns about its middle with
      // them, so a clockwise twist turns what is drawn clockwise.
      if (twoFingersOnMap)
      {
        add(MapIntentKind::Twist, event).amount = -static_cast<double>(event.twistRadians);
      }
      break;
    case InputKind::Tilt:
      // Two fingers, or the right button, dragged up tilt the view toward edge-on, and down toward
      // top-down: the height of the view is SYSTEM_VIEW_TILT_PER_HEIGHT_DEGREES.
      if (twoFingersOnMap && map.Height() > 0.0f)
      {
        add(MapIntentKind::TiltDrag, event).amount =
          -static_cast<double>(event.delta.y) / static_cast<double>(map.Height()) * SYSTEM_VIEW_TILT_PER_HEIGHT_DEGREES * degrees;
      }
      break;
    case InputKind::Tap:
      // Read against what the last frame drew, before anything later moves the view (M16).
      if (onMap(event.position))
      {
        add(MapIntentKind::Tap, event).at = event.position;
      }
      break;
    case InputKind::KeyUp:
      if (event.key == Key::Plus || event.key == Key::Minus)
      {
        add(MapIntentKind::ZoomKeyUp, event).key = event.key;
      }
      break;
    case InputKind::KeyDown:
      if (event.key == Key::Plus || event.key == Key::Minus)
      {
        MapIntent& intent = add(MapIntentKind::ZoomKey, event);
        intent.key = event.key;
        intent.repeat = event.repeat;
      }
      else if (event.key == Key::Q || event.key == Key::E)
      {
        // Q turns the view one way, E the other (2.18).
        add(MapIntentKind::TurnBy, event).amount = (event.key == Key::Q ? 1.0 : -1.0) * SYSTEM_VIEW_TURN_STEP_DEGREES * degrees;
      }
      else if (event.key == Key::R || event.key == Key::F)
      {
        // R tilts toward edge-on, F toward top-down, held to the camera's range.
        add(MapIntentKind::TiltBy, event).amount = (event.key == Key::R ? 1.0 : -1.0) * SYSTEM_VIEW_TILT_STEP_DEGREES * degrees;
      }
      else if (event.key == Key::Home)
      {
        add(MapIntentKind::Recenter, event);
      }
      else if ((event.key == Key::PageDown || event.key == Key::PageUp) && !_context.overlay && !_context.keyboardFocused)
      {
        add(MapIntentKind::Cycle, event).amount = event.key == Key::PageDown ? 1.0 : -1.0;
      }
      else if ((event.key == Key::Left || event.key == Key::Right || event.key == Key::Up || event.key == Key::Down) && !_context.overlay &&
               !_context.keyboardFocused)
      {
        // An arrow shows more of the plane that way: the plane moves the other, a step of the view's.
        const float step = std::min(map.Width(), map.Height()) * SYSTEM_VIEW_ARROW_STEP_SHARE;
        add(MapIntentKind::PanBy, event).delta = event.key == Key::Left    ? Point{step, 0.0f}
                                                 : event.key == Key::Right ? Point{-step, 0.0f}
                                                 : event.key == Key::Up    ? Point{0.0f, step}
                                                                           : Point{0.0f, -step};
      }
      break;
    default:
      break;
    }
  }
  read.latch = _latch;
  return read;
}

} // namespace GameApp
