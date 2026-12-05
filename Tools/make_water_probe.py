"""Bake a low-frequency underwater lighting probe for the sky and specular reflections."""
import math,struct
from pathlib import Path
path=Path(__file__).resolve().parents[1]/'Art'/'T_SubmergedLight.hdr'
w,h=1024,512
with path.open('wb') as f:
    f.write(f'#?RADIANCE\nFORMAT=32-bit_rle_rgbe\n\n-Y {h} +X {w}\n'.encode())
    for j in range(h):
        theta=(j+.5)*math.pi/h;z=math.cos(theta);near_surface=max(z,0)
        line=bytearray()
        for i in range(w):
            phi=(i+.5)*2*math.pi/w
            x,y=math.sin(theta)*math.cos(phi),math.sin(theta)*math.sin(phi)
            dot=max(0,.31*x-.31*y+.8988*z)
            wave=.5+.5*math.sin(13*phi+.7*math.sin(5*phi)+2.2*z)
            shaft=(wave**7)*.038*(max(0,z+.3)**1.1)
            foam=math.sin(35*x+3*math.sin(23*y))+math.sin(32*y+2*math.sin(21*x))
            caustic=max(0,foam-1.1)**2*(near_surface**5)
            light=.19*dot**7+.32*dot**31+1.7*dot**370+shaft+.055*caustic
            fade=.32+.68*max(0,min(1,(z+.43)*1.42))
            rgb=[(.018+.055*near_surface+light*.52)*fade,(.106+.14*near_surface+light*.86)*fade,(.16+.16*near_surface+light)*fade]
            mant,e=math.frexp(max(rgb));fac=mant/max(rgb)*256
            line.extend([int(max(0,min(255,c*fac))) for c in rgb]+[e+128])
        f.write(bytes([2,2,w>>8,w&255]))
        for channel in range(4):
            band=line[channel::4]
            for k in range(0,w,128):
                run=band[k:k+128];f.write(bytes([len(run)])+run)

