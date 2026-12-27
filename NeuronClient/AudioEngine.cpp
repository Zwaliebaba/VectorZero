#include "pch.h"

#include "AudioEngine.h"

#include <xaudio2.h>
#include <x3daudio.h>

#include "WavFile.h"

#include <algorithm>
#include <array>
#include <atomic>
#include <bit>
#include <chrono>
#include <cmath>
#include <condition_variable>
#include <cstddef>
#include <cstdint>
#include <filesystem>
#include <format>
#include <fstream>
#include <iterator>
#include <limits>
#include <memory>
#include <mutex>
#include <optional>
#include <stop_token>
#include <string>
#include <thread>
#include <utility>
#include <vector>

#pragma comment(lib, "xaudio2.lib")

namespace NeuronClient
{

namespace
{

using Microsoft::WRL::ComPtr;

/// The most a sound's data may hold: some 23 minutes of 48 kHz stereo float.
constexpr std::size_t MOST_SOUND_BYTES = std::size_t{512} << 20;
/// How often the engine's thread wakes while a voice fades or is placed in the world, and while nothing moves.
constexpr std::chrono::milliseconds BUSY_TICK{10};
constexpr std::chrono::milliseconds IDLE_TICK{250};
/// How long after a device is lost the engine tries to make it again, and again after each failure.
constexpr std::int64_t RETRY_MILLISECONDS = 2'000;
/// XAudio2's own pitch bounds on a voice made with the default ratio.
constexpr float LOWEST_FREQUENCY_RATIO = XAUDIO2_MIN_FREQ_RATIO;
constexpr float HIGHEST_FREQUENCY_RATIO = XAUDIO2_DEFAULT_FREQ_RATIO;
constexpr std::uint16_t MOST_PLACED_CHANNELS = 8;

[[nodiscard]] std::int64_t SteadyMilliseconds() noexcept
{
  return std::chrono::duration_cast<std::chrono::milliseconds>(std::chrono::steady_clock::now().time_since_epoch()).count();
}

void Say(const std::wstring& _line)
{
  OutputDebugStringW((L"Vector:Zero audio: " + _line + L"\n").c_str());
}

/// A voice goes by DestroyVoice, which waits for the audio thread to let it go.
struct VoiceDestroyer
{
  void operator()(IXAudio2Voice* _voice) const noexcept
  {
    _voice->DestroyVoice();
  }
};
using SourceVoice = std::unique_ptr<IXAudio2SourceVoice, VoiceDestroyer>;
using SubmixVoice = std::unique_ptr<IXAudio2SubmixVoice, VoiceDestroyer>;
using MasteringVoice = std::unique_ptr<IXAudio2MasteringVoice, VoiceDestroyer>;

/// The engine's critical error, on XAudio2's thread: the device is gone and the engine must be made again.
class EngineCallback final : public IXAudio2EngineCallback
{
public:
  void STDMETHODCALLTYPE OnProcessingPassStart() noexcept override {}
  void STDMETHODCALLTYPE OnProcessingPassEnd() noexcept override {}
  void STDMETHODCALLTYPE OnCriticalError(HRESULT _error) noexcept override
  {
    m_error.store(_error);
    m_lost.store(true);
  }

  [[nodiscard]] bool TakeLoss(HRESULT& _outError) noexcept
  {
    _outError = m_error.load();
    return m_lost.exchange(false);
  }

private:
  std::atomic<bool> m_lost = false;
  std::atomic<HRESULT> m_error = S_OK;
};

/// X3DAudio's world is left-handed; ours is right-handed, so its z is ours turned about.
[[nodiscard]] X3DAUDIO_VECTOR Mirrored(const std::array<float, 3>& _vector) noexcept
{
  return {_vector[0], _vector[1], -_vector[2]};
}

[[nodiscard]] AudioHeard Calculate(const X3DAUDIO_HANDLE _handle, std::uint32_t _outputChannels, const AudioListener& _listener,
                                   const AudioSource& _source, std::uint16_t _sourceChannels)
{
  const std::uint16_t channels = std::clamp<std::uint16_t>(_sourceChannels, 1, MOST_PLACED_CHANNELS);
  X3DAUDIO_LISTENER listener = {};
  listener.OrientFront = Mirrored(_listener.forward);
  listener.OrientTop = Mirrored(_listener.up);
  listener.Position = Mirrored(_listener.position);
  listener.Velocity = Mirrored(_listener.velocity);

  // Every channel of the sound stands at the source's point.
  std::array<float, MOST_PLACED_CHANNELS> azimuths = {};
  X3DAUDIO_EMITTER emitter = {};
  emitter.OrientFront = {0.0f, 0.0f, 1.0f};
  emitter.OrientTop = {0.0f, 1.0f, 0.0f};
  emitter.Position = Mirrored(_source.position);
  emitter.Velocity = Mirrored(_source.velocity);
  emitter.ChannelCount = channels;
  emitter.ChannelRadius = 0.0f;
  emitter.pChannelAzimuths = channels > 1 ? azimuths.data() : nullptr;
  emitter.CurveDistanceScaler = std::max(_source.fullMeters, 0.001f);
  emitter.DopplerScaler = std::max(_source.dopplerScale, 0.0f);

  AudioHeard heard;
  heard.matrix.assign(static_cast<std::size_t>(channels) * _outputChannels, 0.0f);
  X3DAUDIO_DSP_SETTINGS dsp = {};
  dsp.SrcChannelCount = channels;
  dsp.DstChannelCount = _outputChannels;
  dsp.pMatrixCoefficients = heard.matrix.data();
  X3DAudioCalculate(_handle, &listener, &emitter, X3DAUDIO_CALCULATE_MATRIX | X3DAUDIO_CALCULATE_DOPPLER | X3DAUDIO_CALCULATE_LPF_DIRECT,
                    &dsp);
  heard.frequencyRatio = dsp.DopplerFactor;
  heard.lowPassCoefficient = dsp.LPFDirectCoefficient;
  heard.distanceMeters = dsp.EmitterToListenerDistance;
  return heard;
}

/// The file at _path, whole; nothing if it cannot be read.
[[nodiscard]] std::optional<std::vector<std::byte>> ReadWhole(const std::filesystem::path& _path)
{
  std::ifstream file(_path, std::ios::binary | std::ios::ate);
  if (!file)
  {
    return std::nullopt;
  }
  const std::streamoff size = file.tellg();
  if (size < 0)
  {
    return std::nullopt;
  }
  std::vector<std::byte> bytes(static_cast<std::size_t>(size));
  file.seekg(0);
  if (!file.read(reinterpret_cast<char*>(bytes.data()), size))
  {
    return std::nullopt;
  }
  return bytes;
}

[[nodiscard]] std::wstring Wide(const std::string& _ascii)
{
  return {_ascii.begin(), _ascii.end()};
}

} // namespace

AudioHeard HearSource(const AudioListener& _listener, const AudioSource& _source, std::uint16_t _sourceChannels, std::uint32_t _speakerMask)
{
  X3DAUDIO_HANDLE handle = {};
  if (FAILED(X3DAudioInitialize(_speakerMask, X3DAUDIO_SPEED_OF_SOUND, handle)))
  {
    return {};
  }
  return Calculate(handle, static_cast<std::uint32_t>(std::popcount(_speakerMask)), _listener, _source, _sourceChannels);
}

void VolumeRamp::To(float _target, std::int64_t _nowMilliseconds, std::int64_t _durationMilliseconds) noexcept
{
  m_from = At(_nowMilliseconds);
  m_to = _target;
  m_start = _nowMilliseconds;
  m_duration = std::max<std::int64_t>(0, _durationMilliseconds);
}

void AttentionFade::Set(bool _attending, std::int64_t _nowMilliseconds) noexcept
{
  if (_attending == m_attending)
  {
    return;
  }
  m_attending = _attending;
  // From where it stands, at the whole fade's pace: a fade turned about halfway takes half the time back.
  const float from = m_ramp.At(_nowMilliseconds);
  const float to = _attending ? 1.0f : 0.0f;
  m_ramp.To(to, _nowMilliseconds,
            static_cast<std::int64_t>(std::lround(std::abs(to - from) * static_cast<float>(ATTENTION_FADE_MILLISECONDS))));
}

float VolumeRamp::At(std::int64_t _nowMilliseconds) const noexcept
{
  if (m_duration <= 0 || _nowMilliseconds >= m_start + m_duration)
  {
    return m_to;
  }
  if (_nowMilliseconds <= m_start)
  {
    return m_from;
  }
  const float share = static_cast<float>(_nowMilliseconds - m_start) / static_cast<float>(m_duration);
  return m_from + (m_to - m_from) * share;
}

std::optional<std::uint32_t> FrameReached(std::int64_t _elapsedMilliseconds, std::uint32_t _samplesPerSecond, std::size_t _frames) noexcept
{
  const std::uint64_t elapsed = _elapsedMilliseconds > 0 ? static_cast<std::uint64_t>(_elapsedMilliseconds) : 0;
  const std::uint64_t frame = elapsed * _samplesPerSecond / 1000;
  if (frame >= _frames || frame > std::numeric_limits<std::uint32_t>::max())
  {
    return std::nullopt;
  }
  return static_cast<std::uint32_t>(frame);
}

/// What the caller's thread and the engine's share, under the lock; and what only the engine's thread touches, below it.
struct AudioEngine::State
{
  enum class Stage : std::uint8_t
  {
    Pending,
    Ready,
    Failed
  };
  struct Sound
  {
    std::filesystem::path path;
    Stage stage = Stage::Pending;
    WavSound wav; // its samples stay where they are once it is ready: voices read them in place
  };
  struct Voice
  {
    VoiceId id = 0;
    SoundId sound = 0;
    AudioBus bus = AudioBus::Effects;
    bool loop = false;
    bool placed = false;
    bool stopping = false;
    AudioSource source;
    VolumeRamp ramp;
    std::int64_t fadeInMilliseconds = 0; // the fade in asked for, from when the voice starts
    std::optional<std::int64_t> firstAt; // in time with a picture: when the sound's first frame was due
    SourceVoice voice;                   // the engine's thread alone
  };

  mutable std::mutex mutex;
  std::condition_variable_any wake;
  bool poked = false;
  std::vector<std::unique_ptr<Sound>> sounds;
  std::vector<std::unique_ptr<Voice>> voices;
  VoiceId nextVoice = 1;
  AudioListener listener;
  std::array<float, AUDIO_BUS_COUNT> busVolume = {1.0f, 1.0f, 1.0f};
  AttentionFade attention;

  // The engine's thread alone.
  ComPtr<IXAudio2> engine;
  EngineCallback callback;
  MasteringVoice master;
  std::array<SubmixVoice, AUDIO_BUS_COUNT> buses;
  std::array<float, AUDIO_BUS_COUNT> busApplied = {-1.0f, -1.0f, -1.0f};
  float masterApplied = -1.0f;
  bool running = true; // the engine as last started or stopped
  X3DAUDIO_HANDLE x3d = {};
  std::uint32_t outputChannels = 0;
  bool active = false;
  bool everMade = false;
  std::int64_t retryAt = 0;

  [[nodiscard]] Voice* Find(VoiceId _id) const noexcept
  {
    const auto found = std::ranges::find_if(voices, [_id](const std::unique_ptr<Voice>& _voice) { return _voice->id == _id; });
    return found == voices.end() ? nullptr : found->get();
  }

  void Poke()
  {
    poked = true;
    wake.notify_one();
  }

  /// Makes the device, the buses and X3DAudio; false, and nothing made, on any failure.
  bool Make()
  {
    if (const HRESULT made = XAudio2Create(engine.ReleaseAndGetAddressOf(), 0, XAUDIO2_DEFAULT_PROCESSOR); FAILED(made))
    {
      Say(std::format(L"XAudio2 could not be started (0x{:08X}); the game is silent", static_cast<std::uint32_t>(made)));
      engine.Reset();
      return false;
    }
    static_cast<void>(engine->RegisterForCallbacks(&callback));
    IXAudio2MasteringVoice* masterVoice = nullptr;
    if (const HRESULT made = engine->CreateMasteringVoice(&masterVoice, XAUDIO2_DEFAULT_CHANNELS, XAUDIO2_DEFAULT_SAMPLERATE, 0, nullptr,
                                                          nullptr, AudioCategory_GameEffects);
        FAILED(made))
    {
      Say(std::format(L"there is no sound device (0x{:08X}); the game is silent", static_cast<std::uint32_t>(made)));
      Unmake();
      return false;
    }
    master.reset(masterVoice);
    XAUDIO2_VOICE_DETAILS details = {};
    master->GetVoiceDetails(&details);
    DWORD channelMask = 0;
    if (FAILED(master->GetChannelMask(&channelMask)) || FAILED(X3DAudioInitialize(channelMask, X3DAUDIO_SPEED_OF_SOUND, x3d)))
    {
      Say(L"X3DAudio could not be started; the game is silent");
      Unmake();
      return false;
    }
    outputChannels = details.InputChannels;
    for (SubmixVoice& bus : buses)
    {
      IXAudio2SubmixVoice* submix = nullptr;
      if (FAILED(engine->CreateSubmixVoice(&submix, details.InputChannels, details.InputSampleRate)))
      {
        Say(L"a bus could not be made; the game is silent");
        Unmake();
        return false;
      }
      bus.reset(submix);
    }
    busApplied.fill(-1.0f);
    masterApplied = -1.0f;
    running = true; // a new engine runs from its making
    active = true;
    everMade = true;
    Say(std::format(L"XAudio2 on {} channels at {} Hz", details.InputChannels, details.InputSampleRate));
    return true;
  }

  /// Lets the buses, the device and the engine go. Every source voice must have gone first.
  void Unmake() noexcept
  {
    active = false;
    for (SubmixVoice& bus : buses)
    {
      bus.reset();
    }
    master.reset();
    if (engine != nullptr)
    {
      engine->UnregisterForCallbacks(&callback);
      engine.Reset();
    }
  }

  /// Reads the next sound still pending, outside the lock. False when none is.
  bool LoadOne()
  {
    std::filesystem::path path;
    std::size_t index = 0;
    {
      const std::scoped_lock lock(mutex);
      const auto pending =
        std::ranges::find_if(sounds, [](const std::unique_ptr<Sound>& _sound) { return _sound->stage == Stage::Pending; });
      if (pending == sounds.end())
      {
        return false;
      }
      index = static_cast<std::size_t>(std::distance(sounds.begin(), pending));
      path = (*pending)->path;
    }
    WavSound wav;
    std::optional<std::string> fault;
    if (const std::optional<std::vector<std::byte>> bytes = ReadWhole(path); bytes.has_value())
    {
      fault = DecodeWav(*bytes, MOST_SOUND_BYTES, wav);
    }
    else
    {
      fault = "it could not be read";
    }
    if (fault.has_value())
    {
      Say(std::format(L"{} is silent: {}", path.wstring(), Wide(*fault)));
    }
    const std::scoped_lock lock(mutex);
    sounds[index]->wav = std::move(wav);
    sounds[index]->stage = fault.has_value() ? Stage::Failed : Stage::Ready;
    return true;
  }

  /// Makes and starts _voice's source voice. False when it cannot be, and the voice is to end.
  bool Begin(Voice& _voice, const WavSound& _wav, std::int64_t _nowMilliseconds)
  {
    std::uint32_t firstFrame = 0;
    if (_voice.firstAt.has_value())
    {
      const std::optional<std::uint32_t> reached = FrameReached(_nowMilliseconds - *_voice.firstAt, _wav.samplesPerSecond, _wav.Frames());
      if (!reached.has_value())
      {
        return false;
      }
      firstFrame = *reached;
    }
    WAVEFORMATEX format = {};
    format.wFormatTag = _wav.formatTag;
    format.nChannels = _wav.channels;
    format.nSamplesPerSec = _wav.samplesPerSecond;
    format.nAvgBytesPerSec = _wav.samplesPerSecond * _wav.blockBytes;
    format.nBlockAlign = _wav.blockBytes;
    format.wBitsPerSample = _wav.bitsPerSample;
    XAUDIO2_SEND_DESCRIPTOR send = {0, buses[static_cast<std::size_t>(_voice.bus)].get()};
    const XAUDIO2_VOICE_SENDS sends = {1, &send};
    IXAudio2SourceVoice* source = nullptr;
    if (FAILED(engine->CreateSourceVoice(&source, &format, _voice.placed ? XAUDIO2_VOICE_USEFILTER : 0, XAUDIO2_DEFAULT_FREQ_RATIO, nullptr,
                                         &sends, nullptr)))
    {
      Say(L"a voice could not be made for its sound's format");
      return false;
    }
    _voice.voice.reset(source);
    XAUDIO2_BUFFER buffer = {};
    buffer.Flags = XAUDIO2_END_OF_STREAM;
    buffer.AudioBytes = static_cast<UINT32>(_wav.samples.size());
    buffer.pAudioData = reinterpret_cast<const BYTE*>(_wav.samples.data());
    buffer.PlayBegin = firstFrame;
    buffer.LoopCount = _voice.loop ? XAUDIO2_LOOP_INFINITE : 0;
    if (FAILED(source->SubmitSourceBuffer(&buffer)))
    {
      Say(L"a voice's sound could not be queued");
      return false;
    }
    // The fade in runs from the moment it is heard, not from when it was asked for.
    const float volume = _voice.ramp.Target();
    _voice.ramp = VolumeRamp(_voice.fadeInMilliseconds > 0 ? 0.0f : volume);
    _voice.ramp.To(volume, _nowMilliseconds, _voice.fadeInMilliseconds);
    Apply(_voice, _nowMilliseconds);
    return SUCCEEDED(source->Start(0));
  }

  /// Sets a playing voice's volume, and if it is placed, how it is heard.
  void Apply(Voice& _voice, std::int64_t _nowMilliseconds)
  {
    IXAudio2SourceVoice& source = *_voice.voice;
    static_cast<void>(source.SetVolume(_voice.ramp.At(_nowMilliseconds)));
    if (!_voice.placed)
    {
      return;
    }
    XAUDIO2_VOICE_DETAILS details = {};
    source.GetVoiceDetails(&details);
    const AudioHeard heard = Calculate(x3d, outputChannels, listener, _voice.source, static_cast<std::uint16_t>(details.InputChannels));
    static_cast<void>(source.SetOutputMatrix(buses[static_cast<std::size_t>(AudioBus::Effects)].get(),
                                             std::min<UINT32>(details.InputChannels, MOST_PLACED_CHANNELS), outputChannels,
                                             heard.matrix.data()));
    static_cast<void>(source.SetFrequencyRatio(std::clamp(heard.frequencyRatio, LOWEST_FREQUENCY_RATIO, HIGHEST_FREQUENCY_RATIO)));
    const XAUDIO2_FILTER_PARAMETERS filter = {
      LowPassFilter, std::min(XAUDIO2_MAX_FILTER_FREQUENCY, 2.0f * std::sin(X3DAUDIO_PI / 6.0f * heard.lowPassCoefficient)), 1.0f};
    static_cast<void>(source.SetFilterParameters(&filter));
  }

  /// One voice's pass, under the lock: begun once its sound is read, moved and faded while it plays, and handed to
  /// _outEnded once it is over. False when it is over; _inOutBusy is set while it fades or is placed.
  bool Pass(Voice& _voice, std::int64_t _nowMilliseconds, std::vector<SourceVoice>& _outEnded, bool& _inOutBusy)
  {
    const bool faded = _voice.stopping && _voice.ramp.Settled(_nowMilliseconds);
    const Sound* sound = _voice.sound >= 1 && _voice.sound <= sounds.size() ? sounds[_voice.sound - 1].get() : nullptr;
    // Without a device a looping voice, or one in time with a picture, waits for one to be made again; a sound played once
    // is lost, and so is every voice on a machine that never had a device.
    const bool lost = !active && (!(_voice.loop || _voice.firstAt.has_value()) || !everMade);
    if (faded || lost || sound == nullptr || sound->stage == Stage::Failed)
    {
      _outEnded.push_back(std::move(_voice.voice));
      return false;
    }
    if (!active || sound->stage == Stage::Pending)
    {
      return true;
    }
    if (_voice.voice == nullptr)
    {
      if (!Begin(_voice, sound->wav, _nowMilliseconds))
      {
        _outEnded.push_back(std::move(_voice.voice));
        return false;
      }
    }
    else
    {
      XAUDIO2_VOICE_STATE state = {};
      _voice.voice->GetState(&state, XAUDIO2_VOICE_NOSAMPLESPLAYED);
      if (state.BuffersQueued == 0)
      {
        _outEnded.push_back(std::move(_voice.voice));
        return false;
      }
      Apply(_voice, _nowMilliseconds);
    }
    _inOutBusy = _inOutBusy || _voice.placed || !_voice.ramp.Settled(_nowMilliseconds);
    return true;
  }

  /// A pass over every voice, under the lock: each begun, moved, faded or ended. Voices that end go to _outEnded, to be
  /// destroyed outside the lock. True while anything fades or is placed, and the next pass should come soon.
  bool Tick(std::int64_t _nowMilliseconds, std::vector<SourceVoice>& _outEnded)
  {
    if (active)
    {
      for (std::size_t bus = 0; bus < buses.size(); ++bus)
      {
        if (busApplied[bus] != busVolume[bus])
        {
          static_cast<void>(buses[bus]->SetVolume(busVolume[bus]));
          busApplied[bus] = busVolume[bus];
        }
      }
      // The quiet on losing attention: the mix fades on the mastering voice, and the engine stops once it is out, so every
      // voice, the background's too, holds its place until it runs again.
      if (const float mix = attention.Volume(_nowMilliseconds); mix != masterApplied)
      {
        static_cast<void>(master->SetVolume(mix));
        masterApplied = mix;
      }
      if (const bool run = attention.Running(_nowMilliseconds); run != running)
      {
        if (run)
        {
          // The picture ran on through the quiet, so a voice in time with it is begun again where the picture now is.
          for (const std::unique_ptr<Voice>& voice : voices)
          {
            if (voice->firstAt.has_value() && voice->voice != nullptr)
            {
              _outEnded.push_back(std::move(voice->voice));
            }
          }
          static_cast<void>(engine->StartEngine());
        }
        else
        {
          engine->StopEngine();
        }
        running = run;
      }
    }
    bool busy = false;
    static_cast<void>(
      std::erase_if(voices, [&](const std::unique_ptr<Voice>& _voice) { return !Pass(*_voice, _nowMilliseconds, _outEnded, busy); }));
    return busy || !attention.Settled(_nowMilliseconds);
  }
};

AudioEngine::AudioEngine()
  : m_state(std::make_unique<State>())
{
}

// The thread goes first, asked to stop and joined, and then the state it used.
AudioEngine::~AudioEngine() = default;

void AudioEngine::Start()
{
  if (!m_thread.joinable())
  {
    m_thread = std::jthread([this](const std::stop_token& _stop) { Run(_stop); });
  }
}

SoundId AudioEngine::Load(const std::filesystem::path& _path)
{
  State& state = *m_state;
  const std::scoped_lock lock(state.mutex);
  auto sound = std::make_unique<State::Sound>();
  sound->path = _path;
  state.sounds.push_back(std::move(sound));
  state.Poke();
  return static_cast<SoundId>(state.sounds.size());
}

VoiceId AudioEngine::Play(SoundId _sound, AudioBus _bus, float _volume, bool _loop, std::int64_t _fadeMilliseconds)
{
  State& state = *m_state;
  const std::scoped_lock lock(state.mutex);
  auto voice = std::make_unique<State::Voice>();
  voice->id = state.nextVoice++;
  voice->sound = _sound;
  voice->bus = _bus;
  voice->loop = _loop;
  voice->ramp = VolumeRamp(_volume);
  voice->fadeInMilliseconds = _fadeMilliseconds;
  const VoiceId id = voice->id;
  state.voices.push_back(std::move(voice));
  state.Poke();
  return id;
}

VoiceId AudioEngine::PlayInTime(SoundId _sound, AudioBus _bus, float _volume, std::int64_t _elapsedMilliseconds,
                                std::int64_t _fadeMilliseconds)
{
  const std::int64_t firstAt = SteadyMilliseconds() - _elapsedMilliseconds;
  State& state = *m_state;
  const std::scoped_lock lock(state.mutex);
  auto voice = std::make_unique<State::Voice>();
  voice->id = state.nextVoice++;
  voice->sound = _sound;
  voice->bus = _bus;
  voice->ramp = VolumeRamp(_volume);
  voice->fadeInMilliseconds = _fadeMilliseconds;
  voice->firstAt = firstAt;
  const VoiceId id = voice->id;
  state.voices.push_back(std::move(voice));
  state.Poke();
  return id;
}

VoiceId AudioEngine::PlayAt(SoundId _sound, const AudioSource& _source, float _volume, bool _loop, std::int64_t _fadeMilliseconds)
{
  const VoiceId id = Play(_sound, AudioBus::Effects, _volume, _loop, _fadeMilliseconds);
  State& state = *m_state;
  const std::scoped_lock lock(state.mutex);
  if (State::Voice* voice = state.Find(id); voice != nullptr)
  {
    voice->placed = true;
    voice->source = _source;
  }
  return id;
}

void AudioEngine::Place(VoiceId _voice, const AudioSource& _source)
{
  State& state = *m_state;
  const std::scoped_lock lock(state.mutex);
  if (State::Voice* voice = state.Find(_voice); voice != nullptr && voice->placed)
  {
    voice->source = _source;
    state.Poke();
  }
}

void AudioEngine::SetVolume(VoiceId _voice, float _volume, std::int64_t _fadeMilliseconds)
{
  State& state = *m_state;
  const std::scoped_lock lock(state.mutex);
  if (State::Voice* voice = state.Find(_voice); voice != nullptr && !voice->stopping && voice->ramp.Target() != _volume)
  {
    voice->ramp.To(_volume, SteadyMilliseconds(), _fadeMilliseconds);
    state.Poke();
  }
}

void AudioEngine::Stop(VoiceId _voice, std::int64_t _fadeMilliseconds)
{
  State& state = *m_state;
  const std::scoped_lock lock(state.mutex);
  if (State::Voice* voice = state.Find(_voice); voice != nullptr && !voice->stopping)
  {
    voice->stopping = true;
    voice->ramp.To(0.0f, SteadyMilliseconds(), _fadeMilliseconds);
    state.Poke();
  }
}

bool AudioEngine::Playing(VoiceId _voice) const
{
  const State& state = *m_state;
  const std::scoped_lock lock(state.mutex);
  return state.Find(_voice) != nullptr;
}

void AudioEngine::SetListener(const AudioListener& _listener)
{
  State& state = *m_state;
  const std::scoped_lock lock(state.mutex);
  state.listener = _listener;
}

void AudioEngine::SetBusVolume(AudioBus _bus, float _volume)
{
  State& state = *m_state;
  const std::scoped_lock lock(state.mutex);
  state.busVolume[static_cast<std::size_t>(_bus)] = _volume;
  state.Poke();
}

void AudioEngine::SetAttending(bool _attending)
{
  State& state = *m_state;
  const std::scoped_lock lock(state.mutex);
  if (state.attention.Attending() != _attending)
  {
    state.attention.Set(_attending, SteadyMilliseconds());
    state.Poke();
  }
}

float AudioEngine::BusVolume(AudioBus _bus) const
{
  const State& state = *m_state;
  const std::scoped_lock lock(state.mutex);
  return state.busVolume[static_cast<std::size_t>(_bus)];
}

bool AudioEngine::Attending() const
{
  const State& state = *m_state;
  const std::scoped_lock lock(state.mutex);
  return state.attention.Attending();
}

void AudioEngine::Run(const std::stop_token& _stop)
{
  // XAudio2 reaches the device through COM, so the engine's thread joins the free-threaded apartment for its life; no
  // other thread's apartment is touched.
  const HRESULT apartment = CoInitializeEx(nullptr, COINIT_MULTITHREADED);
  State& state = *m_state;
  static_cast<void>(state.Make());
  std::vector<SourceVoice> ended;
  while (!_stop.stop_requested())
  {
    while (state.LoadOne())
    {
    }
    const std::int64_t now = SteadyMilliseconds();
    HRESULT error = S_OK;
    if (state.callback.TakeLoss(error))
    {
      Say(std::format(L"the sound device was lost (0x{:08X}); it is made again", static_cast<std::uint32_t>(error)));
      {
        const std::scoped_lock lock(state.mutex);
        for (const std::unique_ptr<State::Voice>& voice : state.voices)
        {
          ended.push_back(std::move(voice->voice));
        }
        state.active = false;
      }
      ended.clear();
      state.Unmake();
      state.retryAt = now + RETRY_MILLISECONDS;
    }
    if (!state.active && state.everMade && now >= state.retryAt && !state.Make())
    {
      state.retryAt = now + RETRY_MILLISECONDS;
    }
    bool busy = false;
    {
      const std::scoped_lock lock(state.mutex);
      busy = state.Tick(now, ended);
    }
    // DestroyVoice waits for the audio thread, so voices are let go outside the lock: the caller's thread is never held.
    ended.clear();
    std::unique_lock lock(state.mutex);
    static_cast<void>(state.wake.wait_for(lock, _stop, busy ? BUSY_TICK : IDLE_TICK, [&state] { return state.poked; }));
    state.poked = false;
  }
  {
    const std::scoped_lock lock(state.mutex);
    for (const std::unique_ptr<State::Voice>& voice : state.voices)
    {
      ended.push_back(std::move(voice->voice));
    }
  }
  ended.clear();
  state.Unmake();
  if (SUCCEEDED(apartment))
  {
    CoUninitialize();
  }
}

} // namespace NeuronClient
