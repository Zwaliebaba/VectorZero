#include "pch.h"

#include "DrawList.h"
#include "SimTime.h"
#include "Timeline.h"
#include "TimelineStrip.h"
#include "Ui.h"

#include <algorithm>
#include <cmath>
#include <cstddef>
#include <optional>
#include <span>
#include <string>
#include <string_view>
#include <vector>

using namespace Microsoft::VisualStudio::CppUnitTestFramework;
using CommonLogic::SimDuration;
using CommonLogic::SimTime;
using CommonLogic::StripPlacement;
using CommonLogic::TimelineItem;
using CommonLogic::TimelineKind;
using GameApp::StripCluster;
using GameApp::StripTick;

namespace GameAppTests
{

namespace
{

// The run starts on Monday 07:00; now is Tuesday 07:00.
constexpr SimDuration START_SINCE_MONDAY = SimDuration::Hours(7);
constexpr SimTime NOW = SimTime::Milliseconds(CommonLogic::MILLISECONDS_PER_DAY);

[[nodiscard]] TimelineItem Moment(SimDuration _fromNow, bool _estimated = false)
{
  TimelineItem item;
  item.kind = TimelineKind::ActBy;
  item.at = NOW + _fromNow;
  item.estimated = _estimated;
  return item;
}

/// Stands in for DirectWrite: every character is half an em wide and a line is 1.2 em tall.
[[nodiscard]] NeuronClient::Size FakeMeasure(std::wstring_view _text, const NeuronClient::TextStyle& _style, float _maxWidth)
{
  const float width = static_cast<float>(_text.size()) * _style.emPixels * 0.5f;
  const float lines = std::max(1.0f, std::ceil(width / std::max(1.0f, _maxWidth)));
  return {std::min(width, _maxWidth), lines * _style.emPixels * 1.2f};
}

[[nodiscard]] NeuronClient::InputEvent Press(NeuronClient::Key _key)
{
  NeuronClient::InputEvent event;
  event.kind = NeuronClient::InputKind::KeyDown;
  event.key = _key;
  return event;
}

/// One frame of a strip on a tablet-sized view, at ten pixels to the millimetre.
[[nodiscard]] std::optional<std::size_t> StripFrame(NeuronClient::Ui& _ui, NeuronClient::DrawList& _draw, GameApp::TimelineStrip& _strip,
                                                    std::span<const TimelineItem> _items, SimDuration _length,
                                                    std::span<const NeuronClient::InputEvent> _input)
{
  _draw.Clear();
  _ui.Begin({{2'750.0f, 600.0f}, {10.0, true}, _input}, _draw);
  const std::optional<std::size_t> chosen = _strip.Show(_ui, _ui.Bounds(), "strip", _items, NOW, _length, START_SINCE_MONDAY);
  _ui.End();
  return chosen;
}

[[nodiscard]] bool Drew(const NeuronClient::DrawList& _draw, std::wstring_view _text)
{
  return std::ranges::any_of(_draw.Texts(),
                             [&](const NeuronClient::TextItem& _item) { return _item.text.find(_text) != std::wstring::npos; });
}

} // namespace

// MvpPlan S5.3 and the owner's answers of 5 December 2026: how the strips are drawn.
TEST_CLASS(TimelineStripTests)
{
public:
  TEST_METHOD(TheDaysStripIsDividedIntoHours)
  {
    const std::vector<StripTick> ticks = GameApp::StripTicks(NOW, CommonLogic::NEXT_DAY_STRIP, START_SINCE_MONDAY);
    Assert::AreEqual(std::size_t{25}, ticks.size()); // 07:00, which is now, to 07:00 the next morning
    Assert::AreEqual(0.0, ticks.front().fraction, 1e-12);
    Assert::AreEqual(1.0 / 24.0, ticks[1].fraction, 1e-12);
    Assert::IsTrue(!ticks.front().major && ticks.front().label.empty());
    Assert::IsTrue(ticks[5].major && ticks[5].label == L"12:00");
    Assert::AreEqual(1.0, ticks.back().fraction, 1e-12);
    Assert::AreEqual(std::ptrdiff_t{4}, std::ranges::count_if(ticks, &StripTick::major));
  }

  TEST_METHOD(TheFortnightsStripIsDividedIntoDaysWithSixHourTicks)
  {
    const std::vector<StripTick> ticks = GameApp::StripTicks(NOW, CommonLogic::NEXT_FORTNIGHT_STRIP, START_SINCE_MONDAY);
    Assert::AreEqual(std::size_t{56}, ticks.size()); // 12:00 Tuesday to 06:00 two weeks on
    Assert::AreEqual(5.0 / (14.0 * 24.0), ticks.front().fraction, 1e-12);
    Assert::IsTrue(ticks[2].major && ticks[2].label == L"Wed"); // midnight after 12:00 and 18:00
    Assert::AreEqual(std::ptrdiff_t{14}, std::ranges::count_if(ticks, &StripTick::major));
  }

  TEST_METHOD(CrowdedMomentsMergeIntoACount)
  {
    // On a strip 1,000 pixels wide with a 90-pixel target: two moments 50 pixels apart merge, a third
    // 400 pixels on does not, and an order's bar is never merged.
    std::vector<TimelineItem> items = {Moment(SimDuration::Hours(2)), Moment(SimDuration::Hours(2) + SimDuration::Minutes(72)),
                                       Moment(SimDuration::Hours(12))};
    TimelineItem bar = Moment(SimDuration::Hours(5));
    bar.kind = TimelineKind::OrderInFlight;
    bar.from = NOW + SimDuration::Hours(2);
    items.push_back(bar);
    const std::vector<StripPlacement> placed = CommonLogic::PlaceOnStrip(items, NOW, CommonLogic::NEXT_DAY_STRIP);
    const std::vector<StripCluster> clusters = GameApp::ClusterMoments(placed, items, 1'000.0f, 90.0f);
    Assert::AreEqual(std::size_t{2}, clusters.size());
    Assert::AreEqual(std::size_t{2}, clusters[0].placements.size());
    Assert::AreEqual(std::size_t{1}, clusters[1].placements.size());
    Assert::AreEqual(500.0f, clusters[1].xPixels, 1e-3f);
  }

  TEST_METHOD(AnOverdueReportReadsNoWordSince)
  {
    Assert::AreEqual(std::wstring(L"no word since 14:00"),
                     GameApp::NoWordSinceText(NOW + SimDuration::Hours(7), START_SINCE_MONDAY)); // Tuesday 14:00

    TimelineItem overdue = Moment(-SimDuration::Hours(2));
    overdue.kind = TimelineKind::ReportDue;
    overdue.overdue = true;
    overdue.noWordSince = NOW - SimDuration::Hours(5);
    const std::vector<TimelineItem> items = {overdue};
    GameApp::TimelineStrip strip;
    NeuronClient::Ui ui(FakeMeasure);
    NeuronClient::DrawList draw;
    static_cast<void>(StripFrame(ui, draw, strip, items, CommonLogic::NEXT_DAY_STRIP, {}));
    Assert::IsTrue(Drew(draw, L"Overdue: no word since 02:00"));
  }

  TEST_METHOD(AnEstimatedMomentSaysSo)
  {
    Assert::IsTrue(GameApp::ItemText(Moment(SimDuration::Hours(3), true), START_SINCE_MONDAY).ends_with(L"(estimated)"));
    Assert::IsTrue(GameApp::ItemText(Moment(SimDuration::Hours(3), false), START_SINCE_MONDAY) == L"Act by Tue 10:00");
  }

  TEST_METHOD(ATapOnAMergedMarkOpensAChooser)
  {
    const std::vector<TimelineItem> items = {Moment(SimDuration::Hours(4)), Moment(SimDuration::Hours(4) + SimDuration::Minutes(1))};
    GameApp::TimelineStrip strip;
    NeuronClient::Ui ui(FakeMeasure);
    NeuronClient::DrawList draw;
    Assert::IsFalse(StripFrame(ui, draw, strip, items, CommonLogic::NEXT_DAY_STRIP, {}).has_value());
    Assert::IsTrue(Drew(draw, L"2"));

    // The merged mark is the strip's first target.
    const std::vector<NeuronClient::InputEvent> open = {Press(NeuronClient::Key::Tab), Press(NeuronClient::Key::Enter)};
    Assert::IsFalse(StripFrame(ui, draw, strip, items, CommonLogic::NEXT_DAY_STRIP, open).has_value());
    static_cast<void>(StripFrame(ui, draw, strip, items, CommonLogic::NEXT_DAY_STRIP, {}));
    Assert::IsTrue(Drew(draw, L"Act by Tue 11:00") && Drew(draw, L"Act by Tue 11:01"));

    const std::vector<NeuronClient::InputEvent> pick = {Press(NeuronClient::Key::Tab), Press(NeuronClient::Key::Enter)};
    const std::optional<std::size_t> chosen = StripFrame(ui, draw, strip, items, CommonLogic::NEXT_DAY_STRIP, pick);
    Assert::IsTrue(chosen.has_value() && *chosen == std::size_t{0});
    static_cast<void>(StripFrame(ui, draw, strip, items, CommonLogic::NEXT_DAY_STRIP, {}));
    Assert::IsFalse(Drew(draw, L"Act by Tue 11:01"), L"the chooser closes once an item is chosen");
  }
};

} // namespace GameAppTests
