#include "pch.h"

#include "GestureRecognizer.h"

#include <algorithm>
#include <cmath>
#include <cstddef>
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
/// The two-finger classifier on, at 40 px: 8 mm at 5 px a millimetre.
constexpr NeuronClient::GestureRecognizer::Desc CLASSIFIED = {5.0f, 600, 40.0f};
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

    Assert::IsTrue(KindsAre(events, {InputKind::Press, InputKind::Cancel, InputKind::Pinch, InputKind::Pinch, InputKind::TwoFingersUp}));
    Assert::AreEqual(2.0f, events[2].pinchScale, 1e-6f);
    Assert::IsTrue(events[2].position == NeuronClient::Point{200, 100});
    Assert::IsTrue(events[2].delta == NeuronClient::Point{50, 0});
    Assert::AreEqual(0.5f, events[3].pinchScale, 1e-6f);
    Assert::IsTrue(events[3].position == NeuronClient::Point{250, 100});
  }

  // After a pinch, the finger left down neither taps nor pans, and a new touch starts afresh.
  // D200: with the two-finger classifier on, two fingers do one of three things, decided once they
  // have moved TWO_FINGER_CLASSIFY_MILLIMETERS, and keep doing it until they lift.
  TEST_METHOD(ClassifiedTwoFingersWaitUntilTheyHaveMovedFar)
  {
    NeuronClient::GestureRecognizer gestures(CLASSIFIED);
    std::vector<InputEvent> events;
    gestures.Down(At(100, 300, 0), events);
    gestures.Down(At(300, 300, 0, OTHER_FINGER), events);
    gestures.Move(At(305, 300, 10, OTHER_FINGER), events); // 5 px apart more: under the 40 px
    Assert::IsTrue(KindsAre(events, {InputKind::Press, InputKind::Cancel}), L"Nothing until classified");
  }

  TEST_METHOD(ClassifiedFingersSpreadingAreAPinchWithAllTheirScale)
  {
    NeuronClient::GestureRecognizer gestures(CLASSIFIED);
    std::vector<InputEvent> events;
    gestures.Down(At(100, 300, 0), events);
    gestures.Down(At(300, 300, 0, OTHER_FINGER), events);
    gestures.Move(At(320, 300, 10, OTHER_FINGER), events);
    gestures.Move(At(350, 300, 20, OTHER_FINGER), events);
    Assert::IsTrue(KindsAre(events, {InputKind::Press, InputKind::Cancel, InputKind::Pinch}));
    Assert::AreEqual(250.0 / 200.0, static_cast<double>(events[2].pinchScale), 1e-5, L"The first pinch carries the waiting spread");
    gestures.Move(At(70, 300, 30), events);
    Assert::IsTrue(events.back().kind == InputKind::Pinch, L"A pinch stays a pinch");
  }

  TEST_METHOD(ClassifiedFingersTurningAreATwist)
  {
    NeuronClient::GestureRecognizer gestures(CLASSIFIED);
    std::vector<InputEvent> events;
    gestures.Down(At(200, 300, 0), events);
    gestures.Down(At(400, 300, 0, OTHER_FINGER), events);
    // The second finger swings down round the first, at the same spread: a turn of 0.25 radians.
    gestures.Move(At(200.0f + 200.0f * std::cos(0.25f), 300.0f + 200.0f * std::sin(0.25f), 10, OTHER_FINGER), events);
    Assert::IsTrue(KindsAre(events, {InputKind::Press, InputKind::Cancel, InputKind::Twist}));
    Assert::AreEqual(0.25, static_cast<double>(events[2].twistRadians), 1e-4, L"Clockwise on the screen is positive");
    gestures.Move(At(200.0f + 200.0f * std::cos(0.35f), 300.0f + 200.0f * std::sin(0.35f), 20, OTHER_FINGER), events);
    Assert::IsTrue(events.back().kind == InputKind::Twist);
    Assert::AreEqual(0.10, static_cast<double>(events.back().twistRadians), 1e-4, L"Then each turn since the last");
  }

  TEST_METHOD(ClassifiedFingersMovingUpTogetherAreATilt)
  {
    NeuronClient::GestureRecognizer gestures(CLASSIFIED);
    std::vector<InputEvent> events;
    gestures.Down(At(200, 400, 0), events);
    gestures.Down(At(400, 400, 0, OTHER_FINGER), events);
    // Both fingers move up the screen, in turn, ten pixels a step.
    for (int step = 1; step <= 6; ++step)
    {
      const float y = 400.0f - 10.0f * static_cast<float>(step);
      gestures.Move(At(200, y, static_cast<std::uint64_t>(step) * 20), events);
      gestures.Move(At(400, y, static_cast<std::uint64_t>(step) * 20 + 10, OTHER_FINGER), events);
    }
    Assert::IsTrue(events.size() > 3 && events[2].kind == InputKind::Tilt);
    float total = 0.0f;
    for (std::size_t index = 2; index < events.size(); ++index)
    {
      Assert::IsTrue(events[index].kind == InputKind::Tilt, L"A tilt stays a tilt");
      total += events[index].delta.y;
    }
    Assert::AreEqual(-60.0, static_cast<double>(total), 1e-3, L"Every step up the screen is given, negative being up");
  }

  TEST_METHOD(ClassifiedFingersDraggedAcrossTogetherAreAPinchThatPans)
  {
    NeuronClient::GestureRecognizer gestures(CLASSIFIED);
    std::vector<InputEvent> events;
    gestures.Down(At(200, 400, 0), events);
    gestures.Down(At(400, 400, 0, OTHER_FINGER), events);
    for (int step = 1; step <= 6; ++step)
    {
      const float x = 10.0f * static_cast<float>(step);
      gestures.Move(At(200.0f + x, 400, static_cast<std::uint64_t>(step) * 20), events);
      gestures.Move(At(400.0f + x, 400, static_cast<std::uint64_t>(step) * 20 + 10, OTHER_FINGER), events);
    }
    Assert::IsTrue(events.size() > 3 && events[2].kind == InputKind::Pinch, L"Not a twist, not a tilt");
    float total = 0.0f;
    for (std::size_t index = 2; index < events.size(); ++index)
    {
      Assert::IsTrue(events[index].kind == InputKind::Pinch);
      total += events[index].delta.x;
    }
    Assert::AreEqual(60.0, static_cast<double>(total), 1e-3, L"The pan is carried whole");
  }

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
    Assert::IsTrue(KindsAre(events, {InputKind::Press, InputKind::PanStart, InputKind::Pan, InputKind::Cancel, InputKind::TwoFingersUp}));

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
    Assert::IsTrue(KindsAre(events, {InputKind::Press, InputKind::Cancel, InputKind::Pinch, InputKind::TwoFingersUp}));
  }

  // Game/System-Map.md 2.19, M31: every pinch, twist and tilt ends with exactly one TwoFingersUp, whichever
  // finger lifts first, or when the pointer is taken away; the finger left down adds none.
  TEST_METHOD(TwoFingerGesturesEndOnce)
  {
    const auto count = [](const std::vector<InputEvent>& _events)
    { return std::ranges::count(_events, InputKind::TwoFingersUp, &InputEvent::kind); };
    {
      NeuronClient::GestureRecognizer gestures(CLASSIFIED);
      std::vector<InputEvent> events;
      gestures.Down(At(100, 100, 0), events);
      gestures.Down(At(300, 100, 10, OTHER_FINGER), events);
      gestures.Move(At(200, 200, 20), events); // turned about each other: a twist
      gestures.Move(At(200, 0, 30, OTHER_FINGER), events);
      gestures.Up(At(200, 0, 40, OTHER_FINGER), events);
      gestures.Move(At(250, 250, 50), events);
      gestures.Up(At(250, 250, 60), events);
      Assert::AreEqual(std::ptrdiff_t{1}, count(events));
      Assert::IsTrue(events.back().kind == InputKind::TwoFingersUp, L"The last thing the twist did");
    }
    {
      NeuronClient::GestureRecognizer gestures(DESC);
      std::vector<InputEvent> events;
      gestures.Down(At(100, 100, 0), events);
      gestures.Down(At(300, 100, 10, OTHER_FINGER), events);
      gestures.Move(At(250, 100, 20, OTHER_FINGER), events);
      gestures.Cancel(OTHER_FINGER, events);
      gestures.Up(At(100, 100, 30), events);
      Assert::AreEqual(std::ptrdiff_t{1}, count(events), L"Taken away mid-pinch");
      Assert::IsTrue(KindsAre(events, {InputKind::Press, InputKind::Cancel, InputKind::Pinch, InputKind::Cancel, InputKind::TwoFingersUp}));
    }
    {
      NeuronClient::GestureRecognizer gestures(DESC);
      std::vector<InputEvent> events;
      gestures.Down(At(100, 100, 0), events);
      gestures.Move(At(140, 100, 10), events);
      gestures.Up(At(140, 100, 20), events);
      gestures.Down(At(10, 10, 30), events);
      gestures.Cancel(FINGER, events);
      Assert::AreEqual(std::ptrdiff_t{0}, count(events), L"One finger is never two");
    }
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

  TEST_METHOD(ARightDragAcrossTurnsAndUpOrDownTilts)
  {
    // D200: the whole width across is half a turn, clockwise to the right; up and down is a tilt.
    std::vector<InputEvent> events;
    NeuronClient::TurnAndTiltFromDrag({500.0f, 300.0f}, {100.0f, -50.0f}, 1'000.0f, events);
    Assert::AreEqual(std::size_t{2}, events.size());
    Assert::IsTrue(events.size() == 2 && events[0].kind == InputKind::Twist && events[1].kind == InputKind::Tilt);
    Assert::AreEqual(0.1 * 3.14159265358979, static_cast<double>(events.empty() ? 0.0f : events[0].twistRadians), 1e-5);
    Assert::AreEqual(-50.0f, events.size() < 2 ? 0.0f : events[1].delta.y);

    events.clear();
    NeuronClient::TurnAndTiltFromDrag({500.0f, 300.0f}, {0.0f, 0.0f}, 1'000.0f, events);
    Assert::IsTrue(events.empty(), L"A drag that did not move does nothing");
  }
};

} // namespace NeuronClientTests
