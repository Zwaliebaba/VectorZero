#include "pch.h"

#include "DrawList.h"
#include "Ui.h"

#include <algorithm>
#include <array>
#include <cmath>
#include <cstddef>
#include <optional>
#include <span>
#include <string>
#include <string_view>
#include <vector>

using namespace Microsoft::VisualStudio::CppUnitTestFramework;
using NeuronClient::InputEvent;
using NeuronClient::InputKind;
using NeuronClient::Point;
using NeuronClient::Rect;

namespace NeuronClientTests
{

namespace
{

/// Stands in for DirectWrite: every character is half an em wide, lines wrap at the width, and a
/// line is 1.2 em tall.
[[nodiscard]] NeuronClient::Size FakeMeasure(std::wstring_view _text, const NeuronClient::TextStyle& _style, float _maxWidth)
{
  const float width = static_cast<float>(_text.size()) * _style.emPixels * 0.5f;
  const float lines = std::max(1.0f, std::ceil(width / std::max(1.0f, _maxWidth)));
  return {std::min(width, _maxWidth), lines * _style.emPixels * 1.2f};
}

/// Runs frames of a Ui at ten pixels to the millimetre on a 1600 × 1000 screen.
class Harness
{
public:
  Harness()
    : m_ui(FakeMeasure)
  {
  }

  template <typename Fn> void Frame(const std::vector<InputEvent>& _input, Fn&& _build)
  {
    m_draw.Clear();
    m_ui.Begin({{1'600, 1'000}, {10.0, true}, _input}, m_draw);
    _build(m_ui);
    m_ui.End();
  }

  [[nodiscard]] const NeuronClient::DrawList& Drawn() const noexcept
  {
    return m_draw;
  }

private:
  NeuronClient::Ui m_ui;
  NeuronClient::DrawList m_draw;
};

[[nodiscard]] InputEvent Event(InputKind _kind, Point _position)
{
  InputEvent event;
  event.kind = _kind;
  event.position = _position;
  return event;
}

[[nodiscard]] InputEvent KeyPress(NeuronClient::Key _key)
{
  InputEvent event;
  event.kind = InputKind::KeyDown;
  event.key = _key;
  return event;
}

[[nodiscard]] std::vector<InputEvent> Swipe(Point _from, Point _to)
{
  InputEvent start = Event(InputKind::PanStart, _from);
  InputEvent end = Event(InputKind::PanEnd, _to);
  end.total = {_to.x - _from.x, _to.y - _from.y};
  return {Event(InputKind::Press, _from), start, end};
}

[[nodiscard]] std::size_t EntriesDrawn(const NeuronClient::DrawList& _draw)
{
  std::size_t count = 0;
  for (const NeuronClient::TextItem& item : _draw.Texts())
  {
    if (item.text.starts_with(L"Entry"))
    {
      ++count;
    }
  }
  return count;
}

const NeuronClient::WidgetId BUTTON = NeuronClient::MakeId("button");
const NeuronClient::WidgetId LIST = NeuronClient::MakeId("list");

/// The shapes filled in exactly the accent: on an option group, the selected row's bar and the dot
/// in its ring, and nothing else.
[[nodiscard]] std::size_t AccentFills(const NeuronClient::DrawList& _draw, const NeuronClient::Theme& _theme)
{
  std::size_t count = 0;
  for (const NeuronClient::ShapeInstance& shape : _draw.Shapes())
  {
    const std::array<float, 4> accent = {_theme.accent.red, _theme.accent.green, _theme.accent.blue, 1.0f};
    if (shape.thickness == 0.0f && shape.color == accent)
    {
      ++count;
    }
  }
  return count;
}

} // namespace

// MvpPlan S2.4: the interface kit's hit testing and its paged list.
TEST_CLASS(UiTests)
{
public:
  TEST_METHOD(APlateHasAnEdgeAndABrighterTopAndAMarkedOneIsBrightAllRound)
  {
    // D459: a plate is one gradient, one thin edge and the top edge that catches the light, all inside its area.
    NeuronClient::Ui ui(FakeMeasure);
    NeuronClient::DrawList draw;
    const Rect area{100, 100, 400, 300};
    const auto drawn = [&](bool _marked)
    {
      draw.Clear();
      ui.Begin({{1600, 1000}, {10.0, true}, {}, 0}, draw);
      const std::size_t before = draw.Shapes().size();
      ui.Plate(area, _marked);
      const std::vector<NeuronClient::ShapeInstance> shapes(draw.Shapes().begin() + static_cast<std::ptrdiff_t>(before),
                                                            draw.Shapes().end());
      ui.End();
      return shapes;
    };
    const std::vector<NeuronClient::ShapeInstance> plain = drawn(false);
    Assert::AreEqual(std::size_t{3}, plain.size());
    Assert::IsTrue(plain[1].thickness > 0.0f && plain[2].thickness == 0.0f, L"The edge is a line and its top is a bar");
    Assert::IsTrue(plain[2].color[3] > plain[1].color[3], L"The top edge is the brighter");
    const std::vector<NeuronClient::ShapeInstance> marked = drawn(true);
    Assert::AreEqual(std::size_t{3}, marked.size());
    Assert::AreEqual(1.0f, marked[1].color[3], 0.001f);
    Assert::IsTrue(marked[1].thickness > plain[1].thickness);
  }

  TEST_METHOD(PressCannotTransferAndReleaseSleepsAtItsEndpoint)
  {
    NeuronClient::Ui ui(FakeMeasure);
    NeuronClient::DrawList draw;
    const Point at{100, 100};
    const auto frame = [&](std::int64_t _now, NeuronClient::WidgetId _id, const std::vector<InputEvent>& _events)
    {
      draw.Clear();
      ui.Begin({{1600, 1000}, {10.0, true}, _events, _now}, draw);
      const bool fired = ui.Button(_id, {50, 50, 200, 150}, L"Review");
      ui.End();
      return fired;
    };
    const auto other = NeuronClient::MakeId("replacement");
    Assert::IsFalse(frame(0, BUTTON, {}));
    Assert::IsFalse(frame(50, BUTTON, {Event(InputKind::Press, at)}));
    Assert::IsTrue(ui.Deadline().has_value());
    Assert::IsFalse(frame(60, other, {}));
    Assert::IsFalse(frame(70, other, {Event(InputKind::Tap, at)}));
    Assert::IsTrue(frame(80, other, {Event(InputKind::Tap, at)}));
    Assert::IsTrue(ui.Deadline().has_value());
    Assert::IsFalse(frame(170, other, {}));
    Assert::IsFalse(ui.Deadline().has_value());
  }

  TEST_METHOD(AClosingSheetKeepsTheSceneUnderneathItQuiet)
  {
    NeuronClient::Ui ui(FakeMeasure);
    NeuronClient::DrawList draw;
    const Rect area = {50, 50, 200, 150};
    const auto frame = [&](std::int64_t _time, bool _show, const std::vector<InputEvent>& _events)
    {
      draw.Clear();
      ui.Begin({{1600, 1000}, {10.0, true}, _events, _time}, draw);
      if (_show)
      {
        ui.Sheet(BUTTON, area, ui.Colors().panel);
      }
      const bool reached = !ui.WorldInput().empty();
      ui.End();
      return reached;
    };
    const auto tap = Event(InputKind::Tap, area.Center());
    Assert::IsFalse(frame(0, true, {}));
    Assert::IsFalse(frame(40, false, {tap}));
    Assert::IsFalse(frame(80, false, {tap}));
    Assert::IsFalse(frame(160, false, {}));
    Assert::IsFalse(ui.Deadline().has_value());
    Assert::IsTrue(frame(161, false, {tap}));
  }

  TEST_METHOD(ReversingTheFoldRetracesOnlyTheElapsedTime)
  {
    NeuronClient::Ui ui(FakeMeasure);
    NeuronClient::DrawList draw;
    const auto sample = [&](std::int64_t _time, bool _open, bool _reduced)
    {
      ui.Begin({{1600, 1000}, {10.0, true}, {}, _time, _reduced}, draw);
      const float value = ui.Openness(BUTTON, _open);
      ui.End();
      return value;
    };
    Assert::AreEqual(0.0f, sample(0, false, false));
    Assert::AreEqual(0.0f, sample(10, true, false));
    Assert::AreEqual(0.352f, sample(90, false, false), 1e-5f);
    Assert::AreEqual(0.0f, sample(170, false, false), 1e-5f);
    Assert::IsFalse(ui.Deadline().has_value());
    Assert::AreEqual(0.0f, sample(180, true, false));
    Assert::AreEqual(1.0f, sample(200, true, true));
    Assert::IsFalse(ui.Deadline().has_value());
    Assert::AreEqual(1.0f, sample(220, true, false));
  }

  TEST_METHOD(ATapActivatesWhatWasShownWhereItLanded)
  {
    Harness harness;
    const Rect visual = {100, 100, 300, 160};
    bool activated = false;
    const auto build = [&](NeuronClient::Ui& _ui) { activated = _ui.Button(BUTTON, visual, L"Go"); };

    harness.Frame({}, build);
    Assert::IsFalse(activated);
    harness.Frame({Event(InputKind::Tap, {200, 130})}, build);
    Assert::IsTrue(activated);
    harness.Frame({}, build);
    Assert::IsFalse(activated);
  }

  // A button drawn 3 mm square still takes a touch 4.4 mm from its centre, and not one at 4.6 mm.
  TEST_METHOD(ASmallButtonHasANineMillimeterTarget)
  {
    Harness harness;
    bool activated = false;
    const auto build = [&](NeuronClient::Ui& _ui) { activated = _ui.Button(BUTTON, {485, 485, 515, 515}, L"x"); };
    harness.Frame({}, build);
    harness.Frame({Event(InputKind::Tap, {500, 544})}, build);
    Assert::IsTrue(activated);
    harness.Frame({Event(InputKind::Tap, {500, 546})}, build);
    Assert::IsFalse(activated);
  }

  TEST_METHOD(ATapOnOneOfTwoCloseMarksGoesToTheNearer)
  {
    Harness harness;
    bool first = false;
    bool second = false;
    const auto build = [&](NeuronClient::Ui& _ui)
    {
      first = _ui.Mark(NeuronClient::MakeId("mark", 1), {500, 500}, 15.0f, _ui.Colors().accent);
      second = _ui.Mark(NeuronClient::MakeId("mark", 2), {550, 500}, 15.0f, _ui.Colors().accent);
    };
    harness.Frame({}, build);
    harness.Frame({Event(InputKind::Tap, {530, 500})}, build);
    Assert::IsFalse(first);
    Assert::IsTrue(second);
  }

  TEST_METHOD(KeysMoveTheFocusAndEnterActivatesIt)
  {
    Harness harness;
    std::array<bool, 3> activated = {};
    const auto build = [&](NeuronClient::Ui& _ui)
    {
      for (std::size_t index = 0; index < activated.size(); ++index)
      {
        const float top = 100.0f + static_cast<float>(index) * 120.0f;
        activated[index] = _ui.Button(NeuronClient::MakeId("key", index), {100, top, 400, top + 100}, L"Option");
      }
    };
    harness.Frame({}, build);
    harness.Frame({KeyPress(NeuronClient::Key::Down), KeyPress(NeuronClient::Key::Down), KeyPress(NeuronClient::Key::Enter)}, build);
    Assert::IsFalse(activated[0]);
    Assert::IsTrue(activated[1]);
    Assert::IsFalse(activated[2]);
  }

  TEST_METHOD(AToggleFlipsAndTabsChoose)
  {
    Harness harness;
    bool on = false;
    std::size_t tab = 0;
    const std::array<std::wstring_view, 3> labels = {L"One", L"Two", L"Three"};
    const auto build = [&](NeuronClient::Ui& _ui)
    {
      _ui.Toggle(NeuronClient::MakeId("toggle"), {100, 100, 500, 190}, L"Two panes", on);
      _ui.Tabs(NeuronClient::MakeId("tabs"), {0, 300, 900, 390}, labels, tab);
    };
    harness.Frame({}, build);
    const auto third = std::ranges::find(harness.Drawn().Texts(), std::wstring(L"Three"), &NeuronClient::TextItem::text);
    Assert::IsTrue(third != harness.Drawn().Texts().end());
    const Point thirdTab = third->bounds.Center();
    harness.Frame({Event(InputKind::Tap, {300, 140}), Event(InputKind::Tap, thirdTab)}, build);
    Assert::IsTrue(on);
    Assert::AreEqual(std::size_t{2}, tab);
  }

  // Thirty wrapped entries, a page at a time: swipe, wheel, keys and buttons all turn the page, and
  // every entry is drawn whole on exactly one page.
  TEST_METHOD(ASelectionFromTheMapRevealsItsTransitRowOnce)
  {
    Harness harness;
    std::vector<std::wstring> rows;
    rows.reserve(30);
    for (std::size_t index = 0; index < 30; ++index)
    {
      rows.push_back(L"Entry " + std::to_wstring(index));
    }
    NeuronClient::Ui::ListState state;
    const auto build = [&](NeuronClient::Ui& _ui) { _ui.PagedList(LIST, {100, 100, 700, 900}, rows, state); };
    harness.Frame({}, build);
    state.selected = 24;
    state.revealSelection = true;
    harness.Frame({}, build);
    Assert::IsTrue(state.page > 0);
    Assert::IsFalse(state.revealSelection);
    Assert::IsTrue(std::ranges::any_of(harness.Drawn().Texts(), [](const auto& _item) { return _item.text == L"Entry 24"; }));
    const std::size_t selectedPage = state.page;
    harness.Frame({KeyPress(NeuronClient::Key::PageUp)}, build);
    Assert::IsTrue(state.page < selectedPage, L"Manual browsing must still work after revealing the selection.");
  }

  TEST_METHOD(APagedListTurnsAndShowsEveryRowOnce)
  {
    Harness harness;
    std::vector<std::wstring> rows;
    for (int index = 1; index <= 30; ++index)
    {
      rows.push_back(L"Entry " + std::to_wstring(index) + std::wstring(static_cast<std::size_t>(index % 7) * 9, L'x'));
    }
    NeuronClient::Ui::ListState state;
    const Rect area = {100, 100, 700, 900};
    const auto build = [&](NeuronClient::Ui& _ui) { _ui.PagedList(LIST, area, rows, state); };

    harness.Frame({}, build);
    std::size_t shown = EntriesDrawn(harness.Drawn());
    Assert::IsTrue(shown > 0 && shown < rows.size());

    harness.Frame(Swipe({400, 600}, {400, 300}), build);
    Assert::AreEqual(std::size_t{1}, state.page);
    shown += EntriesDrawn(harness.Drawn());

    InputEvent wheel = Event(InputKind::Wheel, {400, 400});
    wheel.wheelNotches = -1.0f;
    harness.Frame({wheel}, build);
    Assert::AreEqual(std::size_t{2}, state.page);

    harness.Frame({KeyPress(NeuronClient::Key::PageUp)}, build);
    Assert::AreEqual(std::size_t{1}, state.page);
    harness.Frame({KeyPress(NeuronClient::Key::PageDown)}, build);
    Assert::AreEqual(std::size_t{2}, state.page);
    shown += EntriesDrawn(harness.Drawn());

    // The Next button sits in the right third of the bar beneath the rows; keep going to the end.
    for (int page = 0; page < 30 && EntriesDrawn(harness.Drawn()) > 0; ++page)
    {
      const std::size_t before = state.page;
      harness.Frame({Event(InputKind::Tap, {600, 870})}, build);
      if (state.page == before)
      {
        break;
      }
      shown += EntriesDrawn(harness.Drawn());
    }
    Assert::AreEqual(rows.size(), shown);

    // A swipe past the last page leaves it there.
    const std::size_t last = state.page;
    harness.Frame(Swipe({400, 600}, {400, 300}), build);
    Assert::AreEqual(last, state.page);
  }

  TEST_METHOD(ATapOnARowSelectsIt)
  {
    Harness harness;
    const std::vector<std::wstring> rows = {L"Entry one", L"Entry two", L"Entry three"};
    NeuronClient::Ui::ListState state;
    std::optional<std::size_t> activated;
    const auto build = [&](NeuronClient::Ui& _ui) { activated = _ui.PagedList(LIST, {100, 100, 700, 900}, rows, state); };
    harness.Frame({}, build);
    // Each row is at least 9 mm tall with 1 mm between: the second starts 100 px below the first.
    harness.Frame({Event(InputKind::Tap, {300, 240})}, build);
    Assert::IsTrue(activated == std::size_t{1});
    Assert::IsTrue(state.selected == std::size_t{1});
  }
};

// ADR-022: the kit's additions of the redesign (MvpPlan S4.12).
TEST_CLASS(UiKitTests)
{
public:
  // A line fitted to a width: whole where it fits, otherwise cut with "…" and never wider than the
  // width, without a dangling " ·", and empty where not even "…" fits. Ten pixels a character here.
  TEST_METHOD(FitLineCutsALineWithAnEllipsis)
  {
    const NeuronClient::Ui ui(FakeMeasure);
    NeuronClient::TextStyle style;
    style.emPixels = 20.0f;
    Assert::AreEqual(std::wstring(L"Contact 8"), ui.FitLine(L"Contact 8", style, 90.0f));
    Assert::AreEqual(std::wstring(L"Contact\u2026"), ui.FitLine(L"Contact 8 \u00B7 in sight", style, 90.0f));
    Assert::AreEqual(std::wstring(L"Contact 8\u2026"), ui.FitLine(L"Contact 8 \u00B7 in sight", style, 125.0f));
    Assert::AreEqual(std::wstring(L"\u2026"), ui.FitLine(L"Contact 8", style, 10.0f));
    Assert::AreEqual(std::wstring(), ui.FitLine(L"Contact 8", style, 5.0f));
    for (int widthPixels = 0; widthPixels < 220; widthPixels += 7)
    {
      const auto width = static_cast<float>(widthPixels);
      const std::wstring line = ui.FitLine(L"Contact 8 \u00B7 in sight \u00B7 strength 8 to 10", style, width);
      Assert::IsTrue(FakeMeasure(line, style, 1.0e7f).width <= width);
    }
  }

  // A popover is drawn on a second layer: what it covers takes no touch, a tap outside closes it and
  // does nothing else, and the buttons inside it work.
  TEST_METHOD(ATargetUnderAnOpenPopoverTakesNoTouch)
  {
    Harness harness;
    const NeuronClient::WidgetId open = NeuronClient::MakeId("open");
    const NeuronClient::WidgetId popover = NeuronClient::MakeId("popover");
    const Rect anchor = {100, 40, 200, 90};
    bool under = false;
    bool outside = false;
    bool inside = false;
    bool isOpen = false;
    const auto build = [&](NeuronClient::Ui& _ui)
    {
      inside = false;
      if (_ui.Button(open, anchor, L"?", NeuronClient::Emphasis::Quiet))
      {
        _ui.OpenPopover(popover);
      }
      under = _ui.Button(NeuronClient::MakeId("under"), {100, 200, 300, 260}, L"Under");
      outside = _ui.Button(NeuronClient::MakeId("far"), {900, 700, 1'100, 900}, L"Far");
      // Content of 600 × 300 with 2.4 mm of padding, below the anchor: the panel spans 20 to 668
      // across and 107 to 455 down, over the button "Under".
      isOpen = _ui.Popover(popover, anchor, {600, 300},
                           [&](NeuronClient::Ui& _inner, const Rect& _area) {
                             inside = _inner.Button(NeuronClient::MakeId("inside"),
                                                    {_area.left, _area.bottom - 90, _area.left + 200, _area.bottom}, L"Inside");
                           });
    };

    harness.Frame({}, build);
    Assert::IsFalse(isOpen);
    harness.Frame({Event(InputKind::Tap, {150, 65})}, build);
    Assert::IsTrue(isOpen);

    harness.Frame({Event(InputKind::Press, {200, 230}), Event(InputKind::Tap, {200, 230})}, build);
    Assert::IsFalse(under);
    Assert::IsTrue(isOpen);

    harness.Frame({Event(InputKind::Tap, {100, 400})}, build);
    Assert::IsTrue(inside);
    Assert::IsTrue(isOpen);

    harness.Frame({Event(InputKind::Tap, {1'000, 800})}, build);
    Assert::IsFalse(outside);
    Assert::IsFalse(isOpen);

    harness.Frame({Event(InputKind::Tap, {200, 230})}, build);
    Assert::IsTrue(under);
  }

  // A popover told to keep clear of the frame's Primary buttons takes another side (UIDesignSystem.md
  // 6.5: a hint never covers a primary button); told nothing, it goes below, over the button.
  TEST_METHOD(APopoverCanKeepClearOfThePrimaryButtons)
  {
    const NeuronClient::WidgetId popover = NeuronClient::MakeId("popover");
    const Rect anchor = {100, 40, 200, 90};
    const Rect send = {100, 200, 300, 260};
    const auto overlaps = [](const Rect& _a, const Rect& _b)
    { return _a.left < _b.right && _b.left < _a.right && _a.top < _b.bottom && _b.top < _a.bottom; };
    for (const bool avoid : {false, true})
    {
      Harness harness;
      Rect area{};
      const auto build = [&](NeuronClient::Ui& _ui)
      {
        _ui.OpenPopover(popover);
        static_cast<void>(_ui.Button(NeuronClient::MakeId("send"), send, L"Send", NeuronClient::Emphasis::Primary));
        Assert::AreEqual(std::size_t{1}, _ui.PrimaryRects().size());
        static_cast<void>(_ui.Popover(
          popover, anchor, {600, 300}, [&area](NeuronClient::Ui&, const Rect& _area) { area = _area; },
          avoid ? _ui.PrimaryRects() : std::span<const Rect>{}));
      };
      harness.Frame({}, build);
      Assert::AreEqual(!avoid, overlaps(area, send));
      Assert::IsTrue(area.Width() > 0.0f);
    }
  }

  // A popover kept clear of its own anchor, where the anchor leaves no side with room, goes to the
  // nearest clear place and never over it (UIDesignSystem.md 6.5).
  TEST_METHOD(APopoverKeptClearOfALargeAnchorIsNotOverIt)
  {
    const NeuronClient::WidgetId popover = NeuronClient::MakeId("popover");
    const Rect anchor = {0, 0, 1'600, 700}; // most of the 1,600 × 1,000 view
    const std::array<Rect, 1> avoid = {anchor};
    Harness harness;
    Rect area{};
    harness.Frame({},
                  [&](NeuronClient::Ui& _ui)
                  {
                    _ui.OpenPopover(popover);
                    static_cast<void>(
                      _ui.Popover(popover, anchor, {600, 200}, [&area](NeuronClient::Ui&, const Rect& _area) { area = _area; }, avoid));
                  });
    Assert::IsTrue(area.Width() > 0.0f);
    Assert::IsTrue(area.top >= anchor.bottom, L"the popover is over its anchor");
  }

  // One line, cut with "…" where it does not fit, and drawn whole where it does.
  TEST_METHOD(ALabelLineIsCutWithAnEllipsis)
  {
    Harness harness;
    std::wstring cut;
    std::wstring whole;
    harness.Frame({},
                  [&](NeuronClient::Ui& _ui)
                  {
                    cut = _ui.LabelLine({0, 0, 300, 90}, L"Mon 07:03 · on the way to Vesper Works, arriving Tue 07:00", _ui.Body(),
                                        _ui.Colors().text);
                    whole = _ui.LabelLine({0, 100, 1'500, 190}, L"Mon 07:03 · at Halla", _ui.Body(), _ui.Colors().text);
                  });
    Assert::IsTrue(cut.ends_with(L"…") && cut.starts_with(L"Mon 07:03"), cut.c_str());
    Assert::AreEqual(L"Mon 07:03 · at Halla", whole.c_str());
    for (const NeuronClient::TextItem& item : harness.Drawn().Texts())
    {
      Assert::IsTrue(FakeMeasure(item.text, item.style, 1.0e6f).width <= item.bounds.Width() + 0.5f, item.text.c_str());
    }
  }

  TEST_METHOD(EscapeClosesThePopoverAndGoesNoFurther)
  {
    Harness harness;
    const NeuronClient::WidgetId popover = NeuronClient::MakeId("popover");
    bool escape = false;
    bool isOpen = false;
    bool first = true;
    const auto build = [&](NeuronClient::Ui& _ui)
    {
      if (first)
      {
        _ui.OpenPopover(popover);
        first = false;
      }
      escape = _ui.EscapePressed();
      isOpen = _ui.Popover(popover, {100, 40, 200, 90}, {300, 100}, {});
    };
    harness.Frame({}, build);
    Assert::IsTrue(isOpen);
    harness.Frame({KeyPress(NeuronClient::Key::Escape)}, build);
    Assert::IsFalse(isOpen);
    Assert::IsFalse(escape);
    harness.Frame({KeyPress(NeuronClient::Key::Escape)}, build);
    Assert::IsTrue(escape);
  }

  // Under a coach mark only the hole and the card take touches.
  TEST_METHOD(ACoachMarkLetsThroughOnlyItsHole)
  {
    Harness harness;
    bool pointed = false;
    bool elsewhere = false;
    bool next = false;
    const auto build = [&](NeuronClient::Ui& _ui)
    {
      pointed = _ui.Button(NeuronClient::MakeId("pointed"), {100, 100, 300, 190}, L"Pointed at");
      elsewhere = _ui.Button(NeuronClient::MakeId("elsewhere"), {100, 600, 300, 690}, L"Elsewhere");
      next = _ui.CoachMark(NeuronClient::MakeId("coach"), {100, 100, 300, 190}, L"This is it.", L"Tap it.", L"Step 1 of 9", L"Next");
    };
    harness.Frame({}, build);
    harness.Frame({Event(InputKind::Tap, {200, 640})}, build);
    Assert::IsFalse(elsewhere);
    harness.Frame({Event(InputKind::Tap, {200, 140})}, build);
    Assert::IsTrue(pointed);

    // The card is below the hole; its button is the last target drawn, and the keys reach it.
    harness.Frame({KeyPress(NeuronClient::Key::Up), KeyPress(NeuronClient::Key::Enter)}, build);
    Assert::IsTrue(next);
  }

  TEST_METHOD(AnOptionGroupReturnsTheRowChosenAndDrawsOneSelected)
  {
    Harness harness;
    const std::array<NeuronClient::OptionDesc, 3> options = {
      NeuronClient::OptionDesc{L"Hold", L"The garrison stays and fights.", L"Standing order", NeuronClient::Glyph::Shield, true},
      NeuronClient::OptionDesc{L"Evacuate", L"Everyone leaves on the next ship.", {}, NeuronClient::Glyph::None, false},
      NeuronClient::OptionDesc{L"Send help", L"The guard goes out.", L"Default", NeuronClient::Glyph::None, false},
    };
    std::optional<std::size_t> selected = 0;
    std::optional<std::size_t> chosen;
    float firstHeight = 0.0f;
    float secondHeight = 0.0f;
    float gap = 0.0f;
    const auto build = [&](NeuronClient::Ui& _ui)
    {
      firstHeight = _ui.OptionHeight(options[0], 600.0f);
      secondHeight = _ui.OptionHeight(options[1], 600.0f);
      gap = _ui.SpacingPixels() * 0.5f;
      chosen = _ui.OptionGroup(NeuronClient::MakeId("answers"), {100, 100, 700, 900}, options, selected);
    };
    harness.Frame({}, build);
    Assert::IsFalse(chosen.has_value());
    Assert::AreEqual(std::size_t{2}, AccentFills(harness.Drawn(), NeuronClient::DEFAULT_THEME));

    harness.Frame({Event(InputKind::Tap, {400, 100.0f + firstHeight + gap + secondHeight * 0.5f})}, build);
    Assert::IsTrue(chosen == std::size_t{1});
    Assert::IsTrue(selected == std::size_t{1});
    // In the frame of the change too, one row is drawn selected, not the old and the new.
    Assert::AreEqual(std::size_t{2}, AccentFills(harness.Drawn(), NeuronClient::DEFAULT_THEME));

    harness.Frame({}, build);
    Assert::IsFalse(chosen.has_value());
    Assert::IsTrue(selected == std::size_t{1});

    selected.reset();
    harness.Frame({}, build);
    Assert::AreEqual(std::size_t{0}, AccentFills(harness.Drawn(), NeuronClient::DEFAULT_THEME));
  }

  TEST_METHOD(ThePrimaryButtonsOfAFrameAreCounted)
  {
    Harness harness;
    harness.Frame({},
                  [](NeuronClient::Ui& _ui)
                  {
                    _ui.Button(NeuronClient::MakeId("send"), {100, 100, 300, 190}, L"Send", NeuronClient::Emphasis::Primary);
                    _ui.Button(NeuronClient::MakeId("done"), {400, 100, 600, 190}, L"Done for now");
                    // The one that stands of several looks as a Primary does, asks for nothing, and is not counted.
                    _ui.Button(NeuronClient::MakeId("run"), {700, 100, 900, 190}, L"4 h", NeuronClient::Emphasis::Chosen);
                  });
    harness.Frame({}, [](NeuronClient::Ui& _ui) { Assert::AreEqual(std::size_t{1}, _ui.PrimaryCount()); });
  }

  TEST_METHOD(TheBottomTabsAndATimeChipTakeTaps)
  {
    Harness harness;
    const std::array<NeuronClient::TabDesc, 4> tabs = {
      NeuronClient::TabDesc{L"Briefing", NeuronClient::Glyph::Lines}, NeuronClient::TabDesc{L"Regions", NeuronClient::Glyph::Square},
      NeuronClient::TabDesc{L"Coming", NeuronClient::Glyph::Clock}, NeuronClient::TabDesc{L"Map", NeuronClient::Glyph::Ring}};
    std::size_t tab = 0;
    bool chip = false;
    const auto build = [&](NeuronClient::Ui& _ui)
    {
      _ui.BottomTabs(NeuronClient::MakeId("tabs"), {0, 860, 1'600, 1'000}, tabs, tab);
      chip = _ui.TimeChip(NeuronClient::MakeId("chip"), {100, 100, 300, 140}, L"2 min old");
    };
    harness.Frame({}, build);
    harness.Frame({Event(InputKind::Tap, {1'000, 930}), Event(InputKind::Tap, {200, 120})}, build);
    Assert::AreEqual(std::size_t{2}, tab);
    Assert::IsTrue(chip);
  }

  TEST_METHOD(APinnedFooterTakesItsHeightFromThePage)
  {
    Harness harness;
    harness.Frame({},
                  [](NeuronClient::Ui& _ui)
                  {
                    const NeuronClient::FooterLayout layout = _ui.PinnedFooter({0, 0, 600, 1'000});
                    // One 9 mm button with 2 mm round it: 130 px at ten pixels to the millimetre.
                    Assert::IsTrue(layout.page.bottom == 870.0f);
                    Assert::IsTrue(layout.footer == Rect{20, 890, 580, 980});
                  });
  }

  TEST_METHOD(WhatWasRememberedIsReadTheNextFrame)
  {
    Harness harness;
    const NeuronClient::WidgetId id = NeuronClient::MakeId("headline");
    std::optional<Rect> read;
    harness.Frame({},
                  [&](NeuronClient::Ui& _ui)
                  {
                    read = _ui.Remembered(id);
                    _ui.Remember(id, {1, 2, 3, 4});
                  });
    Assert::IsFalse(read.has_value());
    harness.Frame({}, [&](NeuronClient::Ui& _ui) { read = _ui.Remembered(id); });
    Assert::IsTrue(read == Rect{1, 2, 3, 4});
    harness.Frame({}, [&](NeuronClient::Ui& _ui) { read = _ui.Remembered(id); });
    Assert::IsFalse(read.has_value());
  }

  // ADR-047: a meter is a track and a fill from the left, its share clamped; no outline.
  TEST_METHOD(AMeterFillsItsShareFromTheLeft)
  {
    Harness harness;
    const Rect area = {100, 100, 300, 104};
    harness.Frame({}, [&](NeuronClient::Ui& _ui) { _ui.Meter(area, 0.25f, NeuronClient::DEFAULT_THEME.positive); });
    const std::vector<NeuronClient::ShapeInstance>& shapes = harness.Drawn().Shapes();
    Assert::AreEqual(std::size_t{2}, shapes.size());
    Assert::AreEqual(100.0, static_cast<double>(shapes[1].x0), 1e-3);
    Assert::AreEqual(150.0, static_cast<double>(shapes[1].x1), 1e-3);
    for (const NeuronClient::ShapeInstance& shape : shapes)
    {
      Assert::AreEqual(0.0, static_cast<double>(shape.thickness), 1e-6);
    }

    harness.Frame({}, [&](NeuronClient::Ui& _ui) { _ui.Meter(area, 3.0f, NeuronClient::DEFAULT_THEME.warning); });
    Assert::AreEqual(300.0, static_cast<double>(harness.Drawn().Shapes()[1].x1), 1e-3);
    harness.Frame({}, [&](NeuronClient::Ui& _ui) { _ui.Meter(area, -1.0f, NeuronClient::DEFAULT_THEME.warning); });
    Assert::AreEqual(std::size_t{1}, harness.Drawn().Shapes().size());
  }

  // ADR-047: a facility's frame is a filled convex polygon: rows of lines, none outside its bounds.
  TEST_METHOD(AFilledPolygonStaysInsideItsPoints)
  {
    Harness harness;
    const std::array<Point, 4> diamond = {Point{200, 100}, Point{220, 120}, Point{200, 140}, Point{180, 120}};
    harness.Frame({}, [&](NeuronClient::Ui& _ui) { _ui.FillPolygon(diamond, NeuronClient::DEFAULT_THEME.panel); });
    const std::vector<NeuronClient::ShapeInstance>& shapes = harness.Drawn().Shapes();
    Assert::IsTrue(shapes.size() >= 30);
    for (const NeuronClient::ShapeInstance& shape : shapes)
    {
      Assert::IsTrue(shape.y0 >= 100.0f && shape.y0 <= 140.0f);
      Assert::IsTrue(std::min(shape.x0, shape.x1) >= 179.0f && std::max(shape.x0, shape.x1) <= 221.0f);
    }
  }
};

// C-38 (D332): the kit's slider, the ground a page lays over what it hides, and what the interface's cues read (D329).
TEST_CLASS(SliderTests)
{
public:
  // The track runs 100 to 500 px across, between the knob's half widths: 5 mm a knob at 10 px a millimetre.
  static constexpr Rect TRACK = {75, 100, 525, 190};

  TEST_METHOD(ATapPutsTheKnobWhereItLands)
  {
    Harness harness;
    float share = 1.0f;
    bool changed = false;
    const auto build = [&](NeuronClient::Ui& _ui) { changed = _ui.Slider(SLIDER, TRACK, share, 0.05f); };
    harness.Frame({}, build);
    Assert::IsFalse(changed);
    harness.Frame({Event(InputKind::Press, {200, 140}), Event(InputKind::Tap, {200, 140})}, build);
    Assert::IsTrue(changed);
    Assert::AreEqual(0.25f, share, 1e-4f);
    harness.Frame({}, build);
    Assert::IsFalse(changed, L"Nothing more moves it");
  }

  TEST_METHOD(ADragMovesTheKnobAndPlaysNoActivation)
  {
    Harness harness;
    float share = 0.0f;
    std::size_t activations = 0;
    const auto build = [&](NeuronClient::Ui& _ui)
    {
      static_cast<void>(_ui.Slider(SLIDER, TRACK, share, 0.05f));
      activations += _ui.Activations();
    };
    harness.Frame({}, build);
    InputEvent pan = Event(InputKind::Pan, {400, 300});
    harness.Frame({Event(InputKind::Press, {100, 140}), Event(InputKind::PanStart, {100, 140}), pan}, build);
    Assert::AreEqual(0.75f, share, 1e-4f, L"It follows the pointer across, wherever it is held up or down");
    harness.Frame({Event(InputKind::Pan, {900, 140})}, build);
    Assert::AreEqual(1.0f, share, 1e-4f, L"Clamped at its end");
    harness.Frame({Event(InputKind::PanEnd, {900, 140})}, build);
    harness.Frame({Event(InputKind::Pan, {100, 140})}, build);
    Assert::AreEqual(1.0f, share, 1e-4f, L"Let go, it no longer follows");
    Assert::AreEqual(std::size_t{0}, activations, L"A drag is no activation");
  }

  TEST_METHOD(WithTheFocusLeftAndRightStepItAndUpAndDownMoveOn)
  {
    Harness harness;
    float share = 0.52f;
    bool buttonFocused = false;
    const auto build = [&](NeuronClient::Ui& _ui)
    {
      static_cast<void>(_ui.Slider(SLIDER, TRACK, share, 0.05f));
      static_cast<void>(_ui.Button(BUTTON, {75, 300, 525, 390}, L"Next"));
      buttonFocused = _ui.KeyboardFocus() == BUTTON;
    };
    harness.Frame({}, build);
    harness.Frame({KeyPress(NeuronClient::Key::Tab)}, build);
    harness.Frame({KeyPress(NeuronClient::Key::Right)}, build);
    Assert::AreEqual(0.55f, share, 1e-4f, L"From the nearest step, one step up");
    harness.Frame({KeyPress(NeuronClient::Key::Left), KeyPress(NeuronClient::Key::Left)}, build);
    Assert::AreEqual(0.45f, share, 1e-4f);
    Assert::IsFalse(buttonFocused, L"Left and Right stay with the slider");
    harness.Frame({KeyPress(NeuronClient::Key::Down)}, build);
    harness.Frame({}, build);
    Assert::IsTrue(buttonFocused, L"Down moves the focus on");
    harness.Frame({KeyPress(NeuronClient::Key::Right)}, build);
    Assert::AreEqual(0.45f, share, 1e-4f, L"Without the focus the keys leave it be");
  }

  TEST_METHOD(ABlockTakesATapAndActivatesNothing)
  {
    Harness harness;
    bool under = false;
    bool over = false;
    std::size_t activations = 0;
    const auto build = [&](NeuronClient::Ui& _ui)
    {
      under = _ui.Button(BUTTON, {100, 100, 700, 700}, L"Under");
      _ui.Block({200, 200, 800, 800});
      over = _ui.Button(OVER, {300, 300, 400, 390}, L"Over");
      activations = _ui.Activations();
    };
    harness.Frame({}, build);
    harness.Frame({Event(InputKind::Tap, {600, 600})}, build);
    Assert::IsFalse(under, L"What the page covers takes no touch through it");
    Assert::AreEqual(std::size_t{0}, activations);
    harness.Frame({Event(InputKind::Tap, {350, 345})}, build);
    Assert::IsTrue(over, L"What is drawn on the page takes its touch");
    Assert::AreEqual(std::size_t{1}, activations);
    harness.Frame({Event(InputKind::Tap, {150, 150})}, build);
    Assert::IsTrue(under, L"Outside the page, what is under is touched as ever");
  }

  TEST_METHOD(ASheetOpeningIsCountedOnceAndAPopoverNot)
  {
    Harness harness;
    bool sheet = true;
    bool popover = false;
    std::size_t opened = 0;
    const auto build = [&](NeuronClient::Ui& _ui)
    {
      opened = _ui.SheetsOpened();
      if (sheet)
      {
        _ui.Sheet(SHEET, {100, 100, 600, 900}, _ui.Colors().panel);
      }
      if (popover)
      {
        _ui.OpenPopover(POPOVER);
        static_cast<void>(_ui.Popover(POPOVER, {700, 100, 800, 160}, {200, 100}, [](NeuronClient::Ui&, const Rect&) {}));
      }
    };
    harness.Frame({}, build);
    harness.Frame({}, build);
    Assert::AreEqual(std::size_t{1}, opened, L"The frame before opened it");
    harness.Frame({}, build);
    Assert::AreEqual(std::size_t{0}, opened, L"Shown again, it is not opened again");
    sheet = false;
    harness.Frame({}, build);
    harness.Frame({}, build);
    Assert::AreEqual(std::size_t{0}, opened, L"Closing is no opening");
    popover = true;
    harness.Frame({}, build);
    harness.Frame({}, build);
    Assert::AreEqual(std::size_t{0}, opened, L"A popover is a press, not a panel");
  }

  TEST_METHOD(ATapOrAKeyIsHeardOnAControlOrNot)
  {
    Harness harness;
    bool heard = false;
    const auto build = [&](NeuronClient::Ui& _ui) { heard = _ui.TappedOrKeyed(); };
    harness.Frame({}, build);
    Assert::IsFalse(heard);
    harness.Frame({Event(InputKind::Tap, {600, 600})}, build);
    Assert::IsTrue(heard);
    harness.Frame({KeyPress(NeuronClient::Key::PageDown)}, build);
    Assert::IsTrue(heard);
    harness.Frame({Event(InputKind::PanStart, {600, 600}), Event(InputKind::Pan, {700, 600}), Event(InputKind::PanEnd, {700, 600})}, build);
    Assert::IsFalse(heard, L"A drag is neither");
  }

  TEST_METHOD(EscapeTakenIsSeenByNoOneAfter)
  {
    Harness harness;
    bool taken = false;
    bool seen = true;
    harness.Frame({KeyPress(NeuronClient::Key::Escape)},
                  [&](NeuronClient::Ui& _ui)
                  {
                    taken = _ui.TakeEscape();
                    seen = _ui.EscapePressed();
                  });
    Assert::IsTrue(taken);
    Assert::IsFalse(seen);
  }

private:
  static constexpr NeuronClient::WidgetId SLIDER = NeuronClient::MakeId("slider");
  static constexpr NeuronClient::WidgetId OVER = NeuronClient::MakeId("over");
  static constexpr NeuronClient::WidgetId SHEET = NeuronClient::MakeId("sheet");
  static constexpr NeuronClient::WidgetId POPOVER = NeuronClient::MakeId("popover");
};

} // namespace NeuronClientTests
