# Readability by model and device (Agent 6)

Sizes are the longer side of the projected box, from `Metrics/ApparentSizes.csv` over the draw lists. Verdicts were judged on **Software preview** frames at native pixels for the phone and the tablet (`p-full`, `t-full`, `p-start`, `t-start`, `p-siege`, `t-siege`, `p-building`, `t-building`, `p-full-shield` crops, `t-full-shield`); the desktop verdicts rest on `d-full` and `d-start` and are less certain. "Full" is the full station at rest; "closest" is the Dock shot at a full station, the nearest view the game has. A dash: not in that frame.

| Model | Phone, full | Phone, closest | Phone | Tablet, full | Tablet, closest | Tablet | Desktop, full | Desktop, closest | Desktop | Note |
|---|---|---|---|---|---|---|---|---|---|---|
| Keel | 73 px / 6.6 mm | 134 px / 12.0 mm | **reads** | 164 px / 17.6 mm | 223 px / 23.9 mm | **reads** | 218 px / 28.8 mm | 351 px / 46.5 mm | **reads** | Radiator slabs and the ring foot end the spire. |
| DepotTier | 20 px / 1.8 mm | 45 px / 4.0 mm | **lost** | 45 px / 4.8 mm | 71 px / 7.6 mm | **marginal** | 60 px / 8.0 mm | 115 px / 15.2 mm | **marginal** | Hidden behind its own tanks; never seen as a thing. |
| DepotTank | 20 px / 1.7 mm | 42 px / 3.8 mm | **marginal** | 43 px / 4.6 mm | 67 px / 7.2 mm | **reads** | 58 px / 7.6 mm | 108 px / 14.3 mm | **reads** | Reads as a tank cluster, not as six tanks. |
| ShipyardEnd | 43 px / 3.9 mm | 97 px / 8.7 mm | **marginal** | 97 px / 10.3 mm | 161 px / 17.2 mm | **reads** | 128 px / 17.0 mm | 254 px / 33.6 mm | **reads** | The plates that close the cage. |
| ShipyardBay | 46 px / 4.2 mm | 106 px / 9.5 mm | **reads** | 103 px / 11.0 mm | 170 px / 18.2 mm | **reads** | 138 px / 18.2 mm | 272 px / 36.0 mm | **reads** | Reads as a lattice cage; its members are one pixel and crawl in a turn. |
| HabitatRing | 58 px / 5.2 mm | 145 px / 13.0 mm | **reads** | 130 px / 13.9 mm | 236 px / 25.2 mm | **reads** | 173 px / 22.9 mm | 376 px / 49.8 mm | **reads** | The amber stack; the strongest lit read after Command. |
| DockHub | 22 px / 1.9 mm | 50 px / 4.5 mm | **lost** | 48 px / 5.1 mm | 81 px / 8.7 mm | **marginal** | 64 px / 8.5 mm | 130 px / 17.1 mm | **marginal** | Hidden by arms and ships. |
| DockArm | 34 px / 3.1 mm | 59 px / 5.3 mm | **marginal** | 77 px / 8.2 mm | 96 px / 10.3 mm | **reads** | 102 px / 13.6 mm | 153 px / 20.3 mm | **reads** | Read by the ships on it, not by itself. |
| CommandCore | 82 px / 7.4 mm | 181 px / 16.2 mm | **reads** | 182 px / 19.5 mm | 288 px / 30.9 mm | **reads** | 243 px / 32.2 mm | 465 px / 61.5 mm | **reads** | The drum, the window band and the lock read at every size. |
| CommandDeck | 76 px / 6.8 mm | 156 px / 14.0 mm | **reads** | 169 px / 18.1 mm | 248 px / 26.6 mm | **reads** | 226 px / 29.8 mm | 400 px / 52.9 mm | **reads** | Growth reads as more decks. |
| CommandCap | 43 px / 3.8 mm | 99 px / 8.9 mm | **marginal** | 95 px / 10.2 mm | 157 px / 16.8 mm | **reads** | 127 px / 16.8 mm | 254 px / 33.6 mm | **reads** | The cap reads; its whips are under a pixel and break up. |
| LabCore | 29 px / 2.6 mm | 69 px / 6.2 mm | **marginal** | 64 px / 6.8 mm | 109 px / 11.6 mm | **reads** | 85 px / 11.3 mm | 176 px / 23.3 mm | **reads** | A small drum; the booms carry the Lab. |
| LabBoom | 70 px / 6.3 mm | 124 px / 11.1 mm | **reads** | 155 px / 16.6 mm | 196 px / 21.0 mm | **reads** | 207 px / 27.4 mm | 317 px / 41.9 mm | **reads** | The cross-arm silhouette is distinct. |
| ArrayMast | 23 px / 2.0 mm | 49 px / 4.4 mm | **marginal** | 51 px / 5.4 mm | 80 px / 8.6 mm | **reads** | 68 px / 9.0 mm | 127 px / 16.8 mm | **reads** | On the phone the dishes are white dots on a line. |
| ArrayTip | 34 px / 3.1 mm | 76 px / 6.8 mm | **marginal** | 76 px / 8.1 mm | 119 px / 12.7 mm | **marginal** | 101 px / 13.4 mm | 193 px / 25.5 mm | **marginal** | A whip under a pixel wide. |
| Collar | 137 px / 12.3 mm (p-start) | 137 px / 12.3 mm (p-start) | **reads** | 284 px / 30.3 mm (t-start) | 284 px / 30.3 mm (t-start) | **reads** | 438 px / 57.9 mm (d-start) | 438 px / 57.9 mm (d-start) | **reads** | Start station only (p/t/d-start). Reads as a cage; busy. |
| BuildFrame | 260 px / 23.4 mm (p-building) | 86 px / 7.7 mm (p-dock-close) | **lost** | 640 px / 68.5 mm (t-building) | 359 px / 38.4 mm (t-dock-close) | **lost** | 561 px / 74.2 mm (d-dock-close) | 561 px / 74.2 mm (d-dock-close) | **unverified** | p/t-building. Cannot be told from the module inside it. Desktop not captured. |
| ShieldField | 584 px / 52.4 mm (p-full-shield) | 664 px / 59.6 mm (p-siege) | **lost** | 1299 px / 139.1 mm (t-full-shield) | 1474 px / 157.8 mm (t-siege) | **lost** | 1764 px / 233.3 mm (d-full-shield) | 1764 px / 233.3 mm (d-full-shield) | **unverified** | At rest the glow adds a median 0.7 of 255 levels to the sky inside it (phone). d-full-shield not opened. |
| ShieldCoil | 244 px / 21.9 mm (p-full-shield) | 566 px / 50.8 mm (p-siege) | **marginal** | 544 px / 58.2 mm (t-full-shield) | 1254 px / 134.2 mm (t-siege) | **marginal** | 736 px / 97.3 mm (d-full-shield) | 736 px / 97.3 mm (d-full-shield) | **unverified** | A one-pixel dotted ellipse, dimmer than the callout lines. d-full-shield not opened. |
| SeatShip | 27 px / 2.4 mm | 58 px / 5.2 mm | **lost** | 59 px / 6.3 mm | 92 px / 9.8 mm | **marginal** | 79 px / 10.5 mm | 148 px / 19.6 mm | **marginal** | At the phone's hand-over it is 33 x 73 px with no edge clear of Command; on the tablet's hand-over (127 x 283 px) it reads. |
| SurveyShip | 44 px / 4.0 mm | 97 px / 8.7 mm | **marginal** | 98 px / 10.5 mm | 158 px / 16.9 mm | **marginal** | 131 px / 17.3 mm | 251 px / 33.3 mm | **reads** | Two white dishes carry it; the body is hidden behind the Settler in the full layout. |
| GuardShip | 51 px / 4.6 mm | 97 px / 8.7 mm | **marginal** | 113 px / 12.1 mm | 161 px / 17.2 mm | **reads** | 151 px / 20.0 mm | 254 px / 33.6 mm | **reads** | A small dark wedge. |
| Freighter | 92 px / 8.2 mm | 193 px / 17.3 mm | **reads** | 204 px / 21.8 mm | 298 px / 31.9 mm | **reads** | 272 px / 36.0 mm | 489 px / 64.7 mm | **reads** | A long segmented spine. |
| Settler | 95 px / 8.6 mm | 167 px / 15.0 mm | **reads** | 212 px / 22.7 mm | 278 px / 29.8 mm | **reads** | 283 px / 37.5 mm | 437 px / 57.8 mm | **reads** | A fat drum; reads, and overlaps its neighbours. |
| Trader | 65 px / 5.8 mm | 110 px / 9.8 mm | **reads** | 145 px / 15.5 mm | 188 px / 20.1 mm | **reads** | 193 px / 25.5 mm | 291 px / 38.5 mm | **reads** | Three beads; at Command's berth it merges with Command. |
| Raider | 22 px / 1.9 mm (p-siege) | 22 px / 1.9 mm (p-siege) | **lost** | 45 px / 4.8 mm (t-siege) | 45 px / 4.8 mm (t-siege) | **lost** | - | - | **unverified** | p/t-siege: 22 px and 45 px. No desktop siege frame. |
| Exhaust | - | - | reads | - | - | reads | - | - | unverified | Arrival only: 100 px (phone, shot 5), 220 px (tablet); 3 to 21 px in shot 6. Desktop arrival frames had not landed. |

The start station (Command 1): Keel 301 px / 27.0 mm on the phone, 625 / 66.9 on the tablet, 962 / 127.2 on the desktop; CommandCore 340 / 30.5, 692 / 74.1, 1086 / 143.7; CommandCap 176 / 15.8, 360 / 38.5, 564 / 74.7; Collar 137 / 12.3, 284 / 30.3, 438 / 57.9. All four read on all three.

The real first screen after the arrival is smaller than the `start` scenario on the phone: in `Agent6/x2-p-arrival-10-up-7000.png` CommandCore is 216 px against 340 px in `p-start`, and the seat ship is 33 x 73 px.

Every size in every frame: [`SizeByFrame.csv`](SizeByFrame.csv).
