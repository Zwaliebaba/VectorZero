# Overhaul mockups

Static mockups of the overhaul in [`Design/Overhaul.md`](../../Overhaul.md): the outpost-first start and the visual 4X interaction. They are illustrative, not a specification. Where they differ from `Overhaul.md` or `GameDesign.md`, the documents are right. Every name, figure and time drawn is invented for the picture, and the guesses are listed below for the owner to review.

Each shot comes in two sizes. **Tablet** is landscape at 1600×1000 CSS px, with the event rail as a column on the right. **Phone** is portrait at 430×932, with the rail as a strip along the bottom. Both are rendered at a device scale factor of 2. The colours are the tokens of `Interface.md` section 4, and the type is Inter, standing in for Segoe UI.

| Shot | Files | What it shows | Decisions it illustrates |
|---|---|---|---|
| `far-colony` | `far-colony-tablet.png`, `far-colony-phone.png` | Tessaly Reach's planet screen, drawn as last reported. The moon is greyed and stamped "reported 5 h 07 min ago", and two sites are outlines marked "not heard since". The governor's plan panel holds a grow/arm/ship dial, the supply rule "keep 10 days, send the rest home", and the build plan in order. It shows the light-speed travel of the change: arrives in 4 h 50 min, result known in about 9 h 40 min. | D101, D82, D93, D81, D90 |

**Removed on 10 December 2026.** The base, site-sheet, outpost and 2D system-map shots were superseded by D200, D201 and the UI review (ADR-047) and are gone; they are in git at 78e941f. Only `far-colony`, stage B's one picture, is kept. The guesses below are kept as written, so some describe shots that are gone.

## Sources

`src/` holds the sources. `make.py` still writes every shot's HTML, the removed ones included, and `render.js` renders only what `pages.txt` lists, which is `far-colony`. Each file is self-contained: the CSS of `overhaul.css` goes inline, all art is inline SVG, and nothing is loaded from the network. `render.js` then renders them to PNG with Playwright's Chromium.

```
python3 Design/Mockups/Overhaul/src/make.py
node Design/Mockups/Overhaul/src/render.js
```

## What was guessed

None of the following is decided. All of it was invented to draw the pictures.

**Names.**
- The star "Valen".
- The home bound group "Hollin": a gas giant, with Cradle as the starting moon and Veil as the near settlement.
- The far group "Tessaly", with its colony "Tessaly Reach".
- An unclaimed group "Marrow".
- "Governor Osei" and the freighter "Ward 2".

**Figures.**
- Every cost, store, store cap, rate, level and build time.
- That Command 1 staffs 4 modules without a Habitat, and Habitat 2 brings the cap to 10.
- That a build queue has two slots.
- That Mine 2 raises output from 60/h to 110/h and unlocks Depot 2.
- That Shipyard 1 unlocks the survey ship, and Shipyard 2 freighters.
- Which modules need which Command level.
- That a base has one Mine, upgraded rather than duplicated.

**The start base's choice card.** With no Lab, the rail shows no research card. It offers the free sites instead: "Two free sites: what to build next?", with Lab among the options and no deadline, styled amber under "Needs you" with the word "Your choice". It says two, not three, because Shipyard 1 is already queued on the third. On the site sheet, drawn before anything was queued, the same card says three.

**Ten kinds on nine sites.** The week-1 base was to show Command, Mine and Ice works plus Lab, Array, Shipyard, Dock, Depot, Defences and Habitat on "nine sites mostly built". That is ten modules on nine sites. I drew nine sites on Cradle, with Defences 1 still building, and put the Depot on the near settlement, Veil, where it raises the shared home pool's limit (D21).

**Site layout.** On the tablet, Command sits in the middle of the face and the other sites stand round it. On the phone they sit on a grid, so that the labels clear each other. Neither layout is decided (Overhaul.md 4, item 3).

**The site sheet.** It is drawn for a moment before Mine 2 was queued, so its queue is empty. The module picker dims what cannot be built, and says why.

**The rail.**
- Its sections: "Needs you", "News", "In flight" and "Coming up".
- A "Draft" card for a plan change not yet sent.
- The amber deadline chip ("Decide by …", or "No deadline").
- That the phone strip scrolls sideways.
- That the phone's far-colony screen folds the rail to one line, because the governor's panel needs the room.

**The system map.**
- The layout of the system: home at 1.2 light-hours from the sun, Tessaly at 5.2 light-hours, and the two 4.83 light-hours (4 h 50 min) apart. The positions are drawn to that scale and the bodies enlarged.
- That the tilt compresses north-south by cos 35°.
- That the home group is ringed in teal as "live".
- The raider's track: three past sightings, then the *Held* state, drawn as a line to a ringed arrival point at Tessaly. The legend's drawings for *On rails* (a narrow corridor), *Bounded* (a bound) and *Lost* (nothing, "lost since …") are named but not shown. How each state is drawn on the overhaul's map is open (GameDesign.md, open question 8).
- "Earliest at Tessaly Fri 06:10": about five days for some 2.6 light-hours, a guess at a scout's speed.
- A "Tilted / Flat" toggle as D59 describes it, and a legend panel.

**Reports and ages.**
- A report's age, measured from the time the report was sent. Light left Tessaly at 15:40.
- A daily report from a governed colony, as D60's daily stores report.
- The "not heard since" outlines, drawn for a Depot, a Dock and a freighter.
- That greying, together with lower opacity, is how "loses colour as the report ages" is drawn. Only one age is shown, so how the fade grows with age is not.

**The governor's plan.** The dial (grow, arm or ship) and the supply rule follow the proposal in GameDesign.md 5.3, which is not decided. The ordered build plan is a guess at what D82's "build plan" holds (Overhaul.md 4, item 4). The arrow from the reported setting to the new one, the "Send to the governor" button and "Undo" are all guesses too.

**Times.**
- The run starts on a Thursday.
- The raider decision falls on "Thu 19:00" on day 7.
- The far-colony shots are on day 24.
- That a settler ship from home reached a group 4.8 light-hours out between the charter (about day 8) and day 24.
