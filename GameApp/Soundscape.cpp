#include "pch.h"

#include "Soundscape.h"

#include <algorithm>
#include <array>
#include <cstddef>
#include <filesystem>
#include <iterator>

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
  m_filmScore = m_engine.Load(_audioFolder / FILM_SCORE_SOUND_FILE);
  m_coreFlow = m_engine.Load(_audioFolder / CORE_FLOW_SOUND_FILE);
  m_shipEngine = m_engine.Load(_audioFolder / SHIP_ENGINE_SOUND_FILE);
  m_thrusters = m_engine.Load(_audioFolder / THRUSTERS_SOUND_FILE);
  m_vent = m_engine.Load(_audioFolder / VENT_SOUND_FILE);
  m_clamp = m_engine.Load(_audioFolder / CLAMP_SOUND_FILE);
  for (std::size_t line = 0; line < m_premiseVoices.size(); ++line)
  {
    m_premiseVoices[line] = m_engine.Load(_audioFolder / PREMISE_VOICE_SOUND_FILES[line]);
  }
  m_charterVoice = m_engine.Load(_audioFolder / CHARTER_VOICE_SOUND_FILE);
  m_shipThrusters = m_engine.Load(_audioFolder / SHIP_THRUSTERS_SOUND_FILE);
  m_shipDrive = m_engine.Load(_audioFolder / SHIP_DRIVE_SOUND_FILE);
  m_berthClamp = m_engine.Load(_audioFolder / BERTH_CLAMP_SOUND_FILE);
  m_shieldStrike = m_engine.Load(_audioFolder / SHIELD_STRIKE_SOUND_FILE);
  m_controlCues = {m_engine.Load(_audioFolder / ORDER_SOUND_FILE), m_engine.Load(_audioFolder / PANEL_OPEN_SOUND_FILE),
                   m_engine.Load(_audioFolder / PANEL_CLOSE_SOUND_FILE), m_engine.Load(_audioFolder / PRESS_SOUND_FILE)};
  m_alertCues = {m_engine.Load(_audioFolder / REPORT_SOUND_FILE), m_engine.Load(_audioFolder / THREAT_SOUND_FILE)};
  m_engine.Start();
}

void Soundscape::StartBackground()
{
  if (m_backgroundVoice == 0)
  {
    m_backgroundVoice =
      m_engine.Play(m_background, NeuronClient::AudioBus::Music, BACKGROUND_VOLUME, true, BACKGROUND_FADE_IN_MILLISECONDS);
  }
}

void Soundscape::BeginArrival()
{
  EndArrival();
  if (m_backgroundVoice != 0)
  {
    m_engine.Stop(m_backgroundVoice, BACKGROUND_FADE_OUT_MILLISECONDS);
    m_backgroundVoice = 0;
  }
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

  // The core's low flow, while it warms: as loud as the core is hot, and gone under the engine as that comes up.
  const NeuronClient::AudioSource flow = {Single(_hearing.engine), Single(_hearing.engineVelocity), CORE_FLOW_FULL_METERS,
                                          SHIP_ENGINE_DOPPLER_SCALE};
  if (_hearing.warming <= 0.0f)
  {
    stop(voices.flow, SHIP_ENGINE_START_MILLISECONDS);
  }
  else if (voices.flow == 0)
  {
    voices.flow = m_engine.PlayAt(m_coreFlow, flow, CORE_FLOW_VOLUME * _hearing.warming, true, CORE_FLOW_START_MILLISECONDS);
  }
  else
  {
    m_engine.Place(voices.flow, flow);
    m_engine.SetVolume(voices.flow, CORE_FLOW_VOLUME * _hearing.warming);
  }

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
  // Leave space between the two full attitude pushes for the much smaller braking jets.
  const float thrustGain = THRUSTERS_VOLUME * _hearing.thrust * _hearing.thrust;
  const NeuronClient::AudioSource thrusters = {Single(_hearing.thrusters), Single(_hearing.thrustersVelocity), THRUSTERS_FULL_METERS,
                                               SHIP_ENGINE_DOPPLER_SCALE};
  if (_hearing.thrust <= 0.0f)
  {
    stop(voices.thrusters, THRUSTERS_STOP_MILLISECONDS);
  }
  else if (voices.thrusters == 0)
  {
    voices.thrusters = m_engine.PlayAt(m_thrusters, thrusters, thrustGain, true, THRUSTERS_START_MILLISECONDS);
  }
  else
  {
    m_engine.Place(voices.thrusters, thrusters);
    m_engine.SetVolume(voices.thrusters, thrustGain, THRUSTERS_CHANGE_MILLISECONDS);
  }

  // Let the initial release recede faster than the heat, leaving the latch clear. After the last cut the
  // screen can rest, so the remaining tail must also be able to fade without another frame.
  const float ventGain = VENT_VOLUME * _hearing.vent * _hearing.vent;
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
      vent = m_engine.PlayAt(m_vent, source, ventGain, true, VENT_START_MILLISECONDS);
    }
    else
    {
      m_engine.Place(vent, source);
      if (!_hearing.docked)
      {
        m_engine.SetVolume(vent, ventGain);
      }
      else if (!voices.ventsDying)
      {
        m_engine.Stop(vent, _hearing.ventColdInMilliseconds);
      }
    }
  }
  voices.ventsDying = voices.ventsDying || (_hearing.docked && voices.vents[0] != 0);

  // The premise spoken (D356): a line's voice begins on the first frame the line stands, once, and dies away with the
  // line's fade, or at once on a skip. A frame late, as a launch's first frames can be, it still begins (D370).
  const ArrivalPremiseVoice& premise = _hearing.premise;
  if (voices.premiseLine != premise.line)
  {
    stop(voices.premise, ARRIVAL_LINE_FADE_MILLISECONDS);
    voices.premiseLine = 0;
  }
  const bool premiseLine = premise.line >= 1 && premise.line <= m_premiseVoices.size();
  // Back from away, a line laid in meanwhile is read unspoken rather than heard behind its words; one begun before the
  // player left was held with every sound, and goes on.
  if (m_away && premiseLine && voices.premiseLine != premise.line)
  {
    voices.premiseSpoken[premise.line - 1u] = true;
  }
  m_away = m_away && !m_engine.Attending();
  if (premiseLine && voices.premise == 0)
  {
    const std::size_t index = premise.line - 1u;
    if (!voices.premiseSpoken[index])
    {
      voices.premiseSpoken[index] = true;
      voices.premiseLine = premise.line;
      voices.premise = m_engine.Play(m_premiseVoices[index], NeuronClient::AudioBus::Voice, PREMISE_VOICE_VOLUME, false);
    }
  }

  // The film's score (D437), in time with the film while it runs, and standing down while a line's voice may speak.
  const bool underVoice = voices.premise != 0;
  const float scoreVolume = underVoice ? FILM_SCORE_UNDER_VOICE_VOLUME : FILM_SCORE_VOLUME;
  if (!_hearing.filmMilliseconds.has_value())
  {
    stop(voices.score, ARRIVAL_END_MILLISECONDS);
  }
  else if (voices.score == 0)
  {
    voices.score = m_engine.PlayInTime(m_filmScore, NeuronClient::AudioBus::Music, scoreVolume, *_hearing.filmMilliseconds,
                                       FILM_SCORE_JOIN_MILLISECONDS);
  }
  else if (voices.scoreUnderVoice != underVoice)
  {
    m_engine.SetVolume(voices.score, scoreVolume, FILM_SCORE_CHANGE_MILLISECONDS);
  }
  voices.scoreUnderVoice = underVoice;

  // The charter spoken (D373): once, as it comes up at the lock, and left to play out.
  if (_hearing.charter && voices.charter == 0)
  {
    voices.charter = m_engine.Play(m_charterVoice, NeuronClient::AudioBus::Voice, CHARTER_VOICE_VOLUME, false);
  }

  // The clamps, once, as the ship docks on its course.
  if (_hearing.docked && !m_clamped)
  {
    static_cast<void>(m_engine.PlayAt(m_clamp, {Single(_hearing.lock), {0.0f, 0.0f, 0.0f}, CLAMP_FULL_METERS, 0.0f}, CLAMP_VOLUME, false));
    ++voices.clamps;
  }
  m_clamped = _hearing.docked;
}

void Soundscape::HearBase(const std::optional<BaseHearing>& _hearing)
{
  const auto stop = [this](NeuronClient::VoiceId& _voice, std::int64_t _fadeMilliseconds)
  {
    if (_voice != 0)
    {
      m_engine.Stop(_voice, _fadeMilliseconds);
      _voice = 0;
    }
  };
  const auto still = [](const std::array<double, 3>& _place, float _fullMeters)
  { return NeuronClient::AudioSource{Single(_place), {0.0f, 0.0f, 0.0f}, _fullMeters, 0.0f}; };
  if (!_hearing.has_value())
  {
    for (MoveVoices& move : m_moves)
    {
      stop(move.thrusters, SHIP_SOUND_STOP_MILLISECONDS);
      stop(move.drive, SHIP_SOUND_STOP_MILLISECONDS);
    }
    m_moves.clear();
    return;
  }
  const BaseHearing& hearing = *_hearing;
  m_engine.SetListener({Single(hearing.ear), Single(hearing.earForward), Single(hearing.earUp), {0.0f, 0.0f, 0.0f}});

  // Each ship under way, on its thrusters or its drive, from where it is drawn.
  for (const HeardShipMove& heard : hearing.moves)
  {
    auto found = std::ranges::find(m_moves, heard.key, &MoveVoices::key);
    if (found == m_moves.end())
    {
      m_moves.push_back({heard.key, 0, 0, heard.arriving, heard.berth});
      found = std::prev(m_moves.end());
    }
    MoveVoices& move = *found;
    NeuronClient::VoiceId& playing = heard.drive ? move.drive : move.thrusters;
    stop(heard.drive ? move.thrusters : move.drive, SHIP_SOUND_CHANGE_MILLISECONDS);
    const NeuronClient::AudioSource source = still(heard.place, heard.drive ? SHIP_DRIVE_FULL_METERS : SHIP_THRUSTERS_FULL_METERS);
    if (playing == 0)
    {
      playing = m_engine.PlayAt(heard.drive ? m_shipDrive : m_shipThrusters, source,
                                heard.drive ? SHIP_DRIVE_VOLUME : SHIP_THRUSTERS_VOLUME, true, SHIP_SOUND_CHANGE_MILLISECONDS);
    }
    else
    {
      m_engine.Place(playing, source);
    }
  }
  // A move over: a ship gone to the map dies away; one at its berth is held by the clamps.
  std::erase_if(m_moves,
                [&](MoveVoices& _move)
                {
                  if (std::ranges::contains(hearing.moves, _move.key, &HeardShipMove::key))
                  {
                    return false;
                  }
                  stop(_move.thrusters, SHIP_SOUND_STOP_MILLISECONDS);
                  stop(_move.drive, SHIP_SOUND_STOP_MILLISECONDS);
                  if (_move.arriving)
                  {
                    static_cast<void>(
                      m_engine.PlayAt(m_berthClamp, still(_move.berth, BERTH_CLAMP_FULL_METERS), BERTH_CLAMP_VOLUME, false));
                    ++m_berthClamps;
                  }
                  return true;
                });

  // A strike on the Shield, once, where it landed.
  if (hearing.strike.has_value() && hearing.strike->atMilliseconds != m_lastStrike)
  {
    m_lastStrike = hearing.strike->atMilliseconds;
    static_cast<void>(
      m_engine.PlayAt(m_shieldStrike, still(hearing.strike->place, SHIELD_STRIKE_FULL_METERS), SHIELD_STRIKE_VOLUME, false));
    ++m_strikes;
  }
}

BaseVoices Soundscape::BaseVoicesNow() const noexcept
{
  BaseVoices voices;
  voices.moves = m_moves.size();
  for (const MoveVoices& move : m_moves)
  {
    if (move.thrusters != 0)
    {
      ++voices.thrusters;
    }
    if (move.drive != 0)
    {
      ++voices.drives;
    }
  }
  voices.clamps = m_berthClamps;
  voices.strikes = m_strikes;
  return voices;
}

void Soundscape::Apply(const Settings& _settings)
{
  m_engine.SetBusVolume(NeuronClient::AudioBus::Music, BusVolume(_settings.musicPercent, _settings.muted));
  m_engine.SetBusVolume(NeuronClient::AudioBus::Effects, BusVolume(_settings.effectsPercent, _settings.muted));
  m_engine.SetBusVolume(NeuronClient::AudioBus::Voice, BusVolume(_settings.voicePercent, _settings.muted));
}

void Soundscape::SetAttending(bool _attending)
{
  m_engine.SetAttending(_attending);
  m_away = m_away || !_attending;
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
  for (const NeuronClient::VoiceId voice : {voices.score, voices.flow, voices.thrusters, voices.vents[0], voices.vents[1], voices.premise})
  {
    if (voice != 0)
    {
      m_engine.Stop(voice, ARRIVAL_END_MILLISECONDS);
    }
  }
  // The station's voice is not stopped: it was begun at the press, and plays out over the base screen (D370).
  voices = ArrivalVoices{};
  m_clamped = false;
}

} // namespace GameApp
