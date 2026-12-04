#include "pch.h"

#include "DrawList.h"
#include "Ui.h"

#include <array>
#include <cmath>
#include <cstddef>
#include <optional>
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

} // namespace

// MvpPlan S2.4: the interface kit's hit testing and its paged list.
TEST_CLASS(UiTests)
{
public:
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
    harness.Frame({Event(InputKind::Tap, {300, 140}), Event(InputKind::Tap, {750, 340})}, build);
    Assert::IsTrue(on);
    Assert::AreEqual(std::size_t{2}, tab);
  }

  // Thirty wrapped entries, a page at a time: swipe, wheel, keys and buttons all turn the page, and
  // every entry is drawn whole on exactly one page.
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

} // namespace NeuronClientTests
