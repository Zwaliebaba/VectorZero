"""Agent 4: the per-model technical table. Joins the lead's Metrics/Inventory.csv and Metrics/Topology.csv with this
folder's Hidden.csv, Shading.csv, CurvedForms.csv, RoundByHand.csv, Uv.csv, UvTiles.csv, Lights.csv, Origins.csv, ClosestViews.csv, and adds,
from the files, how many triangles are too small to cover a pixel at the closest view.

usage: python3 TechnicalTable.py      # writes TechnicalTable.csv and TechnicalTable.md here. Reads GameData/Models read-only.
Closest views are the largest pixels-per-metre PixelsPerMeter.py found on any rendered frame: play on the desktop size
(3200x2000) and, for the parts the arrival shows, the arrival on the tablet size (2560x1706).
"""
import csv
import sys
from collections import defaultdict
from pathlib import Path

import numpy as np

HERE = Path(__file__).resolve().parent
sys.path.insert(0, str(HERE))
from Glb import PARTS, Load  # noqa: E402
from Shells import Mesh  # noqa: E402

METRICS = HERE.parent / 'Metrics'


def Number(_text):
  try:
    return float(_text)
  except (TypeError, ValueError):
    return 0.0


def Table(_path, _key='part'):
  out = defaultdict(list)
  for row in csv.DictReader(open(_path)):
    out[row[_key]].append(row)
  return out


def Main():
  inventory = Table(METRICS / 'Inventory.csv')
  topology = Table(METRICS / 'Topology.csv')
  hidden = Table(HERE / 'Hidden.csv')
  shading = Table(HERE / 'Shading.csv')
  curved = Table(HERE / 'CurvedForms.csv')
  uv = Table(HERE / 'Uv.csv')
  tiles = Table(HERE / 'UvTiles.csv')
  lights = Table(HERE / 'Lights.csv')
  origins = Table(HERE / 'Origins.csv')
  views = Table(HERE / 'ClosestViews.csv')
  byHand = Table(HERE / 'RoundByHand.csv')
  rows = []
  for part in PARTS:
    inv, top, hid = inventory[part][0], topology[part][0], hidden[part][0]
    shade = shading[part][0] if shading[part] else {}
    play = {row['size']: (float(row['pxPerMeterMax']), row['frame']) for row in views[part] if row['use'] == 'play'}
    arrival = {row['size']: (float(row['pxPerMeterMax']), row['frame']) for row in views[part] if row['use'] == 'arrival'}
    playPx, playFrame = play.get('d') or play.get('t') or play.get('p') or (0.0, '')
    arrivalPx, arrivalFrame = arrival.get('t') or arrival.get('p') or (0.0, '')
    closest = max(playPx, arrivalPx)
    mesh = Mesh(Load(part))
    area = mesh.area
    triangles = len(area)
    row = {
      'part': part, 'vertices': int(inv['vertices']), 'triangles': triangles, 'lights': int(inv['lights']),
      'weldedPoints': int(top['weldedPoints']), 'shells': int(top['shells']), 'openEdges': int(top['openEdges']),
      'nonManifoldEdges': int(top['nonManifoldEdges']), 'slivers': int(top['slivers']), 'shortestEdgeMeters': top['shortestEdgeMeters'],
      'buriedTriangleShare': hid['buriedShare'], 'buriedAreaShare': hid['buriedAreaShare'],
      'coincidentExposedSquareMeters': hid['coincidentNotBuriedSquareMeters'], 'nearOverlaySquareMeters': hid['nearSquareMeters'],
      'nearSmallestGapMillimeters': hid['nearSmallestGapMillimeters'],
      'playPxPerMeter': round(playPx, 2), 'playFrame': playFrame, 'arrivalPxPerMeter': round(arrivalPx, 2), 'arrivalFrame': arrivalFrame,
      'trianglesUnderOnePixelAtPlay': round(float((area * playPx ** 2 < 1.0).mean()), 3) if playPx else '',
      'trianglesUnderFourPixelsAtPlay': round(float((area * playPx ** 2 < 4.0).mean()), 3) if playPx else '',
      'trianglesUnderOnePixelAtClosest': round(float((area * closest ** 2 < 1.0).mean()), 3) if closest else '',
      'bevelMinMeters': shade.get('bevelWidth_min', ''), 'bevelMedianMeters': shade.get('bevelWidth_p50', ''), 'bevelMaxMeters': shade.get('bevelWidth_max', ''),
      'bevelMedianPixelsAtPlay': round(float(shade['bevelWidth_p50']) * playPx, 2) if shade.get('bevelWidth_p50') and playPx else '',
      'bevelMedianPixelsAtArrival': round(float(shade['bevelWidth_p50']) * arrivalPx, 2) if shade.get('bevelWidth_p50') and arrivalPx else '',
      'bevelledEdgeMeters': shade.get('bevelledEdgeMeters', ''), 'bare90EdgeMeters': shade.get('bare90EdgeMeters', ''),
    }
    # the smooth-shaded round form with the largest facet error on screen; a form shaded hard (a prism by intent) and an
    # eight-sided truss frame are listed apart
    smooth = [f for f in curved[part] if Number(f['smoothMeridianShare']) >= 0.5] + byHand[part]
    prisms = [f for f in curved[part] if f['smoothMeridianShare'] not in ('',) and Number(f['smoothMeridianShare']) < 0.5]
    worst = max(smooth, key=lambda f: Number(f['sagittaMeters']), default=None)
    if worst:
      sag = Number(worst['sagittaMeters'])
      row.update({'worstRoundForm': f"{worst['materials']} N{worst.get('segments') or worst.get('segmentsAround')} r{Number(worst['largestRadiusMeters']):.2f}",
                  'worstSagittaMeters': round(sag, 3),
                  'facetErrorPixelsAtPlay': round(sag * playPx, 2) if playPx else '', 'facetErrorPixelsAtArrival': round(sag * arrivalPx, 2) if arrivalPx else '',
                  'roundForms': len(smooth), 'fewestSegments': min(int(f.get('segments') or f.get('segmentsAround')) for f in smooth)})
    else:
      row.update({'worstRoundForm': '', 'worstSagittaMeters': '', 'facetErrorPixelsAtPlay': '', 'facetErrorPixelsAtArrival': '', 'roundForms': 0, 'fewestSegments': ''})
    row['hardPrisms'] = '; '.join(f"{f['materials']} N{f['segments']} r{Number(f['largestRadiusMeters']):.1f} sagitta {Number(f['sagittaMeters']):.2f} m" for f in prisms)
    # textures
    total = sum(Number(r['squareMeters']) for r in uv[part]) or 1.0
    decal = sum(Number(r['decalSquareMeters']) for r in uv[part])
    textured = [r for r in uv[part] if r['baseImage'] == 'True' or r['normalImage'] == 'True']
    density = [(Number(r['decalTexelsPerMeter_p50']), Number(r['decalSquareMeters'])) for r in uv[part] if Number(r['decalTexelsPerMeter_p50']) > 0 and Number(r['decalSquareMeters']) > 0]
    weighted = sum(d * a for d, a in density) / sum(a for _, a in density) if density else 0.0
    stretched = sum(Number(r['decalStretchedOver1_5SquareMeters']) for r in uv[part])
    worstTile = max(tiles[part], key=lambda r: Number(r['stretch_p50']) * (Number(r['squareMeters']) >= 2.0), default=None)
    row.update({
      'decalAreaShare': round(decal / total, 3), 'decalTexelsPerMeter': round(weighted, 1),
      'texelsPerPixelAtPlay': round(weighted / playPx, 1) if playPx and weighted else '',
      'texelsPerPixelAtArrival': round(weighted / arrivalPx, 2) if arrivalPx and weighted else '',
      'decalStretchedOver1_5SquareMeters': round(stretched, 1),
      'worstTileStretch': f"{worstTile['material']} {worstTile['tile']} x{Number(worstTile['stretch_p50']):.1f} over {Number(worstTile['squareMeters']):.0f} m2" if worstTile else '',
      'texturedMaterials': ' '.join(r['material'] for r in textured),
      'texturedButUvDegenerate': ' '.join(r['material'] for r in textured if Number(r['uvDegenerateTriangles']) == Number(r['triangles'])),
      'tangentFaults': int(sum(Number(r['tangentOver20DegFromU']) + Number(r['tangentHandednessWrong']) + Number(r['tangentNotUnit']) for r in uv[part])),
      'lightClearanceMinMeters': min((Number(r['clearOfNonLampSurfaceMeters']) for r in lights[part]), default=''),
    })
    origin = origins[part][0] if origins[part] else {}
    row.update({'geometryAboveTopMeters': origin.get('geometryAboveTopMeters', ''), 'geometryBelowOriginMeters': origin.get('geometryBelowOriginMeters', ''),
                'boxCentre': f"{origin.get('boxCentreX', '')} {origin.get('boxCentreY', '')} {origin.get('boxCentreZ', '')}"})
    rows.append(row)
  with open(HERE / 'TechnicalTable.csv', 'w', newline='') as file:
    writer = csv.DictWriter(file, fieldnames=list(rows[0].keys()))
    writer.writeheader()
    writer.writerows(rows)
  groups = [
    ('Cost and topology', ['part', 'vertices', 'triangles', 'lights', 'shells', 'openEdges', 'nonManifoldEdges', 'slivers', 'buriedTriangleShare', 'buriedAreaShare',
                           'coincidentExposedSquareMeters', 'nearOverlaySquareMeters', 'nearSmallestGapMillimeters']),
    ('Closest views and where the triangles are', ['part', 'playPxPerMeter', 'playFrame', 'arrivalPxPerMeter', 'arrivalFrame', 'trianglesUnderOnePixelAtPlay',
                                                   'trianglesUnderFourPixelsAtPlay', 'trianglesUnderOnePixelAtClosest']),
    ('Edges and round forms', ['part', 'bevelMinMeters', 'bevelMedianMeters', 'bevelMaxMeters', 'bevelMedianPixelsAtPlay', 'bevelMedianPixelsAtArrival', 'bevelledEdgeMeters',
                               'bare90EdgeMeters', 'roundForms', 'fewestSegments', 'worstRoundForm', 'worstSagittaMeters', 'facetErrorPixelsAtPlay', 'facetErrorPixelsAtArrival', 'hardPrisms']),
    ('UVs and textures', ['part', 'texturedMaterials', 'texturedButUvDegenerate', 'decalAreaShare', 'decalTexelsPerMeter', 'texelsPerPixelAtPlay', 'texelsPerPixelAtArrival',
                          'decalStretchedOver1_5SquareMeters', 'worstTileStretch', 'tangentFaults']),
    ('Lights, origin', ['part', 'lights', 'lightClearanceMinMeters', 'geometryAboveTopMeters', 'geometryBelowOriginMeters', 'boxCentre']),
  ]
  with open(HERE / 'TechnicalTable.md', 'w', newline='\n') as file:
    file.write('# Agent 4: per-model technical table\n\nMade by `TechnicalTable.py` from the tables it names; nothing here is typed by hand. '
               'Pixels per metre are the largest found on a rendered Software-preview frame (`PixelsPerMeter.py`): play on the desktop size, arrival on the tablet size. '
               'A triangle is "under one pixel" when its whole area, seen face on at that scale, is less than one pixel. '
               'Facet error and bevel width in pixels are the length in metres times the part\'s largest pixels per metre in that frame, so at the arrival they are an upper bound '
               'for a form that is not the nearest thing in the frame; the report gives the figure at the form itself where it cites one. '
               'BuildFrame is drawn stretched up its height (2.4 times in t-building), and its pixels per metre here are per metre of the file, not of the world.\n')
    for title, columns in groups:
      file.write(f'\n## {title}\n\n| ' + ' | '.join(columns) + ' |\n|' + '---|' * len(columns) + '\n')
      for row in rows:
        file.write('| ' + ' | '.join(str(row[c]) for c in columns) + ' |\n')
  totals = {k: sum(r[k] for r in rows) for k in ('vertices', 'triangles', 'lights')}
  print(totals)
  for title, columns in groups:
    print('==', title)
    for row in rows:
      print(' | '.join(str(row[c]) for c in columns))


if __name__ == '__main__':
  Main()
