#!/usr/bin/env python3
"""Tests that CheckDesign.py reports each fault its three rules name (Plan.md N-05).

  python Build/TestCheckDesign.py

This copies the tree, plants one fault at a time and runs the checker with --strict on each copy. It fails unless
every planted copy is refused for the reason planted, where the untouched copy does not give that reason, and unless
the checker run without --strict reports and exits 0. A fault planted inside a fenced code block must not be
reported, since the checker reads no code block.
"""

import pathlib
import shutil
import subprocess
import sys
import tempfile

ROOT = pathlib.Path(__file__).resolve().parent.parent
IGNORED = shutil.ignore_patterns('.git', '.vs', 'x64', 'ARM64', 'packages', 'TestResults', '__pycache__', 'CompiledShader')


def Edit(path, old, new):
  text = path.read_bytes().decode('utf-8')
  if old not in text:
    raise RuntimeError(f'{path.name} no longer holds the text this test plants next to: {old!r}')
  path.write_bytes(text.replace(old, new, 1).encode('utf-8'))


def LogFiles(tree):
  """The files of the decision log, in the order of their names."""
  return sorted((tree / 'Design' / 'Log').glob('D*.md'))


def LastRow(tree):
  """The decision log's last row, its number and its date."""
  lines = LogFiles(tree)[-1].read_bytes().decode('utf-8').split('\n')
  row = [line for line in lines if line.startswith('| D') and ' | 20' in line][-1]
  cells = row.split(' | ')
  return row, int(cells[0][3:]), cells[1]


def PlantRow(tree, row):
  last, _, _ = LastRow(tree)
  Edit(LogFiles(tree)[-1], last + '\n', last + '\n' + row + '\n')


def PlantTwice(tree):
  _, _, date = LastRow(tree)
  PlantRow(tree, f'| D1 | {date} | Planted: a number logged twice. |')


def PlantGap(tree):
  _, number, date = LastRow(tree)
  PlantRow(tree, f'| D{number + 2} | {date} | Planted: a number skipped. |')


def PlantEarlierDate(tree):
  _, number, _ = LastRow(tree)
  PlantRow(tree, f'| D{number + 1} | 2026-12-01 | Planted: a date that goes backwards. |')


def PlantRowWithoutHome(tree):
  _, number, date = LastRow(tree)
  PlantRow(tree, f'| D{number + 1} | {date} | Planted: a row that names no page. |')


def PlantRowInWrongFile(tree):
  """A row of the next number, put at the end of the middle file, whose range stops at D200."""
  _, number, date = LastRow(tree)
  middle = LogFiles(tree)[1]
  lines = middle.read_bytes().decode('utf-8').split('\n')
  last = [line for line in lines if line.startswith('| D')][-1]
  Edit(middle, last + '\n', last + '\n' + f'| D{number + 1} | {date} | Planted: a row in the wrong file. |\n')


def PlantRetiredWithoutReason(tree):
  """A retired row loses its fourth cell, the reason."""
  retired = tree / 'Design' / 'Log' / 'Retired.md'
  row = [line for line in retired.read_bytes().decode('utf-8').split('\n') if line.startswith('| D')][0]
  Edit(retired, row + '\n', ' | '.join(row.split(' | ')[:3]) + ' |\n')


def PlantRetiredRowDropped(tree):
  """A retired row is deleted, so its number is in no file."""
  retired = tree / 'Design' / 'Log' / 'Retired.md'
  row = [line for line in retired.read_bytes().decode('utf-8').split('\n') if line.startswith('| D')][0]
  Edit(retired, row + '\n', '')


def PlantUnloggedDecision(tree):
  Edit(tree / 'Design' / 'Plan.md', '## 9. ', 'A planted line cites D9999.\n\n## 9. ')


def PlantMissingAdr(tree):
  Edit(tree / 'Design' / 'Plan.md', '## 9. ', 'A planted line cites ADR-999.\n\n## 9. ')


def PlantDeadLink(tree):
  Edit(tree / 'Design' / 'Plan.md', '## 9. ', 'A planted link to [nowhere](Playtests/Nowhere-Planted.md).\n\n## 9. ')


def PlantDeadPath(tree):
  Edit(tree / 'Design' / 'Plan.md', '## 9. ', 'A planted path, `GameApp/NoSuchFilePlanted.cpp:12`.\n\n## 9. ')


def PlantDeadSection(tree):
  Edit(tree / 'Design' / 'Plan.md', '## 9. ', 'A planted section, `MvpPlan.md` section 99.\n\n## 9. ')


def PlantRangeInHeading(tree):
  Edit(tree / 'Design' / 'Plan.md', '## 9. What is not in the plan', '## 9. What is not in the plan (D1 to D3)')


def PlantRangeInHead(tree):
  Edit(tree / 'Design' / 'Plan.md', '**What it combines.**', '**What it combines** (D4 to D6).')


def PlantAllowance(tree, path, item):
  """An entry in EXPECTED_FILES, which the checker's own list holds empty."""
  Edit(tree / 'Build' / 'CheckDesign.py', 'EXPECTED_FILES = {\n}', f"EXPECTED_FILES = {{\n  '{path}': '{item}',\n}}")


def PlantItemDone(tree):
  PlantAllowance(tree, 'Design/Planted-Later.md', 'A-12')
  path = tree / 'Design' / 'Plan.md'
  lines = path.read_bytes().decode('utf-8').split('\n')
  index = next(i for i, line in enumerate(lines) if line.startswith('| A-12 |'))
  head, _, _ = lines[index].rstrip().rstrip('|').rpartition('|')
  lines[index] = head + '| done, planted |'
  path.write_bytes('\n'.join(lines).encode('utf-8'))


def PlantExpectedFileWritten(tree):
  PlantAllowance(tree, 'Design/Plan.md', 'A-12')


def PlantAllowanceForNoPlanItem(tree):
  PlantAllowance(tree, 'Design/Planted-Nowhere.md', 'S7.3')


def PlantInCodeBlock(tree):
  Edit(tree / 'Design' / 'Plan.md', '## 9. ', '```\nD9998 and `GameApp/PlantedInCode.cpp`\n```\n\n## 9. ')


# Each plant, and what the checker must say about it.
CASES = [
  ('a number logged twice', PlantTwice, 'D1 is logged twice'),
  ('a number skipped', PlantGap, 'the numbers are not unbroken'),
  ('a date that goes backwards', PlantEarlierDate, 'is dated 2026-12-01, before'),
  ('a row that names no Home', PlantRowWithoutHome, 'names no Home'),
  ('a row in a file whose range does not cover it', PlantRowInWrongFile, 'is in D101-D200.md, whose range does not cover it'),
  ('a retired row with no reason', PlantRetiredWithoutReason, 'is retired without a reason'),
  ('a retired row deleted', PlantRetiredRowDropped, 'is in no file of the log'),
  ('a D number that is not a row of the log', PlantUnloggedDecision, 'D9999 is not a row of the log'),
  ('an ADR with no file', PlantMissingAdr, 'ADR-999 has no file'),
  ('a link that leads nowhere', PlantDeadLink, '"Playtests/Nowhere-Planted.md" does not resolve'),
  ('a path in backticks that leads nowhere', PlantDeadPath, '"GameApp/NoSuchFilePlanted.cpp" does not resolve'),
  ('a section its file does not have', PlantDeadSection, 'MvpPlan.md has no section 99'),
  ('a heading that gives a range of decisions', PlantRangeInHeading, 'a head gives a range of decisions: "D1 to D3"'),
  ('a document\'s head that gives a range of decisions', PlantRangeInHead, 'a head gives a range of decisions: "D4 to D6"'),
  ('an item marked done whose file is still missing', PlantItemDone, 'A-12 is done in Plan.md, and Design/Planted-Later.md'),
  ('an allowed file that now exists', PlantExpectedFileWritten, 'Design/Plan.md exists, so its entry'),
  ('an allowed file whose item is not in Plan.md', PlantAllowanceForNoPlanItem, 'allowed for S7.3, which is no item of Plan.md'),
]


def RunChecker(tree, *arguments):
  result = subprocess.run([sys.executable, str(tree / 'Build' / 'CheckDesign.py'), *arguments], capture_output=True, text=True)
  return result.returncode, result.stdout + result.stderr


def Main():
  failures = []
  with tempfile.TemporaryDirectory() as scratch:
    untouched = pathlib.Path(scratch) / 'untouched'
    shutil.copytree(ROOT, untouched, ignore=IGNORED)
    code, baseline = RunChecker(untouched)
    if code != 0:
      failures.append(f'without --strict the checker did not exit 0:\n{baseline}')
    else:
      print('TestCheckDesign: without --strict it reports and exits 0')

    for index, (name, plant, expected) in enumerate(CASES):
      tree = pathlib.Path(scratch) / f'tree{index}'
      shutil.copytree(untouched, tree)
      plant(tree)
      code, output = RunChecker(tree, '--strict')
      if expected in baseline:
        failures.append(f'the untouched tree already says "{expected}", so {name} proves nothing')
      elif code == 0 or expected not in output:
        failures.append(f'{name} was not refused for the reason planted ("{expected}"):\n{output}')
      else:
        print(f'TestCheckDesign: {name}: refused')

    tree = pathlib.Path(scratch) / 'code-block'
    shutil.copytree(untouched, tree)
    PlantInCodeBlock(tree)
    code, output = RunChecker(tree, '--strict')
    if 'D9998' in output or 'PlantedInCode' in output:
      failures.append(f'a fault inside a fenced code block was reported:\n{output}')
    else:
      print('TestCheckDesign: a fault inside a fenced code block: not read')

  if failures:
    print(f'TestCheckDesign: {len(failures)} failure(s):', file=sys.stderr)
    for failure in failures:
      print(f'  {failure}', file=sys.stderr)
    return 1
  print(f'TestCheckDesign: the checker reports all {len(CASES)} plants.')
  return 0


if __name__ == '__main__':
  sys.exit(Main())
