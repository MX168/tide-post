"""Build notebook paper, clue contact prints, and eight-frame memory exposures from production art and game captures."""
from pathlib import Path
from PIL import Image,ImageDraw,ImageOps,ImageEnhance,ImageFilter
import sys, math, random
r=Path(__file__).resolve().parents[1];art=r/'Art';out=art/'FieldNotes';out.mkdir(exist_ok=True)
rng=random.Random(107)
paper=Image.new('RGB',(512,256))
paper.putdata([(max(0,min(255,round(219+n+x))),max(0,min(255,round(200+n+x))),max(0,min(255,round(163+n+x)))) for y in range(256) for x0 in range(512) for n in [rng.gauss(0,2.7)] for x in [-5*(abs(x0/256-1)**6+abs(y/128-1)**6)]])
d=ImageDraw.Draw(paper)
for i in range(430):
 x=rng.randrange(512);y=rng.randrange(256);d.line((x,y,x+rng.randint(1,5),y+(i%3==0)),fill=(205,186,150))
d.line((8,0,8,255),fill=(152,123,88));paper.save(out/'T_LogPaper.png')
def frame(im):
 im=ImageOps.fit(im.convert('RGB'),(224,204));im=ImageEnhance.Brightness(im).enhance(1.12)
 im=Image.blend(im,ImageOps.colorize(ImageOps.grayscale(im),'#302920','#dbd4ae'),.22)
 backing=Image.new('RGB',(256,256),(210,199,173));backing.paste(im,(16,15));d=ImageDraw.Draw(backing)
 for x,y,dx,dy in [(10,10,1,1),(246,10,-1,1),(10,226,1,-1),(246,226,-1,-1)]:d.polygon([(x,y),(x+22*dx,y),(x,y+22*dy)],fill=(84,75,55))
 return backing
files={'Hull':r/'Docs/深蓝沉船实景.png','Ledger':art/'Relics/WatchLedger.png','Desk':art/'Relics/WritingDesk.png','Compass':art/'Relics/PocketCompass.png','Bag':art/'Relics/DispatchBag.png','Arch':r/'Docs/珊瑚礁拱实景.png','Letter':art/'Records/T_Record_01.png'}
for name,p in files.items():frame(Image.open(p)).save(out/('T_Photo_'+name+'.png'))
# Exposures keep the written page, the remembered fish, and the bridge as recognisable subjects.
for i,source in [(1,art/'Records/T_Record_01.png'),(5,r/'Docs/乌贼近景.png'),(15,r/'Docs/珊瑚礁拱实景.png')]:
 im=Image.open(source).convert('RGB');atlas=Image.new('RGB',(1024,384))
 for j in range(8):
  imj=ImageOps.fit(im,(round(256*(1+j*.011)),round(192*(1+j*.011))));x=(imj.width-256)//2;y=(imj.height-192)//2
  imj=imj.crop((x,y,x+256,y+192));lum=ImageOps.grayscale(imj);lum=ImageOps.autocontrast(lum,1)
  ink=ImageOps.colorize(lum,'#020408','#bfd4c9');mask=Image.new('L',(256,192));md=ImageDraw.Draw(mask);md.rounded_rectangle((9,6,247,185),radius=18,fill=round(160+35*math.sin(j/7*math.pi)));mask=mask.filter(ImageFilter.GaussianBlur(14))
  atlas.paste(ink,(j%4*256,j//4*192),mask)
 atlas.save(out/('T_Memory_%02d.png'%i))
