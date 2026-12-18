"""The review's game-preview captures: Tools/ScreenPreview's driver and renderer, run over the review's shot list.

usage: python3 PreviewShots.py OUT_DIR [--only NAME ...] [--group GROUP ...] [--workers N] [--list]

Every picture is a SOFTWARE PREVIEW of the game's draw list (Tools/ScreenPreview/README.md), not a GPU capture: the
lamps' point lights and their shadows are left out, the text is Inter, one sample a pixel. Scenarios named review-*
come from ReviewDriver, a review-only copy of Tools/ScreenPreview/Driver.cpp with stations the committed driver has no
scenario for; the drawing code is the game's own in both.

It writes OUT_DIR/<group>/<name>.png, its draw list <name>.json, and appends a line to OUT_DIR/Shots.log.
"""

import argparse
import concurrent.futures
import subprocess
import sys
import time
from pathlib import Path

ROOT = Path(__file__).resolve().parents[5]
PREVIEW = ROOT / 'Tools' / 'ScreenPreview'
CACHE = Path.home() / '.cache' / 'VectorZero' / 'ScreenPreview'
DRIVER = CACHE / 'Driver'
REVIEW_DRIVER = CACHE / 'ReviewDriver'

SIZES = {'p': 'phone', 't': 'tablet', 'd': 'desktop'}


def Arrival(_seconds):
  """The arrival's film at _seconds: the screen's clock moved in one step."""
  return [f'wait:{int(round(_seconds * 1000))}']


# The arrival's shots (ADR-073, C-39): film seconds worth a frame, by what they show.
ARRIVAL_TIMES = {
  '02-hollin-012': 12.0, '02-hollin-020': 20.0,
  '03-wreck-031': 31.0, '03-wreck-033': 33.0, '03-wreck-035': 35.0,
  '04-station-042': 42.0, '04-station-052': 52.0, '04-station-062': 62.0,
  '05-bell-066': 66.0, '05-bell-069': 69.0, '05-bell-072': 72.0, '05-bell-075': 75.0,
  '06-behind-078': 78.0, '06-behind-090': 90.0, '06-behind-095': 95.0,
  '07-side-096': 96.0, '07-side-099': 99.0, '07-side-101': 101.0, '07-side-103': 103.0, '07-side-105': 105.0,
  '07-side-107': 107.0,
  '08-upbell-109': 109.0, '08-upbell-112': 112.0, '08-upbell-114': 114.0,
  '09-control-124': 124.0,
}
ARRIVAL_PHONE = ('02-hollin-020', '03-wreck-033', '04-station-052', '05-bell-072', '06-behind-090', '07-side-103',
                 '07-side-107', '08-upbell-112', '09-control-124')
ARRIVAL_DESKTOP = ('02-hollin-020', '05-bell-072', '07-side-107', '08-upbell-112')
ARRIVAL_TABLET_SKIP = ('04-station-052', '08-upbell-112')  # the phone and the desktop hold these moments
CLIMB = {'10-up-1500': 1500, '10-up-2600': 2600, '10-up-7000': 7000}
UP = ['wait:124000', 'tap:Bring the station up']


def Shots():
  """The review's shots in the order they are made: the frames every reviewer needs first."""
  shots = {}  # name: (group, scenario, size, actions)

  def Add(_group, _name, _scenario, _actions=()):
    shots[_name] = (_group, _scenario, SIZES[_name[0]], list(_actions))

  core = (('start', 'base-start', []), ('week1', 'base-week1', []), ('founding-dark', 'base-founding', []),
          ('building', 'base-building', []), ('dock-rest', 'base-dock', []), ('dock-close', 'base-dock', ['wait:1300']),
          ('full', 'review-full', []), ('full-dock-close', 'review-full-dock', ['wait:1300']),
          ('full-shield', 'review-full-shield', []), ('siege', 'base-siege', []))
  # 1. Gameplay: the station's states at rest on the phone and the tablet.
  for size in 'pt':
    for name, scenario, actions in core:
      Add('Gameplay', f'{size}-{name}', scenario, actions)
  # 2. The desktop's layout, on the states that differ most.
  for name, scenario, actions in core:
    if name in ('start', 'dock-close', 'full', 'full-dock-close', 'full-shield'):
      Add('Gameplay', f'd-{name}', scenario, actions)
  # 3. The arrival on the tablet, then the phone's key moments.
  for name, seconds in ARRIVAL_TIMES.items():
    if name not in ARRIVAL_TABLET_SKIP:
      Add('Arrival', f't-arrival-{name}', 'arrival', Arrival(seconds))
  for name, milliseconds in CLIMB.items():
    Add('Arrival', f't-arrival-{name}', 'arrival', [*UP, f'wait:{milliseconds}'])
  for name in ARRIVAL_PHONE:
    Add('Arrival', f'p-arrival-{name}', 'arrival', Arrival(ARRIVAL_TIMES[name]))
  Add('Arrival', 'p-arrival-10-up-7000', 'arrival', [*UP, 'wait:7000'])
  # 4. More of the station on the tablet: the lamps' states, a station half grown, the Shield, a turn, one hull alone.
  for name, scenario, actions in (
      ('t-mid', 'review-mid', []), ('t-lost', 'base-lost', []), ('t-recovering', 'base-recovering', []),
      ('t-command4', 'base-command4', []), ('t-full-dark', 'review-full-dark', []), ('t-shield-1', 'base-shield-1', []),
      ('t-shield-struck', 'base-shield-struck', ['wait:300']), ('t-turned-600', 'base-week1', ['pan:600,0']),
      ('t-full-turned-1800', 'review-full', ['pan:1800,0']), ('t-dock-freighter', 'base-dock-freighter', ['wait:1300']),
  ):
    Add('Gameplay', name, scenario, actions)
  # 5. Motion: consecutive frames on the phone, the cheapest real size. Each is a separate run to the same clock.
  for step in range(6):
    Add('Motion', f'p-motion-depart-{step:02d}', 'base-depart', ['wait:1300', 'wait:16', f'wait:{400 + 200 * step}'])
  for step in range(5):
    Add('Motion', f'p-motion-dockglide-{step:02d}', 'base-dock', [f'wait:{300 * step}'] if step else [])
  for step in range(6):
    Add('Motion', f'p-motion-turnover-{step:02d}', 'arrival', Arrival(97.2 + 0.25 * step))
  for step in range(6):
    Add('Motion', f'p-motion-lock-{step:02d}', 'arrival', Arrival(106.0 + 0.25 * step))
  for step in range(4):
    Add('Motion', f'p-motion-bell-{step:02d}', 'arrival', Arrival(70.0 + 0.1 * step))
  for step in range(4):
    Add('Motion', f'p-motion-turn-{step:02d}', 'base-week1', [f'pan:{8 * step},0'] if step else [])
  for step in range(4):
    Add('Motion', f'p-motion-fullturn-{step:02d}', 'review-full', [f'pan:{8 * step},0'] if step else [])
  for step in range(3):
    Add('Motion', f'p-motion-shield-{step:02d}', 'base-shield-5', [f'wait:{1500 * step}'] if step else [])
  for step in range(3):
    Add('Motion', f'p-motion-struck-{step:02d}', 'base-shield-struck', [f'wait:{200 * step}'] if step else [])
  # 6. The desktop's arrival.
  for name in ARRIVAL_DESKTOP:
    Add('Arrival', f'd-arrival-{name}', 'arrival', Arrival(ARRIVAL_TIMES[name]))
  return shots


def Run(_out, _name, _shot):
  group, scenario, size, actions = _shot
  folder = _out / group
  folder.mkdir(parents=True, exist_ok=True)
  picture = folder / f'{_name}.png'
  driver = REVIEW_DRIVER if scenario.startswith('review-') else DRIVER
  if picture.exists():
    logged = (_out / 'Shots.log').read_text() if (_out / 'Shots.log').exists() else ''
    if f'{_name}\t' not in logged:
      with open(_out / 'Shots.log', 'a') as log:
        log.write(f'{_name}\tgroup={group}\tdriver={driver.name}\tscenario={scenario}\tsize={size}\t'
                  f'actions={" ".join(actions) or "-"}\tdriver_exit=0\trender_exit=0\tseconds=made in an earlier run\n')
    return f'{_name}: kept'
  dump = folder / f'{_name}.json'
  if dump.exists() and time.time() - dump.stat().st_mtime < 1200:
    return f'{_name}: being made by another run'
  started = time.perf_counter()
  drove = subprocess.run([str(driver), scenario, size, *actions, f'dump:{dump}'], capture_output=True, text=True)
  rendered = subprocess.run([sys.executable, str(PREVIEW / 'Render.py'), str(dump), str(picture)], capture_output=True, text=True)
  took = time.perf_counter() - started
  line = (f'{_name}\tgroup={group}\tdriver={driver.name}\tscenario={scenario}\tsize={size}\tactions={" ".join(actions) or "-"}\t'
          f'driver_exit={drove.returncode}\trender_exit={rendered.returncode}\tseconds={took:.0f}')
  with open(_out / 'Shots.log', 'a') as log:
    log.write(line + '\n')
  if drove.returncode != 0 or rendered.returncode != 0:
    with open(_out / 'Errors.log', 'a') as log:
      log.write(f'{_name}\n{drove.stderr[-600:]}\n{rendered.stderr[-1200:]}\n')
  return line


def Main():
  parser = argparse.ArgumentParser()
  parser.add_argument('out')
  parser.add_argument('--only', nargs='*')
  parser.add_argument('--group', nargs='*')
  parser.add_argument('--workers', type=int, default=3)
  parser.add_argument('--list', action='store_true')
  arguments = parser.parse_args()
  shots = Shots()
  chosen = {name: shot for name, shot in shots.items()
            if (not arguments.only or name in arguments.only) and (not arguments.group or shot[0] in arguments.group)}
  if arguments.list:
    for name, shot in chosen.items():
      print(name, shot)
    print(len(chosen), 'shots')
    return 0
  out = Path(arguments.out)
  out.mkdir(parents=True, exist_ok=True)
  with concurrent.futures.ThreadPoolExecutor(max_workers=arguments.workers) as pool:
    for line in pool.map(lambda item: Run(out, item[0], item[1]), chosen.items()):
      print(line, flush=True)
  return 0


if __name__ == '__main__':
  sys.exit(Main())
