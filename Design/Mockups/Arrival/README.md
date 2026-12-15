# The arrival and the switch (C-19)

A new run's first launch, before the run begins (D298, D309, `Design/3DPlan.md` section 5, ADR-073): black, then the stars, Cradle's limb and the premise; the seat's ship braking in to the dark station; docked at Command with the one control; the light climbing; and the base screen with its first hint.

These are pictures of the screen preview's software render of the draw list (`Tools/ScreenPreview`), scenario `arrival`: the first week's real `HostedRun`, not stepped before the run begins, as the client holds it, with the screen's clock moved by `wait:N`. The solids are drawn by `Render.py`'s mirror of `MeshVS.hlsl` and `MeshPS.hlsl`, the bodies by its mirror of `PlanetPS.hlsl`, and the sky by its mirror of `BackdropPS.hlsl`; the type is Inter for Segoe UI. They are not GPU captures, and the station's dark faces are as dark here as the arithmetic makes them, which a display's gamma and a GPU's sampling may not match.

| Picture | Moment | Actions after launch |
|---|---|---|
| `<size>-1-black.png` | black; "Skip" at the top right | `wait:600` |
| `<size>-2-approach.png` | the stars and the limb up, the premise standing; the ship 1.3 km out, braking, tail first | `wait:4400` more, 5.0 s in |
| `<size>-3-look-round.png` | the player, the premise read, having dragged the view some 150 degrees round: Hollin, full, where it truly is, opposite the star; the sky gone round with the camera, and the premise faded aside | `wait:5500`, `pan:-0.85W,0`, 10.5 s in |
| `<size>-4-closing.png` | the ship 0.22 km out, the station looming; the look eased back and the premise with it | `wait:4000`, 14.5 s in |
| `<size>-5-lock.png` | the ship at Command's lock, its turn to nose up nearly done | `wait:6000`, 20.5 s in |
| `<size>-6-docked.png` | docked, the camera drawn back to the whole dark station, the one control | `wait:5000` |
| `<size>-7-climbing.png` | the station brought up 1.3 s before: the light climbing from Command | `tap:Bring the station up`, `wait:1300` |
| `<size>-8-lit.png` | 3.9 s after: the light up, the works on the ice and the free collars' outlines on | `wait:2600` |
| `<size>-9-first-hint.png` | the base screen after the dip through black, 19:00 on day 1, its first hint, "Your first build: a Shipyard", without the premise | `wait:2100`, `frame` |

The phone's are at full size, 780 × 1688; the tablet's, 2560 × 1706, and the desktop's, 3200 × 2000, at half size.

**The light (the leader's review of C-19, ADR-041 and ADR-072 amended).** The ice is lit from its own normal: looking toward the star it is grey, lit at 29 to 45 degrees; turned from it, in the look round, it dims through a sharp terminator to a degree of black night at the horizon. The station's fill is the star's light off the ice, warm white and falling on a wall at about 0.06 of the star's, so the dark station's walls read as dark grey against the stars.

`base-before-tablet.png` and `base-before-phone.png` are the base screen at the first week's start, `system-run` a minute in, as C-16 to C-23 left it: the limb a disc shaded face on and a blue fill from below. `base-after-tablet.png` and `base-after-phone.png` are the same with the ground lit from its own normal, the ice's fill, and the star at the map's bearing and the orbit's 20 degrees (`StationStarSeen`).

Hollin is in the look round alone. At the run's start it stands opposite the star (D193), behind a camera that looks toward the star so that the station is lit from behind; the free look finds it, full. The leader kept that under D193 (ADR-073).

To make them again:

```sh
python3 Tools/ScreenPreview/Build.py
D=~/.cache/VectorZero/ScreenPreview/Driver
$D arrival phone wait:600 dump:1.json wait:4400 dump:2.json wait:5500 pan:-663,0 dump:3.json wait:4000 dump:4.json wait:6000 dump:5.json \
  wait:5000 frame dump:6.json "tap:Bring the station up" wait:1300 dump:7.json wait:2600 dump:8.json wait:2100 frame dump:9.json
for n in 1 2 3 4 5 6 7 8 9; do python3 Tools/ScreenPreview/Render.py $n.json $n.png; done
```
