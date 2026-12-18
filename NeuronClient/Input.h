#pragma once

#include "Geometry.h"

#include <chrono>
#include <cstdint>

namespace NeuronClient
{

/// The keys the game answers to. On the desktop they work everything (MvpPlan 3.10); there is no
/// text entry, so nothing else is passed on.
enum class Key : std::uint8_t
{
  Up,
  Down,
  Left,
  Right,
  Enter,
  Escape,
  PageUp,
  PageDown,
  Tab,
  Plus,  // + on the main keys or the keypad: the map zooms in (Game/System-Map.md 2.19, M5)
  Minus, // - on the main keys or the keypad: the map zooms out
  F,     // the map cycles its framings; the 3D system view tilts toward top-down (D200)
  Q,     // the 3D system view turns one way (D200)
  E,     // and the other
  R,     // the 3D system view tilts toward edge-on
  Home,  // the 3D system view recenters and levels
  Number // a digit 1 to 9; the digit is in InputEvent::number
};

enum class InputKind : std::uint8_t
{
  Press,        // a pointer went down; it may yet become a tap, a long-press or a pan
  Tap,          // released where it went down, before the long-press time
  LongPress,    // held still for the long-press time; never the only way to reach anything
  PanStart,     // moved further than the slop from where it went down
  Pan,          // moved again while panning
  PanEnd,       // released after panning
  Cancel,       // the pointer was taken away, by the system or another window; whatever it began ends
  Wheel,        // the mouse wheel turned
  Pinch,        // two fingers moved apart or together, or moved together; whatever one finger began was cancelled
  Twist,        // two fingers turned about each other (D200): only when the recognizer classifies two fingers
  Tilt,         // two fingers moved up or down the screen together (D200): only when it classifies two fingers
  TwoFingersUp, // a pinch, twist or tilt ended, once a gesture: a finger of the two lifted, or the right button's drag ended
  KeyDown,
  KeyUp // the key was let go, or the window lost the keyboard while it was down
};

/// The quiet that ends one turn of the wheel: a wheel event this long after the last one begins
/// another (Game/System-Map.md 2.19, M31, M32). 300 ms rather than 250, to outlast a touchpad's trailing inertia.
inline constexpr std::int64_t WHEEL_GESTURE_QUIET_MILLISECONDS = 300;

/// One thing the player did, in client-area pixels. Touch and the mouse produce the same events.
struct InputEvent
{
  InputKind kind = InputKind::Tap;
  Point position;            // Press, Tap, LongPress, PanStart: where the pointer went down. Pan, PanEnd, Wheel: where it is.
                             // Pinch: the point midway between the two fingers.
  Point delta;               // Pan, Pinch: the movement since the last event of the gesture
  Point total;               // Pan, PanEnd: the movement since the pointer went down
  float wheelNotches = 0.0f; // Wheel: positive when turned away from the player
  float pinchScale = 1.0f;   // Pinch: the fingers' distance apart now over their distance at the last pinch event
  float twistRadians = 0.0f; // Twist: the turn since the last event, clockwise on the screen positive
                             // Tilt: delta.y is the fingers' common movement down the screen since the last event
  Key key = Key::Enter;      // KeyDown, KeyUp
  std::uint8_t number = 0;   // KeyDown, KeyUp of Key::Number: the digit
  bool repeat = false;       // KeyDown: the system's repeat of a key held down, not a press

  /// When it happened, on MonotonicMilliseconds: the window stamps it as it reads the message. 0 when
  /// not known, as from a test or the preview, which the reader takes as the time of its frame.
  std::int64_t timeMilliseconds = 0;
};

/// Milliseconds on the steady clock: what input is stamped with and what a camera eases on. It never
/// steps back, and is never mapped to a date (Game/System-Map.md 2.19, M33).
[[nodiscard]] inline std::int64_t MonotonicMilliseconds() noexcept
{
  return std::chrono::duration_cast<std::chrono::milliseconds>(std::chrono::steady_clock::now().time_since_epoch()).count();
}

} // namespace NeuronClient
