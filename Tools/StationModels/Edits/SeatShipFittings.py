#!/usr/bin/env python3
"""The seat's ship's fittings, by the owner's request of 20 December 2026 on the arrival's close shot of its engine.

usage: python3 Tools/StationModels/Edits/SeatShipFittings.py --write

A record of one edit and not a generator. The film's sixth and ninth shots hold the ship's stern from 27 to 34 m, and
its tanks, skirt and bell were bare turned forms there. The owner asked for what an engineered ship carries. This lays
it into GameData/Models/SeatShip.glb, and takes nothing out:

- on each side tank, two retaining bands in `truss` round the barrel, over its two struts, each with a tensioner in
  `panel`; and from each band two tie rods in `truss` to the body, a lug in `panel` at either end, so that a tank hangs
  from a triangle at each strut and not from the strut alone;
- from each tank's after dome, a fuel line 0.22 m across in `truss`, out of a boss, through a valve and two flanges in
  `panel`, to the engine's block; and along each tank's belly side a pressurant line 0.1 m across, on three saddles;
- round the bell's neck, a coolant manifold 0.2 m thick in `panel`, and from it two lines 0.13 m across, a supply and a
  return, forward over the skirt to the root of each radiator;
- down the bell's outer wall, 24 ribs in `truss` from the neck to the lip, 0.04 m proud at the neck and 0.10 m at the
  lip, where they stand as gussets, under the three hoops and through them;
- on the aft skirt, the twelve faces round the engine's block, two insulation panels a face in `panel`, 0.05 m proud,
  the skirt's own pale faces left as the frame between them;
- the sheet's lettered tiles as its markings: its caution hatch on the flat end of each tank's after dome, its thermal
  grille on four of the skirt's panels, and its access line on each tank's belly side.

No vertex of the ship as it was moves. Nothing in `hull` is laid aft of the skirt, and nothing near the axis aft of it
looks at the axis, so MakeExhaust.py measures the bell it measured and Exhaust.glb and Plume.glb do not change. The
ship's box does not change either. The pipes, the rods and the manifold lie on a blank spot of the sheet, off its plain
tile, so that the shader's plating (D365) does not run its courses across a form 0.2 m thick.

Run on the file as SeatShipHull.py and RadiatorSlats.py left it; it refuses another. It needs numpy and no Blender.
"""

import math
import sys
from pathlib import Path

import numpy as np

sys.path.insert(0, str(Path(__file__).resolve().parent))

from Glb import Glb, Primitive  # noqa: E402
from Lettering import Mirrored  # noqa: E402
from Raider import Normals, OnThePlainTile  # noqa: E402
from SeatShipBell import NECK, PART, WALL_FROM, Append, OuterRadius  # noqa: E402

# The file as this edit finds it: its triangles by material.
BEFORE = {'hull': 1424, 'panel': 1364, 'glass': 16, 'lamp': 10, 'truss': 2360, 'accent': 98}

# A tank, to starboard; the other is its mirror in x. Its axis, its barrel and its after dome, from SeatShipTanks.py's
# profile moved 3.5 m aft by SeatShipHull.py; its two struts' middles along the ship.
TANK_AXIS = (3.668, -0.3897)
TANK_RADIUS = 1.2855
TANK_SIDES = 32
DOME_FROM = (7.65, 1.2855)
DOME_TO = (8.38, 0.837)
TANK_END = 8.65
TANK_END_RADIUS = 0.4885
STRUTS = (2.75, 7.49)
# The body, twelve flat faces, the middle of one toward +x; and the aft skirt between its two rings, (z, the radius of
# its corners).
BODY_FACE_METERS = 1.874
SKIRT_FROM = (9.0, 1.75)
SKIRT_TO = (10.52, 1.248)
BLOCK_RADIUS = 1.205
# The radiators' roots, in `accent`, stand on the roof and under the belly: their after face, and how far up it the
# coolant enters.
ROOT_AFT = 9.075
ROOT_ENTRY = 2.5

# The sheet: four tiles a side, a tile laid from 0.04 to 0.96 of itself as the seed's are (Decals.py), and a spot of
# its second tile that is blank in the colour and flat in the relief, where a face is drawn without the plating.
INSET = 0.04
BLANK = (0.30, 0.04)
ACCESS_LINE = (1, 0)
THERMAL_GRILLE = (2, 0)
CAUTION_HATCH = (1, 1)

BAND_WIDTH = 0.26
BAND_PROUD = 0.04
ROD_RADIUS = 0.055
FUEL_RADIUS = 0.11
PRESSURANT_RADIUS = 0.05
COOLANT_RADIUS = 0.065
MANIFOLD_AT = 11.78
MANIFOLD_RADIUS = 0.10
RIBS = 24
RIB_WIDTH = 0.06
RIB_FROM = (12.2, 0.04)   # (z, how far proud of the wall)
RIB_TO = (14.93, 0.10)
BLANKET_PROUD = 0.05


def Unit(_vector):
  vector = np.asarray(_vector, dtype=np.float64)
  return vector / np.linalg.norm(vector)


def Across(_along):
  """Two unit vectors square to _along and to each other."""
  along = Unit(_along)
  first = np.cross(along, [0.0, 1.0, 0.0] if abs(along[1]) < 0.9 else [1.0, 0.0, 0.0])
  first /= np.linalg.norm(first)
  return first, np.cross(along, first)


class Laid:
  """What the edit lays in, a piece at a time: its material, how it is mapped ('plain', on the plain tile and plated;
  'bare', on the sheet's blank spot; 'tile', with its own coordinates), its positions, its normals and its corners in
  threes, and for a tiled piece its coordinates on the sheet and its tangents."""

  def __init__(self):
    self.pieces = []

  def Add(self, _material, _mapping, _positions, _normals, _triangles, _uv=None, _tangent=None):
    self.pieces.append((_material, _mapping, np.asarray(_positions, dtype=np.float64), np.asarray(_normals, dtype=np.float64),
                        np.asarray(_triangles, dtype=np.int64).reshape(-1, 3), None if _uv is None else np.asarray(_uv, dtype=np.float64),
                        None if _tangent is None else np.asarray(_tangent, dtype=np.float64)))

  def Quad(self, _material, _mapping, _corners, _normal):
    """A flat face of four corners in order round it, looking along _normal."""
    self.Add(_material, _mapping, _corners, [_normal] * 4, [(0, 1, 2), (0, 2, 3)])

  def Tile(self, _material, _corners, _normals, _tile, _down=(0.0, 1.0)):
    """A face that shows a tile, or the strip of it between two shares down it: its corners from the top left round by
    the right as the face is seen, so u runs to the right and v down (Lettering.py)."""
    u = [(_tile[0] + INSET) / 4.0, (_tile[0] + 1.0 - INSET) / 4.0]
    v = [(_tile[1] + INSET + (1.0 - 2.0 * INSET) * share) / 4.0 for share in _down]
    corners = np.asarray(_corners, dtype=np.float64)
    right = Unit(corners[1] - corners[0])
    self.Add(_material, 'tile', corners, _normals, [(0, 1, 2), (0, 2, 3)], [(u[0], v[0]), (u[1], v[0]), (u[1], v[1]), (u[0], v[1])],
             [np.append(right, -1.0)] * 4)

  def Box(self, _material, _mapping, _middle, _axes, _halves, _without=()):
    """A box about _middle, its three axes unit vectors and its half sizes along them; _without names faces to leave
    out, as (axis, sign), where they would lie inside what the box stands on."""
    middle = np.asarray(_middle, dtype=np.float64)
    axes = [Unit(axis) for axis in _axes]
    for axis in range(3):
      for sign in (1.0, -1.0):
        if (axis, sign) in _without:
          continue
        first, second = axes[(axis + 1) % 3] * _halves[(axis + 1) % 3], axes[(axis + 2) % 3] * _halves[(axis + 2) % 3]
        at = middle + axes[axis] * (sign * _halves[axis])
        self.Quad(_material, _mapping, [at - first - second, at + first - second, at + first + second, at - first + second], axes[axis] * sign)

  def Turned(self, _material, _mapping, _origin, _along, _profile, _sides, _arc=(0.0, 2.0 * math.pi), _smooth=False):
    """A form turned about the line from _origin along _along: _profile is (how far along, radius) from one end of its
    outline to the other, its outside to the left of the way it runs. Each band is flat along itself, or with _smooth
    the outline's corners are rounded; round the axis it is smooth."""
    origin = np.asarray(_origin, dtype=np.float64)
    along = Unit(_along)
    first, second = Across(along)
    angle = _arc[0] + (_arc[1] - _arc[0]) * np.arange(_sides + 1) / _sides
    around = np.outer(np.cos(angle), first) + np.outer(np.sin(angle), second)
    facing = []
    for (fromAt, fromRadius), (toAt, toRadius) in zip(_profile, _profile[1:]):
      length = math.hypot(toAt - fromAt, toRadius - fromRadius)
      facing.append(((fromRadius - toRadius) / length, (toAt - fromAt) / length))  # (along the axis, along the radius)
    for band, ((fromAt, fromRadius), (toAt, toRadius)) in enumerate(zip(_profile, _profile[1:])):
      ends = []
      for end, (at, radius) in enumerate(((fromAt, fromRadius), (toAt, toRadius))):
        own = np.array(facing[band])
        if _smooth:
          other = band - 1 if end == 0 else band + 1
          if 0 <= other < len(facing):
            own = Unit(own + np.array(facing[other]))
        ends.append((origin + along * at + around * radius, np.outer(np.ones(len(angle)), along) * own[0] + around * own[1]))
      count = len(angle)
      triangles = []
      for column in range(_sides):
        triangles += [(column, column + 1, count + column + 1), (column, count + column + 1, count + column)]
      self.Add(_material, _mapping, np.concatenate([ends[0][0], ends[1][0]]), np.concatenate([ends[0][1], ends[1][1]]), triangles)

  def Tube(self, _material, _mapping, _path, _radius, _sides, _bend=0.0, _steps=3):
    """A pipe along _path, its corners rounded to _bend where there is room, its ends open: they stand inside what the
    pipe runs between."""
    path = [np.asarray(point, dtype=np.float64) for point in _path]
    line = [path[0]]
    for before, corner, after in zip(path, path[1:], path[2:]):
      toBefore, toAfter = before - corner, after - corner
      reach = min(_bend, 0.45 * np.linalg.norm(toBefore), 0.45 * np.linalg.norm(toAfter))
      if reach < 1e-6:
        line.append(corner)
        continue
      start, end = corner + Unit(toBefore) * reach, corner + Unit(toAfter) * reach
      for step in range(_steps + 1):
        share = step / _steps
        line.append((1.0 - share) ** 2 * start + 2.0 * share * (1.0 - share) * corner + share ** 2 * end)
    line.append(path[-1])
    line = np.array(line)
    # A frame carried along the line without twist.
    heading = [Unit(line[min(index + 1, len(line) - 1)] - line[max(index - 1, 0)]) for index in range(len(line))]
    side = Across(heading[0])[0]
    rings, normals = [], []
    angle = 2.0 * math.pi * np.arange(_sides + 1) / _sides
    for at, along in zip(line, heading):
      side = Unit(side - along * (side @ along))
      other = np.cross(along, side)
      around = np.outer(np.cos(angle), side) + np.outer(np.sin(angle), other)
      rings.append(at + around * _radius)
      normals.append(around)
    count = _sides + 1
    triangles = []
    for ring in range(len(line) - 1):
      for column in range(_sides):
        a, b = ring * count + column, (ring + 1) * count + column
        triangles += [(a, a + 1, b + 1), (a, b + 1, b)]
    self.Add(_material, _mapping, np.concatenate(rings), np.concatenate(normals), triangles)

  def Mirrored(self):
    """Everything laid so far, again on the other side of the ship. A lettered tile is never laid before this."""
    flip = np.array([-1.0, 1.0, 1.0])
    for material, mapping, positions, normals, triangles, _, _ in list(self.pieces):
      assert mapping != 'tile', 'a tile mirrored would read in a mirror'
      self.Add(material, mapping, positions * flip, normals * flip, triangles)

  def Into(self, _primitives):
    """Appends every piece to the file's primitives, each triangle wound the way its first corner's normal looks."""
    for material, mapping, position, normal, index, uv, tangent in self.pieces:
      target = _primitives[material]
      normal = normal / np.linalg.norm(normal, axis=1, keepdims=True)
      index = index.copy()
      corners = position[index]
      facing = np.einsum('ij,ij->i', np.cross(corners[:, 1] - corners[:, 0], corners[:, 2] - corners[:, 0]), normal[index[:, 0]])
      assert (np.abs(facing) > 1e-12).all(), f'{material}, {mapping}: a face of no area'
      index[facing < 0.0] = index[facing < 0.0][:, ::-1]
      piece = Primitive(target.material, {'POSITION': position.astype(np.float32), 'NORMAL': normal.astype(np.float32)}, index.reshape(-1).astype(np.uint32))
      if 'TEXCOORD_0' in target.attributes:
        if mapping == 'plain':
          OnThePlainTile(piece)
        elif mapping == 'bare':
          along = np.cross(normal, np.where(np.abs(normal[:, 1:2]) < 0.9, [[0.0, 1.0, 0.0]], [[1.0, 0.0, 0.0]]))
          along /= np.linalg.norm(along, axis=1, keepdims=True)
          piece.attributes['TEXCOORD_0'] = np.tile(np.array(BLANK, dtype=np.float32), (len(position), 1))
          piece.attributes['TANGENT'] = np.concatenate([along, np.ones((len(along), 1))], axis=1).astype(np.float32)
        else:
          piece.attributes['TEXCOORD_0'] = uv.astype(np.float32)
          piece.attributes['TANGENT'] = tangent.astype(np.float32)
      Append(target, piece.attributes, piece.indices)


def OnTank(_degrees, _z, _radius=TANK_RADIUS):
  """A point of the starboard tank: round its axis from +x toward +y, along the ship, out from its axis."""
  angle = math.radians(_degrees)
  return np.array([TANK_AXIS[0] + _radius * math.cos(angle), TANK_AXIS[1] + _radius * math.sin(angle), _z])


def OutOfTank(_degrees):
  angle = math.radians(_degrees)
  return np.array([math.cos(angle), math.sin(angle), 0.0])


def Tanks(_laid):
  """The starboard tank's bands, tensioners, tie rods and lugs, and its two lines."""
  axis = (TANK_AXIS[0], TANK_AXIS[1], 0.0)
  for strut, rake in zip(STRUTS, (0.55, -0.55)):
    # The band: a chamfered strap over the strut, sunk a centimetre into the barrel so that no edge shows under it.
    low, high = strut - 0.5 * BAND_WIDTH, strut + 0.5 * BAND_WIDTH
    sunk, top = TANK_RADIUS - 0.01, TANK_RADIUS + BAND_PROUD
    _laid.Turned('truss', 'bare', axis, (0.0, 0.0, 1.0), [(low, sunk), (low + 0.03, top), (high - 0.03, top), (high, sunk)], TANK_SIDES, _smooth=True)
    # Its tensioner, outboard and toward the roof, where a hand reaches it from the roof's trench.
    out = OutOfTank(40.0)
    _laid.Box('panel', 'bare', OnTank(40.0, strut, top + 0.04), (out, np.cross([0.0, 0.0, 1.0], out), (0.0, 0.0, 1.0)), (0.05, 0.16, 0.19), _without=((0, -1.0),))
    # Two tie rods from the band to the body, above the strut and below it, raked along the ship: a lug at either end.
    for degrees, face in ((125.0, 30.0), (235.0, -30.0)):
      out = OutOfTank(degrees)
      onBand = OnTank(degrees, strut, top + 0.05)
      _laid.Box('panel', 'bare', OnTank(degrees, strut, top + 0.03), (out, np.cross([0.0, 0.0, 1.0], out), (0.0, 0.0, 1.0)), (0.07, 0.11, 0.10), _without=((0, -1.0),))
      away = np.array([math.cos(math.radians(face)), math.sin(math.radians(face)), 0.0])
      onBody = away * (BODY_FACE_METERS + 0.05) + np.array([0.0, 0.0, strut + rake])
      _laid.Box('panel', 'bare', away * (BODY_FACE_METERS + 0.03) + np.array([0.0, 0.0, strut + rake]), (away, np.cross([0.0, 0.0, 1.0], away), (0.0, 0.0, 1.0)),
                (0.07, 0.12, 0.12), _without=((0, -1.0),))
      _laid.Tube('truss', 'bare', [onBand, onBody], ROD_RADIUS, 6)

  # The fuel line: out of a boss on the after dome's inboard side, square to the dome, round to the engine's block.
  slope = Unit([DOME_TO[0] - DOME_FROM[0], DOME_TO[1] - DOME_FROM[1]])
  outward = OutOfTank(180.0) * slope[0] + np.array([0.0, 0.0, -slope[1]])
  share = 0.55
  onDome = OnTank(180.0, DOME_FROM[0] + (DOME_TO[0] - DOME_FROM[0]) * share, DOME_FROM[1] + (DOME_TO[1] - DOME_FROM[1]) * share)
  _laid.Turned('panel', 'bare', onDome, outward, [(-0.08, 0.19), (0.10, 0.19), (0.10, FUEL_RADIUS)], 8)
  path = [onDome + outward * 0.05, onDome + outward * 0.42, np.array([2.05, TANK_AXIS[1], 9.35]), np.array([1.72, TANK_AXIS[1], 10.45]),
          np.array([1.0, TANK_AXIS[1], 10.98])]
  _laid.Tube('truss', 'bare', path, FUEL_RADIUS, 8, _bend=0.3)
  run = Unit(path[3] - path[2])
  valve = 0.5 * (path[2] + path[3])
  _laid.Turned('panel', 'bare', valve, run, [(-0.2, FUEL_RADIUS), (-0.2, 0.19), (0.2, 0.19), (0.2, FUEL_RADIUS)], 8)
  for at in (-0.36, 0.36):
    _laid.Turned('panel', 'bare', valve + run * at, run, [(-0.03, FUEL_RADIUS), (-0.03, 0.165), (0.03, 0.165), (0.03, FUEL_RADIUS)], 8)
  # The valve's actuator, toward the belly, where the film's close shots look from.
  _laid.Box('panel', 'bare', valve + np.array([0.0, -0.27, 0.0]), (np.cross([0.0, 1.0, 0.0], run), (0.0, -1.0, 0.0), run), (0.09, 0.10, 0.13), _without=((1, -1.0),))
  # And where it enters the block, a flange against the block's side.
  entry = path[4] - path[3]
  toBlock = path[3] + entry * ((path[3][0] - (BLOCK_RADIUS + 0.03)) / (path[3][0] - path[4][0]))
  _laid.Turned('panel', 'bare', toBlock, Unit(entry), [(-0.04, FUEL_RADIUS), (-0.04, 0.17), (0.06, 0.17)], 8)

  # The pressurant line: along the belly side, clear of the collars and the bands, into either dome.
  degrees = -112.0
  clear = TANK_RADIUS + 0.11
  path = [OnTank(degrees, 2.02, 1.02), OnTank(degrees, 2.2, clear), OnTank(degrees, 7.78, clear), OnTank(degrees, 7.95, 1.02)]
  _laid.Tube('truss', 'bare', path, PRESSURANT_RADIUS, 6, _bend=0.12, _steps=2)
  out = OutOfTank(degrees)
  for z in (3.75, 5.0, 6.25):
    _laid.Box('panel', 'bare', OnTank(degrees, z, TANK_RADIUS + 0.075), (out, np.cross([0.0, 0.0, 1.0], out), (0.0, 0.0, 1.0)), (0.09, 0.08, 0.06), _without=((0, -1.0),))


def ManifoldMiddle():
  """How far from the axis the manifold's middle stands: 0.05 m out of the neck's wall there."""
  return NECK[1] + (WALL_FROM[1] - NECK[1]) * (MANIFOLD_AT - NECK[0]) / (WALL_FROM[0] - NECK[0]) + 0.05


def CoolantLines(_laid):
  """The starboard line of each radiator's pair, from the manifold forward over the skirt to the radiator's root."""
  for up in (1.0, -1.0):
    skirtAt = 9.8
    skirt = (SKIRT_TO[1] + (SKIRT_FROM[1] - SKIRT_TO[1]) * (SKIRT_TO[0] - skirtAt) / (SKIRT_TO[0] - SKIRT_FROM[0])) * math.cos(math.radians(15.0))
    path = [np.array([0.2, up * (ManifoldMiddle() + 0.02), MANIFOLD_AT]), np.array([0.2, up * (BLOCK_RADIUS + 0.13), 11.3]),
            np.array([0.2, up * (BLOCK_RADIUS + 0.13), 10.62]), np.array([0.2, up * (skirt + 0.22), skirtAt]), np.array([0.2, up * ROOT_ENTRY, 9.38]),
            np.array([0.2, up * ROOT_ENTRY, ROOT_AFT - 0.1])]
    _laid.Tube('truss', 'bare', path, COOLANT_RADIUS, 6, _bend=0.18, _steps=2)
    # A coupling where it enters the root.
    _laid.Turned('panel', 'bare', path[4] + (path[5] - path[4]) * 0.45, path[5] - path[4],
                 [(0.0, COOLANT_RADIUS), (0.0, 0.10), (0.09, 0.10), (0.09, COOLANT_RADIUS)], 8)


def Manifold(_laid):
  """The manifold round the bell's neck: its outer side only. What would lie in the bell's wall is left out, and no face
  of it looks at the axis."""
  outline = []
  for step in range(6):
    angle = math.radians(140.0 - 250.0 * step / 5)  # from its forward side, over its top, to its after side
    outline.append((MANIFOLD_AT - MANIFOLD_RADIUS * math.sin(angle), ManifoldMiddle() + MANIFOLD_RADIUS * math.cos(angle)))
  _laid.Turned('panel', 'bare', (0.0, 0.0, 0.0), (0.0, 0.0, 1.0), outline, 24, _smooth=True)


def Ribs(_laid):
  """The bell's ribs: each a strip down the outer wall, taller toward the lip, with its after end closed."""
  for rib in range(RIBS):
    angle = 2.0 * math.pi * (rib + 0.5) / RIBS
    out = np.array([math.cos(angle), math.sin(angle), 0.0])
    side = np.array([-math.sin(angle), math.cos(angle), 0.0])
    ends = []
    for z, proud in (RIB_FROM, RIB_TO):
      foot = out * (OuterRadius(z) - 0.01) + np.array([0.0, 0.0, z])
      ends.append((foot, foot + out * (proud + 0.01)))
    (footFrom, topFrom), (footTo, topTo) = ends
    half = side * (0.5 * RIB_WIDTH)
    top = Unit(np.cross(side, topTo - topFrom))
    _laid.Quad('truss', 'bare', [topFrom - half, topFrom + half, topTo + half, topTo - half], top if top @ out > 0.0 else -top)
    for sign in (1.0, -1.0):
      _laid.Quad('truss', 'bare', [footFrom + half * sign, topFrom + half * sign, topTo + half * sign, footTo + half * sign], side * sign)
    _laid.Quad('truss', 'bare', [footTo - half, footTo + half, topTo + half, topTo - half], (0.0, 0.0, 1.0))


def Blankets(_laid):
  """The skirt's insulation: two panels a face, and on the four faces either side of the roof's and the belly's the
  after panel's top is the sheet's thermal grille."""
  for face in range(12):
    angle = math.radians(30.0 * face)
    out = np.array([math.cos(angle), math.sin(angle), 0.0])
    side = np.array([-math.sin(angle), math.cos(angle), 0.0])

    def At(_along, _across):
      """A point of the face: 0 to 1 from its forward edge to its after one, -1 to 1 across it."""
      z = SKIRT_FROM[0] + (SKIRT_TO[0] - SKIRT_FROM[0]) * _along
      radius = SKIRT_FROM[1] + (SKIRT_TO[1] - SKIRT_FROM[1]) * _along
      return out * (radius * math.cos(math.radians(15.0))) + side * (_across * radius * math.sin(math.radians(15.0))) + np.array([0.0, 0.0, z])

    normal = Unit(np.cross(At(0.0, 1.0) - At(0.0, -1.0), At(1.0, 0.0) - At(0.0, 0.0)))
    normal = normal if normal @ out > 0.0 else -normal
    grilled = face % 6 in (2, 4)
    for panel, (fromAlong, toAlong) in enumerate(((0.06, 0.485), (0.515, 0.94))):
      low = [At(fromAlong, -0.84), At(fromAlong, 0.84), At(toAlong, 0.84), At(toAlong, -0.84)]
      high = [corner + normal * BLANKET_PROUD for corner in low]
      if grilled and panel == 1:
        # Seen from outside with the ship's nose up, so that from astern the tile's foot, where its letters are, is
        # the nearer edge: the forward edge is the tile's top, and the viewer's right is across the face.
        right = np.cross(-normal, Unit(At(0.0, 0.0) - At(1.0, 0.0)))
        left, other = (0, 1) if (high[0] - high[1]) @ right < 0.0 else (1, 0)
        _laid.Tile('hull', [high[left], high[other], high[3 - other], high[3 - left]], [normal] * 4, THERMAL_GRILLE)
      else:
        _laid.Quad('panel', 'plain', high, normal)
      for first, second in ((0, 1), (1, 2), (2, 3), (3, 0)):
        edge = Unit(np.cross(high[second] - high[first], normal))
        middle = 0.25 * (low[0] + low[1] + low[2] + low[3])
        edge = edge if edge @ (0.5 * (low[first] + low[second]) - middle) > 0.0 else -edge
        _laid.Quad('panel', 'bare', [low[first], low[second], high[second], high[first]], edge)


def Markings(_laid):
  """The lettered tiles on the tanks, each the right way round as it is seen."""
  for side in (1.0, -1.0):
    flip = np.array([side, 1.0, 1.0])
    # The caution hatch on the flat end of the after dome, a plate 0.05 m proud. The film's close shots see the stern
    # with the belly up, so the tile's top is toward the belly, and its right is then toward -x.
    middle = np.array([side * TANK_AXIS[0], TANK_AXIS[1], TANK_END])
    half = 0.33
    right, down, aft = np.array([-1.0, 0.0, 0.0]), np.array([0.0, 1.0, 0.0]), np.array([0.0, 0.0, 1.0])
    low = [middle - right * half - down * half, middle + right * half - down * half, middle + right * half + down * half, middle - right * half + down * half]
    high = [corner + aft * 0.05 for corner in low]
    _laid.Tile('hull', high, [aft] * 4, CAUTION_HATCH)
    for first, second in ((0, 1), (1, 2), (2, 3), (3, 0)):
      edge = Unit(np.cross(high[second] - high[first], aft))
      edge = edge if edge @ (0.5 * (low[first] + low[second]) - middle) > 0.0 else -edge
      _laid.Quad('hull', 'bare', [low[first], low[second], high[second], high[first]], edge)
    # The access line on the belly side, away from the hull: a patch that follows the barrel, 0.02 m proud and a metre
    # square. Seen from outside, its top is toward the roof and its line runs along the ship.
    columns = 4
    step = 360.0 / TANK_SIDES
    fromDegrees = -78.75
    for column in range(columns):
      lower, upper = fromDegrees + column * step, fromDegrees + (column + 1) * step
      # The viewer's right is toward the nose on the starboard tank and toward the tail on the port one.
      onLeft, onRight = (5.45, 4.45) if side > 0.0 else (4.45, 5.45)
      at = [(upper, onLeft), (upper, onRight), (lower, onRight), (lower, onLeft)]
      _laid.Tile('hull', [OnTank(degrees, z, TANK_RADIUS + 0.02) * flip for degrees, z in at], [OutOfTank(degrees) * flip for degrees, _ in at], ACCESS_LINE,
                 ((columns - 1 - column) / columns, (columns - column) / columns))


def Bell(_primitives, _hullAft):
  """What MakeExhaust.py measures the bell by, from the primitives: the narrowest radius of the faces near the axis aft
  of the hull that look at it, the deepest ring at that radius, the farthest aft, and the ring before it."""
  inner = []
  for primitive in _primitives.values():
    position = primitive.attributes['POSITION'].astype(np.float64)
    radius = np.hypot(position[:, 0], position[:, 1])
    toAxis = np.einsum('ij,ij->i', primitive.attributes['NORMAL'][:, :2].astype(np.float64), position[:, :2]) / np.maximum(radius, 1e-9)
    chosen = (position[:, 2] > _hullAft) & (radius < 2.2) & (radius > 1e-6) & (toAxis < -0.9)
    inner += [(round(float(z), 3), round(float(r), 3)) for z, r in zip(position[chosen, 2], radius[chosen])]
  narrowest = min(radius for _, radius in inner)
  throat = min(at for at in inner if at[1] == narrowest)
  exit = max(inner)
  return throat, exit, max(at for at in inner if at[0] < exit[0] - 1e-3)


def Main():
  if sys.argv[1:] != ['--write']:
    print(__doc__)
    return 2
  part = Glb(PART)
  names = [material['name'] for material in part.document['materials']]
  primitives = {names[primitive.material]: primitive for primitive in part.meshes[0]}
  found = {name: len(primitive.Triangles()) for name, primitive in primitives.items()}
  if found != BEFORE:
    print('SeatShip.glb is not the ship this edit fits: the edit has been made already, or the ship has been reshaped.')
    return 1
  before = sum(found.values())
  beforeVertices = sum(len(primitive.attributes['POSITION']) for primitive in primitives.values())
  low = np.min([primitive.attributes['POSITION'].min(axis=0) for primitive in primitives.values()], axis=0)
  high = np.max([primitive.attributes['POSITION'].max(axis=0) for primitive in primitives.values()], axis=0)
  hullAft = float(primitives['hull'].attributes['POSITION'][:, 2].max())

  bell = Bell(primitives, hullAft)

  laid = Laid()
  Tanks(laid)
  CoolantLines(laid)
  laid.Mirrored()
  Manifold(laid)
  Ribs(laid)
  Blankets(laid)
  Markings(laid)
  laid.Into(primitives)

  for name, primitive in primitives.items():
    corners = primitive.attributes['POSITION'][primitive.Triangles()]
    facing = np.einsum('ij,ij->i', np.cross(corners[:, 1] - corners[:, 0], corners[:, 2] - corners[:, 0]),
                       primitive.attributes['NORMAL'][primitive.Triangles()[:, 0]])
    assert (facing > 0.0).all(), f'{name}: every triangle winds the way its normal looks'
    if 'TEXCOORD_0' in primitive.attributes:
      assert not Mirrored(primitive)[0].any(), f'{name}: a lettered tile is mirrored'
  nowLow = np.min([primitive.attributes['POSITION'].min(axis=0) for primitive in primitives.values()], axis=0)
  nowHigh = np.max([primitive.attributes['POSITION'].max(axis=0) for primitive in primitives.values()], axis=0)
  assert (nowLow == low).all() and (nowHigh == high).all(), 'the ship keeps its box'
  assert float(primitives['hull'].attributes['POSITION'][:, 2].max()) == hullAft, 'nothing of hull is laid aft of the skirt'
  assert Bell(primitives, hullAft) == bell, 'MakeExhaust.py measures the bell it measured'
  part.Write(PART)

  after = sum(len(primitive.Triangles()) for primitive in primitives.values())
  afterVertices = sum(len(primitive.attributes['POSITION']) for primitive in primitives.values())
  print(f'SeatShip.glb: {before} triangles and {beforeVertices} vertices before, {after} and {afterVertices} after.')
  total = sum(float(Normals(primitive)[2].sum()) for primitive in primitives.values())
  for name, primitive in primitives.items():
    area = float(Normals(primitive)[2].sum())
    print(f'  {name}: {len(primitive.Triangles())} triangles, {area:.1f} m2, {area / total:.1%}')
  return 0


if __name__ == '__main__':
  sys.exit(Main())
