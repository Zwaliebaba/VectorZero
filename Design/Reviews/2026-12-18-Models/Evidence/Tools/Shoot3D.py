"""The model review's inspection camera: any part, or an assembly, from any angle, in several diagnostic modes.

Review tooling, not game code. It builds on Tools/StationModels/Render.py (its Stage, its importer, its star and its
lamps' lights) and reads GameData/Models/*.glb. It writes PNGs to --out and changes nothing in the repository.

EVERY PICTURE THIS MAKES IS A BLENDER (CYCLES) PICTURE, NOT THE GAME. The game shades the same files its own way.

usage:
  python3 Shoot3D.py --part SeatShip --view three --mode star --out DIR
  python3 Shoot3D.py --part Keel --az 35 --el 20 --mode clay --px 1200 --out DIR --name KeelClose --width 30 --target 0,20,0
  python3 Shoot3D.py --station full --shield 5 --ships --az 28 --el 10 --mode star --out DIR --name Full
  python3 Shoot3D.py --station "Command=2,Dock=2,Habitat=1" --building Habitat --mode star --dark --out DIR --name Early

what is drawn (one of):
  --part NAME            one part at the origin, as its file has it (ships: nose toward -Z, roof +Y; station parts: +Y up)
  --station PRESET       'start' (Command 1, three free sites), 'full' (every module at its highest), or
                         'Kind=level,...' with kinds Depot Shipyard Habitat Dock Command Lab Array (0 is a free site)
     --shield N          with the Shield at level N (station only)
     --building K1,K2    a build frame round those modules (station only)
     --ships             ships at the Dock's arms and the seat's ship at the lock, as Render.py's DockWithShips (needs Dock 5)
  --also NAME@x,y,z@yaw  one more part placed in the scene (repeatable), e.g. --also Exhaust@0,0,0@0

camera:
  --view front|rear|side|left|top|bottom|three|threerear   a named view (ships: front looks at the nose)
  --az DEG --el DEG      or an azimuth (0 looks from +Z, positive toward +X) and elevation
  --width METERS         orthographic width; fitted to the subject if left out
  --target x,y,z         what the camera looks at; the subject's middle if left out
  --fov DEG --distance M a perspective camera instead, FOV degrees across, M metres from the target
  --px W[xH]             picture size, 900x900 if left out

light:
  --sun-rel AZ,EL        the star relative to the camera (default -40,30: over the camera's left shoulder)
  --sun AZ,EL            or the star's absolute azimuth and elevation
  --dark                 the part's lamps and their lights off

mode:
  star       Render.py's own materials (its roughness and metal are Render.py's, not the game's), the file's images, the
             star at Hollin's strength and the lamps' lights. Shadowed faces show 1.2 per cent of their colour.
  clay       one matte grey for every material, a soft sky and the star: form, facets and shading normals, no texture
  wire       clay with every triangle's edges drawn
  normals    the shading normal as a colour (x, y, z to red, green, blue), no light: smoothing groups and facets
  albedo     the file's base colour (factor times image) with no light: texture layout and texel scale
  materials  each material in a flat false colour: hull grey, panel blue, glass cyan, lamp yellow, truss orange, accent red
  backfaces  star, with every face seen from behind in magenta
  black      a black shape against a lit sheet: the silhouette
"""

import argparse
import math
import sys
from pathlib import Path

import bpy
from mathutils import Matrix, Vector

ROOT = Path(__file__).resolve().parents[5]
sys.path.insert(0, str(ROOT / 'Tools' / 'StationModels'))

import Render  # noqa: E402
from Render import Assembly, Stage, Translate, Yaw, Scale  # noqa: E402

Render.MAX_PICTURE_BYTES = 50_000_000

FALSE_COLORS = {
  'hull': (0.45, 0.45, 0.45), 'panel': (0.05, 0.15, 0.80), 'glass': (0.0, 0.85, 0.85), 'lamp': (1.0, 0.85, 0.0),
  'truss': (1.0, 0.35, 0.0), 'accent': (0.9, 0.0, 0.1), 'glow': (0.0, 1.0, 0.3),
}
VIEWS = {  # azimuth, elevation, for a ship (nose toward -Z) and for a station part (the lock toward +Z)
  'ship': {'front': (180.0, 0.0), 'rear': (0.0, 0.0), 'side': (90.0, 0.0), 'left': (-90.0, 0.0), 'top': (90.0, 89.9),
           'bottom': (90.0, -89.9), 'three': (135.0, 24.0), 'threerear': (40.0, 24.0)},
  'part': {'front': (0.0, 0.0), 'rear': (180.0, 0.0), 'side': (90.0, 0.0), 'left': (-90.0, 0.0), 'top': (0.0, 89.9),
           'bottom': (0.0, -89.9), 'three': (35.0, 20.0), 'threerear': (215.0, 20.0)},
}
SHIPS = ('SeatShip', 'SurveyShip', 'GuardShip', 'Freighter', 'Settler', 'Trader', 'Raider', 'Exhaust')


class ReviewStage(Stage):
  """Render.py's stage, with the review's diagnostic materials."""

  def __init__(self, _width, _height, _mode):
    super().__init__(_width, _height)
    self.reviewMode = _mode
    if _mode in ('clay', 'wire'):
      background = self.scene.world.node_tree.nodes['Background']
      background.inputs['Color'].default_value = (0.5, 0.5, 0.5, 1.0)
      background.inputs['Strength'].default_value = 0.55
      self.scene.world.cycles.sampling_method = 'AUTOMATIC'
    if _mode in ('normals', 'albedo', 'materials'):
      self.scene.cycles.samples = 8

  def Material(self, _name, _mode):
    review = self.reviewMode
    if review in ('star', 'backfaces', 'black') or _name == 'glow' and review != 'materials':
      return super().Material(_name, _mode)
    key = (_name, _mode, review)
    if key in self.m_materials:
      return self.m_materials[key]
    material = bpy.data.materials.new(f'{_name}-{review}')
    material.use_nodes = True
    nodes = material.node_tree.nodes
    links = material.node_tree.links
    shader = nodes['Principled BSDF']
    output = nodes['Material Output']
    if review in ('clay', 'wire'):
      shader.inputs['Base Color'].default_value = (0.55, 0.55, 0.55, 1.0)
      shader.inputs['Roughness'].default_value = 1.0
      shader.inputs['Metallic'].default_value = 0.0
      if review == 'wire':
        wire = nodes.new('ShaderNodeWireframe')
        wire.use_pixel_size = True
        wire.inputs['Size'].default_value = 0.9
        line = nodes.new('ShaderNodeEmission')
        line.inputs['Color'].default_value = (0.0, 0.02, 0.10, 1.0)
        line.inputs['Strength'].default_value = 1.0
        mix = nodes.new('ShaderNodeMixShader')
        links.new(wire.outputs['Fac'], mix.inputs['Fac'])
        links.new(shader.outputs['BSDF'], mix.inputs[1])
        links.new(line.outputs['Emission'], mix.inputs[2])
        links.new(mix.outputs['Shader'], output.inputs['Surface'])
    elif review == 'normals':
      geometry = nodes.new('ShaderNodeNewGeometry')
      scale = nodes.new('ShaderNodeVectorMath')
      scale.operation = 'MULTIPLY_ADD'
      scale.inputs[1].default_value = (0.5, 0.5, 0.5)
      scale.inputs[2].default_value = (0.5, 0.5, 0.5)
      links.new(geometry.outputs['Normal'], scale.inputs[0])
      emission = nodes.new('ShaderNodeEmission')
      links.new(scale.outputs['Vector'], emission.inputs['Color'])
      links.new(emission.outputs['Emission'], output.inputs['Surface'])
    elif review == 'materials':
      emission = nodes.new('ShaderNodeEmission')
      emission.inputs['Color'].default_value = (*FALSE_COLORS[_name], 1.0)
      links.new(emission.outputs['Emission'], output.inputs['Surface'])
    elif review == 'albedo':
      # WithImages multiplies the file's base image into Base Color; the shader is then swapped for an emission of it.
      color = Render.SURFACES[_name][0]
      shader.inputs['Base Color'].default_value = (*color, 1.0)
    self.m_materials[key] = material
    return material

  def WithImages(self, _material, _imported, _part, _mode):
    review = self.reviewMode
    if review in ('clay', 'wire', 'normals', 'materials'):
      return _material
    material = super().WithImages(_material, _imported, _part, _mode)
    if review == 'albedo' and not _material.name.startswith('glow'):
      if material is _material:
        material = _material.copy()
      tree = material.node_tree
      shader = tree.nodes['Principled BSDF']
      output = tree.nodes['Material Output']
      emission = tree.nodes.new('ShaderNodeEmission')
      base = shader.inputs['Base Color']
      if base.is_linked:
        tree.links.new(base.links[0].from_socket, emission.inputs['Color'])
      else:
        emission.inputs['Color'].default_value = base.default_value
      emission.inputs['Strength'].default_value = 2.5  # the palette is dark: lifted so that the image can be read
      tree.links.new(emission.outputs['Emission'], output.inputs['Surface'])
    return material

  def PerspectiveCamera(self, _target, _azimuth, _elevation, _fovDegrees, _distance):
    data = bpy.data.cameras.new('camera')
    data.type = 'PERSP'
    data.sensor_fit = 'HORIZONTAL'
    data.angle = math.radians(_fovDegrees)
    data.clip_start = 0.05
    data.clip_end = 50000.0
    camera = bpy.data.objects.new('camera', data)
    camera.matrix_world = Render.Aim(_target, _azimuth, _elevation, _distance)
    self.scene.collection.objects.link(camera)
    self.scene.camera = camera
    self.m_camera = camera


def Numbers(_text, _count):
  values = [float(value) for value in _text.split(',')]
  if len(values) != _count:
    raise SystemExit(f'expected {_count} numbers in "{_text}"')
  return values


def StationLevels(_preset):
  if _preset == 'start':
    return dict(Assembly.HOME_AT_COMMAND_1)
  if _preset == 'full':
    return dict(Assembly.HOME_FULL)
  levels = {}
  for item in _preset.split(','):
    kind, level = item.split('=')
    levels[kind.strip()] = int(level)
  return levels


def Bounds(_stage, _placed):
  """The box of everything placed: [(part, matrix)], by the loader's bounds of each part."""
  low = Vector((1e30, 1e30, 1e30))
  high = Vector((-1e30, -1e30, -1e30))
  for part, matrix in _placed:
    read = _stage.Read(part)
    for x in (read.low[0], read.high[0]):
      for y in (read.low[1], read.high[1]):
        for z in (read.low[2], read.high[2]):
          corner = matrix @ Vector((x, y, z))
          low = Vector((min(low[at], corner[at]) for at in range(3)))
          high = Vector((max(high[at], corner[at]) for at in range(3)))
  return low, high


def Shoot(_arguments):
  Render.StackFromFiles()
  Render.g_backfaces = _arguments.mode == 'backfaces'
  size = _arguments.px.lower().split('x')
  width = int(size[0])
  height = int(size[1]) if len(size) > 1 else width
  stage = ReviewStage(width, height, _arguments.mode)
  lampMode = 'black' if _arguments.mode == 'black' else ('dark' if _arguments.dark else 'lit')
  placed = []
  kind = 'part'
  if _arguments.part:
    kind = 'ship' if _arguments.part in SHIPS else 'part'
    placed.append((_arguments.part, Matrix.Identity(4)))
  if _arguments.station:
    levels = StationLevels(_arguments.station)
    building = tuple(_arguments.building.split(',')) if _arguments.building else ()
    stage.glowShare = Render.GLOW_SHARE_BY_LEVEL.get(_arguments.shield, 1.0)
    placements, tall = Assembly.Station(levels, building, _arguments.shield)
    for part in placements:
      matrix = Translate(0.0, part.height, 0.0) @ Yaw(part.yawDegrees) @ Scale(1.0, part.stretch, 1.0)
      placed.append((part.part, matrix))
  for extra in _arguments.also or ():
    fields = extra.split('@')
    at = Numbers(fields[1], 3) if len(fields) > 1 else (0.0, 0.0, 0.0)
    yaw = float(fields[2]) if len(fields) > 2 else 0.0
    placed.append((fields[0], Translate(*at) @ Yaw(yaw)))
  if not placed:
    raise SystemExit('nothing to draw: give --part or --station')
  for part, matrix in placed:
    stage.Part(part, matrix, lampMode)
  solid = [(part, matrix) for part, matrix in placed if part != 'ShieldField'] or placed
  if _arguments.station and _arguments.ships:
    dock = Render.HeightOf(levels, 'Dock')
    for arm, hull in ((0, 'GuardShip'), (1, 'Freighter'), (3, 'SurveyShip'), (4, 'Settler')):
      Render.ShipAtArm(stage, hull, dock, arm, levels['Dock'], lampMode)
    Render.SeatShipAtLock(stage, Render.HeightOf(levels, 'Command'), lampMode)
  low, high = Bounds(stage, solid if not _arguments.shield else placed)
  middle = 0.5 * (low + high)
  target = Numbers(_arguments.target, 3) if _arguments.target else tuple(middle)
  if _arguments.view:
    azimuth, elevation = VIEWS[kind][_arguments.view]
  else:
    azimuth, elevation = _arguments.az, _arguments.el
  if _arguments.fov:
    distance = _arguments.distance or 1.2 * (high - low).length
    stage.PerspectiveCamera(target, azimuth, elevation, _arguments.fov, distance)
    widthMeters = 2.0 * distance * math.tan(math.radians(0.5 * _arguments.fov))
  else:
    if _arguments.width:
      widthMeters = _arguments.width
    else:
      # Fit the box's corners to the picture, with a margin.
      stage.Camera(target, azimuth, elevation, 10.0)
      basis = stage.m_camera.matrix_world.to_3x3().inverted()
      reachRight = reachUp = 0.0
      for x in (low[0], high[0]):
        for y in (low[1], high[1]):
          for z in (low[2], high[2]):
            seen = basis @ (Vector((x, y, z)) - Vector(target))
            reachRight = max(reachRight, abs(seen[0]))
            reachUp = max(reachUp, abs(seen[1]))
      widthMeters = 2.0 * max(reachRight, reachUp * width / height) * 1.12
      bpy.data.objects.remove(stage.m_camera)
    stage.Camera(target, azimuth, elevation, widthMeters)
  if _arguments.sun:
    sunAzimuth, sunElevation = Numbers(_arguments.sun, 2)
  else:
    relative = Numbers(_arguments.sun_rel, 2)
    sunAzimuth, sunElevation = azimuth + relative[0], relative[1]
  if _arguments.mode not in ('normals', 'albedo', 'materials'):
    stage.Sun(sunAzimuth, sunElevation, 2.2 if _arguments.mode in ('clay', 'wire') else 4.0)
  if _arguments.mode == 'black':
    tall = widthMeters * height / width
    stage.Backdrop(target, widthMeters * 1.5, tall * 1.5, (0.22, 0.30, 0.38), 1.0)
  out = Path(_arguments.out)
  out.mkdir(parents=True, exist_ok=True)
  name = _arguments.name or f'{_arguments.part or "Station"}-{_arguments.view or f"az{azimuth:g}el{elevation:g}"}-{_arguments.mode}'
  stage.Render(out, name)
  metersPerPixel = widthMeters / width
  print(f'SHOT {name}.png mode={_arguments.mode} az={azimuth:g} el={elevation:g} width_m={widthMeters:.3f} '
        f'm_per_px={metersPerPixel:.5f} sun_az={sunAzimuth:g} sun_el={sunElevation:g} lamps={lampMode} '
        f'camera={"persp fov " + str(_arguments.fov) if _arguments.fov else "ortho"}')
  return metersPerPixel


def Parser():
  parser = argparse.ArgumentParser(description='The model review\'s inspection camera (Blender Cycles, not the game).')
  parser.add_argument('--part')
  parser.add_argument('--station')
  parser.add_argument('--shield', type=int, default=0)
  parser.add_argument('--building')
  parser.add_argument('--ships', action='store_true')
  parser.add_argument('--also', action='append')
  parser.add_argument('--view', choices=sorted(VIEWS['ship']))
  parser.add_argument('--az', type=float, default=35.0)
  parser.add_argument('--el', type=float, default=20.0)
  parser.add_argument('--width', type=float)
  parser.add_argument('--target')
  parser.add_argument('--fov', type=float)
  parser.add_argument('--distance', type=float)
  parser.add_argument('--px', default='900')
  parser.add_argument('--sun-rel', dest='sun_rel', default='-40,30')
  parser.add_argument('--sun')
  parser.add_argument('--dark', action='store_true')
  parser.add_argument('--mode', default='star',
                      choices=('star', 'clay', 'wire', 'normals', 'albedo', 'materials', 'backfaces', 'black'))
  parser.add_argument('--out', required=True)
  parser.add_argument('--name')
  return parser


if __name__ == '__main__':
  Shoot(Parser().parse_args())
