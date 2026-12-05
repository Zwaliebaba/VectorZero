#include "pch.h"

#include "GestureRecognizer.h"

#include <cstdint>
#include <initializer_list>
#include <vector>

using namespace Microsoft::VisualStudio::CppUnitTestFramework;
using NeuronClient::InputEvent;
using NeuronClient::InputKind;
using NeuronClient::PointerSample;

namespace NeuronClientTests
{

namespace
{

constexpr NeuronClient::GestureRecognizer::Desc DESC = {5.0f, 600};
constexpr std::uint32_t FINGER = 7;
constexpr std::uint32_t OTHER_FINGER = 8;

[[nodiscard]] PointerSample At(float _x, float _y, std::uint64_t _timeMilliseconds, std::uint32_t _pointer = FINGER)
{
  return {_pointer, {_x, _y}, _timeMilliseconds};
}

[[nodiscard]] bool KindsAre(const std::vector<InputEvent>& _events, std::initializer_list<InputKind> _kinds)
{
  if (_events.size() != _kinds.size())
  {
    return false;
  }
  auto kind = _kinds.begin();
  for (const InputEvent& event : _events)
  {
    if (event.kind != *kind++)
    {
      return false;
    }
  }
  return true;
}

} // namespace

// MvpPlan S2.3: recorded pointer sequences become gestures.
TEST_CLASS(GestureRecognizerTests)
{
public:
  TEST_METHOD(AReleaseWhereItWentDownIsATapAtThePress)
  {
    NeuronClient::GestureRecognizer gestures(DESC);
    std::vector<InputEvent> events;
    gestures.Down(At(100, 100, 0), events);
    gestures.Move(At(102, 101, 40), events);
    gestures.Up(At(103, 101, 90), events);

    Assert::IsTrue(KindsAre(events, {InputKind::Press, InputKind::Tap}));
    Assert::IsTrue(events[1].position == NeuronClient::Point{100, 100});
    Assert::IsFalse(gestures.IsTracking());
  }

  TEST_METHOD(MovingPastTheSlopIsAPanThatReportsEveryStep)
  {
    NeuronClient::GestureRecognizer gestures(DESC);
    std::vector<InputEvent> events;
    gestures.Down(At(100, 100, 0), events);
    gestures.Move(At(104, 100, 10), events); // inside the slop: nothing yet
    gestures.Move(At(110, 100, 20), events);
    gestures.Move(At(110, 120, 30), events);
    gestures.Up(At(110, 125, 40), events);

    Assert::IsTrue(KindsAre(events, {InputKind::Press, InputKind::PanStart, InputKind::Pan, InputKind::Pan, InputKind::PanEnd}));
    Assert::IsTrue(events[1].position == NeuronClient::Point{100, 100});
    Assert::IsTrue(events[2].delta == NeuronClient::Point{10, 0});
    Assert::IsTrue(events[3].delta == NeuronClient::Point{0, 20});
    Assert::IsTrue(events[3].total == NeuronClient::Point{10, 20});
    Assert::IsTrue(events[4].total == NeuronClient::Point{10, 25});
  }

  TEST_METHOD(HoldingStillBecomesALongPressWhenTheTimerFires)
  {
    NeuronClient::GestureRecognizer gestures(DESC);
    std::vector<InputEvent> events;
    gestures.Down(At(50, 60, 1'000), events);
    Assert::IsTrue(gestures.Deadline() == std::uint64_t{1'600});

    gestures.Tick(1'599, events);
    Assert::IsTrue(KindsAre(events, {InputKind::Press}));
    gestures.Tick(1'600, events);
    Assert::IsTrue(KindsAre(events, {InputKind::Press, InputKind::LongPress}));
    Assert::IsFalse(gestures.Deadline().has_value());

    // Once it has been a long-press, moving does not pan and releasing adds nothing.
    gestures.Move(At(90, 60, 1'700), events);
    gestures.Up(At(90, 60, 1'800), events);
    Assert::IsTrue(KindsAre(events, {InputKind::Press, InputKind::LongPress}));
  }

  TEST_METHOD(ALongHoldIsALongPressEvenIfNoTimerFired)
  {
    NeuronClient::GestureRecognizer gestures(DESC);
    std::vector<InputEvent> events;
    gestures.Down(At(50, 60, 0), events);
    gestures.Up(At(50, 60, 700), events);
    Assert::IsTrue(KindsAre(events, {InputKind::Press, InputKind::LongPress}));
  }

  // MvpPlan S5.2: a second finger makes a pinch, and the press the first began is cancelled.
  TEST_METHOD(ASecondFingerMakesAPinch)
  {
    NeuronClient::GestureRecognizer gestures(DESC);
    std::vector<InputEvent> events;
    gestures.Down(At(100, 100, 0), events);
    gestures.Down(At(200, 100, 10, OTHER_FINGER), events);
    // The second finger moves away: the two are twice as far apart, and their middle moves right.
    gestures.Move(At(300, 100, 20, OTHER_FINGER), events);
    // Then the first follows it, and the two are as far apart as before.
    gestures.Move(At(200, 100, 30), events);
    gestures.Up(At(300, 100, 40, OTHER_FINGER), events);
    gestures.Up(At(200, 100, 50), events);

    Assert::IsTrue(KindsAre(events, {InputKind::Press, InputKind::Cancel, InputKind::Pinch, InputKind::Pinch}));
    Assert::AreEqual(2.0f, events[2].pinchScale, 1e-6f);
    Assert::IsTrue(events[2].position == NeuronClient::Point{200, 100});
    Assert::IsTrue(events[2].delta == NeuronClient::Point{50, 0});
    Assert::AreEqual(0.5f, events[3].pinchScale, 1e-6f);
    Assert::IsTrue(events[3].position == NeuronClient::Point{250, 100});
  }

  // After a pinch, the finger left down neither taps nor pans, and a new touch starts afresh.
  TEST_METHOD(TheFingerLeftAfterAPinchDoesNothing)
  {
    NeuronClient::GestureRecognizer gestures(DESC);
    std::vector<InputEvent> events;
    gestures.Down(At(100, 100, 0), events);
    gestures.Move(At(140, 100, 10), events); // a pan, which the pinch ends
    gestures.Down(At(300, 100, 20, OTHER_FINGER), events);
    gestures.Up(At(300, 100, 30, OTHER_FINGER), events);
    gestures.Move(At(400, 300, 40), events);
    gestures.Down(At(10, 10, 45, 9), events); // a third finger while one is still down
    gestures.Up(At(400, 300, 50), events);
    Assert::IsTrue(gestures.IsTracking() == false);
    Assert::IsTrue(KindsAre(events, {InputKind::Press, InputKind::PanStart, InputKind::Pan, InputKind::Cancel}));

    events.clear();
    gestures.Down(At(10, 10, 100), events);
    gestures.Up(At(10, 10, 120), events);
    Assert::IsTrue(KindsAre(events, {InputKind::Press, InputKind::Tap}));
  }

  // The first finger may lift first; the second is then the one left down.
  TEST_METHOD(EitherFingerMayLiftFirst)
  {
    NeuronClient::GestureRecognizer gestures(DESC);
    std::vector<InputEvent> events;
    gestures.Down(At(100, 100, 0), events);
    gestures.Down(At(100, 200, 10, OTHER_FINGER), events);
    gestures.Move(At(100, 300, 20, OTHER_FINGER), events);
    gestures.Up(At(100, 100, 30), events);
    gestures.Move(At(100, 400, 40, OTHER_FINGER), events);
    gestures.Up(At(100, 400, 50, OTHER_FINGER), events);
    Assert::IsFalse(gestures.IsTracking());
    Assert::IsTrue(KindsAre(events, {InputKind::Press, InputKind::Cancel, InputKind::Pinch}));
  }

  TEST_METHOD(TwoFingersOnOnePointHaveNoScale)
  {
    NeuronClient::GestureRecognizer gestures(DESC);
    std::vector<InputEvent> events;
    gestures.Down(At(100, 100, 0), events);
    gestures.Down(At(100, 100, 10, OTHER_FINGER), events);
    gestures.Move(At(150, 100, 20, OTHER_FINGER), events);
    Assert::IsTrue(KindsAre(events, {InputKind::Press, InputKind::Cancel, InputKind::Pinch}));
    Assert::AreEqual(1.0f, events.back().pinchScale, 1e-6f);
  }

  TEST_METHOD(ACanceledPointerEndsWhatItBegan)
  {
    NeuronClient::GestureRecognizer gestures(DESC);
    std::vector<InputEvent> events;
    gestures.Down(At(10, 10, 0), events);
    gestures.Move(At(40, 10, 10), events);
    gestures.Cancel(FINGER, events);
    gestures.Up(At(40, 10, 20), events);
    Assert::IsTrue(KindsAre(events, {InputKind::Press, InputKind::PanStart, InputKind::Pan, InputKind::Cancel}));
  }

  // A mouse drag recorded from the desktop: press, a jitter inside the slop, a drag, a release.
  TEST_METHOD(ARecordedMouseDragIsOnePan)
  {
    NeuronClient::GestureRecognizer gestures(DESC);
    std::vector<InputEvent> events;
    const std::vector<PointerSample> recorded = {At(400, 300, 0),  At(401, 300, 8),  At(401, 301, 16), At(408, 303, 24),
                                                 At(420, 309, 32), At(445, 318, 40), At(470, 322, 48)};
    gestures.Down(recorded.front(), events);
    for (std::size_t index = 1; index < recorded.size(); ++index)
    {
      gestures.Move(recorded[index], events);
    }
    gestures.Up(recorded.back(), events);

    Assert::IsTrue(KindsAre(
      events, {InputKind::Press, InputKind::PanStart, InputKind::Pan, InputKind::Pan, InputKind::Pan, InputKind::Pan, InputKind::PanEnd}));
    Assert::IsTrue(events.back().total == NeuronClient::Point{70, 22});
  }
};

} // namespace NeuronClientTests
