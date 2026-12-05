#include "pch.h"

#include "DelayBar.h"
#include "DelayBarLayout.h"
#include "Ledger.h"
#include "Order.h"
#include "SimTime.h"

#include <algorithm>
#include <cstddef>
#include <cstdint>
#include <optional>
#include <string>
#include <string_view>
#include <utility>
#include <vector>

using namespace Microsoft::VisualStudio::CppUnitTestFramework;
using CommonLogic::DelayMarkKind;
using CommonLogic::SimDuration;
using CommonLogic::SimTime;
using NeuronClient::Rect;

namespace GameAppTests
{

namespace
{

/// Monday at _hours:_minutes, in the run that starts on Monday at 07:00; _days later for another day.
[[nodiscard]] SimTime At(std::int64_t _days, std::int64_t _hours, std::int64_t _minutes)
{
  return SimTime::Start() + SimDuration::Days(_days) + SimDuration::Hours(_hours - 7) + SimDuration::Minutes(_minutes);
}

[[nodiscard]] CommonLogic::LedgerRow Row(CommonLogic::LedgerEvent _event, SimTime _there, SimTime _here, bool _earliest)
{
  CommonLogic::LedgerRow row;
  row.event = _event;
  row.there = _there;
  row.here = _here;
  row.earliest = _earliest;
  return row;
}

/// The bar of a ledger with _figures, read by the model as the Briefing reads it.
struct BarFigures
{
  SimTime now;
  SimTime lands;
  SimTime resultKnown;
  SimTime actsThere;
  SimTime actsHere;
  SimTime arrivesThere;
  SimTime arrivesHere;
  SimTime fallsThere;
  SimTime fallsHere;
  SimTime by;
  bool changeBy = false;
};

[[nodiscard]] CommonLogic::DelayBar BarOf(const BarFigures& _figures)
{
  CommonLogic::Ledger ledger;
  ledger.order.lands = _figures.lands;
  ledger.order.resultKnown = _figures.resultKnown;
  ledger.rows = {Row(CommonLogic::LedgerEvent::Answered, _figures.actsThere, _figures.actsHere, false),
                 Row(CommonLogic::LedgerEvent::Arrived, _figures.arrivesThere, _figures.arrivesHere, true),
                 Row(CommonLogic::LedgerEvent::Falls, _figures.fallsThere, _figures.fallsHere, true)};
  return CommonLogic::DelayBarModel(ledger, _figures.now, _figures.by, _figures.changeBy);
}

/// The Vesper Works row of the owner's moment (Interface.md 5.5 and 15): now Mon 07:03; an order
/// arrives 07:05 and its result is heard 07:07; standing orders act at 09:50, heard 09:51; they
/// could arrive from 11:50, heard 11:51; change by 09:48; it can fall from Thu 11:50.
[[nodiscard]] CommonLogic::DelayBar OwnersMoment()
{
  return BarOf({At(0, 7, 3), At(0, 7, 5), At(0, 7, 7), At(0, 9, 50), At(0, 9, 51), At(0, 11, 50), At(0, 11, 51), At(3, 11, 50),
                At(3, 11, 51), At(0, 9, 48), true});
}

/// The drill's step 4, Tuve at Mon 07:20 of the one-raid run (Interface.md 15): an order arrives
/// 07:37 and its result is known from 07:56; standing orders act at Wed 02:58, heard 03:17; they
/// could arrive from Wed 04:57, heard 05:16; decide by Wed 02:38; it can fall from Sat 04:57.
[[nodiscard]] CommonLogic::DelayBar DrillStepFour()
{
  return BarOf({At(0, 7, 20), At(0, 7, 37), At(0, 7, 56), At(2, 2, 58), At(2, 3, 17), At(2, 4, 57), At(2, 5, 16), At(5, 4, 57),
                At(5, 5, 16), At(2, 2, 38), false});
}

/// Ten pixels to the millimetre; the body em is 3.5 mm, a line 1.2 em, and a character of the face
/// taken at 0.55 em, a little wider than Segoe UI's figures, so that the layout has no slack it
/// would not have on a screen.
constexpr float PIXELS_PER_MILLIMETER = 10.0f;
constexpr float EM_PIXELS = 35.0f;

[[nodiscard]] float Width(std::wstring_view _text)
{
  return static_cast<float>(_text.size()) * EM_PIXELS * 0.55f;
}

[[nodiscard]] GameApp::DelayBarLayout LayOut(const CommonLogic::DelayBar& _bar, float _widthMillimeters, bool _keyed)
{
  GameApp::DelayBarDesc desc;
  desc.area = {0.0f, 0.0f, _widthMillimeters * PIXELS_PER_MILLIMETER, 0.0f};
  desc.lineHeightPixels = EM_PIXELS * 1.2f;
  desc.markPixels = 2.5f * PIXELS_PER_MILLIMETER;
  desc.gapPixels = 1.0f * PIXELS_PER_MILLIMETER;
  desc.keyed = _keyed;
  return GameApp::LayOutDelayBar(_bar, desc, Width);
}

[[nodiscard]] bool Overlap(const Rect& _a, const Rect& _b)
{
  return _a.left < _b.right && _b.left < _a.right && _a.top < _b.bottom && _b.top < _a.bottom;
}

/// That every label but a tick time is placed, inside the bar, and that no label or tick time
/// overlaps another or a mark. _what names the case for a failure.
void AssertLaidOut(const GameApp::DelayBarLayout& _layout, const std::wstring& _what)
{
  Assert::IsTrue(_layout.unplaced.empty(), (_what + L": a label had no room").c_str());
  std::vector<Rect> placed;
  placed.reserve(_layout.labels.size() + _layout.ticks.size());
  for (const GameApp::DelayBarLabel& label : _layout.labels)
  {
    placed.push_back(label.rect);
  }
  for (const GameApp::DelayBarTick& tick : _layout.ticks)
  {
    if (tick.rect.has_value())
    {
      placed.push_back(*tick.rect);
    }
  }
  for (std::size_t a = 0; a < placed.size(); ++a)
  {
    Assert::IsTrue(placed[a].left >= _layout.area.left && placed[a].right <= _layout.area.right && placed[a].top >= _layout.area.top &&
                     placed[a].bottom <= _layout.area.bottom,
                   (_what + L": a label outside the bar").c_str());
    for (std::size_t b = a + 1; b < placed.size(); ++b)
    {
      Assert::IsFalse(Overlap(placed[a], placed[b]), (_what + L": two labels overlap").c_str());
    }
    for (const GameApp::DelayBarMark& mark : _layout.marks)
    {
      Assert::IsFalse(Overlap(placed[a], mark.visual), (_what + L": a label over a mark").c_str());
    }
  }
  // A tick time keeps the whole gap from every label: "Now 07:03" touched the 08:00 tick.
  constexpr float GAP_PIXELS = 1.0f * PIXELS_PER_MILLIMETER;
  for (const GameApp::DelayBarTick& tick : _layout.ticks)
  {
    for (const GameApp::DelayBarLabel& label : _layout.labels)
    {
      Assert::IsFalse(tick.rect.has_value() && Overlap(label.rect, tick.rect.value_or(Rect{}).Inflated(GAP_PIXELS * 0.99f)),
                      (_what + L": a tick time touches " + label.text).c_str());
    }
  }
}

} // namespace

// MvpPlan S4.14, Interface.md 5.5: the delay bar's labels never collide.
TEST_CLASS(DelayBarLayoutTests)
{
public:
  // On a phone the bar is the card's width with its labels in a key, and from two panes up the
  // labels sit beside their marks: at every width the Briefing gives the bar, every label of the
  // owner's moment and of the drill's step 4 is placed, and none overlaps another or a mark.
  TEST_METHOD(EveryLabelIsPlacedAtEveryWidth)
  {
    const std::vector<std::pair<std::wstring, CommonLogic::DelayBar>> bars = {{L"owner's moment", OwnersMoment()},
                                                                              {L"drill step 4", DrillStepFour()}};
    for (const auto& [name, bar] : bars)
    {
      for (int step = 0; step < 16; ++step)
      {
        const float width = 50.0f + 2.5f * static_cast<float>(step); // 50 mm to 87.5 mm
        const GameApp::DelayBarLayout layout = LayOut(bar, width, true);
        AssertLaidOut(layout, name + L", keyed at " + std::to_wstring(width) + L" mm");
        Assert::AreEqual(std::size_t{5}, layout.key.size());
      }
      for (int step = 0; step <= 56; ++step)
      {
        const float width = 80.0f + 2.5f * static_cast<float>(step); // 80 mm to 220 mm
        const GameApp::DelayBarLayout layout = LayOut(bar, width, false);
        AssertLaidOut(layout, name + L" at " + std::to_wstring(width) + L" mm");
        // From the widths two panes and three give a card, the labels sit beside their marks.
        Assert::IsTrue(width < 125.0f || !layout.keyed, (name + L" is keyed at " + std::to_wstring(width) + L" mm").c_str());
      }
    }
  }

  // The drill's step 4 has Now and the order's two marks at its left end, the rest a day and more
  // away at its right: a label of the far marks is not slid back over the near ones (redesign
  // review 1, finding 12), at every width that is not keyed.
  TEST_METHOD(TheDrillsFarLabelsStayClearOfItsLeftEnd)
  {
    for (int step = 0; step <= 36; ++step)
    {
      const float width = 130.0f + 2.5f * static_cast<float>(step); // 130 mm to 220 mm
      const GameApp::DelayBarLayout layout = LayOut(DrillStepFour(), width, false);
      Assert::IsFalse(layout.keyed);
      float nearRight = layout.area.left;
      for (const GameApp::DelayBarLabel& label : layout.labels)
      {
        if (label.kind == DelayMarkKind::Now || label.kind == DelayMarkKind::OrderArrives || label.kind == DelayMarkKind::ResultHeard)
        {
          nearRight = std::max(nearRight, label.rect.right);
        }
      }
      for (const GameApp::DelayBarLabel& label : layout.labels)
      {
        const bool byTheOrder =
          label.kind == DelayMarkKind::Now || label.kind == DelayMarkKind::OrderArrives || label.kind == DelayMarkKind::ResultHeard;
        // Touching the near labels' extent is allowed; reaching over it by more than the gap is not.
        Assert::IsTrue(byTheOrder || label.rect.left >= nearRight - 1.0f * PIXELS_PER_MILLIMETER,
                       (label.text + L" is over the left end at " + std::to_wstring(width) + L" mm: " + std::to_wstring(label.rect.left) +
                        L" against " + std::to_wstring(nearRight))
                         .c_str());
      }
    }
  }

  // The owner's moment's labels, as Interface.md 5.5 words them.
  TEST_METHOD(TheOwnersMomentIsLabelledAsTheInterfaceSays)
  {
    const GameApp::DelayBarLayout layout = LayOut(OwnersMoment(), 130.0f, false);
    std::vector<std::wstring> texts;
    texts.reserve(layout.labels.size());
    for (const GameApp::DelayBarLabel& label : layout.labels)
    {
      texts.push_back(label.text);
    }
    Assert::IsTrue(texts == std::vector<std::wstring>{L"Now 07:03", L"arrives 07:05", L"result 07:07", L"standing orders act at 09:50",
                                                      L"could arrive from 11:50", L"change by 09:48", L"can fall from Thu 11:50 ›"});
    // The fall is beyond the horizon: an arrow at the right edge.
    for (const GameApp::DelayBarMark& mark : layout.marks)
    {
      Assert::AreEqual(mark.kind == DelayMarkKind::CanFall, mark.offScale);
    }
    Assert::IsTrue(layout.standingFromX.has_value() && layout.byToX.has_value());
  }

  // Keyed, the key reads as Interface.md 5.5's phone key, one line per mark.
  TEST_METHOD(OnAPhoneTheLabelsMoveIntoAKey)
  {
    const GameApp::DelayBarLayout layout = LayOut(OwnersMoment(), 65.0f, true);
    std::vector<std::wstring> key;
    key.reserve(layout.key.size());
    for (const GameApp::DelayBarKeyLine& line : layout.key)
    {
      key.push_back(line.text);
    }
    Assert::IsTrue(key == std::vector<std::wstring>{L"arrives 07:05 · result 07:07", L"standing orders 09:50", L"could arrive from 11:50",
                                                    L"change by 09:48", L"falls Thu 11:50"});
    Assert::AreEqual(std::size_t{1}, layout.labels.size());
    Assert::IsTrue(layout.labels[0].text == L"Now 07:03");
  }

  // A tick time with no room is dropped, not drawn over a label: "Now 07:03" over the 09:00 tick
  // was one of the owner's findings. And a full bar too narrow for its labels is keyed, not short of one.
  TEST_METHOD(ATickTimeWithNoRoomIsDroppedAndANarrowBarIsKeyed)
  {
    Assert::IsTrue(LayOut(OwnersMoment(), 90.0f, false).keyed);
    const GameApp::DelayBarLayout layout = LayOut(OwnersMoment(), 130.0f, false);
    Assert::IsFalse(layout.keyed);
    Assert::IsTrue(std::ranges::any_of(layout.ticks, [](const GameApp::DelayBarTick& _tick) { return !_tick.rect.has_value(); }) ||
                   layout.ticks.size() > 2);
    Assert::IsTrue(std::ranges::any_of(layout.ticks, [](const GameApp::DelayBarTick& _tick) { return _tick.rect.has_value(); }));
    AssertLaidOut(layout, L"130 mm");
  }
};

} // namespace GameAppTests
