"""Bake UV-aligned tissue, pigment, roughness and fine surface normals for the skinned jellies."""
from pathlib import Path
import sys
import numpy as np
from PIL import Image

root = Path(sys.argv[1]) if len(sys.argv)>1 else Path(__file__).resolve().parents[1]
out = root / 'Art/OuterSea'
n = 1024
y, x = np.mgrid[0:n, 0:n]
u = (x + .5) / n
v = 1. - (y + .5) / n
tau = 2.*np.pi

def colour(a, b, amount):
    return np.array(a) + (np.array(b)-np.array(a))*np.clip(amount,0,1)[...,None]

def grain(seed, size):
    rng=np.random.default_rng(seed)
    tile=rng.integers(0,256,(size,size),dtype=np.uint8)
    return np.asarray(Image.fromarray(tile).resize((n,n),Image.Resampling.BICUBIC),dtype=float)/255.-.5

def bake(species, seed):
    moon = species=='MoonJelly'
    micro=grain(seed,184)
    cloud=grain(seed+1,18)+.38*grain(seed+2,41)
    t=np.clip((v-.024)/.438,0,1)
    phi=tau*u
    turns=u*(16 if moon else 12)+.13*np.sin(phi*3+t*7)+.055*np.sin(phi*7-t*11)
    distance=np.abs((turns+.5)%1.-.5)
    primary=np.exp(-(distance/(.024+.029*t))**2)*np.clip((t-.015)*9,0,1)
    branches=np.abs((turns*2+.24*np.sin(9*t+2*np.sin(phi*3))+.5)%1.-.5)
    branches=np.exp(-(branches/.045)**2)*np.clip((t-.28)*3.,0,1)
    ring=np.exp(-((t-.955)/.027)**2)*(.68+.32*np.sin(phi*40)**2)
    edge=np.exp(-((t-.991)/.010)**2)
    cap_pigment=np.clip(.22+.27*t+.20*np.cos(phi*4+.6)*t+.26*cloud,0,1)
    veins=np.clip(primary+.52*branches+.72*ring+.88*edge,0,1)
    c=colour((29,70,94) if moon else (28,64,81),(94,131,156) if moon else (72,133,131),cap_pigment)
    c=c*(1.-veins[...,None]*.73)+colour((108,166,176),(188,210,210),edge)*veins[...,None]*.82
    density=np.clip(.12+.30*t+.32*veins+.15*cloud,0,1)
    organ=np.zeros_like(u)
    height=.29*primary+.12*branches+.24*ring+.08*cloud+.065*micro
    rough=.36+.095*cloud+.10*veins
    arms=(v>=.488)&(v<.795)
    a=np.clip((v-.51)/.265,0,1)
    folds=.5+.5*np.cos(u*tau*4+1.2*np.sin(a*24)+.40*np.sin(a*38+u*tau))
    mid=np.exp(-((u-.50)/.115)**2)
    plume=np.clip(.18+.40*folds+.24*mid+.18*cloud,0,1)
    ca=colour((79,70,100) if moon else (89,82,73),(196,153,184) if moon else (208,171,140),plume)
    c[arms]=ca[arms];veins[arms]=(.18+.32*folds)[arms];density[arms]=(.25+.35*plume)[arms]
    height[arms]=(.28*folds+.14*mid+.08*micro)[arms];rough[arms]=(.48+.12*folds)[arms]
    gland=(v>=.795)&(v<.936)
    ridges=.5+.5*np.cos(23*(v-.82)/.11+.7*np.sin(phi))
    g=colour((119,64,112) if moon else (145,77,41),(219,150,187) if moon else (224,159,105),.28+.42*ridges+.22*cloud)
    c[gland]=g[gland];density[gland]=.92;organ[gland]=.96;veins[gland]=(.12+.20*ridges)[gland]
    height[gland]=(.16*ridges+.08*micro)[gland];rough[gland]=.47
    fringe=v>=.936
    filament=.5+.5*np.cos(phi*2+28*(v-.94))
    c[fringe]=colour((74,106,124),(173,172,177),filament)[fringe]
    veins[fringe]=.53;density[fringe]=.55;height[fringe]=(.18*filament+.10*micro)[fringe];rough[fringe]=.38
    c+=((micro*3+cloud*4)[...,None])
    dy,dx=np.gradient(height)
    slope=np.stack((-dx*4.8,dy*4.8,np.ones_like(u)),axis=-1)
    slope/=np.linalg.norm(slope,axis=-1,keepdims=True)
    normal=(slope*.5+.5)*255
    packed=np.stack((.94-.10*height,rough,np.zeros_like(u)),axis=-1)*255
    tissue=np.stack((veins,density,organ),axis=-1)*255
    for label,data in (('Albedo',c),('FineNormal',normal),('RoughnessAO',packed),('Tissue',tissue)):
        Image.fromarray(np.clip(np.rint(data),0,255).astype('uint8')).save(out/('T_'+species+'_'+label+'.png'))

for name, number in (('EchoBell',41),('MoonJelly',83)):
    bake(name,number)
