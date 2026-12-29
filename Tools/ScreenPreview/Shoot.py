"""Builds the driver and renders the review's standard set of screens. See README.md.

usage: python3 Shoot.py [--only NAME ...] [--out DIR]
"""

import argparse
import subprocess
import sys
from pathlib import Path

HERE = Path(__file__).resolve().parent
sys.path.insert(0, str(HERE))
import Build  # noqa: E402
import Render  # noqa: E402

# Four fields of the ground read, each from its card, in an order that no card stands over the next, and the last one's card left open.
GROUND_READ = ['field:6', 'tap:Look', 'field:4', 'tap:Look', 'field:1', 'tap:Look', 'field:10', 'tap:Look', 'advance:1']

# name: (scenario, size, actions before the dump). A zoom button or a key eases the map, so a route
# that uses one ends with 'settle' (Game/System-Map.md 2.19, M8).
SHOTS = {
  # The base view and its rail (SA.5, SA.6; ADR-030), over the base fixture.
  'p-base-start': ('base-start', 'phone', []),
  'p-base-sheet': ('base-start', 'phone', ['at:90,572', 'tap:Shipyard']),
  'p-base-week1': ('base-week1', 'phone', []),
  't-base-start': ('base-start', 'tablet', []),
  't-base-sheet': ('base-start', 'tablet', ['site:3', 'tap:Shipyard']),
  't-base-upgrade': ('base-start', 'tablet', ['site:1']),
  't-base-queued': ('base-start', 'tablet', ['site:3', 'tap:Shipyard', 'tap:Add to build queue', 'advance:3']),
  't-base-week1': ('base-week1', 'tablet', []),
  't-base-cancel': ('base-week1', 'tablet', ['site:1']),
  't-base-walls': ('base-start', 'tablet', ['site:walls']),
  'd-base-walls': ('base-start', 'desktop', ['line:Shield']),
  'p-base-walls': ('base-start', 'phone', ['at:90,710']),
  # D201: the job under way with its ring and the time it has left, and one waiting with its place.
  'd-base-run-two': ('base-run', 'desktop', ['tap:+ Build', 'tap:Shipyard', 'tap:Add to build queue', 'line:Shield', 'tap:Add to build queue', 'advance:2']),
  't-base-run-two': ('base-run', 'tablet', ['site:3', 'tap:Shipyard', 'tap:Add to build queue', 'site:walls', 'tap:Add to build queue', 'advance:2']),
  'p-base-run-two': ('base-run', 'phone', ['at:90,572', 'tap:Shipyard', 'tap:Add to build queue', 'at:90,710', 'tap:Add to build queue', 'advance:2']),
  # D392: a second Mine on a free site at home, standing a step out from the first on the surface.
  'd-base-second-mine': ('base-run', 'desktop', ['tap:+ Build', 'tap:Mine', 'tap:Add to build queue', 'advance:60']),
  't-base-second-mine': ('base-run', 'tablet', ['site:3', 'tap:Mine', 'tap:Add to build queue', 'advance:60']),
  'p-base-second-mine': ('base-run', 'phone', ['at:90,572', 'tap:Mine', 'tap:Add to build queue', 'advance:60']),
  # D406: the first Mine idle once its half-day run has ended, and its sheet's Run tab.
  'd-base-run-idle': ('base-run', 'desktop', ['advance:900', 'site:1']),
  't-base-run-idle': ('base-run', 'tablet', ['advance:900', 'site:1']),
  'p-base-run-idle': ('base-run', 'phone', ['advance:900', 'site:1']),
  # D411, D412: a survey ship braking for Veil, turned about with its drive lit, on its course.
  'd-system-ship-braking': ('system-run-ships', 'desktop', ['tap:Survey Veil', 'tap:Send', 'advance:150', 'key:2', 'settle']),
  't-system-ship-braking': ('system-run-ships', 'tablet', ['tap:Survey Veil', 'tap:Send', 'advance:150', 'key:2', 'settle']),
  'p-system-ship-braking': ('system-run-ships', 'phone', ['tap:Survey Veil', 'tap:Send', 'advance:150', 'key:2', 'settle']),
  # The board (Station-Work 7.4, C-62): every module and level, opened from the sites and the staff.
  'd-base-board': ('base-run', 'desktop', ['tap:Build sites']),
  't-base-board': ('base-week1', 'tablet', ['tap:Build sites']),
  'p-base-board': ('base-run', 'phone', ['line:Command 1']),
  't-system-board': ('system-run', 'tablet', ['tap:Build sites']),
  # Parts on screen (Station-Work 7.4, C-67): the Shipyard's batch, opened from the hint; Ice Works 5's parts; the count.
  'd-shipyard-parts': ('system-run-charter-settler', 'desktop', ['tap:Build a settler']),
  't-shipyard-parts': ('system-run-charter-settler', 'tablet', ['tap:Build a settler']),
  'p-shipyard-parts': ('system-run-charter-settler', 'phone', ['seek:Build a settler', 'tap:Build a settler']),
  't-site-parts': ('system-run-charter-settler', 'tablet', ['at:1716,1428']),
  't-board-parts': ('system-run-charter-settler', 'tablet', ['tap:Build sites']),
  # The ground (Station-Work 7.4, C-61): the disc, its fields, readings, works, foot and power, from the Power row.
  # Read: three fields prospected from the sheet, and the Mine's field shown with its run.
  'd-ground': ('system-run-charter-settler', 'desktop', ['tap:Power']),
  't-ground': ('system-run-charter-settler', 'tablet', ['tap:Power']),
  'p-ground': ('system-run-charter-settler', 'phone', ['line:Cradle ·', 'line:Sites']),
  'd-ground-read': ('system-run-charter-settler', 'desktop', ['tap:Power', *GROUND_READ]),
  't-ground-read': ('system-run-charter-settler', 'tablet', ['tap:Power', *GROUND_READ]),
  'p-ground-read': ('system-run-charter-settler', 'phone', ['line:Cradle ·', 'line:Sites', *GROUND_READ]),
  't-ground-start': ('system-run', 'tablet', ['tap:Power']),
  'l-ground-start': ('system-run', 'laptop', ['tap:Power']),
  # D442: a tile tapped says what it takes, or why it cannot be done.
  'l-ground-build': ('system-run-charter-settler', 'laptop', ['tap:Power', *GROUND_READ, 'field:6', 'tap:Mine']),
  'p-ground-build': ('system-run-charter-settler', 'phone', ['line:Cradle ·', 'line:Sites', *GROUND_READ, 'field:6', 'tap:Mine']),
  # D440: the ground a works tapped opens, on its own field, and what Upgrade there says (D442).
  't-works-tabs': ('system-run', 'tablet', ['site:1', 'tap:Upgrade']),
  't-works-ground': ('system-run', 'tablet', ['site:1']),
  'p-works-ground': ('system-run', 'phone', ['site:1']),
  # The same on a 13-inch 2-in-1 with its keyboard on: a tablet's width with the desktop's three panes (ADR-048).
  'l-works-tabs': ('system-run', 'laptop', ['site:1', 'tap:Upgrade']),
  'l-works-ground': ('system-run', 'laptop', ['site:1']),
  'l-ground-read': ('system-run-charter-settler', 'laptop', ['tap:Power', *GROUND_READ]),
  # The ground's firsts (C-63): each hint on the rail where it first shows, and its tap, which opens the ground on its field.
  't-first-run': ('system-run-first-run', 'tablet', []),
  't-first-look': ('system-run-first-look', 'tablet', []),
  't-first-look-tap': ('system-run-first-look', 'tablet', ['tap:Read the ground with the Array']),
  'p-first-look-tap': ('system-run-first-look', 'phone', ['seek:Read the ground', 'tap:Read the ground with the Array']),
  't-first-move': ('system-run-first-move', 'tablet', []),
  # The sky look (C-63): a far body's card points the home's Array at it, for a look.
  't-sky-look': ('system-run-charter-settler', 'tablet', ['tap:System map', 'settle', 'body:Marrow']),
  'p-sky-look': ('system-run-charter-settler', 'phone', ['tap:System map', 'settle', 'body:Marrow']),
  'p-topbar-stores': ('topbar-stores', 'phone', []),
  't-topbar-stores': ('topbar-stores', 'tablet', []),
  'd-system-two': ('system-run', 'desktop', ['tap:Queue construction', 'tap:Add to build queue', 'line:Shield', 'tap:Add to build queue', 'advance:2', 'wait:1000']),
  't-system-two': ('system-run', 'tablet', ['tap:Queue construction', 'tap:Add to build queue', 'site:walls', 'tap:Add to build queue', 'advance:2', 'wait:1000']),
  'p-system-one': ('system-run', 'phone', ['tap:Queue construction', 'tap:Add to build queue', 'advance:2', 'wait:1000']),
  't-base-research': ('base-week1', 'tablet', ['site:4']),
  't-base-run': ('base-run', 'tablet', []),
  'p-base-run': ('base-run', 'phone', []),
  't-base-scout': ('base-run-scout', 'tablet', []),
  'p-base-scout': ('base-run-scout', 'phone', []),
  't-base-scout-answer': ('base-run-scout', 'tablet', ['line:Unknown ships', 'tap:Raise the alert']),
  't-base-scout-sent': ('base-run-scout', 'tablet', ['line:Unknown ships', 'tap:Raise the alert', 'line:Send:', 'advance:20']),
  't-base-assault': ('base-run-assault', 'tablet', []),
  't-base-shipyard': ('base-run-shipyard', 'tablet', ['site:3']),
  'p-base-shipyard': ('base-run-shipyard', 'phone', ['at:700,540']),
  't-base-shipyard-upgrade': ('base-run-shipyard', 'tablet', ['site:3', 'tap:Upgrade']),
  't-base-lab': ('base-run-lab', 'tablet', ['site:3']),
  'p-base-lab': ('base-run-lab', 'phone', []),
  't-system-lab': ('system-run-lab', 'tablet', []),
  'p-system-lab': ('system-run-lab', 'phone', []),
  't-base-ships': ('base-run-ships', 'tablet', []),
  't-base-send': ('base-run-ships', 'tablet', ['tap:Survey ship']),
  'p-base-send': ('base-run-ships', 'phone', ['tap:Survey ship']),
  't-base-offers': ('base-run-offers', 'tablet', []),
  'p-base-offers': ('base-run-offers', 'phone', []),
  't-base-traded': ('base-run-traded', 'tablet', []),
  't-system-offer': ('system-run-offers', 'tablet', ['tap:A survey find near Marrow', 'wait:500']),
  't-base-offer-sheet': ('base-run-offers', 'tablet', ['tap:A survey find near Marrow']),
  'p-base-offer-sheet': ('base-run-offers', 'phone', ['tap:A survey find near Marrow']),
  't-base-requests': ('base-run-requests', 'tablet', []),
  't-base-request-sheet': ('base-run-requests', 'tablet', ['tap:Marrow asks for a new project']),
  'p-base-request-sheet': ('base-run-requests', 'phone', ['at:622,1240', 'at:622,1240', 'tap:Marrow asks for a new project']),
  't-base-request-refuse': ('base-run-requests', 'tablet', ['tap:Marrow asks for goods']),
  't-base-assault-sheet': ('base-run-assault', 'tablet', ['line:Cradle under siege']),
  't-base-run-walls': ('base-run', 'tablet', ['site:walls', 'tap:Add to build queue', 'advance:2']),
  'p-base-cancel': ('base-week1', 'phone', ['tap:Habitat 1']),
  'd-base-start': ('base-start', 'desktop', []),
  't-base-turned': ('base-start', 'tablet', ['pan:600,0']),  # the station turned by a drag, its sky unmoved (D307)
  'd-base-week1': ('base-week1', 'desktop', []),
  # The station's states (C-17): free is base-start's and operational base-week1's; the rest, one scenario each.
  'p-state-building': ('base-building', 'phone', []),
  't-state-building': ('base-building', 'tablet', []),
  'd-state-building': ('base-building', 'desktop', []),
  'p-state-planned': ('base-planned', 'phone', []),
  't-state-planned': ('base-planned', 'tablet', []),
  'd-state-planned': ('base-planned', 'desktop', []),
  'p-state-lost': ('base-lost', 'phone', []),
  't-state-lost': ('base-lost', 'tablet', []),
  'd-state-lost': ('base-lost', 'desktop', []),
  'p-state-siege': ('base-siege', 'phone', []),
  't-state-siege': ('base-siege', 'tablet', []),
  'd-state-siege': ('base-siege', 'desktop', []),
  'p-state-recovering': ('base-recovering', 'phone', []),
  't-state-recovering': ('base-recovering', 'tablet', []),
  'd-state-recovering': ('base-recovering', 'desktop', []),
  # C-18: the ships at the Dock. The Ships panel opens on the first frame, and the glide there ends 1.2 s on; the rest
  # view before it, each hull at its arm, and the freighter 2 s into leaving, its back-off done.
  't-dock-rest': ('base-dock', 'tablet', []),
  'p-dock': ('base-dock', 'phone', ['wait:1300']),
  't-dock': ('base-dock', 'tablet', ['wait:1300']),
  'd-dock': ('base-dock', 'desktop', ['wait:1300']),
  't-dock-survey': ('base-dock-survey', 'tablet', ['wait:1300']),
  't-dock-settler': ('base-dock-settler', 'tablet', ['wait:1300']),
  't-dock-guard': ('base-dock-guard', 'tablet', ['wait:1300']),
  't-dock-freighter': ('base-dock-freighter', 'tablet', ['wait:1300']),
  't-dock-depart': ('base-depart', 'tablet', ['wait:1300', 'wait:16', 'wait:2000']),
  # C-20: the other bases, each over its own body (D296).
  't-base-command4': ('base-command4', 'tablet', []),
  't-base-veil': ('base-veil', 'tablet', []),
  # ADR-079: the textured slab alone, as MeshParityTests draws it on WARP, with its images and without them.
  't-textured': ('textured-slab', 'tablet', ['resize:480x300']),
  't-textured-bare': ('textured-slab-bare', 'tablet', ['resize:480x300']),
  'd-base-veil': ('base-veil', 'desktop', []),
  't-base-marrow': ('base-marrow', 'tablet', []),
  'd-base-marrow': ('base-marrow', 'desktop', []),
  't-base-founding': ('base-founding', 'tablet', []),
  'd-base-founding': ('base-founding', 'desktop', []),
  # C-20: the handoff from the map, on tablet: the map's leg ends on Cradle's disc at wait:250 (HANDOFF_MAP_MILLISECONDS), and
  # the station's camera comes on from that view to its rest at wait:700 (HANDOFF_MILLISECONDS).
  't-handoff-100': ('system-run', 'tablet', ['tap:System map', 'settle', 'body:Cradle', 'tap:View base ↗', 'wait:100']),
  't-handoff-200': ('system-run', 'tablet', ['tap:System map', 'settle', 'body:Cradle', 'tap:View base ↗', 'wait:200']),
  't-handoff-250': ('system-run', 'tablet', ['tap:System map', 'settle', 'body:Cradle', 'tap:View base ↗', 'wait:250']),
  't-handoff-290': ('system-run', 'tablet', ['tap:System map', 'settle', 'body:Cradle', 'tap:View base ↗', 'wait:290']),
  't-handoff-350': ('system-run', 'tablet', ['tap:System map', 'settle', 'body:Cradle', 'tap:View base ↗', 'wait:350']),
  't-handoff-440': ('system-run', 'tablet', ['tap:System map', 'settle', 'body:Cradle', 'tap:View base ↗', 'wait:440']),
  't-handoff-550': ('system-run', 'tablet', ['tap:System map', 'settle', 'body:Cradle', 'tap:View base ↗', 'wait:550']),
  't-handoff-700': ('system-run', 'tablet', ['tap:System map', 'settle', 'body:Cradle', 'tap:View base ↗', 'wait:700']),
  # The system screen (SA.8, ADR-037, ADR-040): the inner system on the 3D view (D200), with far places
  # off it as pointers at its edge (D176), a body's card (D177), the glide onto a base, the send sheet from the card and
  # the trader's ship (D140), over a real HostedRun of the first week.
  # The map's light layer (M56), and the map on a phone turned to landscape (M53).
  'd-map-light': ('system-run', 'desktop', ['tap:System map', 'settle', 'tap:Light', 'settle']),
  'l-map-light': ('system-run', 'laptop', ['tap:System map', 'settle', 'tap:Light', 'settle']),
  't-map-light': ('system-run', 'tablet', ['tap:System map', 'settle', 'tap:Light', 'settle']),
  'p-map-light': ('system-run', 'phone', ['tap:System map', 'settle', 'tap:Light', 'settle']),
  'x-system-map': ('system-run', 'turned', ['tap:System map', 'settle']),
  'd-system-outpost': ('system-run', 'desktop', []),
  'd-system-building': ('system-run', 'desktop', ['tap:Queue construction', 'tap:Add to build queue', 'advance:3']),
  'p-system-building': ('system-run', 'phone', ['tap:Queue construction', 'tap:Add to build queue', 'advance:3']),
  't-system-outpost': ('system-run', 'tablet', []),
  'p-system-outpost': ('system-run', 'phone', []),
  'd-system-map': ('system-run', 'desktop', ['tap:System map', 'settle']),
  't-system-map': ('system-run', 'tablet', ['tap:System map', 'settle']),
  'p-system-map': ('system-run', 'phone', ['tap:System map', 'settle']),
  # P-21: a far colony held at Marrow, and the run on day 14.
  't-colony-outpost': ('system-run-colony', 'tablet', []),
  't-reach-outpost': ('system-run-reach', 'tablet', []),
  't-reach-map': ('system-run-reach', 'tablet', ['tap:System map', 'settle', 'body:Tessaly Reach', 'settle']),
  't-reach-base': ('system-run-reach', 'tablet', ['tap:System map', 'settle', 'body:Tessaly Reach', 'settle', 'tap:View base ↗', 'settle']),
  'p-reach-base': ('system-run-reach', 'phone', ['tap:System map', 'settle', 'body:Tessaly Reach', 'settle', 'tap:View base ↗', 'settle']),
  't-tally': ('system-run-strike-won', 'tablet', ['tap:They were counting', 'settle']),
  't-door-map': ('system-run-door', 'tablet', ['tap:System map', 'settle', 'body:Tessaly Reach', 'settle']),
  't-door-site': ('system-run-door', 'tablet',
                  ['tap:System map', 'settle', 'body:Tessaly Reach', 'settle', 'tap:Look at the door', 'settle']),
  't-door-open': ('system-run-door-open', 'tablet', ['tap:It stands open', 'settle']),
  'p-door-open': ('system-run-door-open', 'phone',
                  ['tap:System map', 'settle', 'body:Tessaly Reach', 'settle', 'tap:What we found here', 'settle']),
  't-governor-asks': ('system-run-governor-asks', 'tablet', ['tap:Marrow asks for a new project', 'settle']),
  't-governor-decides': ('system-run-governor-decides', 'tablet', ["seek:Marrow's governor decides"]),
  't-governor-took': ('system-run-governor-took', 'tablet', []),
  't-governor-sheet': ('system-run-governor-took', 'tablet', ['tap:Marrow: Shield 1 ordered by your governor', 'settle']),
  'p-governor-sheet': ('system-run-governor-took', 'phone',
                       ['line:4 NEED YOU', 'settle', 'seek:Marrow: Shield 1 ordered by your governor', 'settle',
                        'tap:Marrow: Shield 1 ordered by your governor', 'settle']),
  # D447: the settler docked at Marrow, its founding prevented by raiders: refused there, and told to found once they left.
  't-settler-kept-out': ('system-run-settler-kept-out', 'tablet', ['tap:Settler', 'tap:Found', 'advance:5', 'seek:Colony not founded']),
  'l-settler-waits': ('system-run-settler-waits', 'laptop', ['tap:Settler']),
  'd-settler-waits': ('system-run-settler-waits', 'desktop', ['tap:Settler']),
  't-settler-waits': ('system-run-settler-waits', 'tablet', ['tap:Settler']),
  'p-settler-waits': ('system-run-settler-waits', 'phone', ['line:Settler']),
  't-colony-map': ('system-run-colony', 'tablet', ['tap:System map', 'settle']),
  'p-colony-map': ('system-run-colony', 'phone', ['tap:System map', 'settle']),
  'd-colony-marrow': ('system-run-colony', 'desktop', ['tap:System map', 'settle', 'body:Marrow']),
  't-colony-marrow': ('system-run-colony', 'tablet', ['tap:System map', 'settle', 'body:Marrow']),
  'p-colony-marrow': ('system-run-colony', 'phone', ['tap:System map', 'settle', 'body:Marrow']),
  'd-raid-source': ('system-run-raid-source', 'desktop', ['tap:System map', 'settle', 'body:Raid source', 'settle']),
  't-raid-source': ('system-run-raid-source', 'tablet', ['tap:System map', 'settle', 'body:Raid source', 'settle']),
  'p-raid-source': ('system-run-raid-source', 'phone', ['tap:System map', 'settle', 'body:Raid source', 'settle']),
  't-raid-source-send': ('system-run-raid-source', 'tablet',
                         ['tap:System map', 'settle', 'body:Raid source', 'settle', 'tap:Send a ship here']),
  't-raid-source-flying': ('system-run-raid-source', 'tablet',
                           ['tap:System map', 'settle', 'body:Raid source', 'settle', 'tap:Send a ship here', 'tap:Send', 'advance:600',
                            'settle']),
  'd-base-found': ('system-run-base-found', 'desktop', ['tap:System map', 'settle', "body:Raiders' base", 'settle']),
  't-base-found': ('system-run-base-found', 'tablet', ['tap:System map', 'settle', "body:Raiders' base", 'settle']),
  'p-base-found': ('system-run-base-found', 'phone', ['tap:System map', 'settle', "body:Raiders' base", 'settle']),
  'd-strike-plan': ('system-run-strike', 'desktop',
                    ['tap:System map', 'settle', "body:Raiders' base", 'settle', 'tap:Plan a strike', 'settle']),
  't-strike-plan': ('system-run-strike', 'tablet',
                    ['tap:System map', 'settle', "body:Raiders' base", 'settle', 'tap:Plan a strike', 'settle']),
  'p-strike-plan': ('system-run-strike', 'phone',
                    ['tap:System map', 'settle', "body:Raiders' base", 'settle', 'tap:Plan a strike', 'settle']),
  # The two drives researched (D425): the send sheet's thrusts, a slow one chosen, and the strike's.
  't-drives-send': ('system-run-drives', 'tablet',
                    ['tap:System map', 'settle', 'body:Marrow', 'tap:Send a ship here', 'settle', 'tap:0.1 g', 'settle']),
  'p-drives-send': ('system-run-drives', 'phone',
                    ['tap:System map', 'settle', 'body:Marrow', 'tap:Send a ship here', 'settle', 'tap:0.3 g', 'settle']),
  't-drives-strike': ('system-run-drives', 'tablet',
                      ['tap:System map', 'settle', "body:Raiders' base", 'settle', 'tap:Plan a strike', 'settle', 'tap:0.3 g', 'settle']),
  # Running dark researched (D434): the strike's fourth thrust, and its ships burning on the map.
  't-dark-strike': ('system-run-dark', 'tablet',
                    ['tap:System map', 'settle', "body:Raiders' base", 'settle', 'tap:Plan a strike', 'settle', 'tap:Dark', 'settle']),
  'p-dark-strike': ('system-run-dark', 'phone',
                    ['tap:System map', 'settle', "body:Raiders' base", 'settle', 'tap:Plan a strike', 'settle', 'tap:Dark', 'settle']),
  't-strike-turns-back': ('system-run-strike', 'tablet',
                          ['tap:System map', 'settle', "body:Raiders' base", 'settle', 'tap:Plan a strike', 'settle',
                           'at:1602,427', 'at:1602,427', 'tap:Stay there', 'settle']),
  't-strike-flying': ('system-run-strike', 'tablet',
                      ['tap:System map', 'settle', "body:Raiders' base", 'settle', 'tap:Plan a strike', 'settle',
                       'tap:Send 3 guard ships', 'advance:600', 'settle']),
  't-strike-won-rail': ('system-run-strike-won', 'tablet', []),
  'd-strike-won': ('system-run-strike-won', 'desktop',
                   ['tap:System map', 'settle', "body:Fallen base", 'settle', 'tap:Last strike', 'settle']),
  't-strike-won': ('system-run-strike-won', 'tablet',
                   ['tap:System map', 'settle', "body:Fallen base", 'settle', 'tap:Last strike', 'settle']),
  'p-strike-won': ('system-run-strike-won', 'phone',
                   ['tap:System map', 'settle', "body:Fallen base", 'settle', 'tap:Last strike', 'settle']),
  't-new-base': ('system-run-new-base', 'tablet', ['tap:System map', 'settle', 'body:Raid source', 'settle']),
  't-guards': ('system-run-guards', 'tablet', ['tap:Outpost', 'settle']),
  't-guards-sheet': ('system-run-guards', 'tablet', ['tap:Outpost', 'settle', 'tap:Guards: no orders', 'settle']),
  'p-guards': ('system-run-guards', 'phone', ['tap:Outpost', 'settle']),
  'p-guards-sheet': ('system-run-guards', 'phone', ['tap:Outpost', 'settle', 'tap:Guards: none', 'settle']),
  't-guards-relief': ('system-run-guards-relief', 'tablet', ['seek:Home sent 2 guard ships to Marrow']),
  't-guards-relief-card': ('system-run-guards-relief', 'tablet', ['seek:Home sent 2 guard ships to Marrow', 'tap:Home sent 2 guard ships to Marrow', 'settle']),
  't-sight-card': ('system-run-sight-docked', 'tablet', ['tap:System map', 'settle', "body:Raiders' base", 'settle']),
  'p-sight-card': ('system-run-sight-docked', 'phone', ['tap:System map', 'settle', "body:Raiders' base", 'settle']),
  't-sight-send': ('system-run-sight-docked', 'tablet',
                   ['tap:System map', 'settle', "body:Raiders' base", 'settle', 'tap:Send a drone to count', 'settle']),
  't-sight-watching': ('system-run-sight-watching', 'tablet', ['tap:System map', 'settle', "body:Raiders' base", 'settle']),
  't-sight-yard': ('system-run-sight-docked', 'tablet', ['tap:Outpost', 'settle', 'site:3', 'settle']),
  't-sight-yard-queue': ('system-run-sight-docked', 'tablet', ['tap:Outpost', 'settle', 'site:3', 'settle', 'tap:Order', 'advance:1', 'settle']),
  'p-sight-yard': ('system-run-sight-docked', 'phone', ['tap:Outpost', 'settle', 'at:105,647', 'settle']),
  'p-sight-yard-more': ('system-run-sight-docked', 'phone',
                        ['tap:Outpost', 'settle', 'at:105,647', 'settle', 'tap:SHIPS · 4 MORE ▼', 'settle']),
  't-new-base-rail': ('system-run-new-base', 'tablet', []),
  'p-new-base': ('system-run-new-base', 'phone', ['tap:System map', 'settle', 'body:Fallen base', 'settle']),
  't-strike-thrown': ('system-run-strike-thrown', 'tablet',
                      ['tap:System map', 'settle', "body:Raiders' base", 'settle', 'tap:Last strike', 'settle']),
  't-strike-lost': ('system-run-strike-lost', 'tablet',
                    ['tap:System map', 'settle', "body:Raiders' base", 'settle', 'tap:Last strike', 'settle']),
  't-base-found-rail': ('system-run-base-found', 'tablet', []),
  't-radio-ship': ('system-run-ships', 'tablet', ['tap:System map', 'settle', 'body:Cradle', 'settle', 'tap:Look at the dark ship', 'settle']),
  'p-radio-card': ('system-run-ships', 'phone', ['tap:System map', 'settle', 'body:Cradle', 'settle']),
  't-radio-rail': ('system-run-radio', 'tablet', []),
  't-radio-veil': ('system-run-radio', 'tablet', ['tap:System map', 'settle', 'body:Veil', 'settle']),
  't-radio-rack': ('system-run-radio', 'tablet',
                   ['tap:System map', 'settle', 'body:Veil', 'settle', 'tap:Look at the service rack', 'settle']),
  't-radio-crate': ('system-run-radio-crate', 'tablet', ['tap:Six empty sockets', 'settle']),
  'p-radio-crate': ('system-run-radio-crate', 'phone',
                    ['tap:System map', 'settle', 'body:Veil', 'settle', 'tap:What we found here', 'settle']),
  't-radio-hull': ('system-run-radio-hull', 'tablet',
                   ['tap:System map', 'settle', 'body:Marrow', 'settle', 'tap:What we found here', 'settle']),
  'p-radio-hull': ('system-run-radio-hull', 'phone',
                   ['tap:System map', 'settle', 'body:Marrow', 'settle', 'tap:What we found here', 'settle']),
  'p-radio-pad': ('system-run-radio-hull', 'phone',
                  ['tap:System map', 'settle', 'body:Marrow', 'settle', 'tap:What we found here', 'settle', 'tap:‹ Earlier',
                   'settle']),
  # The old war (D436): the three records at Cradle, and the shelter on Splint.
  'd-old-war-home': ('system-run-old-war', 'desktop',
                  ['tap:System map', 'settle', 'body:Cradle', 'settle', 'tap:Look at the dark ship', 'settle', 'tap:What we know so far', 'settle', 'tap:‹ Earlier', 'settle']),
  'd-old-war-shelter': ('system-run-old-war', 'desktop',
                  ['tap:System map', 'settle', 'body:Splint', 'settle', 'tap:Look inside the shelter', 'settle']),
  'd-old-war-notebook': ('system-run-old-war-read', 'desktop',
                  ['tap:System map', 'settle', 'body:Splint', 'settle', 'tap:What we found here', 'settle']),
  't-old-war-home': ('system-run-old-war', 'tablet',
                  ['tap:System map', 'settle', 'body:Cradle', 'settle', 'tap:Look at the dark ship', 'settle', 'tap:What we know so far', 'settle', 'tap:‹ Earlier', 'settle']),
  't-old-war-shelter': ('system-run-old-war', 'tablet',
                  ['tap:System map', 'settle', 'body:Splint', 'settle', 'tap:Look inside the shelter', 'settle']),
  't-old-war-notebook': ('system-run-old-war-read', 'tablet',
                  ['tap:System map', 'settle', 'body:Splint', 'settle', 'tap:What we found here', 'settle']),
  'p-old-war-home': ('system-run-old-war', 'phone',
                  ['tap:System map', 'settle', 'body:Cradle', 'settle', 'tap:Look at the dark ship', 'settle', 'tap:What we know so far', 'settle', 'tap:‹ Earlier', 'settle']),
  'p-old-war-shelter': ('system-run-old-war', 'phone',
                  ['tap:System map', 'settle', 'body:Splint', 'settle', 'tap:Look inside the shelter', 'settle']),
  'p-old-war-notebook': ('system-run-old-war-read', 'phone',
                  ['tap:System map', 'settle', 'body:Splint', 'settle', 'tap:What we found here', 'settle']),
  'p-old-war-card': ('system-run-old-war', 'phone', ['tap:System map', 'settle', 'body:Splint', 'settle']),
  # The chronicle (D426): the Log's headline after three days away, and the page read whole.
  # D427: the scout of day 3 on its way, in the Outpost's sky, and the fight it lost to a Shield.
  'd-inbound': ('system-run-inbound', 'desktop', []),
  't-inbound': ('system-run-inbound', 'tablet', []),
  'p-inbound': ('system-run-inbound', 'phone', []),
  't-raid-fought': ('system-run-raid-fought', 'tablet', []),
  'p-raid-fought': ('system-run-raid-fought', 'phone', []),
  't-chronicle-away': ('system-run-new-base-away', 'tablet', []),
  'p-chronicle-away': ('system-run-radio-hull-away', 'phone', []),
  't-chronicle': ('system-run-new-base-away', 'tablet', ['line:Since Day', 'settle']),
  't-chronicle-older': ('system-run-new-base-away', 'tablet', ['line:Since Day', 'settle', 'tap:Older ›', 'settle']),
  'p-chronicle': ('system-run-radio-hull-away', 'phone', ['line:Since Day', 'settle']),
  't-day14-outpost': ('system-run-day14', 'tablet', []),
  'p-day14-outpost': ('system-run-day14', 'phone', []),
  't-day14-map': ('system-run-day14', 'tablet', ['tap:System map', 'settle']),
  # The chamberlain's charter hint (D90, D352) in the run a newcomer on the hints plays, its card paged to: its longer
  # title on each size, the detail a phone's strip cuts, the card a tablet has on its second page, and the longest.
  'p-charter-lab': ('system-run-charter-lab', 'phone', ['seek:Raise the Lab for']),
  't-charter-lab': ('system-run-charter-lab', 'tablet', ['seek:Raise the Lab for']),
  'd-charter-lab': ('system-run-charter-lab', 'desktop', ['seek:Raise the Lab for']),
  'p-charter-research': ('system-run-charter-research', 'phone', ['seek:Research the governor']),
  't-charter-freighter': ('system-run-charter-freighter', 'tablet', ['seek:Research the freighter']),
  't-charter-settler': ('system-run-charter-settler', 'tablet', ['seek:Build a settler']),
  'd-system-marrow': ('system-run', 'desktop', ['tap:System map', 'settle', 'body:Marrow']),
  't-system-marrow': ('system-run', 'tablet', ['tap:System map', 'settle', 'body:Marrow']),
  'p-system-marrow': ('system-run', 'phone', ['tap:System map', 'settle', 'body:Marrow']),
  # The star from the furthest the map is zoomed out to the far places (D189, ADR-043).
  'd-system-far': ('system-run', 'desktop', ['tap:System map', 'settle', 'tap:−', 'tap:−', 'settle']),
  'p-system-far': ('system-run', 'phone', ['tap:System map', 'settle', 'tap:−', 'tap:−', 'settle']),
  't-system-veil': ('system-run', 'tablet', ['tap:System map', 'settle', 'body:Veil']),
  'p-system-veil': ('system-run', 'phone', ['tap:System map', 'settle', 'body:Veil']),
  't-system-zoom': ('system-run', 'tablet', ['tap:System map', 'settle', 'body:Cradle', 'tap:View base ↗', 'wait:200']),
  't-system-trader': ('system-run-trader', 'tablet', ['tap:System map', 'settle']),
  'd-map-survey': ('system-run-ships', 'desktop', ['tap:System map', 'settle']),
  # Send to Veil explicitly, then wait for its report and the onward hint. Review alone never sends.
  'd-map-marrow': ('system-run-ships', 'desktop', ['tap:System map', 'settle', 'tap:Review flight', 'settle', 'tap:Send',
                                                  'advance:225', 'settle', 'tap:System map', 'settle']),
  't-map-review': ('system-run-ships', 'tablet', ['tap:System map', 'settle', 'tap:Review flight', 'settle']),
  'd-system-ships': ('system-run-ships', 'desktop', []),
  't-system-send': ('system-run-ships', 'tablet', ['tap:System map', 'settle', 'body:Veil', 'tap:Send a ship here']),
  'p-system-send': ('system-run-ships', 'phone', ['tap:System map', 'settle', 'body:Veil', 'tap:Send a ship here']),
  # The continuous map (Game/System-Map.md 2.19) against the four mockup views (D200, ADR-045, Design/Mockups/D200/)
  # on every size, at the mockups' moment, day 2 08:26: the first visit's composition, the widest, the
  # mid zoom with Marrow, and the first visit turned 98° and tilted to 45°, as mockup 4 is, by a twist
  # (counter-clockwise, as the mockup's azimuth turns) and two presses of F.
  'd-map-widest': ('system-run', 'desktop', ['advance:805', 'hint', 'tap:System map', 'settle', 'tap:−', 'tap:−', 'tap:−', 'tap:−', 'tap:−', 'tap:−', 'tap:−', 'tap:−', 'tap:−', 'tap:−', 'tap:−', 'tap:−', 'settle']),
  'd-map-mid': ('system-run', 'desktop', ['advance:805', 'hint', 'tap:System map', 'settle', 'tap:−', 'tap:−', 'tap:−', 'tap:−', 'tap:−', 'tap:−', 'settle']),
  'd-map-first': ('system-run', 'desktop', ['advance:805', 'hint', 'tap:System map', 'settle']),
  't-map-widest': ('system-run', 'tablet', ['advance:805', 'hint', 'tap:System map', 'settle', 'tap:−', 'tap:−', 'tap:−', 'tap:−', 'tap:−', 'tap:−', 'tap:−', 'tap:−', 'tap:−', 'tap:−', 'tap:−', 'tap:−', 'settle']),
  't-map-mid': ('system-run', 'tablet', ['advance:805', 'hint', 'tap:System map', 'settle', 'tap:−', 'tap:−', 'tap:−', 'tap:−', 'tap:−', 'tap:−', 'settle']),
  't-map-first': ('system-run', 'tablet', ['advance:805', 'hint', 'tap:System map', 'settle']),
  'p-map-widest': ('system-run', 'phone', ['advance:805', 'hint', 'tap:System map', 'settle', 'tap:−', 'tap:−', 'tap:−', 'tap:−', 'tap:−', 'tap:−', 'tap:−', 'tap:−', 'tap:−', 'tap:−', 'tap:−', 'tap:−', 'settle']),
  'p-map-mid': ('system-run', 'phone', ['advance:805', 'hint', 'tap:System map', 'settle', 'tap:−', 'tap:−', 'tap:−', 'tap:−', 'tap:−', 'tap:−', 'settle']),
  'p-map-first': ('system-run', 'phone', ['advance:805', 'hint', 'tap:System map', 'settle']),
  'd-map-turned': ('system-run', 'desktop', ['advance:805', 'hint', 'tap:System map', 'settle', 'twist:-98', 'press:F', 'press:F', 'settle']),
  't-map-turned': ('system-run', 'tablet', ['advance:805', 'hint', 'tap:System map', 'settle', 'twist:-98', 'press:F', 'press:F', 'settle']),
  'p-map-turned': ('system-run', 'phone', ['advance:805', 'hint', 'tap:System map', 'settle', 'twist:-98', 'press:F', 'press:F', 'settle']),
  # The glide onto Cradle's base at 0, 25, 50, 75 and 100% of its HANDOFF_MILLISECONDS (M29).
  't-map-glide-0': ('system-run', 'tablet', ['advance:805', 'hint', 'tap:System map', 'settle', 'body:Cradle', 'tap:View base ↗']),
  't-map-glide-25': ('system-run', 'tablet', ['advance:805', 'hint', 'tap:System map', 'settle', 'body:Cradle', 'tap:View base ↗', 'wait:112']),
  't-map-glide-50': ('system-run', 'tablet', ['advance:805', 'hint', 'tap:System map', 'settle', 'body:Cradle', 'tap:View base ↗', 'wait:225']),
  't-map-glide-75': ('system-run', 'tablet', ['advance:805', 'hint', 'tap:System map', 'settle', 'body:Cradle', 'tap:View base ↗', 'wait:337']),
  't-map-glide-100': ('system-run', 'tablet', ['advance:805', 'hint', 'tap:System map', 'settle', 'body:Cradle', 'tap:View base ↗', 'wait:450']),
  # Out from the first visit by half a notch a shot, over the scales where the moons close on Hollin
  # and the spheres become points (M39, AC-11, D236).
  't-map-fade-1': ('system-run', 'tablet', ['advance:805', 'hint', 'tap:System map', 'settle', 'wheel:-0.5', 'settle']),
  't-map-fade-2': ('system-run', 'tablet', ['advance:805', 'hint', 'tap:System map', 'settle', 'wheel:-1', 'settle']),
  't-map-fade-3': ('system-run', 'tablet', ['advance:805', 'hint', 'tap:System map', 'settle', 'wheel:-1.5', 'settle']),
  't-map-fade-4': ('system-run', 'tablet', ['advance:805', 'hint', 'tap:System map', 'settle', 'wheel:-2', 'settle']),
  't-map-fade-5': ('system-run', 'tablet', ['advance:805', 'hint', 'tap:System map', 'settle', 'wheel:-2.5', 'settle']),
  't-map-fade-6': ('system-run', 'tablet', ['advance:805', 'hint', 'tap:System map', 'settle', 'wheel:-3', 'settle']),
  # Hollin's card, with its moons as chips (M18); Recenter lit once the view has drifted (M47).
  't-map-hollin-card': ('system-run', 'tablet', ['advance:805', 'hint', 'tap:System map', 'settle', 'body:Hollin', 'settle']),
  't-map-recenter': ('system-run', 'tablet', ['advance:805', 'hint', 'tap:System map', 'settle', 'pan:600,300', 'settle']),
  # The map left and come back to an hour later: the pose is the one left, on the bodies as they now
  # are (M27).
  't-map-return-before': ('system-run', 'tablet', ['tap:System map', 'settle', 'pan:400,0', 'settle']),
  't-map-return-after': ('system-run', 'tablet', ['tap:System map', 'settle', 'pan:400,0', 'settle', 'tap:Outpost', 'settle', 'advance:60', 'tap:System map', 'settle']),
  # The phone turned to landscape on the map (M53, H5), and the star off the desktop's view (M50).
  'p-map-rotated': ('system-run', 'phone', ['tap:System map', 'settle', 'resize:1688x780', 'settle']),
  'd-map-valen-offscreen': ('system-run', 'desktop', ['tap:System map', 'settle', 'pan:-2200,0', 'settle']),
  # D415: a shadow out towards the raiders' scout, burning, and a scout of Veil braking for home, each on
  # its trip with its tag.
  'd-system-shadow-out': ('system-run-shadow', 'desktop', ['tap:System map', 'settle']),
  't-system-shadow-out': ('system-run-shadow', 'tablet', ['tap:System map', 'settle']),
  'p-system-shadow-out': ('system-run-shadow', 'phone', ['tap:System map', 'settle']),
  'd-system-scout-home': ('system-run-scout-home', 'desktop', ['tap:System map', 'settle']),
  't-system-scout-home': ('system-run-scout-home', 'tablet', ['tap:System map', 'settle']),
  'p-system-scout-home': ('system-run-scout-home', 'phone', ['tap:System map', 'settle']),
}


def main() -> int:
  parser = argparse.ArgumentParser(description=__doc__.splitlines()[0])
  parser.add_argument('--only', nargs='*', default=None, help='shot names to render')
  parser.add_argument('--out', default=str(Build.OUT / 'shots'))
  args = parser.parse_args()

  if subprocess.run([sys.executable, str(HERE / 'Build.py')]).returncode != 0:
    return 1
  out = Path(args.out)
  out.mkdir(parents=True, exist_ok=True)
  missing = 0
  for name, (scenario, size, actions) in SHOTS.items():
    if args.only and name not in args.only:
      continue
    dump = out / f'{name}.json'
    result = subprocess.run([str(Build.DRIVER), scenario, size, *actions, f'dump:{dump}'])
    if result.returncode != 0:
      print(f'{name}: a tap found no text; the picture shows where it stopped', file=sys.stderr)
      missing += 1
    Render.Render(dump, out / f'{name}.png')
    print(out / f'{name}.png')
  return 0 if missing == 0 else 1


if __name__ == '__main__':
  sys.exit(main())
