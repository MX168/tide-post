"""Original, deterministic 24 kHz stereo film cues and mono spatial interaction sounds."""
from pathlib import Path
from array import array
import math, random, wave, sys
root=Path(__file__).resolve().parents[1]
sr=24000
def make(name,length,voices,room=False):
    n=int(sr*length); sound=[0.0]*n
    for at,hz,duration,volume,kind in voices:
        start=int(sr*at)
        for i in range(min(int(sr*duration),n-start)):
            t=i/sr;u=t/duration
            envelope=(1-math.exp(-t*(12 if kind=='pad' else 230)))*(1-u)**2
            if kind=='paper':
                phase=(i*1103515245+12345)&65535
                v=(phase/32768-1)*math.sin(t*110)**2
            else:
                pitch=hz*t+(hz*.014*t*t if kind=='pad' else .15*(1-math.exp(-t*22)))
                v=math.sin(math.tau*pitch)+.22*math.sin(math.tau*2.01*pitch)
            sound[start+i]+=volume*envelope*v
    result=array('h')
    for i,x in enumerate(sound):
        y=sound[i-1837] if i>=1837 else 0
        z=sound[i-2711] if i>=2711 else 0
        result.append(round(31000*math.tanh(x+.18*y)))
        if room:result.append(round(31000*math.tanh(.88*x+.28*z)))
    with wave.open(str(root/'Art'/('S_TP_'+name+'.wav')),'wb') as f:
        f.setparams((2 if room else 1,2,sr,0,'NONE',''));f.writeframes(result.tobytes())
make('Receive',.52,[(0,410,.08,.52,'tap'),(.035,733,.31,.35,'bell')])
make('Warning',.85,[(0,76,.28,.70,'pulse'),(.31,70,.35,.48,'pulse')])
make('Farewell',1.85,[(.16*i,330*1.23**i,.8,.24/(1+.2*i),'bell') for i in range(6)])
make('Panel',.29,[(0,190,.15,.16,'paper'),(.055,380,.14,.12,'tap')])
for k,notes in enumerate([(146.83,174.61,220,196),(196,246.94,293.66,392),(174.61,164.81,146.83,110)]):
    events=[]
    for i,h in enumerate(notes):events.extend([(i*3.4,h,4.5,.19,'pad'),(i*3.4+.3,h/2,4.3,.13,'pad'),(i*3.4+1.2,h*2,2.1,.065,'bell')])
    motif=[196,246.94,293.66,392]; transpose=1 if k==0 else 2**(4/12)
    for i,hz in enumerate(motif):
        events.append((1.4+i*.78,hz*transpose*(.5 if k==2 else 1),1.6,.13,'bell'))
    make('Film'+str(k),15,events,True)
