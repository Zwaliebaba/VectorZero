"""Agent 2: find flat slabs (radiator candidates) on any axis, by principal axes of each shell. Reads only."""
import sys
import numpy as np
from shells import Load, Shells
from GltfModel import MATERIAL_NAMES
PANEL = MATERIAL_NAMES.index('panel')
for name in sys.argv[1:]:
    part, P, N, M, T = Load(name); roots = Shells(P, T)
    total = 0.0; rows = []
    for r in np.unique(roots):
        tri = T[roots == r]
        pts = P[np.unique(tri.reshape(-1))]
        c = pts.mean(0); u, s, vt = np.linalg.svd(pts - c, full_matrices=False)
        q = (pts - c) @ vt.T
        ext = q.max(0) - q.min(0)            # extents along principal axes, largest first
        a, b, cc = P[tri[:, 0]], P[tri[:, 1]], P[tri[:, 2]]
        area = 0.5 * np.linalg.norm(np.cross(b - a, cc - a), axis=1)
        mats = M[tri[:, 0]]
        panelshare = area[mats == PANEL].sum() / area.sum()
        if ext[2] < 0.7 and ext[1] > 3.0 and ext[0] > 3.0 and panelshare > 0.5:
            oneface = ext[0] * ext[1]
            total += oneface
            rows.append((ext.round(2), c.round(1), vt[2].round(2), len(tri), round(oneface, 1)))
    print(name, 'flat panel slabs:', len(rows), 'one-face area total', round(total, 1))
    for row in rows: print('   extents', row[0], 'centre', row[1], 'normal', row[2], 'tris', row[3], 'one-face m2', row[4])
