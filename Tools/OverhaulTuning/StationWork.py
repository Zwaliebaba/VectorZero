"""Station work (D374 to D392, the plan's C-56 and C-65): stage B's player, with the home station worked by hand.

`Model.py --station-work` runs it. It plays stage B's greedy player to the end of day 28 and adds what station work
decides for the home station, Cradle, and for no other settlement (D375):

- the ground as fields on the body's disc, each with a richness in ore and in ice (D379), which thins where it is
  worked, recovers where it rests, and drifts of itself (D385);
- several Mines and Ice works, each on a build site and on a field of its own, at the first one's cost (D383, D388);
- power, which Command's level gives and a works draws by its distance from the foot, and the foot moved (D384);
- the run of a Mine or an Ice works, from half a day to a week, and nothing made once it has ended (D378, D386);
- the home's own use of propellant, which stops when no works is on a run (D387);
- the Array's looks, one budget for the ground and the sky (D379);
- fields richer toward the rim, thinned by a quarter at most, and the foot in the middle (D391), with the works made
  to keep what their field held at the build's last ground event (C-65);
- parts, which the Shipyard makes in batches beside its ships and the home holds as a count, and which a module's
  level from the third up, and some ships, need at the home (D389, C-65).

What it prints is what C-56 asks for: the actions of a visit, the founding's day, the share of its plain output a
station makes, and the propellant store over an absence, for the keen, normal and busy patterns and for two visits a
day that are not twelve hours apart. Every figure is `Tables.py`'s, proposed and not decided. Every rule the design
does not settle is a guess, named where it is played.
"""

import math
import random

import Classes as C
import Model as M
import StageB as B
import Tables as T

DAY = M.DAY
HOUR = M.HOUR

# Taps for station work's acts, as M.TAPS guesses the others: a run is the works, the length and Confirm; a look is
# the field or the place in the sky, and Look; a move is the works, the field and Confirm; the foot is the place,
# Move and Confirm.
M.TAPS.update({'run': 3, 'look': 2, 'move': 3, 'foot': 3, 'parts': 3})   # a batch: the Shipyard, Parts, Confirm

GOOD = {'Mine': 'ore', 'Ice works': 'ice'}
NUMERALS = ('', ' II', ' III', ' IV', ' V', ' VI', ' VII', ' VIII')
KEYS = {kind: [kind + numeral for numeral in NUMERALS] for kind in GOOD}
PATTERNS = list(M.PATTERNS) + list(M.OTHER_PATTERNS)

# What a decision is, for the count of a visit's actions.
CHOICES = ('build', 'research', 'ship', 'send', 'standing', 'answer', 'cancel', 'plan', 'request', 'rule', 'foot',
           'parts')
GROUND = ('run', 'move')


def BaseKind(key):
  """'Mine' for 'Mine' and 'Mine II', 'Ice works' for those, and None for every other module."""
  for kind in GOOD:
    if key == kind or key.startswith(kind + ' '):
      return kind
  return None


def WorksModules():
  """Today's modules, and the further Mines and Ice works a home station may hold (D383): each the first one's
  steps, cost and staff, level for level (D388)."""
  modules = dict(T.MODULES)
  for kind, keys in KEYS.items():
    first = T.MODULES[kind]
    for key in keys[1:]:
      modules[key] = T.Module(key, first.steps, first.materialsShare, first.propellantShare, first.staffed,
                              first.commandLevel, homeOnly=True)
  return modules


class Figures:
  """The figures a run plays: `Tables.py`'s, unless a sweep sets one."""

  def __init__(self, **changes):
    self.runs = T.W_RUNS
    self.fields = T.W_FIELDS
    self.seed = T.W_GROUND_SEED
    self.spacing = T.W_FIELD_SPACING
    self.means = T.W_RICHNESS_MEANS
    self.driftReach = T.W_DRIFT_REACH
    self.driftPeriodDays = T.W_DRIFT_PERIOD_DAYS
    self.thinPerDay = T.W_THIN_PER_DAY
    self.recoverPerDay = T.W_RECOVER_PER_DAY
    self.thinMost = T.W_THIN_MOST
    self.moveMinutes = T.W_MOVE_MINUTES
    self.power = T.W_POWER
    self.powerAtTheFoot = T.W_POWER_AT_THE_FOOT
    self.powerPerRadius = T.W_POWER_PER_RADIUS
    self.footCost = T.W_FOOT_COST
    self.footMinutes = T.W_FOOT_MINUTES
    self.sites = T.COMMAND_SITES_CRADLE     # today's: a further works takes one of them (D383)
    self.footAt = T.W_FOOT_AT
    self.looksPerDay = T.W_LOOKS_PER_DAY
    self.looksHeldDays = T.W_LOOKS_HELD_DAYS
    self.looksAtFirstDays = T.W_LOOKS_AT_FIRST_DAYS
    self.rimGain = T.W_RIM_GAIN
    self.groundStep = T.W_GROUND_STEP_MINUTES   # None: the works make what their field holds, minute by minute
    self.parts = True                           # False: no module or ship needs parts, as C-56 played
    self.partsFrom = T.W_PARTS_FROM_LEVEL
    self.partsNotFor = T.W_PARTS_NOT_FOR
    self.partsPerShip = T.W_PARTS_PER_SHIP
    self.partsBatch = T.W_PARTS_BATCH
    self.partsCostPerPart = T.W_PARTS_COST_PER_PART
    self.partsBatchMinutes = T.W_PARTS_BATCH_MINUTES
    for name, value in changes.items():
      if not hasattr(self, name):
        raise KeyError(name)
      setattr(self, name, value)


# ── The player's habits, which are the model's and no figure of the game ───────────────────────────────────────────
MOVE_MARGIN = 0.15                     # a works moves for a field read this much richer than its own is now
RESERVE_YIELDS_AT = 0.2                # a player keeping power for its next works spends it once a field is this thin
FOOT_MARGIN = 0.25                     # and the foot for a ground this much richer
READING_TRUSTED_MINUTES = 3 * DAY      # a reading older than this is not acted on, and is looked at again
READ_AGAIN_MINUTES = 18 * HOUR         # a field is not looked at again sooner than this
SKY_EVERY_MINUTES = 12 * HOUR          # one look at the sky each half day, at the raiders' base
WORTH_BUILDING = 0.85                  # a new works goes on a field read fair or better
MATERIALS_TO_PROPELLANT = 2            # the next works is an Ice works while Mines make more than this to one
PARTS_PRIORITY = 4                     # a batch of parts ranks after research and the settler, before a module
PARTS_LOOK_AHEAD = 2                   # a player makes parts for its next two builds that need them, and its ship


def Triangle(u):
  """A triangle wave of period 1 between -1 and 1: at its mean and rising at u = 0.25."""
  return 4 * abs(u - math.floor(u + 0.5)) - 1


class Field:
  def __init__(self, index, x, y):
    self.index = index
    self.x, self.y = x, y
    self.wave = {}                     # good -> (mean, reach, period in minutes, phase)
    self.thin = {'ore': 0.0, 'ice': 0.0}
    self.reading = None                # what the player last read here: {'t', 'ore', 'ice', 'words'}
    self.stepped = {}                  # good -> its richness at the last ground event (C-65)

  def Unworked(self, good, t):
    mean, reach, period, phase = self.wave[good]
    return mean + reach * Triangle(t / period + phase)

  def Richness(self, good, t):
    return self.Unworked(good, t) * (1 - self.thin[good])


def MakeGround(figures):
  """The fields and the foot, drawn once from a pinned generator: the same ground for every pattern. The foot
  stands at the field nearest the disc's centre, or at the one furthest from it, with the expedition's Mine on that
  field and its Ice works on the nearest other; those two are fair, 1.0, in their good at the start. Every other
  field's mean grows toward the rim (D391); the generator draws the same numbers whatever the gain."""
  generator = random.Random(figures.seed)
  points = []
  while len(points) < figures.fields:
    radius, angle = math.sqrt(generator.random()), 2 * math.pi * generator.random()
    point = (radius * math.cos(angle), radius * math.sin(angle))
    if all(math.hypot(point[0] - x, point[1] - y) >= figures.spacing for x, y in points):
      points.append(point)
  foot = (min if figures.footAt == 'centre' else max)(points, key=lambda point: math.hypot(*point))
  points.sort(key=lambda point: math.hypot(point[0] - foot[0], point[1] - foot[1]))
  fields = []
  for index, (x, y) in enumerate(points):
    field = Field(index, x, y)
    for good in ('ore', 'ice'):
      mean = generator.uniform(*figures.means) * (1 + figures.rimGain * (math.hypot(x, y) - 2 / 3))   # D391
      period = generator.uniform(*figures.driftPeriodDays) * DAY
      phase = generator.random()
      if (index, good) in ((0, 'ore'), (1, 'ice')):
        mean, phase = 1.0, generator.choice((0.25, 0.75))
      field.wave[good] = (mean, figures.driftReach, period, phase)
    fields.append(field)
  return fields, foot


class RunW(B.RunB):
  """Stage B's player with the home station worked by hand."""

  MODULES = WorksModules()

  def __init__(self, pattern, order, figures=None, away=None, foresees=True, prospects=True, stance='more',
               **options):
    super().__init__(pattern, order, **options)
    self.figures = figures or Figures()
    self.away = away                   # (first day, last day) with no visit, or None
    self.foresees = foresees           # whether the player sets a run that covers the time it will be away
    self.prospects = prospects         # whether the player spends looks on the ground
    self.stance = stance               # 'more' works close by, or 'fewer' further away (D384)
    self.fields, self.foot = MakeGround(self.figures)
    halfDay = self.figures.runs[0]
    self.works = {}                    # module -> its field, its run and its move
    for kind, index in (('Mine', 0), ('Ice works', 1)):
      self.works[kind] = {'field': index, 'runEnd': self.t + halfDay[1], 'runRate': halfDay[2],
                          'movingUntil': None}
      self.Read(self.fields[index], exact=True)   # the expedition's own reading
    self.planned = {}                  # a works queued and not yet built -> its field
    self.looks = 0.0
    self.hadArray = False
    self.footUntil = None
    self.lastFootWeighed = None
    self.lastSky = None
    self.tally = {good: {'plain': 0.0, 'made': 0.0, 'ended': 0.0, 'moving': 0.0, 'run': 0.0, 'ground': 0.0}
                  for good in ('ore', 'ice')}
    self.daily = {}                    # day -> [plain ore, made ore, plain ice, made ice]
    self.count = {'moves': 0, 'foot': 0, 'ground looks': 0, 'sky looks': 0, 'looks lost': 0.0, 'runs': {}}
    self.worksBuilt = []               # (time, module, field)
    self.storeLog = []                 # (time, materials, propellant), each hour
    self.parts = 0                     # held at the home (D389)
    self.partsCount = {'made': 0, 'spent': 0, 'batches': 0, 'short': 0}
    self.ignoreParts = False           # while the player weighs what it will need
    self.Step()

  def Step(self):
    """A ground event: every field's richness as the build would rate the works on it until the next one."""
    for field in self.fields:
      for good in ('ore', 'ice'):
        field.stepped[good] = field.Richness(good, self.t)

  def Rich(self, field, good):
    """The richness a works on this field makes by: its last ground event's, or, with no step, this minute's."""
    return field.Richness(good, self.t) if self.figures.groundStep is None else field.stepped[good]

  # ── The ground ──────────────────────────────────────────────────────────────────────────────────────────────────
  def Read(self, field, exact=False):
    """A reading of a field, as the Array's level gives it: a word at Array 1, a figure from Array 2. A works reads
    its own field exactly, by what it makes."""
    figure = exact or self.settlements['Cradle']['modules'].get('Array', 0) >= 2
    reading = {'t': self.t, 'words': {}}
    for good in ('ore', 'ice'):
      richness = field.Richness(good, self.t)
      limit, word, taken = next(row for row in T.W_READING_WORDS if richness < row[0])
      reading[good] = richness if figure else taken
      reading['words'][good] = f'{richness:.2f}' if figure else word
    field.reading = reading
    return reading

  def Estimate(self, field, good):
    """What the player takes a field it does not work to hold: its last reading, while that is fresh."""
    reading = field.reading
    if reading is None or self.t - reading['t'] > READING_TRUSTED_MINUTES:
      return None
    return reading[good]

  def State(self, works):
    if self.footUntil is not None and self.t < self.footUntil:
      return 'moving'
    if works['movingUntil'] is not None and self.t < works['movingUntil']:
      return 'moving'
    return 'run' if self.t < works['runEnd'] else 'ended'

  def Plain(self, key, level):
    """What a works of this level makes a day at the plain rate of today."""
    return self.MineMaterials(level) if BaseKind(key) == 'Mine' else T.ICE_WORKS_PROPELLANT_PER_DAY[level - 1]

  def Draw(self, field, foot=None):
    fx, fy = foot or self.foot
    return self.figures.powerAtTheFoot + self.figures.powerPerRadius * math.hypot(field.x - fx, field.y - fy)

  def PowerCap(self):
    return self.figures.power[self.settlements['Cradle']['modules']['Command'] - 1]

  def PowerUsed(self, without=None):
    used = sum(self.Draw(self.fields[works['field']]) for key, works in self.works.items() if key != without)
    return used + sum(self.Draw(self.fields[index]) for index in self.planned.values())

  def Taken(self):
    return {works['field'] for works in self.works.values()} | set(self.planned.values())

  # ── The pool ────────────────────────────────────────────────────────────────────────────────────────────────────
  def RatesPerDay(self):
    materials = propellant = 0.0
    for name, settlement in self.settlements.items():
      modules = settlement['modules']
      if name == 'Cradle':
        running = False
        for key, works in self.works.items():
          if self.State(works) != 'run':
            continue
          running = True
          good = GOOD[BaseKind(key)]
          made = self.Plain(key, modules[key]) * self.Rich(self.fields[works['field']], good) * works['runRate']
          if good == 'ore':
            materials += made
          else:
            propellant += made
        if running:
          propellant -= T.SETTLEMENT_PROPELLANT_USE_PER_DAY   # D387: the home's own use stops with the works
      else:
        # Veil keeps today's plain rate: station work is the home station's alone (D375), read as Cradle's.
        if modules.get('Mine'):
          materials += self.MineMaterials(modules['Mine'])
        if modules.get('Ice works'):
          propellant += T.ICE_WORKS_PROPELLANT_PER_DAY[modules['Ice works'] - 1]
        propellant -= T.SETTLEMENT_PROPELLANT_USE_PER_DAY
    if self.upkeep:
      propellant -= self.Strength() * T.UPKEEP_PROPELLANT_TENTHS_PER_POINT_PER_DAY / 10
    return materials, propellant

  def HomeKeep(self):
    """The supply rule's keep (D148), in days of the home's plain output, every works counted."""
    (_, mr), (_, pr) = self.Store()
    output = {'ore': 0.0, 'ice': 0.0}
    for name, settlement in self.settlements.items():
      for key, level in settlement['modules'].items():
        if BaseKind(key):
          output[GOOD[BaseKind(key)]] += self.Plain(key, level)
    return max(mr, self.homeRule * output['ore']), max(pr, self.homeRule * output['ice'])

  # ── Time ────────────────────────────────────────────────────────────────────────────────────────────────────────
  def Tick(self):
    if self.yard and self.yard[0]['type'] == 'Parts' and self.yard[0]['end'] <= self.t:
      batch = self.yard.pop(0)
      self.parts += batch['count']
      self.partsCount['made'] += batch['count']
      self.log.append((self.t, f'{batch["count"]} parts made'))
      if self.yard:
        self.yard[0]['end'] = self.t + self.yard[0]['minutes']
    super().Tick()
    t = self.t
    figures = self.figures
    if figures.groundStep is not None and (t - M.START) % figures.groundStep == 0:
      self.Step()
    modules = self.settlements['Cradle']['modules']
    # A works that has just been built stands on the field chosen for it, on a half-day run: a guess, as the first
    # two start "each on a run" (Game/Station-Work.md, section 3).
    for key in [key for key in self.planned if key in modules]:
      halfDay = figures.runs[0]
      self.works[key] = {'field': self.planned.pop(key), 'runEnd': t + halfDay[1], 'runRate': halfDay[2],
                         'movingUntil': None}
      self.worksBuilt.append((t, key, self.works[key]['field']))
    # Looks: earned by the clock, and held up to a day's worth.
    array = modules.get('Array', 0)
    if array:
      perDay = figures.looksPerDay[array - 1]
      if not self.hadArray:
        self.hadArray = True
        self.looks = perDay * figures.looksAtFirstDays
      self.looks += perDay / DAY
      held = perDay * figures.looksHeldDays
      if self.looks > held:
        self.count['looks lost'] += self.looks - held
        self.looks = held
    # What each works makes this minute, against its plain rate, and the ground it thins.
    worked = {}
    day = self.daily.setdefault(M.DayOf(t), [0.0, 0.0, 0.0, 0.0])
    for key, works in self.works.items():
      good = GOOD[BaseKind(key)]
      tally = self.tally[good]
      plain = self.Plain(key, modules[key]) / DAY
      state = self.State(works)
      tally['plain'] += plain
      day[0 if good == 'ore' else 2] += plain
      if state != 'run':
        tally[state] += plain
        continue
      field = self.fields[works['field']]
      richness = self.Rich(field, good)
      made = plain * richness * works['runRate']
      tally['made'] += made
      tally['run'] += plain * (1 - works['runRate'])
      tally['ground'] += plain * works['runRate'] * (1 - richness)
      day[1 if good == 'ore' else 3] += made
      worked[(field.index, good)] = works['runRate']
    for field in self.fields:
      for good in ('ore', 'ice'):
        rate = worked.get((field.index, good))
        if rate is not None:
          field.thin[good] = min(figures.thinMost, field.thin[good] + figures.thinPerDay * rate / DAY)
        elif field.thin[good] > 0:
          field.thin[good] = max(0.0, field.thin[good] - figures.recoverPerDay / DAY)
    if t % HOUR == 0:
      self.storeLog.append((t, self.materials, self.propellant))

  # ── What may be built ───────────────────────────────────────────────────────────────────────────────────────────
  def Sites(self, name):
    if name != 'Cradle':
      return super().Sites(name)
    return self.figures.sites[self.settlements[name]['modules']['Command'] - 1]

  def FieldFor(self, kind):
    """The field a new works of this kind would go on: the richest read fair or better, free, and within the power
    left. None when there is none: a works is not built on ground that has not been read."""
    good = GOOD[kind]
    taken = self.Taken()
    left = self.PowerCap() - self.PowerUsed()
    best = None
    for field in self.fields:
      estimate = self.Estimate(field, good)
      if field.index in taken or estimate is None or estimate < WORTH_BUILDING or self.Draw(field) > left:
        continue
      if best is None or (estimate, -self.Draw(field)) > (best[0], -self.Draw(best[1])):
        best = (estimate, field)
    return best[1] if best else None

  def Allowed(self, name, kind):
    base = BaseKind(kind)
    if base and kind != base:
      before = KEYS[base][KEYS[base].index(kind) - 1]
      if self.Projected('Cradle', before) == 0:
        return None                    # the further works are built in their order
    level = super().Allowed(name, kind)
    if level == 1 and name == 'Cradle' and base and self.FieldFor(base) is None:
      return None
    if level is not None and not self.ignoreParts and self.PartsFor(name, kind, level) > self.parts:
      return None                      # PartsShort: the home does not hold the parts this level needs
    return level

  # ── Parts (D389) ────────────────────────────────────────────────────────────────────────────────────────────────
  def PartsFor(self, name, kind, level):
    """The parts a level of a module needs: at the home only, from the figure's level up, and none for Defences."""
    figures = self.figures
    if not figures.parts or name != 'Cradle' or level < figures.partsFrom or kind in figures.partsNotFor:
      return 0
    return level - figures.partsFrom + 1

  def ShipParts(self, kind):
    return self.figures.partsPerShip.get(kind, 0) if self.figures.parts else 0

  def PartsQueued(self):
    return sum(item['count'] for item in self.yard if item['type'] == 'Parts')

  def PartsWanted(self):
    """What the player makes parts for: the ship it wants next, and its next builds at home that need parts, by its
    own order of them. While it saves for the colony, or holds for a raid, only the ship."""
    wanted = self.WantedShip()
    need = self.ShipParts(wanted) if wanted else 0
    if self.SavingForTheColony() or self.Holding():
      return need
    self.ignoreParts = True
    try:
      candidates = sorted(self.Candidates('Cradle'))
    finally:
      self.ignoreParts = False
    needs = [self.PartsFor('Cradle', kind, level) for _, kind, level in candidates]
    return need + sum([n for n in needs if n][:PARTS_LOOK_AHEAD])

  def Batch(self):
    """A batch at the Shipyard's level: its size, its cost and its hours."""
    figures = self.figures
    size = figures.partsBatch[self.settlements['Cradle']['modules']['Shipyard'] - 1]
    return size, tuple(c * size for c in figures.partsCostPerPart), figures.partsBatchMinutes

  def MakeParts(self):
    size, cost, minutes = self.Batch()
    self.Pay(cost, 'parts')
    end = None if self.yard else self.t + minutes
    self.yard.append({'type': 'Parts', 'minutes': minutes, 'end': end, 'count': size})
    self.partsCount['batches'] += 1

  def Options(self, nextVisit):
    """Stage B's, with a ship that needs parts the home does not hold left out (PartsShort), and a batch of parts
    offered while what the player wants needs more than it holds and has queued."""
    options = super().Options(nextVisit)
    if not self.figures.parts:
      return options
    kept = []
    for option in options:
      if option[1] == 'ship' and self.ShipParts(option[2]) > self.parts:
        self.partsCount['short'] += 1
        continue
      kept.append(option)
    shipyard = self.settlements['Cradle']['modules'].get('Shipyard', 0)
    if shipyard and len(self.yard) < T.SHIPYARD_QUEUE_SLOTS and self.parts + self.PartsQueued() < self.PartsWanted():
      size, cost, _ = self.Batch()
      kept.append((PARTS_PRIORITY, 'parts', f'parts, a batch of {size}', cost, self.MakeParts))
    return sorted(kept, key=lambda option: option[0])

  def WantedWorks(self):
    """Which the next works should be: an Ice works while the Mines' plain rate is more than twice the Ice works'.
    Propellant is what the founding waits on (Game/Outpost-Modules.md 3.1)."""
    modules = self.settlements['Cradle']['modules']
    plain = {'Mine': 0.0, 'Ice works': 0.0}
    for key in list(self.works) + list(self.planned):
      plain[BaseKind(key)] += self.Plain(key, max(1, modules.get(key, 0)))
    return 'Ice works' if plain['Mine'] > MATERIALS_TO_PROPELLANT * plain['Ice works'] else 'Mine'

  def Candidates(self, name):
    out = super().Candidates(name)
    if name != 'Cradle':
      return out
    wanted = self.WantedWorks()
    new = [kind for _, kind, level in out if level == 1 and BaseKind(kind)]
    if new and wanted not in [BaseKind(kind) for kind in new]:
      wanted = BaseKind(new[0])
    fixed = []
    for priority, kind, level in out:
      base = BaseKind(kind)
      if base and kind != base:
        # A new works of the wanted kind ranks as a first Mine or Ice works does; a further level, as theirs.
        priority = 5 if level == 1 and base == wanted else 8
      if kind == 'Command' and self.SitesUsed(name) < self.Sites(name) and self.PowerShort():
        priority = min(priority, 7)    # as when a module is capped by its level: Command is what gives the power
      fixed.append((priority, kind, level))
    return fixed

  def PowerShort(self):
    """Whether the power left would carry no works on any free field."""
    taken = self.Taken()
    left = self.PowerCap() - self.PowerUsed()
    return all(self.Draw(field) > left for field in self.fields if field.index not in taken)

  def StartBuild(self, name, kind, level, urgent=False):
    if name == 'Cradle' and level == 1 and BaseKind(kind):
      self.planned[kind] = self.FieldFor(BaseKind(kind)).index
    parts = self.PartsFor(name, kind, level)
    self.parts -= parts
    self.partsCount['spent'] += parts
    super().StartBuild(name, kind, level, urgent)

  def StartShip(self, wanted):
    parts = self.ShipParts(wanted)
    self.parts -= parts
    self.partsCount['spent'] += parts
    super().StartShip(wanted)

  def Cancel(self, name, item):
    """D126 for the parts too, by the leader's reading of D389: all back while the build waits, half, rounded
    down, once it is under way."""
    if name == 'Cradle' and item['level'] == 1:
      self.planned.pop(item['kind'], None)
    parts = self.PartsFor(name, item['kind'], item['level'])
    back = parts if item['end'] is None else parts // 2
    self.parts += back
    self.partsCount['spent'] -= back
    return super().Cancel(name, item)

  # ── The player (station work's acts at a visit) ─────────────────────────────────────────────────────────────────
  def VisitTimes(self):
    times = super().VisitTimes()
    if self.away is None:
      return times
    first, last = self.away
    return [t for t in times if not first <= M.DayOf(t) <= last]

  def Visit(self, nextVisit):
    before = []
    self.Look(before)
    self.WeighTheFoot(before)
    self.Move(before)
    decisions, blocked = super().Visit(nextVisit)
    after = []
    self.SetRuns(nextVisit, after)
    return before + decisions + after, blocked

  def Look(self, decisions):
    """Spends the looks held: one at the sky each half day, the rest on the ground, first on the fields a works could
    stand on within the power, then on those beyond it, the longest unread first. The model gives a look at the sky
    no effect: the scripted raids are sighted at launch whatever the player does."""
    if not self.hadArray:
      return
    t = self.t
    looks = int(self.looks)
    if looks >= 1 and (self.lastSky is None or t - self.lastSky >= SKY_EVERY_MINUTES):
      self.lastSky = t
      looks -= 1
      self.looks -= 1
      self.count['sky looks'] += 1
      decisions.append(('look', "the sky: the raiders' base"))
    if not self.prospects:
      return
    cap, used = self.PowerCap(), self.PowerUsed()
    taken = self.Taken()
    reach = []
    for field in self.fields:
      if field.index in taken:
        continue
      draw = self.Draw(field)
      swap = any(used - self.Draw(self.fields[works['field']]) + draw <= cap for works in self.works.values())
      beyond = not swap and used + draw > cap   # read last: it tells only where the foot might go
      age = math.inf if field.reading is None else t - field.reading['t']
      if age >= READ_AGAIN_MINUTES:
        reach.append((beyond, -age, field.index))
    for _, _, index in sorted(reach)[:looks]:
      reading = self.Read(self.fields[index])
      self.looks -= 1
      self.count['ground looks'] += 1
      decisions.append(('look', f'field {index}: ore {reading["words"]["ore"]}, ice {reading["words"]["ice"]}'))

  def Reserve(self):
    """The power a player of 'more' keeps free for its next works while a site stands free for one: what the nearest
    free field would draw. A player of 'fewer' keeps none, and spends its power on distance."""
    if self.stance != 'more' or self.SitesUsed('Cradle') >= self.Sites('Cradle'):
      return 0.0
    taken = self.Taken()
    return min((self.Draw(field) for field in self.fields if field.index not in taken), default=0.0)

  def Move(self, decisions):
    """Moves a works to a free field read richer by the margin than its own is now, within the power, and within
    what the player's stance keeps of it; a field no further from the foot is always within it, and so is any field
    once the works' own has thinned by a fifth."""
    if self.footUntil is not None and self.t < self.footUntil:
      return
    t = self.t
    cap = self.PowerCap()
    for key, works in self.works.items():
      if works['movingUntil'] is not None and t < works['movingUntil']:
        continue
      good = GOOD[BaseKind(key)]
      here = self.fields[works['field']]
      now = here.Richness(good, t)
      used = self.PowerUsed(without=key)
      taken = self.Taken()
      best = None
      for field in self.fields:
        estimate = self.Estimate(field, good)
        if field.index in taken or estimate is None or used + self.Draw(field) > cap:
          continue
        keeps = here.thin[good] < RESERVE_YIELDS_AT   # a field thinned this far is left whatever the stance
        if keeps and self.Draw(field) > self.Draw(here) and used + self.Draw(field) + self.Reserve() > cap:
          continue
        if estimate >= now * (1 + MOVE_MARGIN) and (best is None or estimate > best[0]):
          best = (estimate, field)
      if best is None:
        continue
      self.Read(here, exact=True)      # what the works saw of the field it leaves
      works['field'] = best[1].index
      works['movingUntil'] = t + self.figures.moveMinutes
      self.count['moves'] += 1
      decisions.append(('move', f'{key} to field {best[1].index}: read {best[0]:.2f}, against {now:.2f} here'))

  def Ground(self, foot):
    """The best the works could make with the foot at this place, as the player reads the ground: each works in
    turn, the highest rate first, takes the richest field it can power while the rest keep the least they draw.
    (plain output a day, works -> field), or None when some works finds no field."""
    cap = self.figures.power[self.settlements['Cradle']['modules']['Command'] - 1]
    modules = self.settlements['Cradle']['modules']
    order = sorted(self.works, key=lambda key: -self.Plain(key, modules[key]))
    taken = set(self.planned.values())
    left = cap - sum(self.Draw(self.fields[index], foot) for index in self.planned.values())
    value, places = 0.0, {}
    for position, key in enumerate(order):
      good = GOOD[BaseKind(key)]
      keep = self.figures.powerAtTheFoot * (len(order) - position - 1)
      best = None
      for field in self.fields:
        if field.index in taken:
          continue
        own = field.index == self.works[key]['field']
        estimate = field.Richness(good, self.t) if own else self.Estimate(field, good)
        draw = self.Draw(field, foot)
        if estimate is None or draw > left - keep:
          continue
        if best is None or estimate > best[0]:
          best = (estimate, field, draw)
      if best is None:
        return None
      value += best[0] * self.Plain(key, modules[key])
      left -= best[2]
      taken.add(best[1].index)
      places[key] = best[1].index
    return value, places

  def WeighTheFoot(self, decisions):
    """Once a day: moves the foot when the ground read from another field would make a quarter more than this one.
    The foot's move is paid at once and takes its hours outside the build queue (a guess: D384 calls it a build);
    the works that change field are sent with it, and every works makes nothing until it stands."""
    t = self.t
    if self.footUntil is not None and t < self.footUntil:
      return
    if self.lastFootWeighed is not None and t - self.lastFootWeighed < DAY:
      return
    if t < M.START + M.FIRST_SESSION_MINUTES or self.Threat() is not None or self.SavingForTheColony():
      return
    if not self.CanPay(self.figures.footCost):
      return
    self.lastFootWeighed = t
    here = self.Ground(self.foot)
    if here is None:
      return
    best = None
    for field in self.fields:
      there = self.Ground((field.x, field.y))
      if there is not None and (best is None or there[0] > best[0][0]):
        best = (there, field)
    if best is None or best[0][0] < here[0] * (1 + FOOT_MARGIN):
      return
    (value, places), field = best
    self.Pay(self.figures.footCost, 'the foot')
    self.foot = (field.x, field.y)
    self.footUntil = t + self.figures.footMinutes
    self.count['foot'] += 1
    decisions.append(('foot', f'the foot to field {field.index}: {value:.1f} a day read there, against {here[0]:.1f}'))
    for key, index in places.items():
      works = self.works[key]
      if works['field'] != index:
        self.Read(self.fields[works['field']], exact=True)
        works['field'] = index
        self.count['moves'] += 1
        decisions.append(('move', f'{key} to field {index}, with the foot'))

  def SetRuns(self, nextVisit, decisions):
    """Sets a new run on every works whose run would end by the next visit: the shortest that lasts until then. A
    player who does not foresee an absence sets the half-day run it always sets."""
    t = self.t
    for key, works in self.works.items():
      if works['runEnd'] > nextVisit:
        continue
      gap = nextVisit - t if self.foresees else min(nextVisit - t, self.figures.runs[0][1])
      name, minutes, rate = next((run for run in self.figures.runs if run[1] >= gap), self.figures.runs[-1])
      works.update(runEnd=t + minutes, runRate=rate)
      self.count['runs'][name] = self.count['runs'].get(name, 0) + 1
      decisions.append(('run', f'{key}: {name}'))


# ── Reports ──────────────────────────────────────────────────────────────────────────────────────────────────────
def Split(decisions):
  """A visit's actions by what they are: choices, offers, runs and moves, looks."""
  kinds = [kind for kind, _ in decisions]
  return (sum(1 for kind in kinds if kind in CHOICES), sum(1 for kind in kinds if kind == 'opportunity'),
          sum(1 for kind in kinds if kind in GROUND), sum(1 for kind in kinds if kind == 'look'))


def Share(tally):
  return 100 * tally['made'] / tally['plain'] if tally['plain'] else 0.0


def WorksLine(run):
  modules = run.settlements['Cradle']['modules']
  return ', '.join(f'{key} {modules[key]} on field {works["field"]}' for key, works in run.works.items())


def Founding(run):
  charter = run.researched.get("Governor's charter")
  sent = M.Clock(run.settler['sent']) if run.settler else 'not sent'
  founded = M.Clock(run.colony.founded) if run.colony else f'not by day {T.B_LAST_DAY}'
  return f'charter {M.Clock(charter) if charter else "none"}, settler sent {sent}, founded {founded}'


def PlayAll(**options):
  runs = []
  for order in M.ORDERS:
    for pattern in PATTERNS:
      run = RunW(pattern, order, **options)
      run.Play()
      runs.append(run)
  return runs


def PrintGround(figures=None):
  figures = figures or Figures()
  fields, foot = MakeGround(figures)
  print('\nThe ground, as the pinned generator draws it: each field\'s distance from the foot, the power a works on it')
  print('draws, and its mean richness in ore and in ice:')
  for field in fields:
    distance = math.hypot(field.x - foot[0], field.y - foot[1])
    draw = figures.powerAtTheFoot + figures.powerPerRadius * distance
    print(f'  field {field.index:2d}: {distance:.2f} radii, draws {draw:4.1f}; ore {field.wave["ore"][0]:.2f}, '
          f'ice {field.wave["ice"][0]:.2f}')
  print(f'  power by Command\'s level: {figures.power}; sites: {figures.sites}; looks a day by the Array\'s level: '
        f'{figures.looksPerDay}')


def Checks(upkeep=True):
  runs = PlayAll(upkeep=upkeep)
  plain = {}
  for order in M.ORDERS:
    for pattern in PATTERNS:
      run = B.RunB(pattern, order, upkeep=upkeep)
      run.Play()
      plain[(pattern, order)] = run
  print(f'\n== Station work (C-56, C-65), to the end of day {T.B_LAST_DAY}: the checks ==')
  print('(stage B\'s player and settings, with the home station worked by hand; "today" is the same player without it)')
  PrintGround()

  print('\nA visit\'s actions against D376\'s about 20, twice a day, by week, the first sitting apart: the mean of a')
  print('visit, its least and most, and the mean\'s parts: choices + offers + runs and moves + looks; then a day\'s')
  print('actions, and the estimate of a visit\'s minutes, the mean and the longest:')
  for run in runs:
    visits = M.Merge(run.visits)[1:]
    cells = []
    for week, (lo, hi) in B.Weeks():
      these = [v for v in visits if lo <= M.DayOf(v['t']) <= hi]
      counts = [len(v['decisions']) for v in these]
      parts = [sum(Split(v['decisions'])[i] for v in these) / len(these) for i in range(4)]
      minutes = [M.VisitMinutes(v['decisions']) for v in these]
      cells.append(f'w{week} {sum(counts) / len(counts):.1f} ({min(counts)} to {max(counts)}) = '
                   + ' + '.join(f'{part:.1f}' for part in parts)
                   + f'; {sum(counts) / 7:.0f} a day; ~{sum(minutes) / len(minutes):.0f} min, at most '
                     f'~{max(minutes):.0f}')
    print(f'  {run.pattern:6s} {run.orderName:8s}: ' + ' | '.join(cells))

  print('\nThe same visits by the classes of P-01 (Classes.py), measured and no criterion (D264): setting a run,')
  print('moving a works and looking count there as upkeep, and a visit of nothing else is not worth making:')
  for run in runs:
    rows = C.Classify(run)
    print(f'  {run.pattern:6s} {run.orderName:8s}: '
          + '; '.join(f'w{week} {C.WeekLine(rows, lo, hi)}' for week, (lo, hi) in B.Weeks()))

  print('\nThe first sitting (45 minutes from 19:00):')
  for run in runs:
    if run.pattern == 'normal':
      first = M.Merge(run.visits)[0]['decisions']
      parts = Split(first)
      print(f'  {run.orderName:8s}: {len(first)} actions = {parts[0]} choices + {parts[1]} offers + {parts[2]} runs '
            f'and moves + {parts[3]} looks')

  print(f'\nThe founding at Marrow (D141: by day {T.B_LAST_DAY} is G1B\'s pass), with station work and today:')
  for run in runs:
    print(f'  {run.pattern:6s} {run.orderName:8s}: {Founding(run)}')
    print(f'  {"":6s} {"today":8s}: {Founding(plain[(run.pattern, run.orderName)])}')

  print('\nWhat the home\'s works made of their plain rate, days 1 to 28, materials then propellant; and where the')
  print('rest went: runs that had ended, works on the move, the run\'s rate, the ground (less than 0 is a ground')
  print('richer than plain):')
  for run in runs:
    cells = []
    for good, name in (('ore', 'materials'), ('ice', 'propellant')):
      tally = run.tally[good]
      parts = ', '.join(f'{what} {100 * tally[key] / tally["plain"]:.0f}%' for what, key in
                        (('ended', 'ended'), ('moving', 'moving'), ('rate', 'run'), ('ground', 'ground')))
      cells.append(f'{name} {Share(tally):.0f}% ({parts})')
    print(f'  {run.pattern:6s} {run.orderName:8s}: ' + '; '.join(cells))

  print('\nThe home at the end of day 14 and of day 28: what its works made a day over the week before, against')
  print('today\'s home; then the works that stand:')
  for run in runs:
    today = plain[(run.pattern, run.orderName)]
    cells = []
    for last in (14, 28):
      days = [run.daily[day] for day in range(last - 6, last + 1)]
      made = (sum(day[1] for day in days) / 7, sum(day[3] for day in days) / 7)
      cells.append(f'days {last - 6} to {last}: {made[0]:.0f}/{made[1]:.1f} a day')
    m, p = today.RatesPerDay()
    veil = today.settlements.get('Veil', {'modules': {}})['modules']
    cradle = today.settlements['Cradle']['modules']
    print(f'  {run.pattern:6s} {run.orderName:8s}: ' + '; '.join(cells) + f'; today at day 28: Mine '
          f'{cradle.get("Mine", 0)} and Ice works {cradle.get("Ice works", 0)} at Cradle, '
          f'{today.MineMaterials(cradle["Mine"])}/{T.ICE_WORKS_PROPELLANT_PER_DAY[cradle["Ice works"] - 1]} a day')
    print(f'  {"":6s} {"":8s}  {WorksLine(run)}; Command {run.settlements["Cradle"]["modules"]["Command"]}, power '
          f'{run.PowerUsed():.1f} of {run.PowerCap()}, sites {run.SitesUsed("Cradle")} of {run.Sites("Cradle")}, '
          f'staff {run.StaffAfter("Cradle")} of {run.Housing("Cradle")}')

  print('\nThe ground\'s work: further works built, moves, the foot, the runs set by length, the looks, and parts:')
  for run in runs:
    built = ', '.join(f'{key} {M.Clock(t)}' for t, key, _ in run.worksBuilt) or 'none'
    lengths = ', '.join(f'{name} {count}' for name, count in run.count['runs'].items())
    print(f'  {run.pattern:6s} {run.orderName:8s}: built {built}; moves {run.count["moves"]}, the foot '
          f'{run.count["foot"]}; runs {lengths}; looks {run.count["ground looks"]} on the ground, '
          f'{run.count["sky looks"]} at the sky, {run.count["looks lost"]:.0f} earned and not held; parts made '
          f'{run.partsCount["made"]}, spent {run.partsCount["spent"]}, held {run.parts} at the end')

  print('\nThe stores lost above their limit, days 1 to 28 (materials/propellant), with station work and today:')
  for run in runs:
    today = plain[(run.pattern, run.orderName)]
    print(f'  {run.pattern:6s} {run.orderName:8s}: {run.wasted[0]:.0f}/{run.wasted[1]:.0f}; today '
          f'{today.wasted[0]:.0f}/{today.wasted[1]:.0f}')
  return runs


class AwayB(B.RunB):
  """Today's player, away on the same days."""

  def VisitTimes(self):
    return [t for t in super().VisitTimes() if not 15 <= M.DayOf(t) <= 18]


def Absence():
  """An absence of four days, days 15 to 18, by a busy player: with the run it would set if it foresaw it, and with
  the half-day run it always sets."""
  print('\n== An absence: the busy player, balanced, away on days 15 to 18 ==')
  print('(no visit between day 14 at 20:00 and day 19 at 08:00; D387: the home\'s own use stops with the works)')
  for foresees in (True, False):
    run = RunW('busy', 'balanced', away=(15, 18), foresees=foresees)
    run.Play()
    days = [run.daily[day] for day in range(15, 19)]
    ore = 100 * sum(day[1] for day in days) / sum(day[0] for day in days)
    ice = 100 * sum(day[3] for day in days) / sum(day[2] for day in days)
    leave, back = M.At(14, 20), M.At(19, 8)
    store = [(t, m, p) for t, m, p in run.storeLog if leave < t <= back]   # from the hour after the last visit
    lowest = min(store, key=lambda row: row[2])
    left = next(visit for visit in M.Merge(run.visits) if visit['t'] == leave)
    runs = ', '.join(text for kind, text in left['decisions'] if kind == 'run')
    print(f'  {"foreseen" if foresees else "not foreseen"}: runs set on leaving: {runs}')
    print(f'    made of the plain rate on days 15 to 18: materials {ore:.0f}%, propellant {ice:.0f}%')
    print(f'    propellant in store: {store[0][2]:.1f} after the last visit, lowest {lowest[2]:.1f} at '
          f'{M.Clock(lowest[0])}, {store[-1][2]:.1f} on return; materials {store[0][1]:.0f} to {store[-1][1]:.0f}; '
          f'strength {run.Strength()}, which upkeep charges whether or not a run is going')
    print(f'    {Founding(run)}')
  for label, cls in (('with station work and no absence', RunW), ('today, with no absence', B.RunB),
                     ('today, with the same absence', AwayB)):
    run = cls('busy', 'balanced')
    run.Play()
    print(f'  {label}: {Founding(run)}')


def Line(run):
  visits = M.Merge(run.visits)[1:]
  cells = []
  for week, (lo, hi) in B.Weeks():
    these = [v for v in visits if lo <= M.DayOf(v['t']) <= hi]
    cells.append(f'{sum(len(v["decisions"]) for v in these) / len(these):.1f}')
  founded = M.Clock(run.colony.founded) if run.colony else 'not founded'
  made = (sum(day[1] for day in run.daily.values()), sum(day[3] for day in run.daily.values()))
  return (f'actions a visit by week {", ".join(cells)}; made {Share(run.tally["ore"]):.0f}%/'
          f'{Share(run.tally["ice"]):.0f}%, {made[0]:.0f}/{made[1]:.0f} in all; works {len(run.works)}, moves '
          f'{run.count["moves"]}, foot {run.count["foot"]}; founded {founded}')


def Everywhere(label, **options):
  """Every pattern and order: a visit's actions at two a day, the batches of parts a visit, and the founding."""
  acts, batches, days, twice = [], [], [], []
  for order in M.ORDERS:
    for pattern in PATTERNS:
      run = RunW(pattern, order, **options)
      run.Play()
      day = run.colony.founded / DAY + 1 if run.colony else math.inf   # on the clock: d21 12:00 is 21.5
      days.append(day)
      if pattern in ('busy', 'uneven'):
        visits = M.Merge(run.visits)[1:]
        acts.append(sum(len(v['decisions']) for v in visits) / len(visits))
        batches.append(sum(1 for v in visits for kind, _ in v['decisions'] if kind == 'parts') / len(visits))
        twice.append(day)
  late = sum(1 for day in days if day >= 22)   # founded on day 22 or later
  never = sum(1 for day in days if day == math.inf)
  shown = lambda day: f'{day:.1f}' if day != math.inf else 'never'
  print(f'  {label:44s} {min(acts):4.1f} to {max(acts):4.1f} actions, {min(batches):.2f} to {max(batches):.2f} '
        f'batches; founded day {shown(min(days))} to {shown(max(days))}, after day 21 in {late} of {len(days)}'
        + (f', not by day {T.B_LAST_DAY} in {never}' if never else ''))


def PartsSweeps():
  """C-65: parts (D389) and the ground of D391, on the build's step."""
  print('\n== Parts and the ground of D391 (C-65) ==')
  print('\nParts, on every pattern and order: a visit\'s actions at two a day (busy and uneven, the mean of each run),')
  print('the batches of parts a visit, and the founding at Marrow (D141; C-65 asks it by day 21):')
  Everywhere('no parts', figures=Figures(parts=False))
  Everywhere('as tabled: modules from level 4, no ship', figures=Figures())
  Everywhere('and from level 3', figures=Figures(partsFrom=3))
  Everywhere('and batches of 1, 2, 3 by the Shipyard\'s level', figures=Figures(partsBatch=[1, 2, 3]))
  ships = {'Settler': 2, 'Charter settler': 2, 'Freighter': 1}
  Everywhere('and ships, as D389 has them: settlers 2, freighter 1', figures=Figures(partsPerShip=ships))
  Everywhere('D389 as first proposed: from 3, ships, batches of 2', figures=Figures(
    partsFrom=3, partsPerShip=ships, partsBatch=[2, 3, 4], partsCostPerPart=(3, 0), partsBatchMinutes=4 * HOUR))

  print('\nThe build\'s step: the works make what their field held at the last ground event, against minute by minute:')
  Everywhere('every 6 hours, as tabled', figures=Figures(parts=False))
  Everywhere('minute by minute, as C-56 played', figures=Figures(parts=False, groundStep=None))

  print('\nFar ground (D391): the rim\'s gain in richness, with the two stances, more works close by or fewer further')
  print('away, busy and uneven, balanced; parts as tabled:')
  for gain in (0.0, 0.6, T.W_RIM_GAIN, 1.8):
    for stance, label in (('more', 'more close by'), ('fewer', 'fewer further')):
      for pattern in ('busy', 'uneven'):
        run = RunW(pattern, 'balanced', stance=stance, figures=Figures(rimGain=gain))
        run.Play()
        print(f'  gain {gain:.1f}, {label:13s} {pattern:6s}: {Line(run)}')


def Sweeps():
  """The figures C-56 leaves to the owner, each played on the busy and the uneven pattern, balanced: the two that
  visit twice a day."""
  PartsSweeps()
  print('\n== Station work: the figures for the owner, on two visits a day (busy, and uneven: 08:00 and 22:00) ==')

  def Play(label, **options):
    for pattern in ('busy', 'uneven'):
      run = RunW(pattern, 'balanced', **options)
      run.Play()
      print(f'  {label:26s} {pattern:6s}: {Line(run)}')

  print('\nAs tabled, and the player\'s two stances (D384): more works close by, which the checks above play, or fewer')
  print('further away:')
  Play('more, close by')
  Play('fewer, further away', stance='fewer')

  print('\nThe half-day run\'s length (D386 chose 14 hours):')
  for hours in (12, 14, 16):
    runs = ((T.W_RUNS[0][0], hours * HOUR, T.W_RUNS[0][2]),) + T.W_RUNS[1:]
    Play(f'{hours} hours', figures=Figures(runs=runs))

  print('\nHow fast a worked field thins and a rested one recovers (a share of its richness a day), and the most a')
  print('field is thinned by:')
  for thin, recover, most in ((0.02, 0.02, 0.5), (0.04, 0.04, 0.5), (0.04, 0.04, 0.25), (0.08, 0.04, 0.5),
                              (0.08, 0.08, 0.5)):
    Play(f'{thin:.0%}, {recover:.0%}, at most {most:.0%}',
         figures=Figures(thinPerDay=thin, recoverPerDay=recover, thinMost=most))

  print('\nThe drift\'s reach about a field\'s mean:')
  for reach in (0.0, 0.2, 0.35):
    Play(f'reach {reach:.2f}', figures=Figures(driftReach=reach))

  print('\nHow long a move takes:')
  for hours in (2, 6, 12):
    Play(f'{hours} hours', figures=Figures(moveMinutes=hours * HOUR))

  print('\nThe power Command gives, by its level:')
  for power in ([8.5, 12, 16, 20, 24], T.W_POWER, [14, 20, 27, 34, 42]):
    Play(f'{power}', figures=Figures(power=power))

  print('\nWhere the expedition put the foot: at the field nearest the disc\'s centre, or at the one furthest from it:')
  for footAt in ('centre', 'rim'):
    Play(footAt, figures=Figures(footAt=footAt))

  print('\nThe sites of the home station, by Command\'s level (today\'s first):')
  for sites in (T.COMMAND_SITES_CRADLE, [7, 9, 11, 13, 15]):
    Play(f'{sites}', figures=Figures(sites=sites))

  print('\nThe looks the Array earns a day, by its level:')
  for looks in ([4, 5, 6, 7], T.W_LOOKS_PER_DAY, [12, 15, 18, 21]):
    Play(f'{looks}', figures=Figures(looksPerDay=looks))

  print('\nHow many fields the ground has:')
  for fields, spacing in ((8, 0.5), (T.W_FIELDS, T.W_FIELD_SPACING), (18, 0.3)):
    Play(f'{fields} fields', figures=Figures(fields=fields, spacing=spacing))

  print('\nWhat prospecting buys: the same player, who looks at the sky alone:')
  Play('no look at the ground', prospects=False)
  Play('and thinned 50% at most, as C-56', prospects=False, figures=Figures(thinMost=0.5))

  print('\nAnother ground, drawn from another seed:')
  for seed in (382, 383):
    Play(f'seed {seed}', figures=Figures(seed=seed))

  print('\nToward D376\'s about 20 actions a visit: a busier ground, of 18 fields, with more power, sites and looks:')
  Play('busier', figures=Figures(fields=18, spacing=0.3, power=[16, 24, 32, 40, 48], sites=[8, 10, 12, 14, 16],
                                 looksPerDay=[12, 15, 18, 21]))
