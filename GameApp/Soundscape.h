#pragma once

#include "Arrival.h"
#include "AudioEngine.h"
#include "BaseStation.h"
#include "Cues.h"
#include "Settings.h"

#include <array>
#include <cstddef>
#include <cstdint>
#include <filesystem>
#include <optional>
#include <vector>

namespace GameApp
{

// The game's sounds (D328, ADR-082), WAV files the owner supplies in GameData\Audio beside the executable. A file that is
// missing or refused is silent, and named to the debugger; the game goes on without it.

/// The background, looped on the music bus from when the run begins for as long as the game runs: at the launch of a
/// restored run, and when a new run's station is brought up (D330).
inline constexpr const wchar_t* BACKGROUND_SOUND_FILE = L"Background.wav";
/// The arrival film's score (D437): played once on the music bus, in time with the film from its first frame, and gone at
/// its last cut or a skip, so that the music that enters at the lights still enters on silence.
inline constexpr const wchar_t* FILM_SCORE_SOUND_FILE = L"AmbientIntro.wav";
/// The seat's ship's main engine, looped on the effects bus and placed at its bell's exit while it burns in the arrival.
inline constexpr const wchar_t* SHIP_ENGINE_SOUND_FILE = L"ShipEngine.wav";

inline constexpr float BACKGROUND_VOLUME = 0.6f;
inline constexpr std::int64_t BACKGROUND_FADE_IN_MILLISECONDS = 2'000;
/// How long the background takes to give way to a film begun while it plays, as a run a developer begins does.
inline constexpr std::int64_t BACKGROUND_FADE_OUT_MILLISECONDS = 500;
/// The score as the owner mixed it, and under a line of the premise while its voice may speak: the owner's track and voices
/// stand within 2 LU of each other there, and at this share, -9 dB, the voice stands 8 to 11 LU over it.
inline constexpr float FILM_SCORE_VOLUME = 1.0f;
inline constexpr float FILM_SCORE_UNDER_VOICE_VOLUME = 0.35f;
inline constexpr std::int64_t FILM_SCORE_CHANGE_MILLISECONDS = 500;
inline constexpr std::int64_t FILM_SCORE_JOIN_MILLISECONDS = 100; // where it begins, or joins the film again
inline constexpr float SHIP_ENGINE_VOLUME = 1.0f;
/// The engine is heard whole out to this distance, and beyond it falls as one over the distance: 0.2 of its volume, -14
/// dB, from where the camera stands at the burn's start, some 740 m off, to whole from the last of the burn.
inline constexpr float SHIP_ENGINE_FULL_METERS = 150.0f;
/// How much of the Doppler shift X3DAudio gives the engine is heard: its pitch falls as the ship brakes toward the camera.
/// Half of it: from 1.18 times at the burn's start to 1.02 at the cut-off, where the whole shift, 1.43 to 1.06, is near
/// half an octave.
inline constexpr float SHIP_ENGINE_DOPPLER_SCALE = 0.5f;
/// How long the engine takes to come up at the arrival's start, and to die away at the cut-off.
inline constexpr std::int64_t SHIP_ENGINE_START_MILLISECONDS = 350;
inline constexpr std::int64_t SHIP_ENGINE_CUTOFF_MILLISECONDS = 350;

/// The core's low flow before the burn (D351): the little hydrogen that carries its heat off while it warms, looped at
/// the bell's exit as the engine is and as loud as the core is hot. It is the film's first sound, from 54.7 s in: distant
/// from the empty lock, several kilometres off; whole from the warm-up's shot, 30 m off the bell,
/// where it rises from -10.8 to -3.7 dB as the core warms; and -37 dB as the shot behind Command opens 1,905 m off,
/// rising to -25 dB before the engine lights at -14: near silence again before the burn.
inline constexpr const wchar_t* CORE_FLOW_SOUND_FILE = L"CoreFlow.wav";
inline constexpr float CORE_FLOW_VOLUME = 0.6f;
inline constexpr float CORE_FLOW_FULL_METERS = 40.0f;
inline constexpr std::int64_t CORE_FLOW_START_MILLISECONDS = 400;

/// The premise spoken (D356): a voice for each of its three lines, in order, played plain on the voice bus (D361) as its
/// line is laid in, and ended with the line's fade (ArrivalPremiseVoiceAt). A line whose file is not there is only read.
inline constexpr std::array<const wchar_t*, 3> PREMISE_VOICE_SOUND_FILES = {L"Intro1.wav", L"Intro2.wav", L"Intro3.wav"};
inline constexpr float PREMISE_VOICE_VOLUME = 1.0f;
/// The charter spoken (D370 as amended by D373): played once, plain on the voice bus, as the charter comes up with the
/// control at the lock, and left to play out, past the press, over the light's climb and the base screen after it.
inline constexpr const wchar_t* CHARTER_VOICE_SOUND_FILE = L"Intro4.wav";
inline constexpr float CHARTER_VOICE_VOLUME = 1.0f;

/// The ship's sounds after the cut-off (D329), placed as its engine is and shifted by half the Doppler shift: its thrusters,
/// looped from its belly while they fire; its cooldown vents, looped at its two side vents as hard as the core is still
/// hot; and the lock's clamps, once, at the lock, as it docks.
inline constexpr const wchar_t* THRUSTERS_SOUND_FILE = L"ThrusterBrake.wav";
inline constexpr const wchar_t* VENT_SOUND_FILE = L"VentHiss.wav";
inline constexpr const wchar_t* CLAMP_SOUND_FILE = L"DockClamp.wav";
inline constexpr float THRUSTERS_VOLUME = 0.7f;
inline constexpr float THRUSTERS_FULL_METERS = 60.0f;
inline constexpr std::int64_t THRUSTERS_START_MILLISECONDS = 80;
inline constexpr std::int64_t THRUSTERS_CHANGE_MILLISECONDS = 100; // from the turn's firing to the braking's
inline constexpr std::int64_t THRUSTERS_STOP_MILLISECONDS = 120;
inline constexpr float VENT_VOLUME = 0.5f;
inline constexpr float VENT_FULL_METERS = 30.0f;
inline constexpr std::int64_t VENT_START_MILLISECONDS = 400;
inline constexpr float CLAMP_VOLUME = 1.0f;
inline constexpr float CLAMP_FULL_METERS = 100.0f;
/// How long a sound of the arrival still heard takes to die away when the arrival ends.
inline constexpr std::int64_t ARRIVAL_END_MILLISECONDS = 500;

/// The world events the base view shows, placed where they are drawn (D329): a ship leaving its berth or arriving at it,
/// on its thrusters for its back-off and its drive beyond, and the clamps as one arrives; and a strike on the Shield. The
/// leaving is shown sped up, so its speed on the screen is no speed a ship has: these are heard without a Doppler shift.
inline constexpr const wchar_t* SHIP_THRUSTERS_SOUND_FILE = L"ShipThrusters.wav";
inline constexpr const wchar_t* SHIP_DRIVE_SOUND_FILE = L"ShipDrive.wav";
inline constexpr const wchar_t* BERTH_CLAMP_SOUND_FILE = L"BerthClamp.wav";
inline constexpr const wchar_t* SHIELD_STRIKE_SOUND_FILE = L"ShieldStrike.wav";
inline constexpr float SHIP_THRUSTERS_VOLUME = 0.6f;
inline constexpr float SHIP_DRIVE_VOLUME = 0.8f;
inline constexpr float BERTH_CLAMP_VOLUME = 0.8f;
inline constexpr float SHIELD_STRIKE_VOLUME = 1.0f;
/// Heard whole out to these distances: the base view stands some way off the 600 m station, and a ship is small at it.
inline constexpr float SHIP_THRUSTERS_FULL_METERS = 300.0f;
inline constexpr float SHIP_DRIVE_FULL_METERS = 400.0f;
inline constexpr float BERTH_CLAMP_FULL_METERS = 300.0f;
inline constexpr float SHIELD_STRIKE_FULL_METERS = 600.0f;
inline constexpr std::int64_t SHIP_SOUND_CHANGE_MILLISECONDS = 150; // from the thrusters to the drive, and back
inline constexpr std::int64_t SHIP_SOUND_STOP_MILLISECONDS = 300;   // as the map takes a ship, or the view goes

/// What of the base view's world events plays at a moment, for tests.
struct BaseVoices
{
  std::size_t moves = 0;     // ships leaving or arriving now heard
  std::size_t thrusters = 0; // of them, on their thrusters
  std::size_t drives = 0;    // on their drives
  std::size_t clamps = 0;    // berth clamps played so far
  std::size_t strikes = 0;   // Shield strikes played so far
};

/// The voices of the arrival's sounds at a moment, for tests: 0 where a sound does not play.
struct ArrivalVoices
{
  NeuronClient::VoiceId score = 0; // the film's (D437)
  bool scoreUnderVoice = false;    // and whether it stands down for a line of the premise
  NeuronClient::VoiceId flow = 0;  // the core's low flow, while it warms
  NeuronClient::VoiceId engine = 0;
  NeuronClient::VoiceId thrusters = 0;
  std::array<NeuronClient::VoiceId, 2> vents = {};
  bool ventsDying = false;                // docked: the vents die away on their own as the core cools
  std::size_t clamps = 0;                 // how many times the clamps have sounded in this arrival
  NeuronClient::VoiceId premise = 0;      // the premise's line now spoken (D356)
  std::uint8_t premiseLine = 0;           // which, 1 to 3
  std::array<bool, 3> premiseSpoken = {}; // by line: begun in this arrival, or missed, so never begun
  NeuronClient::VoiceId charter = 0;      // the charter spoken (D373): never stopped, it plays out
};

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

  /// A new arrival begins while the game runs, as a developer's new run does: what an arrival before it still plays dies
  /// away, and the background with it, until StartBackground.
  void BeginArrival();
  /// A frame of the arrival: the ear at its camera, the film's score, the core's flow while it warms, and the ship's engine
  /// where it burns, faded out at the cut-off.
  void HearArrival(const ArrivalHearing& _hearing);
  /// The arrival is over or set aside: what of it is still heard dies away.
  void EndArrival();
  /// The background's voice, for tests: 0 while it has not started.
  [[nodiscard]] NeuronClient::VoiceId BackgroundVoice() const noexcept
  {
    return m_backgroundVoice;
  }
  [[nodiscard]] const ArrivalVoices& ArrivalVoicesNow() const noexcept
  {
    return m_arrivalVoices;
  }

  /// A frame of the base view: its ear, its ships leaving and arriving, and a strike on its Shield; nothing while no
  /// outpost's screen is on show, or while the player is away, which ends what plays.
  void HearBase(const std::optional<BaseHearing>& _hearing);
  [[nodiscard]] BaseVoices BaseVoicesNow() const noexcept;

  /// The player's volumes and mute on the three buses (D329, D361), from the launch and on every change.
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
  NeuronClient::SoundId m_filmScore = 0;
  NeuronClient::SoundId m_coreFlow = 0;
  NeuronClient::SoundId m_shipEngine = 0;
  NeuronClient::SoundId m_thrusters = 0;
  NeuronClient::SoundId m_vent = 0;
  NeuronClient::SoundId m_clamp = 0;
  std::array<NeuronClient::SoundId, 3> m_premiseVoices = {}; // by line
  NeuronClient::SoundId m_charterVoice = 0;
  bool m_away = false; // the player has been away since the arrival's last frame: a line laid in meanwhile is missed
  ArrivalVoices m_arrivalVoices;
  bool m_clamped = false; // the clamps have sounded for this arrival's docking
  struct MoveVoices
  {
    std::uint64_t key = 0;
    NeuronClient::VoiceId thrusters = 0;
    NeuronClient::VoiceId drive = 0;
    bool arriving = false;
    std::array<double, 3> berth = {0.0, 0.0, 0.0};
  };
  NeuronClient::SoundId m_shipThrusters = 0;
  NeuronClient::SoundId m_shipDrive = 0;
  NeuronClient::SoundId m_berthClamp = 0;
  NeuronClient::SoundId m_shieldStrike = 0;
  std::vector<MoveVoices> m_moves;
  std::optional<std::int64_t> m_lastStrike; // when the last strike heard landed, on the view's clock
  std::size_t m_berthClamps = 0;
  std::size_t m_strikes = 0;
  std::array<NeuronClient::SoundId, 4> m_controlCues = {}; // by ControlCue
  std::array<NeuronClient::SoundId, 2> m_alertCues = {};   // by AlertCue
  NeuronClient::VoiceId m_backgroundVoice = 0;             // 0 until the background starts
};

} // namespace GameApp
