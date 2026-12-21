"""Offline score and ambience bake. Supply the project Audio directory as argument."""
from pathlib import Path
import sys
import numpy as np
from scipy import signal
import soundfile as sf

root = Path(__file__).resolve().parents[1] / "assets/audio"
rate = 32000
rng = np.random.default_rng(2322)
def export(path, x, rms):
    x = x*rms/max(.001,np.mean(x*x)**.5)
    sf.write(root/(path+".wav"),np.tanh(x),rate,subtype="PCM_16")
def seam(x, seconds):
    length=int(seconds*rate)
    u=np.linspace(0,np.pi/2,length)[:,None]
    x[:length]=x[:length]*np.sin(u)+x[-length:]*np.cos(u)
    return x[:-length]
def noise(count, band):
    return signal.sosfilt(signal.butter(3,band,fs=rate,btype='band',output='sos'),
                          rng.normal(size=(count,2)),axis=0)
score, sr=sf.read(Path(sys.argv[1])/'Score/Breakwater-Signal-B.mp3')
for name, start, seconds in [('Crossing',3,64), ('Ridge',85,48)]:
    x = signal.resample_poly(score[start*sr:(start+seconds+2)*sr],rate,sr,axis=0)
    export("Score/"+name,seam(x,2),.105)
n=rate*20
t=np.arange(n)[:,None]/rate
for k in ['Surf','Gust']:
    tide=.5+.5*np.sin(t*1.45+.7*np.sin(t*.36)+np.array([0,.6]))
    if k=='Surf':
        y = noise(n,(45,270))*(1.1+tide)+noise(n,(410,5800))*(.06+.29*tide**3)
    else:
        y = (noise(n,(95,480))+.12*noise(n,(680,2200)))*(.28+.57*tide)
    export("Effects/"+k,seam(y,1.5),.069)
n=rate*2
t=np.arange(n)[:,None]/rate
speed=1-.26*np.tanh(5*(t-.88))
phase=2*np.pi*370*np.cumsum(speed,axis=0)/rate
x=(noise(n,(70,1700))+.3*noise(n,(1600,5100))+.11*np.sin(phase)+.07*np.sin(phase*1.99))
x*=np.sin(t*np.pi/2)**2/(1+5*(t-.88)**2)
export("Effects/Flyby",x,.095)
