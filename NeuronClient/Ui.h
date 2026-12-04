#pragma once

#include "Color.h"
#include "DrawList.h"
#include "Geometry.h"
#include "Input.h"
#include "Layout.h"
#include "ScreenMetrics.h"
#include "TextStyle.h"

#include <algorithm>
#include <cstddef>
#include <cstdint>
#include <functional>
#include <optional>
#include <span>
#include <string>
#include <string_view>
#include <utility>
#include <vector>

namespace NeuronClient
{

/// How large a piece of text is once laid out in a style, wrapped at a width in pixels.
using TextMeasure = std::function<Size(std::wstring_view, const TextStyle&, float)>;

/// Names a widget from one frame to the next. Make one with MakeId.
using WidgetId = std::uint64_t;

/// An id from a name and, for widgets made in a loop, an index (FNV-1a).
[[nodiscard]] constexpr WidgetId MakeId(std::string_view _name, std::uint64_t _index = 0) noexcept
{
  constexpr std::uint64_t OFFSET_BASIS = 14695981039346656037ULL;
  constexpr std::uint64_t PRIME = 1099511628211ULL;
  std::uint64_t hash = OFFSET_BASIS;
  for (const char character : _name)
  {
    hash = (hash ^ static_cast<std::uint8_t>(character)) * PRIME;
  }
  for (int byte = 0; byte < 8; ++byte)
  {
    hash = (hash ^ ((_index >> (8 * byte)) & 0xFFu)) * PRIME;
  }
  return hash;
}

/// The id of the _index-th part of widget _parent: a tab, a list row, an option.
[[nodiscard]] constexpr WidgetId ChildId(WidgetId _parent, std::uint64_t _index) noexcept
{
  constexpr std::uint64_t PRIME = 1099511628211ULL;
  std::uint64_t hash = _parent;
  for (int byte = 0; byte < 8; ++byte)
  {
    hash = (hash ^ ((_index >> (8 * byte)) & 0xFFu)) * PRIME;
  }
  return hash ^ 0x9E3779B97F4A7C15ULL;
}

/// The kit's colours. Colour never carries a meaning alone (MvpPlan 3.10): a selected tab is also
/// bold and underlined, a pressed button also moves its outline.
struct Theme
{
  Color background;
  Color panel;
  Color raised;
  Color pressed;
  Color text;
  Color mutedText;
  Color accent;
  Color accentText;
  Color focus;
};

inline constexpr Theme DEFAULT_THEME = {
  {0.015f, 0.022f, 0.045f, 1.0f}, // background: deep space, a little blue
  {0.055f, 0.075f, 0.120f, 1.0f}, // panel
  {0.105f, 0.135f, 0.210f, 1.0f}, // raised: a button at rest
  {0.180f, 0.230f, 0.350f, 1.0f}, // pressed
  {0.880f, 0.910f, 0.960f, 1.0f}, // text
  {0.580f, 0.640f, 0.740f, 1.0f}, // muted text
  {0.300f, 0.620f, 0.950f, 1.0f}, // accent
  {0.020f, 0.040f, 0.080f, 1.0f}, // text on the accent
  {1.000f, 0.780f, 0.250f, 1.0f}, // the keyboard focus ring
};

/// The interface kit (MvpPlan 3.10): immediate mode, so a screen states every frame what it shows
/// and learns from the return values what was touched. It knows nothing of the game.
///
/// A touch is matched against the targets of the frame the player was looking at when they touched
/// it, which is the frame before the one being built. Every target is at least 9 mm square under
/// the finger, however small what is drawn on it, and where targets overlap the touch goes to the
/// nearest thing drawn (Layout.h). On the desktop the arrow keys and Tab move a focus through the
/// targets, Enter activates it, and Page Up and Page Down turn the page of a list.
class Ui
{
public:
  struct FrameDesc
  {
    Size viewport;
    ScreenMetrics metrics;
    std::span<const InputEvent> input;
  };

  struct ListState
  {
    std::size_t page = 0;
    std::optional<std::size_t> selected;
  };

  explicit Ui(TextMeasure _measure, Theme _theme = DEFAULT_THEME);

  void Begin(const FrameDesc& _frame, DrawList& _draw);
  void End();

  /// True when this frame changed something a widget shows (a button was activated, a page turned),
  /// so the frame just drawn may already be out of date and another should follow.
  [[nodiscard]] bool WantsAnotherFrame() const noexcept
  {
    return m_anotherFrame;
  }

  // ── Sizes ────────────────────────────────────────────────────────────────────────────────────
  [[nodiscard]] float Pixels(double _millimeters) const noexcept
  {
    return m_frame.metrics.Pixels(_millimeters);
  }
  [[nodiscard]] float TargetPixels() const noexcept
  {
    return Pixels(MINIMUM_TARGET_MILLIMETERS);
  }
  [[nodiscard]] float SpacingPixels() const noexcept;
  [[nodiscard]] TextStyle Body() const noexcept;
  [[nodiscard]] TextStyle Heading() const noexcept;
  [[nodiscard]] SizeClass Class() const noexcept;
  [[nodiscard]] Rect Bounds() const noexcept
  {
    return {0.0f, 0.0f, m_frame.viewport.width, m_frame.viewport.height};
  }
  [[nodiscard]] const ScreenMetrics& Metrics() const noexcept
  {
    return m_frame.metrics;
  }
  [[nodiscard]] const Theme& Colors() const noexcept
  {
    return m_theme;
  }
  [[nodiscard]] DrawList& Draw() noexcept
  {
    return *m_draw;
  }
  [[nodiscard]] Size Measure(std::wstring_view _text, const TextStyle& _style, float _maxWidthPixels) const;

  // ── Widgets ──────────────────────────────────────────────────────────────────────────────────
  void Panel(const Rect& _area);

  /// Text wrapped at the width of _area, from its top left. Returns the height it took.
  float Label(const Rect& _area, std::wstring_view _text, const TextStyle& _style, Color _color);

  /// True in the frame it is activated.
  bool Button(WidgetId _id, const Rect& _visual, std::wstring_view _label);

  /// Flips _on when activated, and returns true then.
  bool Toggle(WidgetId _id, const Rect& _visual, std::wstring_view _label, bool& _on);

  /// One of several options side by side; sets _selected and returns true when another is chosen.
  bool Choice(WidgetId _id, const Rect& _area, std::span<const std::wstring_view> _options, std::size_t& _selected);

  /// Tabs across the top of a page; like Choice, drawn as tabs.
  bool Tabs(WidgetId _id, const Rect& _area, std::span<const std::wstring_view> _labels, std::size_t& _selected);

  /// A small round mark with a full-size target, as the map will draw a ship.
  bool Mark(WidgetId _id, Point _center, float _radiusPixels, Color _color);

  /// Rows of wrapped text, a page at a time, whole rows only, with Previous and Next beneath. The
  /// page turns on a swipe, the wheel, Page Up and Page Down, or the buttons. Returns the row
  /// activated in this frame, which also becomes _state.selected.
  std::optional<std::size_t> PagedList(WidgetId _id, const Rect& _area, std::span<const std::wstring> _rows, ListState& _state);

  // ── What screens that read input themselves need ─────────────────────────────────────────────
  [[nodiscard]] std::span<const InputEvent> Input() const noexcept
  {
    return m_frame.input;
  }
  [[nodiscard]] bool LongPressed(WidgetId _id) const noexcept
  {
    return m_longPressed == _id;
  }
  [[nodiscard]] std::optional<std::uint8_t> NumberPressed() const noexcept
  {
    return m_number;
  }
  [[nodiscard]] bool EscapePressed() const noexcept
  {
    return m_escape;
  }

private:
  struct ListArea
  {
    WidgetId id = 0;
    Rect area;
  };

  void Resolve(const InputEvent& _event);
  void MoveFocus(int _step);
  void TurnPage(std::optional<WidgetId> _list, int _pages);
  [[nodiscard]] std::optional<WidgetId> ListAt(Point _point) const noexcept;
  [[nodiscard]] std::optional<WidgetId> ListWithFocus() const noexcept;
  [[nodiscard]] int PageTurnsFor(WidgetId _list) const noexcept;

  void AddTarget(WidgetId _id, const Rect& _visual);
  [[nodiscard]] bool IsActivated(WidgetId _id) const noexcept
  {
    return std::ranges::find(m_activated, _id) != m_activated.end();
  }
  [[nodiscard]] bool IsPressed(WidgetId _id) const noexcept
  {
    return m_pressed == _id;
  }
  void DrawFocus(WidgetId _id, const Rect& _visual);
  void DrawCentered(const Rect& _visual, std::wstring_view _text, const TextStyle& _style, Color _color);

  TextMeasure m_measure;
  Theme m_theme;
  FrameDesc m_frame;
  DrawList* m_draw = nullptr;

  std::vector<HitTarget> m_targets;
  std::vector<HitTarget> m_previousTargets;
  std::vector<ListArea> m_lists;
  std::vector<ListArea> m_previousLists;
  std::vector<std::pair<WidgetId, int>> m_pageTurns;

  std::vector<WidgetId> m_activated; // every tap of the frame lands, not only the last
  std::optional<WidgetId> m_pressed;
  std::optional<WidgetId> m_longPressed;
  std::optional<WidgetId> m_focused;
  std::optional<WidgetId> m_panList;
  std::optional<std::uint8_t> m_number;
  float m_wheelNotches = 0.0f;
  bool m_keyboardFocus = false;
  bool m_escape = false;
  bool m_anotherFrame = false;
};

} // namespace NeuronClient
