"""Writes the HTML mockups of Design/Tutorial.md, one file per step and size class.

  python Design/Mockups/Tutorial/src/make.py
  node Design/Mockups/Tutorial/src/render.js

The exercise world is not built, so the times drawn are the targets of Tutorial.md section 4, and the
map is a schematic of its layout. Chapter 5's figures are the run's, as Interface.md 15 gives them.
"""

import pathlib

HERE = pathlib.Path(__file__).parent

# CSS pixels across and down, and pixels per millimetre (Interface.md 16).
PHONE = {'name': 'phone', 'width': 390, 'height': 844, 'mm': 390 / 70.0}
DESKTOP = {'name': 'desktop', 'width': 1600, 'height': 1000, 'mm': 96 / 25.4}

C = {'accent': '#79b7e2', 'own': '#94c3e4', 'text': '#e4ebf3', 'support': '#acbccb', 'amber': '#d8ae65', 'steel': '#9fb2c4',
     'coral': '#d9826f', 'line': '#2a3c4f'}

PREVIEW = 'Mockup of Design/Tutorial.md · times are the exercise\'s targets, not engine output'


# ── Shapes ──────────────────────────────────────────────────────────────────────────────────────

def Icon(kind, color, size='1em'):
  paths = {
    'needs': f'<path d="M8 1 L15 8 L8 15 L1 8 Z" fill="{color}"/>',
    'standing': f'<path d="M8 1 L14 3.5 V8 C14 11.5 11 14 8 15 C5 14 2 11.5 2 8 V3.5 Z" fill="{color}"/>',
    'motion': f'<path d="M2 3 L14 8 L2 13 L5 8 Z" fill="{color}"/>',
    'warn': f'<path d="M8 1.5 L15 14.5 H1 Z" fill="{color}"/>',
    'clock': f'<circle cx="8" cy="8" r="6" fill="none" stroke="{color}" stroke-width="1.6"/><path d="M8 4.5 V8 L10.5 9.5" stroke="{color}" stroke-width="1.6" fill="none"/>',
    'brief': f'<rect x="2" y="2" width="12" height="12" rx="2" fill="none" stroke="{color}" stroke-width="1.8"/><path d="M5 6 H11 M5 9 H11 M5 12 H9" stroke="{color}" stroke-width="1.6"/>',
    'regions': f'<path d="M2 4 H14 M2 8 H11 M2 12 H8" stroke="{color}" stroke-width="2"/>',
    'coming': f'<path d="M2 8 H14" stroke="{color}" stroke-width="1.6"/><circle cx="4" cy="8" r="2" fill="{color}"/><path d="M9 5 L12 8 L9 11 Z" fill="{color}"/>',
    'map': f'<circle cx="8" cy="8" r="6" fill="none" stroke="{color}" stroke-width="1.6"/><circle cx="8" cy="8" r="1.8" fill="{color}"/>',
  }
  return f'<svg width="{size}" height="{size}" viewBox="0 0 16 16" style="flex:none;vertical-align:-0.12em">{paths[kind]}</svg>'


def Tag(kind, text):
  color = {'needs': C['amber'], 'standing': C['steel'], 'motion': C['own'], 'warn': C['coral']}[kind]
  return f'<span class="tag {kind}">{Icon(kind, color)} {text}</span>'


def Chip(text, deadline=False):
  icon = '' if deadline else Icon('clock', C['support'], '0.9em') + ' '
  return f'<span class="chip{" deadline" if deadline else ""}">{icon}{text}</span>'


# ── The frame ───────────────────────────────────────────────────────────────────────────────────

def Band(device, chapter, state='clock paused', real=False):
  narrow = device is PHONE
  if real:
    left = 'YOUR RUN'
    mid = 'clock not started'
    leave = ''
  else:
    left = 'EXERCISE'
    mid = f'{chapter}/5 · {state.replace("clock ", "")}' if narrow else f'chapter {chapter} of 5 · {state}'
    leave = 'Leave' if narrow else 'Leave the exercise'
  return (f'<div class="band{" real" if real else ""}"><span>{left}</span><span class="mid">{mid}</span>'
          f'<span class="leave">{leave}</span></div>')


def TopBar(device, clock, where, nextNews=None, done='Done for now'):
  narrow = device is PHONE
  logo = '' if narrow else '<span class="logo"><i>V</i>Vector:Zero</span>'
  news = '' if narrow or not nextNews else f'<span class="muted">Next news {nextNews}</span>'
  return (f'<div class="topbar">{logo}<span class="where"><b>{clock}</b> · {where}</span>{news}'
          f'<span class="btn">{"Done" if narrow else done}</span><span class="btn quiet">⋯</span></div>')


def Tabs(on):
  names = ['Briefing', 'Regions', "What's coming"]
  return '<div class="tabs">' + ''.join(f'<div class="tab{" on" if n == on else ""}">{n}</div>' for n in names) + '<div style="flex:1"></div><div class="tab">Map</div></div>'


def TabBar(on):
  items = [('brief', 'Briefing'), ('regions', 'Regions'), ('coming', 'Coming'), ('map', 'Map')]
  cells = ''.join(f'<div class="{"on" if name == on else ""}">{Icon(kind, C["accent"] if name == on else C["support"], "1.3em")}{name}</div>'
                  for kind, name in items)
  return f'<div class="tabbar">{cells}</div>'


def Adviser(left, top, width, title, text, step, nextButton=True, extra='', bottom=None):
  pos = f'left:{left}px;width:{width}px;' + (f'bottom:{bottom}px;' if bottom is not None else f'top:{top}px;')
  foot = f'<div class="foot"><span class="step">{step}</span>{"<span class=\"btn primary\">Next</span>" if nextButton else ""}</div>'
  return (f'<div class="adviser" style="{pos}"><div class="who"><span class="mono">IC</span><span class="name">Calder, your chamberlain</span></div>'
          f'<div class="text"><b>{title}</b> {text}</div>{extra}{foot}</div>')


def Hole(left, top, width, height):
  return f'<div class="hole" style="left:{left}px;top:{top}px;width:{width}px;height:{height}px"></div>'


def Page(device, title, body):
  return f'''<!doctype html>
<html><head><meta charset="utf-8"><title>{title}</title>
<link rel="stylesheet" href="tutorial.css">
<style>:root {{ --mm: {device["mm"]:.4f}px; }}</style>
</head><body><div class="screen">
{body}
<div class="preview">{PREVIEW}</div>
</div></body></html>
'''


# ── The map ─────────────────────────────────────────────────────────────────────────────────────

DEFS = '''<defs>
<radialGradient id="ocean" cx="35%" cy="30%" r="75%"><stop offset="0" stop-color="#9fd0ee"/><stop offset="0.35" stop-color="#3d7fae"/><stop offset="0.8" stop-color="#123049"/><stop offset="1" stop-color="#08131e"/></radialGradient>
<radialGradient id="rock" cx="35%" cy="30%" r="75%"><stop offset="0" stop-color="#e3a582"/><stop offset="0.4" stop-color="#a2593b"/><stop offset="0.85" stop-color="#3d1c12"/><stop offset="1" stop-color="#1a0c08"/></radialGradient>
<radialGradient id="ice" cx="35%" cy="30%" r="75%"><stop offset="0" stop-color="#ffffff"/><stop offset="0.4" stop-color="#bcd2e2"/><stop offset="0.85" stop-color="#4d6779"/><stop offset="1" stop-color="#1d2a35"/></radialGradient>
<radialGradient id="giant" cx="35%" cy="30%" r="75%"><stop offset="0" stop-color="#f2dcb0"/><stop offset="0.45" stop-color="#b8935a"/><stop offset="0.85" stop-color="#4a3820"/><stop offset="1" stop-color="#1b140b"/></radialGradient>
<radialGradient id="sun" cx="50%" cy="50%" r="50%"><stop offset="0" stop-color="#fff6dc"/><stop offset="0.12" stop-color="#ffe2a0" stop-opacity="0.9"/><stop offset="0.45" stop-color="#d99b4a" stop-opacity="0.18"/><stop offset="1" stop-color="#000" stop-opacity="0"/></radialGradient>
</defs>'''


class Map:
  """A schematic map in pixels: the plane tilted 35°, bodies lit from the sun, marks and labels."""

  def __init__(self, width, height, mm):
    self.w, self.h, self.mm = width, height, mm
    self.em = 3.5 * mm
    self.parts = []

  def Sun(self, x, y, r):
    self.parts.append(f'<circle cx="{x}" cy="{y}" r="{r}" fill="url(#sun)"/>')

  def Grid(self, cx, cy, radii):
    for r in radii:
      self.parts.append(f'<ellipse cx="{cx}" cy="{cy}" rx="{r}" ry="{r * 0.57:.1f}" fill="none" stroke="#2a3f52" stroke-width="1" opacity="0.7"/>')

  def Text(self, x, y, text, color=None, bold=False, anchor='start', size=1.0):
    weight = ' font-weight="700"' if bold else ''
    self.parts.append(f'<text x="{x}" y="{y}" fill="{color or C["text"]}" font-size="{self.em * size:.1f}"{weight} text-anchor="{anchor}" '
                      f'font-family="Segoe UI, Inter, sans-serif">{text}</text>')

  def Body(self, x, y, r, kind, label=None, labelSide='right', sub=None):
    self.parts.append(f'<ellipse cx="{x}" cy="{y + r * 0.95:.1f}" rx="{r * 0.9:.1f}" ry="{r * 0.25:.1f}" fill="#000" opacity="0.35"/>')
    self.parts.append(f'<circle cx="{x}" cy="{y}" r="{r}" fill="url(#{kind})"/>')
    if label:
      if labelSide == 'below':
        self.Text(x, y + r + 1.3 * self.em, label, bold=True, anchor='middle')
        if sub:
          self.Text(x, y + r + 2.55 * self.em, sub, C['support'], anchor='middle')
        return
      dx = r + 1.5 * self.mm
      anchor = 'start' if labelSide == 'right' else 'end'
      lx = x + dx if labelSide == 'right' else x - dx
      self.Text(lx, y - 0.1 * self.em, label, bold=True, anchor=anchor)
      if sub:
        self.Text(lx, y + 1.25 * self.em, sub, C['support'], anchor=anchor)

  def Line(self, x1, y1, x2, y2, color='#5f86a8', dash='6 5', width=1.5):
    self.parts.append(f'<line x1="{x1}" y1="{y1}" x2="{x2}" y2="{y2}" stroke="{color}" stroke-width="{width}" stroke-dasharray="{dash}"/>')

  def Seat(self, x, y, label, sub=None):
    s = 2.4 * self.mm
    self.parts.append(f'<rect x="{x - s}" y="{y - s}" width="{2 * s}" height="{2 * s}" fill="none" stroke="{C["own"]}" stroke-width="2"/>'
                      f'<rect x="{x - s / 2.5}" y="{y - s / 2.5}" width="{2 * s / 2.5}" height="{2 * s / 2.5}" fill="{C["own"]}"/>')
    self.Text(x + s + 1.2 * self.mm, y + 0.35 * self.em, label, C['own'], bold=True)
    if sub:
      self.Text(x - s, y + s + 1.1 * self.em, sub, C['own'])

  def Own(self, x, y, label=None):
    s = 1.6 * self.mm
    self.parts.append(f'<rect x="{x - s}" y="{y - s}" width="{2 * s}" height="{2 * s}" fill="{C["own"]}"/>')
    if label:
      self.Text(x + s + 1.0 * self.mm, y + 0.35 * self.em, label, C['own'])

  def Contact(self, x, y, label=None, dark=False, sub=None):
    r = 1.7 * self.mm
    if dark:
      self.parts.append(f'<circle cx="{x}" cy="{y}" r="{r}" fill="none" stroke="{C["coral"]}" stroke-width="1.6" stroke-dasharray="3 3"/>')
    else:
      self.parts.append(f'<circle cx="{x}" cy="{y}" r="{r * 1.9:.1f}" fill="none" stroke="{C["coral"]}" stroke-width="1.4" opacity="0.6"/>'
                        f'<circle cx="{x}" cy="{y}" r="{r}" fill="{C["coral"]}"/>')
    if label:
      self.Text(x + 2.6 * self.mm, y + 0.35 * self.em, label, C['coral'], bold=not dark)
    if sub:
      self.Text(x + 2.6 * self.mm, y + 1.6 * self.em, sub, C['support'])

  def Envelope(self, x, y, label=None):
    w, h = 3.2 * self.mm, 2.2 * self.mm
    self.parts.append(f'<rect x="{x - w / 2}" y="{y - h / 2}" width="{w}" height="{h}" rx="1.5" fill="none" stroke="{C["accent"]}" stroke-width="1.6"/>'
                      f'<path d="M{x - w / 2} {y - h / 2} L{x} {y + h / 6} L{x + w / 2} {y - h / 2}" fill="none" stroke="{C["accent"]}" stroke-width="1.2"/>')
    if label:
      self.Text(x + 2.4 * self.mm, y - 1.6 * self.mm, label, C['accent'])

  def Track(self, points, color=None):
    path = ' '.join(f'{"M" if i == 0 else "L"}{x} {y}' for i, (x, y) in enumerate(points))
    self.parts.append(f'<path d="{path}" fill="none" stroke="{color or C["coral"]}" stroke-width="1.5" stroke-dasharray="2 4" opacity="0.85"/>')

  def Svg(self):
    stars = ''.join(f'<circle cx="{(i * 97) % self.w}" cy="{(i * 61) % self.h}" r="{0.6 + (i % 3) * 0.3:.1f}" fill="#cfe0ef" opacity="{0.25 + (i % 4) * 0.1:.2f}"/>'
                    for i in range(1, 70))
    return f'<svg viewBox="0 0 {self.w} {self.h}" preserveAspectRatio="xMidYMid slice">{DEFS}{stars}{"".join(self.parts)}</svg>'


def MapBox(m, head='', caption='', extra='', subject=False):
  ctrls = '<div class="ctrls"><div>+</div><div>−</div><div>⤢</div><div>2D</div></div>'
  return (f'<div class="map{" subject" if subject else ""}">{m.Svg()}<div class="maphead">{head}</div>{ctrls}'
          f'<div class="mapcap">{caption}</div>{extra}</div>')


# ── The exercise world ──────────────────────────────────────────────────────────────────────────

def ExerciseMap(w, h, mm, scene):
  """Larch, Skerry and Gall, laid out as Tutorial.md section 4 has them, in a box w by h."""
  m = Map(w, h, mm)
  m.Sun(w * 0.05, h * 0.06, min(w, h) * 0.5)
  narrow = w < 450
  larch = (w * 0.26, h * 0.50) if narrow else (w * 0.30, h * 0.66)
  skerry = (w * 0.56, h * 0.22) if narrow else (w * 0.70, h * 0.40)
  gall = (w * 0.80, h * 0.07) if narrow else (w * 0.86, h * 0.13)
  m.Grid(w * 0.05, h * 0.06, [w * 0.45, w * 0.75, w * 1.05])
  m.Line(*larch, *skerry)
  if scene.get('lineLabel'):
    mx, my = (larch[0] + skerry[0]) / 2, (larch[1] + skerry[1]) / 2
    m.Text(mx + 4 * mm, my + 3 * mm, '36 million km', C['support'])
    m.Text(mx + 4 * mm, my + 3 * mm + 1.3 * m.em, '2 min of light', C['accent'], bold=True)
  larchR = 7 * mm if narrow else 9 * mm
  m.Body(*larch, larchR, 'ocean', 'Larch', 'left' if not narrow else 'below', 'your home')
  m.Body(*skerry, 5 * mm, 'rock', 'Skerry', 'left' if narrow else 'right', 'your outpost')
  if scene.get('gall'):
    m.Body(*gall, 3.4 * mm, 'ice', 'Gall', 'left', scene.get('gallSub'))
  if narrow:
    m.Seat(larch[0] - larchR - 3 * mm, larch[1] - larchR - 7 * mm, 'You', 'the court ship')
  else:
    m.Seat(larch[0] - larchR - 5 * mm, larch[1] - larchR - 3 * mm, 'You · the court ship')
  m.Own(skerry[0], skerry[1] + 8 * mm)
  if scene.get('envelope'):
    t = scene['envelope']
    ex, ey = skerry[0] + (larch[0] - skerry[0]) * t, skerry[1] + (larch[1] - skerry[1]) * t
    m.Envelope(ex, ey, None)
    if scene.get('envelopeLabel'):
      m.Text(ex - 3 * mm, ey + 0.4 * m.em, scene['envelopeLabel'], C['accent'], anchor='end')
  if scene.get('contact'):
    cx, cy = skerry[0] + 3 * mm, skerry[1] - 22 * mm
    m.Track([(cx + 12 * mm, cy - 14 * mm), (cx, cy)])
    m.Contact(cx, cy, 'Contact 1 · in sight', sub='strength 1 to 3 · 2 min old')
  if scene.get('failure'):
    cx, cy = skerry[0] + 1 * mm, skerry[1] - 12 * mm
    m.Contact(cx - 4 * mm, cy, None)
    m.Contact(cx + 4 * mm, cy - 3 * mm, None)
    m.Contact(cx + 10 * mm, cy - 10 * mm, 'dark: no light, not seen', dark=True)
    m.Own(cx - 1 * mm, cy + 6 * mm, 'Skerry Guard · 3')
  if scene.get('tracks'):
    m.Track([skerry, (gall[0] - 4 * mm, gall[1] + 4 * mm)])
    m.Track([(skerry[0] + 5 * mm, skerry[1] - 1 * mm), (gall[0] + 2 * mm, gall[1] + 5 * mm)])
  if scene.get('scout'):
    m.Line(larch[0] + 2 * mm, larch[1] - 13 * mm, *gall, color=C['own'], dash='2 3', width=1.6)
    m.Own(larch[0] + 10 * mm, larch[1] - 18 * mm, 'Larch Picket')
  return m, larch, skerry, gall


# ── Arden, for chapter 5 ────────────────────────────────────────────────────────────────────────

def ArdenMap(w, h, mm):
  if w < 450:
    return ArdenMapNarrow(w, h, mm)
  m = Map(w, h, mm)
  m.Sun(w * 0.08, h * 0.86, min(w, h) * 0.55)
  m.Grid(w * 0.08, h * 0.86, [w * 0.55, w * 0.95, w * 1.35])
  home = (w * 0.36, h * 0.58)
  vesper = (w * 0.66, h * 0.30)
  m.Body(*home, 9 * mm, 'giant', None)
  m.Body(home[0] - 9 * mm, home[1] + 9 * mm, 3 * mm, 'ocean', None)
  m.Body(home[0] + 11 * mm, home[1] + 7 * mm, 2.6 * mm, 'rock', None)
  m.Body(home[0] + 2 * mm, home[1] + 14 * mm, 2.4 * mm, 'ice', None)
  m.Text(home[0] - 1 * mm, home[1] - 17 * mm, 'Home', bold=True, anchor='middle', size=1.15)
  m.Text(home[0] - 1 * mm, home[1] - 17 * mm + 1.3 * m.em, '17 min of light', C['accent'], anchor='middle')
  m.Body(*vesper, 5 * mm, 'ice', None)
  m.Body(vesper[0] + 9 * mm, vesper[1] + 4 * mm, 3 * mm, 'rock', None)
  m.Text(vesper[0], vesper[1] - 9 * mm, 'Vesper', bold=True, anchor='middle', size=1.15)
  m.Text(vesper[0], vesper[1] - 9 * mm + 1.3 * m.em, '2 min of light', C['accent'], anchor='middle')
  ship = (vesper[0] - 13 * mm, vesper[1] + 14 * mm)
  m.Line(home[0] + 5 * mm, home[1] - 5 * mm, *vesper, color='#5f86a8', dash='6 5')
  m.Seat(*ship, 'You · the court ship')
  pale = (w - 14 * mm, h * 0.06)
  m.parts.append(f'<path d="M{pale[0] + 1 * mm} {pale[1] + 0.2 * m.em} l-5 -4 v8 z" fill="{C["accent"]}" transform="rotate(180 {pale[0] + 1 * mm} {pale[1] + 0.2 * m.em})"/>')
  m.Text(pale[0] - 2.2 * mm, pale[1], 'The Pale', bold=True, anchor='end', size=1.15)
  m.Text(pale[0] - 2.2 * mm, pale[1] + 1.3 * m.em, '4 h 59 min of light ›', C['accent'], anchor='end')
  return m, home, vesper, pale, ship


def ArdenMapNarrow(w, h, mm):
  m = Map(w, h, mm)
  m.Sun(w * 0.05, h * 0.75, min(w, h) * 0.6)
  m.Grid(w * 0.05, h * 0.75, [w * 0.6, w * 1.0])
  home = (w * 0.30, h * 0.44)
  vesper = (w * 0.62, h * 0.25)
  m.Line(home[0] + 4 * mm, home[1] - 4 * mm, *vesper, color='#5f86a8', dash='6 5')
  m.Body(*home, 6 * mm, 'giant', None)
  m.Body(home[0] - 8 * mm, home[1] + 7 * mm, 2.2 * mm, 'ocean', None)
  m.Body(home[0] + 8 * mm, home[1] + 6 * mm, 2 * mm, 'rock', None)
  m.Text(home[0], home[1] + 13 * mm, 'Home', bold=True, anchor='middle')
  m.Text(home[0], home[1] + 13 * mm + 1.25 * m.em, '17 min of light', C['accent'], anchor='middle')
  m.Body(*vesper, 3.6 * mm, 'ice', None)
  m.Body(vesper[0] + 6 * mm, vesper[1] + 3 * mm, 2 * mm, 'rock', None)
  m.Text(vesper[0] - 5 * mm, vesper[1] - 1 * mm, 'Vesper', bold=True, anchor='end')
  m.Text(vesper[0] - 5 * mm, vesper[1] - 1 * mm + 1.25 * m.em, '2 min of light', C['accent'], anchor='end')
  ship = (vesper[0] - 30 * mm, vesper[1] + 16 * mm)
  m.Seat(*ship, 'You · court ship')
  pale = (3 * mm, h * 0.12)
  m.parts.append(f'<path d="M{pale[0]} {pale[1]} l5 -4 v8 z" fill="{C["accent"]}"/>')
  m.Text(pale[0] + 2.5 * mm, pale[1] - 0.6 * mm, 'The Pale', bold=True)
  m.Text(pale[0] + 2.5 * mm, pale[1] + 1.1 * m.em, '‹ 4 h 59 min of light', C['accent'])
  return m, home, vesper, pale, ship


# ── Pieces of the Briefing ──────────────────────────────────────────────────────────────────────

def DelayBar(width, mm, subject=False):
  """Chapter 2's two clocks: Skerry's above, Larch's below, Mon 12:00 to 22:00."""
  em = 3.5 * mm
  pad = 2 * mm
  left, right = pad + 1 * mm, width - pad - 3 * mm
  narrow = width < 110 * mm
  there, here = (13 * mm, 25 * mm) if narrow else (9 * mm, 21 * mm)
  height = 37 * mm if narrow else 30 * mm

  def X(hours):
    return left + (right - left) * hours / 10.0

  s = [f'<svg width="{width:.0f}" height="{height:.0f}" viewBox="0 0 {width:.0f} {height:.0f}">',
       f'<rect x="0" y="0" width="{width:.0f}" height="{height:.0f}" rx="{1.2 * mm:.1f}" fill="#0e1823" stroke="{C["line"]}"/>']

  def T(x, y, text, color, anchor='start', bold=False, size=0.85):
    s.append(f'<text x="{x:.1f}" y="{y:.1f}" fill="{color}" font-size="{em * size:.1f}" text-anchor="{anchor}"'
             f'{" font-weight=\"700\"" if bold else ""} font-family="Segoe UI, Inter, sans-serif">{text}</text>')

  for y in (there, here):
    s.append(f'<line x1="{left}" y1="{y}" x2="{right}" y2="{y}" stroke="{C["support"]}" stroke-width="1.2"/>')
  T(left, 4.2 * mm if narrow else there - 3.4 * mm, 'There · Skerry', C['support'])
  T(left, here + 5.2 * mm, 'Here · Larch', C['support'])
  # now, the order, its result
  s.append(f'<line x1="{X(0)}" y1="{there - 2 * mm}" x2="{X(0)}" y2="{here + 2 * mm}" stroke="{C["text"]}" stroke-width="1.4"/>')
  T(X(0), here + 9.2 * mm, 'Now 12:00', C['text'], bold=True)
  s.append(f'<path d="M{X(0)} {here} L{X(2 / 60)} {there} L{X(4 / 60)} {here}" stroke="{C["own"]}" stroke-width="1.4" fill="none"/>')
  T(X(0) + 2.5 * mm, there + 4.4 * mm, 'lands 12:02', C['own'])
  T(X(0) + 2.5 * mm, here - 2.2 * mm, 'result 12:04', C['own'])
  # standing orders act, the earliest arrival, decide by
  so, arr, dec = 7 + 41 / 60, 9 + 41 / 60, 7 + 39 / 60
  s.append(f'<path d="M{X(so)} {there - 1.6 * mm} l{1.4 * mm} {1.6 * mm} l-{1.4 * mm} {1.6 * mm} l-{1.4 * mm} -{1.6 * mm} z" fill="{C["steel"]}"/>')
  T(right if narrow else X(so), there - 3.4 * mm, 'standing orders act 19:41', C['steel'], 'end' if narrow else 'middle')
  s.append(f'<path d="M{X(arr)} {there - 1.8 * mm} l{1.8 * mm} {1.8 * mm} l-{1.8 * mm} {1.8 * mm} z" fill="{C["coral"]}"/>')
  T(X(arr) - 1 * mm, there + 4.6 * mm, 'could arrive 21:41', C['coral'], 'end')
  s.append(f'<path d="M{X(dec)} {here - 1.6 * mm} l{1.6 * mm} {1.6 * mm} l-{1.6 * mm} {1.6 * mm} l-{1.6 * mm} -{1.6 * mm} z" fill="{C["amber"]}"/>')
  T(X(dec), here + 5.2 * mm, 'decide by 19:39', C['amber'], 'middle', True)
  s.append(f'<line x1="{X(so)}" y1="{there}" x2="{X(so) + 0.033 * (right - left) / 10 * 60 / 60}" y2="{here}" stroke="{C["steel"]}" stroke-dasharray="3 3"/>')
  for h, label in (((4, '16:00'), (10, '22:00')) if narrow else ((2, '14:00'), (4, '16:00'), (6, '18:00'), (10, '22:00'))):
    s.append(f'<line x1="{X(h)}" y1="{here}" x2="{X(h)}" y2="{here + 1.2 * mm}" stroke="{C["support"]}"/>')
    T(X(h), here + 9.2 * mm, label, C['support'], 'middle')
  s.append('</svg>')
  cls = ' subject' if subject else ''
  return f'<div class="{cls.strip()}" style="line-height:0">{"".join(s)}</div>'


def DecisionCard(mm, width, opened=True, barSubject=False, answers=True, compact=False):
  body = [f'<div class="tagrow">{Tag("needs", "Needs you")}{Chip("Decide by 19:39", True)}</div>',
          '<div class="title">Unknown ships heading for Skerry</div>',
          f'<div>Strength 1 to 3, burning hard, seen 11:58 there. Could reach Skerry from 21:41.</div><div>{Chip("2 min old")}</div>']
  if opened and compact:
    body.append('<div><span class="btn quiet" style="padding:0">What you have there ›</span></div>')
    body.append(DelayBar(width, mm, barSubject))
  elif opened:
    body.append('<div class="muted">What you have there: the Skerry Guard, strength 4, at Skerry (as of 11:58).</div>')
    body.append(DelayBar(width, mm, barSubject))
    if answers:
      body.append('<div class="question">How should Skerry meet them?</div>')
      body.append(f'<div class="option"><span class="ring"></span><div><span class="name">Raise the alert</span> {Tag("standing", "Standing order")}<div>Ships stay in port; the guard stays home.</div></div></div>')
      body.append('<div class="option"><span class="ring"></span><div><span class="name">Scout them</span><div>One ship flies past and reports back.</div></div></div>')
      body.append('<div class="option"><span class="ring"></span><div><span class="name">Meet them outside</span><div>The guard goes out to fight on the way in.</div></div></div>')
      body.append('<div class="ifnothing">If you don\'t decide by 19:39, standing orders raise the alert at Skerry at 19:41.</div>')
  return f'<div class="card{" open" if opened else ""}">{"".join(body)}</div>'


# ── The pages ───────────────────────────────────────────────────────────────────────────────────

def Chapter1(device):
  mm = device['mm']
  if device is PHONE:
    w, h = 390, 680
    m, larch, skerry, gall = ExerciseMap(w, h, mm, {'lineLabel': True, 'envelope': 0.35, 'envelopeLabel': 'Skerry\'s report'})
    r0 = 7 * mm if w < 450 else 9 * mm
    if w < 450:
      seatX, seatY = larch[0] - r0 - 3 * mm, larch[1] - r0 - 7 * mm
      hole = Hole(seatX - 4 * mm, seatY - 5.5 * mm, 30 * mm, 12 * mm)
    else:
      seatX, seatY = larch[0] - r0 - 5 * mm, larch[1] - r0 - 3 * mm
      hole = Hole(seatX - 4 * mm, seatY - 4 * mm, 46 * mm, 8 * mm)
    head = '<span><b>Mon 09:01</b> · here</span><span>Legend</span>'
    body = (Band(device, 1) + TopBar(device, 'Mon 09:01', 'aboard the court ship · Larch') +
            f'<div class="content" style="padding:0">{MapBox(m, head, "<span>Grid squares: 10 million km · 33 light-s</span>", hole)}</div>' +
            Adviser(8, 0, 374, 'This is you,', 'aboard the court ship, docked at Larch, your home. Every report you get arrives here, and every order you give leaves from here.',
                    '1 of 7', bottom=82) + TabBar('Map'))
  else:
    w, h = 560, 870
    m, larch, skerry, gall = ExerciseMap(w, h, mm, {'lineLabel': True, 'envelope': 0.35, 'envelopeLabel': 'Skerry\'s report'})
    r0 = 7 * mm if w < 450 else 9 * mm
    if w < 450:
      seatX, seatY = larch[0] - r0 - 3 * mm, larch[1] - r0 - 7 * mm
      hole = Hole(seatX - 4 * mm, seatY - 5.5 * mm, 30 * mm, 12 * mm)
    else:
      seatX, seatY = larch[0] - r0 - 5 * mm, larch[1] - r0 - 3 * mm
      hole = Hole(seatX - 4 * mm, seatY - 4 * mm, 46 * mm, 8 * mm)
    head = '<span><b>Mon 09:01</b> · Larch and Skerry</span><span>Legend</span>'
    left = ('<div class="pane" style="width:470px"><div class="headline">All quiet.</div><div class="subline">Next news 09:02, from Skerry.</div>'
            '<div class="group">Nothing needs you.</div></div>')
    middle = '<div class="pane bare" style="width:500px"></div>'
    right = f'<div class="pane bare" style="flex:1;display:flex">{MapBox(m, head, "<span>Grid squares: 10 million km · 33 light-seconds</span>", hole)}</div>'
    body = (Band(device, 1) + TopBar(device, 'Mon 09:01', 'aboard the court ship · Larch', 'Mon 09:02') + Tabs('Briefing') +
            f'<div class="panes">{left}{middle}{right}</div>' +
            Adviser(560, 120 + seatY - 50, 440, 'This is you,', 'aboard the court ship, docked at Larch, your home. Every report you get arrives here, and every order you give leaves from here.',
                    'Chapter 1 · 1 of 7'))
  return Page(device, 'Chapter 1, step 1.1', body)


def Chapter2(device):
  mm = device['mm']
  if device is PHONE:
    card = DecisionCard(mm, 390 - 2 * 2 * mm - 2 * 2 * mm, opened=True, barSubject=True, compact=True)
    body = (Band(device, 2) + TopBar(device, 'Mon 12:00', 'aboard the court ship · Larch') +
            f'<div class="content"><span class="btn quiet" style="align-self:flex-start">‹ Briefing</span>{card}</div>' +
            Adviser(8, 100, 374, 'Two clocks.', 'Top: Skerry\'s clock, where it happens. Bottom: yours, when you hear. Sent now, an order lands at 12:02 and you know the result at 12:04.',
                    '2 of 8') + TabBar('Briefing'))
  else:
    w, h = 520, 870
    m, larch, skerry, gall = ExerciseMap(w, h, mm, {'contact': True})
    head = '<span><b>Contact 1</b> · in sight · 2 min old</span><span>Legend</span>'
    left = ('<div class="pane" style="width:440px"><div class="group">Needs you</div>' + DecisionCard(mm, 380, opened=False) + '</div>')
    middle = f'<div class="pane" style="width:560px">{DecisionCard(mm, 520, opened=True, barSubject=True)}<span class="btn primary wide">Send: …</span></div>'
    right = f'<div class="pane bare" style="flex:1;display:flex">{MapBox(m, head, "<span>Grid squares: 10 million km</span>")}</div>'
    head2 = '<div style="padding:0 var(--gap)"><div class="headline">Unknown ships heading for Skerry. Decide by 19:39.</div><div class="subline">Standing orders act if you don\'t.</div></div>'
    body = (Band(device, 2) + TopBar(device, 'Mon 12:00', 'aboard the court ship · Larch', '19:39') + Tabs('Briefing') + head2 +
            f'<div class="panes">{left}{middle}{right}</div>' +
            Adviser(1030, 190, 420, 'Two clocks.', 'Top: Skerry\'s clock, where it happens. Bottom: yours, when you hear. Sent now, an order lands at 12:02 and you know the result at 12:04.',
                    'Chapter 2 · 4 of 8'))
  return Page(device, 'Chapter 2, step 2.4', body)


def FailureCard(subject=True):
  return (f'<div class="card open{" subject" if subject else ""}"><div class="tagrow">{Tag("warn", "Result")}{Chip("heard 21:22")}</div>'
          '<div class="title">The Skerry Guard met three ships</div>'
          '<div>It met them in Skerry\'s approach at 21:20 there: three ships of strength 1, one of them running dark. '
          'It lost a point and holds the field. The raiders fell back.</div>'
          '<div class="muted">The Skerry Guard is now strength 3.</div>'
          '<div class="muted">Your order: Meet them outside, sent 12:00, confirmed 12:04.</div></div>')


def Failure(device):
  mm = device['mm']
  text = ('Three ships came, not two. The third had its drive off, so it showed no light. Your guard went out against what it could see, and lost a point.')
  if device is PHONE:
    body = (Band(device, 2) + TopBar(device, 'Mon 21:43', 'aboard the court ship · Larch') +
            f'<div class="content"><span class="btn quiet" style="align-self:flex-start">‹ Briefing</span>{FailureCard()}</div>' +
            Adviser(8, 0, 374, 'What you couldn\'t see.', text, 'F1 of 3', bottom=82) + TabBar('Briefing'))
  else:
    w, h = 520, 870
    m, larch, skerry, gall = ExerciseMap(w, h, mm, {'failure': True})
    head = '<span><b>Skerry\'s approach</b> · 21:20 there</span><span>Legend</span>'
    left = ('<div class="pane" style="width:440px"><div class="group">Handled for you</div>'
            f'<div class="card"><div class="tagrow">{Tag("warn", "Result")}</div><div class="title">The Skerry Guard met three ships</div><div>It lost a point.</div></div></div>')
    middle = f'<div class="pane" style="width:560px">{FailureCard()}</div>'
    right = f'<div class="pane bare" style="flex:1;display:flex">{MapBox(m, head, "<span>Grid squares: 10 million km</span>")}</div>'
    head2 = '<div style="padding:0 var(--gap)"><div class="headline">All quiet. Next news at 07:00.</div><div class="subline">One result came in while you were away.</div></div>'
    body = (Band(device, 2) + TopBar(device, 'Mon 21:43', 'aboard the court ship · Larch', 'Tue 07:00') + Tabs('Briefing') + head2 +
            f'<div class="panes">{left}{middle}{right}</div>' +
            Adviser(30, 330, 420, 'What you couldn\'t see.', text, 'F1 of 3'))
  return Page(device, 'Staged failure, step F1', body)


def MorningCard(subject=True, opened=False):
  story = ('<div>Seen braking 00:51 there. Your standing order: raise the alert, at 00:51. It turned away at 01:44.</div>'
           '<div class="muted">Why: Skerry\'s standing order for unknown ships, which you set at 21:45.</div>') if opened else \
          '<div>One ship came in dark. Your standing order raised the alert. It turned away.</div>'
  return (f'<div class="card{" open" if opened else ""}{" subject" if subject else ""}"><div class="tagrow">{Tag("standing", "Handled for you")}{Chip("6 h old")}</div>'
          f'<div class="title">Unknown ships at Skerry: turned away</div>{story}</div>')


def Chapter3(device):
  mm = device['mm']
  text = 'One ship came in dark and was seen braking 53 minutes out. No order could reach Skerry in time, so it did what you set.'
  if device is PHONE:
    body = (Band(device, 3) + TopBar(device, 'Tue 07:00', 'aboard the court ship · Larch') +
            '<div class="content"><div class="headline">All quiet. Next news at 12:00.</div><div class="subline">Standing orders handled one thing overnight.</div>'
            f'<div class="group">Handled for you</div>{MorningCard()}</div>' +
            Adviser(8, 0, 374, 'While you slept.', text, '5 of 6', nextButton=False, bottom=82,
                    extra='<div class="muted">Open the card.</div>') + TabBar('Briefing'))
  else:
    w, h = 520, 870
    m, larch, skerry, gall = ExerciseMap(w, h, mm, {})
    head = '<span><b>Tue 07:00</b> · Larch and Skerry</span><span>Legend</span>'
    left = f'<div class="pane" style="width:440px"><div class="group">Handled for you</div>{MorningCard()}</div>'
    middle = '<div class="pane bare" style="width:560px"></div>'
    right = f'<div class="pane bare" style="flex:1;display:flex">{MapBox(m, head, "<span>Grid squares: 10 million km</span>")}</div>'
    head2 = '<div style="padding:0 var(--gap)"><div class="headline">All quiet. Next news at 12:00.</div><div class="subline">Standing orders handled one thing overnight.</div></div>'
    body = (Band(device, 3) + '<div class="jump">+9 h 15 min · in the game you would have slept</div>' +
            TopBar(device, 'Tue 07:00', 'aboard the court ship · Larch', '12:00') + Tabs('Briefing') + head2 +
            f'<div class="panes">{left}{middle}{right}</div>' +
            Adviser(500, 220, 460, 'While you slept.', text, 'Chapter 3 · 5 of 6', nextButton=False,
                    extra='<div class="muted">Open the card.</div>'))
  return Page(device, 'Chapter 3, step 3.5', body)


def Composer(mm, subjectSend=True, compact=False, phone=False):
  thrusts = [('1 g', 'Passes Gall Wed 11:33 there · seen from 1 AU'), ('0.3 g', 'Passes Gall Thu 11:08 there · seen from 0.1 AU'),
             ('0.1 g', 'Passes Gall Fri 01:18 there · seen from 0.1 AU')]
  opts = ''.join(f'<div class="option{" on" if i == 0 else ""}"><span class="ring"></span><div><span class="name">{n}</span><div class="muted">{d}</div></div></div>'
                 for i, (n, d) in enumerate(thrusts[:1] if phone else thrusts))
  aims = ''.join(f'<div class="option{" on" if a == "Scout" else ""}"><span class="ring"></span><div><span class="name">{a}</span></div></div>'
                 for a in (['Scout'] if compact else ['Reinforce', 'Scout', 'Strike']))
  send = (f'<div class="{"subject" if subjectSend else ""}" style="padding:4px"><span class="btn primary wide">Send operation</span>'
          '<div class="muted" style="margin-top:4px">Leaves 07:00 · passes Gall Wed 11:33 there · you hear from 11:36</div></div>')
  return ('<div class="card open"><div class="title">New operation</div><div class="muted">One order a force carries out without hearing from you again.</div>'
          f'<div class="field"><span class="label">Aim</span>{aims}</div>'
          '<div class="field"><span class="label">Force</span><div class="option on"><span class="ring"></span><div><span class="name">The Larch Picket</span><div class="muted">strength 1 · at Larch</div></div></div></div>'
          '<div class="field"><span class="label">Target</span><div class="option on"><span class="ring"></span><div><span class="name">Gall</span><div class="muted">27 million km beyond Skerry</div></div></div></div>'
          f'<div class="field"><span class="label">Thrust</span>{opts}</div>{"" if phone else send}</div>')


def Chapter4(device):
  mm = device['mm']
  if device is PHONE:
    footer = ('<div class="subject" style="margin:0 var(--gap) 4px;padding:4px"><span class="btn primary wide">Send operation</span>'
              '<div class="muted" style="margin-top:4px">Passes Gall Wed 11:33 there · you hear from 11:36</div></div>')
    body = (Band(device, 4) + TopBar(device, 'Tue 07:00', 'aboard the court ship · Larch') +
            f'<div class="content" style="overflow:hidden">{Composer(mm, subjectSend=False, compact=True, phone=True)}</div>{footer}' +
            Adviser(8, 0, 374, 'The game works out', 'when each report is due. Send it.', '6 of 8', nextButton=False, bottom=225) + TabBar('Regions'))
  else:
    w, h = 520, 870
    m, larch, skerry, gall = ExerciseMap(w, h, mm, {'gall': True, 'gallSub': 'raiders\' tracks lead here', 'tracks': True, 'scout': True})
    head = '<span><b>Tue 07:00</b> · Larch to Gall</span><span>Legend</span>'
    left = ('<div class="pane" style="width:440px"><div class="card open"><div class="title">Your aim</div><div><b>Find the raiders\' base.</b> '
            'Their ships come from somewhere beyond Skerry.</div></div></div>')
    middle = f'<div class="pane" style="width:560px">{Composer(mm)}</div>'
    right = f'<div class="pane bare" style="flex:1;display:flex">{MapBox(m, head, "<span>Grid squares: 10 million km</span>")}</div>'
    body = (Band(device, 4) + TopBar(device, 'Tue 07:00', 'aboard the court ship · Larch', '12:00') + Tabs('Regions') +
            f'<div class="panes">{left}{middle}{right}</div>' +
            Adviser(40, 640, 400, 'The game works out', 'when each report is due. Send it.', 'Chapter 4 · 6 of 8', nextButton=False))
  return Page(device, 'Chapter 4, step 4.6', body)


def Chapter5(device):
  mm = device['mm']
  text = 'Home is 17 minutes of light away, Vesper 2, the Pale nearly 5 hours. Each has a governor acting on your standing orders.'
  if device is PHONE:
    w, h = 390, 680
    m, home, vesper, pale, ship = ArdenMap(w, h, mm)
    hole = Hole(6, 12, 300, 370)
    head = '<span><b>Mon 07:00</b> · Arden</span><span>Legend</span>'
    body = (Band(device, 5, real=True) + TopBar(device, 'Mon 07:00', 'court ship') +
            f'<div class="content" style="padding:0">{MapBox(m, head, "", hole)}</div>' +
            Adviser(8, 0, 374, 'Three regions.', text, '2 of 6', bottom=82) + TabBar('Map'))
  else:
    w, h = 560, 870
    m, home, vesper, pale, ship = ArdenMap(w, h, mm)
    head = '<span><b>Mon 07:00</b> · Arden</span><span>Legend</span>'
    left = ('<div class="pane" style="width:470px"><div class="headline">No news yet.</div>'
            '<div class="subline">Reports take time to reach you: Home 17 min, Vesper 2 min, the Pale 4 h 59 min.</div>'
            '<div class="card"><div class="title">Your aims this week</div><div>1. <b>Find and strike the raiders\' base.</b></div>'
            '<div>2. <b>Bring the Farpoint consignment home.</b></div></div></div>')
    middle = '<div class="pane bare" style="width:500px"></div>'
    right = f'<div class="pane bare subject" style="flex:1;display:flex">{MapBox(m, head, "<span>Arden · tilted view</span>")}</div>'
    body = (Band(device, 5, real=True) + TopBar(device, 'Mon 07:00', 'aboard the court ship', None, 'Take the seat') + Tabs('Briefing') +
            f'<div class="panes">{left}{middle}{right}</div>' +
            Adviser(560, 330, 440, 'Three regions.', text, 'Chapter 5 · 2 of 6'))
  return Page(device, 'Chapter 5, step 5.2', body)


PAGES = [('ch1', Chapter1), ('ch2', Chapter2), ('failure', Failure), ('ch3', Chapter3), ('ch4', Chapter4), ('ch5', Chapter5)]


def main():
  lines = []
  for name, make in PAGES:
    for device in (PHONE, DESKTOP):
      file = f'{name}-{device["name"]}'
      (HERE / f'{file}.html').write_text(make(device), encoding='utf-8')
      lines.append(f'{file} {device["width"]} {device["height"]} fixed')
  (HERE / 'pages.txt').write_text('\n'.join(lines) + '\n', encoding='utf-8')


if __name__ == '__main__':
  main()
