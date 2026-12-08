"""The provisional tables of the overhaul's first playable: modules, research, ships, the start and the layout.

Provisional, for the owner's review; tuned on G0. None of these values is decided. `Model.py` plays a greedy player
against them, and `Model.py --tables` prints them as the Markdown that `Design/Overhaul.md` 3.1 carries.

Units follow `CommonLogic/Tuning.h`: materials and propellant in whole units, rates per day, times in minutes here.
"""

import math

MINUTES_PER_HOUR = 60
MINUTES_PER_DAY = 24 * 60

# ── The curve (D95) ──────────────────────────────────────────────────────────────────────────────────────────────
# Every build of a module sits on one step of one curve. A step is 2.6 times as long as the one before it, from 8
# minutes at step 1 to four and a half days at step 8. A step also sets the cost, which grows 1.55 times a step, so
# that the time grows faster than the price: the top levels are slow, and not dear.
CURVE_FIRST_STEP_MINUTES = 8
CURVE_TIME_RATIO = 2.6
CURVE_COST_RATIO = 1.55
CURVE_COST_UNITS_AT_STEP_ONE = 0.25
CURVE_STEPS = 8


def RoundMinutes(minutes):
  """Rounds a raw step time as a player would read it: to the minute under an hour, to five minutes under a day,
  and to the hour above."""
  if minutes < MINUTES_PER_HOUR:
    return round(minutes)
  if minutes < MINUTES_PER_DAY:
    return 5 * round(minutes / 5)
  return MINUTES_PER_HOUR * round(minutes / MINUTES_PER_HOUR)


STEP_MINUTES = [RoundMinutes(CURVE_FIRST_STEP_MINUTES * CURVE_TIME_RATIO ** (step - 1)) for step in range(1, 9)]
STEP_COST_UNITS = [max(1, round(CURVE_COST_UNITS_AT_STEP_ONE * CURVE_COST_RATIO ** (step - 1))) for step in range(1, 9)]


class Module:
  def __init__(self, name, steps, materialsShare, propellantShare, staffed, commandLevel, research=None,
               homeOnly=False, researchFrom=1):
    self.name = name
    self.steps = steps                    # the step of the curve each level sits on, from level 1
    self.maxLevel = len(steps)
    self.materialsShare = materialsShare  # cost of a level = the step's cost units times these shares, rounded
    self.propellantShare = propellantShare
    self.staffed = staffed                # whether its levels need staff against the Habitat cap (D98)
    self.commandLevel = commandLevel      # the Command level that allows this kind of module
    self.research = research              # the item of research that unlocks it, if any (D88)
    self.researchFrom = researchFrom      # the first level that research gates (D133: Defences from level 2)
    self.homeOnly = homeOnly              # one per run, at the home base (D89)

  def Step(self, level):
    return self.steps[level - 1]

  def BuildMinutes(self, level):
    return STEP_MINUTES[self.Step(level) - 1]

  def Cost(self, level):
    units = STEP_COST_UNITS[self.Step(level) - 1]
    return (max(1, round(units * self.materialsShare)) if self.materialsShare else 0,
            round(units * self.propellantShare))


# name, the step of each level, materials share, propellant share, staffed, Command level, research
MODULES = {
  'Command': Module('Command', [4, 6, 7, 7, 8], 3.0, 0.5, False, 1),
  'Mine': Module('Mine', [1, 2, 3, 4, 5, 6, 7, 8], 1.5, 0.0, True, 1),
  'Ice works': Module('Ice works', [1, 2, 3, 4, 5, 6, 7, 8], 1.5, 0.0, True, 1),
  'Depot': Module('Depot', [2, 3, 4, 5, 6, 7], 2.0, 0.0, True, 1),
  'Habitat': Module('Habitat', [2, 3, 4, 5, 6, 7], 1.5, 0.0, False, 1),
  'Lab': Module('Lab', [1, 3, 6], 2.0, 0.5, True, 1, homeOnly=True),
  'Shipyard': Module('Shipyard', [1, 4, 7], 2.0, 0.5, True, 1),
  'Array': Module('Array', [1, 3, 5, 7], 1.5, 0.0, True, 1),
  'Defences': Module('Defences', [3, 4, 5, 6, 7], 2.0, 0.0, True, 1, research='Dug-in defences',
                     researchFrom=2),  # no site (D131); level 1 needs Command 1 and no research (D133)
  'Dock': Module('Dock', [3, 4, 5, 6, 7], 1.5, 0.0, True, 2),
}

# ── What each level gives ────────────────────────────────────────────────────────────────────────────────────────
# Index 0 is level 1.
MINE_MATERIALS_PER_DAY = [6, 8, 9, 10, 12, 14, 16, 18]
ICE_WORKS_PROPELLANT_PER_DAY = [2, 3, 3, 4, 4, 5, 6, 7]

# Command: build sites on Cradle (Veil, a smaller moon, has two fewer), the staff it houses, the build-queue slots,
# and the highest level any other module of the settlement may reach (three above the Command level).
COMMAND_SITES_CRADLE = [6, 7, 8, 9, 10]
VEIL_FEWER_SITES = 2
VEIL_COMMAND_MAX_LEVEL = 4
COMMAND_STAFF = [6, 7, 8, 9, 10]
COMMAND_QUEUE_SLOTS = [2, 3, 4, 4, 5]
COMMAND_CREWS = [1, 1, 2, 2, 2]          # builds of the queue that run at once
MODULE_LEVELS_ABOVE_COMMAND = 3

# The store of the region's pool (D21, D45): Command's own store, then each level of Depot. Depots on Cradle and
# Veil add up, since the two share one pool. (limit, reserve) for materials, then for propellant.
COMMAND_STORE = ((150, 30), (60, 15))
DEPOT_STORE = [((80, 40), (40, 20)), ((120, 60), (60, 30)), ((170, 85), (85, 40)),
               ((230, 115), (115, 55)), ((300, 150), (150, 75)), ((380, 190), (190, 95))]

HABITAT_STAFF = [4, 8, 13, 19, 26, 34]  # staff housed beyond Command's own, at each level


def StaffFor(level):
  """The staff a module at this level needs: one for levels 1 and 2, two for 3 and 4, and so on (D98)."""
  return (level + 1) // 2


# The Array's reach at each brightness (D27), beside Command's own sensor. (hard burn AU, low burn AU, coasting km)
COMMAND_SENSOR = (1.0, 0.1, 50_000)        # Pale Harbor's class in Arden
ARRAY_REACH = [(40.0, 0.3, 100_000),       # hard burns across the system: the first old light (D50)
               (40.0, 1.0, 200_000),       # the Home array's low and coasting reach in Arden
               (100.0, 3.0, 300_000),      # needs Deep array
               (100.0, 10.0, 400_000)]     # needs Deep array
ARRAY_LEVEL_NEEDING_DEEP_ARRAY = 3

DEFENCES_DUG_IN_POINTS = [1, 2, 3, 4, 5]   # level 1 is today's one dug-in point (Tuning.h DUG_IN_POINTS)
# The odds both sides fight by: three to two, the default every force starts with (Fight.h, D19). A side fights
# when the enemy counts no more than 3/2 of what it counts itself.
ACCEPTED_ODDS = (3, 2)
COMMAND_BERTHS = 2
DOCK_BERTHS = [2, 4, 6, 8, 10]             # berths beyond Command's own

LAB_TIER_LEVEL = {1: 1, 2: 2, 3: 3, 4: 3}  # the Lab level each tier of a branch needs (D108)
RESEARCH_QUEUE_SLOTS = 2
SHIPYARD_QUEUE_SLOTS = 2

# ── Research (D108) ──────────────────────────────────────────────────────────────────────────────────────────────
# Each tier has one cost and one time; the charter has its own.
RESEARCH_TIER = {1: ((3, 2), 12 * MINUTES_PER_HOUR),
                 2: ((6, 3), 24 * MINUTES_PER_HOUR),
                 3: ((10, 5), 60 * MINUTES_PER_HOUR),
                 4: ((10, 5), 60 * MINUTES_PER_HOUR)}
CHARTER = ((16, 8), 72 * MINUTES_PER_HOUR)

BRANCHES = {
  'Reach': ['Settler ship', 'Freighter', "Governor's charter"],
  'Sight': ['Deep array', 'Picket buoy', 'Survey drone'],
  'Drive': ['Low-thrust drive', 'Hard-burn drive', 'Running dark'],
  'Guard': ['Guard ship', 'Dug-in defences', 'Convoy escort', 'Relief standing order'],
}


def ResearchItem(name):
  for branch, items in BRANCHES.items():
    if name in items:
      tier = items.index(name) + 1
      cost, minutes = CHARTER if name == "Governor's charter" else RESEARCH_TIER[tier]
      before = items[tier - 2] if tier > 1 else None
      return {'name': name, 'branch': branch, 'tier': tier, 'lab': LAB_TIER_LEVEL[tier], 'cost': cost,
              'minutes': minutes, 'after': before}
  raise KeyError(name)


# ── Ships (stage A) ──────────────────────────────────────────────────────────────────────────────────────────────
# Strength is on section 13's scale; a ship of strength 0 cannot fight. A guard ship is one point of strength, and
# costs materials only (D130): about 30, a guess the model supports. Propellant stays the good for moving and industry.
SHIPS = {
  'Survey ship': {'shipyard': 1, 'research': None, 'cost': (4, 1), 'minutes': 20, 'strength': 0, 'thrustG': 1.0},
  'Settler': {'shipyard': 2, 'research': 'Settler ship', 'cost': (40, 10), 'minutes': 6 * MINUTES_PER_HOUR,
              'strength': 0, 'thrustG': 0.3},
  'Guard ship': {'shipyard': 2, 'research': 'Guard ship', 'cost': (30, 0), 'minutes': 12 * MINUTES_PER_HOUR,
                 'strength': 1, 'thrustG': 1.0},
}
FOUNDING_MINUTES = 2 * MINUTES_PER_DAY     # Tuning.h FOUND_BUILD_DAYS

# ── The layout (D107) and the flight rules (MvpPlan 3.3) ─────────────────────────────────────────────────────────
G_METERS_PER_SECOND_SQUARED = 9.80665
AU_METERS = 1.495978707e11
LIGHT_METERS_PER_SECOND = 299_792_458.0

CRADLE_VEIL_KILOMETERS = 400_000           # Halla to Brask in Arden; with D195 the closest Cradle and Veil come
MARROW_FROM_HOLLIN_AU = 0.6                # the unclaimed group, where the survey ship goes on to
RAIDER_BASE_FROM_HOLLIN_AU = 0.5           # D27's raider, half an AU out, two days at 1 g
TESSALY_FROM_HOLLIN_AU = 34.8              # 4.83 light-hours, as the system-map mockup draws it
HOLLIN_FROM_VALEN_AU = 8.6                 # 1.2 light-hours, as the mockup draws it


def FlightMinutes(meters, thrustG):
  """Accelerate to the midpoint and brake: 2 * sqrt(d / a) (MvpPlan 3.3)."""
  return 2 * math.sqrt(meters / (thrustG * G_METERS_PER_SECOND_SQUARED)) / 60


def LightMinutes(meters):
  return meters / LIGHT_METERS_PER_SECOND / 60


# ── Cradle and Veil, real moons of Hollin (D195): circles round its centre, in conjunction at the start ──────────
HOLLIN_GRAVITATIONAL_PARAMETER = 8 * 1.26686534e17   # Valen.h: 8 Jupiter masses (D193)
CRADLE_ORBIT_METERS = 2.0e9                          # Tuning.h CRADLE_ORBIT_KILOMETERS
VEIL_ORBIT_METERS = 2.4e9                            # Tuning.h VEIL_ORBIT_KILOMETERS
MOONS_START_PHASE = math.pi                          # Tuning.h MOONS_START_PHASE_DEGREES: both on Hollin's sunward side


def MoonAt(radius, seconds):
  """A prograde moon of Hollin: its offset from Hollin's centre, and its velocity, at seconds since the run began."""
  rate = math.sqrt(HOLLIN_GRAVITATIONAL_PARAMETER / radius ** 3)
  angle = MOONS_START_PHASE + rate * seconds
  return ((radius * math.cos(angle), radius * math.sin(angle)),
          (-radius * rate * math.sin(angle), radius * rate * math.cos(angle)))


def CradleVeilMeters(runMinutes):
  """Cradle to Veil at runMinutes since the run began: 400,000 km in conjunction, 4.4 million km at opposition."""
  (cx, cy), _ = MoonAt(CRADLE_ORBIT_METERS, runMinutes * 60)
  (vx, vy), _ = MoonAt(VEIL_ORBIT_METERS, runMinutes * 60)
  return math.hypot(vx - cx, vy - cy)


def MoonFlightMinutes(fromRadius, toRadius, runMinutes, thrustG):
  """A flight from one of Hollin's moons to the other, leaving at runMinutes, as CommonLogic's PlanFlight plans it:
  the ship keeps the velocity of the moon it leaves and burns from rest to rest relative to it, to where the other
  moon will be on arrival; the first such arrival, found in 10-minute steps and narrowed by bisection."""
  t0 = runMinutes * 60
  (sx, sy), (ux, uy) = MoonAt(fromRadius, t0)
  a = thrustG * G_METERS_PER_SECOND_SQUARED

  def lateness(seconds):
    (ex, ey), _ = MoonAt(toRadius, t0 + seconds)
    distance = math.hypot(ex - ux * seconds - sx, ey - uy * seconds - sy)
    return seconds - 2 * math.sqrt(distance / a)

  early, late = 0.0, 600.0
  while lateness(late) < 0:
    early, late = late, late + 600.0
  for _ in range(40):
    middle = (early + late) / 2
    early, late = (middle, late) if lateness(middle) < 0 else (early, middle)
  return late / 60


def BrakingMinutesAtReach(reachMeters, thrustG):
  """How long before arrival a ship braking at this thrust is at this distance: sqrt(2 d / a)."""
  return math.sqrt(2 * reachMeters / (thrustG * G_METERS_PER_SECOND_SQUARED)) / 60


# ── The start (D94) ──────────────────────────────────────────────────────────────────────────────────────────────
START_MODULES = {'Command': 1, 'Mine': 1, 'Ice works': 1}
START_STORES = (100, 40)                   # materials, propellant: about two-thirds of Command's store (D128)
SETTLEMENT_PROPELLANT_USE_PER_DAY = 1      # each settlement's industry, as Halla's 3 and Tuve's 1 in Arden

# ── Upkeep (D45) ─────────────────────────────────────────────────────────────────────────────────────────────────
UPKEEP_PROPELLANT_TENTHS_PER_POINT_PER_DAY = 2

# ── The scripted raids (D50, D115, D122) ─────────────────────────────────────────────────────────────────────────
# (name, launch day and hour, strength on section 13's scale). Each launches from the raider's base at 1 g and is
# sighted as it launches. The day-3 scout has one point (D134): points stay whole, as GameLogic holds them, and one
# guard ship dug in at Cradle, or Defences 2 with no ship (D135), makes it refuse battle at 3:2. The first raid that can hurt comes in week 2: two
# points, which one guard alone cannot beat.
RAIDS = [('Raider scout', (3, 10), 1),
         ('Raid', (9, 10), 2)]
RAIDER_THRUST_G = 1.0

# ── Opportunities (D120) ─────────────────────────────────────────────────────────────────────────────────────────
# A steady stream from the world, from the end of the first session: one every OPPORTUNITY_EVERY_MINUTES, each
# shifted by up to OPPORTUNITY_JITTER_MINUTES either way, with its kind drawn by share. A pinned generator with a
# recorded seed draws both, so a run is the same every time. Each is optional, decided in two taps, and expires.
# Every expiry outlasts the longest gap between a busy player's visits (12 hours), so attendance does not pay (D121).
OPPORTUNITY_EVERY_MINUTES = 6 * MINUTES_PER_HOUR
OPPORTUNITY_JITTER_MINUTES = 90
OPPORTUNITY_SEED = 120

# kind: share of the stream, hours to expiry, cost (materials, propellant), gain (materials, propellant), and the
# hours it takes off the research under way. A claimed body is knowledge kept for stage B, and gives nothing in A.
OPPORTUNITIES = {
  'Survey find': {'share': 3, 'expiryHours': 24, 'cost': (0, 0), 'gain': (0, 0), 'researchHours': 2},
  "Trader's offer, propellant": {'share': 2, 'expiryHours': 14, 'cost': (6, 0), 'gain': (0, 4), 'researchHours': 0},
  "Trader's offer, materials": {'share': 1, 'expiryHours': 14, 'cost': (0, 4), 'gain': (6, 0), 'researchHours': 0},
  'Derelict': {'share': 2, 'expiryHours': 16, 'cost': (0, 1), 'gain': (5, 0), 'researchHours': 0},
  'Body worth claiming': {'share': 2, 'expiryHours': 24, 'cost': (1, 0), 'gain': (0, 0), 'researchHours': 0},
}
