#pragma once

#include <array>
#include <cstddef>
#include <cstdint>
#include <filesystem>
#include <memory>
#include <optional>
#include <stop_token>
#include <thread>
#include <vector>

namespace NeuronClient
{

// The game's sound, through XAudio2 and X3DAudio (ADR-082). Sounds are WAV files (WavFile.h), played on one of two
// buses, music and effects, each a submix with its own volume. A voice plays a sound once or loops it, fades in, out and
// between volumes, and is either heard as it is or placed in the world, where X3DAudio pans it, quietens it with
// distance, dulls it with a low-pass filter and shifts its pitch by its speed against the listener's.
//
// Every XAudio2 call is made on the engine's own thread: the device is made there, files are read and decoded there,
// voices are made, moved and destroyed there. The caller's thread only says what it wants, under a lock, and is never
// held by the device, a file or a voice's end. A machine with no sound device is silent: every call is taken and does
// nothing. A device lost while playing (a headset unplugged) is made again on the default device, and every looping voice
// starts again from its beginning; a sound played once is not, unless it keeps time with a picture (PlayInTime).

/// A sound the engine knows, by the order it was loaded, from 1; 0 is none.
using SoundId = std::uint32_t;
/// A voice the engine plays, from 1; 0 is none. An id is never reused.
using VoiceId = std::uint32_t;

/// Where a voice is mixed: each bus has the player's volume of its own.
enum class AudioBus : std::uint8_t
{
  Music,
  Effects,
  Voice // the spoken word
};
inline constexpr std::size_t AUDIO_BUS_COUNT = 3;

/// The front left and front right speakers, the mask of a stereo output.
inline constexpr std::uint32_t AUDIO_SPEAKERS_STEREO = 0x3;

/// The listener, in the world's metres: right-handed, +Y up, as the renderer's world is. Forward and up are unit length
/// and square to each other; velocity is metres a second.
struct AudioListener
{
  std::array<float, 3> position = {0.0f, 0.0f, 0.0f};
  std::array<float, 3> forward = {0.0f, 0.0f, -1.0f};
  std::array<float, 3> up = {0.0f, 1.0f, 0.0f};
  std::array<float, 3> velocity = {0.0f, 0.0f, 0.0f};
};

/// A voice placed in the world. Out to fullMeters it is heard at its whole volume; beyond, its amplitude falls as one over
/// the distance (X3DAudio's inverse square law) and it is dulled. dopplerScale scales its pitch shift, 0 for none.
struct AudioSource
{
  std::array<float, 3> position = {0.0f, 0.0f, 0.0f};
  std::array<float, 3> velocity = {0.0f, 0.0f, 0.0f};
  float fullMeters = 1.0f;
  float dopplerScale = 1.0f;
};

/// How a source is heard by a listener: what X3DAudio makes of it.
struct AudioHeard
{
  std::vector<float> matrix;       // source channels × output channels, as IXAudio2Voice::SetOutputMatrix takes them
  float frequencyRatio = 1.0f;     // the Doppler shift, times the voice's pitch
  float lowPassCoefficient = 1.0f; // X3DAudio's direct-path coefficient: 1 is undulled
  float distanceMeters = 0.0f;
};

/// How _source, of _sourceChannels channels all at its point, is heard by _listener through speakers of _speakerMask.
[[nodiscard]] AudioHeard HearSource(const AudioListener& _listener, const AudioSource& _source, std::uint16_t _sourceChannels,
                                    std::uint32_t _speakerMask);

/// A volume that moves in a straight line to a target over a time, on the caller's clock in milliseconds.
class VolumeRamp
{
public:
  explicit VolumeRamp(float _level = 0.0f) noexcept
    : m_from(_level),
      m_to(_level)
  {
  }

  /// From wherever it stands at _nowMilliseconds to _target over _durationMilliseconds; at once when that is 0 or less.
  void To(float _target, std::int64_t _nowMilliseconds, std::int64_t _durationMilliseconds) noexcept;
  [[nodiscard]] float At(std::int64_t _nowMilliseconds) const noexcept;
  [[nodiscard]] bool Settled(std::int64_t _nowMilliseconds) const noexcept
  {
    return _nowMilliseconds >= m_start + m_duration;
  }
  [[nodiscard]] float Target() const noexcept
  {
    return m_to;
  }

private:
  float m_from = 0.0f;
  float m_to = 0.0f;
  std::int64_t m_start = 0;
  std::int64_t m_duration = 0;
};

/// How long the game's sound takes to fall quiet when it loses the player's attention, and to come back (D329).
inline constexpr std::int64_t ATTENTION_FADE_MILLISECONDS = 500;

/// The quiet on losing the player's attention (D329), on the caller's clock in milliseconds: the whole mix fades out over
/// ATTENTION_FADE_MILLISECONDS, and once it is out the engine stops, so that every voice holds its place; back, it runs
/// again from there and fades in. A change midway turns the fade about from where it stands.
class AttentionFade
{
public:
  void Set(bool _attending, std::int64_t _nowMilliseconds) noexcept;
  [[nodiscard]] bool Attending() const noexcept
  {
    return m_attending;
  }
  /// The mix's volume, 0 to 1.
  [[nodiscard]] float Volume(std::int64_t _nowMilliseconds) const noexcept
  {
    return m_ramp.At(_nowMilliseconds);
  }
  /// Whether the engine runs: false once the fade out is over, true again the moment attention returns.
  [[nodiscard]] bool Running(std::int64_t _nowMilliseconds) const noexcept
  {
    return m_attending || !m_ramp.Settled(_nowMilliseconds);
  }
  [[nodiscard]] bool Settled(std::int64_t _nowMilliseconds) const noexcept
  {
    return m_ramp.Settled(_nowMilliseconds);
  }

private:
  bool m_attending = true;
  VolumeRamp m_ramp{1.0f};
};

/// The frame a sound of _frames frames at _samplesPerSecond has reached _elapsedMilliseconds after its first: 0 before
/// it, and nothing once the sound is over.
[[nodiscard]] std::optional<std::uint32_t> FrameReached(std::int64_t _elapsedMilliseconds, std::uint32_t _samplesPerSecond,
                                                        std::size_t _frames) noexcept;

/// The engine: the device, the buses and every voice, on a thread of its own.
class AudioEngine
{
public:
  AudioEngine();
  ~AudioEngine();
  AudioEngine(const AudioEngine&) = delete;
  AudioEngine& operator=(const AudioEngine&) = delete;
  AudioEngine(AudioEngine&&) = delete;
  AudioEngine& operator=(AudioEngine&&) = delete;

  /// Starts the engine's thread, which makes the device on the default output and then reads the sounds loaded and plays
  /// the voices asked for meanwhile. It returns at once; until the engine is started, nothing is heard.
  void Start();

  /// The WAV file at _path, read and decoded on the engine's thread. A file that cannot be read or is refused is named
  /// to the debugger, and every voice of it is silent.
  [[nodiscard]] SoundId Load(const std::filesystem::path& _path);

  /// Plays _sound on _bus, as it is, at _volume, faded in over _fadeMilliseconds; looping until it is stopped, or once.
  VoiceId Play(SoundId _sound, AudioBus _bus, float _volume, bool _loop, std::int64_t _fadeMilliseconds = 0);
  /// Plays _sound once on _bus, as it is, in time with a picture that is _elapsedMilliseconds past the sound's first frame.
  /// It keeps that time: begun late, after a quiet on losing attention or on a device made again, it joins where the
  /// picture then is, faded in over _fadeMilliseconds, and ends if the picture is past its end.
  VoiceId PlayInTime(SoundId _sound, AudioBus _bus, float _volume, std::int64_t _elapsedMilliseconds, std::int64_t _fadeMilliseconds = 0);
  /// Plays _sound on the effects bus, placed in the world at _source.
  VoiceId PlayAt(SoundId _sound, const AudioSource& _source, float _volume, bool _loop, std::int64_t _fadeMilliseconds = 0);
  /// Moves a placed voice. Nothing for a voice that is not placed, or has ended.
  void Place(VoiceId _voice, const AudioSource& _source);
  /// Takes a voice's volume to _volume over _fadeMilliseconds.
  void SetVolume(VoiceId _voice, float _volume, std::int64_t _fadeMilliseconds = 0);
  /// Fades a voice out over _fadeMilliseconds, and ends it.
  void Stop(VoiceId _voice, std::int64_t _fadeMilliseconds = 0);
  /// Whether a voice is still playing or fading: false once it has ended, been stopped and faded, or was never played.
  [[nodiscard]] bool Playing(VoiceId _voice) const;

  void SetListener(const AudioListener& _listener);
  void SetBusVolume(AudioBus _bus, float _volume);
  /// Whether the game has the player's attention (D329): without it, every sound fades out and holds where it is.
  void SetAttending(bool _attending);
  /// What was last asked of a bus's volume and of the attention, for tests.
  [[nodiscard]] float BusVolume(AudioBus _bus) const;
  [[nodiscard]] bool Attending() const;

private:
  struct State;
  void Run(const std::stop_token& _stop);

  std::unique_ptr<State> m_state;
  std::jthread m_thread; // after the state, so that it is joined before the state goes
};

} // namespace NeuronClient
