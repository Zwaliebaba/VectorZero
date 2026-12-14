"""Stage B, "through the charter" (SB.1): the first-week model played on to day 28, with a far colony and its governor.

`Model.py --stage b` runs it. It plays the same greedy player at home as stage A does, and adds what B builds:

- the charter's settler, built ahead and sent once the charter is researched, founding at Marrow (D144), with Tessaly
  worked beside it for comparison;
- the colony as its own region (D146), run by a governor by D147's rule, with a supply rule (D148);
- the freighter and convoys between the two groups (SB.4);
- the governor's requests, heard at the seat after the light delay and answered at a visit (D114);
- B's raid on the colony (D150), sized here;
- the Mine curve's options for the retune of scale (D153), from B's start;
- upkeep on and off (D161).

Every rule the design does not settle is a guess, named where it is played. Every figure is `Tables.py`'s.
"""

import math

import Classes as C
import Model as M
import Tables as T

DAY = M.DAY
HOUR = M.HOUR
B_START = M.At(T.B_START_DAY, 0)
END_B = M.At(T.B_LAST_DAY + 1, 0)                 # the end of B's last day
LIGHT_HOME_COLONY = {name: T.LightMinutes(meters) for name, meters in T.COLONY_TARGETS.items()}

# Taps for B's decisions, as M.TAPS guesses A's: the plan sent with the settler is the temperament, the dial, the
# project and the supply rule's days, on top of the send; a request is its card and an answer; the home's supply
# rule is the store, the days and the region.
M.TAPS.update({'plan': 4, 'request': 2, 'rule': 3})


class Colony:
  """A governed colony: its own region, stores and queue (D146), run by its governor (D147)."""

  def __init__(self, name, founded, cargo, plan, temperament):
    self.name = name
    self.founded = founded
    self.modules = dict(T.COLONY_START_MODULES)
    self.queue = []
    self.materials, self.propellant = float(cargo[0]), float(cargo[1])
    self.plan = dict(plan)
    self.temperament = temperament
    self.sackedUntil = None
    self.guards = 0                                # guard ships stationed there
    self.built = []                                # (time, kind, level)
    self.wasted = [0.0, 0.0]
    self.firstMine = None

  def Store(self):
    (ml, mr), (pl, pr) = T.COMMAND_STORE
    level = self.modules.get('Depot', 0)
    if level:
      (dml, dmr), (dpl, dpr) = T.DEPOT_STORE[level - 1]
      ml, mr, pl, pr = ml + dml, mr + dmr, pl + dpl, pr + dpr
    return (ml, mr), (pl, pr)

  def Output(self, mine):
    """What it makes a day, before its own use: (materials, propellant)."""
    materials = mine(self.modules['Mine']) if self.modules.get('Mine') else 0
    propellant = T.ICE_WORKS_PROPELLANT_PER_DAY[self.modules['Ice works'] - 1] if self.modules.get('Ice works') else 0
    return materials, propellant

  def Keep(self, mine):
    """What the supply rule keeps: so many days of the colony's own output, never less than the store's reserve."""
    (_, mr), (_, pr) = self.Store()
    om, op = self.Output(mine)
    days = self.plan['keepDays']
    return max(mr, days * om), max(pr, days * op)

  def Spendable(self, mine):
    km, kp = self.Keep(mine)
    return self.materials - km, self.propellant - kp

  def Levels(self):
    return sum(self.modules.values())


class RunB(M.Run):
  """The first-week player, played on to B's last day with stage B's rules."""

  def __init__(self, pattern, order, upkeep=True, target='Marrow', mine=T.B_MINE_CURVE, raidStrength=T.COLONY_RAID_STRENGTH,
               raidLaunch=T.COLONY_RAID_LAUNCH, temperament='steady', homeRule=True, cargo=T.COLONY_CARGO,
               lastDay=T.B_LAST_DAY):
    super().__init__(pattern, order, upkeep, end=M.At(lastDay + 1, 0))
    self.orderName = order
    self.target = target
    self.mineCurve = mine
    self.temperament = temperament
    self.homeRuleWanted = homeRule
    self.cargo = cargo
    self.homeRule = None                           # the keep's days, once the player sets one (D148)
    self.colony = None
    self.settler = None                            # the charter's settler: its flight and founding
    self.freighters = []                           # dicts: state, place, arrive, load
    self.convoys = []                              # (left, landed, from, to, materials, propellant)
    self.requests = []                             # dicts: kind, drafted, heard, answered, answer
    self.homeWastedAtB = None
    self.colonyRaid = {'strength': raidStrength, 'launchAt': M.At(*raidLaunch), 'launch': None, 'seen': None,
                       'arrive': None, 'fight': None, 'siege': None, 'sacked': None, 'loot': (0.0, 0.0),
                       'askedReinforcements': False, 'reinforcementsLanded': None, 'wallsBefore': 0, 'guards': 0}
    self.reinforcing = []                          # guard ships flying to the colony: arrival times
    self.nextGovernorLook = None
    self.visitStart = None                         # what this visit offered when first weighed (Classes.AtStart)
    self.atVisitStart = {}                         # the same, for every visit, by its time

  # ── Scale (D153): the Mine curve from B's start ─────────────────────────────────────────────────────────────────
  def MineMaterials(self, level):
    curve = T.MINE_CURVES[self.mineCurve] if self.t >= B_START else T.MINE_MATERIALS_PER_DAY
    return curve[level - 1]

  # ── Time ────────────────────────────────────────────────────────────────────────────────────────────────────────
  def Tick(self):
    super().Tick()
    t = self.t
    if t == B_START:
      self.homeWastedAtB = list(self.wasted)
    self.TickSettler()
    self.TickColony()
    self.TickFreighters()
    self.TickColonyRaid()

  def TickSettler(self):
    settler = self.settler
    if settler is None or settler['state'] in ('founded', 'beyond the run'):
      return
    if settler['state'] == 'flying' and self.t >= settler['arrive']:
      settler['state'] = 'founding'
      settler['founds'] = self.t + T.FOUNDING_MINUTES
    if settler['state'] == 'founding' and self.t >= settler['founds']:
      settler['state'] = 'founded'
      self.colony = Colony(self.target, self.t, self.cargo, T.COLONY_PLAN, self.temperament)
      self.nextGovernorLook = self.t
      self.log.append((self.t, f'{self.target} founded'))
      raid = self.colonyRaid
      if raid['launch'] is not None and self.t < raid['arrive']:
        self.ForeseeColonyRaid()                   # founded under a raid already in flight: the governor sees it

  def TickColony(self):
    colony = self.colony
    if colony is None:
      return
    t = self.t
    output = colony.Output(self.MineMaterials)
    if colony.sackedUntil is not None and t < colony.sackedUntil:
      output = (0, 0)                              # a sacked settlement makes nothing for a week; its use goes on
    colony.materials += output[0] / DAY
    colony.propellant += (output[1] - T.SETTLEMENT_PROPELLANT_USE_PER_DAY) / DAY
    (ml, _), (pl, _) = colony.Store()
    for index, (have, limit) in enumerate(((colony.materials, ml), (colony.propellant, pl))):
      if have > limit:
        colony.wasted[index] += have - limit
    colony.materials = min(colony.materials, ml)
    colony.propellant = max(0.0, min(colony.propellant, pl))
    for item in [item for item in colony.queue if item['end'] is not None and item['end'] <= t]:
      colony.queue.remove(item)
      colony.modules[item['kind']] = item['level']
      colony.built.append((t, item['kind'], item['level']))
      if item['kind'] == 'Mine' and colony.firstMine is None:
        colony.firstMine = t
      if (item['kind'], item['level']) == tuple(colony.plan['project']):
        self.Draft('project', f'{colony.name}: {item["kind"]} {item["level"]} done; a new project?')
      if item['kind'] == 'Command' and item['level'] == 2:
        self.Draft('found', f'{colony.name}: permission to found on the group\'s second body (D160)')
    self.StartColonyWaiting()
    self.CheckGoods()
    if t >= self.nextGovernorLook:
      self.Govern()
      self.nextGovernorLook = t + T.GOVERNOR_LOOKS_EVERY_MINUTES

  # ── The governor (D147) ─────────────────────────────────────────────────────────────────────────────────────────
  def ColonyAllowed(self, kind):
    """The next level of this kind at the colony, if the governor may queue it now: Stage A's rules, sized as Veil
    is, two sites fewer and Command 4 at most (D146), with no Lab (D89)."""
    colony = self.colony
    module = T.MODULES[kind]
    level = colony.modules.get(kind, 0) + sum(1 for item in colony.queue if item['kind'] == kind) + 1
    command = colony.modules['Command']
    if module.homeOnly:
      return None
    if level > (T.VEIL_COMMAND_MAX_LEVEL if kind == 'Command' else module.maxLevel):
      return None
    if kind != 'Command' and level > command + T.MODULE_LEVELS_ABOVE_COMMAND:
      return None
    if any(item['kind'] == kind for item in colony.queue):
      return None
    if module.research and level >= module.researchFrom and module.research not in self.researched:
      return None
    if level == 1 and command < module.commandLevel:
      return None
    used = len((set(colony.modules) | {item['kind'] for item in colony.queue}) - {'Defences'})
    if level == 1 and kind != 'Defences' and used >= T.COMMAND_SITES_CRADLE[command - 1] - T.VEIL_FEWER_SITES:
      return None
    if kind == 'Shipyard' and level == 3 and 'Freighter' not in self.researched:
      return None
    if module.staffed:
      housing = T.COMMAND_STAFF[command - 1] + (T.HABITAT_STAFF[colony.modules['Habitat'] - 1]
                                                if colony.modules.get('Habitat') else 0)
      kinds = set(colony.modules) | {item['kind'] for item in colony.queue} | {kind}
      staff = 0
      for each in kinds:
        if T.MODULES[each].staffed:
          projected = colony.modules.get(each, 0) + sum(1 for item in colony.queue if item['kind'] == each)
          staff += T.StaffFor(projected + (1 if each == kind else 0))
      if staff > housing:
        return None
    return level

  def Govern(self):
    """The project first, whenever what lies above the keep pays for its next level; then, on grow, the cheapest
    useful level of Mine, Ice works, Depot, Habitat or Command; on arm, Defences (D147). A sacked colony waits."""
    colony = self.colony
    if colony.sackedUntil is not None and self.t < colony.sackedUntil:
      return
    slots = T.COMMAND_QUEUE_SLOTS[colony.modules['Command'] - 1]
    while len(colony.queue) < slots:
      kind, target = colony.plan['project']
      level = self.ColonyAllowed(kind)
      choice = (kind, level) if level is not None and level <= target else None
      if choice is None or not self.ColonyCanPay(T.MODULES[kind].Cost(level)):
        choice = self.DialChoice()                 # the project when it can be paid; otherwise the dial (a reading)
      if choice is None:
        break
      cost = T.MODULES[choice[0]].Cost(choice[1])
      if not self.ColonyCanPay(cost):
        break
      colony.materials -= cost[0]
      colony.propellant -= cost[1]
      colony.queue.append({'kind': choice[0], 'level': choice[1], 'minutes': T.MODULES[choice[0]].BuildMinutes(choice[1]),
                           'end': None})
      self.StartColonyWaiting()

  def DialChoice(self):
    colony = self.colony
    if colony.plan['dial'] == 'arm':
      kinds = ['Defences']
    else:
      kinds = ['Mine', 'Ice works', 'Depot', 'Habitat', 'Command']
    options = []
    for kind in kinds:
      level = self.ColonyAllowed(kind)
      if level is None:
        continue
      if kind == 'Habitat' and level > 1 and self.ColonyAllowed('Mine') is not None:
        continue                                   # housing only when it binds, as the home player builds it
      if kind == 'Depot':
        (ml, _), (pl, _) = colony.Store()
        om, op = colony.Output(self.MineMaterials)
        if colony.materials + 1.5 * om < ml and colony.propellant + 1.5 * op < pl:
          continue                                 # a Depot only when a store is near its limit
      cost = T.MODULES[kind].Cost(level)
      options.append((cost[0] + cost[1], T.MODULES[kind].BuildMinutes(level), kind, level))
    if not options:
      return None
    _, _, kind, level = min(options)
    return kind, level

  def ColonyCanPay(self, cost):
    m, p = self.colony.Spendable(self.MineMaterials)
    return m >= cost[0] and p >= cost[1]

  def StartColonyWaiting(self):
    colony = self.colony
    crews = T.COMMAND_CREWS[colony.modules['Command'] - 1]
    for item in colony.queue:
      if sum(1 for each in colony.queue if each['end'] is not None) >= crews:
        break
      if item['end'] is None:
        item['end'] = self.t + item['minutes']

  # ── Requests (D114) ─────────────────────────────────────────────────────────────────────────────────────────────
  def Draft(self, kind, text):
    """The governor drafts a request; the seat hears it after the light delay (D51: it is reported at once)."""
    heard = self.t + LIGHT_HOME_COLONY[self.colony.name]
    self.requests.append({'kind': kind, 'text': text, 'drafted': self.t, 'heard': heard, 'answered': None,
                          'answer': None})

  def CheckGoods(self):
    """Goods: when a store falls below its reserve, once until it is above it again (D114)."""
    colony = self.colony
    (_, mr), (_, pr) = colony.Store()
    low = colony.materials < mr or colony.propellant < pr
    open_ = any(r['kind'] == 'goods' and r['answered'] is None for r in self.requests)
    if low and not open_ and not getattr(colony, 'askedGoods', False):
      colony.askedGoods = True
      good = 'materials' if colony.materials < mr else 'propellant'
      self.Draft('goods', f'{colony.name}: {good} below the reserve; a convoy?')
    if not low:
      colony.askedGoods = False

  # ── The freighter and convoys (D21, D45, D148, SB.4) ───────────────────────────────────────────────────────────
  def ColonyMeters(self):
    return T.COLONY_TARGETS[self.target]

  def TickFreighters(self):
    t = self.t
    for freighter in self.freighters:
      if freighter['state'] == 'flying' and t >= freighter['arrive']:
        freighter['place'] = freighter['to']
        freighter['state'] = 'docked'
        m, p = freighter['load']
        if freighter['to'] == 'home':
          (ml, _), (pl, _) = self.Store()
          self.materials = min(ml, self.materials + m)
          self.propellant = min(pl, self.propellant + p)
        else:
          colony = self.colony
          (ml, _), (pl, _) = colony.Store()
          colony.materials = min(ml, colony.materials + m)
          colony.propellant = min(pl, colony.propellant + p)
        self.convoys.append((freighter['left'], t, freighter['from'], freighter['to'], m, p))
        freighter['load'] = (0, 0)
      if freighter['state'] == 'docked':
        self.Load(freighter)

  def Load(self, freighter):
    """A freighter leaves when the surplus above a region's keep fills it (D148); an empty one at the colony comes
    home, where the next cargo will be (a guess: the rules do not say where an empty freighter waits)."""
    if self.colony is None:
      return
    if freighter['place'] == 'home':
      if self.homeRule is None:
        return
      keepM, keepP = self.HomeKeep()
      surplus = (max(0.0, self.materials - keepM), max(0.0, self.propellant - keepP))
      if sum(surplus) >= T.FREIGHTER_CARGO_UNITS:
        load = self.Fill(surplus)
        self.materials -= load[0]
        self.propellant -= load[1]
        self.Fly(freighter, 'home', self.colony.name, load)
    else:
      colony = self.colony
      keepM, keepP = colony.Keep(self.MineMaterials)
      surplus = (max(0.0, colony.materials - keepM), max(0.0, colony.propellant - keepP))
      if sum(surplus) >= T.FREIGHTER_CARGO_UNITS:
        load = self.Fill(surplus)
        colony.materials -= load[0]
        colony.propellant -= load[1]
        self.Fly(freighter, colony.name, 'home', load)
      else:
        self.Fly(freighter, colony.name, 'home', (0, 0))

  @staticmethod
  def Fill(surplus):
    m = min(surplus[0], T.FREIGHTER_CARGO_UNITS)
    return m, min(surplus[1], T.FREIGHTER_CARGO_UNITS - m)

  def Fly(self, freighter, origin, to, load):
    meters = self.ColonyMeters()
    cost = T.FlightPropellant(meters, T.SHIPS['Freighter']['thrustG'], 0)
    if origin == 'home':
      self.propellant -= cost
    else:
      self.colony.propellant = max(0.0, self.colony.propellant - cost)
    freighter.update(state='flying', left=self.t, arrive=self.t + T.FlightMinutes(meters, T.SHIPS['Freighter']['thrustG']),
                     load=load)
    freighter['from'], freighter['to'] = origin, to
    self.spentOnFlights = getattr(self, 'spentOnFlights', 0.0) + cost

  def HomeKeep(self):
    (_, mr), (_, pr) = self.Store()
    om, op = 0.0, 0.0
    for settlement in self.settlements.values():
      if settlement['modules'].get('Mine'):
        om += self.MineMaterials(settlement['modules']['Mine'])
      if settlement['modules'].get('Ice works'):
        op += T.ICE_WORKS_PROPELLANT_PER_DAY[settlement['modules']['Ice works'] - 1]
    return max(mr, self.homeRule * om), max(pr, self.homeRule * op)

  # ── B's raid on the colony (D150) ───────────────────────────────────────────────────────────────────────────────
  def TickColonyRaid(self):
    raid = self.colonyRaid
    t = self.t
    if raid['launch'] is None and t >= raid['launchAt'] and self.target == 'Marrow':
      meters = T.RAIDER_BASE_TO_MARROW_AU * T.AU_METERS
      raid.update(launch=t, seen=t, arrive=t + T.FlightMinutes(meters, T.RAIDER_THRUST_G))
      if self.colony is not None:
        self.ForeseeColonyRaid()
    if self.colony is None or raid['launch'] is None:
      return
    for landing in [at for at in self.reinforcing if at <= t]:
      self.reinforcing.remove(landing)
      self.colony.guards += 1
      if raid['reinforcementsLanded'] is None:
        raid['reinforcementsLanded'] = t
    if raid['fight'] is None and t >= raid['arrive']:
      raid['fight'] = self.ColonyFight()
    if raid['siege'] is not None and raid['sacked'] is None:
      if self.colony.guards and raid['fight'].startswith('siege'):
        raid['fight'] += f'; relieved {M.Clock(t)} by {self.colony.guards} guard'
        raid['siege'] = None
      elif t >= raid['siege'] + T.OUTPOST_SIEGE_CLOCK_HOURS * HOUR:
        colony = self.colony
        (_, mr), (_, pr) = colony.Store()
        loot = (T.SACK_SHARE_ABOVE_RESERVE * max(0.0, colony.materials - mr),
                T.SACK_SHARE_ABOVE_RESERVE * max(0.0, colony.propellant - pr))
        colony.materials -= loot[0]
        colony.propellant -= loot[1]
        colony.sackedUntil = t + T.SACK_OUTPUT_STOP_DAYS * DAY
        raid.update(sacked=t, loot=loot)

  def ForeseeColonyRaid(self):
    """The governor sights the raid at launch and asks, by its temperament, for reinforcements; and for Defences as
    its project when the colony would not hold (D114's example)."""
    raid = self.colonyRaid
    colony = self.colony
    outcome = Foresee(colony.guards, self.ColonyDugIn(), raid['strength'])
    asks = {'cautious': outcome != 'holds whole', 'steady': outcome in ('siege', 'no defender'),
            'bold': outcome == 'no defender'}[colony.temperament]
    if asks:
      raid['askedReinforcements'] = True
      self.Draft('reinforcements', f'{colony.name}: raid of {raid["strength"]} sighted, arriving '
                                   f'{M.Clock(raid["arrive"])}; send guard ships')
    if outcome in ('siege', 'no defender') and colony.plan['project'][0] != 'Defences':
      level = colony.modules.get('Defences', 0) + 1
      self.Draft('project', f'{colony.name}: make Defences {level} the project')
      colony.wantedProject = ('Defences', level)

  def ColonyDugIn(self):
    level = self.colony.modules.get('Defences', 0)
    return T.DEFENCES_DUG_IN_POINTS[level - 1] if level else 0

  def ColonyFight(self):
    """Stage A's fight (Run.Fight), at the colony: its stationed guards and its walls against the raid. A defence that
    is beaten or will not fight leaves the colony besieged; after the outpost's 24-hour clock it is sacked."""
    raid = self.colonyRaid
    colony = self.colony
    guard, raider, dugIn = colony.guards, raid['strength'], self.ColonyDugIn()
    counted = guard + dugIn
    raid.update(wallsBefore=colony.modules.get('Defences', 0), guards=guard)
    against = f'guard {guard} + dug in {dugIn} against {raider}'
    outcome, lost = Resolve(guard, dugIn, raider)
    if outcome in ('no defender', 'siege'):
      raid['siege'] = self.t
      return f'siege: {against}, {outcome}'
    guardsLost = min(lost, guard)
    colony.guards -= guardsLost
    left = dugIn - (lost - guardsLost)
    level = sum(1 for points in T.DEFENCES_DUG_IN_POINTS if points <= left)
    level = min(level, colony.modules.get('Defences', 0))
    if level:
      colony.modules['Defences'] = level
    else:
      colony.modules.pop('Defences', None)
    if outcome == 'refused':
      return f'{against}: the raider refuses battle'
    return f'{against}: holds, the defence loses {lost} ({guardsLost} guard), Defences {raid["wallsBefore"]} to {level}'

  # ── The player (B's decisions at a visit) ───────────────────────────────────────────────────────────────────────
  def WantedShip(self):
    built = [ship['type'] for ship in self.ships] + [item['type'] for item in self.yard]
    shipyard = self.settlements['Cradle']['modules'].get('Shipyard', 0)
    if self.OpenReinforcements() and self.DockedGuards() == 0 and 'Guard ship' not in [i['type'] for i in self.yard] \
        and shipyard >= 2 and 'Guard ship' in self.researched:
      return 'Guard ship'
    charterUnderWay = "Governor's charter" in self.researched or any(i['name'] == "Governor's charter" for i in self.lab)
    if charterUnderWay and shipyard >= 2 and 'Charter settler' not in built and 'Settler' in built:
      return 'Charter settler'
    if 'Freighter' in self.researched and shipyard >= 3 and 'Freighter' not in built and self.settler is not None:
      return 'Freighter'
    return super().WantedShip()

  def ShipPriority(self, wanted, threat):
    if wanted == 'Charter settler':
      return 2
    if wanted == 'Freighter':
      return 5
    if wanted == 'Guard ship' and self.OpenReinforcements():
      return 0.5
    return super().ShipPriority(wanted, threat)

  def Candidates(self, name):
    out = super().Candidates(name)
    if "Governor's charter" in self.researched or any(i['name'] == "Governor's charter" for i in self.lab):
      # With the charter under way, Shipyard 3 is what the freighter needs (SB.4).
      out = [(5 if kind == 'Shipyard' and level == 3 and name == 'Cradle' else priority, kind, level)
             for priority, kind, level in out]
    return out

  def SavingForTheColony(self):
    """From the charter until the settler leaves, the player saves for the colony (D144: a settler built ahead and
    sent at once). While a raid is showing it answers the raid first, as in A, and saves again after. A choice of the
    model's player."""
    return "Governor's charter" in self.researched and self.settler is None and self.Threat() is None

  def Options(self, nextVisit):
    """While saving for the colony: answers to a threat, the home's walls and the settler, nothing else. A player who
    also builds with materials does worse here (measured): it spends what it would have traded for propellant, the
    good the colony is short of."""
    options = super().Options(nextVisit)
    if self.SavingForTheColony():
      options = [o for o in options if o[0] < 1 or o[2] == 'Charter settler' or o[2].startswith('Cradle: Defences')]
    if self.visitStart is None:
      self.visitStart = C.AtStart(self, options)
    return options

  def SendCost(self):
    """The cargo and the settler's flight, paid from home when it is sent."""
    flight = T.FlightPropellant(self.ColonyMeters(), T.SHIPS['Charter settler']['thrustG'], 0)
    return self.cargo[0], self.cargo[1] + flight

  def DockedGuards(self):
    return sum(1 for ship in self.ships if ship['type'] == 'Guard ship' and ship['state'] == 'docked')

  def OpenReinforcements(self):
    return any(r['kind'] == 'reinforcements' and r['answered'] is None and r['heard'] <= self.t for r in self.requests)

  def Visit(self, nextVisit):
    decisions = []
    t = self.t
    self.visitStart = None
    # Ships built at home: a freighter joins the shuttle, a charter settler waits to be sent.
    for ship in self.ships:
      if ship['type'] == 'Freighter' and ship['state'] == 'docked' and not ship.get('shuttling'):
        ship['shuttling'] = True
        ship['state'] = 'freighter'                # out of the berths' count while it shuttles: a guess
        self.freighters.append({'state': 'docked', 'place': 'home', 'arrive': None, 'load': (0, 0)})
      if ship['type'] == 'Charter settler' and ship['state'] == 'docked' and self.settler is None:
        if "Governor's charter" in self.researched and self.CanPay(self.SendCost()):
          self.Pay(self.SendCost(), 'colony cargo and flight')
          meters = self.ColonyMeters()
          ship['state'] = 'lost'                     # the settler becomes the colony
          arrive = t + T.FlightMinutes(meters, T.SHIPS['Charter settler']['thrustG'])
          self.settler = {'state': 'flying', 'sent': t, 'arrive': arrive, 'founds': arrive + T.FOUNDING_MINUTES}
          if arrive + T.FOUNDING_MINUTES > self.end:
            self.settler['state'] = 'beyond the run'
          decisions.append(('send', f'Charter settler to {self.target}, with {self.cargo[0]}/{self.cargo[1]}'))
          decisions.append(('plan', f'{self.temperament} governor; {T.COLONY_PLAN["dial"]}, project '
                                    f'{T.COLONY_PLAN["project"][0]} {T.COLONY_PLAN["project"][1]}, keep '
                                    f'{T.COLONY_PLAN["keepDays"]} days'))
    # The home's supply rule, once there is a colony to ship to and a freighter to ship in (D148).
    if self.homeRuleWanted and self.homeRule is None and self.colony is not None and self.freighters:
      self.homeRule = T.HOME_RULE_KEEP_DAYS
      decisions.append(('rule', f'Home: keep {self.homeRule} days, send the rest to {self.colony.name}'))
    # The governor's requests, heard by now (D114).
    for request in self.requests:
      if request['answered'] is None and request['heard'] <= t:
        if request['answer'] == 'waiting on a guard':
          if self.DockedGuards():
            decisions.append(('send', self.Answer(request)))   # the guard ordered for it is built: send it
          continue
        decisions.append(('request', self.Answer(request)))
    more, blocked = super().Visit(nextVisit)
    self.atVisitStart[t] = self.visitStart or {'spendable': self.Spendable(), 'options': [], 'startable': []}
    return decisions + more, blocked

  def Answer(self, request):
    """The greedy player's answers: it sends what it can, takes the governor's project, and refuses a second
    founding, since B holds one colony (D143)."""
    request['answered'] = self.t
    colony = self.colony
    if request['kind'] == 'reinforcements':
      if self.DockedGuards() and self.Threat() is None:
        for ship in self.ships:
          if ship['type'] == 'Guard ship' and ship['state'] == 'docked':
            ship['state'] = 'at colony'
            break
        meters = self.ColonyMeters()
        self.propellant -= T.FlightPropellant(meters, 1.0, 1)
        self.reinforcing.append(self.t + T.FlightMinutes(meters, 1.0))
        request['answer'] = 'sent'
        return f'{request["text"]}: one guard sent, lands {M.Clock(self.reinforcing[-1])}'
      if self.Threat() is None and 'Guard ship' in self.researched:
        request['answered'] = None                 # kept open: a guard ship is ordered, and sent once built
        request['answer'] = 'waiting on a guard'
        return f'{request["text"]}: a guard ordered, to send when built'
      request['answer'] = 'refused'
      return f'{request["text"]}: none to send'
    if request['kind'] == 'project':
      wanted = getattr(colony, 'wantedProject', None)
      if wanted:
        colony.plan['project'] = wanted
        colony.wantedProject = None
        request['answer'] = 'project changed'
        return f'{request["text"]}: yes'
      kind, level = colony.plan['project']
      colony.plan['project'] = (kind, level + 1)
      request['answer'] = 'project raised'
      return f'{request["text"]}: {kind} {level + 1}'
    if request['kind'] == 'goods':
      for freighter in self.freighters:
        if freighter['state'] == 'docked' and freighter['place'] == 'home':
          m, p = self.Spendable()
          load = (max(0.0, min(m, T.FREIGHTER_CARGO_UNITS / 2)), max(0.0, min(p, T.FREIGHTER_CARGO_UNITS / 2)))
          if sum(load) > 0:
            self.materials -= load[0]
            self.propellant -= load[1]
            self.Fly(freighter, 'home', colony.name, load)
            request['answer'] = 'convoy sent'
            return f'{request["text"]}: convoy of {load[0]:.0f}/{load[1]:.0f} sent'
      request['answer'] = 'refused'
      return f'{request["text"]}: no freighter at home'
    request['answer'] = 'refused'
    return f'{request["text"]}: refused, one colony for now'


# ── The fight, as Run.Fight plays it, without side effects ─────────────────────────────────────────────────────────
def Resolve(guard, dugIn, raider):
  """('refused' | 'held' | 'siege' | 'no defender', points the defence loses), by Run.Fight's rules."""
  counted = guard + dugIn
  if counted == 0:
    return 'no defender', 0
  if not M.Accepts(raider, counted):
    return 'refused', 0
  if guard and not M.Accepts(counted, raider):
    return 'siege', 0
  if counted >= 2 * raider:
    return 'held', min(counted, raider // 2)
  if raider >= 2 * counted:
    return 'siege', counted
  lost = min(counted, max(1, raider // 2))
  raiderLeft = max(0, raider - max(1, counted // 2))
  return ('held' if counted - lost >= raiderLeft else 'siege'), lost


def Foresee(guard, dugIn, raider):
  outcome, lost = Resolve(guard, dugIn, raider)
  if outcome == 'held' and lost == 0 or outcome == 'refused':
    return 'holds whole'
  return 'holds, at a cost' if outcome == 'held' else outcome


# ── Reports ──────────────────────────────────────────────────────────────────────────────────────────────────────
def Weeks():
  return tuple((week, (7 * week - 6, 7 * week)) for week in range(1, T.B_LAST_DAY // 7 + 1))


def PlayAll(**options):
  runs = []
  for order in M.ORDERS:
    for pattern in M.PATTERNS:
      run = RunB(pattern, order, **options)
      run.Play()
      runs.append(run)
  return runs


def Checks(upkeep=True):
  runs = PlayAll(upkeep=upkeep)
  print(f'\n== Stage B, to the end of day {T.B_LAST_DAY}: the checks ==')
  print(f'(upkeep {"on" if upkeep else "off"}; the Mine curve is {T.B_MINE_CURVE}; the colony\'s raid has strength '
        f'{T.COLONY_RAID_STRENGTH}, launched {M.Clock(M.At(*T.COLONY_RAID_LAUNCH))}; temperament steady)')

  print('\nThe charter and the founding at Marrow (D144):')
  for run in runs:
    charter = run.researched.get("Governor's charter")
    s = run.settler
    sent = M.Clock(s['sent']) if s else 'not sent'
    founded = M.Clock(run.colony.founded) if run.colony else 'not founded'
    built = next((t for t, text in run.log if text == 'Charter settler built'), None)
    print(f'  {run.pattern:6s} {run.orderName:8s}: charter {M.Clock(charter) if charter else f"not by day {T.B_LAST_DAY + 1}"}; '
          f'settler built {M.Clock(built) if built else "not built"}, sent {sent}; founded {founded}')

  print('\nTessaly beside it: the same settler, sent at the same moment (D144):')
  for run in runs:
    if run.settler is None:
      continue
    flight = T.FlightMinutes(T.COLONY_TARGETS['Tessaly'], T.SHIPS['Charter settler']['thrustG'])
    print(f'  {run.pattern:6s} {run.orderName:8s}: lands {M.Clock(run.settler["sent"] + flight)}, founded '
          f'{M.Clock(run.settler["sent"] + flight + T.FOUNDING_MINUTES)}: past day {T.B_LAST_DAY}')
    break

  print(f'\nThe colony at the end of day {T.B_LAST_DAY} (D146, D147):')
  for run in runs:
    c = run.colony
    if c is None:
      print(f'  {run.pattern:6s} {run.orderName:8s}: none')
      continue
    modules = ', '.join(f'{k} {v}' for k, v in sorted(c.modules.items()))
    first = M.Clock(c.firstMine) if c.firstMine else 'none'
    om, op = c.Output(run.MineMaterials)
    print(f'  {run.pattern:6s} {run.orderName:8s}: {modules}; {len(c.built)} levels built, first Mine {first}; '
          f'makes {om}/{op} a day; stores {c.materials:.0f}/{c.propellant:.0f}; lost above the limit '
          f'{c.wasted[0]:.0f}/{c.wasted[1]:.0f}')

  print('\nThe freighter and convoys (D148, SB.4):')
  for run in runs:
    built = next((t for t, text in run.log if text == 'Freighter built'), None)
    trips = '; '.join(f'{f}->{to} {M.Clock(left)}-{M.Clock(landed)} {m:.0f}/{p:.0f}'
                      for left, landed, f, to, m, p in run.convoys) or 'none landed'
    lost = [run.wasted[i] - (run.homeWastedAtB or [0, 0])[i] for i in (0, 1)]
    print(f'  {run.pattern:6s} {run.orderName:8s}: freighter {M.Clock(built) if built else "none"}; '
          f'home rule {"keep " + str(run.homeRule) + " days" if run.homeRule else "none"}; convoys: {trips}; '
          f'home output lost above its limit from day 8: {lost[0]:.0f}/{lost[1]:.0f}; flights paid '
          f'{getattr(run, "spentOnFlights", 0.0):.1f} propellant')

  print('\nThe governor\'s requests (D114), as decisions at a visit:')
  for run in runs:
    kinds = {}
    for r in run.requests:
      kinds.setdefault(r['kind'], []).append(r['answer'] or 'open')
    text = '; '.join(f'{k} {len(v)} ({", ".join(sorted(set(v)))})' for k, v in kinds.items()) or 'none'
    print(f'  {run.pattern:6s} {run.orderName:8s}: {text}')

  print('\nThe raids (D150):')
  for run in runs:
    harms = []
    for raid in run.raids:
      harms.append(f'{raid["name"]}: Defences {raid["wallsBefore"]} to {raid["wallsAfter"]}, guards lost '
                   f'{raid["guardsLost"]}')
    r = run.colonyRaid
    if run.colony is None or r['arrive'] is None:
      colony = 'no colony when it lands' if r['arrive'] else 'not launched'
    elif r['arrive'] < run.colony.founded:
      colony = 'lands before the founding'
    else:
      colony = f'{r["fight"]}'
      if r['sacked']:
        colony += f'; sacked {M.Clock(r["sacked"])}, {r["loot"][0]:.0f}/{r["loot"][1]:.0f} taken, output stopped a week'
      if r['askedReinforcements']:
        landed = r['reinforcementsLanded']
        colony += f'; reinforcements asked, landed {M.Clock(landed) if landed else "too late or never"}'
    print(f'  {run.pattern:6s} {run.orderName:8s}: ' + '; '.join(harms) + f'; colony: {colony}')

  print('\nVisits by week: decisions, empty visits against D158\'s ceiling of about 1 in 5, and the longest; beside it,')
  print('the classes of a visit (P-01, Classes.py), measured and not a criterion (D264):')
  for run in runs:
    visits = M.Merge(run.visits)[1:]
    cells = []
    for week, (lo, hi) in Weeks():
      these = [v for v in visits if lo <= M.DayOf(v['t']) <= hi]
      counts = [len(v['decisions']) for v in these]
      zero = sum(1 for c in counts if c == 0)
      longest = max(M.VisitMinutes(v['decisions']) for v in these)
      cells.append(f'w{week} {len(counts)} visits, mean {sum(counts) / len(counts):.1f}, empty {zero} '
                   f'(1 in {len(counts) / zero if zero else float("inf"):.1f}), most {max(counts)}, '
                   f'~{longest:.1f} min')
    print(f'  {run.pattern:6s} {run.orderName:8s}: ' + '; '.join(cells))
    rows = C.Classify(run)
    classes = [f'w{week} {C.WeekLine(rows, lo, hi)}' for week, (lo, hi) in Weeks()]
    print(f'  {"":6s} {"":8s}  classes: ' + '; '.join(classes) + f'; longest run of visits empty or offers only '
          f'{C.LongestRun(rows, "FE")}, not worth making {C.LongestRun(rows, "UFE")}')
  return runs


def Sweeps():
  """The options SB.1 leaves to the owner: the colony raid's strength (D150), the Mine curve (D153), the temperament,
  the cargo, and the home's supply rule. Each is played on the normal pattern, both orders."""
  print('\n== Stage B: the owner\'s settings, normal pattern ==')

  print('\nThe colony raid\'s strength (D150), against what the colony does:')
  for strength in (1, 2, 3):
    for temperament in T.TEMPERAMENTS:
      for order in M.ORDERS:
        run = RunB('normal', order, raidStrength=strength, temperament=temperament)
        run.Play()
        r = run.colonyRaid
        if run.colony is None or r['arrive'] is None or r['arrive'] < run.colony.founded:
          what = 'no colony when it lands'
        else:
          what = r['fight'] + (f'; sacked, {r["loot"][0]:.0f}/{r["loot"][1]:.0f} taken' if r['sacked'] else '')
        print(f'  strength {strength}, {temperament:8s} {order:8s}: {what}')

  print('\nWithout Defences and without reinforcements (D150\'s other half): the bold governor, the raid alone:')
  for strength in (1, 2, 3):
    print(f'  strength {strength}: against nothing {Resolve(0, 0, strength)[0]}; Defences 1 '
          f'{Foresee(0, 1, strength)}; one guard {Foresee(1, 0, strength)}; Defences 2 {Foresee(0, 2, strength)}; '
          f'a guard and Defences 1 {Foresee(1, 1, strength)}')

  print(f'\nThe Mine curve from day 8 (D153): home materials a day, and module levels at home, on days 14 and {T.B_LAST_DAY}:')
  for curve in T.MINE_CURVES:
    for order in M.ORDERS:
      run = RunB('normal', order, mine=curve)
      run.Play()
      day14 = run.snapshots.get(14)
      m, _ = run.RatesPerDay()
      colony = run.colony.Levels() if run.colony else 0
      print(f'  {curve:8s} {order:8s}: {m:.0f} a day at day {T.B_LAST_DAY}; home levels {day14[0] if day14 else "-"} at day 14, '
            f'{run.Levels()} at day {T.B_LAST_DAY}; colony levels {colony}')

  print('\nWhat the founding waits on: home propellant above the reserve at each day\'s first visit, from the charter, '
        'against the settler\'s send of', f'{RunB("normal", "balanced").SendCost()[1]:.1f}:')
  for order in M.ORDERS:
    run = RunB('normal', order)
    run.Play()
    charter = run.researched.get("Governor's charter")
    cells = []
    for visit in M.Merge(run.visits):
      if charter and visit['t'] >= charter and M.DayOf(visit['t']) not in {M.DayOf(c['t']) for c in cells}:
        cells.append(visit)
    text = ', '.join(f'd{M.DayOf(v["t"])} {v["propellant"] - T.COMMAND_STORE[1][1]:.0f}' for v in cells[:12])
    m, p = run.RatesPerDay()
    print(f'  {order:8s}: {text}; net propellant at day {T.B_LAST_DAY} {p:+.1f} a day')

  print('\nD154 as it stood, B to day 21 with the colony raid launched on day 19 at 10:00, for comparison:')
  for pattern in M.PATTERNS:
    for order in M.ORDERS:
      run = RunB(pattern, order, lastDay=21, raidLaunch=(19, 10))
      run.Play()
      r = run.colonyRaid
      founded = M.Clock(run.colony.founded) if run.colony else 'not founded'
      if run.colony is None or r['arrive'] is None or r['arrive'] < run.colony.founded:
        raid = 'no colony when it lands'
      else:
        raid = r['fight'] + (f'; sacked, {r["loot"][0]:.0f}/{r["loot"][1]:.0f} taken' if r['sacked'] else '')
      convoys = sum(1 for c in run.convoys)
      print(f'  {pattern:6s} {order:8s}: founded {founded}; convoys landed {convoys}; colony raid: {raid}')

  print(f'\nThe colony\'s cargo (D146): its first Mine, and its levels at day {T.B_LAST_DAY}:')
  for cargo in ((40, 16), (40, 20), (30, 16), (50, 25)):
    for order in M.ORDERS:
      run = RunB('normal', order, cargo=cargo)
      run.Play()
      c = run.colony
      text = 'none' if c is None else (f'first Mine {M.Clock(c.firstMine) if c.firstMine else "never"}, '
                                       f'{c.Levels()} levels, stores {c.materials:.0f}/{c.propellant:.0f}')
      print(f'  {cargo[0]}/{cargo[1]} {order:8s}: {text}')

  print('\nThe home\'s supply rule (D148): home output lost above the limit from day 8, with and without it:')
  for rule in (False, True):
    for order in M.ORDERS:
      run = RunB('normal', order, homeRule=rule)
      run.Play()
      lost = [run.wasted[i] - (run.homeWastedAtB or [0, 0])[i] for i in (0, 1)]
      landed = sum(1 for c in run.convoys if c[2] == 'home')
      print(f'  {"rule" if rule else "none":4s} {order:8s}: lost {lost[0]:.0f}/{lost[1]:.0f}; convoys from home {landed}')


def PrintTables():
  print('### Stage B\'s figures (chosen)\n')
  f = T.SHIPS['Freighter']
  meters = T.COLONY_TARGETS['Marrow']
  print(f'- **Freighter:** Shipyard {f["shipyard"]}, research {f["research"]}, cost {f["cost"][0]}/{f["cost"][1]}, '
        f'{M.Span(f["minutes"])}, cargo {T.FREIGHTER_CARGO_UNITS}, {f["thrustG"]} g: '
        f'{M.Span(T.FlightMinutes(meters, f["thrustG"]))} to Marrow, '
        f'{T.FlightPropellant(meters, f["thrustG"], 0):.1f} propellant a flight')
  print(f'- **Colony start:** {T.COLONY_START_MODULES}, cargo {T.COLONY_CARGO[0]}/{T.COLONY_CARGO[1]}')
  print(f'- **Plan:** {T.COLONY_PLAN}; the home\'s rule, once set: keep {T.HOME_RULE_KEEP_DAYS} days')
  print(f'- **Colony raid:** strength {T.COLONY_RAID_STRENGTH}, launched {M.Clock(M.At(*T.COLONY_RAID_LAUNCH))}, '
        f'{M.Span(T.FlightMinutes(T.RAIDER_BASE_TO_MARROW_AU * T.AU_METERS, 1.0))} at 1 g from the base')
  print(f'- **A guard to Marrow:** {M.Span(T.FlightMinutes(meters, 1.0))} at 1 g, '
        f'{T.FlightPropellant(meters, 1.0, 1):.1f} propellant')
  print(f'- **Mine curves:** ' + '; '.join(f'{k} {v}' for k, v in T.MINE_CURVES.items()))
  print()
