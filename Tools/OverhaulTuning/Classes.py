"""The classes of a visit (P-01), printed beside D158's count of empty visits. Measured, never a criterion (D264).

The rule is the review's of 14 December 2026 (`Design/Reviews/2026-12-14/Evidence/Pacing/ClassVisits.py`), carried
here unchanged so that the model prints it on every run of `--stage b`. One primary class a visit, the highest that
applies:

  T  a threat answered:  an 'answer' or 'cancel' decision, a reinforcements request answered, a guard sent for one,
                         or a project request that changes the project to Defences on a sighted raid.
  N  an outcome read:    since the last visit, something news-grade landed that the player set in motion or was warned
                         of: a survey report, a founding, a raid resolved, an item of research done, the charter's
                         settler landing, reinforcements or a convoy landing. A module level or a ship finishing is
                         routine, not news.
  C  a live choice:      a standing answer, a governor's plan, a supply rule, a project or founding request answered;
                         a research pick when two or more items could be started; a build or ship ordered when some
                         other option that was affordable at the start of the visit was left unbought.
  U  upkeep:             builds, research, ships or sends with none of the above.
  F  offers only:        nothing but opportunities taken or declined.
  E  empty:              no decision, which is D158's count.

Worth making is T, N or C. The first session is its own visit and is not classed.
"""

import Model as M
import Tables as T

CLASSES = 'TNCUFE'
ALL_RESEARCH = [name for items in T.BRANCHES.values() for name in items]


def Startable(run):
  """Every item of research that could be started now, whatever the player's order."""
  out = []
  lab = run.settlements['Cradle']['modules'].get('Lab', 0)
  queued = {item['name'] for item in run.lab}
  for name in ALL_RESEARCH:
    if name in run.researched or name in queued:
      continue
    item = T.ResearchItem(name)
    if item['after'] and item['after'] not in run.researched and item['after'] not in queued:
      continue
    if lab < item['lab']:
      continue
    out.append((name, item['cost']))
  return out


def AtStart(run, options):
  """What a visit offered when the player first weighed it: the stores above the reserve, the options and the
  research that could be started. RunB records it once a visit, from its first list of options."""
  return {'spendable': run.Spendable(),
          'options': [(kind, label, cost) for _, kind, label, cost, _ in options],
          'startable': Startable(run) if len(run.lab) < T.RESEARCH_QUEUE_SLOTS else []}


def Events(run):
  """The dated things the seat hears of: (time heard, grade, text). N is news, R routine, G the governor's, S a
  sighting, Q a request."""
  light = T.LightMinutes(T.COLONY_TARGETS[run.target])
  out = []
  for t, text in run.log:
    if text.startswith('Researched') or text == 'Veil founded':
      out.append((t, 'N', text))
    elif text == f'{run.target} founded':
      out.append((t + light, 'N', text))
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
      out.append((r['arrive'] + light, 'N', 'Raid on the colony resolved'))
    if r['reinforcementsLanded'] is not None:
      out.append((r['reinforcementsLanded'] + light, 'N', 'Guard landed at the colony'))
  if run.settler is not None and run.settler['state'] in ('founding', 'founded'):
    out.append((run.settler['arrive'] + light, 'N', 'Charter settler landed'))
  if run.colony is not None:
    for t, kind, level in run.colony.built:
      out.append((t + light, 'G', f'{run.colony.name}: {kind} {level} finished (governor)'))
  for left, landed, origin, to, materials, propellant in run.convoys:
    if materials + propellant > 0:
      out.append((landed + (light if to != 'home' else 0), 'N', f'Convoy {origin}->{to} landed'))
  for request in run.requests:
    out.append((request['heard'], 'Q', f'request heard: {request["kind"]}'))
  return sorted(out)


def Classify(run):
  """Each visit, the first session folded into one, in order: its time, its primary class and every class that
  applies. The first session's primary class is S."""
  visits = M.Merge(run.visits)
  events = Events(run)
  rows = []
  previous = None
  for index, visit in enumerate(visits):
    t = visit['t']
    decisions = visit['decisions']
    first = run.atVisitStart.get(t, {'spendable': (0, 0), 'options': [], 'startable': []})
    kinds = [kind for kind, _ in decisions]
    labels = set()
    threat = any(kind in ('answer', 'cancel') for kind in kinds)
    for kind, text in decisions:
      if kind in ('request', 'send') and 'send guard ships' in text:
        threat = True
      if kind == 'request' and 'make Defences' in text:
        threat = True
    if threat:
      labels.add('T')
    news = [e for e in events if (previous is None or e[0] > previous) and e[0] <= t and e[1] == 'N']
    if news and index > 0:
      labels.add('N')
    live = []
    for kind, text in decisions:
      if kind in ('standing', 'plan', 'rule'):
        live.append(text)
      if kind == 'request' and not ('send guard ships' in text or 'make Defences' in text):
        live.append(text)
    bought = [text for kind, text in decisions if kind in ('build', 'ship', 'research')]
    materials, propellant = first['spendable']
    affordable = [label for kind, label, cost in first['options'] if cost[0] <= materials and cost[1] <= propellant]
    if bought and [label for label in affordable if label not in bought] and not threat:
      live.append('bought one affordable option over another')
    if any(kind == 'research' for kind in kinds) and len(first['startable']) >= 2:
      live.append('a pick of research')
    if live:
      labels.add('C')
    own = [kind for kind in kinds if kind != 'opportunity']
    if own and not (labels & {'T', 'C'}):
      labels.add('U')
    if kinds and not own:
      labels.add('F')
    if not kinds:
      labels.add('E')
    primary = 'S' if index == 0 else next(c for c in CLASSES if c in labels)
    rows.append({'t': t, 'primary': primary, 'labels': labels})
    previous = t
  return rows


def LongestRun(rows, classes):
  """The longest run of consecutive visits after the first session whose primary class is in classes."""
  best = count = 0
  for row in rows[1:]:
    count = count + 1 if row['primary'] in classes else 0
    best = max(best, count)
  return best


def WeekLine(rows, lo, hi):
  """A week's visits by class, from day lo to day hi: the line printed beside D158's count."""
  these = [row for row in rows[1:] if lo <= M.DayOf(row['t']) <= hi]
  counts = {c: sum(1 for row in these if row['primary'] == c) for c in CLASSES}
  worth = counts['T'] + counts['N'] + counts['C']
  share = 100 * worth / len(these) if these else 0
  return (f'T {counts["T"]} N {counts["N"]} C {counts["C"]} | U {counts["U"]} F {counts["F"]} E {counts["E"]}, '
          f'worth making {worth} ({share:.0f}%)')
