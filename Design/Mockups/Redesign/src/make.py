"""Writes the HTML mockups of Design/Interface.md, one file per screen and size class.

  python Design/Mockups/Redesign/src/make.py

Every figure drawn is one the engine computed (Interface.md section 15). Render the pages to PNG with
render.js beside this file.
"""

import pathlib

HERE = pathlib.Path(__file__).parent

# The three devices: CSS pixels across, pixels per millimetre, and the size class (MvpPlan 3.9).
PHONE = {'name': 'phone', 'width': 390, 'height': 844, 'mm': 390 / 70.0}
TABLET = {'name': 'tablet', 'width': 1280, 'height': 853, 'mm': 1280 / 274.0}
DESKTOP = {'name': 'desktop', 'width': 1600, 'height': 1000, 'mm': 96 / 25.4}

COLORS = {'needs': '#f2b441', 'standing': '#5fc7b8', 'motion': '#a98bf0', 'warning': '#f2716b', 'accent': '#4d9ef2',
          'text': '#e1e8f5', 'muted': '#94a3bd', 'line': '#273049', 'panel': '#0e1320', 'own': '#4d9ef2',
          'contact': '#f2716b', 'body': '#7d879c'}


# ── Shapes ──────────────────────────────────────────────────────────────────────────────────────

def Icon(kind, color=None, size='1em'):
  """A tag's shape, so that colour never carries the meaning alone."""
  c = color or {'needs': COLORS['needs'], 'yours': COLORS['needs'], 'standing': COLORS['standing'],
                'motion': COLORS['motion'], 'warning': COLORS['warning']}.get(kind, COLORS['text'])
  paths = {
    'needs': f'<path d="M8 1 L15 8 L8 15 L1 8 Z" fill="{c}"/>',
    'yours': f'<path d="M8 2 L14 8 L8 14 L2 8 Z" fill="none" stroke="{c}" stroke-width="2.2"/>',
    'standing': f'<path d="M8 1 L14 3.5 V8 C14 11.5 11 14 8 15 C5 14 2 11.5 2 8 V3.5 Z" fill="{c}"/>',
    'motion': f'<path d="M2 3 L14 8 L2 13 L5 8 Z" fill="{c}"/>',
    'warning': f'<path d="M8 1.5 L15 14.5 H1 Z" fill="{c}"/>',
    'holds': f'<circle cx="8" cy="8" r="6" fill="{c}"/>',
    'reach': f'<circle cx="8" cy="8" r="5.5" fill="none" stroke="{c}" stroke-width="2"/><path d="M8 2.5 A5.5 5.5 0 0 1 8 13.5 Z" fill="{c}"/>',
    'alone': f'<circle cx="8" cy="8" r="5.5" fill="none" stroke="{c}" stroke-width="2"/>',
    'clock': f'<circle cx="8" cy="8" r="6" fill="none" stroke="{c}" stroke-width="1.6"/><path d="M8 4.5 V8 L10.5 9.5" stroke="{c}" stroke-width="1.6" fill="none"/>',
    'brief': f'<rect x="2" y="2" width="12" height="12" rx="2" fill="none" stroke="{c}" stroke-width="1.8"/><path d="M5 6 H11 M5 9 H11 M5 12 H9" stroke="{c}" stroke-width="1.6"/>',
    'regions': f'<path d="M2 4 H14 M2 8 H11 M2 12 H8" stroke="{c}" stroke-width="2"/>',
    'coming': f'<path d="M2 8 H14" stroke="{c}" stroke-width="1.6"/><circle cx="4" cy="8" r="2" fill="{c}"/><path d="M9 5 L12 8 L9 11 Z" fill="{c}"/>',
    'map': f'<circle cx="8" cy="8" r="6" fill="none" stroke="{c}" stroke-width="1.6"/><circle cx="8" cy="8" r="1.8" fill="{c}"/><circle cx="12" cy="5" r="1.2" fill="{c}"/>',
    'tick': f'<path d="M2 8 L6 12 L14 3" fill="none" stroke="{c}" stroke-width="2.2"/>',
  }
  return f'<svg width="{size}" height="{size}" viewBox="0 0 16 16" style="flex:none;vertical-align:-0.12em">{paths[kind]}</svg>'


def Age(text):
  return f'<span class="age">{Icon("clock", COLORS["muted"], "0.9em")} {text}</span>'


def Term(text, first=True):
  return f'<span class="term">{text}{"<sup>?</sup>" if first else ""}</span>'


# ── The frame ───────────────────────────────────────────────────────────────────────────────────

def TopBar(device, clock, seat, nextNews=None, drill=False):
  narrow = device is PHONE
  news = ''
  if nextNews and not narrow:
    news = f'<span class="nextnews">Next news <b>{nextNews}</b></span>'
  done = '<span class="btn">Done for now</span>' if not drill else '<span class="btn" style="opacity:.45">Done for now</span>'
  if narrow:
    done = '<span class="btn" style="padding:0 0.8em">Done</span>'
  return (f'<div class="topbar"><div class="where"><span class="clock">{clock}</span>'
          f'<span class="seat">· {seat}</span></div>{news}{done}<span class="btn quiet small">⋯</span></div>')


def DrillBand(text='clock paused', phone=False):
  if phone:
    return (f'<div class="drillband"><b>DRILL</b><span>not real · <b style="letter-spacing:0">{text}</b></span>'
            '<span class="spacer"></span><span>Leave</span></div>')
  return (f'<div class="drillband"><b>DRILL</b><span>Nothing here is real · '
          f'<b style="letter-spacing:0">{text}</b></span><span class="spacer"></span><span>Leave drill</span></div>')


TAB_NAMES = [('brief', 'Briefing'), ('regions', 'Regions'), ('coming', "What's coming"), ('map', 'Map')]


def TopTabs(active, withMap, badge=None, mapButton=False):
  tabs = TAB_NAMES if withMap else TAB_NAMES[:3]
  out = []
  for key, name in tabs:
    extra = f' <span class="badge">{badge}</span>' if badge and key == 'brief' else ''
    out.append(f'<div class="tab{" on" if key == active else ""}">{Icon(key, COLORS["text"] if key == active else COLORS["muted"])}'
               f'{name}{extra}</div>')
  if mapButton:
    out.append('<span class="spacer"></span><span class="btn quiet">Map</span>')
  return f'<div class="tabs">{"".join(out)}</div>'


def BottomTabs(active, dot=False):
  out = []
  for key, name in TAB_NAMES:
    on = key == active
    d = '<span class="dot"></span>' if dot and key == 'brief' else ''
    out.append(f'<div class="tab{" on" if on else ""}">{d}{Icon(key, COLORS["text"] if on else COLORS["muted"], "1.3em")}'
               f'<span>{"Coming" if key == "coming" else name}</span></div>')
  return f'<div class="bottomtabs">{"".join(out)}</div>'


def Page(device, title, body, tall=False):
  return f'''<!doctype html>
<html lang="en">
<head>
<meta charset="utf-8">
<meta name="viewport" content="width={device["width"]}">
<title>{title}</title>
<link rel="stylesheet" href="redesign.css">
<style>:root {{ --mm: {device["mm"]:.4f}px; }}</style>
</head>
<body>
<div class="screen{" tall" if tall else ""}{" compact" if device is PHONE else ""}">
{body}
</div>
<script>
// Puts each coach mark's hole round the element it names, and its card beside the hole.
for (const hole of document.querySelectorAll('.hole[data-for]')) {{
  const r = document.getElementById(hole.dataset.for).getBoundingClientRect();
  const pad = 6;
  Object.assign(hole.style, {{ left: (r.left - pad) + 'px', top: (r.top - pad + scrollY) + 'px', width: (r.width + 2 * pad) + 'px',
                              height: (r.height + 2 * pad) + 'px', right: 'auto' }});
  const coach = document.querySelector('.coach');
  const side = hole.dataset.side;
  if (side === 'right') {{ coach.style.left = (r.right + 24) + 'px'; coach.style.top = (r.top + scrollY - 40) + 'px'; }}
  if (side === 'above') {{ coach.style.top = (r.top + scrollY - pad - coach.offsetHeight - 16) + 'px'; }}
  if (side === 'below') {{ coach.style.top = (r.bottom + scrollY + pad + 16) + 'px'; }}
}}
</script>
</body>
</html>
'''


# ── Cards ───────────────────────────────────────────────────────────────────────────────────────

def Card(kind, tag, chip, title, lines, chosen=False, chipNeeds=False):
  body = ''.join(f'<p>{line}</p>' for line in lines)
  chipHtml = f'<span class="chip{" needs" if chipNeeds else ""}">{chip}</span>' if chip else ''
  return (f'<div class="card{" chosen" if chosen else ""}"><div class="top"><span class="tag {kind}">'
          f'{Icon(kind)}{tag}</span>{chipHtml}</div><h2>{title}</h2>{body}</div>')


def Group(text):
  return f'<div class="group">{text}</div>'


def Option(name, does, risk, on=False, badge=None, default=False, now=None, line=None, compact=False):
  """An answer. Compact (the phone, Interface.md 5.4): its name and one line, with Does and Risk only when chosen."""
  b = f'<span class="badge">{Icon("standing")}Standing order</span>' if badge else ''
  d = '<span class="default">Default</span>' if default else ''
  if compact and not on:
    one = f'<div class="line muted">{line}</div>' if line else ''
    return (f'<div class="option"><span class="ring"></span><div class="what">'
            f'<div class="name">{name}{b}{d}</div>{one}</div></div>')
  lines = ''
  if does:
    lines += f'<div class="line"><i>Does:</i> {does}</div>'
  if risk:
    lines += f'<div class="line"><i>Risk:</i> {risk}</div>'
  if now:
    lines += f'<div class="line now">{Icon("needs", size="0.8em")} <i style="color:var(--needs)">Now:</i> {now}</div>'
  return (f'<div class="option{" on" if on else ""}"><span class="ring"></span><div class="what">'
          f'<div class="name">{name}{b}{d}</div>{lines}</div></div>')


# ── The delay bar (Interface.md 5.5) ────────────────────────────────────────────────────────────

def Clock(minutes, day=False):
  days = ['Mon', 'Tue', 'Wed', 'Thu', 'Fri', 'Sat', 'Sun']
  d, m = divmod(int(minutes), 1440)
  text = f'{m // 60:02d}:{m % 60:02d}'
  return f'{days[d]} {text}' if day else text


def DelayBar(widthPx, mm, now, horizon, ticks, there, here, events, offscale=None, tickDay=False, decideLabel=None):
  """Two lanes, there above and here below, with light drawn as slanted lines between them.

  events: dicts with kind ('order', 'act', 'arrive', 'decide') and the times they need. Labels are placed by the rule
  of Interface.md 12.6: each in priority order, at the first candidate position that overlaps no label already placed;
  a tick label with no room is dropped. On a narrow bar every label but the ticks and "Now" moves to a key below it.
  """
  em = 3.5 * mm
  font = em * 0.86
  narrow = widthPx < 110 * mm
  legend = []
  pad = 2.0 * mm
  left = pad + 0.5 * mm
  right = widthPx - pad - (6 * mm if offscale else 2 * mm)
  laneThere = (8.5 if narrow else 12.5) * mm
  laneHere = laneThere + (10 if narrow else 12) * mm
  height = laneHere + (9 if narrow else 7.5) * mm
  rows = {'caption': 3.6 * mm, 'aboveThere': laneThere - 2.4 * mm, 'belowThere': laneThere + 4.6 * mm,
          'aboveHere': laneHere - 2.0 * mm, 'belowHere': laneHere + 4.0 * mm}

  def X(t):
    return left + (right - left) * (t - now) / float(horizon - now)

  placed = []  # rectangles (x0, x1, row)
  texts = []

  def Width(text, size):
    return len(text) * size * 0.53 + 1.2 * mm

  def Place(text, x, rowNames, anchors, color, bold=False, size=font, optional=False):
    w = Width(text, size)
    for row in rowNames:
      for anchor in anchors:
        x0 = {'start': x, 'end': x - w, 'middle': x - w / 2}[anchor]
        x0 = min(max(x0, pad), widthPx - pad - w)
        if all(row != r or x0 + w <= a or x0 >= b for (a, b, r) in placed):
          placed.append((x0, x0 + w, row))
          texts.append(f'<text x="{x0:.1f}" y="{rows[row]:.1f}" fill="{color}" font-size="{size:.1f}" '
                       f'font-weight="{700 if bold else 400}">{text}</text>')
          return True
    if not optional:
      raise ValueError(f"no room for the label {text!r} at {x:.0f} w={w:.0f} in {rowNames}: {placed}")
    return False

  def Label(text, keyText, x, rowNames, anchors, color, bold=False):
    if narrow:
      if keyText:
        legend.append(keyText)
    else:
      Place(text, x, rowNames, anchors, color, bold)

  s = [f'<svg width="{widthPx:.0f}" height="{height:.0f}" viewBox="0 0 {widthPx:.0f} {height:.0f}" '
       f'style="display:block;font-family:inherit">']
  s.append(f'<rect x="0" y="0" width="{widthPx:.0f}" height="{height:.0f}" rx="{1.6 * mm:.1f}" fill="#0a0f1a" stroke="{COLORS["line"]}"/>')
  s.append('<defs><pattern id="hatch" width="6" height="6" patternUnits="userSpaceOnUse" patternTransform="rotate(45)">'
           f'<rect width="3" height="6" fill="{COLORS["standing"]}" opacity="0.45"/></pattern></defs>')
  for y in (laneThere, laneHere):
    s.append(f'<line x1="{left:.1f}" y1="{y:.1f}" x2="{right:.1f}" y2="{y:.1f}" stroke="#3a4560" stroke-width="2"/>')
  if narrow:
    s.append(f'<text x="{left:.1f}" y="{laneThere - 2.4 * mm:.1f}" fill="{COLORS["muted"]}" font-size="{font:.1f}">'
             f'<tspan font-weight="700">THERE</tspan> {there}</text>')
    s.append(f'<text x="{left:.1f}" y="{laneHere + 7.6 * mm:.1f}" fill="{COLORS["muted"]}" font-size="{font:.1f}">'
             f'<tspan font-weight="700">HERE</tspan> {here}</text>')
  else:
    s.append(f'<text x="{left:.1f}" y="{3.6 * mm:.1f}" fill="{COLORS["muted"]}" font-size="{font:.1f}"><tspan font-weight="700">THERE</tspan> '
             f'{there} · <tspan font-weight="700">HERE</tspan> {here}</text>')
    placed.append((0, left + Width(f'THERE {there} · HERE {here}', font), 'caption'))

  # Marks are obstacles too (Interface.md 12.6): a label never runs through a mark or a light line.
  half = 1.8 * mm
  for e in events:
    if e['kind'] == 'act':
      xt, xh = X(e['there']), X(e['here'])
      for row in ('belowThere', 'aboveHere'):
        placed.append((min(xt, xh) - half * 0.6, max(xt, xh) + half * 0.6, row))
    elif e['kind'] == 'arrive':
      xa = X(e['there'])
      placed.append((xa - half, xa + half, 'belowThere'))
    elif e['kind'] == 'decide':
      xd = X(e['at'])
      placed.append((xd - half, xd + half, 'aboveHere'))
    elif e['kind'] == 'order':
      for t in (e['sent'], e['lands'], e['result']):
        placed.append((X(t) - half, X(t) + half * 0.6, 'belowThere'))
        placed.append((X(t) - half, X(t) + half * 0.6, 'aboveHere'))
  xn = X(now)
  s.append(f'<line x1="{xn:.1f}" y1="{laneThere - 2 * mm:.1f}" x2="{xn:.1f}" y2="{laneHere + 1.5 * mm:.1f}" stroke="{COLORS["text"]}" stroke-width="1.5"/>')
  Place(f'Now {Clock(now)}', xn, ['belowHere'], ['start'], COLORS['text'], bold=True, size=em * 0.72)

  for e in events:
    kind = e['kind']
    if kind == 'order':
      x0, x1, x2 = X(e['sent']), X(e['lands']), X(e['result'])
      s.append(f'<path d="M{x0:.1f} {laneHere:.1f} L{x1:.1f} {laneThere:.1f} L{x2:.1f} {laneHere:.1f}" stroke="{COLORS["motion"]}" stroke-width="2.4" fill="none"/>')
      s.append(f'<path d="M{x1:.1f} {laneThere - 1.4 * mm:.1f} l{1.4 * mm:.1f} {1.4 * mm:.1f} l{-1.4 * mm:.1f} {1.4 * mm:.1f} l{-1.4 * mm:.1f} {-1.4 * mm:.1f} Z" fill="{COLORS["motion"]}"/>')
      s.append(f'<circle cx="{x2:.1f}" cy="{laneHere:.1f}" r="{1.2 * mm:.1f}" fill="{COLORS["motion"]}"/>')
      Label(e['landsLabel'], f'<span style="color:{COLORS["motion"]}">◆ {e["landsLabel"]} · ● {e["resultLabel"]}</span>',
            max(x1, x2) + 1.8 * mm, ['belowThere', 'aboveThere'], ['start'], COLORS['motion'])
      Label(e['resultLabel'], None, x2 + 1.8 * mm, ['aboveHere', 'belowThere'], ['start'], COLORS['motion'])
    elif kind == 'act':
      xt, xh = X(e['there']), X(e['here'])
      s.append(f'<rect x="{xt:.1f}" y="{laneThere - 1 * mm:.1f}" width="{right - xt:.1f}" height="{2 * mm:.1f}" fill="url(#hatch)"/>')
      s.append(f'<line x1="{xt:.1f}" y1="{laneThere:.1f}" x2="{xh:.1f}" y2="{laneHere:.1f}" stroke="{COLORS["standing"]}" stroke-width="1.6" stroke-dasharray="4 3"/>')
      s.append(f'<g transform="translate({xt - 1.6 * mm:.1f} {laneThere - 1.8 * mm:.1f}) scale({3.2 * mm / 16:.3f})">'
               f'<path d="M8 1 L14 3.5 V8 C14 11.5 11 14 8 15 C5 14 2 11.5 2 8 V3.5 Z" fill="{COLORS["standing"]}"/></g>')
      Label(e['label'], f'<span style="color:{COLORS["standing"]};font-weight:700">⛨ {e["label"].replace("standing orders act at", "standing orders")}</span>',
            xt, ['aboveThere', 'belowThere', 'caption'], ['end', 'middle', 'start'], COLORS['standing'], bold=True)
    elif kind == 'arrive':
      xa = X(e['there'])
      s.append(f'<path d="M{xa:.1f} {laneThere + 1.4 * mm:.1f} l{1.4 * mm:.1f} {1.4 * mm:.1f} l{-2.8 * mm:.1f} 0 Z" fill="{COLORS["needs"]}"/>')
      Label(e['label'], f'<span style="color:{COLORS["needs"]}">▲ {e["label"]}</span>',
            xa, ['belowThere', 'aboveThere', 'caption'], ['middle', 'end', 'start'], COLORS['needs'])
    elif kind == 'decide':
      x1, x2 = X(now), X(e['at'])
      y = laneHere + 1.6 * mm
      s.append(f'<path d="M{x1:.1f} {y:.1f} H{x2:.1f} M{x2:.1f} {y - 1.6 * mm:.1f} V{y + 0.4 * mm:.1f}" stroke="{COLORS["needs"]}" stroke-width="2.4" fill="none"/>')
      s.append(f'<path d="M{x2:.1f} {laneHere - 1.6 * mm:.1f} l{1.3 * mm:.1f} {1.3 * mm:.1f} l{-1.3 * mm:.1f} {1.3 * mm:.1f} l{-1.3 * mm:.1f} {-1.3 * mm:.1f} Z" fill="{COLORS["needs"]}"/>')
      Label(e['label'], f'<span style="color:{COLORS["needs"]};font-weight:700">▬ {e["label"]}</span>',
            x2 - 1.8 * mm, ['aboveHere'], ['end', 'start'], COLORS['needs'], bold=True)
  if offscale:
    xo = right + 1.5 * mm
    s.append(f'<path d="M{xo:.1f} {laneThere - 1.2 * mm:.1f} l{2 * mm:.1f} {1.2 * mm:.1f} l{-2 * mm:.1f} {1.2 * mm:.1f} Z" fill="{COLORS["warning"]}"/>')
    Label(offscale, f'<span style="color:{COLORS["warning"]}">▶ {offscale.replace(" ›", "")}</span>',
          widthPx - pad, ['belowThere', 'aboveThere', 'caption', 'aboveHere', 'belowHere'], ['end'], COLORS['warning'])
  for t in ticks:
    x = X(t)
    s.append(f'<line x1="{x:.1f}" y1="{laneHere - 1.2 * mm:.1f}" x2="{x:.1f}" y2="{laneHere + 1.2 * mm:.1f}" stroke="#3a4560"/>')
    Place(Clock(t, tickDay), x, ['belowHere'], ['middle'], '#6b7891', size=em * 0.72, optional=True)
  s.extend(texts)
  s.append('</svg>')
  if narrow:
    s.append('<div style="display:flex;flex-wrap:wrap;column-gap:0.9em;row-gap:0.1em;margin-top:0.4em">' + ''.join(legend) + '</div>')
  return ''.join(s)


# ── The two situations the mockups draw (Interface.md section 15) ───────────────────────────────

MON = 0
NOW_VESPER = 7 * 60 + 3          # Mon 07:03, the generated fortnight of HOSTED_RUN_SEED
NOW_DRILL = 7 * 60 + 20          # Mon 07:20, the one-raid run
WED = 2 * 1440


def VesperBar(widthPx, mm):
  return DelayBar(widthPx, mm, NOW_VESPER, 13 * 60, [8 * 60, 9 * 60, 10 * 60, 11 * 60, 12 * 60, 13 * 60],
                  'Vesper Works', 'aboard the court ship',
                  [{'kind': 'act', 'there': 9 * 60 + 50, 'here': 9 * 60 + 51, 'label': 'standing orders act at 09:50',
                    'anchor': 'end', 'dx': 1.5},
                   {'kind': 'arrive', 'there': 11 * 60 + 50, 'label': 'could arrive from 11:50', 'anchor': 'middle', 'dx': 0},
                   {'kind': 'decide', 'at': 9 * 60 + 48, 'label': 'change by 09:48'},
                   {'kind': 'order', 'sent': NOW_VESPER, 'lands': 7 * 60 + 5, 'result': 7 * 60 + 7,
                    'landsLabel': 'arrives 07:05', 'resultLabel': 'result 07:07', 'resultBelow': False}],
                  offscale='falls Thu 11:50 ›')


def DrillBar(widthPx, mm):
  return DelayBar(widthPx, mm, NOW_DRILL, WED + 6 * 60, [MON + 12 * 60, 1440, 1440 + 12 * 60, WED],
                  'Tuve', 'aboard the court ship',
                  [{'kind': 'act', 'there': WED + 2 * 60 + 58, 'here': WED + 3 * 60 + 18, 'label': 'standing orders act at Wed 02:58',
                    'anchor': 'end', 'dx': 1.5},
                   {'kind': 'arrive', 'there': WED + 4 * 60 + 57, 'label': 'could arrive from Wed 04:57', 'anchor': 'end', 'dx': 1.5},
                   {'kind': 'decide', 'at': WED + 2 * 60 + 38, 'label': 'decide by Wed 02:38'},
                   {'kind': 'order', 'sent': NOW_DRILL, 'lands': 7 * 60 + 37, 'result': 7 * 60 + 56,
                    'landsLabel': 'arrives 07:37', 'resultLabel': 'result 07:56', 'resultBelow': False}],
                  offscale='falls Sat ›', tickDay=True)


VESPER_SITUATION = ('Ships of strength 8 to 10 were seen burning hard toward Vesper at 06:59 there '
                    f'{Age("2 min old")}, 1.5 million km out. They could reach Vesper Works from 11:50 and Vesper Cut from 12:17.')
VESPER_SITUATION_SHORT = (f'Strength 8 to 10, burning hard, seen 06:59 there {Age("2 min old")}. Could reach Vesper Works '
                          'from 11:50 and Vesper Cut from 12:17.')
VESPER_WHY = ("This came up with less than 6 hours' warning, which is shorter than the time between visits, so Vesper's "
              + Term('standing order') + ' handles it. You can still change that order until 09:48.')
VESPER_HAVE = ('<b>What you have there:</b> the Vesper Guard, strength 3, at Vesper Works (as of 07:00). '
               '<b>Help:</b> standing orders send it once a siege starts. <span class="link">Change…</span>')


def VesperOptions(compact=False):
  return ''.join([
    Option('Raise the alert', ('ships stay in port and the guard stays home; Vesper makes a quarter less until it is over.' if compact else
                               'freighters stay in port and the guard stays home. Vesper Works and Vesper Cut make a quarter less until it is over.'),
           'you learn nothing more about them.', on=True, badge=True, compact=compact,
           line='Ships stay in port; the guard stays home.'),
    Option('Scout them', 'one ship of the Vesper Guard flies past them without stopping and reports who they are and how strong.',
           'that ship is away for the round trip, and the guard is one smaller meanwhile.', compact=compact,
           line='One ship flies past and reports back.'),
    Option('Meet them outside', 'the guard goes out and fights them on their way in, if the odds are within your limit.',
           'it fights without its walls.',
           now='3 against 8 to 10 is worse than your limit of up to 3 to 2 against, so the guard would stay in and raise the alert.',
           compact=compact, line='Now it would stay in: odds over your limit.'),
  ])


def WhyFold(text):
  return f'<p class="link">{text} ›</p>'


def VesperCard(device, barWidth, pinned=False):
  mm = device['mm']
  button = ('<div class="row" style="flex-wrap:wrap"><span class="btn primary">Keep standing orders</span>'
            '<span class="btn">Compare outcomes</span><span class="btn quiet">Show on map</span></div>')
  compact = device is PHONE
  situation = VESPER_SITUATION_SHORT if compact else VESPER_SITUATION
  why = WhyFold('Why is this yours to change?') if compact else f'<p class="muted">{VESPER_WHY}</p><p>{VESPER_HAVE}</p>'
  return f'''<div class="card open">
  <div class="top"><span class="tag needs">{Icon("yours")}Yours to change</span><span class="chip needs">Change by 09:48</span></div>
  <h2>Unknown ships heading for Vesper</h2>
  <p>{situation}</p>
  {why}
  <div class="question">How should Vesper meet them?</div>
  {VesperOptions(True)}
  <p class="ifnothing"><b>If you do nothing:</b> standing orders raise the alert at Vesper Works at 09:50 and at Vesper Cut at 10:17.</p>
  {VesperBar(barWidth, mm)}
  {'<div class="row"><span class="btn">Compare outcomes</span><span class="btn quiet">Map</span></div>' if pinned else button}
</div>'''


# ── Briefing ────────────────────────────────────────────────────────────────────────────────────

def VesperHeadline():
  return ('<div class="headline"><h1>Raiders are heading for Vesper. Standing orders will meet them.</h1>'
          '<p><span class="accentline">You can change that until <b>09:48</b>.</span> Nothing else needs you.</p></div>')


def VesperListCards(chosen=True):
  return ''.join([
    Group('YOURS TO CHANGE'),
    Card('yours', 'Yours to change', 'Change by 09:48', 'Unknown ships heading for Vesper',
         ['Strength 8 to 10, burning hard. Standing orders raise the alert at 09:50. Could reach Vesper Works from 11:50.'],
         chosen=chosen, chipNeeds=True).replace('tag yours', 'tag needs'),
    Group('IN MOTION'),
    Card('motion', 'In motion', 'Arrives Thu 07:00', 'R-1 bound for Pale Harbor',
         ['Relief of strength 2, sent before the week began.']),
    Card('motion', 'In motion', 'Arrives Tue 07:00', 'You, aboard the court ship',
         ['Bound for Vesper Works. From there, Vesper is seconds away and Home 20 min.']),
    Group('HANDLED FOR YOU'),
    Card('standing', 'Handled for you', 'Since 07:00', 'Nothing else has reached you yet',
         ['Home is 17 min away and the Pale 4 h 59 min: their news is still on its way.']),
  ])


def AimsLine():
  return ('<div class="card" style="padding:calc(0.8*var(--gap)) calc(1.2*var(--gap))"><p><b>Aims:</b> find and strike the raiders\' '
          'base · bring the Farpoint consignment home <span class="link">›</span></p></div>')


def BriefingDecisionPhoneList():
  body = (TopBar(PHONE, 'Mon 07:03', 'aboard the court ship') + VesperHeadline() +
          '<div class="pane stack" style="padding-top:0">' + AimsLine() + VesperListCards(chosen=False) + '</div>' +
          BottomTabs('brief', dot=True))
  return Page(PHONE, 'Briefing, phone', body)


def BriefingDecisionPhone():
  width = PHONE['width'] - 2 * 2 * PHONE['mm'] - 2 * 2.4 * PHONE['mm'] - 2
  body = (TopBar(PHONE, 'Mon 07:03', 'aboard the court ship') +
          '<div class="pane stack"><span class="btn quiet" style="align-self:flex-start;padding-left:0">‹ Briefing</span>' +
          VesperCard(PHONE, width, pinned=True) +
          '</div>' +
          '<div class="footer"><span class="btn primary wide">Keep standing orders</span>'
          '<div class="btnnote">Keeping sends nothing.</div></div>' +
          BottomTabs('brief', dot=True))
  return Page(PHONE, 'Briefing with a decision open, phone', body, tall=True)


def BriefingDecisionTablet():
  mm = TABLET['mm']
  right = TABLET['width'] * 0.56 - 2 * 2 * mm - 2 * 2.4 * mm
  body = (TopBar(TABLET, 'Mon 07:03', 'aboard the court ship, bound for Vesper Works', nextNews=None) + TopTabs('brief', False, mapButton=True) +
          VesperHeadline() +
          f'<div class="body"><div class="pane stack" style="flex:0.44">{AimsLine()}{VesperListCards()}</div>'
          f'<div class="pane stack" style="flex:0.56">{VesperCard(TABLET, right)}</div></div>')
  return Page(TABLET, 'Briefing with a decision open, tablet', body, tall=True)


def BriefingDecisionDesktop():
  mm = DESKTOP['mm']
  mid = DESKTOP['width'] * 0.36 - 2 * 2 * mm - 2 * 2.4 * mm
  body = (TopBar(DESKTOP, 'Mon 07:03', 'aboard the court ship, bound for Vesper Works (arrives Tue 07:00)', nextNews=None) +
          '<div class="body"><div class="stack" style="flex:0.64;min-width:0">' + TopTabs('brief', False) + VesperHeadline() +
          f'<div class="body" style="padding:0"><div class="pane stack" style="flex:0.44">{AimsLine()}{VesperListCards()}</div>'
          f'<div class="pane stack" style="flex:0.56">{VesperCard(DESKTOP, mid)}</div></div></div>'
          f'<div class="pane map" style="flex:0.36;border-left:1px solid var(--line)">{MapPane(DESKTOP, DESKTOP["width"] * 0.36, 940, compact=True)}</div></div>')
  return Page(DESKTOP, 'Briefing with a decision open, desktop', body)


# The all-quiet Briefing: the one-raid run at Thu 07:01, after a standing-order change to the Pale.

def QuietHeadline():
  return ('<div class="headline"><h1>All quiet. Next news at 17:00.</h1>'
          '<p>Nothing needs you. Since Wed 07:00: the raid on Home is over.</p></div>')


def QuietCards(device):
  hint = ''
  if device is not DESKTOP:
    hint = ('<div class="popover" style="position:relative;border-color:var(--motion)"><b>You can go.</b>'
            '<span>Nothing needs you. The game tells you when the next news is due.</span>'
            '<span class="btn quiet" style="align-self:flex-end">Got it</span></div>')
  return ''.join([
    hint,
    '<div class="row" style="flex-wrap:wrap"><span class="btn">Plan an operation</span><span class="btn quiet">Look at your regions</span></div>',
    Group('IN MOTION'),
    Card('motion', 'In motion', 'Due 17:00', 'Standing-order change for the Pale',
         ['Unknown ships: scout them. Arrives at the Pale 12:00 there; confirmed here 17:00.']),
    Group('HANDLED FOR YOU'),
    Card('standing', 'Handled for you', 'Heard Wed 15:38', 'Raid on Home: over',
         ['Raiders reached Tuve at Wed 10:46 there. Standing orders held Tuve and sent help. The raiders left at 15:18, '
          'strength now 1 to 3. The Home Squadron is down to 3 from 6.']),
    Card('standing', 'Handled for you', 'Heard Wed 12:19', 'Convoy V-7: kept going',
         ['Standing orders kept it going on Tue 10:00. It arrived at Halla at Wed 12:00.']),
  ])


def QuietPhone():
  body = (TopBar(PHONE, 'Thu 07:01', 'aboard the court ship') + QuietHeadline() +
          '<div class="pane stack" style="padding-top:0">' + QuietCards(PHONE) + '</div>' + BottomTabs('brief'))
  return Page(PHONE, 'All-quiet Briefing, phone', body)


def QuietOpenReport(device):
  return f'''<div class="card open">
  <div class="top"><span class="tag standing">{Icon("standing")}Handled for you</span><span class="chip">Heard Wed 15:38</span></div>
  <h2>Raid on Home: over</h2>
  <p>Ships of strength 5 to 7 reached Tuve at Wed 10:46 there {Age("20 min old")}. Its siege began.</p>
  <div class="kv">
    <span class="muted">10:46</span><span>{Icon("standing")} Standing orders sent help once the siege started.</span>
    <span class="muted">11:46</span><span>{Icon("standing")} Standing orders: Tuve holds out.</span>
    <span class="muted">15:18</span><span>The raiders left, strength now 1 to 3. The siege is over.</span>
  </div>
  <p><b>Why:</b> Home's standing orders, "send help once the siege starts" and "hold out". The Home Squadron and the escort went to Tuve.</p>
  <p><b>What it cost:</b> the Home Squadron is down to 3 from 6. Brask and Tuve are now on their own: help 4 days 10 h away.</p>
  <div class="row"><span class="btn">Change standing orders</span><span class="btn quiet">Show on map</span></div>
</div>'''


def QuietTablet():
  body = (TopBar(TABLET, 'Thu 07:01', 'aboard the court ship', nextNews='17:00') + TopTabs('brief', False, mapButton=True) + QuietHeadline() +
          f'<div class="body"><div class="pane stack" style="flex:0.48">{QuietCards(TABLET)}</div>'
          f'<div class="pane stack" style="flex:0.52">{QuietOpenReport(TABLET)}</div></div>')
  return Page(TABLET, 'All-quiet Briefing, tablet', body)


def QuietDesktop():
  body = (TopBar(DESKTOP, 'Thu 07:01', 'aboard the court ship', nextNews='17:00') +
          '<div class="body"><div class="stack" style="flex:0.64;min-width:0">' + TopTabs('brief', False) + QuietHeadline() +
          f'<div class="body" style="padding:0"><div class="pane stack" style="flex:0.5">{QuietCards(DESKTOP)}</div>'
          f'<div class="pane stack" style="flex:0.5">{QuietOpenReport(DESKTOP)}</div></div></div>'
          f'<div class="pane map" style="flex:0.36;border-left:1px solid var(--line)">{MapPane(DESKTOP, DESKTOP["width"] * 0.36, 940, compact=True, quiet=True)}</div></div>')
  return Page(DESKTOP, 'All-quiet Briefing, desktop', body)


# ── Regions ─────────────────────────────────────────────────────────────────────────────────────

def Place(shape, name, line):
  return f'<div class="place"><span class="shape">{Icon(shape, COLORS["text"])}</span><span><b>{name}</b> — {line}</span></div>'


def RegionCard(name, light, lightWidth, status, places, forces, stores, chosen=False):
  return f'''<div class="card{" chosen" if chosen else ""}">
  <div class="top"><h2>{name}</h2><span class="light" style="min-width:{lightWidth}em">{light}</span></div>
  <p>{status}</p>
  {''.join(places)}
  <p><span class="muted">Forces:</span> {forces}</p>
  <p><span class="muted">Stores:</span> {stores}</p>
</div>'''


def RegionCards(chosen=True):
  return ''.join([
    RegionCard('Vesper', '2 min', 3.2, f'<span class="tag needs">{Icon("yours")}Raiders heading for it</span> · change by 09:48',
               [Place('alone', 'Vesper Works', 'on its own: help 4 days 10 h away'), Place('holds', 'Vesper Cut', 'holds without you')],
               'the Vesper Guard 3 · the court ship 1, arriving Tue 07:00', 'no report yet', chosen),
    RegionCard('Home', '17 min', 5.0, f'<span class="tag standing">{Icon("standing")}Quiet</span>',
               [Place('reach', 'Halla', 'help can reach it: 4 days 10 h'), Place('holds', 'Brask', 'holds without you'),
                Place('holds', 'Tuve', 'holds without you')],
               'the Home Squadron 6 · the escort 2', 'no report yet'),
    RegionCard('The Pale', '4 h 59 min', 9.0, f'<span class="tag standing">{Icon("standing")}Quiet</span> · reports once a day, at 07:00',
               [Place('alone', 'Pale Harbor', 'on its own: help 17 days 9 h away'), Place('holds', 'Farpoint', 'holds without you')],
               'the Pale Guard 2 · R-1 2, arriving Thu 07:00', 'no report yet'),
  ])


def RegionsPhone():
  body = (TopBar(PHONE, 'Mon 07:03', 'aboard the court ship') +
          '<div class="pane stack"><p class="muted">Nearest first, by how long news takes to reach you.</p>' + RegionCards(False) +
          '</div><div class="footer"><span class="btn primary wide">New operation</span></div>' + BottomTabs('regions', dot=True))
  return Page(PHONE, 'Regions, phone', body, tall=True)


def VesperDetail():
  return f'''<div class="card open">
  <div class="top"><h2>Vesper</h2><span class="light" style="min-width:3.2em">2 min</span></div>
  <p class="muted">A cluster of icy rocks. News from it takes 2 min to reach you; an order takes 2 min to arrive.</p>
  <p><span class="tag needs">{Icon("yours")}Raiders heading for it</span> · <span class="link">open the card ›</span></p>
  <div class="divider"></div>
  <h3>Places</h3>
  {Place('alone', 'Vesper Works', 'on its own: help 4 days 10 h away. Governor, propellant plant.')}
  {Place('holds', 'Vesper Cut', 'holds without you. Ice mine.')}
  <div class="divider"></div>
  <h3>Forces</h3>
  <div class="row"><span><b>The Vesper Guard</b> · strength 3 · at Vesper Works · as of 07:00</span><span class="spacer"></span><span class="btn">New operation</span></div>
  <div class="row"><span><b>The court ship</b> · strength 1 · you are aboard · arrives Tue 07:00</span></div>
  <div class="divider"></div>
  <h3>Stores</h3>
  <p class="muted">No report yet.</p>
  <div class="divider"></div>
  <div class="row"><span><b>{Term("Standing orders")}</b> · all the defaults · fight only at up to 3 to 2 against</span><span class="spacer"></span><span class="btn">Standing orders</span></div>
</div>'''


def RegionsDesktop():
  body = (TopBar(DESKTOP, 'Mon 07:03', 'aboard the court ship, bound for Vesper Works (arrives Tue 07:00)', nextNews=None) +
          '<div class="body"><div class="stack" style="flex:0.64;min-width:0">' + TopTabs('regions', False, badge='1') +
          '<div class="body" style="padding:0"><div class="pane stack" style="flex:0.48"><p class="muted">Nearest first, by how long news takes to reach you.</p>' +
          RegionCards() + '<span class="btn primary" style="align-self:flex-start">New operation</span></div>'
          f'<div class="pane stack" style="flex:0.52">{VesperDetail()}</div></div></div>'
          f'<div class="pane map" style="flex:0.36;border-left:1px solid var(--line)">{MapPane(DESKTOP, DESKTOP["width"] * 0.36, 940, compact=True, region=True)}</div></div>')
  return Page(DESKTOP, 'Regions, desktop', body)


# ── Standing orders ─────────────────────────────────────────────────────────────────────────────

def StandingSection(title, when, options, chosen, changed=None):
  rows = []
  for index, (name, does) in enumerate(options):
    on = index == (changed if changed is not None else chosen)
    rows.append(Option(name, does, None, on=on, default=index == (1 if title == 'When to fight' else 0)))
  note = ''
  if changed is not None:
    note = f'<p class="tag motion" style="font-weight:400">{Icon("motion")}<span>Changing to <b>{options[changed][0]}</b> · not sent yet</span></p>'
  return f'<div class="stack" style="gap:calc(0.6*var(--gap))"><h3 style="font-size:calc(1.15*var(--em))">{title}</h3><p class="muted">{when}</p>{"".join(rows)}{note}</div>'


def StandingSections(compact=False):
  sections = [
    ('When to fight', "How far outnumbered Vesper's forces may be and still fight. Worse than this, they refuse battle and stay inside the walls.",
     [('Even odds or better', 'Fight only if not outnumbered.'), ('Up to 3 to 2 against', 'Fight when outnumbered by up to half again.'),
      ('Up to 2 to 1 against', 'Fight when outnumbered by up to twice.'), ('At any odds', 'Always fight.')], 1, None),
    ('Unknown ships heading for a place', "Ships nobody has identified could reach one of Vesper's places within a day.",
     [('Raise the alert', 'Freighters stay in port and the guard stays home; the place makes a quarter less until it is over.'),
      ('Scout them', 'One ship flies past them without stopping and reports who they are and how strong.'),
      ('Meet them outside', 'The guard goes out and fights them on their way in, if the odds allow.')], 0, 1),
    ('A place under siege', 'Raiders are at a place and its siege clock is running.',
     [('Hold out', 'The place keeps its people and stores and waits for help.'),
      ('Evacuate and burn the stores', "In the siege's last six hours everyone leaves and the stores are destroyed."),
      ('Pay them to leave', 'Raiders only: 20 materials the first time in a region, double each time after.')], 0, None),
    ('Help for a threatened place', "Whether Vesper's reserve goes to a threatened place of its own, and when.",
     [('Send help once the siege starts', 'A feint cannot draw it away; it fights without being dug in.'),
      ('Send help at once', 'Leaves on the sighting; a feint can draw it away.'),
      ('Keep help at home', 'The reserve moves only on your order.')], 0, None),
  ]
  if not compact:
    sections += [
      ('A convoy in danger', 'Something is waiting in the approach a convoy bound for Vesper is about to enter.',
       [('Keep going', 'The convoy arrives as planned.'), ('Wait outside a day', 'It holds back and arrives up to a day late.'),
        ('Turn back', 'Only before the halfway point; nothing is delivered.')], 0, None),
      ('Running low', "One of Vesper's stores will run dry within 10 days.",
       [('Ration', 'Use and output are halved until the next delivery.'),
        ('Rush a delivery', 'The nearest region with stock sends its spare freighter fast.'),
        ('Buy from the trader', '30 propellant for 120 materials, delivered at its next call.')], 0, None),
    ]
  return ''.join(StandingSection(*s) for s in sections)


def StandingHeader():
  return ('<div class="stack" style="gap:calc(0.5*var(--gap))"><div class="row"><h2 style="font-size:calc(1.5*var(--em))">'
          'Vesper\'s standing orders</h2><span class="light" style="min-width:3.2em">2 min</span></div>'
          '<p class="muted">What Vesper\'s commanders do when no order from you can arrive in time. A change reaches Vesper in 2 min '
          'and is confirmed here 2 min after that.</p></div>')


def StandingFooter():
  return ('<div class="footer"><div class="row"><span class="btn primary">Send 1 change to Vesper</span>'
          '<span class="btn quiet">Undo changes</span></div><div class="btnnote">Arrives there 07:05 · confirmed here 07:07. '
          'It would decide the raid now heading for Vesper.</div></div>')


def StandingPhone():
  body = (TopBar(PHONE, 'Mon 07:03', 'aboard the court ship') +
          '<div class="pane stack"><span class="btn quiet" style="align-self:flex-start;padding-left:0">‹ Vesper</span>' +
          StandingHeader() + StandingSections() + '</div>' + StandingFooter() + BottomTabs('regions', dot=True))
  return Page(PHONE, 'Standing orders, phone', body, tall=True)


def StandingDesktop():
  body = (TopBar(DESKTOP, 'Mon 07:03', 'aboard the court ship, bound for Vesper Works (arrives Tue 07:00)', nextNews=None) +
          '<div class="body"><div class="stack" style="flex:0.64;min-width:0">' + TopTabs('regions', False, badge='1') +
          '<div class="body" style="padding:0"><div class="pane stack" style="flex:0.36">' + RegionCards() + '</div>'
          '<div class="stack" style="flex:0.64;min-width:0;border-left:1px solid var(--line)"><div class="pane stack">'
          '<span class="btn quiet" style="align-self:flex-start;padding-left:0">‹ Vesper</span>' + StandingHeader() +
          '<div style="display:grid;grid-template-columns:1fr 1fr;gap:var(--gap)">' + StandingSections(compact=True) + '</div>'
          '<p class="muted">A convoy in danger: keep going (default) · Running low: ration (default) <span class="link">Show ›</span></p>'
          '</div>' + StandingFooter() + '</div></div></div>'
          f'<div class="pane map" style="flex:0.36;border-left:1px solid var(--line)">{MapPane(DESKTOP, DESKTOP["width"] * 0.36, 940, compact=True, region=True)}</div></div>')
  return Page(DESKTOP, 'Standing orders, desktop', body)


# ── What's coming ───────────────────────────────────────────────────────────────────────────────

def Strip(widthPx, mm, start, length, marks, labels, title):
  """A strip from now for length minutes; marks are (minute, kind, tailMinutes); labels (minute, text, row)."""
  em = 3.5 * mm
  pad = 2.5 * mm
  height = 21 * mm
  y = 9 * mm
  left, right = pad, widthPx - pad

  def X(t):
    return left + (right - left) * (t - start) / float(length)

  s = [f'<svg width="{widthPx:.0f}" height="{height:.0f}" style="display:block;font-size:{em * 0.8:.1f}px">']
  s.append(f'<rect width="{widthPx:.0f}" height="{height:.0f}" rx="{1.6 * mm:.1f}" fill="#0a0f1a" stroke="{COLORS["line"]}"/>')
  s.append(f'<text x="{left:.1f}" y="{3.6 * mm:.1f}" fill="{COLORS["muted"]}" font-weight="700">{title}</text>')
  s.append(f'<line x1="{left:.1f}" y1="{y + 2 * mm:.1f}" x2="{right:.1f}" y2="{y + 2 * mm:.1f}" stroke="#3a4560" stroke-width="2"/>')
  step = 180 if length <= 1440 else 1440
  t = start - start % step + step
  while t <= start + length:
    x = X(t)
    s.append(f'<line x1="{x:.1f}" y1="{y + 1 * mm:.1f}" x2="{x:.1f}" y2="{y + 3 * mm:.1f}" stroke="#3a4560"/>')
    s.append(f'<text x="{x:.1f}" y="{y + 6.4 * mm:.1f}" fill="#6b7891" text-anchor="middle" font-size="{em * 0.7:.1f}">'
             f'{Clock(t, False) if length <= 1440 else ["Mon", "Tue", "Wed", "Thu", "Fri", "Sat", "Sun"][(t // 1440) % 7]}</text>')
    t += step
  s.append(f'<line x1="{left:.1f}" y1="{y - 1 * mm:.1f}" x2="{left:.1f}" y2="{y + 4 * mm:.1f}" stroke="{COLORS["text"]}" stroke-width="2"/>')
  for minute, kind, tail in marks:
    x = X(minute)
    c = {'arrive': COLORS['needs'], 'own': COLORS['own'], 'act': COLORS['standing'], 'decide': COLORS['needs']}[kind]
    if tail:
      s.append(f'<line x1="{x:.1f}" y1="{y + 2 * mm:.1f}" x2="{X(minute + tail):.1f}" y2="{y + 4.2 * mm:.1f}" stroke="{c}" stroke-dasharray="3 2"/>')
    if kind == 'decide':
      s.append(f'<path d="M{x:.1f} {y:.1f} l{1.4 * mm:.1f} {2 * mm:.1f} l{-1.4 * mm:.1f} {2 * mm:.1f} l{-1.4 * mm:.1f} {-2 * mm:.1f} Z" fill="{c}"/>')
    elif kind == 'act':
      s.append(f'<g transform="translate({x - 1.6 * mm:.1f} {y + 0.3 * mm:.1f}) scale({3.4 * mm / 16:.3f})"><path d="M8 1 L14 3.5 V8 C14 11.5 11 14 8 15 C5 14 2 11.5 2 8 V3.5 Z" fill="{c}"/></g>')
    else:
      s.append(f'<path d="M{x - 1.4 * mm:.1f} {y + 0.2 * mm:.1f} L{x + 1.6 * mm:.1f} {y + 2 * mm:.1f} L{x - 1.4 * mm:.1f} {y + 3.8 * mm:.1f} Z" fill="{c}"/>')
  for minute, text, row in labels:
    s.append(f'<text x="{X(minute):.1f}" y="{y - 1.6 * mm - row * 3.6 * mm + 3.6 * mm * (row > 0):.1f}" fill="{COLORS["text"]}" '
             f'text-anchor="middle">{text}</text>')
  s.append('</svg>')
  return ''.join(s)


def ComingItems():
  def Item(time, where, kind, text, shapeColor=None):
    return (f'<div class="item"><span class="t">{time}<small>{where}</small></span><span>{Icon(kind, shapeColor, "1.2em")}</span>'
            f'<span>{text}</span></div>')
  return ''.join([
    '<div class="dayhead">TODAY</div>',
    Item('09:48', 'here', 'needs', '<b>Last moment to change Vesper\'s standing orders</b> for this raid. <span class="link">Open the card ›</span>'),
    Item('09:50', 'there', 'standing', 'Standing orders act at <b>Vesper Works</b>: raise the alert.'),
    Item('10:17', 'there', 'standing', 'Standing orders act at <b>Vesper Cut</b>: raise the alert.'),
    Item('11:50', 'there', 'warning', 'Raiders could reach <b>Vesper Works</b>, at the earliest.', COLORS['needs']),
    Item('12:17', 'there', 'warning', 'Raiders could reach <b>Vesper Cut</b>, at the earliest.', COLORS['needs']),
    '<div class="dayhead">TOMORROW</div>',
    Item('07:00', 'here', 'motion', 'You arrive at <b>Vesper Works</b> aboard the court ship. Vesper is then seconds away, Home 20 min.',
         COLORS['own']),
    '<div class="dayhead">THURSDAY</div>',
    Item('07:00', 'there', 'motion', '<b>R-1</b> arrives at Pale Harbor. You hear of it from 11:59.', COLORS['own']),
  ])


def ComingStrips(widthPx, mm, both=True):
  day = Strip(widthPx, mm, NOW_VESPER, 1440,
              [(9 * 60 + 48, 'decide', 0), (9 * 60 + 50, 'act', 1), (10 * 60 + 17, 'act', 2), (11 * 60 + 50, 'arrive', 1),
               (12 * 60 + 17, 'arrive', 2), (1440 + 7 * 60, 'own', 0)],
              [(10 * 60 + 50, 'Vesper 09:48–12:17', 0), (1440 + 4 * 60, 'you arrive', 0)], 'NEXT 24 HOURS')
  if not both:
    return day
  fortnight = Strip(widthPx, mm, NOW_VESPER, 14 * 1440,
                    [(12 * 60, 'arrive', 0), (1440 + 7 * 60, 'own', 0), (3 * 1440 + 7 * 60, 'own', 300)],
                    [(3 * 1440 + 7 * 60, 'R-1 at Pale Harbor', 0)], 'NEXT 14 DAYS')
  return day + '<div style="height:var(--gap)"></div>' + fortnight


def ComingPhone():
  width = PHONE['width'] - 4 * PHONE['mm'] - 2
  body = (TopBar(PHONE, 'Mon 07:03', 'aboard the court ship') +
          '<div class="pane stack"><div class="row"><h2 style="font-size:calc(1.5*var(--em))">What\'s coming</h2><span class="spacer"></span>'
          '<span class="btn" style="padding:0 0.7em;background:var(--raised)">24 h</span><span class="btn quiet">14 days</span></div>' +
          ComingStrips(width, PHONE['mm'], both=False) + ComingItems() + '</div>' + BottomTabs('coming', dot=True))
  return Page(PHONE, "What's coming, phone", body, tall=True)


def ComingDesktop():
  width = DESKTOP['width'] * 0.64 - 4 * DESKTOP['mm'] - 2
  body = (TopBar(DESKTOP, 'Mon 07:03', 'aboard the court ship, bound for Vesper Works (arrives Tue 07:00)', nextNews=None) +
          '<div class="body"><div class="stack" style="flex:0.64;min-width:0">' + TopTabs('coming', False, badge='1') +
          '<div class="pane stack"><h2 style="font-size:calc(1.5*var(--em))">What\'s coming</h2>' + ComingStrips(width, DESKTOP['mm']) +
          ComingItems() + '</div></div>'
          f'<div class="pane map" style="flex:0.36;border-left:1px solid var(--line)">{MapPane(DESKTOP, DESKTOP["width"] * 0.36, 940, compact=True)}</div></div>')
  return Page(DESKTOP, "What's coming, desktop", body)


# ── The map ─────────────────────────────────────────────────────────────────────────────────────

def MapPane(device, widthPx, heightPx, compact=False, legend=False, region=False, quiet=False, captionBottom=False, drill=False):
  """The Home and Vesper framing, drawn as a schematic: positions are illustrative, words and times are the engine's."""
  mm = device['mm']
  em = 3.5 * mm
  w, h = widthPx, heightPx
  sx = w / 600.0
  sy = h / 900.0

  def P(x, y):
    return x * sx, y * sy

  s = [f'<svg width="{w:.0f}" height="{h:.0f}" style="display:block;font-size:{em:.1f}px">']
  s.append(f'<rect width="{w:.0f}" height="{h:.0f}" fill="#03050a"/>')
  ax, ay = P(110, 760)
  s.append(f'<circle cx="{ax:.1f}" cy="{ay:.1f}" r="{460 * sx:.1f}" fill="none" stroke="#1a2236" stroke-width="1.2"/>')
  s.append(f'<circle cx="{ax:.1f}" cy="{ay:.1f}" r="{720 * sx:.1f}" fill="none" stroke="#1a2236" stroke-width="1.2"/>')
  hx, hy = P(380, 470)
  vx, vy = P(470, 175)
  # Courses: the court ship's plan, contact 8's course toward Vesper, contact 7 toward Home.
  cx, cy = P(428, 316)
  s.append(f'<line x1="{hx:.1f}" y1="{hy:.1f}" x2="{vx:.1f}" y2="{vy:.1f}" stroke="{COLORS["own"]}" stroke-width="2" opacity="0.75"/>')
  k8x, k8y = P(395, 105)
  if not drill:
    s.append(f'<line x1="{k8x:.1f}" y1="{k8y:.1f}" x2="{vx - 10 * sx:.1f}" y2="{vy - 5 * sy:.1f}" stroke="{COLORS["contact"]}" stroke-width="2.2"/>')
  k7x, k7y = P(120, 230)
  if not quiet:
    s.append(f'<line x1="{k7x:.1f}" y1="{k7y:.1f}" x2="{hx - 30 * sx:.1f}" y2="{hy - 40 * sy:.1f}" stroke="{COLORS["contact"]}" stroke-width="2" opacity="0.6"/>')
  # Bodies.
  for (bx, by, r) in ((380, 470, 9), (400, 495, 4), (355, 482, 4), (372, 448, 4)):
    px, py = P(bx, by)
    s.append(f'<circle cx="{px:.1f}" cy="{py:.1f}" r="{r * sx * 1.3:.1f}" fill="{COLORS["body"]}"/>')
  for (bx, by, r) in ((470, 175, 6), (488, 192, 4)):
    px, py = P(bx, by)
    s.append(f'<circle cx="{px:.1f}" cy="{py:.1f}" r="{r * sx * 1.3:.1f}" fill="{COLORS["body"]}"/>')
  if region:
    s.append(f'<circle cx="{vx + 6 * sx:.1f}" cy="{vy + 6 * sy:.1f}" r="{48 * sx:.1f}" fill="none" stroke="{COLORS["accent"]}" stroke-width="2" stroke-dasharray="6 4"/>')
  # Own forces: squares at Halla, the court ship on its plan, the Vesper Guard at Vesper Works.
  size = 2.6 * mm
  for (fx, fy) in ((hx + 14 * sx, hy - 14 * sy), (vx - 14 * sx, vy + 12 * sy)):
    s.append(f'<rect x="{fx - size / 2:.1f}" y="{fy - size / 2:.1f}" width="{size:.1f}" height="{size:.1f}" fill="{COLORS["own"]}"/>')
  s.append(f'<rect x="{cx - size / 2:.1f}" y="{cy - size / 2:.1f}" width="{size:.1f}" height="{size:.1f}" fill="none" stroke="{COLORS["own"]}" stroke-width="2"/>')
  s.append(f'<circle cx="{cx:.1f}" cy="{cy:.1f}" r="{0.6 * mm:.1f}" fill="{COLORS["own"]}"/>')
  # Contacts.
  if not quiet:
    s.append(f'<circle cx="{k7x:.1f}" cy="{k7y:.1f}" r="{1.4 * mm:.1f}" fill="{COLORS["contact"]}"/>')
  else:
    s.append(f'<circle cx="{hx - 70 * sx:.1f}" cy="{hy + 60 * sy:.1f}" r="{1.4 * mm:.1f}" fill="{COLORS["contact"]}"/>')
  if not drill:
    s.append(f'<circle cx="{k8x:.1f}" cy="{k8y:.1f}" r="{1.6 * mm:.1f}" fill="{COLORS["contact"]}"/>')
  elif not quiet:
    s.append(f'<circle cx="{k7x:.1f}" cy="{k7y:.1f}" r="{3.6 * mm:.1f}" fill="none" stroke="{COLORS["text"]}" stroke-width="2"/>')
  if not quiet and not region and not drill:
    s.append(f'<circle cx="{k8x:.1f}" cy="{k8y:.1f}" r="{3.6 * mm:.1f}" fill="none" stroke="{COLORS["text"]}" stroke-width="2"/>')

  def Label(x, y, text, bold=False, color=COLORS['text'], anchor='start'):
    s.append(f'<text x="{x:.1f}" y="{y:.1f}" fill="{color}" text-anchor="{anchor}" font-weight="{700 if bold else 400}">{text}</text>')

  phone = device is PHONE
  Label(hx + 4 * sx, hy + 34 * sy + em, 'Home', color=COLORS['muted'])
  if not phone:
    # On the phone these have no room and are dropped; their marks keep their targets (Interface.md 8.3).
    Label(hx + 22 * sx, hy - 12 * sy, 'Home Squadron, escort')
    Label(vx + 28 * sx, vy + 30 * sy, 'Vesper', color=COLORS['muted'])
    Label(vx - 24 * sx, vy + 22 * sy + em, 'Vesper Guard', anchor='end')
  Label(cx - 3 * mm, cy + 0.35 * em, 'You · the court ship', anchor='end')
  if not quiet:
    if phone:
      Label(k7x - 2 * mm, k7y + 4.2 * mm + 0.7 * em, 'Contact 7', bold=drill)
    else:
      Label(k7x + 4.4 * mm, k7y - 1.6 * mm, 'Contact 7 · in sight', bold=drill)
    if not drill:
      Label(k8x - 4.6 * mm, k8y - 2.6 * mm, 'Contact 8 · in sight', bold=not region, anchor='end')
  else:
    Label(hx - 70 * sx - 2.6 * mm, hy + 60 * sy + 0.35 * em, 'Contact 7 · in sight', anchor='end')
    if not drill:
      Label(k8x - 2.6 * mm, k8y - 2.6 * mm, 'Contact 8 · in sight', anchor='end')
  # Scale bar.
  bx, by = P(30, 640 if device is PHONE else 860)
  s.append(f'<line x1="{bx:.1f}" y1="{by:.1f}" x2="{bx + 120 * sx:.1f}" y2="{by:.1f}" stroke="{COLORS["muted"]}" stroke-width="2"/>')
  Label(bx, by - 1.5 * mm, '1 AU · 8.32 light-minutes', color=COLORS['muted'])
  s.append('</svg>')

  controls = (f'<div style="position:absolute;right:calc(2*var(--mm));top:calc(14*var(--mm));display:flex;flex-direction:column;gap:calc(1*var(--mm))">'
              '<span class="btn small" style="background:#0e1320">+</span><span class="btn small" style="background:#0e1320">−</span>'
              '<span class="btn small" style="background:#0e1320;font-size:0.8em">⤢</span>'
              '<span class="btn small" style="background:#0e1320">⌖</span></div>')
  if drill and quiet:
    caption = ('<div class="row"><span><b>Home</b> · nothing chosen</span><span class="spacer"></span>'
               '<span class="btn quiet">Legend</span></div>')
  elif drill:
    caption = (f'<div class="row"><span><b>Contact 7</b> · in sight · strength 5 to 7 · {Age("18 min old")}</span>'
               '<span class="spacer"></span><span class="btn quiet">Details</span><span class="btn quiet">Legend</span></div>')
  elif quiet:
    caption = ('<div class="row"><span><b>Home and Vesper</b> · nothing chosen</span><span class="spacer"></span>'
               '<span class="btn quiet">Legend</span></div>')
  elif region:
    caption = ('<div class="row"><span><b>Vesper</b> · 2 min of light · 2 places, 2 of your forces</span><span class="spacer"></span>'
               '<span class="btn quiet">Legend</span></div>')
  elif device is PHONE:
    caption = ('<div class="row"><span><b>Contact 8</b> · in sight</span><span class="spacer"></span>'
               '<span class="btn quiet">Details</span><span class="btn quiet">Legend</span></div>')
  else:
    caption = (f'<div class="row"><span><b>Contact 8</b> · in sight · strength 8 to 10 · {Age("2 min old")}</span>'
               '<span class="spacer"></span><span class="btn quiet">Details</span><span class="btn quiet">Legend</span></div>')
  top = (f'<div style="position:absolute;left:0;right:0;{"bottom:0" if captionBottom else "top:0"};padding:calc(1*var(--gap));'
         f'background:rgba(7,10,18,0.92);border-{"top" if captionBottom else "bottom"}:1px solid var(--line)">{caption}</div>')
  legendHtml = ''
  if legend:
    legendHtml = LegendPopover(device)
  return f'<div style="position:relative;width:{w:.0f}px;height:{h:.0f}px">{"".join(s)}{top}{controls}{legendHtml}</div>'


def LegendPopover(device):
  def Row(sample, text):
    return f'<div class="row" style="gap:calc(1.2*var(--gap));min-height:auto"><span style="width:2.2em;display:inline-flex;justify-content:center">{sample}</span><span>{text}</span></div>'
  sq = lambda fill: f'<svg width="1em" height="1em" viewBox="0 0 16 16"><rect x="3" y="3" width="10" height="10" fill="{fill}" stroke="{COLORS["own"]}" stroke-width="2"/></svg>'
  return ('<div class="popover" style="left:calc(3*var(--mm));bottom:calc(14*var(--mm));width:min(78%, calc(80*var(--mm)))">'
          '<b>Legend</b>' +
          Row(sq(COLORS['own']), 'Your force, where it was last heard') +
          Row(sq('none'), 'Your force, not yet confirmed where an order sent it') +
          Row(f'<svg width="1em" height="1em" viewBox="0 0 16 16"><rect x="3" y="3" width="10" height="10" fill="none" stroke="{COLORS["own"]}" stroke-width="2"/><circle cx="8" cy="8" r="2" fill="{COLORS["own"]}"/></svg>', 'You, where you are') +
          Row(f'<svg width="1em" height="1em" viewBox="0 0 16 16"><circle cx="8" cy="8" r="5" fill="{COLORS["contact"]}"/></svg>', 'Ships in sight') +
          Row(f'<svg width="1em" height="1em" viewBox="0 0 16 16"><circle cx="8" cy="8" r="5" fill="none" stroke="{COLORS["contact"]}" stroke-width="2"/></svg>', 'Dark, course known: on its line') +
          Row(f'<svg width="1em" height="1em" viewBox="0 0 16 16"><circle cx="8" cy="8" r="6" fill="none" stroke="{COLORS["contact"]}" stroke-width="1.5"/><circle cx="8" cy="8" r="2" fill="{COLORS["contact"]}"/></svg>', 'Dark, area known: inside the circle') +
          Row(f'<svg width="1em" height="1em" viewBox="0 0 16 16"><path d="M3 3 L13 13 M13 3 L3 13" stroke="{COLORS["contact"]}" stroke-width="2.4"/></svg>', 'Lost since the time shown') +
          Row(f'<svg width="2em" height="1em" viewBox="0 0 32 16"><line x1="2" y1="8" x2="30" y2="8" stroke="{COLORS["contact"]}" stroke-width="2.4"/></svg>', 'A course in sight') +
          Row(f'<svg width="2em" height="1em" viewBox="0 0 32 16"><line x1="2" y1="8" x2="30" y2="8" stroke="{COLORS["own"]}" stroke-width="2.4"/></svg>', "Your force's plan") +
          Row(f'<svg width="2em" height="1em" viewBox="0 0 32 16"><line x1="2" y1="8" x2="30" y2="8" stroke="{COLORS["contact"]}" stroke-width="2.4" stroke-dasharray="5 4"/></svg>', "A dark contact's line") +
          Row(f'<svg width="1em" height="1em" viewBox="0 0 16 16"><circle cx="8" cy="8" r="5" fill="{COLORS["body"]}"/></svg>', 'A body') +
          '</div>')


def MapDetails():
  return ('<div class="popover" style="left:calc(3*var(--mm));top:calc(16*var(--mm));width:calc(100% - 6*var(--mm))">'
          '<b>Contact 8</b><span>Coming to a stop at 13:21 on its present course. It could reach Vesper Works from 11:50 at the earliest. '
          'Seen burning hard. Its light left it at 06:59 and reached you at 07:02.</span>'
          '<span class="btn" style="align-self:flex-start">Open its card</span></div>')


def MapPhone():
  mm = PHONE['mm']
  mapHeight = PHONE['height'] - 11 * mm - 13 * mm - 2
  body = (TopBar(PHONE, 'Mon 07:03', 'aboard the court ship') +
          f'<div style="position:relative;flex:1">{MapPane(PHONE, PHONE["width"], mapHeight, legend=False, captionBottom=True)}'
          '<div class="popover" style="left:calc(3*var(--mm));right:calc(3*var(--mm));bottom:calc(24*var(--mm))">'
          '<b>Contact 8</b><span>Coming to a stop at 13:21 on its present course. It could reach Vesper Works from 11:50 at the earliest. '
          'Its light left it at 06:59 and reached you at 07:02.</span><span class="btn" style="align-self:flex-start">Open its card</span></div>'
          '</div>' + BottomTabs('map', dot=True))
  return Page(PHONE, 'Map, phone', body)


def MapDesktop():
  body = (TopBar(DESKTOP, 'Mon 07:03', 'aboard the court ship, bound for Vesper Works (arrives Tue 07:00)', nextNews=None) +
          '<div class="body"><div class="stack" style="flex:0.64;min-width:0">' + TopTabs('brief', False) + VesperHeadline() +
          '<div class="body" style="padding:0"><div class="pane stack" style="flex:0.44">' + AimsLine() + VesperListCards() + '</div>'
          f'<div class="pane stack" style="flex:0.56">{VesperCard(DESKTOP, DESKTOP["width"] * 0.36 - 34)}</div></div></div>'
          f'<div class="pane map" style="flex:0.36;border-left:1px solid var(--line)">{MapPane(DESKTOP, DESKTOP["width"] * 0.36, 940, legend=True)}</div></div>')
  return Page(DESKTOP, 'Map with its legend, desktop', body)


# ── The drill ───────────────────────────────────────────────────────────────────────────────────

def DrillCard(device, barWidth):
  compact = True
  narrow = device is PHONE
  have = (WhyFold('What you have there') if narrow else
          '<p><b>What you have there:</b> the Home Squadron 6 and the escort 2, at Halla (as of 07:00). '
          '<b>Help:</b> standing orders send them once a siege starts.</p>')
  return f'''<div class="card open" id="drillcard">
  <div class="top"><span class="tag needs">{Icon("needs")}Needs you</span><span class="chip needs">Decide by Wed 02:38</span></div>
  <h2>Unknown ships heading for Home</h2>
  <p>Ships of strength 5 to 7 were seen burning hard toward Home at 06:52 there {Age("18 min old")}, 135 million km out.
     They could reach Tuve from Wed 04:57, Halla from Wed 04:59 and Brask from Wed 05:04.</p>
  {have}
  <div class="question">How should Home meet them?</div>
  {Option('Raise the alert', 'freighters stay in port and the guards stay home. Halla, Brask and Tuve make a quarter less until it is over.', 'you learn nothing more about them.', badge=True, compact=compact, line='Ships stay in port; the guards stay home.')}
  {Option('Scout them', 'one ship of the Home Squadron flies past them without stopping and reports who they are and how strong.', 'that ship is away for the round trip.', compact=compact, line='One ship flies past and reports back.')}
  {Option('Meet them outside', 'the guard goes out and fights them on their way in, if the odds are within your limit.', 'it fights without its walls.', compact=compact, line='The guard goes out to fight on the way in.')}
  <p class="ifnothing"><b>If you don't decide by Wed 02:38,</b> standing orders raise the alert at Tuve at Wed 02:58, at Halla at 03:00 and at Brask at 03:04.</p>
  <div id="drillbar">{DrillBar(barWidth, device["mm"])}</div>
  <div class="toggle"><span class="switch"></span>Also make this Home's standing order</div>
  <span class="btn primary disabled" style="align-self:flex-start">Choose an answer</span>
  <p class="btnnote">Sends 3 orders, one each for Tuve, Halla and Brask. All arrive at Home at 07:37.</p>
</div>'''


def DrillCoach(text, step, style):
  return (f'<div class="coach" style="{style}"><span class="muted">Step {step} of 9</span>{text}'
          '<div class="row"><span class="btn primary">Next</span><span class="spacer"></span><span class="btn quiet">Skip drill</span></div></div>')


DRILL4_TEXT = ('<h2>Two clocks.</h2><p>Top: what happens at Tuve. Bottom: when you hear of it. Your order would arrive at 07:37, '
               'and you would hear the result from 07:56. If you don\'t decide by Wed 02:38, standing orders act at 02:58.</p>')


def DrillStep4Phone():
  mm = PHONE['mm']
  width = PHONE['width'] - 4 * mm - 2 * 2.4 * mm - 2
  body = (DrillBand('paused', True) + TopBar(PHONE, 'Mon 07:20', 'aboard the court ship', drill=True) +
          '<div class="pane stack"><span class="btn quiet" style="align-self:flex-start;padding-left:0">‹ Briefing</span>' +
          DrillCard(PHONE, width) + '</div>' + BottomTabs('brief', dot=True) +
          f'<div class="hole" data-for="drillbar" data-side="above"></div>' +
          DrillCoach(DRILL4_TEXT, 4, 'left:calc(3*var(--mm));right:calc(3*var(--mm))'))
  return Page(PHONE, 'Drill step 4, phone', body, tall=True)


def DrillStep4Desktop():
  mm = DESKTOP['mm']
  mid = DESKTOP['width'] * 0.36 - 34
  headline = ('<div class="headline"><h1>Raiders are heading for Home. Decide by Wed 02:38.</h1>'
              '<p>Standing orders act if you don\'t.</p></div>')
  cards = (Group('NEEDS YOU') + Card('needs', 'Needs you', 'Decide by Wed 02:38', 'Unknown ships heading for Home',
                                     ['Strength 5 to 7, burning hard. Standing orders act at Wed 02:58 unless you decide.'], chosen=True, chipNeeds=True))
  body = (DrillBand() + TopBar(DESKTOP, 'Mon 07:20', 'aboard the court ship, bound for Vesper Works', drill=True) +
          '<div class="body"><div class="stack" style="flex:0.64;min-width:0">' + TopTabs('brief', False) + headline +
          f'<div class="body" style="padding:0"><div class="pane stack" style="flex:0.44">{cards}</div>'
          f'<div class="pane stack" style="flex:0.56">{DrillCard(DESKTOP, mid)}</div></div></div>'
          f'<div class="pane map" style="flex:0.36;border-left:1px solid var(--line)">{MapPane(DESKTOP, DESKTOP["width"] * 0.36, 900, compact=True, drill=True)}</div></div>' +
          '<div class="hole" data-for="drillbar" data-side="right"></div>' +
          DrillCoach(DRILL4_TEXT, 4, 'width:calc(100*var(--mm))'))
  return Page(DESKTOP, 'Drill step 4, desktop', body)


DRILL7_TEXT = ('<h2>Two days later: Tuve is under siege.</h2><p>The raiders arrived at 10:46 there. You weren\'t asked: standing orders '
               'held Tuve and sent help when the siege started. In the game this was 2 days 4 h of waiting. Open it to see why.</p>')


def TuveCard():
  return Card('standing', 'Handled for you', 'Heard 11:06', 'Tuve under siege',
              [f'Raiders reached Tuve at 10:46 there {Age("20 min old")}. Standing orders sent help once the siege started, '
               'and Tuve holds out. It can fall from Sat 10:46.'])


def DrillStep7Phone():
  headline = ('<div class="headline"><h1>Tuve is under siege. Standing orders are holding it.</h1>'
              '<p>It can fall from Sat 10:46. Help is on its way.</p></div>')
  body = (DrillBand('paused · skipped 2 days 4 h', True) + TopBar(PHONE, 'Wed 12:06', 'aboard the court ship', drill=True) + headline +
          '<div class="pane stack" style="padding-top:0">' + Group('HANDLED FOR YOU') + '<div id="tuve">' + TuveCard() + '</div>' +
          Card('motion', 'In motion', 'Heard Mon 07:56', 'Your answer to the raid: done', ['Home confirmed it at 07:37 there.']) +
          '</div>' + BottomTabs('brief') +
          '<div class="hole" data-for="tuve" data-side="below"></div>' +
          DrillCoach(DRILL7_TEXT, 7, 'left:calc(3*var(--mm));right:calc(3*var(--mm))'))
  return Page(PHONE, 'Drill step 7, phone', body, tall=True)


def DrillStep7Desktop():
  headline = ('<div class="headline"><h1>Tuve is under siege. Standing orders are holding it.</h1>'
              '<p>It can fall from Sat 10:46. Help is on its way.</p></div>')
  body = (DrillBand('clock paused · skipped 2 days 4 h') + TopBar(DESKTOP, 'Wed 12:06', 'aboard the court ship', drill=True) +
          '<div class="body"><div class="stack" style="flex:0.64;min-width:0">' + TopTabs('brief', False) + headline +
          '<div class="body" style="padding:0"><div class="pane stack" style="flex:0.44">' + Group('HANDLED FOR YOU') + '<div id="tuve">' + TuveCard() + '</div>' +
          Card('motion', 'In motion', 'Heard Mon 07:56', 'Your answer to the raid: done', ['Home confirmed it at 07:37 there.']) + '</div>'
          '<div class="pane stack" style="flex:0.56"><div class="card"><p class="muted">Choose a card.</p></div></div></div></div>'
          f'<div class="pane map" style="flex:0.36;border-left:1px solid var(--line)">{MapPane(DESKTOP, DESKTOP["width"] * 0.36, 900, compact=True, quiet=True, drill=True)}</div></div>' +
          '<div class="hole" data-for="tuve" data-side="right"></div>' +
          DrillCoach(DRILL7_TEXT, 7, 'width:calc(110*var(--mm))'))
  return Page(DESKTOP, 'Drill step 7, desktop', body)


PAGES = {
  'briefing-phone': (BriefingDecisionPhoneList, PHONE, False),
  'briefing-decision-phone': (BriefingDecisionPhone, PHONE, True),
  'briefing-decision-tablet': (BriefingDecisionTablet, TABLET, True),
  'briefing-decision-desktop': (BriefingDecisionDesktop, DESKTOP, False),
  'briefing-quiet-phone': (QuietPhone, PHONE, False),
  'briefing-quiet-tablet': (QuietTablet, TABLET, False),
  'briefing-quiet-desktop': (QuietDesktop, DESKTOP, False),
  'regions-phone': (RegionsPhone, PHONE, True),
  'regions-desktop': (RegionsDesktop, DESKTOP, False),
  'standing-orders-phone': (StandingPhone, PHONE, True),
  'standing-orders-desktop': (StandingDesktop, DESKTOP, False),
  'coming-phone': (ComingPhone, PHONE, False),
  'coming-desktop': (ComingDesktop, DESKTOP, False),
  'map-phone': (MapPhone, PHONE, False),
  'map-desktop': (MapDesktop, DESKTOP, False),
  'drill-step4-phone': (DrillStep4Phone, PHONE, True),
  'drill-step4-desktop': (DrillStep4Desktop, DESKTOP, False),
  'drill-step7-phone': (DrillStep7Phone, PHONE, True),
  'drill-step7-desktop': (DrillStep7Desktop, DESKTOP, False),
}


def Main():
  manifest = []
  for name, (make, device, tall) in PAGES.items():
    (HERE / f'{name}.html').write_text(make(), encoding='utf-8', newline='\n')
    manifest.append(f'{name} {device["width"]} {device["height"]} {"tall" if tall else "fixed"}')
  (HERE / 'pages.txt').write_text('\n'.join(manifest) + '\n', encoding='utf-8', newline='\n')


if __name__ == '__main__':
  Main()
