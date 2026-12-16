"""Writes Tests/NeuronClientTests/PngCorpus.h: PNG files made with Python's own zlib, and the RGBA each should read as,
for NeuronClientTests' PngTests to hold NeuronClient/Png.cpp's decoder to (ADR-079). Some are bad on purpose, each
with the words its refusal should hold.

usage: python3 Tools/StationModels/MakePngCorpus.py

Every image is made here, by arithmetic: none is third-party. The header is run through clang-format-18 when it is
found, so that the checkers pass it as written.
"""

import shutil
import struct
import subprocess
import sys
import zlib
from pathlib import Path

ROOT = Path(__file__).resolve().parents[2]
OUT = ROOT / 'Tests' / 'NeuronClientTests' / 'PngCorpus.h'
SIGNATURE = b'\x89PNG\r\n\x1a\n'


def Chunk(_type, _data, _crc=None):
  crc = zlib.crc32(_type + _data) & 0xFFFFFFFF if _crc is None else _crc
  return struct.pack('>I', len(_data)) + _type + _data + struct.pack('>I', crc)


def Header(_width, _height, _depth, _color, _interlace=0):
  return Chunk(b'IHDR', struct.pack('>IIBBBBB', _width, _height, _depth, _color, 0, 0, _interlace))


def Paeth(_a, _b, _c):
  p = _a + _b - _c
  pa, pb, pc = abs(p - _a), abs(p - _b), abs(p - _c)
  return _a if pa <= pb and pa <= pc else (_b if pb <= pc else _c)


def Filter(_rows, _step, _filters):
  """The rows, each filtered by its filter in turn of _filters, as PNG lays them: a filter byte, then the row."""
  out = bytearray()
  previous = bytes(len(_rows[0]))
  for at, row in enumerate(_rows):
    kind = _filters[at % len(_filters)]
    out.append(kind)
    for x, value in enumerate(row):
      a = row[x - _step] if x >= _step else 0
      b = previous[x]
      c = previous[x - _step] if x >= _step else 0
      predictor = (0, a, b, (a + b) // 2, Paeth(a, b, c))[kind]
      out.append((value - predictor) & 0xFF)
    previous = row
  return bytes(out)


def Png(_width, _height, _depth, _color, _rows, _step, _level=9, _filters=(0, 1, 2, 3, 4), _extra=b'', _parts=1):
  stream = zlib.compress(Filter(_rows, _step, _filters), _level)
  size = -(-len(stream) // _parts)
  idats = b''.join(Chunk(b'IDAT', stream[at:at + size]) for at in range(0, len(stream), size))
  return SIGNATURE + Header(_width, _height, _depth, _color) + _extra + idats + Chunk(b'IEND', b'')


def Wide(_value):
  return (_value + 128) // 257


CASES = []


def Good(_name, _width, _height, _png, _rgba):
  assert len(_rgba) == _width * _height * 4
  CASES.append((_name, _png, _width, _height, bytes(_rgba), None))


def Bad(_name, _png, _words):
  CASES.append((_name, _png, 0, 0, b'', _words))


def Make():
  # 8-bit grey, grey and alpha, RGB and RGBA, every filter.
  grey = [[(x * 37 + y * 91) % 256 for x in range(4)] for y in range(5)]
  Good('gray8', 4, 5, Png(4, 5, 8, 0, [bytes(r) for r in grey], 1), [v for r in grey for g in r for v in (g, g, g, 255)])
  ga = [[((x * 50 + y) % 256, (x * 17 + y * 70) % 256) for x in range(3)] for y in range(3)]
  Good('grayAlpha8', 3, 3, Png(3, 3, 8, 4, [bytes(v for p in r for v in p) for r in ga], 2),
       [v for r in ga for g, a in r for v in (g, g, g, a)])
  rgb = [[((x * 40 + y * 3) % 256, (x * 7 + 200) % 256, (y * 60 + x) % 256) for x in range(5)] for y in range(6)]
  Good('rgb8', 5, 6, Png(5, 6, 8, 2, [bytes(v for p in r for v in p) for r in rgb], 3),
       [v for r in rgb for p in r for v in (*p, 255)])
  # A larger RGBA image, its stream in dynamic codes, split over three IDAT chunks.
  big = [[((x * 8) % 256, (y * 8) % 256, (x * y) % 256, (255 - x - y) % 256) for x in range(32)] for y in range(32)]
  Good('rgba8', 32, 32, Png(32, 32, 8, 6, [bytes(v for p in r for v in p) for r in big], 4, _parts=3),
       [v for r in big for p in r for v in p])
  Good('rgba8Stored', 32, 32, Png(32, 32, 8, 6, [bytes(v for p in r for v in p) for r in big], 4, _level=0, _filters=(0,)),
       [v for r in big for p in r for v in p])
  # 16 bits, taken down to 8 by rounding.
  samples = [0x0000, 0x0080, 0x0081, 0x7F7F, 0x7F80, 0x8000, 0xFEFF, 0xFFFF]
  grey16 = [[samples[(x + y * 3) % 8] for x in range(3)] for y in range(2)]
  Good('gray16', 3, 2, Png(3, 2, 16, 0, [b''.join(struct.pack('>H', v) for v in r) for r in grey16], 2),
       [w for r in grey16 for g in r for w in (Wide(g), Wide(g), Wide(g), 255)])
  ga16 = [[(samples[x], samples[7 - x]) for x in range(4)]]
  Good('grayAlpha16', 4, 1, Png(4, 1, 16, 4, [b''.join(struct.pack('>HH', *p) for p in r) for r in ga16], 4),
       [w for r in ga16 for g, a in r for w in (Wide(g), Wide(g), Wide(g), Wide(a))])
  rgb16 = [[(samples[x], samples[(x + 2) % 8], samples[(x + 5) % 8]) for x in range(3)] for _ in range(2)]
  Good('rgb16', 3, 2, Png(3, 2, 16, 2, [b''.join(struct.pack('>HHH', *p) for p in r) for r in rgb16], 6),
       [w for r in rgb16 for p in r for w in (*map(Wide, p), 255)])
  rgba16 = [[(samples[x], samples[(x + 1) % 8], samples[(x + 3) % 8], samples[(x + 6) % 8]) for x in range(2)] for _ in range(3)]
  Good('rgba16', 2, 3, Png(2, 3, 16, 6, [b''.join(struct.pack('>HHHH', *p) for p in r) for r in rgba16], 8),
       [w for r in rgba16 for p in r for w in map(Wide, p)])
  # Palette images of 8, 4, 2 and 1 bits, a row padded to a byte; the first has a tRNS alpha for three entries.
  palette = [(255, 0, 0), (0, 255, 0), (0, 0, 255), (10, 20, 30), (200, 100, 50)]
  alpha = [0, 128, 255]
  plte = Chunk(b'PLTE', bytes(v for p in palette for v in p))
  trns = Chunk(b'tRNS', bytes(alpha))

  def Entry(_index, _alpha=True):
    a = alpha[_index] if _alpha and _index < len(alpha) else 255
    return (*palette[_index], a)

  def Packed(_indices, _depth):
    out = bytearray()
    bits = 0
    held = 0
    for index in _indices:
      bits = (bits << _depth) | index
      held += _depth
      if held == 8:
        out.append(bits)
        bits = held = 0
    if held:
      out.append(bits << (8 - held))
    return bytes(out)

  for depth, width, height in ((8, 4, 4), (4, 5, 2), (2, 3, 3), (1, 9, 2)):
    count = min(len(palette), 1 << depth)
    indices = [[(x * 3 + y) % count for x in range(width)] for y in range(height)]
    withAlpha = depth == 8
    Good(f'palette{depth}', width, height,
         Png(width, height, depth, 3, [Packed(r, depth) for r in indices], 1, _extra=plte + (trns if withAlpha else b'')),
         [v for r in indices for i in r for v in Entry(i, withAlpha)])

  # Bad on purpose.
  rgbaRows = [bytes(v for p in r for v in p) for r in big]
  good = Png(32, 32, 8, 6, rgbaRows, 4)
  crc = bytearray(good)
  crc[8 + 4 + 4 + 13] ^= 0xFF  # the IHDR chunk's CRC
  Bad('badCrc', bytes(crc), 'CRC')
  Bad('interlaced', SIGNATURE + Header(4, 4, 8, 6, 1) + Chunk(b'IDAT', zlib.compress(bytes(4 * 17))) + Chunk(b'IEND', b''),
      'interlaced')
  Bad('truncated', good[:len(good) // 2], 'past the end')
  Bad('noSignature', b'GIF89a' + good[6:], 'signature')
  stream = bytearray(zlib.compress(Filter(rgbaRows, 4, (0,)), 9))
  stream[-1] ^= 0x01
  Bad('badAdler', SIGNATURE + Header(32, 32, 8, 6) + Chunk(b'IDAT', bytes(stream)) + Chunk(b'IEND', b''), 'Adler-32')
  Bad('farDistance', SIGNATURE + Header(4, 1, 8, 0) + Chunk(b'IDAT', FarDistance()) + Chunk(b'IEND', b''), 'distance back')
  Bad('paletteIndex', Png(2, 1, 8, 3, [bytes([0, 9])], 1, _extra=plte), 'palette entry')
  Bad('criticalChunk', SIGNATURE + Header(1, 1, 8, 0) + Chunk(b'ABCD', b'x') + Chunk(b'IDAT', zlib.compress(b'\x00\x00')) +
      Chunk(b'IEND', b''), 'critical chunk')
  Bad('badFilter', SIGNATURE + Header(1, 1, 8, 0) + Chunk(b'IDAT', zlib.compress(b'\x07\x00')) + Chunk(b'IEND', b''), 'filter')
  Bad('grayFourBits', SIGNATURE + Header(2, 1, 4, 0) + Chunk(b'IDAT', zlib.compress(b'\x00\x00')) + Chunk(b'IEND', b''), 'bits')
  Bad('noEnd', good[:-12], 'IEND')
  Bad('shortStream', SIGNATURE + Header(4, 4, 8, 0) + Chunk(b'IDAT', zlib.compress(bytes(5 * 3))) + Chunk(b'IEND', b''), 'needs')


def FarDistance():
  """A zlib stream of one fixed block: a literal, then a match 5 back when one byte has been written."""
  bits = []

  def Put(_value, _count):
    bits.extend((_value >> at) & 1 for at in range(_count))

  def Code(_code, _length):
    bits.extend((_code >> (_length - 1 - at)) & 1 for at in range(_length))

  Put(1, 1)
  Put(1, 2)
  Code(0x30 + 0, 8)  # the literal 0
  Code(1, 7)         # length 3 (symbol 257)
  Code(4, 5)         # distance 5 (code 4), its one extra bit 0
  Put(0, 1)
  Code(0, 7)         # the end of the block
  data = bytearray()
  for at in range(0, len(bits), 8):
    data.append(sum(bit << shift for shift, bit in enumerate(bits[at:at + 8])))
  return b'\x78\x01' + bytes(data) + struct.pack('>I', 1)


def Array(_name, _bytes):
  lines = [f'inline constexpr std::array<std::uint8_t, {len(_bytes)}> {_name} = {{']
  for at in range(0, len(_bytes), 20):
    lines.append('  ' + ', '.join(f'0x{b:02x}' for b in _bytes[at:at + 20]) + ',')
  lines.append('};')
  return '\n'.join(lines)


def Write():
  parts = ['#pragma once', '',
           '// Written by Tools/StationModels/MakePngCorpus.py from PNG files it makes with Python\'s zlib: do not edit it by hand,',
           '// run the script. Each case is a file and the 8-bit RGBA it reads as, or the words its refusal holds (ADR-079).', '',
           '#include <array>', '#include <cstdint>', '#include <span>', '#include <string_view>', '',
           'namespace NeuronClientTests::PngCorpus', '{', '',
           '/// One file of the corpus: what it reads as, or the words of its refusal when it is bad on purpose.',
           'struct Case', '{', '  std::string_view name;', '  std::span<const std::uint8_t> png;', '  std::uint32_t width = 0;',
           '  std::uint32_t height = 0;', '  std::span<const std::uint8_t> rgba;', '  std::string_view refusal; // empty for a good file',
           '};', '']
  entries = []
  for name, png, width, height, rgba, words in CASES:
    upper = ''.join(f'_{c}' if c.isupper() else c.upper() for c in name).lstrip('_')
    parts.append(Array(f'{upper}_PNG', png))
    if words is None:
      parts.append(Array(f'{upper}_RGBA', rgba))
      entries.append(f'  Case{{"{name}", {upper}_PNG, {width}, {height}, {upper}_RGBA, {{}}}},')
    else:
      entries.append(f'  Case{{"{name}", {upper}_PNG, 0, 0, {{}}, "{words}"}},')
    parts.append('')
  parts.append(f'inline const std::array<Case, {len(CASES)}> CASES = {{{{')
  parts.extend(entries)
  parts += ['}};', '', '} // namespace NeuronClientTests::PngCorpus', '']
  OUT.write_bytes('\r\n'.join(parts).encode('utf-8'))
  formatter = shutil.which('clang-format-18') or shutil.which('clang-format')
  if formatter:
    subprocess.run([formatter, '-i', str(OUT)], check=True)
    # C++ is CRLF (AGENTS.md); the formatter keeps what it is given or not, so it is said again.
    OUT.write_bytes(OUT.read_bytes().replace(b'\r\n', b'\n').replace(b'\n', b'\r\n'))
  print(f'Wrote {len(CASES)} cases to {OUT.relative_to(ROOT).as_posix()}.')


if __name__ == '__main__':
  Make()
  Write()
  sys.exit(0)
