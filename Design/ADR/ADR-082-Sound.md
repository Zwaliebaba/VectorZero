# ADR-082 — Sound: XAudio2 and X3DAudio, WAV files, a background from launch and the arrival's engine

Status: accepted for review, 17 December 2026. It records D328 (`Design/Game/Sound.md`), built on the owner's request of the same day. **Amended for C-38 (D329, D332)**, below: the Settings page and its file, the quiet on losing attention, and the interface's, the reports' and the alerts' cues. **Amended for C-40 (D329)**, below: the arrival's thrusters, cooldown vents and docking clamps, and the base view's world events. **Amended for D356**, below: the premise spoken. **Amended for D361**, below: the voice's bus and slider. **Amended for D370**, below: the first line heard after any launch, and the station's voice. **Amended for D373**, below: that voice is the charter's, heard as the charter comes up. **Amended for D437**, below: the film's score. **Amended for D438**, below: the sheets' two cues taken out. **Amended for D439**, below: the gear opens a menu, of Settings and Quit game. It was written on Linux: the WAV reader, the arrival's hearing and its tests were compiled and run there with g++ 13; `NeuronClient/AudioEngine.cpp`, which calls XAudio2, was not, and CI's MSVC build is its first compile. Nobody has heard it yet. Its figures are the arrival's own code, run on Linux; none is a cost on a device.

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

**Placeholders, made by arithmetic** (`MakePlaceholderSounds.py`, numpy; removed on 27 December 2026, at the owner's request, and its files stay), until the owner's files replace them under the same names: `Background.wav`, 24 s of stereo at 22,050 Hz, a pad on A detuned between the ears under a soft hiss, 2.1 MB; `ShipEngine.wav`, 4 s of mono at 44,100 Hz, a rumble and a roar with the hum and the whine of the turbopumps, 0.35 MB. Every tone makes a whole number of cycles in the file and the noise is folded into itself, so both loop without a seam: the jump from the last sample to the first is under the 99th percentile of the steps within each file. A first engine was 95 per cent below 100 Hz, which a tablet's speakers do not give; the one committed has 31 per cent of its energy above 200 Hz. The files are the same bytes at every run of the script.

**The copies.** `VectorZero.vcxproj` and `NeuronClientTests.vcxproj` copy each WAV of `GameData/Audio` beside their output, named one by one, and `Build/CheckProjectFiles.py` holds them to it as it holds the models (ADR-077); `Build/TestCheckProjectFiles.py` plants a sound left out.

**Untouched.** The deterministic core, the save's bytes and the wire layouts: the engine and `Soundscape` read nothing of the run and hold no order. The arrival draws what it drew: its 31 tests pass unchanged on Linux.

**Tests.** `WavFileTests`: every format read back as written, the extensible format, chunks skipped with their pads, and sixteen refusals each with its reason; `GameSoundTests`: every committed WAV read by the game's reader. `HearSourceTests`: the ears the right way round, turned with the listener, one over the distance and duller, the Doppler shift at whole, half and no scale, a stereo sound at its point. `VolumeRampTests`, and `AudioEngineTests`: an engine never started takes every call, and a voice of a file that cannot be read ends, with a device or without. `ArrivalScreenTests`: the engine heard from where the core's face is drawn, ahead of the ear, while it burns on every size and not after; its velocity the course's; none once skipped.

## What it forecloses

- **Audio on the main thread.** A call that would wait on the device belongs on the engine's thread.
- **A sound library.** WAV is the format; another would be read by our own code or brought in by an ADR under R14.

## Not done here

- **Hearing it.** `AudioEngine.cpp` has not been compiled by MSVC or run; the owner's run is the first listen, on the desktop and on the tablet.
- **Its cost**, the engine thread's CPU and the files' memory, on either device.
- **Event sounds in the game.** The engine plays them, placed or not; which events have one is the owner's to choose (`Game/Sound.md`). The cues were built by C-38 and the placed world events by C-40, below.
- **The thrusters, the cooldown's vents and the docking**, which make no sound yet. Built by C-40, below.
- **A volume setting or a mute**, and what the game does when it loses the player's attention: it plays on. Built by C-38, below.

Amends ADR-073's "Not done here", which left sound out.

## Amended, 18 December 2026: the settings, the quiet and the cues (C-38)

It records the half of D329 that does not touch the arrival, and D332, as the owner chose on 17 December 2026 to build them before the arrival's film (`Game/Sound.md`, section 2). It was written on Linux. The settings' file, the page, the gear, the slider, the cues' choice and the fade's arithmetic were compiled with g++ 13 against the screen preview's objects and their tests run there under a stand-in for CppUnitTest. `AudioEngine.cpp`, `Soundscape.cpp`, `Window.cpp` and `Client.cpp`, which call XAudio2 and Win32, were not, and CI's MSVC build is their first compile. Nobody has heard a cue yet.

**The settings, in a file of their own by the device** (`GameApp/Settings.h`): `%LOCALAPPDATA%\VectorZero\Settings.txt`, beside the first week's folder, whatever `--run` names. Plain text with CRLF, as `Hints.txt` is: `MusicVolume 100`, `EffectsVolume 100`, `Mute off`. A volume is a whole percent from 0 to 100, the mute `on` or `off`. A missing file is the defaults, silently. A line that is not a known setting, is out of range or not a whole number, or gives a setting a second time is refused alone, its line, its words and its reason named to the debugger in a line beginning `Vector:Zero settings:`, and its setting keeps its default. A file over 4,096 bytes, or one that cannot be opened, is refused whole. The defaults, 100, 100 and off, are both buses at 1.0, the sound of C-37. It is written whole through `Settings.txt.new` renamed over it, its folder made where missing, only after a change: on the first frame a slider stands still, and on the page's close with a change not yet written. Nothing of it reaches a run's save, its logs or the wire: `RunFile` holds no field of it, and `SettingsFileTests` holds that a save written beside it is the same bytes as one written alone.

**The buses** (`BusVolume`): a bus's volume is the square of its share, (percent / 100)², so the slider's middle is 0.25, −12.04 dB, near half as loud to the ear; 0 while muted. `Client::Run` reads the file and sets both buses through `AudioEngine::SetBusVolume` before the engine starts, so that the background begins at the player's volume, and again on every change.

**The page** (`GameApp/SettingsPage.h`): a sheet in `panel`, opaque, since a sheet's 0.94 let the rail's words show through, with its cross and no footer (D234), since a setting is heard as it is moved. On a phone, or any screen in portrait, it covers all under the bar; on a tablet it takes the rail's place, as a sheet does (D311); on a desktop it is 105 mm wide at the right, at most 58% of the content. It holds the heading SOUND, the music's volume and the effects' each as a word, a percent and a slider 9 mm tall, and the switch "Mute all sound". Its ground is a `Ui::Block`, which takes every touch its controls do not, so that nothing under it is touched through it. While it is open, `SystemScreen::Show` takes Escape first (`Ui::TakeEscape`): one Escape closes the page and leaves a sheet under it open.

**The slider** (`Ui::Slider`): a press on its target puts the knob there and a drag moves it, by touch and the mouse alike; with the keyboard focus on it, Left and Right move it 5% from the nearest step, kept from the focus's movement, while Up, Down and Tab move the focus on. The knob's place says the value, not only the fill.

**The gear** (`TopBar`, `TopBarFacts::gear`), drawn on the system screen's bar alone. On two rows it takes the first row's end after the tabs, drawn in what they leave, from 5 to 9 mm wide; on one row it stands 9 mm wide at the end, beyond the time. Its target is the kit's 9 mm about its middle. Measured:

- **The preview's phone,** 780 × 1,688 at 70 mm wide, Inter's widths: the tabs end at 61.8 mm and the row at 68.0 mm, so the gear is drawn 6.2 mm wide, and its target, 60.4 to 69.4 mm, reaches 1.4 mm over the map tab's. The kit gives a touch where targets overlap to the nearer thing drawn, so a tap at the tab's drawn edge opens the map (`SettingsPageTests`). Nothing leaves the bar: the stores keep their limits, as without the gear.
- **The test bench's phone,** 700 px at 10 px a millimetre, half-em text: the tabs end at 58.1 mm, and the gear has its whole 9 mm.
- **Segoe UI,** the game's face, is narrower than Inter, so the device leaves at least 6.2 mm. It cannot be measured here: it is for the owner's device run.
- **The tablet and the desktop** of the preview: the gear takes 11 mm from the stores' room, 9 mm and a 2 mm gap, and the stores keep their rates, their limits and the staff.

**The quiet on losing attention** (`AttentionFade`, `AudioEngine::SetAttending`): without the player's attention, focused, not minimised and not asleep, the mastering voice fades from 1 to 0 over 500 ms (`ATTENTION_FADE_MILLISECONDS`); once it is out, `IXAudio2::StopEngine` stops every voice where it is, the background's too. Back, `StartEngine` runs them on from there and the mix fades in over 500 ms. A change midway turns the fade about from where it stands, at the whole fade's pace. A device made again while the player is away is stopped again on its first pass. `Client::ObserveAttention` sets it on every pass of the loop, before the minimised frame's early return. Sleep reaches the game as `WM_POWERBROADCAST`: `PBT_APMSUSPEND` sets the window asleep and `PBT_APMRESUMEAUTOMATIC` or `PBT_APMRESUMESUSPEND` wakes it (`Window::IsSuspended`). A tablet's minimise and a window behind another reach it as `WM_SIZE` and `WM_KILLFOCUS`, as before. **None of the three has been tried here**, sleep least of all: a desktop process on Windows is not suspended as an app of the Store is, and the order of the sleep notice against the loop's next pass is for the owner's tablet run.

**The cues** (`GameApp/Cues.h`), plain on the effects bus, six WAV files, four since D438, under the names the owner can replace, made by `MakePlaceholderSounds.py`, each mono 16-bit at 44,100 Hz, played once, from silence to silence:

| File | Event | Length | Bytes | Peak | Voice |
|---|---|---|---|---|---|
| `UiPress.wav` | a control activated, by a tap, a click or Enter, the world's marks included | 40 ms | 3,572 | −9.0 dBFS | 0.5 |
| `OrderConfirmed.wav` | an order sent | 220 ms | 19,448 | −6.0 dBFS | 0.5 |
| `Report.wav` | a new card of the log or of what requires attention, offers and requests included | 450 ms | 39,734 | −6.0 dBFS | 0.8 |
| `Threat.wav` | a new card of a raid to answer, an assault, a siege or a store losing its output | 900 ms | 79,424 | −3.0 dBFS | 0.8 |

The script writes the same bytes at every run, and `Background.wav` and `ShipEngine.wav` are the bytes they were. `GameSoundTests` reads all eight; a cue is held to more than 20 ms, the two loops still to more than 0.5 s.

Each fires from what the client already shows: `Client::Redraw`, after the system screen's frame, hands `CueDirector` the frame's activations (`Ui::Activations`), the sheets opened and begun to close (`Ui::SheetsOpened`, `Ui::SheetsClosed`, counted from `Ui::Sheet` and not a popover's panel), whether an order was sent (`SystemScreenResult::queued`), and the cards the seat is shown (`SystemScreen::CueCards`). The cards are every outpost's and the raids' as the map's rail lists them, whichever tab is shown, so that a tab changed is no arrival; a news, a decision or an offer, and a threat of any section, which `RaidRail` marks on a decision and a siege (`RailItem::threat`); and a store full while it still fills. A card's key is its section and what it concerns, never words the clock changes. A frame plays one interface cue at most, an order over a sheet opened over a sheet closed over a press, and one of what arrived, a threat over a report. The first frame of a run learns what is shown and plays nothing, so a launch, a restore and its catch-up are silent, and so is a new run's first frame (`CueDirector::Forget`). While attention is away nothing plays, and the first frame back plays one cue for all that arrived meanwhile, a threat if any of it was one; asleep or minimised no frame is drawn, and the first frame back finds it all new at once. The arrival's screen plays no cue: C-40 and C-39 own it.

**Tests.** `SettingsFileTests`: the defaults, a file written and read back as its lines, six refusals each alone, a file too large, the square law and −12 dB, the file's place, and the save's bytes beside it. `SoundscapeSettingsTests`: the buses from the settings, and the attention reaching the engine. `SettingsPageTests`: the page on the three sizes against `SystemBench`, the gear on the map and closing again, the gear on the bench's phone, the 780 px phone's tap at the map tab's edge, one Escape leaving the site sheet open, a slider's tap heard at once and written once it stands, a change written on close, and the keys' 5%. `CueTests`: each cue by its event and nothing else, the first frame silent, the return after being away and after a sleep, a new run, the cards and their keys, a store's loss, and a raid reaching the cues as a threat. `SliderTests` (NeuronClientTests): a tap, a drag that activates nothing, the keys and the focus, a block, the sheets counted and a popover not, and Escape taken. `AttentionFadeTests`: out over 500 ms and then stopped, back at once and in, turned midway, and the engine taking the attention and the buses before it starts.

**Not done here.** Hearing any of it, and the cues' cost on either device. Segoe's width of the phone's tabs, for the owner's run. Sleep, minimise and a window behind another on the tablet. The arrival's thrusters, vents and docking, and the world's placed events, are C-40.

## Amended, 18 December 2026: the arrival's thrusters, vents and clamps, and the world events (C-40)

It records D329's placed sounds: the arrival's, on the film's course as C-39 built it (ADR-073, "the film"), and the world events the base view shows, on the leader's reading in `Game/Sound.md`. It was written on Linux. The course's new shares, the hearing and `Soundscape`'s voices were compiled with g++ 13, the hearing and its tests against the screen preview's objects, `Soundscape` against a stand-in for the engine that remembers what is asked, and their tests run there under a stand-in for CppUnitTest. `AudioEngine.cpp` is unchanged. Nobody has heard them.

**When**, on the film's clock (`ARRIVAL_SHOTS`), each from the course's own events or figures, never a timer of its own:

| Sound | File | From | To | By |
|---|---|---|---|---|
| The thrusters, looped | `ThrusterBrake.wav` | the cut-off, 97.2 s | the ship at rest at the lock, 107.2 s, dying away over 300 ms | `Arrival::ThrustShare`: 1 through the turn, 97.2 to 103.2 s (`ARRIVAL_TURN_MILLISECONDS`), firing for the turn as well as the braking; `ARRIVAL_THRUSTERS_BRAKING_SHARE`, 0.6, for the braking alone after it |
| The cooldown's vents, looped, one voice at each | `VentHiss.wav` | the cut-off, 97.2 s | the core cold, 129.7 s, 2,700 K at 83 K/s after the cut-off | `Arrival::VentShare`: the core's heat (`CoreHeat`) from the cut-off, so the vents fall silent with it, 9.5 s after the draw-back at 120.2 s |
| The lock's clamps, once | `DockClamp.wav` | the ship at rest at the lock, 107.2 s | its own 1.2 s | `Arrival::DockedOnCourse`, the first frame at or after the thrusters' last moment |

**The vents' level** is the core's temperature as a share of its burn's, `VentShare = T / 2,700 K`, the share `CoreHeat` already gives, in a straight line: half at 1,350 K, 16.3 s after the cut-off. What vents is hydrogen carrying the decay heat away, and the core cools at a steady 83 K/s while it does, so the level is taken from what the course holds of the heat still to go, the core's temperature, and not from what the ember shows. T⁴ is radiation: it is the ember's light (C-36), which falls to nothing far sooner, and the vents, being gas, are not heard by it. A straight line has a second reason: docked, the engine draws the fade itself in a straight line, and a level of T² or T⁴ would leave the voice too loud through the core's last seconds. `ArrivalSoundsTests` holds the half.

The cut-off and the docking are events the course already had (`BurnShare` falling to 0, the thrusters' end); the turn's end and the vents' silence are timed from its figures. A skipped arrival plays none of the three: its ship is put at the lock, not docked, as its engine already dies away at once. Docked, the arrival rests and draws no more frames until the player brings the station up, so the vents are told once, at the lock, to die away over the time left until the core is cold (`ArrivalHearing::ventColdInMilliseconds`, 22.53 s there): the heat falls in a straight line, and so does the fade, so the voice follows the heat to the end without a frame. When the arrival ends, whatever of it is still heard dies away over 500 ms.

**Where**, each placed through X3DAudio as the engine is, from the camera, the camera giving no velocity, and each moving at half the Doppler shift (`SHIP_ENGINE_DOPPLER_SCALE`):

- **The thrusters** from the ship's belly, 5 m below its centre on its pose (`SEAT_SHIP_THRUSTERS_BELOW_METERS`), where they push it off from the lock as it closes: tail first at the cut-off, belly first at the lock.
- **The vents** at the beam's edges aft, 7.4 m either side of the centre and 9 m aft (`SEAT_SHIP_VENT_ACROSS_METERS`, `_AFT_METERS`), the side vents ADR-073 has the decay heat let out through, square to the station and balanced; docked, 9 m down the spire, either side of the lock. `SeatShip.glb` names none of these points, so they are measured in code, as the nozzle's exit is.
- **The clamps** at the lock, the point the ship's centre docks at (`ArrivalDockPoint`), still.

**How loud**, measured with the game's code on the bench's three sizes, which agree: a sound is whole out to its full distance and falls as one over the distance beyond it (`THRUSTERS_FULL_METERS` 60, `VENT_FULL_METERS` 30, `CLAMP_FULL_METERS` 100). Through the side shot the camera stands some 230 m off: the thrusters at their volume, 0.7, are −11.7 dB there; the vents, 223 m off at 0.5 of the core's heat, −17.4 dB; the clamps, 230 m off at 1.0, −7.2 dB. In shot 8, from 108.0 s, the camera is 36.6 m from each vent, −1.7 dB, and the vents fall from 0.6 of their volume at 110 s to 0.3 at the draw-back. The figures are the owner's to tune in G0's listening.

**Placeholders** (`MakePlaceholderSounds.py`), mono 16-bit at 44,100 Hz: `ThrusterBrake.wav`, 2 s, a hiss in a band of about 1 to 5 kHz, fluttering 6 times a second, over a low rumble, 176,444 bytes, −6.0 dBFS peak; `VentHiss.wav`, 3 s, a thin hiss swelling once a loop, 264,644 bytes, −9.0 dBFS; `DockClamp.wav`, 1.2 s, a 58 Hz thump, a burst and the hull's ring at 410, 1,130 and 2,210 Hz, then two latching clicks 180 and 215 ms after, 105,884 bytes, −3.0 dBFS. The two loops are seamless as the others are: the jump from the last sample to the first is 0.084 and 0.142, under the 99th percentile of the steps within each file, 0.222 and 0.248. The script writes the same bytes at every run, and the eight files before them are the bytes they were. Both projects copy the three, and `GameSoundTests` reads all eleven.

**Untouched.** The course, the shots and every drawing of the arrival: the shares are read from the course, never written to it. The save, the logs and the wire, as the arrival's own.

**Tests.** `ArrivalSoundsTests`: the thrusters from the cut-off to the lock, whole for the turn; the vents with the core's heat until it is cold at 129.73 s; the ship docked on its course at the thrusters' last moment and on through the climb; a skipped arrival hearing none of the three; the sounds from the belly, the side vents and the lock, docked; and the thrusters moving rigidly with the hull through the turn. `SoundscapeArrivalTests`: each voice started and stopped by its share, the vents dying away once docked, the clamps once, all of it ended; and a skipped arrival with no clamps.

**The world events** (`BaseScreen::Hearing`, `Soundscape::HearBase`), as the leader read D329's third family: only what the base view already draws, read from its drawing on the frame it draws it, in the world its camera sees, the station turned, the ear its camera.

| Event | File | From | To | Placed |
|---|---|---|---|---|
| A ship backing off its berth, or coming into it, on its thrusters | `ShipThrusters.wav`, looped | its move's start on the view's clock (C-18) | its back-off's end, 0.17 s of the screen's clock (`SHIP_BACK_OFF_SCREEN_SECONDS`: 2 s sped up twelvefold), or its move's end coming in | where the ship is drawn |
| A ship on its drive, leaving or arriving | `ShipDrive.wav`, looped | the back-off's end, or the arrival's start | the move's end, 5 s after its start (`SHIP_LEAVE_SECONDS`), dying away over 300 ms as the map takes a ship leaving | where the ship is drawn |
| A ship arriving, held at its berth | `BerthClamp.wav`, once | its move's end | — | at its berth |
| A raider's fire landing on the Shield (C-21) | `ShieldStrike.wav`, once | the strike's moment | — | where it lands on the field |

The change from the thrusters to the drive takes 150 ms. A strike is heard once by its moment, however many frames show its light. The map, a chart at the scale of astronomical units, places nothing, and while it is on show, or the player is away, nothing of the view plays and what played dies away over 300 ms; a ship cut off so is not clamped. The leaving is shown twelve times faster than it happens, so a ship's speed on the screen is no speed it has: these are heard without a Doppler shift.

Measured with the game's code at the base view's rest, D94's base with a Dock and a survey ship, on the three sizes: a berth stands 1,414 m from the camera on the phone, 1,177 m on the tablet and 1,055 m on the desktop. Heard whole to 300 m, the thrusters and the clamps there are −13.5, −11.9 and −10.9 dB at their volumes, 0.6 and 0.8; heard whole to 400 m, the drive −11.0, −9.4 and −8.4 dB at 0.8. A strike on the field, 395, 588 and 390 m off, is whole, heard so to 600 m. The figures are the owner's to tune at G0.

Placeholders, mono 16-bit at 44,100 Hz: `ShipThrusters.wav`, 1 s, puffs of a band of noise five times a second, 88,244 bytes, −6.0 dBFS; `ShipDrive.wav`, 2 s, a low roar with a 70 Hz hum, 176,444 bytes, −4.0 dBFS; `BerthClamp.wav`, 0.6 s, a thump, a ring and a click, 52,964 bytes, −4.0 dBFS; `ShieldStrike.wav`, 1 s, a crack and the field's ring falling from 240 to 90 Hz, 88,244 bytes, −3.0 dBFS. The two loops' seams are 0.013 and 0.010, under their 99th-percentile steps, 0.287 and 0.029. The fifteen files are the same bytes at every run, and the eleven before them unchanged; both projects copy the four.

Tests: `BaseStationScreenTests.AShipLeavingIsHeardOnItsThrustersThenItsDriveAndOneArrivingComesToItsBerth` and `AStrikeOnTheShieldIsHeardWhereItLandsWhileItsLightLasts`; `SoundscapeArrivalTests.AShipUnderWayIsHeardOnItsThrustersOrItsDriveAndOneArrivingEndsOnTheClamps` and `AStrikeIsHeardOnceAndTheViewGoneEndsWhatPlays`; `CueTests.TheOutpostsViewIsHeardOnItsTabAndNothingOfItOnTheMap`.

**Not done here.**
- Hearing any of it.
- The ship's sound points are constants standing in for empties `SeatShip.glb` does not have yet: `SEAT_SHIP_THRUSTERS_BELOW_METERS` (5 m below the centre), `SEAT_SHIP_VENT_ACROSS_METERS` (7.4 m either side) and `SEAT_SHIP_VENT_AFT_METERS` (9 m aft), beside `SEAT_SHIP_NOZZLE_EXIT_METERS`. Once the owner's model carries empties for its thrusters and vents, the game reads them as it reads Command's lock.
- Whether the world events placed are the right ones stays a reading until the owner hears them at G0.

## Amended, 18 December 2026: the core's flow, and the thrusters' two pushes (C-44)

It records what D351 adds to the arrival's hearing, with the film's polish (ADR-073, amended the same day). It was written on Linux as C-40's was: `Soundscape` compiled with g++ 13 against a stand-in for the engine that remembers what is asked, and its tests run there under a stand-in for CppUnitTest. `AudioEngine.cpp` is unchanged. Nobody has heard it.

**The core's low flow** (`CoreFlow.wav`, `Soundscape`'s `flow` voice). C-39 left the film without a sound of the ship's until the burn at 87.2 s. The core is brought up to temperature from 54.7 s at a flow of hydrogen too small to brake the ship (D333), and that flow is the one thing the ship does in those seconds, so it is what is heard: looped, placed at the bell's exit as the engine is, at half the Doppler shift, its level the core's heat, `Arrival::WarmingShare`, which is `CoreHeat` before the burn and nothing once it burns or the arrival is skipped. It comes up over 400 ms, follows the heat frame by frame, and dies away over the 600 ms in which the engine comes up, so the one crosses into the other at the burn. The film's first 54.7 s stay silent, and the music still waits for the lights (D330).

**How loud**, measured with the game's code at the tablet's frame: the voice is whole out to 40 m (`CORE_FLOW_FULL_METERS`) and falls as one over the distance beyond. The level below is the heat times that fall; the flow's own volume, 0.6 (`CORE_FLOW_VOLUME`), takes 4.4 dB more off it.

| Film time | Shot | Ear to the bell | Heat | Level |
|---|---|---|---|---|
| 55.7 s | 4, behind the ship | 426.9 m | 0.032 | −50.6 dB |
| 64.0 s, before the cut | 4 | 475.3 m | 0.287 | −32.3 dB |
| 64.0 s, after it | 5, close on the bell | 30.0 m | 0.287 | −10.8 dB |
| 70.0 s | 5 | 30.0 m | 0.471 | −6.5 dB |
| 76.0 s, before the cut | 5 | 30.0 m | 0.656 | −3.7 dB |
| 76.0 s, after it | 6, behind Command | 1,904.5 m | 0.656 | −37.2 dB |
| 87.2 s, before the burn | 6 | 731.7 m | 1.000 | −25.2 dB |
| 87.2 s, the burn | 6 | 731.6 m | the engine | −13.8 dB |

So the flow is next to nothing from behind the ship, present and rising through the warm-up's shot, and next to nothing again from behind Command, where the engine then lights 16 dB over it at their volumes. The levels step at the cuts as the camera does, as every placed sound's do (D329). The figures are the owner's to tune in G0's listening.

**The thrusters' two pushes.** `Arrival::ThrustShare` is 1 while the thrusters push the ship into its turn and out of it, 97.2 to 98.7 s and 101.7 to 103.2 s (`ARRIVAL_TURN_BURST_MILLISECONDS`), and `ARRIVAL_THRUSTERS_BRAKING_SHARE`, 0.6, for the rest of the way to the lock, where C-40 had 1 through the whole turn. The voice's level follows over 200 ms (`THRUSTERS_CHANGE_MILLISECONDS`), as it did at the turn's end, so no step is heard as a click.

**The docking.** The side shot now runs to 109.2 s (ADR-073), so the clamps' 1.2 s at the lock, from 107.2 s, are heard out from the camera that saw the ship dock, where C-39 cut to the bell 0.8 s into them. The vents fall silent 8.0 s after the film's last cut at 121.7 s, with the core, as before.

**The placeholder** (`MakePlaceholderSounds.py`), mono 16-bit at 44,100 Hz: `CoreFlow.wav`, 4 s, noise under about 600 Hz with its lowest octaves taken off, breathing once a loop, over the turbopumps' hum at 30 Hz and its harmonics to 240 Hz, two thirds of the 45 Hz they turn at in `ShipEngine.wav`; 352,844 bytes, −9.0 dBFS peak and −20.6 dBFS RMS, 55 per cent of its power under 100 Hz and 25 per cent over 200 Hz, where a tablet's speakers give it. Its seam is a step of 0.002 against a largest step of 0.024 within the file. It is made last, so the fifteen files before it are the bytes they were, and the script writes the same bytes at every run. Both projects copy it, and `GameSoundTests` reads all sixteen.

**Untouched.** `AudioEngine`, the buses, the settings and the quiet on losing attention. The save, the logs and the wire, as the arrival's own.

**Tests.** `ArrivalSoundsTests`: the flow's share while the core warms and none once it burns; the thrusters whole for the turn's two pushes. `SoundscapeArrivalTests`: the flow as the film's first voice, one voice growing with the heat, gone under the engine, and ended with the arrival; and muted, or with the music off, the arrival's voices still following the film.

**Not done here.** Hearing any of it. Whether the flow should be heard at all from behind Command, and its level against the engine's, are for the owner's first listen at G0's day 0 (D339).


## Amended, 18 December 2026: the ear moves with the operated camera (C-45)

The arrival's camera is operated in every shot (D354; ADR-073, amended the same day), and the ear is the camera, so each placed sound is heard from where the camera now stands. No sound, source, volume or moment changes, and the camera still gives no velocity, so its moves shift no pitch. The figures are the game's code's at the tablet's frame, measured on Linux; the phone's and the desktop's agree to 0.1 dB. Nobody has heard it.

- **The core's flow.** In shot 4 the camera falls back from rest to rest, so the ear is 448.0 m from the bell at 55.7 s, −51.0 dB, where C-44's table has 426.9 m and −50.6 dB; at the cut it is the 475.3 m it was. In shot 5 it closes from 34.0 m at 64.0 s to 30.0 m at 70.0 s and 27.0 m from 75.0 s, all inside the 40 m the flow is whole to (`CORE_FLOW_FULL_METERS`), so the table's three levels there stand.
- **The thrusters, the vents and the clamps from the side.** The camera closes from 240 m to 205 m and goes 9° round the docking, where it stood still some 230 m off. The thrusters are 238.3 m off at the cut-off, −12.0 dB, and 205.1 m off at the lock, −10.7 dB, where C-40 has −11.7 dB throughout. The two vents are no longer at one distance, since the camera is not square to the station: 230.9 and 245.7 m at the cut-off, −17.7 and −18.3 dB, and 198.4 and 213.1 m at the lock, −16.4 and −17.0 dB, where C-40 has 223 m and −17.4 dB. The clamps, at the lock, are 205.4 m off as they close, −6.3 dB, where C-40 has −7.2 dB.
- **The vents on the ember.** The camera draws back, so each vent is 33.7 m off at 109.2 s, −1.0 dB, 37.2 m at 115.0 s, −1.9 dB, and 40.6 m at the last cut, −2.6 dB, where C-40 has 36.6 m and −1.7 dB throughout. The vents fall with the core as they did, and by 1.6 dB more with the camera.

`ArrivalSoundsTests` and `SoundscapeArrivalTests` pass unchanged. The figures remain the owner's to tune in G0's listening.


## Amended, 18 December 2026: the premise spoken (D356)

The owner supplied `Intro1.wav`, a voice reading the premise's first line, to be heard as that line is shown and kept in step with it. It was written on Linux as C-44's was: `Arrival.cpp` and `Soundscape.cpp` compiled with g++ 13, and the new tests run there against a stand-in for the engine and for CppUnitTest. `AudioEngine.cpp` is unchanged. Nobody has heard it.

**The film decides, the sound follows.** `ArrivalPremiseVoiceAt` reads the line of the shot that runs from `ARRIVAL_SHOTS` on the film's clock, the clock the words are drawn on, and gives it from the line's laying in until it begins to fade, `lineUntilMilliseconds` less `ARRIVAL_LINE_FADE_MILLISECONDS`, with whether its voice may still begin: within `ARRIVAL_PREMISE_VOICE_LATE_MILLISECONDS`, 250 ms, of the laying in. `ArrivalHearing` carries it, so the sound reads no clock of its own and cannot drift from the picture by more than a frame and the device's latency.

| Line | Laid in | Begins to fade | Longest voice heard |
|---|---|---|---|
| 1, "You are not the first to come to Valen." | 1.2 s | 8.0 s | 6.8 s |
| 2, "StarWatch sent an expedition before you, and it never sent word home." | 26.7 s | 31.5 s | 4.8 s |
| 3, "Its ships are still out there, dark, where they stopped." | 41.0 s | 50.0 s | 9.0 s |

**`Soundscape`.** It reads `Intro1.wav`, `Intro2.wav` and `Intro3.wav` at the start (`PREMISE_VOICE_SOUND_FILES`); a file that is not there is named to the debugger and its voice is silent, as every sound's. A line's voice is played once in an arrival, plain on the effects bus at `PREMISE_VOICE_VOLUME`, 1.0, on the first frame its line may begin; it is stopped over the line's fade, 500 ms, on the first frame its line is no longer given, which is the line's fade, a skip or the film's end; and `EndArrival` stops it with the rest. The arrival draws at the display's pace through the black and the lines (`STATION_FRAME_MILLISECONDS`), so the voice begins within one frame of the line. Under reduced motion the arrival is skipped on its first frame, the film stands at its last cut, and no line is given.

**The quiet on losing attention** (D329) holds a voice begun, as it holds every voice, while the film's clock runs on. Back before the line fades, the voice resumes where it was, late by the time away, and still ends with the line; back after, it is ended on the first frame. A line laid in while the player was away is not spoken.

**`Intro1.wav`**, as the owner supplied it: mono 16-bit at 44,100 Hz, 2.59 s, 228,174 bytes, −6.7 dBFS peak and −25.9 dBFS RMS, its speech from 0.14 s to 2.14 s. Both projects copy it, and `GameSoundTests` reads all seventeen. `MakePlaceholderSounds.py` makes no stand-in for it: a placeholder voice would say nothing.

**Untouched.** `AudioEngine`, the buses, the settings, the placed sounds and the music's wait for the lights. The save, the logs and the wire, as the arrival's own.

**Tests.** `ArrivalSoundsTests`: each line given from its laying in until it fades, beginning only in its first 250 ms, and none after a skip. `SoundscapeArrivalTests`: a line spoken once by one voice while it stands, ended as it fades and with the arrival, the next line its own voice, and a line whose moment was missed not spoken.

**Not done here.** Hearing it. Its level against the core's flow and the engine, and whether a third slider is wanted for voice, are the owner's at G0's listening.


## Amended, 18 December 2026: the voice's bus and slider (D361)

The owner chose a volume of its own for the spoken word over the leader's reading in D356, which had put the premise on the effects bus. It was written on Linux: `Settings`, `SettingsPage` and `Soundscape` compiled with g++ 13 against the screen preview's objects, with `SystemBench`, and their tests run there under a stand-in for CppUnitTest and one for the engine. `AudioEngine.cpp` was not compiled; CI's MSVC build is its first. Nobody has heard it.

**The bus** (`AudioBus::Voice`, `AUDIO_BUS_COUNT`). `AudioEngine` makes a third submix voice beside the music's and the effects', as it makes them, and keeps a volume for it as for them; the arrays that were two are the bus count. A new device forgets every bus's applied volume, the third's too, so the next pass sets each. Placed voices still go to the effects bus: nothing spoken is placed.

**The setting** (`Settings::voicePercent`, `VoiceVolume`). The file gains a line, written between the effects' and the mute: `MusicVolume 100`, `EffectsVolume 100`, `VoiceVolume 100`, `Mute off`. It is read as the other volumes are, a whole percent from 0 to 100, the first of two standing. A file written before it has no such line and refuses nothing: the voice is at its default, 100. `Settings` keeps the member after `muted`, so that a settings value written as the three it had still means what it said. `Soundscape::Apply` sets the voice's bus by the same square law and the same mute.

**The page.** A third slider, "Voice", under "Effects" and over "Mute all sound", the same row as the others: its word and its percent, then the slider a full target tall (`SETTINGS_VOICE_SLIDER`). The page takes the height under the bar on every size, so it adds no scrolling. On the test bench's phone, tablet and desktop each of the four controls is on the page and 9 mm tall.

**The premise** plays on the voice's bus, at `PREMISE_VOICE_VOLUME`, 1.0, as before.

**Untouched.** The save, the logs and the wire: the settings never reach them. The music's and the effects' buses, and every sound on them.

**Tests.** `SettingsFileTests`: the voice's default, its line written and read back, and a file kept before it, which refuses nothing and leaves the voice whole. `SoundscapeSettingsTests`: the voice's bus from its percent and silent muted. `SettingsPageTests`: the slider on the page at every size, between the effects' and the mute, moving the voice alone. `AudioEngineTests`: a third bus whose volume is its own.

**Not done here.** Hearing it, and the slider on the owner's device.


## Amended, 20 December 2026: the first line heard after any launch, and the station's voice (D370)

The owner heard `Intro2.wav` and no `Intro1.wav` on Windows, with nothing named to the debugger. Nothing had failed. It was written and its tests run on Linux, as D361's were: the arrival's, the soundscape's and the settings' suites, 112 tests, against the screen preview's objects. `Client.cpp` is Windows-only and was not compiled here; CI's MSVC build is its first. Nobody has heard it.

**Why the first line was silent.** `Client` made the arrival as the save was read (`m_startup`'s "save read"), and the arrival's clock started there. The window, the device, the swap chain, DirectWrite and the station's parts come after that mark, before the first frame, so the film's first frame came some way into it. D356 began a line's voice only on a frame within 250 ms of its laying in at 1.2 s; a first frame after 1.45 s left the line unspoken for good, and the black and the line's fading in were never seen. The second line, 26.7 s in, came on steady frames. The engine was not at fault: a voice asked for before its file is read waits for it.

**The film runs from its first frame drawn.** `ArrivalScreen::StartAt` gives the arrival a new start before its first frame, and `Client::ShowArrival` calls it once, at the first frame it draws of each arrival (`m_arrivalDrawn`), the launch's and a developer's new run's alike. Nothing of the arrival is read between its making and that frame but `Covers`, which is true from any start in the past.

**A line's voice begins on the first frame its line stands.** `ArrivalPremiseVoice` loses `mayBegin` and `ARRIVAL_PREMISE_VOICE_LATE_MILLISECONDS` goes, so a slow frame delays a voice by that frame and no more. `Soundscape` keeps what the window did: `SetAttending(false)` marks the player away, and the next arrival frame that finds a line standing whose voice is not the one playing marks that line spoken, so it is not begun. The mark is cleared on the first frame heard with the player back. A voice begun before the player left is the one playing, is held by the engine's quiet as before, and goes on.

**The station's voice** (`Intro4.wav`, `LIT_VOICE_SOUND_FILE`). `ArrivalHearing::lit` is true from the press on, `Arrival::RisingMilliseconds` having a value, the press's own frame included, since the hearing is taken after the frame's input is read. On the first such frame `Soundscape` plays it once on the voice bus at `LIT_VOICE_VOLUME`, 1.0, and `EndArrival` leaves it to play out, so it is heard over the climb, its skip and the base screen. Until the owner supplies the file it is named to the debugger as silent, as any missing sound is, and no project copies it.

**The projects** copy `Intro2.wav` and `Intro3.wav`, which main had left uncopied and `CheckProjectFiles` red, and `GameSoundTests` reads all nineteen.

**Tests.** `ArrivalSoundsTests`: the lines' windows without a time to begin in, the station heard lit from the press's own frame on, and an arrival started at its first frame five seconds after it was made opening on the black, its first line 1.2 s later. `SoundscapeArrivalTests`: a line spoken on whatever frame first finds it, a line laid in while the player was away not spoken and the next one spoken, a line begun before the player left going on, and the station's voice played once and not stopped with the arrival. A stand-in engine whose `Stop` ends a voice shows the last; against the real engine never started, as in CI, a stopped voice still stands, so there it holds only that the voice was played.

**Not done here.** Hearing it, and how long the owner's launch takes before its first frame.

## Amended, 20 December 2026: the charter's voice, as the charter comes up (D373)

`Intro4.wav` speaks the charter, "Your charter: restore the outpost.", and the owner heard it after the press, the words already gone. It was moved to the words, and the owner's entry for it in `VectorZero.vcxproj` copied it only for Debug|ARM64. It was written and its tests run on Linux, as D370's were: the arrival's, the soundscape's and the settings' suites, 114 tests, against the screen preview's objects. Nobody has heard it.

**The hearing.** `ArrivalHearing::lit` becomes `ArrivalHearing::charter`: true while `Arrival::ControlShare` is above 0, the frames the charter is drawn with the control (D352), and on from the press, `Arrival::RisingMilliseconds` having a value, since the control's share falls to 0 at the press. `Soundscape` plays `CHARTER_VOICE_SOUND_FILE` once on the voice bus at `CHARTER_VOICE_VOLUME`, 1.0, on the first such frame, and `EndArrival` still leaves it to play out. The constants and the member are renamed from `LIT_` and `m_litVoice` to say what is spoken. Unskipped, the lock is reached 121.7 s into the film and the control begins to rise 1.5 s later, at 123.2 s, so the voice cannot meet the premise's, whose last line is gone at 50.5 s.

**The projects.** `VectorZero.vcxproj` names `Intro4.wav` beside the other sounds, its destination unconditioned, and `NeuronClientTests.vcxproj` names it too, which main lacked. `CheckProjectFiles` now refuses a game file whose `DestinationFolders` is conditioned: on every other configuration MSBuild copies it to `$(OutDir)` instead, where the game does not look. `TestCheckProjectFiles` plants one. The filters give `Main.cpp` its `Entry` filter back, which a rewrite of the file in Visual Studio had dropped. `GameSoundTests` reads all twenty.

**Tests.** `ArrivalSoundsTests`: the charter not heard in the film, nor at the lock before it is drawn, heard on its first drawn frame, on the press's frame and after; and after a skip at once. Heard from the press only, as D370 had it, three of these fail. `SoundscapeArrivalTests`: the charter's voice played once and not stopped with the arrival.

**Not done here.** Hearing it.

## Amended, 20 December 2026, for the arrival review (D397)

ADR-073 gives the revised shot order. ArrivalPremiseVoiceAt reads the same cue as the caption. The three voice windows now run from 1.2 to 8.0, 26.5 to 31.5 and 34.0 to 39.5 seconds. The second recording lasts 4.754 s. A frame 200 ms late still leaves about 46 ms before its fade. The third voice ends before the station view. D373 still controls Intro4.

The empty lock moves the ear kilometres from the warming bell before the close view at 64 s. The engine and low flow crossfade over 350 ms and cutoff takes 350 ms. Squaring the thruster share leaves braking at 36 percent of either push. The vent share is also squared before its terminal fade. The regenerated loops stagger the valves and remove the periodic swell shared by the vents. DockClamp keeps one trigger and its 1.2 s duration. Frame resonances at 143 and 226 Hz carry the impact above the bass, followed by the jaws at 180 and 290 ms. Earlier distance and level measurements refer to the old framing.

## Amended, 27 December 2026: the film's score (D437)

The owner's `AmbientIntro.wav` plays under the arrival film, which had no music since D330. Nobody has heard it in the game yet.

**In time with the film.** `ArrivalHearing::filmMilliseconds` is the film's clock while the film runs, and nothing from the last cut or a skip. `Soundscape` begins the score on the first frame that has it and stops it over 500 ms on the first that has not. `AudioEngine::PlayInTime` plays a sound once in time with a picture: it keeps when the sound's first frame was due, and begins the voice at the frame that moment gives (`FrameReached`, `XAUDIO2_BUFFER::PlayBegin`). So a file read late, a quiet on losing attention (D329) and a device made again all join where the film then is. After the quiet, the voice held by `StopEngine` is let go and begun again; a voice past its sound's end is ended. Every other voice still holds its place through the quiet, as before.

**The levels.** Measured with ffmpeg's `ebur128` on the files as committed: the track is -23.6 LUFS over its whole length. Under the second line's voice it is -28.9 LUFS against the voice's -26.9, and under the third's -26.1 against -27.1. So `Soundscape` plays it at 1.0, and at 0.35, -9.1 dB, while a line's voice may speak, moving between them over 500 ms: the voice then stands 11.1 and 8.1 LU over it.

**The track against the film.** 48 kHz stereo 16-bit, 129.0 s, 24.8 MB held in memory. It is silent to 11.7 s, silent again from about 91 to 109 s, and from about 122 s to its end, so the last cut at 121.7 s takes nothing audible from it. Its loudest passage is from 76 to 81 s, -18 dBFS RMS, as the film cuts behind Command.

**A run a developer begins** opens on its film with the last run's background still playing. `Soundscape::BeginArrival` now ends that background, and what an arrival before it still plays, so that the film has its score alone.

**Tests.** `AudioEngineTests`: the frame reached before, in and past a sound. `SoundscapeArrivalTests`: one voice through the film, standing down for a line, kept through a quiet, gone at the last cut; and a film begun over the background. `ArrivalSoundsTests`: the film's time until the last cut, and none after a skip. These ran on Linux under a stand-in for CppUnitTest. The engine's joining ran there too, against a stand-in for XAudio2 that records what it is asked: after a quiet and after a lost device the voice began again at the film's moment. XAudio2 itself has not run it.

**Not done here.** Hearing it, and the memory's cost on the tablet.

## Amended, 27 December 2026: one click for a window opened (D438)

The owner heard two sounds for a click that opened a window. C-38 meant one: a frame plays one interface cue, a sheet opened over a press. But the press is counted on its own frame and the sheet is first drawn on the next, so each played. Measured on the bench at the three sizes: the gear, a site's mark and the crosses are activated on frame 0 and the sheet opens or begins to close on frame 1; after a jump from the map it opens some 16 frames of 16 ms later, as the glide ends.

**`PanelOpen.wav` and `PanelClose.wav` are gone,** with their `ControlCue`s and `Ui::SheetsClosed`. `ControlCue::Press` is now an activation, or a sheet opened on a frame that a tap or a key reached (`Ui::TappedOrKeyed`). The second is for what is no control: a body of the map, tapped or reached with Page Down, opens its card on the input's own frame with no activation counted. A sheet that a control opened comes on a later frame, with no tap or key of its own, and adds nothing however late it is drawn.

**Tests.** `CueTests.AWindowOpenedClicksOnceAndEscapeClosesItInSilence` counts the cues over 31 frames on the three sizes: the gear, its page's cross, a body tapped and Page Down one each, and Escape none. `CueTests.EachInterfaceCueIsFiredByItsEventAndByNothingElse` and `UiTests` hold the rule and the input it reads. They ran on Linux under a stand-in for CppUnitTest.

**Not done here.** Hearing it.

## Amended, 27 December 2026: the gear's menu (D439)

It is recorded here because the gear and the Settings page are this ADR's. It was written on Linux: `TopBar` and `SystemScreen` were compiled and tested there; `Client.cpp` and `Window.cpp` were not, and CI's MSVC build is their first compile.

**The menu** is a `Ui::Popover` that `TopBar` draws on the gear, 40 mm wide, with two Quiet buttons each a full target tall. `TopBarResult::settings` is now Settings chosen, or the gear tapped while the page is open, which closes the page as before. The gear's place, width and target are unchanged.

**Quitting** goes the one way there was. `TopBarResult::quit` passes through `SystemScreenResult::quit` to `Client::ShowBase`, which calls `Window::RequestClose`. That posts `WM_CLOSE`, the message Alt+F4 ends in, so the loop ends, `Client::Finish` closes the visit and saves the run, and the swap chain is released before the window is destroyed (ADR-002). Settings are already written: the page closes, and keeps what changed, before the menu can open.

**Tests.** `SettingsPageTests`: the menu's two items on the three sizes, a full 9 mm each, Quit game asked for once, and Escape and the gear closing the menu and leaving a site's sheet open. `CueTests`: one click for the gear and one for Settings.

**Not done here.** Quitting on a device.
