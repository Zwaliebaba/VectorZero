"""Tests Report.py on a fixture run folder in the format the game writes (SA.10's acceptance).

usage: python Tools/G0Report/TestReport.py

The fixture's Visits.csv is what GameAppTests' VisitLogTests writes for its scripted week: six days
of seven, the fourth missed, and the sixth's late visit past midnight. Two rows are added: one taken
five hours behind UTC on day 7, which must still count for day 7, and one after a developer control
was used, which must not count. Its Milestones.csv has D50's first session inside the first visit.
Each row's actions_taken is set by hand, since that week sends no orders: visits 3 and 6 are empty.
"""

import contextlib
import io
import shutil
import sys
import tempfile
import unittest
from pathlib import Path

HERE = Path(__file__).resolve().parent
sys.path.insert(0, str(HERE))
import Report  # noqa: E402

FIXTURE = HERE / 'Fixture'


class ReportTests(unittest.TestCase):

  def setUp(self) -> None:
    self.report = Report.Measure(FIXTURE)

  def test_returns_are_counted_by_local_day(self) -> None:
    self.assertEqual([2, 2, 1, 0, 1, 1, 2], self.report.per_day)
    self.assertEqual(6, self.report.returned)

  def test_a_visit_past_midnight_counts_for_its_start(self) -> None:
    visit = next(visit for visit in self.report.visits if visit.number == 7)
    self.assertEqual(6, visit.day)

  def test_a_change_of_time_zone_moves_no_day(self) -> None:
    # 18:00 five hours behind UTC is already the next day in the first visits' zone.
    visit = next(visit for visit in self.report.visits if visit.number == 9)
    self.assertEqual(7, visit.day)

  def test_a_run_that_stopped_counting_is_left_out(self) -> None:
    self.assertNotIn(10, [visit.number for visit in self.report.visits])
    self.assertEqual(1, self.report.left_out)

  def test_the_first_and_last_three_days_are_compared(self) -> None:
    self.assertAlmostEqual(5 / 3, self.report.first_three_mean)
    self.assertAlmostEqual(4 / 3, self.report.last_three_mean)

  def test_both_readings_of_the_median_by_day_four(self) -> None:
    self.assertEqual([840, 1260, 600, None, 900, 1800, 450], self.report.median_by_day)
    self.assertEqual(720, self.report.median_first_four)

  def test_the_first_session_is_placed_in_its_visit(self) -> None:
    self.assertEqual('+0d 00:20:00.000 Mon 19:20, in visit 1', self.report.first_session)

  def test_a_later_week_reads_its_own_days(self) -> None:
    second = Report.Measure(FIXTURE, 2)
    self.assertEqual([0] * 7, second.per_day)
    self.assertEqual(0, second.returned)
    self.assertIsNone(second.median_first_four)

  def test_empty_visits_are_those_with_no_decision(self) -> None:
    self.assertEqual(2, self.report.empty)
    self.assertEqual(0, Report.Measure(FIXTURE, 2).empty)

  def test_the_weeks_through_b_are_printed(self) -> None:
    output = io.StringIO()
    with contextlib.redirect_stdout(output):
      Report.PrintWeeks(FIXTURE)
    lines = output.getvalue().splitlines()
    self.assertEqual('   1       6 of 7       9      2', lines[2])
    self.assertEqual('   4       0 of 7       0      0', lines[5])

  def test_the_days_of_the_pause_between_builds_do_not_count(self) -> None:
    # D155: the run was saved on day 7 and lifted into B's build three weeks later. The visit after the
    # pause is dated from the day the run was saved, so it falls on day 7, not in week 4.
    with tempfile.TemporaryDirectory() as folder:
      lifted = Path(folder)
      shutil.copytree(FIXTURE, lifted, dirs_exist_ok=True)
      with open(lifted / Report.VISITS_FILE, 'a', encoding='utf-8', newline='') as visits:
        visits.write('11,+6d 01:00:00.000 Sun 20:00,+6d 01:10:00.000 Sun 20:10,600.000,0,yes,yes,yes,100,'
                     '2027-01-04T08:00:00+01:00,2027-01-04T08:10:00+01:00\n')
      with open(lifted / Report.MILESTONES_FILE, 'a', encoding='utf-8', newline='') as milestones:
        milestones.write('build-pause,+6d 00:00:00.000 Sun 19:00,'
                         'paused from 2026-12-13T19:00:00+01:00 to 2027-01-04T07:55:00+01:00\n')
      report = Report.Measure(lifted)
      self.assertEqual(7, next(visit for visit in report.visits if visit.number == 11).day)
      self.assertEqual([2, 2, 1, 0, 1, 1, 3], report.per_day)
      self.assertEqual(3, report.empty)

  def test_a_visits_file_set_aside_is_read_with_the_new_one(self) -> None:
    # The game sets an older Visits.csv aside as Visits-old.csv when its header changes, and numbers the
    # new file's visits after it (ADR-038). Here the first four visits are in the older header, with the
    # four columns it had that the game no longer writes.
    with tempfile.TemporaryDirectory() as folder:
      split = Path(folder)
      shutil.copytree(FIXTURE, split, dirs_exist_ok=True)
      lines = (FIXTURE / Report.VISITS_FILE).read_text(encoding='utf-8').splitlines()
      old = ['visit,start,end,length_seconds,entries_shown,actions_taken,expected_reports_landed,'
             'expected_opened_with_nothing_to_decide,timeline_opened_with_nothing_to_decide,'
             'wanted_this_visit,wants_next_visit,counts,delay_scale_hundredths,start_local,end_local']
      for line in lines[1:5]:
        fields = line.split(',')
        old.append(','.join([*fields[:4], '0', fields[4], '0', 'no', 'no', *fields[5:]]))
      (split / 'Visits-old.csv').write_text('\n'.join(old) + '\n', encoding='utf-8', newline='')
      (split / Report.VISITS_FILE).write_text('\n'.join([lines[0], *lines[5:]]) + '\n', encoding='utf-8', newline='')
      report = Report.Measure(split)
      self.assertEqual(self.report.per_day, report.per_day)
      self.assertEqual(self.report.median_by_day, report.median_by_day)
      self.assertEqual(self.report.empty, report.empty)
      self.assertEqual(list(range(1, 10)), [visit.number for visit in report.visits])

  def test_the_visits_header_is_the_writers(self) -> None:
    # GameAppTests' VisitLogTests pins the same header on the writer's side.
    header = (FIXTURE / Report.VISITS_FILE).read_text(encoding='utf-8').splitlines()[0]
    self.assertEqual(
      'visit,start,end,length_seconds,actions_taken,wanted_this_visit,wants_next_visit,counts,delay_scale_hundredths,'
      'start_local,end_local', header)


if __name__ == '__main__':
  unittest.main()
