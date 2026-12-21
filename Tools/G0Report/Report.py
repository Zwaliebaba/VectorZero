"""Reads G0's and G1B's measures off a run folder: the visits, the days returned, empty visits, requests, and milestones.

usage: python Tools/G0Report/Report.py <run folder> [--week N | --weeks]

It reads the run folder's Visits.csv, with any older Visits-old*.csv the game set aside when
the file's header changed, its Milestones.csv and its Choices.csv, as the game writes them (SA.10, ADR-038),
and prints, for the week asked (week 1 unless --week says otherwise):

- every visit that counts, with its day, its local date and time, its length and its actions;
- the days of the week with a visit, out of 7, as gate G0 counts returns (D116);
- the visits on each day, and the mean of the week's first three days against its last three;
- the median visit length on each day, measured and no longer a criterion (D381);
- the mean actions a visit on each day, against D376's about 20, measured and not a criterion;
- the visits in which the seat sent no decision, the empty visits of D141 and D158 (SB.12);
- beside them, and not a criterion (D264): the player's answers to "Did you want this visit?", from
  Visits.csv, and the orders sent, split by what began them, the player or a card, and counted by their kind,
  station work's own named, from Orders.csv (C-01, C-64);
- the governor's requests the seat answered, from Choices.csv: sent as drafted, altered, refused, and
  granted, the answer to an ask to found (SB.12);
- the visit D50's first session was reached in, and the day the colony was founded, which G1B asks
  for by day 28, from Milestones.csv.

With --weeks it prints instead one line for each week through B's last day, day 28 (D212): the days
returned, the visits, the empty ones, the mean actions a visit, the answers to "Did you want this visit?",
the share of orders the player began and the share a card began, and the requests answered, which is how
G1B reads weeks 2 and 3, and the day the colony was founded.

Orders.csv has a row for each order Visits.csv counts in actions_taken. An order is dated by the visit
it was sent in. A run folder without Orders.csv, or a week with fewer rows than its visits counted, as a
week logged in part before the file was written, is said to be so: the split is printed for the rows
there are, and never stands for the orders that went unlogged.

A visit belongs to the player's local date it began on, read from its own row's offset, so a visit
that runs past midnight counts for the day it started, and a change of time zone between visits does
not move a day. Day 1 is the local date of the first visit that counts. A row whose run had stopped
counting, after a developer control was used, is left out, and so is every request answered from
that visit on.

An instant of the run's clock outside the visits, as a founding can be, is dated by the last visit begun
before it: its local time is read on from that visit's start, in that visit's zone, as the run's clock
and the player's move together. So it gets the day the player's own calendar gave it, the pause between
builds left out as for a visit.

It is a development tool under Tools/: it never ships, and needs only Python 3.11.
"""

import argparse
import csv
import datetime
import re
import statistics
import sys
from dataclasses import dataclass
from pathlib import Path

VISITS_FILE = 'Visits.csv'
# An older Visits.csv the game set aside, under its own header: Visits-old.csv, Visits-old-2.csv and on.
OLD_VISITS_FILES = 'Visits-old*.csv'
MILESTONES_FILE = 'Milestones.csv'
CHOICES_FILE = 'Choices.csv'
ORDERS_FILE = 'Orders.csv'
FIRST_SESSION = 'first-session'
COLONY_FOUNDED = 'colony-founded'
BUILD_PAUSE = 'build-pause'
# The detail of the pause between stage A's build and B's (D155, SB.2).
PAUSE = re.compile(r'^paused from (\S+) to (\S+)$')
DAYS_PER_WEEK = 7
WEEKS_THROUGH_B = 4  # B runs to day 28 (D212)
# A request the seat answered, as Choices.csv names it: "request-<kind>-<answer>" (SB.12).
REQUEST = re.compile(r'^request-([a-z]+)-([a-z]+)$')
ANSWERS = ('sent', 'altered', 'refused', 'granted')
# What began an order, as Orders.csv names it (C-01): the player, or one of the cards, a hint that opened
# the sheet it was sent from among them (D280). An origin the report
# does not know is counted as a card's under its own word: only the player's own orders are the player's.
PLAYER = 'player'
CARDS = ('offer', 'request', 'report', 'hint')
# Station work's orders, as Orders.csv names their kinds (C-58 to C-63, C-66): the works moved, the foot moved, a
# run set, a look spent on a field, a batch of parts and the Array pointed at the sky.
STATION_WORK = ('set-run', 'prospect', 'move-works', 'move-foot', 'build-parts', 'point-array')
# D376's visit: about 20 actions, twice a day.
ACTIONS_A_VISIT = 20
# The player's answer to "Did you want this visit?", as Visits.csv writes it; empty when not answered.
WANTED = ('yes', 'no', '')

# A time of the run as the logs write it: "+1d 19:00:00.000 Tue 02:00".
RUN_TIME = re.compile(r'^([+-])(\d+)d (\d\d):(\d\d):(\d\d)\.(\d\d\d)')


@dataclass
class Visit:
  number: int
  start_ms: int  # the run's clock, in milliseconds from its start
  end_ms: int
  length_seconds: float
  start_local: datetime.datetime
  decisions: int  # orders the seat sent in the visit, a request for detail aside (SB.12)
  wanted: str = ''  # "Did you want this visit?": yes, no, or empty when not answered
  day: int = 0  # the day of the run's weeks, counted from the first visit's local date


@dataclass
class Report:
  week: int
  visits: list  # the week's visits that count, in order
  per_day: list  # visits on each of the week's 7 days
  returned: int  # days of the week with a visit
  first_three_mean: float
  last_three_mean: float
  median_by_day: list  # median length in seconds on each day, None for a day with no visit
  actions_by_day: list  # mean actions a visit on each day, None for a day with no visit
  empty: int  # the week's visits in which the seat sent no decision (D141, D158)
  answers: dict  # the week's requests answered, by answer, in the order of ANSWERS (SB.12)
  wanted: dict  # the week's answers to "Did you want this visit?", by WANTED (D264)
  origins: dict | None  # the week's orders logged in Orders.csv, by origin, the player first; None without the file
  kinds: dict | None  # the week's orders logged in Orders.csv, by kind, the most first; None without the file
  orders_unlogged: int  # the orders the week's visits counted that Orders.csv has no row for
  first_session: str | None  # where D50's first session fell, in words
  colony_founded: str | None  # when and where the colony was founded, and on which day, in words
  left_out: int  # rows that do not count, or carry no local time


def RunMilliseconds(_text: str) -> int:
  match = RUN_TIME.match(_text)
  if match is None:
    raise ValueError(f'not a time of the run: {_text!r}')
  sign, days, hours, minutes, seconds, milliseconds = match.groups()
  total = ((int(days) * 24 + int(hours)) * 60 + int(minutes)) * 60_000 + int(seconds) * 1000 + int(milliseconds)
  return -total if sign == '-' else total


def ReadVisits(_folder: Path) -> tuple[list, int, int | None]:
  """The visits that count and carry a local time, in order, how many rows were left out, and when the
  first visit that did not count began, after which nothing counts."""
  visits = []
  left_out = 0
  stopped_ms = None
  # Each file is read by its own header; the columns read here are in every one. The game numbers a new
  # file's visits after those set aside, so the visits are put in order by their numbers.
  for path in [*_folder.glob(OLD_VISITS_FILES), _folder / VISITS_FILE]:
    with open(path, newline='', encoding='utf-8') as file:
      for row in csv.DictReader(file):
        if row.get('counts') != 'yes' or not row.get('start_local'):
          left_out += 1
          if row.get('counts') != 'yes':
            start_ms = RunMilliseconds(row['start'])
            stopped_ms = start_ms if stopped_ms is None else min(stopped_ms, start_ms)
          continue
        visits.append(Visit(int(row['visit']), RunMilliseconds(row['start']), RunMilliseconds(row['end']),
                            float(row['length_seconds']), datetime.datetime.fromisoformat(row['start_local']),
                            int(row['actions_taken']), row.get('wanted_this_visit') or ''))
  visits.sort(key=lambda _visit: _visit.number)
  if visits:
    # Each row's own offset gives its local date: what the player's calendar said when it began.
    first = visits[0].start_local.date()
    for visit in visits:
      visit.day = (visit.start_local.date() - first).days + 1
    # The days between stage A's build and B's do not count against returns (D155): a visit after the
    # pause is dated as if the run had gone on from the day it was saved.
    pause = ReadMilestones(_folder).get(BUILD_PAUSE)
    match = PAUSE.match(pause['detail']) if pause is not None else None
    if match is not None:
      paused, resumed = (datetime.datetime.fromisoformat(text) for text in match.groups())
      skipped = (resumed.date() - paused.date()).days
      for visit in visits:
        if visit.start_local >= resumed:
          visit.day -= skipped
  return visits, left_out, stopped_ms


def ReadMilestones(_folder: Path) -> dict:
  path = _folder / MILESTONES_FILE
  if not path.exists():
    return {}
  with open(path, newline='', encoding='utf-8') as file:
    return {row['milestone']: row for row in csv.DictReader(file)}


def WhereInVisits(_at_ms: int, _visits: list) -> str:
  for visit in _visits:
    if visit.start_ms <= _at_ms <= visit.end_ms:
      return f'in visit {visit.number}'
  before = [visit for visit in _visits if visit.end_ms < _at_ms]
  return f'after visit {before[-1].number}, outside any visit' if before else 'before the first visit'


def DayAt(_at_ms: int, _visits: list) -> int | None:
  """The day of the run's weeks an instant of the run's clock fell on, read on from the last visit begun by
  then, or from the first visit for an instant before any."""
  if not _visits:
    return None
  begun = [visit for visit in _visits if visit.start_ms <= _at_ms]
  anchor = max(begun, key=lambda _visit: _visit.start_ms) if begun else _visits[0]
  local = anchor.start_local + datetime.timedelta(milliseconds=_at_ms - anchor.start_ms)
  return anchor.day + (local.date() - anchor.start_local.date()).days


def ReadAnswers(_folder: Path, _visits: list, _stopped_ms: int | None) -> list:
  """The requests the seat answered, as (day, kind, answer), but those from a visit that did not count on."""
  path = _folder / CHOICES_FILE
  if not path.exists():
    return []
  answers = []
  with open(path, newline='', encoding='utf-8') as file:
    for row in csv.DictReader(file):
      match = REQUEST.match(row.get('choice') or '')
      if match is None:
        continue
      at_ms = RunMilliseconds(row['at'])
      if _stopped_ms is not None and at_ms >= _stopped_ms:
        continue
      answers.append((DayAt(at_ms, _visits), *match.groups()))
  return answers


def ReadOrders(_folder: Path, _visits: list) -> list | None:
  """Each order of Orders.csv sent in a visit that counts, as (visit number, origin, kind); None when the run
  folder has no Orders.csv."""
  path = _folder / ORDERS_FILE
  if not path.exists():
    return None
  origins = []
  with open(path, newline='', encoding='utf-8') as file:
    for row in csv.DictReader(file):
      at_ms = RunMilliseconds(row['at'])
      visit = next((visit for visit in _visits if visit.start_ms <= at_ms <= visit.end_ms), None)
      if visit is not None:
        origins.append((visit.number, row['origin'], row['kind']))
  return origins


def Measure(_folder: Path, _week: int = 1) -> Report:
  visits, left_out, stopped_ms = ReadVisits(_folder)
  first_day = DAYS_PER_WEEK * (_week - 1) + 1
  days = range(first_day, first_day + DAYS_PER_WEEK)
  in_week = [visit for visit in visits if visit.day in days]
  per_day = [sum(1 for visit in in_week if visit.day == day) for day in days]
  median_by_day = []
  for day in days:
    lengths = [visit.length_seconds for visit in in_week if visit.day == day]
    median_by_day.append(statistics.median(lengths) if lengths else None)
  actions_by_day = []
  for day in days:
    actions = [visit.decisions for visit in in_week if visit.day == day]
    actions_by_day.append(statistics.mean(actions) if actions else None)
  answers = {answer: 0 for answer in ANSWERS}
  for day, _, answer in ReadAnswers(_folder, visits, stopped_ms):
    if day in days and answer in answers:
      answers[answer] += 1
  wanted = {answer: sum(1 for visit in in_week if visit.wanted == answer) for answer in WANTED}
  origins = None
  kinds = None
  unlogged = 0
  logged = ReadOrders(_folder, in_week)
  if logged is not None:
    origins = {origin: 0 for origin in (PLAYER, *CARDS)}
    kinds = {}
    for _, origin, kind in logged:
      origins[origin] = origins.get(origin, 0) + 1
      kinds[kind] = kinds.get(kind, 0) + 1
    kinds = dict(sorted(kinds.items(), key=lambda _item: (-_item[1], _item[0])))
    unlogged = max(0, sum(visit.decisions for visit in in_week) - len(logged))
  milestones = ReadMilestones(_folder)
  first_session = None
  milestone = milestones.get(FIRST_SESSION)
  if milestone is not None:
    first_session = f"{milestone['at']}, {WhereInVisits(RunMilliseconds(milestone['at']), visits)}"
  colony_founded = None
  milestone = milestones.get(COLONY_FOUNDED)
  if milestone is not None:
    at_ms = RunMilliseconds(milestone['at'])
    day = DayAt(at_ms, visits)
    colony_founded = (f"day {day if day is not None else '?'}, {milestone['at']}, {WhereInVisits(at_ms, visits)}: "
                      f"{milestone['detail']}")
  return Report(_week, in_week, per_day, sum(1 for count in per_day if count > 0), sum(per_day[:3]) / 3, sum(per_day[4:]) / 3,
                median_by_day, actions_by_day, sum(1 for visit in in_week if visit.decisions == 0), answers, wanted, origins, kinds,
                unlogged, first_session, colony_founded, left_out)


def Duration(_seconds: float | None) -> str:
  if _seconds is None:
    return '-'
  whole = round(_seconds)
  return f'{whole // 60} min {whole % 60:02} s'


def Share(_count: int, _total: int) -> str:
  return f'{round(100 * _count / _total)}%' if _total else '-'


def WantedLine(_report: Report) -> str:
  wanted = _report.wanted
  return (f'Did you want this visit? yes {wanted["yes"]}, no {wanted["no"]}, not answered {wanted[""]}. '
          'Measured, not a criterion (D264).')


def OriginsLine(_report: Report) -> str:
  if _report.origins is None:
    return f'Orders by what began them: not logged (no {ORDERS_FILE}).'
  origins = _report.origins
  logged = sum(origins.values())
  player = origins[PLAYER]
  cards = logged - player
  split = f'by the player {player} ({Share(player, logged)}), by a card {cards} ({Share(cards, logged)})'
  by_card = ', '.join(f'{word}s {count}' for word, count in origins.items() if word != PLAYER)
  sent = logged + _report.orders_unlogged
  if _report.orders_unlogged:
    line = f'Orders sent: {sent}, {_report.orders_unlogged} not logged in {ORDERS_FILE}; of the {logged} logged, begun {split}'
  else:
    line = f'Orders sent: {sent}. Begun {split}'
  return f'{line}: {by_card}. Measured, not a criterion (D264).'


def KindsLine(_report: Report) -> str:
  """The week's orders by kind, the most first, and station work's own by name, none left out."""
  if _report.kinds is None:
    return f'Orders by kind: not logged (no {ORDERS_FILE}).'
  kinds = _report.kinds
  every = ', '.join(f'{kind} {count}' for kind, count in kinds.items()) or 'none'
  station = ', '.join(f'{kind} {kinds.get(kind, 0)}' for kind in STATION_WORK)
  return f'Orders by kind: {every}. Station work: {station}.'


def Mean(_value: float | None) -> str:
  return '-' if _value is None else f'{_value:.1f}'


def Print(_folder: Path, _report: Report) -> None:
  first = DAYS_PER_WEEK * (_report.week - 1) + 1
  print(f'G0 report for {_folder}, week {_report.week} (days {first} to {first + DAYS_PER_WEEK - 1})')
  print(f'Rows left out (not counting, or no local time): {_report.left_out}')
  print()
  print('Visit  Day  Local start                 Length       Actions')
  for visit in _report.visits:
    print(f'{visit.number:5}  {visit.day:3}  {visit.start_local.isoformat():26}  {Duration(visit.length_seconds):11}  {visit.decisions:7}')
  print()
  print(f'Returned on {_report.returned} of {DAYS_PER_WEEK} days. G0 asks for at least 5.')
  print('Visits a day: ' + ', '.join(f'day {first + index} {count}' for index, count in enumerate(_report.per_day)))
  print(f'Mean visits a day: first three days {_report.first_three_mean:.2f}, last three days {_report.last_three_mean:.2f}')
  print('Median visit length a day, measured and not a criterion (D381): ' +
        ', '.join(f'day {first + index} {Duration(median)}' for index, median in enumerate(_report.median_by_day)))
  print('Mean actions a visit a day: ' +
        ', '.join(f'day {first + index} {Mean(mean)}' for index, mean in enumerate(_report.actions_by_day)) +
        f'. D376 sets about {ACTIONS_A_VISIT}; measured, not a criterion.')
  print(f'Empty visits, with no decision sent: {_report.empty} of {len(_report.visits)}. '
        'D158 sends B back for change above about 1 in 5 in week 2 or week 3.')
  print(WantedLine(_report))
  print(OriginsLine(_report))
  print(KindsLine(_report))
  print('Requests answered: ' + ', '.join(f'{count} {answer}' for answer, count in _report.answers.items()))
  print(f"First session (D50): {_report.first_session or 'not reached'}")
  print(f"Colony founded, which G1B asks for by day {DAYS_PER_WEEK * WEEKS_THROUGH_B}: {_report.colony_founded or 'not yet'}")


def PrintWeeks(_folder: Path) -> None:
  print(f'Weeks of {_folder}, through day {DAYS_PER_WEEK * WEEKS_THROUGH_B}')
  print('Week  Days returned  Visits  Empty  Actions  Wanted  Not wanted  Unanswered  Orders  Player  Card  Unlogged  '
        'Sent  Altered  Refused  Granted')
  for week in range(1, WEEKS_THROUGH_B + 1):
    report = Measure(_folder, week)
    answers = report.answers
    wanted = report.wanted
    if report.origins is None:
      orders, player, card, unlogged = '-', '-', '-', '-'
    else:
      logged = sum(report.origins.values())
      orders = logged + report.orders_unlogged
      player = Share(report.origins[PLAYER], logged)
      card = Share(logged - report.origins[PLAYER], logged)
      unlogged = report.orders_unlogged
    actions = Mean(statistics.mean(visit.decisions for visit in report.visits) if report.visits else None)
    print(f'{week:4}  {report.returned:6} of {DAYS_PER_WEEK}  {len(report.visits):6}  {report.empty:5}  {actions:>7}  {wanted["yes"]:6}  '
          f'{wanted["no"]:10}  {wanted[""]:10}  {orders:>6}  {player:>6}  {card:>4}  {unlogged:>8}  {answers["sent"]:4}  '
          f'{answers["altered"]:7}  {answers["refused"]:7}  {answers["granted"]:7}')
  print('G0 asks for 5 days of 7 in week 1, and G1B for 5 of 7 in weeks 2 and 3 (D116, D141).')
  print(f"Actions is the mean a visit, against D376's about {ACTIONS_A_VISIT}. Wanted, the orders and their shares are "
        'measured, not criteria (D264). Player and Card are shares of the orders '
        f'logged in {ORDERS_FILE}; "-" where there is none.')
  print(f"Colony founded, which G1B asks for by day {DAYS_PER_WEEK * WEEKS_THROUGH_B}: {report.colony_founded or 'not yet'}")


def main() -> int:
  parser = argparse.ArgumentParser(description=__doc__.splitlines()[0])
  parser.add_argument('folder', type=Path, help='the run folder, holding Visits.csv')
  parser.add_argument('--week', type=int, default=1, help='the week of the run to report, from 1')
  parser.add_argument('--weeks', action='store_true', help='one line for each week through day 28, as G1B reads them')
  arguments = parser.parse_args()
  if arguments.week < 1:
    parser.error('--week counts from 1')
  if not (arguments.folder / VISITS_FILE).exists():
    print(f'No {VISITS_FILE} in {arguments.folder}', file=sys.stderr)
    return 1
  if arguments.weeks:
    PrintWeeks(arguments.folder)
  else:
    Print(arguments.folder, Measure(arguments.folder, arguments.week))
  return 0


if __name__ == '__main__':
  sys.exit(main())
