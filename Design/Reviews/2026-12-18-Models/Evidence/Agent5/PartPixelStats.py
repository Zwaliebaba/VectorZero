"""Agent 5: an approximate instance-ID mask for a preview dump, to take pixel statistics by part. Not a preview frame:
each instance's front-facing triangles are filled as polygons, far instances first (by the depth of the instance's
box middle), so a nearer instance overwrites a farther one. Occlusion inside an instance does not matter for an ID."""
import json, struct, sys
import numpy as np
from PIL import Image, ImageDraw
S='SCRATCH/'
def table():
    data=open(S+'table.bin','rb').read()
    magic,version,partCount,vertexCount,indexCount,textureCount=struct.unpack_from('<6I',data,0)
    at=24; parts=[]
    for _ in range(partCount):
        partId,first,count,base=struct.unpack_from('<3Ii',data,at); low=struct.unpack_from('<3f',data,at+16); high=struct.unpack_from('<3f',data,at+28)
        at+=40+6*52; parts.append((partId,first,count,base,low,high))
    v=np.frombuffer(data,dtype=np.dtype([('position','<f4',3),('normal','<f4',3),('material','<u4'),('uv','<f4',2),('tangent','<f4',4)]),count=vertexCount,offset=at)
    at+=52*vertexCount
    idx=np.frombuffer(data,dtype='<u4',count=indexCount,offset=at).astype(np.int64)
    return parts,v['position'].astype(float),v['material'].astype(int),idx
NAMES=['Keel','DepotTier','DepotTank','ShipyardEnd','ShipyardBay','HabitatRing','DockHub','DockArm','CommandCore','CommandDeck','CommandCap','LabCore','LabBoom','ArrayMast','ArrayTip','Collar','BuildFrame','ShieldField','ShieldCoil','SeatShip','SurveyShip','GuardShip','Freighter','Settler','Trader','Raider','Exhaust']
def mask(dumpPath):
    d=json.load(open(dumpPath),strict=False); W,H=int(d['w']),int(d['h'])
    parts,pos,mat,idx=table()
    ids=Image.new('I',(W,H),0); matim=Image.new('L',(W,H),255)
    di=ImageDraw.Draw(ids); dm=ImageDraw.Draw(matim)
    inst=[]
    for it in d['items']:
        if 'm' not in it: continue
        m=it['m']; clip=np.array(m['clip'],float).reshape(4,4)
        order=[]
        for n,p in enumerate(m['parts']):
            _,first,count,base,low,high=parts[p['p']]
            rows=np.array(p['w'],float).reshape(3,4)
            mid=(np.array(low)+np.array(high))/2
            wmid=rows[:,:3]@mid+rows[:,3]
            w=clip[3,:3]@wmid+clip[3,3]
            order.append((-w,n,p))
        for _,n,p in sorted(order):
            _,first,count,base,low,high=parts[p['p']]
            if count==0: continue
            corner=idx[first:first+count]+base
            if mat[corner[0]]==6: continue
            rows=np.array(p['w'],float).reshape(3,4)
            world=pos[corner]@rows[:,:3].T+rows[:,3]
            seen=np.concatenate([world,np.ones((len(world),1))],1)@clip.T
            seen=seen.reshape(-1,3,4); w=seen[...,3]
            keep=np.all(w>1e-6,axis=1)
            ndc=seen[...,:3]/np.where(w>1e-6,w,1)[...,None]
            area=(ndc[:,1,0]-ndc[:,0,0])*(ndc[:,2,1]-ndc[:,0,1])-(ndc[:,2,0]-ndc[:,0,0])*(ndc[:,1,1]-ndc[:,0,1])
            keep&=area>0
            sx=(ndc[...,0]+1)*0.5*W; sy=(1-ndc[...,1])*0.5*H
            mt=mat[corner].reshape(-1,3)[:,0]
            inst.append((p['p'],p['l'],p.get('f',0)))
            code=len(inst)
            for t in np.nonzero(keep)[0]:
                poly=[(sx[t,0],sy[t,0]),(sx[t,1],sy[t,1]),(sx[t,2],sy[t,2])]
                di.polygon(poly,fill=code); dm.polygon(poly,fill=int(mt[t]))
    return np.asarray(ids),np.asarray(matim),inst
if __name__=='__main__':
    ids,matim,inst=mask(sys.argv[1]); img=np.asarray(Image.open(sys.argv[2]).convert('RGB')).astype(float)
    byPart={}
    for code,(p,l,f) in enumerate(inst,1):
        byPart.setdefault(NAMES[p],[]).append(code)
    print('part | instances | pixels | mean sRGB | share max<16 | share max<32 | share max>=250 | hull px mean | panel px mean | truss px mean | accent px mean')
    for name,codes in byPart.items():
        s=np.isin(ids,codes)
        if s.sum()<20: print(name,len(codes),int(s.sum()),'too small'); continue
        px=img[s]; mx=px.max(1)
        def mm(k):
            q=s&(matim==k)
            return f"{img[q].mean(0).round(0).astype(int).tolist()}({int(q.sum())})" if q.sum()>10 else '-'
        print(f"{name:12s} | {len(codes)} | {int(s.sum()):7d} | {px.mean(0).round(0).astype(int).tolist()} | {(mx<16).mean():.2f} | {(mx<32).mean():.2f} | {(mx>=250).mean():.3f} | {mm(0)} | {mm(1)} | {mm(4)} | {mm(5)}")
    s=ids>0; px=img[s]; mx=px.max(1)
    print(f"ALL | {len(inst)} | {int(s.sum())} | {px.mean(0).round(0).astype(int).tolist()} | {(mx<16).mean():.2f} | {(mx<32).mean():.2f} | {(mx>=250).mean():.3f}")
    for k,n in enumerate(['hull','panel','glass','lamp','truss','accent']):
        q=s&(matim==k); print(f'  material {n}: {int(q.sum())} px ({q.sum()/s.sum():.3f})')
