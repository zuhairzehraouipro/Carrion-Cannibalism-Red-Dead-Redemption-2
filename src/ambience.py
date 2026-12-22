"""Original procedural cues. No game samples, radio streams or microphone input."""
from pathlib import Path
from math import sin,exp,tau
import random,struct,wave
root=Path(__file__).resolve().parents[1]/'RDR2/lml/Cannibalism/sounds'
root.mkdir(exist_ok=True,parents=True)
rate=24000
def render(title,length,peak,callback):
    rng=random.Random(434+len(title))
    data=[callback(i/rate,rng) for i in range(round(length*rate))]
    gain=peak/max(map(abs,data))
    buf=bytearray()
    for i,x in enumerate(data):
        fade=max(0,min(1,i/410,(len(data)-i-1)/2700))
        buf.extend(struct.pack('<h',round(x*gain*fade*30000)))
    with wave.open(str(root/(title+'.wav')),'wb') as f:
        f.setparams((1,2,rate,0,'NONE','not compressed'))
        f.writeframes(buf)
    print(title,len(data))
def bell(t,r):
    return sum(sin(t*tau*freq)*amp*exp(-k*t) for freq,amp,k in (
        (188,.54,.73),(375,1,.62),(446,.6,.87),(563,.32,.73),(771,.23,1.3),(1100,.16,2.1),(1814,.13,2.55)))
def wire(t,r):
    taps=[.17,.23,.365,.41,.62,.709,1.03,1.086,1.34,1.44,1.62,1.72,2.15,2.23]
    result=0
    for i,v in enumerate(taps):
        d=t-v
        if d<0 or d>.125:continue
        f=850 if i%2 else 510
        result+=exp(-49*d)*(sin(tau*d*f)+.47*sin(tau*d*(f+389))+r.uniform(-.72,.72))
    return result
def swarm(t,r):
    value=0
    for j,f in enumerate((158,187,209,211,240)):
        phase=t*tau*f+sin(7*t+j)*6+sin(t*16.5+j)
        power=(.53+.47*sin(t*(1.9+j*.31)+j*3))**3
        value+=power*(sin(phase)+.56*sin(phase*2)+.18*sin(phase*4))+.014*r.random()
    return value
def hollow(t,r):
    value=0
    for start in (.28,.66,1.48):
        d=t-start
        if d>=0:
            value+=(sin(tau*99*d)+.52*sin(tau*233*d)+.3*sin(tau*386*d)+r.uniform(-.4,.4))*exp(-18*d)
            if d>=.128:value+=.14*exp(-12*(d-.128))*sin(tau*95*d)
    return value
def dusk(t,r):
    return (.53+.31*sin(t*3.1))*(sin(tau*(87*t+sin(t)*.5))+.58*sin(tau*87.7*t)+.25*sin(tau*(176*t+sin(t*.72)*.44)))+.11*sin(t*4.3)*sin(tau*261*t)
render('vigil',5.5,.51,bell)
render('telegraph',2.55,.47,wire)
render('flies',4.85,.29,swarm)
render('knock',2.1,.53,hollow)
render('dream',6.8,.33,dusk)
