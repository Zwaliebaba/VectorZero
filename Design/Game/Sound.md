# Vector:Zero: Sound

**Status.** One decision stands on this page, D328, taken by the owner on 17 December 2026. Statements marked **a reading** are the leader's, and stay readings until the owner confirms them. How the build does it is ADR-082.

## 1. What is decided

**Decided (D328). The game has sound.** It plays background music and event sounds, from WAV files the owner supplies under `GameData/Audio`, through XAudio2 with X3DAudio for sounds placed in the world. Until the owner's files are there, placeholders made by a tool stand in under the same names.

**Why.** In the owner's words on 17 December 2026: "add XAudio2 and 3D audio to the game code and support event sounds and background music using wav files as source", with a background for the start and an engine for the ship that arrives as its test.

**Decided (D328). The background plays from the launch,** before the arrival, from the moment the device is ready.

**Decided (D328). The arrival's engine is heard from where it is while it burns,** panned, quietened with distance and shifted in pitch by the ship's speed. **Sound is the one exception to D193:** in vacuum nothing would carry the engine to the camera, and the owner chose to hear it.

**Set aside:**

- The engine heard as a rumble through the hull, as if the player were aboard: true to D193, but the camera is not aboard, and the owner chose the ship heard from where it is.
- Both at once, the rumble and the placed engine: the hardest of the three to justify under D193, for little the placed engine does not give.

## 2. Readings

**A reading. The camera is a point of view, not a body:** its moves shift no pitch. Its crane move closes on the ship at up to 128 m/s in the burn's last second, and would raise the pitch the braking had lowered (ADR-082).

**A reading. Half the Doppler shift is heard:** at the whole, the engine starts near half an octave high; at half, 1.18 times, falling to 1.02 at the cut-off.

**A reading. The background loops on for as long as the game runs,** under the base screen as under the arrival, and on a restored run's launch as on a new run's. "From launch" said where it starts, not where it ends.

## 3. Open

- Which events have a sound, and which of those are placed in the world.
- The thrusters, the cooldown's vents and the docking.
- A volume setting and a mute, and whether the game falls quiet when it loses the player's attention.
