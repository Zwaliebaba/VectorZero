#!/usr/bin/env python3
"""Runs every test suite the build produced, split across parallel vstest processes, as CI does (AGENTS.md sections 3 and 6).

  python Build/RunTests.py                      # Debug|x64, one shard per logical processor
  python Build/RunTests.py --configuration Release --jobs 2
  python Build/RunTests.py --suite GameLogicTests --part 1/2 --skip SweepTests   # as one of CI's logic jobs does

Run it from the repository root after building the solution. A suite is every *Tests.vcxproj in the tree, and each
one must have produced its DLL: vstest reports "no tests found" as a pass, so a suite that did not build is not a
suite that passed. --suite names the suites to run and --not-suite the suites to leave out; a name that is no suite in
the tree is a failure, and a suite that neither names is run, so a new test project is never left out silently.

Across jobs (ADR-053). --part K/N runs the K-th of N parts of the listed tests. A test's part is a CRC-32 of its suite
and fully qualified name, so every job that lists the same tests splits them the same way without sharing anything,
whatever durations each read: the N parts are disjoint and together are the whole list. Within a part the shards are
packed as below.

--skip CLASS or CLASS.METHOD leaves out the tests it names, as CI does for the Ruler's Desk sweeps on a pull request
(ADR-053). It is the one way a listed test does not run, it is printed, and a --skip that names no listed test is a
failure, so a renamed class cannot turn it into a silent no-op.

Why shards of tests rather than suites. Nearly all of the test time is a handful of long scenario tests inside one
suite and one class, so vstest's /Parallel -- which runs whole DLLs side by side -- would leave one process doing
almost everything. Instead every suite's tests are listed, packed into one shard per processor, and each shard runs in
its own vstest process with a filter naming its tests exactly.

How they are packed. With --durations naming a file from an earlier run, longest first onto the least-loaded shard; a
test the file does not know counts as the median of those it does. Without one, round-robin, which at least spreads
tests that sit next to each other, which is where the long ones are. A file that knows fewer than nine in ten of the
listed tests is taken for none: it is another leg's or an old one, what it does know is as old, and the many tests it
does not know would all go to one shard at the median of the few it does. After the run the file is rewritten: what
this run measured replaces what it held, the durations of tests this run did not run are kept, and those of a test that
a listed suite no longer has are dropped. The file only decides which shard a test lands in -- it never decides whether
a test runs.

Nothing else is filtered out. The shards partition the part's tests, and after they run the results are checked
against them: every one must have exactly one result, every result must be a pass, and a suite that lists no tests is
a failure. A filter that silently matched nothing would fail that check rather than pass as an empty run.

Each shard writes its .trx and vstest's run folders under its own directory, TestResults/Shard<n>, so no two
processes share a path.

A hung test names itself. Each shard's vstest output is streamed as it comes, every line led by its shard number, and
vstest's console logger reports each test by name as it finishes. Each shard has a deadline, --shard-timeout-minutes
for all its batches together: past it, its vstest process tree is killed, and the run fails with an error naming the
test that was most likely running -- the first of the shard's tests, in the order vstest runs them, that never
reported -- and every test that never finished.
"""

import argparse
import collections
import concurrent.futures
import json
import os
import statistics
import pathlib
import re
import shutil
import signal
import subprocess
import sys
import tempfile
import threading
import time
import xml.etree.ElementTree as ElementTree
import zlib

ROOT = pathlib.Path(__file__).resolve().parent.parent
RESULTS = ROOT / 'TestResults'
TRX = '{http://microsoft.com/schemas/VisualStudio/TeamTest/2010}'
FILTER_SPECIALS = set('()&|=!~\\')
COMMAND_LINE_LIMIT = 30000  # CreateProcess takes 32767 characters; leave room for the rest of the line.
SHARD_TIMEOUT_MINUTES = 10  # CI passes its own, under the job's limit (ADR-020, ADR-053).
TRUSTED_KNOWN_SHARE = 0.9  # A durations file that knows a smaller share of the listed tests packs nothing (ADR-020).
# vstest's console logger, at normal verbosity, reports each test as it finishes: "  Passed Name [12 ms]".
REPORTED = re.compile(r'^\s*(Passed|Failed|Skipped|NotFound|NotExecuted)\s+(\S+)')
PRINTING = threading.Lock()


# Never walked when looking for test projects: tooling, packages and build output hold thousands of files and no project.
NOT_SOURCE = {'.git', '.github', '.vs', 'packages', 'x64', 'ARM64', 'TestResults'}


def Suites(platform, configuration, only=(), leaveOut=()):
  projects = []
  for folder, subfolders, files in os.walk(ROOT):
    subfolders[:] = [name for name in subfolders if name not in NOT_SOURCE]
    projects.extend(pathlib.Path(folder) / name for name in files if name.endswith('Tests.vcxproj'))
  projects.sort()
  if not projects:
    raise RuntimeError('No *Tests.vcxproj in the tree.')
  unknown = (set(only) | set(leaveOut)) - {project.stem for project in projects}
  if unknown:
    raise RuntimeError(f'No such suite in the tree: {", ".join(sorted(unknown))}.')
  projects = [project for project in projects if (not only or project.stem in only) and project.stem not in leaveOut]
  if not projects:
    raise RuntimeError('--suite and --not-suite leave no suite to run.')
  suites = []
  for project in projects:
    dll = ROOT / platform / configuration / f'{project.stem}.dll'
    if not dll.is_file():
      raise RuntimeError(f'{dll.relative_to(ROOT)} was not built. A suite that does not exist is not a suite that passed.')
    suites.append(dll)
  return suites


def FindVsTest():
  vswhere = pathlib.Path(os.environ.get('ProgramFiles(x86)', r'C:\Program Files (x86)')) / 'Microsoft Visual Studio' / 'Installer' / 'vswhere.exe'
  if not vswhere.is_file():
    raise RuntimeError('vswhere.exe not found; pass --vstest.')
  # Where Visual Studio installs it, asked first: vswhere's -find walks the whole installation, which takes half a minute.
  install = subprocess.run([str(vswhere), '-latest', '-products', '*', '-property', 'installationPath'], capture_output=True, text=True).stdout.strip()
  for relative in (r'Common7\IDE\Extensions\TestPlatform\vstest.console.exe', r'Common7\IDE\CommonExtensions\Microsoft\TestWindow\vstest.console.exe'):
    candidate = pathlib.Path(install) / pathlib.PureWindowsPath(relative)
    if install and candidate.is_file():
      return str(candidate)
  found = subprocess.run([str(vswhere), '-latest', '-products', '*', '-find', r'**\vstest.console.exe'], capture_output=True, text=True)
  lines = [line for line in found.stdout.splitlines() if line.strip()]
  if not lines:
    raise RuntimeError('vstest.console.exe not found.')
  return lines[0].strip()


def ListTests(vstest, platform, dll):
  """The fully qualified names of the tests in one suite, in the order vstest discovers them."""
  started = time.monotonic()
  with tempfile.TemporaryDirectory() as folder:
    target = pathlib.Path(folder) / 'tests.txt'
    run = subprocess.run([vstest, str(dll), f'/Platform:{platform}', '/ListFullyQualifiedTests', f'/ListTestsTargetPath:{target}'],
                         capture_output=True, text=True)
    if run.returncode != 0 or not target.is_file():
      raise RuntimeError(f'Listing the tests in {dll.name} failed:\n{run.stdout}{run.stderr}')
    names = [line.strip() for line in target.read_text(encoding='utf-8-sig').splitlines() if line.strip()]
  if not names:
    raise RuntimeError(f'{dll.name} lists no tests. An empty suite is not a suite that passed.')
  print(f'  listed {len(names):4} in {dll.name} in {time.monotonic() - started:.1f}s', flush=True)
  return names


def Escape(name):
  return ''.join('\\' + character if character in FILTER_SPECIALS else character for character in name)


def ShortName(fullyQualifiedName):
  return fullyQualifiedName.replace('::', '.').rsplit('.', 1)[-1]


def ShardCommand(vstest, platform, index, batch, tests, folder):
  dlls = list(dict.fromkeys(dll for dll, _ in tests))
  testFilter = '|'.join(f'FullyQualifiedName={Escape(name)}' for _, name in tests)
  return [vstest, *map(str, dlls), f'/Platform:{platform}', f'/Logger:trx;LogFileName=Shard{index}-{batch}.trx',
          '/Logger:console;verbosity=normal', f'/ResultsDirectory:{folder}', f'/TestCaseFilter:{testFilter}']


def Batches(vstest, platform, index, tests, folder):
  """A shard's tests in as few consecutive vstest runs as keep each command line under the limit."""
  batches = []
  def Fits(batch, batchTests):
    return len(subprocess.list2cmdline(ShardCommand(vstest, platform, index, batch, batchTests, folder))) <= COMMAND_LINE_LIMIT

  for test in tests:
    if batches and Fits(len(batches), batches[-1] + [test]):
      batches[-1].append(test)
      continue
    if not Fits(len(batches) + 1, [test]):
      raise RuntimeError(f'{test[1]} alone needs a command line longer than {COMMAND_LINE_LIMIT} characters.')
    batches.append([test])
  return batches


ShardOutcome = collections.namedtuple('ShardOutcome', 'index code seconds timedOut unfinished')


def RunOrder(tests, discovered):
  """A batch's tests in the order vstest runs them: each DLL in the order it is named, its tests as they were listed."""
  dlls = list(dict.fromkeys(dll for dll, _ in tests))
  return sorted(tests, key=lambda test: (dlls.index(test[0]), discovered[test]))


def KillTree(process):
  """Kills a vstest process and the test hosts it started."""
  if os.name == 'nt':
    subprocess.run(['taskkill', '/F', '/T', '/PID', str(process.pid)], capture_output=True)
  else:
    try:
      os.killpg(process.pid, signal.SIGKILL)
    except ProcessLookupError:
      pass


def Relay(stream, index, finished):
  """Prints a shard's output as it comes, led by its shard number, and counts each test it reports finished."""
  for line in stream:
    line = line.rstrip()
    reported = REPORTED.match(line)
    if reported:
      with PRINTING:
        finished[ShortName(reported.group(2))] += 1
    with PRINTING:
      print(f'[shard {index}] {line}', flush=True)


def RunShard(vstest, platform, index, tests, discovered, timeoutSeconds):
  folder = RESULTS / f'Shard{index}'
  shutil.rmtree(folder, ignore_errors=True)  # a stale .trx from an earlier run would count as a result of this one
  started = time.monotonic()
  deadline = started + timeoutSeconds
  code = 0
  finished = collections.Counter()
  order = []
  # A shard whose filter would not fit one command line runs as consecutive batches; Results reads every .trx in its folder.
  batches = Batches(vstest, platform, index, tests, folder)
  for batch in batches:
    order.extend(RunOrder(batch, discovered))

  def Unfinished():
    left = collections.Counter(finished)
    unfinished = []
    for test in order:
      if left[ShortName(test[1])] > 0:
        left[ShortName(test[1])] -= 1
      else:
        unfinished.append(test)
    return unfinished

  for batch, batchTests in enumerate(batches, start=1):
    group = {'creationflags': subprocess.CREATE_NEW_PROCESS_GROUP} if os.name == 'nt' else {'start_new_session': True}
    process = subprocess.Popen(ShardCommand(vstest, platform, index, batch, batchTests, folder), cwd=ROOT, stdout=subprocess.PIPE,
                               stderr=subprocess.STDOUT, text=True, encoding='utf-8', errors='replace', **group)
    relay = threading.Thread(target=Relay, args=(process.stdout, index, finished), daemon=True)
    relay.start()
    try:
      process.wait(timeout=max(0.0, deadline - time.monotonic()))
    except subprocess.TimeoutExpired:
      KillTree(process)
      process.wait()
      relay.join(timeout=10)
      return ShardOutcome(index, code or 1, time.monotonic() - started, True, Unfinished())
    relay.join()
    code = code or process.returncode
  return ShardOutcome(index, code, time.monotonic() - started, False, Unfinished())


def Results(folder):
  """(suite, test name, outcome, seconds) for every result in every .trx under one shard's folder."""
  results = []
  for trx in folder.rglob('*.trx'):
    root = ElementTree.parse(trx).getroot()
    storage = {test.get('id'): pathlib.PureWindowsPath(test.get('storage') or '').stem.lower() for test in root.iter(f'{TRX}UnitTest')}
    for result in root.iter(f'{TRX}UnitTestResult'):
      hours, minutes, seconds = (result.get('duration') or '0:0:0').split(':')
      results.append((storage.get(result.get('testId'), '?'), result.get('testName'), result.get('outcome'),
                      int(hours) * 3600 + int(minutes) * 60 + float(seconds)))
  return results


def Key(dll, name):
  return f'{dll.stem.lower()}|{ShortName(name)}'


def PartOf(dll, name, partCount):
  """A test's part, 0-based: the same in every job that lists it, whatever else that job read."""
  return zlib.crc32(f'{dll.stem.lower()}|{name}'.encode('utf-8')) % partCount


def Skipped(name, pattern):
  """Whether a --skip pattern, CLASS or CLASS.METHOD, names this fully qualified test."""
  parts = name.replace('::', '.').split('.')
  return pattern == '.'.join(parts[-2:]) or (len(parts) >= 2 and pattern == parts[-2])


def ParsePart(text):
  match = re.fullmatch(r'(\d+)/(\d+)', text)
  if not match or not 1 <= int(match.group(1)) <= int(match.group(2)):
    raise argparse.ArgumentTypeError(f'expected K/N with 1 <= K <= N, not {text!r}')
  return int(match.group(1)), int(match.group(2))


def Plan(tests, shardCount, durations):
  """Splits the tests into shards: longest first onto the lightest shard when durations are known, else round-robin."""
  known = [durations[Key(dll, name)] for dll, name in tests if Key(dll, name) in durations]
  if not durations or len(known) < TRUSTED_KNOWN_SHARE * len(tests):
    why = f'the durations know {len(known)} of {len(tests)}' if durations else 'no durations'
    return [tests[index::shardCount] for index in range(shardCount)], f'round-robin ({why})'
  fallback = statistics.median(known) if known else 1.0
  expected = {test: durations.get(Key(*test), fallback) for test in tests}
  shards = [[] for _ in range(shardCount)]
  loads = [0.0] * shardCount
  for test in sorted(tests, key=lambda test: -expected[test]):
    lightest = loads.index(min(loads))
    shards[lightest].append(test)
    loads[lightest] += expected[test]
  return shards, f'longest first from durations, {len(known)} of {len(tests)} known, expected ' + ', '.join(f'{load:.0f}s' for load in loads)


def Main():
  parser = argparse.ArgumentParser(description=__doc__, formatter_class=argparse.RawDescriptionHelpFormatter)
  parser.add_argument('--configuration', default='Debug')
  parser.add_argument('--platform', default='x64')
  parser.add_argument('--jobs', type=int, default=os.cpu_count() or 4, help='vstest processes to run at once')
  parser.add_argument('--vstest', help='the vstest.console.exe to run; found with vswhere when not given')
  parser.add_argument('--durations', type=pathlib.Path, help='JSON of earlier test durations, used to pack the shards and rewritten after the run')
  parser.add_argument('--shard-timeout-minutes', type=float, default=SHARD_TIMEOUT_MINUTES,
                      help='how long one shard may run, all its batches together, before it is killed and the run fails')
  parser.add_argument('--suite', action='append', default=[], metavar='NAME', help='run only this suite; repeatable')
  parser.add_argument('--not-suite', action='append', default=[], metavar='NAME',
                      help='leave this suite out; repeatable')
  parser.add_argument('--part', type=ParsePart, default=(1, 1), metavar='K/N',
                      help='run the K-th of N parts of the tests')
  parser.add_argument('--skip', action='append', default=[], metavar='CLASS[.METHOD]',
                      help='leave out the tests this names; repeatable, and a failure when it names none')
  arguments = parser.parse_args()
  started = time.monotonic()

  def Say(text):
    print(f'[{time.monotonic() - started:6.1f}s] {text}', flush=True)

  try:
    suites = Suites(arguments.platform, arguments.configuration, arguments.suite, arguments.not_suite)
    Say(f'RunTests: found {len(suites)} suite(s)')
    vstest = arguments.vstest or FindVsTest()
    Say(f'RunTests: {vstest}')
    with concurrent.futures.ThreadPoolExecutor(max_workers=len(suites)) as pool:
      listed = list(pool.map(lambda dll: (dll, ListTests(vstest, arguments.platform, dll)), suites))
  except RuntimeError as error:
    print(f'RunTests: {error}', file=sys.stderr)
    return 1

  everyTest = [(dll, name) for dll, names in listed for name in names]
  unmatched = [pattern for pattern in arguments.skip if not any(Skipped(name, pattern) for _, name in everyTest)]
  if unmatched:
    print(f'RunTests: --skip names no listed test: {", ".join(unmatched)}', file=sys.stderr)
    return 1
  skipped = [test for test in everyTest if any(Skipped(test[1], pattern) for pattern in arguments.skip)]
  part, partCount = arguments.part
  tests = [test for test in everyTest if test not in skipped and PartOf(*test, partCount) == part - 1]
  if not tests:
    print(f'RunTests: part {part}/{partCount} holds no tests.', file=sys.stderr)
    return 1
  discovered = {test: position for position, test in enumerate(tests)}
  durations = {}
  if arguments.durations and arguments.durations.is_file():
    try:
      durations = {key: float(value) for key, value in json.loads(arguments.durations.read_text(encoding='utf-8')).items()}
    except (ValueError, AttributeError):
      durations = {}  # a hint that does not parse is no hint; it never decides what runs
  shardCount = max(1, min(arguments.jobs, len(tests)))
  shards, how = Plan(tests, shardCount, durations)
  Say(f'RunTests: {len(everyTest)} test(s) in {len(suites)} suite(s), listed; '
      f'part {part}/{partCount} runs {len(tests)} of them in {shardCount} shard(s), {how}')
  for dll, names in listed:
    print(f'  {len(names):5} {dll.name}, {sum(1 for test in tests if test[0] == dll)} in this part')
  for dll, name in skipped:
    print(f'  skipped by --skip: {dll.stem} {name}')

  failures = []
  try:
    with concurrent.futures.ThreadPoolExecutor(max_workers=shardCount) as pool:
      outcomes = list(pool.map(lambda pair: RunShard(vstest, arguments.platform, pair[0] + 1, pair[1], discovered,
                                                     arguments.shard_timeout_minutes * 60), enumerate(shards)))
  except RuntimeError as error:
    print(f'RunTests: {error}', file=sys.stderr)
    return 1
  Say('RunTests: every shard has finished')
  timedOut = []
  for outcome in outcomes:
    print(f'RunTests: shard {outcome.index}: {len(shards[outcome.index - 1])} tests, {outcome.seconds:.0f}s, exit code {outcome.code}'
          + (', timed out' if outcome.timedOut else ''))
    if outcome.timedOut:
      running = outcome.unfinished[0][1] if outcome.unfinished else 'none: every test had reported'
      never = ', '.join(name for _, name in outcome.unfinished) or 'none'
      timedOut.append(f'shard {outcome.index} timed out after {arguments.shard_timeout_minutes:g} min and was killed. '
                      f'Most likely running: {running}. Never finished ({len(outcome.unfinished)}): {never}')
    elif outcome.code != 0:
      failures.append(f'shard {outcome.index}: vstest exited with {outcome.code}')
  for line in timedOut:
    print(f'::error::RunTests: {line}', flush=True)

  # Every listed test has exactly one result, and every result is a pass.
  expected = collections.Counter((dll.stem.lower(), ShortName(name)) for dll, name in tests)
  actual = collections.Counter()
  measured = {}
  for index in range(1, shardCount + 1):
    for suite, name, outcome, seconds in Results(RESULTS / f'Shard{index}'):
      actual[(suite, name)] += 1
      measured[f'{suite}|{name}'] = round(seconds, 3)
      if outcome != 'Passed':
        failures.append(f'{suite} {name}: {outcome}')
  for key in sorted(set(expected) | set(actual)):
    if expected[key] != actual[key]:
      failures.append(f'{key[0]} {key[1]}: listed {expected[key]} time(s), ran {actual[key]} time(s)')

  if arguments.durations and measured:
    # What this run measured, over what the file held for tests it did not run; a listed suite's tests that it no
    # longer has are dropped.
    listedSuites = {dll.stem.lower() for dll in suites}
    stillListed = {Key(*test) for test in everyTest}
    kept = {key: value for key, value in durations.items()
            if key.split('|', 1)[0] not in listedSuites or key in stillListed}
    arguments.durations.parent.mkdir(parents=True, exist_ok=True)
    arguments.durations.write_text(json.dumps({**kept, **measured}, indent=0, sort_keys=True), encoding='utf-8')

  if failures or timedOut:
    print('RunTests: FAILED', file=sys.stderr)
    for line in timedOut:
      print(f'  {line}', file=sys.stderr)
    for failure in failures:
      print(f'  {failure}', file=sys.stderr)
    return 1
  Say(f'RunTests: {sum(actual.values())} of {len(tests)} test(s) ran and passed.')
  return 0


if __name__ == '__main__':
  sys.exit(Main())
