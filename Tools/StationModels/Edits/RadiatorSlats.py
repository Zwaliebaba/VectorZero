"""Every radiator board split into slats on a manifold, of the models review of 18 December 2026 (its backlog's H1).

usage: python3 Tools/StationModels/Edits/RadiatorSlats.py [--write]

A record of one edit and not a generator. The review asked that a radiator show what it is: slats on a manifold with a
feed, never a celled board on a mid-spar, which reads as a solar array. Its form, signed by three seats: a slat is
about 5 m of board, 0.25 m thick, 0.5 m from the next; the manifold is 0.6 m on the station and 0.35 m on ships; the
root block becomes the feed; the fin tile is lengthwise tubes with no cross lines. The owner chose pale (D366), so a
slat's broad faces stay in the material the board's were, `hull` (the Raider's `panel`, dark, D358).

A board is the two faces on the sheet's fin tile and the `panel` rim between them. Each is taken out and laid again
as slats across its manifold edge, as many as round((edge + 0.5) / 5.5), at least one, each the board's whole depth
away from the manifold. The leader's readings, where the review's sentence does not fit every board:
- On the Command core, the Command deck and the Keel the spar already runs along the boards' shared long edge: it is
  the manifold, and the rails on their far edges are the return. Nothing of them moves.
- Elsewhere the spar crosses the board's middle. It is taken out, and a new manifold lies along the board's root edge,
  where its block, the feed, meets the body: four slats on the Settler, two on the Habitat, the Freighter and the
  Survey ship.
- A board of one slat (the seat's ship, the Guard, the Trader, the Raider) has its manifold on its forward edge, as the
  review has it, run in to the body.
- The broad faces take one rib-free band of the fin tile, its rows 28 to 31, stretched along the slat: the tile's
  four columns become lengthwise tubes with no cross lines at any mip, and the sheet, shared by 25 files, is not
  repainted. Across the slat the tile is 5 m, or the slat's width when it is wider.

What it lays where nothing can see it, inside the body or a manifold, it takes out again by Enclosed.py's rule. Every
other number of a file is written back as it was read (Glb.py). Run on the files as they were before this
edit; it refuses another. It needs numpy and no Blender.
"""

import math
import sys
from pathlib import Path

import numpy as np

sys.path.insert(0, str(Path(__file__).resolve().parent))

from Enclosed import Corners, Enclosed  # noqa: E402
from Glb import Glb, Primitive  # noqa: E402
from Lettering import Mapping  # noqa: E402
from Raider import OnThePlainTile  # noqa: E402
from SeatShipBell import Append  # noqa: E402
from SeatShipHull import Shells  # noqa: E402

MODELS = Path(__file__).resolve().parents[3] / 'GameData' / 'Models'
FIN_TILE = 4
# A part: where its manifold is, and its boards.
SPAR, ROOT_SHIP, ROOT_STATION = 'spar', 'ship', 'station'
PARTS = {'CommandCore': (SPAR, 4), 'CommandDeck': (SPAR, 4), 'Keel': (SPAR, 4), 'HabitatRing': (ROOT_STATION, 2), 'Settler': (ROOT_SHIP, 4),
         'SurveyShip': (ROOT_SHIP, 2), 'Freighter': (ROOT_SHIP, 2), 'Trader': (ROOT_SHIP, 2), 'SeatShip': (ROOT_SHIP, 2),
         'GuardShip': (ROOT_SHIP, 4), 'Raider': (ROOT_SHIP, 2)}
SLAT = 5.0
GAP = 0.5
THICKNESS = 0.25
MANIFOLD = {ROOT_SHIP: 0.35, ROOT_STATION: 0.6}
MANIFOLD_SIDES = 12
MANIFOLD_PAST = 0.15  # beyond the board's ends
INTO_BODY = 0.1  # how far a forward manifold reaches into what it meets
REACH = 3.0  # the farthest a forward manifold looks for the body
# The fin tile's band with no rib, in the sheet's coordinates, and the tile's columns across a slat.
BAND = ((512 + 28.5) / 2048, (512 + 30.5) / 2048)
ACROSS = (0.01, 0.24)
SPAR_MOST = 42  # triangles of a crossing spar; a body's ring has more


def Unit(_vector):
  return _vector / np.linalg.norm(_vector)


class Board:
  """A board's frame: its middle plane's corner, its manifold edge (e, length E), its depth away from the manifold (d,
  length D) and its normal (n); and the box it fills, to find what is its own."""

  def __init__(self, _faces):
    corners = np.unique(np.round(_faces.reshape(-1, 3), 4), axis=0)
    self.middle = corners.mean(axis=0)
    first = _faces[0]
    normal = Unit(np.cross(first[1] - first[0], first[2] - first[0]))
    spread = corners - self.middle
    _, _, axes = np.linalg.svd(spread - np.outer(spread @ normal, normal))
    self.axes = [Unit(axes[0]), Unit(axes[1]), normal]
    along = spread @ np.array(self.axes).T
    self.low, self.high = along.min(axis=0), along.max(axis=0)

  def Local(self, _points):
    return (np.asarray(_points) - self.middle) @ np.array(self.axes).T

  def Inside(self, _points, _pad, _padNormal):
    local = self.Local(_points)
    pad = np.array([_pad, _pad, _padNormal])
    return ((local > self.low - pad) & (local < self.high + pad)).all(axis=-1)

  def Edge(self, _axis, _side):
    """The middle of the edge at _side (0 low, 1 high) of in-plane axis _axis, in the world."""
    at = 0.5 * (self.low + self.high)
    at[_axis] = (self.low, self.high)[_side][_axis]
    at[2] = 0.0
    return self.middle + at @ np.array(self.axes)

  def Frame(self, _edgeAxis, _rootSide, _startSide):
    """The slats' frame: its corner, e along the manifold from _startSide, d away from the manifold's side _rootSide."""
    depthAxis = 1 - _edgeAxis
    e = self.axes[_edgeAxis] * (1.0 if _startSide == 0 else -1.0)
    d = self.axes[depthAxis] * (1.0 if _rootSide == 0 else -1.0)
    corner = self.middle + np.array(self.axes).T @ np.where(np.arange(3) == _edgeAxis, (self.low, self.high)[_startSide],
                                                            np.where(np.arange(3) == depthAxis, (self.low, self.high)[_rootSide], 0.0))
    span = self.high - self.low
    return corner, e, d, span[_edgeAxis], span[depthAxis]


class Laid:
  """What is laid in, a material at a time: positions, normals, texture coordinates where the face has them."""

  def __init__(self):
    self.parts = {}

  def Quad(self, _material, _corners, _normal, _uv=None):
    positions, normals, uvs, indices = self.parts.setdefault(_material, ([], [], [], []))
    first = len(positions)
    corners = [np.asarray(corner, dtype=np.float64) for corner in _corners]
    for triangle in ((0, 1, 2), (0, 2, 3)):
      a, b, c = (corners[at] for at in triangle)
      indices.append([first + at for at in (triangle if np.cross(b - a, c - a) @ _normal > 0.0 else triangle[::-1])])
    positions += corners
    normals += [np.asarray(_normal, dtype=np.float64)] * 4
    uvs += list(_uv) if _uv is not None else [None] * 4

  def Fan(self, _material, _middle, _ring, _normal):
    positions, normals, uvs, indices = self.parts.setdefault(_material, ([], [], [], []))
    first = len(positions)
    positions += [np.asarray(_middle)] + [np.asarray(point) for point in _ring]
    normals += [np.asarray(_normal)] * (len(_ring) + 1)
    uvs += [None] * (len(_ring) + 1)
    for step in range(len(_ring)):
      a, b = first + 1 + step, first + 1 + (step + 1) % len(_ring)
      counter = np.cross(positions[a] - positions[first], positions[b] - positions[first]) @ _normal > 0.0
      indices.append([first, a, b] if counter else [first, b, a])

  def Pipe(self, _material, _from, _to, _diameter):
    """A closed cylinder of MANIFOLD_SIDES flat sides from _from to _to."""
    axis = Unit(np.asarray(_to) - np.asarray(_from))
    side = Unit(np.cross(axis, [0.0, 0.0, 1.0] if abs(axis[2]) < 0.9 else [1.0, 0.0, 0.0]))
    up = np.cross(axis, side)
    radius = _diameter / 2.0
    ring = [radius * (math.cos(2.0 * math.pi * step / MANIFOLD_SIDES) * side + math.sin(2.0 * math.pi * step / MANIFOLD_SIDES) * up)
            for step in range(MANIFOLD_SIDES)]
    for step in range(MANIFOLD_SIDES):
      a, b = ring[step], ring[(step + 1) % MANIFOLD_SIDES]
      self.Quad(_material, [_from + a, _from + b, _to + b, _to + a], Unit(a + b))
    self.Fan(_material, np.asarray(_from), [np.asarray(_from) + point for point in ring], -axis)
    self.Fan(_material, np.asarray(_to), [np.asarray(_to) + point for point in ring], axis)

  def Slat(self, _broad, _corner, _e, _d, _n, _from, _to, _depth, _withRoot):
    """A slat from _from to _to along e, the whole _depth along d, THICKNESS through n; its broad faces on the band."""
    half = THICKNESS / 2.0

    def At(_a, _b, _c):
      return _corner + _e * _a + _d * _b + _n * _c

    scale = (ACROSS[1] - ACROSS[0]) / max(_to - _from, SLAT)
    for sign in (-1.0, 1.0):
      corners = [At(_from, 0.0, sign * half), At(_to, 0.0, sign * half), At(_to, _depth, sign * half), At(_from, _depth, sign * half)]
      uv = [(ACROSS[0] + (along - _from) * scale, BAND[0] + deep / _depth * (BAND[1] - BAND[0]))
            for along, deep in ((_from, 0.0), (_to, 0.0), (_to, _depth), (_from, _depth))]
      self.Quad(_broad, corners, sign * _n, uv)
    for along, sign in ((_from, -1.0), (_to, 1.0)):
      self.Quad('panel', [At(along, 0.0, -half), At(along, _depth, -half), At(along, _depth, half), At(along, 0.0, half)], sign * _e)
    for deep, sign in (((_depth, 1.0),) + (((0.0, -1.0),) if _withRoot else ())):
      self.Quad('panel', [At(_from, deep, -half), At(_to, deep, -half), At(_to, deep, half), At(_from, deep, half)], sign * _d)


def Hit(_origin, _direction, _corners):
  """The nearest distance along a ray to any of the triangles _corners, or None (Moller and Trumbore)."""
  a, b, c = _corners[:, 0], _corners[:, 1], _corners[:, 2]
  edge1, edge2 = b - a, c - a
  p = np.cross(_direction, edge2)
  det = np.einsum('ij,ij->i', edge1, p)
  usable = np.abs(det) > 1e-12
  inverse = np.where(usable, 1.0 / np.where(usable, det, 1.0), 0.0)
  t0 = _origin - a
  u = np.einsum('ij,ij->i', t0, p) * inverse
  q = np.cross(t0, edge1)
  v = (q @ _direction) * inverse
  distance = np.einsum('ij,ij->i', edge2, q) * inverse
  found = usable & (u >= 0) & (v >= 0) & (u + v <= 1) & (distance > 1e-4)
  return float(distance[found].min()) if found.any() else None


def Edit(_name):
  kind, boardCount = PARTS[_name]
  part = Glb(MODELS / f'{_name}.glb')
  names = [material['name'] for material in part.document['materials']]
  primitives = {names[primitive.material]: primitive for primitive in part.meshes[0]}
  corners = {name: primitive.attributes['POSITION'][primitive.Triangles()].astype(np.float64) for name, primitive in primitives.items()}
  taken = {name: np.zeros(len(rows), dtype=bool) for name, rows in corners.items()}

  # The boards: a fin face is a shell of two triangles; a board is two such faces, parallel, over the same rectangle.
  faces = []
  for name in ('hull', 'panel'):
    mapped, _, _, _, tile, _ = Mapping(primitives[name])
    fin = np.flatnonzero(mapped & (tile == FIN_TILE))
    if not len(fin):
      continue
    roots = Shells(corners[name][fin].reshape(-1, 3), np.arange(3 * len(fin)).reshape(-1, 3))
    faces += [(name, fin[roots == root]) for root in np.unique(roots)]
  boards = []
  while faces:
    name, first = faces.pop(0)
    middle = corners[name][first].reshape(-1, 3).mean(axis=0)
    partner = min(range(len(faces)), key=lambda at: np.linalg.norm(corners[faces[at][0]][faces[at][1]].reshape(-1, 3).mean(axis=0) - middle))
    otherName, other = faces.pop(partner)
    if otherName != name or len(first) != 2 or len(other) != 2:
      sys.exit(f'{_name}.glb: a fin face that is not one of a board\'s two: it has been made, or the part is reshaped. Nothing is written.')
    board = Board(np.concatenate([corners[name][first], corners[name][other]]))
    board.material = name
    if not 0.2 < board.high[2] - board.low[2] < 0.6:
      sys.exit(f'{_name}.glb: a board {board.high[2] - board.low[2]:.2f} m thick: it has been made. Nothing is written.')
    taken[name][first] = taken[name][other] = True
    boards.append(board)
  if len(boards) != boardCount:
    sys.exit(f'{_name}.glb: {len(boards)} boards where {boardCount} were: it has been made, or the part is reshaped. Nothing is written.')

  laid = Laid()
  slats = []
  for board in boards:
    # The rim: the one panel shell wholly within the board.
    panel = corners['panel']
    roots = Shells(panel.reshape(-1, 3), np.arange(3 * len(panel)).reshape(-1, 3))
    within = board.Inside(panel, 0.15, 0.05).all(axis=1)
    rims = [root for root in np.unique(roots[within]) if within[roots == root].all() and (roots == root).sum() >= 30 and not taken['panel'][roots == root].any()]
    if board.material == 'panel':
      rims = [root for root in np.unique(roots[within]) if taken['panel'][roots == root].any()]
    if len(rims) != 1:
      sys.exit(f'{_name}.glb: {len(rims)} rims round a board where one was. Nothing is written.')
    taken['panel'][roots == rims[0]] = True

    if kind == SPAR:
      # The manifold is the spar along the long edge, nearer the board's pair, which is the nearest other board.
      pair = min((other for other in boards if other is not board), key=lambda other: np.linalg.norm(other.middle - board.middle))
      edgeAxis = 0 if board.high[0] - board.low[0] > board.high[1] - board.low[1] else 1
      depthAxis = 1 - edgeAxis
      rootSide = int(np.linalg.norm(board.Edge(depthAxis, 1) - pair.middle) < np.linalg.norm(board.Edge(depthAxis, 0) - pair.middle))
      frame = board.Frame(edgeAxis, rootSide, 0)
      count = max(1, round((frame[3] + GAP) / (SLAT + GAP)))
      slats.append((board, frame, count, None))
      continue

    # The spar that crosses the board goes: a truss shell partly within it and across most of it, small enough not to
    # be a ring of the body.
    truss = corners['truss']
    roots = Shells(truss.reshape(-1, 3), np.arange(3 * len(truss)).reshape(-1, 3))
    within = board.Inside(truss, 0.2, 0.15).all(axis=1)
    def Across(_root):
      local = board.Local(truss[roots == _root].reshape(-1, 3))
      return ((local.max(axis=0) - local.min(axis=0))[:2] > 0.7 * (board.high - board.low)[:2]).any()

    spars = [root for root in np.unique(roots[within]) if not within[roots == root].all() and (roots == root).sum() <= SPAR_MOST and Across(root)]
    if len(spars) != 1:
      sys.exit(f'{_name}.glb: {len(spars)} spars across a board where one was. Nothing is written.')
    taken['truss'][roots == spars[0]] = True

    def Distance(_point):
      return math.hypot(_point[0], _point[1]) if kind == ROOT_SHIP else abs(_point[2])

    ends = [(axis, side) for axis in (0, 1) for side in (0, 1)]
    edgeAxisOfRoot, rootSide = min(ends, key=lambda end: Distance(board.Edge(*end)))
    edgeAxis = 1 - edgeAxisOfRoot
    frame = board.Frame(edgeAxis, rootSide, 0)
    count = max(1, round((frame[3] + GAP) / (SLAT + GAP)))
    forward = None
    if count == 1:
      # One slat: its manifold is the forward edge, run from the root end in to the body.
      edgeAxisOfFront, frontSide = min(ends, key=lambda end: board.Edge(*end)[2])
      edgeAxis = 1 - edgeAxisOfFront
      startSide = min((0, 1), key=lambda side: Distance(board.Edge(edgeAxis, side)))
      frame = board.Frame(edgeAxis, frontSide, startSide)
      forward = True
    slats.append((board, frame, count, forward))

  # What stays, for the forward manifolds to find the body by.
  staying = np.concatenate([rows[~taken[name]] for name, rows in corners.items()])
  for board, (corner, e, d, length, depth), count, forward in slats:
    width = (length - (count - 1) * GAP) / count
    for at in range(count):
      start = at * (width + GAP)
      laid.Slat(board.material, corner, e, d, np.array(board.axes[2]), start, start + width, depth, kind == SPAR)
    if kind == SPAR:
      continue
    diameter = MANIFOLD[kind]
    begin = -MANIFOLD_PAST
    if forward:
      reach = Hit(corner, -e, staying)
      begin = -(reach + INTO_BODY) if reach is not None and reach < REACH else -MANIFOLD_PAST
    laid.Pipe('truss', corner + e * begin, corner + e * (length + MANIFOLD_PAST), diameter)

  # Out with the old, in with the new.
  for name, primitive in primitives.items():
    if taken[name].any():
      primitive.indices = primitive.Triangles()[~taken[name]].reshape(-1)
      primitive.Compact()
  for name, (positions, normals, uvs, indices) in laid.parts.items():
    primitive = primitives[name]
    attributes = {'POSITION': np.array(positions, dtype=np.float32), 'NORMAL': np.array(normals, dtype=np.float32)}
    adding = Primitive(primitive.material, attributes, np.array(indices, dtype=np.uint32).reshape(-1))
    if 'TEXCOORD_0' in primitive.attributes:
      OnThePlainTile(adding)
      onBand = np.array([uv is not None for uv in uvs])
      if onBand.any():
        adding.attributes['TEXCOORD_0'][onBand] = np.array([uv for uv in uvs if uv is not None], dtype=np.float32)
        # The tangent is the slat's e, the way u grows; its sign makes the bitangent the way v grows, along d.
        triangles = adding.Triangles()
        for triangle in triangles[onBand[triangles[:, 0]]]:
          p = adding.attributes['POSITION'][triangle].astype(np.float64)
          t = adding.attributes['TEXCOORD_0'][triangle].astype(np.float64)
          d1, d2 = t[1] - t[0], t[2] - t[0]
          det = d1[0] * d2[1] - d2[0] * d1[1]
          alongU = Unit(((p[1] - p[0]) * d2[1] - (p[2] - p[0]) * d1[1]) / det)
          alongV = ((p[2] - p[0]) * d1[0] - (p[1] - p[0]) * d2[0]) / det
          normal = adding.attributes['NORMAL'][triangle[0]].astype(np.float64)
          sign = 1.0 if np.cross(normal, alongU) @ alongV > 0.0 else -1.0
          adding.attributes['TANGENT'][triangle] = np.append(alongU, sign).astype(np.float32)
    assert set(adding.attributes) == set(primitive.attributes), f'{name}: the attributes it carries'
    Append(primitive, adding.attributes, adding.indices)

  # What is laid in where nothing can see it, inside the body or a manifold, goes, by Enclosed.py's rule; what was there
  # before is left as it was.
  everything, owner = Corners(part)
  lamp = np.isin(owner, [at for at, primitive in enumerate(part.meshes[0]) if names[primitive.material] == 'lamp'])
  covered = Enclosed(everything, lamp)[0]
  buried = 0
  for at, primitive in enumerate(part.meshes[0]):
    name = names[primitive.material]
    fresh = np.zeros(len(primitive.Triangles()), dtype=bool)
    if name in laid.parts:
      fresh[-len(laid.parts[name][3]):] = True
    out = covered[owner == at] & fresh
    if out.any():
      buried += int(out.sum())
      primitive.indices = primitive.Triangles()[~out].reshape(-1)
      primitive.Compact()

  for name, primitive in primitives.items():
    triangle = primitive.Triangles()
    found = primitive.attributes['POSITION'][triangle]
    facing = np.einsum('ij,ij->i', np.cross(found[:, 1] - found[:, 0], found[:, 2] - found[:, 0]), primitive.attributes['NORMAL'][triangle[:, 0]])
    assert (facing > 0.0).all(), f'{_name} {name}: every triangle winds the way its normal looks'
  counts = ', '.join(str(count) for _, _, count, _ in slats)
  return part, f'{_name}.glb: {len(boards)} boards of {counts} slats; {sum(int(rows.sum()) for rows in taken.values())} triangles out, ' \
               f'{sum(len(indices) for *_, indices in laid.parts.values()) - buried} in ({buried} more laid where nothing sees them)'


def Main():
  write = '--write' in sys.argv[1:]
  for name in PARTS:
    part, said = Edit(name)
    if write:
      part.Write(MODELS / f'{name}.glb')
    print(said)
  print('Written.' if write else 'Nothing written.')


if __name__ == '__main__':
  Main()
