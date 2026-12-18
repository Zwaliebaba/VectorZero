"""Every finding of the six independent reports, as data.

usage: python3 BuildFindings.py REVIEW_DIR

Reads section 4 of each SpecialistReviews/Agent-<n>-*.md and writes Evidence/Metrics/Findings.json: for each finding its
id, seat, title and the text under each bold label, unchanged. Review tooling; it reads the reports and changes none.
"""

import glob
import json
import re
import sys
from pathlib import Path

LABELS = {'Asset': 'asset', 'Scene': 'scene', 'Evidence': 'evidence', 'What the player sees': 'sees',
          'Likely cause': 'cause', 'Severity': 'severity', 'Exact proposed change': 'change',
          'Disciplines': 'disciplines', 'Effort': 'effort', 'Risks': 'risks', 'Acceptance test': 'test'}


def Main():
  review = Path(sys.argv[1])
  findings = {}
  for path in sorted(glob.glob(str(review / 'SpecialistReviews/Agent-*.md'))):
    seat = re.search(r'Agent-(\d)', path).group(1)
    text = Path(path).read_text()
    body = text[text.index('\n## 4. Findings'):text.index('\n## 5. ')]
    for block in re.split(r'\n### ', body)[1:]:
      head, _, rest = block.partition('\n')
      match = re.match(r'(A\d-\d\d)\s+(.*)', head)
      if not match:
        continue
      entry = {'seat': seat, 'title': match.group(2).strip()}
      parts = re.split(r'\*\*(' + '|'.join(re.escape(label) for label in LABELS) + r'):\*\*', rest)
      for label, value in zip(parts[1::2], parts[2::2]):
        entry[LABELS[label]] = re.sub(r'\s+', ' ', value).strip(' -\n')
      findings[match.group(1)] = entry
  (review / 'Evidence/Metrics/Findings.json').write_text(json.dumps(findings, indent=2, ensure_ascii=False) + '\n')
  print(len(findings), 'findings')
  missing = [(key, label) for key, entry in findings.items() for label in LABELS.values() if label not in entry]
  print('missing fields:', missing[:20], len(missing))


if __name__ == '__main__':
  Main()
