"""Original short, diegetic motifs. No game audio or network requests."""
import wave, math as m, random, array
from pathlib import Path
out=Path(__file__).resolve().parents[1]/'RDR2/lml/Cannibalism/field'
out.mkdir(parents=True,exist_ok=True)
sr=24000
# Local cast, tonal centre and irregular cue positions in seconds.
scenes=[
 ('fire',146,[.62,1.1,1.8,4,4.7,6.6]),('sewing',196,[.2,.41,.62,1.1,1.33,1.6,3.8,4.2,4.4,6.7]),
 ('water',164,[.8,2.1,3.2,5.1,6.7]),('tram',293,[.42,1.2,3.6,6.1]),('bell',220,[.3,1.43,4.52]),
 ('coin',494,[.45,.63,.79,2.9,3.1,5.78]),('harbor',138,[1.5,3.7,5.33]),('mine',155,[.36,1.2,1.93,2.76,3.41,6.72]),
 ('wheel',123,[.7,1.41,2.22,2.95,3.78,4.4,5.5]),('bars',247,[1.02,1.25,4,4.8,6.45]),
 ('hoof',92,[.36,.62,1.1,1.29,1.5,2.2,2.46,3.5,4.1,4.4,6.1]),('bell',392,[.48,1.03,4.9]),
 ('water',110,[.6,1.8,2.35,3.86,5,6.5]),('creak',174,[.27,1.8,3.23,4.95,6.3]),
 ('marsh',329,[.75,1,1.32,2.72,4.15,5.93]),('train',247,[.52,2.05,4.8]),('bridge',98,[.4,1.15,1.87,2.47,3.22,3.9,6.6]),
 ('wire',690,[.3,.46,.64,1.43,1.55,1.71,1.94,3.22,3.7,6.1,6.44]),('train',185,[1.3,2.1,5.62])]
def signal(z,kind,f,times):
 r=random.Random(1357+z)
 sec=9
 y=[0.0]*(sr*sec)
 def ring(start,hz,lifetime,power,bend=0.0,attack=.012):
  j=round(start*sr)
  for i in range(min(len(y)-j,int(sr*lifetime*5))):
   t=i/sr
   y[j+i]+=power*m.sin(2*m.pi*t*(hz+t*bend))*min(t/attack,1)*m.exp(-t/lifetime)
 def air(start,lifetime,power,cutoff,attack=.04):
  j=round(start*sr)
  a=b=0
  for i in range(min(len(y)-j,int(sr*lifetime*6))):
   t=i/sr
   a+=cutoff*(r.uniform(-1,1)-a);b+=.008*(a-b)
   y[j+i]+=(a-b)*power*m.exp(-t/lifetime)*min(1,t/attack)
 air(0,6,.22,.025,.75);air(3.2,2,.19,.076,1.3)
 for i,start in enumerate(times):
  hz=f*r.uniform(.989,1.012);vol=r.uniform(.65,1)
  if kind in ('bell','tram','coin','bars','mine'):
   length={'coin':.13,'bell':1.32,'tram':.72,'mine':.53,'bars':.39}[kind]
   for j,q in enumerate([1,1.51,2.01,2.737,4.07,5.12]):
    ring(start,hz*q,length/(1+j*.41),vol*.20/(1+j*.57),0,.003)
   air(start,.082,.53,.45,.002)
  elif kind in ('train','harbor'):
   for q in (1,1.48,1.519,1.98):ring(start,hz*q,1.05,.091*vol,-2*q,.36)
   air(start,.98,.44,.085,.18)
  elif kind in ('water','marsh','fire'):
   air(start,.48,.72,.093,.063)
   for _ in range(22):
    a=start+r.random()*.56
    air(a,.012,.22,.82,.001)
    if kind!='fire':ring(a,hz*r.uniform(1,5),.03,.04,hz*2,.003)
  elif kind=='creak':
   for j in range(9):ring(start+j*.04,hz*(1+.02*j),.051,.095,-18,.006)
   air(start,.22,.41,.12)
  else:
   air(start,.036,.78,.68 if kind=='wire' else .23,.001)
   for q in [1,1.73,2.25]:ring(start,hz*q,.037 if kind in ('sewing','wire') else .141,.25*vol/q,-hz/4,.003)
   air(start+.084,.055,.47,.23,.004)
   if kind=='wire':ring(start,hz,.036,.14,0,.005)
 for j,q in enumerate([.5,.752,.5946]):
  ring(2.9+j*1.1,max(67,f*q),1.4,.039,-.1,.61)
 # Early reflections with a short decay.
 for d,g in [(.031,.25),(.079,.17),(.134,.12),(.397,.08)]:
  k=round(sr*d)
  for i in range(k,len(y)):y[i]+=y[i-k]*g
 peak=max(map(abs,y))
 pcm=array.array('h',(round(27000*v/peak*min(1,i/700,(len(y)-i)/19200)) for i,v in enumerate(y)))
 with wave.open(str(out/f'sign{z}.wav'),'wb') as w:
  w.setparams((1,2,sr,len(y),'NONE','not compressed'));w.writeframes(pcm.tobytes())
for i,s in enumerate(scenes):signal(i,*s)
print('19 original 9s location cues')
