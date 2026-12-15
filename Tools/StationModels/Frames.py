"""The two open frames: the collar that holds a free site's place, and the frame round a section in build."""

import math

from Kit import ACCENT, HULL, TRUSS, Builder, Spine, Yaw

COLLAR_HEIGHT = 14.0
COLLAR_RADIUS = 16.0
# The build frame is made this tall and is stretched along the spire to the section it stands round.
BUILD_FRAME_HEIGHT = 20.0
BUILD_FRAME_RADIUS = 34.0
BUILD_FRAME_POSTS = 8


def Ring(_radius, _height, _count, _phaseDegrees=0.0):
  return [(_radius * math.cos(math.radians(_phaseDegrees) + 2.0 * math.pi * index / _count), _height,
           _radius * math.sin(math.radians(_phaseDegrees) + 2.0 * math.pi * index / _count))
          for index in range(_count)]


def Collar():
  """An empty place on the spire: a thin spine, and an open ring of struts where a section will stand."""
  b = Builder()
  Spine(b, COLLAR_HEIGHT, _radius=2.5, _segments=8)
  low = Ring(COLLAR_RADIUS, 2.0, 12)
  high = Ring(COLLAR_RADIUS, COLLAR_HEIGHT - 2.0, 12)
  b.Polyline(low, 0.7, _closed=True)
  b.Polyline(high, 0.7, _closed=True)
  for index in range(0, 12, 2):
    b.Strut(low[index], high[index], 0.7)
  for index in range(0, 12, 4):
    b.Strut((0.0, 1.0, 0.0), low[index], 0.6)
    b.Strut((0.0, COLLAR_HEIGHT - 1.0, 0.0), high[index + 2], 0.6)
  return b


def BuildFrame():
  """Scaffold round a section under construction: posts, three hoops, a brace in every other bay."""
  b = Builder()
  levels = [Ring(BUILD_FRAME_RADIUS, height, BUILD_FRAME_POSTS, 22.5) for height in (0.0, 10.0, 20.0)]
  for index in range(BUILD_FRAME_POSTS):
    b.Strut(levels[0][index], levels[2][index], 1.0)
    following = (index + 1) % BUILD_FRAME_POSTS
    if index % 2 == 0:
      b.Strut(levels[0][index], levels[1][following], 0.6)
      b.Strut(levels[1][following], levels[2][index], 0.6)
  for level in levels:
    b.Polyline(level, 0.8, _closed=True)
  # Four tie beams in to the spire at the middle hoop, each with a work platform.
  for index in range(0, BUILD_FRAME_POSTS, 2):
    with b.At(Yaw(-22.5 - 45.0 * index)):
      b.Strut((BUILD_FRAME_RADIUS, 10.0, 0.0), (BUILD_FRAME_RADIUS - 7.0, 10.0, 0.0), 0.8)
      b.Box((BUILD_FRAME_RADIUS - 4.0, 9.4, 0.0), (5.0, 0.4, 4.0), ACCENT)
  return b


PARTS = {'Collar': Collar, 'BuildFrame': BuildFrame}
