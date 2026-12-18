#include "pch.h"

#include "Soundscape.h"

#include <array>
#include <cstddef>
#include <filesystem>

namespace GameApp
{

namespace
{

[[nodiscard]] std::array<float, 3> Single(const std::array<double, 3>& _vector) noexcept
{
  return {static_cast<float>(_vector[0]), static_cast<float>(_vector[1]), static_cast<float>(_vector[2])};
}

} // namespace

void Soundscape::Start(const std::filesystem::path& _audioFolder)
{
  m_background = m_engine.Load(_audioFolder / BACKGROUND_SOUND_FILE);
  m_shipEngine = m_engine.Load(_audioFolder / SHIP_ENGINE_SOUND_FILE);
  m_thrusters = m_engine.Load(_audioFolder / THRUSTERS_SOUND_FILE);
  m_vent = m_engine.Load(_audioFolder / VENT_SOUND_FILE);
  m_clamp = m_engine.Load(_audioFolder / CLAMP_SOUND_FILE);
  m_controlCues = {m_engine.Load(_audioFolder / ORDER_SOUND_FILE), m_engine.Load(_audioFolder / PANEL_OPEN_SOUND_FILE),
                   m_engine.Load(_audioFolder / PANEL_CLOSE_SOUND_FILE), m_engine.Load(_audioFolder / PRESS_SOUND_FILE)};
  m_alertCues = {m_engine.Load(_audioFolder / REPORT_SOUND_FILE), m_engine.Load(_audioFolder / THREAT_SOUND_FILE)};
  m_engine.Start();
}

void Soundscape::StartBackground()
{
  if (m_backgroundStarted)
  {
    return;
  }
  m_backgroundStarted = true;
  static_cast<void>(m_engine.Play(m_background, NeuronClient::AudioBus::Music, BACKGROUND_VOLUME, true, BACKGROUND_FADE_IN_MILLISECONDS));
}

void Soundscape::HearArrival(const ArrivalHearing& _hearing)
{
  m_engine.SetListener({Single(_hearing.ear), Single(_hearing.earForward), Single(_hearing.earUp), {0.0f, 0.0f, 0.0f}});
  ArrivalVoices& voices = m_arrivalVoices;
  const auto stop = [this](NeuronClient::VoiceId& _voice, std::int64_t _fadeMilliseconds)
  {
    if (_voice != 0)
    {
      m_engine.Stop(_voice, _fadeMilliseconds);
      _voice = 0;
    }
  };

  // The main engine, while it burns.
  const NeuronClient::AudioSource engine = {Single(_hearing.engine), Single(_hearing.engineVelocity), SHIP_ENGINE_FULL_METERS,
                                            SHIP_ENGINE_DOPPLER_SCALE};
  if (_hearing.burn <= 0.0f)
  {
    stop(voices.engine, SHIP_ENGINE_CUTOFF_MILLISECONDS);
  }
  else if (voices.engine == 0)
  {
    voices.engine = m_engine.PlayAt(m_shipEngine, engine, SHIP_ENGINE_VOLUME * _hearing.burn, true, SHIP_ENGINE_START_MILLISECONDS);
  }
  else
  {
    m_engine.Place(voices.engine, engine);
  }

  // The thrusters, from the cut-off to the lock: whole for the turn, less for the braking after it.
  const NeuronClient::AudioSource thrusters = {Single(_hearing.thrusters), Single(_hearing.thrustersVelocity), THRUSTERS_FULL_METERS,
                                               SHIP_ENGINE_DOPPLER_SCALE};
  if (_hearing.thrust <= 0.0f)
  {
    stop(voices.thrusters, THRUSTERS_STOP_MILLISECONDS);
  }
  else if (voices.thrusters == 0)
  {
    voices.thrusters = m_engine.PlayAt(m_thrusters, thrusters, THRUSTERS_VOLUME * _hearing.thrust, true, THRUSTERS_START_MILLISECONDS);
  }
  else
  {
    m_engine.Place(voices.thrusters, thrusters);
    m_engine.SetVolume(voices.thrusters, THRUSTERS_VOLUME * _hearing.thrust, THRUSTERS_CHANGE_MILLISECONDS);
  }

  // The vents, from the cut-off as hard as the core is hot. Docked, the screen rests and draws no more frames, so the
  // vents are told once to die away over the time the core takes to go cold: the heat falls in a straight line, as the fade.
  for (std::size_t side = 0; side < voices.vents.size(); ++side)
  {
    NeuronClient::VoiceId& vent = voices.vents[side];
    const NeuronClient::AudioSource source = {Single(_hearing.vents[side]), Single(_hearing.ventsVelocity), VENT_FULL_METERS,
                                              SHIP_ENGINE_DOPPLER_SCALE};
    if (_hearing.vent <= 0.0f)
    {
      stop(vent, ARRIVAL_END_MILLISECONDS);
    }
    else if (vent == 0)
    {
      vent = m_engine.PlayAt(m_vent, source, VENT_VOLUME * _hearing.vent, true, VENT_START_MILLISECONDS);
    }
    else
    {
      m_engine.Place(vent, source);
      if (!_hearing.docked)
      {
        m_engine.SetVolume(vent, VENT_VOLUME * _hearing.vent);
      }
      else if (!voices.ventsDying)
      {
        m_engine.Stop(vent, _hearing.ventColdInMilliseconds);
      }
    }
  }
  voices.ventsDying = voices.ventsDying || (_hearing.docked && voices.vents[0] != 0);

  // The clamps, once, as the ship docks on its course.
  if (_hearing.docked && !m_clamped)
  {
    static_cast<void>(m_engine.PlayAt(m_clamp, {Single(_hearing.lock), {0.0f, 0.0f, 0.0f}, CLAMP_FULL_METERS, 0.0f}, CLAMP_VOLUME, false));
    ++voices.clamps;
  }
  m_clamped = _hearing.docked;
}

void Soundscape::Apply(const Settings& _settings)
{
  m_engine.SetBusVolume(NeuronClient::AudioBus::Music, BusVolume(_settings.musicPercent, _settings.muted));
  m_engine.SetBusVolume(NeuronClient::AudioBus::Effects, BusVolume(_settings.effectsPercent, _settings.muted));
}

void Soundscape::SetAttending(bool _attending)
{
  m_engine.SetAttending(_attending);
}

void Soundscape::Play(const CuePlay& _cues)
{
  if (_cues.control.has_value())
  {
    static_cast<void>(
      m_engine.Play(m_controlCues[static_cast<std::size_t>(*_cues.control)], NeuronClient::AudioBus::Effects, CONTROL_CUE_VOLUME, false));
  }
  if (_cues.alert.has_value())
  {
    static_cast<void>(
      m_engine.Play(m_alertCues[static_cast<std::size_t>(*_cues.alert)], NeuronClient::AudioBus::Effects, ALERT_CUE_VOLUME, false));
  }
}

void Soundscape::EndArrival()
{
  ArrivalVoices& voices = m_arrivalVoices;
  if (voices.engine != 0)
  {
    m_engine.Stop(voices.engine, SHIP_ENGINE_CUTOFF_MILLISECONDS);
  }
  for (const NeuronClient::VoiceId voice : {voices.thrusters, voices.vents[0], voices.vents[1]})
  {
    if (voice != 0)
    {
      m_engine.Stop(voice, ARRIVAL_END_MILLISECONDS);
    }
  }
  voices = ArrivalVoices{};
  m_clamped = false;
}

} // namespace GameApp
