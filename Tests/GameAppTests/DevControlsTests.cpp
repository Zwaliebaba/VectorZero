#include "pch.h"

#include "DevControls.h"
#include "DevScreen.h"
#include "DrawList.h"
#include "RunMarks.h"
#include "SaveArchive.h"
#include "SimTime.h"
#include "Ui.h"
#include "WallClock.h"

#include <algorithm>
#include <cmath>
#include <cstdint>
#include <optional>
#include <span>
#include <stdexcept>
#include <string_view>
#include <vector>

using namespace Microsoft::VisualStudio::CppUnitTestFramework;
using CommonLogic::SimDuration;
using CommonLogic::SimTime;
using GameApp::ClockAnchor;
using GameApp::DevControls;
using GameApp::NewRunRequest;
using GameApp::RunMarks;

namespace GameAppTests
{

namespace
{

/// The value a test expects to be there; a test that finds none fails here.
template <typename T> [[nodiscard]] const T& Held(const std::optional<T>& _value)
{
  if (!_value.has_value())
  {
    throw std::logic_error("A value was expected and there was none.");
  }
  return *_value;
}

constexpr std::int64_t ANCHOR_WALL_MILLISECONDS = 1'800'000'000'000;
constexpr std::int64_t ONE_MINUTE_MILLISECONDS = CommonLogic::MILLISECONDS_PER_MINUTE;

[[nodiscard]] std::int64_t SimMilliseconds(const ClockAnchor& _anchor, std::int64_t _wallMilliseconds)
{
  return _anchor.SimAt(_wallMilliseconds).InMilliseconds();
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

[[nodiscard]] GameApp::DevAction DevFrame(NeuronClient::Ui& _ui, NeuronClient::DrawList& _draw, GameApp::DevScreen& _screen,
                                          std::span<const NeuronClient::InputEvent> _input)
{
  _draw.Clear();
  _ui.Begin({{2'750.0f, 1'830.0f}, {10.0, true}, _input}, _draw);
  const GameApp::DevAction action = _screen.Show(_ui, _ui.Bounds(), 1, RunMarks{}, SimTime::Start(), L"");
  _ui.End();
  return action;
}

} // namespace

// MvpPlan 3.2: the wall-clock seam, and the anchor the speed switch moves.
TEST_CLASS(ClockAnchorTests)
{
public:
  TEST_METHOD(AtOneToOneSimTimeIsWallTimeSinceTheAnchor)
  {
    const ClockAnchor anchor(ANCHOR_WALL_MILLISECONDS, SimTime::Milliseconds(5'000), 1);
    Assert::AreEqual(std::int64_t{5'000}, SimMilliseconds(anchor, ANCHOR_WALL_MILLISECONDS));
    Assert::AreEqual(std::int64_t{5'000} + ONE_MINUTE_MILLISECONDS,
                     SimMilliseconds(anchor, ANCHOR_WALL_MILLISECONDS + ONE_MINUTE_MILLISECONDS));
  }

  TEST_METHOD(AWallTimeBeforeTheAnchorReadsAsTheAnchor)
  {
    const ClockAnchor anchor(ANCHOR_WALL_MILLISECONDS, SimTime::Milliseconds(5'000), 1);
    Assert::AreEqual(std::int64_t{5'000}, SimMilliseconds(anchor, ANCHOR_WALL_MILLISECONDS - ONE_MINUTE_MILLISECONDS));
  }

  TEST_METHOD(ChangingSpeedKeepsSimTimeContinuous)
  {
    ClockAnchor anchor(ANCHOR_WALL_MILLISECONDS, SimTime::Start(), 1);
    const std::int64_t switched = ANCHOR_WALL_MILLISECONDS + ONE_MINUTE_MILLISECONDS;
    anchor.SetSpeed(switched, 3'600);
    Assert::AreEqual(ONE_MINUTE_MILLISECONDS, SimMilliseconds(anchor, switched));
    // A minute at ×3600 is two and a half days.
    Assert::AreEqual(ONE_MINUTE_MILLISECONDS + 60 * CommonLogic::MILLISECONDS_PER_HOUR,
                     SimMilliseconds(anchor, switched + ONE_MINUTE_MILLISECONDS));
    Assert::AreEqual(std::int64_t{3'600}, anchor.SpeedFactor());
  }

  TEST_METHOD(JumpingAheadMovesSimTimeAndKeepsTheSpeed)
  {
    ClockAnchor anchor(ANCHOR_WALL_MILLISECONDS, SimTime::Start(), 60);
    anchor.JumpAhead(ANCHOR_WALL_MILLISECONDS, SimDuration::Days(1));
    Assert::AreEqual(CommonLogic::MILLISECONDS_PER_DAY, SimMilliseconds(anchor, ANCHOR_WALL_MILLISECONDS));
    Assert::AreEqual(CommonLogic::MILLISECONDS_PER_DAY + CommonLogic::MILLISECONDS_PER_HOUR,
                     SimMilliseconds(anchor, ANCHOR_WALL_MILLISECONDS + ONE_MINUTE_MILLISECONDS));
  }

  TEST_METHOD(TheAnchorAndTheMarksAreSavedAndRead)
  {
    ClockAnchor anchor(ANCHOR_WALL_MILLISECONDS, SimTime::Milliseconds(123), 60);
    RunMarks marks;
    marks.counting = false;
    marks.delayScaleHundredths = 500;
    auto writer = NeuronCore::SaveArchive::ForWriting();
    anchor.Serialize(writer);
    marks.Serialize(writer);

    auto reader = NeuronCore::SaveArchive::ForReading(writer.Bytes());
    ClockAnchor readAnchor;
    RunMarks readMarks;
    readAnchor.Serialize(reader);
    readMarks.Serialize(reader);
    Assert::IsTrue(reader.IsGood() && reader.AtEnd());
    Assert::AreEqual(std::int64_t{60}, readAnchor.SpeedFactor());
    Assert::AreEqual(SimMilliseconds(anchor, ANCHOR_WALL_MILLISECONDS + 7), SimMilliseconds(readAnchor, ANCHOR_WALL_MILLISECONDS + 7));
    Assert::IsFalse(readMarks.counting);
    Assert::AreEqual(500, readMarks.delayScaleHundredths);
    Assert::IsTrue(readMarks.ComparisonArm());
  }

  TEST_METHOD(AReaderRefusesASpeedBelowOneAndANegativeScale)
  {
    auto writer = NeuronCore::SaveArchive::ForWriting();
    std::int64_t wall = ANCHOR_WALL_MILLISECONDS;
    std::int64_t sim = 0;
    std::int64_t speed = 0;
    writer.Value(wall);
    writer.Value(sim);
    writer.Value(speed);
    auto reader = NeuronCore::SaveArchive::ForReading(writer.Bytes());
    ClockAnchor anchor;
    anchor.Serialize(reader);
    Assert::IsFalse(reader.IsGood());

    auto marksWriter = NeuronCore::SaveArchive::ForWriting();
    bool counting = true;
    std::int32_t scale = -1;
    marksWriter.Value(counting);
    marksWriter.Value(scale);
    auto marksReader = NeuronCore::SaveArchive::ForReading(marksWriter.Bytes());
    RunMarks marks;
    marks.Serialize(marksReader);
    Assert::IsFalse(marksReader.IsGood());
  }
};

// MvpPlan 3.8: the developer controls, and what using them does to the run.
TEST_CLASS(DevControlsTests)
{
public:
  TEST_METHOD(ARunCountsAtTheRealDelayUntilAControlIsUsed)
  {
    const RunMarks marks;
    Assert::IsTrue(marks.counting);
    Assert::IsFalse(marks.ComparisonArm());
  }

  TEST_METHOD(WithoutDevNothingChanges)
  {
    const DevControls controls(false);
    ClockAnchor anchor(ANCHOR_WALL_MILLISECONDS, SimTime::Start(), 1);
    RunMarks marks;
    Assert::IsFalse(controls.SetSpeed(60, ANCHOR_WALL_MILLISECONDS, anchor, marks));
    Assert::IsFalse(controls.JumpAhead(SimDuration::Hours(1), ANCHOR_WALL_MILLISECONDS, anchor, marks));
    Assert::IsFalse(controls.BeginRun({500, 7}, ANCHOR_WALL_MILLISECONDS, anchor, marks));
    Assert::AreEqual(std::int64_t{1}, anchor.SpeedFactor());
    Assert::AreEqual(std::int64_t{0}, SimMilliseconds(anchor, ANCHOR_WALL_MILLISECONDS));
    Assert::IsTrue(marks.counting);
    Assert::AreEqual(100, marks.delayScaleHundredths);
  }

  TEST_METHOD(ChangingTheSpeedMarksTheRunAsNotCounting)
  {
    const DevControls controls(true);
    ClockAnchor anchor(ANCHOR_WALL_MILLISECONDS, SimTime::Start(), 1);
    RunMarks marks;
    Assert::IsTrue(controls.SetSpeed(3'600, ANCHOR_WALL_MILLISECONDS, anchor, marks));
    Assert::IsFalse(marks.counting);
    Assert::AreEqual(std::int64_t{3'600}, anchor.SpeedFactor());

    // Back to ×1 does not make it count again.
    Assert::IsTrue(controls.SetSpeed(1, ANCHOR_WALL_MILLISECONDS, anchor, marks));
    Assert::IsFalse(marks.counting);
    Assert::IsFalse(controls.SetSpeed(0, ANCHOR_WALL_MILLISECONDS, anchor, marks));
  }

  TEST_METHOD(JumpingAheadMarksTheRunAsNotCounting)
  {
    const DevControls controls(true);
    ClockAnchor anchor(ANCHOR_WALL_MILLISECONDS, SimTime::Start(), 1);
    RunMarks marks;
    Assert::IsFalse(controls.JumpAhead(SimDuration(), ANCHOR_WALL_MILLISECONDS, anchor, marks), L"a jump of nothing is no use");
    Assert::IsTrue(marks.counting);
    Assert::IsTrue(controls.JumpAhead(SimDuration::Hours(1), ANCHOR_WALL_MILLISECONDS, anchor, marks));
    Assert::IsFalse(marks.counting);
    Assert::AreEqual(CommonLogic::MILLISECONDS_PER_HOUR, SimMilliseconds(anchor, ANCHOR_WALL_MILLISECONDS));
  }

  TEST_METHOD(ANewRunStartsTheClockAgainAndNeverCounts)
  {
    const DevControls controls(true);
    ClockAnchor anchor(ANCHOR_WALL_MILLISECONDS, SimTime::Milliseconds(999'999), 3'600);
    RunMarks marks;
    const std::int64_t later = ANCHOR_WALL_MILLISECONDS + ONE_MINUTE_MILLISECONDS;
    Assert::IsTrue(controls.BeginRun({100, std::nullopt}, later, anchor, marks));
    Assert::AreEqual(std::int64_t{0}, SimMilliseconds(anchor, later));
    Assert::AreEqual(std::int64_t{1}, anchor.SpeedFactor());
    Assert::IsFalse(marks.counting);
    Assert::IsFalse(marks.ComparisonArm());
  }

  TEST_METHOD(ANewRunAtAnotherDelayScaleIsAComparisonArm)
  {
    const DevControls controls(true);
    for (const std::int32_t scale : GameApp::DEV_DELAY_SCALES_HUNDREDTHS)
    {
      ClockAnchor anchor;
      RunMarks marks;
      Assert::IsTrue(controls.BeginRun({scale, 42}, ANCHOR_WALL_MILLISECONDS, anchor, marks));
      Assert::AreEqual(scale, marks.delayScaleHundredths);
      Assert::AreEqual(scale != 100, marks.ComparisonArm());
    }
    ClockAnchor anchor;
    RunMarks marks;
    Assert::IsFalse(controls.BeginRun({-1, std::nullopt}, ANCHOR_WALL_MILLISECONDS, anchor, marks));
    Assert::IsTrue(marks.counting);
  }

  TEST_METHOD(TheScreenAsksForASpeed)
  {
    GameApp::DevScreen screen;
    NeuronClient::Ui ui(FakeMeasure);
    NeuronClient::DrawList draw;
    const GameApp::DevAction none = DevFrame(ui, draw, screen, {});
    Assert::IsFalse(none.speedFactor.has_value() || none.jump.has_value() || none.newRun.has_value() || none.close);

    // The speeds are the first targets: ×1, then ×60.
    const std::vector<NeuronClient::InputEvent> sixty = {Press(NeuronClient::Key::Tab), Press(NeuronClient::Key::Tab),
                                                         Press(NeuronClient::Key::Enter)};
    const GameApp::DevAction action = DevFrame(ui, draw, screen, sixty);
    Assert::IsTrue(action.speedFactor.has_value());
    Assert::AreEqual(std::int64_t{60}, Held(action.speedFactor));
  }

  TEST_METHOD(TheScreenAsksForANewRunWithAGeneratedRaidPlan)
  {
    GameApp::DevScreen screen;
    NeuronClient::Ui ui(FakeMeasure);
    NeuronClient::DrawList draw;
    static_cast<void>(DevFrame(ui, draw, screen, {}));

    // Targets: three speeds, two jumps, three scales, the raids toggle, the new run, close.
    const NeuronClient::InputEvent tab = Press(NeuronClient::Key::Tab);
    const NeuronClient::InputEvent enter = Press(NeuronClient::Key::Enter);
    // Seven steps to the second scale, five times the delay; two more to the raids toggle.
    const std::vector<NeuronClient::InputEvent> input = {tab, tab, tab, tab, tab, tab, tab, enter, tab, tab, enter};
    static_cast<void>(DevFrame(ui, draw, screen, input));

    // Now the seed's two buttons come between the toggle and the new run.
    const std::vector<NeuronClient::InputEvent> start = {Press(NeuronClient::Key::Tab), Press(NeuronClient::Key::Tab),
                                                         Press(NeuronClient::Key::Tab), Press(NeuronClient::Key::Enter)};
    const GameApp::DevAction action = DevFrame(ui, draw, screen, start);
    Assert::IsTrue(action.newRun.has_value());
    Assert::AreEqual(500, Held(action.newRun).delayScaleHundredths);
    Assert::IsTrue(Held(action.newRun).raidSeed.has_value());
    Assert::AreEqual(std::uint64_t{1}, Held(Held(action.newRun).raidSeed));
  }

  TEST_METHOD(EscapeClosesTheScreen)
  {
    GameApp::DevScreen screen;
    NeuronClient::Ui ui(FakeMeasure);
    NeuronClient::DrawList draw;
    const std::vector<NeuronClient::InputEvent> escape = {Press(NeuronClient::Key::Escape)};
    Assert::IsTrue(DevFrame(ui, draw, screen, escape).close);
  }
};

} // namespace GameAppTests
