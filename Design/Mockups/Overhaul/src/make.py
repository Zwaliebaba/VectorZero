"""Writes the HTML mockups of Design/Overhaul.md, one self-contained file per shot and size class.

  python3 Design/Mockups/Overhaul/src/make.py
  node Design/Mockups/Overhaul/src/render.js

Nothing here is built: every name, figure and time drawn is illustrative, and the README beside the PNGs lists what was guessed.
The CSS is overhaul.css, copied inline into every page so that each file stands alone.
"""

import math
import pathlib
import random

HERE = pathlib.Path(__file__).parent
CSS = (HERE / 'overhaul.css').read_text(encoding='utf-8')

C = {'background': '#04060B', 'panel': '#0E1320', 'raised': '#1B2236', 'text': '#E1E8F5', 'muted': '#94A3BD', 'accent': '#4D9EF2',
     'needs': '#F2B441', 'standing': '#5FC7B8', 'motion': '#A98BF0', 'warning': '#F2716B', 'line': '#26304A'}

FOOTER = 'Mockup — illustrative, not a specification (Overhaul.md)'

TABLET = {'name': 'tablet', 'width': 1600, 'height': 1000}
PHONE = {'name': 'phone', 'width': 430, 'height': 932}

TILT_DEGREES = 35.0
TILT = math.cos(math.radians(TILT_DEGREES))


# ── Shapes ──────────────────────────────────────────────────────────────────────────────────────

def Glyph(kind, color, size=24, width=1.8):
  """A module or a good, drawn as a few strokes in a 24-unit box."""
  s = f'fill="none" stroke="{color}" stroke-width="{width}" stroke-linecap="round" stroke-linejoin="round"'
  f = f'fill="{color}"'
  paths = {
    'command': f'<path {s} d="M12 2.5 L20.2 7.2 V16.8 L12 21.5 L3.8 16.8 V7.2 Z"/><circle cx="12" cy="12" r="3.4" {f}/>',
    'mine': f'<path {s} d="M4.5 5 H19.5 L12 20.5 Z"/><path {s} d="M8.3 10.5 H15.7"/>',
    'ice': f'<path {s} d="M12 3 V21 M4.2 7.5 L19.8 16.5 M4.2 16.5 L19.8 7.5"/><path {s} d="M9.5 3.8 L12 6 L14.5 3.8 M9.5 20.2 L12 18 L14.5 20.2"/>',
    'depot': f'<rect {s} x="3.5" y="12.5" width="8" height="8" rx="1"/><rect {s} x="12.5" y="12.5" width="8" height="8" rx="1"/>'
             f'<rect {s} x="8" y="3.5" width="8" height="8" rx="1"/>',
    'shipyard': f'<path {s} d="M4 21 V5 H20 V21"/><path {f} d="M12 8 L16 18.5 L12 16.3 L8 18.5 Z"/>',
    'array': f'<path {s} d="M3.5 9 A9.5 9.5 0 0 0 15 20.5 Z"/><path {s} d="M9.3 14.7 L17 7"/><circle cx="18" cy="6" r="2.2" {f}/>',
    'lab': f'<path {s} d="M9 3 H15 M10.2 3 V9.5 L4.8 19 Q4.2 21 6.5 21 H17.5 Q19.8 21 19.2 19 L13.8 9.5 V3"/><path {s} d="M7.2 15.5 H16.8"/>',
    'defences': f'<path {s} d="M3.5 20.5 V9.5 H7 V5.5 H10.2 V9.5 H13.8 V5.5 H17 V9.5 H20.5 V20.5 Z"/>',
    'dock': f'<path {s} d="M4.5 4 V15 Q4.5 20.5 10 20.5 H14 Q19.5 20.5 19.5 15 V4"/><path {s} d="M12 4 V14"/><path {f} d="M9.5 14 H14.5 L12 17.5 Z"/>',
    'habitat': f'<path {s} d="M2.5 19.5 H21.5"/><path {s} d="M4.5 19.5 A7.5 7.5 0 0 1 19.5 19.5"/><path {s} d="M12 12 V19.5 M8 14.5 V19.5 M16 14.5 V19.5"/>',
    'materials': f'<path {s} d="M12 2.8 L20 7.3 V16.7 L12 21.2 L4 16.7 V7.3 Z"/><path {s} d="M4 7.3 L12 11.8 L20 7.3 M12 11.8 V21.2"/>',
    'propellant': f'<path {s} d="M12 2.8 C12 2.8 5.5 10.5 5.5 14.8 A6.5 6.5 0 0 0 18.5 14.8 C18.5 10.5 12 2.8 12 2.8 Z"/>',
    'plus': f'<path {s} d="M12 5 V19 M5 12 H19"/>',
    'survey': f'<path {f} d="M12 3 L18 20 L12 16.5 L6 20 Z"/>',
  }
  return f'<svg width="{size}" height="{size}" viewBox="0 0 24 24" style="flex:none;display:block">{paths[kind]}</svg>'


def GlyphInSvg(kind, color, x, y, size, width=1.8):
  """The same glyph, placed inside a larger SVG with its centre at (x, y)."""
  inner = Glyph(kind, color, size, width)
  return inner.replace('<svg ', f'<svg x="{x - size / 2:.1f}" y="{y - size / 2:.1f}" ', 1).replace(' style="flex:none;display:block"', '')


def Icon(kind, color, size=16):
  paths = {
    'needs': f'<path d="M8 0.8 L15.2 8 L8 15.2 L0.8 8 Z" fill="{color}"/>',
    'news': f'<circle cx="8" cy="8" r="2.4" fill="{color}"/><path d="M3.8 3.8 A6 6 0 0 0 3.8 12.2 M12.2 3.8 A6 6 0 0 1 12.2 12.2" stroke="{color}" stroke-width="1.6" fill="none" stroke-linecap="round"/>',
    'due': f'<circle cx="8" cy="8" r="6.3" fill="none" stroke="{color}" stroke-width="1.6"/><path d="M8 4.2 V8 L10.6 9.6" stroke="{color}" stroke-width="1.6" fill="none" stroke-linecap="round"/>',
    'motion': f'<path d="M1.5 3 L14.5 8 L1.5 13 L4.8 8 Z" fill="{color}"/>',
    'warning': f'<path d="M8 1.2 L15.2 14.6 H0.8 Z" fill="{color}"/>',
    'standing': f'<path d="M8 1 L14 3.5 V8 C14 11.5 11 14 8 15 C5 14 2 11.5 2 8 V3.5 Z" fill="{color}"/>',
    'back': f'<path d="M10.5 2.5 L5 8 L10.5 13.5" stroke="{color}" stroke-width="2" fill="none" stroke-linecap="round" stroke-linejoin="round"/>',
    'map': f'<ellipse cx="8" cy="9" rx="6.8" ry="4.2" fill="none" stroke="{color}" stroke-width="1.5"/><circle cx="8" cy="9" r="1.9" fill="{color}"/>'
           f'<circle cx="13" cy="6.2" r="1.3" fill="{color}"/>',
  }
  return f'<svg width="{size}" height="{size}" viewBox="0 0 16 16" style="flex:none;display:block">{paths[kind]}</svg>'


def Logo(size=26):
  return (f'<svg width="{size}" height="{size}" viewBox="0 0 26 26"><circle cx="13" cy="13" r="11" fill="none" stroke="{C["accent"]}" stroke-width="1.6"/>'
          f'<path d="M6.5 8 L13 19.5 L19.5 8" fill="none" stroke="{C["text"]}" stroke-width="2.2" stroke-linejoin="round"/>'
          f'<circle cx="13" cy="13" r="1.8" fill="{C["accent"]}"/></svg>')


def TextWidth(text, size):
  """A rough width of a line of Inter, for sizing label plates in SVG."""
  wide = sum(1 for ch in text if ch in 'MWmw')
  narrow = sum(1 for ch in text if ch in 'iljtf1 .,·:')
  return size * (0.58 * (len(text) - wide - narrow) + 0.82 * wide + 0.32 * narrow)


# ── Space ───────────────────────────────────────────────────────────────────────────────────────

def Starfield(width, height, seed, count):
  rng = random.Random(seed)
  out = []
  for _ in range(count):
    x = rng.uniform(0, width)
    y = rng.uniform(0, height)
    r = rng.choice([0.5, 0.6, 0.7, 0.8, 0.9, 1.1, 1.4])
    o = rng.uniform(0.2, 0.75)
    tint = rng.choice(['#cfdcf2', '#cfdcf2', '#cfdcf2', '#f2e3c8', '#bcd0ff'])
    out.append(f'<circle cx="{x:.1f}" cy="{y:.1f}" r="{r}" fill="{tint}" opacity="{o:.2f}"/>')
  return ''.join(out)


PALETTES = {
  'moon': ['#d9dde6', '#9aa1ae', '#5c6270', '#2a2e38', '#101218'],
  'veil': ['#e7d8c6', '#b39a80', '#76604c', '#3a2e24', '#120e0a'],
  'giant': ['#f2dcb0', '#c9a066', '#8c6a3c', '#46331c', '#140e08'],
  'icegiant': ['#d6f0f4', '#8cc7d4', '#4f8c9e', '#22424f', '#0a141a'],
  'rock': ['#e3b498', '#b0735a', '#764633', '#3a2118', '#120a07'],
  'tessaly': ['#cfe3d6', '#93b7a3', '#5c8070', '#2c4038', '#0d1512'],
}


def Sphere(uid, cx, cy, r, palette, light, seed=0, craters=0, bands=0, grey=False):
  """A sphere lit from the direction light (a unit vector in screen space, towards the light)."""
  p = PALETTES[palette]
  if grey:
    p = ['#c4c8d0', '#8d939e', '#575c66', '#272a32', '#0e1015']
  lx, ly = light
  fx = 50 + lx * 38
  fy = 50 + ly * 38
  defs = (f'<radialGradient id="{uid}g" cx="{fx:.1f}%" cy="{fy:.1f}%" r="85%" fx="{fx:.1f}%" fy="{fy:.1f}%">'
          f'<stop offset="0" stop-color="{p[0]}"/><stop offset="0.25" stop-color="{p[1]}"/><stop offset="0.55" stop-color="{p[2]}"/>'
          f'<stop offset="0.8" stop-color="{p[3]}"/><stop offset="1" stop-color="{p[4]}"/></radialGradient>'
          f'<clipPath id="{uid}c"><circle cx="{cx:.1f}" cy="{cy:.1f}" r="{r:.1f}"/></clipPath>')
  body = f'<circle cx="{cx:.1f}" cy="{cy:.1f}" r="{r:.1f}" fill="url(#{uid}g)"/>'
  detail = []
  rng = random.Random(seed)
  for i in range(bands):
    y = cy - r + (i + 0.5) * 2 * r / bands + rng.uniform(-r * 0.04, r * 0.04)
    h = rng.uniform(r * 0.04, r * 0.12)
    detail.append(f'<rect x="{cx - r:.1f}" y="{y:.1f}" width="{2 * r:.1f}" height="{h:.1f}" fill="{rng.choice([p[0], p[3]])}" opacity="{rng.uniform(0.08, 0.2):.2f}"/>')
  for _ in range(craters):
    a = rng.uniform(0, 2 * math.pi)
    d = math.sqrt(rng.uniform(0, 1)) * r * 0.95
    x = cx + math.cos(a) * d
    y = cy + math.sin(a) * d
    cr = rng.choice([0.03, 0.04, 0.05, 0.06, 0.08, 0.11]) * r
    squash = math.sqrt(max(0.15, 1 - (d / r) ** 2))
    ang = math.degrees(math.atan2(y - cy, x - cx))
    detail.append(f'<g transform="translate({x:.1f} {y:.1f}) rotate({ang:.0f}) scale({squash:.2f} 1)">'
                  f'<circle r="{cr:.1f}" fill="#000" opacity="0.22"/>'
                  f'<circle cx="{-lx * cr * 0.25:.1f}" cy="{-ly * cr * 0.25:.1f}" r="{cr * 0.82:.1f}" fill="none" stroke="#fff" stroke-opacity="0.13" stroke-width="{max(0.6, cr * 0.12):.1f}"/></g>')
  # The night side: a dark crescent away from the light.
  shade = (f'<radialGradient id="{uid}n" cx="{50 + lx * 70:.1f}%" cy="{50 + ly * 70:.1f}%" r="110%">'
           f'<stop offset="0.55" stop-color="#000" stop-opacity="0"/><stop offset="1" stop-color="#000" stop-opacity="0.75"/></radialGradient>')
  defs += shade
  night = f'<circle cx="{cx:.1f}" cy="{cy:.1f}" r="{r:.1f}" fill="url(#{uid}n)"/>'
  rim = f'<circle cx="{cx:.1f}" cy="{cy:.1f}" r="{r:.1f}" fill="none" stroke="{p[0]}" stroke-opacity="0.18" stroke-width="{max(1, r * 0.012):.1f}"/>'
  return defs, body + f'<g clip-path="url(#{uid}c)">' + ''.join(detail) + night + '</g>' + rim


# ── Build sites ─────────────────────────────────────────────────────────────────────────────────

def Site(site, x, y, radius, font):
  """One build site: a round pad big enough for a finger, its module's glyph, its level, and a label plate."""
  state = site.get('state', 'built')
  out = []
  label = site.get('label', '')
  sub = site.get('sub', '')
  if site.get('selected'):
    out.append(f'<circle cx="{x:.1f}" cy="{y:.1f}" r="{radius + 14:.1f}" fill="none" stroke="{C["accent"]}" stroke-width="3" opacity="0.9"/>')
    out.append(f'<circle cx="{x:.1f}" cy="{y:.1f}" r="{radius + 26:.1f}" fill="none" stroke="{C["accent"]}" stroke-width="1.5" opacity="0.35"/>')
  if state == 'free':
    out.append(f'<circle cx="{x:.1f}" cy="{y:.1f}" r="{radius:.1f}" fill="rgba(4,6,11,0.4)" stroke="{C["muted"]}" stroke-width="1.6" stroke-dasharray="6 5"/>')
    color = C['muted']
  elif state == 'empty':
    out.append(f'<circle cx="{x:.1f}" cy="{y:.1f}" r="{radius + 5:.1f}" fill="#04060B" opacity="0.35"/>')
    out.append(f'<circle cx="{x:.1f}" cy="{y:.1f}" r="{radius:.1f}" fill="rgba(14,19,32,0.72)" stroke="{C["accent"]}" stroke-width="2" stroke-dasharray="6 5"/>')
    out.append(GlyphInSvg('plus', C['accent'], x, y, radius * 0.85, 2.2))
    label = label or '+ Build'
    color = C['accent']
  elif state == 'unheard':
    out.append(f'<circle cx="{x:.1f}" cy="{y:.1f}" r="{radius:.1f}" fill="rgba(4,6,11,0.55)" stroke="{C["muted"]}" stroke-width="1.6" stroke-dasharray="3 5"/>')
    out.append(GlyphInSvg(site['kind'], C['muted'], x, y, radius * 0.95, 1.4).replace('<svg ', '<svg opacity="0.55" ', 1))
    color = C['muted']
  else:
    ring = C['accent'] if state != 'reported' else '#8a96ab'
    out.append(f'<ellipse cx="{x:.1f}" cy="{y + radius * 0.55:.1f}" rx="{radius * 1.15:.1f}" ry="{radius * 0.55:.1f}" fill="#000" opacity="0.35"/>')
    out.append(f'<circle cx="{x:.1f}" cy="{y:.1f}" r="{radius:.1f}" fill="#0A0F1A" stroke="{ring}" stroke-width="2.4"/>')
    out.append(f'<circle cx="{x:.1f}" cy="{y:.1f}" r="{radius - 5:.1f}" fill="none" stroke="{ring}" stroke-opacity="0.25" stroke-width="1"/>')
    out.append(GlyphInSvg(site['kind'], C['text'] if state != 'reported' else '#b9c1cf', x, y, radius * 0.95, 1.9))
    if state == 'building':
      frac = site.get('progress', 0.3)
      a0 = -math.pi / 2
      a1 = a0 + 2 * math.pi * frac
      rr = radius + 6
      large = 1 if frac > 0.5 else 0
      out.append(f'<circle cx="{x:.1f}" cy="{y:.1f}" r="{rr:.1f}" fill="none" stroke="{C["line"]}" stroke-width="4"/>')
      out.append(f'<path d="M{x + rr * math.cos(a0):.1f} {y + rr * math.sin(a0):.1f} A{rr:.1f} {rr:.1f} 0 {large} 1 {x + rr * math.cos(a1):.1f} {y + rr * math.sin(a1):.1f}" '
                 f'fill="none" stroke="{C["accent"]}" stroke-width="4" stroke-linecap="round"/>')
    level = site.get('level')
    if level:
      bx = x + radius * 0.72
      by = y - radius * 0.72
      br = max(10, radius * 0.3)
      out.append(f'<circle cx="{bx:.1f}" cy="{by:.1f}" r="{br:.1f}" fill="{ring}" stroke="#04060B" stroke-width="2"/>')
      out.append(f'<text x="{bx:.1f}" y="{by + br * 0.38:.1f}" text-anchor="middle" font-size="{br * 1.05:.1f}" font-weight="700" fill="#04101F">{level}</text>')
    color = C['text']
  # The label plate.
  lines = [label] + ([sub] if sub else [])
  w = max(TextWidth(lines[0], font) * 1.06, TextWidth(sub, font * 0.86) if sub else 0) + font * 1.2
  h = font * 1.5 + (font * 1.25 if sub else 0)
  ly = y + radius + (radius * 0.28 if state not in ('empty', 'unheard', 'free') else 8)
  out.append(f'<rect x="{x - w / 2:.1f}" y="{ly:.1f}" width="{w:.1f}" height="{h:.1f}" rx="{font * 0.5:.1f}" fill="rgba(4,6,11,0.78)" '
             f'stroke="{C["line"]}" stroke-width="1"/>')
  out.append(f'<text x="{x:.1f}" y="{ly + font * 1.08:.1f}" text-anchor="middle" font-size="{font}" font-weight="700" fill="{color}">{lines[0]}</text>')
  if sub:
    subcolor = site.get('subcolor', C['muted'])
    out.append(f'<text x="{x:.1f}" y="{ly + font * 2.28:.1f}" text-anchor="middle" font-size="{font * 0.86:.1f}" fill="{subcolor}">{sub}</text>')
  return ''.join(out)


GRID_SLOTS = {
  5: [(-0.55, -1), (0.55, -1), (1, 0.9), (0, 1.05), (-1, 0.9)],
  6: [(-1, -1), (0, -1), (1, -1), (1, 1), (0, 1), (-1, 1)],
  8: [(-1, -1), (0, -1), (1, -1), (1, 0), (1, 1), (0, 1), (-1, 1), (-1, 0)],
}


def SitePositions(count, cx, cy, ring, grid=None):
  """Command in the middle of the face, the other sites round it, first at the top-left, clockwise.
  On a phone the sites sit on a grid instead, so that their labels clear each other."""
  pos = [(cx, cy)]
  n = count - 1
  if grid:
    return pos + [(cx + gx * grid[0], cy + gy * grid[1]) for gx, gy in GRID_SLOTS[n]]
  for i in range(n):
    a = math.radians(-125 + i * 360.0 / n)
    pos.append((cx + math.cos(a) * ring, cy + math.sin(a) * ring * 0.92))
  return pos


def PlanetScene(width, height, cx, cy, r, sites, seed, siteRadius, font, faded=False, palette='moon', parent=None, extra='', grid=None):
  """The planet screen's picture: the starfield, the parent body far behind, the moon large, and its sites."""
  light = (-0.62, -0.5)
  norm = math.hypot(*light)
  light = (light[0] / norm, light[1] / norm)
  defs = []
  body = [f'<rect width="{width}" height="{height}" fill="{C["background"]}"/>', Starfield(width, height, seed, int(width * height / 2600))]
  if parent:
    px, py, pr, ppal = parent
    d, b = Sphere('par', px, py, pr, ppal, light, seed + 1, bands=14, grey=faded)
    defs.append(d)
    body.append(f'<g opacity="{0.5 if not faded else 0.3}">{b}</g>')
  # A faint halo round the moon, lit from the sun's side.
  defs.append(f'<radialGradient id="halo"><stop offset="0.7" stop-color="{C["accent"]}" stop-opacity="0.16"/><stop offset="1" stop-color="{C["accent"]}" stop-opacity="0"/></radialGradient>')
  body.append(f'<circle cx="{cx}" cy="{cy}" r="{r * 1.28:.1f}" fill="url(#halo)" opacity="{0.25 if faded else 1}"/>')
  d, b = Sphere('moon', cx, cy, r, palette, light, seed + 2, craters=46, grey=faded)
  defs.append(d)
  body.append(f'<g opacity="0.62">{b}</g>' if faded else b)
  # The outpost's roads: thin lines from Command to every site.
  pos = SitePositions(len(sites), cx, cy + r * 0.02, r * sites[0].get('ring', 0.64), grid)
  road = '#8a96ab' if faded else C['accent']
  for (x, y), s in zip(pos[1:], sites[1:]):
    dash = ' stroke-dasharray="5 6"' if s.get('state') in ('empty', 'unheard') else ''
    body.append(f'<line x1="{pos[0][0]:.1f}" y1="{pos[0][1]:.1f}" x2="{x:.1f}" y2="{y:.1f}" stroke="{road}" stroke-opacity="0.35" stroke-width="2"{dash}/>')
  for (x, y), s in zip(pos, sites):
    body.append(Site(s, x, y, siteRadius * (1.12 if s['kind'] == 'command' else 1), font))
  group = ''.join(body) + extra
  return f'<svg class="scene" width="{width}" height="{height}" viewBox="0 0 {width} {height}" font-family="Segoe UI, Inter, sans-serif"><defs>{"".join(defs)}</defs>{group}</svg>'


# ── Frame pieces ────────────────────────────────────────────────────────────────────────────────

def Good(kind, value, rate, cap=None):
  capText = f'<span class="r">/ {cap}</span>' if cap else ''
  rateText = f'<span class="r">{rate}</span>' if rate else ''
  return f'<span class="good">{Glyph(kind, C["text"], 20)}<span class="n">{value}</span>{capText}{rateText}</span>'


def Pool(goods, stamp):
  return f'<div class="pool">{"".join(goods)}{stamp}</div>'


LIVE = '<span class="live"><i></i>LIVE</span>'


def TopBar(device, place, placeSub, pool, clock, clockSub, back=None, mapButton=True):
  if device is PHONE:
    backHtml = f'<div class="navbtn" style="padding:0 10px">{Icon("back", C["accent"], 18)}<span style="font-size:0.9em">{back}</span></div>' if back else \
      f'<div class="logo">{Logo(24)}</div>'
    mapHtml = f'<div class="navbtn">{Icon("map", C["accent"], 22)}</div>' if mapButton else ''
    return (f'<div class="topbar" style="height:58px;gap:10px;padding:0 10px">{backHtml}'
            f'<div class="place" style="flex:1"><b>{place}</b><span>{placeSub}</span></div>'
            f'<div class="clock"><b>{clock}</b><span>{clockSub}</span></div>{mapHtml}</div>'
            f'<div class="abs" style="left:0;right:0;top:58px;height:46px;display:flex;align-items:center;justify-content:center;z-index:19;'
            f'background:rgba(14,19,32,0.82);border-bottom:1px solid {C["line"]}">{pool.replace("margin-left: auto", "")}</div>')
  backHtml = f'<div class="navbtn">{Icon("back", C["accent"], 18)}{back}</div>' if back else ''
  mapHtml = f'<div class="navbtn">{Icon("map", C["accent"], 20)}System map</div>' if mapButton else ''
  return (f'<div class="topbar"><div class="logo">{Logo()}VECTOR:ZERO</div>{backHtml}'
          f'<div class="place"><b>{place}</b><span>{placeSub}</span></div>{pool}'
          f'<div class="clock"><b>{clock}</b><span>{clockSub}</span></div>{mapHtml}</div>')


def Card(card, phone=False):
  if phone and 'short' in card:
    card = dict(card, sub=card['short'])
  kind = card['kind']
  color = {'decision': C['needs'], 'news': C['accent'], 'due': C['muted'], 'motion': C['motion'], 'danger': C['warning']}[kind]
  icon = {'decision': 'needs', 'news': 'news', 'due': 'due', 'motion': 'motion', 'danger': 'warning'}[kind]
  word = card.get('word', {'decision': 'Decision', 'news': 'News', 'due': 'Coming up', 'motion': 'In flight', 'danger': 'Warning'}[kind])
  when = f'<span class="when">{card["when"]}</span>' if card.get('when') else ''
  sub = f'<div class="sub">{card["sub"]}</div>' if card.get('sub') else ''
  jump = f'<div class="jump">›</div>' if card.get('jump', True) else ''
  return (f'<div class="card {kind}"><div class="ico">{Icon(icon, color, 18)}</div><div class="body">'
          f'<div class="kind" style="color:{color}">{word}</div><div class="title">{card["title"]}</div>{sub}{when}</div>{jump}</div>')


def RailMini(cards, bottom=26):
  """The phone's rail folded to one line, for a screen whose own panel needs the room: the first card, and how many more."""
  first = cards[0]
  color = C['needs'] if first['kind'] == 'decision' else C['accent']
  return (f'<div class="rail strip" style="left:0;right:0;bottom:{bottom}px;height:56px;flex-direction:row;align-items:center;padding:0 12px;gap:10px">'
          f'{Icon("needs", color, 16)}<div style="flex:1;min-width:0;white-space:nowrap;overflow:hidden;text-overflow:ellipsis">'
          f'<b>{first["title"]}</b> <span class="needs" style="font-size:0.86em;font-weight:700">{first.get("when", "")}</span></div>'
          f'<span class="muted" style="white-space:nowrap">+{len(cards) - 1}</span><span class="accent" style="font-size:1.4em">⌃</span></div>')


def Rail(device, cards, top, bottom=26, width=360, stripHeight=168):
  decisions = sum(1 for c in cards if c['kind'] == 'decision')
  count = f'{decisions} decision{"s" if decisions != 1 else ""}' if decisions else 'nothing needs you'
  head = f'<div class="head">{Icon("needs", C["needs"], 12)} Events<span class="count {"needs" if decisions else "muted"}">{count}</span></div>'
  if device is PHONE:
    return (f'<div class="rail strip" style="left:0;right:0;bottom:{bottom}px;height:{stripHeight}px">{head}'
            f'<div class="row">{"".join(Card(c, True) for c in cards)}</div></div>')
  out = [head]
  section = None
  names = {'decision': 'Needs you', 'danger': 'Needs you', 'news': 'News', 'motion': 'In flight', 'due': 'Coming up'}
  for c in cards:
    if names[c['kind']] != section:
      section = names[c['kind']]
      out.append(f'<div class="sect">{section}</div>')
    out.append(Card(c))
  return f'<div class="rail" style="right:0;top:{top}px;bottom:{bottom}px;width:{width}px">{"".join(out)}</div>'


def QueueRow(kind, name, sub, time, timeSub, progress=None, on=False):
  queued = progress is None
  bar = f'<div class="bar"><i style="width:{progress * 100:.0f}%"></i></div>' if not queued else ''
  return (f'<div class="qrow{" on" if on else ""}"><div class="glyph{" queued" if queued else ""}">{Glyph(kind, C["text"] if not queued else C["muted"], 22)}</div>'
          f'<div class="what"><b>{name}</b><span>{sub}</span>{bar}</div><div class="time">{time}<span>{timeSub}</span></div></div>')


def Page(device, title, content):
  w = device['width']
  h = device['height']
  extra = ':root { --em: 13px; --target: 48px; }' if device is PHONE else ''
  return (f'<!doctype html>\n<html><head><meta charset="utf-8"><title>{title}</title>\n<style>\n{CSS}{extra}\nbody {{ width: {w}px; height: {h}px; }}\n</style>\n'
          f'</head><body><div class="screen">\n{content}\n<div class="footer">{FOOTER}</div>\n</div></body></html>\n')


# ── The start base (D94) ────────────────────────────────────────────────────────────────────────

START_SITES = [
  {'kind': 'command', 'level': 1, 'label': 'Command 1', 'ring': 0.62},
  {'kind': 'mine', 'level': 1, 'label': 'Mine 1', 'sub': 'Mine 2 building', 'subcolor': C['accent'], 'state': 'building', 'progress': 0.2},
  {'kind': 'ice', 'level': 1, 'label': 'Ice works 1'},
  {'kind': 'plus', 'state': 'empty', 'sub': 'Shipyard 1 queued', 'subcolor': C['muted']},
  {'kind': 'plus', 'state': 'empty'},
  {'kind': 'plus', 'state': 'empty'},
]

START_POOL = [Good('materials', '150', '+60/h', '500'), Good('propellant', '80', '+30/h', '300')]
START_POOL_BEFORE = [Good('materials', '420', '+60/h', '500'), Good('propellant', '160', '+30/h', '300')]

START_CARDS = [
  {'kind': 'decision', 'word': 'Your choice', 'title': 'Two free sites: what to build next?', 'sub': 'Lab, Array, Depot, Habitat… A Lab opens research.',
   'short': 'Lab, Array, Depot, Habitat…', 'when': 'No deadline'},
  {'kind': 'news', 'title': 'Outpost founded on Cradle', 'sub': 'Mine 1 and Ice works 1 are running. 18:02'},
  {'kind': 'due', 'title': 'Next news: survey ship arrives 22:45', 'sub': 'At Veil, the next moon out', 'jump': True},
]

# The site sheet is drawn before Mine 2 and Shipyard 1 were queued, so all three free sites are still open.
START_CARDS_BEFORE = [dict(START_CARDS[0], title='Three free sites: what to build next?', sub='Lab, Shipyard, Array, Depot… A Lab opens research.')] + START_CARDS[1:]


def StartQueue(device, left, top, width):
  rows = (QueueRow('mine', 'Mine 2', 'Upgrading Mine 1', '4 min', 'left', 0.2, on=True)
          + QueueRow('shipyard', 'Shipyard 1', 'Queued · free site', '20 min', 'after Mine 2'))
  more = '<span class="more">+ Add</span>'
  return f'<div class="panel" style="left:{left}px;top:{top}px;width:{width}px"><h3>Build queue · 2 of 2 slots{more}</h3>{rows}</div>'


def BaseInfo(left, top, width, lines, title):
  rows = ''.join(f'<div class="stat"><span>{k}</span><b>{v}</b></div>' for k, v in lines)
  return f'<div class="panel" style="left:{left}px;top:{top}px;width:{width}px"><h3>{title}</h3>{rows}</div>'


def BaseStart(device):
  if device is PHONE:
    w, h = 430, 932
    scene = PlanetScene(w, h, 215, 330, 190, START_SITES, 7, 28, 12, parent=(400, 120, 170, 'giant'), grid=(118, 100))
    top = TopBar(PHONE, 'Cradle', 'Home base · Hollin group', Pool(START_POOL, LIVE), 'Thu 18:24', 'day 1')
    queue = StartQueue(PHONE, 10, 568, 410)
    rail = Rail(PHONE, START_CARDS, 0, stripHeight=172)
    return Page(PHONE, 'base-start, phone', scene + top + queue + rail)
  w, h = 1600, 1000
  scene = PlanetScene(1240, h, 650, 520, 290, START_SITES, 7, 40, 15, parent=(1180, 150, 360, 'giant'))
  top = TopBar(TABLET, 'Cradle', 'Home base · moon of Hollin · home group', Pool(START_POOL, LIVE), 'Thu 18:24', 'day 1 of the run')
  info = BaseInfo(20, 84, 270, [('Command', 'level 1'), ('Build sites', '3 of 6 used'), ('Staffing', '3 of 4'), ('Light to Veil', '2.4 s')], 'Cradle outpost')
  queue = StartQueue(TABLET, 20, 742, 330)
  rail = Rail(TABLET, START_CARDS, 64)
  return Page(TABLET, 'base-start, tablet', scene + top + info + queue + rail)


# ── About a week in ─────────────────────────────────────────────────────────────────────────────

WEEK_SITES = [
  {'kind': 'command', 'level': 3, 'label': 'Command 3', 'ring': 0.68},
  {'kind': 'mine', 'level': 3, 'label': 'Mine 3'},
  {'kind': 'ice', 'level': 2, 'label': 'Ice works 2'},
  {'kind': 'lab', 'level': 2, 'label': 'Lab 2', 'sub': 'Researching', 'subcolor': C['accent']},
  {'kind': 'array', 'level': 2, 'label': 'Array 2'},
  {'kind': 'shipyard', 'level': 2, 'label': 'Shipyard 2'},
  {'kind': 'dock', 'level': 1, 'label': 'Dock 1'},
  {'kind': 'habitat', 'level': 2, 'label': 'Habitat 2'},
  {'kind': 'defences', 'level': 1, 'label': 'Defences 1', 'sub': '3 h 10 min', 'subcolor': C['accent'], 'state': 'building', 'progress': 0.55},
]

WEEK_POOL = [Good('materials', '2,340', '+210/h', '4,000'), Good('propellant', '1,120', '+95/h', '2,500')]

WEEK_CARDS = [
  {'kind': 'decision', 'title': 'Raider scout sighted, 2 days out', 'sub': 'Heading in from the outer belt. Hold, hide or meet it.',
   'short': 'Hold, hide or meet it.', 'when': 'Decide by Thu 19:00'},
  {'kind': 'news', 'title': 'Veil: Depot 1 finished', 'sub': 'The home pool can now hold 4,000 materials. 19:41'},
  {'kind': 'news', 'title': 'Freighter back from Veil', 'sub': '220 propellant into the home pool. 17:10'},
  {'kind': 'due', 'title': 'Governor\'s charter researched', 'sub': 'Lab 2 · Thu 23:20'},
  {'kind': 'due', 'title': 'Next news: survey ship at Marrow', 'sub': 'Fri 11:20 · nothing needs you overnight'},
]


def WeekQueues(device, left, top, width, compact=False):
  build = (QueueRow('defences', 'Defences 1', 'New, on the last site', '3 h 10 min', 'left', 0.55, on=True)
           + ('' if compact else QueueRow('mine', 'Mine 4', 'Queued', '9 h', 'after Defences')))
  research = (QueueRow('lab', 'Governor\'s charter', 'Found in another group', '1 d 3 h', 'left', 0.35, on=True)
              + ('' if compact else QueueRow('array', 'Long-range array', 'Queued', '1 d 14 h', 'after charter')))
  if compact:
    return (f'<div class="panel" style="left:{left}px;top:{top}px;width:{width}px;padding:8px 10px">'
            f'<h3 style="margin-bottom:4px">Build<span class="more">Queue ›</span></h3>{build}'
            f'<h3 style="margin:6px 0 4px">Research<span class="more">Lab ›</span></h3>{research}</div>')
  return (f'<div class="panel" style="left:{left}px;top:{top}px;width:{width}px"><h3>Build queue<span class="more">+ Add</span></h3>{build}'
          f'<h3 style="margin-top:12px">Research · Lab 2<span class="more">+ Add</span></h3>{research}</div>')


def NearChip(left, top, width, phone=False):
  """The near settlement on the neighbouring moon, as a chip: live, and one tap from its own planet screen."""
  if phone:
    d, b = Sphere('veil', 17, 17, 14, 'veil', (-0.7, -0.6), 11, craters=6)
    pic = f'<svg width="34" height="34" viewBox="0 0 34 34" style="flex:none"><defs>{d}</defs>{b}</svg>'
    return (f'<div class="panel" style="left:{left}px;top:{top}px;width:{width}px;display:flex;align-items:center;gap:8px;padding:5px 10px;'
            f'border-radius:99px;min-height:48px">{pic}<div style="flex:1;white-space:nowrap"><b>Veil</b> '
            f'<span class="muted" style="font-size:0.86em">settlement</span></div>{LIVE}<div class="accent" style="font-size:1.4em">›</div></div>')
  d, b = Sphere('veil', 34, 34, 26, 'veil', (-0.7, -0.6), 11, craters=10)
  pic = f'<svg width="68" height="68" viewBox="0 0 68 68" style="flex:none"><defs>{d}</defs>{b}</svg>'
  body = ('<div style="flex:1;min-width:0"><div style="display:flex;align-items:center;gap:8px"><b>Veil</b>' + LIVE + '</div>'
          f'<div class="muted" style="font-size:0.86em;margin-top:3px;white-space:nowrap">Settlement · 2.4 light-seconds</div>'
          f'<div style="display:flex;align-items:center;gap:6px;margin-top:6px">{Glyph("command", C["text"], 18)}{Glyph("mine", C["text"], 18)}'
          f'{Glyph("ice", C["text"], 18)}{Glyph("depot", C["text"], 18)}<span class="muted" style="font-size:0.86em;white-space:nowrap">4 of 6 sites</span></div></div>')
  return (f'<div class="panel" style="left:{left}px;top:{top}px;width:{width}px;display:flex;align-items:center;gap:12px;padding:10px 12px">'
          f'{pic}{body}<div class="accent" style="font-size:1.6em">›</div></div>')


def BaseWeek(device):
  if device is PHONE:
    w, h = 430, 932
    scene = PlanetScene(w, h, 215, 335, 190, WEEK_SITES, 21, 25, 11, parent=(400, 110, 170, 'giant'), grid=(122, 102))
    top = TopBar(PHONE, 'Cradle', 'Home base · Command 3', Pool(WEEK_POOL, LIVE), 'Wed 20:10', 'day 7')
    chip = NearChip(8, 112, 222, True)
    queues = WeekQueues(PHONE, 10, 548, 410, compact=True)
    rail = Rail(PHONE, WEEK_CARDS, 0, stripHeight=172)
    return Page(PHONE, 'base-week1, phone', scene + top + chip + queues + rail)
  scene = PlanetScene(1240, 1000, 680, 525, 300, WEEK_SITES, 21, 38, 14, parent=(1190, 140, 360, 'giant'))
  top = TopBar(TABLET, 'Cradle', 'Home base · moon of Hollin · home group', Pool(WEEK_POOL, LIVE), 'Wed 20:10', 'day 7 of the run')
  info = BaseInfo(20, 84, 320, [('Command', 'level 3'), ('Build sites', '9 of 9 used'), ('Staffing', '9 of 10'), ('Ships berthed', '3 of 4')],
                  'Cradle outpost')
  chip = NearChip(20, 262, 320)
  queues = WeekQueues(TABLET, 20, 640, 340)
  rail = Rail(TABLET, WEEK_CARDS, 64)
  return Page(TABLET, 'base-week1, tablet', scene + top + info + chip + queues + rail)


# ── A site tapped (D85) ─────────────────────────────────────────────────────────────────────────

def Cost(kind, value, have):
  return f'<div class="v">{Glyph(kind, C["text"], 22)}{value}<span class="muted" style="font-size:0.62em;font-weight:400">of {have}</span></div>'


def Staffing(used, after, cap, note):
  segs = []
  for i in range(cap):
    color = C['accent'] if i < used else (C['needs'] if i < after else '#26304A')
    segs.append(f'<i style="flex:1;background:{color};margin-right:3px"></i>')
  return (f'<div class="box"><div class="k">Staffing</div><div class="v">{after} of {cap}<span class="muted" style="font-size:0.62em;font-weight:400">'
          f'after this</span></div><div class="meter" style="background:transparent">{"".join(segs)}</div><div class="s">{note}</div></div>')


def SheetBuild(phone):
  picks = [('shipyard', 'Shipyard', 'on'), ('lab', 'Lab', ''), ('array', 'Array', ''), ('depot', 'Depot', ''), ('habitat', 'Habitat', ''),
           ('dock', 'Dock', ''), ('defences', 'Defences', 'off'), ('mine', 'Mine', 'off')]
  if phone:
    picks = picks[:4] + [('plus', 'More', '')]
  pickHtml = ''.join(f'<div class="pick {s}">{Glyph(k, C["text"] if s != "off" else C["muted"], 28)}{n}</div>' for k, n, s in picks)
  pickNote = '' if phone else ('<div class="muted" style="font-size:0.82em;margin-top:6px">Dimmed: Defences needs Command 2. '
                               'This base has its Mine; upgrade it instead.</div>')
  return (f'<h2><span class="glyph">{Glyph("shipyard", C["text"], 30)}</span><span>Build on site 4<br><span class="muted" style="font-size:0.62em;font-weight:400">'
          f'Free site · east face of Cradle</span></span></h2>'
          f'<div class="sect">Choose a module</div><div class="picker">{pickHtml}</div>{pickNote}'
          f'<div class="sect">Shipyard 1</div>'
          f'<div class="grid2"><div class="box"><div class="k">Materials</div>{Cost("materials", "180", "420")}</div>'
          f'<div class="box"><div class="k">Propellant</div>{Cost("propellant", "60", "160")}</div>'
          f'<div class="box"><div class="k">Build time</div><div class="v">{Icon("due", C["text"], 20)}20 min</div><div class="s">Queue empty: starts now, done 18:41</div></div>'
          f'{Staffing(3, 4, 4, "Command 1 staffs 4. A Habitat staffs more.")}</div>'
          f'<div class="sect">Unlocks</div>'
          f'<div class="unlock">{Glyph("survey", C["accent"], 22)}<div><b>Survey ship</b><div class="muted" style="font-size:0.86em">Build time 40 min · finds the next moon\'s worth</div></div></div>'
          + ('' if phone else f'<div class="unlock">{Glyph("shipyard", C["muted"], 22)}<div><b>Shipyard 2</b><div class="muted" style="font-size:0.86em">'
                              f'Freighters · needs Command 2</div></div></div>')
          + '<div style="display:flex;gap:10px;margin-top:16px"><div class="btn primary" style="flex:1">Add to build queue</div><div class="btn quiet">Cancel</div></div>')


def SheetUpgrade(phone):
  nextLevel = '' if phone else (f'<div class="sect">Next</div>'
                                f'<div class="unlock" style="border-style:dashed">{Glyph("mine", C["muted"], 22)}<div><b class="muted">Mine 3</b>'
                                f'<div class="muted" style="font-size:0.86em">40 min · needs Command 2</div></div></div>')
  lede = '<div style="height:12px"></div>' if phone else '<div class="lede">Raises the materials this mine digs, and lets the Depot\'s next level be built.</div>'
  return (f'<h2><span class="glyph">{Glyph("mine", C["text"], 30)}</span><span>Mine 1 → Mine 2<br><span class="muted" style="font-size:0.62em;font-weight:400">'
          f'Site 2 · north-west face of Cradle</span></span></h2>{lede}'
          f'<div class="grid2"><div class="box"><div class="k">Materials</div>{Cost("materials", "90", "420")}</div>'
          f'<div class="box"><div class="k">Propellant</div>{Cost("propellant", "20", "160")}</div>'
          f'<div class="box"><div class="k">Build time</div><div class="v">{Icon("due", C["text"], 20)}5 min</div><div class="s">Mine 1 keeps digging while it builds</div></div>'
          f'{Staffing(3, 3, 4, "An upgrade needs no new staff.")}</div>'
          f'<div class="sect">What changes</div>'
          f'<div class="unlock">{Glyph("materials", C["accent"], 22)}<div><b>Materials 60/h → 110/h</b><div class="muted" style="font-size:0.86em">At Mine 2</div></div></div>'
          f'<div class="unlock">{Glyph("depot", C["accent"], 22)}<div><b>Unlocks Depot 2</b><div class="muted" style="font-size:0.86em">Once a Depot stands</div></div></div>'
          f'{nextLevel}<div style="display:flex;gap:10px;margin-top:16px"><div class="btn primary" style="flex:1">Add to build queue</div><div class="btn quiet">Cancel</div></div>')


def SiteSheet(device, upgrade):
  sites = [dict(s) for s in START_SITES]
  sites[1] = {'kind': 'mine', 'level': 1, 'label': 'Mine 1'}
  sites[3] = {'kind': 'plus', 'state': 'empty'}
  target = 1 if upgrade else 3
  sites[target] = dict(sites[target], selected=True)
  if not upgrade:
    sites[3] = {'kind': 'shipyard', 'state': 'empty', 'selected': True, 'label': 'Site 4'}
  content = SheetUpgrade(device is PHONE) if upgrade else SheetBuild(device is PHONE)
  name = 'site-sheet-upgrade' if upgrade else 'site-sheet'
  emptyQueue = '<div class="muted" style="padding:6px 2px">Empty. Tap a site to build.</div>'
  if device is PHONE:
    scene = PlanetScene(430, 932, 215, 245, 160, sites, 7, 22, 11, parent=(400, 120, 170, 'giant'), grid=(100, 78))
    top = TopBar(PHONE, 'Cradle', 'Home base · Hollin group', Pool(START_POOL_BEFORE, LIVE), 'Thu 18:21', 'day 1')
    sheet = (f'<style>.pick {{ width: 70px; height: 70px; }} .sheet .box {{ padding: 8px 10px; }} .sheet .sect {{ margin: 10px 0 5px; }}</style>'
             f'<div class="scrim" style="top:104px;background:linear-gradient(rgba(4,6,11,0) 25%,rgba(4,6,11,0.7) 40%)"></div>'
             f'<div class="sheet" style="left:0;right:0;bottom:26px;border-radius:18px 18px 0 0;padding:10px 14px 14px">'
             f'<div style="width:44px;height:5px;border-radius:3px;background:#34405E;margin:0 auto 10px"></div>{content}</div>')
    return name, Page(PHONE, f'{name}, phone', scene + top + sheet)
  scene = PlanetScene(1240, 1000, 440, 530, 280, sites, 7, 40, 15, parent=(1100, 150, 330, 'giant'))
  top = TopBar(TABLET, 'Cradle', 'Home base · moon of Hollin · home group', Pool(START_POOL_BEFORE, LIVE), 'Thu 18:21', 'day 1 of the run')
  queue = f'<div class="panel" style="left:20px;top:84px;width:250px"><h3>Build queue</h3>{emptyQueue}</div>'
  rail = Rail(TABLET, START_CARDS_BEFORE, 64)
  sheet = (f'<div class="scrim" style="top:64px;right:360px;background:linear-gradient(90deg,rgba(4,6,11,0) 45%,rgba(4,6,11,0.6) 60%)"></div>'
           f'<div class="sheet" style="left:770px;width:450px;top:{120 if upgrade else 90}px">{content}</div>')
  return name, Page(TABLET, f'{name}, tablet', scene + top + queue + rail + sheet)


# ── The system map (D59, D91, D99) ──────────────────────────────────────────────────────────────

def Project(cx, cy, scale, x, y, z=0.0):
  """Orthographic, tilted back about the screen's horizontal: north recedes up the screen, nothing turns."""
  return cx + x * scale, cy - y * scale * TILT - z * scale * math.sin(math.radians(TILT_DEGREES))


def Polar(radius, degrees):
  a = math.radians(degrees)
  return radius * math.cos(a), radius * math.sin(a)


# Positions in light-hours from the sun. Home and Tessaly are 4.83 light-hours apart: 4 h 50 min of light.
HOME = Polar(1.2, -120)
TESSALY = Polar(5.2, -185.6)
MARROW = Polar(1.7, -95)
INNER = Polar(0.45, 20)
OUTER = Polar(5.9, 50)
# The raider, 2.1 light-hours from home: seen 2 h 05 min ago.
RAIDER = (HOME[0] + (TESSALY[0] - HOME[0]) * 0.47 + 0.15, HOME[1] + (TESSALY[1] - HOME[1]) * 0.47 + 0.35)


def ShipMark(x, y, color, kind='own', size=7, dashed=False, opacity=1.0):
  """A mark over a small shadow on the plane (D59)."""
  shadow = f'<ellipse cx="{x:.1f}" cy="{y + size * 1.6:.1f}" rx="{size * 1.1:.1f}" ry="{size * 0.38:.1f}" fill="#000" opacity="0.6"/>' \
           f'<line x1="{x:.1f}" y1="{y + size * 0.6:.1f}" x2="{x:.1f}" y2="{y + size * 1.6:.1f}" stroke="{color}" stroke-opacity="0.4" stroke-width="1"/>'
  dash = ' stroke-dasharray="3 3"' if dashed else ''
  fill = 'none' if dashed else color
  if kind == 'own':
    mark = f'<rect x="{x - size * 0.7:.1f}" y="{y - size * 0.7:.1f}" width="{size * 1.4:.1f}" height="{size * 1.4:.1f}" fill="{fill}" stroke="{color}" stroke-width="1.5"{dash}/>'
  else:
    mark = f'<path d="M{x:.1f} {y - size:.1f} L{x + size:.1f} {y + size * 0.75:.1f} L{x - size:.1f} {y + size * 0.75:.1f} Z" fill="{fill}" stroke="{color}" stroke-width="1.5"{dash}/>'
  return f'<g opacity="{opacity}">{shadow}{mark}</g>'


def Label(x, y, lines, anchor='start', size=13, width=None, border=None, dashed=False):
  """A label plate: a list of (text, color, bold) lines."""
  w = width or max(TextWidth(t, size * (1 if b else 0.92)) for t, _, b in lines) + size * 1.2
  h = size * 0.5 + len(lines) * size * 1.3
  x0 = x if anchor == 'start' else (x - w if anchor == 'end' else x - w / 2)
  dash = ' stroke-dasharray="4 4"' if dashed else ''
  out = [f'<rect x="{x0:.1f}" y="{y:.1f}" width="{w:.1f}" height="{h:.1f}" rx="6" fill="rgba(4,6,11,0.82)" stroke="{border or C["line"]}" stroke-width="1"{dash}/>']
  for i, (t, color, bold) in enumerate(lines):
    fs = size if bold else size * 0.92
    out.append(f'<text x="{x0 + size * 0.6:.1f}" y="{y + size * 1.15 + i * size * 1.3:.1f}" font-size="{fs:.1f}" fill="{color}"'
               f'{" font-weight=\"700\"" if bold else ""}>{t}</text>')
  return ''.join(out)


def SystemMap(width, height, cx, cy, scale, phone=False):
  defs = []
  out = [f'<rect width="{width}" height="{height}" fill="{C["background"]}"/>', Starfield(width, height, 33, int(width * height / 2200))]
  # The grid on the plane, one light-hour a square, fading away from the middle.
  defs.append('<radialGradient id="gridfade" cx="50%" cy="50%" r="50%"><stop offset="0" stop-color="#fff" stop-opacity="1"/>'
              '<stop offset="0.75" stop-color="#fff" stop-opacity="0.45"/><stop offset="1" stop-color="#fff" stop-opacity="0"/></radialGradient>')
  gx, gy = Project(cx, cy, scale, 0, 0)
  defs.append(f'<mask id="gridmask"><ellipse cx="{gx:.1f}" cy="{gy:.1f}" rx="{7.2 * scale:.1f}" ry="{7.2 * scale * TILT:.1f}" fill="url(#gridfade)"/></mask>')
  grid = []
  for i in range(-8, 9):
    x1, y1 = Project(cx, cy, scale, i, -8)
    x2, y2 = Project(cx, cy, scale, i, 8)
    grid.append(f'<line x1="{x1:.1f}" y1="{y1:.1f}" x2="{x2:.1f}" y2="{y2:.1f}"/>')
    x1, y1 = Project(cx, cy, scale, -8, i)
    x2, y2 = Project(cx, cy, scale, 8, i)
    grid.append(f'<line x1="{x1:.1f}" y1="{y1:.1f}" x2="{x2:.1f}" y2="{y2:.1f}"/>')
  out.append(f'<g mask="url(#gridmask)" stroke="#6f8fd0" stroke-opacity="0.38" stroke-width="1">{"".join(grid)}</g>')
  # Orbits.
  for rr, (bx, by), strong in [(0.45, INNER, False), (1.2, HOME, True), (1.7, MARROW, False), (5.2, TESSALY, False), (5.9, OUTER, False)]:
    ox, oy = Project(cx, cy, scale, 0, 0)
    out.append(f'<ellipse cx="{ox:.1f}" cy="{oy:.1f}" rx="{rr * scale:.1f}" ry="{rr * scale * TILT:.1f}" fill="none" '
               f'stroke="{C["accent"] if strong else "#7f8fb0"}" stroke-opacity="{0.45 if strong else 0.25}" stroke-width="{1.5 if strong else 1}"/>')
  # The sun.
  sx, sy = Project(cx, cy, scale, 0, 0)
  defs.append('<radialGradient id="sun"><stop offset="0" stop-color="#fffaf0"/><stop offset="0.18" stop-color="#ffe7ad"/>'
              '<stop offset="0.4" stop-color="#f2b441" stop-opacity="0.55"/><stop offset="1" stop-color="#f2b441" stop-opacity="0"/></radialGradient>')
  out.append(f'<circle cx="{sx:.1f}" cy="{sy:.1f}" r="{scale * (0.75 if not phone else 0.9):.1f}" fill="url(#sun)"/>')
  out.append(f'<circle cx="{sx:.1f}" cy="{sy:.1f}" r="{scale * (0.13 if not phone else 0.17):.1f}" fill="#fff6dc"/>')

  def Body(uid, pos, radius, palette, seed, bands=0, craters=0, grey=False, dim=1.0):
    bx, by = Project(cx, cy, scale, *pos)
    dx, dy = sx - bx, sy - by
    n = math.hypot(dx, dy) or 1
    d, b = Sphere(uid, bx, by, radius, palette, (dx / n, dy / n), seed, craters=craters, bands=bands, grey=grey)
    defs.append(d)
    # Its shadow on the plane, and a drop line, as for a ship.
    out.append(f'<ellipse cx="{bx:.1f}" cy="{by + radius * 1.25:.1f}" rx="{radius * 1.1:.1f}" ry="{radius * 0.3:.1f}" fill="#000" opacity="0.5"/>')
    out.append(f'<g opacity="{dim}">{b}</g>')
    return bx, by

  k = 0.7 if phone else 1.35
  ix, iy = Body('inner', INNER, 7 * k, 'rock', 2, craters=3, dim=0.85)
  mx, my = Body('marrow', MARROW, 10 * k, 'rock', 5, craters=6, dim=0.85)
  # The home group: Hollin with Cradle and Veil, live and bright.
  hx, hy = Body('hollin', HOME, 22 * k, 'giant', 6, bands=10)
  cr = Project(cx, cy, scale, HOME[0] + 0.3, HOME[1] - 0.1)
  vr = Project(cx, cy, scale, HOME[0] - 0.3, HOME[1] + 0.12)
  d, b = Sphere('cradle', cr[0], cr[1], 6.5 * k, 'moon', (-0.3, -0.9), 8, craters=3)
  defs.append(d)
  out.append(b)
  d, b = Sphere('veilm', vr[0], vr[1], 5 * k, 'veil', (0.4, -0.9), 9, craters=2)
  defs.append(d)
  out.append(b)
  out.append(f'<circle cx="{hx:.1f}" cy="{hy:.1f}" r="{36 * k:.1f}" fill="none" stroke="{C["standing"]}" stroke-opacity="0.7" stroke-width="1.5"/>')
  out.append(f'<circle cx="{hx:.1f}" cy="{hy:.1f}" r="{41 * k:.1f}" fill="none" stroke="{C["standing"]}" stroke-opacity="0.2" stroke-width="5"/>')
  # The far group: Tessaly, drawn as last reported, greyed and faded.
  tx, ty = Body('tessaly', TESSALY, 20 * k, 'tessaly', 12, bands=9, grey=True, dim=0.55)
  rx_, ry_ = Project(cx, cy, scale, TESSALY[0] + 0.32, TESSALY[1] - 0.18)
  d, b = Sphere('reach', rx_, ry_, 6.5 * k, 'moon', (0.9, -0.3), 13, craters=3, grey=True)
  defs.append(d)
  out.append(f'<g opacity="0.55">{b}</g>')
  out.append(f'<circle cx="{tx:.1f}" cy="{ty:.1f}" r="{44 * k:.1f}" fill="none" stroke="{C["muted"]}" stroke-opacity="0.6" stroke-width="1.5" stroke-dasharray="2 5"/>')
  # The light-time between them, and the plan change in flight on it.
  out.append(f'<line x1="{hx:.1f}" y1="{hy:.1f}" x2="{tx:.1f}" y2="{ty:.1f}" stroke="{C["motion"]}" stroke-opacity="0.4" stroke-width="1.5" stroke-dasharray="2 6"/>')
  fx = hx + (tx - hx) * 0.3
  fy = hy + (ty - hy) * 0.3
  ang = math.degrees(math.atan2(ty - hy, tx - hx))
  out.append(f'<g transform="translate({fx:.1f} {fy:.1f}) rotate({ang:.1f})"><path d="M-8 -7 L9 0 L-8 7 L-4 0 Z" fill="{C["motion"]}"/></g>')
  # A freighter of Tessaly's the report did not cover: an outline, not heard since.
  fpx, fpy = Project(cx, cy, scale, TESSALY[0] + 0.7, TESSALY[1] + 0.75)
  out.append(ShipMark(fpx, fpy, C['muted'], 'own', 6 * (0.85 if phone else 1), dashed=True, opacity=0.85))
  # An own ship near home: the settler ship outbound to Marrow.
  s1 = Project(cx, cy, scale, HOME[0] + (MARROW[0] - HOME[0]) * 0.55, HOME[1] + (MARROW[1] - HOME[1]) * 0.55)
  out.append(f'<line x1="{hx:.1f}" y1="{hy:.1f}" x2="{mx:.1f}" y2="{my:.1f}" stroke="{C["accent"]}" stroke-opacity="0.45" stroke-width="1.2" stroke-dasharray="5 5"/>')
  out.append(ShipMark(s1[0], s1[1], C['accent'], 'own', 6.5 * (0.85 if phone else 1)))
  # The raider contact: its track as seen, heading for Tessaly, with the age of the sighting, and where it may be now.
  hdx, hdy = TESSALY[0] - RAIDER[0], TESSALY[1] - RAIDER[1]
  n = math.hypot(hdx, hdy)
  hdx, hdy = hdx / n, hdy / n
  rpx, rpy = Project(cx, cy, scale, *RAIDER)
  past = [Project(cx, cy, scale, RAIDER[0] + dx, RAIDER[1] + dy) for dx, dy in ((-0.05, -0.45), (-0.2, -0.9), (-0.45, -1.3))]
  pts = ' '.join(f'{x:.1f},{y:.1f}' for x, y in reversed(past)) + f' {rpx:.1f},{rpy:.1f}'
  out.append(f'<polyline points="{pts}" fill="none" stroke="{C["warning"]}" stroke-opacity="0.75" stroke-width="1.6"/>')
  for x, y in past:
    out.append(f'<circle cx="{x:.1f}" cy="{y:.1f}" r="2.2" fill="{C["warning"]}" opacity="0.7"/>')
  # Held: burning in view and turned round at the midpoint, so its destination and hour of arrival are fixed. A line to the fixed arrival.
  stop = 44 * k + 6
  ax, ay = tx - (tx - rpx) / math.hypot(tx - rpx, ty - rpy) * stop, ty - (ty - rpy) / math.hypot(tx - rpx, ty - rpy) * stop
  out.append(f'<line x1="{rpx:.1f}" y1="{rpy:.1f}" x2="{ax:.1f}" y2="{ay:.1f}" stroke="{C["warning"]}" stroke-opacity="0.8" stroke-width="2"/>')
  out.append(f'<circle cx="{ax:.1f}" cy="{ay:.1f}" r="6" fill="{C["background"]}" stroke="{C["warning"]}" stroke-width="2"/>')
  out.append(f'<circle cx="{ax:.1f}" cy="{ay:.1f}" r="2.2" fill="{C["warning"]}"/>')
  out.append(ShipMark(rpx, rpy, C['warning'], 'contact', 8 * (0.85 if phone else 1)))

  # Labels.
  fs = 11 if phone else 13
  if phone:
    out.append(Label(hx - 120, hy + 34, [('Home group', C['text'], True), ('LIVE', C['standing'], True)], size=fs))
    out.append(Label(tx - 20, ty + 36, [('Tessaly · governed', C['muted'], True), ('reported 5 h 12 min ago', C['muted'], False)], size=fs, dashed=True))
    out.append(Label(fpx - 30, fpy - 50, [('Freighter', C['muted'], True), ('not heard since Tue', C['muted'], False)], size=fs * 0.9, dashed=True))
    out.append(Label(rpx - 70, rpy - 76, [('earliest at Tessaly Fri 06:10', C['text'], True), ('Raider scout · Held', C['warning'], True),
                                          ('seen 2 h 05 min ago', C['muted'], False)], size=fs, border=C['warning']))
    out.append(Label(mx + 14, my - 4, [('Marrow', C['muted'], True)], size=fs))
  else:
    out.append(Label(hx - 210, hy + 52, [('Home group · Hollin', C['text'], True), ('Cradle, Veil · LIVE', C['standing'], True)], size=fs))
    out.append(Label(tx - 90, ty + 66, [('Tessaly group · governed', C['muted'], True), ('reported 5 h 12 min ago', C['muted'], False),
                                        ('4 h 50 min of light away', C['muted'], False)], size=fs, dashed=True))
    out.append(Label(fpx - 70, fpy - 62, [('Freighter Ward 2', C['muted'], True), ('not heard since Tue 09:40', C['muted'], False)], size=fs * 0.92, dashed=True))
    out.append(Label(rpx - 40, rpy - 96, [('earliest at Tessaly Fri 06:10', C['text'], True), ('Raider scout · Held', C['warning'], True),
                                          ('burning in view; turned at midpoint', C['muted'], False), ('seen 2 h 05 min ago, 2.1 light-h out', C['muted'], False)],
                     size=fs, border=C['warning']))
    out.append(Label(mx + 18, my + 4, [('Marrow group', C['muted'], True), ('unclaimed · seen 47 min ago', C['muted'], False)], size=fs))
    out.append(Label(s1[0] + 18, s1[1] - 44, [('Settler ship', C['accent'], True), ('to Marrow, lands Wed 10:15', C['muted'], False)], size=fs * 0.92))
    out.append(Label(fx - 50, fy + 22, [('Plan change to Tessaly', C['motion'], True), ('arrives there 01:40', C['motion'], False)], size=fs * 0.92,
                     border=C['motion']))
  return f'<svg class="scene" width="{width}" height="{height}" viewBox="0 0 {width} {height}" font-family="Segoe UI, Inter, sans-serif"><defs>{"".join(defs)}</defs>{"".join(out)}</svg>'


MAP_CARDS = [
  {'kind': 'decision', 'title': 'Raider scout heading for Tessaly', 'sub': 'Held: earliest at Tessaly Fri 06:10. The governor\'s plan is changing to Arm; send guards from home too?',
   'short': 'Held: earliest at Tessaly Fri 06:10.', 'when': 'Decide by Mon 09:00'},
  {'kind': 'motion', 'title': 'Plan change to Tessaly', 'sub': 'Grow → Arm. Arrives there 01:40; result known about 06:30.', 'short': 'Arrives 01:40; result about 06:30.'},
  {'kind': 'news', 'title': 'Tessaly report: Mine 2 finished', 'sub': 'Reported 5 h 12 min ago. Stores 610 materials, 240 propellant.', 'short': 'Reported 5 h 12 min ago.'},
  {'kind': 'due', 'title': 'Next news: Tessaly daily report 22:30', 'sub': 'Settler ship lands on Marrow Wed 10:15'},
]

MAP_POOL = [Good('materials', '6,820', '+410/h', '9,000'), Good('propellant', '3,050', '+170/h', '6,000')]


def SystemMapShot(device):
  if device is PHONE:
    scene = SystemMap(430, 932, 345, 470, 58, phone=True)
    top = TopBar(PHONE, 'Valen system', 'Tilted · grid square 1 light-hour', Pool(MAP_POOL, LIVE), 'Sun 20:52', 'day 24', mapButton=False)
    toggle = ('<div class="abs" style="left:10px;top:114px;display:flex;gap:4px;z-index:12"><div class="navbtn" style="background:#22304c;'
              'border:1.5px solid #4D9EF2;font-weight:700">Tilted</div><div class="navbtn">Flat</div></div>')
    rail = Rail(PHONE, MAP_CARDS, 0, stripHeight=172)
    return Page(PHONE, 'system-map, phone', scene + top + toggle + rail)
  scene = SystemMap(1240, 1000, 820, 520, 110)
  top = TopBar(TABLET, 'Valen system', 'Home pool · Hollin group', Pool(MAP_POOL, LIVE), 'Sun 20:52', 'day 24 of the run', mapButton=False)
  legend = (f'<div class="panel" style="left:20px;bottom:46px;width:300px;font-size:0.9em">'
            f'<h3>Reading the map</h3>'
            f'<div class="stat"><span>Grid square</span><b>1 light-hour</b></div><div class="stat"><span>Tilted 35°</span><b>north up</b></div>'
            f'<div class="stat"><span>Bright, LIVE</span><b>home group</b></div>'
            f'<div class="stat"><span>Grey, aged</span><b>as last reported</b></div>'
            f'<div class="stat"><span>Dashed outline</span><b>not heard since</b></div>'
            f'<h3 style="margin-top:10px">Contact tracks</h3>'
            f'<div class="stat"><span>Held</span><b>line to fixed arrival</b></div>'
            f'<div class="stat"><span>On rails</span><b>narrow corridor</b></div>'
            f'<div class="stat"><span>Bounded</span><b>a bound</b></div>'
            f'<div class="stat"><span>Lost</span><b>nothing: "lost since"</b></div>'
            f'<div class="muted" style="font-size:0.86em;margin-top:4px">First line of a track: its earliest arrival at a place of yours.</div>'
            f'<div class="muted" style="font-size:0.86em;margin-top:6px">Tap a body to zoom into its planet screen.</div></div>')
  toggle = ('<div class="abs" style="left:20px;top:84px;display:flex;gap:6px;z-index:12"><div class="navbtn" style="background:#22304c;'
            'border:1.5px solid #4D9EF2;font-weight:700">Tilted</div><div class="navbtn">Flat</div></div>')
  rail = Rail(TABLET, MAP_CARDS, 64)
  return Page(TABLET, 'system-map, tablet', scene + top + legend + toggle + rail)


# ── The far, governed colony (D82, D90, D93, D101) ──────────────────────────────────────────────

FAR_SITES = [
  {'kind': 'command', 'level': 2, 'label': 'Command 2', 'state': 'reported', 'ring': 0.64},
  {'kind': 'mine', 'level': 2, 'label': 'Mine 2', 'state': 'reported', 'sub': 'finished, as reported'},
  {'kind': 'ice', 'level': 1, 'label': 'Ice works 1', 'state': 'reported'},
  {'kind': 'habitat', 'level': 1, 'label': 'Habitat 1', 'state': 'reported'},
  {'kind': 'depot', 'label': 'Depot', 'state': 'unheard', 'sub': 'not heard since Fri'},
  {'kind': 'dock', 'label': 'Dock', 'state': 'unheard', 'sub': 'not heard since Fri'},
  {'kind': 'plus', 'state': 'free', 'label': 'Free site', 'sub': 'the governor\'s to fill'},
]

FAR_POOL = [Good('materials', '610', '', None), Good('propellant', '240', '', None)]
FAR_STAMP = '<span class="aged">REPORTED 5 h 07 min AGO</span>'

FAR_CARDS = [
  {'kind': 'decision', 'title': 'Raider scout heading for Tessaly', 'sub': 'Held: earliest at Tessaly Fri 06:10. Set the governor to Arm?', 'when': 'Decide by Mon 09:00'},
  {'kind': 'news', 'title': 'Tessaly: Mine 2 finished', 'sub': 'Reported 5 h 07 min ago'},
  {'kind': 'due', 'title': 'Plan change drafted, not sent', 'sub': 'Arrives 4 h 50 min after you send it.', 'word': 'Draft'},
  {'kind': 'due', 'title': 'Next report from Tessaly 22:30', 'sub': 'Its daily report, 4 h 50 min in transit'},
]


def Dial(size, selected, current):
  """The governor's one dial: grow, arm or ship. Three sectors, the chosen one lit, the reported one ringed."""
  cx = cy = size / 2
  r = size / 2 - 6
  names = ['Grow', 'Arm', 'Ship']
  out = []
  for i, name in enumerate(names):
    a0 = math.radians(-90 - 60 + i * 120 + 3)
    a1 = math.radians(-90 + 60 + i * 120 - 3)
    x0, y0 = cx + r * math.cos(a0), cy + r * math.sin(a0)
    x1, y1 = cx + r * math.cos(a1), cy + r * math.sin(a1)
    ri = r * 0.5
    xi0, yi0 = cx + ri * math.cos(a1), cy + ri * math.sin(a1)
    xi1, yi1 = cx + ri * math.cos(a0), cy + ri * math.sin(a0)
    on = name == selected
    fill = C['accent'] if on else C['raised']
    stroke = f' stroke="{C["muted"]}" stroke-width="2" stroke-dasharray="4 3"' if name == current and not on else ''
    out.append(f'<path d="M{x0:.1f} {y0:.1f} A{r:.1f} {r:.1f} 0 0 1 {x1:.1f} {y1:.1f} L{xi0:.1f} {yi0:.1f} A{ri:.1f} {ri:.1f} 0 0 0 {xi1:.1f} {yi1:.1f} Z" '
               f'fill="{fill}"{stroke}/>')
    am = math.radians(-90 + i * 120)
    tx, ty = cx + r * 0.73 * math.cos(am), cy + r * 0.73 * math.sin(am)
    fsz = 14 if size > 130 else 11
    out.append(f'<text x="{tx:.1f}" y="{ty + 5:.1f}" text-anchor="middle" font-size="{fsz}" font-weight="700" fill="{"#04101F" if on else C["text"]}">{name}</text>')
  am = math.radians(-90 + names.index(selected) * 120)
  out.append(f'<line x1="{cx:.1f}" y1="{cy:.1f}" x2="{cx + r * 0.42 * math.cos(am):.1f}" y2="{cy + r * 0.42 * math.sin(am):.1f}" stroke="{C["accent"]}" stroke-width="4" stroke-linecap="round"/>')
  out.append(f'<circle cx="{cx}" cy="{cy}" r="7" fill="{C["accent"]}"/>')
  return f'<svg width="{size}" height="{size}" viewBox="0 0 {size} {size}" font-family="Segoe UI, Inter, sans-serif" style="flex:none">{"".join(out)}</svg>'


SECT = 'font-size:0.74em;letter-spacing:0.1em;text-transform:uppercase;color:#94A3BD'


def PlanPanel(phone):
  dial = Dial(150 if not phone else 100, 'Arm', 'Grow')
  explain = '' if phone else '<div class="muted" style="font-size:0.86em;margin-top:4px">Arm builds Defences and guard ships first.</div>'
  dialText = (f'<div style="flex:1;min-width:0"><div style="{SECT}">Priority</div>'
              '<div style="font-size:1.25em;font-weight:700;margin-top:2px">Grow → Arm</div>'
              '<div class="muted" style="font-size:0.86em;margin-top:4px">As reported: <b style="color:#E1E8F5">Grow</b>, ringed dashed.</div>'
              f'{explain}</div>')
  rule = (f'<div style="{SECT};margin:{8 if phone else 12}px 0 6px">Supply rule</div>'
          '<div style="display:flex;align-items:center;gap:10px;background:#1B2236;border-radius:12px;padding:6px 10px">'
          '<div style="flex:1">Keep <b>10 days</b>, send the rest <b>home</b></div>'
          '<div class="stepper"><div class="sb">−</div><div class="sb">+</div></div></div>')
  plan = (f'<div style="{SECT};margin:12px 0 6px">Build plan, in order</div>'
          + ''.join(f'<div class="unlock" style="min-height:48px">{Glyph(k, C["text"], 22)}<div style="flex:1"><b>{n}</b>'
                    + (f'<span class="muted" style="font-size:0.86em"> · {s}</span>' if s else '') + '</div><span class="muted">≡</span></div>'
                    for k, n, s in [('defences', 'Defences 1', 'new, moved up'), ('habitat', 'Habitat 2', ''), ('shipyard', 'Shipyard 1', 'guard ships')]))
  flight = (f'<div class="flight" style="margin-top:{8 if phone else 12}px"><div style="display:flex;align-items:center;gap:8px;font-weight:700;color:#A98BF0">'
            f'{Icon("motion", C["motion"], 16)}Travels at light speed</div>'
            '<div style="margin-top:4px">Arrives there in <b>4 h 50 min</b> (01:37)</div>'
            '<div>Result known in about <b>9 h 40 min</b> (06:27)</div></div>'
            f'<div style="display:flex;gap:10px;margin-top:{8 if phone else 12}px"><div class="btn primary" style="flex:1">Send to the governor</div>'
            '<div class="btn quiet">Undo</div></div>')
  if phone:
    plan = (f'<div style="{SECT};margin:8px 0 4px">Build plan, in order</div>'
            '<div style="display:flex;gap:6px;align-items:center">' + ''.join(
              f'<div class="unlock" style="flex:1;min-height:46px;padding:4px 8px;gap:6px">{Glyph(k, C["text"], 20)}<b style="font-size:0.9em">{n}</b></div>'
              for k, n in [('defences', 'Defences 1'), ('habitat', 'Habitat 2'), ('shipyard', 'Shipyard 1')]) + '</div>')
  head = '<h3>Governor\'s plan · Tessaly Reach<span class="more">Governor Osei</span></h3>'
  return head + f'<div style="display:flex;align-items:center;gap:14px">{dial}{dialText}</div>' + rule + plan + flight


def FarColony(device):
  if device is PHONE:
    scene = PlanetScene(430, 932, 215, 244, 165, FAR_SITES, 41, 21, 10, faded=True, palette='moon', parent=(390, 100, 120, 'tessaly'), grid=(112, 76))
    top = TopBar(PHONE, 'Tessaly Reach', 'Governed · Tessaly group', Pool(FAR_POOL, FAR_STAMP), 'Sun 20:47', 'day 24', back='Map')
    panel = f'<div class="panel" style="left:8px;right:8px;bottom:88px;padding:10px 12px">{PlanPanel(True)}</div>'
    return Page(PHONE, 'far-colony, phone', scene + top + panel + RailMini(FAR_CARDS))
  scene = PlanetScene(1240, 1000, 815, 520, 270, FAR_SITES, 41, 38, 14, faded=True, palette='moon', parent=(1160, 140, 300, 'tessaly'))
  top = TopBar(TABLET, 'Tessaly Reach', 'Governed colony · Tessaly group · 4 h 50 min of light away', Pool(FAR_POOL, FAR_STAMP), 'Sun 20:47',
               'day 24 of the run', back='Map', mapButton=False)
  stamp = ('<div class="abs" style="left:560px;top:84px;width:520px;z-index:12;text-align:center">'
           '<div style="display:inline-block;padding:8px 16px;border-radius:12px;border:1px dashed #94A3BD;background:rgba(4,6,11,0.8)">'
           '<b>As reported 5 h 07 min ago</b><span class="muted"> · light left Tessaly at 15:40</span><br>'
           '<span class="muted" style="font-size:0.86em">No building site by site here: the governor builds to your plan.</span></div></div>')
  panel = f'<div class="panel" style="left:20px;top:84px;width:420px">{PlanPanel(False)}</div>'
  rail = Rail(TABLET, FAR_CARDS, 64)
  return Page(TABLET, 'far-colony, tablet', scene + top + stamp + panel + rail)


# ── Writing ─────────────────────────────────────────────────────────────────────────────────────

def Main():
  pages = []
  for device in (TABLET, PHONE):
    shots = [('base-start', BaseStart(device)), ('base-week1', BaseWeek(device)), SiteSheet(device, False), SiteSheet(device, True),
             ('system-map', SystemMapShot(device)), ('far-colony', FarColony(device))]
    for name, html in shots:
      file = f'{name}-{device["name"]}'
      (HERE / f'{file}.html').write_text(html, encoding='utf-8', newline='\n')
      pages.append(f'{file} {device["width"]} {device["height"]}')
  (HERE / 'pages.txt').write_text('\n'.join(pages) + '\n', encoding='utf-8', newline='\n')


if __name__ == '__main__':
  Main()
