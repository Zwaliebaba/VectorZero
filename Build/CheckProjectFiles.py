#!/usr/bin/env python3
"""Checks the build shape and the project registries (AGENTS.md sections 1 to 4; ADR-001).

  python Build/CheckProjectFiles.py

It reads the solution and the project files, never the build, so it runs in seconds on any machine. It fails on:

  - a project that is not in the solution, or a solution entry with no project behind it;
  - a configuration other than Debug and Release on x64 and ARM64, a required setting that is missing, or a setting
    that differs between Debug and Release, or between x64 and ARM64, where AGENTS.md section 3 does not allow it;
  - a project edge, or an include directory, that ADR-001 does not allow, or an #include that reaches another project
    by a path rather than through the include directories ADR-001 allows;
  - a source file missing from its .vcxproj or .filters, a registered file that does not exist, a default
    Visual Studio filter, or a header and its .cpp in different filters;
  - a project folder anywhere but its place: a test project in Tests/, every other project at the root (section 2);
  - a project reference, or a package import, whose path does not lead to the file it names;
  - a source file in a subdirectory of a project, other than the two shader folders (section 2);
  - a file name that breaks R7, a type name that breaks R2, an identifier that breaks R11, a shader name that breaks
    section 2;
  - a definition of the Windows macro family outside WindowsHeaders.h, or <windows.h> included anywhere else (section 4);
  - a project folder missing from .clang-tidy's HeaderFilterRegex, whose headers would then be checked by nothing.
  - a merge conflict's markers left in a text file of the tree: a line that begins with seven '<', '=' or '>';
  - a project that copies the station's models but leaves out a .glb of GameData/Models, names one that is not there,
    or copies one anywhere but its folder beside the build's output (ADR-077): the projects list the files, not a wildcard;
    and the same of the sounds, the .wav files of GameData/Audio (ADR-082).
"""

import pathlib
import re
import sys
import xml.etree.ElementTree as ElementTree

ROOT = pathlib.Path(__file__).resolve().parent.parent
MSBUILD = '{http://schemas.microsoft.com/developer/msbuild/2003}'

# ── ADR-001: which project may reference which ────────────────────────────────────────────────────────────────────
# The edges run one way. The client half (NeuronClient, GameApp) never reaches the server half (NeuronServer,
# GameLogic), so nothing the client is built from can read the truth of the world (GameDesign D5, D39). Only the
# executable joins the two. A static library does not carry its references into a link, so whatever links (the
# executable, a test DLL) lists every library below it, and so does every library that includes their headers.
ALLOWED_REFERENCES = {
  'NeuronCore': set(),
  'NeuronClient': {'NeuronCore'},
  'NeuronServer': {'NeuronCore'},
  'CommonLogic': {'NeuronCore'},
  'GameLogic': {'CommonLogic', 'NeuronServer', 'NeuronCore'},
  'GameApp': {'CommonLogic', 'NeuronClient', 'NeuronCore'},
  'VectorZero': {'GameApp', 'GameLogic', 'CommonLogic', 'NeuronClient', 'NeuronServer', 'NeuronCore'},
}
EXECUTABLES = {'VectorZero'}

CONFIGURATIONS = [(c, p) for c in ('Debug', 'Release') for p in ('x64', 'ARM64')]

# Settings every project states in all four configurations, with the value it must have.
REQUIRED_EVERYWHERE = {
  'PlatformToolset': 'v145',
  'CharacterSet': 'Unicode',
  'ClCompile/WarningLevel': 'Level4',
  'ClCompile/TreatWarningAsError': 'true',
  'ClCompile/ConformanceMode': 'true',
  'ClCompile/LanguageStandard': 'stdcpplatest',
  'ClCompile/FloatingPointModel': 'Precise',
  'ClCompile/PrecompiledHeader': 'Use',
  'ClCompile/PrecompiledHeaderFile': 'pch.h',
}
INSTRUCTION_SET_FLOOR = {'x64': '/arch:AVX2', 'ARM64': '/arch:armv8.7'}  # R16

# The whole of what may differ between Debug and Release (AGENTS.md section 3).
OPTIMISATION_SETTINGS = {
  'ClCompile/Optimization', 'ClCompile/FunctionLevelLinking', 'ClCompile/IntrinsicFunctions', 'ClCompile/RuntimeLibrary',
  'UseDebugLibraries', 'LinkIncremental', 'WholeProgramOptimization', 'Link/EnableCOMDATFolding',
  'Link/OptimizeReferences', 'Link/LinkTimeCodeGeneration', 'Lib/LinkTimeCodeGeneration',
}

WINDOWS_MACROS = ('NOMINMAX', 'WIN32_LEAN_AND_MEAN', 'NOMCX', 'NOSERVICE', 'NOHELP')
WINDOWS_HEADER = 'WindowsHeaders.h'

R7_EXCEPTIONS = {'pch.h', 'pch.cpp', 'framework.h', 'targetver.h', 'Resource.h'}
R7_NAME = re.compile(r'^[A-Z][A-Za-z0-9]*\.(h|cpp)$')
FORBIDDEN_SUFFIXES = {'.hpp', '.hh', '.hxx', '.cc', '.cxx', '.inl', '.ipp'}

R2_PREFIX = re.compile(r'^[ICSE][A-Z][a-z]')
R2_SUFFIX = re.compile(r'(Base|Abstract|Impl|_t)$')
TYPE_DECLARATION = re.compile(r'\b(?:class|struct|enum\s+class|enum\s+struct|enum|concept|union)\s+([A-Za-z_][A-Za-z0-9_]*)')
ALIAS_DECLARATION = re.compile(r'\busing\s+([A-Za-z_][A-Za-z0-9_]*)\s*=')

# R11: the SDK's spelling wins. The British stem on the left is never written in an identifier.
R11_STEMS = {
  'colour': 'color', 'initialis': 'initializ', 'serialis': 'serializ', 'normalis': 'normaliz', 'quantis': 'quantiz',
  'synchronis': 'synchroniz', 'behaviour': 'behavior', 'neighbour': 'neighbor', 'centre': 'center', 'grey': 'gray',
  'cancelled': 'canceled', 'cancelling': 'canceling',
}
IDENTIFIER = re.compile(r'[A-Za-z_][A-Za-z0-9_]*')

SHADER_NAME = re.compile(r'^[A-Z][A-Za-z0-9]*(VS|PS)\.hlsl$')
DEFAULT_FILTERS = {'Source Files', 'Header Files', 'Resource Files'}
SANCTIONED_SUBDIRECTORIES = {'Shader', 'CompiledShader'}
TESTS_DIRECTORY = 'Tests'  # every <Library>Tests project lives in Tests/<Library>Tests/; everything else at the root
NOT_PROJECTS = {'.git', '.github', '.vs', 'Build', 'Tools', 'Design', 'packages', 'x64', 'ARM64', 'TestResults'}

# The text files a merge can leave its markers in, and where those files are never looked for.
CONFLICT_SUFFIXES = {'.md', '.h', '.cpp', '.vcxproj', '.filters', '.py', '.yml'}
NOT_SOURCE = {'.git', '.vs', 'packages', 'x64', 'ARM64', 'TestResults', 'CompiledShader', '__pycache__'}
# A marker begins its line: seven of one character, then the end of the line or a space and a label.
CONFLICT_MARKER = re.compile('^(' + '<' * 7 + '|' + '=' * 7 + '|' + '>' * 7 + ')( |$)')

problems = []


def Problem(where, message):
  problems.append(f'{where}: {message}')


def Relative(path):
  return path.relative_to(ROOT).as_posix()


def StripCommentsAndStrings(text):
  """Removes comments, string and character literals, so that only code is searched."""
  pattern = re.compile(r'//[^\n]*|/\*.*?\*/|R"([^(]*)\(.*?\)\1"|"(?:\\.|[^"\\\n])*"|\'(?:\\.|[^\'\\\n])*\'', re.S)
  return pattern.sub(lambda match: '\n' * match.group(0).count('\n'), text)


def TestedLibrary(name):
  return name[:-len('Tests')] if name.endswith('Tests') and name[:-len('Tests')] in ALLOWED_REFERENCES else None


def AllowedReferences(name):
  library = TestedLibrary(name)
  if library is not None:
    return {library} | ALLOWED_REFERENCES[library]
  return ALLOWED_REFERENCES.get(name)


# ── The solution ──────────────────────────────────────────────────────────────────────────────────────────────────
def ReadSolution():
  solutions = sorted(ROOT.glob('*.slnx')) + sorted(ROOT.glob('*.sln'))
  if len(solutions) != 1:
    Problem('repository root', f'expected exactly one solution, found {len(solutions)}')
    return []
  solution = solutions[0]
  if solution.suffix != '.slnx':
    Problem(Relative(solution), 'the solution is a .slnx')
    return []

  tree = ElementTree.parse(solution).getroot()
  platforms = sorted(element.get('Name') for element in tree.iter('Platform'))
  if platforms != ['ARM64', 'x64']:
    Problem(Relative(solution), f'the platforms are ARM64 and x64 and nothing else, not {platforms}')
  if list(tree.iter('BuildType')):
    Problem(Relative(solution), 'the build types are the default Debug and Release; do not list others')

  projects = []
  for element in tree.iter('Project'):
    path = ROOT / element.get('Path')
    if not path.is_file():
      Problem(Relative(solution), f'lists {element.get("Path")}, which does not exist')
      continue
    projects.append(path)

  listed = {path.resolve() for path in projects}
  for path in ROOT.rglob('*.vcxproj'):
    if not any(part in NOT_PROJECTS for part in path.relative_to(ROOT).parts) and path.resolve() not in listed:
      Problem(Relative(path), 'is not in the solution')
  return projects


# ── One project file ──────────────────────────────────────────────────────────────────────────────────────────────
def ConfigurationOf(condition):
  match = re.search(r"==\s*'(Debug|Release)\|(x64|ARM64)'", condition or '')
  return (match.group(1), match.group(2)) if match else None


def Settings(root):
  """Every conditioned setting, by configuration: {('Debug','x64'): {'ClCompile/WarningLevel': 'Level4', ...}}."""
  settings = {configuration: {} for configuration in CONFIGURATIONS}
  for group in root:
    tag = group.tag.replace(MSBUILD, '')
    condition = group.get('Condition')
    if condition is None or tag not in ('PropertyGroup', 'ItemDefinitionGroup'):
      continue
    configuration = ConfigurationOf(condition)
    if configuration is None:
      continue
    for child in group:
      if tag == 'PropertyGroup':
        settings[configuration][child.tag.replace(MSBUILD, '')] = (child.text or '').strip()
      else:
        tool = child.tag.replace(MSBUILD, '')
        for setting in child:
          settings[configuration][f'{tool}/{setting.tag.replace(MSBUILD, "")}'] = (setting.text or '').strip()
  return settings


def NormalisedForComparison(key, value, configuration, platform):
  if key == 'ClCompile/PreprocessorDefinitions':
    expected = '_DEBUG' if configuration == 'Debug' else 'NDEBUG'
    tokens = [token for token in value.split(';') if token]
    return ';'.join('<config>' if token == expected else token for token in tokens)
  if key == 'ClCompile/AdditionalOptions':
    return value.replace(INSTRUCTION_SET_FLOOR[platform], '<arch>')
  return value


def CheckSettings(project, root):
  name = project.stem
  where = Relative(project)

  declared = set()
  for element in root.iter(f'{MSBUILD}ProjectConfiguration'):
    declared.add((element.findtext(f'{MSBUILD}Configuration'), element.findtext(f'{MSBUILD}Platform')))
  if declared != set(CONFIGURATIONS):
    Problem(where, f'declares {sorted(declared)}; it must declare Debug and Release on x64 and ARM64 and nothing else')

  settings = Settings(root)
  for configuration, platform in CONFIGURATIONS:
    values = settings[(configuration, platform)]
    label = f'{configuration}|{platform}'
    for key, expected in REQUIRED_EVERYWHERE.items():
      if values.get(key) != expected:
        Problem(where, f'{label}: {key} must be {expected}, is {values.get(key)!r}')
    options = values.get('ClCompile/AdditionalOptions', '').split()
    if INSTRUCTION_SET_FLOOR[platform] not in options:
      Problem(where, f'{label}: AdditionalOptions must state {INSTRUCTION_SET_FLOOR[platform]} (R16)')
    for other in INSTRUCTION_SET_FLOOR.values():
      if other != INSTRUCTION_SET_FLOOR[platform] and other in options:
        Problem(where, f'{label}: {other} belongs to the other platform')
    if 'ClCompile/EnableEnhancedInstructionSet' in values:
      Problem(where, f'{label}: state the instruction set as /arch in AdditionalOptions, not EnableEnhancedInstructionSet')
    definitions = values.get('ClCompile/PreprocessorDefinitions', '').split(';')
    expected = '_DEBUG' if configuration == 'Debug' else 'NDEBUG'
    if expected not in definitions:
      Problem(where, f'{label}: PreprocessorDefinitions must contain {expected}')
    for macro in WINDOWS_MACROS:
      if any(token.split('=')[0] == macro for token in definitions):
        Problem(where, f'{label}: defines {macro}; only {WINDOWS_HEADER} may (AGENTS.md section 4)')

  # Alignment. Compare every configuration with Debug|x64, allowing only what section 3 allows.
  reference = settings[('Debug', 'x64')]
  for configuration, platform in CONFIGURATIONS[1:]:
    values = settings[(configuration, platform)]
    for key in sorted(set(reference) | set(values)):
      if configuration != 'Debug' and key in OPTIMISATION_SETTINGS:
        continue
      left = NormalisedForComparison(key, reference.get(key, '<absent>'), 'Debug', 'x64')
      right = NormalisedForComparison(key, values.get(key, '<absent>'), configuration, platform)
      if left != right:
        Problem(where, f'{key} differs between Debug|x64 ({left!r}) and {configuration}|{platform} ({right!r})')

  # The executable and the tests are all that link; a library that says it links is a mistake.
  configuration_type = settings[('Debug', 'x64')].get('ConfigurationType')
  if name in EXECUTABLES:
    wanted = 'Application'
  elif TestedLibrary(name) is not None:
    wanted = 'DynamicLibrary'
  else:
    wanted = 'StaticLibrary'
  if configuration_type != wanted:
    Problem(where, f'ConfigurationType must be {wanted}, is {configuration_type!r}')
  return settings


def CheckEdges(project, root, settings):
  name = project.stem
  where = Relative(project)
  allowed = AllowedReferences(name)
  if allowed is None:
    Problem(where, f'{name} is not in ADR-001\'s list of projects; add it there and to ALLOWED_REFERENCES here')
    return

  references = set()
  for element in root.iter(f'{MSBUILD}ProjectReference'):
    include = pathlib.PureWindowsPath(element.get('Include'))
    target = include.stem
    references.add(target)
    if not (project.parent / include.as_posix()).is_file():
      Problem(where, f'references {include}, which does not lead to a project from {project.parent.name}/')
    if target not in allowed:
      Problem(where, f'references {target}; ADR-001 allows only {sorted(allowed) or "nothing"}')

  links = name in EXECUTABLES or TestedLibrary(name) is not None
  if links and references != allowed:
    Problem(where, f'links, so it references every library below it: missing {sorted(allowed - references)}')

  for configuration in CONFIGURATIONS:
    directories = settings[configuration].get('ClCompile/AdditionalIncludeDirectories', '')
    for directory in filter(None, directories.split(';')):
      if re.fullmatch(r'\$\(SolutionDir\)[/\\]?', directory):
        Problem(where, 'puts the whole solution on the include path, from which any project can be reached by a path')
        continue
      match = re.fullmatch(r'\$\(SolutionDir\)([A-Za-z0-9]+)[/\\]?', directory)
      if match is None:
        continue
      target = match.group(1)
      if target == name:
        Problem(where, 'puts its own directory on the include path; cl.exe already searches it (AGENTS.md section 3)')
      elif target not in allowed:
        Problem(where, f'includes from {target}, which ADR-001 does not allow it to reach')
      elif target not in references:
        Problem(where, f'includes from {target} without a ProjectReference to it')


def RegisteredFiles(root, tags):
  files = {}
  for tag in tags:
    for element in root.iter(f'{MSBUILD}{tag}'):
      include = element.get('Include')
      if include is not None:
        files[pathlib.PureWindowsPath(include).as_posix()] = element
  return files


def CheckFiles(project, root):
  where = Relative(project)
  directory = project.parent
  if directory.name != project.stem:
    Problem(where, f'lives in {directory.name}/; a project lives in a folder of its own name')
  if TestedLibrary(project.stem) is not None:
    if directory.parent != ROOT / TESTS_DIRECTORY:
      Problem(where, f'is a test project, and a test project lives in {TESTS_DIRECTORY}/{project.stem}/')
  elif directory.parent != ROOT:
    Problem(where, f'is not a test project, and lives in {project.stem}/ at the root')

  for element in root.iter(f'{MSBUILD}Import'):
    imported = pathlib.PureWindowsPath(element.get('Project', ''))
    if 'packages' in imported.parts and not (directory / imported.as_posix()).resolve().is_relative_to(ROOT / 'packages'):
      Problem(where, f'imports {imported}, which is not under the packages/ folder at the root')

  registered = RegisteredFiles(root, ('ClInclude', 'ClCompile', 'FxCompile', 'None'))
  sources = {name for name in registered if pathlib.PurePosixPath(name).suffix in ('.h', '.cpp', '.hlsl')}

  on_disk = set()
  for path in directory.rglob('*'):
    if not path.is_file():
      continue
    relative = path.relative_to(directory)
    if relative.parts[0] == 'CompiledShader':
      continue
    if path.suffix in FORBIDDEN_SUFFIXES:
      Problem(Relative(path), 'uses a forbidden extension; only .h and .cpp (R7)')
    if path.suffix not in ('.h', '.cpp', '.hlsl'):
      continue
    on_disk.add(relative.as_posix())
    if len(relative.parts) > 1 and not (relative.parts[0] == 'Shader' and path.suffix == '.hlsl' and len(relative.parts) == 2):
      Problem(Relative(path), 'sits in a subdirectory; C++ sources live directly in the project folder (AGENTS.md section 2)')

  for name in sorted(on_disk - sources):
    Problem(f'{where}', f'does not register {name}')
  for name in sorted(sources - on_disk):
    Problem(f'{where}', f'registers {name}, which does not exist')
  for name in registered:
    if not (directory / name).exists():
      Problem(where, f'registers {name}, which does not exist')

  filters_path = project.with_suffix('.vcxproj.filters')
  if not filters_path.is_file():
    Problem(where, 'has no .filters file')
    return
  filters_root = ElementTree.parse(filters_path).getroot()
  declared_filters = {element.get('Include') for element in filters_root.iter(f'{MSBUILD}Filter')}
  for default in sorted(declared_filters & DEFAULT_FILTERS):
    Problem(Relative(filters_path), f'declares the default filter "{default}"; filters are functional (AGENTS.md section 2)')

  filtered = RegisteredFiles(filters_root, ('ClInclude', 'ClCompile', 'FxCompile', 'None'))
  if set(filtered) != set(registered):
    for name in sorted(set(registered) - set(filtered)):
      Problem(Relative(filters_path), f'does not list {name}')
    for name in sorted(set(filtered) - set(registered)):
      Problem(Relative(filters_path), f'lists {name}, which the .vcxproj does not')

  filter_of = {}
  for name, element in filtered.items():
    value = element.findtext(f'{MSBUILD}Filter')
    if not value:
      Problem(Relative(filters_path), f'puts {name} in no filter')
      continue
    if value not in declared_filters:
      Problem(Relative(filters_path), f'puts {name} in "{value}", which it does not declare')
    filter_of[name] = value
  for name, value in filter_of.items():
    if name.endswith('.h'):
      partner = name[:-2] + '.cpp'
      if partner in filter_of and filter_of[partner] != value:
        Problem(Relative(filters_path), f'{name} and {partner} are in different filters')


# ── The sources ───────────────────────────────────────────────────────────────────────────────────────────────────
def CheckSource(path):
  where = Relative(path)
  if path.suffix in ('.h', '.cpp') and path.name not in R7_EXCEPTIONS and not R7_NAME.match(path.name):
    Problem(where, 'is not a PascalCase name (R7)')
  if path.suffix == '.hlsl' and not SHADER_NAME.match(path.name):
    Problem(where, 'is not named <Shader>VS.hlsl or <Shader>PS.hlsl (AGENTS.md section 2)')
  if path.suffix not in ('.h', '.cpp'):
    return

  text = path.read_text(encoding='utf-8', errors='replace')
  code = StripCommentsAndStrings(text)

  for line_number, line in enumerate(code.splitlines(), start=1):
    for match in TYPE_DECLARATION.finditer(line):
      CheckTypeName(where, line_number, match.group(1))
    for match in ALIAS_DECLARATION.finditer(line):
      CheckTypeName(where, line_number, match.group(1))
    for identifier in IDENTIFIER.findall(line):
      lowered = identifier.lower()
      for stem, wanted in R11_STEMS.items():
        if stem in lowered:
          Problem(f'{where}:{line_number}', f'"{identifier}" spells {stem}; identifiers spell {wanted} (R11)')

    define = re.match(r'\s*#\s*define\s+([A-Za-z_][A-Za-z0-9_]*)', line)
    if define and define.group(1) in WINDOWS_MACROS and path.name != WINDOWS_HEADER:
      Problem(f'{where}:{line_number}', f'defines {define.group(1)}; only {WINDOWS_HEADER} may (AGENTS.md section 4)')

  for line_number, line in enumerate(text.splitlines(), start=1):
    include = re.match(r'\s*#\s*include\s*([<"])([^>"]+)[>"]', line)
    if include is None:
      continue
    delimiter, target = include.group(1), include.group(2)
    if target.lower() == 'windows.h' and path.name != WINDOWS_HEADER:
      Problem(f'{where}:{line_number}', f'includes <windows.h>; include "{WINDOWS_HEADER}" instead (AGENTS.md section 4)')
    CheckIncludePath(f'{where}:{line_number}', delimiter, target)


def CheckIncludePath(where, delimiter, target):
  """A header of another project is reached through the include directories ADR-001 allows, never by a path: a path
  would reach a project the includer may not reference, and no edge or include directory would show it. A quoted
  include names a directory only for the generated shader headers (AGENTS.md section 2)."""
  parts = re.split(r'[/\\]', target)
  if len(parts) == 1:
    return
  if delimiter == '"' and not (len(parts) == 2 and parts[0] == 'CompiledShader'):
    Problem(where, f'includes "{target}" by a path; include the header by its name alone (ADR-001)')
  elif delimiter == '<' and (parts[0] == '..' or parts[0] in ALLOWED_REFERENCES):
    Problem(where, f'includes <{target}>, a project\'s header by a path; include it by its name alone (ADR-001)')


def CheckTypeName(where, line_number, name):
  if name in ('final', 'override'):
    return
  if R2_PREFIX.match(name):
    Problem(f'{where}:{line_number}', f'type "{name}" carries a prefix; name the concept (R2)')
  if R2_SUFFIX.search(name):
    Problem(f'{where}:{line_number}', f'type "{name}" carries an affix; name the concept (R2)')


def CheckLooseSources(project_directories):
  """project_directories are the folders of the projects, relative to the root."""
  for path in ROOT.rglob('*'):
    relative = path.relative_to(ROOT)
    if any(part in NOT_PROJECTS for part in relative.parts) or not path.is_file():
      continue
    if path.suffix in FORBIDDEN_SUFFIXES:
      Problem(relative.as_posix(), 'uses a forbidden extension; only .h and .cpp (R7)')
    if path.suffix in ('.h', '.cpp', '.hlsl') and not any(directory in relative.parents for directory in project_directories):
      Problem(relative.as_posix(), 'is a source file outside every project folder')


def CheckConflictMarkers():
  # A merge whose conflict was committed unresolved: both sides and the markers between them. Nothing else catches it in
  # a Markdown file or a script, and in a source it fails only as a compile error far from the merge.
  for path in sorted(ROOT.rglob('*')):
    relative = path.relative_to(ROOT)
    if any(part in NOT_SOURCE for part in relative.parts) or not path.is_file() or path.suffix not in CONFLICT_SUFFIXES:
      continue
    lines = path.read_bytes().decode('utf-8', errors='replace').splitlines()
    for line_number, line in enumerate(lines, start=1):
      if CONFLICT_MARKER.match(line):
        Problem(f'{relative.as_posix()}:{line_number}', 'holds a merge conflict marker; resolve the conflict')


# The files the game reads from beside its executable: each folder of GameData, the files of it, where a build copies
# them, what they are called in a message, and the record that says so.
GAME_DATA = [
  ('GameData/Models', '*.glb', '$(OutDir)GameData\\Models', 'model', 'ADR-077'),
  ('GameData/Textures', '*.png', '$(OutDir)GameData\\Textures', 'texture', 'ADR-079'),
  ('GameData/Audio', '*.wav', '$(OutDir)GameData\\Audio', 'sound', 'ADR-082'),
]


def CheckGameDataCopies(project, root):
  """A project that copies any file of a folder of GameData copies every one of them, named one by one."""
  where = Relative(project)
  for directory, pattern, destination_folder, noun, record in GAME_DATA:
    copied = {}
    for element in root.iter(f'{MSBUILD}CopyFileToFolders'):
      include = element.get('Include', '')
      path = (project.parent / pathlib.PureWindowsPath(include).as_posix()).resolve()
      if path.parent != (ROOT / directory).resolve():
        continue
      if '*' in include or '?' in include:
        Problem(where, f'copies {include} by a wildcard; name each {noun}, as Visual Studio keeps them ({record})')
        continue
      copied[path.name] = element
      destination = element.find(f'{MSBUILD}DestinationFolders')
      if destination is None or destination.text != destination_folder:
        Problem(where, f'copies {path.name} somewhere other than {destination_folder}')
      elif destination.get('Condition') is not None:
        Problem(where, f'copies {path.name} to {destination_folder} for one configuration only; the others leave it behind')
    if not copied:
      continue
    on_disk = {path.name for path in (ROOT / directory).glob(pattern)}
    for name in sorted(on_disk - copied.keys()):
      Problem(where, f'does not copy {directory}/{name}; add it beside the other {noun}s, or the build leaves it behind')
    for name in sorted(copied.keys() - on_disk):
      Problem(where, f'copies {directory}/{name}, which is not there')


def CheckHeaderFilter(project_names):
  configuration = (ROOT / '.clang-tidy').read_text(encoding='utf-8')
  match = re.search(r"^HeaderFilterRegex:\s*'\(([^)]*)\)", configuration, re.M)
  if match is None:
    Problem('.clang-tidy', 'has no HeaderFilterRegex of the form (Name|Name|[A-Za-z0-9]+Tests)')
    return
  listed = set(match.group(1).split('|'))
  for name in sorted(project_names):
    if name.endswith('Tests') and '[A-Za-z0-9]+Tests' in listed:
      continue
    if name not in listed:
      Problem('.clang-tidy', f'HeaderFilterRegex does not list {name}, so its headers are checked by nothing')


def Main():
  projects = ReadSolution()
  names = set()
  for project in projects:
    names.add(project.stem)
    try:
      root = ElementTree.parse(project).getroot()
    except ElementTree.ParseError as error:
      Problem(Relative(project), f'does not parse: {error}')
      continue
    settings = CheckSettings(project, root)
    CheckEdges(project, root, settings)
    CheckFiles(project, root)
    CheckGameDataCopies(project, root)
    for path in sorted(project.parent.rglob('*')):
      if path.is_file() and 'CompiledShader' not in path.relative_to(project.parent).parts:
        CheckSource(path)

  CheckLooseSources({project.parent.relative_to(ROOT) for project in projects})
  CheckHeaderFilter(names)
  CheckConflictMarkers()

  if problems:
    print(f'CheckProjectFiles: {len(problems)} problem(s) in {len(projects)} project(s):', file=sys.stderr)
    for problem in problems:
      print(f'  {problem}', file=sys.stderr)
    return 1
  print(f'CheckProjectFiles: {len(projects)} project(s), clean.')
  return 0


if __name__ == '__main__':
  sys.exit(Main())
