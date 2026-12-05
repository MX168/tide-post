"""Original mono spatial cues. The quiet three-beat motif is shared by the receiver and the distant hollow."""
from pathlib import Path
import math,numpy as np,wave
r=Path(__file__).resolve().parents[1];a=r/'Art/OffshoreAbbey/Audio';a.mkdir(exist_ok=True)
sr=24000;rng=np.random.default_rng(1687)
def save(n,y):
 y=np.tanh(y)*.71;y*=np.minimum(1,np.arange(len(y))/200)*np.minimum(1,np.arange(len(y))[::-1]/600)
 with wave.open(str(a/('S_TP_'+n+'.wav')),'wb') as f:f.setparams((1,2,sr,len(y),'NONE','not compressed'));f.writeframes((32767*y).astype('<i2').tobytes())
def bells(seconds,beats,low):
 t=np.arange(int(sr*seconds))/sr;y=np.zeros_like(t)
 for start,pitch in beats:
  q=np.maximum(0,t-start);env=(t>start)*(1-np.exp(-q*(12 if low else 60)))*np.exp(-q*(.98 if low else 2.1))
  y+=env*(.44*np.sin(2*math.pi*(pitch*q-.28*q*q))+.19*np.sin(2*math.pi*pitch*1.505*q)+.10*np.sin(2*math.pi*pitch*2.017*q))
 return y
save('Hydrophone',bells(4.3,[(0,173),(.54,173),(1.19,132)],False))
save('AbyssBreath',bells(5.4,[(0,49.5),(.93,54.8),(2.04,42.2)],True))
t=np.arange(sr)/sr;s=np.zeros_like(t)
for k,(at,pitch) in enumerate([(.01,590),(.103,730),(.203,488),(.295,810),(.376,615),(.439,884)]):
 q=np.maximum(0,t-at);s+=(t>=at)*np.exp(-q*(55+7*k))*(.33*np.sin(2*math.pi*pitch*q)+.20*rng.normal(size=len(q)))*(1.-k*.093)
save('PercentDice',s)