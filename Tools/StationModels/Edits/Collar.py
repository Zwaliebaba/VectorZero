#!/usr/bin/env python3
"""The Collar's new form, of the models review of 18 December 2026 (its backlog's B6, the owner's answer 8).

usage: python3 Tools/StationModels/Edits/Collar.py --write

A record of one edit and not a generator: it replaces the mesh of GameData/Models/Collar.glb and keeps everything
else the file holds, its materials with their images and its Top. Run again it writes the same file over whatever
the owner has made of the Collar since, so it asks for --write and is not part of any build.

The form, in Blender's axes, Z up the spire and metres:
- a foot plate and a head plate, 12 sides of r 7.0 m and 0.6 m thick, the spine's one socket: a corner at -180 degrees;
- inside each a reveal of the panel material, r 6.6 m and 0.4 m tall;
- a spine of r 6.0 m between them, with one band of the accent material, 0.6 m tall and flush;
- six stub arms of the hull material, 1.2 m square, from the spine's faces to a housing of the panel material that
  ends at r 12.0 m; in each housing's outer face a recess 0.2 m deep with a lamp strip 0.5 m by 1.5 m at its floor.

No ring, no strut and nothing of the truss material. Every face is flat. A hull or panel face lies on the plain tile
of the shared sheet, as the plain faces of every part do.

It needs Blender's Python module, bpy. The lamp's material is taken from DockArm.glb, so the palette stays one.
"""

import math
import sys
from pathlib import Path

import bpy  # first: it brings bmesh and mathutils with it

import bmesh  # noqa: E402, I100
from mathutils import Vector  # noqa: E402

ROOT = Path(__file__).resolve().parents[3]
MODELS = ROOT / 'GameData' / 'Models'

SIDES = 12
FIRST_DEGREES = -180.0
PLATE_RADIUS = 7.0
PLATE_THICK = 0.6
REVEAL_RADIUS = 6.6
REVEAL_TALL = 0.4
SPINE_RADIUS = 6.0
TOP = 14.0
BAND_FOOT = 9.6
BAND_TALL = 0.6
ARMS = 6
ARM_HALF = 0.6
ARM_MIDDLE = 7.0
HOUSING_FROM = 11.4
HOUSING_TO = 12.0
HOUSING_HALF_WIDE = 0.75
HOUSING_HALF_TALL = 1.25
STRIP_HALF_WIDE = 0.25
STRIP_HALF_TALL = 0.75
RECESS_DEEP = 0.2
# The plain tile of the shared sheet, in Blender's UV, and how much of it a metre takes.
PLAIN_TILE = (0.125, 0.875)
UV_A_METRE = 1.0 / 1100.0


def Corner(_radius, _index, _z):
  angle = math.radians(FIRST_DEGREES + 360.0 / SIDES * _index)
  return Vector((_radius * math.cos(angle), _radius * math.sin(angle), _z))


class Builder:
  def __init__(self, _mesh, _slots):
    self.mesh = _mesh
    self.slots = _slots
    self.bm = bmesh.new()
    self.uv = self.bm.loops.layers.uv.new('UVMap')

  def Face(self, _corners, _material, _outward):
    """A flat face through _corners, wound so that its normal has a positive dot with _outward."""
    corners = [Vector(corner) for corner in _corners]
    normal = (corners[1] - corners[0]).cross(corners[2] - corners[0])
    if normal.dot(_outward) < 0:
      corners.reverse()
    face = self.bm.faces.new([self.bm.verts.new(corner) for corner in corners])
    face.material_index = self.slots[_material]
    face.smooth = False
    face.normal_update()
    # Laid flat on the plain tile, a metre the same size on every face.
    middle = sum(corners, Vector()) / len(corners)
    along = (corners[1] - corners[0]).normalized()
    across = face.normal.cross(along)
    for loop in face.loops:
      offset = loop.vert.co - middle
      loop[self.uv].uv = (PLAIN_TILE[0] + offset.dot(along) * UV_A_METRE, PLAIN_TILE[1] + offset.dot(across) * UV_A_METRE)

  def Wall(self, _radius, _foot, _head, _material):
    for side in range(SIDES):
      low, next_low = Corner(_radius, side, _foot), Corner(_radius, side + 1, _foot)
      outward = (low + next_low) * 0.5
      outward.z = 0.0
      self.Face([low, next_low, Corner(_radius, side + 1, _head), Corner(_radius, side, _head)], _material, outward)

  def Cap(self, _radius, _z, _material, _up):
    self.Face([Corner(_radius, side, _z) for side in range(SIDES)], _material, Vector((0.0, 0.0, 1.0 if _up else -1.0)))

  def Step(self, _inner, _outer, _z, _material, _up):
    for side in range(SIDES):
      self.Face([Corner(_inner, side, _z), Corner(_outer, side, _z), Corner(_outer, side + 1, _z), Corner(_inner, side + 1, _z)],
                _material, Vector((0.0, 0.0, 1.0 if _up else -1.0)))

  def Arm(self, _degrees):
    angle = math.radians(_degrees)
    out = Vector((math.cos(angle), math.sin(angle), 0.0))
    side = Vector((-math.sin(angle), math.cos(angle), 0.0))
    up = Vector((0.0, 0.0, 1.0))

    def At(_out, _side, _up):
      return out * _out + side * _side + up * (ARM_MIDDLE + _up)

    def Ring(_from, _to, _half_wide, _half_tall, _material):
      # The four long faces of a box from _from to _to along the arm.
      for a, b, outward in (((-1, -1), (1, -1), -up), ((1, -1), (1, 1), side), ((1, 1), (-1, 1), up), ((-1, 1), (-1, -1), -side)):
        self.Face([At(_from, a[0] * _half_wide, a[1] * _half_tall), At(_from, b[0] * _half_wide, b[1] * _half_tall),
                   At(_to, b[0] * _half_wide, b[1] * _half_tall), At(_to, a[0] * _half_wide, a[1] * _half_tall)], _material, outward)

    def Frame(_at, _outer_wide, _outer_tall, _inner_wide, _inner_tall, _material, _outward):
      # A face with a hole in it: four faces round the hole.
      for low, high in (((-_outer_wide, -_outer_tall), (_outer_wide, -_inner_tall)), ((-_outer_wide, _inner_tall), (_outer_wide, _outer_tall)),
                        ((-_outer_wide, -_inner_tall), (-_inner_wide, _inner_tall)), ((_inner_wide, -_inner_tall), (_outer_wide, _inner_tall))):
        self.Face([At(_at, low[0], low[1]), At(_at, high[0], low[1]), At(_at, high[0], high[1]), At(_at, low[0], high[1])], _material, _outward)

    # The spine's face stands at the spine's apothem, where the arm begins.
    Ring(SPINE_RADIUS * math.cos(math.pi / SIDES), HOUSING_FROM, ARM_HALF, ARM_HALF, 'hull')
    Ring(HOUSING_FROM, HOUSING_TO, HOUSING_HALF_WIDE, HOUSING_HALF_TALL, 'panel')
    Frame(HOUSING_FROM, HOUSING_HALF_WIDE, HOUSING_HALF_TALL, ARM_HALF, ARM_HALF, 'panel', -out)
    Frame(HOUSING_TO, HOUSING_HALF_WIDE, HOUSING_HALF_TALL, STRIP_HALF_WIDE, STRIP_HALF_TALL, 'panel', out)
    floor = HOUSING_TO - RECESS_DEEP
    for a, b, outward in (((-1, -1), (1, -1), up), ((1, -1), (1, 1), -side), ((1, 1), (-1, 1), -up), ((-1, 1), (-1, -1), side)):
      self.Face([At(floor, a[0] * STRIP_HALF_WIDE, a[1] * STRIP_HALF_TALL), At(floor, b[0] * STRIP_HALF_WIDE, b[1] * STRIP_HALF_TALL),
                 At(HOUSING_TO, b[0] * STRIP_HALF_WIDE, b[1] * STRIP_HALF_TALL), At(HOUSING_TO, a[0] * STRIP_HALF_WIDE, a[1] * STRIP_HALF_TALL)],
                'panel', outward)
    self.Face([At(floor, -STRIP_HALF_WIDE, -STRIP_HALF_TALL), At(floor, STRIP_HALF_WIDE, -STRIP_HALF_TALL),
               At(floor, STRIP_HALF_WIDE, STRIP_HALF_TALL), At(floor, -STRIP_HALF_WIDE, STRIP_HALF_TALL)], 'lamp', out)

  def Build(self):
    reveal_foot = PLATE_THICK
    spine_foot = PLATE_THICK + REVEAL_TALL
    spine_head = TOP - PLATE_THICK - REVEAL_TALL
    reveal_head = TOP - PLATE_THICK
    self.Cap(PLATE_RADIUS, 0.0, 'hull', False)
    self.Wall(PLATE_RADIUS, 0.0, reveal_foot, 'hull')
    self.Step(REVEAL_RADIUS, PLATE_RADIUS, reveal_foot, 'hull', True)
    self.Wall(REVEAL_RADIUS, reveal_foot, spine_foot, 'panel')
    self.Step(SPINE_RADIUS, REVEAL_RADIUS, spine_foot, 'panel', True)
    self.Wall(SPINE_RADIUS, spine_foot, BAND_FOOT, 'hull')
    self.Wall(SPINE_RADIUS, BAND_FOOT, BAND_FOOT + BAND_TALL, 'accent')
    self.Wall(SPINE_RADIUS, BAND_FOOT + BAND_TALL, spine_head, 'hull')
    self.Step(SPINE_RADIUS, REVEAL_RADIUS, spine_head, 'panel', False)
    self.Wall(REVEAL_RADIUS, spine_head, reveal_head, 'panel')
    self.Step(REVEAL_RADIUS, PLATE_RADIUS, reveal_head, 'hull', False)
    self.Wall(PLATE_RADIUS, reveal_head, TOP, 'hull')
    self.Cap(PLATE_RADIUS, TOP, 'hull', True)
    # An arm at the middle of every other face of the spine.
    for arm in range(ARMS):
      self.Arm(FIRST_DEGREES + 180.0 / SIDES + 360.0 / ARMS * arm)
    # The exporter gives tangents to triangles and quads alone, so the two 12-sided caps are cut into triangles.
    bmesh.ops.triangulate(self.bm, faces=[face for face in self.bm.faces if len(face.verts) > 4])
    self.bm.to_mesh(self.mesh)
    self.bm.free()


def Main():
  if sys.argv[1:] != ['--write']:
    print(__doc__)
    return 2
  path = MODELS / 'Collar.glb'
  bpy.ops.wm.read_factory_settings(use_empty=True)
  bpy.ops.import_scene.gltf(filepath=str(path))
  collar = next(thing for thing in bpy.context.scene.objects if thing.type == 'MESH')
  kept = set(bpy.data.objects)
  # The lamp's material, from a part that has one.
  bpy.ops.import_scene.gltf(filepath=str(MODELS / 'DockArm.glb'))
  lamp = bpy.data.materials['lamp']
  for thing in [thing for thing in bpy.data.objects if thing not in kept]:
    bpy.data.objects.remove(thing)
  materials = {material.name: material for material in collar.data.materials}
  materials['lamp'] = lamp
  collar.data.name = 'Collar-before'
  mesh = bpy.data.meshes.new('Collar')
  slots = {}
  for name in ('hull', 'panel', 'accent', 'lamp'):
    slots[name] = len(mesh.materials)
    mesh.materials.append(materials[name])
  Builder(mesh, slots).Build()
  collar.data = mesh
  bpy.ops.object.select_all(action='SELECT')
  # Tools/StationModels/README.md, section 2: the export's settings.
  bpy.ops.export_scene.gltf(filepath=str(path), export_format='GLB', use_selection=True, export_yup=True, export_apply=True,
                            export_normals=True, export_texcoords=True, export_tangents=True, export_materials='EXPORT',
                            export_image_format='AUTO', export_lights=True, export_import_convert_lighting_mode='SPEC',
                            export_draco_mesh_compression_enable=False)
  print(f'Wrote {path}')
  return 0


if __name__ == '__main__':
  sys.exit(Main())
