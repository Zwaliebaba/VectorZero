"""Mark the blind recognition answers against the key.

usage: python3 ScoreBlind.py KEY.md ANSWERS.json OUT.md

Review tooling. Reads the key BlindTest.py wrote and the readers' transcribed answers, and writes one table a sheet:
per hull, how many readers named it, how many gave its nose direction, and their confidence.
"""

import json
import re
import sys
from collections import defaultdict
from pathlib import Path

SHIPS = ('SeatShip', 'SurveyShip', 'Raider', 'GuardShip', 'Trader', 'Freighter', 'Settler')


def Key(_path):
  key = {}
  sheet = None
  for line in Path(_path).read_text().splitlines():
    if line.startswith('## '):
      sheet = line[3:].strip()
      key[sheet] = {}
    found = re.match(r'\| (\S+) \| (\w+) \| (yes|no) \|', line)
    if found and sheet:
      key[sheet][found.group(1)] = (found.group(2), 'left' if found.group(3) == 'yes' else 'right')
  return key


def Main():
  key = Key(sys.argv[1])
  answers = json.loads(Path(sys.argv[2]).read_text())['readers']
  readers = list(answers)
  lines = ['# Blind recognition test: results', '',
           f'{len(readers)} readers. Each sheet shows every hull once, in random order, some mirrored. "Named" is the number of readers who named the hull; '
           '"Nose" the number who gave its direction; "Confidence" each reader\'s own word. A hull named with low confidence was, by the readers\' own account, '
           'picked by elimination: a sheet that shows every hull once allows that, and the game does not.', '']
  totals = defaultdict(lambda: [0, 0, 0])
  low = defaultdict(int)
  for sheet in key:
    lines += [f'## {sheet}', '', '| Hull | Label | Named | Nose | Confidence | Mistaken for |', '|---|---|---:|---:|---|---|']
    by_ship = {ship: label for label, (ship, _) in key[sheet].items()}
    for ship in SHIPS:
      label = by_ship[ship]
      nose = key[sheet][label][1]
      named = sum(1 for reader in readers if answers[reader][sheet][label][0] == ship)
      nosed = sum(1 for reader in readers if answers[reader][sheet][label][1] == nose)
      confidence = ' / '.join(answers[reader][sheet][label][2] for reader in readers)
      wrong = sorted({answers[reader][sheet][label][0] for reader in readers} - {ship})
      lines.append(f'| {ship} | {label} | {named}/{len(readers)} | {nosed}/{len(readers)} | {confidence} | {", ".join(wrong) or "-"} |')
      totals[ship][0] += named
      totals[ship][1] += nosed
      totals[ship][2] += len(readers)
      low[ship] += sum(1 for reader in readers if answers[reader][sheet][label][2] == 'low')
    lines.append('')
  lines += ['## All six sheets together', '', '| Hull | Named | Nose direction | Low-confidence answers |', '|---|---:|---:|---:|']
  for ship in SHIPS:
    named, nosed, asked = totals[ship]
    lines.append(f'| {ship} | {named}/{asked} | {nosed}/{asked} | {low[ship]} |')
  lines.append('')
  Path(sys.argv[3]).write_text('\n'.join(lines))
  print('\n'.join(lines[-10:]))


if __name__ == '__main__':
  Main()
