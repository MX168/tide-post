"""Pack 24 consecutive clean Sequencer frames per second of headset projection."""
from pathlib import Path
from PIL import Image
import sys
w=Path(sys.argv[1]);r=Path(__file__).resolve().parents[1];dest=r/'Art/Cinema/Screen';dest.mkdir(exist_ok=True)
for k in range(3):
 for second in range(15):
  tile_width,tile_height=768,320
  atlas=Image.new('RGB',(4*tile_width,6*tile_height))
  for tile in range(24):
   with Image.open(w/('Cine%d/Saved/FilmFrames/%04d.png'%(k,24*second+tile))) as im:
    img=im.crop((0,92,1280,628)).resize((tile_width,tile_height),Image.Resampling.LANCZOS);atlas.paste(img,(tile%4*tile_width,tile//4*tile_height))
  atlas.save(dest/('T_Cine%d_%02d.jpg'%(k,second)),quality=95,subsampling=0)
