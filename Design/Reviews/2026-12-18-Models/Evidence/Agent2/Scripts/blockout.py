"""Agent 2 review tooling: block-outs of proposed hull changes, drawn in Blender beside today's hull.

Reads the shipped .glb files and writes pictures only. A block-out is a drawing of a proposal, not a game asset:
no .glb is written and nothing outside the review folder is touched. Colours are the sunlit values measured in the
software preview, used as plain diffuse (no gloss), one hard star, a black sky.

  python3 blockout.py seat|guard|raider OUT.png
"""
import math
import sys
from pathlib import Path

import bpy
import numpy as np
from mathutils import Matrix, Vector

ROOT = Path('/home/user/VectorZero')
sys.path.insert(0, str(ROOT / 'Tools' / 'StationModels'))
from GltfModel import MATERIAL_NAMES, ReadGltf  # noqa: E402

SRGB = {'hull': (203, 192, 174), 'panel': (78, 79, 79), 'glass': (34, 40, 52), 'lamp': (255, 190, 110),
        'truss': (150, 148, 144), 'accent': (127, 150, 158), 'glow': (255, 255, 255)}


def Linear(c):
    c = c / 255.0
    return c / 12.92 if c <= 0.04045 else ((c + 0.055) / 1.055) ** 2.4


def Materials():
    made = []
    for name in MATERIAL_NAMES:
        m = bpy.data.materials.new(name)
        m.use_nodes = True
        nodes = m.node_tree.nodes
        nodes.clear()
        out = nodes.new('ShaderNodeOutputMaterial')
        col = tuple(Linear(c) for c in SRGB[name]) + (1.0,)
        if name in ('lamp', 'glow'):
            sh = nodes.new('ShaderNodeEmission')
            sh.inputs['Color'].default_value = col
            sh.inputs['Strength'].default_value = 1.0
            m.node_tree.links.new(sh.outputs['Emission'], out.inputs['Surface'])
        else:
            sh = nodes.new('ShaderNodeBsdfDiffuse')
            sh.inputs['Color'].default_value = col
            m.node_tree.links.new(sh.outputs['BSDF'], out.inputs['Surface'])
        made.append(m)
    return made


def ShellRoots(P, T):
    keys = np.round(P / 1e-4).astype(np.int64)
    _, inv = np.unique(keys, axis=0, return_inverse=True)
    inv = inv.reshape(-1)
    parent = np.arange(int(inv.max()) + 1)

    def find(x):
        while parent[x] != x:
            parent[x] = parent[parent[x]]
            x = parent[x]
        return x
    W = inv[T]
    for a, b, c in W:
        ra, rb = find(a), find(b)
        if ra != rb:
            parent[rb] = ra
        ra, rc = find(a), find(c)
        if rc != ra:
            parent[rc] = ra
    return np.array([find(x) for x in W[:, 0]])


class Build:
    def __init__(self):
        self.v, self.f, self.m, self.s = [], [], [], []

    def Add(self, verts, faces, mat, smooth=False):
        base = len(self.v)
        self.v += [tuple(float(c) for c in p) for p in verts]
        self.f += [tuple(base + i for i in face) for face in faces]
        number = MATERIAL_NAMES.index(mat) if isinstance(mat, str) else None
        self.m += [number] * len(faces) if number is not None else list(mat)
        self.s += [smooth] * len(faces)

    def Lathe(self, profile, n, mat, x=0.0, y=0.0, phase=None, caps=True):
        """Segments of a body of revolution along Z; profile is (z, diameter) pairs. Smooth round 24 sides or more."""
        phase = (math.pi / 2 - math.pi / n) if phase is None else phase  # a flat toward +Y
        ring = [(math.cos(phase + 2 * math.pi * i / n), math.sin(phase + 2 * math.pi * i / n)) for i in range(n)]
        for (z0, d0), (z1, d1) in zip(profile[:-1], profile[1:]):
            verts = [(x + c * d0 / 2, y + s * d0 / 2, z0) for c, s in ring] + [(x + c * d1 / 2, y + s * d1 / 2, z1) for c, s in ring]
            faces = [(i, (i + 1) % n, n + (i + 1) % n, n + i) for i in range(n)]
            self.Add(verts, faces, mat, smooth=n >= 24)
        if caps:
            for z, d in (profile[0], profile[-1]):
                if d > 0.01:
                    self.Add([(x + c * d / 2, y + s * d / 2, z) for c, s in ring], [tuple(range(n))], mat)

    def Box(self, x0, x1, y0, y1, z0, z1, mat):
        v = [(x0, y0, z0), (x1, y0, z0), (x1, y1, z0), (x0, y1, z0), (x0, y0, z1), (x1, y0, z1), (x1, y1, z1), (x0, y1, z1)]
        f = [(0, 1, 2, 3), (4, 5, 6, 7), (0, 1, 5, 4), (1, 2, 6, 5), (2, 3, 7, 6), (3, 0, 4, 7)]
        self.Add(v, f, mat)

    def Glb(self, name, keep=None, move=None, remat=None):
        """The shipped part's shells. keep(lo, hi, triangles) picks shells; move(points, lo, hi) edits a shell's
        points; remat(centre, normal, material, lo, hi) renames a triangle's material."""
        part = ReadGltf((ROOT / 'GameData' / 'Models' / (name + '.glb')).read_bytes())
        P = np.array([v[0] for v in part.vertices], dtype=np.float64)
        M = np.array([v[2] for v in part.vertices], dtype=np.int64)
        T = np.array(part.indices, dtype=np.int64).reshape(-1, 3)
        roots = ShellRoots(P, T)
        for r in np.unique(roots):
            tri = T[roots == r]
            ids = np.unique(tri.reshape(-1))
            pts = P[ids]
            lo, hi = pts.min(0), pts.max(0)
            if keep is not None and not keep(lo, hi, len(tri)):
                continue
            if move is not None:
                pts = move(pts.copy(), lo, hi, len(tri))
            local = {int(g): i for i, g in enumerate(ids)}
            faces = [tuple(local[int(g)] for g in t) for t in tri]
            mats = []
            for t in tri:
                a, b, c = (pts[local[int(g)]] for g in t)
                m = MATERIAL_NAMES[int(M[t[0]])]
                if remat is not None:
                    nrm = np.cross(b - a, c - a)
                    nrm = nrm / (np.linalg.norm(nrm) + 1e-12)
                    m = remat((a + b + c) / 3, nrm, m, lo, hi)
                mats.append(MATERIAL_NAMES.index(m))
            self.Add(pts, faces, mats)

    def Object(self, name, materials, matrices):
        mesh = bpy.data.meshes.new(name)
        mesh.from_pydata(self.v, [], self.f)
        for m in materials:
            mesh.materials.append(m)
        mesh.polygons.foreach_set('material_index', self.m)
        mesh.polygons.foreach_set('use_smooth', self.s)
        mesh.update()
        for i, matrix in enumerate(matrices):
            ob = bpy.data.objects.new(f'{name}-{i}', mesh)
            ob.matrix_world = matrix
            bpy.context.scene.collection.objects.link(ob)


def Stage(sunFrom):
    bpy.ops.wm.read_factory_settings(use_empty=True)
    scene = bpy.context.scene
    scene.render.engine = 'CYCLES'
    scene.cycles.device = 'CPU'
    scene.cycles.samples = 24
    scene.cycles.use_denoising = False
    scene.cycles.max_bounces = 1
    scene.render.film_transparent = True
    scene.view_settings.view_transform = 'Standard'
    scene.view_settings.look = 'None'
    world = bpy.data.worlds.new('sky')
    world.use_nodes = True
    world.node_tree.nodes['Background'].inputs['Color'].default_value = (1, 1, 1, 1)
    world.node_tree.nodes['Background'].inputs['Strength'].default_value = 0.02
    scene.world = world
    sun = bpy.data.lights.new('star', 'SUN')
    sun.energy = math.pi
    sun.angle = math.radians(0.062)
    ob = bpy.data.objects.new('star', sun)
    s = Vector(sunFrom).normalized()
    ob.rotation_euler = s.to_track_quat('Z', 'Y').to_euler()
    scene.collection.objects.link(ob)
    return Materials()


def Shoot(path, centre, forward, up, widthMeters, pixels):
    scene = bpy.context.scene
    cam = bpy.data.cameras.new('cam')
    cam.type = 'ORTHO'
    cam.ortho_scale = widthMeters
    cam.clip_start, cam.clip_end = 1.0, 2000.0
    f = Vector(forward).normalized()
    r = f.cross(Vector(up)).normalized()
    u = r.cross(f)
    m = Matrix((r, u, -f)).transposed().to_4x4()
    m.translation = Vector(centre) - f * 500.0
    ob = bpy.data.objects.new('cam', cam)
    ob.matrix_world = m
    scene.collection.objects.link(ob)
    scene.camera = ob
    scene.render.resolution_x, scene.render.resolution_y = pixels
    scene.render.resolution_percentage = 100
    scene.render.image_settings.file_format = 'PNG'
    scene.render.image_settings.color_mode = 'RGBA'
    scene.render.filepath = str(path)
    bpy.ops.render.render(write_still=True)
    print(f'SHOT {Path(path).name} ortho width_m={widthMeters:g} px={pixels[0]}x{pixels[1]} m_per_px={widthMeters / pixels[0]:.5f}')


def RoofAndSide(x):
    """The same hull twice: roof to the camera at x, and its side to the camera further right."""
    return lambda side: Matrix.Translation((x, 0, 0)) @ (Matrix.Rotation(math.pi / 2, 4, 'Z') if side else Matrix.Identity(4))


# ---------------------------------------------------------------- the seat's ship
def SeatAft(lo, hi, n):
    tank = min(abs(lo[0]), abs(hi[0])) >= 2.3 and lo[2] >= -2.2 and lo[0] * hi[0] > 0
    collar = hi[1] <= -1.4 and abs(lo[2]) < 2.2 and abs(hi[2]) < 2.2
    return lo[2] >= 5.0 or tank or collar


def SeatCommon(b):
    b.Lathe([(9.0, 2.6), (10.6, 1.6)], 12, 'truss')            # the thrust frame's place (A1-01), a stand-in
    b.Box(-0.8, 0.8, 1.85, 2.0, 2.9, 4.5, 'panel')              # the dorsal port
    b.Box(-1.1, 1.1, 1.8, 1.9, 2.6, 4.8, 'accent')              # and its collar


def Panes(b, d, z0, z1, count):
    for i in range(count):
        a = math.radians(90 + (i - (count - 1) / 2) * (150 / count))
        c, s = math.cos(a), math.sin(a)
        r = d / 2 + 0.02
        t = (-s, c)
        v = [(c * r + t[0] * w, s * r + t[1] * w, z) for z in (z0, z1) for w in (-0.45, 0.45)]
        b.Add(v, [(0, 1, 3, 2)], 'lamp')


def SeatA1():
    """Agent 1's blunt stack (A1-03) as Agent 2 reads it: A1 gives the drum one figure, 'about 5 m'."""
    b = Build()

    def remat(centre, normal, m, lo, hi):
        tankShell = hi[2] - lo[2] > 7 and min(abs(lo[0]), abs(hi[0])) >= 2.3
        if tankShell and m == 'hull' and (centre[2] < lo[2] + 0.9 or centre[2] > hi[2] - 0.9):
            return 'accent'
        return m
    b.Glb('SeatShip', keep=SeatAft, remat=remat)
    b.Lathe([(-15.0, 5.0), (-14.7, 5.0)], 24, 'hull')                                   # bow plate
    b.Lathe([(-14.7, 4.5), (-14.45, 4.5)], 24, 'panel', caps=False)                     # reveal
    b.Lathe([(-14.45, 5.0), (-12.9, 5.0)], 24, 'hull')
    b.Lathe([(-12.9, 5.0), (-10.9, 5.0)], 24, 'panel', caps=False)                      # the one window tile
    Panes(b, 5.0, -12.2, -11.6, 6)
    b.Lathe([(-10.9, 5.0), (-9.45, 5.0)], 24, 'hull')
    z = -9.45
    for end in (-4.7, 0.3, 5.3, 9.0):                                                   # a reveal about every 5 m
        b.Lathe([(z, 3.5), (z + 0.25, 3.5)], 12, 'panel', caps=False)
        b.Lathe([(z + 0.25, 3.88), (end, 3.88)], 12, 'hull')
        z = end
    b.Box(-0.3, 0.3, 1.8, 1.9, -9.2, 9.0, 'panel')                                      # the service trench
    SeatCommon(b)
    return b


def SeatSigned():
    """The one design Agent 2 would sign: a stack that narrows forward, its mass aft."""
    b = Build()
    shift = 3.5

    def tank(lo, hi):
        return min(abs(lo[0]), abs(hi[0])) >= 2.3 and lo[2] >= -2.2 and lo[2] < 5.0 and lo[0] * hi[0] > 0

    def move(pts, lo, hi, n):
        if tank(lo, hi):
            pts[:, 2] += shift
        return pts

    def remat(centre, normal, m, lo, hi):
        return 'accent' if (tank(lo, hi) and hi[2] - lo[2] > 7 and m == 'hull') else m
    b.Glb('SeatShip', keep=SeatAft, move=move, remat=remat)
    b.Lathe([(-15.0, 0.6), (-14.5, 0.6)], 8, 'truss')                                   # sensor head
    b.Lathe([(-14.5, 0.3), (-13.0, 0.3)], 8, 'truss')                                   # and boom
    b.Lathe([(-13.0, 3.0), (-12.7, 3.0)], 12, 'panel')                                  # bow plate
    b.Lathe([(-12.7, 3.4), (-11.3, 3.4)], 24, 'hull')                                   # crew drum, 3.4 x 5.0
    b.Lathe([(-11.3, 3.4), (-9.5, 3.4)], 24, 'panel', caps=False)                       # the one window tile
    Panes(b, 3.4, -10.7, -10.1, 4)
    b.Lathe([(-9.5, 3.4), (-7.7, 3.4)], 24, 'hull')
    b.Lathe([(-7.7, 2.0), (-7.45, 2.0)], 12, 'panel', caps=False)                       # reveal
    b.Lathe([(-7.45, 2.2), (-5.25, 2.2)], 12, 'hull')                                   # neck
    b.Lathe([(-5.25, 2.0), (-5.0, 2.0)], 12, 'panel', caps=False)                       # reveal
    b.Lathe([(-5.0, 3.88), (8.75, 3.88)], 12, 'hull')                                   # body, today's 3.88 m
    b.Lathe([(8.75, 3.5), (9.0, 3.5)], 12, 'panel', caps=False)                         # reveal
    b.Box(-0.6, 0.6, 1.8, 1.9, -4.5, 1.5, 'panel')                                      # lamp trough 1.2 x 6
    b.Box(-0.4, 0.4, 1.9, 1.92, -4.3, 1.3, 'lamp')
    b.Box(-0.3, 0.3, 1.8, 1.9, 1.5, 2.6, 'panel')                                       # service trench, aft
    b.Box(-0.3, 0.3, 1.8, 1.9, 4.8, 8.75, 'panel')
    for side in (-1, 1):
        for z in (2.6, 7.4):
            x0, x1 = sorted((side * 1.8, side * 2.5))
            b.Box(x0, x1, -0.6, -0.2, z, z + 0.3, 'truss')                              # tank struts
    SeatCommon(b)
    return b


def Seat(out):
    materials = Stage((-0.5, 0.75, -0.45))
    today = Build()
    today.Glb('SeatShip')
    for i, hull in enumerate((today, SeatA1(), SeatSigned())):
        hull.Object(f'seat{i}', materials, [RoofAndSide(13.0 * i)(False), RoofAndSide(43.0 + 17.0 * i)(True)])
    Shoot(out, (39.5, 0, 0), (0, -1, 0), (0, 0, -1), 92.0, (2760, 990))


# ---------------------------------------------------------------- the guard ship
def GuardLoft(lo, hi, n):
    return n == 76 and abs(lo[2] + 27.0) < 0.01


def GuardA1():
    """A1-11 as Agent 2 reads it: the mid-body's section carried forward to a flat bow plate, a mast before it."""
    b = Build()

    def keep(lo, hi, n):
        prowOnly = hi[2] <= -8.0 and not GuardLoft(lo, hi, n)   # spike, cheeks, visor and its roof plate
        return not prowOnly

    def move(pts, lo, hi, n):
        if GuardLoft(lo, hi, n):
            tip = np.abs(pts[:, 2] + 27.0) < 0.01
            mid = np.abs(pts[:, 2] + 17.0) < 0.01
            pts[tip, 0] *= 12.0 / 2.53
            pts[tip, 1] *= 6.13 / 1.41
            pts[tip, 2] = -26.0
            pts[mid, 0] *= 12.0 / 8.54
            pts[mid, 1] *= 6.13 / 4.50
        return pts
    b.Glb('GuardShip', keep=keep, move=move)
    b.Lathe([(-30.0, 0.8), (-26.0, 0.8)], 8, 'truss')
    return b


def GuardSigned():
    """The wedge kept as plate, cut flat at z = -23 (a bow plate 9.9 x 5.3 m), the visor closed, the mast kept."""
    b = Build()

    def move(pts, lo, hi, n):
        if GuardLoft(lo, hi, n):
            tip = np.abs(pts[:, 2] + 27.0) < 0.01
            pts[tip, 0] *= 4.93 / 2.53
            pts[tip, 1] *= 2.65 / 1.41
            pts[tip, 2] = -23.0
        elif abs(lo[2] + 27.23) < 0.01:                          # the cheek blocks, drawn back with the cut
            pts[:, 2] = -17.29 + (pts[:, 2] + 17.29) * (5.71 / 9.94)
        return pts

    def remat(centre, normal, m, lo, hi):
        return 'panel' if m == 'glass' else m
    b.Glb('GuardShip', move=move, remat=remat)
    return b


def Guard(out):
    materials = Stage((-0.5, 0.75, -0.45))
    today = Build()
    today.Glb('GuardShip')
    for i, hull in enumerate((today, GuardA1(), GuardSigned())):
        hull.Object(f'guard{i}', materials, [RoofAndSide(32.0 * i)(False), RoofAndSide(94.0 + 27.0 * i)(True)])
    Shoot(out, (72.0, 0, 0), (0, -1, 0), (0, 0, -1), 180.0, (2160, 792))


# ---------------------------------------------------------------- the raider
def Raider(out):
    materials = Stage((0.557, 0.5, -0.663))

    def dark(centre, normal, m, lo, hi):
        return {'accent': 'truss', 'lamp': 'panel', 'hull': 'panel'}.get(m, m)

    def pale(centre, normal, m, lo, hi):
        size = hi - lo
        nacelle = abs(size[2] - 11.53) < 0.05 and min(abs(lo[0]), abs(hi[0])) > 12
        pod = abs(size[2] - 26.0) < 0.05 and abs(size[0] - 9.04) < 0.05
        cap = nacelle and abs(normal[2]) > 0.5 and centre[2] < lo[2] + 1.6
        face = pod and abs(normal[2]) > 0.25 and centre[2] < lo[2] + 4.0
        if cap or face:
            return 'hull'
        return {'accent': 'truss', 'lamp': 'panel'}.get(m, m)
    for i, remat in enumerate((None, dark, pale)):
        b = Build()
        b.Glb('Raider', remat=remat)
        b.Object(f'raider{i}', materials, [Matrix.Translation((42.0 * (1 - i), 0, 0))])
    el = math.radians(16)
    Shoot(out, (0, 0, 0), (0, -math.sin(el), math.cos(el)), (0, 1, 0), 126.0, (2016, 544))


if __name__ == '__main__':
    {'seat': Seat, 'guard': Guard, 'raider': Raider}[sys.argv[1]](sys.argv[2])
