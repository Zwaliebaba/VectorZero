# The screen pictures: index

Made on 14 December 2026 by the review's leader with `Tools/ScreenPreview/` as it stood at `fc2d9ac`. Every picture is a software preview of the game's own draw list, in Inter where the game uses Segoe UI. None is a GPU capture, and nothing moves between frames (`Tools/ScreenPreview/README.md`).

The pictures are kept outside the tree, in `/tmp/claude-0/s/316927279272/scratchpad/shots/shots/` (the standard shots) and `/tmp/claude-0/s/316927279272/scratchpad/series/` (the series). Only the pictures the record cites are copied into this folder; they are listed at the foot of this file. Each `<name>.png` has `<name>.json.txt` beside it: every text drawn on that screen.

**Not the whole standard set.** `Shoot.py` lists 102 shots. 63 were rendered: a tablet or desktop picture takes several minutes here, so the glide, fade, return and rotation series, which check one motion or one measure each, were left out.

**A shot is made by:** `Driver <scenario> <size> <actions...> dump:<name>.json`, then `python3 Tools/ScreenPreview/Render.py <name>.json <name>.png`. Sizes: `p-` phone, 780 x 1688; `t-` tablet, 2560 x 1706; `d-` desktop, 3200 x 2000.

**The scenarios** (`Tools/ScreenPreview/README.md`, `Driver.cpp`): `base-start` and `base-week1` are the base view over a fixture, at the start and on day 3 at 19:00 with the outpost grown. `base-run` and `system-run` are the base view and the system screen over a real run of the first week, one minute in, at day 1 19:01. The others are that run brought to a moment: `-scout` day 3 10:10, six minutes after the raider scout is sighted; `-assault` day 5 10:40, as the scout reaches Cradle; `-shipyard`, `-ships`, `-lab`, `-offers`, `-traded`, `-trader` with the named thing built or arrived; `-requests` with two requests from a colony at Marrow.

**Correction, 14 December.** The `base-*` scenarios show the developer's bare base view, not the screen a player sees. The client draws the system screen (`GameApp/Client.cpp:420-429`), whose Outpost tab is what the game opens on; `Tools/ScreenPreview/README.md:60` still says `base-run` is what "the default launch opens on", and the leader took it at its word. Seat 4 found this and the leader checked both lines. So the "idle base" and "played base" series below, and the standard shots named `*-base-*`, show the rail and the base's state as the rules hold them, but not the player's Outpost. Seat 4 shot the Outpost tab again on `system-run` (`p-s4-outpost-*`, `t-s4-outpost-*`, in `/tmp/claude-0/s/316927279272/scratchpad/seat4/`). The map series and every `*-system-*` and `*-map-*` shot are the player's screen. A finding about how the Outpost looks rests on Seat 4's stills or it does not stand.

## The series: one run, looked at over a week

`advance:N` moves the real run on by N minutes from day 1 19:01. Three series:

- **idle base**: nobody gives an order. What the world does alone.
- **played base**: a Shipyard and the Shield are queued in the first minute, then nothing more.
- **idle map**: the system map of the idle run, hints closed.

| Name | Size | Moment | Scenario and actions |
|---|---|---|---|
| `d-idle-base-d1-1901` | desktop | day 1 19:01 | `base-run` - |
| `d-idle-base-d3-1900` | desktop | day 3 19:00 | `base-run` advance:2879 |
| `d-idle-base-d7-1900` | desktop | day 7 19:00 | `base-run` advance:8639 |
| `p-idle-base-d1-1901` | phone | day 1 19:01 | `base-run` - |
| `p-idle-base-d2-0800` | phone | day 2 08:00 | `base-run` advance:779 |
| `p-idle-base-d3-1900` | phone | day 3 19:00 | `base-run` advance:2879 |
| `p-idle-base-d5-1900` | phone | day 5 19:00 | `base-run` advance:5759 |
| `p-idle-base-d7-1900` | phone | day 7 19:00 | `base-run` advance:8639 |
| `d-idle-map-d1-1901` | desktop | day 1 19:01 | `system-run` hint tap:System map settle |
| `d-idle-map-d3-1900` | desktop | day 3 19:00 | `system-run` advance:2879 hint tap:System map settle |
| `d-idle-map-d7-1900` | desktop | day 7 19:00 | `system-run` advance:8639 hint tap:System map settle |
| `p-idle-map-d1-1901` | phone | day 1 19:01 | `system-run` hint tap:System map settle |
| `p-idle-map-d2-0800` | phone | day 2 08:00 | `system-run` advance:779 hint tap:System map settle |
| `p-idle-map-d3-1900` | phone | day 3 19:00 | `system-run` advance:2879 hint tap:System map settle |
| `p-idle-map-d5-1900` | phone | day 5 19:00 | `system-run` advance:5759 hint tap:System map settle |
| `p-idle-map-d7-1900` | phone | day 7 19:00 | `system-run` advance:8639 hint tap:System map settle |
| `d-played-base-d7-1900` | desktop | day 7 19:00 | `base-run` tap:+ Build tap:Shipyard tap:Add to build queue line:Shield tap:Add to build queue advance:8639 |
| `p-played-base-d1-1901` | phone | day 1 19:01 | `base-run` at:218,627 tap:Shipyard tap:Add to build queue at:617,400 tap:Add to build queue |
| `p-played-base-d2-0800` | phone | day 2 08:00 | `base-run` at:218,627 tap:Shipyard tap:Add to build queue at:617,400 tap:Add to build queue advance:779 |
| `p-played-base-d3-1900` | phone | day 3 19:00 | `base-run` at:218,627 tap:Shipyard tap:Add to build queue at:617,400 tap:Add to build queue advance:2879 |
| `p-played-base-d5-1900` | phone | day 5 19:00 | `base-run` at:218,627 tap:Shipyard tap:Add to build queue at:617,400 tap:Add to build queue advance:5759 |
| `p-played-base-d7-1900` | phone | day 7 19:00 | `base-run` at:218,627 tap:Shipyard tap:Add to build queue at:617,400 tap:Add to build queue advance:8639 |

## The standard shots rendered

| Name | Size | Scenario and actions |
|---|---|---|
| `d-base-run-two` | desktop | `base-run` tap:+ Build tap:Shipyard tap:Add to build queue line:Shield tap:Add to build queue advance:2 |
| `d-base-start` | desktop | `base-start` - |
| `d-base-week1` | desktop | `base-week1` - |
| `d-map-first` | desktop | `system-run` advance:805 hint tap:System map settle |
| `d-map-mid` | desktop | `system-run` advance:805 hint tap:System map settle tap:− tap:− tap:− tap:− tap:− tap:− settle |
| `d-map-turned` | desktop | `system-run` advance:805 hint tap:System map settle twist:-98 press:F press:F settle |
| `d-map-widest` | desktop | `system-run` advance:805 hint tap:System map settle tap:− tap:− tap:− tap:− tap:− tap:− tap:− tap:− tap:− tap:− tap:− tap:− settle |
| `d-system-far` | desktop | `system-run` tap:System map settle tap:− tap:− settle |
| `d-system-map` | desktop | `system-run` tap:System map settle |
| `d-system-marrow` | desktop | `system-run` tap:System map settle body:Marrow |
| `d-system-outpost` | desktop | `system-run` - |
| `d-system-ships` | desktop | `system-run-ships` - |
| `p-base-lab` | phone | `base-run-lab` - |
| `p-base-offer-sheet` | phone | `base-run-offers` tap:A derelict near Marrow |
| `p-base-offers` | phone | `base-run-offers` - |
| `p-base-request-sheet` | phone | `base-run-requests` at:622,1240 at:622,1240 tap:Marrow asks for a new project |
| `p-base-run` | phone | `base-run` - |
| `p-base-run-two` | phone | `base-run` at:218,627 tap:Shipyard tap:Add to build queue at:617,400 tap:Add to build queue advance:2 |
| `p-base-scout` | phone | `base-run-scout` - |
| `p-base-send` | phone | `base-run-ships` tap:Survey ship |
| `p-base-sheet` | phone | `base-start` at:390,775 tap:Shipyard |
| `p-base-shipyard` | phone | `base-run-shipyard` at:390,700 |
| `p-base-start` | phone | `base-start` - |
| `p-base-walls` | phone | `base-start` at:617,400 |
| `p-base-week1` | phone | `base-week1` - |
| `p-map-first` | phone | `system-run` advance:805 hint tap:System map settle |
| `p-map-mid` | phone | `system-run` advance:805 hint tap:System map settle tap:− tap:− tap:− tap:− tap:− tap:− settle |
| `p-map-turned` | phone | `system-run` advance:805 hint tap:System map settle twist:-98 press:F press:F settle |
| `p-map-widest` | phone | `system-run` advance:805 hint tap:System map settle tap:− tap:− tap:− tap:− tap:− tap:− tap:− tap:− tap:− tap:− tap:− tap:− settle |
| `p-system-far` | phone | `system-run` tap:System map settle tap:− tap:− settle |
| `p-system-map` | phone | `system-run` tap:System map settle |
| `p-system-marrow` | phone | `system-run` tap:System map settle body:Marrow |
| `p-system-outpost` | phone | `system-run` - |
| `p-system-send` | phone | `system-run-ships` tap:System map settle body:Veil tap:Send a ship here |
| `p-topbar-stores` | phone | `topbar-stores` - |
| `t-base-assault` | tablet | `base-run-assault` - |
| `t-base-assault-sheet` | tablet | `base-run-assault` line:Cradle under siege |
| `t-base-cancel` | tablet | `base-week1` tap:Mine 3 |
| `t-base-lab` | tablet | `base-run-lab` tap:Lab 1 |
| `t-base-offer-sheet` | tablet | `base-run-offers` tap:A derelict near Marrow |
| `t-base-offers` | tablet | `base-run-offers` - |
| `t-base-queued` | tablet | `base-start` tap:+ Build tap:Shipyard tap:Add to build queue advance:3 |
| `t-base-request-refuse` | tablet | `base-run-requests` tap:Marrow asks for goods |
| `t-base-request-sheet` | tablet | `base-run-requests` tap:Marrow asks for a new project |
| `t-base-requests` | tablet | `base-run-requests` - |
| `t-base-run` | tablet | `base-run` - |
| `t-base-scout` | tablet | `base-run-scout` - |
| `t-base-scout-answer` | tablet | `base-run-scout` line:Unknown ships tap:Raise the alert |
| `t-base-scout-sent` | tablet | `base-run-scout` line:Unknown ships tap:Raise the alert line:Send: advance:20 |
| `t-base-send` | tablet | `base-run-ships` tap:Survey ship |
| `t-base-sheet` | tablet | `base-start` tap:+ Build tap:Shipyard |
| `t-base-ships` | tablet | `base-run-ships` - |
| `t-base-shipyard` | tablet | `base-run-shipyard` tap:Shipyard 1 |
| `t-base-start` | tablet | `base-start` - |
| `t-base-traded` | tablet | `base-run-traded` - |
| `t-base-upgrade` | tablet | `base-start` tap:Mine 1 |
| `t-base-walls` | tablet | `base-start` line:Shield |
| `t-base-week1` | tablet | `base-week1` - |
| `t-map-hollin-card` | tablet | `system-run` advance:805 hint tap:System map settle body:Hollin settle |
| `t-system-map` | tablet | `system-run` tap:System map settle |
| `t-system-send` | tablet | `system-run-ships` tap:System map settle body:Veil tap:Send a ship here |
| `t-system-trader` | tablet | `system-run-trader` tap:System map settle |
| `t-system-veil` | tablet | `system-run` tap:System map settle body:Veil |

## The pictures kept in this folder

Seven, each cited by the record. All are the player's screen on a phone, 780 x 1688, except the crop.

| File | Made by | What it shows | Cited for |
|---|---|---|---|
| `p-system-outpost.png` | the leader, standard shot | The Outpost tab on day 1 at 19:01 | F2-04: the world that does not change |
| `p-s4-outpost-idle-d7-1900.png` | Seat 4 | The same tab on day 7 at 19:00 of an idle run | F2-04: 0 of 440,700 pixels of the world differ |
| `p-idle-map-d1-1901.png` | the leader, series | The system map on day 1 at 19:01 | The look: the map between visits |
| `p-idle-map-d7-1900.png` | the leader, series | The system map on day 7 at 19:00, with nothing done | The look: 76% of the picture differs |
| `p-s4-map-flight.png` | Seat 4 | The map on day 1 at 21:06 with the survey ship in flight | F2-03: no destination and no hour |
| `crop-siege-map.png` | Seat 4, a crop of its phone still `p-s4-map-d5-1040`, enlarged | The raider over Cradle on day 5 at 10:40 | F2-05: a red disc and no words |
| `n1.png` | Seat 6 | The Build sheet opened by the hint "Your first build: a Shipyard" | F2-13: the Depot is chosen |

The crop has no text dump. `n1.json.txt` is Seat 6's dump of its still.
