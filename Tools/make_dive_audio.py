"""Compose a seamless stereo exploration score and three short mono bubble bursts."""
from pathlib import Path
import wave
import numpy as np
root=Path(__file__).resolve().parents[1]/'Art'
rate=32000
def write(name,y):
    with wave.open(str(root/('S_TP_'+name+'.wav')),'wb') as f:
        f.setparams((1 if y.ndim==1 else y.shape[1],2,rate,0,'NONE','not compressed'))
        f.writeframes((np.clip(y,-1,1)*32767).astype('<i2').tobytes())
rng=np.random.default_rng(904)
for j in range(3):
    t=np.arange(int(rate*.96))/rate;y=np.zeros(len(t))
    for k in range(3+j%2):
        x=t-.055-k*(.132+.019*j);f=rng.uniform(210,620)
        tau=np.maximum(x,0);phase=2*np.pi*f*(tau+.12*.045*(1-np.exp(-tau/.045)))
        y+=(x>0)*(.24*(1-np.exp(-tau/.004))*np.exp(-tau/.060))*(np.sin(phase)+.22*np.sin(phase*2.07))
    write('Gurgle'+str(j+1),y)
# An original eight-bar phrase in D Dorian. Echo tails wrap across the loop boundary.
duration=48;count=duration*rate;mix=np.zeros((count,2))
def note(start,midi,length,gain,pan,pluck=False):
    t=np.arange(int(length*rate))/rate;f=440*2**((midi-69)/12)
    env=((1-np.exp(-t/.026))*np.exp(-t/1.15) if pluck else np.sin(np.pi*t/length)**1.6)
    tone=np.sin(2*np.pi*f*t+.08*np.sin(2*np.pi*2.1*t))+.22*np.sin(2*np.pi*(f*2.001)*t)+.075*np.sin(2*np.pi*f*3*t)
    tail=np.minimum(1,(length-t)/.16);signal=gain*env*tone*tail
    for delay,level,p in [(0,1,pan),(.34,.17,1-pan),(.71,.08,pan)]:
        pos=(int((start+delay)*rate)+np.arange(len(t)))%count
        mix[pos]+=signal[:,None]*level*np.array([np.sqrt(1-p),np.sqrt(p)])
chords=[(50,57,64),(48,55,62),(43,55,59),(50,57,65),(53,60,64),(48,55,62),(43,57,62),(50,57,64)]
melody=[[69,72,74],[67,64],[62,67,71],[69,65],[69,72,76],[74,67],[71,69,64],[65,62]]
for i,chord in enumerate(chords):
    for j,m in enumerate(chord):note(i*6-.75+j*.13,m,7.8,.053,.25+j*.23)
    for j,m in enumerate(melody[i]):note(i*6+(.65,2.55,4.15)[j],m,4.8,.096,.33+.28*((i+j)%2),True)
write('OpenWater',mix)

