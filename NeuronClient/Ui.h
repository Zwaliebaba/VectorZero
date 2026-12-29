#pragma once

#include "Color.h"
#include "DesignTokens.h"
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

/// The kit's colours: the semantic tokens of the design system (Design/UIDesignSystem.md). Colour never
/// carries a meaning alone (MvpPlan 3.10): a selected tab is also bold and underlined, a pressed button
/// also moves its outline, and each of the meaning colours goes with a shape and a word wherever it is
/// used (UIDesignSystem.md 2).
struct Theme
{
  Color background; // deep space: the page, and the world behind it
  Color panel;      // slate: a surface laid over the world
  Color raised;
  Color pressed;
  Color text;      // off-white: primary information
  Color mutedText; // supporting information
  Color accent;    // steel blue: what can be touched
  Color accentText;
  Color focus;
  Color needs;     // amber: what asks for the player, what is selected or being built
  Color standing;  // steel: what is done in advance
  Color motion;    // blue-grey: what is under way
  Color warning;   // red: what is overdue, lost or threatened, and what destroys
  Color positive;  // green: what runs as it should
  Color champagne; // decorative strokes only
  Color home;      // home outpost on the map
  Color plate;     // a plate's colour at its top, over the world (D459)
  Color bar;       // the top bar's ground
};

inline constexpr Theme DEFAULT_THEME = {
  {0.047f, 0.078f, 0.118f, 1.0f}, // deep space #0C141E
  {0.094f, 0.161f, 0.220f, 1.0f}, // slate blue #182938
  {0.129f, 0.216f, 0.290f, 1.0f}, // raised #21374A
  {0.176f, 0.286f, 0.380f, 1.0f}, // pressed #2D4961
  {0.863f, 0.898f, 0.929f, 1.0f}, // off-white #DCE5ED
  {0.639f, 0.706f, 0.765f, 1.0f}, // supporting text #A3B4C3
  {0.557f, 0.706f, 0.800f, 1.0f}, // steel blue #8EB4CC
  {0.047f, 0.078f, 0.118f, 1.0f}, // dark text on steel blue
  {0.894f, 0.953f, 1.000f, 1.0f}, // distinct keyboard focus
  {0.835f, 0.698f, 0.451f, 1.0f}, // amber #D5B273
  {0.694f, 0.753f, 0.796f, 1.0f}, // neutral steel standing orders
  {0.600f, 0.722f, 0.812f, 1.0f}, // blue-grey communication #99B8CF
  {0.859f, 0.447f, 0.447f, 1.0f}, // muted red #DB7272
  {0.475f, 0.710f, 0.627f, 1.0f}, // muted green #79B5A0
  {0.906f, 0.835f, 0.690f, 1.0f}, // champagne #E7D5B0
  {0.475f, 0.839f, 0.894f, 1.0f}, // cyan #79D6E4
  {0.075f, 0.118f, 0.165f, 1.0f}, // plate #131E2A
  {0.024f, 0.039f, 0.059f, 1.0f}, // bar #060A0F
};

/// How much a button asks to be pressed (UIDesignSystem.md 6.6). At most one Primary is on screen.
enum class Emphasis : std::uint8_t
{
  Primary,   // filled with the accent: the one thing the screen is for
  Secondary, // outlined in the accent: a real action that is not the point
  Quiet,     // neither filled nor outlined until pressed: navigation and small tools
  Danger,    // outlined in the warning colour, with a triangle before the label
  Chosen     // filled as Primary: the one that stands of several, or a switch that is on, which asks for nothing
};

/// The small shapes the kit draws before a word, so that a colour is never alone.
enum class Glyph : std::uint8_t
{
  None,
  Diamond,  // ◆
  Shield,   // ⛨
  Arrow,    // ▶
  Triangle, // ▲
  Clock,    // 🕑
  Square,   // ■
  Disc,     // ●
  Ring,     // ○
  Lines,    // ☰
  Briefing,
  Regions,
  Envelope,
  Ship,
  Vector,
  DiamondOutline, // ◇
  Gear            // ⚙: settings
};

/// One row of an option group: a bold label, up to three lines of detail, and an optional badge.
struct OptionDesc
{
  std::wstring_view label;
  std::wstring_view detail;
  std::wstring_view badge;
  Glyph badgeGlyph = Glyph::None;
  bool badgeInStanding = false; // the badge in the standing colour, else muted
};

/// One tab of the bottom bar: a shape above a word.
struct TabDesc
{
  std::wstring_view label;
  Glyph icon = Glyph::None;
};

/// A screen's area split for a pinned footer: the page above, the footer below it.
struct FooterLayout
{
  Rect page;
  Rect footer;
};

/// How a toggle looks: a box with a tick, or a switch that slides.
enum class ToggleLook : std::uint8_t
{
  Box,
  Switch
};

class Ui;

/// What a popover draws inside the area it is given.
using PopoverContent = std::function<void(Ui&, const Rect&)>;

/// The interface kit (MvpPlan 3.10): immediate mode, so a screen states every frame what it shows
/// and learns from the return values what was touched. It knows nothing of the game.
///
/// A touch is matched against the targets of the frame the player was looking at when they touched
/// it, which is the frame before the one being built. Every target is at least 9 mm square under
/// the finger, however small what is drawn on it, and where targets overlap the touch goes to the
/// nearest thing drawn (Layout.h). On the desktop the arrow keys and Tab move a focus through the
/// targets, Enter activates it, and Page Up and Page Down turn the page of a list.
///
/// A popover or a coach mark is drawn on a second layer, after everything else in the frame, and
/// what it covers takes no touch (ADR-022).
class Ui
{
public:
  struct FrameDesc
  {
    Size viewport;
    ScreenMetrics metrics;
    std::span<const InputEvent> input;
    std::optional<std::int64_t> milliseconds = std::nullopt;
    bool reducedMotion = false;
    bool active = true;
  };

  struct ListState
  {
    std::size_t page = 0;
    std::optional<std::size_t> selected;
    bool revealSelection = false;
  };

  explicit Ui(TextMeasure _measure, Theme _theme = DEFAULT_THEME);

  void Begin(const FrameDesc& _frame, DrawList& _draw);
  void End();

  [[nodiscard]] bool ReducedMotion() const noexcept
  {
    return m_frame.reducedMotion;
  }
  [[nodiscard]] bool Animating() const noexcept
  {
    return m_frame.milliseconds.has_value() && !ReducedMotion() && m_frame.active && !m_resized;
  }
  [[nodiscard]] std::int64_t Now() const noexcept
  {
    return m_frame.milliseconds.value_or(0);
  }
  [[nodiscard]] std::optional<std::int64_t> Deadline() const noexcept
  {
    return m_deadline;
  }
  void WakeAfter(std::int64_t _milliseconds) noexcept;
  [[nodiscard]] float Progress(std::int64_t _start, std::int64_t _duration) noexcept;
  [[nodiscard]] float Reveal(WidgetId _id, std::int64_t _duration);
  [[nodiscard]] float Slide(WidgetId _id, float _destination, std::int64_t _duration);
  [[nodiscard]] float Openness(WidgetId _id, bool _open, bool _hold = false);
  [[nodiscard]] bool Held(WidgetId _id) const noexcept
  {
    return m_tracking && m_capture == _id;
  }
  /// For caller-painted controls, draw the press fill between their backing and their label.
  void PressFill(WidgetId _id, const Rect& _area, float _opacity = 1.0f);
  void Underline(WidgetId _id, Rect _line);
  void Selection(WidgetId _id, const Rect& _area);
  void Sheet(WidgetId _id, const Rect& _area, Color _color, float _corner = 0.0f);
  void ResetMotion() noexcept;
  /// Input for the scene behind controls. Dismissal and fading surfaces still own their area.
  [[nodiscard]] std::span<const InputEvent> WorldInput() const noexcept
  {
    return m_worldInput;
  }

  /// How many Primary buttons the last frame drew. More than one is a defect of the screen, and a
  /// debug build says so in the debugger's output.
  [[nodiscard]] std::size_t PrimaryCount() const noexcept
  {
    return m_previousPrimaries;
  }

  /// Where the last frame drew the target _id, for a test to touch what has no words: nothing when
  /// it drew none.
  [[nodiscard]] std::optional<Rect> TargetRect(WidgetId _id) const noexcept
  {
    const auto found = std::ranges::find(m_previousTargets, _id, &HitTarget::id);
    return found != m_previousTargets.end() ? std::optional<Rect>{found->visual} : std::nullopt;
  }
  /// Where the Primary buttons drawn on the page so far in this frame are, for a popover to keep
  /// clear of (UIDesignSystem.md 6.5: a hint never covers a primary button).
  [[nodiscard]] std::span<const Rect> PrimaryRects() const noexcept
  {
    return m_primaryRects;
  }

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
  /// _text on one line no wider than _widthPixels: whole if it fits, otherwise cut at a character and
  /// ended with "…", and empty if not even "…" fits. What it returns is never wrapped when drawn in a
  /// rectangle _widthPixels wide.
  [[nodiscard]] std::wstring FitLine(std::wstring_view _text, const TextStyle& _style, float _widthPixels) const;

  // ── Widgets ──────────────────────────────────────────────────────────────────────────────────
  void Panel(const Rect& _area, bool _selected = false);
  /// A plate over the world (D459): dark, lit from above, with a thin steel edge and a brighter top edge. _marked draws
  /// the whole edge bright: the plate a jump leads to, or the one whose view is open.
  void Plate(const Rect& _area, bool _marked = false, float _alpha = PLATE_ALPHA);

  /// A convex polygon filled in _color, as rows of one-pixel lines: the draw list has boxes and segments
  /// only. For a mark a few millimetres across, a few dozen lines.
  void FillPolygon(std::span<const Point> _points, Color _color);

  /// A meter: a thin track across _area and, over it from the left, _share of it filled in _fill (a store
  /// against its limit, a job against its length). _share is clamped to 0 to 1.
  void Meter(const Rect& _area, float _share, Color _fill);

  /// Text wrapped at the width of _area, from its top left. Returns the height it took.
  float Label(const Rect& _area, std::wstring_view _text, const TextStyle& _style, Color _color);

  /// Text on one line, centred down _area: what does not fit across it is cut and ends in "…".
  /// Returns the text drawn.
  std::wstring LabelLine(const Rect& _area, std::wstring_view _text, const TextStyle& _style, Color _color);

  /// True in the frame it is activated.
  bool Button(WidgetId _id, const Rect& _visual, std::wstring_view _label, Emphasis _emphasis = Emphasis::Secondary);

  /// A slider: a track across _visual with a knob at _share, from 0 at the left to 1 at the right. A touch or a click on it
  /// puts the knob there and a drag moves it; with the keyboard focus on it, Left and Right move it by _step, while Up,
  /// Down and Tab move the focus on. _share is clamped to 0 to 1. True in each frame it changes _share.
  bool Slider(WidgetId _id, const Rect& _visual, float& _share, float _step);

  /// Takes every touch on _area that no control drawn after it takes, and does nothing with it: the ground of a page laid
  /// over targets it hides. It is never focused and never activated.
  void Block(const Rect& _area);

  /// Flips _on when activated, and returns true then.
  bool Toggle(WidgetId _id, const Rect& _visual, std::wstring_view _label, bool& _on, ToggleLook _look = ToggleLook::Box);

  /// One option of a group (UIDesignSystem.md 6.6): a radio ring, the bold label with its badge, and the
  /// wrapped detail. Selected, the ring is filled, a 1 mm bar marks the leading edge and the fill is
  /// lighter. True in the frame it is activated.
  bool Option(WidgetId _id, const Rect& _visual, const OptionDesc& _option, bool _selected);

  /// The height an option takes at a width. The detail is written to three lines at most (UIDesignSystem.md
  /// 6.6); the row grows to hold whatever it is given rather than cut it.
  [[nodiscard]] float OptionHeight(const OptionDesc& _option, float _widthPixels) const;

  /// The options one under another from the top of _area. Returns the one activated in this frame,
  /// which also becomes _selected; exactly one is drawn selected when _selected has a value.
  std::optional<std::size_t> OptionGroup(WidgetId _id, const Rect& _area, std::span<const OptionDesc> _options,
                                         std::optional<std::size_t>& _selected);

  /// The height OptionGroup takes for _options at a width.
  [[nodiscard]] float OptionGroupHeight(std::span<const OptionDesc> _options, float _widthPixels) const;

  /// One of several options side by side; sets _selected and returns true when another is chosen.
  bool Choice(WidgetId _id, const Rect& _area, std::span<const std::wstring_view> _options, std::size_t& _selected);

  /// Tabs across the top of a page; like Choice, drawn as tabs.
  bool Tabs(WidgetId _id, const Rect& _area, std::span<const std::wstring_view> _labels, std::size_t& _selected,
            std::span<const Glyph> _icons = {});

  /// The bottom tab bar of a phone (Archive/Interface.md 3.1): each tab a shape above its word. The chosen
  /// tab's word is bold and a bar runs along its top.
  bool BottomTabs(WidgetId _id, const Rect& _area, std::span<const TabDesc> _tabs, std::size_t& _selected);

  /// The height of the bottom tab bar.
  [[nodiscard]] float BottomTabsHeight() const noexcept;

  /// A target over something the screen drew itself, such as a card or a build site: the kit draws
  /// only the pressed outline and the keyboard focus, over it, so call it after what it covers. True
  /// in the frame it is activated.
  bool Area(WidgetId _id, const Rect& _visual);

  /// The close control of a sheet or dialog: a small cross in the top right corner of _area, on a
  /// full-size target (MvpPlan 3.9). Every sheet has one, and its footer holds only actions (D234).
  /// True in the frame it is activated.
  bool CloseButton(WidgetId _id, const Rect& _area);

  /// A small round mark with a full-size target, as the map will draw a ship.
  bool Mark(WidgetId _id, Point _center, float _radiusPixels, Color _color);

  /// A tag: a shape and a bold word in one colour, from the left of _visual, centred on its height.
  void Tag(const Rect& _visual, Glyph _glyph, std::wstring_view _word, Color _color);
  [[nodiscard]] Size TagSize(std::wstring_view _word) const;

  /// A time chip: a rounded label led by a clock, which can be tapped. True in the frame it is.
  bool TimeChip(WidgetId _id, const Rect& _visual, std::wstring_view _text);
  [[nodiscard]] Size TimeChipSize(std::wstring_view _text) const;

  /// One of the kit's shapes, filling _box.
  void DrawGlyph(Glyph _glyph, const Rect& _box, Color _color);

  /// Splits _area for a footer pinned to its bottom, tall enough for _rows buttons, and draws the
  /// footer's ground. What scrolls or pages is laid out in the page above it, never behind it.
  FooterLayout PinnedFooter(const Rect& _area, std::size_t _rows = 1);

  // ── The overlay layer (ADR-022) ──────────────────────────────────────────────────────────────
  /// Opens popover _id, closing any other: one is open at a time.
  void OpenPopover(WidgetId _id) noexcept;
  void ClosePopover() noexcept;
  [[nodiscard]] bool PopoverOpen(WidgetId _id) const noexcept
  {
    return m_popover == _id;
  }
  [[nodiscard]] bool AnyPopoverOpen() const noexcept
  {
    return m_popover.has_value();
  }

  /// While popover _id is open, draws it beside _anchor on the side with room, with a pointer at
  /// the anchor, and _content inside an area of _contentSize. A tap outside it or Escape closes it;
  /// so does a frame in which it is not drawn. Returns whether it is open. A side that would cover
  /// one of _avoid is passed over while another has room.
  bool Popover(WidgetId _id, const Rect& _anchor, Size _contentSize, const PopoverContent& _content, std::span<const Rect> _avoid = {});

  /// The padding round a popover's content, for sizing it.
  [[nodiscard]] float PopoverPaddingPixels() const noexcept;

  /// Dims the screen at 70% except a hole round _target, and puts a card beside the hole with
  /// _title in bold, _text, _step in muted text and a Primary button labelled _primary, which is
  /// left out when empty. Only the hole and the card take touches. True when the button is activated.
  bool CoachMark(WidgetId _id, const Rect& _target, std::wstring_view _title, std::wstring_view _text, std::wstring_view _step,
                 std::wstring_view _primary);

  /// Notes where something was drawn this frame, for whoever must point at it the next (a coach
  /// mark drawn before the thing it explains).
  void Remember(WidgetId _id, const Rect& _rect);
  [[nodiscard]] std::optional<Rect> Remembered(WidgetId _id) const noexcept;

  /// Rows of wrapped text, a page at a time, whole rows only, with Previous and Next beneath. The
  /// page turns on a swipe, the wheel, Page Up and Page Down, or the buttons. Returns the row
  /// activated in this frame, which also becomes _state.selected.
  std::optional<std::size_t> PagedList(WidgetId _id, const Rect& _area, std::span<const std::wstring> _rows, ListState& _state);

  // ── What screens that read input themselves need ─────────────────────────────────────────────
  /// The control the keyboard focus is on, while the keyboard holds it; nothing once a tap, Escape
  /// or a click on a view that claims the arrows gave it back.
  [[nodiscard]] std::optional<WidgetId> KeyboardFocus() const noexcept
  {
    return m_keyboardFocus ? m_focused : std::nullopt;
  }
  /// A view that pans with the arrow keys claims them on each frame it is drawn (D202): on the next
  /// frame, while no control holds the keyboard focus, the arrows are left to it and move no focus;
  /// Escape, and a tap on nothing, give the focus back to it. Tab moves the focus into the controls
  /// as ever, and the arrows then move it.
  void ClaimArrows() noexcept
  {
    m_arrowsClaimed = true;
  }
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
  /// Escape for the one surface that answers it, which no later reader of EscapePressed sees in this frame: a page open
  /// over a screen whose own sheets also close on Escape. True when it was pressed.
  bool TakeEscape() noexcept
  {
    return std::exchange(m_escape, false);
  }

  // ── What the interface's cues read (D329) ────────────────────────────────────────────────────
  /// How many targets were activated in this frame, by a tap, a click or Enter: a drag, a pan or a pinch is none.
  [[nodiscard]] std::size_t Activations() const noexcept
  {
    return m_activated.size();
  }
  /// Whether a tap, a click or a key pressed down reached this frame, on a control or not.
  [[nodiscard]] bool TappedOrKeyed() const noexcept
  {
    return std::ranges::any_of(m_frame.input,
                               [](const InputEvent& _event) { return _event.kind == InputKind::Tap || _event.kind == InputKind::KeyDown; });
  }
  /// How many sheets opened in the last frame drawn.
  [[nodiscard]] std::size_t SheetsOpened() const noexcept
  {
    return m_previousSheetsOpened;
  }

private:
  struct ListArea
  {
    WidgetId id = 0;
    Rect area;
  };

  void Resolve(const InputEvent& _event);
  [[nodiscard]] std::optional<WidgetId> TargetAt(Point _point) const noexcept;
  [[nodiscard]] bool Covered(Point _point) const noexcept;
  [[nodiscard]] bool Focusable(const HitTarget& _target) const noexcept;
  [[nodiscard]] Rect PlaceBeside(const Rect& _anchor, Size _size, std::span<const Rect> _avoid = {}) const noexcept;
  [[nodiscard]] float GlyphPixels() const noexcept;
  [[nodiscard]] float MeasureWidth() const noexcept;

  struct OptionMetrics
  {
    float ringPixels = 0.0f;
    float textLeftOffset = 0.0f; // from the row's left edge
    float textWidth = 0.0f;
    float labelWidth = 0.0f;
    float labelHeight = 0.0f;
    float badgeWidth = 0.0f;
    bool badgeBeside = true; // on the label's line, else on a line of its own under it
    float headHeight = 0.0f; // the label and its badge
    float detailHeight = 0.0f;
    float height = 0.0f;
  };
  [[nodiscard]] OptionMetrics MeasureOption(const OptionDesc& _option, float _widthPixels) const;
  void DrawPointer(const Rect& _panel, const Rect& _anchor, Color _color);
  void AddCover(WidgetId _id, const Rect& _area);
  void BeginOverlay() noexcept;
  void EndOverlay() noexcept;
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
    return !Animating() && m_pressed == _id;
  }
  void DrawFocus(WidgetId _id, const Rect& _visual, bool _feedback = true);
  void DrawCentered(const Rect& _visual, std::wstring_view _text, const TextStyle& _style, Color _color);

  struct Motion
  {
    WidgetId id;
    std::int64_t start;
    float from;
    float target;
    bool seen = true;
  };
  struct Surface
  {
    WidgetId id;
    Rect area;
    Color color;
    float corner;
    std::int64_t closeDuration;
    std::optional<std::int64_t> closing;
    bool visible;
    bool sheet = false; // a sheet, whose opening the cues hear; not a popover's panel
  };
  std::vector<Motion> m_motion;
  std::vector<Surface> m_surfaces;
  std::optional<std::int64_t> m_deadline;
  bool m_resized = false;
  std::vector<InputEvent> m_worldInput;
  std::optional<WidgetId> m_capture;
  std::int64_t m_previousTime = 0;
  bool m_tracking = false;
  std::optional<WidgetId> m_release;
  std::int64_t m_pressedAt = 0;
  std::int64_t m_releasedAt = 0;
  std::int64_t m_releaseDuration = 0;
  float m_releaseStrength = 0.0f;
  void Release(std::optional<WidgetId> _id, bool _valid) noexcept;
  void PressFeedback(WidgetId _id, const Rect& _visual, float _opacity = 0.0f);
  void PlateEdge(const Rect& _area, bool _marked);
  void Backing(WidgetId _id, const Rect& _area, Color _color, float _corner, std::int64_t _close, bool _sheet = false);

  TextMeasure m_measure;
  Theme m_theme;
  FrameDesc m_frame{};
  DrawList* m_draw = nullptr;
  DrawList* m_pageDraw = nullptr;
  DrawList m_overlayDraw;
  HitLayer m_layer = HitLayer::Page;

  std::optional<WidgetId> m_popover; // the one popover open
  bool m_popoverDrawn = false;
  bool m_popoverFresh = false; // opened in this frame, perhaps after the call that draws it
  std::vector<std::pair<WidgetId, Rect>> m_remembered;
  std::vector<std::pair<WidgetId, Rect>> m_previousRemembered;
  std::size_t m_primaries = 0;
  std::size_t m_previousPrimaries = 0;
  std::vector<Rect> m_primaryRects; // this frame's, on the page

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
  bool m_arrowsClaimed = false; // claimed in this frame, for the next
  bool m_arrowsHeld = false;    // claimed in the frame before: this frame's arrows are the view's
  bool m_escape = false;
  bool m_anotherFrame = false;
  std::optional<WidgetId> m_sliderDrag; // the slider a pointer went down on, while it is held
  std::vector<WidgetId> m_sliders;      // this frame's sliders, which keep Left and Right
  std::vector<WidgetId> m_previousSliders;
  std::vector<std::pair<WidgetId, int>> m_sliderSteps; // Left and Right kept by the slider with the focus, in this frame
  std::vector<WidgetId> m_blocks;
  std::vector<WidgetId> m_previousBlocks;
  std::size_t m_sheetsOpened = 0;
  std::size_t m_previousSheetsOpened = 0;
};

} // namespace NeuronClient
