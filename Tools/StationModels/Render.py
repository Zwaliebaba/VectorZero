"""Renders the parts for the owner's approval, to Design/Mockups/Station/, with Blender's Cycles on the processor.

usage: python3 Tools/StationModels/Render.py [NAME ...] [--out DIR] [--backfaces]

With no name it renders every picture. Each is lit by one distant light, Valen's disc, under a dark sky, which is
how the station will be seen: the star gives 18 W/m2 out here (Design/Game/Station.md section 3). The camera's
exposure is set for that light, as an eye's would be. A face in shadow is given a hundredth of its own colour,
so that it keeps its edge against the sky. A lit part's lamps' lights (ADR-078) light it and what is round it, each
as strong against the star as the game makes it: I candela give I / d^2 lux against the star's STAR_LUX.

--backfaces paints every face seen from behind in magenta: a part wound wrongly shows at once.

Each part is GameData/Models/<Part>.glb, imported by Blender's own glTF importer, so the pictures show the files as the
owner edits them (ADR-077). Where the parts stand is Seed/Assembly.py's tables.

The pictures are owner-review material, not the game: the game's renderer draws the same files its own way.
"""

import argparse
import math
import sys
import tempfile
import time
from pathlib import Path

import bpy
from mathutils import Matrix, Vector

sys.path.insert(0, str(Path(__file__).resolve().parent / 'Seed'))

import Assembly  # noqa: E402
from Command import LOCK_HEIGHT, LOCK_REACH  # noqa: E402
from Dock import ARM_BERTH, ARM_HEIGHT  # noqa: E402
from Kit import MATERIAL_NAMES, Pitch, Scale, Translate, Yaw  # noqa: E402

MODELS = Path(__file__).resolve().parents[2] / 'GameData' / 'Models'


def StackFromFiles():
  """Seed/Assembly.py's heights and turns, and the lock and the berth, taken from the files' Tops, sockets and points
  (D318), so that the pictures stand the parts as the game does. Assembly.py's rules are kept; its numbers are the seed's."""
  global LOCK_HEIGHT, LOCK_REACH, ARM_BERTH, ARM_HEIGHT
  sys.path.insert(0, str(Path(__file__).resolve().parent))
  from GltfModel import ReadGltf

  def Read(_part):
    return ReadGltf((MODELS / f'{_part}.glb').read_bytes())

  def Turn(_forward):
    return round(math.degrees(math.atan2(-_forward[0], -_forward[2])), 4) % 360.0

  def Top(_part):
    return Read(_part).attaches['Top']

  for name, part in (('KEEL_HEIGHT', 'Keel'), ('COLLAR_HEIGHT', 'Collar'), ('BUILD_FRAME_HEIGHT', 'BuildFrame'),
                     ('DEPOT_TIER_HEIGHT', 'DepotTier'), ('SHIPYARD_END_HEIGHT', 'ShipyardEnd'), ('SHIPYARD_BAY_HEIGHT', 'ShipyardBay'),
                     ('HABITAT_RING_HEIGHT', 'HabitatRing'), ('DOCK_HUB_HEIGHT', 'DockHub'), ('COMMAND_CORE_HEIGHT', 'CommandCore'),
                     ('COMMAND_DECK_HEIGHT', 'CommandDeck'), ('COMMAND_CAP_HEIGHT', 'CommandCap'), ('LAB_CORE_HEIGHT', 'LabCore'),
                     ('ARRAY_MAST_HEIGHT', 'ArrayMast'), ('ARRAY_TIP_HEIGHT', 'ArrayTip')):
    setattr(Assembly, name, Top(part)[0][1])
  Assembly.DEPOT_TIER_YAW_STEP = Turn(Top('DepotTier')[1])
  Assembly.ARRAY_MAST_YAW_STEP = Turn(Top('ArrayMast')[1])
  lab = Read('LabCore').attaches
  Assembly.LAB_BOOM_HEIGHTS = tuple(lab[f'Boom{at}'][0][1] for at in (1, 2, 3))
  Assembly.LAB_BOOM_YAWS = tuple(Turn(lab[f'Boom{at}'][1]) for at in (1, 2, 3))
  field = Read('ShieldField')
  Assembly.SHIELD_FIELD_LOW, Assembly.SHIELD_FIELD_HIGH = field.low[1], field.high[1]
  Assembly.SHIELD_FIELD_RADIUS = max(field.high[0], -field.low[0], field.high[2], -field.low[2])
  lock = Read('CommandCore').attaches['Lock'][0]
  berth = Read('DockArm').attaches['Berth'][0]
  LOCK_HEIGHT, LOCK_REACH = lock[1], lock[2]
  ARM_BERTH, ARM_HEIGHT = berth[0], berth[1]

ROOT = Path(__file__).resolve().parents[2]
OUT = ROOT / 'Design' / 'Mockups' / 'Station'
MAX_PICTURE_BYTES = 600_000  # the owner's textured parts at 16 samples a pixel (PR #218): DockWithShips 481 kB
PHONE_DOTS_PER_INCH = 160.0
PHONE_STATION_MILLIMETERS = 70.0
MILLIMETERS_PER_INCH = 25.4

SKY = (0.0035, 0.0045, 0.007)
SHADOW_SHARE = 0.012
STAR_DISC_DEGREES = 0.062  # Valen's disc across, as NeuronClient/MeshStarShadow.h has it (D321)
LAMP_LIGHT = (1.0, 0.74, 0.42)
SURFACES = {
  # base colour, roughness, metallic
  'hull': ((0.34, 0.35, 0.37), 0.55, 0.35),
  'panel': ((0.035, 0.045, 0.075), 0.35, 0.6),
  'glass': ((0.015, 0.02, 0.03), 0.08, 0.0),
  'lamp': ((0.06, 0.055, 0.05), 0.5, 0.0),
  'truss': ((0.25, 0.25, 0.26), 0.6, 0.5),
  'accent': ((0.30, 0.42, 0.50), 0.5, 0.2),
}
# The Shield's glow (C-21): the colour of [O III] at 500.7 nm, as the game's GameApp/ShieldGlow.h has it, given to the
# camera's rays alone and brightest at the rim, where the path through a thin shell is longest. Light, not a surface:
# the rest of each ray goes on through.
GLOW_LIGHT = (0.0, 1.0, 0.66)  # linear: the game's display (0, 1, 0.835)
# A wall's light face on and at its rim, at Shield 5: about 1.3 and 7 of 255 steps once two walls are added and the
# picture is encoded, as the game's shell at rest (ShieldGlow.h, MeshGlowPS.hlsl). A lower level glows by its share.
GLOW_FACE_ON = 0.00025
GLOW_AT_RIM = 0.0015
GLOW_SHARE_BY_LEVEL = {1: 0.6, 2: 0.7, 3: 0.8, 4: 0.9, 5: 1.0}  # ShieldGlowAtRest(level) / ShieldGlowAtRest(5)
HULL_LENGTHS = {'SeatShip': 30.0, 'SurveyShip': 45.0, 'GuardShip': 60.0, 'Freighter': 110.0, 'Settler': 120.0,
                'Trader': 80.0, 'Raider': 50.0}
HULL_NAMES = {'SeatShip': "the seat's ship", 'SurveyShip': 'survey ship', 'GuardShip': 'guard ship',
              'Freighter': 'freighter', 'Settler': 'settler', 'Trader': 'trader', 'Raider': 'raider'}

g_backfaces = False


def Glow(_material, _share):
  """The glow's light: transparent, plus an emission that rises toward the rim, for the camera alone."""
  nodes = _material.node_tree.nodes
  links = _material.node_tree.links
  nodes.remove(nodes['Principled BSDF'])
  facing = nodes.new('ShaderNodeLayerWeight')
  rim = nodes.new('ShaderNodeMapRange')
  rim.inputs['To Min'].default_value = GLOW_FACE_ON * _share
  rim.inputs['To Max'].default_value = GLOW_AT_RIM * _share
  links.new(facing.outputs['Facing'], rim.inputs['Value'])
  path = nodes.new('ShaderNodeLightPath')
  strength = nodes.new('ShaderNodeMath')
  strength.operation = 'MULTIPLY'
  links.new(rim.outputs['Result'], strength.inputs[0])
  links.new(path.outputs['Is Camera Ray'], strength.inputs[1])
  emission = nodes.new('ShaderNodeEmission')
  emission.inputs['Color'].default_value = (*GLOW_LIGHT, 1.0)
  links.new(strength.outputs['Value'], emission.inputs['Strength'])
  through = nodes.new('ShaderNodeBsdfTransparent')
  added = nodes.new('ShaderNodeAddShader')
  links.new(through.outputs['BSDF'], added.inputs[0])
  links.new(emission.outputs['Emission'], added.inputs[1])
  links.new(added.outputs['Shader'], nodes['Material Output'].inputs['Surface'])
  _material.cycles.emission_sampling = 'NONE'
  return _material


# The star's illuminance at the station, in lux: the Sun's 128,000 lux at 1 AU over Hollin's 8.6 AU squared
# (GameApp/BaseStation.h, StationStarLux). A lamp's light is scaled against it as the game scales it (ADR-078).
STAR_LUX = 128_000.0 / (8.6 * 8.6)
# A lamp light's radius in Blender, which softens its shadow's edge a little; the game's lights are points.
LAMP_RADIUS_METERS = 0.1


class Stage:
  """One picture: a scene emptied, filled, and rendered."""

  def __init__(self, _widthPixels, _heightPixels):
    bpy.ops.wm.read_factory_settings(use_empty=True)
    self.scene = bpy.context.scene
    self.m_meshes = {}
    self.m_materials = {}
    render = self.scene.render
    render.engine = 'CYCLES'
    render.resolution_x = _widthPixels
    render.resolution_y = _heightPixels
    render.resolution_percentage = 100
    render.image_settings.file_format = 'PNG'
    render.image_settings.color_mode = 'RGB'
    render.image_settings.color_depth = '8'
    render.image_settings.compression = 100
    render.film_transparent = False
    render.dither_intensity = 0.0
    cycles = self.scene.cycles
    cycles.device = 'CPU'
    cycles.samples = 16
    cycles.use_adaptive_sampling = False
    cycles.use_denoising = False
    cycles.max_bounces = 0
    cycles.seed = 0
    self.scene.view_settings.view_transform = 'Standard'
    self.scene.view_settings.look = 'None'
    world = bpy.data.worlds.new('sky')
    world.use_nodes = True
    background = world.node_tree.nodes['Background']
    background.inputs['Color'].default_value = (*SKY, 1.0)
    background.inputs['Strength'].default_value = 1.0
    world.cycles.sampling_method = 'NONE'
    self.scene.world = world
    self.m_imported = {}
    self.m_lights = {}
    self.m_lamps = []  # (Blender light, candela): powered against the star when the picture is rendered
    self.sunStrength = 4.0
    self.m_camera = None
    self.glowShare = 1.0  # how bright the Shield's glow is drawn, by its level
    self.m_paths = {}  # a part read from a file other than GameData/Models/<Part>.glb, such as the Textured picture's
    self.m_read = {}

  def PathOf(self, _part):
    return self.m_paths.get(_part, MODELS / f'{_part}.glb')

  def Read(self, _part):
    """The part as the game's loader reads it (GltfModel.py)."""
    if _part not in self.m_read:
      from GltfModel import ReadGltf
      self.m_read[_part] = ReadGltf(self.PathOf(_part).read_bytes())
    return self.m_read[_part]

  def Material(self, _name, _mode):
    key = (_name, _mode, self.glowShare)
    if key in self.m_materials:
      return self.m_materials[key]
    material = bpy.data.materials.new(f'{_name}-{_mode}')
    material.use_nodes = True
    nodes = material.node_tree.nodes
    if _name == 'glow':
      self.m_materials[key] = Glow(material, self.glowShare)
      return material
    shader = nodes['Principled BSDF']
    color, roughness, metallic = SURFACES[_name]
    if _mode == 'black':
      color, roughness, metallic = (0.0, 0.0, 0.0), 1.0, 0.0
    shader.inputs['Base Color'].default_value = (*color, 1.0)
    shader.inputs['Roughness'].default_value = roughness
    shader.inputs['Metallic'].default_value = metallic
    shader.inputs['Emission Color'].default_value = (*color, 1.0)
    shader.inputs['Emission Strength'].default_value = SHADOW_SHARE
    material.cycles.emission_sampling = 'NONE'
    if _name == 'lamp' and _mode == 'lit':
      shader.inputs['Emission Color'].default_value = (*LAMP_LIGHT, 1.0)
      # A lamp is seen and lights nothing, as in the game, where its light is a value set on the drawn part:
      # its glow is given to the camera's rays alone.
      path = nodes.new('ShaderNodeLightPath')
      strength = nodes.new('ShaderNodeMath')
      strength.operation = 'MULTIPLY'
      strength.inputs[1].default_value = 3.0
      material.node_tree.links.new(path.outputs['Is Camera Ray'], strength.inputs[0])
      material.node_tree.links.new(strength.outputs['Value'], shader.inputs['Emission Strength'])
    if g_backfaces:
      geometry = nodes.new('ShaderNodeNewGeometry')
      emission = nodes.new('ShaderNodeEmission')
      emission.inputs['Color'].default_value = (1.0, 0.0, 1.0, 1.0)
      emission.inputs['Strength'].default_value = 2.0
      mix = nodes.new('ShaderNodeMixShader')
      links = material.node_tree.links
      links.new(geometry.outputs['Backfacing'], mix.inputs['Fac'])
      links.new(shader.outputs['BSDF'], mix.inputs[1])
      links.new(emission.outputs['Emission'], mix.inputs[2])
      links.new(mix.outputs['Shader'], nodes['Material Output'].inputs['Surface'])
    self.m_materials[key] = material
    return material

  def Mesh(self, _part, _mode):
    key = (_part, _mode, self.glowShare)
    if key not in self.m_meshes:
      mesh = self.Imported(_part).copy()
      mesh.name = f'{_part}-{_mode}'
      # The importer made a material for each name the file uses; each is drawn here in this picture's own way, with the
      # images the file gives it (ADR-079).
      for slot, imported in enumerate(mesh.materials):
        mesh.materials[slot] = self.WithImages(self.Material(imported.name.split('.')[0], _mode), imported, _part, _mode)
      self.m_meshes[key] = mesh
    return self.m_meshes[key]

  def Imported(self, _part):
    """The part's file, as Blender's glTF importer reads it: its mesh, the objects removed (its empties are points)."""
    if _part not in self.m_imported:
      before = set(bpy.data.objects)
      bpy.ops.import_scene.gltf(filepath=str(self.PathOf(_part)))
      added = [thing for thing in bpy.data.objects if thing not in before]
      meshes = [thing for thing in added if thing.type == 'MESH']
      if len(meshes) != 1:
        raise RuntimeError(f'{_part}.glb imported {len(meshes)} meshes, not one')
      mesh = meshes[0].data
      # The importer turns glTF's +Y up to Blender's +Z up in the mesh's own data; the pictures place parts in the game's
      # axes, glTF's, so the mesh is turned back: Blender's (x, y, z) is glTF's (x, -z, y).
      mesh.transform(Matrix.Rotation(-0.5 * math.pi, 4, 'X') @ meshes[0].matrix_world)
      for thing in added:
        bpy.data.objects.remove(thing)
      unknown = [material.name for material in mesh.materials if material.name.split('.')[0] not in MATERIAL_NAMES]
      if unknown:
        raise RuntimeError(f'{_part}.glb names materials the game does not have: {unknown}')
      self.m_imported[_part] = mesh
    return self.m_imported[_part]

  def Lights(self, _part):
    """The part's lamps' lights, as the game's loader reads them (GltfModel.py)."""
    if _part not in self.m_lights:
      self.m_lights[_part] = self.Read(_part).lights
    return self.m_lights[_part]

  def WithImages(self, _material, _imported, _part, _mode):
    """_material, this picture's own, with the images the file gives its material, as the importer read them into
    _imported (ADR-079): the base colour image multiplying its colour, the emission image times the part's factor added
    when its lamps are lit, and the normal map at the part's scale. A material without images is _material itself."""
    images = ImagesOf(_imported)
    if not images or _mode == 'black' or _material.name.startswith('glow'):
      return _material
    # Each material of a part has its own images and factors (ADR-079): this one's, by its number.
    number = MATERIAL_NAMES.index(_imported.name.split('.')[0])
    material = _material.copy()
    material.name = f'{_material.name}-{_part}'
    tree = material.node_tree
    shader = tree.nodes['Principled BSDF']
    if 'base' in images:
      texture = tree.nodes.new('ShaderNodeTexImage')
      texture.image = images['base']
      mix = tree.nodes.new('ShaderNodeMix')
      mix.data_type = 'RGBA'
      mix.blend_type = 'MULTIPLY'
      mix.inputs['Factor'].default_value = 1.0
      tree.links.new(texture.outputs['Color'], mix.inputs[6])
      mix.inputs[7].default_value = shader.inputs['Base Color'].default_value
      tree.links.new(mix.outputs[2], shader.inputs['Base Color'])
      if not shader.inputs['Emission Color'].is_linked and _material.name.split('-')[0] != 'lamp':
        tree.links.new(mix.outputs[2], shader.inputs['Emission Color'])  # the shadow's share of its own colour
    if 'normal' in images:
      texture = tree.nodes.new('ShaderNodeTexImage')
      texture.image = images['normal']
      mapped = tree.nodes.new('ShaderNodeNormalMap')
      mapped.inputs['Strength'].default_value = self.Read(_part).normalScale.get(number, 1.0)
      tree.links.new(texture.outputs['Color'], mapped.inputs['Color'])
      tree.links.new(mapped.outputs['Normal'], shader.inputs['Normal'])
    if 'emission' in images and _mode == 'lit':
      # Light on its own face alone: Cycles here takes no bounce, so it lights nothing else, as in the game.
      texture = tree.nodes.new('ShaderNodeTexImage')
      texture.image = images['emission']
      mix = tree.nodes.new('ShaderNodeMix')
      mix.data_type = 'RGBA'
      mix.blend_type = 'MULTIPLY'
      mix.inputs['Factor'].default_value = 1.0
      tree.links.new(texture.outputs['Color'], mix.inputs[6])
      mix.inputs[7].default_value = (*self.Read(_part).emission.get(number, (1.0, 1.0, 1.0)), 1.0)
      emission = tree.nodes.new('ShaderNodeEmission')
      tree.links.new(mix.outputs[2], emission.inputs['Color'])
      added = tree.nodes.new('ShaderNodeAddShader')
      output = tree.nodes['Material Output']
      surface = output.inputs['Surface'].links[0].from_socket
      tree.links.new(surface, added.inputs[0])
      tree.links.new(emission.outputs['Emission'], added.inputs[1])
      tree.links.new(added.outputs['Shader'], output.inputs['Surface'])
    return material

  def Part(self, _part, _matrix, _mode='lit'):
    thing = bpy.data.objects.new(_part, self.Mesh(_part, _mode))
    thing.matrix_world = _matrix
    if _mode == 'lit':
      # Its lamps' lights, where the part puts them; a spot points along its -Z.
      for at, light in enumerate(self.Lights(_part)):
        data = bpy.data.lights.new(f'{_part}-light{at}', 'SPOT' if light.kind == 'spot' else 'POINT')
        data.color = light.color
        data.shadow_soft_size = LAMP_RADIUS_METERS
        if hasattr(data, 'use_soft_falloff'):
          data.use_soft_falloff = False
        if light.kind == 'spot':
          data.spot_size = 2.0 * light.outer
          data.spot_blend = 1.0 - light.inner / light.outer
        lamp = bpy.data.objects.new(data.name, data)
        place = Matrix.Translation(Vector(light.position))
        if light.kind == 'spot':
          # A Blender spot shines along its own -Z, as glTF's does: turned from -Z to the light's direction.
          place = place @ Vector((0.0, 0.0, -1.0)).rotation_difference(Vector(light.direction)).to_matrix().to_4x4()
        lamp.matrix_world = _matrix @ place
        self.scene.collection.objects.link(lamp)
        self.m_lamps.append((data, light.intensity))
    # Cycles moves a shadow ray's start on a smooth, coarse mesh, far enough here to pass through a thin
    # shell and let the star in behind it. The parts are coarse and their shells thin: leave the ray where it is.
    thing.shadow_terminator_geometry_offset = 0.0
    thing.shadow_terminator_normal_offset = 0.0
    thing.shadow_terminator_shading_offset = 0.0
    self.scene.collection.objects.link(thing)
    return thing

  def Assembly(self, _placements, _at=(0.0, 0.0, 0.0), _mode='lit', _turnDegrees=0.0):
    base = Translate(*_at) @ Yaw(_turnDegrees)
    for part in _placements:
      placed = Translate(0.0, part.height, 0.0) @ Yaw(part.yawDegrees) @ Scale(1.0, part.stretch, 1.0)
      self.Part(part.part, base @ placed, _mode)

  def Camera(self, _target, _azimuthDegrees, _elevationDegrees, _widthMeters):
    """An orthographic camera looking at _target. Azimuth 0 looks from +Z; a positive one comes round toward +X."""
    data = bpy.data.cameras.new('camera')
    data.type = 'ORTHO'
    data.ortho_scale = _widthMeters
    data.sensor_fit = 'HORIZONTAL'
    data.clip_start = 1.0
    data.clip_end = 20000.0
    camera = bpy.data.objects.new('camera', data)
    camera.matrix_world = Aim(_target, _azimuthDegrees, _elevationDegrees, 5000.0)
    self.scene.collection.objects.link(camera)
    self.scene.camera = camera
    self.m_camera = camera

  def Sun(self, _azimuthDegrees, _elevationDegrees, _strength=4.0):
    """The star: one distant light, standing at the azimuth and elevation given, its disc Valen's 0.062 degrees across
    (D321), so its shadows' edges soften as the game's do, 1.08 mm a metre between caster and receiver."""
    data = bpy.data.lights.new('star', 'SUN')
    data.angle = math.radians(STAR_DISC_DEGREES)
    data.energy = _strength
    self.sunStrength = _strength
    data.color = (1.0, 0.97, 0.92)
    sun = bpy.data.objects.new('star', data)
    sun.matrix_world = Aim((0.0, 0.0, 0.0), _azimuthDegrees, _elevationDegrees, 1000.0)
    self.scene.collection.objects.link(sun)

  def Backdrop(self, _center, _width, _height, _color, _strength=1.0):
    """A glowing sheet behind a thing, facing the camera: what a lit limb is to a silhouette."""
    mesh = bpy.data.meshes.new('backdrop')
    w = 0.5 * _width
    h = 0.5 * _height
    mesh.from_pydata([(-w, -h, 0.0), (w, -h, 0.0), (w, h, 0.0), (-w, h, 0.0)], [], [(0, 1, 2, 3)])
    material = bpy.data.materials.new('backdrop')
    material.use_nodes = True
    nodes = material.node_tree.nodes
    emission = nodes.new('ShaderNodeEmission')
    emission.inputs['Color'].default_value = (*_color, 1.0)
    emission.inputs['Strength'].default_value = _strength
    material.node_tree.links.new(emission.outputs['Emission'], nodes['Material Output'].inputs['Surface'])
    mesh.materials.append(material)
    sheet = bpy.data.objects.new('backdrop', mesh)
    rotation = self.m_camera.matrix_world.to_3x3().to_4x4()
    back = self.m_camera.matrix_world.to_3x3() @ Vector((0.0, 0.0, -1500.0))
    sheet.matrix_world = Matrix.Translation(Vector(_center) + back) @ rotation
    sheet.visible_shadow = False
    sheet.visible_diffuse = False
    sheet.visible_glossy = False
    self.scene.collection.objects.link(sheet)

  def Label(self, _text, _at, _sizeMeters, _strength=0.55):
    """A line of text in the scene, facing the camera, centred on _at."""
    curve = bpy.data.curves.new('label', 'FONT')
    curve.body = _text
    curve.size = _sizeMeters
    curve.align_x = 'CENTER'
    key = ('label', _strength)
    if key not in self.m_materials:
      material = bpy.data.materials.new('label')
      material.use_nodes = True
      nodes = material.node_tree.nodes
      emission = nodes.new('ShaderNodeEmission')
      emission.inputs['Color'].default_value = (0.72, 0.79, 0.85, 1.0)
      emission.inputs['Strength'].default_value = _strength
      material.node_tree.links.new(emission.outputs['Emission'], nodes['Material Output'].inputs['Surface'])
      self.m_materials[key] = material
    curve.materials.append(self.m_materials[key])
    label = bpy.data.objects.new('label', curve)
    rotation = self.m_camera.matrix_world.to_3x3().to_4x4()
    toward = self.m_camera.matrix_world.to_3x3() @ Vector((0.0, 0.0, 1500.0))
    label.matrix_world = Matrix.Translation(Vector(_at) + toward) @ rotation
    label.visible_shadow = False
    label.visible_diffuse = False
    label.visible_glossy = False
    self.scene.collection.objects.link(label)

  def ScreenPoint(self, _right, _up, _origin=(0.0, 0.0, 0.0)):
    """The point _right metres to the camera's right of _origin and _up metres up the picture."""
    basis = self.m_camera.matrix_world.to_3x3()
    return Vector(_origin) + basis @ Vector((_right, _up, 0.0))

  def Render(self, _out, _name):
    # A lamp of I candela gives I / d^2 lux, as the star's STAR_LUX give the sun's strength; Blender's point light of P
    # watts gives P / (4 pi d^2), so P = 4 pi x strength x I / STAR_LUX.
    for data, candela in self.m_lamps:
      data.energy = 4.0 * math.pi * self.sunStrength * candela / STAR_LUX
    path = _out / f'{_name}.png'
    self.scene.render.filepath = str(path)
    started = time.perf_counter()
    bpy.ops.render.render(write_still=True)
    size = path.stat().st_size
    print(f'{path.name}: {self.scene.render.resolution_x} x {self.scene.render.resolution_y}, {size} bytes, '
          f'{time.perf_counter() - started:.1f} s')
    if size > MAX_PICTURE_BYTES:
      raise RuntimeError(f'{path.name} is {size} bytes, over the {MAX_PICTURE_BYTES} a picture may be')


def ImagesOf(_imported):
  """The images the importer gave a file's material, by what they feed: {'base', 'emission', 'normal'}."""
  if _imported is None or _imported.node_tree is None:
    return {}
  found = {}
  for node in _imported.node_tree.nodes:
    if node.type != 'TEX_IMAGE' or node.image is None:
      continue
    # Follow the image's links to the shader's input they reach.
    reached = set()
    waiting = [link for output in node.outputs for link in output.links]
    while waiting:
      link = waiting.pop()
      if link.to_node.type == 'BSDF_PRINCIPLED':
        reached.add(link.to_socket.name)
      else:
        waiting += [after for output in link.to_node.outputs for after in output.links]
    if 'Normal' in reached:
      found['normal'] = node.image
    elif 'Emission Color' in reached:
      found['emission'] = node.image
    elif 'Base Color' in reached:
      found['base'] = node.image
  return found


def Aim(_target, _azimuthDegrees, _elevationDegrees, _distance):
  """The transform of a camera or a light that looks at _target from the azimuth and elevation given, +Y up."""
  azimuth = math.radians(_azimuthDegrees)
  elevation = math.radians(_elevationDegrees)
  back = Vector((math.sin(azimuth) * math.cos(elevation), math.sin(elevation), math.cos(azimuth) * math.cos(elevation)))
  right = Vector((0.0, 1.0, 0.0)).cross(back).normalized()
  up = back.cross(right)
  matrix = Matrix.Identity(4)
  for row in range(3):
    matrix[row][0] = right[row]
    matrix[row][1] = up[row]
    matrix[row][2] = back[row]
    matrix[row][3] = _target[row] + back[row] * _distance
  return matrix


def ShipAtArm(_stage, _hull, _dockHeight, _arm, _dockLevel, _mode='lit'):
  """A ship waiting at arm _arm of a Dock, its tail at the berth and its nose out."""
  arm = [part for part in Assembly.Module('Dock', _dockLevel)[0] if part.part == 'DockArm'][_arm]
  _stage.Part(_hull, Translate(0.0, _dockHeight + arm.height, 0.0) @ Yaw(arm.yawDegrees)
              @ Translate(ARM_BERTH + 0.5 * HULL_LENGTHS[_hull], ARM_HEIGHT, 0.0) @ Yaw(-90.0), _mode)


def SeatShipAtLock(_stage, _commandHeight, _mode='lit'):
  """The seat's ship at Command's lock: nose up the spire, belly to the lock."""
  _stage.Part('SeatShip', Translate(0.0, _commandHeight + LOCK_HEIGHT, LOCK_REACH + 2.4) @ Pitch(90.0), _mode)


def HeightOf(_levels, _kind):
  """The height of a module's foot on a station."""
  height = Assembly.KEEL_HEIGHT
  for kind in Assembly.STACK_ORDER:
    if kind == _kind:
      return height
    if kind in _levels:
      height += Assembly.Module(kind, _levels[kind])[1]
  raise ValueError(_kind)


def StationPicture(_out, _name, _levels, _mode, _sunAzimuth, _sunElevation, _caption):
  widthPixels = 700
  heightPixels = 1500
  stage = Stage(widthPixels, heightPixels)
  stage.Assembly(Assembly.Station(_levels)[0], _mode=_mode)
  width = 300.0
  tall = width * heightPixels / widthPixels
  # Both pictures frame the full station, so that the station at Command 1 is seen at the size it then has.
  middle = (0.0, 0.5 * Assembly.Station(Assembly.HOME_FULL)[1] - 8.0, 0.0)
  stage.Camera(middle, 28.0, 10.0, width)
  stage.Sun(_sunAzimuth, _sunElevation)
  stage.Label(_caption, stage.ScreenPoint(0.0, -0.5 * tall + 10.0, middle), 7.0)
  stage.Render(_out, _name)


def Row(_stage, _items, _spacing, _labelSize, _labelDrop, _mode='lit'):
  """Assemblies side by side along the camera's right, each on its own caption. Returns nothing."""
  count = len(_items)
  for position, (caption, placements, tall) in enumerate(_items):
    right = (position - 0.5 * (count - 1)) * _spacing
    foot = _stage.ScreenPoint(right, 0.0)
    _stage.Assembly(placements, (foot.x, -0.5 * tall, foot.z), _mode)
    _stage.Label(caption, _stage.ScreenPoint(right, -_labelDrop), _labelSize)


def ModuleItem(_kind, _level):
  placements, tall = Assembly.Module(_kind, _level)
  return (f'{_kind} {_level}', placements, tall)


def FamilySheet(_out, _name, _kinds, _widthMeters, _spacing, _drop, _widthPixels=1400, _heightPixels=900):
  stage = Stage(_widthPixels, _heightPixels)
  stage.Camera((0.0, 0.0, 0.0), 28.0, 12.0, _widthMeters)
  stage.Sun(-35.0, 25.0)
  items = []
  for kind in _kinds:
    items += [ModuleItem(kind, 1), ModuleItem(kind, Assembly.MAX_LEVELS[kind])]
  Row(stage, items, _spacing, _widthMeters / 55.0, _drop)
  stage.Render(_out, _name)


def FramesSheet(_out, _name):
  stage = Stage(1400, 800)
  stage.Camera((0.0, 0.0, 0.0), 28.0, 14.0, 330.0)
  stage.Sun(-35.0, 25.0)
  ring, tall = Assembly.Module('Habitat', 3)
  building = ring + [Assembly.Put('BuildFrame', 0.0, 0.0, tall / Assembly.BUILD_FRAME_HEIGHT)]
  deck, deckTall = Assembly.Module('Command', 2)
  core = deck + [Assembly.Put('BuildFrame', 0.0, 0.0, deckTall / Assembly.BUILD_FRAME_HEIGHT)]
  items = [
    ('the keel', [Assembly.Put('Keel')], Assembly.KEEL_HEIGHT),
    ('a collar: a free site', [Assembly.Put('Collar')], Assembly.COLLAR_HEIGHT),
    ('build frame: Habitat 3', building, tall),
    ('build frame: Command 2', core, deckTall),
  ]
  count = len(items)
  for position, (caption, placements, itemTall) in enumerate(items):
    right = (position - 0.5 * (count - 1)) * 82.0
    foot = stage.ScreenPoint(right, 0.0)
    stage.Assembly(placements, (foot.x, -0.5 * itemTall, foot.z), 'lit' if position == 0 else 'dark')
    stage.Label(caption, stage.ScreenPoint(right, -62.0), 6.0)
  stage.Render(_out, _name)


def ShieldSheet(_out, _name):
  stage = Stage(1300, 1300)
  middle = 0.5 * Assembly.Station(Assembly.HOME_FULL)[1]
  stage.Camera((0.0, middle, 0.0), 28.0, 10.0, 760.0)
  stage.Sun(-35.0, 25.0)
  for position, level in enumerate((1, 5)):
    right = (position - 0.5) * 370.0
    foot = stage.ScreenPoint(right, 0.0)
    stage.glowShare = GLOW_SHARE_BY_LEVEL[level]
    stage.Assembly(Assembly.Station(Assembly.HOME_FULL, _shield=level)[0], (foot.x, 0.0, foot.z), 'lit')
    stage.Label(f'Shield {level}', stage.ScreenPoint(right, -350.0, (0.0, middle, 0.0)), 15.0)
  stage.Render(_out, _name)


def PhoneSheet(_out, _name):
  """The station at the size it has on a phone: 70 mm tall at 160 dpi, one picture pixel to one of the phone's."""
  full, fullHeight = Assembly.Station(Assembly.HOME_FULL)
  stationPixels = PHONE_STATION_MILLIMETERS / MILLIMETERS_PER_INCH * PHONE_DOTS_PER_INCH
  metersPerPixel = fullHeight / stationPixels
  panel = 290
  count = 4
  heightPixels = 540
  stage = Stage(panel * count, heightPixels)
  middle = 0.5 * fullHeight
  stage.Camera((0.0, middle, 0.0), 28.0, 10.0, panel * count * metersPerPixel)
  stage.Sun(-35.0, 25.0)
  spacing = panel * metersPerPixel
  panels = [
    ('Command 1, dark', Assembly.Station(Assembly.HOME_AT_COMMAND_1)[0], 'dark'),
    ('full, lit', full, 'lit'),
    ('full, Shield 5', Assembly.Station(Assembly.HOME_FULL, _shield=5)[0], 'lit'),
    ('full, against the limb', full, 'black'),
  ]
  for position, (caption, placements, mode) in enumerate(panels):
    right = (position - 0.5 * (count - 1)) * spacing
    foot = stage.ScreenPoint(right, 0.0)
    if mode == 'black':
      stage.Backdrop(stage.ScreenPoint(right, 0.0, (0.0, middle, 0.0)), spacing * 0.92, fullHeight * 1.12,
                     (0.22, 0.30, 0.38), 1.0)
    stage.Assembly(placements, (foot.x, 0.0, foot.z), mode)
    stage.Label(caption, stage.ScreenPoint(right, -0.5 * heightPixels * metersPerPixel + 10.0 * metersPerPixel,
                                           (0.0, middle, 0.0)), 15.0 * metersPerPixel)
  stage.Render(_out, _name)


def HullSheet(_out, _name, _sideOn, _title):
  """The hulls in a row at one scale: three quarters on and lit, or side on and black against a glow."""
  order = ('SeatShip', 'SurveyShip', 'Raider', 'GuardShip', 'Trader', 'Freighter', 'Settler')
  widthPixels = 1500
  heightPixels = 430
  stage = Stage(widthPixels, heightPixels)
  widthMeters = 640.0
  tall = widthMeters * heightPixels / widthPixels
  stage.Camera((0.0, 0.0, 0.0), 90.0 if _sideOn else 0.0, 0.0 if _sideOn else 24.0, widthMeters)
  stage.Sun(-50.0, 35.0)
  mode = 'black' if _sideOn else 'lit'
  if _sideOn:
    stage.Backdrop((0.0, 0.0, 0.0), widthMeters, tall, (0.22, 0.30, 0.38), 1.0)
  gap = 16.0
  right = -0.5 * (sum(HULL_LENGTHS[hull] for hull in order) + gap * (len(order) - 1))
  for hull in order:
    span = HULL_LENGTHS[hull]
    at = stage.ScreenPoint(right + 0.5 * span, 6.0)
    # Side on, every nose points right. Three quarters on, each is turned to show its nose and one flank.
    stage.Part(hull, Translate(*at) @ Yaw(0.0 if _sideOn else 125.0), mode)
    stage.Label(f'{HULL_NAMES[hull]}\n{span:g} m', stage.ScreenPoint(right + 0.5 * span, -52.0), 8.5,
                0.02 if _sideOn else 0.55)
    right += span + gap
  stage.Label(_title, stage.ScreenPoint(0.0, 0.5 * tall - 18.0), 9.5, 0.02 if _sideOn else 0.55)
  stage.Render(_out, _name)


def ShipCloseUp(_out, _name, _hull='Settler'):
  """One hull close, three quarters on and lit, so that its images can be seen (ADR-079)."""
  stage = Stage(1400, 800)
  span = HULL_LENGTHS[_hull]
  stage.Camera((0.0, 0.0, 0.0), 0.0, 24.0, span * 1.25)
  stage.Sun(-50.0, 35.0)
  stage.Part(_hull, Yaw(125.0))
  stage.Label(f'the {HULL_NAMES[_hull]}, {span:g} m, with its images', stage.ScreenPoint(0.0, -0.5 * span * 1.25 * 800 / 1400 + span * 0.05),
              span * 0.022)
  stage.Render(_out, _name)


def DockCloseUp(_out, _name, _night=False):
  stage = Stage(1400, 900)
  # The Array's mast would stand behind the caption: this picture is of the Dock, so the station stops at the Lab.
  levels = {kind: level for kind, level in Assembly.HOME_FULL.items() if kind != 'Array'}
  stage.Assembly(Assembly.Station(levels)[0])
  dock = HeightOf(levels, 'Dock')
  # One arm is left empty, so that an arm is seen as it is without its ship.
  for arm, hull in ((0, 'GuardShip'), (1, 'Freighter'), (3, 'SurveyShip'), (4, 'Settler')):
    ShipAtArm(stage, hull, dock, arm, levels['Dock'])
  SeatShipAtLock(stage, HeightOf(levels, 'Command'))
  stage.Camera((0.0, dock + 30.0, 0.0), 28.0, 16.0, 380.0)
  # At night the star stands behind the station, and the side seen is lit by the lamps' lights alone (ADR-078).
  stage.Sun(145.0, 25.0) if _night else stage.Sun(-35.0, 25.0)
  caption = ("ships at the Dock, at true scale:\n" "guard ship, freighter, survey ship, settler;\n"
             "the seat's ship at the lock")
  if _night:
    caption = "the Dock on its night side, lit by its lamps' lights:\nthe star behind the station"
  stage.Label(caption, stage.ScreenPoint(-115.0, -88.0, (0.0, dock + 30.0, 0.0)), 5.6)
  stage.Render(_out, _name)


def TexturedPicture(_out, _name):
  """ADR-079: the textured slab TexturedPart.py makes as README section 8 says, exported and imported again, drawn as every
  part is: its panels and seams in the base colour, its lit windows in the emission and its seams' grooves in the normal
  map, by the star."""
  sys.path.insert(0, str(Path(__file__).resolve().parent))
  import TexturedPart
  with tempfile.TemporaryDirectory() as directory:
    path = TexturedPart.Build(Path(directory))
    stage = Stage(1000, 640)
    # Through the pictures' own materials, as every part is drawn, its images kept (Stage.WithImages).
    stage.m_paths['Textured'] = path
    stage.Part('Textured', Matrix.Identity(4))
    stage.Camera((0.0, -1.5, 0.0), 32.0, 24.0, 34.0)
    stage.Sun(70.0, 14.0)
    stage.Label('a part with its three images: panels and seams, lit windows, the seams\' grooves',
                stage.ScreenPoint(0.0, -9.6, (0.0, -1.5, 0.0)), 0.9)
    stage.Render(_out, _name)


PICTURES = {
  'StationCommand1Dark': lambda out, name: StationPicture(
    out, name, Assembly.HOME_AT_COMMAND_1, 'dark', 160.0, 12.0,
    'the home station at Command 1, dark: three free sites'),
  'StationCommand5Lit': lambda out, name: StationPicture(
    out, name, Assembly.HOME_FULL, 'lit', -35.0, 25.0, 'the home station at Command 5, every module at its highest'),
  'StationPhone': PhoneSheet,
  'FamiliesArrayShipyard': lambda out, name: FamilySheet(
    out, name, ('Array', 'Shipyard'), 420.0, 96.0, 100.0),
  'FamiliesCommandHabitatDepot': lambda out, name: FamilySheet(
    out, name, ('Command', 'Habitat', 'Depot'), 520.0, 84.0, 66.0, 1500, 560),
  'FamiliesDockLab': lambda out, name: FamilySheet(out, name, ('Dock', 'Lab'), 520.0, 126.0, 52.0, 1500, 520),
  'FamiliesKeelCollarFrame': FramesSheet,
  'Shield': ShieldSheet,
  'Hulls': lambda out, name: HullSheet(out, name, False, 'the hulls at one scale'),
  'HullsSilhouette': lambda out, name: HullSheet(out, name, True, 'the hulls side on, as silhouettes'),
  'DockWithShips': DockCloseUp,
  'DockAtNight': lambda out, name: DockCloseUp(out, name, True),
  'OwnerModels-Settler': ShipCloseUp,
  'Textured': TexturedPicture,
}


def Main():
  StackFromFiles()
  global g_backfaces
  parser = argparse.ArgumentParser(description=__doc__.split('\n')[0])
  parser.add_argument('names', nargs='*', help=f'which pictures; all if none: {", ".join(PICTURES)}')
  parser.add_argument('--out', type=Path, default=OUT, help='the folder to write to')
  parser.add_argument('--backfaces', action='store_true', help='paint faces seen from behind in magenta')
  arguments = parser.parse_args()
  g_backfaces = arguments.backfaces
  unknown = [name for name in arguments.names if name not in PICTURES]
  if unknown:
    parser.error(f'no picture named {", ".join(unknown)}')
  arguments.out.mkdir(parents=True, exist_ok=True)
  started = time.perf_counter()
  for name in arguments.names or PICTURES:
    PICTURES[name](arguments.out, name)
  print(f'rendered in {time.perf_counter() - started:.1f} s')
  return 0


if __name__ == '__main__':
  sys.exit(Main())
