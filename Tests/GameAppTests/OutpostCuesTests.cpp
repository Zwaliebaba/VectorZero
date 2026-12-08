#include "pch.h"

#include "BaseModel.h"
#include "OutpostCues.h"
#include "SimTime.h"

#include <cstdint>
#include <optional>
#include <string>

using namespace Microsoft::VisualStudio::CppUnitTestFramework;

namespace GameAppTests
{

namespace
{

using CommonLogic::SimDuration;
using CommonLogic::SimTime;
using GameApp::ModuleKind;

/// A job on _site, under way or waiting.
[[nodiscard]] GameApp::BaseQueueEntry Job(std::uint32_t _site, ModuleKind _kind, bool _underWay)
{
  GameApp::BaseQueueEntry entry;
  entry.site = _site;
  entry.kind = _kind;
  entry.level = 1;
  entry.duration = SimDuration::Minutes(30);
  if (_underWay)
  {
    entry.done = SimTime::Start() + entry.duration;
  }
  entry.finishes = SimTime::Start() + entry.duration;
  return entry;
}

} // namespace

// D201: the outpost screen's cues, as pure functions of the time and the snapshot (ADR-041).
TEST_CLASS(OutpostCuesTests)
{
public:
  TEST_METHOD(ThePulseEasesBetweenItsLowAndFullOnceEveryTwoSeconds)
  {
    Assert::AreEqual(2.0, GameApp::PULSE_PERIOD_SECONDS);
    Assert::AreEqual(0.35, static_cast<double>(GameApp::PulseOpacity(0.0)), 1e-6);
    Assert::AreEqual(1.0, static_cast<double>(GameApp::PulseOpacity(1.0)), 1e-6);
    Assert::AreEqual(0.675, static_cast<double>(GameApp::PulseOpacity(0.5)), 1e-6);
    Assert::AreEqual(0.35, static_cast<double>(GameApp::PulseOpacity(2.0)), 1e-6);
    // The same time gives the same value, a period later too.
    Assert::AreEqual(static_cast<double>(GameApp::PulseOpacity(0.3)), static_cast<double>(GameApp::PulseOpacity(4.3)), 1e-5);
    for (double seconds = 0.0; seconds < 4.0; seconds += 0.05)
    {
      const float opacity = GameApp::PulseOpacity(seconds);
      Assert::IsTrue(opacity >= 0.35f - 1e-6f && opacity <= 1.0f + 1e-6f);
    }
    // At rest, with no clock, it does not dim.
    Assert::AreEqual(1.0f, GameApp::PulseOpacity(std::nullopt));
  }

  TEST_METHOD(AModuleIsNotBuiltAtLevelZeroAndBuiltFromLevelOne)
  {
    Assert::IsTrue(GameApp::MarkStateOf(0) == GameApp::ModuleMarkState::NotBuilt);
    Assert::IsTrue(GameApp::MarkStateOf(1) == GameApp::ModuleMarkState::Built);
    Assert::IsTrue(GameApp::MarkStateOf(4) == GameApp::ModuleMarkState::Built);
    Assert::AreEqual(std::wstring(L"Shield · not built"), GameApp::NotBuiltText(ModuleKind::Defenses));
  }

  TEST_METHOD(OnlyTheActiveJobHasARingAndTheOthersTheirPlace)
  {
    GameApp::BaseSnapshot base;
    base.queue = {Job(GameApp::WALLS, ModuleKind::Defenses, true), Job(3, ModuleKind::Shipyard, false), Job(4, ModuleKind::Lab, false)};
    const GameApp::QueueMark shield = GameApp::QueueMarkOn(base, GameApp::WALLS);
    Assert::IsTrue(shield.ring);
    Assert::IsFalse(shield.place.has_value());
    const GameApp::QueueMark shipyard = GameApp::QueueMarkOn(base, 3);
    Assert::IsFalse(shipyard.ring);
    Assert::AreEqual(std::size_t{2}, shipyard.place.value_or(0));
    Assert::AreEqual(std::size_t{3}, GameApp::QueueMarkOn(base, 4).place.value_or(0));
    const GameApp::QueueMark free = GameApp::QueueMarkOn(base, 5);
    Assert::IsFalse(free.ring);
    Assert::IsFalse(free.place.has_value());
  }

  TEST_METHOD(APlaceInTheQueueReadsAsAnOrdinal)
  {
    Assert::AreEqual(std::wstring(L"1st"), GameApp::QueuePlaceText(1));
    Assert::AreEqual(std::wstring(L"2nd"), GameApp::QueuePlaceText(2));
    Assert::AreEqual(std::wstring(L"3rd"), GameApp::QueuePlaceText(3));
    Assert::AreEqual(std::wstring(L"4th"), GameApp::QueuePlaceText(4));
    Assert::AreEqual(std::wstring(L"11th"), GameApp::QueuePlaceText(11));
    Assert::AreEqual(std::wstring(L"22nd"), GameApp::QueuePlaceText(22));
  }

  TEST_METHOD(TheTimeLeftIsTheLineUnderTheActiveJob)
  {
    const SimDuration left = SimDuration::Hours(1) + SimDuration::Minutes(7);
    Assert::AreEqual(std::wstring(L"Shipyard 2 · 1 h 7 min left"), GameApp::TimeLeftText(std::wstring(L"Shipyard 2"), left));
    Assert::AreEqual(std::wstring(L"1 h 7 min left"), GameApp::TimeLeftText(std::nullopt, left));
    Assert::AreEqual(std::wstring(L"52 min left"), GameApp::TimeLeftText(std::nullopt, SimDuration::Minutes(52)));
  }
};

} // namespace GameAppTests
