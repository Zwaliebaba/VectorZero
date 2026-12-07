#!/usr/bin/env python3
"""Runs clang-tidy over every hand-written .cpp in the solution, as CI does (AGENTS.md sections 1 and 6).

  python Build/RunClangTidy.py                 # every project
  python Build/RunClangTidy.py NeuronCore      # one or more projects by name
  python Build/RunClangTidy.py --print-commands

Run it from a Developer PowerShell, after a Debug|x64 build: clang-tidy reaches the CRT and the Windows SDK through
the INCLUDE variable that VsDevCmd sets, and the NuGet packages must have been restored. Each command line is built
from the project's own Debug|x64 settings -- its include directories, definitions and packages -- through clang's
MSVC driver. The checks, the naming rules and the header filter come from .clang-tidy; every finding is fatal. A
clang-tidy that cannot load .clang-tidy as written -- an older one that does not know a key, say -- is refused before
anything runs, since it would fall back to its default checks and pass.

The version is pinned in .github/workflows/build.yml (CLANG_TIDY_VERSION); "python -m pip install clang-tidy==<it>"
gets the same binary the gate runs.
"""

import argparse
import concurrent.futures
import os
import pathlib
import re
import shutil
import subprocess
import sys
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


def PackageIncludeDirectories(project):
  config = project.parent / 'packages.config'
  if not config.is_file():
    return []
  directories = []
  for package in ElementTree.parse(config).getroot().iter('package'):
    directory = ROOT / 'packages' / f'{package.get("id")}.{package.get("version")}' / 'build' / 'native' / 'include'
    directories.append(str(directory))
  return directories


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


def Main():
  parser = argparse.ArgumentParser(description=__doc__, formatter_class=argparse.RawDescriptionHelpFormatter)
  parser.add_argument('projects', nargs='*', help='project names; all of them when none is given')
  parser.add_argument('--clang-tidy', default='clang-tidy', help='the clang-tidy executable to run')
  parser.add_argument('--jobs', type=int, default=os.cpu_count() or 4)
  parser.add_argument('--print-commands', action='store_true', help='print the command lines and run nothing')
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

  if arguments.print_commands:
    for _, command in commands:
      print(' '.join(command))
    return 0

  if commands:
    problem = ConfigProblem(executable, ROOT / commands[0][0])
    if problem is not None:
      print(f'RunClangTidy: .clang-tidy did not load, so its checks would not run: {problem}', file=sys.stderr)
      return 2

  version = subprocess.run([executable, '--version'], capture_output=True, text=True).stdout
  match = re.search(r'version\s+([0-9.]+)', version)
  print(f'RunClangTidy: {len(commands)} file(s) in {len(projects)} project(s), clang-tidy {match.group(1) if match else "?"}')

  def Run(entry):
    name, command = entry
    result = subprocess.run(command, cwd=ROOT, capture_output=True, text=True)
    return name, result.returncode, (result.stdout + result.stderr).strip()

  failures = 0
  with concurrent.futures.ThreadPoolExecutor(max_workers=arguments.jobs) as pool:
    for name, code, output in pool.map(Run, commands):
      findings = code != 0 or re.search(r'\b(warning|error):', output) is not None
      if findings:
        failures += 1
        print(f'--- {name}', file=sys.stderr)
        print(output, file=sys.stderr)

  if failures:
    print(f'RunClangTidy: findings in {failures} of {len(commands)} file(s). Every finding is fatal.', file=sys.stderr)
    return 1
  print('RunClangTidy: clean.')
  return 0


if __name__ == '__main__':
  sys.exit(Main())
