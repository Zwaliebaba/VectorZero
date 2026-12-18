#!/usr/bin/env python3
"""Checks the design documents against three rules of the review of 14 December 2026 (Plan.md N-05, N-06).

  python Build/CheckDesign.py             # report what does not hold; exit 0 whatever it finds
  python Build/CheckDesign.py --strict    # the same, and exit 1 if anything does not hold

It reads AGENTS.md, CLAUDE.md and every Markdown file under Design/ except Design/Reviews/, which is a record and
not kept current. Text inside fenced code blocks is not read. The rules are those numbered 1, 4 and 8 in
Design/Reviews/2026-12-14/DocumentationReview.md, section 6:

  1. The log. The rows of the decision log, kept one file per hundred in Design/Log/ (Design/DecisionLog.md), and
     the rows retired from it, kept in Design/Log/Retired.md, are together numbered D1 upward, each number once and
     none missing. Within a file the numbers go upward and the dates never go backwards. Each row that stands sits
     in the file whose range, as its name gives it, covers its number, and names its Home, the page where its rule
     is written, in a "See `Page.md`" or "See ADR-n" (Design/DecisionLog.md). Each retired row says why it was
     retired.
  4. References. Every D number cited is a row of the log. Every ADR number cited has its file under Design/ADR/,
     but ADR-027, which is reserved for the held tutorial and not yet written. Every path cited resolves, or names a
     file a plan item is still to write (EXPECTED_FILES, which must not go stale). Every
     section cited with its file's name is a heading of that file.
  8. Heads. No heading, and no line of a document's head (what comes before its first "## " heading), gives a
     range of D numbers, such as "D78 to D205". A file of Design/Log/ is the exception: its title names its range,
     the checker reads no D number out of it, and it has no head. A file name such as D101-D200.md is not a citation.

A path is a Markdown link's target that has no scheme and is not only an anchor, or a string in backticks that
holds a slash and whose first folder is a folder of the repository's root, of the citing file's folder or of
Design/. A string with a space, a wildcard, a placeholder or "::" is not a path, and a trailing ":<line>" is
dropped. A path resolves if it exists from the repository's root, from the citing file's folder or from Design/; or
if it has no extension and a file of that name with an extension stands there; or if it is the tail of a path in
the tree. Letter case counts. This is the measure of DocumentMeasures.md, section 4, tier 1.

CI runs it with --strict on the Linux job, so a finding fails the build (Design/README.md, section 6).
"""

import argparse
import os
import pathlib
import re
import sys

ROOT = pathlib.Path(__file__).resolve().parent.parent
DESIGN = ROOT / 'Design'
LOG_DIRECTORY = DESIGN / 'Log'
SKIPPED_DIRECTORIES = {'.git', '.vs', 'x64', 'ARM64', 'packages', 'CompiledShader', 'TestResults', '__pycache__'}

# ADR-027 is reserved for the tutorial's engineering choices, held under D87, and is cited before it is written.
RESERVED_ADRS = {27}

# Files a plan item is still to write, which may be cited before they exist: each path, from the root, and its item
# of Plan.md. An entry whose item is not in Plan.md, whose item is marked done while its file is still missing, or
# whose file now exists, is a fault, so the list cannot go stale.
EXPECTED_FILES = {
}
PLAN = DESIGN / 'Plan.md'

LOG_ROW = re.compile(r'^\| D(\d+) \| (\d{4}-\d\d-\d\d) \|')
# A file of the log, named for the range of numbers it holds: D101-D200.md.
LOG_FILE = re.compile(r'^D(\d+)-D(\d+)\.md$')
# The file of retired rows, and a retired row: the three cells of a row and a fourth that gives the reason.
RETIRED_LOG = 'Retired.md'
RETIRED_ROW = re.compile(r'^\| D\d+ \| \d{4}-\d\d-\d\d \| .+ \| \S.* \|\s*$')
# A standing row's Home: the page or ADR where its rule is written.
HOME = re.compile(r'\bSee (?:`[^`]+`|ADR-\d{3}\b)')
# A file name of the log cited in a line is a path and not a citation of its two numbers.
LOG_FILE_NAME = re.compile(r'\bD\d+-D\d+\.md\b')
# A colour such as #D36767 is not a decision.
D_CITE = re.compile(r'(?<![#\w])D(\d+)(?:\s+to\s+D(\d+))?\b')
D_RANGE = re.compile(r'\bD\d+\s*(?:to|-|–|—)\s*D\d+\b')
ADR_CITE = re.compile(r'\bADR-(\d{3})\b(?:\s+to\s+ADR-(\d{3})\b)?')
LINK = re.compile(r'\]\(([^)\s]+)\)')
CODE = re.compile(r'`([^`\n]+)`')
LINE_SUFFIX = re.compile(r'(?::\d+(?:[-–]\d+)?)+$')
NOT_A_PATH = re.compile(r'[\s*?<>{}|=+&]|::|\.\.\.')
SCHEME = re.compile(r'^[a-zA-Z][a-zA-Z0-9+.-]*:')


class Finding:
  def __init__(self, rule, path, line, message):
    self.rule, self.path, self.line, self.message = rule, path, line, message

  def __str__(self):
    return f'{self.path.relative_to(ROOT).as_posix()}:{self.line}: {self.message}'


def Documents():
  documents = [ROOT / 'AGENTS.md', ROOT / 'CLAUDE.md']
  for path in sorted(DESIGN.rglob('*.md')):
    relative = path.relative_to(DESIGN)
    if relative.parts[0] == 'Reviews':
      continue
    documents.append(path)
  return [path for path in documents if path.is_file()]


def ReadLines(path):
  """The document's lines, with each line inside a fenced code block given as empty, so that numbers still count."""
  lines = []
  fenced = False
  for line in path.read_text(encoding='utf-8').split('\n'):
    if line.lstrip().startswith('```'):
      fenced = not fenced
      lines.append('')
      continue
    lines.append('' if fenced else line)
  return lines


def TreeFiles():
  """Every file of the tree, as paths relative to the root with forward slashes."""
  files = []
  for directory, subdirectories, names in os.walk(ROOT):
    subdirectories[:] = [name for name in subdirectories if name not in SKIPPED_DIRECTORIES]
    for name in names:
      files.append(pathlib.Path(directory, name).relative_to(ROOT).as_posix())
  return files


class Tree:
  def __init__(self):
    # Every tail of every file's path and of every folder's: "Report.py", "G0Report/Report.py", "G0Report".
    self.tails = set()
    for file in TreeFiles():
      parts = file.split('/')
      for end in range(1, len(parts) + 1):
        for start in range(end):
          self.tails.add('/'.join(parts[start:end]))

  def Resolves(self, path, citing):
    target = path.rstrip('/')
    if not target:
      return True
    for base in (ROOT, citing.parent, DESIGN):
      candidate = pathlib.Path(os.path.normpath(base / target))
      if candidate.exists() and CaseMatches(candidate):
        return True
      if not candidate.suffix and candidate.parent.is_dir():
        if any(entry.stem == candidate.name and entry.suffix for entry in candidate.parent.iterdir()):
          return True
    return target in self.tails

  @staticmethod
  def Expected(path, citing):
    """Whether a path that does not resolve names a file EXPECTED_FILES allows."""
    for base in (ROOT, citing.parent, DESIGN):
      candidate = pathlib.Path(os.path.normpath(base / path.rstrip('/')))
      try:
        if candidate.relative_to(ROOT).as_posix() in EXPECTED_FILES:
          return True
      except ValueError:
        pass
    return False


def PlanStates():
  """Each item of Plan.md's tables, such as "N-06", with its State, the table's last cell."""
  states = {}
  if PLAN.is_file():
    for line in ReadLines(PLAN):
      cells = [cell.strip() for cell in line.strip().strip('|').split('|')]
      if len(cells) > 2 and re.fullmatch(r'[A-Z]-\d\d', cells[0]):
        states[cells[0]] = cells[-1]
  return states


def CheckExpectedFiles(findings):
  states = PlanStates()
  for path, item in EXPECTED_FILES.items():
    if (ROOT / path).exists():
      findings.append(Finding(4, pathlib.Path(__file__), 1, f'{path} exists, so its entry in EXPECTED_FILES ({item}) goes'))
    elif item not in states:
      findings.append(Finding(4, pathlib.Path(__file__), 1, f'{path} is allowed for {item}, which is no item of Plan.md'))
    elif states[item].startswith('done'):
      findings.append(Finding(4, PLAN, 1, f'{item} is done in Plan.md, and {path}, which it was to write, is missing'))


def CaseMatches(candidate):
  """Whether a path that exists has the letter case it was cited with, on a file system that ignores case."""
  try:
    relative = candidate.resolve().relative_to(ROOT)
  except ValueError:
    return True
  here = ROOT
  for part in relative.parts:
    if part not in os.listdir(here):
      return False
    here = here / part
  return True


def FirstFolders(citing):
  folders = set()
  for base in (ROOT, citing.parent, DESIGN):
    if base.is_dir():
      folders.update(entry.name for entry in base.iterdir() if entry.is_dir())
  return folders


def Paths(line, citing, folders):
  """The strings of one line taken for paths, each without its line number."""
  found = []
  for target in LINK.findall(line):
    if SCHEME.match(target) or target.startswith('#'):
      continue
    target = target.split('#', 1)[0]
    if target:
      found.append(target.replace('%20', ' '))
  for text in CODE.findall(line):
    if '/' not in text or SCHEME.match(text):
      continue
    text = LINE_SUFFIX.sub('', text)
    if NOT_A_PATH.search(text):
      continue
    first = text.lstrip('./').split('/', 1)[0]
    if text.startswith('../') or first in folders:
      found.append(text)
  return found


def ReadLog(findings):
  """The log's rows, as {number: (line, date)}, read from the files of Design/Log/ in the order of their names,
  the retired rows among them, checking rule 1 as it reads them."""
  rows = {}
  paths = sorted(LOG_DIRECTORY.glob('*.md')) if LOG_DIRECTORY.is_dir() else []
  for path in paths:
    retired = path.name == RETIRED_LOG
    named = None if retired else LOG_FILE.match(path.name)
    if not retired and not named:
      findings.append(Finding(1, path, 1, f'{path.name} is not named for a range of the log, such as D1-D100.md'))
    previous = None
    for index, line in enumerate(ReadLines(path), start=1):
      match = LOG_ROW.match(line)
      if not match:
        continue
      number, date = int(match.group(1)), match.group(2)
      if named and not int(named.group(1)) <= number <= int(named.group(2)):
        findings.append(Finding(1, path, index, f'D{number} is in {path.name}, whose range does not cover it'))
      if named and not HOME.search(line):
        findings.append(Finding(1, path, index, f'D{number} names no Home: add "See `Page.md`" or "See ADR-n"'))
      if retired and not RETIRED_ROW.match(line):
        findings.append(Finding(1, path, index, f'D{number} is retired without a reason'))
      if number in rows:
        findings.append(Finding(1, path, index, f'D{number} is logged twice; it was first logged at line {rows[number][0]}'))
        continue
      if previous is not None:
        if number < previous[0]:
          findings.append(Finding(1, path, index, f'D{number} follows D{previous[0]}: the numbers of a file go upward'))
        if date < previous[1]:
          findings.append(Finding(1, path, index, f'D{number} is dated {date}, before D{previous[0]}\'s {previous[1]}'))
      rows[number] = (index, date)
      previous = (number, date)
  if not rows:
    findings.append(Finding(1, LOG_DIRECTORY, 1, 'no row of the decision log was found'))
  for number in range(1, max(rows, default=0) + 1):
    if number not in rows:
      findings.append(Finding(1, LOG_DIRECTORY, 1, f'D{number} is in no file of the log: the numbers are not unbroken'))
  return rows


def Headings(path, cache):
  """The section numbers a document's headings give, such as "15", "2.19" or "3.1"."""
  if path not in cache:
    numbers = set()
    for line in ReadLines(path):
      match = re.match(r'^#{1,6}\s+(\d+(?:\.\d+)*)[.\s]', line)
      if match:
        numbers.add(match.group(1))
    cache[path] = numbers
  return cache[path]


SECTION_CITE = re.compile(
  r'(?:`(?P<quoted>[\w/-]+)\.md`|\]\((?P<linked>[\w/.-]+)\.md\)|\b(?P<named>[\w/-]+)\.md|\b(?P<bare>[A-Z][A-Za-z]+))'
  r',?\s+(?:section\s+)?(?P<number>\d+(?:\.\d+)*)(?![\d:])')


def SectionCitations(line, documents_by_name):
  """(document, number) for each section cited with its file's name: "`Game/System-Map.md` 2.19", "MvpPlan section 15"."""
  cited = []
  for match in SECTION_CITE.finditer(line):
    name = match.group('quoted') or match.group('linked') or match.group('named') or match.group('bare')
    document = documents_by_name.get(name.lstrip('./'))
    if document is not None:
      cited.append((document, match.group('number').rstrip('.')))
  return cited


def DocumentsByName(documents):
  """A document by every name it can be cited by: "Stage-A", "Stage-A.md"'s stem, "Game/Story", "AGENTS"."""
  names = {}
  for path in documents:
    names.setdefault(path.stem, path)
    if path.is_relative_to(DESIGN):
      names.setdefault(path.relative_to(DESIGN).with_suffix('').as_posix(), path)
  return names


def Check():
  findings = []
  rows = ReadLog(findings)
  CheckExpectedFiles(findings)
  documents = Documents()
  documents_by_name = DocumentsByName(documents)
  adrs = set()
  for path in (DESIGN / 'ADR').glob('ADR-*.md'):
    match = re.match(r'ADR-(\d{3})-', path.name)
    if match:
      adrs.add(int(match.group(1)))
  tree = Tree()
  headings = {}

  for path in documents:
    folders = FirstFolders(path)
    lines = ReadLines(path)
    # A file of the log has no head: its rows are its body, and its title is read as a title.
    in_head = path.parent != LOG_DIRECTORY
    for index, line in enumerate(lines, start=1):
      if line.startswith('## '):
        in_head = False

      # The title of a file of the log names its range, and a log file's name is a path.
      if path.parent == LOG_DIRECTORY and line.startswith('# '):
        continue
      line_without_files = LOG_FILE_NAME.sub('', line)

      for first, last in D_CITE.findall(line_without_files):
        numbers = range(int(first), int(last) + 1) if last else [int(first)]
        for number in numbers:
          if number not in rows:
            findings.append(Finding(4, path, index, f'D{number} is not a row of the log'))

      for first, last in ADR_CITE.findall(line):
        numbers = range(int(first), int(last) + 1) if last else [int(first)]
        for number in numbers:
          if number not in adrs and number not in RESERVED_ADRS:
            findings.append(Finding(4, path, index, f'ADR-{number:03d} has no file under Design/ADR/'))

      for cited in Paths(line, path, folders):
        if not tree.Resolves(cited, path) and not tree.Expected(cited, path):
          findings.append(Finding(4, path, index, f'the path "{cited}" does not resolve'))

      for document, number in SectionCitations(line, documents_by_name):
        if number not in Headings(document, headings):
          findings.append(Finding(4, path, index, f'{document.name} has no section {number}'))

      if line.startswith('#') or (in_head and line.strip()):
        for text in D_RANGE.findall(line_without_files):
          findings.append(Finding(8, path, index, f'a head gives a range of decisions: "{text}"'))

  return findings, len(rows), len(documents)


RULES = {1: 'the log\'s numbers and dates', 4: 'references that do not resolve', 8: 'ranges of decisions in a head'}


def Main():
  parser = argparse.ArgumentParser(description=__doc__, formatter_class=argparse.RawDescriptionHelpFormatter)
  parser.add_argument('--strict', action='store_true', help='exit 1 if anything does not hold')
  arguments = parser.parse_args()

  findings, row_count, document_count = Check()
  print(f'CheckDesign: {document_count} documents, {row_count} rows of the log.')
  for rule, name in RULES.items():
    of_rule = [finding for finding in findings if finding.rule == rule]
    print(f'CheckDesign: rule {rule}, {name}: {len(of_rule) if of_rule else "none"}.')
    for finding in of_rule:
      print(f'  {finding}')

  if not findings:
    print('CheckDesign: clean.')
    return 0
  if arguments.strict:
    print(f'CheckDesign: {len(findings)} finding(s).', file=sys.stderr)
    return 1
  print(f'CheckDesign: {len(findings)} finding(s), reported and not failed; --strict fails on them.')
  return 0


if __name__ == '__main__':
  sys.exit(Main())
