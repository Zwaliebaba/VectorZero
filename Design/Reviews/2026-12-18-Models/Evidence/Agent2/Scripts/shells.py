"""Agent 2 review tooling: list the connected shells of a hull with material, box and size. Reads only."""
import sys
from pathlib import Path
import numpy as np
ROOT = Path('/home/user/VectorZero')
sys.path.insert(0, str(ROOT / 'Tools' / 'StationModels'))
from GltfModel import MATERIAL_NAMES, ReadGltf

def Load(name):
    part = ReadGltf((ROOT / 'GameData' / 'Models' / (name + '.glb')).read_bytes())
    P = np.array([v[0] for v in part.vertices], dtype=np.float64)
    N = np.array([v[1] for v in part.vertices], dtype=np.float64)
    M = np.array([v[2] for v in part.vertices], dtype=np.int64)
    T = np.array(part.indices, dtype=np.int64).reshape(-1, 3)
    return part, P, N, M, T

def Shells(P, T):
    keys = np.round(P / 1e-4).astype(np.int64)
    _, inv = np.unique(keys, axis=0, return_inverse=True)
    inv = inv.reshape(-1)
    n = int(inv.max()) + 1
    parent = np.arange(n)
    def find(x):
        while parent[x] != x:
            parent[x] = parent[parent[x]]
            x = parent[x]
        return x
    W = inv[T]
    for a, b, c in W:
        ra, rb, rc = find(a), find(b), find(c)
        if ra != rb: parent[rb] = ra
        ra = find(a)
        if rc != ra: parent[rc] = ra
    roots = np.array([find(x) for x in W[:, 0]])
    return roots

if __name__ == '__main__':
    name = sys.argv[1]
    minsize = float(sys.argv[2]) if len(sys.argv) > 2 else 0.0
    part, P, N, M, T = Load(name)
    roots = Shells(P, T)
    print(name, 'verts', len(P), 'tris', len(T), 'bounds', P.min(0).round(2), P.max(0).round(2))
    rows = []
    for r in np.unique(roots):
        tri = T[roots == r]
        pts = P[tri.reshape(-1)]
        mats = M[tri[:, 0]]
        lo, hi = pts.min(0), pts.max(0)
        a, b, c = P[tri[:, 0]], P[tri[:, 1]], P[tri[:, 2]]
        area = 0.5 * np.linalg.norm(np.cross(b - a, c - a), axis=1)
        matarea = {MATERIAL_NAMES[m]: round(float(area[mats == m].sum()), 1) for m in np.unique(mats)}
        rows.append((lo, hi, len(tri), matarea))
    rows.sort(key=lambda r: r[0][2])
    for lo, hi, n, matarea in rows:
        size = hi - lo
        if size.max() < minsize: continue
        print(f"z {lo[2]:7.2f}..{hi[2]:7.2f}  x {lo[0]:7.2f}..{hi[0]:7.2f}  y {lo[1]:7.2f}..{hi[1]:7.2f}  size {size[0]:5.2f} x {size[1]:5.2f} x {size[2]:5.2f}  tris {n:5d}  {matarea}")
