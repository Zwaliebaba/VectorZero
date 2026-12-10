#include "pch.h"

#include "GestureRecognizer.h"

#include <algorithm>
#include <cmath>
#include <numbers>

namespace NeuronClient
{

namespace
{

[[nodiscard]] Point Minus(Point _a, Point _b) noexcept
{
  return {_a.x - _b.x, _a.y - _b.y};
}

/// The turn, in radians in (-pi, pi], of the line from _firstBefore to _secondBefore to the line from
/// _firstAfter to _secondAfter: clockwise on the screen, whose y points down, is positive.
[[nodiscard]] float AngleBetween(Point _firstBefore, Point _secondBefore, Point _firstAfter, Point _secondAfter) noexcept
{
  const double before =
    std::atan2(static_cast<double>(_secondBefore.y - _firstBefore.y), static_cast<double>(_secondBefore.x - _firstBefore.x));
  const double after = std::atan2(static_cast<double>(_secondAfter.y - _firstAfter.y), static_cast<double>(_secondAfter.x - _firstAfter.x));
  double turn = after - before;
  while (turn > std::numbers::pi)
  {
    turn -= 2.0 * std::numbers::pi;
  }
  while (turn <= -std::numbers::pi)
  {
    turn += 2.0 * std::numbers::pi;
  }
  return static_cast<float>(turn);
}

[[nodiscard]] InputEvent At(InputKind _kind, Point _position) noexcept
{
  InputEvent event;
  event.kind = _kind;
  event.position = _position;
  return event;
}

} // namespace

void TurnAndTiltFromDrag(Point _at, Point _delta, float _widthPixels, std::vector<InputEvent>& _out)
{
  if (_delta.x != 0.0f && _widthPixels > 0.0f)
  {
    InputEvent twist;
    twist.kind = InputKind::Twist;
    twist.position = _at;
    twist.twistRadians = _delta.x / _widthPixels * std::numbers::pi_v<float>;
    _out.push_back(twist);
  }
  if (_delta.y != 0.0f)
  {
    InputEvent tilt;
    tilt.kind = InputKind::Tilt;
    tilt.position = _at;
    tilt.delta = {0.0f, _delta.y};
    _out.push_back(tilt);
  }
}

void GestureRecognizer::Down(const PointerSample& _sample, std::vector<InputEvent>& _out)
{
  if (m_state == State::Idle)
  {
    m_state = State::Pressed;
    m_pointerId = _sample.pointerId;
    m_start = _sample.position;
    m_last = _sample.position;
    m_current = _sample.position;
    m_downMilliseconds = _sample.timeMilliseconds;
    _out.push_back(At(InputKind::Press, m_start));
    return;
  }

  // A second finger makes a pinch of the two, and ends whatever the first one began.
  const bool oneFingerDown = m_state == State::Pressed || m_state == State::Panning || m_state == State::LongPressed;
  if (!oneFingerDown || _sample.pointerId == m_pointerId)
  {
    return;
  }
  _out.push_back(At(InputKind::Cancel, m_current));
  m_state = State::Pinching;
  m_secondId = _sample.pointerId;
  m_second = _sample.position;
  m_firstAtSecond = m_current;
  m_secondAtSecond = m_second;
  m_twoFingers = m_desc.classifyPixels > 0.0f ? TwoFingers::Unclassified : TwoFingers::Pinch;
}

void GestureRecognizer::TwoFingersTo(Point _first, Point _second, std::vector<InputEvent>& _out)
{
  const Point middle = {(_first.x + _second.x) * 0.5f, (_first.y + _second.y) * 0.5f};
  if (m_twoFingers == TwoFingers::Unclassified)
  {
    // What the fingers have done since the second came down: spread, turned, or moved together.
    const Point start = {(m_firstAtSecond.x + m_secondAtSecond.x) * 0.5f, (m_firstAtSecond.y + m_secondAtSecond.y) * 0.5f};
    const float apartStart = Distance(m_firstAtSecond, m_secondAtSecond);
    const float apartNow = Distance(_first, _second);
    const float spread = std::abs(apartNow - apartStart);
    const float turned = std::abs(AngleBetween(m_firstAtSecond, m_secondAtSecond, _first, _second));
    const float arc = turned * (apartStart + apartNow) * 0.5f;
    const Point moved = Minus(middle, start);
    const float together = std::hypot(moved.x, moved.y);
    if (std::max({spread, arc, together}) < m_desc.classifyPixels)
    {
      m_current = _first;
      m_second = _second;
      return;
    }
    // A tilt is a common movement up or down the screen, both fingers going the same way.
    const float firstDown = _first.y - m_firstAtSecond.y;
    const float secondDown = _second.y - m_secondAtSecond.y;
    const bool sameWay = firstDown * secondDown > 0.0f;
    const bool vertical = std::abs(moved.y) > 2.0f * std::abs(moved.x);
    if (sameWay && vertical && std::abs(moved.y) >= std::max(spread, arc))
    {
      m_twoFingers = TwoFingers::Tilt;
    }
    else if (arc > spread && arc >= together)
    {
      m_twoFingers = TwoFingers::Twist;
    }
    else
    {
      m_twoFingers = TwoFingers::Pinch;
    }
    // Whatever the fingers did before they were classified is given in the first event.
    m_current = m_firstAtSecond;
    m_second = m_secondAtSecond;
  }

  switch (m_twoFingers)
  {
  case TwoFingers::Twist:
  {
    InputEvent twist = At(InputKind::Twist, middle);
    twist.twistRadians = AngleBetween(m_current, m_second, _first, _second);
    m_current = _first;
    m_second = _second;
    _out.push_back(twist);
    break;
  }
  case TwoFingers::Tilt:
  {
    const Point before = {(m_current.x + m_second.x) * 0.5f, (m_current.y + m_second.y) * 0.5f};
    InputEvent tilt = At(InputKind::Tilt, middle);
    tilt.delta = {0.0f, middle.y - before.y};
    m_current = _first;
    m_second = _second;
    _out.push_back(tilt);
    break;
  }
  default:
    PinchTo(_first, _second, _out);
    break;
  }
}

void GestureRecognizer::PinchTo(Point _first, Point _second, std::vector<InputEvent>& _out)
{
  const Point before = {(m_current.x + m_second.x) * 0.5f, (m_current.y + m_second.y) * 0.5f};
  const Point after = {(_first.x + _second.x) * 0.5f, (_first.y + _second.y) * 0.5f};
  const float apartBefore = Distance(m_current, m_second);
  const float apartAfter = Distance(_first, _second);
  m_current = _first;
  m_second = _second;

  InputEvent pinch = At(InputKind::Pinch, after);
  pinch.delta = Minus(after, before);
  // Two fingers that landed on one point have no scale until they part.
  pinch.pinchScale = apartBefore > 0.0f && apartAfter > 0.0f ? apartAfter / apartBefore : 1.0f;
  _out.push_back(pinch);
}

void GestureRecognizer::Move(const PointerSample& _sample, std::vector<InputEvent>& _out)
{
  if (FollowsSecond(_sample.pointerId))
  {
    TwoFingersTo(m_current, _sample.position, _out);
    return;
  }
  if (!Follows(_sample.pointerId))
  {
    return;
  }
  if (m_state == State::Pinching)
  {
    TwoFingersTo(_sample.position, m_second, _out);
    return;
  }
  m_current = _sample.position;

  if (m_state == State::Pressed)
  {
    // A press held past the long-press time stays a press, even if the timer has not fired yet.
    Tick(_sample.timeMilliseconds, _out);
    if (m_state != State::Pressed || Distance(m_start, _sample.position) <= m_desc.slopPixels)
    {
      return;
    }
    m_state = State::Panning;
    _out.push_back(At(InputKind::PanStart, m_start));
  }

  if (m_state == State::Panning)
  {
    InputEvent pan = At(InputKind::Pan, _sample.position);
    pan.delta = Minus(_sample.position, m_last);
    pan.total = Minus(_sample.position, m_start);
    m_last = _sample.position;
    _out.push_back(pan);
  }
}

void GestureRecognizer::Up(const PointerSample& _sample, std::vector<InputEvent>& _out)
{
  // The end of a pinch leaves the other finger down, doing nothing until it lifts.
  if (FollowsSecond(_sample.pointerId))
  {
    m_state = State::Lingering;
    _out.push_back(At(InputKind::TwoFingersUp, m_current));
    return;
  }
  if (!Follows(_sample.pointerId))
  {
    return;
  }
  if (m_state == State::Pinching)
  {
    m_pointerId = m_secondId;
    m_current = m_second;
    m_state = State::Lingering;
    _out.push_back(At(InputKind::TwoFingersUp, m_current));
    return;
  }

  if (m_state == State::Pressed)
  {
    Tick(_sample.timeMilliseconds, _out);
  }

  switch (m_state)
  {
  case State::Pressed:
    _out.push_back(At(InputKind::Tap, m_start));
    break;
  case State::Panning:
  {
    InputEvent end = At(InputKind::PanEnd, _sample.position);
    end.total = Minus(_sample.position, m_start);
    _out.push_back(end);
    break;
  }
  case State::LongPressed:
  case State::Pinching:
  case State::Lingering:
  case State::Idle:
    break;
  }
  m_state = State::Idle;
}

void GestureRecognizer::Cancel(std::uint32_t _pointerId, std::vector<InputEvent>& _out)
{
  if (!Follows(_pointerId) && !FollowsSecond(_pointerId))
  {
    return;
  }
  _out.push_back(At(InputKind::Cancel, m_current));
  if (m_state == State::Pinching)
  {
    _out.push_back(At(InputKind::TwoFingersUp, m_current));
  }
  m_state = State::Idle;
}

void GestureRecognizer::Tick(std::uint64_t _nowMilliseconds, std::vector<InputEvent>& _out)
{
  if (m_state == State::Pressed && _nowMilliseconds >= m_downMilliseconds + m_desc.longPressMilliseconds)
  {
    m_state = State::LongPressed;
    _out.push_back(At(InputKind::LongPress, m_start));
  }
}

std::optional<std::uint64_t> GestureRecognizer::Deadline() const noexcept
{
  if (m_state != State::Pressed)
  {
    return std::nullopt;
  }
  return m_downMilliseconds + m_desc.longPressMilliseconds;
}

} // namespace NeuronClient
