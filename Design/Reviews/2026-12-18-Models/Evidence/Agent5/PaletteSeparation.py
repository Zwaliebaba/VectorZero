import numpy as np, itertools, json
def enc(l): l=np.clip(np.asarray(l,float),0,1); return np.where(l<=0.0031308,l*12.92,1.055*l**(1/2.4)-0.055)
def lab(lin):
    M=np.array([[0.4124564,0.3575761,0.1804375],[0.2126729,0.7151522,0.0721750],[0.0193339,0.1191920,0.9503041]])
    xyz=M@np.clip(np.asarray(lin,float),0,1); xyz/=np.array([0.95047,1.0,1.08883])
    f=np.where(xyz>216/24389,np.cbrt(xyz),(24389/27*xyz+16)/116)
    return np.array([116*f[1]-16,500*(f[0]-f[1]),200*(f[1]-f[2])])
def de2000(l1,l2):
    L1,a1,b1=l1;L2,a2,b2=l2
    C1=np.hypot(a1,b1);C2=np.hypot(a2,b2);Cb=(C1+C2)/2
    G=0.5*(1-np.sqrt(Cb**7/(Cb**7+25**7)))
    a1p=(1+G)*a1;a2p=(1+G)*a2
    C1p=np.hypot(a1p,b1);C2p=np.hypot(a2p,b2)
    h1=np.degrees(np.arctan2(b1,a1p))%360;h2=np.degrees(np.arctan2(b2,a2p))%360
    dL=L2-L1;dC=C2p-C1p
    dh=h2-h1
    if C1p*C2p==0: dh=0
    elif dh>180: dh-=360
    elif dh<-180: dh+=360
    dH=2*np.sqrt(C1p*C2p)*np.sin(np.radians(dh/2))
    Lb=(L1+L2)/2;Cbp=(C1p+C2p)/2
    if C1p*C2p==0: hb=h1+h2
    elif abs(h1-h2)<=180: hb=(h1+h2)/2
    elif h1+h2<360: hb=(h1+h2+360)/2
    else: hb=(h1+h2-360)/2
    T=1-0.17*np.cos(np.radians(hb-30))+0.24*np.cos(np.radians(2*hb))+0.32*np.cos(np.radians(3*hb+6))-0.20*np.cos(np.radians(4*hb-63))
    dt=30*np.exp(-((hb-275)/25)**2);Rc=2*np.sqrt(Cbp**7/(Cbp**7+25**7))
    Sl=1+0.015*(Lb-50)**2/np.sqrt(20+(Lb-50)**2);Sc=1+0.045*Cbp;Sh=1+0.015*Cbp*T
    Rt=-np.sin(np.radians(2*dt))*Rc
    return float(np.sqrt((dL/Sl)**2+(dC/Sc)**2+(dH/Sh)**2+Rt*(dC/Sc)*(dH/Sh)))
pal={'hull':np.array([0.69,0.671,0.623])*0.94,'panel':np.array([0.077,0.086,0.099])*0.94,'glass(dark)':np.array([0.028,0.057,0.091])*0.2,'truss':np.array([0.352,0.353,0.35]),'accent':np.array([0.25,0.39,0.51])}
star=np.array([1,0.911408,0.787412]);fillc=np.array([0.182042,0.15841,0.126919]);amb=np.array([0.00270898,0.00270898,0.00309598])
def fillshare(c): return max(0,min(1,1-0.507-0.219+0.507*c+0.219*c*c))
cases=[('sun square-on, side face',1.0,0.0,amb),('sun at 60 deg, side face',0.5,0.0,amb),('sun at 84 deg (grazing), side face',0.1,0.0,amb),
       ('shadow, side face (ice fill 27%)',0.0,0.0,amb),('shadow, face looking down (full ice fill)',0.0,1.0,amb),('shadow, face looking 45 deg up',0.0,-0.7071,amb),('shadow, face looking up (ambient only)',0.0,-1.0,amb),
       ('dark station: shadow, side face',0.0,0.0,amb*0),('dark station: shadow, face looking up',0.0,-1.0,amb*0)]
out=[]
print('| Light on the face | hull | panel | truss | accent | dark glass |')
for name,nl,c,a in cases:
    light=a+star*nl+fillc*fillshare(c)
    row={};
    for m,p in pal.items():
        lin=p*light; s=np.round(enc(lin)*255).astype(int); row[m]=(lin,s,lab(lin))
    pr=lambda m: f"{tuple(int(v) for v in row[m][1])} L*{row[m][2][0]:.1f}"
    print(f"| {name} (light {np.round(light,4).tolist()}) | "+" | ".join(pr(m) for m in ('hull','panel','truss','accent','glass(dark)'))+" |")
    pairs=[('hull','panel'),('hull','truss'),('hull','accent'),('panel','truss'),('panel','accent'),('truss','accent'),('panel','glass(dark)')]
    print('    dE2000: '+', '.join(f"{x}/{y} {de2000(row[x][2],row[y][2]):.1f}" for x,y in pairs))
    print('    contrast ratio (lum+0.0): '+', '.join(f"{x}/{y} {max(row[x][0]@[.2126,.7152,.0722],row[y][0]@[.2126,.7152,.0722])/max(1e-9,min(row[x][0]@[.2126,.7152,.0722],row[y][0]@[.2126,.7152,.0722])):.1f}" for x,y in pairs[:6]))
lampc=np.array([0.88,0.652,0.363])
print('lamp lit', np.round(enc(lampc)*255), 'glass lit', np.round(enc(lampc*0.55)*255),'emission max',np.round(enc(np.array([0.97,0.65,0.36]))*255), 'emission mean lit texel', np.round(enc(np.array([0.165,0.147,0.114])*np.array([0.97,0.65,0.36]))*255))
print('recovering 0.25: lamp on shadow side-face panel', np.round(enc(pal['panel']*(amb+fillc*0.274)*(0.75)+lampc*0.25)*255), 'glass', np.round(enc(lampc*0.55*0.25)*255), 'emission max', np.round(enc(np.array([0.97,0.65,0.36])*0.25)*255),'emission mean', np.round(enc(np.array([0.165,0.147,0.114])*np.array([0.97,0.65,0.36])*0.25)*255))
# where does hull clip: light needed for hull*light>=1
print('hull clips at light >=', (1/pal['hull']).round(2), ' i.e. star + lamp of', (1/pal['hull']-star).round(2),'star units')
print('ratio sunlit side face / shadow side face', ((amb+star+fillc*0.274)/(amb+fillc*0.274)).round(1))
print('terminator: N.L at which star term equals shadow-side fill', ((fillc*0.274+amb)/star).round(3))
