from pathlib import Path
import json
here=Path(__file__).resolve().parent
folder=here.parent/'RDR2/lml/Cannibalism/dialogues/five'
folder.mkdir(exist_ok=True,parents=True)
def rows(name):
 return [l.split('|') for l in (here/name).read_text('utf8').splitlines() if l and not l.startswith('#')]
data=rows('VScenes.txt')
atlas=sorted(rows('Places5.txt'),key=lambda v:int(v[0]))
assert len(data)==36 and len(atlas)==19
def st(s):return json.dumps(s,ensure_ascii=False)
def words(v):return ','.join(map(st,v))
lines=[]
parts=['// Generated from VScenes.txt and Places5.txt by make5.py. UTF-8.','struct SceneV{int town,chapter;const char *actor,*title[2],*text[2],*a[2],*b[2];};','constexpr SceneV scenesV[]={']
for i,row in enumerate(data[:15]):
 z,c,actor,*v=row
 assert len(v)==8
 parts.append('{'+z+','+c+','+st(actor)+','+','.join('{'+words(v[n:n+2])+'}' for n in range(0,8,2))+'},')
 lines.append(v[2:4])
parts+=['};','struct LetterV{int town;const char *actor,*text[2];};','constexpr LetterV lettersV[]={']
for z,actor,fr,en in data[15:]:
 parts.append('{'+z+','+st(actor)+',{'+words([fr,en])+'}},')
 lines.append([fr,en])
parts+=['};','struct TownV{int end;const char *title[2],*setting[2],*ask[2],*echo[2];};','constexpr TownV atlasV[]={']
destinations=[1,17,5,1,10,2,7,6,9,18,4,8,5,14,3,1,15,15,9]
for i,r in enumerate(atlas):
 assert int(r[0])==i and len(r)==10
 parts.append('{'+str(destinations[i])+','+','.join('{'+words(r[n:n+2])+'}' for n in range(2,10,2))+'},')
 lines.extend((r[6:8],r[8:10]))
parts+=['};','constexpr int voiceV[]={'+','.join(str([1,2,0,1,1,0,2,2,0,1,2,1,2,1,1,2,0,2,0,0,2,0,1,0,1,2,0,1,2,0,2,2,1,1,1,0][i] if i<36 else (i-36)//2%3) for i in range(len(lines)))+'};']
(here/'FolioLines.inl').write_text('\n'.join(parts)+'\n','utf8')
for k,locale in enumerate(['fr','en']):
 for i,v in enumerate(lines):
  assert len(v[k])<=151,(i,v[k])
 (folder/(locale+'.tsv')).write_text(''.join(f'{i}\t{v[k]}\n' for i,v in enumerate(lines)),'utf8')
print(len(lines),'bilingual lines')
