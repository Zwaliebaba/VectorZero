"""The shared inventory of the model review: every GameData/Models/*.glb measured as the game's loader reads it.

usage: python3 Inventory.py OUT_DIR

Review tooling, not game code. It reads the files and writes Inventory.csv, Inventory.md and Topology.csv to OUT_DIR.
It changes nothing under GameData/. The runtime figures (vertices, triangles, bounds, lights, points, images) come from
Tools/StationModels/GltfModel.py, the Python mirror of NeuronClient/GltfModel.cpp; the raw figures come from the GLB's
own JSON; the topology figures are this script's own arithmetic over the loader's vertices, with numpy.
"""

import csv
import json
import math
import struct
import sys
from collections import Counter, defaultdict
from pathlib import Path

import numpy as np

ROOT = Path(__file__).resolve().parents[5]
sys.path.insert(0, str(ROOT / 'Tools' / 'StationModels'))

from GltfModel import MATERIAL_NAMES, ReadGltf, TableSize  # noqa: E402
from PartNames import PART_IDS, REQUIRED_NODES  # noqa: E402

MODELS = ROOT / 'GameData' / 'Models'
VERTEX_BYTES = 52
INDEX_BYTES = 4
SLOTS = ('base', 'emission', 'normal')


def RawJson(_bytes):
  length, kind = struct.unpack_from('<II', _bytes, 12)
  return json.loads(_bytes[20:20 + length].decode('utf-8')), 20 + length


def ImageBytes(_document, _bytes, _binaryAt):
  sizes = []
  for image in _document.get('images', []):
    view = _document['bufferViews'][image['bufferView']]
    sizes.append(view['byteLength'])
  return sizes


def Weld(_positions, _tolerance=1e-4):
  """Vertices welded by position, to a tenth of a millimetre: the index of each vertex's welded point."""
  keys = np.round(_positions / _tolerance).astype(np.int64)
  _, inverse = np.unique(keys, axis=0, return_inverse=True)
  return inverse.reshape(-1)


def Topology(_part):
  positions = np.array([vertex[0] for vertex in _part.vertices], dtype=np.float64)
  normals = np.array([vertex[1] for vertex in _part.vertices], dtype=np.float64)
  materials = np.array([vertex[2] for vertex in _part.vertices], dtype=np.int64)
  triangles = np.array(_part.indices, dtype=np.int64).reshape(-1, 3)
  welded = Weld(positions)
  points = int(welded.max()) + 1
  a, b, c = (positions[triangles[:, at]] for at in range(3))
  cross = np.cross(b - a, c - a)
  area = 0.5 * np.linalg.norm(cross, axis=1)
  faceNormal = cross / np.maximum(np.linalg.norm(cross, axis=1, keepdims=True), 1e-30)

  # Edges over welded points: an edge two triangles share is closed; one is open; more is non-manifold.
  corner = welded[triangles]
  edges = Counter()
  directed = Counter()
  for i, j in ((0, 1), (1, 2), (2, 0)):
    for u, v in zip(corner[:, i], corner[:, j]):
      edges[(min(u, v), max(u, v))] += 1
      directed[(u, v)] += 1
  openEdges = sum(1 for count in edges.values() if count == 1)
  manyEdges = sum(1 for count in edges.values() if count > 2)
  # A closed edge both of whose triangles run the same way along it is wound inconsistently.
  flipped = sum(1 for (u, v), count in directed.items() if count == 2 and edges[(min(u, v), max(u, v))] == 2)

  # Shells: connected sets of triangles over welded points (union-find).
  parent = list(range(points))

  def Find(_x):
    while parent[_x] != _x:
      parent[_x] = parent[parent[_x]]
      _x = parent[_x]
    return _x

  for tri in corner:
    ra, rb, rc = Find(tri[0]), Find(tri[1]), Find(tri[2])
    parent[rb] = ra
    parent[rc] = ra
  roots = np.array([Find(tri[0]) for tri in corner])
  shellIds, shellOf = np.unique(roots, return_inverse=True)
  shellCount = len(shellIds)
  # A shell is closed when none of its edges is open; its signed volume says whether it is wound outward.
  rootOfPoint = np.array([Find(p) for p in range(points)])
  openByShell = Counter()
  for (u, v), count in edges.items():
    if count == 1:
      openByShell[rootOfPoint[u]] += 1
  signed = np.einsum('ij,ij->i', a, np.cross(b, c)) / 6.0
  volumeByShell = np.bincount(shellOf, weights=signed, minlength=shellCount)
  trianglesByShell = np.bincount(shellOf, minlength=shellCount)
  closedShells = 0
  insideOut = 0
  openShells = 0
  for at, root in enumerate(shellIds):
    if openByShell[root] == 0:
      closedShells += 1
      if volumeByShell[at] < -1e-9:
        insideOut += 1
    else:
      openShells += 1

  # Shading: a corner whose vertex normal is its triangle's own is flat; a welded point drawn with several normals is a hard edge.
  cornerNormals = normals[triangles]
  agree = np.einsum('tcj,tj->tc', cornerNormals, faceNormal)
  flatTriangles = int(np.sum(np.all(agree > 0.9999, axis=1)))
  against = int(np.sum(np.any(agree < 0.0, axis=1)))
  normalsAtPoint = defaultdict(set)
  for vertex, point in enumerate(welded):
    normalsAtPoint[point].add(tuple(np.round(normals[vertex], 3)))
  splitPoints = sum(1 for held in normalsAtPoint.values() if len(held) > 1)

  # Edge treatment: dihedral angles at closed edges. A bevel shows as many edges of 20 to 70 degrees; a bare box as 90.
  triOfEdge = defaultdict(list)
  for t, tri in enumerate(corner):
    for i, j in ((0, 1), (1, 2), (2, 0)):
      triOfEdge[(min(tri[i], tri[j]), max(tri[i], tri[j]))].append(t)
  angles = []
  lengths = []
  for (u, v), tris in triOfEdge.items():
    if len(tris) == 2:
      dot = float(np.clip(np.dot(faceNormal[tris[0]], faceNormal[tris[1]]), -1.0, 1.0))
      angles.append(math.degrees(math.acos(dot)))
  angles = np.array(angles) if angles else np.zeros(1)
  sharp90 = int(np.sum((angles > 80.0) & (angles < 100.0)))
  bevelLike = int(np.sum((angles > 20.0) & (angles <= 70.0)))
  soft = int(np.sum((angles > 1.0) & (angles <= 20.0)))
  coplanar = int(np.sum(angles <= 1.0))
  acute = int(np.sum(angles >= 100.0))

  edgeLengths = np.concatenate([np.linalg.norm(b - a, axis=1), np.linalg.norm(c - b, axis=1), np.linalg.norm(a - c, axis=1)])
  longest = np.maximum.reduce([np.linalg.norm(b - a, axis=1), np.linalg.norm(c - b, axis=1), np.linalg.norm(a - c, axis=1)])
  # A sliver: a triangle whose height on its longest edge is under a fiftieth of that edge.
  height = 2.0 * area / np.maximum(longest, 1e-30)
  slivers = int(np.sum(height < longest / 50.0))

  # UVs: the texel density of a 1,024-pixel image, in pixels a metre, where the part has images.
  density = None
  uvLow = uvHigh = None
  uvOutside = None
  if _part.textures:
    uvs = np.array(_part.uvs, dtype=np.float64)
    ua, ub, uc = (uvs[triangles[:, at]] for at in range(3))
    uvArea = 0.5 * np.abs((ub[:, 0] - ua[:, 0]) * (uc[:, 1] - ua[:, 1]) - (uc[:, 0] - ua[:, 0]) * (ub[:, 1] - ua[:, 1]))
    textured = np.isin(materials[triangles[:, 0]], [material for material, _ in _part.textures])
    use = textured & (area > 1e-9) & (uvArea > 1e-12)
    if np.any(use):
      perTriangle = np.sqrt(uvArea[use] / area[use])  # UV units a metre
      order = np.argsort(perTriangle)
      weights = area[use][order]
      cumulative = np.cumsum(weights) / np.sum(weights)
      density = tuple(float(perTriangle[order][np.searchsorted(cumulative, q)]) for q in (0.05, 0.5, 0.95))
      uvLow = uvs.min(axis=0)
      uvHigh = uvs.max(axis=0)
      centroid = (ua + ub + uc) / 3.0
      outside = np.any((centroid < 0.0) | (centroid > 1.0), axis=1)
      uvOutside = float(np.sum(area[use & outside]) / np.sum(area[use]))
    zeroUv = int(np.sum(textured & (uvArea <= 1e-12)))
  else:
    zeroUv = 0

  areaByMaterial = np.bincount(materials[triangles[:, 0]], weights=area, minlength=len(MATERIAL_NAMES))
  trianglesByMaterial = np.bincount(materials[triangles[:, 0]], minlength=len(MATERIAL_NAMES))
  return {
    'weldedPoints': points,
    'openEdges': openEdges,
    'nonManifoldEdges': manyEdges,
    'inconsistentEdges': flipped,
    'shells': shellCount,
    'closedShells': closedShells,
    'openShells': openShells,
    'insideOutClosedShells': insideOut,
    'largestShellTriangles': int(trianglesByShell.max()),
    'flatTriangles': flatTriangles,
    'normalAgainstFace': against,
    'hardPoints': splitPoints,
    'edges90': sharp90,
    'edgesBevel20to70': bevelLike,
    'edgesSoft1to20': soft,
    'edgesCoplanar': coplanar,
    'edgesOver100': acute,
    'slivers': slivers,
    'shortestEdgeMeters': float(edgeLengths[edgeLengths > 0].min()),
    'medianEdgeMeters': float(np.median(edgeLengths)),
    'surfaceSquareMeters': float(area.sum()),
    'areaByMaterial': areaByMaterial,
    'trianglesByMaterial': trianglesByMaterial,
    'uvDensity': density,
    'uvLow': uvLow,
    'uvHigh': uvHigh,
    'uvOutsideShare': uvOutside,
    'zeroAreaUvTriangles': zeroUv,
  }


def Main():
  out = Path(sys.argv[1])
  out.mkdir(parents=True, exist_ok=True)
  rows = []
  topologyRows = []
  totalVertices = totalIndices = totalFileBytes = 0
  digests = {}
  for name, number in sorted(PART_IDS.items(), key=lambda item: item[1]):
    path = MODELS / f'{name}.glb'
    data = path.read_bytes()
    part = ReadGltf(data)
    document, binaryAt = RawJson(data)
    triangles = len(part.indices) // 3
    size = [part.high[at] - part.low[at] for at in range(3)]
    topology = Topology(part)
    primitives = sum(len(mesh.get('primitives', [])) for mesh in document.get('meshes', []))
    attributes = set()
    for mesh in document.get('meshes', []):
      for primitive in mesh.get('primitives', []):
        attributes |= set(primitive.get('attributes', {}))
    imageSizes = ImageBytes(document, data, binaryAt)
    for digest, dims, bytes_ in zip(part.imageDigests, part.images, imageSizes):
      digests.setdefault(digest, (dims, bytes_, set()))[2].add(name)
    slots = sorted({f'{MATERIAL_NAMES[material]}:{SLOTS[slot]}' for material, slot in part.textures})
    used = [MATERIAL_NAMES[at] for at in range(len(MATERIAL_NAMES)) if topology['trianglesByMaterial'][at] > 0]
    lights = [(light.kind, round(light.intensity)) for light in part.lights]
    row = {
      'number': number,
      'part': name,
      'fileBytes': len(data),
      'meshBytesInFile': len(data) - sum(imageSizes),
      'imageBytesInFile': sum(imageSizes),
      'vertices': len(part.vertices),
      'triangles': triangles,
      'tableBytes': len(part.vertices) * VERTEX_BYTES + len(part.indices) * INDEX_BYTES,
      'sizeX': round(size[0], 2),
      'sizeY': round(size[1], 2),
      'sizeZ': round(size[2], 2),
      'lowY': round(part.low[1], 2),
      'highY': round(part.high[1], 2),
      'materials': ' '.join(used),
      'primitives': primitives,
      'attributes': ' '.join(sorted(attributes)),
      'images': len(part.images),
      'imagePixels': ' '.join(f'{w}x{h}' for w, h in part.images),
      'textureSlots': ' '.join(slots),
      'lights': len(part.lights),
      'lightCandela': ' '.join(f'{kind}:{candela}' for kind, candela in lights),
      'points': ' '.join(sorted(part.attaches)),
      'requiredPoints': ' '.join(REQUIRED_NODES.get(name, [])),
      'droppedTriangles': part.dropped,
      'glow': part.glow,
    }
    rows.append(row)
    density = topology['uvDensity']
    topologyRows.append({
      'part': name,
      'vertices': len(part.vertices),
      'weldedPoints': topology['weldedPoints'],
      'vertexPerPoint': round(len(part.vertices) / topology['weldedPoints'], 2),
      'triangles': triangles,
      'shells': topology['shells'],
      'closedShells': topology['closedShells'],
      'openShells': topology['openShells'],
      'insideOutClosedShells': topology['insideOutClosedShells'],
      'largestShellTriangles': topology['largestShellTriangles'],
      'openEdges': topology['openEdges'],
      'nonManifoldEdges': topology['nonManifoldEdges'],
      'inconsistentEdges': topology['inconsistentEdges'],
      'flatTriangleShare': round(topology['flatTriangles'] / triangles, 3),
      'normalAgainstFace': topology['normalAgainstFace'],
      'edges90': topology['edges90'],
      'edgesBevel20to70': topology['edgesBevel20to70'],
      'edgesSoft1to20': topology['edgesSoft1to20'],
      'edgesCoplanar': topology['edgesCoplanar'],
      'edgesOver100': topology['edgesOver100'],
      'slivers': topology['slivers'],
      'shortestEdgeMeters': round(topology['shortestEdgeMeters'], 4),
      'medianEdgeMeters': round(topology['medianEdgeMeters'], 3),
      'surfaceSquareMeters': round(topology['surfaceSquareMeters'], 1),
      'trianglesPerSquareMeter': round(triangles / topology['surfaceSquareMeters'], 3),
      **{f'area_{MATERIAL_NAMES[at]}': round(float(topology['areaByMaterial'][at]), 1) for at in range(len(MATERIAL_NAMES))},
      **{f'tris_{MATERIAL_NAMES[at]}': int(topology['trianglesByMaterial'][at]) for at in range(len(MATERIAL_NAMES))},
      'uvPerMeter_p05': round(density[0], 5) if density else '',
      'uvPerMeter_p50': round(density[1], 5) if density else '',
      'uvPerMeter_p95': round(density[2], 5) if density else '',
      'uvLow': ' '.join(f'{value:.3f}' for value in topology['uvLow']) if topology['uvLow'] is not None else '',
      'uvHigh': ' '.join(f'{value:.3f}' for value in topology['uvHigh']) if topology['uvHigh'] is not None else '',
      'uvOutside01Share': round(topology['uvOutsideShare'], 3) if topology['uvOutsideShare'] is not None else '',
      'zeroAreaUvTriangles': topology['zeroAreaUvTriangles'],
    })
    totalVertices += len(part.vertices)
    totalIndices += len(part.indices)
    totalFileBytes += len(data)

  with open(out / 'Inventory.csv', 'w', newline='') as file:
    writer = csv.DictWriter(file, fieldnames=list(rows[0]))
    writer.writeheader()
    writer.writerows(rows)
  with open(out / 'Topology.csv', 'w', newline='') as file:
    writer = csv.DictWriter(file, fieldnames=list(topologyRows[0]))
    writer.writeheader()
    writer.writerows(topologyRows)

  table = TableSize(len(rows), totalVertices, totalIndices)
  lines = ['# Inventory of GameData/Models, as the loader reads it', '',
           f'{len(rows)} parts, {totalVertices} vertices, {totalIndices // 3} triangles, {table} bytes as the runtime table '
           f'(52-byte vertices, 4-byte indices), {totalFileBytes} bytes of files.', '',
           '| # | Part | File kB | Verts | Tris | X m | Y m | Z m | Materials | Images | Lights | Points |',
           '|---:|---|---:|---:|---:|---:|---:|---:|---|---|---:|---|']
  for row in rows:
    lines.append(f"| {row['number']} | {row['part']} | {row['fileBytes'] / 1000:.0f} | {row['vertices']} | {row['triangles']} | "
                 f"{row['sizeX']} | {row['sizeY']} | {row['sizeZ']} | {row['materials']} | {row['textureSlots'] or '-'} | "
                 f"{row['lights']} | {row['points'] or '-'} |")
  lines += ['', '## Distinct images', '', '| Pixels | PNG bytes | Used by |', '|---|---:|---|']
  for digest, (dims, bytes_, users) in digests.items():
    lines.append(f'| {dims[0]} x {dims[1]} | {bytes_} | {len(users)} parts: {", ".join(sorted(users))} |')
  (out / 'Inventory.md').write_text('\n'.join(lines) + '\n')
  print('\n'.join(lines))


if __name__ == '__main__':
  Main()
