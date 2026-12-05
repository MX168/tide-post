"""Rebuild legible close-up marks on the backs of the three handled relics."""
from pathlib import Path
from PIL import Image,ImageDraw,ImageFont
import numpy as np
import math
dest=Path(__file__).resolve().parents[1]/'Art'/'Inscriptions'
dest.mkdir(exist_ok=True)
face='C:/Windows/Fonts/msyh.ttc'
def font(s):return ImageFont.truetype(face,s)
for idx,name in enumerate(('Compass','Bottle','Letter')):
    h,w=512,512
    y,x=np.mgrid[:h,:w]
    rng=np.random.default_rng(713+idx)
    grain=rng.normal(0,4,(h,w))+1.5*np.sin(x*.85+y*.09)+2*np.sin(y*.41)
    if idx==0:
        radius=np.hypot(x-256,y-256)
        grain+=7*np.sin(radius*1.9)+6*np.cos(np.arctan2(y-256,x-256)-.3)
    base=[136,99,54] if idx==0 else [177,151,103]
    im=Image.fromarray(np.uint8(np.clip(np.array(base)+grain[:,:,None],0,255)))
    d=ImageDraw.Draw(im);ink=(48,45,34);light=(201,165,106)
    if idx==0:
        for rr in (218,208,150):
            d.ellipse((256-rr,256-rr,256+rr,256+rr),outline=ink,width=2)
        for j in range(72):
            a=j*math.pi/36
            d.line([(256+r*math.sin(a),256+r*math.cos(a)) for r in (176 if j%6 else 162,192)],fill=ink,width=2 if j%6 else 4)
        for dx,dy,col in [(2,2,light),(0,0,ink)]:
            d.text((256+dx,236+dy),'家',font=font(119),anchor='mm',fill=col)
        d.text((256,329),'N Q   ·   V I I',font=font(22),anchor='mm',fill=ink)
    else:
        d.rounded_rectangle((18,18,493,493),8,outline=(103,94,65),width=3)
        d.text((256,58),'暖 灯 湾' if idx==1 else '南 栖 号',anchor='mm',font=font(35),fill=ink)
        for j in range(3):
            ax=64+134*j
            d.line([(ax-8,249),(ax+48,182-j*5),(ax+104,249)],fill=ink,width=6)
            d.rectangle((ax+3,249,ax+92,326),outline=ink,width=4)
            d.rectangle((ax+31,268,ax+63,303),fill=[(82,82,68),(85,81,62),(222,171,77)][j],outline=ink,width=3)
            d.line((ax+47,268,ax+47,303),fill=ink,width=2)
        d.line([(32+v*11,348+5*math.sin(v*.53)) for v in range(42)],fill=(92,102,82),width=3)
        d.text((256,413),'第三扇窗' if idx==1 else '等你回家',anchor='mm',font=font(40),fill=ink)
    im.save(dest/('T_Inscribed'+name+'.png'))
