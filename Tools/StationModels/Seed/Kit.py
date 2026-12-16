"""The kit every part script builds with: a bmesh under a stack of transforms, and a few solids.

Space is the game's, as the baked table has it: right-handed, +Y along the spire toward the mast, metres,
a front face counter-clockwise. Blender is used for its mesh and its normals, never for its Z-up habit.

Every position is rounded to a millimetre as it is made, so the sines and cosines a platform's maths
library gives cannot reach the baked bytes.
"""

import math
from contextlib import contextmanager

import bpy  # first: bmesh and mathutils are Blender's, and load only once it has
import bmesh
from mathutils import Matrix, Vector

# The table's bytes are promised for one version of Blender: the one requirements.txt pins.
BLENDER_VERSION = bpy.app.version_string

HULL = 0
PANEL = 1
GLASS = 2
LAMP = 3
TRUSS = 4
ACCENT = 5
# Light and never a solid: the faint emission of a thin plasma, drawn added over the station (C-21, D305).
GLOW = 6
MATERIAL_NAMES = ('hull', 'panel', 'glass', 'lamp', 'truss', 'accent', 'glow')

MILLIMETERS_PER_METER = 1000.0
# A round solid of fewer sides than this is drawn faceted: its long edges are sharp.
SMOOTH_FROM_SEGMENTS = 8


def Translate(_x, _y, _z):
  return Matrix.Translation(Vector((_x, _y, _z)))


def Yaw(_degrees):
  """A turn about the spire's axis, +Y."""
  return Matrix.Rotation(math.radians(_degrees), 4, 'Y')


def Pitch(_degrees):
  return Matrix.Rotation(math.radians(_degrees), 4, 'X')


def Roll(_degrees):
  return Matrix.Rotation(math.radians(_degrees), 4, 'Z')


def Scale(_x, _y, _z):
  return Matrix.Diagonal(Vector((_x, _y, _z, 1.0)))


def Frame(_origin, _direction):
  """The transform that carries the origin to _origin and +Y to _direction."""
  direction = Vector(_direction).normalized()
  if direction.y < -0.999999:
    rotation = Matrix.Rotation(math.pi, 4, 'X')
  else:
    rotation = Vector((0.0, 1.0, 0.0)).rotation_difference(direction).to_matrix().to_4x4()
  return Matrix.Translation(Vector(_origin)) @ rotation


def Circle(_radius, _segments, _phaseDegrees=0.0):
  """Points of a regular polygon in a plane, as (u, v) pairs, counter-clockwise."""
  points = []
  for index in range(_segments):
    angle = math.radians(_phaseDegrees) + 2.0 * math.pi * index / _segments
    points.append((_radius * math.cos(angle), _radius * math.sin(angle)))
  return points


class Builder:
  """One part under construction."""

  def __init__(self):
    self.bm = bmesh.new()
    self.m_stack = [Matrix.Identity(4)]

  @contextmanager
  def At(self, _matrix):
    """Everything built inside the block is placed by _matrix, under the transforms already open."""
    self.m_stack.append(self.m_stack[-1] @ _matrix)
    try:
      yield self
    finally:
      self.m_stack.pop()

  def Flipped(self):
    return self.m_stack[-1].to_3x3().determinant() < 0.0

  def Vert(self, _point):
    world = self.m_stack[-1] @ Vector(_point)
    return self.bm.verts.new([round(value * MILLIMETERS_PER_METER) / MILLIMETERS_PER_METER for value in world])

  def Face(self, _verts, _material, _smooth=False):
    """A face from its corners, counter-clockwise seen from outside. A mirror on the stack turns it over."""
    verts = list(_verts)
    if len({tuple(vert.co) for vert in verts}) < 3:
      return None
    if self.Flipped():
      verts.reverse()
    try:
      face = self.bm.faces.new(verts)
    except ValueError:
      return None
    face.material_index = _material
    face.smooth = _smooth
    return face

  def Lathe(self, _profile, _segments, _material, _smoothProfile=False, _phaseDegrees=0.0):
    """A solid of revolution about +Y.

    _profile is a list of (radius, height) points, or (radius, height, material) to give the span that
    starts at the point its own material. Walk the section counter-clockwise with the radius to the right
    and the height up: up the outside, inward over the top. A point at radius 0 is a pole. A profile whose
    last point is its first is a closed ring, as a torus is.
    """
    points = [(point[0], point[1]) for point in _profile]
    materials = [point[2] if len(point) > 2 else _material for point in _profile]
    closed = len(points) > 2 and points[0] == points[-1]
    if closed:
      points.pop()
    smoothRound = _segments >= SMOOTH_FROM_SEGMENTS
    rings = []
    for radius, height in points:
      if radius == 0.0:
        rings.append([self.Vert((0.0, height, 0.0))])
        continue
      ring = []
      for index in range(_segments):
        angle = math.radians(_phaseDegrees) + 2.0 * math.pi * index / _segments
        ring.append(self.Vert((radius * math.cos(angle), height, radius * math.sin(angle))))
      rings.append(ring)
    spans = len(points) if closed else len(points) - 1
    for span in range(spans):
      lower = rings[span]
      upper = rings[(span + 1) % len(points)]
      for index in range(_segments):
        following = (index + 1) % _segments
        if len(lower) == 1 and len(upper) == 1:
          continue
        if len(lower) == 1:
          corners = [lower[0], upper[index], upper[following]]
        elif len(upper) == 1:
          corners = [lower[index], upper[0], lower[following]]
        else:
          corners = [lower[index], upper[index], upper[following], lower[following]]
        self.Face(corners, materials[span], smoothRound or _smoothProfile)
    for position, ring in enumerate(rings):
      if len(ring) == 1:
        continue
      interior = closed or 0 < position < len(rings) - 1
      for index in range(_segments):
        edge = self.bm.edges.get((ring[index], ring[(index + 1) % _segments]))
        if edge is not None:
          edge.smooth = _smoothProfile and interior
    if not smoothRound:
      for span in range(spans):
        lower = rings[span]
        upper = rings[(span + 1) % len(points)]
        if len(lower) == 1 or len(upper) == 1:
          continue
        for index in range(_segments):
          edge = self.bm.edges.get((lower[index], upper[index]))
          if edge is not None:
            edge.smooth = False

  def Cylinder(self, _from, _to, _radius, _segments, _material, _caps=True):
    start = Vector(_from)
    length = (Vector(_to) - start).length
    profile = [(_radius, 0.0), (_radius, length)]
    if _caps:
      profile = [(0.0, 0.0)] + profile + [(0.0, length)]
    with self.At(Frame(start, Vector(_to) - start)):
      self.Lathe(profile, _segments, _material)

  def Strut(self, _from, _to, _width, _material=TRUSS, _sides=4, _caps=True):
    """A straight member of a truss: a prism _width across its corners."""
    self.Cylinder(_from, _to, _width * 0.5, _sides, _material, _caps)

  def Polyline(self, _points, _width, _material=TRUSS, _sides=4, _closed=False):
    count = len(_points)
    for index in range(count if _closed else count - 1):
      self.Strut(_points[index], _points[(index + 1) % count], _width, _material, _sides)

  def Box(self, _center, _size, _material, _materials=None):
    """A box by its centre and its full size. _materials gives a face its own: keys '+x', '-x' and on."""
    half = [value * 0.5 for value in _size]
    corners = {}
    for sx in (-1, 1):
      for sy in (-1, 1):
        for sz in (-1, 1):
          corners[(sx, sy, sz)] = self.Vert(
            (_center[0] + sx * half[0], _center[1] + sy * half[1], _center[2] + sz * half[2])
          )
    faces = {
      '+x': [(1, -1, -1), (1, 1, -1), (1, 1, 1), (1, -1, 1)],
      '-x': [(-1, -1, -1), (-1, -1, 1), (-1, 1, 1), (-1, 1, -1)],
      '+y': [(-1, 1, -1), (-1, 1, 1), (1, 1, 1), (1, 1, -1)],
      '-y': [(-1, -1, -1), (1, -1, -1), (1, -1, 1), (-1, -1, 1)],
      '+z': [(-1, -1, 1), (1, -1, 1), (1, 1, 1), (-1, 1, 1)],
      '-z': [(-1, -1, -1), (-1, 1, -1), (1, 1, -1), (1, -1, -1)],
    }
    for name, keys in faces.items():
      material = _materials.get(name, _material) if _materials else _material
      self.Face([corners[key] for key in keys], material)

  def Loft(self, _sections, _material, _caps=True, _smooth=False, _materials=None):
    """A skin over a row of sections, each a loop of the same number of points.

    The sections are in order along the solid, and each loop runs counter-clockwise seen from the first
    section looking toward the last. _materials gives a side of the loop its own material, by the index
    of the point it starts at.
    """
    loops = [[self.Vert(point) for point in section] for section in _sections]
    count = len(loops[0])
    for index in range(len(loops) - 1):
      near = loops[index]
      far = loops[index + 1]
      for side in range(count):
        following = (side + 1) % count
        material = _materials.get(side, _material) if _materials else _material
        self.Face([near[side], far[side], far[following], near[following]], material, _smooth)
    if not _smooth:
      for loop in loops:
        for side in range(count):
          edge = self.bm.edges.get((loop[side], loop[(side + 1) % count]))
          if edge is not None:
            edge.smooth = False
    if _caps:
      self.Face(loops[0], _material)
      self.Face(list(reversed(loops[-1])), _material)

  def Plate(self, _corners, _thickness, _material):
    """A thin slab: four corners counter-clockwise seen from the side its normal points to."""
    a, b, c, d = [Vector(corner) for corner in _corners]
    normal = (b - a).cross(d - a).normalized() * (_thickness * 0.5)
    back = [a - normal, d - normal, c - normal, b - normal]
    front = [a + normal, d + normal, c + normal, b + normal]
    self.Loft([back, front], _material)

  def Torus(self, _radius, _tubeRadius, _segments, _tubeSegments, _material, _height=0.0):
    profile = [(_radius + u, _height + v) for u, v in Circle(_tubeRadius, _tubeSegments)]
    self.Lathe(profile + [profile[0]], _segments, _material, _smoothProfile=_tubeSegments >= SMOOTH_FROM_SEGMENTS)

  def Capsule(self, _radius, _straight, _segments, _material, _rings=4):
    """A tank standing on +Y, centred on the origin: a cylinder _straight long between two domes."""
    profile = []
    for index in range(_rings + 1):
      angle = -0.5 * math.pi + 0.5 * math.pi * index / _rings
      profile.append((_radius * math.cos(angle) if index else 0.0, -0.5 * _straight + _radius * math.sin(angle)))
    for index in range(_rings + 1):
      angle = 0.5 * math.pi * index / _rings
      radius = _radius * math.cos(angle) if index < _rings else 0.0
      profile.append((radius, 0.5 * _straight + _radius * math.sin(angle)))
    self.Lathe(profile, _segments, _material, _smoothProfile=True)

  def Dish(self, _radius, _depth, _segments, _material, _rings=3, _thickness=0.25):
    """A reflector opening toward +Y, its back at the origin."""
    back = []
    front = []
    for index in range(_rings + 1):
      radius = _radius * index / _rings
      height = _depth * (index / _rings) ** 2
      back.append((radius, height))
      front.append((radius, height + _thickness))
    self.Lathe(back + list(reversed(front)), _segments, _material, _smoothProfile=True)

  def Finish(self):
    """Triangles, ready to bake or to draw."""
    bmesh.ops.triangulate(self.bm, faces=self.bm.faces[:], quad_method='FIXED', ngon_method='EAR_CLIP')
    return self.bm


def Octagon(_halfWidth, _halfHeight, _z, _chamfer=0.3, _x=0.0, _y=0.0):
  """A ship's section at _z: a box with its corners cut, counter-clockwise seen looking toward +Z."""
  cut = _chamfer * min(_halfWidth, _halfHeight)
  w = _halfWidth
  h = _halfHeight
  outline = [(w, -h + cut), (w, h - cut), (w - cut, h), (-w + cut, h), (-w, h - cut), (-w, -h + cut), (-w + cut, -h),
             (w - cut, -h)]
  # Seen looking toward +Z with +Y up, +X is to the left, so the outline above runs clockwise: turn it.
  return [(_x + u, _y + v, _z) for u, v in reversed(outline)]


# Where one section of the spire meets the next: every stacking part ends in a flange of this radius.
JOINT_RADIUS = 7.0
FLANGE_HEIGHT = 1.2


def Spine(_builder, _height, _radius=4.5, _segments=12, _material=HULL):
  """The spire's own tube through a section _height tall, from a flange at the foot to one at the head."""
  _builder.Lathe(
    [
      (0.0, 0.0),
      (JOINT_RADIUS, 0.0),
      (JOINT_RADIUS, FLANGE_HEIGHT),
      (_radius, FLANGE_HEIGHT),
      (_radius, _height - FLANGE_HEIGHT),
      (JOINT_RADIUS, _height - FLANGE_HEIGHT),
      (JOINT_RADIUS, _height),
      (0.0, _height),
    ],
    _segments,
    _material,
  )


def Band(_builder, _radius, _from, _to, _segments, _material, _proud=0.15, _phaseDegrees=0.0):
  """A strip round a drum of _radius, standing a little proud of it: a row of lamps or of windows."""
  outer = _radius + _proud
  _builder.Lathe(
    [(_radius, _from), (outer, _from, _material), (outer, _to), (_radius, _to)], _segments, HULL,
    _phaseDegrees=_phaseDegrees
  )
