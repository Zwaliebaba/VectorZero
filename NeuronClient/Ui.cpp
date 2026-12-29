#include "pch.h"

#include "Ui.h"

#include "DesignTokens.h"

#include <algorithm>
#include <array>
#include <cmath>
#include <cstdlib>
#include <numbers>
#include <utility>

namespace NeuronClient
{

namespace
{

constexpr double SPACING_MILLIMETERS = 2.0;
constexpr double ROW_PADDING_MILLIMETERS = 2.0;
constexpr double PAGE_SWIPE_MILLIMETERS = 8.0; // a pan shorter than this on a list does not turn the page
constexpr float HEADING_SCALE = 1.35f;
constexpr float UNWRAPPED_WIDTH_PIXELS = 1.0e7f; // wider than any line, so that a measure does not wrap
constexpr float FOCUS_RING_PIXELS = 2.0f;
constexpr float TAB_UNDERLINE_PIXELS = 3.0f;
constexpr float MARK_PRESSED_RING_PIXELS = 2.0f;

constexpr double OPTION_BAR_MILLIMETERS = 1.0; // the leading bar of a selected option
constexpr double OPTION_RING_MILLIMETERS = 4.5;
constexpr double POINTER_MILLIMETERS = 1.5; // how far a popover's pointer reaches towards its anchor
constexpr double POPOVER_PADDING_MILLIMETERS = 2.4;
constexpr double COACH_CARD_MILLIMETERS = 80.0;
constexpr double BOTTOM_TAB_MILLIMETERS = 14.0;
constexpr double SWITCH_WIDTH_MILLIMETERS = 9.0;
constexpr double SWITCH_HEIGHT_MILLIMETERS = 5.0;
constexpr double SLIDER_KNOB_MILLIMETERS = 5.0;
constexpr double SLIDER_TRACK_MILLIMETERS = 0.8;
constexpr float GLYPH_EMS = 0.85f;
constexpr float VEIL_ALPHA = 0.7f;
constexpr float SHADOW_ALPHA = 0.45f;
constexpr float OUTLINE_PIXELS = 1.5f;
constexpr float PRESSED_OUTLINE_PIXELS = 2.5f;

// The parts of an overlay that only cover: they take the touches under them and do nothing else.
constexpr std::uint64_t DISMISS_PART = 0xFFFF'FFFF'0000'0010ULL;
constexpr std::uint64_t PANEL_PART = 0xFFFF'FFFF'0000'0011ULL;
constexpr std::uint64_t CARD_PART = 0xFFFF'FFFF'0000'0012ULL;
constexpr std::uint64_t PRIMARY_PART = 0xFFFF'FFFF'0000'0013ULL;
constexpr std::uint64_t VEIL_PART = 0xFFFF'FFFF'0000'0020ULL; // and the three after it

/// Where a run of _size starts so that it lies within [_low, _high] if it can, as near _start as it
/// can; against _low when it is longer than the room.
[[nodiscard]] float ClampStart(float _start, float _size, float _low, float _high) noexcept
{
  return std::max(_low, std::min(_start, _high - _size));
}

[[nodiscard]] bool Inside(const Rect& _inner, const Rect& _outer) noexcept
{
  return _inner.left >= _outer.left && _inner.top >= _outer.top && _inner.right <= _outer.right && _inner.bottom <= _outer.bottom;
}

} // namespace

Ui::Ui(TextMeasure _measure, Theme _theme)
  : m_measure(std::move(_measure)),
    m_theme(_theme)
{
}

void Ui::ResetMotion() noexcept
{
  m_motion.clear();
  m_surfaces.clear();
  m_release.reset();
  m_pressed.reset();
  m_tracking = false;
  m_deadline.reset();
  m_previousTargets.clear();
  m_focused.reset();
  m_popover.reset();
}

void Ui::WakeAfter(std::int64_t _milliseconds) noexcept
{
  if (m_frame.active && m_frame.milliseconds && _milliseconds > 0)
  {
    m_deadline = std::min(m_deadline.value_or(_milliseconds), _milliseconds);
  }
}

float Ui::Progress(std::int64_t _start, std::int64_t _duration) noexcept
{
  const std::int64_t elapsed = std::max<std::int64_t>(0, Now() - _start);
  if (!Animating() || elapsed >= _duration)
  {
    return 1.0f;
  }
  WakeAfter(std::min(FRAME_MILLISECONDS, _duration - elapsed));
  return static_cast<float>(elapsed) / static_cast<float>(_duration);
}

float Ui::Reveal(WidgetId _id, std::int64_t _duration)
{
  auto found = std::ranges::find(m_motion, _id, &Motion::id);
  if (found == m_motion.end())
  {
    m_motion.push_back({_id, Now(), 0.0f, 1.0f});
    found = m_motion.end() - 1;
  }
  found->seen = true;
  if (!Animating())
  {
    found->start = Now() - _duration;
  }
  return Progress(found->start, _duration);
}

float Ui::Slide(WidgetId _id, float _destination, std::int64_t _duration)
{
  const auto found = std::ranges::find(m_motion, _id, &Motion::id);
  if (found == m_motion.end())
  {
    m_motion.push_back({_id, Now(), _destination, _destination});
    return _destination;
  }
  Motion& motion = *found;
  motion.seen = true;
  if (!Animating())
  {
    motion.from = motion.target = _destination;
  }
  const float value =
    motion.from == motion.target ? motion.target : std::lerp(motion.from, motion.target, Settle(Progress(motion.start, _duration)));
  if (motion.target != _destination)
  {
    motion = {_id, Now(), value, _destination};
    WakeAfter(std::min(FRAME_MILLISECONDS, _duration));
  }
  return value;
}

float Ui::Openness(WidgetId _id, bool _open, bool _hold)
{
  const float goal = _open ? 1.0f : 0.0f;
  const auto found = std::ranges::find(m_motion, _id, &Motion::id);
  if (found == m_motion.end())
  {
    m_motion.push_back({_id, Now(), goal, goal});
    return goal;
  }
  Motion& motion = *found;
  motion.seen = true;
  if (_hold && Animating())
  {
    motion.start += Now() - m_previousTime;
  }
  const auto sample = [this, &motion]()
  {
    const auto delta = static_cast<float>(Now() - motion.start) / static_cast<float>(FOLD_MILLISECONDS);
    return std::clamp(motion.from + (motion.target > 0.0f ? delta : -delta), 0.0f, 1.0f);
  };
  const float value = Animating() ? sample() : goal;
  if (motion.target != goal || !Animating())
  {
    motion = {_id, Now(), value, goal};
  }
  const auto remaining = static_cast<std::int64_t>(std::lround(std::abs(goal - value) * static_cast<float>(FOLD_MILLISECONDS)));
  if (!_hold)
  {
    WakeAfter(std::min(FRAME_MILLISECONDS, remaining));
  }
  return Settle(value);
}

void Ui::Underline(WidgetId _id, Rect _line)
{
  _line.left = Slide(ChildId(_id, 91), _line.left, TAB_MILLISECONDS);
  _line.right = Slide(ChildId(_id, 92), _line.right, TAB_MILLISECONDS);
  m_draw->FillRect(_line, m_theme.accent);
}

void Ui::Selection(WidgetId _id, const Rect& _area)
{
  const float left = 1.0f - Respond(Reveal(ChildId(_id, 93), SELECTION_MILLISECONDS));
  if (left > 0.0f)
  {
    m_draw->StrokeRect(_area.Inflated(Pixels(SELECTION_OFFSET_MILLIMETERS) * left), m_theme.accent.WithAlpha(left), 1.0f,
                       Pixels(CORNER_MILLIMETERS));
  }
}

void Ui::Backing(WidgetId _id, const Rect& _area, Color _color, float _corner, std::int64_t _close, bool _sheet)
{
  // Only geometry survives a close. A replacement in the same slot takes ownership immediately.
  const auto found = std::ranges::find(m_surfaces, _id, &Surface::id);
  const Surface current{_id, _area, _color, _corner, _close, std::nullopt, true, _sheet};
  if (_sheet && (found == m_surfaces.end() || found->closing.has_value()))
  {
    ++m_sheetsOpened;
  }
  if (found == m_surfaces.end())
  {
    m_surfaces.push_back(current);
  }
  else
  {
    *found = current;
  }
  if (_sheet)
  {
    m_draw->FillGradient(_area, _color, PLATE_BOTTOM_SHARE, _corner);
  }
  else
  {
    m_draw->FillRect(_area, _color, _corner);
  }
}

void Ui::Sheet(WidgetId _id, const Rect& _area, Color _color, float _corner)
{
  // A sheet is a plate too (D459), as opaque as the colour it is given.
  Backing(_id, _area, m_theme.plate.WithAlpha(_color.alpha), _corner, SHEET_CLOSE_MILLISECONDS, true);
  PlateEdge(_area, false);
  const float left = 1.0f - Respond(Reveal(ChildId(_id, 94), SHEET_MILLISECONDS));
  if (left > 0.0f)
  {
    const float x = _area.left + Pixels(SHEET_EDGE_MILLIMETERS) * left;
    m_draw->FillRect({x, _area.top, x + Pixels(STROKE_MILLIMETERS), _area.bottom}, m_theme.accent.WithAlpha(left));
  }
}

void Ui::Release(std::optional<WidgetId> _id, bool _valid) noexcept
{
  if (!_id || !Animating())
  {
    return;
  }
  m_release = _id;
  m_releasedAt = Now();
  m_releaseDuration = _valid ? RELEASE_MILLISECONDS : CANCEL_MILLISECONDS;
  m_releaseStrength = _valid && (!m_pressed || m_pressedAt == Now()) ? 1.0f : Respond(Progress(m_pressedAt, PRESS_MILLISECONDS));
}

void Ui::PressFill(WidgetId _id, const Rect& _area, float _opacity)
{
  if (IsPressed(_id))
  {
    m_draw->FillRect(_area, m_theme.pressed.WithAlpha(_opacity), Pixels(CORNER_MILLIMETERS));
    return;
  }
  if (!Animating() || (m_pressed != _id && m_release != _id))
  {
    return;
  }
  const float fill = m_pressed == _id ? Respond(Progress(m_pressedAt, PRESS_MILLISECONDS))
                                      : (1.0f - Respond(Progress(m_releasedAt, m_releaseDuration))) * m_releaseStrength;
  if (fill > 0.0f)
  {
    m_draw->FillRect(_area.Inflated(-Pixels(PRESS_INSET_MILLIMETERS)), m_theme.pressed.WithAlpha(_opacity * fill),
                     Pixels(CORNER_MILLIMETERS));
  }
}

void Ui::PressFeedback(WidgetId _id, const Rect& _visual, float _opacity)
{
  if (!Animating() || (m_pressed != _id && m_release != _id))
  {
    return;
  }
  const bool held = m_pressed == _id;
  const float outline = held ? 1.0f : 1.0f - Respond(Progress(m_releasedAt, m_releaseDuration));
  if (outline <= 0.0f)
  {
    m_release.reset();
    return;
  }
  const Rect inset = _visual.Inflated(-Pixels(PRESS_INSET_MILLIMETERS));
  if (_opacity > 0.0f)
  {
    PressFill(_id, _visual, _opacity);
  }
  m_draw->StrokeRect(inset, m_theme.text.WithAlpha(outline), PRESSED_OUTLINE_PIXELS, Pixels(CORNER_MILLIMETERS));
}

void Ui::Begin(const FrameDesc& _frame, DrawList& _draw)
{
  const auto previous = m_frame.milliseconds;
  m_resized =
    previous.has_value() && (m_frame.viewport.width != _frame.viewport.width || m_frame.viewport.height != _frame.viewport.height ||
                             m_frame.metrics.pixelsPerMillimeter != _frame.metrics.pixelsPerMillimeter ||
                             m_frame.metrics.interaction != _frame.metrics.interaction);
  m_frame = _frame;
  m_previousTime = previous.value_or(Now());
  if (previous && m_frame.milliseconds)
  {
    m_frame.milliseconds = std::max(*previous, Now());
  }
  m_deadline.reset();
  if (!Animating())
  {
    m_release.reset();
  }
  if (m_resized || !m_frame.active)
  {
    m_pressed.reset();
    m_release.reset();
    m_tracking = false;
    m_previousTargets.clear();
  }
  for (Motion& motion : m_motion)
  {
    motion.seen = false;
  }
  for (Surface& surface : m_surfaces)
  {
    surface.visible = false;
  }
  m_draw = &_draw;
  m_pageDraw = &_draw;
  m_overlayDraw.Clear();
  m_layer = HitLayer::Page;
  m_popoverDrawn = false;
  m_remembered.clear();
  m_primaries = 0;
  m_primaryRects.clear();
  m_targets.clear();
  m_lists.clear();
  m_pageTurns.clear();
  m_activated.clear();
  m_sliderSteps.clear();
  m_longPressed.reset();
  m_number.reset();
  m_escape = false;
  m_anotherFrame = false;
  m_arrowsHeld = std::exchange(m_arrowsClaimed, false);

  m_worldInput.clear();
  if (m_resized)
  {
    m_frame.input = {};
  }
  for (const InputEvent& event : m_frame.input)
  {
    const bool start = event.kind == InputKind::Tap || event.kind == InputKind::LongPress || event.kind == InputKind::PanStart ||
                       event.kind == InputKind::Wheel || event.kind == InputKind::Press;
    if (!start || (!Covered(event.position) &&
                   !std::ranges::any_of(m_surfaces, [&](const Surface& _surface) { return _surface.area.Contains(event.position); }) &&
                   !(event.kind == InputKind::Tap && m_tracking && m_capture && (!m_pressed || m_pressed != TargetAt(event.position)))))
    {
      m_worldInput.push_back(event);
    }
    Resolve(event);
  }
  if (!m_activated.empty() || !m_pageTurns.empty())
  {
    m_anotherFrame = true;
  }
}

void Ui::End()
{
  // A popover the screen stopped drawing is closed, unless it was opened after its drawing call.
  if (m_popover.has_value() && !m_popoverDrawn && !m_popoverFresh)
  {
    m_popover.reset();
  }
  m_popoverFresh = false;
  std::erase_if(m_motion, [](const Motion& _motion) { return !_motion.seen; });
  const auto absent = [this](WidgetId _id) { return std::ranges::find(m_targets, _id, &HitTarget::id) == m_targets.end(); };
  if (m_pressed && absent(*m_pressed))
  {
    m_pressed.reset();
  }
  if (m_release && absent(*m_release))
  {
    m_release.reset();
  }
  std::erase_if(m_surfaces,
                [this](Surface& _surface)
                {
                  if (_surface.visible)
                  {
                    return false;
                  }
                  if (!_surface.closing)
                  {
                    _surface.closing = Now();
                  }
                  const float u = Progress(*_surface.closing, _surface.closeDuration);
                  if (u >= 1.0f)
                  {
                    return true;
                  }
                  m_pageDraw->FillRect(_surface.area, _surface.color.WithAlpha(_surface.color.alpha * (1.0f - u)), _surface.corner);
                  AddCover(_surface.id, _surface.area);
                  return false;
                });
  m_pageDraw->Append(m_overlayDraw);
#if defined(_DEBUG)
  if (m_primaries > 1)
  {
    OutputDebugStringW(L"Ui: more than one Primary button on the page in one frame (UIDesignSystem.md 6.6).\n");
  }
#endif
  m_previousPrimaries = m_primaries;
  m_previousTargets.swap(m_targets);
  // The old traversal order still describes the neighbours of a vanished row.
  if (m_keyboardFocus && m_focused)
  {
    const auto reachable = [this](const HitTarget& _old)
    {
      const auto current = std::ranges::find(m_previousTargets, _old.id, &HitTarget::id);
      return current != m_previousTargets.end() && Focusable(*current);
    };
    const auto old = std::ranges::find(m_targets, *m_focused, &HitTarget::id);
    if (old != m_targets.end() && !reachable(*old))
    {
      m_focused.reset();
      const auto next = std::find_if(old, m_targets.end(), reachable);
      if (next != m_targets.end())
      {
        m_focused = next->id;
      }
      else
      {
        for (auto prior = old; prior != m_targets.begin() && !m_focused;)
        {
          --prior;
          if (reachable(*prior))
          {
            m_focused = prior->id;
          }
        }
      }
      m_anotherFrame = true;
    }
  }
  m_previousLists.swap(m_lists);
  m_previousSliders.swap(m_sliders);
  m_sliders.clear();
  m_previousBlocks.swap(m_blocks);
  m_blocks.clear();
  m_previousSheetsOpened = std::exchange(m_sheetsOpened, 0);
  m_previousRemembered.swap(m_remembered);
  m_draw = nullptr;
  m_pageDraw = nullptr;
}

std::optional<WidgetId> Ui::TargetAt(Point _point) const noexcept
{
  const std::optional<WidgetId> hit = HitTest(m_previousTargets, _point);
  if (!hit.has_value())
  {
    return std::nullopt;
  }
  const auto found = std::ranges::find_if(m_previousTargets, [&hit](const HitTarget& _target) { return _target.id == *hit; });
  if (found != m_previousTargets.end() && found->layer == HitLayer::OverlayCover)
  {
    return std::nullopt; // what an overlay covers takes the touch and does nothing with it
  }
  return hit;
}

bool Ui::Covered(Point _point) const noexcept
{
  return std::ranges::any_of(m_previousTargets, [_point](const HitTarget& _target)
                             { return _target.layer != HitLayer::Page && _target.target.Contains(_point); });
}

bool Ui::Focusable(const HitTarget& _target) const noexcept
{
  if (std::ranges::find(m_previousBlocks, _target.id) != m_previousBlocks.end())
  {
    return false;
  }
  if (_target.layer == HitLayer::OverlayCover)
  {
    return false;
  }
  const bool overlay = std::ranges::any_of(m_previousTargets, [](const HitTarget& _other) { return _other.layer != HitLayer::Page; });
  // Under an overlay, the keys reach what a finger could: what a tap on its middle would reach.
  return !overlay || HitTest(m_previousTargets, _target.visual.Center()) == _target.id;
}

void Ui::Resolve(const InputEvent& _event)
{
  switch (_event.kind)
  {
  case InputKind::Press:
    m_tracking = true;
    m_pressedAt = Now();
    m_release.reset();
    m_pressed = TargetAt(_event.position);
    m_capture = m_pressed;
    break;
  case InputKind::Tap:
  {
    const auto target = TargetAt(_event.position);
    const bool valid = !m_tracking || (m_pressed && m_pressed == target);
    m_tracking = false;
    Release(valid ? target : m_pressed, valid);
    m_pressed.reset();
    if (m_popover.has_value() && HitTest(m_previousTargets, _event.position) == ChildId(*m_popover, DISMISS_PART))
    {
      // A tap outside an open popover closes it, and does nothing else.
      m_popover.reset();
      m_anotherFrame = true;
      break;
    }
    const std::optional<WidgetId> tapped = TargetAt(_event.position);
    if (tapped.has_value() && std::ranges::find(m_previousBlocks, *tapped) != m_previousBlocks.end())
    {
      break; // the ground of a page: the touch is taken, and nothing is done with it
    }
    if (valid && tapped.has_value())
    {
      m_activated.push_back(*tapped);
      m_focused = tapped;
      m_keyboardFocus = false;
    }
    else if (m_arrowsHeld)
    {
      // A tap on the view that claims the arrows gives it the focus back (D202).
      m_focused.reset();
      m_keyboardFocus = false;
    }
    break;
  }
  case InputKind::LongPress:
    m_tracking = false;
    Release(m_pressed, false);
    m_pressed.reset();
    m_longPressed = TargetAt(_event.position);
    break;
  case InputKind::PanStart:
    m_tracking = false;
    Release(m_pressed, false);
    m_pressed.reset();
    m_panList = ListAt(_event.position);
    break;
  case InputKind::Pan:
  case InputKind::Pinch:
  case InputKind::Twist:
  case InputKind::Tilt:
  case InputKind::TwoFingersUp:
    m_tracking = false;
    Release(m_pressed, false);
    m_pressed.reset();
    break;
  case InputKind::KeyUp:
    break;
  case InputKind::PanEnd:
  {
    m_tracking = false;
    // A swipe up, or to the left, brings the next page, as turning a page of a book does.
    const float threshold = Pixels(PAGE_SWIPE_MILLIMETERS);
    const float dx = _event.total.x;
    const float dy = _event.total.y;
    if (std::abs(dy) >= std::abs(dx) && std::abs(dy) >= threshold)
    {
      TurnPage(m_panList, dy < 0.0f ? 1 : -1);
    }
    else if (std::abs(dx) > std::abs(dy) && std::abs(dx) >= threshold)
    {
      TurnPage(m_panList, dx < 0.0f ? 1 : -1);
    }
    m_panList.reset();
    break;
  }
  case InputKind::Cancel:
    m_tracking = false;
    Release(m_pressed, false);
    m_pressed.reset();
    m_panList.reset();
    break;
  case InputKind::Wheel:
  {
    // A precise touchpad sends fractions of a notch; a page turns per whole notch.
    m_wheelNotches += _event.wheelNotches;
    const std::optional<WidgetId> list = ListAt(_event.position);
    while (m_wheelNotches >= 1.0f)
    {
      TurnPage(list, -1);
      m_wheelNotches -= 1.0f;
    }
    while (m_wheelNotches <= -1.0f)
    {
      TurnPage(list, 1);
      m_wheelNotches += 1.0f;
    }
    break;
  }
  case InputKind::KeyDown:
    switch (_event.key)
    {
    case Key::Tab:
      MoveFocus(1);
      break;
    case Key::Down:
    case Key::Right:
    case Key::Up:
    case Key::Left:
      // A slider with the keyboard focus keeps Left and Right, and moves its knob with them.
      if ((_event.key == Key::Left || _event.key == Key::Right) && KeyboardFocus().has_value() &&
          std::ranges::find(m_previousSliders, *KeyboardFocus()) != m_previousSliders.end())
      {
        m_sliderSteps.emplace_back(*KeyboardFocus(), _event.key == Key::Right ? 1 : -1);
        break;
      }
      // With no control holding the focus, the arrows are the view's that claimed them (D202).
      if (!m_arrowsHeld || KeyboardFocus().has_value())
      {
        MoveFocus(_event.key == Key::Down || _event.key == Key::Right ? 1 : -1);
      }
      break;
    case Key::Enter:
      if (m_focused.has_value() && std::ranges::any_of(m_previousTargets, [this](const HitTarget& _target)
                                                       { return _target.id == *m_focused && Focusable(_target); }))
      {
        m_activated.push_back(*m_focused);
        if (!_event.repeat)
        {
          Release(m_focused, true);
        }
      }
      break;
    case Key::PageDown:
      TurnPage(ListWithFocus(), 1);
      break;
    case Key::PageUp:
      TurnPage(ListWithFocus(), -1);
      break;
    case Key::Escape:
      if (m_popover.has_value())
      {
        m_popover.reset(); // Escape closes the popover, and goes no further back
        m_anotherFrame = true;
      }
      else if (m_arrowsHeld && KeyboardFocus().has_value())
      {
        // Escape gives the focus back to the view that claimed the arrows, and goes no further (D202).
        m_focused.reset();
        m_keyboardFocus = false;
        m_anotherFrame = true;
      }
      else
      {
        m_escape = true;
      }
      break;
    case Key::Number:
      m_number = _event.number;
      break;
    case Key::Plus:
    case Key::Minus:
    case Key::F:
    case Key::Q:
    case Key::E:
    case Key::R:
    case Key::Home:
      break; // a screen that answers to them reads them from Input()
    }
    break;
  }
}

void Ui::MoveFocus(int _step)
{
  std::vector<WidgetId> reachable;
  reachable.reserve(m_previousTargets.size());
  for (const HitTarget& target : m_previousTargets)
  {
    if (Focusable(target))
    {
      reachable.push_back(target.id);
    }
  }
  if (reachable.empty())
  {
    return;
  }
  const auto count = static_cast<std::ptrdiff_t>(reachable.size());
  std::ptrdiff_t index = _step > 0 ? -1 : 0;
  if (m_focused.has_value())
  {
    const auto found = std::ranges::find(reachable, *m_focused);
    if (found != reachable.end())
    {
      index = found - reachable.begin();
    }
  }
  index = ((index + _step) % count + count) % count;
  m_focused = reachable[static_cast<std::size_t>(index)];
  m_keyboardFocus = true;
  m_anotherFrame = true;
}

void Ui::TurnPage(std::optional<WidgetId> _list, int _pages)
{
  if (!_list.has_value())
  {
    return;
  }
  for (auto& [list, pages] : m_pageTurns)
  {
    if (list == *_list)
    {
      pages += _pages;
      return;
    }
  }
  m_pageTurns.emplace_back(*_list, _pages);
}

std::optional<WidgetId> Ui::ListAt(Point _point) const noexcept
{
  if (Covered(_point))
  {
    return std::nullopt;
  }
  for (const ListArea& list : m_previousLists)
  {
    if (list.area.Contains(_point))
    {
      return list.id;
    }
  }
  return std::nullopt;
}

std::optional<WidgetId> Ui::ListWithFocus() const noexcept
{
  if (m_focused.has_value())
  {
    for (const HitTarget& target : m_previousTargets)
    {
      if (target.id == *m_focused)
      {
        if (const std::optional<WidgetId> list = ListAt(target.visual.Center()); list.has_value())
        {
          return list;
        }
      }
    }
  }
  if (m_previousLists.empty())
  {
    return std::nullopt;
  }
  return m_previousLists.front().id;
}

int Ui::PageTurnsFor(WidgetId _list) const noexcept
{
  for (const auto& [list, pages] : m_pageTurns)
  {
    if (list == _list)
    {
      return pages;
    }
  }
  return 0;
}

float Ui::SpacingPixels() const noexcept
{
  return Pixels(SPACING_MILLIMETERS);
}

TextStyle Ui::Body() const noexcept
{
  return {Pixels(MINIMUM_BODY_EM_MILLIMETERS), FontWeight::Regular, TextAlign::Leading};
}

TextStyle Ui::Heading() const noexcept
{
  return {Pixels(MINIMUM_BODY_EM_MILLIMETERS) * HEADING_SCALE, FontWeight::Bold, TextAlign::Leading};
}

SizeClass Ui::Class() const noexcept
{
  return SizeClassFor(m_frame.viewport.width, m_frame.metrics);
}

Size Ui::Measure(std::wstring_view _text, const TextStyle& _style, float _maxWidthPixels) const
{
  if (_text.empty())
  {
    return {0.0f, 0.0f};
  }
  return m_measure(_text, _style, _maxWidthPixels);
}

std::wstring Ui::FitLine(std::wstring_view _text, const TextStyle& _style, float _widthPixels) const
{
  const auto lineWidth = [&](std::wstring_view _line) { return Measure(_line, _style, UNWRAPPED_WIDTH_PIXELS).width; };
  if (lineWidth(_text) <= _widthPixels)
  {
    return std::wstring(_text);
  }
  // The longest start of it that fits with "…" after it, found by halving: a longer start is never narrower.
  const auto shortened = [&](std::size_t _length)
  {
    std::wstring_view kept = _text.substr(0, _length);
    if (!kept.empty() && kept.back() >= 0xD800 && kept.back() <= 0xDBFF) // never half of a surrogate pair
    {
      kept.remove_suffix(1);
    }
    while (!kept.empty() && (kept.back() == L' ' || kept.back() == L'\u00B7')) // nor a dangling " ·"
    {
      kept.remove_suffix(1);
    }
    return std::wstring(kept) + L"\u2026";
  };
  std::size_t fits = 0;
  std::size_t tooLong = _text.size();
  while (tooLong - fits > 1)
  {
    const std::size_t middle = fits + (tooLong - fits) / 2;
    if (lineWidth(shortened(middle)) <= _widthPixels)
    {
      fits = middle;
    }
    else
    {
      tooLong = middle;
    }
  }
  std::wstring line = shortened(fits);
  return lineWidth(line) <= _widthPixels ? line : std::wstring();
}

void Ui::Panel(const Rect& _area, bool _selected)
{
  const float corner = Pixels(CORNER_MILLIMETERS);
  const Color fill = _selected ? m_theme.raised : m_theme.panel;
  const float shadow = Pixels(0.65);
  m_draw->FillRect({_area.left, _area.top + shadow, _area.right + shadow, _area.bottom + shadow}, {0, 0, 0, 0.25f}, corner);
  m_draw->FillGradient(_area, fill, 0.63f, corner);
  m_draw->StrokeRect(_area, _selected ? m_theme.accent : m_theme.mutedText.WithAlpha(0.28f), 1.0f, corner);
  const float edge = std::min(Pixels(0.25), _area.Height());
  m_draw->FillRect({_area.left + corner, _area.top, _area.right - corner, _area.top + edge},
                   m_theme.accent.WithAlpha(_selected ? 0.5f : 0.16f));
}

void Ui::Plate(const Rect& _area, bool _marked, float _alpha)
{
  m_draw->FillGradient(_area, m_theme.plate.WithAlpha(_alpha), PLATE_BOTTOM_SHARE, Pixels(CORNER_MILLIMETERS));
  PlateEdge(_area, _marked);
}

void Ui::PlateEdge(const Rect& _area, bool _marked)
{
  const float corner = Pixels(CORNER_MILLIMETERS);
  m_draw->StrokeRect(_area, m_theme.accent.WithAlpha(_marked ? 1.0f : PLATE_EDGE_ALPHA), _marked ? 2.0f : 1.0f, corner);
  const float edge = std::min(std::max(1.0f, Pixels(PLATE_TOP_MILLIMETERS)), _area.Height());
  m_draw->FillRect({_area.left + corner, _area.top, _area.right - corner, _area.top + edge},
                   m_theme.accent.WithAlpha(_marked ? 1.0f : PLATE_TOP_ALPHA));
}

float Ui::Label(const Rect& _area, std::wstring_view _text, const TextStyle& _style, Color _color)
{
  const Size size = Measure(_text, _style, _area.Width());
  m_draw->Text(_text, _style, {_area.left, _area.top, _area.right, _area.top + size.height}, _color);
  return size.height;
}

std::wstring Ui::LabelLine(const Rect& _area, std::wstring_view _text, const TextStyle& _style, Color _color)
{
  // Measured without a wrap, a line is as wide as it is; the longest start of it that fits, with
  // "…" after it, is drawn when the whole does not.
  constexpr float UNWRAPPED = UNWRAPPED_WIDTH_PIXELS;
  const float width = _area.Width();
  std::wstring line(_text);
  if (Measure(line, _style, UNWRAPPED).width > width)
  {
    std::size_t low = 0;
    std::size_t high = _text.size();
    while (low < high)
    {
      const std::size_t middle = (low + high + 1) / 2;
      if (Measure(std::wstring(_text.substr(0, middle)) + L"…", _style, UNWRAPPED).width <= width)
      {
        low = middle;
      }
      else
      {
        high = middle - 1;
      }
    }
    std::wstring_view kept = _text.substr(0, low);
    while (!kept.empty() && (kept.back() == L' ' || kept.back() == L'·'))
    {
      kept.remove_suffix(1);
    }
    line = std::wstring(kept) + L"…";
  }
  TextStyle single = _style;
  single.singleLine = true;
  const float height = Measure(line, single, UNWRAPPED).height;
  const float top = _area.Center().y - height * 0.5f;
  m_draw->Text(line, single, {_area.left, top, _area.right, top + height}, _color);
  return line;
}

bool Ui::Button(WidgetId _id, const Rect& _visual, std::wstring_view _label, Emphasis _emphasis)
{
  AddTarget(_id, _visual);
  const bool pressed = IsPressed(_id);
  const float corner = Pixels(CORNER_MILLIMETERS);
  if (_emphasis == Emphasis::Primary && m_draw == m_pageDraw)
  {
    ++m_primaries;
    m_primaryRects.push_back(_visual);
  }

  // Pressed is always a heavier outline, never only a change of fill.
  TextStyle style = Body();
  style.align = TextAlign::Center;
  Color textColor = m_theme.text;
  switch (_emphasis)
  {
  case Emphasis::Primary:
  case Emphasis::Chosen:
    m_draw->FillGradient(_visual, m_theme.accent, 0.78f, corner);
    m_draw->StrokeRect(_visual, pressed ? m_theme.text : m_theme.accent, pressed ? PRESSED_OUTLINE_PIXELS : 1.0f, corner);
    style.weight = FontWeight::Bold;
    textColor = m_theme.accentText;
    break;
  case Emphasis::Secondary:
    m_draw->FillGradient(_visual, m_theme.panel, 0.65f, corner);
    if (pressed)
    {
      m_draw->FillRect(_visual, m_theme.pressed, corner);
    }
    m_draw->StrokeRect(_visual, m_theme.accent, pressed ? PRESSED_OUTLINE_PIXELS : OUTLINE_PIXELS, corner);
    break;
  case Emphasis::Quiet:
    if (pressed)
    {
      m_draw->FillRect(_visual, m_theme.pressed, corner);
      m_draw->StrokeRect(_visual, m_theme.mutedText, PRESSED_OUTLINE_PIXELS, corner);
    }
    textColor = m_theme.accent;
    break;
  case Emphasis::Danger:
  {
    if (pressed)
    {
      m_draw->FillRect(_visual, m_theme.pressed, corner);
    }
    m_draw->StrokeRect(_visual, m_theme.warning, pressed ? PRESSED_OUTLINE_PIXELS : OUTLINE_PIXELS, corner);
    PressFeedback(_id, _visual, 1.0f);
    // The warning shape before the label: the colour is not alone.
    const float glyph = GlyphPixels();
    const float gap = SpacingPixels() * 0.5f;
    const Size text = Measure(_label, style, std::max(1.0f, _visual.Width() - glyph - gap));
    const float left = _visual.Center().x - (glyph + gap + text.width) * 0.5f;
    const float middle = _visual.Center().y;
    DrawGlyph(Glyph::Triangle, {left, middle - glyph * 0.5f, left + glyph, middle + glyph * 0.5f}, m_theme.warning);
    TextStyle leading = style;
    leading.align = TextAlign::Leading;
    DrawCentered({left + glyph + gap, _visual.top, left + glyph + gap + text.width + 1.0f, _visual.bottom}, _label, leading, textColor);
    DrawFocus(_id, _visual, false);
    return IsActivated(_id);
  }
  }
  PressFeedback(_id, _visual, _emphasis == Emphasis::Primary || _emphasis == Emphasis::Chosen ? 0.28f : 1.0f);
  DrawCentered(_visual, _label, style, textColor);
  DrawFocus(_id, _visual, false);
  return IsActivated(_id);
}

bool Ui::Toggle(WidgetId _id, const Rect& _visual, std::wstring_view _label, bool& _on, ToggleLook _look)
{
  AddTarget(_id, _visual);
  const bool activated = IsActivated(_id);
  if (activated)
  {
    _on = !_on;
  }

  if (_look == ToggleLook::Switch)
  {
    // On and off differ in where the knob is, not only in the colour of the track.
    const float height = std::min(_visual.Height(), Pixels(SWITCH_HEIGHT_MILLIMETERS));
    const float width = Pixels(SWITCH_WIDTH_MILLIMETERS);
    const float top = _visual.Center().y - height * 0.5f;
    const Rect track = {_visual.left, top, _visual.left + width, top + height};
    m_draw->FillRect(track, _on ? m_theme.accent : (IsPressed(_id) ? m_theme.pressed : m_theme.raised), height * 0.5f);
    m_draw->StrokeRect(track, _on ? m_theme.accent : m_theme.mutedText, IsPressed(_id) ? PRESSED_OUTLINE_PIXELS : OUTLINE_PIXELS,
                       height * 0.5f);
    const float knob = height * 0.5f - 3.0f;
    const Point knobCenter = {Slide(_id, _on ? track.right - height * 0.5f : track.left + height * 0.5f, SWITCH_MILLISECONDS),
                              track.Center().y};
    m_draw->FillCircle(knobCenter, std::max(1.0f, knob), _on ? m_theme.accentText : m_theme.mutedText);
    const Rect text = {track.right + SpacingPixels(), _visual.top, _visual.right, _visual.bottom};
    DrawCentered(text, _label, Body(), m_theme.text);
    DrawFocus(_id, _visual);
    return activated;
  }

  const float box = std::min(_visual.Height(), Body().emPixels * 1.2f);
  const float boxTop = _visual.Center().y - box * 0.5f;
  const Rect boxRect = {_visual.left, boxTop, _visual.left + box, boxTop + box};
  m_draw->FillRect(boxRect, IsPressed(_id) ? m_theme.pressed : m_theme.raised, box * 0.2f);
  m_draw->StrokeRect(boxRect, m_theme.mutedText, 1.0f, box * 0.2f);
  if (_on)
  {
    // A tick, not only a fill: on and off differ in shape.
    const float inset = box * 0.25f;
    m_draw->FillRect(boxRect.Inflated(-inset * 0.5f), m_theme.accent, box * 0.15f);
    m_draw->Line({boxRect.left + inset, boxRect.top + box * 0.55f}, {boxRect.left + box * 0.45f, boxRect.bottom - inset}, 2.0f,
                 m_theme.accentText);
    m_draw->Line({boxRect.left + box * 0.45f, boxRect.bottom - inset}, {boxRect.right - inset, boxRect.top + inset}, 2.0f,
                 m_theme.accentText);
  }
  const Rect text = {boxRect.right + SpacingPixels(), _visual.top, _visual.right, _visual.bottom};
  DrawCentered(text, _label, Body(), m_theme.text);
  DrawFocus(_id, _visual);
  return activated;
}

bool Ui::Choice(WidgetId _id, const Rect& _area, std::span<const std::wstring_view> _options, std::size_t& _selected)
{
  const std::vector<Rect> cells = Columns(_area, _options.size(), SpacingPixels() * 0.5f);
  bool changed = false;
  for (std::size_t index = 0; index < _options.size(); ++index)
  {
    const WidgetId option = ChildId(_id, index);
    AddTarget(option, cells[index]);
    if (IsActivated(option) && _selected != index)
    {
      _selected = index;
      changed = true;
    }
  }
  for (std::size_t index = 0; index < _options.size(); ++index)
  {
    const WidgetId option = ChildId(_id, index);
    const bool chosen = index == _selected;
    const Color fill = chosen ? m_theme.accent : (IsPressed(option) ? m_theme.pressed : m_theme.raised);
    m_draw->FillRect(cells[index], fill, Pixels(CORNER_MILLIMETERS));
    PressFill(option, cells[index], chosen ? 0.28f : 1.0f);
    TextStyle style = Body();
    style.align = TextAlign::Center;
    style.weight = chosen ? FontWeight::Bold : FontWeight::Regular;
    DrawCentered(cells[index], _options[index], style, chosen ? m_theme.accentText : m_theme.text);
    if (chosen)
    {
      const Rect& cell = cells[index];
      Underline(_id, {cell.left, cell.bottom - TAB_UNDERLINE_PIXELS, cell.right, cell.bottom});
    }
    DrawFocus(option, cells[index]);
  }
  return changed;
}

bool Ui::Tabs(WidgetId _id, const Rect& _area, std::span<const std::wstring_view> _labels, std::size_t& _selected,
              std::span<const Glyph> _icons)
{
  std::vector<Rect> cells;
  float left = _area.left;
  for (const std::wstring_view label : _labels)
  {
    const float width =
      std::max(TargetPixels(), Measure(label, Heading(), _area.Width()).width + SpacingPixels() * (_icons.empty() ? 3.0f : 5.0f));
    cells.push_back({left, _area.top, left + width, _area.bottom});
    left += width;
  }
  if (left > _area.right)
  {
    cells = Columns(_area, _labels.size(), 0.0f);
  }
  bool changed = false;
  for (std::size_t index = 0; index < _labels.size(); ++index)
  {
    const WidgetId tab = ChildId(_id, index);
    AddTarget(tab, cells[index]);
    if (IsActivated(tab) && _selected != index)
    {
      _selected = index;
      changed = true;
    }
  }
  m_draw->FillRect(_area, m_theme.panel);
  for (std::size_t index = 0; index < _labels.size(); ++index)
  {
    const WidgetId tab = ChildId(_id, index);
    const bool chosen = index == _selected;
    PressFill(tab, cells[index]);
    TextStyle style = Body();
    style.align = TextAlign::Center;
    style.weight = chosen ? FontWeight::Bold : FontWeight::Regular;
    Rect labelArea = cells[index];
    if (index < _icons.size() && labelArea.Width() > Pixels(26))
    {
      const float glyph = Pixels(3.2);
      const float inset = SpacingPixels();
      DrawGlyph(
        _icons[index],
        {labelArea.left + inset, labelArea.Center().y - glyph * 0.5f, labelArea.left + inset + glyph, labelArea.Center().y + glyph * 0.5f},
        chosen ? m_theme.accent : m_theme.mutedText);
      labelArea.left += inset + glyph;
    }
    DrawCentered(labelArea, _labels[index], style, chosen ? m_theme.text : m_theme.mutedText);
    if (chosen)
    {
      const Rect& cell = cells[index];
      Underline(_id, {cell.left, cell.bottom - TAB_UNDERLINE_PIXELS, cell.right, cell.bottom});
    }
    DrawFocus(tab, cells[index]);
  }
  return changed;
}

bool Ui::Slider(WidgetId _id, const Rect& _visual, float& _share, float _step)
{
  AddTarget(_id, _visual);
  m_sliders.push_back(_id);
  const float before = std::clamp(_share, 0.0f, 1.0f);
  float share = before;
  const float knob = std::min(_visual.Height(), Pixels(SLIDER_KNOB_MILLIMETERS)) * 0.5f;
  const float trackLeft = _visual.left + knob;
  const float trackRight = std::max(trackLeft + 1.0f, _visual.right - knob);
  const auto at = [&](float _x) { return std::clamp((_x - trackLeft) / (trackRight - trackLeft), 0.0f, 1.0f); };
  for (const InputEvent& event : Input())
  {
    switch (event.kind)
    {
    case InputKind::Press:
      // The press is the slider's when it lands on its target, as a tap would; the knob goes there at once.
      if (TargetAt(event.position) == _id)
      {
        m_sliderDrag = _id;
        share = at(event.position.x);
      }
      break;
    case InputKind::Pan:
      if (m_sliderDrag == _id)
      {
        share = at(event.position.x);
      }
      break;
    case InputKind::Tap:
      if (TargetAt(event.position) == _id)
      {
        share = at(event.position.x);
      }
      [[fallthrough]];
    case InputKind::PanEnd:
    case InputKind::Cancel:
    case InputKind::LongPress:
      if (m_sliderDrag == _id)
      {
        m_sliderDrag.reset();
      }
      break;
    default:
      break;
    }
  }
  // The keys it kept while it held the focus, each stepped from the nearest step, so that they land on whole steps.
  for (const auto& [slider, step] : m_sliderSteps)
  {
    if (slider == _id)
    {
      share = std::clamp((std::round(share / _step) + static_cast<float>(step)) * _step, 0.0f, 1.0f);
    }
  }
  _share = share;

  // A track, filled in the accent to the knob, and the knob: its place says the value, not only the fill.
  const bool held = m_sliderDrag == _id || IsPressed(_id);
  const float trackHeight = std::max(2.0f, Pixels(SLIDER_TRACK_MILLIMETERS));
  const float middle = _visual.Center().y;
  const Rect track = {trackLeft, middle - trackHeight * 0.5f, trackRight, middle + trackHeight * 0.5f};
  m_draw->FillRect(track, m_theme.mutedText.WithAlpha(0.45f), trackHeight * 0.5f);
  const float x = trackLeft + (trackRight - trackLeft) * share;
  m_draw->FillRect({trackLeft, track.top, x, track.bottom}, m_theme.accent, trackHeight * 0.5f);
  m_draw->FillCircle({x, middle}, knob, held ? m_theme.text : m_theme.accent);
  m_draw->StrokeCircle({x, middle}, knob, held ? PRESSED_OUTLINE_PIXELS : OUTLINE_PIXELS, m_theme.background);
  DrawFocus(_id, _visual, false);
  if (share != before)
  {
    m_anotherFrame = true;
  }
  return share != before;
}

void Ui::Block(const Rect& _area)
{
  const WidgetId id = ChildId(MakeId("ui-block"), m_blocks.size());
  m_blocks.push_back(id);
  AddTarget(id, _area);
}

bool Ui::Area(WidgetId _id, const Rect& _visual)
{
  AddTarget(_id, _visual);
  if (IsPressed(_id))
  {
    m_draw->StrokeRect(_visual, m_theme.text, PRESSED_OUTLINE_PIXELS, Pixels(CORNER_MILLIMETERS));
  }
  DrawFocus(_id, _visual);
  return IsActivated(_id);
}

bool Ui::CloseButton(WidgetId _id, const Rect& _area)
{
  const float target = TargetPixels();
  const Rect visual = {_area.right - target, _area.top, _area.right, _area.top + target};
  AddTarget(_id, visual);
  const bool pressed = IsPressed(_id);
  if (pressed)
  {
    m_draw->FillRect(visual, m_theme.pressed, Pixels(CORNER_MILLIMETERS));
  }
  // The cross is small, its target the full size: a fifth of the target each way from the middle.
  const float arm = target * 0.2f;
  const Point middle = visual.Center();
  const Color ink = pressed ? m_theme.text : m_theme.mutedText;
  const float width = pressed ? PRESSED_OUTLINE_PIXELS : std::max(OUTLINE_PIXELS, Pixels(0.3));
  m_draw->Line({middle.x - arm, middle.y - arm}, {middle.x + arm, middle.y + arm}, width, ink);
  m_draw->Line({middle.x - arm, middle.y + arm}, {middle.x + arm, middle.y - arm}, width, ink);
  DrawFocus(_id, visual);
  return IsActivated(_id);
}

bool Ui::Mark(WidgetId _id, Point _center, float _radiusPixels, Color _color)
{
  const Rect visual = {_center.x - _radiusPixels, _center.y - _radiusPixels, _center.x + _radiusPixels, _center.y + _radiusPixels};
  AddTarget(_id, visual);
  m_draw->FillCircle(_center, _radiusPixels, _color);
  if (IsPressed(_id))
  {
    m_draw->StrokeCircle(_center, _radiusPixels + MARK_PRESSED_RING_PIXELS * 2.0f, MARK_PRESSED_RING_PIXELS, m_theme.text);
  }
  DrawFocus(_id, visual);
  return IsActivated(_id);
}

std::optional<std::size_t> Ui::PagedList(WidgetId _id, const Rect& _area, std::span<const std::wstring> _rows, ListState& _state)
{
  m_lists.push_back({_id, _area});

  const float gap = SpacingPixels() * 0.5f;
  const float padding = Pixels(ROW_PADDING_MILLIMETERS);
  const float barHeight = TargetPixels();
  const Rect rowsArea = {_area.left, _area.top, _area.right, _area.bottom - barHeight - gap};
  const float textWidth = std::max(1.0f, rowsArea.Width() - 2.0f * padding);

  std::vector<float> heights;
  heights.reserve(_rows.size());
  for (const std::wstring& row : _rows)
  {
    const float textHeight = Measure(row, Body(), textWidth).height;
    heights.push_back(std::max(TargetPixels(), textHeight + 2.0f * padding));
  }
  const std::vector<std::size_t> pages = Paginate(heights, rowsArea.Height(), gap);
  const std::size_t pageCount = pages.size();
  if (_state.revealSelection && _state.selected.has_value() && *_state.selected < _rows.size())
  {
    const auto after = std::ranges::upper_bound(pages, *_state.selected);
    _state.page = static_cast<std::size_t>(after - pages.begin() - 1);
  }
  _state.revealSelection = false;

  // Turn the page asked for in the input of this frame, before the targets on it are drawn.
  const std::vector<Rect> bar = Columns({_area.left, _area.bottom - barHeight, _area.right, _area.bottom}, 3, gap);
  const WidgetId previous = ChildId(_id, 0xFFFF'FFFF'0000'0001ULL);
  const WidgetId next = ChildId(_id, 0xFFFF'FFFF'0000'0002ULL);
  int turn = PageTurnsFor(_id);
  if (IsActivated(previous))
  {
    --turn;
  }
  if (IsActivated(next))
  {
    ++turn;
  }
  const auto lastPage = static_cast<std::ptrdiff_t>(pageCount) - 1;
  _state.page = static_cast<std::size_t>(std::clamp(static_cast<std::ptrdiff_t>(_state.page) + turn, std::ptrdiff_t{0}, lastPage));

  std::optional<std::size_t> activatedRow;
  const std::size_t first = pages[_state.page];
  const std::size_t end = _state.page + 1 < pageCount ? pages[_state.page + 1] : _rows.size();
  float top = rowsArea.top;
  for (std::size_t row = first; row < end; ++row)
  {
    const Rect visual = {rowsArea.left, top, rowsArea.right, top + heights[row]};
    const WidgetId rowId = ChildId(_id, row);
    AddTarget(rowId, visual);
    if (IsActivated(rowId))
    {
      activatedRow = row;
      _state.selected = row;
    }
    const bool selected = _state.selected == row;
    Panel(visual, selected || IsPressed(rowId));
    PressFill(rowId, visual);
    if (selected)
    {
      // Selection is a bar at the leading edge as well as a lighter fill.
      m_draw->FillRect({visual.left, visual.top, visual.left + padding * 0.5f, visual.bottom}, m_theme.accent, padding * 0.25f);
    }
    const Rect text = {visual.left + padding, visual.top + padding, visual.right - padding, visual.bottom - padding};
    m_draw->Text(_rows[row], Body(), text, m_theme.text);
    DrawFocus(rowId, visual);
    top += heights[row] + gap;
  }

  if (_state.page > 0)
  {
    Button(previous, bar[0], L"Previous");
  }
  std::wstring label = L"Page " + std::to_wstring(_state.page + 1) + L" of " + std::to_wstring(pageCount);
  TextStyle centered = Body();
  centered.align = TextAlign::Center;
  DrawCentered(bar[1], label, centered, m_theme.mutedText);
  if (_state.page + 1 < pageCount)
  {
    Button(next, bar[2], L"Next");
  }
  return activatedRow;
}

// ── Options (UIDesignSystem.md 6.6) ──────────────────────────────────────────────────────────────────

Ui::OptionMetrics Ui::MeasureOption(const OptionDesc& _option, float _widthPixels) const
{
  OptionMetrics metrics;
  const float padding = SpacingPixels();
  TextStyle bold = Body();
  bold.weight = FontWeight::Bold;
  metrics.ringPixels = Pixels(OPTION_RING_MILLIMETERS);
  metrics.textLeftOffset = Pixels(OPTION_BAR_MILLIMETERS) + padding + metrics.ringPixels + padding;
  metrics.textWidth = std::max(1.0f, _widthPixels - metrics.textLeftOffset - padding);

  const Size label = Measure(_option.label, bold, metrics.textWidth);
  metrics.labelWidth = label.width;
  metrics.labelHeight = label.height;
  metrics.headHeight = label.height;
  if (!_option.badge.empty())
  {
    const Size badge = Measure(_option.badge, bold, metrics.textWidth);
    metrics.badgeWidth = (_option.badgeGlyph == Glyph::None ? 0.0f : GlyphPixels() + padding * 0.4f) + badge.width;
    metrics.badgeBeside = label.width + padding + metrics.badgeWidth <= metrics.textWidth;
    if (!metrics.badgeBeside)
    {
      metrics.headHeight += badge.height;
    }
  }
  metrics.detailHeight = Measure(_option.detail, Body(), metrics.textWidth).height;
  const float content = metrics.headHeight + (metrics.detailHeight > 0.0f ? padding * 0.25f + metrics.detailHeight : 0.0f);
  metrics.height = std::max(TargetPixels(), content + 2.0f * padding);
  return metrics;
}

float Ui::OptionHeight(const OptionDesc& _option, float _widthPixels) const
{
  return MeasureOption(_option, _widthPixels).height;
}

bool Ui::Option(WidgetId _id, const Rect& _visual, const OptionDesc& _option, bool _selected)
{
  AddTarget(_id, _visual);
  const OptionMetrics metrics = MeasureOption(_option, _visual.Width());
  const float padding = SpacingPixels();
  const float corner = Pixels(CORNER_MILLIMETERS);

  const Color fill = _selected ? m_theme.raised : (IsPressed(_id) ? m_theme.pressed : m_theme.panel);
  m_draw->FillGradient(_visual, fill, _selected ? 0.78f : 0.63f, corner);
  PressFill(_id, _visual);
  m_draw->StrokeRect(_visual, _selected ? m_theme.accent : m_theme.mutedText.WithAlpha(0.35f),
                     IsPressed(_id) ? PRESSED_OUTLINE_PIXELS : 1.0f, corner);
  if (_selected)
  {
    // Chosen is a bar at the leading edge and a filled ring, as well as a lighter fill.
    const float bar = Pixels(OPTION_BAR_MILLIMETERS);
    m_draw->FillRect({_visual.left, _visual.top, _visual.left + bar, _visual.bottom},
                     m_theme.accent.WithAlpha(Respond(Reveal(ChildId(_id, 81), OPTION_BAR_MILLISECONDS))), bar * 0.5f);
  }

  const float firstLine = Measure(L"Ag", Body(), metrics.textWidth).height;
  const Point ring = {_visual.left + Pixels(OPTION_BAR_MILLIMETERS) + padding + metrics.ringPixels * 0.5f,
                      _visual.top + padding + firstLine * 0.5f};
  m_draw->StrokeCircle(ring, metrics.ringPixels * 0.5f, 2.0f, _selected ? m_theme.accent : m_theme.mutedText);
  if (_selected)
  {
    m_draw->FillCircle(ring, metrics.ringPixels * 0.25f, m_theme.accent);
  }

  TextStyle bold = Body();
  bold.weight = FontWeight::Bold;
  const float left = _visual.left + metrics.textLeftOffset;
  float top = _visual.top + padding;
  m_draw->Text(_option.label, bold, {left, top, left + metrics.textWidth, top + metrics.labelHeight}, m_theme.text);
  if (!_option.badge.empty())
  {
    const Color badgeColor = _option.badgeInStanding ? m_theme.standing : m_theme.mutedText;
    const float badgeLeft = metrics.badgeBeside ? left + metrics.labelWidth + padding : left;
    const float badgeTop = metrics.badgeBeside ? top : top + metrics.labelHeight;
    Tag({badgeLeft, badgeTop, left + metrics.textWidth, badgeTop + firstLine}, _option.badgeGlyph, _option.badge, badgeColor);
  }
  top += metrics.headHeight + padding * 0.25f;
  if (!_option.detail.empty())
  {
    m_draw->Text(_option.detail, Body(), {left, top, left + metrics.textWidth, top + metrics.detailHeight}, m_theme.text);
  }
  DrawFocus(_id, _visual);
  return IsActivated(_id);
}

std::optional<std::size_t> Ui::OptionGroup(WidgetId _id, const Rect& _area, std::span<const OptionDesc> _options,
                                           std::optional<std::size_t>& _selected)
{
  // The choice of this frame is settled before any row is drawn, so only one is drawn selected.
  std::optional<std::size_t> chosen;
  for (std::size_t index = 0; index < _options.size(); ++index)
  {
    if (IsActivated(ChildId(_id, index)))
    {
      chosen = index;
    }
  }
  if (chosen.has_value())
  {
    _selected = chosen;
  }

  const float gap = SpacingPixels() * 0.5f;
  float top = _area.top;
  for (std::size_t index = 0; index < _options.size(); ++index)
  {
    const float height = OptionHeight(_options[index], _area.Width());
    Option(ChildId(_id, index), {_area.left, top, _area.right, top + height}, _options[index], _selected == index);
    top += height + gap;
  }
  return chosen;
}

float Ui::OptionGroupHeight(std::span<const OptionDesc> _options, float _widthPixels) const
{
  const float gap = SpacingPixels() * 0.5f;
  float height = 0.0f;
  for (std::size_t index = 0; index < _options.size(); ++index)
  {
    height += OptionHeight(_options[index], _widthPixels) + (index > 0 ? gap : 0.0f);
  }
  return height;
}

// ── The bottom tab bar, tags, chips and the footer (UIDesignSystem.md 6.2, 6.6; Archive/Interface.md 12.7) ───

float Ui::BottomTabsHeight() const noexcept
{
  return std::max(TargetPixels(), Pixels(BOTTOM_TAB_MILLIMETERS));
}

bool Ui::BottomTabs(WidgetId _id, const Rect& _area, std::span<const TabDesc> _tabs, std::size_t& _selected)
{
  const std::vector<Rect> cells = Columns(_area, _tabs.size(), 0.0f);
  bool changed = false;
  for (std::size_t index = 0; index < _tabs.size(); ++index)
  {
    const WidgetId tab = ChildId(_id, index);
    AddTarget(tab, cells[index]);
    if (IsActivated(tab) && _selected != index)
    {
      _selected = index;
      changed = true;
    }
  }
  m_draw->FillRect(_area, m_theme.panel);
  m_draw->FillRect({_area.left, _area.top, _area.right, _area.top + 1.0f}, m_theme.mutedText.WithAlpha(0.35f));
  const float glyph = Body().emPixels * 1.2f;
  for (std::size_t index = 0; index < _tabs.size(); ++index)
  {
    const WidgetId tab = ChildId(_id, index);
    const Rect& cell = cells[index];
    const bool chosen = index == _selected;
    if (IsPressed(tab))
    {
      m_draw->FillRect(cell, m_theme.pressed);
    }
    TextStyle style = Body();
    style.align = TextAlign::Center;
    style.weight = chosen ? FontWeight::Bold : FontWeight::Regular;
    const float wordHeight = Measure(_tabs[index].label, style, cell.Width()).height;
    const float gap = SpacingPixels() * 0.4f;
    const float top = cell.Center().y - (glyph + gap + wordHeight) * 0.5f;
    const Color color = chosen ? m_theme.text : m_theme.mutedText;
    const float middle = cell.Center().x;
    DrawGlyph(_tabs[index].icon, {middle - glyph * 0.5f, top, middle + glyph * 0.5f, top + glyph}, chosen ? m_theme.accent : color);
    m_draw->Text(_tabs[index].label, style, {cell.left, top + glyph + gap, cell.right, top + glyph + gap + wordHeight}, color);
    if (chosen)
    {
      // Along the top, the edge the bar meets the page at; with the bold word, not the colour alone.
      Underline(_id, {cell.left, cell.top, cell.right, cell.top + TAB_UNDERLINE_PIXELS});
    }
    DrawFocus(tab, cell);
  }
  return changed;
}

Size Ui::TagSize(std::wstring_view _word) const
{
  TextStyle bold = Body();
  bold.weight = FontWeight::Bold;
  const Size word = Measure(_word, bold, MeasureWidth());
  const float glyph = GlyphPixels();
  return {glyph + SpacingPixels() * 0.4f + word.width, std::max(glyph, word.height)};
}

void Ui::Tag(const Rect& _visual, Glyph _glyph, std::wstring_view _word, Color _color)
{
  TextStyle bold = Body();
  bold.weight = FontWeight::Bold;
  const float glyph = _glyph == Glyph::None ? 0.0f : GlyphPixels();
  const float middle = _visual.Center().y;
  DrawGlyph(_glyph, {_visual.left, middle - glyph * 0.5f, _visual.left + glyph, middle + glyph * 0.5f}, _color);
  const float left = _visual.left + (glyph > 0.0f ? glyph + SpacingPixels() * 0.4f : 0.0f);
  DrawCentered({left, _visual.top, std::max(left + 1.0f, _visual.right), _visual.bottom}, _word, bold, _color);
}

Size Ui::TimeChipSize(std::wstring_view _text) const
{
  const float em = Body().emPixels;
  const Size text = Measure(_text, Body(), MeasureWidth());
  return {em + GlyphPixels() + SpacingPixels() * 0.4f + text.width, text.height + em * 0.3f};
}

bool Ui::TimeChip(WidgetId _id, const Rect& _visual, std::wstring_view _text)
{
  AddTarget(_id, _visual);
  const bool pressed = IsPressed(_id);
  const float radius = Pixels(CORNER_MILLIMETERS);
  if (pressed)
  {
    m_draw->FillRect(_visual, m_theme.pressed, radius);
  }
  m_draw->StrokeRect(_visual, m_theme.mutedText.WithAlpha(pressed ? 1.0f : 0.6f), pressed ? 2.0f : 1.0f, radius);
  const float glyph = GlyphPixels();
  const float left = _visual.left + Body().emPixels * 0.5f;
  const float middle = _visual.Center().y;
  DrawGlyph(Glyph::Clock, {left, middle - glyph * 0.5f, left + glyph, middle + glyph * 0.5f}, m_theme.mutedText);
  const float textLeft = left + glyph + SpacingPixels() * 0.4f;
  DrawCentered({textLeft, _visual.top, std::max(textLeft + 1.0f, _visual.right), _visual.bottom}, _text, Body(), m_theme.mutedText);
  DrawFocus(_id, _visual);
  return IsActivated(_id);
}

FooterLayout Ui::PinnedFooter(const Rect& _area, std::size_t _rows)
{
  const float spacing = SpacingPixels();
  const auto rows = static_cast<float>(std::max<std::size_t>(1, _rows));
  const float height = rows * TargetPixels() + (rows - 1.0f) * spacing * 0.5f + 2.0f * spacing;
  const float top = std::max(_area.top, _area.bottom - height);
  const Rect footer = {_area.left, top, _area.right, _area.bottom};
  Panel(footer);
  m_draw->FillRect({footer.left, footer.top, footer.right, footer.top + 1.0f}, m_theme.mutedText.WithAlpha(0.35f));
  return {{_area.left, _area.top, _area.right, top}, footer.Inflated(-spacing)};
}

void Ui::DrawGlyph(Glyph _glyph, const Rect& _box, Color _color)
{
  const float size = std::min(_box.Width(), _box.Height());
  if (size <= 0.0f)
  {
    return;
  }
  const Point center = _box.Center();
  const float half = size * 0.5f;
  const float left = center.x - half;
  const float top = center.y - half;
  const float right = center.x + half;
  const float bottom = center.y + half;
  const float stroke = std::max(1.5f, size * 0.12f);
  switch (_glyph)
  {
  case Glyph::None:
    break;
  case Glyph::Diamond:
  {
    const std::array<Point, 4> points = {Point{center.x, top}, Point{right, center.y}, Point{center.x, bottom}, Point{left, center.y}};
    FillPolygon(points, _color);
    break;
  }
  case Glyph::DiamondOutline:
  {
    const std::array<Point, 4> points = {Point{center.x, top}, Point{right, center.y}, Point{center.x, bottom}, Point{left, center.y}};
    for (std::size_t corner = 0; corner < points.size(); ++corner)
    {
      m_draw->Line(points[corner], points[(corner + 1) % points.size()], stroke, _color);
    }
    break;
  }
  case Glyph::Shield:
  {
    const float shoulder = top + size * 0.55f;
    const std::array<Point, 5> points = {Point{left + size * 0.08f, top}, Point{right - size * 0.08f, top},
                                         Point{right - size * 0.08f, shoulder}, Point{center.x, bottom},
                                         Point{left + size * 0.08f, shoulder}};
    FillPolygon(points, _color);
    break;
  }
  case Glyph::Arrow:
  {
    const std::array<Point, 3> points = {Point{left + size * 0.12f, top}, Point{right, center.y}, Point{left + size * 0.12f, bottom}};
    FillPolygon(points, _color);
    break;
  }
  case Glyph::Triangle:
  {
    const std::array<Point, 3> points = {Point{center.x, top}, Point{right, bottom}, Point{left, bottom}};
    FillPolygon(points, _color);
    break;
  }
  case Glyph::Clock:
    m_draw->StrokeCircle(center, half, stroke, _color);
    m_draw->Line(center, {center.x, top + size * 0.25f}, stroke, _color);
    m_draw->Line(center, {center.x + size * 0.22f, center.y}, stroke, _color);
    break;
  case Glyph::Square:
    m_draw->FillRect({left + size * 0.1f, top + size * 0.1f, right - size * 0.1f, bottom - size * 0.1f}, _color);
    break;
  case Glyph::Disc:
    m_draw->FillCircle(center, half * 0.8f, _color);
    break;
  case Glyph::Ring:
    m_draw->StrokeCircle(center, half * 0.8f, stroke, _color);
    break;
  case Glyph::Briefing:
    m_draw->StrokeRect({left + size * 0.12f, top, right - size * 0.12f, bottom}, _color, stroke);
    for (const float y : {top + size * 0.28f, top + size * 0.5f, top + size * 0.72f})
    {
      m_draw->Line({left + size * 0.3f, y}, {right - size * 0.3f, y}, stroke * 0.7f, _color);
    }
    break;
  case Glyph::Regions:
    m_draw->StrokeCircle(center, half * 0.75f, stroke, _color);
    m_draw->StrokeRect({left, top, right, bottom}, _color, stroke * 0.65f);
    break;
  case Glyph::Envelope:
    m_draw->StrokeRect({left, top + size * 0.15f, right, bottom - size * 0.15f}, _color, stroke * 0.7f);
    m_draw->Line({left, top + size * 0.15f}, center, stroke * 0.7f, _color);
    m_draw->Line(center, {right, top + size * 0.15f}, stroke * 0.7f, _color);
    break;
  case Glyph::Ship:
    m_draw->Line({center.x, top}, {right, bottom}, stroke, _color);
    m_draw->Line({right, bottom}, {center.x, bottom - size * 0.25f}, stroke, _color);
    m_draw->Line({center.x, bottom - size * 0.25f}, {left, bottom}, stroke, _color);
    m_draw->Line({left, bottom}, {center.x, top}, stroke, _color);
    break;
  case Glyph::Vector:
    m_draw->Line({left, top}, {center.x, bottom}, stroke, _color);
    m_draw->Line({center.x, bottom}, {right, top}, stroke, _color);
    m_draw->Line({left + size * 0.2f, top}, {center.x, top + size * 0.63f}, stroke * 0.65f, _color.WithAlpha(0.45f));
    break;
  case Glyph::Lines:
    for (const float y : {top + size * 0.2f, center.y, bottom - size * 0.2f})
    {
      m_draw->Line({left + size * 0.1f, y}, {right - size * 0.1f, y}, stroke, _color);
    }
    break;
  case Glyph::Gear:
  {
    // A ring, open in the middle, with eight square teeth round it.
    m_draw->StrokeCircle(center, half * 0.6f, half * 0.4f, _color);
    for (int tooth = 0; tooth < 8; ++tooth)
    {
      const float angle = static_cast<float>(tooth) * std::numbers::pi_v<float> * 0.25f;
      const Point along = {std::cos(angle), std::sin(angle)};
      const Point across = {-along.y * half * 0.19f, along.x * half * 0.19f};
      const Point inner = {center.x + along.x * half * 0.62f, center.y + along.y * half * 0.62f};
      const Point outer = {center.x + along.x * half, center.y + along.y * half};
      const std::array<Point, 4> points = {Point{inner.x - across.x, inner.y - across.y}, Point{outer.x - across.x, outer.y - across.y},
                                           Point{outer.x + across.x, outer.y + across.y}, Point{inner.x + across.x, inner.y + across.y}};
      FillPolygon(points, _color);
    }
    break;
  }
  }
}

void Ui::Meter(const Rect& _area, float _share, Color _fill)
{
  // A meter reads as a figure, not as a control: a flat track and a flat fill, no outline and no glow.
  const float share = std::clamp(_share, 0.0f, 1.0f);
  const float radius = std::min(_area.Height() * 0.5f, Pixels(CORNER_MILLIMETERS));
  m_draw->FillRect(_area, m_theme.mutedText.WithAlpha(HAIRLINE_ALPHA), radius);
  if (share > 0.0f)
  {
    m_draw->FillRect({_area.left, _area.top, _area.left + std::max(_area.Height(), _area.Width() * share), _area.bottom}, _fill, radius);
  }
}

void Ui::FillPolygon(std::span<const Point> _points, Color _color)
{
  // A convex polygon as rows of one-pixel lines: the draw list has boxes and segments only, and a
  // shape a few millimetres tall is a few dozen of them.
  if (_points.size() < 3)
  {
    return;
  }
  float minY = _points[0].y;
  float maxY = _points[0].y;
  for (const Point& point : _points)
  {
    minY = std::min(minY, point.y);
    maxY = std::max(maxY, point.y);
  }
  const float firstRow = std::floor(minY) + 0.5f;
  const auto rows = static_cast<int>(std::ceil(maxY - firstRow));
  for (int row = 0; row < rows; ++row)
  {
    const float y = firstRow + static_cast<float>(row);
    float minX = 0.0f;
    float maxX = 0.0f;
    bool found = false;
    for (std::size_t index = 0; index < _points.size(); ++index)
    {
      const Point& a = _points[index];
      const Point& b = _points[(index + 1) % _points.size()];
      if ((a.y <= y && y < b.y) || (b.y <= y && y < a.y))
      {
        const float x = a.x + (y - a.y) * (b.x - a.x) / (b.y - a.y);
        minX = found ? std::min(minX, x) : x;
        maxX = found ? std::max(maxX, x) : x;
        found = true;
      }
    }
    if (found)
    {
      const float middle = (minX + maxX) * 0.5f;
      const float halfRun = std::max(0.0f, (maxX - minX) * 0.5f - 0.5f);
      m_draw->Line({middle - halfRun, y}, {middle + halfRun, y}, 1.0f, _color);
    }
  }
}

// ── The overlay layer (ADR-022) ──────────────────────────────────────────────────────────────────

void Ui::OpenPopover(WidgetId _id) noexcept
{
  m_popover = _id;
  m_popoverFresh = true;
  m_anotherFrame = true;
}

void Ui::ClosePopover() noexcept
{
  m_popover.reset();
  m_anotherFrame = true;
}

float Ui::PopoverPaddingPixels() const noexcept
{
  return Pixels(POPOVER_PADDING_MILLIMETERS);
}

void Ui::BeginOverlay() noexcept
{
  m_draw = &m_overlayDraw;
  m_layer = HitLayer::OverlayContent;
}

void Ui::EndOverlay() noexcept
{
  m_draw = m_pageDraw;
  m_layer = HitLayer::Page;
}

void Ui::AddCover(WidgetId _id, const Rect& _area)
{
  // A cover takes exactly the touches on it: it is not grown to a target's size.
  m_targets.push_back({_id, _area, _area, HitLayer::OverlayCover});
}

Rect Ui::PlaceBeside(const Rect& _anchor, Size _size, std::span<const Rect> _avoid) const noexcept
{
  const Rect room = Bounds().Inflated(-SpacingPixels());
  const float reach = Pixels(POINTER_MILLIMETERS) + 2.0f;
  const Point middle = _anchor.Center();
  const float across = ClampStart(middle.x - _size.width * 0.5f, _size.width, room.left, room.right);
  const float down = ClampStart(middle.y - _size.height * 0.5f, _size.height, room.top, room.bottom);
  const auto clear = [_avoid](const Rect& _place)
  {
    return std::ranges::none_of(
      _avoid, [&_place](const Rect& _other)
      { return _place.left < _other.right && _other.left < _place.right && _place.top < _other.bottom && _other.top < _place.bottom; });
  };

  const std::array<Rect, 4> sides = {
    Rect::At({across, _anchor.bottom + reach}, _size),             // below
    Rect::At({across, _anchor.top - reach - _size.height}, _size), // above
    Rect::At({_anchor.right + reach, down}, _size),                // right
    Rect::At({_anchor.left - reach - _size.width, down}, _size),   // left
  };
  for (const Rect& side : sides)
  {
    if (Inside(side, room) && clear(side))
    {
      return side;
    }
  }
  if (!_avoid.empty())
  {
    // No side is clear of what it must not cover: the nearest place on the screen, above or below
    // the anchor's middle, that is clear; failing that, the foot of the screen.
    const float spacing = std::max(1.0f, SpacingPixels());
    const int steps = static_cast<int>(room.Height() / spacing);
    for (int step = 0; step <= steps; ++step)
    {
      const float offset = static_cast<float>(step) * spacing;
      for (const float top : {down - offset, down + offset})
      {
        const Rect place = Rect::At({across, top}, _size);
        if (Inside(place, room) && clear(place))
        {
          return place;
        }
      }
    }
    return Rect::At({across, room.bottom - _size.height}, _size);
  }
  // No side has room: over the anchor, kept on the screen.
  return Rect::At({across, ClampStart(_anchor.bottom + reach, _size.height, room.top, room.bottom)}, _size);
}

void Ui::DrawPointer(const Rect& _panel, const Rect& _anchor, Color _color)
{
  const float reach = Pixels(POINTER_MILLIMETERS);
  const float corner = Pixels(CORNER_MILLIMETERS) + reach;
  const Point middle = _anchor.Center();
  const float x = std::clamp(middle.x, _panel.left + corner, std::max(_panel.left + corner, _panel.right - corner));
  const float y = std::clamp(middle.y, _panel.top + corner, std::max(_panel.top + corner, _panel.bottom - corner));
  if (_panel.top >= _anchor.bottom)
  {
    const std::array<Point, 3> points = {Point{x - reach, _panel.top + 1.0f}, Point{x, _panel.top - reach},
                                         Point{x + reach, _panel.top + 1.0f}};
    FillPolygon(points, _color);
  }
  else if (_panel.bottom <= _anchor.top)
  {
    const std::array<Point, 3> points = {Point{x - reach, _panel.bottom - 1.0f}, Point{x + reach, _panel.bottom - 1.0f},
                                         Point{x, _panel.bottom + reach}};
    FillPolygon(points, _color);
  }
  else if (_panel.left >= _anchor.right)
  {
    const std::array<Point, 3> points = {Point{_panel.left + 1.0f, y - reach}, Point{_panel.left + 1.0f, y + reach},
                                         Point{_panel.left - reach, y}};
    FillPolygon(points, _color);
  }
  else if (_panel.right <= _anchor.left)
  {
    const std::array<Point, 3> points = {Point{_panel.right - 1.0f, y - reach}, Point{_panel.right + reach, y},
                                         Point{_panel.right - 1.0f, y + reach}};
    FillPolygon(points, _color);
  }
}

bool Ui::Popover(WidgetId _id, const Rect& _anchor, Size _contentSize, const PopoverContent& _content, std::span<const Rect> _avoid)
{
  if (m_popover != _id)
  {
    return false;
  }
  m_popoverDrawn = true;
  const float padding = PopoverPaddingPixels();
  const Rect panel = PlaceBeside(_anchor, {_contentSize.width + 2.0f * padding, _contentSize.height + 2.0f * padding}, _avoid);
  const float corner = Pixels(CORNER_MILLIMETERS);

  BeginOverlay();
  // Everything outside the panel closes it; the panel itself only covers what is under it.
  AddCover(ChildId(_id, DISMISS_PART), Bounds());
  AddCover(ChildId(_id, PANEL_PART), panel);
  m_draw->FillRect({panel.left + 2.0f, panel.top + 4.0f, panel.right + 2.0f, panel.bottom + 6.0f},
                   m_theme.background.WithAlpha(SHADOW_ALPHA), corner);
  const float open = Respond(Reveal(ChildId(_id, 82), POPOVER_OPEN_MILLISECONDS));
  Backing(ChildId(_id, PANEL_PART), panel, m_theme.raised.WithAlpha(0.85f + 0.15f * open), corner, POPOVER_CLOSE_MILLISECONDS);
  const float accent = Pixels(POPOVER_EDGE_MILLIMETERS) * (1.0f - open);
  m_draw->FillRect({panel.left + accent, panel.top, panel.left + accent + 1.0f, panel.bottom}, m_theme.accent);
  m_draw->StrokeRect(panel, m_theme.mutedText.WithAlpha(0.6f), 1.0f, corner);
  DrawPointer(panel, _anchor, m_theme.raised);
  if (_content)
  {
    _content(*this, panel.Inflated(-padding));
  }
  EndOverlay();
  return true;
}

bool Ui::CoachMark(WidgetId _id, const Rect& _target, std::wstring_view _title, std::wstring_view _text, std::wstring_view _step,
                   std::wstring_view _primary)
{
  const float spacing = SpacingPixels();
  const float corner = Pixels(CORNER_MILLIMETERS);
  const Rect screen = Bounds();
  const Rect hole = _target.Inflated(spacing * 0.5f);

  BeginOverlay();
  const Color veil = m_theme.background.WithAlpha(VEIL_ALPHA);
  const std::array<Rect, 4> veils = {
    Rect{screen.left, screen.top, screen.right, hole.top},
    Rect{screen.left, hole.bottom, screen.right, screen.bottom},
    Rect{screen.left, hole.top, hole.left, hole.bottom},
    Rect{hole.right, hole.top, screen.right, hole.bottom},
  };
  for (std::size_t index = 0; index < veils.size(); ++index)
  {
    const Rect& part = veils[index];
    if (part.Width() > 0.0f && part.Height() > 0.0f)
    {
      m_draw->FillRect(part, veil);
      AddCover(ChildId(_id, VEIL_PART + index), part);
    }
  }
  m_draw->StrokeRect(hole, m_theme.motion, 2.0f, corner);

  // The card: the title, the text, the step, and the button, one under another.
  const float padding = PopoverPaddingPixels();
  const float width = std::min(Pixels(COACH_CARD_MILLIMETERS), screen.Width() - 2.0f * spacing);
  const float inner = std::max(1.0f, width - 2.0f * padding);
  TextStyle bold = Body();
  bold.weight = FontWeight::Bold;
  const float titleHeight = Measure(_title, bold, inner).height;
  const float textHeight = Measure(_text, Body(), inner).height;
  const float stepHeight = Measure(_step, Body(), inner).height;
  const float shortGap = spacing * 0.5f;
  float height = 2.0f * padding + titleHeight;
  height += textHeight > 0.0f ? shortGap + textHeight : 0.0f;
  height += stepHeight > 0.0f ? shortGap + stepHeight : 0.0f;
  height += _primary.empty() ? 0.0f : spacing + TargetPixels();
  const Rect card = PlaceBeside(hole, {width, height});
  AddCover(ChildId(_id, CARD_PART), card);
  const auto decoration = m_draw->Here();
  m_draw->FillRect({card.left + 2.0f, card.top + 4.0f, card.right + 2.0f, card.bottom + 6.0f}, m_theme.background.WithAlpha(SHADOW_ALPHA),
                   corner);
  m_draw->FillRect(card, m_theme.raised, corner);
  m_draw->StrokeRect(card, m_theme.motion, OUTLINE_PIXELS, corner);
  DrawPointer(card, hole, m_theme.raised);
  m_draw->FadeSince(decoration, Respond(Reveal(ChildId(_id, 83), COACH_MILLISECONDS)));

  const float left = card.left + padding;
  float top = card.top + padding;
  top += Label({left, top, left + inner, card.bottom}, _title, bold, m_theme.text);
  if (textHeight > 0.0f)
  {
    top += shortGap;
    top += Label({left, top, left + inner, card.bottom}, _text, Body(), m_theme.text);
  }
  if (stepHeight > 0.0f)
  {
    top += shortGap;
    top += Label({left, top, left + inner, card.bottom}, _step, Body(), m_theme.mutedText);
  }
  bool activated = false;
  if (!_primary.empty())
  {
    top += spacing;
    const float buttonWidth = std::min(inner, Measure(_primary, bold, inner).width + 2.0f * Body().emPixels);
    activated = Button(ChildId(_id, PRIMARY_PART), {card.right - padding - buttonWidth, top, card.right - padding, top + TargetPixels()},
                       _primary, Emphasis::Primary);
  }
  EndOverlay();
  return activated;
}

void Ui::Remember(WidgetId _id, const Rect& _rect)
{
  m_remembered.emplace_back(_id, _rect);
}

std::optional<Rect> Ui::Remembered(WidgetId _id) const noexcept
{
  for (const auto& [id, rect] : m_previousRemembered)
  {
    if (id == _id)
    {
      return rect;
    }
  }
  return std::nullopt;
}

float Ui::GlyphPixels() const noexcept
{
  return Body().emPixels * GLYPH_EMS;
}

float Ui::MeasureWidth() const noexcept
{
  return std::max(1.0f, m_frame.viewport.width);
}

void Ui::AddTarget(WidgetId _id, const Rect& _visual)
{
  m_targets.push_back({_id, _visual, TargetFor(_visual, TargetPixels()), m_layer});
}

void Ui::DrawFocus(WidgetId _id, const Rect& _visual, bool _feedback)
{
  if (_feedback)
  {
    PressFeedback(_id, _visual);
  }
  if (m_keyboardFocus && m_focused == _id)
  {
    m_draw->StrokeRect(_visual.Inflated(FOCUS_RING_PIXELS * 1.5f), m_theme.focus, FOCUS_RING_PIXELS, Pixels(CORNER_MILLIMETERS));
  }
}

void Ui::DrawCentered(const Rect& _visual, std::wstring_view _text, const TextStyle& _style, Color _color)
{
  TextStyle single = _style;
  single.singleLine = true;
  const Size size = Measure(_text, single, UNWRAPPED_WIDTH_PIXELS);
  const float top = _visual.Center().y - size.height * 0.5f;
  m_draw->Text(_text, single, {_visual.left, top, _visual.right, top + size.height}, _color);
}

} // namespace NeuronClient
