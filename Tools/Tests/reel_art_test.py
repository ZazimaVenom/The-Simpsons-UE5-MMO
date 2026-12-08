"""Check every legacy key, including dormant art, flight bosses and per-level posters."""
import json,re
from pathlib import Path
from PIL import Image
from hashlib import sha256
root=Path(__file__).resolve().parents[2]
src=root/'Plugins/SimpsonsGame/Source'
editor=src/'SimpsonsEditor/Private'
art=root/'ArtSource'
old=json.loads((root/'Tools/Art/OriginalInventory.json').read_text())['assets']
new=json.loads((art/'ArtManifest.json').read_text())['assets']
spec={n:(int(x),int(y)) for n,x,y in re.findall(r'\{TEXT\("(\w+)"\),(\d+),(\d+)\}',(editor/'DreamReelAssets.inl').read_text())}
extra=['Twins','Barney','Smithers','SmithersEncore','Burns']
posters=['Reel_'+str(i+1) for i in range(9)]
assert len(old)==101 and len(new)==115 and set(old)|set(extra)|set(posters)==set(new)==set(spec)
original={v['pixel_sha256'] for v in old.values()}
stills=set('Title Family Bedroom Homework Night Street Bartman Blood City Tower Temple Temple2 Itchy Itchy2'.split()+posters)
seen=set()
for n,r in new.items():
    p=art/(n+'.png')
    assert sha256(p.read_bytes()).hexdigest()==r['sha256'],n
    with Image.open(p) as img:
        assert img.size==spec[n]==(r['width'],r['height']),n
        digest=sha256(img.tobytes()).hexdigest()
        assert digest==r['pixel_sha256'] and digest not in original and digest not in seen,n
        seen.add(digest)
        if n=='White':
            assert img.size==(16,16) and img.getextrema()==((255,255),)*4
        elif n in stills:
            assert min(img.size)>=480 and ('A' not in img.getbands() or img.getchannel('A').getextrema()==(255,255)),n
            if n in posters: assert img.size==(960,480)
        else:
            assert img.mode=='RGBA' and img.width>=140 and max(img.size)>=170,n
            alpha=img.getchannel('A')
            assert alpha.getextrema()==(0,255),n
            x,y,rgt,btm=alpha.getbbox()
            assert (n=='Logo' or min(x,y,img.width-rgt,img.height-btm)>=1),n
for n,k in [('Bart',8),('HeroBart',4),('Bartzilla',4),('TowerBart',4),('BloodBart',4),('TempleBart',4),('ItchyBart',4)]:
    frames=[n]+[n+'Run'+str(i) for i in range(k)]
    assert len({spec[f] for f in frames})==1,n
    if n in ('Bart','TempleBart','ItchyBart','Bartzilla'):
        feet=[]
        for f in frames:
            with Image.open(art/(f+'.png')) as im:
                feet.append(im.getchannel('A').getbbox()[3])
        assert max(feet)-min(feet)<=4,(n,feet)
assert len({spec[f'PageFlutter{i}'] for i in range(8)})==1
stage=(src/'SimpsonsGame/Private/DreamStage.cpp').read_text()
props=re.findall(r'TEXT\("(\w+)"\)',stage.split('const FString Props[]=')[1].split('};')[0])
assert props[-5:]==extra and set(props)<=set(new)
board=(src/'SimpsonsGame/Private/WorldMapUI.cpp').read_text()
assert 'Reel_%d' in board and 'EKeys::R' in board and 'Album(PC)' in board
assert all(('Art\\'+n+'.uasset') in (root/'PackageGame.cmd').read_text() for n in new)
assert 'DreamReelAssets.inl' in (editor/'SimpsonsEditor.cpp').read_text()
print('PASS 101 legacy keys replaced, 39 pose and 8 page frames, 5 flight encounters, 9 posters, alpha edges, editor dimensions and cook coverage.')
