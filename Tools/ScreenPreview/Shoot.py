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

# name: (scenario, size, actions before the dump)
SHOTS = {
  # Outpost command experience: actual system shell at desktop, ultrawide and touch sizes.
  'hd-outpost': ('system-run', 'hd', []),
  'qhd-outpost': ('system-run', 'qhd', []),
  '720p-outpost': ('system-run', '720p', []),
  'uw-outpost': ('system-run', 'ultrawide', []),
  'touch-outpost': ('system-run', 'touch', []),
  'hd-hover': ('system-run', 'hd', ['hover-site:2']),
  'p-build-site': ('system-run', 'phone', ['site:4', 'tap:Shipyard']),
  'p-build-details': ('system-run', 'phone', ['site:4', 'tap:Shipyard', 'tap:Cost and timing details']),
  'p-collapsed': ('system-run', 'phone', ['tap:Build / upgrade', 'tap:Shipyard', 'tap:Add to build queue', 'advance:2', 'tap:OPERATIONS']),
  'hd-facility': ('system-run', 'hd', ['site:2']),
  'p-facility': ('system-run', 'phone', ['site:2']),
  'hd-operations': ('system-run', 'hd', ['tap:Build / upgrade', 'tap:Shipyard', 'tap:Add to build queue', 'walls', 'tap:Add to build queue', 'advance:2']),
  'p-operations': ('system-run', 'phone', ['tap:Build / upgrade', 'tap:Shipyard', 'tap:Add to build queue', 'walls', 'tap:Add to build queue', 'advance:2']),
  'hd-resources': ('system-run', 'hd', ['tap:MATERIALS']),

  # The base view and its rail (SA.5, SA.6; ADR-030), over the base fixture.
  'p-base-start': ('base-start', 'phone', []),
  'p-base-sheet': ('base-start', 'phone', ['site:4', 'tap:Shipyard']),
  'p-base-week1': ('base-week1', 'phone', []),
  't-base-start': ('base-start', 'tablet', []),
  't-base-sheet': ('base-start', 'tablet', ['tap:Build / upgrade', 'tap:Shipyard']),
  't-base-upgrade': ('base-start', 'tablet', ['site:2']),
  't-base-queued': ('base-start', 'tablet', ['tap:Build / upgrade', 'tap:Shipyard', 'tap:Add to build queue', 'advance:3']),
  't-base-week1': ('base-week1', 'tablet', []),
  't-base-cancel': ('base-week1', 'tablet', ['site:2']),
  't-base-walls': ('base-start', 'tablet', ['walls']),
  'd-base-walls': ('base-start', 'desktop', ['walls']),
  'p-base-walls': ('base-start', 'phone', ['walls']),
  # D201: the job under way with its ring and the time it has left, and one waiting with its place.
  'd-base-run-two': ('base-run', 'desktop', ['tap:Build / upgrade', 'tap:Shipyard', 'tap:Add to build queue', 'walls', 'tap:Add to build queue', 'advance:2']),
  't-base-run-two': ('base-run', 'tablet', ['tap:Build / upgrade', 'tap:Shipyard', 'tap:Add to build queue', 'walls', 'tap:Add to build queue', 'advance:2']),
  'p-base-run-two': ('base-run', 'phone', ['site:4', 'tap:Shipyard', 'tap:Add to build queue', 'walls', 'tap:Add to build queue', 'advance:2']),
  'p-topbar-stores': ('topbar-stores', 'phone', []),
  't-topbar-stores': ('topbar-stores', 'tablet', []),
  'd-system-two': ('system-run', 'desktop', ['tap:Build / upgrade', 'tap:Depot', 'tap:Add to build queue', 'walls', 'tap:Add to build queue', 'advance:2', 'wait:1000']),
  't-system-two': ('system-run', 'tablet', ['tap:Build / upgrade', 'tap:Depot', 'tap:Add to build queue', 'walls', 'tap:Add to build queue', 'advance:2', 'wait:1000']),
  'p-system-one': ('system-run', 'phone', ['tap:Build / upgrade', 'tap:Depot', 'tap:Add to build queue', 'advance:2', 'wait:1000']),
  't-base-research': ('base-week1', 'tablet', ['site:5']),
  't-base-run': ('base-run', 'tablet', []),
  'p-base-run': ('base-run', 'phone', []),
  't-base-scout': ('base-run-scout', 'tablet', []),
  'p-base-scout': ('base-run-scout', 'phone', []),
  't-base-scout-answer': ('base-run-scout', 'tablet', ['line:Unknown ships', 'tap:Raise the alert']),
  't-base-scout-sent': ('base-run-scout', 'tablet', ['line:Unknown ships', 'tap:Raise the alert', 'line:Send:', 'advance:20']),
  't-base-assault': ('base-run-assault', 'tablet', []),
  't-base-shipyard': ('base-run-shipyard', 'tablet', ['site:4']),
  'p-base-shipyard': ('base-run-shipyard', 'phone', ['site:4']),
  't-base-shipyard-upgrade': ('base-run-shipyard', 'tablet', ['site:4', 'tap:Upgrade']),
  't-base-lab': ('base-run-lab', 'tablet', ['site:4']),
  'p-base-lab': ('base-run-lab', 'phone', []),
  't-system-lab': ('system-run-lab', 'tablet', []),
  'p-system-lab': ('system-run-lab', 'phone', []),
  't-base-ships': ('base-run-ships', 'tablet', []),
  't-base-send': ('base-run-ships', 'tablet', ['tap:Survey ship']),
  'p-base-send': ('base-run-ships', 'phone', ['tap:Survey ship']),
  't-base-offers': ('base-run-offers', 'tablet', []),
  'p-base-offers': ('base-run-offers', 'phone', []),
  't-base-traded': ('base-run-traded', 'tablet', []),
  't-system-offer': ('system-run-offers', 'tablet', ['tap:A derelict near Marrow', 'wait:500']),
  't-base-offer-sheet': ('base-run-offers', 'tablet', ['tap:A derelict near Marrow']),
  'p-base-offer-sheet': ('base-run-offers', 'phone', ['tap:A derelict near Marrow']),
  't-base-assault-sheet': ('base-run-assault', 'tablet', ['line:Cradle under siege']),
  't-base-run-walls': ('base-run', 'tablet', ['walls', 'tap:Add to build queue', 'advance:2']),
  'p-base-cancel': ('base-week1', 'phone', ['site:7']),
  'd-base-start': ('base-start', 'desktop', []),
  'd-base-week1': ('base-week1', 'desktop', []),
  # The system screen (SA.8, ADR-037, ADR-040): the inner system on the 3D view (D200), with far places
  # off it as pointers at its edge (D176), a body's card (D177), the glide onto a base, the send sheet from the card and
  # the trader's ship (D140), over a real HostedRun of the first week.
  'd-system-outpost': ('system-run', 'desktop', []),
  'd-system-building': ('system-run', 'desktop', ['tap:Build / upgrade', 'tap:Depot', 'tap:Add to build queue', 'advance:3']),
  'p-system-building': ('system-run', 'phone', ['tap:Build / upgrade', 'tap:Depot', 'tap:Add to build queue', 'advance:3']),
  't-system-outpost': ('system-run', 'tablet', []),
  'p-system-outpost': ('system-run', 'phone', []),
  'd-system-map': ('system-run', 'desktop', ['tap:System map', 'wait:500']),
  't-system-map': ('system-run', 'tablet', ['tap:System map', 'wait:500']),
  'p-system-map': ('system-run', 'phone', ['tap:System map', 'wait:500']),
  'd-system-marrow': ('system-run', 'desktop', ['tap:System map', 'wait:500', 'body:Marrow']),
  't-system-marrow': ('system-run', 'tablet', ['tap:System map', 'wait:500', 'body:Marrow']),
  'p-system-marrow': ('system-run', 'phone', ['tap:System map', 'wait:500', 'body:Marrow']),
  't-system-home': ('system-run', 'tablet', ['tap:System map', 'wait:500', 'tap:Inner system ▾', 'tap:Home group']),
  'd-system-home': ('system-run', 'desktop', ['tap:System map', 'wait:500', 'tap:Inner system ▾', 'tap:Home group']),
  'p-system-home': ('system-run', 'phone', ['tap:System map', 'wait:500', 'tap:Inner system ▾', 'tap:Home group']),
  # The star from the furthest the map is zoomed out to the far places (D189, ADR-043).
  'd-system-far': ('system-run', 'desktop', ['tap:System map', 'wait:500', 'tap:−', 'tap:−']),
  'p-system-far': ('system-run', 'phone', ['tap:System map', 'wait:500', 'tap:−', 'tap:−']),
  't-system-veil': ('system-run', 'tablet', ['tap:System map', 'wait:500', 'body:Veil']),
  'p-system-veil': ('system-run', 'phone', ['tap:System map', 'wait:500', 'body:Veil']),
  't-system-zoom': ('system-run', 'tablet', ['tap:System map', 'wait:500', 'body:Cradle', 'tap:View base ↗', 'wait:200']),
  't-system-trader': ('system-run-trader', 'tablet', ['tap:System map', 'wait:500']),
  't-system-send': ('system-run-ships', 'tablet', ['tap:System map', 'wait:500', 'body:Veil', 'tap:Send a ship here']),
  'p-system-send': ('system-run-ships', 'phone', ['tap:System map', 'wait:500', 'body:Veil', 'tap:Send a ship here']),
  # The 3D system view's four mockup views (D200, ADR-045, Design/Mockups/D200/) on every size, at the
  # mockups' moment, day 2 08:26: the full system, the mid zoom with Marrow, and Hollin's group; and the
  # group turned 98° and tilted to 45°, as mockup 4 is, by a twist (counter-clockwise, as the mockup's
  # azimuth turns) and two presses of F.
  'd-view-full': ('system-run', 'desktop', ['advance:805', 'hint', 'tap:System map', 'wait:500', 'tap:Inner system ▾', 'tap:Full system']),
  'd-view-mid': ('system-run', 'desktop', ['advance:805', 'hint', 'tap:System map', 'wait:500', 'tap:Inner system ▾', 'tap:Home group', 'tap:−', 'tap:−', 'tap:−', 'tap:−', 'tap:−']),
  'd-view-group': ('system-run', 'desktop', ['advance:805', 'hint', 'tap:System map', 'wait:500', 'tap:Inner system ▾', 'tap:Home group']),
  't-view-full': ('system-run', 'tablet', ['advance:805', 'hint', 'tap:System map', 'wait:500', 'tap:Inner system ▾', 'tap:Full system']),
  't-view-mid': ('system-run', 'tablet', ['advance:805', 'hint', 'tap:System map', 'wait:500', 'tap:Inner system ▾', 'tap:Home group', 'tap:−', 'tap:−', 'tap:−', 'tap:−', 'tap:−']),
  't-view-group': ('system-run', 'tablet', ['advance:805', 'hint', 'tap:System map', 'wait:500', 'tap:Inner system ▾', 'tap:Home group']),
  'p-view-full': ('system-run', 'phone', ['advance:805', 'hint', 'tap:System map', 'wait:500', 'tap:Inner system ▾', 'tap:Full system']),
  'p-view-mid': ('system-run', 'phone', ['advance:805', 'hint', 'tap:System map', 'wait:500', 'tap:Inner system ▾', 'tap:Home group', 'tap:−', 'tap:−', 'tap:−', 'tap:−', 'tap:−']),
  'p-view-group': ('system-run', 'phone', ['advance:805', 'hint', 'tap:System map', 'wait:500', 'tap:Inner system ▾', 'tap:Home group']),
  'd-view-turned': ('system-run', 'desktop', ['advance:805', 'hint', 'tap:System map', 'wait:500', 'tap:Inner system ▾', 'tap:Home group', 'twist:-98', 'press:F', 'press:F']),
  't-view-turned': ('system-run', 'tablet', ['advance:805', 'hint', 'tap:System map', 'wait:500', 'tap:Inner system ▾', 'tap:Home group', 'twist:-98', 'press:F', 'press:F']),
  'p-view-turned': ('system-run', 'phone', ['advance:805', 'hint', 'tap:System map', 'wait:500', 'tap:Inner system ▾', 'tap:Home group', 'twist:-98', 'press:F', 'press:F']),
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
