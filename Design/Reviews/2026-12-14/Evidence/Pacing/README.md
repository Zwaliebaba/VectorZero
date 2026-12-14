# The pacing model's output

Made on 14 December 2026 from `Tools/OverhaulTuning/` as it stood at `fc2d9ac`, by the review's leader. The model is deterministic: the same command prints the same thing. It plays a greedy player on three visit patterns (keen, normal, busy) and two research orders (rushed, balanced) against the provisional tables. It shows whether the tables hang together; it does not show that the game is fun (`Tools/OverhaulTuning/README.md`).

| File | Command, from the repository root |
|---|---|
| `StageA-Checks.txt` | `python3 Tools/OverhaulTuning/Model.py` |
| `StageA-Visits-<pattern>-<order>.txt` | `python3 Tools/OverhaulTuning/Model.py --visits --pattern <pattern> --order <order>` |
| `StageB-Checks.txt` | `python3 Tools/OverhaulTuning/Model.py --stage b` |
| `StageB-Visits-<pattern>-<order>.txt` | see below |

**Stage A's listings** run from day 1 to day 15. **Stage B's listings** run from day 1 to day 28 on stage B's tuning (D213, D214), and end with the owner's settings for the normal pattern.

**Stage B's listing is not made by the documented command.** `python3 Tools/OverhaulTuning/Model.py --stage b --visits` stops with `KeyError: 'plan'` at `Model.py:888`. `StageB.py:31` adds the taps of stage B's decisions to `Model.TAPS`, but when `Model.py` is run as a script that module is a second copy of it, so the copy that prints never gets them. The listings here were made by importing the model as a module, which leaves one copy. The tool was not changed:

```sh
python3 -c "
import sys
sys.path.insert(0, 'Tools/OverhaulTuning')
sys.argv = ['Model.py', '--stage', 'b', '--visits', '--pattern', 'normal', '--order', 'balanced']
import Model
sys.exit(Model.Main())"
```

**Reading a visit's line.** `d6 18:00  0 decisions, 0 taps, ~1.0 min, stores 36/19: -  [waiting on goods: ...]` is the visit on day 6 at 18:00: the decisions the model's player took, its estimate of taps and minutes, the stores of materials and propellant, what was decided, and what the player wanted and could not yet afford. The lines "Each day, at the last visit" give what is in flight and the time of the next news.

## The visits by class

`ClassVisits.py` is Seat 2's probe, kept here so that its counts can be made again; `VisitClasses-Summary.txt` is its output. It classes every visit of the model from day 1 to day 28 as a threat answered, an outcome read, a live choice, upkeep, offers only, or empty, by the rule in its first lines. It imports the pacing model as a module and changes nothing in it. To run it, put it in a folder outside the tree with a copy of `Tools/OverhaulTuning/` beside it:

```sh
mkdir /tmp/visits && cp -r Tools/OverhaulTuning /tmp/visits/ && cp Design/Reviews/2026-12-14/Evidence/Pacing/ClassVisits.py /tmp/visits/
python3 /tmp/visits/ClassVisits.py --offers
```

The leader ran this on 14 December 2026 and it reproduced `VisitClasses-Summary.txt` exactly.

Its other options replay the model with a change: `--decline-offers`, `--no-saving`, `--as-built`, `--no-idle-offers`, `--governor-acts <hours>` and `--absent <A,B>`. `--list` prints every visit with its class.
