"""Agent 2: unlabeled in-game crops of each hull at native gameplay pixels (software preview frames), with an x-k enlargement."""
import csv, sys
from PIL import Image, ImageDraw, ImageFont
E='/home/user/VectorZero/Design/Reviews/2026-12-18-Models/Evidence'
rows=list(csv.DictReader(open(E+'/Metrics/ApparentSizes.csv')))
def box(frame, part, nth=0):
    r=[x for x in rows if x['frame']==frame and x['part']==part][nth]
    return float(r['boxLeft']),float(r['boxTop']),float(r['boxWidthPixels']),float(r['boxHeightPixels'])
def sheet(spec, out, k, title):
    cells=[]
    for letter,(frame,group,part,nth) in spec:
        im=Image.open(f'{E}/Preview/{group}/{frame}.png').convert('RGB')
        l,t,w,h=box(frame,part,nth); m=4
        c=im.crop((int(l-m),int(t-m),int(l+w+m)+1,int(t+h+m)+1))
        cells.append((letter,c))
    WRAP=1800; gap=24
    # lay out rows
    rowsL=[[]]; x=10
    for letter,c in cells:
        w=c.width*k
        if x+w>WRAP and rowsL[-1]:
            rowsL.append([]); x=10
        rowsL[-1].append((letter,c,x)); x+=w+gap
    rowH=[max(c.height for _,c,_ in r)*(k+1)+70 for r in rowsL]
    W=WRAP+10; H=40+sum(rowH)
    s=Image.new('RGB',(W,H),(30,33,40)); d=ImageDraw.Draw(s)
    try: f=ImageFont.truetype('/usr/share/fonts/truetype/dejavu/DejaVuSans-Bold.ttf',22); f2=ImageFont.truetype('/usr/share/fonts/truetype/dejavu/DejaVuSans.ttf',14)
    except Exception: f=f2=ImageFont.load_default()
    d.text((10,8),title,fill=(220,220,220),font=f2)
    y=36
    for r,h in zip(rowsL,rowH):
        mh=max(c.height for _,c,_ in r)
        for letter,c,x in r:
            d.text((x,y),letter,fill=(255,200,90),font=f)
            s.paste(c.resize((c.width*k,c.height*k),Image.NEAREST),(x,y+30))
            s.paste(c,(x,y+30+mh*k+10))
        y+=h
    s.save(out); print(out,s.size)
phone=[('A',('p-full','Gameplay','Freighter',0)),('B',('p-full','Gameplay','SeatShip',0)),('C',('p-full','Gameplay','Trader',0)),('D',('p-siege','Gameplay','Raider',1)),('E',('p-full','Gameplay','GuardShip',0)),('F',('p-full','Gameplay','Settler',0)),('G',('p-full','Gameplay','SurveyShip',0))]
sheet(phone, E+'/Agent2/InGame-Unlabeled-Phone-FullStation.png', 6, 'Software preview, phone 780x1688, full station at rest (raider: siege). Each hull\'s own box from the draw list, +4 px. Top: x6 nearest. Bottom: native pixels.')
tab=[('H',('t-full','Gameplay','GuardShip',0)),('J',('t-full','Gameplay','Trader',0)),('K',('t-full','Gameplay','SeatShip',0)),('L',('t-full','Gameplay','Settler',0)),('M',('t-siege','Gameplay','Raider',1)),('N',('t-full','Gameplay','SurveyShip',0)),('P',('t-full','Gameplay','Freighter',0))]
sheet(tab, E+'/Agent2/InGame-Unlabeled-Tablet-FullStation.png', 3, 'Software preview, tablet 2560x1706, full station at rest (raider: siege). Each hull\'s own box from the draw list, +4 px. Top: x3 nearest. Bottom: native pixels.')
