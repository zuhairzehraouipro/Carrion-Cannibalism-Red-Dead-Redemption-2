from pathlib import Path
from zipfile import ZipFile, ZIP_DEFLATED
import sys,struct,hashlib
project=Path(__file__).resolve().parents[1]
output=Path(sys.argv[1]).resolve() if len(sys.argv)>1 else project/'dist'
output.mkdir(exist_ok=True,parents=True)
game=project/'RDR2'
mod=game/'lml'/'Cannibalism'
files=[game/'Cannibalism.asi',game/'Cannibalism.ini']
files.extend(mod/p for p in ['install.xml','Guide.txt','Bilan.txt','Contenu-LML.txt','parts.dat','strings.gxt2','languages/fr.dat','languages/en.dat',
    'catalog/extension.template','catalog/items.xml','catalog/labels-en.txt'])
files.extend(mod/'sounds'/(name+'.wav') for name in ['chew','pulse','breath','distant','footsteps','vigil','telegraph','flies','knock','dream'])
voices=sorted(p for p in (mod/'sounds').glob('*.wav') if p.name.startswith(('fr-','en-')))
assert len(voices)==472
files.extend(voices)
files.extend([mod/'dialogues/en.tsv',mod/'dialogues/fr.tsv',mod/'dialogues/lampe.tsv',mod/'dialogues/veilles.tsv',mod/'dialogues/enquete.tsv'])
audio=[mod/f'dialogues/v{v}/{i}.ima' for v in range(3) for i in range(2432)]
audio.extend(mod/f'dialogues/en/v{v}/{i}.ima' for v in range(3) for i in range(2432))
audio.extend(mod/'field'/(key+str(j)+'.wav') for key,n in [('land',76),('air',16),('sign',19)] for j in range(n))
audio.extend(mod/f'dialogues/five/{lang}v{v}/{i}.ima' for lang in ('','en/') for v in range(3) for i in range(74))
files.extend([mod/'dialogues/five/en.tsv',mod/'dialogues/five/fr.tsv'])
bridge=game/'scripts/CarrionBridge.dll'
files.append(bridge)
files.append(game/'CARRION-5-LISEZ-MOI.txt')
net=bridge.read_bytes()
assert b'ScriptHookRDRNetAPI' in net and b'CarrionBridge' in net
asi=files[0].read_bytes()
off=struct.unpack_from('<I',asi,60)[0]
assert asi[:2]==b'MZ' and asi[off:off+4]==b'PE\0\0'
assert struct.unpack_from('<H',asi,off+4)[0]==0x8664
assert struct.unpack_from('<H',asi,off+22)[0]&0x2000 and b'ScriptHookRDR2.dll\0' in asi
assert (project/'bin/Cannibalism.asi').read_bytes()==asi
assert b'CarrionFeed3' in asi and b'CarrionSession3' in asi
assert b'CatalogMode=0' in files[1].read_bytes()

import shutil
def digest(path):
    with open(path,'rb') as f:return hashlib.file_digest(f,'sha256').hexdigest()
def store(z,base,paths):
    for i,path in enumerate(paths):
        assert path.is_file() and not path.is_symlink() and 0<path.stat().st_size<2000000
        name=path.relative_to(base).as_posix()
        assert path==bridge or path.suffix not in ['.dll','.lib','.exe','.ymt','.srdr','.bak','.log','.pdb']
        assert '..' not in name
        z.write(path,name)
        if i and i%3000==0:print('Packed',i,flush=True)
def verify(dest,base,paths):
    with ZipFile(dest) as z:
        assert len(set(z.namelist()))==len(z.filelist)==len(paths)
        for i,path in enumerate(paths):
            assert z.read(path.relative_to(base).as_posix())==path.read_bytes(),path
            if i and i%3000==0:print('Verified',i,flush=True)
    print(dest.name,len(paths),'files',dest.stat().st_size,'bytes',digest(dest),flush=True)
intermediate=project/'bin'/'sound-stage.zip'
if '--stage-audio' in sys.argv:
    with ZipFile(intermediate,'w',compression=ZIP_DEFLATED,compresslevel=9) as z:store(z,game,audio)
    print(intermediate.name,intermediate.stat().st_size,flush=True)
    sys.exit(0)
assert b'v7 -> v8' in asi and b'@five/' in asi and b'La gamelle' in asi
assert '5.0.0' in (mod/'install.xml').read_text('utf8')
dest=output/'Carrion-5.0-beta1-FR-EN.zip'
if '--use-staged' in sys.argv:
    shutil.copyfile(intermediate,dest)
    with ZipFile(dest,'a',compression=ZIP_DEFLATED,compresslevel=9) as z:store(z,game,files)
else:
    with ZipFile(dest,'w',compression=ZIP_DEFLATED,compresslevel=9) as z:store(z,game,files+audio)
verify(dest,game,files+audio)
print('Installed bytes',sum(p.stat().st_size for p in files+audio),flush=True)
source=sorted(p for p in (project/'src').iterdir() if p.is_file() and p.name!='art.py' and p.suffix in
              {'.cpp','.hpp','.cmd','.cs','.inl','.rc','.def','.md','.py','.ps1','.txt'})
scripts=output/'Carrion-5.0-beta1-Source.zip'
with ZipFile(scripts,'w',compression=ZIP_DEFLATED,compresslevel=9) as z:store(z,project,source)
verify(scripts,project,source)
