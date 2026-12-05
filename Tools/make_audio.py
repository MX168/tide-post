from pathlib import Path
from math import sin,pi,exp
import wave,random,struct
root=Path(__file__).resolve().parents[1]/'Art'
rng=random.Random(107)
for name,dur in [('Dial',.13),('Paper',.34),('Bell',1.8),('Print',1.4),('Tide',10),('Horn',2.7)]+[('Night'+str(i),2.8) for i in range(1,6)]:
    buf=bytearray();smooth=0
    for i in range(int(22050*dur)):
        t=i/22050;n=rng.uniform(-1,1);smooth=.94*smooth+.06*n
        if name=='Tide':v=(smooth+.04*sin(2*pi*59*t))*(.5+.22*sin(2*pi*t/dur))
        elif name=='Paper':v=n*exp(-8*t)*(.2+.5*abs(sin(t*26)))
        elif name=='Dial':v=(.6*n+.25*sin(t*4400))*exp(-47*t)
        elif name=='Bell':v=(.42*sin(t*2*pi*694)+.15*sin(t*2*pi*1038))*exp(-2.7*t)
        elif name=='Print':v=(.28*n+.24*sin(2*pi*117*t))*exp(-55*(t%0.095))*(.7+.3*sin(24*t))
        elif name=='Horn':v=(.38*sin(t*2*pi*98)+.12*sin(t*2*pi*147))*sin(pi*t/dur)**2
        else:
            k=min(3,int(t/.55));f=[196,246.94,293.66,392][k]*2**((int(name[-1])-1)/12)
            v=.42*sin(t*2*pi*f)*exp(-3*(t-.55*k))
        v*=min(1,t*70,(dur-t)*45);buf.extend(struct.pack('<h',round(max(-1,min(1,v))*16000)))
    with wave.open(str(root/('S_TP_'+name+'.wav')),'wb') as w:w.setparams((1,2,22050,0,'NONE',''));w.writeframes(buf)

