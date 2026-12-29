"""The ground on a slant for the software preview (ADR-102): NeuronClient/Shader/TerrainBakePS.hlsl and TerrainPS.hlsl over
numpy, function by function, under the shaders' own names. MeshParityTests holds the shaders against its picture
(Tests/NeuronClientTests/Fixtures/TerrainPreview.png, written by SlabGolden.py)."""

import math
from concurrent.futures import ThreadPoolExecutor

import numpy as np

F = np.float32
MAP_SIDE = 2048
MAP_CROWDING = 2.0
SITE_REACH = 0.20
SITE_CORE = 0.065
HIGHEST = 0.62
FARTHEST = 11.0
MARCH_STEPS = 220
HALVINGS = 7
COARSE_OCTAVES = 9
FINE_OCTAVES = 12
CREST_OCTAVES = 4
SHADOW_REACH = 1.2
STARLIGHT = 1.5
STAR_COLOR = np.array([1.0, 0.965, 0.90], F)
SKY_COLOR = np.array([0.62, 0.80, 1.12], F)
CRATERS = ((1.1, 0.32, 0.060), (2.9, 0.30, 0.030), (7.7, 0.26, 0.011), (21.0, 0.30, 0.0036))

TURN = 6.2831853
CONTOUR = 0.0085
DASHES = 34.0
POSTS = 0.055
PICKED = np.array([0.92, 0.96, 1.0], F)


def InParts(_function, _parts, *_arrays):
  # The arrays cut in as many parts, worked out side by side, and put together again.
  pieces = [np.array_split(array, _parts) for array in _arrays]
  with ThreadPoolExecutor(4) as pool:
    results = list(pool.map(lambda piece: _function(*piece), zip(*pieces)))
  if isinstance(results[0], tuple):
    return tuple(np.concatenate(column) for column in zip(*results))
  return np.concatenate(results)


def Smoothstep(_low, _high, _value):
  t = np.clip((_value - _low) / (_high - _low), 0, 1)
  return t * t * (3 - 2 * t)


def Decode(_display):
  return np.where(_display <= 0.04045, _display / 12.92, ((np.maximum(_display, 0) + 0.055) / 1.055)**2.4)


def Encode(_light):
  light = np.clip(_light, 0, 1)
  return np.where(light <= 0.0031308, light * 12.92, 1.055 * np.maximum(light, 1e-6)**(1 / 2.4) - 0.055)


def Hash(_x, _y, _salt):
  h = (_x.astype(np.uint32) * np.uint32(374761393) + _y.astype(np.uint32) * np.uint32(668265263) +
       np.uint32((int(_salt) * 2246822519) & 0xFFFFFFFF))
  h = (h ^ (h >> np.uint32(13))) * np.uint32(1274126177)
  return ((h ^ (h >> np.uint32(16))) & np.uint32(0xFFFFFF)).astype(F) / F(16777216)


def Noise(_x, _y, _salt):
  wholeX, wholeY = np.floor(_x), np.floor(_y)
  fx, fy = _x - wholeX, _y - wholeY
  x, y = wholeX.astype(np.int32), wholeY.astype(np.int32)
  ux, uy = fx * fx * fx * (fx * (fx * 6 - 15) + 10), fy * fy * fy * (fy * (fy * 6 - 15) + 10)
  dux, duy = 30 * fx * fx * (fx * (fx - 2) + 1), 30 * fy * fy * (fy * (fy - 2) + 1)
  a, b, c, d = Hash(x, y, _salt), Hash(x + 1, y, _salt), Hash(x, y + 1, _salt), Hash(x + 1, y + 1, _salt)
  cross = a - b - c + d
  return a + (b - a) * ux + (c - a) * uy + cross * ux * uy, dux * (b - a + cross * uy), duy * (c - a + cross * ux)


class Terrain:

  def __init__(self, _pass):
    # The pass as the driver writes it: the camera, the area, the sites and the marks.
    self.eye, self.right, self.up, self.forward, self.sun = (np.array(_pass[name], F) for name in ('eye', 'right', 'up', 'forward', 'sun'))
    self.bodyRadius, self.focal, self.seed, self.rim = F(_pass['body']), F(_pass['focal']), int(_pass['seed']), _pass['rim']
    self.axis = _pass['axis']
    self.nearY, self.lengthY, self.halfWidth, self.widening = (F(value) for value in _pass['map'])
    self.sites, self.marks = _pass['sites'], _pass['marks']
    self.width, self.height = _pass['size']

  def Rise(self, _x, _y):
    free, clear = np.ones(_x.shape, F), np.ones(_x.shape, F)
    for x, y in self.sites:
      square = (_x - F(x))**2 + (_y - F(y))**2
      free *= 1 - np.exp(-(square / F(SITE_REACH**2))**2)
      clear *= 1 - np.exp(-(square / F(SITE_CORE**2))**2)
    free *= (0.26 + 0.74 * Smoothstep(0.62, 1.5, np.hypot(_x, _y))) * (1 - 0.72 * Smoothstep(0.45, 1.0, -_y))
    return free, clear

  def Height(self, _x, _y, _octaves):
    seed = self.seed
    warpX, warpY = Noise(_x * F(1.1) + F(7), _y * F(1.1), seed + 50)[0], Noise(_x * F(1.1), _y * F(1.1) + F(31), seed + 51)[0]
    qx, qy = (_x + (warpX - F(0.5)) * F(0.45)) * F(1.55), (_y + (warpY - F(0.5)) * F(0.45)) * F(1.55)
    folds, slopeX, slopeY = np.zeros(_x.shape, F), np.zeros(_x.shape, F), np.zeros(_x.shape, F)
    weight = 0.5
    for octave in range(_octaves):
      value, alongX, alongY = Noise(qx, qy, seed + octave)
      leans = 1.0
      if octave < CREST_OCTAVES:
        offset = 2 * value - 1
        rounded = np.sqrt(offset * offset + F(0.006 if octave > 0 else 0.012))
        crest = F(1.04) - rounded
        value, turn = crest * crest, -4 * offset / rounded * crest
        alongX, alongY, leans = alongX * turn, alongY * turn, 0.55
      slopeX += alongX * F(weight * leans)
      slopeY += alongY * F(weight * leans)
      folds += F(weight) * value / (1 + F(0.9) * (slopeX * slopeX + slopeY * slopeY))
      weight *= 0.49
      qx, qy = (F(0.8) * qx - F(0.6) * qy) * F(2.03) + F(3.1), (F(0.6) * qx + F(0.8) * qy) * F(2.03) + F(1.7)
    rise, clear = self.Rise(_x, _y)
    broad = F(0.35) + Smoothstep(0.35, 0.75, Noise(_x * F(0.55) + F(3), _y * F(0.55) + F(9), seed + 80)[0])
    beyond = 1 - F(0.58) * Smoothstep(1.1, 2.8, _y)
    height = folds * F(0.5) * broad * F(0.95) * rise * beyond
    for size, (cells, share, depth) in enumerate(CRATERS):
      atX, atY = _x * F(cells), _y * F(cells)
      wholeX, wholeY = np.floor(atX), np.floor(atY)
      x, y = wholeX.astype(np.int32), wholeY.astype(np.int32)
      middleX = 0.5 + (Hash(x, y, seed + 110 + size) - F(0.5)) * F(0.34)
      middleY = 0.5 + (Hash(x, y, seed + 120 + size) - F(0.5)) * F(0.34)
      out = np.hypot(atX - wholeX - middleX, atY - wholeY - middleY) / (F(0.10) + F(0.22) * Hash(x, y, seed + 130 + size))
      past = (out - 1) / np.where(out < 1, F(0.16), F(0.30))
      bowl = np.where(out < 1, np.maximum(out * out, F(0.25)) - 1, 0) + F(0.42) * np.exp(-past * past)
      deep = bowl * F(depth) * (F(0.4) + F(0.6) * Hash(x, y, seed + 140 + size)) * (F(0.25) + F(0.75) * rise) * clear
      height += np.where(Hash(x, y, seed + 100 + size) < share, deep, 0)
    return height.astype(F)

  def Fall(self, _x, _y):
    return (_x * _x + _y * _y) / (2 * self.bodyRadius)

  def MakeMap(self):
    u = (np.arange(MAP_SIDE, dtype=F) + F(0.5)) / MAP_SIDE

    def Rows(_v):
      along = self.lengthY * _v / (1 + F(MAP_CROWDING) * (1 - _v))
      x = (2 * u[None] - 1) * (self.halfWidth + self.widening * along)[:, None]
      return self.Height(x, np.broadcast_to((self.nearY + along)[:, None], x.shape), COARSE_OCTAVES)

    self.map = InParts(Rows, 32, u)

  def MapHeight(self, _x, _y):
    along = np.clip(_y - self.nearY, 0, self.lengthY)
    u = F(0.5) + F(0.5) * _x / (self.halfWidth + self.widening * along)
    v = along * F(1 + MAP_CROWDING) / (self.lengthY + F(MAP_CROWDING) * along)
    texelX, texelY = (np.clip(at * MAP_SIDE - F(0.5), 0, F(MAP_SIDE - 1.001)) for at in (u, v))
    x, y = texelX.astype(np.int32), texelY.astype(np.int32)
    shareX, shareY = texelX - x, texelY - y
    flat, at = self.map.ravel(), y * MAP_SIDE + x
    a, b, c, d = flat[at], flat[at + 1], flat[at + MAP_SIDE], flat[at + MAP_SIDE + 1]
    low, high = a + (b - a) * shareX, c + (d - c) * shareX
    return low + (high - low) * shareY

  def GroundAt(self, _x, _y):
    return self.MapHeight(_x, _y) - self.Fall(_x, _y)

  def RayAt(self, _x, _y):
    ray = (self.forward[None] * self.focal + self.right[None] * (_x - F(self.axis[0]))[:, None] - self.up[None] *
           (_y - F(self.axis[1]))[:, None]).astype(F)
    return ray / np.linalg.norm(ray, axis=1)[:, None]

  def Reach(self, _ray):
    eye = self.eye
    a = (_ray[:, 0]**2 + _ray[:, 1]**2) / (2 * self.bodyRadius)
    b = _ray[:, 2] + (eye[0] * _ray[:, 0] + eye[1] * _ray[:, 1]) / self.bodyRadius
    c = eye[2] + self.Fall(eye[0], eye[1]) - F(HIGHEST)
    inside = b * b - 4 * a * c
    alive = np.flatnonzero((inside > 0) & (b < 0))
    reach = np.zeros(len(_ray), F)
    reach[alive] = (-b[alive] - np.sqrt(inside[alive])) / (2 * np.maximum(a[alive], F(1e-9)))
    before, met = reach.copy(), np.zeros(len(_ray), bool)
    for _ in range(MARCH_STEPS):
      alive = alive[reach[alive] < FARTHEST]
      if not len(alive):
        break
      at = eye + _ray[alive] * reach[alive, None]
      gap = at[:, 2] - self.GroundAt(at[:, 0], at[:, 1])
      down = gap <= 0
      met[alive[down]] = True
      alive, gap = alive[~down], gap[~down]
      before[alive] = reach[alive]
      reach[alive] += np.maximum(gap * F(0.42), F(0.00066) * reach[alive])
    hit = np.flatnonzero(met)
    low, high = before[hit], reach[hit]
    for _ in range(HALVINGS):
      middle = (low + high) * F(0.5)
      at = eye + _ray[hit] * middle[:, None]
      under = at[:, 2] <= self.GroundAt(at[:, 0], at[:, 1])
      high, low = np.where(under, middle, high), np.where(under, low, middle)
    out = np.zeros(len(_ray), F)
    out[hit] = high
    return out

  def Lit(self, _x, _y, _ground):
    level = float(np.hypot(self.sun[0], self.sun[1]))
    towardX, towardY, climb = F(self.sun[0] / level), F(self.sun[1] / level), F(self.sun[2] / level)
    lit = np.ones(_x.shape, F)
    along = 0.006
    while along < SHADOW_REACH:
      over = _ground + climb * F(along) - self.GroundAt(_x + towardX * F(along), _y + towardY * F(along))
      lit = np.minimum(lit, np.clip(F(0.5) + over / F(along * 0.045 + 0.002), 0, 1))
      along = along * 1.09 + 0.0015
    return lit

  def RingMean(self, _x, _y, _radius):
    total = 0
    for spoke in range(8):
      angle = 0.7853982 * (spoke + 0.5)
      total = total + self.MapHeight(_x + F(_radius * math.cos(angle)), _y + F(_radius * math.sin(angle)))
    return total / 8

  def Light(self, _x, _y, _reach):
    pixel = np.maximum(_reach / self.focal * F(0.9), F(0.0004))
    height = self.Height(_x, _y, FINE_OCTAVES)
    slopeX = (self.Height(_x + pixel, _y, FINE_OCTAVES) - height) / pixel
    slopeY = (self.Height(_x, _y + pixel, FINE_OCTAVES) - height) / pixel
    nx, ny = _x / self.bodyRadius - slopeX, _y / self.bodyRadius - slopeY
    length = np.sqrt(nx * nx + ny * ny + 1)
    nx, ny, nz = nx / length, ny / length, 1 / length

    broad = np.maximum(3 * pixel, F(0.006))
    broadX = (self.MapHeight(_x + broad, _y) - self.MapHeight(_x - broad, _y)) / (2 * broad)
    broadY = (self.MapHeight(_x, _y + broad) - self.MapHeight(_x, _y - broad)) / (2 * broad)
    level = Smoothstep(0.84, 0.975, F(0.6) / np.sqrt(1 + broadX * broadX + broadY * broadY) + F(0.4) * nz)

    turnedX, turnedY = _x * F(0.8) - _y * F(0.6), _x * F(0.6) + _y * F(0.8)
    backX, backY = _x * F(0.6) - _y * F(0.8), _x * F(0.8) + _y * F(0.6)
    stain = sum(F(share) * Noise(turnedX * F(scale), turnedY * F(scale), salt)[0]
                for scale, share, salt in ((5.0, 0.5, 900), (11.3, 0.28, 901), (27.7, 0.22, 902)))
    grain = F(0.5) * Noise(backX * F(63), backY * F(63), 911)[0] + F(0.5) * Noise(backX * F(139), backY * F(139), 912)[0]
    wide = Noise(_x * F(2.1), _y * F(2.1), 902)[0]
    rock = np.array([0.33, 0.345, 0.375], F) + F(0.10) * stain[:, None]
    ice = np.array([0.58, 0.645, 0.72], F) + np.array([0.12, 0.12, 0.11], F) * grain[:, None]
    cover = level * Smoothstep(0.30, 0.62, F(0.6) * wide + F(0.25) * stain + F(0.15) * grain + F(0.25) * Smoothstep(0.05, 0.3, height))
    ground = rock + (ice - rock) * (F(0.62) * cover)[:, None]
    fault = (Noise(_x * F(0.8) + (stain - F(0.5)) * F(0.07) + F(20), _y * F(0.8) + F(4), 903)[0] - F(0.5)) / F(0.0065)
    ground = ground + (np.array([0.40, 0.25, 0.17], F) - ground) * (np.exp(-fault * fault) * F(0.8) * (F(0.4) + F(0.6) * level))[:, None]

    base = self.MapHeight(_x, _y)
    free = np.clip(
        np.clip(1 - (self.RingMean(_x, _y, 0.03) - base) * 20, 0.45, 1.15) *
        np.clip(1 - (self.RingMean(_x, _y, 0.14) - base) * 6, 0.5, 1.2), 0.3, 1.2)
    star = np.clip(nx * self.sun[0] + ny * self.sun[1] + nz * self.sun[2], 0, 1) * self.Lit(_x, _y, base - self.Fall(_x, _y)) * STARLIGHT
    return Decode(ground) * (star[:, None] * STAR_COLOR + (free * (F(0.055) + F(0.045) * nz))[:, None] * SKY_COLOR)

  def Seen(self, _x, _y):
    ray = self.RayAt(_x, _y)
    reach = self.Reach(ray)
    light = np.zeros((len(_x), 3), F)
    ground = np.flatnonzero(reach > 0)
    if len(ground):
      at = self.eye + ray[ground] * reach[ground, None]
      seen = self.Light(at[:, 0], at[:, 1], reach[ground])
      light[ground] = np.where(seen >= 0.6, 0.6 + 0.4 * (1 - np.exp(-np.maximum(seen - 0.6, 0) / 0.4)), seen)
    return light, reach

  def Picture(self):
    # TerrainBakePS.hlsl's second pass: the colour as the screen shows it, in 255ths, the ground's share, and its distance.
    self.MakeMap()
    y, x = np.mgrid[0:self.height, 0:self.width].astype(F)
    x, y = x.ravel() + F(0.5), y.ravel() + F(0.5)
    light, reach = InParts(self.Seen, 64, x, y)
    share = (reach > 0).astype(F)
    # The shader's derivatives are taken across each block of two by two pixels.
    rows, columns = self.height + self.height % 2, self.width + self.width % 2
    whole = np.pad(reach.reshape(self.height, self.width), ((0, rows - self.height), (0, columns - self.width)), mode='edge')
    across = np.repeat(np.abs(whole[:, 1::2] - whole[:, 0::2]), 2, axis=1)
    down = np.repeat(np.abs(whole[1::2] - whole[0::2]), 2, axis=0)
    jump = np.maximum(across, down)[:self.height, :self.width].ravel()
    edge = np.flatnonzero(jump > 0.025 * np.maximum(reach, 1))
    if len(edge):
      total, part, first = np.zeros((len(edge), 3), F), np.zeros(len(edge), F), reach[edge]
      for offsetX, offsetY in ((-0.125, -0.375), (0.375, -0.125), (-0.375, 0.125), (0.125, 0.375)):
        seen, partReach = InParts(self.Seen, 8, x[edge] + F(offsetX), y[edge] + F(offsetY))
        total += seen * F(0.25)
        part += np.where(partReach > 0, F(0.25), 0)
        first = np.where(first > 0, first, partReach)
      light[edge], share[edge], reach[edge] = total, part, first
    color = np.floor(Encode(light / np.maximum(share, 0.25)[:, None]) * 255 + 0.5)
    return color, np.floor(share * 255 + 0.5) / 255, reach, x, y

  def Ground(self):
    # TerrainPS.hlsl: the picture as light, with the marks on it, and the ground's share, over the whole area.
    color, share, reach, x, y = self.Picture()
    light = Decode(color / F(255)).astype(F)
    on = np.flatnonzero(share > 0)
    place = self.eye + self.RayAt(x[on], y[on]) * reach[on, None]
    atX, atY = place[:, 0], place[:, 1]
    height = place[:, 2] + self.Fall(atX, atY)
    pixel = reach[on] / self.focal
    lit = light[on]
    for mark in self.marks:
      self.Lay(mark, lit, atX, atY, height, pixel)
    light[on] = lit
    shape = (self.height, self.width)
    return light.reshape(*shape, 3), share.reshape(shape)

  def Lay(self, _mark, _light, _x, _y, _height, _pixel):
    kind, radius, strength, color = _mark['kind'], _mark['radius'], _mark['strength'], np.array(_mark['color'][:3], F)
    offX, offY = _x - F(_mark['at'][0]), _y - F(_mark['at'][1])
    if kind <= 2:
      near = np.flatnonzero(np.hypot(offX, offY) / radius <= 1.9)
      offX, offY, light, out = offX[near], offY[near], _light[near], np.hypot(offX[near], offY[near]) / radius
      line = _pixel[near] / radius
      rim = np.clip(self.rim - np.abs(out - 1) / line + 0.5, 0, 1)[:, None]
      if kind == 0:
        inside = np.clip((1 - out) / line + 0.5, 0, 1)
        level = light @ np.array([0.25, 0.60, 0.15], F)
        cover = (inside * (0.30 + 0.50 * strength) * (0.35 + 0.65 * Smoothstep(0, 1, out)))[:, None]
        light = light + (color * (2.1 * level + 0.045 + 0.10 * strength)[:, None] - light) * cover
        contour = _height[near] / CONTOUR
        light = light + color * (inside * np.clip(1 - np.abs(contour - np.round(contour)) / 0.10, 0, 1) * (0.05 + 0.13 * strength))[:, None]
        light = light + color * np.where(out > 1, np.exp(-7 * (out - 1)) * (0.02 + 0.07 * strength), 0)[:, None]
        light = light * (1 - 0.85 * rim) + color * (rim * (0.45 + 0.5 * strength))
      else:
        around = np.arctan2(offY, offX) / TURN + 1
        if kind == 1:
          dash = np.clip((np.abs(np.mod(around * DASHES, 1) - 0.5) - 0.22) * 12 + 0.5, 0, 1)[:, None]
          light = light * (1 - 0.8 * rim * dash) + color * (0.8 * rim * dash)
        else:
          arc = np.clip((np.abs(np.mod(around * 4, 1) - 0.5) - 0.16) * 30 + 0.5, 0, 1)
          ring = np.clip(1.7 * self.rim - np.abs(out - 1.12) / line + 0.5, 0, 1) * arc
          light = light + (PICKED - light) * ring[:, None]
      _light[near] = light
    elif kind == 3:
      wayX, wayY = _mark['to'][0] - _mark['at'][0], _mark['to'][1] - _mark['at'][1]
      far = max(math.hypot(wayX, wayY), 1e-4)
      along = (offX * F(wayX) + offY * F(wayY)) / far
      bend = 0.018 * np.sin(TURN * np.clip(along / far, 0, 1))
      across = np.abs((offX * F(wayY) - offY * F(wayX)) / far + bend)
      near = np.flatnonzero((along >= 0.035) & (along <= far - 0.05) & (across <= 0.08))
      along, across, pixel = along[near], across[near], _pixel[near]
      light = _light[near] * (1 - 0.62 * np.clip((0.0085 - across) / np.maximum(pixel, 0.0008) + 0.5, 0, 1))[:, None]
      wire = np.clip((np.maximum(0.0018, 0.8 * pixel) - across) / pixel + 0.5, 0, 1)
      light = light + color * (0.95 * wire + 0.12 * np.exp(-across / 0.012))[:, None]
      post = (np.mod(along / POSTS, 1) - 0.5) * POSTS
      _light[near] = light + (color + 0.6) * np.exp(-(post * post + across * across) / 0.0032**2)[:, None]
    else:
      level = float(np.hypot(self.sun[0], self.sun[1]))
      shadowLength = _mark['height'] * level / float(self.sun[2])
      distance = np.hypot(offX, offY)
      near = np.flatnonzero((distance / radius <= 4) | (distance <= shadowLength + radius))
      offX, offY, out = offX[near], offY[near], distance[near] / radius
      awayX, awayY = -float(self.sun[0]) / level, -float(self.sun[1]) / level
      down = np.clip(offX * awayX + offY * awayY, 0, shadowLength)
      wide = radius * (0.75 + (0.16 - 0.75) * down / shadowLength)
      shadow = np.clip((wide - np.hypot(offX - awayX * down, offY - awayY * down)) / (0.006 + 0.10 * down) + 0.5, 0, 1)
      light = _light[near] * (1 - 0.58 * shadow)[:, None]
      light = light * (1 - 0.45 * np.exp(-(out / 0.95)**4))[:, None]
      _light[near] = light + color * (strength * 0.5 / (1 + out * out / 0.6)**2)[:, None]
