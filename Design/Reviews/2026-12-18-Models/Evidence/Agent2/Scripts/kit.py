"""Agent 2: compare shells across hulls after normalising each to its own box: are they the same kit primitive scaled?"""
import sys, numpy as np
from shells import Load, Shells
from collections import defaultdict, Counter
def shellsof(name):
    part,P,N,M,T = Load(name)
    roots = Shells(P,T)
    out=[]
    for r in np.unique(roots):
        tri=T[roots==r]; idx=np.unique(tri.reshape(-1)); pts=P[idx]
        lo,hi=pts.min(0),pts.max(0); size=hi-lo
        out.append(dict(tris=len(tri),lo=lo,hi=hi,size=size,pts=pts))
    return out
def sig(s):
    size=np.where(s['size']<1e-6,1,s['size'])
    q=np.unique(np.round((s['pts']-s['lo'])/size,2),axis=0)
    return q
hulls=['SeatShip','SurveyShip','GuardShip','Freighter','Settler','Trader','Raider']
allshells={h:shellsof(h) for h in hulls}
# histogram of triangle counts per hull
for h in hulls:
    c=Counter(s['tris'] for s in allshells[h])
    tot=sum(k*v for k,v in c.items())
    print(h, 'shells',len(allshells[h]),'tris by shell size:', ', '.join(f'{k}x{v}' for k,v in sorted(c.items())))
# dart compare
a=[s for s in allshells['SeatShip'] if s['tris']==76][0]
b=[s for s in allshells['Raider'] if s['tris']==76][0]
qa,qb=sig(a),sig(b)
print('SeatShip main hull 76 tris size',a['size'].round(2),'unique normalised points',len(qa))
print('Raider prong 76 tris size',b['size'].round(2),'unique normalised points',len(qb))
# nearest distance
from numpy.linalg import norm
d=[min(norm(qb-p,axis=1)) for p in qa]
print('max nearest-distance between normalised point sets (0 = same shape scaled):',round(max(d),3), 'mean',round(float(np.mean(d)),3))
# bells
for h in hulls:
    for s in allshells[h]:
        if s['tris']==316:
            print(h,'bell 316 tris size',s['size'].round(2),'z',round(s['lo'][2],2),round(s['hi'][2],2),'x-centre',round((s['lo'][0]+s['hi'][0])/2,2),'y-centre',round((s['lo'][1]+s['hi'][1])/2,2))
