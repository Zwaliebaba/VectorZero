#include "pch.h"

#include "AudioEngine.h"

#include <chrono>
#include <cmath>
#include <cstdint>
#include <optional>
#include <thread>

using namespace Microsoft::VisualStudio::CppUnitTestFramework;

namespace NeuronClientTests
{

namespace
{

/// X3DAudio's speed of sound, X3DAUDIO_SPEED_OF_SOUND, in metres a second.
constexpr double SPEED_OF_SOUND = 343.5;

/// A listener at the origin, looking down -Z with +Y up, as the renderer's camera unturned.
[[nodiscard]] NeuronClient::AudioListener Listener()
{
  return {};
}

[[nodiscard]] NeuronClient::AudioSource SourceAt(float _x, float _y, float _z, float _fullMeters = 1.0f)
{
  NeuronClient::AudioSource source;
  source.position = {_x, _y, _z};
  source.fullMeters = _fullMeters;
  return source;
}

/// The loudness of a stereo matrix of one channel: both speakers' gains together.
[[nodiscard]] double Loudness(const NeuronClient::AudioHeard& _heard)
{
  return std::hypot(static_cast<double>(_heard.matrix[0]), static_cast<double>(_heard.matrix[1]));
}

} // namespace

// ADR-082: how a placed sound is heard, through X3DAudio as the engine calls it, in the world's right-handed metres.
TEST_CLASS(HearSourceTests)
{
public:
  TEST_METHOD(ASoundToTheListenersRightIsHeardOnTheRight)
  {
    // The world is right-handed and X3DAudio's left-handed: a turned axis would swap the ears.
    const NeuronClient::AudioHeard right =
      NeuronClient::HearSource(Listener(), SourceAt(10.0f, 0.0f, 0.0f), 1, NeuronClient::AUDIO_SPEAKERS_STEREO);
    Assert::AreEqual<std::size_t>(2, right.matrix.size());
    Assert::IsTrue(right.matrix[1] > 2.0f * right.matrix[0], L"Right louder than left");
    const NeuronClient::AudioHeard left =
      NeuronClient::HearSource(Listener(), SourceAt(-10.0f, 0.0f, 0.0f), 1, NeuronClient::AUDIO_SPEAKERS_STEREO);
    Assert::IsTrue(left.matrix[0] > 2.0f * left.matrix[1], L"Left louder than right");
    const NeuronClient::AudioHeard ahead =
      NeuronClient::HearSource(Listener(), SourceAt(0.0f, 0.0f, -10.0f), 1, NeuronClient::AUDIO_SPEAKERS_STEREO);
    Assert::AreEqual(ahead.matrix[0], ahead.matrix[1], 1e-4f, L"Ahead: both alike");
  }

  TEST_METHOD(TheListenerTurnedTowardASoundHearsItAhead)
  {
    // Turned to look down +X with +Y up, a sound at +X is ahead, and one at +Z is on the right, as the right hand gives it.
    NeuronClient::AudioListener turned;
    turned.forward = {1.0f, 0.0f, 0.0f};
    const NeuronClient::AudioHeard ahead =
      NeuronClient::HearSource(turned, SourceAt(10.0f, 0.0f, 0.0f), 1, NeuronClient::AUDIO_SPEAKERS_STEREO);
    Assert::AreEqual(ahead.matrix[0], ahead.matrix[1], 1e-4f);
    const NeuronClient::AudioHeard right =
      NeuronClient::HearSource(turned, SourceAt(0.0f, 0.0f, 10.0f), 1, NeuronClient::AUDIO_SPEAKERS_STEREO);
    Assert::IsTrue(right.matrix[1] > 2.0f * right.matrix[0]);
  }

  TEST_METHOD(BeyondItsFullDistanceASoundFallsAsOneOverTheDistanceAndIsDulled)
  {
    const NeuronClient::AudioHeard inside =
      NeuronClient::HearSource(Listener(), SourceAt(0.0f, 0.0f, -50.0f, 100.0f), 1, NeuronClient::AUDIO_SPEAKERS_STEREO);
    const NeuronClient::AudioHeard full =
      NeuronClient::HearSource(Listener(), SourceAt(0.0f, 0.0f, -100.0f, 100.0f), 1, NeuronClient::AUDIO_SPEAKERS_STEREO);
    const NeuronClient::AudioHeard twice =
      NeuronClient::HearSource(Listener(), SourceAt(0.0f, 0.0f, -200.0f, 100.0f), 1, NeuronClient::AUDIO_SPEAKERS_STEREO);
    const NeuronClient::AudioHeard distant =
      NeuronClient::HearSource(Listener(), SourceAt(0.0f, 0.0f, -800.0f, 100.0f), 1, NeuronClient::AUDIO_SPEAKERS_STEREO);
    Assert::AreEqual(Loudness(inside), Loudness(full), 1e-4, L"Whole within the full distance");
    Assert::AreEqual(0.5, Loudness(twice) / Loudness(full), 0.01);
    Assert::AreEqual(0.125, Loudness(distant) / Loudness(full), 0.01);
    Assert::AreEqual(800.0f, distant.distanceMeters, 1e-3f);
    Assert::IsTrue(distant.lowPassCoefficient < inside.lowPassCoefficient, L"Duller distant off");
  }

  TEST_METHOD(ASoundComingTowardTheListenerIsRaisedAndGoingAwayLowered)
  {
    // A tenth of the speed of sound toward the listener raises the pitch by 1 / (1 - 0.1); away, by 1 / (1 + 0.1).
    NeuronClient::AudioSource coming = SourceAt(0.0f, 0.0f, -100.0f);
    coming.velocity = {0.0f, 0.0f, static_cast<float>(SPEED_OF_SOUND / 10.0)};
    Assert::AreEqual(
      1.0 / 0.9, static_cast<double>(NeuronClient::HearSource(Listener(), coming, 1, NeuronClient::AUDIO_SPEAKERS_STEREO).frequencyRatio),
      1e-3);
    NeuronClient::AudioSource going = coming;
    going.velocity[2] = -going.velocity[2];
    Assert::AreEqual(
      1.0 / 1.1, static_cast<double>(NeuronClient::HearSource(Listener(), going, 1, NeuronClient::AUDIO_SPEAKERS_STEREO).frequencyRatio),
      1e-3);
    // Half the shift heard: as if at half the speed.
    coming.dopplerScale = 0.5f;
    Assert::AreEqual(
      1.0 / 0.95, static_cast<double>(NeuronClient::HearSource(Listener(), coming, 1, NeuronClient::AUDIO_SPEAKERS_STEREO).frequencyRatio),
      1e-3);
    coming.dopplerScale = 0.0f;
    Assert::AreEqual(1.0f, NeuronClient::HearSource(Listener(), coming, 1, NeuronClient::AUDIO_SPEAKERS_STEREO).frequencyRatio, 1e-6f);
  }

  TEST_METHOD(EveryChannelOfAStereoSoundStandsAtItsPoint)
  {
    // A stereo file placed in the world is heard from its point, both its channels panned alike.
    const NeuronClient::AudioHeard heard =
      NeuronClient::HearSource(Listener(), SourceAt(10.0f, 0.0f, 0.0f), 2, NeuronClient::AUDIO_SPEAKERS_STEREO);
    Assert::AreEqual<std::size_t>(4, heard.matrix.size());
    // SetOutputMatrix's order: the gain from source channel s to output d is at d * sources + s.
    Assert::AreEqual(heard.matrix[0], heard.matrix[1], 1e-5f, L"Both channels alike to the left speaker");
    Assert::AreEqual(heard.matrix[2], heard.matrix[3], 1e-5f, L"And to the right");
    Assert::IsTrue(heard.matrix[2] > 2.0f * heard.matrix[0]);
  }
};

// ADR-082: a volume's fade, on the caller's clock.
TEST_CLASS(VolumeRampTests)
{
public:
  TEST_METHOD(AFadeRunsInAStraightLineAndHoldsAtItsTarget)
  {
    NeuronClient::VolumeRamp ramp(0.0f);
    ramp.To(1.0f, 1'000, 400);
    Assert::AreEqual(0.0f, ramp.At(1'000));
    Assert::AreEqual(0.25f, ramp.At(1'100), 1e-6f);
    Assert::AreEqual(0.75f, ramp.At(1'300), 1e-6f);
    Assert::AreEqual(1.0f, ramp.At(1'400));
    Assert::AreEqual(1.0f, ramp.At(9'000));
    Assert::IsFalse(ramp.Settled(1'399));
    Assert::IsTrue(ramp.Settled(1'400));
  }

  TEST_METHOD(AFadeTurnedMidwayRunsOnFromWhereItStands)
  {
    NeuronClient::VolumeRamp ramp(1.0f);
    ramp.To(0.0f, 0, 1'000);
    ramp.To(1.0f, 500, 100);
    Assert::AreEqual(0.5f, ramp.At(500), 1e-6f);
    Assert::AreEqual(0.75f, ramp.At(550), 1e-6f);
    Assert::AreEqual(1.0f, ramp.Target());
  }

  TEST_METHOD(AFadeOfNoTimeIsAtItsTargetAtOnce)
  {
    NeuronClient::VolumeRamp ramp(0.3f);
    ramp.To(0.8f, 50, 0);
    Assert::AreEqual(0.8f, ramp.At(50));
    Assert::IsTrue(ramp.Settled(50));
  }
};

// ADR-082: the engine takes every call whether or not it has a device. CI's runners may have none.
// D329: the game falls quiet when it loses the player's attention, on an injected clock in milliseconds.
TEST_CLASS(AttentionFadeTests)
{
public:
  TEST_METHOD(LosingAttentionFadesOutOverHalfASecondAndThenStops)
  {
    NeuronClient::AttentionFade fade;
    Assert::AreEqual(1.0f, fade.Volume(0));
    fade.Set(false, 1'000);
    Assert::AreEqual(1.0f, fade.Volume(1'000));
    Assert::AreEqual(0.5f, fade.Volume(1'250), 1e-4f);
    Assert::IsTrue(fade.Running(1'499), L"It runs while it fades, so that the fade is heard");
    Assert::AreEqual(0.0f, fade.Volume(1'500));
    Assert::IsFalse(fade.Running(1'500), L"Out, the engine stops and every voice holds its place");
    Assert::IsFalse(fade.Running(60'000));
  }

  TEST_METHOD(ComingBackRunsAtOnceAndFadesIn)
  {
    NeuronClient::AttentionFade fade;
    fade.Set(false, 0);
    fade.Set(true, 10'000);
    Assert::IsTrue(fade.Running(10'000));
    Assert::AreEqual(0.0f, fade.Volume(10'000));
    Assert::AreEqual(0.5f, fade.Volume(10'250), 1e-4f);
    Assert::AreEqual(1.0f, fade.Volume(10'500));
    Assert::IsTrue(fade.Settled(10'500));
  }

  TEST_METHOD(AReturnMidwayTurnsTheFadeAboutFromWhereItStands)
  {
    NeuronClient::AttentionFade fade;
    fade.Set(false, 0);
    fade.Set(true, 100); // at 0.8
    Assert::AreEqual(0.8f, fade.Volume(100), 1e-4f);
    Assert::AreEqual(1.0f, fade.Volume(200), 1e-4f, L"A fifth of the way back takes a fifth of the time");
    Assert::IsTrue(fade.Running(150));
  }

  TEST_METHOD(TheSameAttentionTwiceChangesNothing)
  {
    NeuronClient::AttentionFade fade;
    fade.Set(false, 0);
    fade.Set(false, 400);
    Assert::AreEqual(0.0f, fade.Volume(500), L"The fade began at 0, not again at 400");
  }

  TEST_METHOD(TheEngineTakesTheAttentionAndTheBusesBeforeItStarts)
  {
    NeuronClient::AudioEngine engine;
    Assert::IsTrue(engine.Attending());
    engine.SetAttending(false);
    Assert::IsFalse(engine.Attending());
    engine.SetBusVolume(NeuronClient::AudioBus::Music, 0.36f);
    Assert::AreEqual(0.36f, engine.BusVolume(NeuronClient::AudioBus::Music));
    Assert::AreEqual(1.0f, engine.BusVolume(NeuronClient::AudioBus::Effects));
    engine.SetBusVolume(NeuronClient::AudioBus::Voice, 0.25f);
    Assert::AreEqual(0.25f, engine.BusVolume(NeuronClient::AudioBus::Voice), L"The voice a bus of its own (D361)");
    Assert::AreEqual(0.36f, engine.BusVolume(NeuronClient::AudioBus::Music));
  }
};

TEST_CLASS(AudioEngineTests)
{
public:
  TEST_METHOD(ASoundInTimeWithAPictureIsJoinedWhereThePictureIs)
  {
    // Two seconds at 48,000 Hz: from its first frame, from the middle, to its last frame, and not once it is over.
    Assert::IsTrue(NeuronClient::FrameReached(0, 48'000, 96'000) == std::optional<std::uint32_t>{0});
    Assert::IsTrue(NeuronClient::FrameReached(-20, 48'000, 96'000) == std::optional<std::uint32_t>{0});
    Assert::IsTrue(NeuronClient::FrameReached(1'500, 48'000, 96'000) == std::optional<std::uint32_t>{72'000});
    Assert::IsTrue(NeuronClient::FrameReached(1'999, 48'000, 96'000) == std::optional<std::uint32_t>{95'952});
    Assert::IsFalse(NeuronClient::FrameReached(2'000, 48'000, 96'000).has_value());
    Assert::IsFalse(NeuronClient::FrameReached(0, 48'000, 0).has_value());
  }

  TEST_METHOD(AnEngineNeverStartedTakesEveryCall)
  {
    NeuronClient::AudioEngine engine;
    const NeuronClient::SoundId sound = engine.Load(L"AnEngineNeverStartedTakesEveryCall.wav");
    Assert::AreEqual<NeuronClient::SoundId>(1, sound);
    const NeuronClient::VoiceId first = engine.Play(sound, NeuronClient::AudioBus::Music, 0.5f, true, 100);
    const NeuronClient::VoiceId second = engine.PlayAt(sound, NeuronClient::AudioSource{}, 1.0f, false);
    Assert::IsTrue(first != 0 && second != 0 && first != second);
    const NeuronClient::VoiceId third = engine.PlayInTime(sound, NeuronClient::AudioBus::Music, 1.0f, 5'000, 100);
    Assert::IsTrue(third > second && engine.Playing(third));
    engine.Place(second, NeuronClient::AudioSource{});
    engine.SetVolume(first, 0.2f, 50);
    engine.SetListener(NeuronClient::AudioListener{});
    engine.SetBusVolume(NeuronClient::AudioBus::Effects, 0.5f);
    engine.Stop(first);
    Assert::IsFalse(engine.Playing(0));
  }

  TEST_METHOD(AVoiceOfASoundThatCannotBeReadEnds)
  {
    // With a device or without one, a voice of a missing file ends, and the engine's thread is joined as it goes.
    NeuronClient::AudioEngine engine;
    const NeuronClient::SoundId sound = engine.Load(L"AVoiceOfASoundThatCannotBeReadEnds\\Missing.wav");
    const NeuronClient::VoiceId voice = engine.Play(sound, NeuronClient::AudioBus::Effects, 1.0f, true);
    engine.Start();
    Assert::IsTrue(voice != 0);
    const auto until = std::chrono::steady_clock::now() + std::chrono::seconds(10);
    while (engine.Playing(voice) && std::chrono::steady_clock::now() < until)
    {
      std::this_thread::sleep_for(std::chrono::milliseconds(5));
    }
    Assert::IsFalse(engine.Playing(voice));
  }
};

} // namespace NeuronClientTests
