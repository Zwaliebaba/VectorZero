# Vector:Zero — Arrival cinematic implementation plan

**Proposed for the owner · 20 December 2026 · Engineering baseline `5eaa925e`**

[Read the review](README.md) · [Live plan](../../Plan.md) · [Arrival rules](../../Game/Station.md) · [Audio rules](../../Game/Sound.md) · [Device checks](../../Playtests/C12-RunSheet.md)

**First decision.** Test whether the viewer recognizes the lost expedition's ship when the third line is spoken over it. Use the existing flight, models, dialogue and soundtrack. If the timing alone solves the problem, keep the existing camera. Do not commission art until a clean comparison identifies what the player still cannot see.

This document proposes work. It changes no game behaviour, owner ruling, ADR or playtest criterion. Use the review's recording times to find footage and the film clock below to implement changes. Never encode the recording's launch delay into the film.

## 1. Deliverables, dependencies and limits

| Order | Small change or trial | Review priority | Depends on | Exit evidence | Solo effort |
|---|---|---|---|---|---|
| 0 | Capture the live baseline through the first gameplay action | All | Release builds and fresh test profiles | Reference video, cue sheet, stills and timing logs | Half a day plus device time |
| 1 | Retain one source of timing for captions and voice, test the wreck line | 1 | 0 | Old and revised timing variants, automated boundary tests | 1–2 days |
| 2 | Make the wreck's existing tumble legible | 1 | 1, if timing alone falls short | Blind comparison at real display sizes | Half to 1 day |
| 3 | Remove pointer distraction and improve the charter and captions | 5 | 0 | Mouse, touch, keyboard, muted and reduced-motion checks | 1–2 days |
| 4 | Reframe the station approach and final docking | 3 and 4 | 0–3, approved camera trial | Course comparison, contact sheet and newcomer response | 2–4 days |
| 5 | Diagnose the sky and improve planets and close-up materials | 2 | Approved framing from 4 | Reproduction case, paired native frames and GPU costs | 3–6 days plus any commissioned art |
| 6 | Shape engine, thruster, docking and vent cues | 4 | 0 and stable perspective from 4 | Isolated stems, integrated mix, audio-only identification | 2–4 days plus recording time |
| 7 | Verify the full handoff and choose the cut | All | Selected candidates | Device matrix, comparative playtest and owner disposition | 1–2 days plus recruitment |

Estimates are planning allowances for one developer familiar with the project. Hardware access, new voice takes, asset production and approval time are uncertain. Priorities describe impact. Scheduling the cheaper, reversible work first prevents paying to finish an asset that the approved camera will never expose.

**Preserve throughout**

- One continuous course and the existing simulation clock. No jump in ship position, free camera shortcut through geometry, changed thrust or earlier start of the run.
- Main burn from film 87.2 to 97.2 s, lock at 107.2 s, cooling view at 109.2 s, whole station at 121.7 s. Normal control reveal runs from 123.2 to 123.8 s. After a skip or with reduced motion, the docked control is available immediately.
- A silent, unpowered wreck and station. No evidence of stripping, culprit, working radio or later story reveal. Preserve the [story premise](../../Game/Story.md) and the later opportunity to investigate.
- Skip, look-around, keyboard, touch, reduced motion, voice volume, mute, saves and the separate act of bringing up the station. Keep music for the player's act of restoring power. The fourth spoken cue belongs to the **charter reveal** under D373.
- Respect the single-build window in [Plan §5](../../Plan.md). Establish whether C-13 has been cut. Keep candidates separate during a frozen run and preserve the exact baseline used by G0 and G1B. D372 makes both gates owner-only. Any fresh-viewer comparison below is optional, external to those gates and never a reason to hold up C-13.

**Owner decisions.** Moving the third line challenges the one-line-per-shot treatment. New viewpoints change the shot list and where a drag resets. Treat both as experiments until the owner judges the comparisons. Present each independently. Record adopted rules under [Design/README §4](../../README.md), with their live topic pages, ADRs where applicable, log and plan updated in the implementing changes. Leave this review as a dated record.

## 2. Capture the baseline before editing

Follow [C-12 §§0–8](../../Playtests/C12-RunSheet.md). Use an isolated test profile or the documented backed-up run procedure, preserving any player's existing run. Record revision, configuration, machine, display size, resolution, scaling, sound settings, reduced motion, capture tool and actual input method. Run on Release x64 and the ARM64 tablet. Use development previews to find framing problems, then judge the live renderer on both devices.

1. Make one full capture with the pointer recorded and a second with the capture overlay disabled. Include launch, every shot, an intentional pause at the charter, the press, the 6.5-second climb, the Outpost and a first action. Also press immediately on another run to test voice overlap. Record app-only and full-display views if the margins differ.
2. Log first drawn film frame as time zero. Note first readable caption, voice onset and end, ship state, cut, main thrust, lock, charter reveal, button enablement, press, first light, music onset and first usable Outpost. Distinguish reported delays from expectations. Check the lead-in at multiple cold launches under different loads.
3. Save matched native frames at film seconds 9.5, 26.4, 32.5, 34.5, 38, 42, 51, 58, 64, 73, 76, 82, 93, 95.5, 97.2, 104, 107.2, 109.2, 119, 121.7 and 123.8. Include the frame before and after each cut. Label all comparisons with version, time and display. Use the same settings.
4. Collect `--frame-log` output as C-12 prescribes. Note the GPU results arrive two frames late. Compare per-shot CPU, GPU and station mean and worst times with the same build settings. Repeat unrecorded to detect recorder overhead. Preserve the existing project budgets. Investigate repeatable regressions rather than inferring hardware performance from a 30 fps file.
5. Record the current audio with the normal mix and isolated effects and voice. Inspect the source WAVs before requesting a replacement. A cue missing in a screen recording is not proof of a failed trigger.

**Stop condition.** If the pointer, side bars or diagonal edge disappear in the native rendering, correct the capture setup and strike the corresponding game work. If current main already solves an issue, document the evidence and skip that patch.

## 3. Make the wreck the subject of the sentence

### Change 1 — Caption and speech timing

The [arrival table](../../../GameApp/Arrival.h) can currently express only one premise line per shot. [ArrivalScreen.cpp](../../../GameApp/ArrivalScreen.cpp) reads the shot to paint text. [ArrivalPremiseVoiceAt](../../../GameApp/Arrival.cpp) independently checks the same shot and stops at the start of the fade. Changing just a line number would displace the second cue.

**Trial timing, in film seconds.** The current files were measured at 44,100 Hz by reading sample frames divided by sample rate. Recheck after any asset change. The 0.5 s fade is included in the visible interval. The voice must finish before fade-out begins.

| Cue | Existing visible interval | Candidate visible interval | WAV length | Candidate voice window before fade |
|---|---|---|---:|---:|
| First visitor to Valen | 1.2–8.5 | 1.2–8.5 | 2.586 s | 6.8 s |
| StarWatch expedition | 26.7–32.0 | 26.7–32.0 | 4.754 s | 4.8 s |
| Ships left dark | 41.0–50.5 | 34.0–40.0 | 4.049 s | 5.5 s |
| Charter | First visible charter frame | Unchanged | 3.161 s | Independent of the premise fade |

The second line has only about 46 ms of nominal headroom. Check a slow frame at its onset and listen for the last syllable. If clipped, first try starting the line modestly earlier within the crossing, keeping it clear of the wreck's passage, and repeat the timing tests. Do not extend speech over unrelated text.

1. In a trial build, separate the three ordered premise intervals from the camera table. Keep shot kind, lens, orientation and start times in the shot table. Use one pure lookup by film milliseconds for the active premise, timing bounds and fade state. Use half-open intervals, with a gap between cues 2 and 3. Preserve the existing production timings as the reference variant.
2. Have picture and hearing consume that same lookup. Preserve the first fade from black, the two-line break at the comma, the reading interval before look-away, and reduced motion's complete text. Keep audio onset on the first eligible drawn frame and honour the current focus-loss rules. Never restart a cue on an extra drawn frame or after a drag.
3. Compare the two recordings with all other factors fixed. Check the caption clears the striped disc and does not draw the eye away from the ship. If attention moves to the words alone, try a second pass starting the line just before the strongest silhouette. Do not add a second narrator or label the wreck.
4. Keep Intro4 separate from this change. Verify `ArrivalHearing::charter` is driven by the first charter frame. Test immediate press, delayed press, skip and reduced motion. The line plays once and may finish over the climb or base screen. Silence before activation refers to the score, not this voice.

Extend [ArrivalTests](../../../Tests/GameAppTests/ArrivalTests.cpp) and [SoundscapeTests](../../../Tests/GameAppTests/SoundscapeTests.cpp). Sample one millisecond before, at and after each onset, fade start and end. Include a frame stepping across an onset, repeated evaluation, minimized launch, skip mid-cue, restore after a missed cue and a press during the charter. Verify no duplicated lines, truncated tails, new order or change to the first-session clock.

**Decision.** Prefer timing alone if fresh viewers can identify the derelict and keep track of their own craft. If reading is worse or recognition does not improve, restore the reference timing and test the camera treatment independently.

### Change 2 — Make an existing tumble readable

[ArrivalWreckPose](../../../GameApp/Arrival.cpp) already turns the ship once per 60 seconds about a tipped axis of 0.6 radians. Four seconds reveal only 24 degrees of rotation. Start with the pose phase and profile. Keep the apparent centre, course and light source fixed. Find a crossing where a panel and the long axis visibly change against different bands on Hollin. Test at true screen size.

If still ambiguous, make a modest lens comparison in `HollinCrossing`. Check entry, overlap, exit and visibility at narrow and wide aspect ratios. Retain the scale of the model and the sunlit, unpowered appearance. Improve the operational ship's identity earlier through blue accents and attitude stability. No flashing wreck beacon, powered thruster, visible stripping or forced explanation.

Compare original, timing-only, pose-only and combined variants as needed. Keep the least invasive winner. Test that the wreck never leaks into the other viewpoints and its state cannot be read in premature detail.

## 4. Presentation, start and handoff

### Change 3 — Pointer and lettering

- Trace the pointer from [Window.cpp](../../../NeuronClient/Window.cpp) through the game client and arrival phase. The window class supplies an arrow. First prove where the recorded cursor originates. If it is the application's, request hiding only for an idle pointer over passive film content. Start with a trial 1.5 s idle period. A movement, mouse press, focus change, paused interaction, actionable hover, Skip, docked control or film exit restores it immediately. Keep the standard cursor outside the client. Never swallow the first click or change global pointer settings.
- In [ArrivalScreen.cpp](../../../GameApp/ArrivalScreen.cpp) compare the current type against a trial 15% larger premise and charter. Respect [UI design system](../../UIDesignSystem.md) size and input rules, text wrapping, current reading time and standard touch target. Check long lines at native display scaling. Verify Skip never collides with the text. Keep the full reduced-motion paragraph clear of the control.
- Retain the camera lock at the final cut. Improve perceived contrast between plate, limb and button before adding motion. Compare the lower station against planetary bounce light with all powered lamps off. Confirm the last film frame and first Outpost frame agree in composition.
- Release only when mouse, touch, Enter and Escape give a predictable result. No invisible hovered control, focus trap, pointer left hidden on exit, double activation, accidental run start on Skip or jump in camera position. A muted viewer should be able to explain the goal and identify the action.

### Change 4 — Station coverage and contact

Work from [ArrivalViewAt](../../../GameApp/Arrival.cpp), [the shot table](../../../GameApp/Arrival.h) and the framing and clipping code in [ArrivalScreen.cpp](../../../GameApp/ArrivalScreen.cpp). Start with the two trials below. The [director's cut](README.md) gives the complete alternative. Treat 20 s and 34 s as framing or speech beats within the existing shot unless evidence calls for another cut.

| Film window | Camera instruction | What must remain true |
|---|---|---|
| 40–51 s | Follow the functional ship with reflected light against the unpowered station. Establish which object is closing. | The silhouettes stay separable and the condition of the station remains clear. |
| 51–64 s | Test a station-side view past dark windows and a docking structure. Use foreground parallax as the ship advances. End with the eye near the engine's next screen position. | No clipping, lit rooms, visible wreck or time jump. If this cuts away from the ship too long, retain a shorter insert or move the original camera. |
| 64–95.5 s | Preserve the bell, centred match cut, expansion into empty space and braking. Hide capture distractions before changing exposure. | The ship remains trackable. The heated face retains its cells and colour progression. |
| 95.5–104 s | Preserve the side view, main cutoff and opposing rotation cues. Put sunlight on a useful edge at the lock. | The engine points along the braking course. No extra thrust is invented. |
| 104–109.2 s | Try a closer three-quarter view with the hull and collar both visible, closing gap, contact and a two-second hold. | Contact at 107.2 s and stable lock. Use a continuous push within the side shot if a new cut makes the approach look discontinuous. |
| 109.2–123.8 s | Retain the cooling bell, dead hold, whole-station cut and control timing. | No camera movement at the handoff, no lighting or music before the press. |

A new cut changes shot count, drag reset boundaries and any test keyed by shot index. Audit all consumers of `ARRIVAL_FILM_SHOTS`, `ARRIVAL_SHOTS`, `ShotIndex` and `ArrivalShotKind`. Keep movement, heating, cooling and hearing on absolute film time. Verify camera orientation changes do not create audio pitch changes or sudden unrelated shifts in gain. Test looking away at every changed boundary, including a held drag. Compare the ship transforms at the same film times in both builds.

**Accept** if the additional view communicates something concrete about the abandoned station and players can follow the ship into its berth. If the shot reads as a different ship, a collision or a jump in time, withdraw that angle while keeping the other improvements.

## 5. Improve close-ups in the selected cut

### Change 5 — Sky, planets and machinery

| Task | Implementation | Acceptance and fallback |
|---|---|---|
| Upper-left diagonal edge | Reproduce at recording 00:11.6 and 00:28.5. Compare app-only, native GPU and preview frames. Rotate the camera and vary the aspect ratio to see whether the edge follows the sky or the viewport. Inspect [BackdropPS.hlsl](../../../NeuronClient/Shader/BackdropPS.hlsl) only if it survives capture changes. | No unexplained seam in motion or on the matched stills. Keep an unchanged reference frame. If only an encoder shows the edge, change the export and leave the shader alone. |
| Hollin | Inspect [BaseArt.cpp](../../../GameApp/BaseArt.cpp) and [PlanetPS.hlsl](../../../NeuronClient/Shader/PlanetPS.hlsl). The shader already has band turbulence and storm ovals. Tune the resolved variation and edge falloff at film scale first. Compare a restrained second cloud scale and atmospheric edge only if needed. | Full illumination and recognizable storm structure survive the tilt. The wreck stays legible over both bright and dark bands. Reject shimmer or an added halo that flattens the silhouette. |
| Cradle | Tune the existing ice and lineae at the grazing view behind Command. Check the horizon during the approach and at the button reveal. | A curved icy surface with no distracting jagged scale changes. Retain the charter's contrast and verify the shared Outpost and map views. |
| Seat ship and engine | At recording 01:15 inspect tank caps, restraints, insulation, bell ribs and surface roughness. Compare the existing plating and hot-face light in [MeshPS.hlsl](../../../NeuronClient/Shader/MeshPS.hlsl) with the native result before adding geometry. Add detail only to features visible at actual size. | Heat reads locally without a blown-out disc. Preserve the cell pattern, bell dimensions, exhaust origin and cooling progression. Revert extra detail that disappears at device resolution. |
| Station | Use the selected near view to identify one recognizable detail, such as empty berths or unlit glass. Add material variation before mesh work. Keep lower modules readable by reflected light. | The station looks lifeless but understandable. No artificial signs of power. Confirm ordinary Outpost use after activation and all affected distances. |

For model edits follow [the station asset pipeline](../../../Tools/StationModels/README.md), run [its checker](../../../Tools/StationModels/Check.py) and remeasure clearances and attachment points. Respect the baker's current budgets. For shader changes keep the applicable [preview mirror](../../../Tools/ScreenPreview/Render.py) and [parity tests](../../../Tests/NeuronClientTests/MeshParityTests.cpp) aligned. Review each golden change by eye before accepting it. Compare WARP, live x64 and ARM64. If there is a cost or legibility regression, back out the last isolated change and keep the approved framing. Do not resolve a material problem by increasing global exposure.

## 6. Let the sounds describe the manoeuvre

### Change 6 — Mix first, replace assets second

Use [GameApp/Soundscape.cpp](../../../GameApp/Soundscape.cpp), [ArrivalHearingAt](../../../GameApp/Arrival.cpp), [ADR-082](../../ADR/ADR-082-Sound.md) and [Sound](../../Game/Sound.md). Check each event on the shared film clock in the final camera cut.

| Cue | First adjustment with existing assets | Only if a new asset is needed |
|---|---|---|
| StarWatch | Compare `Intro2.wav` alone, in the voice bus and in the capture. Inspect its onset, word break and end. Preserve the speaker and delivery. | Request a clearer take of the name in the whole sentence. Recheck duration and align to the caption. |
| Core and braking | Follow `CoreFlow.wav` through the lens change. Check that camera position explains gain changes and that braking has a distinguishable onset and cutoff. | Layer a mechanical rise under the existing heat progression without adding a score. |
| Turnover | Inspect `ThrusterBrake.wav` against `Arrival::ThrustShare`. Shape the audible drive and arrest around the actual manoeuvre. Check for audible loop joins and continuous rasp. | Record short, distinct propulsion and arrest textures. If separate sources are needed, derive their placements from nozzle transforms and test both perspectives. |
| Contact | Synchronize `DockClamp.wav` to the actual lock. Keep a single event at 107.2 s, followed by settling before the cut. Keep the visual and audio source on the arriving assembly. | Make an impact, latch and settling tail as one asset. Avoid a powered station response or an unrelated interface chime. |
| Cooldown | Shape `VentHiss.wav` with the pressure decay. Check whether the two vents reinforce a repeated beat. Leave a deliberate quiet hold when the bell goes dark. | Add a brief release and restrained contraction sounds if automation cannot break the repetition. |
| Charter and lights | Retain D373, the independent voice bus, immediate or delayed press and music on light-up. Listen across the transition into the Outpost. | Request new content only for a verified intelligibility problem. |

Compare normal mix, effects alone, narration alone, music off and full mute. On headphones and tablet speakers listen for tails cut by a camera change, false direction, repeated transients and music masking the charter. Check that skipping the approach does not replay missed events. Verify the shipped WAV files with [WavFileTests](../../../Tests/NeuronClientTests/WavFileTests.cpp). If an asset name or count changes, include project packaging, filters and asset-list checks in that change.

## 7. Verify and release

### Change 7 — Choose the smallest version that works

**Optional creative comparison.** Outside G0 and G1B, show each unfamiliar viewer one unlabelled version first. Do not explain the wreck or the expected action. After the first uninterrupted viewing ask the five questions in [the review](README.md). Record the viewer's words, ship identification, voluntary skip point, understanding of the control and what they want to investigate. Test a muted pass separately. If no fresh viewer is available, record comprehension as unverified. The author's own run can verify timing, input and legibility, but cannot establish an uninformed first impression.

**How to choose.** Keep the existing version if it communicates just as clearly. Keep the revised cue alone if it resolves the confusion. Add the station view only if it conveys new information without losing orientation. If the flight still feels long, compare the shorter concept on paper first. A 90-second variant requires a separate course decision, recomputed thermal and motion timing, and another review. Never speed the recording up as evidence.

| Verification | Procedure | Expected result |
|---|---|---|
| Cold launch and focus | Fresh test profile, slow initialization, lose focus before and during narration, return after a line. | First line starts whole on ordinary launch. Focus rules hold. No late catch-up of missed lines. |
| Course and camera | Scrub boundaries in the development harness. Play at normal speed with drag around each changed cut. | Existing physical milestones and contact position hold. No unexpected camera snap, penetration or discontinuity in thrust. |
| Skip and reduced motion | Escape and touch Skip during each line, burn, turnover, ember and climb. Repeat with animation reduction enabled. | Reach the appropriate rest state. The full premise appears with reduced motion. The charter plays once on reveal. Skipping the film never starts the run. |
| Actual activation | Press immediately and after waiting. Watch the full climb and repeat with the climb skipped. Resume a saved run. | Exactly one start. Light and music follow the press. Voice continues as intended. The Outpost is usable and a resumed run never replays the film. |
| Presentation | Desktop and tablet native scaling, narrow preview, muted audio, several text sizes and input changes. | No clipped caption, obscured face, unusable button or pointer over the subject while idle. Keep readings of uncertain behaviour explicit. |
| Performance | Repeat the baseline profile and test the final mix on x64 and ARM64. | Compare the same scenes, measure the cost of changes and resolve regressions before adoption. Leave unavailable device results open. |

**Change discipline.** Use one focused PR per approved implementation change. Follow [AGENTS.md §§3, 6 and 7](../../../AGENTS.md) and the [project checker](../../../Build/CheckDesign.py). Run the affected tests, complete the required configurations and run the real game on the target devices. Amend ADR-073 for accepted timeline, camera or interaction changes and ADR-082 for changed cue semantics. Review ADR-072 and ADR-041 for rendering changes where applicable. Bring the live shot list, C-12 expectations and test fixtures up to date in the same change. Record measured results, the owner's choices and deferred issues. Keep the review as historical evidence.

**Next work session.** Capture the unmodified charter-to-Outpost handoff and create the timing-only comparison of film seconds 26–51. Those two clips answer the first questions before any modelling or new sound production begins.
