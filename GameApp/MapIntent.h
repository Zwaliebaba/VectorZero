#pragma once

#include "Geometry.h"
#include "Input.h"

#include <cstdint>
#include <optional>
#include <span>
#include <vector>

namespace GameApp
{

/// Q and E turn the view by this much a press, and R and F tilt it by this much (2.18).
inline constexpr double SYSTEM_VIEW_TURN_STEP_DEGREES = 15.0;
inline constexpr double SYSTEM_VIEW_TILT_STEP_DEGREES = 5.0;
/// An arrow key pans the view by this share of its shorter side (D202).
inline constexpr float SYSTEM_VIEW_ARROW_STEP_SHARE = 0.1f;
/// A tilt drag the height of the view tilts it by this much.
inline constexpr double SYSTEM_VIEW_TILT_PER_HEIGHT_DEGREES = 60.0;

/// What a piece of input asks of the map's camera, in the camera's own units (Game/System-Map.md 2.19, M2, M3).
enum class MapIntentKind : std::uint8_t
{
  ZoomBy,    // amount: ln of the change, positive in; about `at` when `about`, else about the middle
  Drag,      // the plane under `at` − `delta` moves to `at`
  Pinch,     // amount: the fingers' scale; `at` their centroid and `delta` its move
  Twist,     // amount: radians the view turns, with the fingers
  TiltDrag,  // amount: radians the view tilts, dragged
  TurnBy,    // amount: radians, a step of Q or E
  TiltBy,    // amount: radians, a step of R or F
  PanBy,     // delta: pixels the plane moves, a step of an arrow
  Tap,       // at: in the window, as the drawn scene is picked
  ZoomKey,   // key: + or −, pressed, or a repeat of it held
  ZoomKeyUp, // key: + or −, let go
  Recenter,  // Home
  Cycle      // amount: +1 for PageDown, −1 for PageUp: the selection steps through the priority order (M50)
};

/// One intent. `at` and `delta` are in the map's own pixels, a Tap's `at` aside; `atMilliseconds` is
/// when the input happened, on the map's clock and never after it (M9).
struct MapIntent
{
  MapIntentKind kind = MapIntentKind::ZoomBy;
  std::int64_t atMilliseconds = 0;
  NeuronClient::Point at;
  NeuronClient::Point delta;
  double amount = 0.0;
  bool about = false;
  NeuronClient::Key key = NeuronClient::Key::Enter;
  bool repeat = false;
};

/// What the map is shown with this frame: where it is, what covers it, and who has the keys.
struct MapIntentContext
{
  NeuronClient::Rect map;
  std::span<const NeuronClient::Rect> covered;
  bool overlay = false;         // a popover over the whole map: nothing on it is the map's
  bool keyboardFocused = false; // a control holds the keyboard focus, and the arrows are its
  std::int64_t clockMilliseconds = 0;
};

/// What carries from one frame's input to the next: who owns the gestures under way.
struct MapIntentLatch
{
  bool panning = false;                          // a one-finger drag that started on the map
  std::optional<bool> twoFingersOnMap;           // the two-finger gesture under way, and whether it started on the map
  bool swallowTwoFingers = false;                // the rest of a pinch that went out to the map (M31)
  std::optional<std::int64_t> swallowWheelSince; // the rest of a turn of the wheel that went out, last heard then
};

struct MapIntents
{
  std::vector<MapIntent> intents;
  MapIntentLatch latch;
};

/// The map's intents from a frame's input, in order, and the latch after it (M2). A gesture is the
/// map's if it started on the map: a drag or a pinch that crosses the card or the rail stays the map's,
/// and one that started on them never becomes it. A wheel notch, a tap and a key are the map's where
/// they happen. Pure: the same input, context and latch give the same intents.
[[nodiscard]] MapIntents ReadMapIntents(std::span<const NeuronClient::InputEvent> _events, const MapIntentContext& _context,
                                        MapIntentLatch _latch);

} // namespace GameApp
