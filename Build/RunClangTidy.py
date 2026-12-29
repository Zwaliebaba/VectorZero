#!/usr/bin/env python3
"""Runs clang-tidy over every hand-written .cpp in the solution, as CI does (AGENTS.md sections 1 and 6).

  python Build/RunClangTidy.py                 # every project
  python Build/RunClangTidy.py NeuronCore      # one or more projects by name
  python Build/RunClangTidy.py --print-commands
  python Build/RunClangTidy.py --changed-since origin/main   # only what a pull request changed (ADR-039)
  python Build/RunClangTidy.py --part 1/2      # the first of two halves, as one of CI's two clang-tidy jobs (ADR-053)

Run it from a Developer PowerShell, after a Debug|x64 build: clang-tidy reaches the CRT and the Windows SDK through
the INCLUDE variable that VsDevCmd sets, and the NuGet packages must have been restored. Each command line is built
from the project's own Debug|x64 settings -- its include directories, definitions and packages -- through clang's
MSVC driver. The checks, the naming rules and the header filter come from .clang-tidy; every finding is fatal. A
clang-tidy that cannot load .clang-tidy as written -- an older one that does not know a key, say -- is refused before
anything runs, since it would fall back to its default checks and pass.

The version is pinned in .github/workflows/build.yml (CLANG_TIDY_VERSION); "python -m pip install clang-tidy==<it>"
gets the same binary the gate runs.

With --changed-since, it lints only the .cpp files changed since the merge base with that ref, as CI does for a pull
request (ADR-039). It lints everything when the diff cannot be worked out, and whenever a change can reach a file it
did not touch: a header, .clang-tidy, a project file, the solution, a package or anything under Build/.

With --part K/N, it lints the K-th of N parts of the files it would otherwise lint, after --changed-since has chosen
them. The parts are packed by weight (ADR-074): each file's seconds from an earlier whole-tree run, committed in
Build/ClangTidyWeights.json, the heaviest first onto the lightest part, ties broken by path; a file the weights do not
name weighs their median. The weights are read from the tree, not from a cache, so every job that sees the same tree
and the same change packs them the same way, and the N parts are disjoint and together are every file. Stale weights
only unbalance the parts. --weights-out writes what this run measured, for refreshing that file.

With --cache-in and --cache-out, a file found clean before is not linted again while nothing it is linted from has
changed (ADR-075). Its key is a SHA-256 of: the clang-tidy version, .clang-tidy, this script, the INCLUDE variable
and the runner image's version; the file's command line; and the file and every header of this tree it includes,
followed through its quoted and angled includes by the command's own /I directories. A header outside the tree (the
toolset, the SDK, a package) is named by its versioned path in INCLUDE or on the command line. A file whose include
names a macro, which cannot be followed, has no key and is always linted. Only clean results are kept: a file with a
finding is linted every time. --cache-in reads the keys of files found clean; --cache-out writes the keys of the
files of this run that are clean now, whether linted or taken from the cache, and carries over what --cache-in held
for the tree's other files, so a run that lints a few files does not leave its successor a cache of those few.
"""

import argparse
import concurrent.futures
import hashlib
import json
import os
import pathlib
import re
import shutil
import subprocess
import sys
import time
import xml.etree.ElementTree as ElementTree

ROOT = pathlib.Path(__file__).resolve().parent.parent
MSBUILD = '{http://schemas.microsoft.com/developer/msbuild/2003}'
CONFIGURATION = "'Debug|x64'"


def Projects():
  solution = next(iter(sorted(ROOT.glob('*.slnx'))), None)
  if solution is None:
    return []
  return [ROOT / element.get('Path') for element in ElementTree.parse(solution).getroot().iter('Project')]


def Expand(value, project):
  """Expands the MSBuild macros the project files use. Returns None for one it does not know."""
  replacements = {
    '$(SolutionDir)': str(ROOT) + os.sep,
    '$(ProjectDir)': str(project.parent) + os.sep,
    '$(Configuration)': 'Debug',
    '$(VCInstallDir)': os.environ.get('VCINSTALLDIR', ''),
  }
  for macro, text in replacements.items():
    value = value.replace(macro, text)
  return None if '$(' in value else value


def DebugX64Setting(root, tool, name):
  for group in root.iter(f'{MSBUILD}ItemDefinitionGroup'):
    if CONFIGURATION in (group.get('Condition') or ''):
      element = group.find(f'{MSBUILD}{tool}/{MSBUILD}{name}')
      if element is not None:
        return (element.text or '').strip()
  return ''


def DeclaredIncludeDirectories(package_directory):
  """The include directories a restored package's own .props and .targets add, as MSBuild would expand them.

  Only $(MSBuildThisFileDirectory) is expanded, which is how a package names its own folder. An entry that
  needs any other macro -- CppWinRT's $(GeneratedFilesDir), say -- is the build's, not the package's, and is
  left out; CppWinRTProjection stands in for that one. Conditions are not evaluated: x64 and ARM64 take the same headers.
  """
  directories = []
  build = package_directory / 'build'
  if not build.is_dir():
    return directories
  for path in sorted(list(build.rglob('*.props')) + list(build.rglob('*.targets'))):
    try:
      root = ElementTree.parse(path).getroot()
    except ElementTree.ParseError:
      continue
    for element in root.iter(f'{MSBUILD}AdditionalIncludeDirectories'):
      for entry in (element.text or '').split(';'):
        entry = entry.strip().replace('$(MSBuildThisFileDirectory)', str(path.parent) + os.sep)
        if entry and '$(' not in entry and '%(' not in entry:
          directories.append(os.path.normpath(entry.replace('\\', os.sep)))
  return directories


CPPWINRT = 'Microsoft.Windows.CppWinRT'


def CppWinRTProjection(package_directory):
  """The C++/WinRT projection headers -- winrt/base.h and one header per Windows namespace -- which the build
  generates into each project's intermediate folder and the lint job, which builds nothing, never has (ADR-028).
  They are generated here once, by the package's own cppwinrt.exe from the installed Windows SDK's metadata, into
  the package's folder, which is restored and never committed (ADR-048). Nothing where cppwinrt.exe is not, as
  off Windows; a generation that fails stops the lint, since every file that includes a winrt/ header would fail.
  """
  projection = package_directory / 'Projection'
  if (projection / 'winrt' / 'base.h').is_file():
    return os.path.normpath(projection)
  generator = package_directory / 'bin' / 'cppwinrt.exe'
  if not generator.is_file():
    return None
  result = subprocess.run([str(generator), '-input', 'sdk', '-output', str(projection)], capture_output=True, text=True)
  if result.returncode != 0 or not (projection / 'winrt' / 'base.h').is_file():
    raise RuntimeError(f'cppwinrt.exe could not generate the projection: {(result.stdout + result.stderr).strip()}')
  return os.path.normpath(projection)


def PackageIncludeDirectories(project):
  """Each package's headers: build/native/include, the NuGet convention, and whatever the package's own
  .props and .targets put on the include path. WinPixEventRuntime keeps its headers in Include/WinPixEventRuntime
  and says so only in its .targets (ADR-046)."""
  config = project.parent / 'packages.config'
  if not config.is_file():
    return []
  directories = []
  for package in ElementTree.parse(config).getroot().iter('package'):
    package_directory = ROOT / 'packages' / f'{package.get("id")}.{package.get("version")}'
    directories.append(os.path.normpath(package_directory / 'build' / 'native' / 'include'))
    directories.extend(DeclaredIncludeDirectories(package_directory))
    if package.get('id') == CPPWINRT:
      projection = CppWinRTProjection(package_directory)
      if projection is not None:
        directories.append(projection)
  return list(dict.fromkeys(directories))


def CommandFor(project, source, executable):
  root = ElementTree.parse(project).getroot()
  arguments = [executable, '--quiet', str(source), '--', '--driver-mode=cl', '/std:c++latest', '/permissive-', '/EHsc', '/MDd',
               '/utf-8', '/DUNICODE', '/D_UNICODE']

  for definition in DebugX64Setting(root, 'ClCompile', 'PreprocessorDefinitions').split(';'):
    if definition and not definition.startswith('%(') and definition != '_DEBUG':  # /MDd defines _DEBUG
      arguments.append(f'/D{definition}')

  vc_directory = os.environ.get('VCINSTALLDIR', '')
  for directory in DebugX64Setting(root, 'ClCompile', 'AdditionalIncludeDirectories').split(';'):
    if not directory or directory.startswith('%('):
      continue
    expanded = Expand(directory, project)
    if expanded is None:
      raise RuntimeError(f'{project.name}: cannot expand include directory {directory}')
    # Toolset and package headers are somebody else's: system headers, outside the header filter.
    system = vc_directory != '' and expanded.startswith(vc_directory)
    arguments.append(f'/imsvc{expanded}' if system else f'/I{expanded}')

  for directory in PackageIncludeDirectories(project):
    arguments.append(f'/imsvc{directory}')
  return arguments


def ConfigProblem(executable, source):
  """Why clang-tidy did not load .clang-tidy as written, or None when it did.

  A clang-tidy that meets a key it does not know reports it, falls back to its default checks and still exits 0, so
  a run under it is clean because nothing it was asked to check was checked. Its own view of the configuration for
  one source must carry every check option .clang-tidy sets. (Not the header filter: how a dump quotes its
  backslashes is the version's to choose.)
  """
  config = (ROOT / '.clang-tidy').read_text(encoding='utf-8')
  result = subprocess.run([executable, '--dump-config', str(source), '--'], cwd=ROOT, capture_output=True, text=True)
  if result.returncode != 0 or re.search(r'\berror\b|Error parsing', result.stderr):
    return result.stderr.strip() or f'clang-tidy --dump-config exited {result.returncode}'
  wanted = re.findall(r'\bkey:\s*([A-Za-z0-9_.-]+)', config)
  missing = [text for text in wanted if text not in result.stdout]
  if missing:
    return f'the configuration it loaded lacks {len(missing)} setting(s) of .clang-tidy, the first {missing[0]}'
  return None


# Each file's seconds from an earlier whole-tree run: they pack --part's parts, and change no finding (ADR-074).
WEIGHTS = ROOT / 'Build' / 'ClangTidyWeights.json'

# A change to any of these can change the findings in a .cpp file it does not touch: every file is linted (ADR-039).
WHOLE_TREE_SUFFIXES = ('.h', '.vcxproj', '.filters', '.slnx', '.props', '.targets')
WHOLE_TREE_NAMES = ('.clang-tidy', 'packages.config')


def ChangedSince(base):
  """The paths changed between the merge base of base and HEAD, or None when they cannot be worked out."""
  command = ['git', 'diff', '--name-only', '--no-renames', f'{base}...HEAD']
  result = subprocess.run(command, cwd=ROOT, capture_output=True, text=True)
  if result.returncode != 0:
    print(f'RunClangTidy: cannot diff against {base}: {result.stderr.strip()}', file=sys.stderr)
    return None
  return [line.strip() for line in result.stdout.splitlines() if line.strip()]


def WholeTreeReason(changed):
  """Why a change set must lint every file, or None when its .cpp files alone will do."""
  for path in changed:
    name = pathlib.PurePosixPath(path).name
    if path == WEIGHTS.relative_to(ROOT).as_posix():
      continue
    if path.startswith('Build/') or name in WHOLE_TREE_NAMES or name.endswith(WHOLE_TREE_SUFFIXES):
      return f'{path} changed'
  return None


def ParsePart(text):
  match = re.fullmatch(r'(\d+)/(\d+)', text)
  if not match or not 1 <= int(match.group(1)) <= int(match.group(2)):
    raise argparse.ArgumentTypeError(f'expected K/N with 1 <= K <= N, not {text!r}')
  return int(match.group(1)), int(match.group(2))


INCLUDE_LINE = re.compile(r'^[ \t]*#[ \t]*include[ \t]*(.*)$', re.MULTILINE)


def Includes(path, memo):
  """The (form, name) of each #include in path, quoted or angled, whether or not it is compiled in; None when one
  names a macro, which cannot be followed."""
  if path not in memo:
    found = []
    for match in INCLUDE_LINE.finditer(path.read_text(encoding='utf-8', errors='replace')):
      token = match.group(1).strip()
      closing = {'"': '"', '<': '>'}.get(token[:1])
      end = token.find(closing, 1) if closing else -1
      if end < 0:
        found = None
        break
      found.append((token[0], token[1:end]))
    memo[path] = found
  return memo[path]


def Inside(path, directory):
  try:
    path.relative_to(directory)
    return True
  except ValueError:
    return False


def Closure(source, command, memo):
  """The source and every file of this tree it includes, transitively, sorted; None when an include cannot be
  followed. A header found in a /imsvc directory, or under packages/, is somebody else's: it is not followed."""
  user = [pathlib.Path(argument[2:]) for argument in command if argument.startswith('/I')]
  system = [pathlib.Path(argument[6:]) for argument in command if argument.startswith('/imsvc')] + [ROOT / 'packages']
  seen = {source.resolve()}
  pending = [source.resolve()]
  while pending:
    path = pending.pop()
    includes = Includes(path, memo)
    if includes is None:
      return None
    for form, name in includes:
      candidates = ([path.parent] if form == '"' else []) + user
      for directory in candidates:
        found = (directory / name).resolve()
        if found.is_file():
          if Inside(found, ROOT) and not any(Inside(found, other) for other in system) and found not in seen:
            seen.add(found)
            pending.append(found)
          break
  return sorted(seen)


def GlobalKey(executable):
  """What every file's result depends on beyond its own command line and includes (ADR-075)."""
  digest = hashlib.sha256()
  digest.update(subprocess.run([executable, '--version'], capture_output=True, text=True).stdout.encode('utf-8'))
  for path in (ROOT / '.clang-tidy', pathlib.Path(__file__).resolve()):
    digest.update(path.read_bytes())
  for name in ('INCLUDE', 'ImageOS', 'ImageVersion'):
    digest.update(f'\0{name}={os.environ.get(name, "")}'.encode('utf-8'))
  return digest.hexdigest()


def FileKey(name, command, globalKey, memo):
  """The key of one file's result, or None when it has none and is always linted."""
  closure = Closure(ROOT / name, command, memo)
  if closure is None:
    return None
  digest = hashlib.sha256(globalKey.encode('utf-8'))
  digest.update('\0'.join(command[1:]).encode('utf-8'))
  for path in closure:
    digest.update(f'\0{path.relative_to(ROOT).as_posix()}\0'.encode('utf-8'))
    digest.update(hashlib.sha256(path.read_bytes()).digest())
  return digest.hexdigest()


def Weights():
  """Each file's weight in seconds, from WEIGHTS; empty when it is missing or does not parse (it only packs the parts)."""
  try:
    return {name: float(value) for name, value in json.loads(WEIGHTS.read_text(encoding='utf-8')).items()}
  except (OSError, ValueError, AttributeError):
    return {}


def Pack(names, partCount, weights):
  """Splits names into partCount parts, heaviest first onto the lightest part. The same names and weights give the
  same parts in every job: the order is by weight then path, and a tie between parts goes to the lower index."""
  known = sorted(weights[name] for name in names if name in weights)
  fallback = known[len(known) // 2] if known else 1.0
  parts = [[] for _ in range(partCount)]
  loads = [0.0] * partCount
  for name in sorted(names, key=lambda name: (-weights.get(name, fallback), name)):
    lightest = min(range(partCount), key=lambda index: (loads[index], index))
    parts[lightest].append(name)
    loads[lightest] += weights.get(name, fallback)
  return parts, loads


def Main():
  parser = argparse.ArgumentParser(description=__doc__, formatter_class=argparse.RawDescriptionHelpFormatter)
  parser.add_argument('projects', nargs='*', help='project names; all of them when none is given')
  parser.add_argument('--clang-tidy', default='clang-tidy', help='the clang-tidy executable to run')
  parser.add_argument('--jobs', type=int, default=os.cpu_count() or 4)
  parser.add_argument('--print-commands', action='store_true', help='print the command lines and run nothing')
  parser.add_argument('--changed-since', metavar='REF',
                      help='lint only the .cpp files changed since the merge base with REF; everything when a '
                           'header, a project, .clang-tidy or Build/ changed, or when the diff fails')
  parser.add_argument('--part', type=ParsePart, default=(1, 1), metavar='K/N',
                      help='lint the K-th of N parts of the files, packed by Build/ClangTidyWeights.json')
  parser.add_argument('--cache-in', type=pathlib.Path, metavar='FILE',
                      help='skip a file whose key matches the key it was found clean under, as FILE holds (ADR-075)')
  parser.add_argument('--cache-out', type=pathlib.Path, metavar='FILE',
                      help='write the keys of the files of this run that are clean')
  parser.add_argument('--weights-out', type=pathlib.Path, metavar='FILE',
                      help='write the seconds each linted file took, as JSON, to refresh Build/ClangTidyWeights.json')
  arguments = parser.parse_args()

  executable = shutil.which(arguments.clang_tidy)
  if executable is None and not arguments.print_commands:
    print(f'RunClangTidy: {arguments.clang_tidy} not found on PATH.', file=sys.stderr)
    return 2
  executable = executable or arguments.clang_tidy
  if 'INCLUDE' not in os.environ and not arguments.print_commands:
    print('RunClangTidy: INCLUDE is not set. Run it from a Developer PowerShell (VsDevCmd), as CI does.', file=sys.stderr)
    return 2

  projects = Projects()
  if arguments.projects:
    wanted = set(arguments.projects)
    unknown = wanted - {project.stem for project in projects}
    if unknown:
      print(f'RunClangTidy: no such project: {", ".join(sorted(unknown))}', file=sys.stderr)
      return 2
    projects = [project for project in projects if project.stem in wanted]

  commands = []
  for project in projects:
    root = ElementTree.parse(project).getroot()
    for element in root.iter(f'{MSBUILD}ClCompile'):
      include = element.get('Include')
      if include is None or pathlib.PureWindowsPath(include).name == 'pch.cpp':
        continue
      source = project.parent / pathlib.PureWindowsPath(include).as_posix()
      commands.append((source.relative_to(ROOT).as_posix(), CommandFor(project, source, executable)))

  treeNames = {name for name, _ in commands}

  # .clang-tidy is checked on the first file of the whole tree, before any filtering (ADR-039, #67), so a job left
  # with no file to lint still refuses a configuration that would not load.
  first = ROOT / commands[0][0] if commands else None

  if arguments.changed_since:
    # Fail closed: a diff that cannot be worked out, or a change that reaches files it does not touch, lints all.
    changed = ChangedSince(arguments.changed_since)
    reason = 'the diff could not be worked out' if changed is None else WholeTreeReason(changed)
    if reason is not None:
      print(f'RunClangTidy: every file, because {reason}.')
    else:
      wanted = {path for path in changed if path.endswith('.cpp')}
      commands = [(name, command) for name, command in commands if name in wanted]
      print(f'RunClangTidy: {len(changed)} path(s) changed since {arguments.changed_since}; '
            f'linting the {len(commands)} .cpp file(s) among them.')

  weights = Weights()
  part, partCount = arguments.part
  if partCount > 1:
    chosen = len(commands)
    parts, loads = Pack([name for name, _ in commands], partCount, weights)
    mine = set(parts[part - 1])
    commands = [(name, command) for name, command in commands if name in mine]
    print(f'RunClangTidy: part {part}/{partCount}, {len(commands)} of the {chosen} file(s); weighed parts '
          + ', '.join(f'{load:.0f}s' for load in loads) + '.')
  # The heaviest first, so that no long file starts last and runs alone at the end.
  commands.sort(key=lambda entry: (-weights.get(entry[0], 0.0), entry[0]))

  if arguments.print_commands:
    for _, command in commands:
      print(' '.join(command))
    return 0

  if first is not None:
    problem = ConfigProblem(executable, first)
    if problem is not None:
      print(f'RunClangTidy: .clang-tidy did not load, so its checks would not run: {problem}', file=sys.stderr)
      return 2

  keys = {}
  if arguments.cache_in or arguments.cache_out:
    globalKey = GlobalKey(executable)
    memo = {}
    keys = {name: FileKey(name, command, globalKey, memo) for name, command in commands}
  cached = {}
  if arguments.cache_in and arguments.cache_in.is_file():
    try:
      cached = json.loads(arguments.cache_in.read_text(encoding='utf-8'))
    except ValueError:
      cached = {}  # a cache that does not parse is no cache: everything is linted
  fromCache = {name for name, key in keys.items() if key is not None and cached.get(name) == key}
  if arguments.cache_in:
    print(f'RunClangTidy: {len(fromCache)} of {len(commands)} file(s) clean from the cache, '
          f'{sum(1 for key in keys.values() if key is None)} with no key.')
  everyName = [name for name, _ in commands]
  commands = [(name, command) for name, command in commands if name not in fromCache]

  version = subprocess.run([executable, '--version'], capture_output=True, text=True).stdout
  match = re.search(r'version\s+([0-9.]+)', version)
  print(f'RunClangTidy: {len(commands)} file(s) in {len(projects)} project(s), clang-tidy {match.group(1) if match else "?"}')

  def Run(entry):
    name, command = entry
    started = time.monotonic()
    result = subprocess.run(command, cwd=ROOT, capture_output=True, text=True)
    return name, result.returncode, (result.stdout + result.stderr).strip(), time.monotonic() - started

  failures = 0
  failed = set()
  seconds = {}
  with concurrent.futures.ThreadPoolExecutor(max_workers=arguments.jobs) as pool:
    for name, code, output, took in pool.map(Run, commands):
      seconds[name] = took
      findings = code != 0 or re.search(r'\b(warning|error):', output) is not None
      if findings:
        failed.add(name)
        failures += 1
        print(f'--- {name}', file=sys.stderr)
        print(output, file=sys.stderr)

  # What each file cost, slowest first, so the split of --part can be judged on measured times (ADR-053).
  print(f'RunClangTidy: seconds per file, {sum(seconds.values()):.0f}s in all:')
  for name, took in sorted(seconds.items(), key=lambda item: -item[1]):
    print(f'  {took:7.1f}s {(ROOT / name).stat().st_size:8} bytes  {name}')

  if arguments.cache_out:
    carried = {name: key for name, key in cached.items() if name in treeNames and name not in keys}
    clean = {name: keys[name] for name in everyName if keys.get(name) is not None and name not in failed}
    clean = {**carried, **clean}
    arguments.cache_out.parent.mkdir(parents=True, exist_ok=True)
    arguments.cache_out.write_text(json.dumps(clean, indent=0, sort_keys=True), encoding='utf-8')

  if arguments.weights_out:
    arguments.weights_out.parent.mkdir(parents=True, exist_ok=True)
    arguments.weights_out.write_text(json.dumps({name: round(took, 1) for name, took in sorted(seconds.items())}, indent=0),
                                     encoding='utf-8')

  if failures:
    print(f'RunClangTidy: findings in {failures} of {len(commands)} file(s). Every finding is fatal.', file=sys.stderr)
    return 1
  print('RunClangTidy: clean.')
  return 0


if __name__ == '__main__':
  sys.exit(Main())
