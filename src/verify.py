"""Verify language lookups, native icon references, PCM data and LML inputs."""
from pathlib import Path
import struct, xml.etree.ElementTree as ET, re, wave, array, hashlib
root=Path(__file__).resolve().parents[1]
folder=root/'RDR2/lml/Cannibalism'
xml=ET.parse(folder/'install.xml')
assert xml.find('Resources/Resource/StreamingFiles') is None
assert xml.findtext("Version")=="4.2.1"
def jo(k):
    x=0
    for ch in k.lower():
        x=((x+ord(ch))*1025)&0xffffffff
        x^=x>>6
    x=x*9&0xffffffff
    x^=x>>11
    return (x*32769)&0xffffffff
strings={}
for row in (folder/xml.findtext('Resources/Resource/DataFile')).read_text(encoding='utf-8-sig').splitlines():
    key,text=row.split(' = ');assert key not in strings and text.strip()
    strings[key]=text
assert len(strings)==12
items=ET.parse(folder/'catalog/items.xml').getroot()
ids=set()
for node in items:
    key=node.findtext('key')
    assert key in strings and jo(key)==int(node.get('key'),16)
    assert node.findtext('ui/description') in strings
    icon=node.findtext('ui/textures/item/id')
    atlas=node.findtext('ui/textures/item/dict')
    assert (atlas,icon) in [('satchel_textures','PROVISION_MEAT_BIG_GAME'),('inventory_items','CONSUMABLE_MEAT_TENDER_PORK_COOKED'),('inventory_items','CONSUMABLE_HERB_GINSENG'),('inventory_items','CONSUMABLE_HERB_WILD_MINT')]
    assert key not in ids
    ids.add(key)
assert len(ids)==4
engine='\n'.join((root/'src'/f).read_text('utf-8-sig') for f in ['MindHud.hpp','Prompts.hpp','Pages.hpp','Perception.hpp'])
assert not re.search(r'"cba_(?!corpse_action)',engine)
assert "COLOR_STRING" in engine and "$title" in engine and "$body1" in engine
catalog=root/'bin/native-icons.txt'
if catalog.exists():
    native=set(line.split()[-1].strip().upper() for line in catalog.read_text('utf-8-sig').splitlines() if line.strip())
    refs=set(re.findall(r'"((?:CONSUMABLE|PROVISION|GENERIC_ANIMAL|UPGRADE_FSH)_[A-Z_0-9]+)"',engine+(root/'src/Options.hpp').read_text('utf-8-sig')))
    assert refs<=native,refs-native
    print('OK',len(refs),'references linked to game catalog')
manifest=ET.parse(folder/'catalog/extension.template')
assert manifest.findtext('.//GamePath')=='platform:/data/itemdatabase/catalog_sp.ymt'
assert manifest.findtext('.//FilePath')=='catalog_sp.ymt'
labels=(root/'src/Keys.hpp').read_text('utf-8')
keys=re.findall('"([^"]+)"',next(v for v in labels.splitlines() if 'names[]=' in v))
for lang in ['fr','en']:
    lines=(folder/'languages'/(lang+'.dat')).read_text(encoding='utf-8-sig').splitlines()
    langkeys=[v.partition('=')[0].strip() for v in lines if '=' in v]
    assert len(set(keys))==len(langkeys) and set(keys)==set(langkeys)
    assert all(len(line.partition('=')[2].strip().encode('utf-8'))<=170 for line in lines)
    assert langkeys==keys
voice=[k for k in keys if re.fullmatch(r'Vo[A-Z]\w*|Wh[0-8]',k)]
names=[f'{lang}-{sex}-{key}' for lang in ['fr','en'] for sex in ['f','m'] for key in voice]
effects=['chew','footsteps','breath','pulse','distant','vigil','telegraph','flies','knock','dream']
hashes=set()
for name in names+effects:
    path=folder/'sounds'/(name+'.wav')
    bits=path.read_bytes()
    assert bits[8:16]==b'WAVEfmt ' and bits[36:40]==b'data' and len(bits)<=1000044, name
    with wave.open(str(path)) as f:
        assert (f.getnchannels(),f.getsampwidth(),f.getframerate())==(1,2,24000)
        n=f.getnframes()
        assert 12000<n<500000 and len(bits)==44+n*2,(name,n)
        pcm=array.array('h',f.readframes(n))
        assert 300<max(map(abs,pcm))<32768
    if name in names:hashes.add(hashlib.sha256(bits).digest())
assert len(hashes)==len(names),(len(hashes),len(names))
print('OK',len(hashes),'distinct clips,',len(effects),'effects,',len(keys),'keys x 2, native art, 4 item definitions, 2 manifests')
dest=root/'bin'
local=dest/'test-catalog.xml'
if local.exists():
    found=set()
    for event,item in ET.iterparse(str(local)):
        if item.tag=='key' and item.text in ids:found.add(item.text)
        item.clear()
    assert ids==found
    print('OK test catalog parses and contains 4 new IDs')
# Check the additional pack independently of the 4.0 WAV library.
table=(folder/'dialogues/fr.tsv').read_text('utf-8-sig').splitlines()
clauses=(root/'src/dialogues.txt').read_text('utf-8-sig').splitlines()
assert len(table)==2048 and len(clauses)==96 and len(set(v.split('\t',1)[1] for v in table))==2048
table.extend((folder/'dialogues/lampe.tsv').read_text('utf-8-sig').splitlines())
assert len(table)==2112 and len({s.partition('\t')[2] for s in table})==2112
table.extend((folder/'dialogues/veilles.tsv').read_text('utf8').splitlines())
table.extend((folder/'dialogues/enquete.tsv').read_text('utf8').splitlines())
assert len(table)==2432 and len({s.partition('\t')[2] for s in table})==2432
unique=set()
for k,line in enumerate(table):
    assert line.startswith(str(k)+'\t') and len(line.encode())<230
    for v in range(3):
        data=(folder/'dialogues'/f'v{v}/{k}.ima').read_bytes()
        assert 3000<len(data)<=140000
        unique.add(hashlib.sha256(data).digest())
assert len(unique)==7296
english=(folder/'dialogues/en.tsv').read_text('utf8').splitlines()
assert len(english)==2432 and len({l.split(chr(9),1)[1] for l in english})==2432
fragments=(root/'src/English.txt').read_text('utf8').splitlines()
assert len(fragments)==96
dialogue=[]
for n in range(32):
    left,right=[r.split('|') for r in fragments[3*n+1:3*n+3]]
    assert len(left)==len(right)==8
    dialogue.extend(a+' '+b for a in left for b in right)
for name,length in [('Lamp',64),('Towns',256),('Cases',64)]:
    rows=(root/'src'/(name+'.en.txt')).read_text('utf8').splitlines()
    assert len(rows)==length
    dialogue.extend(rows)
for k,row in enumerate(english):
    assert row==str(k)+chr(9)+dialogue[k] and len(dialogue[k])<=151 and not set('~%<>').intersection(row)
    for v in range(3):
        data=(folder/'dialogues/en'/f'v{v}/{k}.ima').read_bytes()
        assert 4000<len(data)<=140000,(k,v,len(data))
        unique.add(hashlib.sha256(data).digest())
assert len(unique)==14592
print('OK 2432 EN lines, 2432 FR lines, all IDs aligned and 14592 distinct IMA files')
for name in ['land'+str(i) for i in range(76)]+['air'+str(i) for i in range(16)]+['sign'+str(i) for i in range(19)]:
    path=folder/'field'/(name+'.wav')
    with wave.open(str(path),'rb') as f:
        assert (f.getnchannels(),f.getsampwidth(),f.getframerate())==(1,2,24000)
        assert f.getnframes()==24000*(8 if name.startswith('air') else 9 if name.startswith('sign') else 17)
    unique.add(hashlib.sha256(path.read_bytes()).digest())
assert len(unique)==14703
print('OK 2048 variants + 384 authored scene lines in each language, 14592 IMA streams and 111 environmental tracks, no identical audio files')
