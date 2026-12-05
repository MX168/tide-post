"""Bake periodic waves by refracting collimated rays through a wind-ruffled surface.
Pack an orthographic occluder-height map and the broad openings in the overhead light field.
"""
from pathlib import Path
import math,gzip
import numpy as np
from PIL import Image
r=Path(__file__).resolve().parents[1];art=r/'Art/Optics';work=r/'Saved/Work/WaterBake';S=512
def blur_wrap(arr,pixels):
 fy=np.fft.fftfreq(arr.shape[0]);fx=np.fft.rfftfreq(arr.shape[1])
 return np.fft.irfft2(np.fft.rfft2(arr)*np.exp(-2*np.pi**2*pixels**2*(fx[None,:]**2+fy[:,None]**2)),s=arr.shape,axes=(0,1))
def waves():
 # Fourier modes are integer harmonics, so both the refraction and its mip-filtered derivatives tile.
 n=S*2;x,y=np.meshgrid(np.arange(n)/n,np.arange(n)/n);rng=np.random.default_rng(3856)
 dx=np.zeros_like(x);dy=dx.copy()
 for kx,ky,strength in [(2,1,.026),(-1,2,.031),(4,2,.038),(-2,4,.045),(4,-3,.030),(1,5,.039),(-4,3,.036),(6,1,.022),(3,-6,.024),(6,-4,.021),(2,8,.018),(-7,-3,.017),(-6,7,.014),(8,4,.015),(10,1,.009),(-3,11,.009)]:
  phase=rng.uniform(0,2*np.pi);c=np.cos(2*np.pi*(kx*x+ky*y)+phase)*strength/math.hypot(kx,ky);dx+=kx*c;dy+=ky*c
 # Snell refraction at a water/air index ratio of 1.333. Focus the rays onto a plane below.
 normal_z=1/np.sqrt(1+dx*dx+dy*dy);eta=1/1.333
 coeff=np.sqrt(1-eta*eta*(1-normal_z*normal_z))-eta*normal_z
 vx=coeff*normal_z*dx;vy=coeff*normal_z*dy;vz=eta+coeff*normal_z
 xx=(x+4.8*vx/vz)*S;yy=(y+4.8*vy/vz)*S
 ix=np.floor(xx).astype(int);iy=np.floor(yy).astype(int);fx=xx-ix;fy=yy-iy;density=np.zeros(S*S)
 for ox,oy,ww in [(0,0,(1-fx)*(1-fy)),(1,0,fx*(1-fy)),(0,1,(1-fx)*fy),(1,1,fx*fy)]:
  cells=((iy+oy)%S)*S+(ix+ox)%S
  density+=np.bincount(cells.ravel(),weights=ww.ravel(),minlength=S*S)
 a=density.reshape(S,S)/4;sharp=blur_wrap(a,1.24);soft=blur_wrap(a,4.4)
 focused=np.clip((.83*sharp+.17*soft-.83)/3.8,0,1)**.69
 avg=lambda v:v.reshape(S,2,S,2).mean(axis=(1,3))
 channels=[focused,np.clip(.5+2.55*avg(dx),0,1),np.clip(.5+2.55*avg(dy),0,1)]
 Image.fromarray(np.uint8(np.round(255*np.stack(channels,axis=-1)))).save(art/'T_SurfaceLensing.png')
def shadows():
 # Coordinates are along the incident light: X and Y+0.92*Z. Depth is world Z in cm.
 size=1024;x0,y0=-680.,-2140.;sx,sy=3500.,5050.;zlo,zspan=-300.,1900.
 mesh=np.frombuffer(gzip.decompress((work/'blockers.f32.gz').read_bytes()),dtype='<f4').reshape(-1,3,3)
 tex=np.full((size,size),zlo,np.float32)
 projected=mesh.copy();projected[:,:,0]=(mesh[:,:,0]-x0)*(size/sx)-.5
 projected[:,:,1]=(mesh[:,:,1]+.92*mesh[:,:,2]-y0)*(size/sy)-.5
 for tri in projected:
  (ax,ay,az),(bx,by,bz),(cx,cy,cz)=tri
  det=(by-cy)*(ax-cx)+(cx-bx)*(ay-cy)
  if abs(det)<.008:continue
  xl=max(0,math.ceil(min(ax,bx,cx)));xh=min(size-1,math.floor(max(ax,bx,cx)))
  yl=max(0,math.ceil(min(ay,by,cy)));yh=min(size-1,math.floor(max(ay,by,cy)))
  if xl>xh or yl>yh:continue
  yy,xx=np.ogrid[yl:yh+1,xl:xh+1];aa=((by-cy)*(xx-cx)+(cx-bx)*(yy-cy))/det;bb=((cy-ay)*(xx-cx)+(ax-cx)*(yy-cy))/det
  z=cz+aa*(az-cz)+bb*(bz-cz);sub=tex[yl:yh+1,xl:xh+1]
  np.maximum(sub,np.where((aa>=-.0002)&(bb>=-.0002)&(aa+bb<=1.0002),z,zlo),out=sub)
 encoded=np.uint16(np.round(65535*np.clip((tex-zlo)/zspan,0,1)));Y,X=np.meshgrid(y0+(np.arange(size)+.5)*sy/size,x0+(np.arange(size)+.5)*sx/size,indexing='ij')
 # Broken ribbons of surface light. Distances and centres follow the approach, port breach, coral arch and mail room.
 broad=np.full_like(X,.045);veil=np.zeros_like(X)
 patches=[(215,180,.80,390,42,-27),(530,190,.84,470,62,-24),(786,-175,.98,440,60,-26),(1020,-252,.86,390,49,-42),
 (1265,-555,1.0,445,64,-29),(1480,-680,.76,299,38,-37),(1430,-910,.90,425,71,-24),(1790,-1455,.70,300,54,-15),
 (400,745,.94,420,61,-25),(565,963,1.0,490,65,-29),(740,1070,.84,360,55,-32),(795,1380,.76,350,58,-27),(160,410,.55,230,51,-26),
 (-80,-70,.65,260,46,-21),(1480,200,.72,540,86,-25)]
 for cx,cy,amp,length,width,angle in patches:
  a=math.radians(angle);xx=(X-cx)*math.cos(a)+(Y-cy)*math.sin(a);yy=-(X-cx)*math.sin(a)+(Y-cy)*math.cos(a)
  bend=12*np.sin(xx/150+cx*.015)+6*np.sin(xx/77);v=(yy+bend)/width;envelope=np.exp(-.5*(xx/length)**2)
  stream=(np.exp(-.5*v*v)*(.63+.20*np.cos(v*3.0)+.12*np.cos(v*6.3+xx*.002))+.39*np.exp(-.5*((v-1.9)/.48)**2))
  broad+=amp*envelope*stream;veil+=.40*amp*envelope*np.exp(-.5*(v/2.7)**2)
 ch=[(encoded//256).astype('uint8'),(encoded%256).astype('uint8'),np.uint8(255*np.clip(broad,0,1)),np.uint8(255*np.clip(veil,0,1))]
 Image.fromarray(np.stack(ch,axis=2)).save(art/'T_DownlightVisibility.png')
if __name__=='__main__':waves();shadows()
