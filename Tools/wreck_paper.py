"""Draw the same navigation plates for the physical papers and the diver's observation card."""
from pathlib import Path
import random,math,sys
from PIL import Image, ImageDraw, ImageFont
import numpy as np
out=Path(sys.argv[1])/'Art/Wreck';out.mkdir(parents=True,exist_ok=True)
fontpath='C:/Windows/Fonts/msyh.ttc'
def font(size):return ImageFont.truetype(fontpath,size)
def symbol(d,key,x,y,r,ink,stroke):
    def p(a,b):return (round(x+a*r),round(y+b*r))
    def line(coords,w=1):d.line([p(a,b) for a,b in coords],fill=ink,width=max(1,round(stroke*w)),joint='curve')
    def oval(a,b,c,e,w=1):d.ellipse([p(a,b),p(c,e)],outline=ink,width=max(1,round(stroke*w)))
    if key=='Bell':
        line([(-.76,.52),(-.53,.26),(-.44,-.25),(-.31,-.48),(0,-.58),(.31,-.48),(.44,-.25),(.53,.26),(.76,.52),(-.76,.52)])
        oval(-.14,-.82,.14,-.55);d.arc([p(-.18,.39),p(.18,.76)],0,180,fill=ink,width=stroke)
        line([(-.5,.30),(.5,.30)],.5)
    elif key=='Beacon':
        line([(-.59,.76),(.59,.76),(.32,.52),(.20,-.40),(-.20,-.40),(-.32,.52),(-.59,.76)])
        line([(-.32,-.44),(-.32,-.68),(0,-.89),(.32,-.68),(.32,-.44),(-.32,-.44)])
        line([(-.24,.22),(.23,-.09)],1.2)
        for s in (-1,1):
            line([(s*.42,-.61),(s*.91,-.79)],.8);line([(s*.42,-.54),(s*.88,-.42)],.65)
    elif key=='Anchor':
        oval(-.16,-.83,.16,-.51);line([(0,-.49),(0,.73)]);line([(-.39,-.32),(.39,-.32)])
        line([(-.79,.03),(-.59,.43),(-.23,.66),(0,.73),(.23,.66),(.59,.43),(.79,.03)])
        for s in (-1,1):line([(s*.80,.35),(s*.79,.03),(s*.48,.17)])
    elif key=='Letter':
        line([(-.83,-.48),(.83,-.48),(.83,.55),(-.83,.55),(-.83,-.48)])
        line([(-.82,-.47),(0,.12),(.82,-.47)]);oval(-.14,-.01,.14,.25)
    elif key=='Float':
        oval(-.65,-.50,.02,.17);line([(.35,-.56),(.67,.32),(.39,.61),(.11,.32),(.35,-.56)]);line([(-.65,.53),(-.26,.53),(-.26,.27)],.65)
    else:
        line([(-.85,-.42),(-.47,-.35),(-.22,-.63),(.4,-.52),(.83,-.25),(.46,.28),(-.52,.35),(-.85,-.42)])
        line([(-.05,-.37),(-.05,-.91),(.35,-.79)],.75);line([(-.75,.61),(-.3,.67),(.26,.60),(.75,.68)],.65)
rng=np.random.default_rng(1726);paper=np.array([191,165,116])
entries={'Manifest':('失物转运单','南栖号  ／  第七号邮袋','Hull'),'Ledger':('值夜航海日志','离港钟已响，塔灯才亮。','Bell'),
'Chart':('归港海图','看见塔光以后，才可抛锚。','Beacon'),'Lock':('归港顺序锁','将停靠的顺序按入三枚铜章。','Anchor'),
'Letter':('未投递的家书','阿澄亲启  ／  暖灯湾','Letter'),'Tank':('船匠的压载架','同一股水，托起木浮，留下铜坠。','Float')}
for idx,(name,(title,desc,icon)) in enumerate(entries.items()):
    y,x=np.mgrid[:512,:768]
    mott=5*np.sin(x*.021+np.cos(y*.031))+4*np.cos(y*.048+x*.012)+rng.normal(0,2.5,(512,768))
    edge=np.minimum.reduce([x,767-x,y,511-y])
    shade=21*np.exp(-edge/18)
    img=Image.fromarray(np.uint8(np.clip(paper[None,None,:]+(mott-shade)[:,:,None],0,255)));d=ImageDraw.Draw(img)
    ink=(40,56,52);faded=(105,103,76)
    d.rectangle((16,14,751,497),outline=faded,width=2);d.text((47,28),'NANQI   /   MARITIME POST',font=font(17),fill=faded)
    d.text((46,61),title,font=font(43),fill=ink);d.line((46,127,718,127),fill=faded,width=2)
    d.text((46,430),desc,font=font(23),fill=ink)
    if name=='Chart':
        rand=random.Random(814)
        for k in range(7):
            path=[(46+i*9,207+k*19+int(24*math.sin(i*.085+k*.17)+11*math.sin(i*.21))) for i in range(75)]
            d.line(path,fill=(128,136,109),width=2)
        symbol(d,'Beacon',280,282,81,ink,5);symbol(d,'Anchor',573,296,53,ink,4)
        for j in range(11):d.ellipse((365+j*15,296+int(10*math.sin(j)),369+j*15,300+int(10*math.sin(j))),fill=ink)
    else:
        symbol(d,icon,253,278,115,ink,6)
        for k,n in enumerate([251,196,225,153,201]):
            d.line((444,190+k*32,444+n,190+k*32),fill=faded,width=2)
        d.text((445,356),'NQ  /  07',font=font(23),fill=ink)
    img.save(out/('T_Page_'+name+'.png'))
for n in ['Hull','Bell','Beacon','Anchor','Letter','Float','Lock']:
    img=Image.new('RGBA',(256,256));d=ImageDraw.Draw(img)
    if n=='Lock':
        for j,k in enumerate(['Bell','Beacon','Anchor']):symbol(d,k,49+j*79,126,40,(225,195,137,255),4)
    else:symbol(d,n,128,130,100,(224,201,153,255),7)
    img.save(out/('T_Sketch_'+n+'.png'))

