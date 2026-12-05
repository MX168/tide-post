"""Make an engraved-look face atlas for each of the two ten-sided dice."""
from pathlib import Path
from PIL import Image,ImageDraw,ImageFont
import math,random
a=Path(__file__).resolve().parents[1]/'Art/OffshoreAbbey/Dice';a.mkdir(exist_ok=True)
rng=random.Random(314);font=ImageFont.truetype('C:/Windows/Fonts/georgiab.ttf',69)
for name,tens,base,ink in [('T_DieTens',True,(111,79,39),(249,222,157)),('T_DieUnits',False,(26,67,69),(228,235,210))]:
 im=Image.new('RGB',(1000,400));px=im.load()
 for y in range(400):
  for x in range(1000):
   k=3*math.sin(.17*x+.12*y)+rng.gauss(0,2.7)
   px[x,y]=tuple(int(max(0,min(255,v+k))) for v in base)
 d=ImageDraw.Draw(im)
 for i in range(10):
  x=i%5*200+100;y=(1-i//5)*200+100;t=f'{i}0' if tens else str(i)
  d.text((x,y+1),t,font=font,anchor='mm',fill=(19,29,29),stroke_width=2,stroke_fill=(24,30,28))
  d.text((x,y-1),t,font=font,anchor='mm',fill=ink)
  if not tens and i in (6,9):d.line((x-14,y+29,x+14,y+29),fill=ink,width=3)
 im.save(a/(name+'.png'))