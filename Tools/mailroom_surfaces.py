"""Make pore-scale oak maps and the copperplate dispatch labels. Millimetre-size text stays on one atlas."""
from pathlib import Path
import numpy as np
from PIL import Image,ImageFilter,ImageDraw,ImageFont
root=Path(__file__).resolve().parents[1]/'Art/Mailroom'
rng=np.random.default_rng(6102)
img=Image.open(root/'OakScan.png').convert('RGB')
a=np.asarray(img,dtype=float);l=a@np.array([.27,.56,.17]);bl=np.asarray(Image.fromarray(l.astype('uint8')).filter(ImageFilter.GaussianBlur(5)),dtype=float)
# Cross-polarized colour; preserve colour temperature and the photographer's pore detail.
weathered=a*.75+l[:,:,None]*.25
Image.fromarray(np.uint8(np.clip((weathered-103)*.89+103,0,255))).save(root/'T_MailOak_BC.jpg',quality=95)
gx=np.gradient(l-bl,axis=1)*.006;gy=np.gradient(l-bl,axis=0)*.006
n=np.stack([-gx,gy,np.ones_like(l)],axis=2);n/=np.linalg.norm(n,axis=2)[:,:,None]
Image.fromarray(np.uint8(np.clip((n*.5+.5)*255,0,255))).save(root/'T_MailOak_N.png')
rough=np.clip(157+(l-bl)*.5+(l-l.mean())*.19,125,208)
Image.fromarray(np.uint8(np.stack([np.full_like(l,250),rough,np.zeros_like(l)],axis=2))).save(root/'T_MailOak_ORM.png')
# Eight narrow case labels, a ninth, and the cabinet maker's plate. Each occupies a 512 x 128 UV tile.
W,H=1024,1024;yy,xx=np.indices((H,W));noise=rng.normal(0,3.8,(H,W));edge=np.minimum((xx%512),511-xx%512)
base=np.clip(1-np.minimum(np.minimum(yy%128,127-yy%128),edge)/17,0,1)
im=Image.fromarray(np.uint8(np.clip(np.array([166,138,93])+noise[:,:,None]+(-21*base+3*np.sin(yy*.047)+2*np.sin(xx*.12))[:,:,None],0,255)))
d=ImageDraw.Draw(im)
def font(n,sz):return ImageFont.truetype('C:/Windows/Fonts/'+n,sz)
for i,(cn,small) in enumerate([('本  港','HOME PORT'),('转  寄','FORWARD'),('待  领','TO BE CALLED FOR'),('往  港','OUTBOUND'),('未  付','POSTAGE DUE'),('退  件','RETURN'),('航  务','SHIP PAPERS'),('存  局','RETAIN'),('待  查','ENQUIRIES'),('南 栖 号 · 海 邮','NANQI  /  MARITIME POST')]):
 x=i%2*512;y=i//2*128
 d.rounded_rectangle((x+7,y+6,x+504,y+121),8,outline=(82,61,40),width=2)
 d.text((x+256,y+46),cn,font=font('simfang.ttf',50 if i<9 else 46),fill=(49,37,24),anchor='mm')
 d.text((x+256,y+95),small,font=font('georgia.ttf',19),fill=(71,51,36),anchor='mm')
 d.text((x+25,y+18),('%02d'%(i+1)) if i<9 else 'NQ',font=font('georgia.ttf',19),fill=(89,66,46))
im.save(root/'T_MailLabels_BC.png')
