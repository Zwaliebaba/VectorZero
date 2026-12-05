#include "pch.h"

#include "GestureRecognizer.h"

namespace NeuronClient
{

namespace
{

[[nodiscard]] Point Minus(Point _a, Point _b) noexcept
{
  return {_a.x - _b.x, _a.y - _b.y};
}

[[nodiscard]] InputEvent At(InputKind _kind, Point _position) noexcept
{
  InputEvent event;
  event.kind = _kind;
  event.position = _position;
  return event;
}

} // namespace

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
    PinchTo(m_current, _sample.position, _out);
    return;
  }
  if (!Follows(_sample.pointerId))
  {
    return;
  }
  if (m_state == State::Pinching)
  {
    PinchTo(_sample.position, m_second, _out);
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
