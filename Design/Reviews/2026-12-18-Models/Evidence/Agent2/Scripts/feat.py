import sys, numpy as np
from shells import Load, Shells
from GltfModel import MATERIAL_NAMES
for name in ['SeatShip','SurveyShip','GuardShip','Freighter','Settler','Trader','Raider']:
    part,P,N,M,T = Load(name); roots=Shells(P,T)
    L=P[:,2].max()-P[:,2].min()
    print('==',name,'length',round(L,1))
    rads=[];glass=[];lamps=[];bells=[]
    for r in np.unique(roots):
        tri=T[roots==r]; pts=P[tri.reshape(-1)]; mats=M[tri[:,0]]
        lo,hi=pts.min(0),pts.max(0); size=hi-lo
        a,b,c=P[tri[:,0]],P[tri[:,1]],P[tri[:,2]]
        area=0.5*np.linalg.norm(np.cross(b-a,c-a),axis=1)
        ma={MATERIAL_NAMES[m]:float(area[mats==m].sum()) for m in np.unique(mats)}
        s=np.sort(size)
        if 'glass' in ma: glass.append((size.round(2).tolist(), round(ma['glass'],1), [round(float(x),1) for x in (lo+hi)/2]))
        if 'lamp' in ma: lamps.append((size.round(2).tolist(), round(ma['lamp'],1)))
        if len(tri)==316: bells.append(size.round(2).tolist())
        # radiator: thin slab of panel, thickness<0.5, other two dims > 3
        if set(ma)=={'panel'} and s[0]<0.5 and s[1]>3.0: rads.append((size.round(2).tolist(), round(s[1]*s[2],1), [round(float(x),1) for x in (lo+hi)/2]))
    print('  glass:',glass)
    print('  lamps:',lamps)
    print('  radiators (thin panel slabs):',rads, 'one-face area total',round(sum(r[1] for r in rads),1))
    print('  bells:',bells, 'exit area total', round(sum(np.pi*(b[0]/2)**2 for b in bells),1))
