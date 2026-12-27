#include "pch.h"

#include "Arrival.h"
#include "Soundscape.h"

#include <cstddef>
#include <optional>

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

  TEST_METHOD(TheCoresFlowIsTheFilmsFirstSoundAndGivesWayToTheEngine)
  {
    // D351: nothing sounds while the core is cold. Its low flow begins as it warms, one voice that grows with its heat, and
    // dies away under the engine as that lights.
    GameApp::Soundscape sound;
    GameApp::ArrivalHearing hearing;
    sound.HearArrival(hearing);
    Assert::IsTrue(sound.ArrivalVoicesNow().flow == 0 && sound.ArrivalVoicesNow().engine == 0, L"Silence while the ship coasts cold");

    hearing.warming = 0.1f;
    sound.HearArrival(hearing);
    const NeuronClient::VoiceId flow = sound.ArrivalVoicesNow().flow;
    Assert::IsTrue(flow != 0 && sound.Engine().Playing(flow), L"The flow as the core warms");
    Assert::IsTrue(sound.ArrivalVoicesNow().engine == 0);
    hearing.warming = 0.9f;
    sound.HearArrival(hearing);
    Assert::IsTrue(sound.ArrivalVoicesNow().flow == flow, L"The same voice, louder as the core is hotter");

    hearing.warming = 0.0f;
    hearing.burn = 1.0f;
    sound.HearArrival(hearing);
    Assert::IsTrue(sound.ArrivalVoicesNow().flow == 0 && sound.ArrivalVoicesNow().engine != 0, L"The engine takes over");

    hearing.burn = 0.0f;
    hearing.warming = 0.5f;
    sound.HearArrival(hearing);
    Assert::IsTrue(sound.ArrivalVoicesNow().flow != 0);
    sound.EndArrival();
    Assert::IsTrue(sound.ArrivalVoicesNow().flow == 0, L"Ended with the arrival");
  }

  TEST_METHOD(MutedOrWithTheMusicOffTheArrivalsVoicesStillFollowTheFilm)
  {
    // The settings quiet a bus and stop no voice: a film watched muted, or with the music off, keeps its voices where the
    // course has them, so that a volume brought back mid-film is heard at once.
    GameApp::Soundscape sound;
    GameApp::Settings settings;
    settings.muted = true;
    sound.Apply(settings);
    Assert::AreEqual(0.0f, sound.Engine().BusVolume(NeuronClient::AudioBus::Effects));
    Assert::AreEqual(0.0f, sound.Engine().BusVolume(NeuronClient::AudioBus::Music));
    GameApp::ArrivalHearing hearing;
    hearing.warming = 0.5f;
    sound.HearArrival(hearing);
    Assert::IsTrue(sound.ArrivalVoicesNow().flow != 0, L"Muted, the flow's voice still runs");
    settings.muted = false;
    settings.musicPercent = 0;
    sound.Apply(settings);
    Assert::AreEqual(0.0f, sound.Engine().BusVolume(NeuronClient::AudioBus::Music), L"The music off");
    Assert::IsTrue(sound.Engine().BusVolume(NeuronClient::AudioBus::Effects) > 0.0f, L"And the ship's sounds still heard");
    hearing.warming = 0.0f;
    hearing.burn = 1.0f;
    sound.HearArrival(hearing);
    Assert::IsTrue(sound.ArrivalVoicesNow().engine != 0);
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
    Assert::IsTrue(voices.flow == 0 && voices.engine == 0 && voices.thrusters == 0 && voices.vents[0] == 0);
    Assert::AreEqual(std::size_t{0}, voices.clamps);
  }

  TEST_METHOD(TheScorePlaysThroughTheFilmAndStandsDownForALine)
  {
    // D437: one voice from the film's first frame to its last cut, quieter while a line of the premise may be spoken.
    GameApp::Soundscape sound;
    GameApp::ArrivalHearing hearing;
    hearing.filmMilliseconds = 0;
    sound.HearArrival(hearing);
    const NeuronClient::VoiceId score = sound.ArrivalVoicesNow().score;
    Assert::IsTrue(score != 0 && sound.Engine().Playing(score), L"From the film's first frame");
    Assert::IsFalse(sound.ArrivalVoicesNow().scoreUnderVoice);
    hearing.filmMilliseconds = 26'500;
    hearing.premise = {2};
    sound.HearArrival(hearing);
    Assert::IsTrue(sound.ArrivalVoicesNow().scoreUnderVoice, L"Under the second line");
    hearing.filmMilliseconds = 31'500;
    hearing.premise = {};
    sound.HearArrival(hearing);
    Assert::IsFalse(sound.ArrivalVoicesNow().scoreUnderVoice, L"And back as it fades");
    sound.SetAttending(false);
    sound.HearArrival(hearing);
    sound.SetAttending(true);
    sound.HearArrival(hearing);
    Assert::IsTrue(sound.ArrivalVoicesNow().score == score, L"The same voice through a quiet");

    hearing.filmMilliseconds.reset();
    sound.HearArrival(hearing);
    Assert::IsTrue(sound.ArrivalVoicesNow().score == 0, L"Gone at the last cut or a skip");
    Assert::IsTrue(sound.BackgroundVoice() == 0, L"And nothing in its place until the lights");
  }

  TEST_METHOD(AFilmBegunWhileTheBackgroundPlaysQuietsItUntilTheLights)
  {
    // A developer's new run opens on its film with the last run's background still playing.
    GameApp::Soundscape sound;
    sound.StartBackground();
    const NeuronClient::VoiceId before = sound.BackgroundVoice();
    Assert::IsTrue(before != 0);
    sound.StartBackground();
    Assert::IsTrue(sound.BackgroundVoice() == before, L"Once");
    GameApp::ArrivalHearing hearing;
    hearing.filmMilliseconds = 5'000;
    sound.HearArrival(hearing);
    const NeuronClient::VoiceId first = sound.ArrivalVoicesNow().score;
    sound.BeginArrival();
    Assert::IsTrue(sound.BackgroundVoice() == 0 && sound.ArrivalVoicesNow().score == 0);
    hearing.filmMilliseconds = 0;
    sound.HearArrival(hearing);
    Assert::IsTrue(sound.ArrivalVoicesNow().score != 0 && sound.ArrivalVoicesNow().score != first, L"The new film's own score");
    sound.StartBackground();
    Assert::IsTrue(sound.BackgroundVoice() != 0 && sound.BackgroundVoice() != before, L"Again at the lights");
  }

  TEST_METHOD(EachLineOfThePremiseIsSpokenOnceAndEndsWithItsLine)
  {
    // D356: a line's voice begins on the first frame the line stands, is the same voice while it stands, and ends as it
    // fades. That frame may come late, as a launch's first frames can (D370): it still begins.
    GameApp::Soundscape sound;
    GameApp::ArrivalHearing hearing;
    sound.HearArrival(hearing);
    Assert::IsTrue(sound.ArrivalVoicesNow().premise == 0, L"Silence in the black");
    hearing.premise = {1};
    sound.HearArrival(hearing);
    const NeuronClient::VoiceId first = sound.ArrivalVoicesNow().premise;
    Assert::IsTrue(first != 0 && sound.Engine().Playing(first), L"The first line spoken as it is laid in");
    Assert::AreEqual<int>(1, sound.ArrivalVoicesNow().premiseLine);
    sound.HearArrival(hearing);
    Assert::IsTrue(sound.ArrivalVoicesNow().premise == first, L"Not begun again on the next frame");
    sound.HearArrival(hearing);
    Assert::IsTrue(sound.ArrivalVoicesNow().premise == first, L"Heard on while the line stands");

    hearing.premise = {};
    sound.HearArrival(hearing);
    Assert::IsTrue(sound.ArrivalVoicesNow().premise == 0, L"Ended as the line fades");
    hearing.premise = {1};
    sound.HearArrival(hearing);
    Assert::IsTrue(sound.ArrivalVoicesNow().premise == 0, L"A line is spoken once");

    hearing.premise = {2};
    sound.HearArrival(hearing);
    const NeuronClient::VoiceId second = sound.ArrivalVoicesNow().premise;
    Assert::IsTrue(second != 0 && second != first, L"The second line its own voice");
    const GameApp::Arrival arrival(0);
    hearing.premise = GameApp::ArrivalPremiseVoiceAt(arrival, 33'997);
    sound.HearArrival(hearing);
    Assert::IsTrue(sound.ArrivalVoicesNow().premise == 0, L"A silent interval within the crossing");
    hearing.premise = GameApp::ArrivalPremiseVoiceAt(arrival, 34'123);
    sound.HearArrival(hearing);
    const NeuronClient::VoiceId third = sound.ArrivalVoicesNow().premise;
    Assert::IsTrue(third != 0 && third != second, L"The frame crossed the onset");
    sound.HearArrival(hearing);
    Assert::IsTrue(sound.ArrivalVoicesNow().premise == third, L"No repeat on the same frame");
    sound.EndArrival();
    Assert::IsTrue(sound.ArrivalVoicesNow().premise == 0, L"Ended with the arrival");
  }

  TEST_METHOD(ALineLaidInWhileThePlayerWasAwayIsNotSpoken)
  {
    // D370: back at the game after a line was laid in, the player reads it unspoken rather than hears it behind its words.
    GameApp::Soundscape sound;
    GameApp::ArrivalHearing hearing;
    sound.HearArrival(hearing);
    sound.SetAttending(false);
    sound.SetAttending(true);
    hearing.premise = {2};
    sound.HearArrival(hearing);
    Assert::IsTrue(sound.ArrivalVoicesNow().premise == 0, L"Laid in while away");
    sound.HearArrival(hearing);
    Assert::IsTrue(sound.ArrivalVoicesNow().premise == 0, L"Nor begun on the frames after");
    hearing.premise = {};
    sound.HearArrival(hearing);
    hearing.premise = {3};
    sound.HearArrival(hearing);
    Assert::IsTrue(sound.ArrivalVoicesNow().premise != 0, L"The next line, laid in with the player there, is spoken");
  }

  TEST_METHOD(ALineBegunBeforeThePlayerLeftGoesOn)
  {
    // Held with every sound while the player is away (D329), the same voice goes on when they are back.
    GameApp::Soundscape sound;
    GameApp::ArrivalHearing hearing;
    hearing.premise = {1};
    sound.HearArrival(hearing);
    const NeuronClient::VoiceId first = sound.ArrivalVoicesNow().premise;
    Assert::IsTrue(first != 0);
    sound.SetAttending(false);
    sound.HearArrival(hearing);
    sound.SetAttending(true);
    sound.HearArrival(hearing);
    Assert::IsTrue(sound.ArrivalVoicesNow().premise == first);
    hearing.premise = {2};
    sound.HearArrival(hearing);
    Assert::IsTrue(sound.ArrivalVoicesNow().premise != 0 && sound.ArrivalVoicesNow().premise != first,
                   L"Away no longer: the next line is spoken");
  }

  TEST_METHOD(TheCharterIsSpokenOnceAndPlaysOutPastTheArrival)
  {
    // D373: Intro4.wav as the charter comes up at the lock, once, and not stopped as the arrival ends.
    GameApp::Soundscape sound;
    GameApp::ArrivalHearing hearing;
    sound.HearArrival(hearing);
    Assert::IsTrue(sound.ArrivalVoicesNow().charter == 0, L"Not before the charter");
    hearing.charter = true;
    sound.HearArrival(hearing);
    const NeuronClient::VoiceId charter = sound.ArrivalVoicesNow().charter;
    Assert::IsTrue(charter != 0 && sound.Engine().Playing(charter));
    sound.HearArrival(hearing);
    Assert::IsTrue(sound.ArrivalVoicesNow().charter == charter, L"Once");
    sound.EndArrival();
    Assert::IsTrue(sound.Engine().Playing(charter), L"Played out over the base screen");
  }

  TEST_METHOD(AShipUnderWayIsHeardOnItsThrustersOrItsDriveAndOneArrivingEndsOnTheClamps)
  {
    GameApp::Soundscape sound;
    GameApp::BaseHearing hearing;
    hearing.moves = {{11, {0.0, 0.0, 0.0}, false, false, {}}, {12, {300.0, 0.0, 0.0}, true, true, {50.0, 0.0, 0.0}}};
    sound.HearBase(hearing);
    GameApp::BaseVoices voices = sound.BaseVoicesNow();
    Assert::AreEqual(std::size_t{2}, voices.moves);
    Assert::AreEqual(std::size_t{1}, voices.thrusters, L"The one backing off");
    Assert::AreEqual(std::size_t{1}, voices.drives, L"The one coming in");

    hearing.moves[0].drive = true;  // beyond its back-off
    hearing.moves[1].drive = false; // its thrusters bring it in
    sound.HearBase(hearing);
    voices = sound.BaseVoicesNow();
    Assert::AreEqual(std::size_t{1}, voices.thrusters);
    Assert::AreEqual(std::size_t{1}, voices.drives);

    // Both done: the one leaving dies away as the map takes it; the one arriving is held by the clamps, once.
    hearing.moves.clear();
    sound.HearBase(hearing);
    sound.HearBase(hearing);
    voices = sound.BaseVoicesNow();
    Assert::AreEqual(std::size_t{0}, voices.moves);
    Assert::AreEqual(std::size_t{1}, voices.clamps);
  }

  TEST_METHOD(AStrikeIsHeardOnceAndTheViewGoneEndsWhatPlays)
  {
    GameApp::Soundscape sound;
    GameApp::BaseHearing hearing;
    hearing.strike = GameApp::HeardStrike{1'000, {100.0, 50.0, 0.0}};
    sound.HearBase(hearing);
    sound.HearBase(hearing);
    Assert::AreEqual(std::size_t{1}, sound.BaseVoicesNow().strikes, L"One strike, however many frames show it");
    hearing.strike = GameApp::HeardStrike{2'200, {100.0, 80.0, 0.0}};
    sound.HearBase(hearing);
    Assert::AreEqual(std::size_t{2}, sound.BaseVoicesNow().strikes);

    hearing.strike.reset();
    hearing.moves = {{11, {0.0, 0.0, 0.0}, true, false, {}}};
    sound.HearBase(hearing);
    sound.HearBase(std::nullopt);
    Assert::AreEqual(std::size_t{0}, sound.BaseVoicesNow().moves, L"On the map, or away, nothing of the view plays");
    Assert::AreEqual(std::size_t{0}, sound.BaseVoicesNow().clamps, L"And a ship cut off by it is not clamped");
  }
};

} // namespace GameAppTests
