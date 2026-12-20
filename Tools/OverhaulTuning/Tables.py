"""The provisional tables of the overhaul's first playable: modules, research, ships, the start and the layout.

Provisional, for the owner's review; tuned on G0. None of these values is decided. `Model.py` plays a greedy player
against them, and `Model.py --tables` prints them as the Markdown that `Design/Game/Outpost-Modules.md` 3.1 carries.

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
# The game's g is 9.81 (CommonLogic/Units.h). The model keeps the standard 9.80665 that its printed figures were
# made with, a minute in a week's flight; CheckTables.py lists the pair as known apart until they are printed again.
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


# ══ Stage B: through the charter (D141 to D162) ══════════════════════════════════════════════════════════════════
# Every figure here is chosen by SB.1 and marked a guess, set by the owner on SB.1's run and named (D212 to D217), or
# copied from the rules and named. `Model.py --stage b` plays them; `Model.py --stage b --tables` prints them.

B_START_DAY = 8                            # B's build takes over a week-1 save on day 8 (D142, D155)
B_LAST_DAY = 28                            # B runs to the end of day 28, week 4 measured and not judged (D212)

# ── The freighter (D21, D45, SB.4), chosen ───────────────────────────────────────────────────────────────────────
# Shipyard 3 builds it once Freighter is researched (3.1, D108). Its cargo and thrust are Arden's convoy's
# (Tuning.h CONVOY_LOAD_UNITS, FREIGHTER_THRUST_MILLI_G); its cost and build time are guesses, cheaper than a guard
# ship, since it fights nothing.
SHIPS['Freighter'] = {'shipyard': 3, 'research': 'Freighter', 'cost': (20, 5), 'minutes': 8 * MINUTES_PER_HOUR,
                      'strength': 0, 'thrustG': 0.3}
FREIGHTER_CARGO_UNITS = 30                 # materials and propellant together

# The charter's settler is the settler of stage A, built again: same cost, time and thrust (D146: a new colony
# starts as a founding in A does).
SHIPS['Charter settler'] = dict(SHIPS['Settler'])

# ── A flight between groups pays propellant (MvpPlan 3.3, Flight.cpp PropellantChargeTenths) ──────────────────────
# Strength times delta-v over 910,000 m/s. The game charges a ship of strength 0 nothing; D45 says no journey is free,
# so a freighter and a settler are charged as one point (D215, which SB.4 builds).
PROPELLANT_UNIT_DELTA_V_METERS_PER_SECOND = 910_000.0   # Tuning.h
CHARGED_POINTS_FOR_A_HULL_OF_NO_STRENGTH = 1


def FlightPropellant(meters, thrustG, strength):
  """Propellant a flight between groups costs: strength times delta-v (2 * sqrt(d * a)) over 910,000 m/s."""
  points = max(strength, CHARGED_POINTS_FOR_A_HULL_OF_NO_STRENGTH)
  deltaV = 2 * math.sqrt(meters * thrustG * G_METERS_PER_SECOND_SQUARED)
  return points * deltaV / PROPELLANT_UNIT_DELTA_V_METERS_PER_SECOND


# ── Where the colony is founded (D144) ───────────────────────────────────────────────────────────────────────────
# Straight-line distances from the home group, as 3.1's flights are worked; D193's measured flights move by minutes.
COLONY_TARGETS = {'Marrow': MARROW_FROM_HOLLIN_AU * AU_METERS, 'Tessaly': TESSALY_FROM_HOLLIN_AU * AU_METERS}
RAIDER_BASE_TO_MARROW_AU = 0.781           # D193, measured at the start; 0.773 by day 21

# ── The colony's start (D146), chosen ────────────────────────────────────────────────────────────────────────────
# Command 1 and nothing else, sized as Veil is (two sites fewer, Command 4 at most), in its own region with
# Command's own store. The settler carries a cargo from home, paid when it is sent. It has to clear the colony's
# reserve of 30 and 15, or the governor can build nothing at all: a guess that gives it ten materials and five
# propellant to start from.
COLONY_START_MODULES = {'Command': 1}
COLONY_CARGO = (40, 16)

# ── The governor's plan (D110, D112, D147, D148), chosen ─────────────────────────────────────────────────────────
GOVERNOR_LOOKS_EVERY_MINUTES = 60          # a guess: Governor::Assess runs on events in the game
SUPPLY_KEEP_DAYS_CHOICES = (2, 4, 7)       # D148's short list; a guess
COLONY_PLAN = {'dial': 'grow', 'project': ('Mine', 3), 'keepDays': 2, 'sendTo': 'home'}
# The keep is days of the region's own output of each good, and never less than its store's reserve (D216).

# The home's rule (D148): none until the player sets one, and what lies above the limit is lost as in A (D127).
HOME_RULE_KEEP_DAYS = 4

# ── Temperaments (D111, D114), chosen ────────────────────────────────────────────────────────────────────────────
# How readily a governor asks for reinforcements against a threat it has sighted, by the fight it foresees:
#   cautious: whenever the colony would lose anything, a Defences level or more;
#   steady:   whenever it would not hold;
#   bold:     only when nothing stands to meet the raid.
TEMPERAMENTS = ('cautious', 'steady', 'bold')

# ── The colony's siege and sack (section 13, Tuning.h), copied ───────────────────────────────────────────────────
OUTPOST_SIEGE_CLOCK_HOURS = 24             # a colony of Command 1 is an outpost, not developed
SACK_SHARE_ABOVE_RESERVE = 0.5             # a sack takes half of each store above its reserve (Arden's)
SACK_OUTPUT_STOP_DAYS = 7                  # and the colony makes nothing for a week; what it uses goes on
# After a sack the raiders leave with their plunder, as D167 has it for a home: the rules are silent for a colony.

# ── B's scripted raid on the colony (D150, D213), set ────────────────────────────────────────────────────────────
# Launched from the raiders' base at 1 g, sighted by the colony's Command at launch. A colony with neither Defences
# nor reinforcements must be besieged and sacked, and one that digs in or is reinforced must hold.
COLONY_RAID_STRENGTH = 1
COLONY_RAID_LAUNCH = (24, 10)              # day 24 at 10:00; it lands at 22:38 on day 26, on every colony (D213)

# ── The retune of scale (D123, D153): the Mine curve's upper levels, from B's start ───────────────────────────────
# Options for the owner to set on this run. A point of strength stays 20 materials, and 3.1's units stay Arden's.
MINE_CURVES = {
  'A': MINE_MATERIALS_PER_DAY,             # stage A's, unchanged
  'flatter': [6, 8, 9, 10, 11, 12, 13, 14],
  'flat': [6, 7, 8, 8, 9, 9, 10, 10],
}
B_MINE_CURVE = 'flatter'                   # the owner's choice on SB.1's run (D214)


# ══ Station work (D374 to D388): the plan's C-56 ═════════════════════════════════════════════════════════════════
# The rules are the owner's of 20 December 2026. Every figure below is proposed on C-56's run for the owner to set,
# and none is decided; the runs' rates alone are the owner's, as where the model starts. `Model.py --station-work`
# plays them (StationWork.py), on stage B's player, to the end of day 28.

# ── The runs (D378, D386): name, length, and the share of its level's rate a works makes on it ───────────────────
W_RUNS = (('half a day', 14 * MINUTES_PER_HOUR, 1.00),
          ('a day', 1 * MINUTES_PER_DAY, 0.90),
          ('two days', 2 * MINUTES_PER_DAY, 0.80),
          ('four days', 4 * MINUTES_PER_DAY, 0.65),
          ('a week', 7 * MINUTES_PER_DAY, 0.50))

# ── The ground (D379): fields on the body's disc, drawn once by a pinned generator ───────────────────────────────
# Distances are in radii of the disc. Each field has a richness in ore and one in ice, as a share of a level's rate:
# 1.0 is the plain rate of today. The first expedition's two fields are fair, 1.0, in the good they are worked for.
W_FIELDS = 12
W_GROUND_SEED = 377
W_FIELD_SPACING = 0.40                     # no two fields nearer than this
W_RICHNESS_MEANS = (0.7, 1.3)              # a field's mean richness in each good, drawn evenly between these

# ── The ground moves (D385) ──────────────────────────────────────────────────────────────────────────────────────
# Drift: each richness swings about its mean, a triangle wave of this reach and a period drawn between these.
W_DRIFT_REACH = 0.2
W_DRIFT_PERIOD_DAYS = (14, 28)
# Working: a works on a run at 100% thins its field's good by this share of its richness a day, and less on a longer
# run in proportion to the run's rate; a field that is not worked wins it back at its own rate.
W_THIN_PER_DAY = 0.04
W_RECOVER_PER_DAY = 0.04
W_THIN_MOST = 0.25                         # a field is never thinned by more than this share (D391; C-56 played 0.5)
W_MOVE_MINUTES = 6 * MINUTES_PER_HOUR      # a Mine or an Ice works moved to another field makes nothing this long

# ── Power and the foot (D384) ────────────────────────────────────────────────────────────────────────────────────
# Command's level gives the power; a works draws a fixed part and a part by its distance from the foot.
W_POWER = [10, 15, 21, 27, 34]
W_POWER_AT_THE_FOOT = 3.0
W_POWER_PER_RADIUS = 6.0
W_FOOT_AT = 'centre'                       # where the expedition put the foot: the field nearest the disc's centre
W_FOOT_COST = (20, 0)                      # moving the foot, a build: materials and propellant
W_FOOT_MINUTES = 12 * MINUTES_PER_HOUR     # and every works makes nothing meanwhile

# ── Looks (D379) ─────────────────────────────────────────────────────────────────────────────────────────────────
W_LOOKS_PER_DAY = [8, 10, 12, 14]          # by the Array's level
W_LOOKS_HELD_DAYS = 1.0                    # the Array holds a day of looks; more are not earned
W_LOOKS_AT_FIRST_DAYS = 0.5                # a new Array starts with half a day of them, for the first sitting
# A reading at Array 1 is one of three words, and a figure from Array 2 (Game/Station-Work.md, section 3):
# (richness below which the word applies, the word, the richness a player takes it for).
W_READING_WORDS = ((0.85, 'poor', 0.7), (1.15, 'fair', 1.0), (math.inf, 'rich', 1.3))

# ── The ground's figures of D391, and the build's step (the plan's C-65) ───────────────────────────────────────────
# A field's mean richness grows toward the rim: it is drawn as above and then scaled by 1 + this times (the field's
# distance from the disc's centre less 2/3), so a field at the rim is this much richer, on the mean, than one at the
# middle. 2/3 of the radius is a point's mean distance from the centre of an even disc, so the ground as a whole is
# no richer than plain; the expedition's two fields stay fair.
W_RIM_GAIN = 1.2
# The build holds the pools' rates constant between events, and rates the home's works again at a ground event this
# often (Game/Station-Work.md 7.3): the model's works make what their field held at the last one.
W_GROUND_STEP_MINUTES = 6 * MINUTES_PER_HOUR

# ── Parts (D389): the plan's C-65 ──────────────────────────────────────────────────────────────────────────────────
# At the home, a module's level from this one up needs parts, one at the first such level and one more at each level
# after it. Defences need none, nor does any ship, so that the answer in person never waits on parts and the station
# is never easier to sack (D375's first bound). A colony needs none (D389). Every figure is proposed on C-65's run.
# D389 has a ship need parts too: the model's settler then waits on them, and the founding is later than day 21 in
# three to six of the eight runs, and in one not by day 28 (Game/Station-Work.md, section 4). That is the owner's.
W_PARTS_FROM_LEVEL = 4
W_PARTS_NOT_FOR = ('Defences',)
W_PARTS_PER_SHIP = {}
# The Shipyard makes them in batches, one entry of its queue each, beside the ships: a batch's size by the
# Shipyard's level, what each part costs (materials, propellant), and a batch's hours.
W_PARTS_BATCH = [1, 1, 1]
W_PARTS_COST_PER_PART = (2, 0)
W_PARTS_BATCH_MINUTES = 3 * MINUTES_PER_HOUR
