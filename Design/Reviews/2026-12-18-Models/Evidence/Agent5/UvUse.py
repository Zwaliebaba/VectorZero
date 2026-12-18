import sys, json
from pathlib import Path
import numpy as np
from PIL import Image
sys.path.insert(0,'Tools/StationModels')
from GltfModel import ReadGltf, MATERIAL_NAMES
S='SCRATCH/'
def dec(c): return np.where(c<=0.04045,c/12.92,((c+0.055)/1.055)**2.4)
base=dec(np.asarray(Image.open(S+'img/487b60eeda.png').convert('RGB')).astype(float)/255)
emis=dec(np.asarray(Image.open(S+'img/12dca8eec6.png').convert('RGB')).astype(float)/255)
nrm=np.asarray(Image.open(S+'img/fdfeaf34d5.png').convert('RGB')).astype(float)/255*2-1
tilt=np.degrees(np.arccos(np.clip(nrm[...,2]/np.linalg.norm(nrm,axis=-1),-1,1)))
rng=np.random.default_rng(5)
rows=[]
tot={}
for p in sorted(Path('GameData/Models').glob('*.glb')):
    part=ReadGltf(p.read_bytes())
    pos=np.array([v[0] for v in part.vertices]); mat=np.array([v[2] for v in part.vertices]); uv=np.array(part.uvs)
    tri=np.array(part.indices).reshape(-1,3)
    a,b,c=pos[tri[:,0]],pos[tri[:,1]],pos[tri[:,2]]
    area=0.5*np.linalg.norm(np.cross(b-a,c-a),axis=1)
    m=mat[tri[:,0]]
    ua,ub,uc=uv[tri[:,0]],uv[tri[:,1]],uv[tri[:,2]]
    uvarea=0.5*np.abs((ub-ua)[:,0]*(uc-ua)[:,1]-(ub-ua)[:,1]*(uc-ua)[:,0])
    for k in sorted(set(m)):
        sel=m==k
        if k>=6: continue
        name=MATERIAL_NAMES[k]
        textured=(k,0) in part.textures
        A=area[sel].sum()
        # sample 6 random barycentric points per triangle
        n=6
        r1=rng.random((sel.sum(),n)); r2=rng.random((sel.sum(),n)); s=np.sqrt(r1)
        w0=1-s; w1=s*(1-r2); w2=s*r2
        pts=w0[...,None]*ua[sel][:,None]+w1[...,None]*ub[sel][:,None]+w2[...,None]*uc[sel][:,None]
        x=np.clip((pts[...,0]%1*2048).astype(int),0,2047); y=np.clip((pts[...,1]%1*2048).astype(int),0,2047)
        tex=base[y,x] if textured else np.ones(x.shape+(3,))
        wts=np.repeat(area[sel][:,None],n,1)/n
        mean=(tex*wts[...,None]).sum((0,1))/A
        lum=tex@np.array([.2126,.7152,.0722])
        mlum=(lum*wts).sum()/A
        sd=np.sqrt((((lum-mlum)**2)*wts).sum()/A)
        tile=(np.clip((pts[...,1]%1*4).astype(int),0,3)*4+np.clip((pts[...,0]%1*4).astype(int),0,3))
        ts=np.bincount(tile.ravel(),weights=wts.ravel(),minlength=16)/A
        tl=(tilt[y,x]*wts).sum()/A if (k,2) in part.textures else 0.0
        relief=((tilt[y,x]>2)*wts).sum()/A if (k,2) in part.textures else 0.0
        em=None
        if (k,1) in part.textures:
            ex=np.clip((pts[...,0]%1*1024).astype(int),0,1023); ey=np.clip((pts[...,1]%1*1024).astype(int),0,1023)
            e=emis[ey,ex]; em=((e.max(-1)>0.01)*wts).sum()/A
        # texel density: sqrt(uvarea/area)*2048
        dens=np.sqrt(uvarea[sel]/np.maximum(area[sel],1e-12))*2048
        dq=np.percentile(np.repeat(dens,1),[5,50,95]) if sel.sum() else [0,0,0]
        # area-weighted share of area mapped at <4 texels per metre
        low=(area[sel][dens<4]).sum()/A
        col=np.array(part.colors[k])
        rows.append(dict(part=p.stem,material=name,area=round(float(A),1),textured=textured,meanTexel=[round(float(v),3) for v in mean],meanTexLum=round(float(mlum),3),sdTexLum=round(float(sd),3),effAlbedo=[round(float(v),4) for v in col*mean],tiles={int(i):round(float(v),3) for i,v in enumerate(ts) if v>0.02},reliefShare=round(float(relief),3),emitShare=None if em is None else round(float(em),4),texPerM=[round(float(v),1) for v in dq],lowDensityAreaShare=round(float(low),3)))
        t=tot.setdefault(name,dict(area=0,ts=np.zeros(16),lumA=0,texA=0,relA=0,emA=0,emArea=0,lowA=0))
        t['area']+=A
        if textured: t['texA']+=A; t['ts']+=ts*A; t['lumA']+=mlum*A; t['relA']+=relief*A; t['lowA']+=low*A
        if em is not None: t['emA']+=em*A; t['emArea']+=A
json.dump(rows,open(S+'uvuse.json','w'),indent=0)
for r in rows:
    print(f"{r['part']:12s} {r['material']:6s} A={r['area']:8.1f} tex={int(r['textured'])} lum={r['meanTexLum']:.3f}±{r['sdTexLum']:.3f} eff={r['effAlbedo']} relief>2deg={r['reliefShare']:.3f} emit={r['emitShare']} tx/m p5,50,95={r['texPerM']} low<4tx/m={r['lowDensityAreaShare']} tiles={r['tiles']}")
print()
for n,t in tot.items():
    ta=max(t['texA'],1e-9)
    print(n,'area',round(t['area']),'texturedShare',round(t['texA']/t['area'],3),'meanTexLum',round(t['lumA']/ta,3),'relief>2deg share',round(t['relA']/ta,3),'low-density share',round(t['lowA']/ta,3),'emit share of emissive-material area',round(t['emA']/max(t['emArea'],1e-9),4),'tiles',{i:round(v/ta,3) for i,v in enumerate(t['ts']) if v/ta>0.01})
