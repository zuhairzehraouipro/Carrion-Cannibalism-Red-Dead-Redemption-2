"""Original, quiet percussion cue for a brief episode. No samples or recordings."""
from pathlib import Path
import math, struct, random, wave
p=Path(__file__).resolve().parents[1]/'RDR2/lml/Cannibalism/sounds/pulse.wav'
p.parent.mkdir(parents=True,exist_ok=True)
sr=24000
r=random.Random(283)
data=bytearray()
beats=[(.11,.87),(.98,1.),(1.76,.92),(2.47,.60)]
soft=0.
for i in range(3*sr):
    t=i/sr
    y=0
    soft=.92*soft+.08*r.uniform(-1,1)
    for start,gain in beats:
        for delta,amp,pitch in [(0,1,69),(.18,.58,94)]:
            j=t-start-delta
            if 0<=j<.32:
                env=(1-math.exp(-j*220))*math.exp(-j*21)
                phase=math.tau*(pitch*j+1.05*(1-math.exp(-j*45)))
                y+=env*amp*gain*(.24*math.sin(phase)+.055*math.sin(phase*1.98)+soft*.23)
    data+=struct.pack('<h',int(32767*max(-.31,min(.31,y))))
with wave.open(str(p),'wb') as f:
    f.setparams((1,2,sr,0,'NONE','not compressed'))
    f.writeframes(data)
print('OK pulse.wav / mono, 3 seconds, 24 kHz')

def save(name,vals):
    with wave.open(str(p.with_name(name+'.wav')),'wb') as f:
        f.setparams((1,2,sr,0,'NONE','not compressed'))
        f.writeframes(b''.join(struct.pack('<h',int(32767*max(-.39,min(.39,v)))) for v in vals))
for cmd in ['chew','breath','footsteps','distant']:
    def effect():
        hiss=low=0.
        for i in range(3*sr):
            t=i/sr
            hiss=.65*hiss+.35*r.uniform(-1,1)
            low=.96*low+.04*hiss
            if cmd=='chew':
                j=t%.51
                env=math.exp(-j*14)+.46*math.exp(-abs(j-.18)*28)
                yield (hiss*.22+low*1.1+math.sin(580*j+math.sin(j*330)*1.8)*.04)*env*min(1,(3-t)*3)
            elif cmd=='breath':
                env=math.sin(math.pi*t/3)**2
                yield (.17*hiss+low*.48+math.sin(291*t+math.sin(20*t))*max(.0,t-1.6)*.06)*env
            elif cmd=='footsteps':
                j=t%.67
                yield (low*.92+hiss*.08+math.sin(550*j)*.07)*math.exp(-j*16)*min(1,(3-t)*2)
            else:
                yield (low*.93+hiss*.05+math.sin(390*t+math.sin(5*t)*6)*.025)*sum(math.exp(-max(0,t-a)*5)*amp for a,amp in [(.2,1.3),(.59,.43),(1.24,.19)] if t>a)
    save(cmd,list(effect()))
for code in ['fr','en']:
    src=Path(__file__).resolve().parents[1]/'bin'/('voice-'+code+'.wav')
    if not src.is_file():continue
    with wave.open(str(src),'rb') as f:
        assert f.getnchannels()==1 and f.getsampwidth()==2
        n=f.getnframes();rate=f.getframerate()
        raw=struct.unpack('<'+'h'*n,f.readframes(n))
    low=vol=prev=0.;out=[]
    for i in range(int(sr*n/rate*1.08)+16750):
        j=int(i*rate/sr/1.08)
        a=raw[j]/32768 if j<n else 0
        low=.93*low+.07*a
        vol=.976*vol+.024*abs(a)
        prev=.65*prev+.35*r.uniform(-1,1)
        voice=(a-low)*.73+vol*prev*1.2
        if i>3400:voice+=.21*out[i-3400]
        if i>7790:voice+=.24*out[i-7790]
        out.append(voice)
    save('whisper-'+code,out)
