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
  'p-brief': ('moment', 'phone', []),
  'p-card': ('moment', 'phone', ['hint', 'line:Unknown ships', 'hint']),
  'p-regions': ('moment', 'phone', ['hint', 'tap:Regions', 'hint']),
  'p-region': ('moment', 'phone', ['hint', 'tap:Regions', 'hint', 'tap:Vesper', 'hint']),
  'p-standing': ('moment', 'phone',
                 ['hint', 'tap:Regions', 'hint', 'tap:Vesper', 'hint', 'tap:More ›', 'tap:Standing orders']),
  'p-coming': ('moment', 'phone', ['hint', 'tap:Coming', 'hint']),
  'p-coming14': ('moment', 'phone', ['hint', 'tap:Coming', 'hint', 'tap:14 days']),
  'p-map': ('moment', 'phone', ['hint', 'tap:Map', 'hint']),
  'p-quiet': ('quiet', 'phone', []),
  't-brief': ('moment', 'tablet', []),
  't-map': ('moment', 'tablet', ['hint', 'tap:Map', 'hint']),
  't-map-key': ('moment', 'tablet', ['hint', 'key:4', 'hint']),
  't-system': ('transit', 'tablet', ['tap:Map', 'tap:System']),
  't-quiet': ('quiet', 'tablet', []),
  'd-brief': ('moment', 'desktop', []),
  'd-system': ('transit', 'desktop', ['tap:Map', 'tap:System']),
  'd-transit': ('transit', 'desktop', ['tap:Map', 'tap:System', 'advance:120']),
  'p-system': ('transit', 'phone', ['tap:Map', 'tap:System', 'tap:Transit']),
  'd-regions': ('moment', 'desktop', ['hint', 'tap:Regions', 'hint']),
  'd-region': ('moment', 'desktop', ['hint', 'tap:Regions', 'hint', 'tap:Vesper', 'hint']),
  'd-standing': ('moment', 'desktop', ['hint', 'tap:Regions', 'hint', 'tap:Vesper', 'tap:Standing orders']),
  'd-coming': ('moment', 'desktop', ['hint', "tap:What's coming", 'hint']),
  'd-quiet': ('quiet', 'desktop', []),
  'd-drill': ('drill', 'desktop', []),
  # The base view and its rail (SA.5, SA.6; ADR-030), over the base fixture.
  'p-base-start': ('base-start', 'phone', []),
  'p-base-sheet': ('base-start', 'phone', ['at:390,775', 'tap:Shipyard']),
  'p-base-week1': ('base-week1', 'phone', []),
  't-base-start': ('base-start', 'tablet', []),
  't-base-sheet': ('base-start', 'tablet', ['tap:+ Build', 'tap:Shipyard']),
  't-base-upgrade': ('base-start', 'tablet', ['tap:Mine 1']),
  't-base-queued': ('base-start', 'tablet', ['tap:+ Build', 'tap:Shipyard', 'tap:Add to build queue', 'advance:3']),
  't-base-week1': ('base-week1', 'tablet', []),
  't-base-cancel': ('base-week1', 'tablet', ['tap:Mine 3']),
  't-base-walls': ('base-start', 'tablet', ['tap:Walls']),
  't-base-research': ('base-week1', 'tablet', ['tap:Shipyard 2']),
  't-base-run': ('base-run', 'tablet', []),
  'p-base-run': ('base-run', 'phone', []),
  't-base-scout': ('base-run-scout', 'tablet', []),
  'p-base-scout': ('base-run-scout', 'phone', []),
  't-base-scout-answer': ('base-run-scout', 'tablet', ['line:Unknown ships', 'tap:Raise the alert']),
  't-base-scout-sent': ('base-run-scout', 'tablet', ['line:Unknown ships', 'tap:Raise the alert', 'line:Send:', 'advance:20']),
  't-base-assault': ('base-run-assault', 'tablet', []),
  't-base-shipyard': ('base-run-shipyard', 'tablet', ['tap:Shipyard 1']),
  'p-base-shipyard': ('base-run-shipyard', 'phone', ['at:390,700']),
  't-base-shipyard-upgrade': ('base-run-shipyard', 'tablet', ['tap:Shipyard 1', 'tap:Upgrade']),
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
  't-base-run-walls': ('base-run', 'tablet', ['tap:Walls', 'tap:Add to build queue', 'advance:2']),
  'p-base-cancel': ('base-week1', 'phone', ['tap:Habitat 1']),
  'd-base-start': ('base-start', 'desktop', []),
  'd-base-week1': ('base-week1', 'desktop', []),
  # The system screen (SA.8, ADR-037, ADR-040): the inner system with the home group live and the far
  # places faded (D176), a body's card (D177), the glide onto a base, the send sheet from the card and
  # the trader's ship (D140), over a real HostedRun of the first week.
  'd-system-outpost': ('system-run', 'desktop', []),
  'd-system-building': ('system-run', 'desktop', ['tap:Queue construction', 'tap:Add to build queue', 'advance:3']),
  'p-system-building': ('system-run', 'phone', ['tap:Queue construction', 'tap:Add to build queue', 'advance:3']),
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
