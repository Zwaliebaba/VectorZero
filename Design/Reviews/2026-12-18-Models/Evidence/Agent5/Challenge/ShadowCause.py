# For arrival draw lists: is the SeatShip inside the star's map, which of its camera-facing vertices face the star,
# and which of those does the map shade? Uses the preview's own StarShadowOf / StarVisibility (the game's rule mirrored).
import json, sys, numpy as np
sys.path.insert(0, 'Tools/ScreenPreview')
import Render as R
E = 'Design/Reviews/2026-12-18-Models/Evidence/Preview/Arrival/'
names = sys.argv[1:]
tab = None
for n in names:
    d = json.load(open(E + n + '.json'))
    ps = [it['m'] for it in d['items'] if isinstance(it.get('m'), dict) and 'parts' in it['m']][0]
    if tab is None: tab = R.StationTable(ps.get('table', ''))
    parts, positions, normals, materials, indices, uvs, tangents, looks, textures = tab
    names_of = {19: 'SeatShip'}
    starMap, starView = R.StarShadowOf(ps, parts, positions, materials, indices, lambda _p: (looks[_p]['low'], looks[_p]['high']))
    clip = np.array(ps['clip'], float).reshape(4, 4)
    eye = np.linalg.solve(clip[[0, 1, 3], :3], -clip[[0, 1, 3], 3])
    star = np.array(ps['star'][:3]); star /= np.linalg.norm(star)
    for part in ps['parts']:
        nm = names_of.get(part['p'], '')
        if nm != 'SeatShip': continue
        _, first, count, base = parts[part['p']]
        idx = np.unique(indices[first:first + count] + base)
        rows = np.array(part['w'], float).reshape(3, 4)
        world = positions[idx] @ rows[:, :3].T + rows[:, 3]
        nrm = normals[idx] @ rows[:, :3].T; nrm /= np.maximum(np.linalg.norm(nrm, axis=1), 1e-9)[:, None]
        c = world @ starView['clip'][:3, :3].T + starView['clip'][:3, 3]
        inside = (np.abs(c[:, 0]) <= 1) & (np.abs(c[:, 1]) <= 1)
        vis = R.StarVisibility(starMap, starView, world, nrm)
        toeye = eye - world; toeye /= np.linalg.norm(toeye, axis=1)[:, None]
        cam = (nrm * toeye).sum(1) > 0.05
        facing = (nrm @ star) > 0.05
        centre = world.mean(0)
        ang = np.degrees(np.arccos(np.clip(np.dot((eye - centre) / np.linalg.norm(eye - centre), star), -1, 1)))
        seenlit = cam & facing & (vis > 0.5)
        print(f"{n}: flags {part.get('f',0)} lamp {part['l']:.2f} | ship centre {centre.round(0).tolist()} dist to eye {np.linalg.norm(eye-centre):.0f} m | star is {ang:.0f} deg from the eye's side of the ship"
              f" | in map {100*inside.mean():.0f}% | of camera-facing verts ({cam.sum()}): star-facing {100*(cam&facing).sum()/max(cam.sum(),1):.0f}%, lit after the map {100*seenlit.sum()/max(cam.sum(),1):.0f}%, shaded by the map {100*(cam&facing&(vis<=0.5)).sum()/max(cam.sum(),1):.0f}% (of those, inside map {100*(cam&facing&(vis<=0.5)&inside).sum()/max((cam&facing&(vis<=0.5)).sum(),1):.0f}%)")
    w = starView['texel'] * 2048
    print(f"    star map covers {w[0]:.0f} x {w[1]:.0f} m ({starView['texel'][0]*100:.1f} cm a texel)")
