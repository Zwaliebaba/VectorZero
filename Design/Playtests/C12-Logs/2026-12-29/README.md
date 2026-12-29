# The tablet's frame logs, 29 December 2026

The logs of [C12-RunSheet.md](../../C12-RunSheet.md), section 3 step 12 and section 4 steps 6 to 8. Release ARM64 at `0095da22`, its shaders rebuilt for Release; Adreno X1-85, 2880 × 1920 at 60 Hz, Balanced plan. Each line is the milliseconds since the launch, then the phase of the run where there is one, then the game's own line. GPU times come two frames late.

A new run has only the starting station, so `station*` measures that, and `full*` measures the full station through `--measure-lights`, which draws no ground under it.

| Log | What it is | Frames a second | GPU ms, mean / 95th percentile |
|---|---|---|---|
| `station` | A minute at rest, then a drag | turning 31.3 | 16.4 / 16.4 |
| `station-no-relief` | The same, `--no-relief` | turning 41.2 | 15.5 / 15.5 |
| `station-no-plating` | The same, `--no-plating` | turning 31.1 | 16.2 / 16.2 |
| `station-turn-mains` | The drag alone, on mains | 30.5 | 16.5 / 16.4 |
| `station-turn-mains-no-relief` | The same, `--no-relief` | 42.2 | 15.5 / 15.5 |
| `station-turn-mains-no-plating` | The same, `--no-plating` | 32.2 | 16.3 / 16.2 |
| `map` | A minute as it opens, then a pan | panning 56.4 | 10.6 / 13.9 |
| `map-light` | The same with Light on | panning 56.0 | 10.1 / 10.0 |
| `surface`, `surface-no-terrain` | The Mine tapped, then a minute | draws nothing at rest | none |
| `surface-move` | The Mine tapped, then the pointer held and moved | 49.4 | 13.7 / 14.5, ground 9.2 / 9.9 |
| `surface-move-no-terrain` | The same, `--no-terrain` | 50.5 | 11.5 / 14.4 |
| `film` | The film, whole | 57.4 | 13.0 / 14.8 |

The full station at rest, from the `.json` beside each log, medians and 95th percentiles over 600 frames:

| Log | GPU ms, median / 95th percentile | Time between frames, median ms |
|---|---|---|
| `full` | 20.4 / 20.5 | 33.4 |
| `full-no-plating` | 20.0 / 20.1 | 33.3 |
| `full-no-wear` | 19.6 / 19.8 | 33.4 |
| `full-no-lit-rooms` | 20.5 / 20.6 | 33.3 |
| `full-no-depth-first` | 25.4 / 25.5 | 33.1 |
| `full-no-msaa` | 12.5 / 13.7 | 16.6 |
| `full-lamps-8` | 12.6 / 12.7 | 16.6 |

- At rest the station draws about 3.9 frames a second and its GPU times read 44 to 47 ms. They fall to 16 ms within a third of a second of a drag, so the GPU has probably lowered its clock: read the turning figures instead.
- The planet surface's picture was drawn once, in 114 ms; the gap between frames there was 182 ms.
- The film within two seconds of 74, 110 and 118 s ran at 60.2, 57.8 and 60.0 frames a second, its longest gaps 20.9, 36.8 and 22.7 ms. The burn, 87.2 to 97.2 s, ran at 39.7.
- Power: `station`, `station-no-relief`, `station-no-plating`, `map`, `map-light` and `surface` on battery; `surface-no-terrain`, whose minute began as the tablet was plugged in, the `surface-move*` and `station-turn-mains*` logs, `film`, `full` and `full-no-plating` on mains. The tablet was unplugged at some point during the other five `full-*` logs.
