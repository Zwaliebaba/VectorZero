"""The hulls: each a ship of its own silhouette, its centre at the origin and its nose toward -Z, +Y up.

Lengths are the working figures of Design/3DPlan.md section 4: 30 to 120 m, in true proportion to the station.
"""

from Kit import ACCENT, GLASS, HULL, LAMP, PANEL, TRUSS, Band, Builder, Frame, Octagon, Roll, Scale, Translate

FORWARD = (0.0, 0.0, -1.0)
AFT = (0.0, 0.0, 1.0)


def Body(_builder, _stations, _material=HULL, _chamfer=0.3):
  """A hull skin over stations given nose first: (z, half width, half height) or with a height offset."""
  sections = []
  for station in _stations:
    offset = station[3] if len(station) > 3 else 0.0
    sections.append(Octagon(station[1], station[2], station[0], _chamfer, _y=offset))
  _builder.Loft(sections, _material)


def Nozzle(_builder, _x, _y, _z, _radius, _length):
  """An engine bell opening aft, its throat at _z."""
  with _builder.At(Frame((_x, _y, _z), AFT)):
    _builder.Lathe(
      [(0.0, 0.0), (_radius * 0.45, 0.0), (_radius, _length), (_radius * 0.85, _length),
       (_radius * 0.35, 0.3 * _length), (0.0, 0.3 * _length)],
      12,
      TRUSS,
    )


def Mirrored():
  """Both sides of the ship: a block is built once as written and once mirrored in X."""
  return (Scale(1.0, 1.0, 1.0), Scale(-1.0, 1.0, 1.0))


def SeatShip():
  """The seat's own ship, 30 m: a slim dart with a canopy and two swept radiators. The one that arrives."""
  b = Builder()
  Body(b, [(-15.0, 0.4, 0.3), (-10.0, 1.7, 1.1), (-4.0, 2.6, 1.7), (6.0, 2.6, 2.0), (11.0, 2.0, 1.6)])
  Body(b, [(-9.5, 0.9, 0.2, 1.1), (-7.0, 1.4, 0.7, 1.7), (-3.5, 1.5, 0.8, 2.2), (-0.5, 1.0, 0.3, 2.1)], GLASS)
  Nozzle(b, 0.0, 0.0, 11.0, 1.9, 4.0)
  for side in Mirrored():
    with b.At(side):
      b.Plate([(2.4, 0.0, -1.0), (2.4, 0.0, 8.0), (9.5, 0.6, 11.5), (9.5, 0.6, 7.0)], 0.35, PANEL)
      b.Box((9.5, 0.6, 9.2), (0.7, 0.7, 5.2), HULL, {'+x': LAMP})
  return b


def SurveyShip():
  """The survey ship, 45 m: a small body behind a great dish, a probe ahead of it and a boom to either side."""
  b = Builder()
  Body(b, [(-9.0, 2.2, 2.2), (-5.0, 3.6, 3.4), (10.0, 3.6, 3.4), (15.0, 2.6, 2.6)])
  Body(b, [(-7.5, 1.6, 0.3, 2.9), (-4.0, 2.0, 0.6, 3.7), (-1.0, 1.6, 0.3, 3.6)], GLASS)
  with b.At(Frame((0.0, 0.0, -9.0), FORWARD)):
    b.Dish(10.0, 3.2, 24, HULL)
    b.Lathe([(0.0, 3.0), (0.8, 3.0), (0.8, 4.2), (0.0, 4.2)], 6, LAMP)
  b.Strut((0.0, 0.0, -9.0), (0.0, 0.0, -22.5), 0.5, TRUSS)
  b.Box((0.0, 0.0, -21.5), (1.4, 1.4, 2.0), ACCENT)
  for side in Mirrored():
    with b.At(side):
      b.Strut((3.4, 0.0, 6.0), (19.0, 0.0, 9.0), 0.5, TRUSS)
      b.Box((19.5, 0.0, 9.0), (2.4, 1.6, 4.0), HULL, {'+x': LAMP})
      b.Plate([(3.6, 4.0, 4.0), (3.6, 4.0, 13.0), (3.6, 10.5, 14.0), (3.6, 10.5, 8.0)], 0.3, PANEL)
  Nozzle(b, 0.0, 0.0, 15.0, 2.6, 7.5)
  return b


def Turret(_builder, _y, _z, _up):
  """A gun mount on the hull's roof or its belly: a drum, and two barrels laid forward."""
  with _builder.At(Translate(0.0, _y, _z)):
    _builder.Cylinder((0.0, 0.0, 0.0), (0.0, 2.2 * _up, 0.0), 3.2, 8, HULL)
    for side in (-1.2, 1.2):
      _builder.Strut((side, 1.3 * _up, -2.0), (side, 1.3 * _up, -11.0), 0.7, TRUSS, _caps=True)


def GuardShip():
  """The guard ship, 60 m: a broad armoured wedge with gun mounts above and below, and three engines."""
  b = Builder()
  Body(b, [(-27.0, 2.5, 1.5), (-17.0, 8.5, 4.5), (0.0, 12.0, 6.2), (19.0, 12.0, 6.2), (25.0, 8.5, 4.6)], HULL, 0.42)
  Body(b, [(-18.5, 2.6, 0.3, 4.3), (-14.0, 3.4, 0.8, 5.4), (-9.0, 2.8, 0.3, 6.0)], GLASS)
  Turret(b, 6.2, 0.0, 1.0)
  Turret(b, 6.2, 14.0, 1.0)
  Turret(b, -6.2, 6.0, -1.0)
  b.Strut((0.0, -2.0, -22.0), (0.0, -2.0, -30.0), 1.2, TRUSS, _caps=True)
  for side in Mirrored():
    with b.At(side):
      # A sponson of armour down each flank, with a strip of the seat's colour and a running light.
      b.Box((12.6, 0.0, 9.0), (3.0, 7.0, 22.0), HULL, {'+x': ACCENT})
      b.Box((14.2, 0.0, 1.0), (0.4, 1.4, 4.0), LAMP)
      Nozzle(b, 7.5, 0.0, 25.0, 2.6, 5.0)
  Nozzle(b, 0.0, 0.0, 25.0, 3.2, 5.0)
  return b


def Freighter():
  """The freighter, 110 m: a spine with containers down both sides, a cab ahead and the engines far aft."""
  b = Builder()
  b.Box((0.0, 0.0, 0.0), (3.4, 3.4, 92.0), TRUSS)
  Body(b, [(-55.0, 2.6, 1.8), (-51.0, 5.0, 3.6), (-44.0, 5.0, 3.6)])
  Body(b, [(-53.5, 2.4, 0.3, 2.4), (-50.5, 3.4, 0.6, 3.4), (-47.5, 3.0, 0.3, 3.8)], GLASS)
  # Six slots a side. Two stand empty, so that it reads as a working ship and not as a block.
  empty = {(-1, 4), (1, 1)}
  for slot in range(6):
    z = -34.0 + 13.6 * slot
    b.Box((0.0, 0.0, z - 6.6), (12.0, 1.0, 1.0), TRUSS)
    for side in (-1, 1):
      if (side, slot) in empty:
        continue
      b.Box((side * 7.6, 0.0, z), (11.0, 10.0, 12.2), PANEL if (slot + side) % 3 == 0 else HULL)
  Body(b, [(44.0, 6.5, 5.5), (50.0, 6.5, 5.5), (52.0, 5.0, 4.2)])
  for side in Mirrored():
    with b.At(side):
      Nozzle(b, 3.2, 0.0, 52.0, 2.7, 3.0)
      b.Plate([(6.5, 0.0, 40.0), (6.5, 0.0, 51.0), (19.0, 0.0, 53.0), (19.0, 0.0, 44.0)], 0.4, PANEL)
      b.Box((5.2, 1.0, -47.5), (0.4, 1.2, 3.0), LAMP)
  return b


def Settler():
  """The settler, 120 m: a shield plate, four landers round the neck, a habitat drum, tanks, and big engines."""
  b = Builder()
  with b.At(Frame((0.0, 0.0, -60.0), AFT)):
    # Everything on the axis, nose to tail: the plate that takes the dust, the neck, the drum, the thrust frame.
    b.Lathe(
      [
        (0.0, 0.0),
        (9.0, 0.5),
        (11.0, 2.5),
        (11.0, 3.5),
        (4.0, 5.0),
        (4.0, 24.0),
        (16.0, 28.0),
        (16.0, 40.0, LAMP),
        (16.0, 41.0),
        (16.0, 47.0, GLASS),
        (16.0, 49.0),
        (16.0, 55.0, LAMP),
        (16.0, 56.0),
        (16.0, 68.0),
        (5.0, 72.0),
        (5.0, 100.0),
        (12.0, 104.0),
        (12.0, 110.0),
        (0.0, 110.0),
      ],
      32,
      HULL,
    )
  # The landers: four blunt capsules clamped round the neck, heat shields forward, behind the plate.
  for quarter in range(4):
    with b.At(Roll(45.0 + 90.0 * quarter) @ Frame((9.5, 0.0, -53.0), AFT)):
      b.Lathe([(0.0, 0.0), (3.6, 0.5), (4.6, 2.0, ACCENT), (4.6, 3.5), (1.8, 14.0), (0.0, 14.0)], 16, HULL)
  # Four tanks round the thrust frame.
  for quarter in range(4):
    with b.At(Roll(90.0 * quarter) @ Frame((11.5, 0.0, 26.0), AFT)):
      b.Capsule(6.2, 9.0, 16, HULL, _rings=4)
  for quarter in range(4):
    with b.At(Roll(45.0 + 90.0 * quarter)):
      Nozzle(b, 6.0, 0.0, 50.0, 4.4, 10.0)
  return b


def Trader():
  """The trader's ship, 80 m: three cargo spheres in a row on a keel beam, a cab ahead, a tall fin aft."""
  b = Builder()
  b.Box((0.0, -8.5, 2.0), (4.0, 3.0, 66.0), TRUSS)
  for index in range(3):
    with b.At(Frame((0.0, 1.5, -18.0 + 23.0 * index), AFT)):
      b.Capsule(10.5, 1.0, 24, HULL, _rings=6)
      Band(b, 10.5, -0.4, 0.4, 24, ACCENT)
  Body(b, [(-40.0, 2.0, 1.6, -6.0), (-35.0, 4.6, 3.6, -5.0), (-29.0, 4.6, 3.6, -5.0)])
  Body(b, [(-38.5, 2.0, 0.3, -4.2), (-35.5, 3.0, 0.6, -1.6), (-32.5, 2.6, 0.3, -1.2)], GLASS)
  Body(b, [(33.0, 5.0, 5.0, -5.0), (37.0, 5.0, 5.0, -5.0)])
  b.Plate([(0.0, -1.0, 31.0), (0.0, 15.0, 38.0), (0.0, 15.0, 40.0), (0.0, -1.0, 38.0)], 0.5, PANEL)
  b.Box((0.0, 15.4, 39.0), (0.8, 0.8, 2.4), LAMP)
  b.Box((0.0, -1.4, -36.0), (5.0, 0.5, 1.0), LAMP)
  for side in Mirrored():
    with b.At(side):
      Nozzle(b, 2.6, -5.0, 37.0, 2.2, 3.0)
  return b


def Raider():
  """A raider, 50 m: two prongs raked forward of a pod set well back, engines out on swept stubs."""
  b = Builder()
  Body(b, [(-6.0, 1.5, 1.2), (0.0, 4.2, 3.0), (14.0, 4.6, 3.4), (20.0, 3.0, 2.4)], HULL, 0.45)
  Body(b, [(-3.5, 1.4, 0.3, 2.0), (0.5, 2.0, 0.7, 3.1), (4.5, 1.5, 0.3, 3.5)], GLASS)
  b.Strut((0.0, -2.6, -2.0), (0.0, -2.6, -14.0), 0.9, TRUSS, _caps=True)
  # A raked fin above and a shorter one below.
  b.Plate([(0.0, 3.0, 8.0), (0.0, 11.0, 20.0), (0.0, 11.0, 23.0), (0.0, 3.0, 19.0)], 0.5, HULL)
  b.Plate([(0.0, -3.0, 19.0), (0.0, -7.5, 22.0), (0.0, -7.5, 19.5), (0.0, -3.0, 10.0)], 0.5, HULL)
  for side in Mirrored():
    with b.At(side):
      # The prong: a long spike from the stub's root to a point well ahead of the pod.
      b.Loft(
        [
          [(8.0, 0.0, -25.0), (8.2, 0.2, -25.0), (8.4, 0.0, -25.0), (8.2, -0.2, -25.0)],
          [(6.2, 0.0, -4.0), (8.2, 1.6, -4.0), (10.2, 0.0, -4.0), (8.2, -1.6, -4.0)],
          [(5.6, 0.0, 12.0), (8.2, 2.2, 12.0), (10.8, 0.0, 12.0), (8.2, -2.2, 12.0)],
        ],
        HULL,
        _materials={1: ACCENT},
      )
      b.Plate([(4.0, 0.0, 4.0), (4.0, 0.0, 16.0), (15.0, 0.0, 14.0), (15.0, 0.0, 8.0)], 0.7, HULL)
      with b.At(Frame((15.0, 0.0, 6.0), AFT)):
        b.Lathe([(0.0, 0.0), (1.9, 1.0), (2.3, 12.0), (0.0, 12.0)], 8, HULL)
        Band(b, 2.2, 3.0, 3.6, 8, LAMP)
      Nozzle(b, 15.0, 0.0, 18.0, 2.4, 7.0)
  return b


PARTS = {
  'SeatShip': SeatShip,
  'SurveyShip': SurveyShip,
  'GuardShip': GuardShip,
  'Freighter': Freighter,
  'Settler': Settler,
  'Trader': Trader,
  'Raider': Raider,
}
