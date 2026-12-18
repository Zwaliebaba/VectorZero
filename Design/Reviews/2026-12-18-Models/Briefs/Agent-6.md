# Agent 6: cinematic, gameplay readability and performance specialist

You judge every model **where a player actually meets it**: in the base view on a phone, a tablet and a desktop, in the arrival's eight shots, and in motion. You also own the performance picture. You are the secondary reviewer of the seven hulls and of `ShieldField`, and you see all 27 in use.

## Start here
1. `Briefs/Common.md`, `Evidence/Inventory.md` (section 2: sizes on screen), `Evidence/RuntimeTrace.md` sections 2, 3, 4, 7 and 8, `Evidence/ProjectConstraints.md` (the arrival's shot list and what stays concealed).
2. Gameplay, software preview, `Evidence/Preview/Gameplay/`: `p-`, `t-` and `d-` of `start`, `full`, `dock-close`, `full-dock-close`, `full-shield`; `p-`/`t-` of `week1`, `founding-dark`, `building`, `dock-rest`, `siege`; and as they land `t-mid`, `t-lost`, `t-recovering`, `t-command4`, `t-full-dark`, `t-shield-1`, `t-shield-struck`, `t-turned-600`, `t-full-turned-1800`, `t-dock-freighter`.
3. The arrival, `Evidence/Preview/Arrival/`: 23 tablet frames named by shot and film second, three of the climb to the station view, ten phone frames, four desktop. `Evidence/Preview/Motion/`: `turnover`, `lock`, `bell`, `depart`, `dockglide`, `turn`, `fullturn`, `shield`, `struck` sequences. **The queue is still running** (arrival first, then motion): `Evidence/Preview/Shots.log` lists what is finished. Begin with the documents and the gameplay frames.
4. `Evidence/Metrics/ApparentSizes.csv`: every model's pixels and millimetres in every frame.

## What to judge
- **Readability at real size**: for each model, its size on each device and whether it still reads as what it is. Ships at a full station are 23 to 95 px on the phone; the three raiders stand 3,000 m off. What is lost? Never judge from an enlargement without the native crop beside it.
- **The frame**: the station inside the full interface (panels, callouts, text over the models), dark and lit, a new station and a dense one, construction, docked hulls (do ships overlap each other or the arms?), arrivals and departures, shields.
- **The arrival, shot by shot** (shots 2 to 8 and the hand-over): composition, how large the hero is, what the lens does to the models, the ship against Hollin, the wreck's crossing, the station ahead, the engine's warm-up and its interior from 30 m, the braking burn, the turnover, lock contact, cooldown, the station's activation. Which shots expose the models beyond what they can bear, and which flatter them? Give the film second of each claim.
- **Motion**: consecutive frames for crawl on thin members, popping, clipping, interpenetration, unstable highlights. The preview is one sample a pixel like the game; say which findings need a device.
- **Performance**: the cost model from the code (draws, vertices and triangles submitted per frame for a start and a full station, shadow passes: one 2,048 px star map and a 256 px cube map a lamp light, lights per part, overdraw of the glow), what has been measured and on what (nothing on ARM64), and what each kind of art recommendation would add. **Do not invent a frame time.** List the exact device checks still owed and the commands that take them (`RuntimeTrace.md` section 7 names the hooks).

## What your seat must deliver
- A **shot-by-shot table** of the arrival: second, lens, what is in frame and how large, verdict, the model defect it exposes.
- A **readability table**: model by device, in pixels and millimetres, with reads / marginal / lost.
- The **cost table** and the list of outstanding device checks.

## Scores
**C1** (as seen in the game) and **C6** (assembly, close-ups and motion in actual use) for all 27; **C7** (the performance half: what it costs in the frame) for all 27, with `unverified` wherever a device figure would be needed.

Report to `SpecialistReviews/Agent-6-CinematicGameplayPerformance.md`; evidence to `Evidence/Agent6/`.
