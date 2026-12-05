#!/usr/bin/env python3
"""Runs every test suite the build produced, split across parallel vstest processes, as CI does (AGENTS.md sections 3 and 6).

  python Build/RunTests.py                      # Debug|x64, one shard per logical processor
  python Build/RunTests.py --configuration Release --jobs 2

Run it from the repository root after building the solution. A suite is every *Tests.vcxproj in the tree, and each
one must have produced its DLL: vstest reports "no tests found" as a pass, so a suite that did not build is not a
suite that passed.

Why shards of tests rather than suites. Nearly all of the test time is a handful of long scenario tests inside one
suite and one class, so vstest's /Parallel -- which runs whole DLLs side by side -- would leave one process doing
almost everything. Instead every suite's tests are listed, dealt round-robin into one shard per processor, and each
shard runs in its own vstest process with a filter naming its tests exactly. Dealing round-robin spreads tests that
sit next to each other, which is where the long ones are.

Nothing is filtered out. The shards partition the listed tests, and after they run the results are checked against
the list: every listed test must have exactly one result, every result must be a pass, and a suite that lists no tests
is a failure. A filter that silently matched nothing would fail that check rather than pass as an empty run.

Each shard writes its .trx and vstest's run folders under its own directory, TestResults/Shard<n>, so no two
processes share a path.
"""

import argparse
import collections
import concurrent.futures
import os
import pathlib
import shutil
import subprocess
import sys
import tempfile
import xml.etree.ElementTree as ElementTree

ROOT = pathlib.Path(__file__).resolve().parent.parent
RESULTS = ROOT / 'TestResults'
TRX = '{http://microsoft.com/schemas/VisualStudio/TeamTest/2010}'
FILTER_SPECIALS = set('()&|=!~\\')
COMMAND_LINE_LIMIT = 30000  # CreateProcess takes 32767 characters; leave room for the rest of the line.


def Suites(platform, configuration):
  projects = sorted(path for path in ROOT.rglob('*Tests.vcxproj') if 'packages' not in path.relative_to(ROOT).parts)
  if not projects:
    raise RuntimeError('No *Tests.vcxproj in the tree.')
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
  found = subprocess.run([str(vswhere), '-latest', '-products', '*', '-find', r'**\vstest.console.exe'], capture_output=True, text=True)
  lines = [line for line in found.stdout.splitlines() if line.strip()]
  if not lines:
    raise RuntimeError('vstest.console.exe not found.')
  return lines[0].strip()


def ListTests(vstest, platform, dll):
  """The fully qualified names of the tests in one suite, in the order vstest discovers them."""
  with tempfile.TemporaryDirectory() as folder:
    target = pathlib.Path(folder) / 'tests.txt'
    run = subprocess.run([vstest, str(dll), f'/Platform:{platform}', '/ListFullyQualifiedTests', f'/ListTestsTargetPath:{target}'],
                         capture_output=True, text=True)
    if run.returncode != 0 or not target.is_file():
      raise RuntimeError(f'Listing the tests in {dll.name} failed:\n{run.stdout}{run.stderr}')
    names = [line.strip() for line in target.read_text(encoding='utf-8-sig').splitlines() if line.strip()]
  if not names:
    raise RuntimeError(f'{dll.name} lists no tests. An empty suite is not a suite that passed.')
  return names


def Escape(name):
  return ''.join('\\' + character if character in FILTER_SPECIALS else character for character in name)


def ShortName(fullyQualifiedName):
  return fullyQualifiedName.replace('::', '.').rsplit('.', 1)[-1]


def RunShard(vstest, platform, index, tests):
  folder = RESULTS / f'Shard{index}'
  shutil.rmtree(folder, ignore_errors=True)  # a stale .trx from an earlier run would count as a result of this one
  dlls = list(dict.fromkeys(dll for dll, _ in tests))
  testFilter = '|'.join(f'FullyQualifiedName={Escape(name)}' for _, name in tests)
  command = [vstest, *map(str, dlls), f'/Platform:{platform}', f'/Logger:trx;LogFileName=Shard{index}.trx', f'/ResultsDirectory:{folder}',
             f'/TestCaseFilter:{testFilter}']
  length = len(subprocess.list2cmdline(command))
  if length > COMMAND_LINE_LIMIT:
    raise RuntimeError(f'Shard {index} needs a {length}-character command line. Raise --jobs or change how RunTests.py shards.')
  run = subprocess.run(command, cwd=ROOT, capture_output=True, text=True)
  return index, run.returncode, (run.stdout + run.stderr).rstrip()


def Results(folder):
  """(suite, test name, outcome) for every result in every .trx under one shard's folder."""
  results = []
  for trx in folder.rglob('*.trx'):
    root = ElementTree.parse(trx).getroot()
    storage = {test.get('id'): pathlib.PureWindowsPath(test.get('storage') or '').stem.lower() for test in root.iter(f'{TRX}UnitTest')}
    for result in root.iter(f'{TRX}UnitTestResult'):
      results.append((storage.get(result.get('testId'), '?'), result.get('testName'), result.get('outcome')))
  return results


def Main():
  parser = argparse.ArgumentParser(description=__doc__, formatter_class=argparse.RawDescriptionHelpFormatter)
  parser.add_argument('--configuration', default='Debug')
  parser.add_argument('--platform', default='x64')
  parser.add_argument('--jobs', type=int, default=os.cpu_count() or 4, help='vstest processes to run at once')
  parser.add_argument('--vstest', help='the vstest.console.exe to run; found with vswhere when not given')
  arguments = parser.parse_args()

  try:
    suites = Suites(arguments.platform, arguments.configuration)
    vstest = arguments.vstest or FindVsTest()
    with concurrent.futures.ThreadPoolExecutor(max_workers=len(suites)) as pool:
      listed = list(pool.map(lambda dll: (dll, ListTests(vstest, arguments.platform, dll)), suites))
  except RuntimeError as error:
    print(f'RunTests: {error}', file=sys.stderr)
    return 1

  tests = [(dll, name) for dll, names in listed for name in names]
  shardCount = max(1, min(arguments.jobs, len(tests)))
  shards = [tests[index::shardCount] for index in range(shardCount)]
  print(f'RunTests: {len(tests)} test(s) in {len(suites)} suite(s), {shardCount} shard(s)')
  for dll, names in listed:
    print(f'  {len(names):5} {dll.name}')

  failures = []
  try:
    with concurrent.futures.ThreadPoolExecutor(max_workers=shardCount) as pool:
      outcomes = list(pool.map(lambda pair: RunShard(vstest, arguments.platform, pair[0] + 1, pair[1]), enumerate(shards)))
  except RuntimeError as error:
    print(f'RunTests: {error}', file=sys.stderr)
    return 1
  for index, code, output in outcomes:
    print(f'::group::Shard {index} ({len(shards[index - 1])} tests, exit code {code})')
    print(output)
    print('::endgroup::')
    if code != 0:
      failures.append(f'shard {index}: vstest exited with {code}')

  # Every listed test has exactly one result, and every result is a pass.
  expected = collections.Counter((dll.stem.lower(), ShortName(name)) for dll, name in tests)
  actual = collections.Counter()
  for index in range(1, shardCount + 1):
    for suite, name, outcome in Results(RESULTS / f'Shard{index}'):
      actual[(suite, name)] += 1
      if outcome != 'Passed':
        failures.append(f'{suite} {name}: {outcome}')
  for key in sorted(set(expected) | set(actual)):
    if expected[key] != actual[key]:
      failures.append(f'{key[0]} {key[1]}: listed {expected[key]} time(s), ran {actual[key]} time(s)')

  if failures:
    print('RunTests: FAILED', file=sys.stderr)
    for failure in failures:
      print(f'  {failure}', file=sys.stderr)
    return 1
  print(f'RunTests: {sum(actual.values())} of {len(tests)} test(s) ran and passed.')
  return 0


if __name__ == '__main__':
  sys.exit(Main())
