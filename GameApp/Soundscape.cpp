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
  if (_hearing.burn <= 0.0f)
  {
    EndArrival();
    return;
  }
  const NeuronClient::AudioSource source = {Single(_hearing.engine), Single(_hearing.engineVelocity), SHIP_ENGINE_FULL_METERS,
                                            SHIP_ENGINE_DOPPLER_SCALE};
  if (m_shipEngineVoice == 0)
  {
    m_shipEngineVoice = m_engine.PlayAt(m_shipEngine, source, SHIP_ENGINE_VOLUME * _hearing.burn, true, SHIP_ENGINE_START_MILLISECONDS);
    return;
  }
  m_engine.Place(m_shipEngineVoice, source);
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
  if (m_shipEngineVoice != 0)
  {
    m_engine.Stop(m_shipEngineVoice, SHIP_ENGINE_CUTOFF_MILLISECONDS);
    m_shipEngineVoice = 0;
  }
}

} // namespace GameApp
