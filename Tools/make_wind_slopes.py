"""Bake periodic wind-ripple slopes and a low-frequency sky luminance field for the interface."""
from pathlib import Path
import numpy as np
from PIL import Image
N=512
rng=np.random.default_rng(20461)
h=np.fft.fft2(rng.normal(size=(N,N)))
freq=np.fft.fftfreq(N)*N
x,y=np.meshgrid(freq,freq);k=np.hypot(x,y)
# Wind is diagonal across the water. A spreading angle prevents parallel ruler-like crests.
alignment=(.87*x+.493*y)/np.maximum(1,k)
amplitude=((.14+.86*alignment**4)*np.exp(-((k-11.)/16.)**2)/(1.+k)**1.46
            *(1-np.exp(-(k/3.7)**4))*np.exp(-(k/64.)**4))
spectrum=h*amplitude
sx=np.fft.ifft2(1j*x*spectrum).real
sy=np.fft.ifft2(1j*y*spectrum).real
sigma=np.sqrt((sx**2+sy**2).mean())
cloud=np.fft.ifft2(np.fft.fft2(rng.normal(size=(N,N)))*np.exp(-(k/5.2)**1.5)).real
cloud=np.clip(.5+.16*(cloud-cloud.mean())/cloud.std(),0,1)
out=np.stack([.5+.15*sx/sigma,.5+.15*sy/sigma,cloud],axis=-1)
Image.fromarray(np.rint(np.clip(out,0,1)*255).astype('uint8')).save(Path(__file__).resolve().parents[1]/'Art/Optics/T_WindRippleSlopes.png')
