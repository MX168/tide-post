"""Draw eight moving silhouettes for each of six existing letters as a 4 x 2 atlas."""
from pathlib import Path
from PIL import Image, ImageDraw
import math
root=Path(__file__).resolve().parents[1]/'Art/Impressions'
root.mkdir(parents=True,exist_ok=True)
for story in (1,2,5,9,13,14):
    atlas=Image.new('RGB',(1024,512))
    for k in range(8):
        im=Image.new('RGB',(256,256));d=ImageDraw.Draw(im); t=k/7; a=math.sin(math.pi*t)
        ink=(224,204,155);line=(128,174,190);white=(230,232,216)
        if story==1: # finger pauses above the send key
            d.rounded_rectangle((47,152,220,210),9,outline=line,width=6)
            d.polygon([(131,172),(180,179),(147,193),(150,182)],fill=white)
            y=round(19*a);d.polygon([(30,34),(77,37),(111,60),(153,94+y),(174,111+y),(166,123+y),(143,115+y),(108,94),(116,111),(101,121),(72,103),(44,82)],fill=ink)
        elif story==2: # light sweeps an empty bus seat
            d.rounded_rectangle((82,84,157,162),12,fill=line);d.rounded_rectangle((77,154,176,171),7,fill=ink)
            for x in (87,157):d.line((x,168,x-4,210),fill=ink,width=6)
            d.line((46+int(123*t),47,72+int(123*t),69),fill=white,width=5)
            d.line((35,211,210,211),fill=line,width=3)
        elif story==5: # a page creases inward
            corners=[(52+39*t,62+49*t),(201-39*t,49+52*t),(214-52*t,185-21*t),(63+27*t,207-47*t)]
            d.polygon(corners,fill=ink);center=(125,141)
            for i,p in enumerate(corners):d.line((p,center),fill=line,width=3+i)
        elif story==9: # cursor hesitates below a broken ring
            d.arc((75,44,177,147),30,326,fill=ink,width=8)
            d.line((124,68,124,109),fill=white,width=5);d.ellipse((121,118,127,124),fill=white)
            d.line((55,176,199,176),fill=line,width=3)
            if k%4<2:d.rectangle((61+int(105*t),157,69+int(105*t),172),fill=white)
        elif story==13: # seven written and crossed-out drafts
            d.polygon([(67,29),(177,38),(198,214),(51,211)],fill=line)
            for j in range(min(7,k+1)):
                y=65+j*17;d.line((78,y,166+(j%3)*5,y+3),fill=ink,width=5)
                if j<6:d.line((79,y+5,165,y-5),fill=(41,60,70),width=3)
        else: # leash and the silhouette of a dog leaving the frame
            x=int(48*t);d.arc((26+x,70,96+x,141),0,157,fill=line,width=4)
            d.polygon([(62+x,132),(75+x,113),(102+x,114),(131+x,109),(138+x,87),(150+x,82),(158+x,95),(171+x,101),(160+x,110),(147+x,110),(142+x,140),(135+x,155),(127+x,154),(130+x,136),(95+x,139),(83+x,160),(76+x,158),(81+x,135)],fill=ink)
        atlas.paste(im,((k%4)*256,(k//4)*256))
    atlas.save(root/f'T_Memory_{story:02}.png')

