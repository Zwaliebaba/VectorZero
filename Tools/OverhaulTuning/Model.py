"""Plays the overhaul's first 14 days greedily against the provisional tables, and checks them. See README.md.

usage: python3 Model.py [--pattern keen|normal|busy|uneven] [--order rushed|balanced] [--visits] [--tables]
                        [--no-upkeep] [--stage a|b] [--station-work]

--stage b plays on to the end of day 28 with stage B's rules (StageB.py, SB.1).
--station-work plays stage B's player with the home station worked by hand (StationWork.py, C-56).

Deterministic: there is no randomness anywhere, so a run prints the same thing every time.
"""

import argparse
import math
import random
import sys
from pathlib import Path

sys.path.insert(0, str(Path(__file__).resolve().parent))
import Tables as T  # noqa: E402

DAY = T.MINUTES_PER_DAY
HOUR = T.MINUTES_PER_HOUR
START = 19 * HOUR                     # day 1, 19:00 (D50's first session)
END = START + 14 * DAY                # the first 14 days
FIRST_SESSION_MINUTES = 45            # the first session: the player stays, and acts as things finish
NIGHT_MINUTES = 8 * HOUR


def At(day, hour, minute=0):
  return (day - 1) * DAY + hour * HOUR + minute


def Clock(t):
  day, rest = divmod(int(t), DAY)
  return f'd{day + 1} {rest // HOUR:02d}:{rest % HOUR:02d}'


def Span(minutes):
  minutes = int(round(minutes))
  if minutes < HOUR:
    return f'{minutes} min'
  if minutes < DAY:
    return f'{minutes // HOUR} h {minutes % HOUR:02d}' if minutes % HOUR else f'{minutes // HOUR} h'
  return f'{minutes // DAY} d {minutes % DAY // HOUR} h'


# ── Visit patterns ───────────────────────────────────────────────────────────────────────────────────────────────
PATTERNS = {
  'keen': [(7, 0), (9, 30), (12, 0), (14, 30), (17, 0), (19, 30), (22, 0)],   # every 2.5 h while awake
  'normal': [(8, 0), (12, 30), (18, 0), (22, 30)],
  'busy': [(8, 0), (20, 0)],
}
# Played by station work alone (StationWork.py): two visits a day that are not twelve hours apart (D384).
OTHER_PATTERNS = {'uneven': [(8, 0), (22, 0)]}


def Visits(pattern, end=END):
  times = [START + minute for minute in range(FIRST_SESSION_MINUTES + 1)]
  for day in range(1, DayOf(end) + 1):
    for hour, minute in {**PATTERNS, **OTHER_PATTERNS}[pattern]:
      t = At(day, hour, minute)
      if START + FIRST_SESSION_MINUTES + HOUR <= t < end:
        times.append(t)
  return times


# ── Research orders ──────────────────────────────────────────────────────────────────────────────────────────────
ORDERS = {
  'rushed': ['Settler ship', 'Freighter', "Governor's charter", 'Guard ship', 'Deep array', 'Low-thrust drive',
             'Dug-in defences', 'Picket buoy', 'Hard-burn drive', 'Survey drone', 'Running dark', 'Convoy escort',
             'Relief standing order'],
  'balanced': ['Settler ship', 'Guard ship', 'Deep array', 'Low-thrust drive', 'Dug-in defences', 'Freighter',
               'Picket buoy', 'Hard-burn drive', "Governor's charter", 'Convoy escort', 'Survey drone', 'Running dark',
               'Relief standing order'],
}

# Taps per decision: a build is the site, the module or Upgrade, and Confirm; research is the Lab, the item and
# Confirm; a ship is the Shipyard, the type and Confirm; sending one is its card on the rail and Send; a standing
# answer is the card, the answer and Confirm; answering a threat is its card and an answer; an opportunity is its
# card and Take or Decline; canceling a build (D126) is the build in the queue and Cancel. A decision on Veil
# adds one tap to zoom to it (D100), once a visit.
TAPS = {'build': 3, 'research': 3, 'ship': 3, 'send': 2, 'standing': 3, 'answer': 2, 'opportunity': 2, 'cancel': 2}
READ_SECONDS = 60                     # reading the rail at the start of a visit
SECONDS_PER_DECISION = 30             # choosing, besides the taps


def Accepts(own, enemy):
  """Whether a side that counts own fights an enemy that counts enemy, at the accepted odds (Fight.h Accepts)."""
  most, least = T.ACCEPTED_ODDS
  return least * enemy <= most * own


class Run:
  MODULES = T.MODULES                 # the modules a run may build; station work adds further Mines and Ice works

  def __init__(self, pattern, order, upkeep=True, end=END):
    self.pattern = pattern
    self.order = ORDERS[order]
    self.upkeep = upkeep
    self.end = end
    self.t = START
    self.materials, self.propellant = T.START_STORES
    self.settlements = {'Cradle': {'modules': dict(T.START_MODULES), 'queue': [], 'idle': 0}}
    self.lab = []
    self.yard = []
    self.researched = {}              # item -> time done
    self.ships = []                   # dicts: type, state, arrive
    self.surveyed = {}                # place -> time the report reached Cradle
    self.veilFoundedAt = None
    self.standing = None
    self.raids = [{'name': name, 'strength': strength, 'launchAt': At(*launch), 'launch': None, 'seen': None,
                   'arrive': None, 'fight': None, 'answered': None, 'wallsBefore': 0, 'wallsAfter': 0, 'guardsLost': 0,
                   'rebuilt': None, 'stores': None, 'defencesSpent': 0} for name, launch, strength in T.RAIDS]
    self.opportunities = Opportunities(end)
    self.claims = 0
    self.log = []
    self.visits = []
    self.bought = {}                  # kind -> spend, for the report
    self.wasted = [0.0, 0.0]          # output lost to a full store
    self.built = 0                    # minutes of building finished, on every queue
    self.snapshots = {}               # day -> (module levels, minutes of building finished, items researched)

  # ── The pool (D21, D45) ──────────────────────────────────────────────────────────────────────────────────────
  def Store(self):
    (ml, mr), (pl, pr) = T.COMMAND_STORE
    for settlement in self.settlements.values():
      level = settlement['modules'].get('Depot', 0)
      if level:
        (dml, dmr), (dpl, dpr) = T.DEPOT_STORE[level - 1]
        ml, mr, pl, pr = ml + dml, mr + dmr, pl + dpl, pr + dpr
    return (ml, mr), (pl, pr)

  def RatesPerDay(self):
    materials = propellant = 0.0
    for settlement in self.settlements.values():
      modules = settlement['modules']
      if modules.get('Mine'):
        materials += self.MineMaterials(modules['Mine'])
      if modules.get('Ice works'):
        propellant += T.ICE_WORKS_PROPELLANT_PER_DAY[modules['Ice works'] - 1]
      propellant -= T.SETTLEMENT_PROPELLANT_USE_PER_DAY
    if self.upkeep:
      propellant -= self.Strength() * T.UPKEEP_PROPELLANT_TENTHS_PER_POINT_PER_DAY / 10
    return materials, propellant

  def MineMaterials(self, level):
    """What a Mine at this level makes a day."""
    return T.MINE_MATERIALS_PER_DAY[level - 1]

  def Spendable(self):
    (_, mr), (_, pr) = self.Store()
    return self.materials - mr, self.propellant - pr

  def CanPay(self, cost):
    m, p = self.Spendable()
    return m >= cost[0] and p >= cost[1]

  def Pay(self, cost, what):
    self.materials -= cost[0]
    self.propellant -= cost[1]
    spent = self.bought.setdefault(what, [0, 0])
    spent[0] += cost[0]
    spent[1] += cost[1]

  def Strength(self):
    return sum(T.SHIPS[ship['type']]['strength'] for ship in self.ships if ship['state'] != 'lost')

  # ── Time ─────────────────────────────────────────────────────────────────────────────────────────────────────
  def AdvanceTo(self, until):
    while self.t < until:
      self.t += 1
      materials, propellant = self.RatesPerDay()
      (ml, _), (pl, _) = self.Store()
      self.materials += materials / DAY
      self.propellant += propellant / DAY
      if self.materials > ml:
        self.wasted[0] += self.materials - ml
        self.materials = ml
      if self.propellant > pl:
        self.wasted[1] += self.propellant - pl
        self.propellant = pl
      self.propellant = max(self.propellant, 0.0)
      self.Tick()

  def Tick(self):
    t = self.t
    if (t - START) % DAY == 0:
      self.snapshots[(t - START) // DAY] = (self.Levels(), self.built, len(self.researched))
    for name, settlement in self.settlements.items():
      queue = settlement['queue']
      for item in [item for item in queue if item['end'] is not None and item['end'] <= t]:
        queue.remove(item)
        settlement['modules'][item['kind']] = item['level']
        self.built += item['minutes']
        self.log.append((t, f'{name}: {item["kind"]} {item["level"]} finished'))
        if name == 'Cradle' and item['kind'] == 'Defences':
          for raid in self.raids:
            if raid['fight'] and raid['rebuilt'] is None and item['level'] >= raid['wallsBefore'] > raid['wallsAfter']:
              raid['rebuilt'] = t
      self.StartWaiting(name)
      settlement['idle'] += self.Crews(name) - sum(1 for item in queue if item['end'] is not None)
    if self.lab and self.lab[0]['end'] <= t:
      item = self.lab.pop(0)
      self.researched[item['name']] = t
      self.log.append((t, f'Researched {item["name"]}'))
      if self.lab:
        self.lab[0]['end'] = t + self.lab[0]['minutes']
    if self.yard and self.yard[0]['end'] <= t:
      item = self.yard.pop(0)
      self.ships.append({'type': item['type'], 'state': 'docked', 'arrive': None, 'built': t})
      self.log.append((t, f'{item["type"]} built'))
      if self.yard:
        self.yard[0]['end'] = t + self.yard[0]['minutes']
    for ship in self.ships:
      if ship['state'] == 'to Veil' and ship['arrive'] <= t:
        if ship['type'] == 'Survey ship':
          light = T.LightMinutes(T.CradleVeilMeters(t - START))
          self.surveyed['Veil'] = t + math.ceil(light)
          self.log.append((t, 'Survey ship at Veil: reports ice and rock'))
          ship['state'] = 'to Marrow'
          ship['arrive'] = t + T.FlightMinutes(T.MARROW_FROM_HOLLIN_AU * T.AU_METERS, 0.1)
        else:
          ship['state'] = 'founding'
          ship['arrive'] = t + T.FOUNDING_MINUTES
          self.log.append((t, 'Settler at Veil: founding begins'))
      elif ship['state'] == 'to Marrow' and ship['arrive'] <= t:
        ship['state'] = 'at Marrow'
        self.surveyed['Marrow'] = t + T.LightMinutes(T.MARROW_FROM_HOLLIN_AU * T.AU_METERS)
        self.log.append((t, 'Survey ship at Marrow'))
      elif ship['state'] == 'founding' and ship['arrive'] <= t:
        ship['state'] = 'lost'   # the settler becomes the settlement
        self.veilFoundedAt = t
        self.settlements['Veil'] = {'modules': {'Command': 1}, 'queue': [], 'idle': 0}
        self.log.append((t, 'Veil founded'))
    for raid in self.raids:
      if raid['launch'] is None and t >= raid['launchAt']:
        distance = T.RAIDER_BASE_FROM_HOLLIN_AU * T.AU_METERS
        raid.update(launch=t, seen=t + T.LightMinutes(distance),
                    arrive=t + T.FlightMinutes(distance, T.RAIDER_THRUST_G))
      if raid['launch'] is not None and raid['fight'] is None and t >= raid['arrive']:
        raid['stores'] = (self.materials, self.propellant)
        raid['defencesSpent'] = self.bought.get('Defences', [0, 0])[0]
        raid['fight'] = self.Fight(raid)

  def Guards(self):
    return sum(1 for ship in self.ships if ship['type'] == 'Guard ship' and ship['state'] == 'docked')

  def DugIn(self, projected=False):
    modules = self.settlements['Cradle']['modules']
    level = self.Projected('Cradle', 'Defences') if projected else modules.get('Defences', 0)
    return T.DEFENCES_DUG_IN_POINTS[level - 1] if level else 0

  def Threat(self):
    """The first raid seen at Cradle that has not yet arrived, if any."""
    for raid in self.raids:
      if raid['seen'] is not None and raid['seen'] <= self.t and raid['fight'] is None:
        return raid
    return None

  def Fight(self, raid):
    """Section 13's fight as GameLogic plays it (World::Arrive, CommonLogic::Fight), at Cradle against one raid.
    Dug-in points come from Defences' levels (DefensesDugInPoints) and add to a guard at its own settlement; with no
    guard, the walls defend alone (D135), and with neither there is no defender and the home is besieged. The raider,
    arriving, decides first whether to fight at its odds, then the guard at its own; a guard that will not fight goes
    inside the walls, and the walls cannot refuse. At double strength the stronger side wins outright and loses half
    the loser's points; otherwise each loses half the other's, at least one. The die is not thrown. What the defence
    loses falls on the guard ships first, then on the walls, and each dug-in point the walls lose takes Defences down
    a level, to the level whose dug-in points are what is left (D136)."""
    guard, raider = self.Guards(), raid['strength']
    dugIn = self.DugIn()
    counted = guard + dugIn
    level = self.settlements['Cradle']['modules'].get('Defences', 0)
    raid.update(wallsBefore=level, wallsAfter=level, guardsLost=0)
    against = f'guard {guard} + dug in {dugIn} against {raider:g}'
    siege = 'a siege of the home; plundered after 7 days unless bought off (20 materials) or relieved'
    if counted == 0:
      return f'{against}: no defender, {siege}'
    if not Accepts(raider, counted):
      return f'{against}: the raider refuses battle and goes home, nothing lost'
    if guard and not Accepts(counted, raider):
      return f'{against}: the guard refuses battle and is taken inside the walls; {siege}'
    if counted >= 2 * raider:
      lost, raiderLeft, holds, how = raider // 2, 0, True, 'the raider is destroyed'
    elif raider >= 2 * counted:
      lost, raiderLeft, holds, how = counted, max(0, raider - counted // 2), False, 'the defence is destroyed'
    else:
      lost = max(1, raider // 2)
      raiderLeft = max(0, raider - max(1, counted // 2))
      holds = counted - lost >= raiderLeft   # a tie goes to the walls, there first
      how = 'the raider is destroyed' if raiderLeft == 0 else \
        f'the raider loses {raider - raiderLeft} and {"falls back" if holds else "holds the field"}'
    lost = min(lost, counted)
    guardsLost = min(lost, guard)
    wallsLeft = dugIn - (lost - guardsLost)
    self.LoseGuards(guardsLost)
    after = self.Breach(wallsLeft)
    raid.update(wallsAfter=after, guardsLost=guardsLost)
    loss = f'the defence loses {lost} ({guardsLost} guard, {lost - guardsLost} dug in): Defences {level} to {after}'
    return f'{against}: {how}, {loss}' + ('' if holds else f'; {siege}')

  def LoseGuards(self, count):
    for ship in self.ships:
      if count and ship['type'] == 'Guard ship' and ship['state'] == 'docked':
        ship['state'] = 'lost'
        count -= 1

  def Breach(self, pointsLeft):
    """Takes Cradle's Defences down to the highest level whose dug-in points the walls still have (D136). A level
    under construction carries on, and raises the walls one level from where they now stand."""
    settlement = self.settlements['Cradle']
    level = sum(1 for points in T.DEFENCES_DUG_IN_POINTS if points <= pointsLeft)
    level = min(level, settlement['modules'].get('Defences', 0))
    if level:
      settlement['modules']['Defences'] = level
    else:
      settlement['modules'].pop('Defences', None)
    for item in settlement['queue']:
      if item['kind'] == 'Defences':
        item['level'] = level + 1
        self.log.append((self.t, f'Cradle: the Defences build under way now raises them to {level + 1}'))
    return level

  # ── What may be built (D85, D97, D98) ────────────────────────────────────────────────────────────────────────
  def Projected(self, name, kind):
    settlement = self.settlements[name]
    level = settlement['modules'].get(kind, 0)
    return level + sum(1 for item in settlement['queue'] if item['kind'] == kind)

  def Housing(self, name):
    modules = self.settlements[name]['modules']
    housing = T.COMMAND_STAFF[modules['Command'] - 1]
    if modules.get('Habitat'):
      housing += T.HABITAT_STAFF[modules['Habitat'] - 1]
    return housing

  def StaffAfter(self, name, kind=None):
    settlement = self.settlements[name]
    kinds = set(settlement['modules']) | {item['kind'] for item in settlement['queue']}
    if kind:
      kinds.add(kind)
    staff = 0
    for each in kinds:
      if self.MODULES[each].staffed:
        level = self.Projected(name, each) + (1 if each == kind else 0)
        staff += T.StaffFor(level)
    return staff

  def Sites(self, name):
    command = self.settlements[name]['modules']['Command']
    sites = T.COMMAND_SITES_CRADLE[command - 1]
    return sites - T.VEIL_FEWER_SITES if name == 'Veil' else sites

  def SitesUsed(self, name):
    """The sites built on or queued for. Defences are the base's walls and take none (D131)."""
    settlement = self.settlements[name]
    kinds = set(settlement['modules']) | {item['kind'] for item in settlement['queue']}
    return len(kinds - {'Defences'})

  def MaxCommand(self, name):
    return T.VEIL_COMMAND_MAX_LEVEL if name == 'Veil' else self.MODULES['Command'].maxLevel

  def Allowed(self, name, kind):
    """The next level of this kind at this settlement, if it may be queued now, else None."""
    module = self.MODULES[kind]
    settlement = self.settlements[name]
    command = settlement['modules']['Command']
    level = self.Projected(name, kind) + 1
    if level > (self.MaxCommand(name) if kind == 'Command' else module.maxLevel):
      return None
    if kind != 'Command' and level > command + T.MODULE_LEVELS_ABOVE_COMMAND:
      return None
    if module.homeOnly and name != 'Cradle':
      return None
    if any(item['kind'] == kind for item in settlement['queue']):
      return None  # one level of a module is under construction at a time: its site is busy
    if module.research and level >= module.researchFrom and module.research not in self.researched:
      return None
    if level == 1:
      if command < module.commandLevel:
        return None
      if kind != 'Defences' and self.SitesUsed(name) >= self.Sites(name):
        return None
    if kind == 'Array' and level >= T.ARRAY_LEVEL_NEEDING_DEEP_ARRAY and 'Deep array' not in self.researched:
      return None
    if kind == 'Shipyard' and level == 3 and 'Freighter' not in self.researched:
      return None
    if module.staffed and self.StaffAfter(name, kind) > self.Housing(name):
      return None
    return level

  def Slots(self, name):
    return T.COMMAND_QUEUE_SLOTS[self.settlements[name]['modules']['Command'] - 1]

  def Crews(self, name):
    return T.COMMAND_CREWS[self.settlements[name]['modules']['Command'] - 1]

  def StartWaiting(self, name):
    queue = self.settlements[name]['queue']
    for item in queue:
      if sum(1 for each in queue if each['end'] is not None) >= self.Crews(name):
        break
      if item['end'] is None:
        item['end'] = self.t + item['minutes']

  def Schedule(self, name):
    """When each item of the queue will finish, if nothing more is added: (end, item)."""
    queue = self.settlements[name]['queue']
    crews = sorted(item['end'] for item in queue if item['end'] is not None)
    crews += [self.t] * max(0, self.Crews(name) - len(crews))
    out = [(item['end'], item) for item in queue if item['end'] is not None]
    for item in queue:
      if item['end'] is None:
        crews.sort()
        start = crews.pop(0)
        crews.append(start + item['minutes'])
        out.append((start + item['minutes'], item))
    return out

  def QueueEnds(self, name):
    """When the first crew of the settlement falls idle."""
    schedule = self.Schedule(name)
    if len(schedule) < self.Crews(name):
      return self.t
    ends = sorted(end for end, _ in schedule)
    crews = self.Crews(name)
    # Every crew is busy until its last item ends; the first to finish its last item is the first idle.
    queue = self.settlements[name]['queue']
    lanes = sorted(item['end'] for item in queue if item['end'] is not None)
    lanes += [self.t] * max(0, crews - len(lanes))
    for item in queue:
      if item['end'] is None:
        lanes.sort()
        lanes[0] += item['minutes']
    return min(lanes)

  def Order(self):
    """The player's order of research. While a raid is inbound, every player moves the guard ship to the front, as
    the answer in person (D122); a balanced player moves Dug-in defences there too, and one rushing the charter does
    not."""
    if self.Threat() is not None:
      first = ['Guard ship'] + (['Dug-in defences'] if self.order is ORDERS['balanced'] else [])
      return first + [name for name in self.order if name not in first]
    return self.order

  def NextResearch(self):
    lab = self.settlements['Cradle']['modules'].get('Lab', 0)
    queued = {item['name'] for item in self.lab}
    for name in self.Order():
      if name in self.researched or name in queued:
        continue
      item = T.ResearchItem(name)
      if item['after'] and item['after'] not in self.researched and item['after'] not in queued:
        continue
      if lab < item['lab']:
        continue
      return item
    return None

  def WantedResearchLab(self):
    """The Lab level the next item in the player's order needs."""
    queued = {item['name'] for item in self.lab}
    for name in self.Order():
      if name not in self.researched and name not in queued:
        return T.ResearchItem(name)['lab']
    return 0

  def Candidates(self, name):
    """Every useful next level at this settlement, with the priority a greedy player gives it (lower first)."""
    modules = self.settlements[name]['modules']
    out = []
    materialsRate, propellantRate = self.RatesPerDay()
    (ml, _), (pl, _) = self.Store()
    nearFull = self.materials + 1.5 * materialsRate >= ml or self.propellant + 1.5 * max(propellantRate, 0) >= pl
    housingLeft = self.Housing(name) - self.StaffAfter(name)
    for kind in self.MODULES:
      if name != 'Cradle' and kind in ('Array', 'Shipyard'):
        continue  # the greedy player keeps one Array and one Shipyard, at home
      level = self.Allowed(name, kind)
      if level is None:
        continue
      if kind == 'Shipyard' and level == 1 and name == 'Cradle':
        priority = 0
      elif kind == 'Lab' and level == 1:
        priority = 1
      elif kind == 'Array' and level == 1 and name == 'Cradle':
        priority = 2
      elif kind == 'Mine' and level == 2 and name == 'Cradle':
        priority = 3
      elif kind in ('Mine', 'Ice works') and level == 1:
        priority = 5
      elif kind == 'Lab' and level <= self.WantedResearchLab():
        priority = 4
      elif kind == 'Shipyard' and level == 2:
        priority = 5 if name == 'Cradle' and {'Settler ship', 'Guard ship'} & set(self.researched) or self.lab else 9
      elif kind == 'Shipyard' and level == 3:
        priority = 9
      elif kind == 'Defences':
        threat = self.Threat()
        short = threat is not None and name == 'Cradle' and \
          self.Guards() + self.DugIn(projected=True) < 2 * threat['strength']
        priority = 0.5 if short else 6 if level == 1 else 9
      elif kind == 'Habitat':
        if housingLeft >= 2:
          continue
        priority = 7
      elif kind == 'Command':
        capped = any(modules.get(k, 0) >= modules["Command"] + T.MODULE_LEVELS_ABOVE_COMMAND
                     for k in ('Mine', 'Ice works'))
        priority = 7 if capped or self.SitesUsed(name) >= self.Sites(name) else 9
      elif kind in ('Mine', 'Ice works'):
        priority = 8
      elif kind == 'Depot':
        # Worth it only when a store is near its limit, and only when the higher reserve would not lock goods
        # the store already holds (payments keep the reserve).
        (dml, dmr), (dpl, dpr) = T.DEPOT_STORE[level - 1]
        if level > 1:
          (oml, omr), (opl, opr) = T.DEPOT_STORE[level - 2]
          dmr, dpr = dmr - omr, dpr - opr
        (_, mr), (_, pr) = self.Store()
        materialsFull = self.materials + 1.5 * materialsRate >= ml
        if not nearFull or self.materials < mr + dmr or (not materialsFull and self.propellant < pr + dpr):
          continue
        priority = 7
      elif kind == 'Dock':
        berthsUsed = self.Berthed()
        berths = T.COMMAND_BERTHS + (T.DOCK_BERTHS[modules['Dock'] - 1] if modules.get('Dock') else 0)
        if berthsUsed < berths:
          continue
        priority = 9
      elif kind == 'Lab':
        continue
      else:
        priority = 9
      out.append((priority, kind, level))
    return out

  # ── A visit ──────────────────────────────────────────────────────────────────────────────────────────────────
  def Options(self, nextVisit):
    """Everything the player could start now, as (priority, kind, label, cost, start). Lower priority goes first.
    The research, the settler and the guard ships are what a player saves for: a build of priority 6 or more waits
    while one of them cannot be paid."""
    t = self.t
    options = []
    if len(self.lab) < T.RESEARCH_QUEUE_SLOTS:
      item = self.NextResearch()
      if item:
        urgent = self.Threat() is not None and item['name'] in ('Guard ship', 'Dug-in defences')
        options.append((0.5 if urgent else 1, 'research', item['name'], item['cost'],
                        lambda item=item, urgent=urgent: self.StartResearch(item, urgent)))
    if len(self.yard) < T.SHIPYARD_QUEUE_SLOTS and self.settlements['Cradle']['modules'].get('Shipyard'):
      wanted = self.WantedShip()
      if wanted:
        threat = self.Threat() is not None
        priority = self.ShipPriority(wanted, threat)
        options.append((priority, 'ship', wanted, T.SHIPS[wanted]['cost'], lambda w=wanted: self.StartShip(w)))
    for name, settlement in self.settlements.items():
      if len(settlement['queue']) >= self.Slots(name):
        continue
      candidates = self.Candidates(name)
      if self.Holding():
        candidates = [c for c in candidates if c[1] == 'Defences' and name == 'Cradle']
      gap = nextVisit - t
      lastSlot = len(settlement['queue']) == self.Slots(name) - 1
      coverNeeded = gap - (self.QueueEnds(name) - t)
      for priority, kind, level in candidates:
        cost = self.MODULES[kind].Cost(level)
        if lastSlot and coverNeeded > 0 and gap >= 6 * HOUR and priority >= 6:
          # Before a long gap, the last slot goes to the build that best covers it.
          priority = 6 + abs(self.MODULES[kind].BuildMinutes(level) - coverNeeded) / DAY
        else:
          priority = priority + self.MODULES[kind].BuildMinutes(level) / (100 * DAY)
        urgent = priority < 5
        options.append((priority, 'build', f'{name}: {kind} {level}', cost,
                        lambda name=name, kind=kind, level=level, urgent=urgent: self.StartBuild(name, kind, level,
                                                                                                  urgent)))
    return sorted(options, key=lambda option: option[0])

  def ShipPriority(self, wanted, threat):
    """The priority the greedy player gives the next ship it wants."""
    return {'Survey ship': 0, 'Settler': 2, 'Guard ship': 0.5 if threat else 8}[wanted]

  # ── The answer in person (D122, D129) ─────────────────────────────────────────────────────────────────────────
  def Holding(self):
    """While a raid that has been answered is inbound, the player orders no new module but Defences (D129)."""
    threat = self.Threat()
    return threat is not None and threat['answered'] is not None

  def Short(self, threat, guards):
    return guards + self.DugIn(projected=True) < 2 * threat['strength']

  def GuardsProjected(self):
    built = [ship['type'] for ship in self.ships if ship['state'] != 'lost'] + [item['type'] for item in self.yard]
    return built.count('Guard ship')

  def Cancel(self, name, item):
    """Cancels a module build (D126): all of its cost back while it waits, half once under way, rounded down to whole
    tenths of each good; the refund fills the stores only to their limits, and what does not fit is lost (D127)."""
    cost = self.MODULES[item['kind']].Cost(item['level'])
    share = 1.0 if item['end'] is None else 0.5
    refund = [math.floor(c * share * 10) / 10 for c in cost]
    self.settlements[name]['queue'].remove(item)
    (ml, _), (pl, _) = self.Store()
    self.wasted[0] += max(0.0, self.materials + refund[0] - ml)
    self.wasted[1] += max(0.0, self.propellant + refund[1] - pl)
    self.materials = min(ml, self.materials + refund[0])
    self.propellant = min(pl, self.propellant + refund[1])
    spent = self.bought.setdefault(item['kind'], [0, 0])
    spent[0] -= refund[0]
    spent[1] -= refund[1]
    self.StartWaiting(name)
    return f'cancel {name}: {item["kind"]} {item["level"]} ({"waiting" if item["end"] is None else "under way"})'

  def Cancellable(self):
    """Module builds that may go to fund the answer, in the order they go: those that wait, the last queued first,
    then those under way, the last to finish first. What the answer itself needs stays: Defences, Command while it is
    below the level Defences need, and the Shipyard while it is below the level a guard ship needs."""
    cradle = self.settlements['Cradle']['modules']
    keep = {'Defences'}
    if cradle['Command'] < self.MODULES['Defences'].commandLevel:
      keep.add('Command')
    if cradle.get('Shipyard', 0) < T.SHIPS['Guard ship']['shipyard']:
      keep.add('Shipyard')
    waiting, underWay = [], []
    for name, settlement in self.settlements.items():
      for item in settlement['queue']:
        if name == 'Cradle' and item['kind'] in keep:
          continue
        (waiting if item['end'] is None else underWay).append((name, item))
    return waiting[::-1] + sorted(underWay, key=lambda each: -each[1]['end'])

  def Fund(self, cost, decisions):
    """Cancels builds, one at a time, until cost can be paid above the reserve. True when it can. When canceling
    every build that may go would still not pay for it, nothing is canceled."""
    m, p = self.Spendable()
    (ml, mr), (pl, pr) = self.Store()
    for _, item in self.Cancellable():
      share = 1.0 if item['end'] is None else 0.5
      refund = [math.floor(c * share * 10) / 10 for c in self.MODULES[item['kind']].Cost(item['level'])]
      m, p = min(m + refund[0], ml - mr), min(p + refund[1], pl - pr)
    if m < cost[0] or p < cost[1]:
      return False
    while not self.CanPay(cost):
      cancellable = self.Cancellable()
      if not cancellable:
        return False
      name, item = cancellable[0]
      decisions.append(('cancel', self.Cancel(name, item)))
    return True

  def AnswerInPerson(self, threat, decisions, blocked):
    """At the first visit after a sighting, before anything else is spent: the guard ship first, then Defences
    levels while the home is short, each funded by canceling module builds if it must be (D126, D129). When the guard
    cannot be paid for even so, Defences 1 goes first (D133: it needs no research) and the guard is bought once it
    is affordable."""
    if self.WantedShip() == 'Guard ship' and len(self.yard) < T.SHIPYARD_QUEUE_SLOTS:
      cost = T.SHIPS['Guard ship']['cost']
      if self.Fund(cost, decisions):
        self.StartShip('Guard ship')
        if len(self.yard) > 1:
          self.yard.insert(1, self.yard.pop())   # ahead of what waits; what is under way carries on
        decisions.append(('ship', 'Guard ship'))
      else:
        blocked.append('Guard ship')
    if not self.Short(threat, self.GuardsProjected()):   # the guards that stand or are ordered, and no more
      return
    level = self.Allowed('Cradle', 'Defences')   # one level of a module is queued at a time
    if level is None:
      return
    queue = self.settlements['Cradle']['queue']
    if len(queue) >= self.Slots('Cradle'):
      cradle = [each for each in self.Cancellable() if each[0] == 'Cradle']
      if cradle:
        decisions.append(('cancel', self.Cancel(*cradle[0])))
    if len(queue) < self.Slots('Cradle') and self.Fund(self.MODULES['Defences'].Cost(level), decisions):
      self.StartBuild('Cradle', 'Defences', level, urgent=True)
      decisions.append(('build', f'Cradle: Defences {level}'))
    else:
      blocked.append(f'Cradle: Defences {level}')

  def StartResearch(self, item, urgent=False):
    """Queues research. An urgent item goes ahead of what is waiting; what is under way carries on."""
    self.Pay(item['cost'], 'research')
    end = None if self.lab else self.t + item['minutes']
    entry = {'name': item['name'], 'minutes': item['minutes'], 'end': end}
    if urgent and self.lab:
      self.lab.insert(1, entry)
    else:
      self.lab.append(entry)

  def StartShip(self, wanted):
    ship = T.SHIPS[wanted]
    self.Pay(ship['cost'], 'ships')
    end = None if self.yard else self.t + ship['minutes']
    self.yard.append({'type': wanted, 'minutes': ship['minutes'], 'end': end})

  def StartBuild(self, name, kind, level, urgent=False):
    """Queues a build. An urgent one goes ahead of every build still waiting; what is under way carries on."""
    module = self.MODULES[kind]
    self.Pay(module.Cost(level), kind)
    queue = self.settlements[name]['queue']
    item = {'kind': kind, 'level': level, 'minutes': module.BuildMinutes(level), 'end': None}
    if urgent:
      running = sum(1 for each in queue if each['end'] is not None)
      queue.insert(running, item)
    else:
      queue.append(item)
    self.StartWaiting(name)

  def Visit(self, nextVisit):
    decisions = []
    blocked = []
    t = self.t

    for raid in self.raids:
      if raid['seen'] is not None and raid['seen'] <= t and raid['answered'] is None:
        raid['answered'] = t
        decisions.append(('answer', f'{raid["name"]} inbound: answer it'))
        if raid['fight'] is None:
          self.AnswerInPerson(raid, decisions, blocked)

    for opportunity in self.opportunities:
      if opportunity['outcome'] is None and opportunity['expire'] <= t:
        opportunity['outcome'] = 'missed'
    for opportunity in self.opportunities:
      if opportunity['outcome'] is None and opportunity['arrive'] <= t:
        opportunity['seen'] = t
        take = self.WouldTake(opportunity)
        if take:
          self.Take(opportunity)
        opportunity['outcome'] = 'taken' if take else 'declined'
        decisions.append(('opportunity', f'{opportunity["kind"]}: {opportunity["outcome"]}'))

    for ship in self.ships:
      if ship['type'] == 'Survey ship' and ship['state'] == 'docked':
        ship['state'] = 'to Veil'
        ship['arrive'] = t + T.MoonFlightMinutes(T.CRADLE_ORBIT_METERS, T.VEIL_ORBIT_METERS, t - START, 1.0)
        self.propellant -= 0.1
        decisions.append(('send', 'Survey ship: Veil, then Marrow at 0.1 g'))
      if ship['type'] == 'Settler' and ship['state'] == 'docked' and 'Veil' in self.surveyed:
        ship['state'] = 'to Veil'
        ship['arrive'] = t + T.MoonFlightMinutes(T.CRADLE_ORBIT_METERS, T.VEIL_ORBIT_METERS, t - START, 0.3)
        self.propellant -= 0.1
        decisions.append(('send', 'Settler to Veil'))

    if self.standing is None and self.settlements['Cradle']['modules'].get('Array'):
      self.standing = t
      decisions.append(('standing', 'Standing answer for unknown ships'))

    for name in self.settlements:
      if len(self.settlements[name]['queue']) < self.Slots(name) and not self.Candidates(name):
        blocked.append(f'{name}: nothing may be built')
    saving = (0, 0)
    tried = set()
    while True:
      options = [o for o in self.Options(nextVisit) if o[2] not in tried]
      if not options:
        break
      chosen = None
      for priority, kind, label, cost, start in options:
        m, p = self.Spendable()
        mustSave = priority >= 6
        if m - (saving[0] if mustSave else 0) >= cost[0] and p - (saving[1] if mustSave else 0) >= cost[1]:
          chosen = (kind, label, start)
          break
        tried.add(label)
        blocked.append(label)
        if priority < 6:
          saving = (max(saving[0], cost[0]), max(saving[1], cost[1]))
      if chosen is None:
        break
      kind, label, start = chosen
      start()
      decisions.append((kind, label))
    return decisions, blocked

  def WouldTake(self, opportunity):
    """The greedy player takes an opportunity it can pay for above the reserve and that does it some good."""
    kind = T.OPPORTUNITIES[opportunity['kind']]
    if not self.CanPay(kind['cost']):
      return False
    if kind['researchHours']:
      return bool(self.lab)
    if kind['cost'][0] and kind['gain'][1] or kind['cost'][1] and kind['gain'][0]:
      # A trade: worth it only when the good given is fuller, against its limit, than the good received.
      (ml, _), (pl, _) = self.Store()
      materialsFull, propellantFull = self.materials / ml, self.propellant / pl
      return materialsFull > propellantFull if kind['cost'][0] else propellantFull > materialsFull
    return True

  def Take(self, opportunity):
    kind = T.OPPORTUNITIES[opportunity['kind']]
    self.Pay(kind['cost'], 'opportunities')
    (ml, _), (pl, _) = self.Store()
    self.materials = min(ml, self.materials + kind['gain'][0])
    self.propellant = min(pl, self.propellant + kind['gain'][1])
    if kind['researchHours'] and self.lab:
      self.lab[0]['end'] = max(self.t + 1, self.lab[0]['end'] - kind['researchHours'] * HOUR)
    if opportunity['kind'] == 'Body worth claiming':
      self.claims += 1

  def Berthed(self):
    """Ships that need a berth at home: those docked there. A ship away does not hold one, and a settler that has
    landed is the settlement."""
    return sum(1 for ship in self.ships if ship['state'] == 'docked')

  def WantedShip(self):
    built = [ship['type'] for ship in self.ships] + [item['type'] for item in self.yard]
    shipyard = self.settlements['Cradle']['modules'].get('Shipyard', 0)
    if 'Survey ship' not in built:
      return 'Survey ship'
    if shipyard >= 2 and 'Settler ship' in self.researched and 'Settler' not in built:
      return 'Settler'
    if shipyard >= 2 and 'Guard ship' in self.researched:
      guards = built.count('Guard ship')
      wanted = 1
      modules = self.settlements['Cradle']['modules']
      berths = T.COMMAND_BERTHS + (T.DOCK_BERTHS[modules['Dock'] - 1] if modules.get('Dock') else 0)
      if guards < wanted and self.Berthed() + len(self.yard) < berths:
        return 'Guard ship'
    return None

  # ── What is in flight, and next news ─────────────────────────────────────────────────────────────────────────
  def InFlight(self):
    items = []
    for name in self.settlements:
      for end, item in self.Schedule(name):
        items.append((end, f'{name}: {item["kind"]} {item["level"]}'))
    end = None
    for item in self.lab:
      end = item['end'] if end is None else end + item['minutes']
      items.append((end, f'research {item["name"]}'))
    end = None
    for item in self.yard:
      end = item['end'] if end is None else end + item['minutes']
      items.append((end, item['type']))
    for ship in self.ships:
      if ship['state'] in ('to Veil', 'to Marrow', 'founding'):
        items.append((ship['arrive'], f'{ship["type"]} {ship["state"]}'))
      if ship['type'] == 'Survey ship' and ship['state'] == 'to Veil':
        marrow = ship['arrive'] + T.FlightMinutes(T.MARROW_FROM_HOLLIN_AU * T.AU_METERS, 0.1)
        items.append((marrow, 'Survey ship at Marrow, as planned'))
    threat = self.Threat()
    if threat is not None:
      items.append((threat['arrive'], f'{threat["name"]} arrives'))
    return sorted(items)

  def Levels(self):
    return sum(level for settlement in self.settlements.values() for level in settlement['modules'].values())

  # ── The run ──────────────────────────────────────────────────────────────────────────────────────────────────
  def VisitTimes(self):
    return Visits(self.pattern, self.end)

  def Play(self):
    times = self.VisitTimes()
    for index, t in enumerate(times):
      self.AdvanceTo(t)
      nextVisit = times[index + 1] if index + 1 < len(times) else self.end
      decisions, blocked = self.Visit(nextVisit)
      inFlight = self.InFlight()
      firstSession = t < START + FIRST_SESSION_MINUTES + 1
      if firstSession and not decisions and t != START + FIRST_SESSION_MINUTES:
        continue
      self.visits.append({'t': t, 'decisions': decisions, 'blocked': blocked, 'inFlight': inFlight,
                          'firstSession': firstSession, 'next': nextVisit,
                          'queueEnds': {name: self.QueueEnds(name) for name in self.settlements},
                          'levels': self.Levels(), 'materials': self.materials, 'propellant': self.propellant})
    self.AdvanceTo(self.end)
    for opportunity in self.opportunities:
      if opportunity['outcome'] is None and opportunity['expire'] <= self.end:
        opportunity['outcome'] = 'missed'


def Opportunities(end=END):
  """The stream of D120, drawn once by a pinned generator: the same for every pattern and every run. A longer
  run draws on from the same generator, so its first 14 days are the same stream."""
  generator = random.Random(T.OPPORTUNITY_SEED)
  kinds = list(T.OPPORTUNITIES)
  shares = [T.OPPORTUNITIES[kind]['share'] for kind in kinds]
  out = []
  k = 1
  first = START + FIRST_SESSION_MINUTES
  while True:
    jitter = generator.uniform(-T.OPPORTUNITY_JITTER_MINUTES, T.OPPORTUNITY_JITTER_MINUTES)
    arrive = round(first + k * T.OPPORTUNITY_EVERY_MINUTES + jitter)
    if arrive >= end:
      return out
    kind = generator.choices(kinds, weights=shares)[0]
    out.append({'kind': kind, 'arrive': arrive, 'expire': arrive + T.OPPORTUNITIES[kind]['expiryHours'] * HOUR,
                'outcome': None, 'seen': None})
    k += 1


# ── Reports ──────────────────────────────────────────────────────────────────────────────────────────────────────
def Taps(decisions):
  taps = sum(TAPS[kind] for kind, _ in decisions)
  if any(kind == 'build' and text.startswith('Veil') for kind, text in decisions):
    taps += 1
  return taps


def VisitMinutes(decisions):
  return (READ_SECONDS + SECONDS_PER_DECISION * len(decisions) + 1.5 * Taps(decisions)) / 60


def Merge(visits):
  """Folds the first session's moments into one visit."""
  merged = []
  for visit in visits:
    if visit['firstSession'] and merged and merged[-1]['firstSession']:
      merged[-1]['decisions'] += visit['decisions']
      merged[-1].update({k: visit[k] for k in ('inFlight', 'queueEnds', 'next', 'levels', 'materials', 'propellant')})
    else:
      merged.append(dict(visit, decisions=list(visit['decisions'])))
  return merged


def PrintVisits(run):
  print(f'\n== {run.pattern}, {run.orderName}: every visit ==')
  for visit in Merge(run.visits):
    d = visit['decisions']
    what = '; '.join(text for _, text in d) or '-'
    blocked = f'  [waiting on goods: {", ".join(visit["blocked"])}]' if visit['blocked'] else ''
    print(f'{Clock(visit["t"])}  {len(d)} decisions, {Taps(d)} taps, ~{VisitMinutes(d):.1f} min, '
          f'stores {visit["materials"]:.0f}/{visit["propellant"]:.0f}: {what}{blocked}')


def Summary(run):
  visits = Merge(run.visits)
  out = {'pattern': run.pattern, 'order': run.orderName, 'visits': visits, 'run': run}
  out['charter'] = run.researched.get("Governor's charter")
  out['veil'] = run.veilFoundedAt
  out['levels'] = run.Levels()
  out['researched'] = len(run.researched)
  out['rates'] = run.RatesPerDay()
  out['strength'] = run.Strength()
  return out


def DayOf(t):
  return int(t) // DAY + 1


def PrintDays(run):
  print(f'\n== {run.pattern}, {run.orderName}: each day, at the last visit ==')
  visits = Merge(run.visits)
  for day in range(1, 16):
    today = [v for v in visits if DayOf(v['t']) == day]
    if not today:
      continue
    last = today[-1]
    news = [item for item in last['inFlight'] if item[0] > last['t']]
    nextNews = Clock(news[0][0]) + ' (' + news[0][1] + ')' if news else 'none'
    cover = last['queueEnds'].get('Cradle', last['t']) - last['t']
    print(f'day {day:2d} last visit {Clock(last["t"])}: {len(news)} in flight; next news {nextNews}; '
          f'Cradle queue runs {Span(cover)} past it')
    for end, what in news:
      print(f'          {Clock(end)}  {what}')


def PrintTables():
  print('### Modules: level, build time, cost (materials / propellant), staff\n')
  for module in T.MODULES.values():
    cells = []
    for level in range(1, module.maxLevel + 1):
      m, p = module.Cost(level)
      cells.append(f'{level}: {Span(module.BuildMinutes(level))}, {m}/{p}')
    print(f'- **{module.name}** (max {module.maxLevel}, steps {module.steps}): '
          + '; '.join(cells))
  print('\n### The curve\n')
  print('| Step | ' + ' | '.join(str(s) for s in range(1, 9)) + ' |')
  print('|---|' + '---|' * 8)
  print('| Time | ' + ' | '.join(Span(m) for m in T.STEP_MINUTES) + ' |')
  print('| Cost units | ' + ' | '.join(str(c) for c in T.STEP_COST_UNITS) + ' |')
  print('\n### Flights\n')
  for name, meters in (('Cradle–Veil', T.CRADLE_VEIL_KILOMETERS * 1000),
                       ('Hollin–Marrow', T.MARROW_FROM_HOLLIN_AU * T.AU_METERS),
                       ('raider base–Hollin', T.RAIDER_BASE_FROM_HOLLIN_AU * T.AU_METERS),
                       ('Hollin–Tessaly', T.TESSALY_FROM_HOLLIN_AU * T.AU_METERS)):
    times = ', '.join(f'{g} g {Span(T.FlightMinutes(meters, g))}' for g in (1.0, 0.3, 0.1))
    print(f'- {name}: {times}; light {T.LightMinutes(meters) * 60:.1f} s' if meters < 1e9 else
          f'- {name}: {times}; light {Span(T.LightMinutes(meters))}')
  print('- Cradle–Veil with the moons on their orbits (D195), over their 27-day cycle: '
        + ', '.join(f'{g} g {Span(min(T.MoonFlightMinutes(T.CRADLE_ORBIT_METERS, T.VEIL_ORBIT_METERS, m, g) for m in range(0, 27 * DAY, 6 * HOUR)))}'
                    f' to {Span(max(T.MoonFlightMinutes(T.CRADLE_ORBIT_METERS, T.VEIL_ORBIT_METERS, m, g) for m in range(0, 27 * DAY, 6 * HOUR)))}'
                    for g in (1.0, 0.3, 0.1))
        + f'; {T.CradleVeilMeters(0) / 1e3:,.0f} to {max(T.CradleVeilMeters(m) for m in range(0, 27 * DAY, 60)) / 1e3:,.0f} km')
  print('\n### Warning a sensor gives a 1 g raider braking in\n')
  for name, reach in (('Command', T.COMMAND_SENSOR), *((f'Array {i + 1}', r) for i, r in enumerate(T.ARRAY_REACH))):
    hard = min(reach[0] * T.AU_METERS, T.RAIDER_BASE_FROM_HOLLIN_AU * T.AU_METERS)
    print(f'- {name}: hard-burn reach {reach[0]} AU; a raider from {T.RAIDER_BASE_FROM_HOLLIN_AU} AU at 1 g is seen '
          f'{"at launch" if reach[0] * T.AU_METERS >= T.RAIDER_BASE_FROM_HOLLIN_AU * T.AU_METERS else "braking"}; '
          f'a dark one braking at 1 g, {Span(T.BrakingMinutesAtReach(reach[2] * 1000, 1.0))} out')
  print()


def Checks(summaries):
  print('\n== The checks ==')
  byKey = {(s['pattern'], s['order']): s for s in summaries}

  # D50's first session.
  print('\nD50, the first session (19:00), balanced order, normal pattern:')
  first = byKey[('normal', 'balanced')]['visits'][0]
  for end, what in first['inFlight']:
    print(f'  due {Clock(end)} (in {Span(end - first["t"])}): {what}')
  print(f'  decisions: {len(first["decisions"])}; standing answer set: '
        f'{any(k == "standing" for k, _ in first["decisions"])}')

  # The raids.
  run = byKey[('normal', 'balanced')]['run']
  for index, raid in enumerate(run.raids):
    print(f'\n{raid["name"]} of strength {raid["strength"]:g}: launched {Clock(raid["launch"])}, light at Cradle '
          f'{Clock(raid["seen"])}, arrives {Clock(raid["arrive"])}: {Span(raid["arrive"] - raid["seen"])} of warning')
    for s in summaries:
      r = s['run'].raids[index]
      seen = next((v['t'] for v in s['visits'] if v['t'] >= r['seen']), None)
      print(f'  {s["pattern"]:6s} {s["order"]:8s}: first visit after the sighting {Clock(seen)}, '
            f'{Span(r["arrive"] - seen)} before arrival; at arrival: {r["fight"]}')
    print('  The harm (D136): Defences after the fight, and when they stood again at the level they had:')
    for s in summaries:
      r = s['run'].raids[index]
      later = s['run'].raids[index + 1] if index + 1 < len(s['run'].raids) else None
      if r['wallsAfter'] == r['wallsBefore']:
        harm = 'no level lost'
      else:
        back = Clock(r['rebuilt']) if r['rebuilt'] else 'not by day 15'
        harm = f'Defences {r["wallsBefore"]} to {r["wallsAfter"]}, back at {r["wallsBefore"]} {back}'
      if later is not None:
        harm += f'; Defences {later["wallsBefore"]} at the next raid'
      spent = (later['defencesSpent'] if later else s['run'].bought.get('Defences', [0, 0])[0]) - r['defencesSpent']
      print(f'  {s["pattern"]:6s} {s["order"]:8s}: {harm}, guards lost {r["guardsLost"]}; stores at arrival '
            f'{r["stores"][0]:.0f}/{r["stores"][1]:.0f}; materials on Defences after it, '
            f'{"to the next raid" if later else "to day 15"}: {spent:g}')

  # The opportunities (D120).
  stream = run.opportunities
  kinds = {}
  for opportunity in stream:
    kinds[opportunity['kind']] = kinds.get(opportunity['kind'], 0) + 1
  perDay = len(stream) / ((END - START - FIRST_SESSION_MINUTES) / DAY)
  print(f'\nOpportunities (D120): {len(stream)} in 14 days, {perDay:.1f} a day: '
        + ', '.join(f'{kind} {count}' for kind, count in kinds.items()))
  shortest = min(kind['expiryHours'] for kind in T.OPPORTUNITIES.values()) * HOUR
  for s in summaries:
    r = s['run']
    times = [v['t'] for v in s['visits']]
    longestGap = max(b - a for a, b in zip(times, times[1:]))
    outcomes = {}
    for opportunity in r.opportunities:
      outcomes[opportunity['outcome']] = outcomes.get(opportunity['outcome'], 0) + 1
    waits = [o['seen'] - o['arrive'] for o in r.opportunities if o['seen'] is not None]
    waits = waits or [0]
    gained = [0, 0]
    for o in r.opportunities:
      if o['outcome'] == 'taken':
        kind = T.OPPORTUNITIES[o['kind']]
        gained[0] += kind['gain'][0] - kind['cost'][0]
        gained[1] += kind['gain'][1] - kind['cost'][1]
    print(f'  {s["pattern"]:6s} {s["order"]:8s}: longest gap between visits {Span(longestGap)} against the shortest '
          f'expiry {Span(shortest)}; taken {outcomes.get("taken", 0)}, declined {outcomes.get("declined", 0)}, '
          f'missed {outcomes.get("missed", 0)}, still open {outcomes.get(None, 0)}; seen on average '
          f'{Span(sum(waits) / len(waits))} after arriving, at most {Span(max(waits))}; net goods '
          f'{gained[0]:+d}/{gained[1]:+d}; bodies claimed {r.claims}')

  print('\nThe charter, and Veil:')
  for s in summaries:
    charter = Clock(s['charter']) if s['charter'] else 'not by day 15'
    veil = Clock(s['veil']) if s['veil'] else 'not founded'
    print(f'  {s["pattern"]:6s} {s["order"]:8s}: charter researched {charter}; Veil founded {veil}')

  print('\nDecisions a visit (first session excluded), by week:')
  for s in summaries:
    visits = s['visits'][1:]
    for week, (lo, hi) in ((1, (1, 7)), (2, (8, 15))):
      these = [v for v in visits if lo <= DayOf(v['t']) <= hi]
      counts = [len(v['decisions']) for v in these]
      zero = sum(1 for c in counts if c == 0)
      over = sum(1 for c in counts if c > 3)
      ownTurn = sum(1 for v in these if not any(kind == 'opportunity' for kind, _ in v['decisions'])
                    and v['decisions'])
      longest = max(VisitMinutes(v['decisions']) for v in these)
      taps = max(Taps(v['decisions']) for v in these)
      mean = sum(counts) / len(counts)
      print(f'  {s["pattern"]:6s} {s["order"]:8s} week {week}: {len(counts)} visits, mean {mean:.1f}, '
            f'zero {zero} (1 in {len(counts) / zero if zero else float("inf"):.1f}), more than 3 {over}, '
            f'most decisions {max(counts)}, most taps {taps}, longest ~{longest:.1f} min; '
            f'visits with no opportunity but something else to decide {ownTurn}')

  print('\nThe night: Cradle\'s build queue at the last visit of each day, against 8 hours:')
  for s in summaries:
    shortfalls = []
    for day in range(1, 15):
      today = [v for v in s['visits'] if DayOf(v['t']) == day]
      if not today:
        continue
      last = today[-1]
      cover = last['queueEnds']['Cradle'] - last['t']
      if cover < NIGHT_MINUTES:
        shortfalls.append(f'd{day} {Span(cover)}')
    print(f'  {s["pattern"]:6s} {s["order"]:8s}: ' + ('covered every night' if not shortfalls else
                                                    'short on ' + ', '.join(shortfalls)))

  print('\nDay 14, keen against busy:')
  for order in ORDERS:
    rows = [byKey[(p, order)] for p in PATTERNS]
    for s in rows:
      m, p = s['rates']
      idle = sum(st['idle'] for st in s['run'].settlements.values())
      print(f'  {s["pattern"]:6s} {order:8s}: module levels {s["levels"]}, research {s["researched"]}, '
            f'materials {m:.0f}/day, propellant {p:.1f}/day, strength {s["strength"]}, builder idle {Span(idle)}')
    keen, busy = rows[0], rows[2]
    for day in (3, 7, 14):
      cells = []
      for s in rows:
        levels, built, researched = s['run'].snapshots[day]
        cells.append(f'{s["pattern"]} {levels} levels, {built / DAY:.1f} d built, {researched} researched')
      print(f'  after {day:2d} days: ' + '; '.join(cells))
    keenBuilt, busyBuilt = keen['run'].snapshots[14][1], busy['run'].snapshots[14][1]
    moreLevels = 100 * (keen['levels'] - busy['levels']) / busy['levels']
    print(f'  keen over busy at day 14: {moreLevels:.0f}% more module levels, '
          f'{100 * (keenBuilt - busyBuilt) / busyBuilt:.0f}% more building finished, '
          f'{keen["researched"] - busy["researched"]} more items of research')


def Main():
  parser = argparse.ArgumentParser(description=__doc__.splitlines()[0])
  parser.add_argument('--pattern', choices=list(PATTERNS) + list(OTHER_PATTERNS),
                      help='print one pattern only, visit by visit; uneven is station work\'s alone')
  parser.add_argument('--order', choices=list(ORDERS), default='balanced')
  parser.add_argument('--visits', action='store_true', help='print every visit and every day')
  parser.add_argument('--tables', action='store_true', help='print the tables as Markdown, and stop')
  parser.add_argument('--no-upkeep', action='store_true', help='play without upkeep on strength (D45)')
  parser.add_argument('--stage', choices=['a', 'b'], default='a', help='a: the first 14 days; b: to day 28 (SB.1)')
  parser.add_argument('--station-work', action='store_true',
                      help='stage B\'s player with the home station worked by hand, to day 28 (C-56)')
  arguments = parser.parse_args()
  if arguments.station_work:
    sys.modules.setdefault('Model', sys.modules[__name__])   # one module, as for stage B below
    import StationWork
    runs = StationWork.Checks(upkeep=not arguments.no_upkeep)
    if arguments.visits:
      for run in runs:
        if arguments.pattern in (None, run.pattern) and run.orderName == arguments.order:
          PrintVisits(run)
    StationWork.Absence()
    StationWork.Sweeps()
    return 0
  if arguments.stage == 'b':
    # Run as a script, this module is __main__, and StageB's "import Model" would load a second copy of it: StageB
    # would add its decisions' taps to that copy's TAPS, and PrintVisits here would not find them. One module, then.
    sys.modules.setdefault('Model', sys.modules[__name__])
    import StageB
    if arguments.tables:
      StageB.PrintTables()
      return 0
    runs = StageB.Checks(upkeep=not arguments.no_upkeep)
    if arguments.visits:
      for run in runs:
        if arguments.pattern in (None, run.pattern) and run.orderName == arguments.order:
          PrintVisits(run)
    StageB.Sweeps()
    return 0
  if arguments.tables:
    PrintTables()
    return 0
  summaries = []
  for order in ORDERS:
    for pattern in PATTERNS:
      run = Run(pattern, order, upkeep=not arguments.no_upkeep)
      run.orderName = order
      run.Play()
      summaries.append(Summary(run))
      if arguments.visits and (arguments.pattern in (None, pattern)) and order == arguments.order:
        PrintVisits(run)
        PrintDays(run)
  Checks(summaries)
  return 0


if __name__ == '__main__':
  sys.exit(Main())
