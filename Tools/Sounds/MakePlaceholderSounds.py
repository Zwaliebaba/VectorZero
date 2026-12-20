"""Writes GameData/Audio's placeholder sounds (ADR-082): stand-ins, made here by arithmetic, until the owner supplies the
game's own WAV files under the same names. None of it is third-party.

usage: python3 Tools/Sounds/MakePlaceholderSounds.py

  Background.wav   24 s, stereo, 22,050 Hz, 16-bit: a slow pad on A, detuned between the ears, under a soft hiss.
  ShipEngine.wav   4 s, mono, 44,100 Hz, 16-bit: a rumble and a roar with the hum and the whine of the turbopumps,
                   with enough above 200 Hz to be heard on a tablet's speakers.

The interface's, the reports' and the alerts' cues (D329, GameApp/Cues.h), each mono, 44,100 Hz, 16-bit, played once:

  UiPress.wav         40 ms: a soft tick, a control activated.
  OrderConfirmed.wav  220 ms: two notes rising a fourth, E5 to A5, an order sent.
  PanelOpen.wav       150 ms: a breath of noise rising, a sheet opened.
  PanelClose.wav      120 ms: the same falling, a sheet closed.
  Report.wav          450 ms: a soft bell on G5 and C6, a card arrived.
  Threat.wav          900 ms: a low two-tone pulse, three times, a raid, an assault or a store losing its output.

The arrival's sounds after the cut-off (D329, ADR-082), each mono, 44,100 Hz, 16-bit, placed at the ship or the lock:

  ThrusterBrake.wav   2 s, looped: the thrusters' hiss, fluttering as they pulse, while they turn the ship and brake it.
  VentHiss.wav        3 s, looped: the cooldown's hydrogen let out through the side vents, a thin steady hiss.
  DockClamp.wav       1.2 s, played once: the hull meeting the lock, and the clamps latching after it.

The world events the base view shows (D329, ADR-082), each mono, 44,100 Hz, 16-bit, placed where they are drawn:

  ShipThrusters.wav   1 s, looped: a ship's thrusters as it backs off its berth or comes into it, short puffs.
  ShipDrive.wav       2 s, looped: a ship's drive as it leaves or arrives, a low roar with a hum.
  BerthClamp.wav      0.6 s, played once: a ship arriving held at its berth.
  ShieldStrike.wav    1 s, played once: a raider's fire on the Shield, a crack and the field's falling ring.

The core's low flow before the burn (D351, ADR-082), mono, 44,100 Hz, 16-bit, placed at the bell's exit:

  CoreFlow.wav        4 s, looped: the little hydrogen through the warming core, a soft low breath over the turbopumps'
                      hum at 30 Hz, two thirds of what they turn at for the burn.

It is made last, so that the files before it are the bytes they were.

The background, the engine and the five other loops loop without a seam: every tone makes a whole number of cycles in the file, and the noise is folded so that its last
samples run into its first. The noise is seeded, so the files are the same bytes at every run. It needs numpy.
"""

import struct
import sys
from pathlib import Path

import numpy

ROOT = Path(__file__).resolve().parents[2]
OUT = ROOT / 'GameData' / 'Audio'
SEED = 20261217


def Tone(_frames, _rate, _cyclesPerLoop, _phase=0.0):
  """A sine of a whole number of cycles over the loop, so that it joins itself."""
  time = numpy.arange(_frames) / _frames
  return numpy.sin(2.0 * numpy.pi * (_cyclesPerLoop * time) + _phase)


def LoopedNoise(_frames, _foldFrames, _random):
  """White noise whose last _foldFrames are crossfaded into its first, so that it loops without a click."""
  noise = _random.standard_normal(_frames + _foldFrames)
  ramp = numpy.linspace(0.0, 1.0, _foldFrames)
  looped = noise[:_frames].copy()
  looped[:_foldFrames] = noise[:_foldFrames] * ramp + noise[_frames:] * (1.0 - ramp)
  return looped


def LowPass(_signal, _coefficient, _passes):
  """A one-pole low-pass, run round the loop twice each pass so that it starts where it ends."""
  out = _signal
  for _ in range(_passes):
    state = 0.0
    filtered = numpy.empty_like(out)
    for lap in range(2):
      for index in range(len(out)):
        state += _coefficient * (out[index] - state)
        if lap == 1:
          filtered[index] = state
    out = filtered
  return out


def Normalized(_channels, _peakDecibels):
  peak = max(numpy.max(numpy.abs(channel)) for channel in _channels)
  gain = 10.0 ** (_peakDecibels / 20.0) / peak
  return [channel * gain for channel in _channels]


def WriteWav(_path, _rate, _channels):
  frames = numpy.stack(_channels, axis=1)
  samples = numpy.clip(numpy.round(frames * 32767.0), -32768, 32767).astype('<i2').tobytes()
  channels = len(_channels)
  block = channels * 2
  header = b'RIFF' + struct.pack('<I', 36 + len(samples)) + b'WAVE'
  header += b'fmt ' + struct.pack('<IHHIIHH', 16, 1, channels, _rate, _rate * block, block, 16)
  header += b'data' + struct.pack('<I', len(samples))
  _path.write_bytes(header + samples)
  print(f'Wrote {_path.relative_to(ROOT)}: {len(samples) // block / _rate:.1f} s, {channels} channel(s), {_rate} Hz')


def Background(_random):
  rate = 22050
  seconds = 24
  frames = rate * seconds
  # A, E, A, C and E over a drone, as cycles per loop: 24 cycles a loop is 1 Hz.
  voices = [(55.0, 0.7), (82.5, 0.45), (110.0, 0.45), (130.875, 0.3), (164.875, 0.3), (220.0, 0.25), (329.625, 0.15), (440.0, 0.1)]
  left = numpy.zeros(frames)
  right = numpy.zeros(frames)
  for index, (hertz, level) in enumerate(voices):
    cycles = round(hertz * seconds)
    # Each swells and fades on its own slow cycle of one to three a loop.
    swell = 0.6 + 0.4 * Tone(frames, rate, 1 + index % 3, index * 1.3)
    left += level * swell * Tone(frames, rate, cycles - 1, index * 0.7)
    right += level * swell * Tone(frames, rate, cycles + 1, index * 1.9)
  hiss = LowPass(LoopedNoise(frames, rate, _random), 0.3, 2)
  hiss /= numpy.max(numpy.abs(hiss))
  left += 0.35 * hiss
  right += 0.35 * numpy.roll(hiss, frames // 2)
  return rate, Normalized([left, right], -6.0)


def ShipEngine(_random):
  rate = 44100
  seconds = 4
  frames = rate * seconds
  rumble = LowPass(LoopedNoise(frames, rate // 4, _random), 0.004, 3)
  rumble /= numpy.max(numpy.abs(rumble))
  roar = LowPass(LoopedNoise(frames, rate // 4, _random), 0.15, 2)
  roar /= numpy.max(numpy.abs(roar))
  # The hum at 45 Hz and its harmonics, beating slowly, up into the band a tablet's speakers give, and the turbopumps'
  # whine at 1.2 kHz.
  hum = 0.0
  for harmonic, level in ((1, 0.5), (2, 0.35), (3, 0.3), (4, 0.25), (6, 0.2), (8, 0.15)):
    hum = hum + level * Tone(frames, rate, 45 * seconds * harmonic) * (0.8 + 0.2 * Tone(frames, rate, harmonic + 1))
  whine = 0.06 * Tone(frames, rate, 1200 * seconds) * (0.7 + 0.3 * Tone(frames, rate, 3))
  engine = 0.6 * rumble + 0.9 * roar + 0.5 * hum + whine
  return rate, Normalized([engine], -3.0)


def Envelope(_frames, _rate, _attackSeconds, _decaySeconds):
  """A quick rise and an exponential fall, so that a cue starts and ends at silence without a click."""
  time = numpy.arange(_frames) / _rate
  attack = numpy.clip(time / _attackSeconds, 0.0, 1.0)
  release = numpy.clip((_frames / _rate - time) / 0.004, 0.0, 1.0)
  return attack * numpy.exp(-time / _decaySeconds) * release


def Sine(_frames, _rate, _hertz):
  return numpy.sin(2.0 * numpy.pi * _hertz * numpy.arange(_frames) / _rate)


def UiPress(_random):
  rate = 44100
  frames = int(rate * 0.04)
  tick = 0.7 * Sine(frames, rate, 1800.0) + 0.3 * LowPass(_random.standard_normal(frames), 0.5, 1)
  return rate, Normalized([tick * Envelope(frames, rate, 0.001, 0.008)], -9.0)


def OrderConfirmed(_random):
  rate = 44100
  note = int(rate * 0.11)
  first = (Sine(note, rate, 659.25) + 0.3 * Sine(note, rate, 1318.5)) * Envelope(note, rate, 0.003, 0.05)
  second = (Sine(note, rate, 880.0) + 0.3 * Sine(note, rate, 1760.0)) * Envelope(note, rate, 0.003, 0.06)
  return rate, Normalized([numpy.concatenate([first, second])], -6.0)


def Swish(_random, _seconds, _rising):
  rate = 44100
  frames = int(rate * _seconds)
  noise = _random.standard_normal(frames)
  # A one-pole low-pass whose corner sweeps up, or down, across the cue.
  sweep = numpy.linspace(0.05, 0.4, frames) if _rising else numpy.linspace(0.4, 0.05, frames)
  out = numpy.empty(frames)
  state = 0.0
  for index in range(frames):
    state += sweep[index] * (noise[index] - state)
    out[index] = state
  shape = numpy.sin(numpy.pi * numpy.arange(frames) / frames)
  return rate, Normalized([out * shape], -9.0)


def Report(_random):
  rate = 44100
  frames = int(rate * 0.45)
  bell = Sine(frames, rate, 783.99) * Envelope(frames, rate, 0.004, 0.16)
  later = int(rate * 0.12)
  upper = numpy.zeros(frames)
  upper[later:] = Sine(frames - later, rate, 1046.5) * Envelope(frames - later, rate, 0.004, 0.14)
  return rate, Normalized([bell + 0.8 * upper], -6.0)


def Threat(_random):
  rate = 44100
  pulse = int(rate * 0.3)
  pulses = []
  for hertz in (440.0, 349.23, 440.0):
    tone = Sine(pulse, rate, hertz)
    # A square's odd harmonics, softened, so that it carries on small speakers.
    tone = tone + 0.33 * Sine(pulse, rate, hertz * 3.0) + 0.2 * Sine(pulse, rate, hertz * 5.0)
    pulses.append(tone * Envelope(pulse, rate, 0.006, 0.12))
  return rate, Normalized([numpy.concatenate(pulses)], -3.0)


def ThrusterBrake(_random):
  rate = 44100
  seconds = 2
  frames = rate * seconds
  # Noise between the two low-passes' corners, a band about 1 to 5 kHz, pulsing at 6 a second, 12 to a loop.
  noise = LoopedNoise(frames, rate // 8, _random)
  band = LowPass(noise, 0.5, 1) - LowPass(noise, 0.12, 1)
  band /= numpy.max(numpy.abs(band))
  # Stagger the valve strokes, keeping whole cycles across the seam.
  phase = 2.0 * numpy.pi * 12 * numpy.arange(frames) / frames
  flutter = 0.45 + 0.55 * (0.5 + 0.5 * numpy.sin(phase + 1.1 * Tone(frames, rate, 3))) ** 2
  rumble = LowPass(LoopedNoise(frames, rate // 8, _random), 0.02, 2)
  rumble /= numpy.max(numpy.abs(rumble))
  return rate, Normalized([band * flutter + 0.3 * rumble], -6.0)


def VentHiss(_random):
  rate = 44100
  seconds = 3
  frames = rate * seconds
  noise = LoopedNoise(frames, rate // 4, _random)
  hiss = LowPass(noise, 0.8, 1) - LowPass(noise, 0.25, 1)
  hiss /= numpy.max(numpy.abs(hiss))
  # Both ports share this loop. Let the pressure envelope in the mix supply the swell just once.
  return rate, Normalized([hiss], -9.0)


def DockClamp(_random):
  rate = 44100
  frames = int(rate * 1.2)
  # The hull meeting the lock: a low thump and a short burst of noise, then the hull's inharmonic ring.
  thump = Sine(frames, rate, 58.0) * Envelope(frames, rate, 0.002, 0.09)
  burst = LowPass(_random.standard_normal(frames), 0.3, 1) * Envelope(frames, rate, 0.001, 0.02)
  ring = sum(level * Sine(frames, rate, hertz) for hertz, level in ((410.0, 0.5), (1130.0, 0.3), (2210.0, 0.15)))
  ring = ring * Envelope(frames, rate, 0.002, 0.25)
  # A flexing frame carries the impact above the bass range, even through small speakers.
  frame = (0.55 * Sine(frames, rate, 143.0) + 0.28 * Sine(frames, rate, 226.0)) * Envelope(frames, rate, 0.003, 0.16)
  # Two jaws seat in succession. Each tooth strikes first, then its housing rings down.
  latch = numpy.zeros(frames)
  for at, pitch in ((0.18, 1.0), (0.29, 0.82)):
    start = int(rate * at)
    length = frames - start
    tooth = Sine(length, rate, 3100.0 * pitch) + 0.5 * Sine(length, rate, 4700.0 * pitch)
    housing = Sine(length, rate, 335.0 * pitch) + 0.45 * Sine(length, rate, 780.0 * pitch)
    latch[start:] += 0.48 * tooth * Envelope(length, rate, 0.0005, 0.012) + 0.6 * housing * Envelope(length, rate, 0.001, 0.075)
  return rate, Normalized([thump + frame + 0.4 * burst + 0.35 * ring + latch], -3.0)


def ShipThrusters(_random):
  rate = 44100
  seconds = 1
  frames = rate * seconds
  noise = LoopedNoise(frames, rate // 8, _random)
  band = LowPass(noise, 0.6, 1) - LowPass(noise, 0.2, 1)
  band /= numpy.max(numpy.abs(band))
  # Puffs at 5 a second, each rising sharply and falling, whole within the loop.
  puffs = numpy.clip(Tone(frames, rate, 5), 0.0, 1.0) ** 3
  return rate, Normalized([band * (0.15 + 0.85 * puffs)], -6.0)


def ShipDrive(_random):
  rate = 44100
  seconds = 2
  frames = rate * seconds
  roar = LowPass(LoopedNoise(frames, rate // 4, _random), 0.08, 2)
  roar /= numpy.max(numpy.abs(roar))
  hum = sum(level * Tone(frames, rate, 70 * seconds * harmonic) for harmonic, level in ((1, 0.5), (2, 0.3), (3, 0.2), (5, 0.1)))
  return rate, Normalized([roar + 0.4 * hum], -4.0)


def BerthClamp(_random):
  rate = 44100
  frames = int(rate * 0.6)
  thump = Sine(frames, rate, 90.0) * Envelope(frames, rate, 0.002, 0.05)
  ring = (0.5 * Sine(frames, rate, 620.0) + 0.3 * Sine(frames, rate, 1710.0)) * Envelope(frames, rate, 0.002, 0.12)
  click = numpy.zeros(frames)
  start = int(rate * 0.09)
  click[start:] = Sine(frames - start, rate, 3600.0) * Envelope(frames - start, rate, 0.0005, 0.01)
  return rate, Normalized([thump + 0.35 * ring + 0.5 * click], -4.0)


def ShieldStrike(_random):
  rate = 44100
  frames = rate
  time = numpy.arange(frames) / rate
  # The crack: a burst of bright noise; then the field's ring, falling from 240 to 90 Hz as it fades.
  crack = (_random.standard_normal(frames) - LowPass(_random.standard_normal(frames), 0.05, 1)) * Envelope(frames, rate, 0.0005, 0.03)
  hertz = 90.0 + 150.0 * numpy.exp(-time / 0.18)
  phase = 2.0 * numpy.pi * numpy.cumsum(hertz) / rate
  ring = (numpy.sin(phase) + 0.4 * numpy.sin(2.0 * phase) + 0.2 * numpy.sin(3.0 * phase)) * Envelope(frames, rate, 0.003, 0.3)
  return rate, Normalized([0.6 * crack + ring], -3.0)


def CoreFlow(_random):
  rate = 44100
  seconds = 4
  frames = rate * seconds
  # The flow: noise under about 600 Hz with its lowest octaves taken off, breathing once a loop.
  noise = LoopedNoise(frames, rate // 4, _random)
  breath = LowPass(noise, 0.08, 2) - LowPass(noise, 0.01, 2)
  breath /= numpy.max(numpy.abs(breath))
  # The turbopumps turning slowly: 30 Hz and its harmonics up into the band a tablet's speakers give.
  hum = 0.0
  for harmonic, level in ((1, 0.5), (2, 0.4), (3, 0.3), (4, 0.25), (6, 0.2), (8, 0.15)):
    hum = hum + level * Tone(frames, rate, 30 * seconds * harmonic) * (0.85 + 0.15 * Tone(frames, rate, harmonic))
  return rate, Normalized([breath * (0.8 + 0.2 * Tone(frames, rate, 1)) + 0.45 * hum], -9.0)


def main():
  OUT.mkdir(parents=True, exist_ok=True)
  random = numpy.random.default_rng(SEED)
  rate, channels = Background(random)
  WriteWav(OUT / 'Background.wav', rate, channels)
  rate, channels = ShipEngine(random)
  WriteWav(OUT / 'ShipEngine.wav', rate, channels)
  for name, make in (('UiPress', UiPress), ('OrderConfirmed', OrderConfirmed), ('PanelOpen', lambda _r: Swish(_r, 0.15, True)),
                     ('PanelClose', lambda _r: Swish(_r, 0.12, False)), ('Report', Report), ('Threat', Threat)):
    rate, channels = make(random)
    WriteWav(OUT / f'{name}.wav', rate, channels)
  for name, make in (('ThrusterBrake', ThrusterBrake), ('VentHiss', VentHiss), ('DockClamp', DockClamp)):
    rate, channels = make(random)
    WriteWav(OUT / f'{name}.wav', rate, channels)
  for name, make in (('ShipThrusters', ShipThrusters), ('ShipDrive', ShipDrive), ('BerthClamp', BerthClamp),
                     ('ShieldStrike', ShieldStrike)):
    rate, channels = make(random)
    WriteWav(OUT / f'{name}.wav', rate, channels)
  rate, channels = CoreFlow(random)
  WriteWav(OUT / 'CoreFlow.wav', rate, channels)
  return 0


if __name__ == '__main__':
  sys.exit(main())
