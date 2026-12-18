#include "pch.h"

#include "Arrival.h"
#include "Soundscape.h"

#include <cstddef>

using namespace Microsoft::VisualStudio::CppUnitTestFramework;

namespace GameAppTests
{

// C-40 (D329): what the arrival's hearing starts and stops on the engine. The engine is never started, so every voice asked
// for stands, and nothing is heard.
TEST_CLASS(SoundscapeArrivalTests)
{
public:
  TEST_METHOD(EachSoundOfTheArrivalStartsAndStopsWithItsShare)
  {
    GameApp::Soundscape sound;
    GameApp::ArrivalHearing hearing;
    hearing.burn = 1.0f;
    sound.HearArrival(hearing);
    Assert::IsTrue(sound.ArrivalVoicesNow().engine != 0, L"The engine while it burns");
    Assert::IsTrue(sound.ArrivalVoicesNow().thrusters == 0);

    // The cut-off: the engine dies away, the thrusters and the vents begin.
    hearing.burn = 0.0f;
    hearing.thrust = 1.0f;
    hearing.vent = 1.0f;
    hearing.ventColdInMilliseconds = 32'530;
    sound.HearArrival(hearing);
    const GameApp::ArrivalVoices cutOff = sound.ArrivalVoicesNow();
    Assert::IsTrue(cutOff.engine == 0);
    Assert::IsTrue(cutOff.thrusters != 0);
    Assert::IsTrue(cutOff.vents[0] != 0 && cutOff.vents[1] != 0 && cutOff.vents[0] != cutOff.vents[1], L"One voice at each vent");
    Assert::IsTrue(sound.Engine().Playing(cutOff.thrusters));

    hearing.thrust = GameApp::ARRIVAL_THRUSTERS_BRAKING_SHARE;
    hearing.vent = 0.8f;
    sound.HearArrival(hearing);
    Assert::IsTrue(sound.ArrivalVoicesNow().thrusters == cutOff.thrusters, L"The same voice, quieter for the braking");
    Assert::IsTrue(sound.ArrivalVoicesNow().vents == cutOff.vents);
    Assert::AreEqual(std::size_t{0}, sound.ArrivalVoicesNow().clamps);

    // Docked: the thrusters stop, the clamps sound once, and the vents are told to die away as the core cools.
    hearing.thrust = 0.0f;
    hearing.vent = 0.69f;
    hearing.ventColdInMilliseconds = 22'530;
    hearing.docked = true;
    sound.HearArrival(hearing);
    const GameApp::ArrivalVoices docked = sound.ArrivalVoicesNow();
    Assert::IsTrue(docked.thrusters == 0);
    Assert::AreEqual(std::size_t{1}, docked.clamps);
    Assert::IsTrue(docked.ventsDying);
    sound.HearArrival(hearing);
    sound.HearArrival(hearing);
    Assert::AreEqual(std::size_t{1}, sound.ArrivalVoicesNow().clamps, L"Once");
    Assert::IsTrue(sound.ArrivalVoicesNow().vents == cutOff.vents, L"Dying, not begun again");

    sound.EndArrival();
    const GameApp::ArrivalVoices ended = sound.ArrivalVoicesNow();
    Assert::IsTrue(ended.engine == 0 && ended.thrusters == 0 && ended.vents[0] == 0 && ended.vents[1] == 0);
    Assert::AreEqual(std::size_t{0}, ended.clamps);
  }

  TEST_METHOD(ASkippedArrivalSoundsNoClamps)
  {
    // Skipped, the hearing never says docked, and its shares are none: nothing of the cut-off's sounds plays.
    GameApp::Soundscape sound;
    GameApp::ArrivalHearing hearing;
    hearing.burn = 1.0f;
    sound.HearArrival(hearing);
    hearing.burn = 0.0f;
    for (int frame = 0; frame < 3; ++frame)
    {
      sound.HearArrival(hearing);
    }
    const GameApp::ArrivalVoices voices = sound.ArrivalVoicesNow();
    Assert::IsTrue(voices.engine == 0 && voices.thrusters == 0 && voices.vents[0] == 0);
    Assert::AreEqual(std::size_t{0}, voices.clamps);
  }
};

} // namespace GameAppTests
