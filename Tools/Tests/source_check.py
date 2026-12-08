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
    for name in ('TownBuildings','TownSky','DreamAtlas','PlanetSky','PlanetIcons','Krustyland','MidwayIcons','AdventureProps'):
        check('/Game/Simpsons/Art/'+name in editor and 'Art\\'+name+'.uasset' in pkg,'Setup requires '+name)
    for test in ('Simpsons.Setup.ImportedContent','TheSimpsonsUE5.Accounts.Credentials','TheSimpsonsUE5.Towns.BotData','TheSimpsonsUE5.WorldMap.Layout',
                 'TheSimpsonsUE5.Towns.LiveInvasion','TheSimpsonsUE5.Towns.PlotAlignment','TheSimpsonsUE5.Invasions.Board',
                 'TheSimpsonsUE5.Planet.Board','TheSimpsonsUE5.Planet.Ledger','TheSimpsonsUE5.Midway.Board','TheSimpsonsUE5.Today.Board','TheSimpsonsUE5.NXT.Menu','TheSimpsonsUE5.Family.RoadTrip','TheSimpsonsUE5.Quests.Board','TheSimpsonsUE5.Shop.Board','TheSimpsonsUE5.Quests.Rewards','TheSimpsonsUE5.AfterDark.Board'):
        check(pkg.count(test)==2,'Test run or result check missing for '+test)
    for runner in ('verify-portable.sh','sim-test.cmd'):
        script=read(ROOT/'Tools/Tests'/runner).replace('\\','/')
        for test in ('night_sim_test','night_wire_test','night_awards_test','night_board_test','night_host_test'):
            ext='.py' if test=='night_host_test' else '.cpp'
            check((ROOT/'Tools/Tests'/(test+ext)).is_file(),'Missing test source '+test+ext)
            check(test in script,runner+' is missing '+test)
        for group in ('NightScore','NightArt'):
            check((ROOT/'Tools'/group/'check.py').is_file() and '../'+group+'/check.py' in script,
                  runner+' is missing the '+group+' check')
    for h in (GAME/'Source').rglob('*.h'):
        if re.search(r'U(CLASS|STRUCT)\(',read(h)):
            includes=re.findall(r'^#include "([^"]+)"',read(h),re.M)
            check(includes[-1]==h.stem+'.generated.h',str(h)+' generated include order')
    raw=read(RUN/'Public/DreamHost.h')
    rpcs=re.findall(r'UFUNCTION\((?:Server|Client),\s*(?:Unreliable|Reliable)\)\s*void\s+(\w+)',raw)
    code='\n'.join(read(f) for f in (RUN/'Private').glob('*.cpp'))
    # UE 5.8 SWidget owns Tag. MSVC rejects shadowing it in either board.
    for board in ('PlanetBoard.cpp','RaidBoard.cpp','MidwayUI.cpp'):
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
        ServerStartStory ServerShop
        ServerFamily ServerFamilyInput ServerFamilyPulse ClientFamilyState ClientFamilyFrame
        ServerMidway ClientMidwayState ClientMidwayFrame ClientMidwayLeaders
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
                                ('ClientRaidEnd','Client','Reliable'),
                                ('ServerMidway','Server','Reliable'),
                                ('ServerFamily','Server','Reliable'),
                                ('ServerStartStory','Server','Reliable'),
                                ('ServerShop','Server','Reliable'),
                                ('ServerFamilyInput','Server','Reliable'),
                                ('ServerFamilyPulse','Server','Unreliable'),
                                ('ClientFamilyFrame','Client','Unreliable'),
                                ('ClientFamilyState','Client','Reliable'),
                                ('ClientMidwayFrame','Client','Unreliable'),
                                ('ClientMidwayState','Client','Reliable'),
                                ('ClientMidwayLeaders','Client','Reliable')]:
        check(re.search(r'UFUNCTION\('+direction+r',\s*'+kind+r'\)\s*void\s+'+name+r'\(', raw),
              'Incorrect gameplay RPC transport for '+name)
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
    check(plugin['Version']==13 and plugin['VersionName']=='0.13.0' and
          re.search(r'^ProjectVersion=0\.13\.0$',defaults,re.M) and
          'NXT   /   0.13.0' in read(RUN/'Private/NxtMenuDraw.h'),
          'Project and plugin must both report the NXT release')
    for k,v in dict(ServerAddress='127.0.0.1',Port='7779',PlayerLimit='100',BotCount='1000',AutosaveSeconds='3600',ReturnToTownSeconds='10').items():
        check(re.search('^'+k+'='+re.escape(v)+'$',defaults,re.M),'Missing default '+k)
    settings=read(RUN/'Public/DreamSettings.h')
    for key,value in dict(bEnableAfterDark='True',NightBotBatch='2',NightBotSeconds='5',NightSnapshotHz='12').items():
        check(re.search('^'+key+'='+value+'$',defaults,re.M),'Missing After Dark default '+key)
        check(re.search(r'UPROPERTY\(Config,\s*EditAnywhere,\s*Category="Springfield After Dark"[^\n]*\n'
                        r'\s*(?:bool|int32)\s+'+key+r'\s*=\s*'+value.lower()+';',settings),
              'Missing or inconsistent After Dark setting '+key)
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
    midway=json.loads(read(ROOT/'ArtSource/MidwayManifest.json'))
    check(set(midway['assets'])=={'MidwayIcons','AdventureProps','Krustyland'},'Missing Krustyland art')
    check('MakeMidwayUI(Owner.Get())' in ui and 'OpenMidway()' in read(RUN/'Private/TownUI.cpp'),
          'Krustyland is not connected to town')
    for hook in ('TickMidway(Dt)','BotMidway(Now)','TickMidwayInput()', 'DreamTown::ClearMidway(Public)',
                 'TheSimpsonsUE5.Midway.Board','DreamTown::MidwayFinish(', 'DreamTown::MidwayBotShop('):
        check(hook in code,'Missing Krustyland hookup '+hook)
    for key,value in dict(bEnableMidway='True',MidwayBotBatch='4',MidwayBotSeconds='3',MidwaySnapshotHz='10').items():
        check(re.search('^'+key+'='+value+'$',defaults,re.M),'Missing Krustyland default '+key)
        check(re.search(r'Category="Krustyland"[^\n]*\n\s*(?:bool|int32)\s+'+key+r'\s*=\s*'+value.lower()+';',settings),'Missing Krustyland setting '+key)
    for name,header in [('MidwayIcons','MidwayArt'),('AdventureProps','AdventureUV')]:
        source=read(RUN/'Private'/(header+'.h'))
        rects=[list(map(int,r)) for r in re.findall(r'\{(\d+),(\d+),(\d+),(\d+)\}',source)]
        check(len(rects)==9 and rects==[row['xyxy'] for row in midway['regions'][name]],'Incorrect UV list '+name)
        with Image.open(ROOT/'ArtSource'/(name+'.png')) as im:
            alpha=im.getchannel('A')
            for i,box in enumerate(rects):
                x,y,r,b=box
                check(0<=x<r<=im.width and 0<=y<b<=im.height,'Invalid bounds '+name)
                check(all(r<=a or c<=x or b<=d or f<=y for a,d,c,f in rects[:i]),'UV overlap '+name)
                check(alpha.crop(box).getextrema()==(0,255),'Blank or opaque sprite '+name)
                alpha.paste(0,box)
            check(alpha.getextrema()[1]<16,'Sprite pixels outside UVs in '+name)
    hd=json.loads(read(ROOT/'ArtSource/RemasterManifest.json'))['assets']
    catalog=re.findall(r'"(HD_[a-zA-Z0-9_]+)"',read(RUN/'Public/DreamScenery.h'))
    check(len(catalog)==len(set(catalog))==17 and set(catalog)==set(hd),'Scenery catalog mismatch')
    check('bRemasteredBackgrounds=True' in defaults and 'bool bRemasteredBackgrounds = true;' in settings,
          'Missing remastered background switch')
    stage=read(RUN/'Private/DreamStage.cpp')
    for subject in (stage,atlas):
        check('bRemasteredBackgrounds' in subject and 'DreamBackdrop::Name(' in subject, 'Missing backdrop hookup')
    check('DreamBackdrop::Frame(' in stage and 'DreamScenery::Plates' in editor and
          'Name.StartsWith(TEXT("HD_"))' in editor,'Missing runtime or import hook')
    for name in catalog:
        check('Art\\'+name+'.uasset' in pkg, 'Packager does not require '+name)
        with Image.open(ROOT/'ArtSource'/(name+'.png')) as scene:
            check(min(scene.size)>=700 and max(scene.size)>=1100 and scene.mode in ('RGB','RGBA'),name)
            if name in ('HD_JadeBlock','HD_BasaltBlock'):
                check(scene.size==(1254,1254) and scene.mode=='RGBA' and scene.getchannel('A').getextrema()==(0,255),
                      name+' needs an alpha mask')
            else:
                check('A' not in scene.getbands() or scene.getchannel('A').getextrema()==(255,255),name+' has holes')
            if name=='HD_Tower': check(scene.height>2*scene.width,'Incorrect vertical tower art')
            if name in (catalog[0],catalog[1],catalog[2],catalog[5],catalog[6]):
                check(scene.width>scene.height*1.5,'Expected landscape art '+name)
    dims=[tuple(map(int,r)) for r in re.findall(r'\{(\d+),(\d+)\}',read(ROOT/'Tools/Tests/backdrop_test.cpp').split('std::set<')[0])]
    check(dims==[(hd[n]['width'],hd[n]['height']) for n in catalog[:15]],'Camera tests need current image sizes')
    check(len({row['pixel_sha256'] for row in hd.values()})==len(hd),'Duplicate scenery artwork')
    nxt=json.loads(read(ROOT/'ArtSource/NxtManifest.json'))['assets']
    check(set(nxt)=={'NXT_Springfield','NXT_Logo','NXT_Channel6'},'Missing NXT artwork')
    for stem in list(nxt)+['NXT_Menu','NXT_Switch','NXT_Welcome','NXT_Confirm']:
        check('/'+stem+'"' in editor and stem+'.uasset' in pkg,'Missing NXT import or package check '+stem)
    check('The Simpsons NXT' in defaults and plugin['FriendlyName']=='The Simpsons NXT','Display name mismatch')
    check('MakeNxtMenu(InOwner)' in ui and 'PC->Connect(I==Host,bCreate,Name,Secret)' in code,
          'NXT sign-in path missing')
    check('MakeTodayUI(' in code and 'EKeys::N)' in login and 'TheSimpsonsUE5.Today.Board' in code,'Channel 6 not mounted')
    check('NxtSound::Loop(' in editor and 'NxtSound::Theme(' in login and 'NxtSound::Resolve(' in login,'Audio routing missing')
    with Image.open(ROOT/'ArtSource/NXT_Logo.png') as logo:
        check(logo.mode=='RGBA' and logo.getchannel('A').getextrema()==(0,255),'Menu logo needs transparency')
    family=json.loads(read(ROOT/'ArtSource/FamilyManifest.json'))['assets']
    expected_trip={'Trip_Bart','Trip_Homer','Trip_Marge','Trip_Lisa','Trip_Maggie','Trip_Gear','Trip_Landmarks','Trip_School','Trip_Monorail','Trip_Plant','Trip_Pier','Trip_Gorge','Trip_School2','Trip_Monorail2','Trip_Plant2','Trip_Pier2','Trip_Gorge2'}
    check(set(family)==expected_trip,'Unexpected set of Road Trip assets')
    for stem in sorted(family):
        check('/'+stem+'"' in editor and stem+'.uasset' in pkg,'Missing Road Trip import or packaging check '+stem)
    for stem,meta in family.items():
        scene=stem.startswith(('Trip_School','Trip_Monorail','Trip_Plant','Trip_Pier','Trip_Gorge'))
        size=(1983,793) if scene else (1536,1024) if stem=='Trip_Landmarks' else (1254,1254) if stem=='Trip_Gear' else (1536,1152)
        check((meta['width'],meta['height'])==size,'Trip atlas or panorama geometry '+stem)
        if not scene: check(meta['mode']=='RGBA','Missing transparency '+stem)
    for key,value in dict(bEnableFamilyTrip='True', FamilyBotCount='20', FamilySnapshotHz='12').items():
        check(key+'='+value in defaults and key+' = '+value.lower()+';' in settings,'Family default '+key)
    check('MakeFamilyUI(Owner.Get())' in ui and 'OpenFamily()' in read(RUN/'Private/TownUI.cpp'),'Road Trip launch')
    check('TheSimpsonsUE5.Family.RoadTrip' in code and 'DreamTown::FamilyFinish(' in read(RUN/'Private/FamilyNetwork.cpp'),'Road Trip progression')
    check('DreamTown::ClearFamily(Public)' in read(RUN/'Private/TownNetwork.cpp'),'Scout records')
    stories=json.loads(read(ROOT/'ArtSource/StoriesManifest.json'))['assets']
    check(set(stories)=={'Quest_1','Quest_2','Quest_3','Quest_4','Quest_5','Quest_Clues','Shop_Decor'},'Springfield Stories illustration set')
    for stem,meta in stories.items():
        check('/'+stem+'"' in editor and stem+'.uasset' in pkg,'Missing story import or packaging check '+stem)
        if stem[-1].isdigit():
            check((meta['width'],meta['height'])==(1983,793),'Story panorama dimensions '+stem)
        else: check(meta['mode']=='RGBA','Story icon transparency '+stem)
    for hook in ('MakeQuestUI(', 'MakeShopUI(', 'DreamTown::ClearQuests(Public)', 'DreamTown::StoryPoints(', 'DreamTown::StoryPark('):
        check(hook in code,'Missing Springfield Stories integration '+hook)
    for test in ('TheSimpsonsUE5.Quests.Board','TheSimpsonsUE5.Shop.Board','TheSimpsonsUE5.Quests.Rewards','TheSimpsonsUE5.AfterDark.Board'):
        check(code.count('"'+test+'"')==1, 'Missing or duplicate UE test '+test)
    check('MakeNightUI(Owner.Get())' in ui and 'OpenNight()' in read(RUN/'Private/TownUI.cpp') and
          'EKeys::Y)' in login and 'OpenNight()' in login,'Missing After Dark entry point')
    for hook in ('TickNightInput();', 'BotNight(Now)', 'StepNight(S,', 'DreamTown::ClearNight(Public)',
                 'DreamTown::NightFinish(S.Town,', 'NightWire::Decode('):
        check(hook in code,'Missing After Dark integration '+hook)
    for header in ('NightAwards.inl','NightSim.h','NightWire.h'):
        check((RUN/'Public'/header).is_file(),'Missing After Dark rules '+header)
    night_manifest=json.loads(read(ROOT/'ArtSource/NightManifest.json'))
    check(night_manifest['version']=='0.12.0','After Dark artwork version mismatch')
    night=night_manifest['assets']
    imported={name:(int(w),int(h)) for name,w,h in re.findall(
        r'\{TEXT\("(Night_\w+)"\),\s*(\d+),\s*(\d+)\}',editor)}
    check(imported=={name:(meta['width'],meta['height']) for name,meta in night.items()},
          'After Dark editor and source texture dimensions disagree')
    check(set(night)=={'Night_Icons','Night_Plow','Night_Sky','Night_Space'},'After Dark art set')
    soundtrack=json.loads(read(ROOT/'Tools/NightScore/manifest.json'))['files']
    cues={Path(row['file']).stem for row in soundtrack}
    check(len(soundtrack)==8 and cues=={name for name in names['AudioSource'] if name.startswith('Night_')},
          'After Dark soundtrack is incomplete')
    for group,stems in [('Art',night),('Audio',cues)]:
        for stem in stems:
            check('/Game/Simpsons/'+group+'/'+stem+'"' in editor and group+'\\'+stem+'.uasset' in pkg,
                  'Missing After Dark import or packaging check '+stem)
    canvas=read(RUN/'Private/NightCanvas.h')
    check(set(re.findall(r'"(Night_\w+)"',canvas))==set(night),'After Dark renderer textures')
    scenes=set()
    for stem in night:
        with Image.open(ROOT/'ArtSource'/(stem+'.png')) as im:
            if stem=='Night_Icons':
                check(im.size==(2048,1280) and im.mode=='RGBA','After Dark icon atlas geometry')
                alpha=im.getchannel('A')
                for idx in range(40):
                    x,y=idx%8*256,idx//8*256
                    tile=alpha.crop((x,y,x+256,y+256))
                    bounds=tile.getbbox()
                    check(bounds and tile.getextrema()==(0,255) and min(bounds[:2])>=2 and max(bounds[2:])<=254,
                          'Empty or clipped After Dark icon '+str(idx))
            else:
                check(im.size==(1254,1254) and im.mode=='RGB','After Dark scene geometry '+stem)
                for y in (0,627):
                    scene=im.crop((0,y,1254,y+627))
                    digest=sha256(scene.tobytes()).hexdigest()
                    check(digest not in scenes and any(lo!=hi for lo,hi in scene.getextrema()),
                          'Blank or repeated After Dark scene '+stem)
                    scenes.add(digest)
    crew_manifest=json.loads(read(ROOT/'ArtSource/CrewManifest.json'))
    check(crew_manifest['version']==plugin['VersionName'],'Block Party art version mismatch')
    crew=crew_manifest['assets']
    check(set(crew)=={'Crew_Green','Crew_Cast'},'Incomplete Block Party artwork')
    for stem,entry in crew.items():
        check('/Game/Simpsons/Art/'+stem+'"' in editor and 'Art\\'+stem+'.uasset' in pkg and
              ('{TEXT("%s"),%d,%d}'%(stem,entry['width'],entry['height'])) in editor,
              'Missing Block Party texture or editor dimensions '+stem)
    for hook in ('MakeCrewGuideUI(', 'DreamTown::LandItem', 'DreamTown::RetireOp', 'ShowCrewGuide(true)'):
        check(hook in code,'Missing Block Party integration '+hook)
    rows={**crew,**night,**stories,**family,**nxt,**manifest['assets'],**town['assets'],**world['assets'],**planet['assets'],**midway['assets'],**hd}
    check(art==set(rows),'Manifests do not cover the PNG set')
    hashes=set()
    for name,row in rows.items():
        path=ROOT/'ArtSource'/(name+'.png')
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
    town_ui=read(RUN/'Private/TownUI.cpp')
    face_enum=re.search(r'enum EFace : int32 \{([^}]+)\}',town_ui)
    check(face_enum is not None,'Missing town button styles')
    styles={item.strip() for item in face_enum[1].split(',')}
    for style in re.findall(r'^\s*([A-Za-z]+),64,\[this\]',town_ui,re.M):
        check(style in styles and 'Faces['+style+']=Face(' in town_ui,'Invalid town button style '+style)
    check('MakeTownUI(' in ui,'Town overlay is not mounted')
    check('MakeTownMap(' in read(RUN/'Private/TownUI.cpp'),'Town map is not mounted')
    for src in ('TownMap.cpp','TownUI.cpp','RaidUI.cpp','RaidBoard.cpp','PlanetBoard.cpp','MidwayUI.cpp'):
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
    subprocess.run([sys.executable,'-B',str(ROOT/'Tools/Audio/check_broadcast.py')],check=True)
    for name in ('TheSimpsonsUE5.NXT.Menu', 'TheSimpsonsUE5.Today.Board'):
        check(code.count('"'+name+'"')==1, 'Unregistered NXT automation test '+name)
    print('Verified %d PNGs (%d distinct pixel hashes), %d RPC pairs, module layout, startup defaults and cook directory.'%(len(art),len(hashes),len(rpcs)))
    print('This offline check does not compile or launch Unreal Engine.')
if __name__=='__main__':
    verify()
