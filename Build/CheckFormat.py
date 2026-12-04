#!/usr/bin/env python3
"""Checks that every hand-written C++ file is formatted as .clang-format says (AGENTS.md section 4).

  python Build/CheckFormat.py                      # report the files clang-format would change; exit 1 if any
  python Build/CheckFormat.py --fix                # rewrite them in place
  python Build/CheckFormat.py --clang-format clang-format-18

CI runs this on Linux with clang-format 18, pinned because 18 and 22 break a long argument list in different places.
Build output, restored packages and generated shader headers are not hand-written and are skipped.
"""

import argparse
import pathlib
import shutil
import subprocess
import sys

ROOT = pathlib.Path(__file__).resolve().parent.parent
SOURCE_SUFFIXES = {'.h', '.cpp'}
SKIPPED_DIRECTORIES = {'.git', '.vs', 'x64', 'ARM64', 'packages', 'CompiledShader', 'TestResults'}


def SourceFiles():
  files = []
  for path in sorted(ROOT.rglob('*')):
    relative = path.relative_to(ROOT)
    if any(part in SKIPPED_DIRECTORIES for part in relative.parts):
      continue
    if path.is_file() and path.suffix in SOURCE_SUFFIXES:
      files.append(path)
  return files


def Main():
  parser = argparse.ArgumentParser(description=__doc__, formatter_class=argparse.RawDescriptionHelpFormatter)
  parser.add_argument('--fix', action='store_true', help='rewrite misformatted files in place')
  parser.add_argument('--clang-format', default='clang-format', help='the clang-format executable to run')
  arguments = parser.parse_args()

  executable = shutil.which(arguments.clang_format)
  if executable is None:
    print(f'CheckFormat: {arguments.clang_format} not found on PATH.', file=sys.stderr)
    return 2

  version = subprocess.run([executable, '--version'], capture_output=True, text=True).stdout.strip()
  files = SourceFiles()
  print(f'CheckFormat: {len(files)} files, {version}')
  if not files:
    return 0

  if arguments.fix:
    subprocess.run([executable, '-i', '--style=file', *map(str, files)], check=True)
    print('CheckFormat: rewritten in place. Review the diff before committing it.')
    return 0

  offenders = []
  for path in files:
    result = subprocess.run([executable, '--dry-run', '--Werror', '--style=file', str(path)], capture_output=True, text=True)
    if result.returncode != 0:
      offenders.append(path.relative_to(ROOT).as_posix())

  if offenders:
    print(f'CheckFormat: {len(offenders)} file(s) are not formatted:', file=sys.stderr)
    for name in offenders:
      print(f'  {name}', file=sys.stderr)
    print('Run "python Build/CheckFormat.py --fix" and commit the result.', file=sys.stderr)
    return 1

  print('CheckFormat: clean.')
  return 0


if __name__ == '__main__':
  sys.exit(Main())
