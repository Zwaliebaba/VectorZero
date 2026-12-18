#include "pch.h"

#include "Input.h"
#include "MapIntent.h"
#include "SystemCamera.h"

#include <array>
#include <cmath>
#include <cstdint>
#include <numbers>
#include <vector>

using namespace Microsoft::VisualStudio::CppUnitTestFramework;
using GameApp::MapIntentContext;
using GameApp::MapIntentKind;
using GameApp::MapIntentLatch;
using GameApp::MapIntents;
using NeuronClient::InputEvent;
using NeuronClient::InputKind;

namespace GameAppTests
{

namespace
{

constexpr NeuronClient::Rect MAP = {0.0f, 100.0f, 1'000.0f, 700.0f};
constexpr NeuronClient::Rect CARD = {700.0f, 400.0f, 1'000.0f, 700.0f};
constexpr std::array<NeuronClient::Rect, 1> COVERED = {CARD};
constexpr NeuronClient::Point ON_MAP = {300.0f, 300.0f};
constexpr NeuronClient::Point ON_CARD = {850.0f, 550.0f};
constexpr std::int64_t CLOCK_MILLISECONDS = 10'000;

[[nodiscard]] MapIntentContext Context()
{
  MapIntentContext context;
  context.map = MAP;
  context.covered = COVERED;
  context.clockMilliseconds = CLOCK_MILLISECONDS;
  return context;
}

[[nodiscard]] InputEvent At(InputKind _kind, NeuronClient::Point _position)
{
  InputEvent event;
  event.kind = _kind;
  event.position = _position;
  return event;
}

[[nodiscard]] InputEvent Pinch(NeuronClient::Point _position, float _scale)
{
  InputEvent event = At(InputKind::Pinch, _position);
  event.pinchScale = _scale;
  return event;
}

[[nodiscard]] InputEvent Wheel(NeuronClient::Point _position, float _notches, std::int64_t _atMilliseconds = 0)
{
  InputEvent event = At(InputKind::Wheel, _position);
  event.wheelNotches = _notches;
  event.timeMilliseconds = _atMilliseconds;
  return event;
}

[[nodiscard]] InputEvent KeyDown(NeuronClient::Key _key)
{
  InputEvent event;
  event.kind = InputKind::KeyDown;
  event.key = _key;
  return event;
}

} // namespace

TEST_CLASS(MapIntentTests)
{
public:
  TEST_METHOD(AWheelOrATapIsTheMapsOnlyWhereNothingCoversIt)
  {
    // M2: what the card, the rail or a popover covers is theirs.
    const std::vector<InputEvent> events = {Wheel(ON_CARD, 1.0f), At(InputKind::Tap, ON_CARD), Wheel(ON_MAP, 1.0f),
                                            At(InputKind::Tap, ON_MAP)};
    const MapIntents read = GameApp::ReadMapIntents(events, Context(), {});
    Assert::AreEqual(std::size_t{2}, read.intents.size());
    Assert::IsTrue(read.intents[0].kind == MapIntentKind::ZoomBy);
    Assert::AreEqual(std::log(GameApp::SYSTEM_VIEW_WHEEL_NOTCH_FACTOR), read.intents[0].amount, 1e-12, L"A notch in, in ln");
    Assert::IsTrue(read.intents[0].about, L"In about the cursor");
    Assert::AreEqual(ON_MAP.y - MAP.top, read.intents[0].at.y, L"In the map's own pixels");
    Assert::IsTrue(read.intents[1].kind == MapIntentKind::Tap);
    Assert::AreEqual(ON_MAP.y, read.intents[1].at.y, L"A tap in the window's, as the scene is picked");

    MapIntentContext covered = Context();
    covered.overlay = true;
    Assert::IsTrue(GameApp::ReadMapIntents(events, covered, {}).intents.empty(), L"Under a popover, nothing is the map's");

    const std::vector<InputEvent> out = {Wheel(ON_MAP, -1.0f)};
    Assert::IsTrue(GameApp::ReadMapIntents(out, Context(), {}).intents[0].about, L"Out about the cursor too (D323)");
  }

  TEST_METHOD(AGestureStaysWithWhatItStartedOn)
  {
    // M2: a pinch or a drag that starts on the map keeps the map across the card; one that starts on
    // the card never becomes the map's, until the fingers lift.
    const std::vector<InputEvent> fromMap = {At(InputKind::Press, ON_MAP), Pinch(ON_MAP, 0.9f), Pinch(ON_CARD, 0.9f),
                                             At(InputKind::PanStart, ON_MAP), At(InputKind::Pan, ON_CARD)};
    const MapIntents mapped = GameApp::ReadMapIntents(fromMap, Context(), {});
    Assert::AreEqual(std::size_t{3}, mapped.intents.size());
    Assert::IsTrue(mapped.intents[1].kind == MapIntentKind::Pinch, L"The pinch crossed the card and stayed the map's");
    Assert::IsTrue(mapped.intents[2].kind == MapIntentKind::Drag, L"So did the drag");
    Assert::IsTrue(mapped.latch.twoFingersOnMap.value_or(false));

    const std::vector<InputEvent> fromCard = {At(InputKind::Press, ON_CARD), Pinch(ON_CARD, 0.9f), Pinch(ON_MAP, 0.9f),
                                              At(InputKind::PanStart, ON_CARD), At(InputKind::Pan, ON_MAP)};
    const MapIntents carded = GameApp::ReadMapIntents(fromCard, Context(), {});
    Assert::IsTrue(carded.intents.empty(), L"Started on the card: none of it is the map's");

    // The latch carries to the next frame, and the fingers lifting end it.
    const std::vector<InputEvent> next = {Pinch(ON_MAP, 0.9f), At(InputKind::TwoFingersUp, ON_MAP), Pinch(ON_MAP, 0.9f)};
    const MapIntents after = GameApp::ReadMapIntents(next, Context(), carded.latch);
    Assert::AreEqual(std::size_t{1}, after.intents.size(), L"Only the pinch after the lift");
  }

  TEST_METHOD(WhatWentOutToTheMapIsSwallowedUntilItEnds)
  {
    // M31: the rest of a pinch until the fingers lift; the rest of a turn of the wheel until it has
    // been still for WHEEL_GESTURE_QUIET_MILLISECONDS.
    MapIntentLatch latch;
    latch.swallowTwoFingers = true;
    latch.swallowWheelSince = CLOCK_MILLISECONDS - 1'000;
    const std::int64_t quiet = NeuronClient::WHEEL_GESTURE_QUIET_MILLISECONDS;
    const std::vector<InputEvent> events = {Pinch(ON_MAP, 0.9f), Wheel(ON_MAP, -1.0f, CLOCK_MILLISECONDS - 1'000 + quiet),
                                            At(InputKind::TwoFingersUp, ON_MAP), Pinch(ON_MAP, 0.9f),
                                            Wheel(ON_MAP, 1.0f, CLOCK_MILLISECONDS - 1'000 + quiet * 2 + 1)};
    const MapIntents read = GameApp::ReadMapIntents(events, Context(), latch);
    Assert::AreEqual(std::size_t{2}, read.intents.size());
    Assert::IsTrue(read.intents[0].kind == MapIntentKind::Pinch, L"The pinch after the lift");
    Assert::IsTrue(read.intents[1].kind == MapIntentKind::ZoomBy, L"The notch after the wheel was still");
    Assert::IsFalse(read.latch.swallowTwoFingers);
    Assert::IsFalse(read.latch.swallowWheelSince.has_value());
  }

  TEST_METHOD(KeysAskInTheCamerasUnitsAndTheArrowsOnlyWhileNothingHasTheFocus)
  {
    // D202, 2.18: arrows pan a tenth of the shorter side unless a control has the focus; Q and E turn,
    // R and F tilt, in radians; Home recenters.
    const std::vector<InputEvent> events = {KeyDown(NeuronClient::Key::Left), KeyDown(NeuronClient::Key::Q), KeyDown(NeuronClient::Key::F),
                                            KeyDown(NeuronClient::Key::Home)};
    const MapIntents read = GameApp::ReadMapIntents(events, Context(), {});
    Assert::AreEqual(std::size_t{4}, read.intents.size());
    Assert::IsTrue(read.intents[0].kind == MapIntentKind::PanBy);
    Assert::AreEqual(MAP.Height() * GameApp::SYSTEM_VIEW_ARROW_STEP_SHARE, read.intents[0].delta.x, 1e-3f);
    Assert::IsTrue(read.intents[1].kind == MapIntentKind::TurnBy);
    Assert::AreEqual(GameApp::SYSTEM_VIEW_TURN_STEP_DEGREES * std::numbers::pi / 180.0, read.intents[1].amount, 1e-12);
    Assert::IsTrue(read.intents[2].kind == MapIntentKind::TiltBy);
    Assert::IsTrue(read.intents[2].amount < 0.0, L"F toward top-down");
    Assert::IsTrue(read.intents[3].kind == MapIntentKind::Recenter);

    MapIntentContext focused = Context();
    focused.keyboardFocused = true;
    Assert::AreEqual(std::size_t{3}, GameApp::ReadMapIntents(events, focused, {}).intents.size(), L"The arrow was the focus's");
  }

  TEST_METHOD(PageDownAndPageUpCycleWhileNothingHasTheFocus)
  {
    // Game/System-Map.md 2.19, M50: PageDown steps the selection on through the one order, PageUp back; a control
    // with the focus keeps them.
    const std::vector<InputEvent> events = {KeyDown(NeuronClient::Key::PageDown), KeyDown(NeuronClient::Key::PageUp)};
    const MapIntents read = GameApp::ReadMapIntents(events, Context(), {});
    Assert::AreEqual(std::size_t{2}, read.intents.size());
    Assert::IsTrue(read.intents[0].kind == MapIntentKind::Cycle && read.intents[0].amount > 0.0);
    Assert::IsTrue(read.intents[1].kind == MapIntentKind::Cycle && read.intents[1].amount < 0.0);
    MapIntentContext focused = Context();
    focused.keyboardFocused = true;
    Assert::IsTrue(GameApp::ReadMapIntents(events, focused, {}).intents.empty());
  }

  TEST_METHOD(AnIntentHappensWhenItsEventDidAndNeverAfterTheClock)
  {
    // M9: each intent carries its event's time, or the frame's when it has none, held to the clock.
    const std::vector<InputEvent> events = {Wheel(ON_MAP, 1.0f, CLOCK_MILLISECONDS - 40), Wheel(ON_MAP, 1.0f),
                                            Wheel(ON_MAP, 1.0f, CLOCK_MILLISECONDS + 40)};
    const MapIntents read = GameApp::ReadMapIntents(events, Context(), {});
    Assert::AreEqual(CLOCK_MILLISECONDS - 40, read.intents[0].atMilliseconds);
    Assert::AreEqual(CLOCK_MILLISECONDS, read.intents[1].atMilliseconds);
    Assert::AreEqual(CLOCK_MILLISECONDS, read.intents[2].atMilliseconds);
  }
};

} // namespace GameAppTests
