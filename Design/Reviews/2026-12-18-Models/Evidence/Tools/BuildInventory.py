"""The shared inventory: every model with its use, where it is seen, how large, and what it is made of.

usage: python3 BuildInventory.py METRICS_DIR OUT_MD

Review tooling. Joins Metrics/Inventory.csv and Topology.csv (Inventory.py), Metrics/ApparentSizes.csv (PixelSizes.py over
the software-preview draw lists) and the use classification traced in RuntimeTrace.md section 1.
"""

import csv
import sys
from collections import defaultdict
from pathlib import Path

USE = {
  'Keel': ('ACTIVE', 'Always: the first section of every station', '1', 'The truss foot of the spire, toward the body; carries the first lamps', 'BaseStation.cpp:567'),
  'DepotTier': ('ACTIVE', 'Depot level 1, 3, 5 each add a tier', '3', 'Depot: a frame tier that carries two tanks', 'BaseStation.cpp:593'),
  'DepotTank': ('ACTIVE', 'One per Depot level', '6', 'Depot: a storage tank on a tier socket', 'BaseStation.cpp:596'),
  'ShipyardEnd': ('ACTIVE', 'Shipyard built or rising: always two', '2', 'Shipyard: the foot and head plates of the yard', 'BaseStation.cpp:602,611'),
  'ShipyardBay': ('ACTIVE', 'One per Shipyard level', '3', 'Shipyard: an open building bay', 'BaseStation.cpp:607'),
  'HabitatRing': ('ACTIVE', 'One per Habitat level', '6', 'Habitat: a crew ring with windows', 'BaseStation.cpp:620'),
  'DockHub': ('ACTIVE', 'One per Dock level', '5', 'Dock: the hub a docking arm stands on', 'BaseStation.cpp:634'),
  'DockArm': ('ACTIVE', 'One per Dock level, alternating sides', '5', 'Dock: the arm ships berth at', 'BaseStation.cpp:635'),
  'CommandCore': ('ACTIVE', 'Always (every base is founded with Command 1)', '1', 'Command: the first thing a new player owns; the lock the seat ship docks to', 'BaseStation.cpp:641'),
  'CommandDeck': ('ACTIVE', 'Command level n gives n-1 decks', '4', 'Command: an added deck', 'BaseStation.cpp:644-647'),
  'CommandCap': ('ACTIVE', 'Always, on top of Command', '1', 'Command: the cap and its aerials', 'BaseStation.cpp:650'),
  'LabCore': ('ACTIVE', 'Lab built or rising', '1', 'Lab: the core the instrument booms stand on', 'BaseStation.cpp:655'),
  'LabBoom': ('ACTIVE', 'One per Lab level, at most 3', '3', 'Lab: an instrument boom', 'BaseStation.cpp:656-659'),
  'ArrayMast': ('ACTIVE', 'One per Array level', '4', 'Array: a mast section with a dish', 'BaseStation.cpp:668'),
  'ArrayTip': ('ACTIVE', 'With the Array, on the top mast', '1', 'Array: the tip of the spire', 'BaseStation.cpp:672'),
  'Collar': ('ACTIVE', 'One per free building site (the start base has three)', '6-10', 'An empty site: the ring a module will be built on; lit while a build waits', 'BaseStation.cpp:571'),
  'BuildFrame': ('CONDITIONAL', 'A module rising or upgrading; stretched to the section height', '1 per build', 'Scaffold around a module under construction', 'BaseStation.cpp:680-693'),
  'ShieldField': ('CONDITIONAL', 'Shield level >= 1; glow pass only', '1', 'Effect: the [O III] plasma glow held around the station', 'ShieldGlow.cpp:171'),
  'ShieldCoil': ('CONDITIONAL', 'One per Shield level, at most 5', '5', 'Shield: a field coil around the spire', 'ShieldGlow.cpp:174'),
  'SeatShip': ('ACTIVE', 'Arrival: always, the hero. Base: when the seat is docked there', '1', "The player's own ship: the arrival's subject, then docked at Command's lock", 'ArrivalScreen.cpp:292-306; BaseScreen.cpp:1991-1996'),
  'SurveyShip': ('ACTIVE', 'Docked, arriving or leaving; also the tumbling wreck in the arrival', '1 per ship', 'Survey ship; and the lost expedition ship (unlit)', 'BaseStation.cpp:703; ArrivalScreen.cpp:321-331'),
  'GuardShip': ('ACTIVE', 'Docked here (after Shipyard 2 and research)', '1 per ship', 'The armed defender', 'BaseStation.cpp:707'),
  'Freighter': ('CONDITIONAL', 'Docked here (needs Shipyard 3 and research)', '1 per ship', 'Bulk cargo hauler', 'BaseStation.cpp:711'),
  'Settler': ('CONDITIONAL', 'Docked here until it founds a base (spent)', '1 per ship', 'Colony ship with landers', 'BaseStation.cpp:705'),
  'Trader': ('CONDITIONAL', "The trader's call: one sim hour at the dock", '1', 'Visiting merchant, never the player\'s', 'BaseStation.cpp:709; BaseScreen.cpp:1900-1903'),
  'Raider': ('CONDITIONAL', 'Siege only: three, 3,000 m beyond the axis', '3', 'The hostile', 'BaseScreen.cpp:1733-1754'),
  'Exhaust': ('CONDITIONAL', 'Arrival only, while the core is above 500 K (about 60.7 to 123.7 s)', '1', "Effect: the hot face of the seat ship's engine core, seen through the throat", 'ArrivalScreen.cpp:335-344'),
}


def Main():
  metrics, out = Path(sys.argv[1]), Path(sys.argv[2])
  inventory = {row['part']: row for row in csv.DictReader(open(metrics / 'Inventory.csv', newline=''))}
  topology = {row['part']: row for row in csv.DictReader(open(metrics / 'Topology.csv', newline=''))}
  sizes = defaultdict(list)
  for row in csv.DictReader(open(metrics / 'ApparentSizes.csv', newline='')):
    if row['onFrame'] == 'True' and row['boxWidthPixels']:
      extent = max(float(row['boxWidthPixels']), float(row['boxHeightPixels']))
      millimeters = extent / float(row['pixelsPerMillimeter'])
      sizes[row['part']].append((extent, millimeters, row['frame']))

  def Seen(_part, _frames):
    found = [entry for entry in sizes[_part] if entry[2] in _frames]
    if not found:
      return '-'
    extent, millimeters, _ = max(found)
    return f'{extent:.0f} px / {millimeters:.1f} mm'

  def Largest(_part, _prefix=None):
    found = [entry for entry in sizes[_part] if _prefix is None or entry[2].startswith(_prefix)]
    if not found:
      return '-'
    extent, millimeters, frame = max(found, key=lambda entry: entry[1])
    return f'{extent:.0f} px / {millimeters:.1f} mm in `{frame}`'

  lines = ['# The shared inventory: all 27 models', '',
           'Every model in `GameData/Models/`, as the game\'s loader reads it at revision `34d49ca7`. Use and conditions are traced in '
           '[`RuntimeTrace.md`](RuntimeTrace.md) section 1; geometry and texture figures come from `Tools/Inventory.py` over the game\'s '
           'own loader in Python; sizes on screen come from `Tools/PixelSizes.py` over the software-preview draw lists '
           '([`Metrics/ApparentSizes.csv`](Metrics/ApparentSizes.csv)).', '',
           '**Status.** All 27 files are referenced by game code. None is unused, none is test-only, none is unresolved. '
           '19 are ACTIVE (seen in ordinary play from the first session) and 8 are CONDITIONAL (seen only once a named condition holds). '
           'The `Frame` empty of `ShipyardBay.glb` is read by nothing.', '',
           '**Not models.** The body (Hollin and the other bodies), its ring, the sky, the stars and the star itself are drawn by shaders, '
           'not from `.glb` files (`RuntimeTrace.md` section 6). They are scenery in every frame of this review and are out of its scope, '
           'except where they change how a model reads.', '',
           '## 1. Use', '',
           '| # | Model | Status | When it is on screen | Most at once | Role | Drawn at |',
           '|---:|---|---|---|---|---|---|']
  for part, row in inventory.items():
    status, when, most, role, where = USE[part]
    lines.append(f'| {row["number"]} | {part} | {status} | {when} | {most} | {role} | `{where}` |')

  lines += ['', '## 2. Size on screen', '',
            'The longer side of the model\'s projected box, in pixels and in millimetres of glass, measured from the draw lists. '
            '"Start" is a new station (Command 1); "full" is every module at its top level with seven ships and the trader docked. '
            'A dash means the model is not in that frame. The phone is 780 x 1688 px, the tablet 2560 x 1706, the desktop 3200 x 2000.', '',
            '| Model | Phone, start | Phone, full | Tablet, start | Tablet, full | Largest in ordinary play | Largest in the arrival |',
            '|---|---|---|---|---|---|---|']
  for part in inventory:
    lines.append(f'| {part} | {Seen(part, ("p-start",))} | {Seen(part, ("p-full",))} | {Seen(part, ("t-start",))} | {Seen(part, ("t-full",))} | '
                 f'{LargestOf(sizes[part], False)} | '
                 f'{LargestOf(sizes[part], True)} |')

  lines += ['', '## 3. What each is made of', '',
            'Vertices and triangles as the loader counts them. "Welded" is the number of distinct positions. "Flat" is the share of triangles '
            'whose three normals are the face\'s own (hard-shaded). Edges are counted by the angle between the two faces they join. '
            'Images are the texture slots filled; there are only three distinct images in the whole set.', '',
            '| Model | X x Y x Z m | Vertices | Triangles | Welded | Shells | Open edges | Flat | Edges at 90 / bevelled 20-70 / soft 1-20 | Materials | Images | Lights | Named points |',
            '|---|---|---:|---:|---:|---:|---:|---:|---|---|---|---:|---|']
  for part, row in inventory.items():
    topo = topology[part]
    lines.append(f'| {part} | {float(row["sizeX"]):g} x {float(row["sizeY"]):g} x {float(row["sizeZ"]):g} | {row["vertices"]} | {row["triangles"]} | '
                 f'{topo["weldedPoints"]} | {topo["shells"]} | {topo["openEdges"]} | {float(topo["flatTriangleShare"]):.0%} | '
                 f'{topo["edges90"]} / {topo["edgesBevel20to70"]} / {topo["edgesSoft1to20"]} | {row["materials"]} | {row["textureSlots"] or "-"} | '
                 f'{row["lights"]} | {row["points"] or "-"} |')
  total_vertices = sum(int(row['vertices']) for row in inventory.values())
  total_triangles = sum(int(row['triangles']) for row in inventory.values())
  lines += ['', f'Totals: {total_vertices} vertices, {total_triangles} triangles. The loader\'s current settings are 100,000 vertices and 6,500,000 bytes '
            'as a runtime table; the owner has said not to take the vertex figure as a limit for this review.', '']
  out.write_text('\n'.join(lines))
  print('wrote', out)


def LargestOf(_entries, _arrival):
  found = [entry for entry in _entries if any(word in entry[2] for word in ('arrival', 'motion-bell', 'motion-turnover', 'motion-lock')) == _arrival]
  if not found:
    return '-'
  extent, millimeters, frame = max(found, key=lambda entry: entry[1])
  return f'{extent:.0f} px / {millimeters:.1f} mm in `{frame}`'


if __name__ == '__main__':
  Main()
