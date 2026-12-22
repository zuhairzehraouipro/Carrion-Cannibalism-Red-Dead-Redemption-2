from pathlib import Path
import wave, array, random, os
root=Path(__file__).resolve().parents[1]
dst=root/'RDR2/lml/Cannibalism/sounds'
dst.mkdir(parents=True,exist_ok=True)
count=0
for source in sorted((root/'bin/lines').glob('*.wav')):
    if os.getenv('CBA_LINE') and source.stem.split('-')[-1]!=os.getenv('CBA_LINE'):continue
    with wave.open(str(source),'rb') as f:
        assert (f.getnchannels(),f.getsampwidth())==(1,2)
        samples=array.array('h',f.readframes(f.getnframes()))
        rate=f.getframerate()
    ghost='-Wh' in source.name or '-VoZGhost' in source.name
    rng=random.Random(source.name)
    tail=12800 if ghost else 1600
    data=array.array('f')
    low=vol=prev=0.
    ratio=rate/24000*(.94 if ghost else 1.)
    for i in range(int(len(samples)/ratio)+tail):
        j=int(i*ratio)
        a=samples[j] if j<len(samples) else 0
        if ghost:
            low=.94*low+.06*a
            vol=.97*vol+.03*abs(a)
            prev=.61*prev+.39*rng.uniform(-1,1)
            a=.94*a-.55*low+.92*vol*prev
            if i>=3420:a+=.29*data[i-3420]
            if i>=7354:a+=.18*data[i-7354]
        elif i>=934:
            a+=.047*data[i-934]
        data.append(a)
    peak=max(map(abs,data))
    assert 500<peak and 12000<len(data)<500000, source.name
    pcm=array.array('h',(round(30100*x/peak) for x in data))
    with wave.open(str(dst/source.name),'wb') as f:
        f.setparams((1,2,24000,0,'NONE','not compressed'))
        f.writeframes(pcm.tobytes())
    count+=1
print(count,'mono 24kHz lines written')
