"""Agent 2 review tooling: reduce a raw frame of blockout.py (RGBA, before the labels) to the measured sizes.

  python3 blockout_reduce.py seat|guard|raider RAW.png OUT.png

Box filter down, nearest pixels up. Reads and writes pictures only.
"""
import sys
from PIL import Image, ImageDraw
def strip(src, centres_px, half_px, length_m, px_per_m, sizes, backs, labels, out, zoom):
    im=Image.open(src).convert('RGBA')
    H=im.size[1]
    cells=[]
    for size in sizes:
        k=size/(length_m*px_per_m)
        for back in backs:
            row=[]
            for c in centres_px:
                crop=im.crop((c-half_px,0,c+half_px,H))
                bg=Image.new('RGBA',crop.size,back+(255,)); bg.alpha_composite(crop)
                small=bg.convert('RGB').resize((max(1,round(crop.size[0]*k)),max(1,round(H*k))),Image.BOX)
                row.append(small)
            cells.append((size,back,row))
    z=zoom
    W=sum(r.size[0]*z(s)+14 for s,b,row in cells[:1] for r in row)+150
    rows_h=[row[0].size[1]*z(s)+10 for s,b,row in cells]
    sheet=Image.new('RGB',(max(W, 150+max(sum(r.size[0]*z(s)+14+r.size[0]+8 for r in row) for s,b,row in cells)),sum(rows_h)+26),(40,40,44))
    d=ImageDraw.Draw(sheet)
    y=22
    x=150
    for i,l in enumerate(labels):
        d.text((150+i*(cells[0][2][0].size[0]*z(cells[0][0])+14+cells[0][2][0].size[0]+8),4),l,fill=(255,255,255))
    for (s,b,row),h in zip(cells,rows_h):
        d.text((6,y+4),f'{s} px long',fill=(255,255,255)); d.text((6,y+18),'on black' if sum(b)<60 else 'on a lit cream wall',fill=(200,200,200))
        d.text((6,y+32),f'x{z(s)} and native',fill=(160,160,160))
        x=150
        for r in row:
            big=r.resize((r.size[0]*z(s),r.size[1]*z(s)),Image.NEAREST)
            sheet.paste(big,(x,y)); x+=big.size[0]+6
            sheet.paste(r,(x,y)); x+=r.size[0]+16
        y+=h
    sheet.save(out); print(out, sheet.size)
def raider(src, out):
    """Three raiders at 16 px/m, centred at 336, 1008 and 1680 px: reduced to 0.62, 1.29 and 1.64 px/m on black."""
    im = Image.open(src).convert('RGBA')
    bg = Image.new('RGBA', im.size, (0, 0, 0, 255)); bg.alpha_composite(im); im = bg.convert('RGB')
    labels = ['today (lamp rings drawn lit)', 'A1: no lamp, no accent', 'signed: A1 + pale caps and pod face']
    scales = [(0.62, 'phone, 3,000 m: 22 px', 8), (1.29, 'tablet, 3,000 m: 45 px', 5), (1.64, 'phone, 700 m: 57 px', 4)]
    sheet = Image.new('RGB', (1217, 20 + sum(int(24 * s * z) + 26 for s, _, z in scales)), (0, 0, 0))
    d = ImageDraw.Draw(sheet)
    for i, l in enumerate(labels): d.text((160 + i * 350, 4), l, fill=(255, 255, 255))
    y = 24
    for s, name, z in scales:
        d.text((4, y + 4), name, fill=(255, 255, 255)); d.text((4, y + 18), f'x{z} and native', fill=(170, 170, 170))
        for i, c in enumerate((336, 1008, 1680)):
            small = im.crop((c - 320, 30, c + 320, 414)).resize((round(640 * s / 16), round(384 * s / 16)), Image.BOX)
            big = small.resize((small.size[0] * z, small.size[1] * z), Image.NEAREST)
            sheet.paste(big, (160 + i * 350, y)); sheet.paste(small, (160 + i * 350 + big.size[0] + 8, y))
        y += int(24 * s * z) + 26
    sheet.save(out); print(out, sheet.size)

if __name__=='__main__':
    which=sys.argv[1]
    if which=='seat':
        strip(sys.argv[2],[195,585,975],185,30,30,[23,45],[(0,0,0),(203,192,174)],['today','A1 blunt stack (as read)','signed'],sys.argv[3],lambda s:10 if s<30 else 6)
    if which=='guard':
        strip(sys.argv[2],[216,600,984],186,60,12,[46,92],[(0,0,0),(203,192,174)],['today','A1 flat bow (as read)','signed: cut wedge'],sys.argv[3],lambda s:6 if s<60 else 3)
    if which=='raider':
        raider(sys.argv[2],sys.argv[3])
