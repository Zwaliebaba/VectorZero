#include "pch.h"

#include "InputScreen.h"

#include <format>
#include <string_view>
#include <utility>
#include <vector>

namespace GameApp
{

namespace
{

constexpr double MARK_RADIUS_MILLIMETERS = 1.5;
constexpr double MARK_SPACING_MILLIMETERS = 5.0;

[[nodiscard]] std::wstring_view KeyName(NeuronClient::Key _key) noexcept
{
  switch (_key)
  {
  case NeuronClient::Key::Up:
    return L"Up";
  case NeuronClient::Key::Down:
    return L"Down";
  case NeuronClient::Key::Left:
    return L"Left";
  case NeuronClient::Key::Right:
    return L"Right";
  case NeuronClient::Key::Enter:
    return L"Enter";
  case NeuronClient::Key::Escape:
    return L"Esc";
  case NeuronClient::Key::PageUp:
    return L"Page Up";
  case NeuronClient::Key::PageDown:
    return L"Page Down";
  case NeuronClient::Key::Tab:
    return L"Tab";
  case NeuronClient::Key::Plus:
    return L"+";
  case NeuronClient::Key::Minus:
    return L"-";
  case NeuronClient::Key::F:
    return L"F";
  case NeuronClient::Key::Q:
    return L"Q";
  case NeuronClient::Key::E:
    return L"E";
  case NeuronClient::Key::R:
    return L"R";
  case NeuronClient::Key::Home:
    return L"Home";
  case NeuronClient::Key::Number:
    return L"a digit";
  }
  return L"?";
}

} // namespace

void InputScreen::Record(const NeuronClient::InputEvent& _event)
{
  using NeuronClient::InputKind;
  std::wstring line;
  switch (_event.kind)
  {
  case InputKind::Press:
    line = std::format(L"Press at {:.0f}, {:.0f}", _event.position.x, _event.position.y);
    break;
  case InputKind::Tap:
    line = std::format(L"Tap at {:.0f}, {:.0f}", _event.position.x, _event.position.y);
    m_lastTap = _event.position;
    break;
  case InputKind::LongPress:
    line = std::format(L"Long-press at {:.0f}, {:.0f}", _event.position.x, _event.position.y);
    m_lastLongPress = _event.position;
    break;
  case InputKind::PanStart:
    line = std::format(L"Pan starts at {:.0f}, {:.0f}", _event.position.x, _event.position.y);
    m_trail.assign(1, _event.position);
    break;
  case InputKind::Pan:
    m_trail.push_back(_event.position);
    return; // too many to log; the trail shows them
  case InputKind::Pinch:
    m_pinchScale *= _event.pinchScale;
    return; // too many to log; the running scale shows them
  case InputKind::PanEnd:
    line = std::format(L"Pan ends, {:.0f}, {:.0f} in all", _event.total.x, _event.total.y);
    break;
  case InputKind::Twist:
    line = std::format(L"Twist {:+.3f} rad", _event.twistRadians);
    break;
  case InputKind::Tilt:
    line = std::format(L"Tilt {:+.0f}", _event.delta.y);
    break;
  case InputKind::Cancel:
    line = L"Cancelled";
    break;
  case InputKind::TwoFingersUp:
    line = L"Two fingers up";
    break;
  case InputKind::Wheel:
    m_wheelNotches += _event.wheelNotches;
    line = std::format(L"Wheel {:+.2f} notches", _event.wheelNotches);
    break;
  case InputKind::KeyDown:
    line = _event.key == NeuronClient::Key::Number ? std::format(L"Key {}", _event.number) : std::format(L"Key {}", KeyName(_event.key));
    break;
  case InputKind::KeyUp:
    line =
      _event.key == NeuronClient::Key::Number ? std::format(L"Key {} up", _event.number) : std::format(L"Key {} up", KeyName(_event.key));
    break;
  }
  m_log.push_front(std::move(line));
  while (m_log.size() > LOG_LINES)
  {
    m_log.pop_back();
  }
}

void InputScreen::Show(NeuronClient::Ui& _ui, const NeuronClient::Rect& _area)
{
  for (const NeuronClient::InputEvent& event : _ui.Input())
  {
    Record(event);
  }

  const NeuronClient::Theme& theme = _ui.Colors();
  NeuronClient::DrawList& draw = _ui.Draw();
  const float spacing = _ui.SpacingPixels();
  const bool narrow = _ui.Class() == NeuronClient::SizeClass::OneColumn;
  const std::vector<NeuronClient::Rect> panes = NeuronClient::Columns(_area, narrow ? 1 : 2, spacing * 2.0f);
  const NeuronClient::Rect& logPane = panes.front();
  const NeuronClient::Rect& playPane = panes.back();

  // The log, newest first.
  float top = logPane.top;
  top += _ui.Label({logPane.left, top, logPane.right, logPane.bottom},
                   std::format(L"Wheel total {:+.2f} notches · pinch ×{:.2f} · the marks below: left {}, right {}", m_wheelNotches,
                               m_pinchScale, m_leftTaps, m_rightTaps),
                   _ui.Body(), theme.accent) +
         spacing;
  for (const std::wstring& line : m_log)
  {
    if (top >= logPane.bottom)
    {
      break;
    }
    top += _ui.Label({logPane.left, top, logPane.right, logPane.bottom}, line, _ui.Body(), theme.text);
  }

  // Where things happened, over the whole area so a pan can be traced anywhere.
  for (std::size_t index = 1; index < m_trail.size(); ++index)
  {
    draw.Line(m_trail[index - 1], m_trail[index], 2.0f, theme.accent.WithAlpha(0.8f));
  }
  if (m_lastTap.has_value())
  {
    draw.StrokeCircle(*m_lastTap, _ui.TargetPixels() * 0.5f, 2.0f, theme.text);
  }
  if (m_lastLongPress.has_value())
  {
    draw.StrokeCircle(*m_lastLongPress, _ui.TargetPixels() * 0.5f, 4.0f, theme.focus);
  }

  // Two 3 mm marks, 5 mm apart: their 9 mm targets overlap, and a touch goes to the nearer.
  const NeuronClient::Point center =
    narrow ? NeuronClient::Point{playPane.Center().x, playPane.bottom - _ui.TargetPixels() * 2.0f} : playPane.Center();
  const float half = _ui.Pixels(MARK_SPACING_MILLIMETERS) * 0.5f;
  const float radius = _ui.Pixels(MARK_RADIUS_MILLIMETERS);
  if (_ui.Mark(NeuronClient::MakeId("input-mark", 0), {center.x - half, center.y}, radius, theme.accent))
  {
    ++m_leftTaps;
  }
  if (_ui.Mark(NeuronClient::MakeId("input-mark", 1), {center.x + half, center.y}, radius, theme.text))
  {
    ++m_rightTaps;
  }
}

} // namespace GameApp
