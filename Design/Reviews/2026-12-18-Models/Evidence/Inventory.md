# The shared inventory: all 27 models

Every model in `GameData/Models/`, as the game's loader reads it at revision `34d49ca7`. Use and conditions are traced in [`RuntimeTrace.md`](RuntimeTrace.md) section 1; geometry and texture figures come from `Tools/Inventory.py` over the game's own loader in Python; sizes on screen come from `Tools/PixelSizes.py` over the software-preview draw lists ([`Metrics/ApparentSizes.csv`](Metrics/ApparentSizes.csv)).

**Status.** All 27 files are referenced by game code. None is unused, none is test-only, none is unresolved. 19 are ACTIVE (seen in ordinary play from the first session) and 8 are CONDITIONAL (seen only once a named condition holds). The `Frame` empty of `ShipyardBay.glb` is read by nothing.

**Not models.** The body (Hollin and the other bodies), its ring, the sky, the stars and the star itself are drawn by shaders, not from `.glb` files (`RuntimeTrace.md` section 6). They are scenery in every frame of this review and are out of its scope, except where they change how a model reads.

## 1. Use

| # | Model | Status | When it is on screen | Most at once | Role | Drawn at |
|---:|---|---|---|---|---|---|
| 0 | Keel | ACTIVE | Always: the first section of every station | 1 | The truss foot of the spire, toward the body; carries the first lamps | `BaseStation.cpp:567` |
| 1 | DepotTier | ACTIVE | Depot level 1, 3, 5 each add a tier | 3 | Depot: a frame tier that carries two tanks | `BaseStation.cpp:593` |
| 2 | DepotTank | ACTIVE | One per Depot level | 6 | Depot: a storage tank on a tier socket | `BaseStation.cpp:596` |
| 3 | ShipyardEnd | ACTIVE | Shipyard built or rising: always two | 2 | Shipyard: the foot and head plates of the yard | `BaseStation.cpp:602,611` |
| 4 | ShipyardBay | ACTIVE | One per Shipyard level | 3 | Shipyard: an open building bay | `BaseStation.cpp:607` |
| 5 | HabitatRing | ACTIVE | One per Habitat level | 6 | Habitat: a crew ring with windows | `BaseStation.cpp:620` |
| 6 | DockHub | ACTIVE | One per Dock level | 5 | Dock: the hub a docking arm stands on | `BaseStation.cpp:634` |
| 7 | DockArm | ACTIVE | One per Dock level, alternating sides | 5 | Dock: the arm ships berth at | `BaseStation.cpp:635` |
| 8 | CommandCore | ACTIVE | Always (every base is founded with Command 1) | 1 | Command: the first thing a new player owns; the lock the seat ship docks to | `BaseStation.cpp:641` |
| 9 | CommandDeck | ACTIVE | Command level n gives n-1 decks | 4 | Command: an added deck | `BaseStation.cpp:644-647` |
| 10 | CommandCap | ACTIVE | Always, on top of Command | 1 | Command: the cap and its aerials | `BaseStation.cpp:650` |
| 11 | LabCore | ACTIVE | Lab built or rising | 1 | Lab: the core the instrument booms stand on | `BaseStation.cpp:655` |
| 12 | LabBoom | ACTIVE | One per Lab level, at most 3 | 3 | Lab: an instrument boom | `BaseStation.cpp:656-659` |
| 13 | ArrayMast | ACTIVE | One per Array level | 4 | Array: a mast section with a dish | `BaseStation.cpp:668` |
| 14 | ArrayTip | ACTIVE | With the Array, on the top mast | 1 | Array: the tip of the spire | `BaseStation.cpp:672` |
| 15 | Collar | ACTIVE | One per free building site (the start base has three) | 6-10 | An empty site: the ring a module will be built on; lit while a build waits | `BaseStation.cpp:571` |
| 16 | BuildFrame | CONDITIONAL | A module rising or upgrading; stretched to the section height | 1 per build | Scaffold around a module under construction | `BaseStation.cpp:680-693` |
| 17 | ShieldField | CONDITIONAL | Shield level >= 1; glow pass only | 1 | Effect: the [O III] plasma glow held around the station | `ShieldGlow.cpp:171` |
| 18 | ShieldCoil | CONDITIONAL | One per Shield level, at most 5 | 5 | Shield: a field coil around the spire | `ShieldGlow.cpp:174` |
| 19 | SeatShip | ACTIVE | Arrival: always, the hero. Base: when the seat is docked there | 1 | The player's own ship: the arrival's subject, then docked at Command's lock | `ArrivalScreen.cpp:292-306; BaseScreen.cpp:1991-1996` |
| 20 | SurveyShip | ACTIVE | Docked, arriving or leaving; also the tumbling wreck in the arrival | 1 per ship | Survey ship; and the lost expedition ship (unlit) | `BaseStation.cpp:703; ArrivalScreen.cpp:321-331` |
| 21 | GuardShip | ACTIVE | Docked here (after Shipyard 2 and research) | 1 per ship | The armed defender | `BaseStation.cpp:707` |
| 22 | Freighter | CONDITIONAL | Docked here (needs Shipyard 3 and research) | 1 per ship | Bulk cargo hauler | `BaseStation.cpp:711` |
| 23 | Settler | CONDITIONAL | Docked here until it founds a base (spent) | 1 per ship | Colony ship with landers | `BaseStation.cpp:705` |
| 24 | Trader | CONDITIONAL | The trader's call: one sim hour at the dock | 1 | Visiting merchant, never the player's | `BaseStation.cpp:709; BaseScreen.cpp:1900-1903` |
| 25 | Raider | CONDITIONAL | Siege only: three, 3,000 m beyond the axis | 3 | The hostile | `BaseScreen.cpp:1733-1754` |
| 26 | Exhaust | CONDITIONAL | Arrival only, while the core is above 500 K (about 60.7 to 123.7 s) | 1 | Effect: the hot face of the seat ship's engine core, seen through the throat | `ArrivalScreen.cpp:335-344` |

## 2. Size on screen

The longer side of the model's projected box, in pixels and in millimetres of glass, measured from the draw lists. "Start" is a new station (Command 1); "full" is every module at its top level with seven ships and the trader docked. A dash means the model is not in that frame. The phone is 780 x 1688 px, the tablet 2560 x 1706, the desktop 3200 x 2000.

| Model | Phone, start | Phone, full | Tablet, start | Tablet, full | Largest in ordinary play | Largest in the arrival |
|---|---|---|---|---|---|---|
| Keel | 301 px / 27.0 mm | 73 px / 6.6 mm | 625 px / 66.9 mm | 164 px / 17.6 mm | 962 px / 127.2 mm in `d-start` | 1368 px / 146.5 mm in `t-arrival-06-behind-095` |
| DepotTier | - | 22 px / 2.0 mm | - | 48 px / 5.2 mm | 118 px / 15.6 mm in `d-full-dock-close` | - |
| DepotTank | - | 21 px / 1.8 mm | - | 46 px / 4.9 mm | 116 px / 15.3 mm in `d-full-dock-close` | - |
| ShipyardEnd | - | 44 px / 3.9 mm | - | 98 px / 10.5 mm | 370 px / 49.0 mm in `d-dock-close` | - |
| ShipyardBay | - | 47 px / 4.2 mm | - | 104 px / 11.1 mm | 385 px / 50.9 mm in `d-dock-close` | - |
| HabitatRing | - | 59 px / 5.3 mm | - | 131 px / 14.0 mm | 382 px / 50.5 mm in `d-full-dock-close` | - |
| DockHub | - | 22 px / 1.9 mm | - | 48 px / 5.2 mm | 181 px / 23.9 mm in `d-dock-close` | - |
| DockArm | - | 35 px / 3.2 mm | - | 78 px / 8.4 mm | 228 px / 30.2 mm in `d-dock-close` | - |
| CommandCore | 340 px / 30.5 mm | 82 px / 7.4 mm | 692 px / 74.1 mm | 182 px / 19.5 mm | 1086 px / 143.7 mm in `d-start` | 16427 px / 2173.1 mm in `d-arrival-08-upbell-112` |
| CommandDeck | - | 76 px / 6.9 mm | - | 170 px / 18.2 mm | 554 px / 73.3 mm in `d-dock-close` | - |
| CommandCap | 176 px / 15.8 mm | 43 px / 3.8 mm | 360 px / 38.5 mm | 95 px / 10.2 mm | 564 px / 74.7 mm in `d-start` | 3616 px / 478.3 mm in `d-arrival-08-upbell-112` |
| LabCore | - | 29 px / 2.6 mm | - | 64 px / 6.8 mm | 242 px / 32.1 mm in `d-dock-close` | - |
| LabBoom | - | 70 px / 6.3 mm | - | 156 px / 16.7 mm | 435 px / 57.5 mm in `d-dock-close` | - |
| ArrayMast | - | 23 px / 2.1 mm | - | 52 px / 5.6 mm | 179 px / 23.6 mm in `d-dock-close` | - |
| ArrayTip | - | 34 px / 3.1 mm | - | 76 px / 8.1 mm | 264 px / 35.0 mm in `d-dock-close` | - |
| Collar | 139 px / 12.5 mm | - | 287 px / 30.7 mm | - | 446 px / 59.0 mm in `d-start` | 744 px / 79.6 mm in `t-arrival-06-behind-090` |
| BuildFrame | - | - | - | - | 561 px / 74.2 mm in `d-dock-close` | - |
| ShieldField | - | - | - | - | 1764 px / 233.3 mm in `d-full-shield` | - |
| ShieldCoil | - | - | - | - | 1280 px / 136.9 mm in `t-siege` | - |
| SeatShip | - | 27 px / 2.4 mm | - | 59 px / 6.3 mm | 207 px / 27.4 mm in `d-dock-close` | 2744 px / 363.1 mm in `d-arrival-05-bell-072` |
| SurveyShip | - | 45 px / 4.1 mm | - | 100 px / 10.7 mm | 342 px / 45.2 mm in `d-dock-close` | 180 px / 19.2 mm in `t-arrival-03-wreck-031` |
| GuardShip | - | 52 px / 4.7 mm | - | 116 px / 12.4 mm | 406 px / 53.7 mm in `d-dock-close` | - |
| Freighter | - | 94 px / 8.4 mm | - | 208 px / 22.2 mm | 490 px / 64.8 mm in `d-full-dock-close` | - |
| Settler | - | 95 px / 8.6 mm | - | 212 px / 22.7 mm | 634 px / 83.8 mm in `d-dock-close` | - |
| Trader | - | 65 px / 5.8 mm | - | 145 px / 15.5 mm | 506 px / 67.0 mm in `d-dock-close` | - |
| Raider | - | - | - | - | 45 px / 4.8 mm in `t-siege` | - |
| Exhaust | - | - | - | - | - | 258 px / 34.1 mm in `d-arrival-05-bell-072` |

## 3. What each is made of

Vertices and triangles as the loader counts them. "Welded" is the number of distinct positions. "Flat" is the share of triangles whose three normals are the face's own (hard-shaded). Edges are counted by the angle between the two faces they join. Images are the texture slots filled; there are only three distinct images in the whole set.

| Model | X x Y x Z m | Vertices | Triangles | Welded | Shells | Open edges | Flat | Edges at 90 / bevelled 20-70 / soft 1-20 | Materials | Images | Lights | Named points |
|---|---|---:|---:|---:|---:|---:|---:|---|---|---|---:|---|
| Keel | 94 x 44 x 29.8 | 3797 | 4836 | 2643 | 96 | 84 | 35% | 560 / 3868 / 324 | hull panel lamp truss accent | hull:base hull:normal panel:base panel:normal | 6 | Top |
| DepotTier | 18.46 x 20 x 19.38 | 992 | 1324 | 712 | 27 | 0 | 30% | 184 / 1076 / 24 | hull panel truss accent | hull:base hull:normal panel:base panel:normal | 0 | Tank1 Tank2 Top |
| DepotTank | 19.13 x 19.03 x 16.26 | 2918 | 3992 | 2147 | 59 | 96 | 34% | 664 / 2336 / 792 | hull panel lamp truss accent | hull:base hull:normal panel:base panel:normal truss:base truss:normal | 8 | - |
| ShipyardEnd | 44.96 x 3 x 44.96 | 1118 | 1488 | 798 | 31 | 0 | 35% | 152 / 1380 / 0 | hull panel truss accent | hull:base hull:normal panel:base panel:normal | 0 | Top |
| ShipyardBay | 46.81 x 42.55 x 46.81 | 2112 | 2732 | 1496 | 68 | 0 | 38% | 336 / 2544 / 0 | hull panel lamp truss accent | hull:base hull:normal panel:base panel:emission panel:normal | 8 | Frame Top |
| HabitatRing | 53.57 x 13 x 76 | 4646 | 6544 | 3582 | 125 | 144 | 26% | 96 / 5876 / 480 | hull panel glass lamp truss accent | glass:base glass:emission glass:normal hull:base hull:normal panel:base panel:emission panel:normal | 8 | Top |
| DockHub | 21.77 x 12 x 21.77 | 1672 | 2300 | 1248 | 49 | 0 | 33% | 24 / 2412 / 48 | hull panel accent | hull:base hull:normal panel:base panel:emission panel:normal | 0 | Arm Top |
| DockArm | 45.81 x 11.59 x 5.69 | 3112 | 4376 | 2344 | 82 | 0 | 30% | 388 / 3648 / 404 | hull panel lamp truss accent | accent:base accent:normal hull:base hull:normal panel:base panel:normal | 2 | Berth |
| CommandCore | 88.2 x 36 x 63.63 | 6424 | 8336 | 4532 | 187 | 0 | 35% | 1074 / 6916 / 542 | hull panel lamp truss accent | accent:base accent:normal hull:base hull:normal panel:base panel:emission panel:normal | 4 | Lock Top |
| CommandDeck | 88.2 x 12 x 41.4 | 2448 | 3484 | 1924 | 91 | 0 | 33% | 236 / 3520 / 0 | hull panel lamp truss accent | hull:base hull:normal panel:base panel:emission panel:normal | 4 | Top |
| CommandCap | 44 x 15.2 x 38.11 | 1380 | 1876 | 1020 | 41 | 0 | 32% | 172 / 1742 / 28 | hull panel truss accent | hull:base hull:normal panel:base panel:normal | 0 | Top |
| LabCore | 28.21 x 24 x 28.55 | 2672 | 3676 | 1992 | 77 | 0 | 34% | 24 / 3804 / 72 | hull panel truss accent | hull:base hull:normal panel:base panel:emission panel:normal | 0 | Boom1 Boom2 Boom3 Top |
| LabBoom | 91 x 9.24 x 9.24 | 1316 | 1284 | 730 | 44 | 0 | 46% | 404 / 778 / 120 | hull panel lamp truss accent | panel:base panel:normal | 3 | - |
| ArrayMast | 21.2 x 24.17 x 16.18 | 3036 | 2576 | 1407 | 56 | 24 | 54% | 980 / 1094 / 260 | hull panel lamp truss accent | hull:base hull:normal truss:base truss:normal | 4 | Top |
| ArrayTip | 14.96 x 40.09 x 9.86 | 1498 | 1336 | 742 | 32 | 0 | 52% | 420 / 864 / 0 | hull panel truss accent | hull:base hull:normal panel:base panel:normal | 0 | Top |
| Collar | 34.66 x 14 x 34.66 | 2886 | 3376 | 1836 | 63 | 0 | 41% | 512 / 2920 / 0 | hull panel truss accent | hull:base hull:normal panel:base panel:normal | 0 | Top |
| BuildFrame | 67.54 x 20.8 x 67.54 | 2848 | 3136 | 1716 | 65 | 0 | 47% | 672 / 2496 / 0 | hull panel truss accent | hull:base hull:normal panel:base panel:normal | 0 | Top |
| ShieldField | 280 x 650 x 280 | 4034 | 8064 | 4034 | 1 | 0 | 0% | 0 / 0 / 7280 | glow | - | 0 | - |
| ShieldCoil | 251.66 x 2.04 x 251.66 | 2880 | 5184 | 2688 | 50 | 0 | 11% | 0 / 3840 / 1024 | panel truss | panel:base panel:normal | 0 | - |
| SeatShip | 10 x 14.8 x 30 | 2812 | 2628 | 1416 | 53 | 0 | 42% | 558 / 1616 / 219 | hull panel glass lamp truss accent | accent:base accent:normal glass:base glass:emission glass:normal hull:base hull:normal panel:base panel:normal | 4 | - |
| SurveyShip | 41.4 x 21 x 45 | 4200 | 4228 | 2300 | 96 | 0 | 40% | 1111 / 2076 / 738 | hull panel glass lamp truss accent | accent:base accent:normal glass:base glass:emission glass:normal hull:base hull:normal panel:base panel:normal | 4 | - |
| GuardShip | 28.8 x 23 x 60 | 4976 | 5432 | 2928 | 112 | 0 | 39% | 1124 / 3664 / 238 | hull panel glass lamp truss accent | glass:base glass:emission glass:normal hull:base hull:normal panel:base panel:normal truss:base truss:normal | 4 | - |
| Freighter | 38 x 10.78 x 110 | 9496 | 13528 | 7416 | 328 | 0 | 32% | 912 / 13320 / 104 | hull panel glass lamp truss accent | accent:base accent:normal glass:base glass:emission glass:normal hull:base hull:normal panel:base panel:normal | 4 | - |
| Settler | 35.4 x 35.4 x 120 | 10744 | 12868 | 6776 | 192 | 0 | 31% | 2240 / 7952 / 1664 | hull panel lamp truss accent | hull:base hull:normal panel:base panel:emission panel:normal truss:base truss:normal | 8 | - |
| Trader | 30 x 21.98 x 80 | 7610 | 8472 | 4534 | 166 | 0 | 38% | 2312 / 3474 / 2221 | hull panel glass lamp truss accent | glass:base glass:emission glass:normal hull:base hull:normal panel:base panel:normal | 6 | - |
| Raider | 34.8 x 18 x 50 | 3312 | 3460 | 1856 | 67 | 0 | 39% | 591 / 2310 / 243 | hull panel glass lamp truss accent | glass:base glass:emission glass:normal hull:base hull:normal panel:base panel:normal | 8 | - |
| Exhaust | 1.48 x 1.48 x 0 | 33 | 32 | 33 | 1 | 32 | 100% | 0 / 0 / 0 | glow | - | 0 | - |

Totals: 94972 vertices, 120568 triangles. The loader's current settings are 100,000 vertices and 6,500,000 bytes as a runtime table; the owner has said not to take the vertex figure as a limit for this review.
