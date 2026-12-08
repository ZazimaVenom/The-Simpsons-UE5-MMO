"""Rebuild curated UE art from a verified Bart's Nightmare (USA) LoROM dump.

Runs an offline interpreter compiled locally from capture.cpp. Never executes ROM
bytes as host code. Requires Python >= 3.10, NumPy, Pillow and a C++17 compiler.
"""
import argparse
import hashlib
import json
import os
import shutil
import subprocess
import tempfile
import zipfile
from pathlib import Path
from graphics import Frame, Image, np

ROOT=Path(__file__).resolve().parent
DIGEST='f0d98e9061d0f6a193bb856de8a592f336dada97c41966e8d03119ba97465413'


def read_rom(path):
    if zipfile.is_zipfile(path):
        with zipfile.ZipFile(path) as z:
            entries=[i for i in z.infolist() if i.filename.lower().endswith(('.sfc','.smc')) and i.file_size in (1048576,1049088)]
            if len(entries)!=1:raise ValueError('Expected one 1 MiB SNES dump in the ZIP')
            data=z.read(entries[0])
    else:
        if path.stat().st_size not in (1048576,1049088):raise ValueError('Unexpected ROM length')
        data=path.read_bytes()
    data=data[-1048576:]
    if hashlib.sha256(data).hexdigest()!=DIGEST:raise ValueError("Unrecognized ROM revision. No data was written.")
    return data


def compile_tool(tmp):
    binary=tmp/('capture.exe' if os.name=='nt' else 'capture')
    compiler=shutil.which('g++') or shutil.which('clang++')
    if compiler:
        cmd=[compiler,'-std=c++17','-O2',str(ROOT/'capture.cpp'),'-o',str(binary)]
    elif shutil.which('cl'):
        cmd=['cl','/nologo','/EHsc','/O2','/std:c++17',str(ROOT/'capture.cpp'),'/Fe:'+str(binary)]
    else:
        raise RuntimeError('Use a Visual Studio x64 Native Tools prompt or install g++ or clang++.')
    subprocess.run(cmd,cwd=tmp,check=True)
    return binary


def street(f):
    # The three parallax playfield layers share HDMA scanline bands. The fourth
    # layer is a HUD and is intentionally exported as an independent asset.
    px=np.zeros((224,512),int)
    for i,n in enumerate((3,2,0)):
        layer=f.layer(n,False)[1:225]
        if i==0:
            y=0
            for o in range(0x520,0x52f,3):
                h=f.ram[o]
                xx=int.from_bytes(f.ram[o+1:o+3],'little')
                px[y:y+h]=np.roll(layer[y:y+h],-xx,axis=1)
                y+=h
            px[y:]=np.roll(layer[y:],-xx,axis=1)
        else:
            layer=np.roll(layer,-f.scroll[n*2],axis=1)
            px=np.where(layer,layer,px)
    pix=f.rgb[px]
    y=0
    for o in range(0x534,0x552,5):
        h=f.ram[o]
        c=int.from_bytes(f.ram[o+3:o+5],'little')
        color=[((c>>i)&31)*255//31 for i in (0,5,10)]
        pix[y:y+h][px[y:y+h]==0]=color
        y+=h
    pix[y:][px[y:]==0]=color
    return Image.fromarray(pix[:,:256])


def crop(img):
    bounds=img.getbbox()
    if not bounds:raise ValueError('Empty layer')
    return img.crop(bounds)


def export(data,work,output):
    tool=compile_tool(work)
    rom=work/'source.sfc'
    rom.write_bytes(data)
    records={}
    shots={}
    def capture(key,route,nums,*buttons,serial=False,second=False):
        folder=work/key
        folder.mkdir()
        env=dict(os.environ)
        for var in ('ART_SERIAL','ART_SECOND'):
            env.pop(var,None)
        if serial: env['ART_SERIAL']='1'
        if second: env['ART_SECOND']='1'
        env['ART_ROUTE']=str(route)
        env['ART_FRAMES']=' '.join(map(str,nums))
        args=[tool,rom,str(max(nums)),'1','810','820','1000']+list(map(str,buttons))
        subprocess.run(args,check=True,cwd=folder,env=env,stderr=subprocess.PIPE)
        for num in nums:
            frame=Frame(num,folder)
            frame.run=key
            frame.num=num
            shots[key,num]=frame
    def save(name,im,f=None,source=''):
        if name in records:raise ValueError('Duplicate asset '+name)
        path=output/(name+'.png')
        im.save(path)
        with Image.open(path) as check:
            check.load()
            assert check.tobytes()==im.tobytes()
        records[name]=dict(source=source,run=f.run if f else None,frame=f.num if f else None,
            width=im.width,height=im.height,mode=im.mode,pixel_sha256=hashlib.sha256(im.tobytes()).hexdigest())
    def sprite(f,ids):
        return crop(f.image(f.sprites(ids),True))
    def group(f,pal):
        return sprite(f,[i for i,x,y,no,attr,pix in f.objects() if (attr&14)==pal])
    def obj(name,key,n,first,last):
        f=shots[key,n]
        save(name,sprite(f,range(first,last+1)),f,f'OBJ {first}..{last}')
    def bg(name,key,n,layers):
        f=shots[key,n]
        save(name,f.compose(layers),f,'Composite '+str(layers))
    def anim(name,key,nums,pal=None,layer=None,base=True):
        images=[]
        for n in nums:
            f=shots[key,n]
            im=group(f,pal) if pal is not None else crop(f.image(f.layer(layer),True))
            images.append((im,f))
        width=max(im.width for im,f in images)
        height=max(im.height for im,f in images)
        for i,(im,f) in enumerate(images):
            framed=Image.new('RGBA',(width,height))
            framed.paste(im,((width-im.width)//2,height-im.height))
            source=f'OBJ palette selector {pal}' if pal is not None else f'BG layer {layer}'
            save(name+'Run'+str(i),framed,f,source)
            if i==0 and base:save(name,framed,f,source)
    output.mkdir(parents=True,exist_ok=True)
    save('White',Image.new('RGB',(2,2),'white'),source='Generated solid utility texture for UE materials')
    capture('street',-1,[200,400,560,800,1080,1225,*range(1260,1300,5),1360,1450],1120,1550,'0100',1560,1750,'0200')
    capture('walk',0,[1225,1250,1350,1775,1800,1825,1850,1875,1925,1950,1975],1260,6500,'0100')
    capture('blood',1,[1100,1175,1200,1225,1275,1575,1600,1625,1650])
    capture('itchy',2,[1275,1350,1375,1450,1600],1240,6500,'0100')
    capture('temple',3,[1175,1200,1225,1250,1325,1400,2050,2150,2300],1170,1610,'0100')
    capture('city',4,[1100,1125,1175,1200,1250,1300,1500,1600,3100])
    capture('tower',6,[1100,1125,1150,1175,1200,1375,1475,1800,2175,2975],1170,6500,'0800')
    capture('hero',7,[1275,1500,1900,1925,1950,1975,2050,3375,3975,4525],1350,2200,'0800')
    pad=(1240,5600,'0100',1320,1530,'8000',1550,1620,'4000',1700,1705,'0080',2000,2350,'4000',
         2400,2700,'8000',2750,3600,'0040',3600,5300,'0080')
    capture('hall',2,[1314,1323,1335,1341,1425,1875],*pad,serial=True)
    capture('piano',2,[1200,1275,1825],*pad,serial=True,second=True)
    capture('flight',7,[1425,1750],*pad,serial=True)
    capture('west',0,[4230,6000,7350,7530],1190,5000,'0200',1300,1500,'0800',1510,1800,'0400',5000,8000,'0100')
    capture('templeB',3,[1175],second=True)
    capture('sleep',8,[1100])
    capture('ending',10,[1100,1500])
    bg('Title','street',560,[0])
    bg('Bedroom','street',800,[1,0,4])
    bg('Night','sleep',1100,[1,0,4])
    bg('Homework','ending',1100,[3,2])
    bg('Family','ending',1500,[0,4])
    f=shots['street',400]
    save('Logo',crop(f.image(f.layer(2),True)),f,'BG 2, alpha from color zero')
    f=shots['street',1360]
    save('Street',street(f),f,'BG 3,2,0 with WRAM scanline color and scroll tables')
    save('HUD',crop(f.image(f.layer(1),True)),f,'BG 1')
    bg('Blood','blood',1100,[3,2,1,0])
    bg('Itchy','itchy',1350,[2])
    bg('Itchy2','piano',1200,[2,1])
    bg('Temple','temple',1175,[3,2,1,0])
    bg('Temple2','templeB',1175,[3,2,1,0])
    bg('City','city',1100,[3,2,1])
    bg('Tower','tower',1100,[2,1])
    bg('Bartman','hero',1500,[2,1])
    anim('Bart','street',range(1260,1300,5),0,base=False)
    obj('Bart','walk',1225,1,12)
    anim('BloodBart','blood',[1575,1600,1625,1650],8)
    anim('HeroBart','hero',[1900,1925,1950,1975],0)
    anim('TempleBart','temple',[1175,1200,1225,1250],2)
    anim('Bartzilla','city',[1100,1125,1175,1200],layer=0)
    anim('TowerBart','tower',[1150,1175,1200,1375],2)
    obj('ItchyBart','itchy',1350,21,27)
    obj('Mailbox','walk',1350,13,18)
    obj('BlueZ','walk',1250,0,0)
    obj('Page','walk',1825,1,4)
    for i,n in enumerate([1775,1800,1825,1850,1875,1925,1950,1975]):
        f=shots['walk',n]
        save('PageFlutter'+str(i),group(f,14),f,'OBJ palette selector 14')
    obj('Virus','blood',1200,23,42)
    obj('Mouse','itchy',1350,12,20)
    obj('Life','itchy',1350,4,4)
    obj('Radar','itchy',1350,0,3)
    obj('Tool','hall',1425,30,32)
    obj('Cat','hall',1875,12,29)
    obj('Vacuum','piano',1275,12,24)
    obj('Apu','flight',1750,16,36)
    obj('Shield','flight',1425,31,34)
    obj('Basketball','west',4230,13,18)
    obj('Shadow','west',4230,19,24)
    obj('GreenRival','west',6000,6,14)
    obj('FairyLisa','west',7350,17,36)
    obj('Frog','west',7530,5,12)
    anim('ItchyBart','hall',[1314,1323,1335,1341],0,base=False)
    obj('Egg','temple',1175,16,21)
    obj('Imp','temple',2050,18,49)
    obj('Rotor','city',1200,0,16)
    obj('Hit','city',1300,0,7)
    obj('Tank','city',1600,17,35)
    obj('Plane','city',3100,0,15)
    obj('Window','tower',1475,53,60)
    obj('Debris','tower',2175,0,8)
    obj('Television','tower',2975,0,9)
    obj('Airship','hero',3975,15,25)
    obj('Boss','hero',4525,41,63)
    obj('Hazard','hero',3375,15,28)
    obj('Projectile','hero',2050,15,16)
    for name,key,n,layer,box in [
        ('Door','itchy',1350,2,(8,22,64,151)),('Building','city',1100,2,(0,0,30,104)),
        ('FloorTile','temple',1175,2,(80,151,136,224))]:
        f=shots[key,n]
        save(name,crop(f.image(f.layer(layer),True).crop(box)),f,f'BG {layer} crop {box}')
    for alias,target in [('Paper','Page'),('Germ','Virus'),('Helicopter','Rotor'),('ItchyMouse','Mouse')]:
        # Retain descriptive editor names for reuse alongside simulation identifiers.
        with Image.open(output/(target+'.png')) as im:
            r=records[target]
            save(alias,im,shots[r['run'],r['frame']],'Also named '+target)
    (output/'ArtManifest.json').write_text(json.dumps(dict(source_sha256=DIGEST,assets=records),indent=2,sort_keys=True)+'\n',encoding='utf-8')
    return records


def main():
    parser=argparse.ArgumentParser(description=__doc__)
    parser.add_argument('rom',type=Path)
    parser.add_argument('--output',type=Path,default=ROOT.parent.parent/'Saved'/'ReferenceArt')
    parser.add_argument('--verify',action='store_true',help='Compare decoded pixels to installed images, writing no project files')
    args=parser.parse_args()
    if args.output.resolve().is_relative_to((ROOT.parent.parent/'ArtSource').resolve()):
        parser.error('ArtSource contains Dream Reels drawings. Extract reference captures to a separate folder.')
    data=read_rom(args.rom)
    with tempfile.TemporaryDirectory() as tmp:
        work=Path(tmp)
        target=(work/'compare') if args.verify else args.output
        records=export(data,work,target)
        if args.verify:
            for name,rec in records.items():
                with Image.open(args.output/(name+'.png')) as im:
                    if (im.size!=(rec['width'],rec['height']) or im.mode!=rec['mode'] or
                        hashlib.sha256(im.tobytes()).hexdigest()!=rec['pixel_sha256']):
                        raise ValueError('Pixel mismatch: '+name)
            print('Verified',len(records),'images')
        else:
            print('Wrote',len(records),'images to',target)


if __name__=='__main__':
    main()
