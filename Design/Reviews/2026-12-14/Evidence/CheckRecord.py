#!/usr/bin/env python3
"""Check the five top files of the review of 14 December 2026.

Every relative link resolves. Every `path:line` in backticks names a file of the
tree that has that line; a bare `:line` after it means the same file. Every
"ADR-nnn, line n" names an ADR that has that line. D, Q, P and F2 numbers are in
range, where the highest D is the last row of the log in GameDesign.md. A path with no line that does not exist is listed as PATH? and is not an
error: the record names files it proposes.

Run from anywhere: python3 Design/Reviews/2026-12-14/Evidence/CheckRecord.py
"""
import os, re, subprocess, sys
REV = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))
ROOT = os.path.normpath(os.path.join(REV, '..', '..', '..'))
TOP = ['ExecutiveSummary.md', 'ConsolidatedReview.md', 'ProposedDesignChanges.md',
       'DocumentationReview.md', 'OwnerDecisionBacklog.md']
files = subprocess.run(['git', '-C', ROOT, 'ls-files'], capture_output=True, text=True).stdout.split('\n')
files = [f for f in files if f]
# also untracked files of the review folder
for d, _, fs in os.walk(REV):
    for f in fs:
        rel = os.path.relpath(os.path.join(d, f), ROOT)
        if rel not in files:
            files.append(rel)
by_name = {}
for f in files:
    by_name.setdefault(os.path.basename(f), []).append(f)

def resolve(path):
    """Return the list of repository files a cited path can mean."""
    cands = []
    for base in (REV, os.path.join(ROOT, 'Design'), ROOT):
        p = os.path.normpath(os.path.join(base, path))
        if os.path.exists(p):
            cands.append(p)
    if cands:
        return cands[:1]
    if '/' not in path:
        hits = [f for f in by_name.get(path, []) if 'Reviews/2026-12-04' not in f]
        return [os.path.join(ROOT, h) for h in hits]
    # a path given from a folder below the root, e.g. GameApp/x.cpp
    hits = [f for f in files if f.endswith('/' + path)]
    return [os.path.join(ROOT, h) for h in hits]

_lines = {}
def nlines(p):
    if p not in _lines:
        with open(p, 'rb') as fh:
            _lines[p] = fh.read().count(b'\n') + 1
    return _lines[p]

with open(os.path.join(ROOT, 'Design', 'GameDesign.md'), encoding='utf-8') as fh:
    DMAX = max(int(n) for n in re.findall(r'^\| D(\d+) \|', fh.read(), re.M))

bad = 0
stats = dict(links=0, cites=0, adr=0, paths=0)
EXT = r'(?:md|cpp|h|py|txt|csv|svg|json|png|vcxproj|filters)'
for name in TOP:
    full = os.path.join(REV, name)
    text = open(full, encoding='utf-8').read()
    if '\r' in text:
        print('CR', name); bad += 1
    # 1. relative links
    for m in re.finditer(r'\[[^\]]*\]\(([^)]+)\)', text):
        tgt = m.group(1).split('#')[0]
        if re.match(r'https?:', tgt) or not tgt:
            continue
        stats['links'] += 1
        if not os.path.exists(os.path.normpath(os.path.join(REV, tgt))):
            print('LINK', name, tgt); bad += 1
    # 2. path:line in backticks, with `:line` continuations
    last = None
    for m in re.finditer(r'`([^`\n]+)`', text):
        tok = m.group(1)
        mm = re.fullmatch(r'([\w./-]+\.' + EXT + r'):(\d+)(?:-(\d+))?', tok)
        cont = re.fullmatch(r':(\d+)(?:-(\d+))?', tok)
        if mm:
            path, a, b = mm.group(1), int(mm.group(2)), mm.group(3)
            last = path
        elif cont and last:
            path, a, b = last, int(cont.group(1)), cont.group(2)
        else:
            pm = re.fullmatch(r'([\w./-]+\.' + EXT + r')', tok)
            if pm:
                stats['paths'] += 1
                if not resolve(pm.group(1)):
                    print('PATH?', name, tok)
                last = pm.group(1)
            continue
        stats['cites'] += 1
        hi = int(b) if b else a
        got = resolve(path)
        if not got:
            print('CITE no file', name, tok, '(', path, ')'); bad += 1
        elif len(got) > 1:
            print('CITE ambiguous', name, tok, got); bad += 1
        elif hi > nlines(got[0]) or (b and int(b) < a):
            print('CITE past end', name, tok, nlines(got[0])); bad += 1
    # 3. ADR-nnn, line n
    for m in re.finditer(r'ADR-(\d{3}),? lines? (\d+)(?: to (\d+))?', text):
        stats['adr'] += 1
        hits = [f for f in files if re.search(r'Design/ADR/ADR-' + m.group(1) + r'\b', f)]
        hi = int(m.group(3) or m.group(2))
        if len(hits) != 1:
            print('ADR no file', name, m.group(0)); bad += 1
        elif hi > nlines(os.path.join(ROOT, hits[0])):
            print('ADR past end', name, m.group(0)); bad += 1
    # 4. ranges
    for m in re.finditer(r'\bD(\d{1,3})\b', text):
        if not 1 <= int(m.group(1)) <= DMAX:
            print('D out of range', name, m.group(0)); bad += 1
    for m in re.finditer(r'\bQ-(\d+)\b', text):
        if not 1 <= int(m.group(1)) <= 20:
            print('Q out of range', name, m.group(0)); bad += 1
    for m in re.finditer(r'\bP-(\d+)\b', text):
        if not 1 <= int(m.group(1)) <= 22:
            print('P out of range', name, m.group(0)); bad += 1
    for m in re.finditer(r'\bF2-(\d+)\b', text):
        if not 1 <= int(m.group(1)) <= 28:
            print('F2 out of range', name, m.group(0)); bad += 1
print(stats, 'bad:', bad)
sys.exit(1 if bad else 0)
