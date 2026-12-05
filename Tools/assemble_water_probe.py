"""Assemble six square 90-degree Harbour capture images into an Unreal long-lat reflection texture."""
import numpy as np
from PIL import Image
from pathlib import Path
import sys
src=Path(sys.argv[1]);dst=Path(sys.argv[2]);w,h=1024,512
basis=[((1,0,0),(0,1,0),(0,0,1)),((0,1,0),(-1,0,0),(0,0,1)),((-1,0,0),(0,-1,0),(0,0,1)),((0,-1,0),(1,0,0),(0,0,1)),((0,0,1),(0,1,0),(-1,0,0)),((0,0,-1),(0,1,0),(1,0,0))]
theta=(np.arange(h)[:,None]+.5)*np.pi/h;phi=((np.arange(w)[None,:]+.5)/w-.5)*2*np.pi
d=np.stack(np.broadcast_arrays(np.sin(phi)*np.sin(theta),np.cos(theta),-np.cos(phi)*np.sin(theta)),axis=-1)
facings=np.stack([d@np.array(b[0]) for b in basis]);best=facings.argmax(axis=0)
rgb=np.zeros((h,w,3),np.float32)
for i,(_,right,up) in enumerate(basis):
    pic=np.asarray(Image.open(src/f'Face{i}.png').convert('RGB'),dtype=np.float32)/255
    assert pic.shape[0]==pic.shape[1] and pic.std()>.015,(i,pic.shape,pic.std())
    mask=best==i;ray=d[mask];den=facings[i][mask];size=pic.shape[0]
    xx=np.clip(((ray@right)/den*.5+.5)*size-.5,0,size-1.001);yy=np.clip((.5-(ray@up)/den*.5)*size-.5,0,size-1.001)
    x=xx.astype(int);y=yy.astype(int);fx=(xx-x)[:,None];fy=(yy-y)[:,None]
    rgb[mask]=(pic[y,x]*(1-fx)+pic[y,x+1]*fx)*(1-fy)+(pic[y+1,x]*(1-fx)+pic[y+1,x+1]*fx)*fy
out=np.where(rgb<.04045,rgb/12.92,((rgb+.055)/1.055)**2.4)
mant,exp=np.frexp(np.maximum(out.max(axis=2),1.e-12))
rgbe=np.zeros((h,w,4),dtype=np.uint8);rgbe[:,:,:3]=np.minimum(255,out*(256*mant/np.maximum(out.max(axis=2),1.e-12))[:,:,None]).astype('uint8');rgbe[:,:,3]=(128+exp).clip(0,255).astype('uint8')
with dst.open('wb') as f:
    f.write(f'#?RADIANCE\nFORMAT=32-bit_rle_rgbe\n\n-Y {h} +X {w}\n'.encode())
    for row in rgbe:
        f.write(bytes([2,2,w>>8,w&255]))
        for c in range(4):
            for k in range(0,w,128):
                b=row[k:k+128,c].tobytes();f.write(bytes([len(b)])+b)
print('Baked six view directions',dst.stat().st_size,'bytes',float(out.std()))

