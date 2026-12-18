"""Agent 4's read-only GLB reader for the model review of 18 December 2026.

Review tooling, not game code. It opens GameData/Models/<Part>.glb read-only and returns numpy arrays per primitive in the
part's own space (node transforms applied), with the raw attributes the game's Python loader does not keep (TANGENT, the
per-corner UV before welding). It writes nothing.

    from Glb import Load
    model = Load('SeatShip')
    model.prims        # list of Prim: material name, positions (n,3), normals (n,3), uvs (n,2) or None, tangents (n,4) or None, tris (m,3)
    model.empties      # name: (position (3,), minusZ (3,))
    model.lights       # list of (name, kind, position, candela, colour)
    model.images       # list of PNG bytes
    model.materials    # the JSON materials
"""

import json
import struct
from pathlib import Path

import numpy as np

ROOT = Path(__file__).resolve().parents[5]
MODELS = ROOT / 'GameData' / 'Models'
PARTS = ['Keel', 'DepotTier', 'DepotTank', 'ShipyardEnd', 'ShipyardBay', 'HabitatRing', 'DockHub', 'DockArm', 'CommandCore',
         'CommandDeck', 'CommandCap', 'LabCore', 'LabBoom', 'ArrayMast', 'ArrayTip', 'Collar', 'BuildFrame', 'ShieldField',
         'ShieldCoil', 'SeatShip', 'SurveyShip', 'GuardShip', 'Freighter', 'Settler', 'Trader', 'Raider', 'Exhaust']
SHIPS = ['SeatShip', 'SurveyShip', 'GuardShip', 'Freighter', 'Settler', 'Trader', 'Raider']
MATERIALS = ('hull', 'panel', 'glass', 'lamp', 'truss', 'accent', 'glow')
COMPONENTS = {'SCALAR': 1, 'VEC2': 2, 'VEC3': 3, 'VEC4': 4, 'MAT4': 16}
DTYPES = {5120: np.int8, 5121: np.uint8, 5122: np.int16, 5123: np.uint16, 5125: np.uint32, 5126: np.float32}


class Prim:
  pass


class Model:
  pass


def _Local(_node):
  if 'matrix' in _node:
    return np.array(_node['matrix'], dtype=np.float64).reshape(4, 4).T
  t = np.array(_node.get('translation', [0, 0, 0]), dtype=np.float64)
  x, y, z, w = _node.get('rotation', [0, 0, 0, 1])
  s = np.array(_node.get('scale', [1, 1, 1]), dtype=np.float64)
  r = np.array([[1 - 2 * (y * y + z * z), 2 * (x * y - z * w), 2 * (x * z + y * w)],
                [2 * (x * y + z * w), 1 - 2 * (x * x + z * z), 2 * (y * z - x * w)],
                [2 * (x * z - y * w), 2 * (y * z + x * w), 1 - 2 * (x * x + y * y)]])
  m = np.eye(4)
  m[:3, :3] = r * s
  m[:3, 3] = t
  return m


def Load(_name):
  data = (MODELS / f'{_name}.glb').read_bytes()
  length, _ = struct.unpack_from('<II', data, 12)
  doc = json.loads(data[20:20 + length].decode('utf-8'))
  binAt = 20 + length + 8
  binary = data[binAt:]

  def Accessor(_at):
    accessor = doc['accessors'][_at]
    view = doc['bufferViews'][accessor['bufferView']]
    count = accessor['count']
    comps = COMPONENTS[accessor['type']]
    dtype = np.dtype(DTYPES[accessor['componentType']])
    offset = view.get('byteOffset', 0) + accessor.get('byteOffset', 0)
    stride = view.get('byteStride', 0) or dtype.itemsize * comps
    if stride == dtype.itemsize * comps:
      return np.frombuffer(binary, dtype=dtype, count=count * comps, offset=offset).reshape(count, comps).copy()
    out = np.zeros((count, comps), dtype=dtype)
    for i in range(count):
      out[i] = np.frombuffer(binary, dtype=dtype, count=comps, offset=offset + i * stride)
    return out

  model = Model()
  model.name = _name
  model.doc = doc
  model.materials = doc.get('materials', [])
  model.prims = []
  model.empties = {}
  model.lights = []
  model.nodeNames = []
  model.images = []
  for image in doc.get('images', []):
    view = doc['bufferViews'][image['bufferView']]
    model.images.append(bytes(binary[view.get('byteOffset', 0):view.get('byteOffset', 0) + view['byteLength']]))
  lightDefs = doc.get('extensions', {}).get('KHR_lights_punctual', {}).get('lights', [])
  scene = doc['scenes'][doc.get('scene', 0)]
  stack = [(at, np.eye(4)) for at in scene.get('nodes', [])]
  while stack:
    at, parent = stack.pop()
    node = doc['nodes'][at]
    world = parent @ _Local(node)
    for child in node.get('children', []):
      stack.append((child, world))
    light = node.get('extensions', {}).get('KHR_lights_punctual')
    if light is not None:
      define = lightDefs[light['light']]
      model.lights.append((node.get('name'), define.get('type'), world[:3, 3].copy(), define.get('intensity', 1.0), define.get('color', [1, 1, 1])))
    if 'mesh' in node:
      model.nodeNames.append((node.get('name'), world.copy()))
      normalMatrix = np.linalg.inv(world[:3, :3]).T
      mirrored = np.linalg.det(world[:3, :3]) < 0
      for primitive in doc['meshes'][node['mesh']]['primitives']:
        prim = Prim()
        attributes = primitive['attributes']
        positions = Accessor(attributes['POSITION']).astype(np.float64)
        prim.positions = positions @ world[:3, :3].T + world[:3, 3]
        prim.normals = None
        if 'NORMAL' in attributes:
          normals = Accessor(attributes['NORMAL']).astype(np.float64) @ normalMatrix.T
          prim.normals = normals / np.maximum(np.linalg.norm(normals, axis=1, keepdims=True), 1e-30)
        prim.uvs = Accessor(attributes['TEXCOORD_0']).astype(np.float64) if 'TEXCOORD_0' in attributes else None
        prim.tangents = None
        if 'TANGENT' in attributes:
          tangents = Accessor(attributes['TANGENT']).astype(np.float64)
          tangents[:, :3] = tangents[:, :3] @ world[:3, :3].T
          prim.tangents = tangents
        if 'indices' in primitive:
          tris = Accessor(primitive['indices']).astype(np.int64).reshape(-1, 3)
        else:
          tris = np.arange(len(positions), dtype=np.int64).reshape(-1, 3)
        if mirrored:
          tris = tris[:, [0, 2, 1]]
        prim.tris = tris
        material = doc['materials'][primitive['material']]
        prim.material = material.get('name')
        prim.materialJson = material
        prim.node = node.get('name')
        prim.attributes = sorted(attributes)
        model.prims.append(prim)
    elif 'camera' not in node and light is None and isinstance(node.get('name'), str):
      minusZ = -world[:3, 2]
      model.empties[node['name']] = (world[:3, 3].copy(), minusZ / max(np.linalg.norm(minusZ), 1e-30))
  return model


def Soup(_model, _materials=None):
  """Every triangle of the model as one soup: positions (n,3), normals, uvs (zeros where none), material index per vertex,
  tris (m,3) into them, and the material index of each triangle."""
  positions, normals, uvs, mats, tris, triMats = [], [], [], [], [], []
  base = 0
  for prim in _model.prims:
    if _materials is not None and prim.material not in _materials:
      continue
    n = len(prim.positions)
    positions.append(prim.positions)
    normals.append(prim.normals if prim.normals is not None else np.zeros((n, 3)))
    uvs.append(prim.uvs if prim.uvs is not None else np.zeros((n, 2)))
    index = MATERIALS.index(prim.material)
    mats.append(np.full(n, index))
    tris.append(prim.tris + base)
    triMats.append(np.full(len(prim.tris), index))
    base += n
  if not positions:
    return None
  return (np.vstack(positions), np.vstack(normals), np.vstack(uvs), np.concatenate(mats), np.vstack(tris), np.concatenate(triMats))


def Weld(_positions, _tolerance=1e-4):
  keys = np.round(_positions / _tolerance).astype(np.int64)
  _, inverse = np.unique(keys, axis=0, return_inverse=True)
  return inverse.reshape(-1)
