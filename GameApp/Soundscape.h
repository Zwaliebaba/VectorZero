#pragma once

#include "Arrival.h"
#include "AudioEngine.h"
#include "Cues.h"
#include "Settings.h"

#include <array>
#include <cstdint>
#include <filesystem>

namespace GameApp
{

// The game's sounds (D328, ADR-082), WAV files the owner supplies in GameData\Audio beside the executable. A file that is
// missing or refused is silent, and named to the debugger; the game goes on without it.

/// The background, looped on the music bus from when the run begins for as long as the game runs: at the launch of a
/// restored run, and when a new run's station is brought up (D330).
inline constexpr const wchar_t* BACKGROUND_SOUND_FILE = L"Background.wav";
/// The seat's ship's main engine, looped on the effects bus and placed at its bell's exit while it burns in the arrival.
inline constexpr const wchar_t* SHIP_ENGINE_SOUND_FILE = L"ShipEngine.wav";

inline constexpr float BACKGROUND_VOLUME = 0.6f;
inline constexpr std::int64_t BACKGROUND_FADE_IN_MILLISECONDS = 2'000;
inline constexpr float SHIP_ENGINE_VOLUME = 1.0f;
/// The engine is heard whole out to this distance, and beyond it falls as one over the distance: 0.2 of its volume, -14
/// dB, from where the camera stands at the burn's start, some 740 m off, to whole from the last of the burn.
inline constexpr float SHIP_ENGINE_FULL_METERS = 150.0f;
/// How much of the Doppler shift X3DAudio gives the engine is heard: its pitch falls as the ship brakes toward the camera.
/// Half of it: from 1.18 times at the burn's start to 1.02 at the cut-off, where the whole shift, 1.43 to 1.06, is near
/// half an octave.
inline constexpr float SHIP_ENGINE_DOPPLER_SCALE = 0.5f;
/// How long the engine takes to come up at the arrival's start, and to die away at the cut-off.
inline constexpr std::int64_t SHIP_ENGINE_START_MILLISECONDS = 600;
inline constexpr std::int64_t SHIP_ENGINE_CUTOFF_MILLISECONDS = 800;

/// What the player hears: the engine's thread and the sounds the client plays on it. It reads nothing of the run and
/// holds no order, so nothing of it reaches the save, the logs or the wire.
class Soundscape
{
public:
  /// Starts the engine and reads the sounds from _audioFolder. It returns at once: the device is made and the files read
  /// on the engine's thread.
  void Start(const std::filesystem::path& _audioFolder);
  /// The run has begun: the background starts, once.
  void StartBackground();

  /// A frame of the arrival: the ear at its camera, and the ship's engine where it burns, faded out at the cut-off.
  void HearArrival(const ArrivalHearing& _hearing);
  /// The arrival is over or set aside: its engine dies away if it still burns.
  void EndArrival();

  /// The player's volumes and mute on the two buses (D329), from the launch and on every change.
  void Apply(const Settings& _settings);
  /// Whether the game has the player's attention: without it, all sound fades out and holds (D329).
  void SetAttending(bool _attending);
  /// One frame's cues, plain on the effects bus.
  void Play(const CuePlay& _cues);

  [[nodiscard]] const NeuronClient::AudioEngine& Engine() const noexcept
  {
    return m_engine;
  }

private:
  NeuronClient::AudioEngine m_engine;
  NeuronClient::SoundId m_background = 0;
  NeuronClient::SoundId m_shipEngine = 0;
  NeuronClient::VoiceId m_shipEngineVoice = 0;
  std::array<NeuronClient::SoundId, 4> m_controlCues = {}; // by ControlCue
  std::array<NeuronClient::SoundId, 2> m_alertCues = {};   // by AlertCue
  bool m_backgroundStarted = false;
};

} // namespace GameApp
