# ADR-082 — Sound: XAudio2 and X3DAudio, WAV files, a background from launch and the arrival's engine

Status: accepted for review, 17 December 2026. It records D328 (`Design/Game/Sound.md`), built on the owner's request of the same day. It was written on Linux: the WAV reader, the arrival's hearing and its tests were compiled and run there with g++ 13; `NeuronClient/AudioEngine.cpp`, which calls XAudio2, was not, and CI's MSVC build is its first compile. Nobody has heard it yet. Its figures are the arrival's own code, run on Linux; none is a cost on a device.

## Context

Audio was out of the MVP (`MvpPlan.md` section 1, "Out") and the arrival left it undone (ADR-073). On 17 December 2026 the owner asked for XAudio2 and 3D audio, for event sounds and background music from WAV files, and, as the test, a background for the start and an engine for the ship that arrives. Asked, the owner chose (D328): the engine heard from where it is, as a stated exception to D193, since in vacuum nothing would carry it to the camera; the WAV files the owner's own, under names the game reads; and the background from the launch, before the arrival.

## Decision

**XAudio2 2.9 and X3DAudio, from the Windows SDK.** `xaudio2.h`, `x3daudio.h` and `xaudio2.lib`, linked by `#pragma comment` in the one file that calls them as the other SDK libraries are; at run time `xaudio2_9.dll`, part of Windows 10 and later on x64 and ARM64. No package is added, so R14 is not reopened. No XAudio2 type reaches a header: `AudioEngine.h` holds its state behind a pointer.

**WAV files, read by our own code** (`NeuronClient/WavFile.h`), as the PNGs are (ADR-079): PCM of 8, 16, 24 or 32 bits and float of 32, 1 to 8 channels, 1,000 to 200,000 samples a second, the extensible format by its sub-format; unknown chunks skipped with their pad bytes; a compressed format, a broken chunk or a block that is not the channels' samples refused with the reason. A sound is read whole into memory: a long piece of music as 48 kHz stereo 16-bit is 11 MB a minute, and streaming it is not built.

**One thread for every XAudio2 call** (`NeuronClient/AudioEngine.h`). The engine's thread joins the free-threaded COM apartment, makes the device on the default output, reads and decodes the files, makes, moves and destroys the voices. The caller's thread only says what it wants, under a lock: a sound loaded, a voice played, placed, faded or stopped, the listener moved. Voices are destroyed outside the lock, since `DestroyVoice` waits on XAudio2's own thread, so the main thread is never held by the device, a file or a voice's end. The thread wakes every 10 ms while a voice fades or is placed, and every 250 ms otherwise. Two buses, music and effects, are submix voices with a volume each. A machine with no sound device is silent: every call is taken, and every voice ends at once. A device lost while playing raises XAudio2's critical error; the engine is made again on the default device after 2 s, then every 2 s until it can be, and every looping voice starts again from its beginning, faded in as it first was; a sound played once is lost.

**Placed voices, through X3DAudio.** A voice placed in the world is panned to the output's speakers, quietened beyond its full distance by X3DAudio's default curve, one over the distance in amplitude, dulled by its direct-path low-pass, and shifted in pitch by its velocity and the listener's along the line between them, at a scale the caller sets. Every channel of a placed sound stands at its point. The world is right-handed with +Y up, and X3DAudio's left-handed, so the engine turns z about on the way in; `HearSourceTests` hold that a sound to the right is heard on the right.

**The game's sounds** (`GameApp/Soundscape.h`). `Client::Run` starts the engine just after the launch options, with `GameData\Audio` beside the executable; it returns at once, and nothing is added to the launch's timeline (ADR-081), since nothing on the main thread waits for it. The files are the owner's, named:
- `Background.wav`, looped on the music bus at 0.6 from when the run begins, faded in over 2 s: at the launch of a restored run, and when a new run's station is brought up (D330, C-39; it began at every launch as first built), for as long as the game runs;
- `ShipEngine.wav`, looped on the effects bus and placed at the bell's exit while the main engine burns in the arrival.

A file that is missing or refused is silent and named to the debugger in a line beginning `Vector:Zero audio:`, and the game goes on.

**The arrival's hearing** (`ArrivalHearingAt`, `GameApp/Arrival.h`). Each frame of the arrival gives the ear, the camera's place, forward and up, and the engine: the bell's exit, where the core's face is drawn (ADR-073), its velocity, and `BurnShare`. The engine comes up over 600 ms at the arrival's first frame, in the black, and dies away over 800 ms at the cut-off; skipped, it dies away at once. Measured with the game's code on D94's start, on a frame 1.6 wide:
- **Loudness.** The camera is 731.6 m from the bell's exit at the burn's start. Heard whole to 150 m (`SHIP_ENGINE_FULL_METERS`), the engine is at 0.205 of its volume, -13.8 dB, there; -8.1 dB at 5.5 s, -3.4 dB at 9.5 s and whole from 10.5 s, before the cut-off at 11.2 s.
- **The camera shifts no pitch.** Its crane move (ADR-073, C-36) closes on the ship at up to 128.4 m/s in the burn's last second; heard, it would raise the pitch the braking had lowered, from 1.06 back to 1.35 just before the cut-off. The ear is given no velocity: the camera is a point of view, not a body.
- **Half the Doppler shift** (`SHIP_ENGINE_DOPPLER_SCALE`). The ship closes on the camera at 103.9 m/s at the start, which X3DAudio would hear as 1.43 times the pitch, near half an octave, falling to 1.06 at the cut-off; at half, 1.18 falling to 1.02. On a frame taller than wide the figures are the same to the cut-off's last second, where the camera stands 197 m off, -2.4 dB.
- **The black.** The ship is held at the approach's start while the screen is black, and its velocity is measured over the approach's first 40 ms, so that the pitch does not jump as the stars come up: 104.925 m/s, the closed form's (D327).

**Placeholders, made by arithmetic** (`Tools/Sounds/MakePlaceholderSounds.py`, numpy), until the owner's files replace them under the same names: `Background.wav`, 24 s of stereo at 22,050 Hz, a pad on A detuned between the ears under a soft hiss, 2.1 MB; `ShipEngine.wav`, 4 s of mono at 44,100 Hz, a rumble and a roar with the hum and the whine of the turbopumps, 0.35 MB. Every tone makes a whole number of cycles in the file and the noise is folded into itself, so both loop without a seam: the jump from the last sample to the first is under the 99th percentile of the steps within each file. A first engine was 95 per cent below 100 Hz, which a tablet's speakers do not give; the one committed has 31 per cent of its energy above 200 Hz. The files are the same bytes at every run of the script.

**The copies.** `VectorZero.vcxproj` and `NeuronClientTests.vcxproj` copy each WAV of `GameData/Audio` beside their output, named one by one, and `Build/CheckProjectFiles.py` holds them to it as it holds the models (ADR-077); `Build/TestCheckProjectFiles.py` plants a sound left out.

**Untouched.** The deterministic core, the save's bytes and the wire layouts: the engine and `Soundscape` read nothing of the run and hold no order. The arrival draws what it drew: its 31 tests pass unchanged on Linux.

**Tests.** `WavFileTests`: every format read back as written, the extensible format, chunks skipped with their pads, and sixteen refusals each with its reason; `GameSoundTests`: every committed WAV read by the game's reader. `HearSourceTests`: the ears the right way round, turned with the listener, one over the distance and duller, the Doppler shift at whole, half and no scale, a stereo sound at its point. `VolumeRampTests`, and `AudioEngineTests`: an engine never started takes every call, and a voice of a file that cannot be read ends, with a device or without. `ArrivalScreenTests`: the engine heard from where the core's face is drawn, ahead of the ear, while it burns on every size and not after; its velocity the course's; none once skipped.

## What it forecloses

- **Audio on the main thread.** A call that would wait on the device belongs on the engine's thread.
- **A sound library.** WAV is the format; another would be read by our own code or brought in by an ADR under R14.

## Not done here

- **Hearing it.** `AudioEngine.cpp` has not been compiled by MSVC or run; the owner's run is the first listen, on the desktop and on the tablet.
- **Its cost**, the engine thread's CPU and the files' memory, on either device.
- **Event sounds in the game.** The engine plays them, placed or not; which events have one is the owner's to choose (`Game/Sound.md`).
- **The thrusters, the cooldown's vents and the docking**, which make no sound yet.
- **A volume setting or a mute**, and what the game does when it loses the player's attention: it plays on.

Amends ADR-073's "Not done here", which left sound out.
