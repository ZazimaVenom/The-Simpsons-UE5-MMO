"""Offline verification of the source drop. Requires Python 3.10+ and Pillow."""
from pathlib import Path
from hashlib import sha256
from PIL import Image
import json
import re
import sys
import subprocess

ROOT = Path(__file__).resolve().parents[2]
GAME = ROOT/'Plugins'/'SimpsonsGame'
RUN = GAME/'Source'/'SimpsonsGame'
def check(ok, what):
    if not ok:
        raise RuntimeError(what)
def read(p):
    return p.read_text(encoding='utf-8-sig')
def verify():
    project = json.loads(read(ROOT/'SimpsonsUE5.uproject'))
    plugin = json.loads(read(GAME/'SimpsonsGame.uplugin'))
    check(project['EngineAssociation']=='5.8', 'Wrong Unreal version')
    check(project['Plugins'][0]==dict(Name='SimpsonsGame',Enabled=True), 'Plugin entry')
    for base,desc in ((ROOT,project),(GAME,plugin)):
        for mod in desc['Modules']:
            n=mod['Name']
            directory=base/'Source'/n
            check((directory/(n+'.Build.cs')).is_file(), 'Missing rules for '+n)
            check(any(directory.rglob(n+'.cpp')), 'Missing module '+n)
    for path in ['PackageGame.cmd','VerifySetup.cmd','Source/SimpsonsUE5.Target.cs','Source/SimpsonsUE5Editor.Target.cs']:
        check((ROOT/path).is_file(), 'Missing '+path)
    pkg=read(ROOT/'PackageGame.cmd')
    editor=read(GAME/'Source/SimpsonsEditor/Private/SimpsonsEditor.cpp')
    for name in ('TownBuildings','TownSky','DreamAtlas','PlanetSky','PlanetIcons'):
        check('/Game/Simpsons/Art/'+name in editor and 'Art\\'+name+'.uasset' in pkg,'Setup requires '+name)
    for test in ('Simpsons.Setup.ImportedContent','TheSimpsonsUE5.Accounts.Credentials','TheSimpsonsUE5.Towns.BotData','TheSimpsonsUE5.WorldMap.Layout',
                 'TheSimpsonsUE5.Towns.LiveInvasion','TheSimpsonsUE5.Towns.PlotAlignment','TheSimpsonsUE5.Invasions.Board',
                 'TheSimpsonsUE5.Planet.Board','TheSimpsonsUE5.Planet.Ledger'):
        check(pkg.count(test)==2,'Test run or result check missing for '+test)
    for h in (GAME/'Source').rglob('*.h'):
        if re.search(r'U(CLASS|STRUCT)\(',read(h)):
            includes=re.findall(r'^#include "([^"]+)"',read(h),re.M)
            check(includes[-1]==h.stem+'.generated.h',str(h)+' generated include order')
    raw=read(RUN/'Public/DreamHost.h')
    rpcs=re.findall(r'UFUNCTION\((?:Server|Client),\s*(?:Unreliable|Reliable)\)\s*void\s+(\w+)',raw)
    code='\n'.join(read(f) for f in (RUN/'Private').glob('*.cpp'))
    # UE 5.8 SWidget owns Tag. MSVC rejects shadowing it in either board.
    for board in ('PlanetBoard.cpp','RaidBoard.cpp'):
        source=read(RUN/'Private'/board)
        check(not re.search(r'\b(?:FTag|V|auto)\s+Tag\s*[={(;]',source),
              board+' shadows SWidget::Tag (MSVC C4458)')
    accounts=read(RUN/'Private/DreamAccounts.cpp')
    check(not re.search(r'#include\s*[<"]Windows/(?:Pre|Post)WindowsApi\.h',accounts),
          'DreamAccounts.cpp must use the supported Windows wrappers')
    expected=set("""
        ClientMessageDream ClientRoute ClientSignedIn ClientChallenge ClientBoard ClientCensus ClientMatch ClientFrame
        ServerBeginLogin ServerCompleteLogin ServerSelect ServerQueue ServerBoard ServerMoveDream
        ServerTownView ServerTownAct ServerTownBrowse ClientTownState ClientTownDirectory
        ServerRaidOrder ClientRaidBegin ClientRaidFrame ClientRaidEnd
        ServerPlanetView ServerPlanetAction ClientPlanetView ClientPlanetNotice ClientPlanetScout ClientPlanetFocus
    """.split())
    check(len(rpcs)==len(expected) and set(rpcs)==expected,
          'Missing or duplicate RPCs. Differences: '+str(sorted(set(rpcs)^expected)))
    for name in rpcs:
        check(code.count('ADreamController::'+name+'_Implementation(')==1,'RPC '+name)
        if 'Planet' in name:
            direction='Client' if name.startswith('Client') else 'Server'
            check('UFUNCTION('+direction+', Reliable) void '+name+'(' in raw,'Planet transport '+name)
    for name,direction,kind in [('ServerRaidOrder','Server','Reliable'),
                                ('ClientRaidBegin','Client','Reliable'),
                                ('ClientRaidFrame','Client','Unreliable'),
                                ('ClientRaidEnd','Client','Reliable')]:
        check(re.search(r'UFUNCTION\('+direction+r',\s*'+kind+r'\)\s*void\s+'+name+r'\(', raw),
              'Incorrect raid RPC transport for '+name)
    for name in ('DreamRaid.h', 'RaidWire.h', 'TownFootprints.h'):
        check((RUN/'Public'/name).is_file(),'Missing '+name)
    check((RUN/'Private'/'RaidNetwork.cpp').is_file(), 'Missing raid network')
    check('DreamTown::Invade(' not in code and 'ResolveRaid(' not in code,
          'Obsolete instant settlement still wired to game mode')
    network=read(RUN/'Private/RaidNetwork.cpp')+read(RUN/'Private/TownNetwork.cpp')
    for call in ('Begin','Deploy','Rally','Bot','Step','Settle'):
        check('DreamRaid::'+call+'(' in network,'Missing host invasion call '+call)
    for test in ('LiveInvasion','PlotAlignment'):
        check('TheSimpsonsUE5.Towns.'+test in code,'Missing Unreal test '+test)
    defaults=read(ROOT/'Config/DefaultGame.ini')
    check(plugin['VersionName']=='0.5.0' and re.search(r'^ProjectVersion=0\.5\.0$',defaults,re.M),
          'Project and plugin must both report the planet release')
    for k,v in dict(ServerAddress='127.0.0.1',Port='7779',PlayerLimit='100',BotCount='1000',AutosaveSeconds='3600',ReturnToTownSeconds='10').items():
        check(re.search('^'+k+'='+re.escape(v)+'$',defaults,re.M),'Missing default '+k)
    settings=read(RUN/'Public/DreamSettings.h')
    for k,v in dict(PlanetClaimLimit='5',PlanetProtectionSeconds='180',PlanetBotSeconds='2').items():
        check(re.search('^'+k+'='+v+'$',defaults,re.M),'Missing planet default '+k)
        check(re.search(r'UPROPERTY\(Config,\s*EditAnywhere,\s*Category="Planet"[^\n]*\n'
                        r'\s*int32\s+'+k+r'\s*=\s*'+v+';',settings),'Missing planet setting '+k)
    for k,v in dict(bEnableTownRaids='True',bBotsMayInvadePlayers='True',InvasionRP='20',InvasionSeconds='100',
                    BotInvasionSeconds='8',BotManagementSeconds='12',BotGraceSeconds='300',
                    RepeatRaidSeconds='300').items():
        check(re.search('^'+k+'='+v+'$',defaults,re.M),'Missing town default '+k)
        check(re.search(r'UPROPERTY\(Config,\s*EditAnywhere,\s*Category="Neighbourhood"[^\n]*\n'
                        r'\s*(?:bool|int32)\s+'+k+r'\s*=\s*'+v.lower()+';',settings),
              'Missing or inconsistent neighbourhood setting '+k)
    login=read(RUN/'Private/DreamHost.cpp')
    check('DoesPackageExist' not in login and 'Run Simpsons Setup' not in login,
          'Login cannot depend on loose files or editor setup prompts')
    for level in ('MainMenu','DreamWorld'):
        path='/Game/Simpsons/Maps/'+level
        check(path in login and path in pkg and '+MapsToCook=(FilePath="'+path+'")' in defaults,
              'Shipping map not included in project and packager '+level)
    probe=read(RUN/'Private/DreamPackageCheck.cpp')
    verifier=read(ROOT/'VerifyPackagedGame.cmd')
    for marker in ('SIMPSONS_PACKAGE_TEST_ID','SimpsonsUE5-'):
        check(marker in probe and marker in verifier,'Verification ID mismatch '+marker)
    check('VerifyPackagedGame.cmd" /noPause' in pkg and 'goto packageCheckFailed' in pkg,
          'Packaging must verify the archived executable')
    check('PASS MainMenu DreamWorld Register Save Reload Login Town' in verifier and
          'MainMenu DreamWorld Register Save Reload Login Town' in accounts,
          'Missing packaged login report')
    check('SimpsonAccounts_A' in accounts and 'SimpsonAccounts_B' in accounts and
          'SimpsonsBuildCheck_' in accounts and 'OpenSlots(Host,Group)' in accounts,
          'Live and verification save slots must be separate')
    check('DirectoriesToAlwaysCook=(Path="/Game/Simpsons")' in defaults, 'Missing cook path')
    names={}
    for d,ext in [('ArtSource','png'),('AudioSource','wav')]:
        paths=sorted((ROOT/d).rglob('*.'+ext))
        names[d]={f.stem for f in paths}
        check(len({f.stem.lower() for f in paths})==len(paths),'Duplicate package '+d)
        check(all(re.fullmatch('[A-Za-z0-9_]+',f.stem) for f in paths),'Unsafe asset name '+d)
    art=names['ArtSource']
    manifest=json.loads(read(ROOT/'ArtSource/ArtManifest.json'))
    town=json.loads(read(ROOT/'ArtSource/TownManifest.json'))
    check(set(town['assets'])=={'TownBuildings','TownSky'}, 'Expected a town atlas and a backdrop')
    check(not set(manifest['assets']).intersection(town['assets']),'Mixed source and generated manifests')
    world=json.loads(read(ROOT/'ArtSource/WorldMapManifest.json'))
    check(set(world['assets'])=={'DreamAtlas'} and len(set(world['landmarks']))==9,'Map needs nine destinations')
    check((RUN/'Private/WorldMapUI.h').is_file(),'Missing world map interface')
    ui=read(RUN/'Private/DreamUI.cpp')
    atlas=read(RUN/'Private/WorldMapUI.cpp')
    check('MakeWorldMapUI(Owner.Get())' in ui and 'LevelPanel()' not in ui,'Old selector still active')
    check('HandleWorldMapInput(this)' in read(RUN/'Private/DreamHost.cpp'),'Map controls are disconnected')
    check('DreamAtlas' in atlas and 'BotCounts' in atlas and 'bReplayAllowed' in atlas,'World map sources')
    check('TheSimpsonsUE5.WorldMap.Layout' in atlas,'World map UE test missing')
    planet=json.loads(read(ROOT/'ArtSource/PlanetManifest.json'))
    check(set(planet['assets'])=={'PlanetSky','PlanetIcons'},'Missing planet art')
    check('MakePlanetUI(' in ui and 'MakePlanetBoard(' in read(RUN/'Private/PlanetUI.cpp') and
          'OpenPlanet()' in atlas and 'OpenPlanet()' in read(RUN/'Private/TownUI.cpp'),'Planet entry points')
    for test in ('Board','Ledger'):
        check('TheSimpsonsUE5.Planet.'+test in code,'Missing planet automation '+test)
    for path,call in [('DreamHost','TickPlanetInput(Dt)'),('DreamServer','RegisterPlanet(S)'),
                      ('DreamServer','LoadPlanet()'),('DreamSaves','SavePlanet()'),('TownNetwork','TickPlanet(Seconds)'),
                      ('TownNetwork','BotCapture('),('TownNetwork','FinishCapture('),('PlanetBattle','DreamRaid::BeginCapture(')]:
        check(call in read(RUN/('Private/'+path+'.cpp')),path+' is missing '+call)
    rows={**manifest['assets'],**town['assets'],**world['assets'],**planet['assets']}
    check(art==set(rows),'Manifests do not cover the PNG set')
    hashes=set()
    for name,row in rows.items():
        path=ROOT/'ArtSource'/(name+'.png')
        if name in town['assets'] or name in world['assets'] or name in planet['assets']:
            check(sha256(path.read_bytes()).hexdigest()==row['sha256'],'File hash mismatch for '+name)
        with Image.open(path) as im:
            digest=sha256(im.tobytes()).hexdigest()
            check([im.width,im.height,im.mode,digest]==[row['width'],row['height'],row['mode'],row['pixel_sha256']],name)
            hashes.add(digest)
    with Image.open(ROOT/'ArtSource/PlanetIcons.png') as sheet:
        source=read(RUN/'Private/PlanetArt.h')
        rules=read(RUN/'Public/DreamPlanet.h')
        rects=[list(map(int,a)) for a in re.findall(r'\{\s*(\d+)\s*,\s*(\d+)\s*,\s*(\d+)\s*,\s*(\d+)\s*\}',source)]
        check(rects==[r['xyxy'] for r in planet['regions']],'Runtime planet UVs differ from manifest')
        check([r['kind'] for r in planet['regions']]==list(range(1,10)),'Planet atlas must have nine sprites')
        for item in planet['regions']:
            k=item['kind']
            if k<=6:
                check('"'+item['name']+'"' in rules,'Outpost name mismatch '+str(k))
            x,y,r,b=item['xyxy']
            check(0<=x<r<=sheet.width and 0<=y<b<=sheet.height,'Planet UV bounds '+str(k))
            a=sheet.getchannel('A').crop((x,y,r,b))
            hist=a.histogram()
            check(min(sum(hist[:16]),sum(hist[240:]))>a.width*a.height//16,'Planet icon coverage '+str(k))
    with Image.open(ROOT/'ArtSource/TownBuildings.png') as sheet:
        check(sheet.mode=='RGBA' and sheet.width==sheet.height,'Expected square RGBA sprite atlas')
        alpha=sheet.getchannel('A')
        source=read(RUN/'Private/TownArt.h')
        rects=[list(map(int,a)) for a in re.findall(r'\{\s*(\d+)\s*,\s*(\d+)\s*,\s*(\d+)\s*,\s*(\d+)\s*\}',source)]
        check(rects==[r['xyxy'] for r in town['regions']], 'Runtime UVs differ from town manifest')
        check([r['kind'] for r in town['regions']]==list(range(1,10)), 'Town atlas must map all nine buildings')
        for k,(x,y,right,bottom) in enumerate(rects,1):
            check(0<=x<right<=sheet.width and 0<=y<bottom<=sheet.height,'Bad atlas rectangle '+str(k))
            a=alpha.crop((x,y,right,bottom))
            hist=a.histogram()
            area=a.width*a.height
            check(sum(hist[:16])>area//10 and sum(hist[240:])>area//5,
                  'Missing sprite or transparency in atlas slot '+str(k))
            edges=(a.crop((0,0,a.width,1)),a.crop((0,0,1,a.height)),
                   a.crop((0,a.height-1,a.width,a.height)),a.crop((a.width-1,0,a.width,a.height)))
            check(max(edge.getextrema()[1] for edge in edges)<64, 'Clipped building '+str(k))
    for src in ('TownUI.h','TownUI.cpp','TownMap.h','TownMap.cpp','TownArt.h'):
        check((RUN/'Private'/src).is_file(),'Missing town UI source '+src)
    for src in ('RaidUI.h','RaidUI.cpp','RaidBoard.h','RaidBoard.cpp'):
        check((RUN/'Private'/src).is_file(),'Missing raid presentation source '+src)
    check('MakeRaidUI(' in ui and 'MakeRaidBoard(' in read(RUN/'Private/RaidUI.cpp'),
          'Live raid view or board is not mounted')
    check('TickRaids(Dt)' in read(RUN/'Private/DreamServer.cpp'), 'Host raid clock is not connected')
    check('MakeTownUI(' in ui,'Town overlay is not mounted')
    check('MakeTownMap(' in read(RUN/'Private/TownUI.cpp'),'Town map is not mounted')
    for src in ('TownMap.cpp','TownUI.cpp','RaidUI.cpp','RaidBoard.cpp','PlanetBoard.cpp'):
        for sprite in re.findall(r'\.Load\(TEXT\("([a-zA-Z0-9_]+)"\)\)',read(RUN/'Private'/src)):
            check(sprite in art,'Missing town character or prop '+sprite)
    check('LoadTown(' in code and 'StoreTown(' in code,'Missing player town persistence')
    for s in 'White Title Bedroom Family Homework Logo Life Page HUD Street Bartman City Tower Blood Temple Temple2 Itchy Itchy2 Door Shadow'.split():
        check(s in art, 'Missing artwork '+s)
    for group,n in dict(BartRun=8,BartzillaRun=4,HeroBartRun=4,TowerBartRun=4,BloodBartRun=4,TempleBartRun=4,ItchyBartRun=4,PageFlutter=8).items():
        for i in range(n):
            check(group+str(i) in art,'Missing frame '+group+str(i))
    for cue in re.findall(r'TEXT\("((?:Sfx|Music)_B\d\d_\d\d)"\)',code):
        check(cue in names['AudioSource'],'Missing sound '+cue)
    subprocess.run([sys.executable,'-B',str(ROOT/'Tools/Audio/check_audio.py')],check=True)
    print('Verified %d PNGs (%d distinct pixel hashes), %d RPC pairs, module layout, startup defaults and cook directory.'%(len(art),len(hashes),len(rpcs)))
    print('This offline check does not compile or launch Unreal Engine.')
if __name__=='__main__':
    verify()
