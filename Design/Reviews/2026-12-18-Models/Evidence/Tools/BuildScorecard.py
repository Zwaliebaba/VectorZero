"""The asset scorecard: every model, every seat's filed score, the lead's reconciled score, the verdict.

usage: python3 BuildScorecard.py REVIEW_DIR

Reads Evidence/Metrics/SpecialistScores.json (the six seats' scores as filed), SpecialistEvidence.json (their evidence
sentences, verbatim), LeadScores.json (the lead's calls after the challenge round) and the use table of
Evidence/Inventory.md. Writes AssetScorecard.md and AssetScorecard.csv in REVIEW_DIR.

The lead's score for a category is the lowest score a seat filed, unless LeadScores.json sets another with its reason.
The total is the weighted sum over the categories that apply, scaled to 100.
"""

import csv
import json
import re
import sys
from pathlib import Path

WEIGHTS = {'C1': 20, 'C2': 15, 'C3': 15, 'C4': 15, 'C5': 15, 'C6': 10, 'C7': 10}
TITLES = {
  'C1': 'Silhouette, orientation, readability',
  'C2': 'Art direction, identity, family',
  'C3': 'Construction, scale, mechanical credibility',
  'C4': 'Geometry, shading, edge finish',
  'C5': 'Material and response to light',
  'C6': 'Assembly, close-ups, motion in use',
  'C7': 'Technical integrity and performance',
}
SEATS = {'1': 'Art director', '2': 'Spacecraft artist', '3': 'Station artist', '4': 'Technical artist',
         '5': 'Material and lighting', '6': 'Cinematic, gameplay, performance'}
# Whose sentence is quoted first when several seats filed the lead's score.
PREFER = {'C1': '236145', 'C2': '123564', 'C3': '231456', 'C4': '423156', 'C5': '512346', 'C6': '623145',
          'C7': '462135'}
HULLS = ('SeatShip', 'SurveyShip', 'GuardShip', 'Freighter', 'Settler', 'Trader', 'Raider')
EFFECTS = ('ShieldField', 'Exhaust')


def Number(_value):
  match = re.match(r'^(\d)', _value)
  return int(match.group(1)) if match else None


def Reviewers(_model):
  if _model in HULLS:
    return '2', ['4', '6']
  if _model == 'ShieldField':
    return '5', ['6', '4']
  if _model == 'Exhaust':
    return '5', ['4', '6']
  return '3', ['4']


def ReadInventory(_review):
  use, largest = {}, {}
  for line in (_review / 'Evidence/Inventory.md').read_text().splitlines():
    cells = [cell.strip() for cell in line.split('|')]
    if len(cells) >= 9 and cells[1].isdigit():
      use[cells[2]] = {'status': cells[3], 'when': cells[4], 'role': cells[6]}
    elif len(cells) >= 8 and cells[1] in use and ' in `' in line:
      play = re.search(r'in `([^`]+)`', cells[6])
      film = re.search(r'in `([^`]+)`', cells[7])
      largest[cells[1]] = (cells[6], play.group(1) if play else None, cells[7], film.group(1) if film else None)
  return use, largest


def FramePath(_name):
  if _name is None:
    return None
  group = 'Arrival' if '-arrival-' in _name else ('Motion' if '-motion-' in _name else 'Gameplay')
  return f'Evidence/Preview/{group}/{_name}.png'


def Main():
  review = Path(sys.argv[1])
  metrics = review / 'Evidence/Metrics'
  filed = json.loads((metrics / 'SpecialistScores.json').read_text())['scores']
  evidence = json.loads((metrics / 'SpecialistEvidence.json').read_text())['evidence']
  lead = json.loads((metrics / 'LeadScores.json').read_text())
  use, largest = ReadInventory(review)

  rows = []
  for model in filed:
    calls = lead['models'].get(model, {})
    row = {'model': model, **use[model], 'cells': {}}
    row['primary'], row['secondary'] = Reviewers(model)
    earned = weight = 0
    for category in WEIGHTS:
      seats = {seat: filed[model][seat][category] for seat in filed[model] if filed[model][seat][category] != '-'}
      numbers = {seat: Number(value) for seat, value in seats.items() if Number(value) is not None}
      call = calls.get(category)
      if call is not None:
        score, reason = call['score'], call['why']
      else:
        score, reason = (min(numbers.values()) if numbers else None), None
      quote = None
      if score is not None:
        for seat in PREFER[category]:
          if numbers.get(seat) == score:
            quote = next(entry for entry in evidence[model][category] if entry['seat'] == seat)
            break
      if score is None and reason is None:
        entries = evidence[model].get(category, [])
        if entries:
          quote = entries[0]
        else:
          reason = 'No seat scored this category.'
      row['cells'][category] = {'score': score, 'seats': seats, 'reason': reason, 'quote': quote}
      if score is not None:
        earned += WEIGHTS[category] * score / 5
        weight += WEIGHTS[category]
    row['weight'] = weight
    row['total'] = round(100 * earned / weight, 1) if weight else None
    row['verdict'] = calls['verdict']
    row['confidence'] = calls['confidence']
    row['defects'] = calls.get('defects', '')
    row['largest'] = largest.get(model)
    rows.append(row)

  WriteMarkdown(review, rows, lead)
  WriteCsv(review, rows)
  print('wrote', len(rows), 'models')


def Cell(_score):
  return 'n/a' if _score is None else str(_score)


def WriteMarkdown(_review, _rows, _lead):
  out = ['# Asset scorecard', '', _lead['preamble'], '']
  out += ['## 1. The whole inventory', '',
          'P is the primary reviewer\'s seat and S the secondary seats; the seats are numbered as in section 2. '
          'A score is 0 to 5; n/a means the category does not apply and its weight is left out of the total.', '',
          '| Model | Status | P | S | C1 | C2 | C3 | C4 | C5 | C6 | C7 | Of 100 | Verdict | Confidence |',
          '|---|---|:-:|:-:|:-:|:-:|:-:|:-:|:-:|:-:|:-:|--:|---|---|']
  for row in sorted(_rows, key=lambda r: -r['total']):
    cells = ' | '.join(Cell(row['cells'][category]['score']) for category in WEIGHTS)
    out.append(f"| [{row['model']}](#{row['model'].lower()}) | {row['status'].lower()} | {row['primary']} | "
               f"{', '.join(row['secondary'])} | {cells} | {row['total']:.0f} | {row['verdict']} | {row['confidence']} |")
  out += ['', _lead['afterTable'], '']

  out += ['## 2. Coverage', '',
          'Which seat scored which categories of which model, as filed before any exchange. '
          '**Bold** is the primary reviewer. Every model has a primary reviewer, at least one secondary reviewer, '
          'and at least four seats in all.', '',
          '| Model | ' + ' | '.join(f'{seat} {name}' for seat, name in SEATS.items()) + ' | Seats |',
          '|---|' + '---|' * len(SEATS) + '--:|']
  for row in _rows:
    marks, count = [], 0
    for seat in SEATS:
      scored = [category for category in WEIGHTS if seat in row['cells'][category]['seats']]
      text = ' '.join(category[1] for category in scored)
      text = f'C{text}' if text else ''
      if text:
        count += 1
      marks.append(f'**{text}**' if seat == row['primary'] and text else text)
    out.append(f"| {row['model']} | " + ' | '.join(marks) + f' | {count} |')
  out += ['', _lead['afterCoverage'], '']

  out += ['## 3. Each model', '',
          'For each category: the lead\'s score, what each seat filed (seat=score), and one sentence of evidence. '
          'A quoted sentence is the named seat\'s own, unchanged, from its independent report. In a quoted sentence '
          '`A<n>/` means `Evidence/Agent<n>/`, `E/` means `Evidence/`, `TT` means `Evidence/Agent4/TechnicalTable.md`, '
          'and a bare file name is in the quoted seat\'s own evidence folder.', '']
  for row in _rows:
    model = row['model']
    out += [f'### {model}', '',
            f"{row['status'].capitalize()}. {row['role']}. On screen: {row['when']}.", '',
            f"**{row['total']:.0f} of 100, {row['verdict']}.** Confidence: {row['confidence']}. {row['defects']}", '']
    out += ['| | Lead | Filed | Evidence |', '|---|:-:|---|---|']
    for category in WEIGHTS:
      cell = row['cells'][category]
      filed = ', '.join(f'{seat}={value}' for seat, value in cell['seats'].items()) or 'none'
      words = []
      if cell['reason']:
        words.append(f"Lead: {cell['reason']}")
      if cell['quote']:
        words.append(f"Seat {cell['quote']['seat']}: {cell['quote']['evidence']}")
      out.append(f"| {category} | {Cell(cell['score'])} | {filed} | {' '.join(words).replace('|', '/')} |")
    links = [f'[turnaround](Evidence/Blender/Sheets/{model}-Turnaround.png) and '
             f'[diagnostics](Evidence/Blender/Sheets/{model}-Diagnostics.png) (Blender)']
    if row['largest']:
      playText, play, filmText, film = row['largest']
      if play:
        links.append(f'largest in play, {playText.split(" in ")[0]}: [{play}]({FramePath(play)}) (Software preview)')
      if film:
        links.append(f'largest in the arrival, {filmText.split(" in ")[0]}: [{film}]({FramePath(film)}) '
                     '(Software preview)')
    out += ['', 'Evidence: ' + '; '.join(links) + '.', '']
  (_review / 'AssetScorecard.md').write_text('\n'.join(out).rstrip() + '\n')


def WriteCsv(_review, _rows):
  with open(_review / 'AssetScorecard.csv', 'w', newline='') as file:
    writer = csv.writer(file, lineterminator='\n')
    head = ['model', 'status', 'role', 'primarySeat', 'secondarySeats']
    for category in WEIGHTS:
      head += [f'{category}Lead', f'{category}Filed', f'{category}Evidence']
    head += ['weightApplied', 'totalOf100', 'verdict', 'confidence', 'defects', 'turnaround', 'diagnostics',
             'largestInPlay', 'largestInArrival']
    writer.writerow(head)
    for row in _rows:
      line = [row['model'], row['status'], row['role'], row['primary'], ' '.join(row['secondary'])]
      for category in WEIGHTS:
        cell = row['cells'][category]
        words = []
        if cell['reason']:
          words.append(f"Lead: {cell['reason']}")
        if cell['quote']:
          words.append(f"Seat {cell['quote']['seat']}: {cell['quote']['evidence']}")
        line += [Cell(cell['score']), ' '.join(f'{seat}={value}' for seat, value in cell['seats'].items()),
                 ' '.join(words)]
      play = film = ''
      if row['largest']:
        play, film = FramePath(row['largest'][1]) or '', FramePath(row['largest'][3]) or ''
      line += [row['weight'], row['total'], row['verdict'], row['confidence'], row['defects'],
               f"Evidence/Blender/Sheets/{row['model']}-Turnaround.png",
               f"Evidence/Blender/Sheets/{row['model']}-Diagnostics.png", play, film]
      writer.writerow(line)


if __name__ == '__main__':
  Main()
