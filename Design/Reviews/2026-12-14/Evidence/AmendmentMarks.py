import re, sys, io
ROOT = '/home/user/VectorZero/Design/'
gd = io.open(ROOT + 'GameDesign.md', encoding='utf-8').read().split('\n')
rows = {}
for i, line in enumerate(gd):
    m = re.match(r'\| D(\d+) \| (\d{4}-\d\d-\d\d) \| (.*) \|$', line)
    if m:
        rows[int(m.group(1))] = (i + 1, m.group(3))

def nums(text):
    out = set()
    for a, b in re.findall(r'\bD(\d+)(?: to D(\d+))?', text):
        if b:
            out.update(range(int(a), int(b) + 1))
        else:
            out.add(int(a))
    return out

BACK = re.compile(r'(?:Amended|Refined|Superseded|Replaced|Restated|Corrected|Extended|Closed)(?: the same day)? (?:by|with) ((?:D\d+(?:, | and | to )?)+)', re.I)
FWD = re.compile(r'(?:Amends|Supersedes|Replaces|Refines|Corrects|Restates|Closes|amending|A correction to|Adds [^.]* to) ((?:D\d+(?:\'s [^.,;]*?)?(?:, | and | to )?)+)')

# 1. the log: backward marks on the old row, forward marks on the new row
back = {}   # old -> set(new) from the old row's own words
fwd = {}    # old -> set(new) from the new row's own words
for n, (ln, text) in rows.items():
    for m in BACK.finditer(text):
        for x in nums(m.group(1)):
            if x != n:
                back.setdefault(n, set()).add(x)
    for m in FWD.finditer(text):
        for x in nums(m.group(1)):
            if x != n:
                fwd.setdefault(x, set()).add(n)

pairs_log_fwd = {(o, n) for o, s in fwd.items() for n in s}
pairs_log_back = {(o, n) for o, s in back.items() for n in s}

# 2. the statements outside the log
stmt = {}   # old -> set(new) named in an amendment note within the statement's block
where = {}
for fn in ['GameDesign.md', 'Overhaul.md', 'MvpPlan.md', 'Interface.md', 'Tutorial.md']:
    lines = io.open(ROOT + fn, encoding='utf-8').read().split('\n')
    cur = None
    for i, line in enumerate(lines):
        if fn == 'GameDesign.md' and 944 <= i + 1 <= 1209:
            cur = None
            continue
        if line.startswith('#'):
            cur = None
        m = re.match(r'\*\*Decided \(([^)]*)\)', line)
        if m:
            cur = sorted(nums(m.group(1)))
            for c in cur:
                where.setdefault(c, []).append('%s:%d' % (fn, i + 1))
        if cur:
            for mm in re.finditer(r'(?:\*\*|\*)?(?:Amended|Replaced|Superseded|Refined|Restated|Corrected)(?: by)? \(?((?:D\d+(?:, | and | to )?)+)', line):
                for x in nums(mm.group(1)):
                    for c in cur:
                        if x != c:
                            stmt.setdefault(c, set()).add(x)
pairs_stmt = {(o, n) for o, s in stmt.items() for n in s}

allpairs = pairs_log_fwd | pairs_log_back | pairs_stmt
print('pairs (old decision, later decision that changes it), from any of the three marks:', len(allpairs))
print('  marked on the later row (Amends ...):', len(pairs_log_fwd))
print('  marked on the old row (Amended by ...):', len(pairs_log_back))
print('  marked at the old decision\'s Decided statement:', len(pairs_stmt))
has_stmt = {p for p in allpairs if p[0] in where}
print('pairs whose old decision has a Decided statement outside the log:', len(has_stmt))
a = {p for p in has_stmt if p in pairs_log_back and p in pairs_stmt}
b = {p for p in has_stmt if p in pairs_log_back and p not in pairs_stmt}
c = {p for p in has_stmt if p not in pairs_log_back and p in pairs_stmt}
d = {p for p in has_stmt if p not in pairs_log_back and p not in pairs_stmt}
print('  marked on the old row and at the statement:', len(a))
print('  on the old row only:', len(b), sorted(b))
print('  at the statement only:', len(c), sorted(c))
print('  on neither (only the later row says so):', len(d), sorted(d))
olds = {p[0] for p in allpairs}
print('distinct old decisions changed by a later one:', len(olds))
nost = sorted(o for o in olds if o not in where)
print('  of them with no Decided statement outside the log:', len(nost), nost)
print('---')
print('old rows that say on the row itself that a later decision changed them:', len(back))
nomirror = sorted(pairs_log_fwd - pairs_log_back)
print('later row says Amends/Supersedes Dx, and row Dx does not say so:', len(nomirror), 'of', len(pairs_log_fwd))
print(nomirror)
noforward = sorted(pairs_log_back - pairs_log_fwd)
print('row Dx says Amended by Dn, and row Dn does not say it amends Dx:', len(noforward), 'of', len(pairs_log_back))
