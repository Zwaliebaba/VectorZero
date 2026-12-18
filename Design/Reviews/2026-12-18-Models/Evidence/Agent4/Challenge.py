"""Agent 4, challenge round: the measurements behind Challenge/Agent-4-on-Agents-5-and-3.md.

usage: python3 Challenge.py [bytes] [blank] [box] [bell] [hot] [frame] [tiles] [lock] [collar] [buried] [members] [glass]   (none: all)
       writes Challenge-<section>.txt here; reads GameData/Models and Evidence/Preview read-only, writes no model.

Review tooling, not game code. Sections:
  bytes    where each file's bytes are: JSON, vertices, indices, images; bytes a vertex; index width.
  blank    the share of hull and panel area in the atlas's blank tile, and its texel density (Agent 5's A5-02).
  buried   per part: buried triangles (Hidden.py's rule), the vertices only they use, and the bytes both free.
  box      what re-unwrapping the blank faces costs in vertices: by world-axis box projection, by one planar chart a
           flat face, and how many islands outgrow one 512 px tile at 12 and 16 texels a metre.
  bell     the seat ship's bell and aft hull as a UV job.
  hot      the hot face's colour from MeshGlowPS.hlsl's law, a cooler rim, and fuel-element sizes on screen.
  frame    the build frame against what it surrounds: radii, stretch, and triangles that cross (Agent 3's A3-01).
  tiles    a tile's size in metres along u and v on each part, and a pane's (A3-04).
  lock     which way the "AIR LOCK" tile reads on each door (A3-05), and the winding of the other text tiles.
  collar   the Collar's congruent shells (A3-06).
  members  how thick the thin members are, against a pixel (the C4 differences with Agent 3).
  glass    where glass faces sit in the atlas and at what density (A5-08).
"""
import io
import json
import math
import struct
import sys
from collections import defaultdict
from pathlib import Path

import numpy as np
from PIL import Image

HERE = Path(__file__).resolve().parent
sys.path.insert(0, str(HERE))
from Glb import MATERIALS, MODELS, PARTS, SHIPS, Load, Weld  # noqa: E402
from Shading import Edges, PlanarFaces  # noqa: E402
from Shells import Mesh  # noqa: E402

PREVIEW = HERE.parent / 'Preview'
CACHE = Path('/tmp/claude-0/s/830263597628/scratchpad/agent4/challenge')
STATION = ['Keel', 'DepotTier', 'DepotTank', 'ShipyardEnd', 'ShipyardBay', 'HabitatRing', 'DockHub', 'DockArm', 'CommandCore',
           'CommandDeck', 'CommandCap', 'LabCore', 'LabBoom', 'ArrayMast', 'ArrayTip', 'Collar', 'BuildFrame', 'ShieldCoil']
LIT = STATION + SHIPS
RAY = np.array([0.5377, 0.6124, 0.5794])
RAY /= np.linalg.norm(RAY)
OUT = []


def Say(_text=''):
  print(_text)
  OUT.append(_text)


def Flush(_section):
  (HERE / f'Challenge-{_section}.txt').write_text('\n'.join(OUT) + '\n', encoding='utf-8')
  OUT.clear()


# ---------------------------------------------------------------------------------------------------------------------
# shared

class Full:
  """A part as one soup that also keeps, per triangle, whether its material is textured and its texel density."""

  def __init__(self, _name):
    self.name = _name
    self.model = Load(_name)
    self.mesh = Mesh(self.model)
    textured, density, uvDet, tile = [], [], [], []
    for prim in self.model.prims:
      count = len(prim.tris)
      pbr = prim.materialJson.get('pbrMetallicRoughness', {})
      has = ('baseColorTexture' in pbr) and prim.uvs is not None
      textured.append(np.full(count, has))
      if not has:
        density.append(np.zeros(count))
        uvDet.append(np.zeros(count))
        tile.append(np.full(count, -1))
        continue
      a, b, c = (prim.positions[prim.tris[:, i]] for i in range(3))
      ua, ub, uc = (prim.uvs[prim.tris[:, i]] for i in range(3))
      area = 0.5 * np.linalg.norm(np.cross(b - a, c - a), axis=1)
      du1, du2 = ub - ua, uc - ua
      det = du1[:, 0] * du2[:, 1] - du2[:, 0] * du1[:, 1]
      density.append(np.sqrt(0.5 * np.abs(det) / np.maximum(area, 1e-12)) * 2048.0)
      uvDet.append(det)
      centre = (ua + ub + uc) / 3.0
      cell = np.clip(np.floor(centre * 4).astype(int), 0, 3)
      tile.append(cell[:, 1] * 4 + cell[:, 0])
    self.textured = np.concatenate(textured)
    self.density = np.concatenate(density)
    self.uvDet = np.concatenate(uvDet)
    self.tile = np.concatenate(tile)  # v * 4 + u: Agent 5's numbering, tile 0 the blank one


def BuriedFlags(_name, _mesh):
  """Hidden.py's rule: a triangle is buried when 3 of its 4 sample points, moved 1 mm out, lie inside a closed shell."""
  CACHE.mkdir(parents=True, exist_ok=True)
  cached = CACHE / f'{_name}-buried.npy'
  count = len(_mesh.T)
  if cached.is_file():
    flags = np.load(cached)
    if len(flags) == count:
      return flags
  A = _mesh.P[_mesh.T[:, 0]]
  B = _mesh.P[_mesh.T[:, 1]]
  C = _mesh.P[_mesh.T[:, 2]]
  E1, E2 = B - A, C - A
  weights = np.array([[1 / 3, 1 / 3, 1 / 3], [2 / 3, 1 / 6, 1 / 6], [1 / 6, 2 / 3, 1 / 6], [1 / 6, 1 / 6, 2 / 3]])
  samples = (weights[None, :, 0, None] * A[:, None, :] + weights[None, :, 1, None] * B[:, None, :] + weights[None, :, 2, None] * C[:, None, :]).reshape(-1, 3)
  owner = np.repeat(np.arange(count), 4)
  buried = np.zeros(len(samples), dtype=bool)
  PV = np.cross(RAY, E2)
  det = np.einsum('ij,ij->i', E1, PV)
  good = np.abs(det) > 1e-12
  inv = np.where(good, 1.0 / np.where(good, det, 1.0), 0.0)
  sign = np.sign(_mesh.FN @ RAY)
  chunk = max(16, int(4e6 // count))
  for start in range(0, len(samples), chunk):
    stop = min(start + chunk, len(samples))
    out = samples[start:stop] + 1e-3 * _mesh.FN[owner[start:stop]]
    tv = out[:, None, :] - A[None, :, :]
    u = np.einsum('ptj,tj->pt', tv, PV) * inv
    qv = np.cross(tv, E1[None, :, :])
    v = np.einsum('ptj,j->pt', qv, RAY) * inv
    t = np.einsum('ptj,tj->pt', qv, E2) * inv
    hit = good[None, :] & (u >= 0) & (v >= 0) & (u + v <= 1) & (t > 1e-6)
    buried[start:stop] = (hit * sign[None, :]).sum(axis=1) >= 0.5
  flags = buried.reshape(count, 4).sum(axis=1) >= 3
  np.save(cached, flags)
  return flags


def FileLayout(_name):
  """Bytes of a .glb by what they hold."""
  data = (MODELS / f'{_name}.glb').read_bytes()
  length, _ = struct.unpack_from('<II', data, 12)
  doc = json.loads(data[20:20 + length].decode('utf-8'))
  views = doc.get('bufferViews', [])
  accessors = doc.get('accessors', [])
  size = {5120: 1, 5121: 1, 5122: 2, 5123: 2, 5125: 4, 5126: 4}
  comps = {'SCALAR': 1, 'VEC2': 2, 'VEC3': 3, 'VEC4': 4, 'MAT4': 16}
  vertexBytes = indexBytes = vertices = indices = 0
  seen = set()
  attributeBytes = defaultdict(int)
  indexWidth = set()
  for mesh in doc.get('meshes', []):
    for primitive in mesh['primitives']:
      for key, at in primitive['attributes'].items():
        if at in seen:
          continue
        seen.add(at)
        accessor = accessors[at]
        used = accessor['count'] * comps[accessor['type']] * size[accessor['componentType']]
        vertexBytes += used
        attributeBytes[key] += used
        if key == 'POSITION':
          vertices += accessor['count']
      at = primitive.get('indices')
      if at is not None and at not in seen:
        seen.add(at)
        accessor = accessors[at]
        indexBytes += accessor['count'] * size[accessor['componentType']]
        indices += accessor['count']
        indexWidth.add(size[accessor['componentType']])
  imageBytes = sum(views[image['bufferView']]['byteLength'] for image in doc.get('images', []) if 'bufferView' in image)
  return {'file': len(data), 'json': length, 'vertexBytes': vertexBytes, 'indexBytes': indexBytes, 'imageBytes': imageBytes,
          'vertices': vertices, 'triangles': indices // 3, 'indexWidth': sorted(indexWidth), 'attributeBytes': dict(attributeBytes),
          'images': [views[image['bufferView']]['byteLength'] for image in doc.get('images', []) if 'bufferView' in image]}


# ---------------------------------------------------------------------------------------------------------------------

def Bytes():
  Say('part, fileBytes, json, vertexBytes, indexBytes, imageBytes (each image), vertices, triangles, bytes a vertex, index width')
  total = defaultdict(int)
  for name in PARTS:
    f = FileLayout(name)
    perVertex = f['vertexBytes'] / max(f['vertices'], 1)
    Say(f"{name}, {f['file']}, {f['json']}, {f['vertexBytes']}, {f['indexBytes']}, {f['imageBytes']} {f['images']}, {f['vertices']}, {f['triangles']}, "
        f"{perVertex:.1f}, {f['indexWidth']}")
    for key in ('file', 'json', 'vertexBytes', 'indexBytes', 'imageBytes', 'vertices', 'triangles'):
      total[key] += f[key]
  Say(f"SET, {total['file']}, {total['json']}, {total['vertexBytes']}, {total['indexBytes']}, {total['imageBytes']}, {total['vertices']}, {total['triangles']}")
  Say(f"image share of the set's bytes: {total['imageBytes'] / total['file']:.3f}; free under 6,500,000: {6500000 - total['file']}")
  Flush('bytes')


def Blank():
  Say('Share of textured area whose UV centre lies in atlas tile 0 (u 0-0.25, v 0-0.25), and under 8 texels a metre, by material; 25 lit parts')
  sums = defaultdict(lambda: [0.0, 0.0, 0.0, []])
  perPart = {}
  for name in LIT:
    full = Full(name)
    mesh = full.mesh
    for material in ('hull', 'panel'):
      pick = (mesh.TM == MATERIALS.index(material)) & full.textured
      if not pick.any():
        continue
      area = mesh.area[pick]
      inTile = full.tile[pick] == 0
      flat = full.density[pick] < 8.0
      entry = sums[material]
      entry[0] += float(area.sum())
      entry[1] += float(area[inTile].sum())
      entry[2] += float(area[flat].sum())
      entry[3].append((full.density[pick][inTile], area[inTile]))
      perPart[(name, material)] = (float(area.sum()), float(area[inTile].sum()), float(area[flat].sum()))
  for material, (area, tile0, flat, dens) in sums.items():
    d = np.concatenate([x for x, _ in dens])
    w = np.concatenate([y for _, y in dens])
    order = np.argsort(d)
    cum = np.cumsum(w[order]) / w.sum()
    median = float(d[order][np.searchsorted(cum, 0.5)])
    p90 = float(d[order][np.searchsorted(cum, 0.9)])
    Say(f'{material}: textured area {area:.0f} m2; in tile 0 {tile0 / area:.3f}; under 8 texels a metre {flat / area:.3f}; '
        f'density of tile-0 faces, area-weighted median {median:.2f}, 90th percentile {p90:.2f} texels a metre')
  for key in (('SeatShip', 'hull'), ('SeatShip', 'panel'), ('CommandCore', 'hull'), ('Keel', 'panel')):
    if key in perPart:
      area, tile0, flat = perPart[key]
      Say(f'{key[0]} {key[1]}: {area:.0f} m2, in tile 0 {tile0 / area:.3f}, under 8 texels a metre {flat / area:.3f}')
  Flush('blank')


def Buried():
  Say('part, vertices, triangles, buriedTriangles, verticesOnlyBuriedUse, fileBytesFreed, runtimeBytesFreed (52 a vertex, 12 a triangle)')
  total = defaultdict(int)
  for name in PARTS:
    mesh = Mesh(Load(name))
    layout = FileLayout(name)
    flags = BuriedFlags(name, mesh)
    used = np.zeros(len(mesh.P), dtype=bool)
    used[mesh.T[~flags].reshape(-1)] = True
    everUsed = np.zeros(len(mesh.P), dtype=bool)
    everUsed[mesh.T.reshape(-1)] = True
    freedVertices = int((everUsed & ~used).sum())
    perVertex = layout['vertexBytes'] / max(layout['vertices'], 1)
    perIndex = layout['indexBytes'] / max(layout['triangles'] * 3, 1)
    fileFreed = int(round(freedVertices * perVertex + int(flags.sum()) * 3 * perIndex))
    runFreed = freedVertices * 52 + int(flags.sum()) * 12
    Say(f'{name}, {len(mesh.P)}, {len(mesh.T)}, {int(flags.sum())}, {freedVertices}, {fileFreed}, {runFreed}')
    total['v'] += len(mesh.P)
    total['t'] += len(mesh.T)
    total['b'] += int(flags.sum())
    total['fv'] += freedVertices
    total['ff'] += fileFreed
    total['rf'] += runFreed
  Say(f"SET, {total['v']}, {total['t']}, {total['b']}, {total['fv']}, {total['ff']}, {total['rf']}")
  Flush('buried')


def Box():
  Say('What a re-unwrap of the blank faces costs. Blank: a textured triangle under 8 texels a metre. Buried triangles are taken out first.')
  Say('box: UV from the world axis the face looks along most (6 charts); a vertex splits where its blank triangles look along different axes.')
  Say('planar: one chart a flat face; a vertex splits wherever two flat faces that share it are not one plane (every edge of a smooth round form).')
  Say('span: islands (same axis, joined by an edge) wider than one 512 px tile at the density, and the vertices their cuts add (2 an edge cut).')
  Say('part, class, verticesNow, afterBuriedOut, blankTriangles, boxAdds, planarAdds, islands, islandsOverSpan, cutVertices, widestIslandMeters, boxAddsWithBuriedLeftIn')
  classTotals = defaultdict(lambda: defaultdict(int))
  for name in LIT:
    full = Full(name)
    mesh = full.mesh
    buried = BuriedFlags(name, mesh)
    keep = ~buried
    usedNow = np.zeros(len(mesh.P), dtype=bool)
    usedNow[mesh.T.reshape(-1)] = True
    used = np.zeros(len(mesh.P), dtype=bool)
    used[mesh.T[keep].reshape(-1)] = True
    blank = keep & full.textured & (full.density < 8.0)
    axis = np.argmax(np.abs(mesh.FN), axis=1) * 2 + (mesh.FN[np.arange(len(mesh.T)), np.argmax(np.abs(mesh.FN), axis=1)] < 0)
    edges, _ = Edges(mesh)
    faceOf = PlanarFaces(mesh, edges)

    def Count(_classOf):
      # distinct (vertex, chart) pairs over the kept triangles; a triangle that is not blank keeps chart -1
      chart = np.where(blank, _classOf, -1)[keep]
      tris = mesh.T[keep]
      pairs = np.stack([tris.reshape(-1), np.repeat(chart, 3)], axis=1)
      return len(np.unique(pairs, axis=0))
    after = int(used.sum())
    boxAdds = Count(axis) - after
    planarAdds = Count(faceOf) - after
    # the same box projection with the buried triangles left in
    blankAll = full.textured & (full.density < 8.0)
    pairsAll = np.stack([mesh.T.reshape(-1), np.repeat(np.where(blankAll, axis, -1), 3)], axis=1)
    boxAddsBuriedIn = len(np.unique(pairsAll, axis=0)) - int(usedNow.sum())
    # islands of one axis, joined over welded edges
    density = 16.0 if name in SHIPS else 12.0
    span = 512.0 / density
    parent = np.arange(len(mesh.T))

    def Find(_x):
      while parent[_x] != _x:
        parent[_x] = parent[parent[_x]]
        _x = parent[_x]
      return _x
    for ta, tb, angle, hard, length, u, v in edges:
      if blank[ta] and blank[tb] and axis[ta] == axis[tb]:
        parent[Find(tb)] = Find(ta)
    roots = np.array([Find(t) for t in range(len(mesh.T))])
    islands = over = cuts = 0
    widest = 0.0
    for root in np.unique(roots[blank]):
      members = np.nonzero(blank & (roots == root))[0]
      islands += 1
      plane = [a for a in range(3) if a != axis[members[0]] // 2]
      points = mesh.WP[mesh.CT[members]]  # (m, 3, 3)
      isOver = False
      for a in plane:
        low, high = float(points[:, :, a].min()), float(points[:, :, a].max())
        widest = max(widest, high - low)
        need = int(math.ceil((high - low) / span - 1e-9)) - 1
        if need > 0:
          isOver = True
          edgeSet = set()
          for tri in mesh.CT[members]:
            for i in range(3):
              p, q = int(tri[i]), int(tri[(i + 1) % 3])
              edgeSet.add((min(p, q), max(p, q)))
          ends = np.array(sorted(edgeSet))
          pa, pb = mesh.WP[ends[:, 0], a], mesh.WP[ends[:, 1], a]
          for k in range(1, need + 1):
            at = low + k * span
            cuts += 2 * int(((pa - at) * (pb - at) < 0).sum())
      over += isOver
    group = 'ship' if name in SHIPS else 'station'
    Say(f'{name}, {group}, {int(usedNow.sum())}, {after}, {int(blank.sum())}, {boxAdds}, {planarAdds}, {islands}, {over}, {cuts}, {widest:.1f}, {boxAddsBuriedIn}')
    t = classTotals[group]
    t['boxIn'] += boxAddsBuriedIn
    t['now'] += int(usedNow.sum())
    t['after'] += after
    t['box'] += boxAdds
    t['planar'] += planarAdds
    t['cuts'] += cuts
    t['over'] += over
  for group, t in classTotals.items():
    Say(f"{group}: vertices now {t['now']}, buried out {t['after']} ({t['after'] / t['now'] - 1:+.1%}), box adds {t['box']} "
        f"({t['box'] / t['after']:+.1%}), planar adds {t['planar']} ({t['planar'] / t['after']:+.1%}), span cuts add {t['cuts']} in {t['over']} islands; "
        f"box with the buried left in adds {t['boxIn']} to {t['now']}")
  Flush('box')


def Bell():
  full = Full('SeatShip')
  mesh = full.mesh
  P = mesh.P
  Say(f'SeatShip: x {P[:, 0].min():.2f} to {P[:, 0].max():.2f}, y {P[:, 1].min():.2f} to {P[:, 1].max():.2f}, z {P[:, 2].min():.2f} to {P[:, 2].max():.2f} m')
  hullAft = max(P[mesh.T[mesh.TM == 0].reshape(-1), 2])
  Say(f'last face of the hull material at z {hullAft:.3f}')
  buried = BuriedFlags('SeatShip', mesh)
  Say('shells that reach aft of z 10: shell, triangles, vertices, buried, materials, z range, largest radius, tiles (triangles)')
  for shell in range(mesh.shellCount):
    tris = mesh.ShellTriangles(shell)
    pts = P[mesh.T[tris].reshape(-1)]
    if pts[:, 2].max() < 10.0:
      continue
    verts = len(np.unique(mesh.T[tris].reshape(-1)))
    radius = np.hypot(pts[:, 0], pts[:, 1]).max()
    tiles = defaultdict(int)
    for t in tris:
      tiles[int(full.tile[t])] += 1
    dens = full.density[tris]
    Say(f'  {shell}, {len(tris)}, {verts}, {int(buried[tris].sum())}, {"/".join(mesh.ShellMaterials(shell))}, {pts[:, 2].min():.3f} to {pts[:, 2].max():.3f}, '
        f'{radius:.3f}, {dict(tiles)}, texels a metre median {float(np.median(dens)):.1f} most {float(dens.max()):.1f}')
  # the bell: the shell with the farthest aft point
  bell = max(range(mesh.shellCount), key=lambda s: P[mesh.T[mesh.ShellTriangles(s)].reshape(-1), 2].max())
  tris = mesh.ShellTriangles(bell)
  centre = mesh.centroid[tris]
  radial = np.hypot(centre[:, 0], centre[:, 1])
  inward = -(mesh.FN[tris][:, 0] * centre[:, 0] + mesh.FN[tris][:, 1] * centre[:, 1]) / np.maximum(radial, 1e-9)
  inner = tris[inward > 0.5]
  outer = tris[inward < -0.5]
  for label, pick in (('inner wall', inner), ('outer wall', outer)):
    pts = P[mesh.T[pick].reshape(-1)]
    rr = np.hypot(pts[:, 0], pts[:, 1])
    lowZ, highZ = pts[:, 2].min(), pts[:, 2].max()
    rLow = rr[np.abs(pts[:, 2] - lowZ) < 1e-3].max()
    rHigh = rr[np.abs(pts[:, 2] - highZ) < 1e-3].max()
    Say(f'bell {label}: {len(pick)} triangles, {mesh.area[pick].sum():.2f} m2, z {lowZ:.3f} to {highZ:.3f}, radius {rLow:.3f} to {rHigh:.3f}, '
        f'slant {math.hypot(highZ - lowZ, rHigh - rLow):.2f} m, girth {2 * math.pi * rLow:.2f} to {2 * math.pi * rHigh:.2f} m, '
        f'texels a metre now: median {float(np.median(full.density[pick])):.1f}')
  for density in (64.0, 128.0, 189.0):
    Say(f'at {density:.0f} texels a metre one 512 px tile spans {512 / density:.2f} m; on the desktop bell shot (189 px a metre) a texel is {189 / density:.2f} px, '
        f'on the tablet (161.3) {161.3 / density:.2f} px')
  # box projection on the bell: the stretch where the chart changes, and how the bell splits
  normals = mesh.FN[np.concatenate([inner, outer])]
  dominant = np.max(np.abs(normals), axis=1)
  Say(f'box projection on the bell walls: the face looks along its chart axis by cosine {dominant.min():.3f} at worst (stretch {1 / dominant.min():.2f}), '
      f'median {np.median(dominant):.3f}')
  aft = (mesh.centroid[:, 2] > P[:, 2].max() - 8.0) & ~buried
  Say(f'aft 8 m (z over {P[:, 2].max() - 8.0:.2f}): {int(aft.sum())} visible triangles, {mesh.area[aft].sum():.1f} m2, of them blank '
      f'{mesh.area[aft & full.textured & (full.density < 8)].sum():.1f} m2; widest extent x {np.ptp(mesh.centroid[aft][:, 0]):.2f} y {np.ptp(mesh.centroid[aft][:, 1]):.2f} m')
  Flush('bell')


def Hot():
  # MeshGlowPS.hlsl, the HOT branch
  emissivity, starRatio, starKelvin = 0.85, 3496588.0, 5772.0
  c2 = np.array([23586.5, 26159.6, 30941.4])
  star = None
  for dump in sorted(PREVIEW.rglob('*.json')):
    try:
      frame = json.loads(dump.read_text())
    except (json.JSONDecodeError, UnicodeDecodeError):
      continue
    found = frame.get('starColor') or frame.get('scene', {}).get('starColor') if isinstance(frame, dict) else None
    if found:
      star = np.array(found[:3], dtype=float)
      Say(f'star colour from {dump.name}: {star}')
      break
  if star is None:
    star = np.array([1.0, 0.911, 0.787])
    Say('star colour: (1, 0.911, 0.787), as Agent 5 read it from p-start.json (no starColor key found by this script)')

  def Grey(_kelvin):
    return emissivity * starRatio * (np.exp(c2 / starKelvin) - 1.0) / (np.exp(c2 / _kelvin) - 1.0)

  def Display(_linear):
    x = np.clip(_linear, 0.0, 1.0)
    return tuple(int(v) for v in np.round(np.where(x <= 0.0031308, 12.92 * x, 1.055 * x ** (1 / 2.4) - 0.055) * 255))
  Say('core K, linear light against white (r, g, b), shown, rim at 0.85 of it shown, two faces added shown, three added shown')
  for kelvin in (940, 1000, 1189, 1250, 1438, 1500, 1600, 1687, 1750, 1900, 2000, 2295, 2700):
    light = star * Grey(kelvin)
    rim = star * Grey(kelvin * 0.85)
    Say(f'{kelvin}, ({light[0]:.3g}, {light[1]:.3g}, {light[2]:.3g}), {Display(light)}, {Display(rim)}, {Display(2 * light)}, {Display(3 * light)}')
  # the temperature at which the blue channel reaches the clip
  low, high = 900.0, 2700.0
  for _ in range(60):
    mid = 0.5 * (low + high)
    if (star * Grey(mid)).min() >= 1.0:
      high = mid
    else:
      low = mid
  Say(f'all three channels clip from {high:.0f} K (lamp share {high / 2700:.3f}); with a rim at 0.85 of the core the rim clips from core {high / 0.85:.0f} K '
      f'(lamp share {high / 0.85 / 2700:.3f}); at full power the dimmest channel is {float((star * Grey(2700.0)).min()):.0f} times the clip, the rim\'s {float((star * Grey(2295.0)).min()):.0f}')
  Say(f'the arrival heats the core 83 K a second (Agent 5, Measurements.md section 6): from first red (about 900 K) the face is under the clip for {(high - 900) / 83:.1f} s, '
      f'a 0.85 rim for {(high / 0.85 - 900) / 83:.1f} s')
  Say()
  Say('fuel-element ends on a face of radius 0.7415 m (the disc MakeExhaust.py writes today); px a metre at the throat: tablet 147.3 (measured), desktop 175.9, phone 67.4 (73.8 at the exit, scaled)')
  for rings, count in ((4, 61), (3, 37), (2, 19)):
    pitch = 0.7415 / (rings + 1 / math.sqrt(3))
    for gapShare in (0.12, 0.15):
      gap = pitch * gapShare
      Say(f'{count} hexagons: pitch {pitch:.3f} m, gap {gapShare:.0%} = {gap * 1000:.0f} mm: tablet {gap * 147.3:.1f} px, desktop {gap * 175.9:.1f} px, phone {gap * 67.4:.1f} px; '
          f'a hexagon {pitch * (1 - gapShare) * 147.3:.0f} px across on the tablet; {count * 6} vertices, {count * 4} triangles')
  Say(f'a throat of radius 0.45 m: {2 * 0.45 * 147.3:.0f} px across on the tablet, {2 * 0.45 * 175.9:.0f} on the desktop; 48 sides: side {2 * 0.45 * math.sin(math.pi / 48) * 175.9:.1f} px, '
      f'sagitta {0.45 * (1 - math.cos(math.pi / 48)) * 175.9:.2f} px (desktop)')
  for depth in (0.4, 0.6):
    Say(f'a face {depth} m behind the throat, seen 12 degrees off the axis: the throat\'s edge slides {depth * math.tan(math.radians(12)) * 1000:.0f} mm across it '
        f'({depth * math.tan(math.radians(12)) * 147.3:.0f} px tablet, {depth * math.tan(math.radians(12)) * 175.9:.0f} px desktop); the face\'s rim stays hidden up to '
        f'{math.degrees(math.atan((0.7415 - 0.45) / depth)):.0f} degrees off the axis')
  Flush('hot')


def Turn(_minusZ):
  return math.degrees(math.atan2(-_minusZ[0], -_minusZ[2]))


def Placed(_points, _turnDegrees, _height, _stretch=1.0):
  angle = math.radians(_turnDegrees)
  c, s = math.cos(angle), math.sin(angle)
  out = np.empty_like(_points)
  out[..., 0] = _points[..., 0] * c + _points[..., 2] * s
  out[..., 1] = _points[..., 1] * _stretch + _height
  out[..., 2] = -_points[..., 0] * s + _points[..., 2] * c
  return out


def Crossing(_triA, _triB):
  """Triangle pairs that cross: (indices into A, indices into B, points). An edge of one passes through the other."""
  hitsA, hitsB, points = [], [], []

  def EdgesThrough(_edgeTris, _faceTris):
    A, B, C = _faceTris[:, 0], _faceTris[:, 1], _faceTris[:, 2]
    E1, E2 = B - A, C - A
    lowF, highF = _faceTris.min(axis=1), _faceTris.max(axis=1)
    for i in range(3):
      p = _edgeTris[:, i]
      d = _edgeTris[:, (i + 1) % 3] - p
      lowE, highE = np.minimum(p, p + d), np.maximum(p, p + d)
      chunk = max(1, int(2e6 // max(len(_faceTris), 1)))
      for start in range(0, len(p), chunk):
        stop = min(start + chunk, len(p))
        near = np.all(lowE[start:stop, None, :] <= highF[None, :, :], axis=2) & np.all(highE[start:stop, None, :] >= lowF[None, :, :], axis=2)
        ei, fi = np.nonzero(near)
        if len(ei) == 0:
          continue
        pp, dd = p[start + ei], d[start + ei]
        pv = np.cross(dd, E2[fi])
        det = np.einsum('ij,ij->i', E1[fi], pv)
        ok = np.abs(det) > 1e-12
        inv = np.where(ok, 1.0 / np.where(ok, det, 1.0), 0.0)
        tv = pp - A[fi]
        u = np.einsum('ij,ij->i', tv, pv) * inv
        qv = np.cross(tv, E1[fi])
        v = np.einsum('ij,ij->i', dd, qv) * inv
        t = np.einsum('ij,ij->i', E2[fi], qv) * inv
        hit = ok & (u > 1e-6) & (v > 1e-6) & (u + v < 1 - 1e-6) & (t > 1e-6) & (t < 1 - 1e-6)
        yield start + ei[hit], fi[hit], pp[hit] + dd[hit] * t[hit][:, None]
  for ea, fb, at in EdgesThrough(_triA, _triB):
    hitsA.append(ea)
    hitsB.append(fb)
    points.append(at)
  for eb, fa, at in EdgesThrough(_triB, _triA):
    hitsA.append(fa)
    hitsB.append(eb)
    points.append(at)
  if not hitsA:
    return np.zeros(0, dtype=int), np.zeros(0, dtype=int), np.zeros((0, 3))
  return np.concatenate(hitsA), np.concatenate(hitsB), np.vstack(points)


def Frame():
  meshes = {name: Mesh(Load(name)) for name in STATION}
  models = {name: Load(name) for name in STATION}
  tops = {}
  for name in STATION:
    empties = models[name].empties
    Say(f'{name} points: ' + '; '.join(f'{key} at ({value[0][0]:.2f}, {value[0][1]:.2f}, {value[0][2]:.2f}) turn {Turn(value[1]):.0f}' for key, value in sorted(empties.items())))
    if 'Top' in empties:
      tops[name] = (float(empties['Top'][0][1]), Turn(empties['Top'][1]))
  frame = meshes['BuildFrame']
  P = frame.P
  radial = np.hypot(P[:, 0], P[:, 2])
  Say()
  Say(f'BuildFrame: y {P[:, 1].min():.2f} to {P[:, 1].max():.2f}; vertices {radial.min():.2f} to {radial.max():.2f} m from the axis')
  tri = P[frame.T]
  # nearest approach of any triangle edge to the axis, seen from above
  nearest = np.inf
  for i in range(3):
    a, b = tri[:, i][:, [0, 2]], tri[:, (i + 1) % 3][:, [0, 2]]
    d = b - a
    t = np.clip(-np.einsum('ij,ij->i', a, d) / np.maximum(np.einsum('ij,ij->i', d, d), 1e-12), 0, 1)
    nearest = min(nearest, float(np.linalg.norm(a + d * t[:, None], axis=1).min()))
  Say(f'BuildFrame: nearest any edge comes to the axis {nearest:.2f} m; farthest vertex {radial.max():.2f} m')
  Say('BuildFrame shells by kind: materials, shells, triangles, radius range of their vertices, y range')
  kinds = defaultdict(lambda: [0, 0, np.inf, 0.0, np.inf, -np.inf])
  for shell in range(frame.shellCount):
    tris = frame.ShellTriangles(shell)
    pts = P[frame.T[tris].reshape(-1)]
    rr = np.hypot(pts[:, 0], pts[:, 2])
    span = pts.max(axis=0) - pts.min(axis=0)
    upright = span[1] > 2 * max(span[0], span[2])
    level = span[1] < 0.5 * max(span[0], span[2])
    key = ('/'.join(frame.ShellMaterials(shell)), 'post' if upright else ('ring beam' if level else 'brace or block'), len(tris))
    entry = kinds[key]
    entry[0] += 1
    entry[1] += len(tris)
    entry[2] = min(entry[2], rr.min())
    entry[3] = max(entry[3], rr.max())
    entry[4] = min(entry[4], pts[:, 1].min())
    entry[5] = max(entry[5], pts[:, 1].max())
  for key, entry in sorted(kinds.items(), key=lambda item: -item[1][1]):
    Say(f'  {key[0]} {key[1]} ({key[2]} triangles each): {entry[0]} shells, {entry[1]} triangles, r {entry[2]:.2f} to {entry[3]:.2f}, y {entry[4]:.2f} to {entry[5]:.2f}')
  Say()
  Say('reach from the axis, in the part\'s own frame: part, farthest vertex, and by material')
  for name in STATION:
    mesh = meshes[name]
    rr = np.hypot(mesh.P[:, 0], mesh.P[:, 2])
    byMaterial = []
    for k, material in enumerate(MATERIALS):
      pick = mesh.M == k
      if pick.any():
        byMaterial.append(f'{material} {rr[pick].max():.1f}')
    far = int(np.argmax(rr))
    Say(f'  {name}: {rr.max():.2f} m at azimuth {math.degrees(math.atan2(mesh.P[far, 2], mesh.P[far, 0])):.0f} deg (0 = +X, 90 = +Z); ' + ', '.join(byMaterial))

  def Section(_kind, _level):
    """[(part, turn, height)] and the section's height, by GameApp/BaseStation.cpp's rules."""
    e = {name: models[name].empties for name in STATION}
    out = []
    if _kind == 'Depot':
      height = turn = 0.0
      for tank in range(_level):
        if tank % 2 == 0 and tank > 0:
          height += tops['DepotTier'][0]
          turn += tops['DepotTier'][1]
        if tank % 2 == 0:
          out.append(('DepotTier', turn, height))
        socket = e['DepotTier'][f'Tank{tank % 2 + 1}']
        out.append(('DepotTank', turn + Turn(socket[1]), height + float(socket[0][1])))
      return out, tops['DepotTier'][0] * ((_level + 1) // 2)
    if _kind == 'Shipyard':
      out.append(('ShipyardEnd', 0.0, 0.0))
      height, turn = tops['ShipyardEnd'][0], 0.0
      for _ in range(_level):
        out.append(('ShipyardBay', turn, height))
        height += tops['ShipyardBay'][0]
        turn += tops['ShipyardBay'][1]
      out.append(('ShipyardEnd', 0.0, height))
      return out, 2 * tops['ShipyardEnd'][0] + tops['ShipyardBay'][0] * _level
    if _kind == 'Habitat':
      height = turn = 0.0
      for _ in range(_level):
        out.append(('HabitatRing', turn, height))
        height += tops['HabitatRing'][0]
        turn += tops['HabitatRing'][1]
      return out, height
    if _kind == 'Dock':
      arm = e['DockHub']['Arm']
      for k in range(_level):
        below = _level - 1 - k
        height = tops['DockHub'][0] * below
        turn = tops['DockHub'][1] * below
        out.append(('DockHub', turn, height))
        out.append(('DockArm', turn + Turn(arm[1]) + 180.0 * k, height + float(arm[0][1])))
      return out, tops['DockHub'][0] * _level
    if _kind == 'Command':
      out.append(('CommandCore', 0.0, 0.0))
      height, turn = tops['CommandCore'][0], 0.0
      for _ in range(_level - 1):
        out.append(('CommandDeck', turn, height))
        height += tops['CommandDeck'][0]
        turn += tops['CommandDeck'][1]
      out.append(('CommandCap', 0.0, height))
      return out, height + tops['CommandCap'][0]
    if _kind == 'Lab':
      out.append(('LabCore', 0.0, 0.0))
      for k in range(min(_level, 3)):
        boom = e['LabCore'][f'Boom{k + 1}']
        out.append(('LabBoom', Turn(boom[1]), float(boom[0][1])))
      return out, tops['LabCore'][0]
    if _kind == 'Array':
      height = turn = 0.0
      for _ in range(_level):
        out.append(('ArrayMast', turn, height))
        height += tops['ArrayMast'][0]
        turn += tops['ArrayMast'][1]
      out.append(('ArrayTip', 0.0, height))
      return out, height + tops['ArrayTip'][0]
    raise ValueError(_kind)

  most = {'Depot': 6, 'Shipyard': 3, 'Habitat': 6, 'Dock': 5, 'Command': 5, 'Lab': 3, 'Array': 4}
  frameTop = tops['BuildFrame'][0]
  centre = frame.centroid
  azimuth = np.degrees(np.arctan2(centre[:, 2], centre[:, 0]))
  offAxis = np.min(np.abs((azimuth[:, None] - np.array([-180.0, -90.0, 0.0, 90.0, 180.0])[None, :])), axis=1)
  onAxisFace = offAxis < 19.0  # the four flats that face +X, -X, +Z, -Z, without the posts at their corners (22.5 degrees off)
  midHeight = (centre[:, 1] > 8.5) & (centre[:, 1] < 11.5)
  variants = [('as shipped', np.ones(len(frame.T), dtype=bool)),
              ('Agent 3\'s change: nothing on the four flats that face X and Z', ~onAxisFace),
              ('that, and no mid-height ring or inward arm (y 8.5 to 11.5 of 20)', ~onAxisFace & ~midHeight)]
  Say()
  Say(f'BuildFrame Top {frameTop:.1f} m. The frame is drawn round a Rising or Upgrading section at that section\'s height (BaseStation.cpp:680-693).')
  for label, keep in variants:
    Say()
    Say(f'FRAME {label}: {int(keep.sum())} of {len(frame.T)} triangles')
    Say('family level, section height m, stretch, reach of the section m, module triangles the frame crosses, frame triangles crossed, by part/material, where')
    for kind in ('Depot', 'Shipyard', 'Habitat', 'Dock', 'Command', 'Lab', 'Array'):
      for level in range(1, most[kind] + 1):
        placements, height = Section(kind, level)
        stretch = height / frameTop
        frameTris = Placed(tri[keep], 0.0, 0.0, stretch)
        reach = 0.0
        hitsModule = hitsFrame = 0
        detail = defaultdict(int)
        where = []
        for part, turn, at in placements:
          mesh = meshes[part]
          tris = Placed(mesh.P[mesh.T], turn, at)
          rr = np.hypot(tris[..., 0], tris[..., 2])
          reach = max(reach, float(rr.max()))
          far = rr.max(axis=1) > nearest - 0.5
          if not far.any():
            continue
          index = np.nonzero(far)[0]
          a, b, points = Crossing(tris[index], frameTris)
          if len(a) == 0:
            continue
          hitModule = np.unique(index[a])
          hitsModule += len(hitModule)
          hitsFrame += len(np.unique(b))
          for t in hitModule:
            detail[f'{part}/{MATERIALS[mesh.TM[t]]}'] += 1
          where.append(points)
        text = ''
        if where:
          pts = np.vstack(where)
          az = np.degrees(np.arctan2(pts[:, 2], pts[:, 0]))
          text = (f'r {np.hypot(pts[:, 0], pts[:, 2]).min():.1f} to {np.hypot(pts[:, 0], pts[:, 2]).max():.1f}, y {pts[:, 1].min():.1f} to {pts[:, 1].max():.1f}, '
                  f'azimuths {sorted(set(int(round(x / 15.0)) * 15 for x in az))}')
        Say(f'{kind} {level}, {height:.1f}, {stretch:.2f}, {reach:.1f}, {hitsModule}, {hitsFrame}, {dict(detail)}, {text}')
  Flush('frame')


def Tiles():
  names = {0: 'blank', 1: 'blank+plate', 2: 'thermal grille', 3: 'windows x4', 4: 'radiator fins', 5: 'caution hatch', 6: 'VZ sign', 7: 'dark machine',
           8: 'pull-to-release', 9: 'cargo frame', 10: 'air lock', 11: 'access panel', 12: 'blank+trace', 13: 'blue glass', 14: 'ribbed', 15: 'windows x3'}
  # a pane's share of its tile, from the image itself: the dark runs along the tile's middle row and middle column of a pane
  image = np.asarray(Image.open(io.BytesIO(Load('CommandCore').images[0])).convert('RGB')).astype(float) / 255.0
  shares = {}
  for tile in (3, 15):
    tu, tv = tile % 4, tile // 4
    cell = image[tv * 512:(tv + 1) * 512, tu * 512:(tu + 1) * 512]
    lum = cell @ np.array([0.2126, 0.7152, 0.0722])
    # a pane with its frame: a run along the middle row that is not the wall's own value, 40 px or longer
    wall = lum[256, 5]

    def Runs(_line):
      found, start = [], None
      for x in range(512):
        off = abs(_line[x] - wall) > 0.03
        if off and start is None:
          start = x
        if (not off or x == 511) and start is not None:
          found.append((start, x))
          start = None
      return [r for r in found if r[1] - r[0] >= 40]
    row = 256
    runs = Runs(lum[row])
    col = (runs[0][0] + runs[0][1]) // 2
    tall = Runs(lum[:, col])
    shares[tile] = (float(np.mean([r[1] - r[0] for r in runs])) / 512.0, (tall[0][1] - tall[0][0]) / 512.0, len(runs))
    Say(f'tile {tile} ({names[tile]}): {len(runs)} panes (frame included) along row {row}, each {shares[tile][0]:.3f} of the tile wide, {shares[tile][1]:.3f} of it tall')
  Say()
  Say('part, tile, triangles, m2, metres a tile along u, along v, u/v, pane width m, pane height m   (decal faces only: 8 texels a metre or more)')
  for name in STATION:
    full = Full(name)
    mesh = full.mesh
    for tile in (5, 3, 15, 10):
      pick = np.nonzero(full.textured & (full.tile == tile) & (full.density >= 8.0))[0]
      if len(pick) == 0:
        continue
      spanU, spanV, weight = [], [], []
      for t in pick:
        p = mesh.P[mesh.T[t]]
        uv = mesh.UV[mesh.T[t]] * 2048.0
        e1, e2 = p[1] - p[0], p[2] - p[0]
        x = e1 / np.linalg.norm(e1)
        y = np.cross(mesh.FN[t], x)
        world = np.array([[e1 @ x, e2 @ x], [e1 @ y, e2 @ y]])
        jac = np.array([uv[1] - uv[0], uv[2] - uv[0]]).T @ np.linalg.inv(world)  # texels a metre
        back = np.linalg.inv(jac)  # metres a texel
        spanU.append(512.0 * np.linalg.norm(back[:, 0]))
        spanV.append(512.0 * np.linalg.norm(back[:, 1]))
        weight.append(mesh.area[t])
      spanU, spanV, weight = np.array(spanU), np.array(spanV), np.array(weight)
      # group by distinct (u span, v span)
      groups = defaultdict(float)
      counts = defaultdict(int)
      for a, b, w in zip(spanU, spanV, weight):
        groups[(round(a, 2), round(b, 2))] += w
        counts[(round(a, 2), round(b, 2))] += 1
      for (a, b), w in sorted(groups.items(), key=lambda item: -item[1]):
        pane = ''
        if tile in shares:
          pane = f', {a * shares[tile][0]:.2f}, {b * shares[tile][1]:.2f}'
        Say(f'{name}, {names[tile]}, {counts[(a, b)]}, {w:.1f}, {a:.2f}, {b:.2f}, {a / max(b, 1e-9):.2f}{pane}')
  Flush('tiles')


def Lock():
  names = {1: 'access line', 2: 'thermal grille', 5: 'caution hatch', 6: 'VZ sign', 8: 'pull-to-release', 10: 'air lock', 11: 'access panel'}
  Say('The image is stored upright (its text reads left to right, top row first); glTF puts v = 0 at the top, so "up" on the image is against dP/dv.')
  Say('For a viewer facing the face from outside with the part\'s +Y up: right = (-normal) x up. Right-reading: imageRight.right = +1 and imageUp.up = +1.')
  Say('part, tile, triangles, m2, normal, imageRight.viewerRight, imageUp.viewerUp, winding (T x B).n (-1 = as drawn, +1 = mirrored), reading')
  for name in LIT:
    full = Full(name)
    mesh = full.mesh
    for tile in (10, 5, 6, 11, 2, 8, 1):
      pick = np.nonzero(full.textured & (full.tile == tile) & (full.density >= 8.0))[0]
      if len(pick) == 0:
        continue
      groups = defaultdict(lambda: [0, 0.0])
      for t in pick:
        p = mesh.P[mesh.T[t]]
        uv = mesh.UV[mesh.T[t]]
        e1, e2 = p[1] - p[0], p[2] - p[0]
        d1, d2 = uv[1] - uv[0], uv[2] - uv[0]
        det = d1[0] * d2[1] - d2[0] * d1[1]
        if abs(det) < 1e-14:
          continue
        T = (e1 * d2[1] - e2 * d1[1]) / det  # dP/du
        B = (e2 * d1[0] - e1 * d2[0]) / det  # dP/dv
        n = mesh.FN[t]
        winding = int(np.sign(np.cross(T, B) @ n))
        up = np.array([0.0, 1.0, 0.0]) if abs(n[1]) < 0.9 else np.array([0.0, 0.0, 1.0])
        up = up - n * (up @ n)
        up /= np.linalg.norm(up)
        right = np.cross(-n, up)
        key = (tuple(float(v) for v in (np.round(n, 1) + 0.0)), round(float(T @ right / np.linalg.norm(T)), 1) + 0.0, round(float(-B @ up / np.linalg.norm(B)), 1) + 0.0, winding)
        groups[key][0] += 1
        groups[key][1] += float(mesh.area[t])
      for (n, r, u, winding), (count, area) in sorted(groups.items(), key=lambda item: -item[1][1]):
        if abs(n[1]) >= 0.9:
          reading = 'level face: no up; winding only'
        elif r > 0.9 and u > 0.9:
          reading = 'reads right'
        elif r > 0.9 and u < -0.9:
          reading = 'flipped top to bottom (mirror)'
        elif r < -0.9 and u > 0.9:
          reading = 'flipped left to right (mirror)'
        elif r < -0.9 and u < -0.9:
          reading = 'turned half a turn (upside down, not mirrored)'
        elif abs(r) < 0.1 and abs(u) < 0.1:
          reading = 'turned a quarter turn' + (' and mirrored' if winding > 0 else '')
        else:
          reading = 'oblique' + (' and mirrored' if winding > 0 else '')
        Say(f'{name}, {names[tile]}, {count}, {area:.1f}, {n}, {r:+.1f}, {u:+.1f}, {winding:+d}, {reading}')
  Flush('lock')


def Collar():
  mesh = Mesh(Load('Collar'))
  Say(f'Collar: {len(mesh.P)} vertices, {len(mesh.T)} triangles, {mesh.shellCount} shells')
  groups = defaultdict(list)
  for shell in range(mesh.shellCount):
    tris = mesh.ShellTriangles(shell)
    pts = mesh.P[mesh.T[tris].reshape(-1)]
    # congruence signature: materials, triangle count, area, and the sorted lengths of the shell's distinct edges
    lengths = np.sort(np.round(np.linalg.norm(mesh.P[mesh.T[tris]] - mesh.P[mesh.T[tris][:, [1, 2, 0]]], axis=2).reshape(-1), 3))
    key = ('/'.join(mesh.ShellMaterials(shell)), len(tris), round(float(mesh.area[tris].sum()), 2), tuple(lengths[::max(1, len(lengths) // 8)]))
    centre = (pts.max(axis=0) + pts.min(axis=0)) / 2
    size = pts.max(axis=0) - pts.min(axis=0)
    groups[key].append((centre, size, len(np.unique(mesh.T[tris].reshape(-1)))))
  Say('congruent shells: materials, triangles each, vertices each, area m2, copies, radius of centres, copies at each height, azimuths, box of one (m)')
  for key, members in sorted(groups.items(), key=lambda item: -len(item[1]) * item[0][1]):
    radii = sorted({round(float(np.hypot(c[0], c[2])), 1) for c, _, _ in members})
    heights = defaultdict(int)
    for c, _, _ in members:
      heights[round(float(c[1]), 1)] += 1
    azimuths = sorted({int(round(math.degrees(math.atan2(c[2], c[0])))) for c, _, _ in members}) if radii[-1] > 1 else []
    size = members[0][1]
    Say(f'  {key[0]}, {key[1]}, {members[0][2]}, {key[2]}, {len(members)}, r {radii}, y {dict(sorted(heights.items()))}, az {azimuths}, {size[0]:.2f} x {size[1]:.2f} x {size[2]:.2f}')
  Flush('collar')


SECTIONS = {'bytes': Bytes, 'blank': Blank, 'buried': Buried, 'box': Box, 'bell': Bell, 'hot': Hot, 'frame': Frame, 'tiles': Tiles, 'lock': Lock, 'collar': Collar}



def Members():
  """Slender members: shells, or the planar-face strips of one big shell, are too mixed to split by shell alone, so this
  measures every triangle's local thickness instead: from the centre of each triangle, the distance straight in (against its
  normal) to the first face it meets inside the same part. A strut's faces give its thickness; a wall's give the wall's depth."""
  Say('Thickness behind each visible face: the distance from a triangle\'s centre, against its normal, to the next face of the part.')
  Say('Members: faces whose thickness is under 1.5 m. px = thickness x px a metre: closest view of the part, tablet full station (1.7), phone full station (0.74).')
  Say('part, closest px a metre, member area m2, thickness m at the 10th / 50th / 90th percentile of member area, share of member area under 1 px: closest, tablet full, phone full')
  closest = {'DepotTier': 4.09, 'DepotTank': 4.1, 'ShipyardEnd': 7.79, 'ShipyardBay': 7.79, 'HabitatRing': 4.35, 'DockHub': 6.0, 'DockArm': 6.1, 'CommandCap': 11.15,
             'LabCore': 6.2, 'LabBoom': 6.22, 'ArrayMast': 6.2, 'ArrayTip': 6.2, 'Collar': 10.55, 'BuildFrame': 7.79, 'ShieldCoil': 8.88, 'Keel': 10.5,
             'CommandCore': 11.64, 'CommandDeck': 6.28}
  for name in STATION:
    mesh = Mesh(Load(name))
    buried = BuriedFlags(name, mesh)
    A = mesh.P[mesh.T[:, 0]]
    B = mesh.P[mesh.T[:, 1]]
    C = mesh.P[mesh.T[:, 2]]
    E1, E2 = B - A, C - A
    count = len(mesh.T)
    thickness = np.full(count, np.inf)
    origin = mesh.centroid - 1e-4 * mesh.FN
    direction = -mesh.FN
    chunk = max(16, int(3e6 // count))
    for start in range(0, count, chunk):
      stop = min(start + chunk, count)
      d = direction[start:stop]
      pv = np.cross(d[:, None, :], E2[None, :, :])
      det = np.einsum('tj,ptj->pt', E1, pv)
      ok = np.abs(det) > 1e-12
      inv = np.where(ok, 1.0 / np.where(ok, det, 1.0), 0.0)
      tv = origin[start:stop, None, :] - A[None, :, :]
      u = np.einsum('ptj,ptj->pt', tv, pv) * inv
      qv = np.cross(tv, E1[None, :, :])
      v = np.einsum('pj,ptj->pt', d, qv) * inv
      t = np.einsum('tj,ptj->pt', E2, qv) * inv
      hit = ok & (u >= -1e-6) & (v >= -1e-6) & (u + v <= 1 + 1e-6) & (t > 1e-5)
      t = np.where(hit, t, np.inf)
      thickness[start:stop] = t.min(axis=1)
    pick = ~buried & (thickness < 1.5)
    if not pick.any():
      Say(f'{name}: no member under 1.5 m')
      continue
    area = mesh.area[pick]
    th = thickness[pick]
    order = np.argsort(th)
    cum = np.cumsum(area[order]) / area.sum()
    q = [float(th[order][min(np.searchsorted(cum, x), len(th) - 1)]) for x in (0.1, 0.5, 0.9)]
    near = closest.get(name, 6.0)
    shares = [float(area[th * rate < 1.0].sum() / area.sum()) for rate in (near, 1.7, 0.74)]
    Say(f'{name}, {near}, {area.sum():.0f}, {q[0]:.2f} / {q[1]:.2f} / {q[2]:.2f}, {shares[0]:.2f}, {shares[1]:.2f}, {shares[2]:.2f}')
  Flush('members')


SECTIONS['members'] = Members

def Glass():
  """Agent 5's A5-08: where the glass faces sit in the atlas, at what density, and what the base texel there is."""
  Say('part, glass triangles, m2, share of area in tile 13, share under 8 texels a metre (one flat texel), texels a metre of the rest (median), emission image bound')
  image = emission = None
  for name in LIT:
    full = Full(name)
    mesh = full.mesh
    pick = mesh.TM == MATERIALS.index('glass')
    if not pick.any():
      continue
    area = mesh.area[pick]
    textured = full.textured[pick]
    bound = any('emissiveTexture' in prim.materialJson for prim in full.model.prims if prim.material == 'glass')
    if not textured.any():
      Say(f'{name}, {int(pick.sum())}, {area.sum():.1f}, glass carries no image, , , {bound}')
      continue
    inTile = full.tile[pick] == 13
    flat = full.density[pick] < 8.0
    rest = full.density[pick][~flat]
    Say(f'{name}, {int(pick.sum())}, {area.sum():.1f}, {area[inTile].sum() / area.sum():.2f}, {area[flat].sum() / area.sum():.2f}, '
        f'{float(np.median(rest)) if len(rest) else 0.0:.0f}, {bound}')
    if image is None and len(full.model.images) >= 3:
      image = np.asarray(Image.open(io.BytesIO(full.model.images[0])).convert('RGB')).astype(float) / 255.0
      emission = np.asarray(Image.open(io.BytesIO(full.model.images[2])).convert('RGB')).astype(float) / 255.0
  if image is not None:
    cell = image[3 * 512:4 * 512, 1 * 512:2 * 512]
    linear = np.where(cell <= 0.04045, cell / 12.92, ((cell + 0.055) / 1.055) ** 2.4)
    lum = linear @ np.array([0.2126, 0.7152, 0.0722])
    values, counts = np.unique((cell * 255).round().astype(int).reshape(-1, 3), axis=0, return_counts=True)
    order = np.argsort(-counts)
    Say(f'base colour, tile 13: {len(values)} colours; the commonest ' + '; '.join(f'{tuple(int(x) for x in values[k])} {counts[k] / counts.sum():.0%}' for k in order[:4])
        + f'; linear luminance mean {lum.mean():.3f}, least {lum.min():.3f}, most {lum.max():.3f}')
    scale = emission.shape[0] // 4
    lit = emission[3 * scale:4 * scale, 1 * scale:2 * scale].max(axis=2) > 0.02
    Say(f'emission image, tile 13: {lit.mean():.3%} of texels are not black')
  Flush('glass')


SECTIONS['glass'] = Glass

if __name__ == '__main__':
  for section in (sys.argv[1:] or list(SECTIONS)):
    SECTIONS[section]()
