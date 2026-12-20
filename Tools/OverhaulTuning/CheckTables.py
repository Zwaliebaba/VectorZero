"""Holds the pacing model's tables to the game's tuning header.

usage: python3 Tools/OverhaulTuning/CheckTables.py

`Tables.py` plays the first playable on paper, and its values were copied by hand from `CommonLogic/Tuning.h`.
Nothing else says that the two still agree, so this does. It reads the header as text, extracts each constant the
tables name below (scalars, brace-initialised arrays of one or two dimensions, the structs and arrays of structs the
header uses, integer and floating literals with digit separators and simple suffixes, and the constant expressions the
header holds: `+ - * /`, parentheses, a reference to another constant, and a scalar brace cast such as
`std::int64_t{6}`), and compares it with the table's value, pair by pair, from PAIRS. A constant that a pair names
and the parser cannot read is a failure naming it, never a skipped pair.

Units: Tables.py holds times in minutes and rates per day in whole units. Each pair brings the header's value into the
table's unit with an explicit conversion, written beside it.

Exit 0 when every pair holds, 1 otherwise. A pair listed in KNOWN_APART differs for a reason the files state, quoted
there; it is checked to still differ and to still carry its quote, so the entry cannot go stale unseen. What the header
does not hold is listed in NO_COUNTERPART and PARTLY_UNCHECKED, printed at the end of every run. Every value in
Tables.py (but the `W_` ones, station work's proposed figures) must appear in a pair, in KNOWN_APART or in those two
tables, so that a new value cannot slip in unchecked.

Other headers than Tuning.h are read where the value lives there (Units.h, Valen.h), and a pair says so by writing
`Units.h:NAME`.
"""

import ast
import math
import re
import sys
from pathlib import Path

HERE = Path(__file__).resolve().parent
ROOT = HERE.parent.parent
sys.path.insert(0, str(HERE))
import Tables  # noqa: E402

HEADER_FILES = ('Tuning.h', 'Units.h', 'Valen.h')
DEFAULT_HEADER = 'Tuning.h'
INT_TYPES = {'int', 'long', 'unsigned', 'std::size_t', 'std::int8_t', 'std::int16_t', 'std::int32_t', 'std::int64_t',
             'std::uint8_t', 'std::uint16_t', 'std::uint32_t', 'std::uint64_t'}
FLOAT_TYPES = {'double', 'float'}
RELATIVE_TOLERANCE = 1e-9


class ReadError(Exception):
  """A constant the parser cannot read, or that the header does not hold."""


# ── Reading the header ───────────────────────────────────────────────────────────────────────────────────────────


def StripComments(_text):
  """The text with every comment and string literal blanked, newlines kept so that line numbers stay true. A `'` after
  an alphanumeric character is a digit separator, not the start of a character literal."""
  out = []
  i = 0
  size = len(_text)
  while i < size:
    c = _text[i]
    pair = _text[i:i + 2]
    if pair == '//':
      while i < size and _text[i] != '\n':
        out.append(' ')
        i += 1
    elif pair == '/*':
      end = _text.find('*/', i + 2)
      end = size if end < 0 else end + 2
      out.extend('\n' if ch == '\n' else ' ' for ch in _text[i:end])
      i = end
    elif c == '"' or (c == "'" and not (i > 0 and _text[i - 1].isalnum())):
      quote = c
      out.append(' ')
      i += 1
      while i < size and _text[i] != quote:
        if _text[i] == '\\':
          out.append(' ')
          i += 1
        out.append('\n' if i < size and _text[i] == '\n' else ' ')
        i += 1
      out.append(' ')
      i += 1
    else:
      out.append(c)
      i += 1
  return ''.join(out)


TOKEN = re.compile(r"\s*(?:(?P<number>\d[\d']*(?:\.[\d']*)?(?:[eE][+-]?\d+)?[uUlLfF]*)"
                   r"|(?P<ident>[A-Za-z_]\w*(?:::[A-Za-z_]\w*)*)"
                   r"|(?P<punct>[{}(),*/+\-]))")
DECLARATION = re.compile(r"\binline\s+constexpr\s+(?P<type>[\w:]+(?:\s*<[^<>;=]*>)?)\s+(?P<name>\w+)\s*(?=[={])")
STRUCT = re.compile(r"\bstruct\s+(?P<name>\w+)\s*\{(?P<body>[^{}]*)\}\s*;")
FIELD = re.compile(r"\s*(?P<type>[\w:]+)\s+(?P<name>\w+)\s*(?:=[^;]*)?;")
ARRAY_TYPE = re.compile(r"(?:std::)?array\s*<\s*(?P<element>[^,]+?)\s*,\s*(?P<count>\d+)\s*>")


def Tokenize(_text):
  tokens = []
  pos = 0
  while _text[pos:].strip():
    match = TOKEN.match(_text, pos)
    if not match:
      raise ReadError(f"unsupported syntax near '{_text[pos:pos + 24].strip()}'")
    kind = match.lastgroup
    tokens.append((kind, match.group(kind)))
    pos = match.end()
  return tokens


def NumberValue(_text):
  body = _text.replace("'", "")
  stripped = body.rstrip('uUlLfF')
  suffix = body[len(stripped):]
  isFloat = any(c in stripped for c in '.eE') or 'f' in suffix.lower()
  return float(stripped) if isFloat else int(stripped)


def TruncatedDivision(_a, _b):
  if _b == 0:
    raise ReadError('division by zero')
  if isinstance(_a, int) and isinstance(_b, int):
    quotient = abs(_a) // abs(_b)
    return quotient if (_a < 0) == (_b < 0) else -quotient
  return _a / _b


class Header:
  """One header, read as text: its constants by name, evaluated on demand."""

  def __init__(self, _fileName, _text):
    self.fileName = _fileName
    self.rawText = _text
    self.text = StripComments(_text)
    self.declarations = {}
    self.structs = {}
    self.cache = {}
    self.inProgress = set()
    self._Scan()

  def _Scan(self):
    for match in STRUCT.finditer(self.text):
      fields = [(f.group('type'), f.group('name')) for f in FIELD.finditer(match.group('body'))]
      self.structs[match.group('name')] = fields
    for match in DECLARATION.finditer(self.text):
      start = match.end()
      depth = 0
      end = None
      for i in range(start, len(self.text)):
        c = self.text[i]
        if c in '{(':
          depth += 1
        elif c in '})':
          depth -= 1
        elif c == ';' and depth == 0:
          end = i
          break
      raw = None if end is None else self.text[start:end].strip()
      if raw is not None and raw.startswith('='):
        raw = raw[1:].strip()
      line = self.text.count('\n', 0, match.start('name')) + 1
      self.declarations[match.group('name')] = (match.group('type'), raw, line)

  def Line(self, _name):
    return self.declarations[_name][2]

  def Value(self, _name):
    if _name in self.cache:
      return self.cache[_name]
    if _name not in self.declarations:
      raise ReadError(f'{self.fileName} holds no constant {_name}')
    typeName, raw, line = self.declarations[_name]
    if raw is None:
      raise ReadError(f'{self.fileName}:{line} {_name} has no terminating semicolon')
    if _name in self.inProgress:
      raise ReadError(f'{self.fileName}:{line} {_name} refers to itself')
    self.inProgress.add(_name)
    try:
      value = self._Convert(typeName, self._Parse(raw), _name)
    except ReadError as error:
      raise ReadError(f'{self.fileName}:{line} {_name}: {error}') from None
    finally:
      self.inProgress.discard(_name)
    self.cache[_name] = value
    return value

  # The conversion to the declared type: integers stay integers, doubles become floats, a struct becomes a dict of its
  # fields, std::array<T, N> a list of N converted elements (the double braces of an array of structs are unwrapped).
  def _Convert(self, _type, _value, _name):
    array = ARRAY_TYPE.fullmatch(_type.strip())
    if array:
      count = int(array.group('count'))
      if isinstance(_value, list) and len(_value) == 1 and count != 1 and isinstance(_value[0], list):
        _value = _value[0]
      if not isinstance(_value, list) or len(_value) != count:
        raise ReadError(f'a std::array of {count} needs {count} elements')
      return [self._Convert(array.group('element'), item, _name) for item in _value]
    if _type in self.structs:
      if isinstance(_value, dict):
        return _value
      fields = self.structs[_type]
      if not isinstance(_value, list) or len(_value) != len(fields):
        raise ReadError(f'{_type} has {len(fields)} fields and the initialiser does not give them all')
      return {name: self._Convert(fieldType, item, _name) for (fieldType, name), item in zip(fields, _value)}
    if _type in INT_TYPES:
      if isinstance(_value, float) or isinstance(_value, (list, dict)):
        raise ReadError(f'{_type} is initialised from something that is not an integer')
      return _value
    if _type in FLOAT_TYPES:
      if isinstance(_value, (list, dict)):
        raise ReadError(f'{_type} is initialised from a list')
      return float(_value)
    raise ReadError(f'the type {_type} is not one the parser reads')

  def _Parse(self, _raw):
    tokens = Tokenize(_raw)
    position = 0

    def Peek():
      return tokens[position] if position < len(tokens) else (None, None)

    def Take(_expected=None):
      nonlocal position
      token = Peek()
      if token[0] is None or (_expected is not None and token[1] != _expected):
        raise ReadError(f"expected '{_expected}' in '{_raw}'")
      position += 1
      return token

    def Init():
      if Peek()[1] == '{':
        Take('{')
        items = []
        while Peek()[1] != '}':
          items.append(Init())
          if Peek()[1] == ',':
            Take(',')
          elif Peek()[1] != '}':
            raise ReadError(f"expected ',' or '}}' in '{_raw}'")
        Take('}')
        return items
      return Additive()

    def Additive():
      value = Multiplicative()
      while Peek()[1] in ('+', '-'):
        operator = Take()[1]
        right = Multiplicative()
        value = value + right if operator == '+' else value - right
      return value

    def Multiplicative():
      value = Unary()
      while Peek()[1] in ('*', '/'):
        operator = Take()[1]
        right = Unary()
        value = value * right if operator == '*' else TruncatedDivision(value, right)
      return value

    def Unary():
      if Peek()[1] == '-':
        Take('-')
        return -Unary()
      if Peek()[1] == '+':
        Take('+')
        return Unary()
      return Primary()

    def Primary():
      kind, text = Peek()
      if kind == 'number':
        Take()
        return NumberValue(text)
      if text == '(':
        Take('(')
        value = Additive()
        Take(')')
        return value
      if kind == 'ident':
        Take()
        if Peek()[1] == '{':
          if text not in INT_TYPES and text not in FLOAT_TYPES:
            raise ReadError(f'{text}{{...}} is not a scalar cast the parser reads')
          Take('{')
          inner = Additive()
          Take('}')
          if text in FLOAT_TYPES:
            return float(inner)
          if isinstance(inner, float) and inner != int(inner):
            raise ReadError(f'{text}{{{inner}}} narrows')
          return int(inner)
        return self.Value(text)
      raise ReadError(f"unexpected '{text}' in '{_raw}'")

    value = Init()
    if position != len(tokens):
      raise ReadError(f"unexpected '{tokens[position][1]}' after the initialiser in '{_raw}'")
    return value


def ReadHeaderTexts():
  return {name: (ROOT / 'CommonLogic' / name).read_bytes().decode('utf-8') for name in HEADER_FILES}


def LoadHeaders(_texts):
  return {name: Header(name, text) for name, text in _texts.items()}


def Lookup(_headers, _name):
  """(file, constant) -> value, line. `NAME` is Tuning.h's; `Units.h:NAME` is another header's."""
  fileName, _, constant = _name.rpartition(':')
  fileName = fileName or DEFAULT_HEADER
  if fileName not in _headers:
    raise ReadError(f'{fileName} is not a header this checker reads')
  header = _headers[fileName]
  return header.Value(constant), header.Line(constant) if constant in header.declarations else 0, fileName, constant


# ── The tables' side ─────────────────────────────────────────────────────────────────────────────────────────────


class TablesIndex:
  """Where each of Tables.py's names, and each key of its dicts, is written, for the lines a report quotes."""

  def __init__(self, _text):
    self.names = {}
    self.keys = {}
    for node in ast.parse(_text).body:
      if not isinstance(node, ast.Assign):
        continue
      for target in node.targets:
        if isinstance(target, ast.Name):
          self.names.setdefault(target.id, node.lineno)
          if isinstance(node.value, ast.Dict):
            for key in node.value.keys:
              if isinstance(key, ast.Constant):
                self.keys.setdefault((target.id, key.value), key.lineno)
          if isinstance(node.value, (ast.List, ast.Tuple)):
            for index, element in enumerate(node.value.elts):
              self.keys.setdefault((target.id, index), element.lineno)
        elif isinstance(target, ast.Subscript) and isinstance(target.value, ast.Name):
          if isinstance(target.slice, ast.Constant):
            self.keys.setdefault((target.value.id, target.slice.value), node.lineno)

  def Lines(self, _expression):
    found = []
    for match in re.finditer(r"\bT\.(\w+)(?:\[('[^']*'|\"[^\"]*\"|\d+)\])?", _expression):
      name, key = match.group(1), match.group(2)
      line = None
      if key is not None:
        parsed = int(key) if key.isdigit() else key[1:-1]
        line = self.keys.get((name, parsed))
      line = line or self.names.get(name)
      if line and (name, line) not in found:
        found.append((name, line))
    return found


def TableNames(_expression):
  return set(re.findall(r"\bT\.(\w+)", _expression))


# ── The pairs ────────────────────────────────────────────────────────────────────────────────────────────────────


def Rows(_values, *_fields):
  """The fields of each struct of a header array, as tuples."""
  return [tuple(item[field] for field in _fields) for item in _values]


def Pair(_what, _expression, _names, _convert=None):
  return (_what, _expression, (_names,) if isinstance(_names, str) else tuple(_names), _convert)


# The header's own tables of module levels, by the module's name in Tables.py.
MODULE_LEVELS = {'Command': 'COMMAND_LEVELS', 'Mine': 'MINE_LEVELS', 'Ice works': 'ICE_WORKS_LEVELS',
                 'Depot': 'DEPOT_LEVELS', 'Habitat': 'HABITAT_LEVELS', 'Lab': 'LAB_LEVELS',
                 'Shipyard': 'SHIPYARD_LEVELS', 'Array': 'ARRAY_LEVELS', 'Defences': 'DEFENSES_LEVELS',
                 'Dock': 'DOCK_LEVELS'}
# The header's ShipTuning constants, by the ship's name in Tables.py.
SHIP_CONSTANTS = {'Survey ship': 'SURVEY_SHIP', 'Settler': 'SETTLER_SHIP', 'Guard ship': 'GUARD_SHIP',
                  'Freighter': 'FREIGHTER_SHIP'}
# The header's OPPORTUNITY_KINDS are in the order of OpportunityKind; Tables.py's OPPORTUNITIES in the same order.
OPPORTUNITY_NAMES = ['Survey find', "Trader's offer, propellant", "Trader's offer, materials", 'Derelict',
                     'Body worth claiming']


def ModulePairs():
  pairs = []
  for module, constant in MODULE_LEVELS.items():
    access = f'T.MODULES[{module!r}]'
    pairs.append(Pair(f'{module}: the step of each level', f'{access}.steps', constant,
                      lambda _v: [level['step'] for level in _v]))
    pairs.append(Pair(f'{module}: the cost of each level (materials, propellant), from the curve and the shares',
                      f'[{access}.Cost(l) for l in range(1, {access}.maxLevel + 1)]', constant,
                      lambda _v: Rows(_v, 'costMaterials', 'costPropellant')))
  return pairs


def ShipPairs():
  pairs = []
  for ship, constant in SHIP_CONSTANTS.items():
    access = f'T.SHIPS[{ship!r}]'
    pairs.append(Pair(f'{ship}: Shipyard level, cost, build minutes, strength, thrust in g',
                      f"({access}['shipyard'], {access}['cost'], {access}['minutes'], {access}['strength'], "
                      f"{access}['thrustG'])", constant,
                      # milli-g to g
                      lambda _s: (_s['shipyardLevel'], (_s['costMaterials'], _s['costPropellant']), _s['buildMinutes'],
                                  _s['strengthPoints'], _s['thrustMilliG'] / 1000)))
  return pairs


def OpportunityPairs():
  pairs = []
  for index, kind in enumerate(OPPORTUNITY_NAMES):
    access = f'T.OPPORTUNITIES[{kind!r}]'
    pairs.append(Pair(f'Opportunity {index + 1}, {kind}: share, expiry hours, cost, gain, research hours',
                      f"({access}['share'], {access}['expiryHours'], {access}['cost'], {access}['gain'], "
                      f"{access}['researchHours'])", 'OPPORTUNITY_KINDS',
                      lambda _v, _i=index: (_v[_i]['shareTenths'], _v[_i]['expiryHours'],
                                            (_v[_i]['costMaterials'], _v[_i]['costPropellant']),
                                            (_v[_i]['gainMaterials'], _v[_i]['gainPropellant']),
                                            _v[_i]['researchHours'])))
  return pairs


# (what it is, expression over Tables as T, the header's constant name(s), conversion into Tables' unit).
# The conversion takes the header's values, in the order of the names, and returns what the table would hold.
PAIRS = [
  # The curve (D95). The header holds the steps' times, and each level's cost; the cost units of a step are inputs.
  Pair('Curve: build minutes of each step', 'T.STEP_MINUTES', 'BUILD_STEP_MINUTES'),
  Pair('Curve: number of steps', 'T.CURVE_STEPS', 'BUILD_STEP_MINUTES', lambda _v: len(_v)),
  *ModulePairs(),
  # Staffing (D98): the header holds the divisor, Tables.py the rounded-up function.
  Pair('Staff a module needs at levels 1 to 8 (one per MODULE_LEVELS_PER_STAFF levels, rounded up)',
       '[T.StaffFor(l) for l in range(1, 9)]', 'MODULE_LEVELS_PER_STAFF',
       lambda _per: [-(-level // _per) for level in range(1, 9)]),
  Pair('Command level the Dock needs', "T.MODULES['Dock'].commandLevel", 'DOCK_COMMAND_LEVEL'),
  Pair('Defences level from which research gates it', "T.MODULES['Defences'].researchFrom",
       'DEFENSES_LEVEL_NEEDING_DUG_IN_DEFENSES'),
  Pair('Array level that needs Deep array', 'T.ARRAY_LEVEL_NEEDING_DEEP_ARRAY', 'ARRAY_LEVEL_NEEDING_DEEP_ARRAY'),
  Pair('Shipyard level that Freighter opens', "T.SHIPS['Freighter']['shipyard']", 'SHIPYARD_LEVEL_NEEDING_FREIGHTER'),
  # What each level gives: the game's Mine is stage B's choice (D214), not stage A's curve (see KNOWN_APART).
  Pair("Mine: materials a day at each level (stage B's choice of curve)", 'T.MINE_CURVES[T.B_MINE_CURVE]',
       'MINE_MATERIALS_PER_DAY'),
  Pair('Ice works: propellant a day at each level', 'T.ICE_WORKS_PROPELLANT_PER_DAY', 'ICE_WORKS_PROPELLANT_PER_DAY'),
  # Command.
  Pair('Command: build sites on Cradle at each level', 'T.COMMAND_SITES_CRADLE', 'COMMAND_SITES'),
  Pair('Command: sites an outpost has fewer than Cradle (Veil)', 'T.VEIL_FEWER_SITES', 'OUTPOST_FEWER_SITES'),
  Pair("Command: highest level of an outpost's (Veil's) Command", 'T.VEIL_COMMAND_MAX_LEVEL',
       'OUTPOST_COMMAND_HIGHEST_LEVEL'),
  Pair('Command: staff housed at each level', 'T.COMMAND_STAFF', 'COMMAND_STAFF'),
  Pair('Command: build-queue slots at each level', 'T.COMMAND_QUEUE_SLOTS', 'COMMAND_QUEUE_SLOTS'),
  Pair('Command: crews (builds at once) at each level', 'T.COMMAND_CREWS', 'COMMAND_CREWS'),
  Pair('Levels a module may stand above its Command', 'T.MODULE_LEVELS_ABOVE_COMMAND', 'MODULE_LEVELS_ABOVE_COMMAND'),
  Pair('Command berths', 'T.COMMAND_BERTHS', 'COMMAND_BERTHS'),
  Pair('Dock berths at each level', 'T.DOCK_BERTHS', 'DOCK_BERTHS'),
  # Stores: Tables.py holds ((limit, reserve) of materials, (limit, reserve) of propellant), in whole units.
  Pair("Command's store: (limit, reserve) of materials, then of propellant", 'T.COMMAND_STORE',
       ['COMMAND_MATERIALS_STORE', 'COMMAND_PROPELLANT_STORE'],
       lambda _m, _p: ((_m['limit'], _m['reserve']), (_p['limit'], _p['reserve']))),
  Pair("Depot stores at each level: ((limit, reserve) of materials, then of propellant)", 'T.DEPOT_STORE',
       ['DEPOT_MATERIALS_STORE', 'DEPOT_PROPELLANT_STORE'],
       lambda _m, _p: [((m['limit'], m['reserve']), (p['limit'], p['reserve'])) for m, p in zip(_m, _p)]),
  Pair('Habitat: staff housed at each level', 'T.HABITAT_STAFF', 'HABITAT_STAFF'),
  # Sensors. Command's sensor is Pale Harbor's class (Tables.py says so); the Array's second level is the Home array's
  # low and coasting reach in Arden (Tables.py says so), its hard burn is the model's own (see PARTLY_UNCHECKED).
  Pair("Command's sensor: (hard burn AU, low burn AU, coasting km), Pale Harbor's class", 'T.COMMAND_SENSOR',
       ['PALE_HARBOR_HARD_BURN_REACH_AU', 'PALE_HARBOR_LOW_BURN_REACH_AU', 'PALE_HARBOR_COASTING_REACH_KILOMETERS'],
       lambda _h, _l, _c: (_h, _l, _c)),
  Pair("Array brightness 2: low burn AU and coasting km, the Home array's in Arden", 'T.ARRAY_REACH[1][1:]',
       ['HOME_ARRAY_LOW_BURN_REACH_AU', 'HOME_ARRAY_COASTING_REACH_KILOMETERS'], lambda _l, _c: (_l, _c)),
  Pair('Defences: dug-in points at each level', 'T.DEFENCES_DUG_IN_POINTS', 'DEFENSES_DUG_IN_POINTS'),
  Pair("Defences level 1's dug-in points is section 13's DUG_IN_POINTS", 'T.DEFENCES_DUG_IN_POINTS[0]',
       'DUG_IN_POINTS'),
  # Research (D108). Tables.py holds minutes; the header holds hours.
  Pair('Lab level each research tier needs', '[T.LAB_TIER_LEVEL[t] for t in (1, 2, 3, 4)]', 'RESEARCH_TIERS',
       lambda _v: [tier['labLevel'] for tier in _v]),
  Pair('Research tiers: ((materials, propellant), minutes)', '[T.RESEARCH_TIER[t] for t in (1, 2, 3, 4)]',
       'RESEARCH_TIERS',
       # hours to minutes
       lambda _v: [((t['costMaterials'], t['costPropellant']), t['hours'] * 60) for t in _v]),
  Pair("The governor's charter: ((materials, propellant), minutes)", 'T.CHARTER', 'CHARTER_RESEARCH',
       # hours to minutes
       lambda _c: ((_c['costMaterials'], _c['costPropellant']), _c['hours'] * 60)),
  Pair("The governor's charter: the Lab level it needs", "T.ResearchItem(\"Governor's charter\")['lab']",
       'CHARTER_RESEARCH', lambda _c: _c['labLevel']),
  Pair('Research queue slots', 'T.RESEARCH_QUEUE_SLOTS', 'RESEARCH_QUEUE_SLOTS'),
  Pair('Shipyard queue slots', 'T.SHIPYARD_QUEUE_SLOTS', 'SHIPYARD_QUEUE_SLOTS'),
  # Ships.
  *ShipPairs(),
  Pair('A founding takes (minutes)', 'T.FOUNDING_MINUTES', 'FOUND_BUILD_DAYS',
       # days to minutes
       lambda _d: _d * 24 * 60),
  Pair('Freighter cargo (materials and propellant together)', 'T.FREIGHTER_CARGO_UNITS', 'CONVOY_LOAD_UNITS'),
  Pair('Propellant: delta-v one unit per point of strength buys (m/s)', 'T.PROPELLANT_UNIT_DELTA_V_METERS_PER_SECOND',
       'PROPELLANT_UNIT_DELTA_V_METERS_PER_SECOND'),
  Pair("A colony's settler carries (materials, propellant)", 'T.COLONY_CARGO',
       ['COLONY_CARGO_MATERIALS', 'COLONY_CARGO_PROPELLANT'], lambda _m, _p: (_m, _p)),
  # The layout and the physics. Metres here, kilometres in the header; the header's own METERS_PER_KILOMETER is used.
  Pair('Cradle to Veil in conjunction (km)', 'T.CRADLE_VEIL_KILOMETERS', 'CRADLE_VEIL_KILOMETERS'),
  Pair('Marrow from Hollin (AU)', 'T.MARROW_FROM_HOLLIN_AU', 'MARROW_FROM_HOLLIN_AU'),
  Pair("The raiders' base from Hollin (AU)", 'T.RAIDER_BASE_FROM_HOLLIN_AU', 'RAIDER_BASE_FROM_HOLLIN_AU'),
  Pair('Tessaly from Hollin (AU)', 'T.TESSALY_FROM_HOLLIN_AU', 'TESSALY_FROM_HOLLIN_AU'),
  Pair("Hollin's orbit round Valen (AU)", 'T.HOLLIN_FROM_VALEN_AU', 'HOLLIN_ORBIT_RADIUS_AU'),
  Pair("Cradle's orbit round Hollin (m)", 'T.CRADLE_ORBIT_METERS',
       ['CRADLE_ORBIT_KILOMETERS', 'Units.h:METERS_PER_KILOMETER'], lambda _km, _m: _km * _m),
  Pair("Veil's orbit round Hollin (m)", 'T.VEIL_ORBIT_METERS',
       ['VEIL_ORBIT_KILOMETERS', 'Units.h:METERS_PER_KILOMETER'], lambda _km, _m: _km * _m),
  Pair('Where Cradle and Veil start on their orbits (radians)', 'T.MOONS_START_PHASE', 'MOONS_START_PHASE_DEGREES',
       # degrees to radians
       lambda _d: math.radians(_d)),
  Pair("Hollin's gravitational parameter (m^3/s^2), from Valen.h", 'T.HOLLIN_GRAVITATIONAL_PARAMETER',
       'Valen.h:HOLLIN_GRAVITATIONAL_PARAMETER_CUBIC_METERS_PER_SECOND_SQUARED'),
  Pair('One AU (m), from Units.h', 'T.AU_METERS', 'Units.h:METERS_PER_AU'),
  # Station work's ground and power (C-58, ADR-086): the W_ figures the build holds. Thousandths and tenths to
  # Tables' fractions and units.
  Pair('Ground: fields on the disc', 'T.W_FIELDS', 'GROUND_FIELDS'),
  Pair('Ground: the least spacing of two fields (radii)', 'T.W_FIELD_SPACING', 'GROUND_FIELD_SPACING_THOUSANDTHS',
       lambda _v: _v / 1000),
  Pair("Ground: a field's mean richness, drawn between", 'T.W_RICHNESS_MEANS', 'GROUND_RICHNESS_MEAN_THOUSANDTHS',
       lambda _v: tuple(value / 1000 for value in _v)),
  Pair("Ground: the rim's gain (D391)", 'T.W_RIM_GAIN', 'GROUND_RIM_GAIN_THOUSANDTHS', lambda _v: _v / 1000),
  Pair('Ground: the drift either way about the mean', 'T.W_DRIFT_REACH', 'GROUND_DRIFT_REACH_THOUSANDTHS',
       lambda _v: _v / 1000),
  Pair("Ground: the drift's period in days, drawn between", 'T.W_DRIFT_PERIOD_DAYS', 'GROUND_DRIFT_PERIOD_DAYS',
       lambda _v: tuple(_v)),
  Pair('Ground: thinning a day at a full-rate run', 'T.W_THIN_PER_DAY', 'GROUND_THIN_PER_DAY_THOUSANDTHS',
       lambda _v: _v / 1000),
  Pair('Ground: recovery a day at rest', 'T.W_RECOVER_PER_DAY', 'GROUND_RECOVER_PER_DAY_THOUSANDTHS',
       lambda _v: _v / 1000),
  Pair('Ground: the most a field thins (D391)', 'T.W_THIN_MOST', 'GROUND_THIN_MOST_THOUSANDTHS', lambda _v: _v / 1000),
  Pair("Ground: the step's minutes", 'T.W_GROUND_STEP_MINUTES', 'GROUND_STEP_MINUTES'),
  Pair("Ground: a works' move, in minutes", 'T.W_MOVE_MINUTES', 'WORKS_MOVE_MINUTES'),
  Pair("Power by Command's level", 'T.W_POWER', 'POWER_BY_COMMAND_TENTHS', lambda _v: [value / 10 for value in _v]),
  Pair('Power a works draws at the foot', 'T.W_POWER_AT_THE_FOOT', 'POWER_AT_THE_FOOT_TENTHS', lambda _v: _v / 10),
  Pair('Power a works draws for each radius from the foot', 'T.W_POWER_PER_RADIUS', 'POWER_PER_RADIUS_TENTHS',
       lambda _v: _v / 10),
  Pair("The foot's move: (materials, propellant)", 'T.W_FOOT_COST', ['FOOT_MOVE_MATERIALS', 'FOOT_MOVE_PROPELLANT'],
       lambda _m, _p: (_m, _p)),
  Pair("The foot's move, in minutes", 'T.W_FOOT_MINUTES', 'FOOT_MOVE_MINUTES'),
  # The runs (C-59): their lengths and the share of a level's rate a works makes on each.
  Pair('Runs: the length of each, in minutes', '[run[1] for run in T.W_RUNS]', 'RUN_MINUTES', lambda _v: list(_v)),
  Pair("Runs: the share of a level's rate on each", '[run[2] for run in T.W_RUNS]', 'RUN_RATE_THOUSANDTHS',
       lambda _v: [value / 1000 for value in _v]),
  # The looks (C-60): what the Array earns, holds and starts with, and a reading's words at Array 1.
  Pair("Looks a day by the Array's level", 'T.W_LOOKS_PER_DAY', 'LOOKS_PER_DAY', lambda _v: list(_v)),
  Pair('Looks the Array holds, in days', 'T.W_LOOKS_HELD_DAYS', 'LOOKS_HELD_DAY_THOUSANDTHS', lambda _v: _v / 1000),
  Pair("Looks a new Array starts with, in days", 'T.W_LOOKS_AT_FIRST_DAYS', 'LOOKS_AT_FIRST_DAY_THOUSANDTHS',
       lambda _v: _v / 1000),
  Pair("A reading's words at Array 1: (below, word, taken for)", 'T.W_READING_WORDS',
       ['READING_WORD_BELOW_THOUSANDTHS', 'READING_WORD_TAKEN_FOR_THOUSANDTHS'],
       lambda _b, _t: tuple(zip([value / 1000 for value in _b] + [math.inf], ('poor', 'fair', 'rich'),
                                [value / 1000 for value in _t]))),
  # Parts (C-66): the level from which a module needs them, a batch's size by the Shipyard's level, a part's cost and
  # a batch's minutes. Defences need none and no ship does (W_PARTS_NOT_FOR, W_PARTS_PER_SHIP), as PartsFor has it.
  Pair('Parts: the level from which a module needs them', 'T.W_PARTS_FROM_LEVEL', 'PARTS_FROM_LEVEL'),
  Pair("Parts: a batch's size by the Shipyard's level", 'T.W_PARTS_BATCH', 'PARTS_BATCH', lambda _v: list(_v)),
  Pair('Parts: what a part costs (materials, propellant)', 'T.W_PARTS_COST_PER_PART',
       ['PARTS_MATERIALS_PER_PART', 'PARTS_PROPELLANT_PER_PART'], lambda _m, _p: (_m, _p)),
  Pair("Parts: a batch's minutes", 'T.W_PARTS_BATCH_MINUTES', 'PARTS_BATCH_MINUTES'),
  Pair('The speed of light (m/s), from Units.h', 'T.LIGHT_METERS_PER_SECOND',
       'Units.h:SPEED_OF_LIGHT_METERS_PER_SECOND'),
  # The start.
  Pair('Start: the levels of Command, Mine and Ice works', 'T.START_MODULES',
       ['START_COMMAND_LEVEL', 'START_MINE_LEVEL', 'START_ICE_WORKS_LEVEL'],
       lambda _c, _m, _i: {'Command': _c, 'Mine': _m, 'Ice works': _i}),
  Pair('Start: (materials, propellant) in store', 'T.START_STORES', ['START_MATERIALS', 'START_PROPELLANT'],
       lambda _m, _p: (_m, _p)),
  Pair("Propellant a settlement's industry uses a day", 'T.SETTLEMENT_PROPELLANT_USE_PER_DAY',
       'OUTPOST_PROPELLANT_USE_PER_DAY'),
  # The scripted raids: ((day, hour), strength).
  Pair("The day-3 scout raid: ((launch day, hour), strength)", '(T.RAIDS[0][1], T.RAIDS[0][2])',
       ['SCOUT_LAUNCH_DAY', 'SCOUT_LAUNCH_HOUR', 'SCOUT_STRENGTH_POINTS'], lambda _d, _h, _s: ((_d, _h), _s)),
  Pair('The week-2 raid: ((launch day, hour), strength)', '(T.RAIDS[1][1], T.RAIDS[1][2])',
       ['WEEK_TWO_RAID_LAUNCH_DAY', 'WEEK_TWO_RAID_LAUNCH_HOUR', 'WEEK_TWO_RAID_STRENGTH_POINTS'],
       lambda _d, _h, _s: ((_d, _h), _s)),
  Pair("B's raid on the colony: ((launch day, hour), strength)", '(T.COLONY_RAID_LAUNCH, T.COLONY_RAID_STRENGTH)',
       ['COLONY_RAID_LAUNCH_DAY', 'COLONY_RAID_LAUNCH_HOUR', 'COLONY_RAID_STRENGTH_POINTS'],
       lambda _d, _h, _s: ((_d, _h), _s)),
  # Opportunities.
  Pair('Opportunities: minutes between two', 'T.OPPORTUNITY_EVERY_MINUTES', 'OPPORTUNITY_EVERY_MINUTES'),
  Pair('Opportunities: jitter either way (minutes)', 'T.OPPORTUNITY_JITTER_MINUTES', 'OPPORTUNITY_JITTER_MINUTES'),
  Pair('Opportunities: the generator seed', 'T.OPPORTUNITY_SEED', 'OPPORTUNITY_SEED'),
  *OpportunityPairs(),
  # Stage B. The header counts days elapsed since the start, Tables.py counts the day by its number from 1.
  Pair("Stage B's start (days from the run's start; the table's day number less one)", 'T.B_START_DAY - 1',
       'STAGE_B_FROM_DAYS'),
  Pair("The colony plan's project level (Mine 3)", "T.COLONY_PLAN['project'][1]", 'COLONY_PLAN_PROJECT_LEVEL'),
  Pair("The colony plan's keep (days)", "T.COLONY_PLAN['keepDays']", 'COLONY_PLAN_KEEP_DAYS'),
  Pair('The governor looks every (minutes)', 'T.GOVERNOR_LOOKS_EVERY_MINUTES', 'GOVERNOR_LOOKS_EVERY_MINUTES'),
  Pair("The supply rule's choices of keep (days)", 'T.SUPPLY_KEEP_DAYS_CHOICES', 'SUPPLY_KEEP_DAYS_CHOICES'),
  Pair("An outpost's siege clock (hours)", 'T.OUTPOST_SIEGE_CLOCK_HOURS', 'OUTPOST_SIEGE_CLOCK_HOURS'),
  Pair('A sack stops output for (days)', 'T.SACK_OUTPUT_STOP_DAYS', 'SACK_OUTPUT_STOP_DAYS'),
]

# Pairs that differ for a reason the files themselves state: (what, expression, names, conversion, why, quotes), where
# quotes are (file, text) that must still be found, in that file, with comment markers and line breaks read as spaces.
# A pair is not put here for mismatching: it needs a sentence in a file that says why the two differ.
KNOWN_APART = [
  (*Pair("Mine: materials a day, stage A's curve", 'T.MINE_MATERIALS_PER_DAY', 'MINE_MATERIALS_PER_DAY'),
   "The game holds stage B's choice (D214's flatter curve), the one the pair above holds it to; the stage-A curve "
   "the model keeps beside it ends 12, 14, 16, 18.",
   [('Tuning.h', "The Mine's is D214's flatter curve, set on SB.1's run for B's build and the whole game (D153, D242): "
                 "A's was 12, 14, 16 and 18 from level 5."),
    ('Tables.py', "'A': MINE_MATERIALS_PER_DAY, # stage A's, unchanged")]),
  (*Pair('One g (m/s^2), from Units.h', 'T.G_METERS_PER_SECOND_SQUARED',
         'Units.h:ACCELERATION_PER_G_METERS_PER_SECOND_SQUARED'),
   "The game flies at 9.81 by the design's own definition; the model's printed figures, which the design quotes, were "
   "made at 9.80665 and move by a minute in a week's flight when it changes. The owner's to settle, with a reprint.",
   [('Units.h', 'Not the standard 9.80665: every journey time and propellant figure in section 12 of the plan is '
                'worked out with 9.81.'),
    ('Tables.py', 'The model keeps the standard 9.80665 that its printed figures were made with')]),
]

# Tables.py values the header does not hold: the model's own, or held by a rule in code rather than a constant.
NO_COUNTERPART = {
  'MINUTES_PER_HOUR': 'a unit; the conversions above use the 60 and 24 they stand for',
  'MINUTES_PER_DAY': 'a unit; the conversions above use the 60 and 24 they stand for',
  'CURVE_FIRST_STEP_MINUTES': "an input of STEP_MINUTES, which is held to the header's BUILD_STEP_MINUTES",
  'CURVE_TIME_RATIO': "an input of STEP_MINUTES, which is held to the header's BUILD_STEP_MINUTES",
  'CURVE_COST_RATIO': "an input of STEP_COST_UNITS; the header holds each level's cost, which the Cost pairs hold",
  'CURVE_COST_UNITS_AT_STEP_ONE': "an input of STEP_COST_UNITS; the header holds each level's cost",
  'STEP_COST_UNITS': "the cost units of a step: the header holds each level's cost only, checked through Cost()",
  'ACCEPTED_ODDS': 'held as the enum AcceptedOdds::ThreeToTwo (Fight.h:21, 26), which this parser does not read',
  'BRANCHES': 'the research items by branch: names, not numbers; not looked up in ResearchTree.cpp',
  'UPKEEP_PROPELLANT_TENTHS_PER_POINT_PER_DAY': 'no constant in CommonLogic/ or GameLogic/ (grep: upkeep)',
  'RAIDER_THRUST_G': 'only a comment says the raiders fly at 1 g; the game has no constant of it',
  'CHARGED_POINTS_FOR_A_HULL_OF_NO_STRENGTH': "the model's own rule (D215): Flight.cpp:327 charges strength 0 nothing",
  'COLONY_TARGETS': 'derived from MARROW_FROM_HOLLIN_AU and TESSALY_FROM_HOLLIN_AU, which are held',
  'RAIDER_BASE_TO_MARROW_AU': 'a measured figure noted for the model (D193); not a game constant',
  'COLONY_START_MODULES': "the colony's start is a comment (Command 1 only); START_*_LEVEL are the home base's",
  'HOME_RULE_KEEP_DAYS': "the model's guess for a home's rule (D148); no constant",
  'TEMPERAMENTS': 'the enum Temperament (Temperament.h:13), names only',
  'SACK_SHARE_ABOVE_RESERVE': 'half, written in code (Universe.cpp, "half of what it holds above its reserve"), '
                              'no constant',
  'B_LAST_DAY': "the model's own horizon (D212); nothing in the game ends a run there",
}

# Tables.py values that are partly held: what part is not, and why.
PARTLY_UNCHECKED = [
  ('ARRAY_REACH', 'all but brightness 2 low burn and coasting', "the game gives the Array no reach yet (Module.h:33: "
                                                                  "'what it gives comes later in stage A'); the "
                                                                  "model's own, and its hard burn of 40 AU is not "
                                                                  "the Home array's 10"),
  ('MODULES', 'staffed, homeOnly, research, materialsShare and propellantShare',
   "the model's flags and the shares its costs are made from; the costs they make are held, level by level"),
  ('COLONY_PLAN', "'dial' and 'sendTo'", 'words of the governor plan, not numbers; not looked up in GovernorPlan.h'),
  ('SHIPS', "'research' of each ship and the copy 'Charter settler'", 'names, and a copy of Settler'),
  ('RAIDS', 'the raid names', 'labels'),
]


# ── Checking ─────────────────────────────────────────────────────────────────────────────────────────────────────


def Same(_a, _b):
  if isinstance(_a, dict) or isinstance(_b, dict):
    return (isinstance(_a, dict) and isinstance(_b, dict) and _a.keys() == _b.keys()
            and all(Same(_a[k], _b[k]) for k in _a))
  if isinstance(_a, (list, tuple)) and isinstance(_b, (list, tuple)):
    return len(_a) == len(_b) and all(Same(x, y) for x, y in zip(_a, _b))
  if isinstance(_a, (int, float)) and isinstance(_b, (int, float)):
    if isinstance(_a, float) or isinstance(_b, float):
      return math.isclose(_a, _b, rel_tol=RELATIVE_TOLERANCE, abs_tol=0.0)
    return _a == _b
  return _a == _b


def Show(_value):
  text = repr(_value)
  return text if len(text) <= 110 else text[:107] + '...'


def Normalize(_text):
  """A header's or a table's text with comment markers and line breaks read as single spaces."""
  return ' '.join(re.sub(r'(?m)^\s*(?://+|#)', ' ', _text).split())


class Outcome:
  def __init__(self):
    self.lines = []
    self.held = 0
    self.problems = 0
    self.known = 0

  def Say(self, _line):
    self.lines.append(_line)

  def Problem(self, _line):
    self.problems += 1
    self.lines.append(_line)


def Evaluate(_pair, _headers, _tables, _index):
  """(tableValue, headerValue, tableWhere, headerWhere) for a pair, or a ReadError naming what could not be read."""
  _, expression, names, convert = _pair
  try:
    tableValue = eval(expression, {'T': _tables, 'math': math})
  except Exception as error:
    raise ReadError(f'Tables.py: {expression} cannot be read ({type(error).__name__}: {error})') from None
  values = []
  where = []
  for name in names:
    value, line, fileName, constant = Lookup(_headers, name)
    values.append(value)
    where.append(f'{fileName}:{line} {constant}')
  try:
    headerValue = convert(*values) if convert else values[0]
  except Exception as error:
    raise ReadError(f"{', '.join(names)}: the conversion failed ({type(error).__name__}: {error})") from None
  tableWhere = ', '.join(f'Tables.py:{line} {name}' for name, line in _index.Lines(expression)) or 'Tables.py'
  return tableValue, headerValue, tableWhere, ', '.join(where)


def Check(_headers, _tables, _tablesText):
  """Holds every pair, and returns the Outcome. `_headers` is LoadHeaders' result, `_tables` the Tables module."""
  outcome = Outcome()
  index = TablesIndex(_tablesText)
  for pair in PAIRS:
    what = pair[0]
    try:
      tableValue, headerValue, tableWhere, headerWhere = Evaluate(pair, _headers, _tables, index)
    except ReadError as error:
      outcome.Problem(f'UNREADABLE {what}: {error}')
      continue
    if Same(tableValue, headerValue):
      outcome.held += 1
      outcome.Say(f'held       {what}  [{tableWhere}; {headerWhere}]')
    else:
      outcome.Problem(f'MISMATCH   {what}: {tableWhere} = {Show(tableValue)}  but  {headerWhere} = {Show(headerValue)}')
  texts = {fileName: header.rawText for fileName, header in _headers.items()}
  texts['Tables.py'] = _tablesText
  for what, expression, names, convert, why, quotes in KNOWN_APART:
    try:
      tableValue, headerValue, tableWhere, headerWhere = Evaluate((what, expression, names, convert), _headers, _tables,
                                                                  index)
    except ReadError as error:
      outcome.Problem(f'UNREADABLE {what}: {error}')
      continue
    if Same(tableValue, headerValue):
      outcome.Problem(f'STALE      {what}: listed as known apart, but {tableWhere} and {headerWhere} now agree')
      continue
    missing = [text for fileName, text in quotes if Normalize(text) not in Normalize(texts[fileName])]
    if missing:
      outcome.Problem(f'STALE      {what}: the reason it quotes is no longer in the file: "{missing[0]}"')
      continue
    outcome.known += 1
    outcome.Say(f'known      {what}: {tableWhere} = {Show(tableValue)}  vs  {headerWhere} = {Show(headerValue)}')
    outcome.Say(f'           because: {why}')
  for name in UnaccountedNames(_tables):
    outcome.Problem(f'UNACCOUNTED Tables.py:{index.names.get(name, 0)} {name}: in no pair, in KNOWN_APART, or in '
                    f'NO_COUNTERPART; add it to one so that it is held or listed')
  for name in NO_COUNTERPART:
    if not hasattr(_tables, name):
      outcome.Problem(f'STALE      NO_COUNTERPART lists {name}, which Tables.py no longer holds')
  return outcome


def TableValueNames(_tables):
  """The names Tables.py holds a value under: upper case, not private, and not a W_ name. Those are station work's
  proposed figures, which the game does not hold yet."""
  return sorted(n for n in vars(_tables) if n.isupper() and not n.startswith(('_', 'W_')))


def UnaccountedNames(_tables):
  accounted = set(NO_COUNTERPART) | {part[0] for part in PARTLY_UNCHECKED}
  for pair in PAIRS:
    accounted |= TableNames(pair[1])
  for pair in KNOWN_APART:
    accounted |= TableNames(pair[1])
  return [name for name in TableValueNames(_tables) if name not in accounted]


def Report(_outcome):
  lines = list(_outcome.lines)
  lines.append('')
  lines.append('Not checked: Tables.py values with no counterpart in CommonLogic/ or GameLogic/')
  for name, why in NO_COUNTERPART.items():
    lines.append(f'  {name}: {why}')
  lines.append('Not checked: parts of values that are otherwise held')
  for name, part, why in PARTLY_UNCHECKED:
    lines.append(f'  {name} ({part}): {why}')
  lines.append('')
  verdict = 'FAILED' if _outcome.problems else 'ok'
  lines.append(f'{verdict}: {_outcome.held} pairs held, {_outcome.known} known apart, {_outcome.problems} to look at')
  return '\n'.join(lines)


def Main():
  texts = ReadHeaderTexts()
  headers = LoadHeaders(texts)
  tablesText = (HERE / 'Tables.py').read_bytes().decode('utf-8')
  outcome = Check(headers, Tables, tablesText)
  print(Report(outcome))
  return 1 if outcome.problems else 0


if __name__ == '__main__':
  sys.exit(Main())
