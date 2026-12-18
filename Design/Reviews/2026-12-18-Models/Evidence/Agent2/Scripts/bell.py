import sys, numpy as np
from shells import Load, Shells
def segs(name):
    part,P,N,M,T = Load(name)
    roots = Shells(P,T)
    out=[]
    for r in np.unique(roots):
        tri=T[roots==r]
        if len(tri)!=316: continue
        idx=np.unique(tri.reshape(-1)); pts=P[idx]
        c=(pts.min(0)+pts.max(0))/2
        zmax=pts[:,2].max()
        rim=pts[np.abs(pts[:,2]-zmax)<1e-3]
        ang=np.round(np.degrees(np.arctan2(rim[:,1]-c[1],rim[:,0]-c[0])),1)
        rad=np.round(np.hypot(rim[:,0]-c[0],rim[:,1]-c[1]),3)
        out.append((len(np.unique(ang)), sorted(set(rad.tolist()))))
        # wall thickness: radii at the exit plane
        # throat: min radius of any ring
        rr=np.hypot(pts[:,0]-c[0],pts[:,1]-c[1])
        zs=np.unique(np.round(pts[:,2],2))
    return out
for h in ['SeatShip','SurveyShip','GuardShip','Freighter','Settler','Trader','Raider']:
    print(h, segs(h))
# other round things: seat ship tank segments, trader spheres, settler drum
def roundness(name, tris):
    part,P,N,M,T = Load(name); roots=Shells(P,T)
    for r in np.unique(roots):
        tri=T[roots==r]
        if len(tri)!=tris: continue
        idx=np.unique(tri.reshape(-1)); pts=P[idx]
        c=(pts.min(0)+pts.max(0))/2
        # ring at mid z
        zmid=c[2]
        zs=np.unique(np.round(pts[:,2],2))
        zsel=zs[np.argmin(np.abs(zs-zmid))]
        ring=pts[np.abs(pts[:,2]-zsel)<0.02]
        ang=np.round(np.degrees(np.arctan2(ring[:,1]-c[1],ring[:,0]-c[0])),0)
        print(name,tris,'size',(pts.max(0)-pts.min(0)).round(2),'points on mid ring',len(np.unique(ang)))
        break
roundness('SeatShip',308)
roundness('Trader',576)
roundness('Settler',1084)
roundness('SurveyShip',636)
roundness('Settler',256)
roundness('Settler',192)
roundness('Settler',116)
