# Vector:Zero: Sound

**Status.** D437 and D438, taken by the owner on 27 December 2026, give the arrival film a score and a window opened one click. D397 updates the arrival timing and mix. The earlier decisions are D328, D329, D330 and D332, taken by the owner on 17 December 2026, D337, D351, D356 and D361, taken or confirmed on 18 December 2026, and D370 and D373, taken on 20 December 2026. Statements marked **a reading** are the leader's, and stay readings until the owner confirms them. How the build does it is ADR-082.

## 1. What is decided

**Decided (D328). The game has sound.** It plays background music and event sounds, from WAV files the owner supplies under `GameData/Audio`, through XAudio2 with X3DAudio for sounds placed in the world. Until the owner's files are there, placeholders made by a tool stand in under the same names.

**Why.** In the owner's words on 17 December 2026: "add XAudio2 and 3D audio to the game code and support event sounds and background music using wav files as source", with a background for the start and an engine for the ship that arrives as its test.

**Decided (D328, as D330 amends it). The background plays from the launch of a restored run,** from the moment the device is ready. **On a new run the background waits for the lights (D330):** the film has a score of its own (D437, below), which is gone before its last cut, and the background enters when the station is brought up and plays on. A skipped arrival is quiet until then too. **Set aside (D330):** the loop under the whole arrival, as first built.

**Decided (D437). The arrival film has a score,** by the owner's request of 27 December 2026: `AmbientIntro.wav`, the owner's track, plays once on the music bus, in time with the film from its first frame. It takes up one of the two pieces D330 had set aside. The leader's readings, for the owner to hear on a device:

- **It ends with the film.** At the last cut, or at a skip, it dies away over half a second, so the whole station stands in silence and the background still enters at the lights. Reduced motion shows no film and plays no score.
- **It keeps the film's time.** The film runs on while the player is away (D329), so back at the game the score is joined where the film then is, and its cuts still land.
- **It stands down for the voice.** While a line of the premise may be spoken it falls by 9 dB over half a second, and comes back as the line fades. As supplied, track and voice are about as loud as each other there; so lowered, the voice stands 8 to 11 LU over it.

**Decided (D328). The arrival's engine is heard from where it is while it burns,** panned, quietened with distance and shifted in pitch by the ship's speed. **Sound is an exception to D193:** in vacuum nothing would carry the engine to the camera, and the owner chose to hear it. It was the one exception until D355 made the burn's plume the second.

**Set aside:**

- The engine heard as a rumble through the hull, as if the player were aboard: true to D193, but the camera is not aboard, and the owner chose the ship heard from where it is.
- Both at once, the rumble and the placed engine: the hardest of the three to justify under D193, for little the placed engine does not give.

**Decided (D329). Three families of events have sounds,** by the owner's choice of 17 December 2026:

- **the interface:** a button pressed, an order confirmed, a window opened (D438). These play plain, on the effects bus, not placed in the world;
- **reports and alerts:** a cue when a report arrives, such as an order done or an outpost under assault, and a stronger one for a threat. These play plain too;
- **world events:** what the 3D views show happening, such as a ship departing or arriving, or weapons. These are placed, heard from the camera as the arrival's engine is.

Which cue each event gets is named as each is built. **The interface's, the reports' and the alerts' cues are built (C-38),** each a WAV file of `GameData/Audio` under its name, a placeholder until the owner's own replaces it, and each fired by the client from what it already shows, never by the deterministic core (`GameApp/Cues.h`, ADR-082):

| Event | File | Fired by |
|---|---|---|
| A control activated by a tap, a click or Enter: a button, a tab, a card, a mark of the world | `UiPress.wav` | `Ui::Activations()`, read by `Client::Redraw` after the system screen's frame |
| A window opened by a tap or a key on no control: a body of the map, or Page Down through them (D438) | `UiPress.wav` | `Ui::SheetsOpened()` on a frame of `Ui::TappedOrKeyed()` |
| An order sent | `OrderConfirmed.wav` | `SystemScreenResult::queued`, the moment D331's stroke shows |
| A new card of the log or of what requires attention: news such as an order done, a decision, an offer, a request | `Report.wav` | `SystemScreen::CueCards()`, a card not shown on the frame before |
| A new card of a threat: a raid to answer, an assault, a siege, a store losing its output | `Threat.wav` | the same, for a card marked a threat |
| The arrival film's score (D437) | `AmbientIntro.wav` | `ArrivalHearing::filmMilliseconds`, plain on the music bus, in time with the film |
| The core's low flow while it warms, before the burn (C-44, D351) | `CoreFlow.wav` | `Arrival::WarmingShare`, placed at the bell's exit |
| The premise's three lines spoken, each as it is laid in (D356) | `Intro1.wav`, `Intro2.wav`, `Intro3.wav` | `ArrivalPremiseVoiceAt`, plain on the voice bus (D361) |
| The charter, "Your charter: restore the outpost.", spoken as it comes up at the lock (D370, D373) | `Intro4.wav` | `ArrivalHearing::charter`, plain on the voice bus |
| The arrival's thrusters, from the cut-off to the lock (C-40) | `ThrusterBrake.wav` | `Arrival::ThrustShare`, placed at the ship's belly |
| The arrival's cooldown, from the cut-off until the core is cold (C-40) | `VentHiss.wav` | `Arrival::VentShare`, placed at the ship's two side vents |
| The arrival's docking (C-40) | `DockClamp.wav` | `Arrival::DockedOnCourse`, placed at the lock |
| A ship backing off its berth, or coming into it (C-40) | `ShipThrusters.wav` | `BaseScreen::Hearing`, placed where the ship is drawn |
| A ship leaving on its drive, or arriving on it (C-40) | `ShipDrive.wav` | the same |
| A ship arriving held at its berth (C-40) | `BerthClamp.wav` | the same, as its arrival ends, placed at its berth |
| The Shield struck (C-40) | `ShieldStrike.wav` | the same, placed where the strike lands |

**Decided (D337). Every new card sounds, and a press is every activation,** by the owner's choice of 18 December 2026 in C-38's review and the owner's confirmation of the leader's reading:

- **Every new card sounds.** A raid to answer, the assault and an output lost play the threat's cue; every other new card of the log or of what requires attention plays the report's, offers and requests included.
- **A press is every activation,** the world's marks included. A drag, a pan or a pinch is none, and plays nothing.

**Decided (D438). One action makes one sound, and a window opened makes the click,** by the owner's request of 27 December 2026: a click that opened a window was heard twice, its own click and then the window's rush of air, which the owner does not like. The rush of air is gone, for closing as for opening. The leader's readings, for the owner to hear on a device:

- **A control still clicks when it opens nothing,** since a press without a sound says nothing of whether it landed.
- **A window opened without a control clicks too:** a body tapped on the map, or reached with Page Down. By touch it is as by the mouse. A window that only comes back into view, as a tab is changed by its key or a glide ends, adds nothing.
- **A window closing has no sound of its own.** Its cross clicks, as a control; Escape is silent.
- **Selecting something in the world without opening a window is as it was:** a site or a mark that is a control clicks, and another body of the map tapped while the card is open, or empty space, is silent.

**Set aside (D438):** no sound for a press, and the click for a window opened alone, which leaves a button that opens nothing silent.

**As built.** A frame plays one interface cue at most, an order sent before a press. It plays one cue of what arrived at most, a threat over a report. A launch, a restored run and its catch-up play none for what is already shown. While the player is away nothing plays, and the first frame back plays one cue for everything that arrived meanwhile, a threat if any of it was one.

**Decided (D329). The arrival's thrusters, the cooldown's vents and the docking are placed, as its engine is:** each is heard from its own nozzle, vent or clamp, from the camera, under D328's exception to D193. Placeholders stand in until the owner's files.

**Decided (D329, as D361 amends it). The player has a music volume, an effects volume, a voice volume and a mute,** a volume for each bus and the mute over all three. They are kept between launches, apart from the run's save, which they never reach.

**Decided (D337). A volume follows the square of its slider,** by the owner's confirmation of the leader's reading in C-38's review: a bus's gain is (percent / 100)², so the slider's middle is −12 dB, and a step along it is heard as about the same change wherever it is taken.

**Decided (D332). The volumes and the mute live on a Settings page,** by the owner's choice of 17 December 2026: a gear on the top bar of the Outpost and System map screens leads to it, by the first item of the menu the gear opens (D439, `UIDesignSystem.md` 6.1). It holds sound now, and is where any later setting goes. **Set aside:** a speaker button on the top bar opening a small panel, which keeps the mute nearer and leaves later settings without a home; and keys alone, which give a tablet or a phone no control.

**Decided (D337). The page shows only its controls,** by the owner's choice in C-38's review: the heading SOUND over the music's slider, the effects' slider, the voice's slider (D361) and the mute, with no line about where they are kept. As built (ADR-082), it is a sheet with its cross and no footer, over all under the bar on a phone, in the rail's place on a tablet and 105 mm wide at the right on a desktop. Escape closes it and nothing under it, by the owner's confirmation of the leader's reading.

**Decided (D329). The game falls quiet when it loses the player's attention:** minimised, behind another window, or suspended on the tablet. All of its sound fades out over about half a second, and fades back in on its return, with the background where it was.

**Set aside (D329):**

- No event sounds until the base screen settles.
- The arrival's other sounds heard plain, or left silent.
- One master volume, a mute alone, or no setting at all.
- Quiet only when minimised, lower rather than silent, or playing on.

## 2. Readings

**A reading. The camera is a point of view, not a body:** its moves shift no pitch. Its crane move closes on the ship at up to 128 m/s in the burn's last second, and would raise the pitch the braking had lowered (ADR-082).

**A reading. Half the Doppler shift is heard:** at the whole, the engine starts near half an octave high; at half, 1.18 times, falling to 1.02 at the cut-off.

**A reading. The background loops on for as long as the game runs,** once it has begun: from the launch of a restored run, and from the lights of a new one (D330). "From launch" said where it starts, not where it ends.

**A reading. The piece that enters at the lights is the background itself,** begun there, until the owner supplies a piece of its own for the moment under another name.

**A reading. The settings are kept in a file of their own, by the device,** beside the runs and never in one: a new run, or a run restored from elsewhere, finds the volumes as the player left them here.

**A reading. The world events placed are a ship leaving its berth, a ship arriving at it, and the Shield struck,** the leader's of 18 December 2026 for D329's third family, and only what the base view already draws: a ship leaving backs off on its thrusters and its drive takes it (C-18), heard from where it is drawn, on the frame its move starts, until the map takes it; a ship arriving does the same backwards, and the clamps hold it at its berth as its move ends; and a raider's fire landing on a built Shield (C-21) is heard where it lands, once, at the strike's moment. Each is read from the view's own drawing, never from the run, and none plays on the map, while the player is away, or for a ship at rest. **Left out:** the map's darts and orbits, since the map is a chart at the scale of astronomical units, where a sound placed at a dart would place it nowhere a listener could be; the wreck of the first expedition, which is dead; and the light climbing as a station is brought up, which is not in D329's words and where the music enters (D330). It stays a reading until the owner hears it at G0.

**Decided (D351). The core's low flow is heard while it warms,** by the owner's confirmation of 18 December 2026 of the leader's reading on the owner's brief for the film's polish, which asked what physically sourced sound could carry the 87 s before the burn with the opening left silent. The core is brought up from 54.7 s at a flow of hydrogen too small to brake the ship (D333): that flow is heard, placed at the bell as the engine is (D328), as loud as the core is hot, and it gives way to the engine as the burn starts. It is next to nothing from behind the ship and from behind Command and present close on the bell, so the film's first 55 s hear nothing of the ship, only the premise spoken (D356) and the score (D437). **Left out:** an ambience of the ship under the coast, which no source in the picture makes; and the wreck, which is dead. How loud it stands against the engine is the owner's to hear at G0 (D339).

**Decided (D356). The premise is spoken,** by the owner's request of 18 December 2026, with the first line's voice, `Intro1.wav`, as its test, and the owner's condition that it keep in step with the words. Each of the premise's three lines has a voice of its own, begun as the line is laid in and heard only until the line begins to fade, so that voice and words come and go together. The first is the film's first sound, at 1.2 s, as the black lifts. D351's opening is silent no longer: until the core's flow, some 55 s in, only the premise and the score (D437) are heard.

**Decided (D361). The spoken word has a volume of its own,** by the owner's choice of 18 December 2026 on the leader's question in D356: a third bus, the voice's, with its own slider on the Settings page, under the effects' and over the mute. The premise plays plain on it, at its whole volume, not placed, since it is nobody's in the world. So a player who turns the music or the effects off still hears the story told, and one who wants it quieter than the ship can have it. The mute silences it with the rest. A settings file kept before it has no line for the voice, which then stands at its default, the whole. **Set aside:** the voice on the effects bus, the leader's reading of D356, which muted the story with the clicks; and on the music's, which muted it with the score.

**Decided (D370, as amended by D373). The charter is spoken,** by the owner's request of 20 December 2026: `Intro4.wav`, "Your charter: restore the outpost.", plays once, plain on the voice bus, on the frame the charter first comes up with the control at the lock, and is left to play out, past the press, over the light's climb and the base screen after it. After a skip, and under reduced motion, the control and the charter stand at once, and the voice with them. D370 had it at the press that brings the light; the owner heard it there, after the words, and set it with them (D373).

**Decided (D370). The first line is spoken however long the launch takes.** The owner heard no `Intro1.wav` on Windows while `Intro2.wav` played. The arrival's clock started as the save was read, before the window, the device and the station were ready, so the film's first frame came after its black and the first line's first quarter of a second, and D356's reading that a voice begun later than that is never begun left the line silent. Now the film runs from its first frame drawn, so the black and the first line are seen and heard whole after any launch; and a line's voice begins on the first frame its line stands, however late. **A reading (D370):** a line laid in while the player was away, minimised or behind another window, is not spoken: back, they read it unspoken rather than hear it behind its words. A voice already begun is held by the quiet on losing attention (D329) as every sound is, resumes where it was, and still ends with its line. **Set aside:** D356's quarter of a second, which a launch's first frames, or any one slow frame, could outrun.

**A reading (D356). A skipped arrival speaks nothing more,** and one landed by reduced motion speaks nothing: the premise stands whole at the lock as text (D331).

**A reading (D356). The second and third lines are `Intro2.wav` and `Intro3.wav`.** A voice longer than its line is cut with the line's fade: line 1 gives a voice 6.8 s, line 2 5.0 s and line 3 5.5 s. As the owner supplied them, `Intro1.wav` is 2.59 s, `Intro2.wav` 4.75 s and `Intro3.wav` 4.05 s, so each is heard whole, the second with about 246 ms to spare on an on-time frame.

**Arrival mix (D397).** The second line begins at 26.5 s and the third at 34 s. The core first sounds far away across the empty lock. The braking engine rises and falls over 350 ms. The two rotation pushes stand out above quieter braking and the hiss recedes faster than the heat. Contact at 107.2 s produces one impact with two successive jaws seating. The charter still speaks on reveal and the background waits for activation.

## 3. Open

- How loud the film's score stands, whole and under the voice (D437), for the owner on a device.
- How loud the core's flow stands against the engine, for the owner at G0.

- Whether the world events placed are the right ones, for the owner at G0.
- How the Settings page is laid out, which the owner approves from its pictures on each size.
