"""Builds the screen-preview driver on Linux. See README.md.

Compiles every NeuronCore, CommonLogic, GameLogic, NeuronClient and GameApp source that does not need
Direct3D or Win32, against empty stand-ins for the Windows headers, and links them with Driver.cpp.
Inter's advance widths are written to FontWidths.h first, so the driver measures text as Render.py
draws it. Output goes outside the repository, to $SCREEN_PREVIEW_OUT or ~/.cache/VectorZero/ScreenPreview,
so that the checkers that walk the tree never see it; an object is rebuilt when its source or a header it
includes is newer.
"""

import argparse
import concurrent.futures
import os
import subprocess
import sys
from pathlib import Path

HERE = Path(__file__).resolve().parent
ROOT = HERE.parent.parent
LIBRARIES = ['NeuronCore', 'CommonLogic', 'GameLogic', 'NeuronClient', 'GameApp']

# The sources that are the Windows, Direct3D, MsQuic or PIX side of a library, or the precompiled header; the
# preview has no device, window, DirectWrite or WinPixEventRuntime.
WINDOWS_ONLY = {
  'pch', 'QuicApi', 'Client', 'GraphicsDevice', 'SwapChain', 'Renderer', 'Window', 'Monitor', 'UploadRing', 'TextSystem',
  'PixMarkers', 'MeshPipeline', 'TerrainPipeline', 'StartupTimeline', 'AudioEngine', 'Soundscape'
}

# The Windows headers the libraries include, as empty files.
STUB_HEADERS = ['windows.h', 'd3d12.h', 'dxgi1_6.h', 'wrl/client.h']
# What a stand-in holds. minwindef.h defines far and near as empty macros, so an identifier of either
# name breaks the Windows build; the stand-in does the same, so that it breaks here too.
STUB_TEXT = {'windows.h': '#define far\n#define near\n'}

INTER = Path('/usr/share/fonts/opentype/inter')
OUT = Path(os.environ.get('SCREEN_PREVIEW_OUT', Path.home() / '.cache' / 'VectorZero' / 'ScreenPreview'))
DRIVER = OUT / 'Driver'
FONT_WIDTH_COUNT = 0x3000


def WriteFontWidths(_out: Path) -> None:
  from fontTools.ttLib import TTFont

  lines = ['#pragma once', '#include <cstdint>']
  lines.append(f'inline constexpr std::uint32_t FONT_WIDTH_COUNT = {FONT_WIDTH_COUNT};')
  for name, file in (('REGULAR_WIDTHS', 'Inter-Regular.otf'), ('BOLD_WIDTHS', 'Inter-Bold.otf')):
    font = TTFont(INTER / file)
    cmap = font.getBestCmap()
    metrics = font['hmtx'].metrics
    units = font['head'].unitsPerEm
    fallback = metrics[cmap[ord('0')]][0] / units
    widths = [metrics[cmap[code]][0] / units if code in cmap else fallback for code in range(FONT_WIDTH_COUNT)]
    lines.append(f'inline constexpr float {name}[FONT_WIDTH_COUNT] = {{' + ','.join(f'{w:.3f}f' for w in widths) + '};')
  text = '\n'.join(lines) + '\n'
  path = _out / 'FontWidths.h'
  if not path.exists() or path.read_text() != text:
    path.write_text(text)


def UpToDate(_object: Path, _depends: Path) -> bool:
  """True when the object is newer than its source and every header it included, as g++ -MMD listed them."""
  if not _object.exists() or not _depends.exists():
    return False
  built = _object.stat().st_mtime
  text = _depends.read_text().replace('\\\n', ' ')
  paths = text.split(':', 1)[1].split() if ':' in text else []
  return all(Path(path).exists() and Path(path).stat().st_mtime <= built for path in paths)


def Compile(_source: Path, _object: Path, _includes: list[str]) -> str | None:
  depends = _object.with_suffix('.d')
  if UpToDate(_object, depends):
    return None
  command = ['g++', '-std=c++23', '-O1', '-w', '-include', 'array', '-include', 'cstdint', *_includes]
  command += ['-MMD', '-MF', str(depends), '-c', str(_source), '-o', str(_object)]
  result = subprocess.run(command, capture_output=True, text=True)
  if result.returncode != 0:
    _object.unlink(missing_ok=True)
    return f'{_source.relative_to(ROOT)}:\n' + '\n'.join(result.stderr.splitlines()[:8])
  return None


def main() -> int:
  parser = argparse.ArgumentParser(description=__doc__.splitlines()[0])
  parser.add_argument('--clean', action='store_true', help='rebuild every object')
  args = parser.parse_args()

  out = OUT
  stubs = out / 'stubs'
  objects = out / 'obj'
  for directory in (stubs / 'wrl', objects):
    directory.mkdir(parents=True, exist_ok=True)
  for header in STUB_HEADERS:
    # Written only when it is missing or differs, or every object would look stale.
    text = STUB_TEXT.get(header, '')
    if not (stubs / header).exists() or (stubs / header).read_text() != text:
      (stubs / header).write_text(text)
  if args.clean:
    for path in objects.glob('*.o'):
      path.unlink()
  WriteFontWidths(out)

  includes = [f'-I{stubs}', f'-I{out}'] + [f'-I{ROOT / library}' for library in LIBRARIES]
  sources = [path for library in LIBRARIES for path in sorted((ROOT / library).glob('*.cpp'))]
  sources = [path for path in sources if path.stem not in WINDOWS_ONLY]
  failures = []
  with concurrent.futures.ThreadPoolExecutor(max_workers=os.cpu_count() or 4) as pool:
    jobs = [pool.submit(Compile, path, objects / f'{path.parent.name}_{path.stem}.o', includes) for path in sources]
    failures = [job.result() for job in jobs if job.result() is not None]
  for failure in failures:
    print(failure, file=sys.stderr)
  if failures:
    print(f'{len(failures)} source(s) did not compile; the driver may not link.', file=sys.stderr)

  linked = [str(path) for path in sorted(objects.glob('*.o'))]
  # The driver reads the station's parts from the repository's GameData/Models with the game's loader (ADR-077), as the
  # game reads the copy beside its executable (C-16).
  models = ROOT / 'GameData' / 'Models'
  command = ['g++', '-std=c++23', '-O1', '-w', *includes, f'-DVECTOR_ZERO_MODEL_FOLDER="{models}"', str(HERE / 'Driver.cpp'), *linked, '-o',
             str(DRIVER)]
  if subprocess.run(command).returncode != 0:
    return 1
  print(f'Built {DRIVER} from {len(sources) - len(failures)} sources.')
  return 0


if __name__ == '__main__':
  sys.exit(main())
