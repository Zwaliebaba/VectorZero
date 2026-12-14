"""Seat 2's probe: classes every visit of the pacing model, day 1 to day 28, and lists what is pending after each.

It imports a COPY of Tools/OverhaulTuning (beside this file) as a module and changes nothing in it: it subclasses
StageB.RunB to record, at each visit, what could have been bought, and after each visit what is in flight.

usage: python3 ClassVisits.py [--list] [--pattern P] [--order O] [--decline-offers] [--no-saving] [--no-idle-offers] [--governor-acts H]

The rule (one primary class a visit, the highest that applies):
  T  a threat answered:  an 'answer' or 'cancel' decision, a reinforcements request answered, a guard sent for one,
                         or a project request that changes the project to Defences on a sighted raid.
  N  an outcome read:    since the last visit, something news-grade landed that the player set in motion or was warned
                         of: a survey report, a founding, a raid resolved, an item of research done, the charter's
                         settler landing, reinforcements or a convoy landing.  A module level or a ship finishing is
                         routine (R), not news.
  C  a live choice:      a standing answer, a governor's plan, a supply rule, a project or founding request answered;
                         a research pick when two or more items could be started; a build or ship ordered when some
                         other option that was affordable at the start of the visit was left unbought.
  U  upkeep:             builds, research, ships or sends with none of the above (everything affordable was bought,
                         or the only thing that could be sent was sent).
  F  offers only:        nothing but opportunities taken or declined.
  E  empty:              no decision (D158's measure).
Worth making = T, N or C.  Not worth making = U, F or E.
"""

import argparse
import sys
from pathlib import Path

sys.path.insert(0, str(Path(__file__).resolve().parent / 'OverhaulTuning'))
import Model as M  # noqa: E402
import StageB as B  # noqa: E402
import Tables as T  # noqa: E402

DAY, HOUR = M.DAY, M.HOUR
LIGHT = B.LIGHT_HOME_COLONY['Marrow']
ALL_RESEARCH = [name for items in T.BRANCHES.values() for name in items]


# The seven items of research that nothing in the game's code reads yet (grep of ResearchItem:: outside ResearchTree).
NO_EFFECT_YET = {'Picket buoy', 'Survey drone', 'Low-thrust drive', 'Hard-burn drive', 'Running dark', 'Convoy escort',
                 'Relief standing order'}


class Probe(B.RunB):
  declineOffers = False
  noSaving = False
  asBuilt = False
  noIdleOffers = False
  governorActs = None                # hours of silence after which the governor takes its own change of project
  absent = None                      # (from, to): no visit inside it
  projectAnswer = 'raise'            # 'raise' as the model, or 'ignore': the request is refused and nothing changes

  def Play(self):
    if self.absent is None:
      return super().Play()
    lo, hi = self.absent
    original = M.Visits
    M.Visits = lambda pattern, end=M.END: [t for t in original(pattern, end) if not (lo <= t < hi)]
    try:
      return super().Play()
    finally:
      M.Visits = original

  def Answer(self, request):
    if self.projectAnswer == 'ignore' and request['kind'] == 'project' and not getattr(self.colony, 'wantedProject', None):
      request['answered'] = self.t
      request['answer'] = 'refused'
      return f'{request["text"]}: refused'
    return super().Answer(request)

  def __init__(self, *a, **k):
    super().__init__(*a, **k)
    self.probe = {}
    self._first = None

  def Govern(self):
    # The change tried: a governor whose own change of project has had no answer for governorActs hours takes it.
    colony = self.colony
    if self.governorActs is not None and getattr(colony, 'wantedProject', None):
      for request in self.requests:
        if (request['kind'] == 'project' and request['answered'] is None
            and self.t >= request['drafted'] + self.governorActs * 60):
          colony.plan['project'] = colony.wantedProject
          colony.wantedProject = None
          request['answered'] = self.t
          request['answer'] = 'taken by the governor'
          break
    return super().Govern()

  def WouldTake(self, opportunity):
    if self.declineOffers:
      return False
    return super().WouldTake(opportunity)

  def SavingForTheColony(self):
    if self.noSaving:
      return False
    return super().SavingForTheColony()

  def Startable(self):
    """Every item of research that could be started now, whatever the player's order."""
    out = []
    lab = self.settlements['Cradle']['modules'].get('Lab', 0)
    queued = {item['name'] for item in self.lab}
    for name in ALL_RESEARCH:
      if name in self.researched or name in queued:
        continue
      item = T.ResearchItem(name)
      if item['after'] and item['after'] not in self.researched and item['after'] not in queued:
        continue
      if lab < item['lab']:
        continue
      out.append((name, item['cost']))
    return out

  def Options(self, nextVisit):
    options = super().Options(nextVisit)
    if self._first is None:
      self._first = {'spendable': self.Spendable(),
                     'options': [(k, label, cost) for _, k, label, cost, _ in options],
                     'startable': self.Startable() if len(self.lab) < T.RESEARCH_QUEUE_SLOTS else []}
    return options

  def Visit(self, nextVisit):
    self._first = None
    if self.noIdleOffers:
      # The subtraction tried: an offer that can do the player no good is never drawn.  A claim does nothing in A or
      # B (OpportunityStream.cpp:278); a survey find with no research under way loses its hours (:289).
      for o in self.opportunities:
        if o['outcome'] is None and o['arrive'] <= self.t and (
            o['kind'] == 'Body worth claiming' or (o['kind'] == 'Survey find' and not self.lab)):
          o['outcome'] = 'not offered'
    decisions, blocked = super().Visit(nextVisit)
    self.probe[self.t] = self._first or {'spendable': self.Spendable(), 'options': [], 'startable': []}
    return decisions, blocked

  def InFlight(self):
    def Grade(what):
      if what.startswith('research '):
        return 'R' if self.asBuilt and what[len('research '):] in NO_EFFECT_YET else 'N'
      return 'N' if what.startswith(('Survey ship', 'Settler founding', 'Raid', 'Raider')) else 'R'
    items = [(end, what, Grade(what)) for end, what in super().InFlight()]
    s = self.settler
    if s is not None and s['state'] in ('flying', 'founding'):
      if s['state'] == 'flying':
        items.append((s['arrive'] + LIGHT, 'Charter settler lands at Marrow', 'N'))
      items.append((s['founds'] + LIGHT, 'Marrow founded', 'N'))
    for f in self.freighters:
      if f['state'] == 'flying' and sum(f['load']) > 0:
        items.append((f['arrive'] + (LIGHT if f['to'] != 'home' else 0), f'Convoy {f["from"]}->{f["to"]} lands', 'N'))
    for at in self.reinforcing:
      items.append((at + LIGHT, 'Guard lands at Marrow', 'N'))
    r = self.colonyRaid
    if self.colony is not None and r['launch'] is not None and r['fight'] is None and r['seen'] + LIGHT <= self.t:
      items.append((r['arrive'] + LIGHT, 'Raid reaches Marrow', 'N'))
    if self.colony is not None:
      for item in self.colony.queue:
        if item['end'] is not None:
          items.append((item['end'] + LIGHT, f'Marrow: {item["kind"]} {item["level"]} (governor)', 'G'))
    return sorted(items)


def Events(run):
  """Dated things the seat hears of: (time heard, grade, text). Grade N is news, R routine, S a sighting, Q a request."""
  out = []
  for t, text in run.log:
    if text.startswith('Researched'):
      hollow = Probe.asBuilt and text[len('Researched '):] in NO_EFFECT_YET
      out.append((t, 'R' if hollow else 'N', text))
    elif text == 'Veil founded':
      out.append((t, 'N', text))
    elif text == 'Marrow founded':
      out.append((t + LIGHT, 'N', text))
    elif text.startswith('Survey ship at Veil'):
      out.append((run.surveyed['Veil'], 'N', 'Veil surveyed'))
    elif text == 'Survey ship at Marrow':
      out.append((run.surveyed['Marrow'], 'N', 'Marrow surveyed'))
    elif 'now raises' in text:
      continue
    else:
      out.append((t, 'R', text))
  for raid in run.raids:
    if raid['seen'] is not None:
      out.append((raid['seen'], 'S', f'{raid["name"]} sighted'))
    if raid['fight'] is not None:
      out.append((raid['arrive'], 'N', f'{raid["name"]} resolved'))
  r = run.colonyRaid
  if run.colony is not None and r['launch'] is not None:
    if r['fight'] is not None and r['arrive'] >= run.colony.founded:
      out.append((r['arrive'] + LIGHT, 'N', 'Raid on Marrow resolved'))
    if r['reinforcementsLanded'] is not None:
      out.append((r['reinforcementsLanded'] + LIGHT, 'N', 'Guard landed at Marrow'))
  if run.settler is not None and run.settler['state'] in ('founding', 'founded'):
    out.append((run.settler['arrive'] + LIGHT, 'N', 'Charter settler landed at Marrow'))
  if run.colony is not None:
    for t, kind, level in run.colony.built:
      out.append((t + LIGHT, 'G', f'Marrow: {kind} {level} finished (governor)'))
  for left, landed, f, to, m, p in run.convoys:
    if m + p > 0:
      out.append((landed + (LIGHT if to != 'home' else 0), 'N', f'Convoy {f}->{to} landed'))
  for q in run.requests:
    out.append((q['heard'], 'Q', f'request heard: {q["kind"]}'))
  return sorted(out)


def Classify(run):
  """One record a visit (the first session folded into one), in order."""
  visits = M.Merge(run.visits)
  events = Events(run)
  rows = []
  previous = None
  for index, v in enumerate(visits):
    t = v['t']
    d = v['decisions']
    first = run.probe.get(t, {'spendable': (0, 0), 'options': [], 'startable': []})
    kinds = [k for k, _ in d]
    labels = set()
    # T
    threat = any(k in ('answer', 'cancel') for k in kinds)
    for k, text in d:
      if k == 'request' and ('send guard ships' in text or 'make Defences' in text):
        threat = True
      if k == 'send' and 'send guard ships' in text:
        threat = True
    if threat:
      labels.add('T')
    # N
    landed = [e for e in events if (previous is None or e[0] > previous) and e[0] <= t]
    news = [e for e in landed if e[1] == 'N']
    routine = [e for e in landed if e[1] in ('R', 'G')]
    if news and index > 0:
      labels.add('N')
    # C
    live = []
    for k, text in d:
      if k in ('standing', 'plan', 'rule'):
        live.append(text)
      if k == 'request' and not ('send guard ships' in text or 'make Defences' in text):
        live.append(text)
    bought = [text for k, text in d if k in ('build', 'ship', 'research')]
    sm, sp = first['spendable']
    affordable = [label for k, label, cost in first['options'] if cost[0] <= sm and cost[1] <= sp]
    unbought = [label for label in affordable if label not in bought]
    if bought and unbought and not threat:
      live.append(f'bought {bought[0]} over {unbought[0]}')
    startable = [name for name, cost in first['startable'] if not (Probe.asBuilt and name in NO_EFFECT_YET)]
    if any(k == 'research' for k in kinds) and len(startable) >= 2:
      live.append(f'research pick among {len(startable)}')
    if live:
      labels.add('C')
    own = [k for k in kinds if k != 'opportunity']
    if own and not (labels & {'T', 'C'}):
      labels.add('U')
    if kinds and not own:
      labels.add('F')
    if not kinds:
      labels.add('E')
    if index == 0:
      primary = 'S'
    else:
      primary = next(c for c in 'TNCUFE' if c in labels)
    pending = [item for item in v['inFlight'] if item[0] > t]
    pendingNews = [item for item in pending if item[2] == 'N']
    saving = bool(not own and affordable)
    rows.append({'t': t, 'primary': primary, 'labels': labels, 'decisions': d, 'news': news, 'routine': routine,
                 'pending': pending, 'pendingNews': pendingNews, 'blocked': v['blocked'], 'live': live,
                 'saving': saving, 'stores': (v['materials'], v['propellant']), 'own': own, 'next': v['next']})
    previous = t
  return rows


def Week(t):
  return (M.DayOf(t) - 1) // 7 + 1


def LongestRun(rows, bad):
  """The longest run of consecutive visits whose primary class is in bad: (count, first, last)."""
  best = (0, None, None)
  count, start = 0, None
  for row in rows[1:]:
    if row['primary'] in bad:
      if count == 0:
        start = row['t']
      count += 1
      if count > best[0]:
        best = (count, start, row['t'])
    else:
      count = 0
  return best


def Report(run, rows, listing):
  name = f'{run.pattern:6s} {run.orderName:8s}'
  later = rows[1:]
  print(f'\n== {name} ==')
  for week in (1, 2, 3, 4):
    these = [r for r in later if Week(r['t']) == week]
    counts = {c: sum(1 for r in these if r['primary'] == c) for c in 'TNCUFE'}
    worth = counts['T'] + counts['N'] + counts['C']
    selfStarted = sum(1 for r in these if 'C' in r['labels'])
    zero = sum(1 for r in these if 'E' in r['labels'])
    print(f'  week {week}: {len(these):3d} visits: T {counts["T"]:2d}  N {counts["N"]:2d}  C {counts["C"]:2d} | '
          f'U {counts["U"]:2d}  F {counts["F"]:2d}  E {counts["E"]:2d} | worth making {worth:3d} '
          f'({100 * worth / len(these):3.0f}%), D158 empty {zero:2d} (1 in '
          f'{len(these) / zero if zero else float("inf"):.1f}); with a live choice {selfStarted}; '
          f'ending with no news pending {sum(1 for r in these if not r["pendingNews"])}')
  count, a, b = LongestRun(rows, 'UFE')
  print(f'  longest run of visits not worth making: {count}, {M.Clock(a)} to {M.Clock(b)} '
        f'({(b - a) / DAY:.1f} days)' if count else '  no run')
  count, a, b = LongestRun(rows, 'FE')
  print(f'  longest run of visits empty or offers only: {count}, {M.Clock(a)} to {M.Clock(b)} '
        f'({(b - a) / DAY:.1f} days)' if count else '  no run')
  # The longest wait with nothing news-grade pending, in clock time, over visit ends.
  best = (0, None, None)
  start = None
  for r in later:
    if not r['pendingNews']:
      if start is None:
        start = r['t']
      if r['next'] - start > best[0]:
        best = (r['next'] - start, start, r['next'])
    else:
      start = None
  if best[1] is not None:
    print(f'  longest stretch of visits ending with no news pending: {M.Clock(best[1])} to {M.Clock(best[2])} '
          f'({best[0] / DAY:.1f} days)')
  # What "next news" would name at each visit's end: the soonest thing due on the home rail (the governor's builds
  # are heard in the daily summary, not on the rail, and are left out).
  nothing = routineFirst = newsFirst = farNews = 0
  for r in later:
    rail = [item for item in r['pending'] if item[2] != 'G']
    if not rail:
      nothing += 1
    elif rail[0][2] == 'N':
      newsFirst += 1
    else:
      routineFirst += 1
    if not r['pendingNews'] or r['pendingNews'][0][0] - r['t'] > DAY:
      farNews += 1
  gaps = sorted((r['pendingNews'][0][0] - r['t']) / HOUR for r in later if r['pendingNews'])
  print(f'  "next news" at a visit\'s end names: news {newsFirst}, a routine level or ship {routineFirst}, nothing '
        f'{nothing}, of {len(later)}; the next news-grade landing is over 24 h off or absent at {farNews}; '
        f'median wait for it {gaps[len(gaps) // 2]:.0f} h, longest {gaps[-1]:.0f} h')
  undated = sum(1 for r in later if any(not b.endswith('nothing may be built') for b in r['blocked']))
  capped = sum(1 for r in later if r['blocked'] and all(b.endswith('nothing may be built') for b in r['blocked']))
  print(f'  visits that end wanting something with no date (waiting on goods): {undated}; with nothing left to build '
        f'at home: {capped}')
  if listing:
    for r in rows:
      d = '; '.join(text for _, text in r['decisions']) or '-'
      news = '; '.join(f'{M.Clock(t)} {text}' for t, _, text in r['news']) or '-'
      routine = len(r['routine'])
      pend = '; '.join(f'{M.Clock(t)} {what}' for t, what, g in r['pending'][:8]) or 'nothing'
      more = f' (+{len(r["pending"]) - 8} more)' if len(r['pending']) > 8 else ''
      wants = f' | wants, undated: {", ".join(r["blocked"][:4])}' if r['blocked'] else ''
      print(f'  {M.Clock(r["t"])} [{r["primary"]}] {"".join(sorted(r["labels"])):4s} did: {d}')
      print(f'            read: {news} (+{routine} routine) | waiting for: {pend}{more}{wants}')


def Firsts(run, rows):
  """The day each verb and each kind of news first arrives in this run."""
  verbs, news = {}, {}

  def Verb(key, t):
    verbs.setdefault(key, t)

  for r in rows:
    for k, text in r['decisions']:
      if k == 'build':
        Verb('build a module', r['t'])
        if text.startswith('Veil'):
          Verb('build at a second base', r['t'])
        if 'Defences' in text:
          Verb('raise the Shield', r['t'])
        if 'Depot' in text:
          Verb('build a Depot', r['t'])
      elif k == 'ship':
        Verb(f'order a ship: {text}', r['t'])
      elif k == 'research':
        Verb('pick research', r['t'])
      elif k == 'send':
        Verb('send a ship' if 'guard' not in text else 'send a guard to the colony', r['t'])
        if 'Charter settler' in text:
          Verb('found a far colony', r['t'])
      elif k == 'standing':
        Verb('set a standing answer', r['t'])
      elif k == 'answer':
        Verb('answer a threat', r['t'])
      elif k == 'opportunity':
        Verb('take or decline an offer', r['t'])
      elif k == 'cancel':
        Verb('cancel a build', r['t'])
      elif k == 'plan':
        Verb("set a governor's plan and temperament", r['t'])
      elif k == 'rule':
        Verb('set a supply rule', r['t'])
      elif k == 'request':
        if 'new project' in text:
          Verb('answer a request: project', r['t'])
        elif 'found' in text:
          Verb('answer a request: founding', r['t'])
        elif 'guard' in text:
          Verb('answer a request: reinforcements', r['t'])
        elif 'Defences' in text:
          Verb('answer a request: change of project', r['t'])
        else:
          Verb('answer a request: goods', r['t'])
  for t, grade, text in Events(run):
    if grade == 'N':
      key = ('research done' if text.startswith('Researched') and 'charter' not in text else
             'the charter done' if 'charter' in text else text)
      news.setdefault(key, t)
    elif grade == 'S':
      news.setdefault(text, t)
    elif grade == 'Q':
      news.setdefault("a governor's request", t)
    elif grade == 'R':
      news.setdefault('a level or a ship finished', t)
  return verbs, news


def Offers(run, rows):
  """The stream as this run met it: by kind, taken and declined, and how many answers were dictated."""
  kinds = {}
  for o in run.opportunities:
    if o['outcome'] in ('taken', 'declined'):
      k = kinds.setdefault(o['kind'], {'taken': 0, 'declined': 0})
      k[o['outcome']] += 1
  total = sum(v['taken'] + v['declined'] for v in kinds.values())
  text = '; '.join(f'{kind} {v["taken"]}/{v["declined"]}' for kind, v in kinds.items())
  print(f'  offers decided {total} (taken/declined): {text}')
  free = sum(v['taken'] + v['declined'] for kind, v in kinds.items() if kind in ('Survey find', 'Body worth claiming'))
  print(f'  of them with no trade in them (a free survey find, a 1-material claim): {free} '
        f'({100 * free / total:.0f}%)')
  # Survey finds after research ended: an offer that can do nothing.
  ended = max(run.researched.values()) if len(run.researched) == len(ALL_RESEARCH) else None
  if ended is not None:
    dead = sum(1 for o in run.opportunities if o['kind'] == 'Survey find' and o['seen'] is not None and o['seen'] > ended)
    print(f'  survey finds met after the last research was done ({M.Clock(ended)}): {dead}')


def Main():
  parser = argparse.ArgumentParser()
  parser.add_argument('--list', action='store_true')
  parser.add_argument('--pattern', choices=list(M.PATTERNS))
  parser.add_argument('--order', choices=list(M.ORDERS))
  parser.add_argument('--decline-offers', action='store_true')
  parser.add_argument('--no-saving', action='store_true')
  parser.add_argument('--as-built', action='store_true', help='research the code gives no effect to is not news')
  parser.add_argument('--no-idle-offers', action='store_true', help='claims, and survey finds with no research, are not offered')
  parser.add_argument('--governor-acts', type=float, help='hours of silence after which the governor takes its own change of project')
  parser.add_argument('--absent', help='no visits from day A 00:00 to day B 00:00, as A,B')
  parser.add_argument('--project', choices=['raise', 'ignore'], default='raise')
  parser.add_argument('--firsts', action='store_true')
  parser.add_argument('--offers', action='store_true')
  a = parser.parse_args()
  Probe.declineOffers = a.decline_offers
  Probe.noSaving = a.no_saving
  Probe.asBuilt = a.as_built
  Probe.noIdleOffers = a.no_idle_offers
  Probe.governorActs = a.governor_acts
  Probe.projectAnswer = a.project
  if a.absent:
    lo, hi = (float(x) for x in a.absent.split(','))
    Probe.absent = (int((lo - 1) * DAY), int((hi - 1) * DAY))
  totals = {}
  for order in M.ORDERS:
    for pattern in M.PATTERNS:
      if a.pattern not in (None, pattern) or a.order not in (None, order):
        continue
      run = Probe(pattern, order)
      run.Play()
      rows = Classify(run)
      Report(run, rows, a.list)
      founded = M.Clock(run.colony.founded) if run.colony else 'not founded'
      c = run.colony
      r = run.colonyRaid
      print(f'  founded {founded}; home levels {run.Levels()}; colony levels '
            f'{c.Levels() if c else 0}; research done {len(run.researched)}, last '
            f'{M.Clock(max(run.researched.values()))}; home lost above the limit {run.wasted[0]:.0f}/{run.wasted[1]:.0f}; '
            f'stores at the end {run.materials:.0f}/{run.propellant:.0f} of {run.Store()[0][0]}/{run.Store()[1][0]}')
      print('  raids: ' + '; '.join(f'{x["name"]}: {x["fight"]}' for x in run.raids)
            + f'; colony: {r["fight"]}' + (f'; sacked {M.Clock(r["sacked"])}' if r['sacked'] else ''))
      for week in (1, 2, 3, 4):
        t = totals.setdefault((pattern, week), {c: 0 for c in 'TNCUFEz'})
        for row in rows[1:]:
          if Week(row['t']) == week:
            t[row['primary']] += 1
            t['z'] += 'E' in row['labels']
      if a.offers:
        Offers(run, rows)
      if a.firsts:
        verbs, news = Firsts(run, rows)
        print('  verbs, first used:')
        for key, t in sorted(verbs.items(), key=lambda kv: kv[1]):
          print(f'    {M.Clock(t)}  {key}')
        print('  news, first heard:')
        for key, t in sorted(news.items(), key=lambda kv: kv[1]):
          print(f'    {M.Clock(t)}  {key}')
  print('\n== Both orders together: visits by class, and worth making against D158\'s empty ==')
  for (pattern, week), t in totals.items():
    n = sum(t[c] for c in 'TNCUFE')
    worth = t['T'] + t['N'] + t['C']
    print(f'  {pattern:6s} week {week}: {n:3d} visits: T {t["T"]:2d} N {t["N"]:2d} C {t["C"]:2d} U {t["U"]:2d} F {t["F"]:2d} '
          f'E {t["E"]:2d}; worth making {100 * worth / n:3.0f}%; not worth {100 * (n - worth) / n:3.0f}%; '
          f'D158 empty {100 * t["z"] / n:3.0f}%')
  return 0


if __name__ == '__main__':
  sys.exit(Main())
