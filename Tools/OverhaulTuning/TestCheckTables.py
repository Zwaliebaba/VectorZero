"""Tests that CheckTables.py reports each fault planted in the header it reads.

usage: python3 Tools/OverhaulTuning/TestCheckTables.py

CheckTables.py holds Tables.py to CommonLogic/Tuning.h. Each case here plants one fault in a copy of the header's text
(or in a Tables.py value, restored after) and fails unless the checker reports it, by the name of what was changed,
where the untouched files do not. The untouched files are the baseline: they may disagree today, and what is asked is
that a planted fault adds to what they report, and that a constant the checker cannot read is named, never skipped.
The last case runs the checker as a command and holds its exit code to what it printed.
"""

import subprocess
import sys
import unittest
from pathlib import Path

HERE = Path(__file__).resolve().parent
sys.path.insert(0, str(HERE))
import CheckTables  # noqa: E402
import Tables  # noqa: E402

TABLES_TEXT = (HERE / 'Tables.py').read_bytes().decode('utf-8')
PROBLEM_WORDS = ('MISMATCH', 'UNREADABLE', 'STALE', 'UNACCOUNTED')


def Problems(_outcome):
  return [line for line in _outcome.lines if line.startswith(PROBLEM_WORDS)]


def Run(_texts):
  return CheckTables.Check(CheckTables.LoadHeaders(_texts), Tables, TABLES_TEXT)


def Planted(_file, _old, _new):
  """The header texts with _old replaced by _new once in _file; the text must hold _old."""
  texts = CheckTables.ReadHeaderTexts()
  if _old not in texts[_file]:
    raise RuntimeError(f'{_file} no longer holds the text this test plants next to: {_old!r}')
  texts[_file] = texts[_file].replace(_old, _new, 1)
  return texts


class CheckTablesTests(unittest.TestCase):
  @classmethod
  def setUpClass(cls):
    cls.baseline = Problems(Run(CheckTables.ReadHeaderTexts()))

  def NewProblems(self, _outcome):
    return [line for line in Problems(_outcome) if line not in self.baseline]

  def AssertReported(self, _outcome, _name):
    news = self.NewProblems(_outcome)
    self.assertTrue(any(_name in line for line in news), f'{_name} not reported; new problems: {news}')

  def test_a_changed_scalar_is_reported(self):
    outcome = Run(Planted('Tuning.h', 'START_MATERIALS = 100;', 'START_MATERIALS = 101;'))
    self.AssertReported(outcome, 'START_MATERIALS')
    self.assertTrue(any(line.startswith('MISMATCH') and 'START_MATERIALS' in line
                        for line in self.NewProblems(outcome)))

  def test_a_changed_float_is_reported(self):
    outcome = Run(Planted('Tuning.h', 'MARROW_FROM_HOLLIN_AU = 0.6;', 'MARROW_FROM_HOLLIN_AU = 0.7;'))
    self.AssertReported(outcome, 'MARROW_FROM_HOLLIN_AU')

  def test_a_changed_array_element_is_reported(self):
    outcome = Run(Planted('Tuning.h', 'COMMAND_STAFF = {6, 7, 8, 9, 10};', 'COMMAND_STAFF = {6, 7, 8, 9, 11};'))
    self.AssertReported(outcome, 'COMMAND_STAFF')

  def test_a_changed_element_of_a_two_dimensional_array_is_reported(self):
    outcome = Run(Planted('Tuning.h', '{{{80, 40}, {120, 60}', '{{{80, 40}, {120, 61}'))
    self.AssertReported(outcome, 'DEPOT_MATERIALS_STORE')

  def test_a_changed_field_of_a_struct_in_an_array_is_reported(self):
    outcome = Run(Planted('Tuning.h', 'SHIPYARD_LEVELS = {{{1, 2, 0}, {4, 2, 0}, {7, 6, 2}}}',
                          'SHIPYARD_LEVELS = {{{1, 2, 0}, {4, 3, 0}, {7, 6, 2}}}'))
    self.AssertReported(outcome, 'SHIPYARD_LEVELS')

  def test_a_changed_struct_is_reported(self):
    outcome = Run(Planted('Tuning.h', 'CHARTER_RESEARCH = {3, 16, 8, 72};', 'CHARTER_RESEARCH = {3, 16, 8, 73};'))
    self.AssertReported(outcome, 'CHARTER_RESEARCH')

  def test_a_value_in_another_header_is_reported(self):
    outcome = Run(Planted('Units.h', 'METERS_PER_AU = 149\'597\'870\'700.0;', 'METERS_PER_AU = 150\'597\'870\'700.0;'))
    self.AssertReported(outcome, 'METERS_PER_AU')

  def test_a_changed_unit_is_reported(self):
    # FOUND_BUILD_DAYS is days in the header and minutes in Tables.py: a header edited to hours' worth must differ.
    outcome = Run(Planted('Tuning.h', 'FOUND_BUILD_DAYS = 2;', 'FOUND_BUILD_DAYS = 48;'))
    self.AssertReported(outcome, 'FOUND_BUILD_DAYS')

  def test_a_removed_constant_is_unreadable_not_skipped(self):
    texts = Planted('Tuning.h', 'inline constexpr std::int64_t START_MATERIALS = 100;\r\n', '')
    outcome = Run(texts)
    unreadable = [line for line in outcome.lines if line.startswith('UNREADABLE') and 'START_MATERIALS' in line]
    self.assertTrue(unreadable, 'a constant removed from the header was not reported as unreadable')
    self.assertFalse(any(line.startswith('held') and 'START_MATERIALS' in line for line in outcome.lines))
    self.assertGreater(outcome.problems, len(self.baseline))

  def test_a_removed_array_is_unreadable_not_skipped(self):
    texts = Planted('Tuning.h', 'inline constexpr std::array<std::int32_t, 5> COMMAND_CREWS = {1, 1, 2, 2, 2};\r\n', '')
    outcome = Run(texts)
    self.assertTrue(any(line.startswith('UNREADABLE') and 'COMMAND_CREWS' in line for line in outcome.lines))

  def test_syntax_the_parser_does_not_read_is_unreadable(self):
    outcome = Run(Planted('Tuning.h', 'START_MATERIALS = 100;', 'START_MATERIALS = static_cast<std::int64_t>(100);'))
    self.assertTrue(any(line.startswith('UNREADABLE') and 'START_MATERIALS' in line for line in outcome.lines))

  def test_an_array_with_a_missing_element_is_unreadable(self):
    outcome = Run(Planted('Tuning.h', 'COMMAND_STAFF = {6, 7, 8, 9, 10};', 'COMMAND_STAFF = {6, 7, 8, 9};'))
    self.assertTrue(any(line.startswith('UNREADABLE') and 'COMMAND_STAFF' in line for line in outcome.lines))

  def test_a_commented_out_constant_is_not_read(self):
    texts = Planted('Tuning.h', 'inline constexpr std::int64_t START_MATERIALS = 100;',
                    '// inline constexpr std::int64_t START_MATERIALS = 100;')
    outcome = Run(texts)
    self.assertTrue(any(line.startswith('UNREADABLE') and 'START_MATERIALS' in line for line in outcome.lines))

  def test_a_changed_tables_value_is_reported(self):
    saved = Tables.COMMAND_STAFF
    Tables.COMMAND_STAFF = [6, 7, 8, 9, 11]
    try:
      outcome = Run(CheckTables.ReadHeaderTexts())
    finally:
      Tables.COMMAND_STAFF = saved
    self.AssertReported(outcome, 'COMMAND_STAFF')

  def test_a_tables_value_with_no_verdict_is_reported_and_a_w_name_is_not(self):
    Tables.NEW_UNJUDGED_VALUE = 1
    Tables.W_NEW_VALUE = 1
    try:
      outcome = Run(CheckTables.ReadHeaderTexts())
    finally:
      del Tables.NEW_UNJUDGED_VALUE
      del Tables.W_NEW_VALUE
    self.AssertReported(outcome, 'NEW_UNJUDGED_VALUE')
    self.assertFalse(any('W_NEW_VALUE' in line for line in Problems(outcome)))

  def test_a_known_apart_pair_that_comes_to_agree_is_reported_stale(self):
    saved = Tables.MINE_MATERIALS_PER_DAY
    Tables.MINE_MATERIALS_PER_DAY = [6, 8, 9, 10, 11, 12, 13, 14]
    try:
      outcome = Run(CheckTables.ReadHeaderTexts())
    finally:
      Tables.MINE_MATERIALS_PER_DAY = saved
    self.assertTrue(any(line.startswith('STALE') and 'stage A' in line for line in outcome.lines))

  def test_a_known_apart_reason_removed_from_the_header_is_reported_stale(self):
    outcome = Run(Planted('Tuning.h', "A's was 12, 14, 16 and 18 from level 5.", 'A longer story.'))
    self.assertTrue(any(line.startswith('STALE') and 'no longer in the file' in line for line in outcome.lines))


class ParserTests(unittest.TestCase):
  """The syntax the header uses, read by the parser alone."""

  def Value(self, _declarations, _name):
    return CheckTables.Header('Test.h', _declarations).Value(_name)

  def test_integers_with_separators_and_suffixes(self):
    self.assertEqual(self.Value('inline constexpr std::int64_t X = 1\'000\'000;', 'X'), 1000000)
    self.assertEqual(self.Value('inline constexpr std::uint64_t X = 120u;', 'X'), 120)
    self.assertEqual(self.Value('inline constexpr std::int64_t X = 5ll;', 'X'), 5)

  def test_floats(self):
    self.assertEqual(self.Value('inline constexpr double X = 1.0e5;', 'X'), 100000.0)
    self.assertEqual(self.Value('inline constexpr double X = 200\'000.0;', 'X'), 200000.0)
    self.assertIsInstance(self.Value('inline constexpr double X = 3;', 'X'), float)

  def test_expressions_and_references(self):
    text = ('inline constexpr std::int64_t A = 24;\ninline constexpr std::int64_t B = A * 60 + 1;\n'
            'inline constexpr std::int64_t C = std::int64_t{6} * (B - 1) / 4;')
    self.assertEqual(self.Value(text, 'B'), 1441)
    self.assertEqual(self.Value(text, 'C'), 2160)

  def test_arrays_one_and_two_dimensional_and_without_equals(self):
    text = 'inline constexpr std::array<std::int32_t, 3> X = {1\'000, 300, 100};'
    self.assertEqual(self.Value(text, 'X'), [1000, 300, 100])
    self.assertEqual(self.Value('inline constexpr std::array<std::int32_t, 3> X{2, 4, 7};', 'X'), [2, 4, 7])

  def test_structs_and_arrays_of_structs_with_the_double_brace(self):
    text = ('struct S\n{\n  std::int32_t a;\n  std::int64_t b;\n};\n'
            'inline constexpr S ONE = {1, 2};\n'
            'inline constexpr std::array<S, 2> TWO = {{{1, 2}, {3, 4}}};\n'
            'inline constexpr std::array<S, 2> THREE = TWO;')
    self.assertEqual(self.Value(text, 'ONE'), {'a': 1, 'b': 2})
    self.assertEqual(self.Value(text, 'THREE'), [{'a': 1, 'b': 2}, {'a': 3, 'b': 4}])

  def test_comments_and_digit_separators_do_not_confuse_each_other(self):
    text = ('/// A doc comment with a \' quote.\ninline constexpr std::int64_t X = 1\'000; // and "this"\n'
            '/* inline constexpr int X = 9; */')
    self.assertEqual(self.Value(text, 'X'), 1000)

  def test_what_it_cannot_read_raises_naming_the_constant(self):
    for init in ('static_cast<int>(1)', '0x10', 'Missing::Value', 'sizeof(int)'):
      with self.assertRaises(CheckTables.ReadError) as raised:
        self.Value(f'inline constexpr std::int64_t X = {init};', 'X')
      self.assertIn('X', str(raised.exception))
    with self.assertRaises(CheckTables.ReadError):
      self.Value('inline constexpr std::int64_t X = 1;', 'Y')


class CommandTests(unittest.TestCase):
  def test_the_exit_code_says_what_the_real_files_do(self):
    ran = subprocess.run([sys.executable, str(HERE / 'CheckTables.py')], capture_output=True, text=True, check=False)
    problems = [line for line in ran.stdout.splitlines() if line.startswith(PROBLEM_WORDS)]
    self.assertEqual(ran.returncode, 1 if problems else 0, ran.stdout + ran.stderr)
    outcome = Run(CheckTables.ReadHeaderTexts())
    self.assertEqual(ran.returncode == 0, outcome.problems == 0)
    self.assertEqual(len(problems), outcome.problems)

  def test_it_runs_from_another_working_directory(self):
    ran = subprocess.run([sys.executable, str(HERE / 'CheckTables.py')], capture_output=True, text=True, check=False,
                         cwd=str(HERE.parent.parent / 'Design'))
    self.assertIn('pairs held', ran.stdout, ran.stdout + ran.stderr)


if __name__ == '__main__':
  unittest.main()
