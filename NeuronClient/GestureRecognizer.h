#pragma once

#include "Geometry.h"
#include "Input.h"

#include <cstdint>
#include <optional>
#include <vector>

namespace NeuronClient
{

/// How far a pointer may wander before a press becomes a pan, and how long it is held before it
/// becomes a long-press. The slop is in millimetres so that it is the same under the finger at
/// every scaling; the window converts it to pixels.
inline constexpr double PAN_SLOP_MILLIMETERS = 2.0;
inline constexpr std::uint64_t LONG_PRESS_MILLISECONDS = 600;
/// How far two fingers move before what they do is classified as a pinch, a twist or a tilt (D200).
inline constexpr double TWO_FINGER_CLASSIFY_MILLIMETERS = 8.0;

/// One reading of a pointer, in client-area pixels, at a time in milliseconds from any fixed start.
struct PointerSample
{
  std::uint32_t pointerId = 0;
  Point position;
  std::uint64_t timeMilliseconds = 0;
};

/// Turns pointer readings into tap, long-press, pan and pinch (MvpPlan 3.10). It follows one
/// pointer, and a second that lands while the first is down: the two make a pinch, which cancels
/// whatever the first had begun. A third is ignored, and so is a finger left down after a pinch,
/// until it lifts. It reads no clock of its own: time comes in with the samples and with Tick, so a
/// recorded sequence gives the same gestures every time it is played back.
/// A right-button drag across the screen turns the 3D system view, and up or down tilts it (D200,
/// ADR-045): the drag by _delta at _at, in a client area _widthPixels wide, as a Twist, a turn of half
/// a turn for the whole width, clockwise to the right, and a Tilt of its vertical movement.
void TurnAndTiltFromDrag(Point _at, Point _delta, float _widthPixels, std::vector<InputEvent>& _out);

class GestureRecognizer
{
public:
  struct Desc
  {
    float slopPixels;
    std::uint64_t longPressMilliseconds;
    /// Two fingers are classified once they have moved this far, and then stay a pinch, a twist or a
    /// tilt until they lift (D200). Zero, the default, makes every two-finger movement a pinch at once.
    float classifyPixels = 0.0f;
  };

  explicit GestureRecognizer(const Desc& _desc) noexcept
    : m_desc(_desc)
  {
  }

  /// The slop changes when the window moves to a monitor of another density.
  void SetDesc(const Desc& _desc) noexcept
  {
    m_desc = _desc;
  }

  void Down(const PointerSample& _sample, std::vector<InputEvent>& _out);
  void Move(const PointerSample& _sample, std::vector<InputEvent>& _out);
  void Up(const PointerSample& _sample, std::vector<InputEvent>& _out);

  /// The pointer was taken away: capture lost, or the system cancelled it.
  void Cancel(std::uint32_t _pointerId, std::vector<InputEvent>& _out);

  /// Turns a press held still past the long-press time into a long-press. The window calls it when
  /// the timer it set from Deadline() fires.
  void Tick(std::uint64_t _nowMilliseconds, std::vector<InputEvent>& _out);

  /// When Tick next has something to do, or nothing when no press is waiting.
  [[nodiscard]] std::optional<std::uint64_t> Deadline() const noexcept;

  [[nodiscard]] bool IsTracking() const noexcept
  {
    return m_state != State::Idle;
  }

private:
  enum class State : std::uint8_t
  {
    Idle,
    Pressed,
    Panning,
    LongPressed,
    Pinching,
    Lingering // one finger of a pinch is still down; it does nothing until it lifts
  };

  [[nodiscard]] bool Follows(std::uint32_t _pointerId) const noexcept
  {
    return m_state != State::Idle && _pointerId == m_pointerId;
  }
  [[nodiscard]] bool FollowsSecond(std::uint32_t _pointerId) const noexcept
  {
    return m_state == State::Pinching && _pointerId == m_secondId;
  }
  enum class TwoFingers : std::uint8_t
  {
    Unclassified,
    Pinch,
    Twist,
    Tilt
  };

  void PinchTo(Point _first, Point _second, std::vector<InputEvent>& _out);
  /// The two fingers are now at _first and _second: classified, or still waiting to be.
  void TwoFingersTo(Point _first, Point _second, std::vector<InputEvent>& _out);

  Desc m_desc;
  State m_state = State::Idle;
  std::uint32_t m_pointerId = 0;
  Point m_start;
  Point m_last;    // Panning: where the last pan event left the pointer
  Point m_current; // where the first pointer was last seen
  std::uint64_t m_downMilliseconds = 0;
  std::uint32_t m_secondId = 0;
  Point m_second; // Pinching: where the second finger is
  TwoFingers m_twoFingers = TwoFingers::Pinch;
  Point m_firstAtSecond; // where both fingers were when the second came down
  Point m_secondAtSecond;
};

} // namespace NeuronClient
