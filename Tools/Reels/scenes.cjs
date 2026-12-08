// Story cutaways, compact camera views and collectible frame compositions.
// Run after the cast renderers. Needs Node and Inkscape. No cartridge assets.
const fs=require('node:fs'), path=require('node:path'), {spawnSync}=require('node:child_process');
const pose=require('../FamilyCast/render.cjs');
const root=path.resolve(__dirname,'../../ArtSource');
let xml,w,h;
function start(width=1024,height=896) {
 w=width;h=height;
 xml='<svg xmlns="http://www.w3.org/2000/svg" xmlns:xlink="http://www.w3.org/1999/xlink" width="'+w+'" height="'+h+'" viewBox="0 0 '+w+' '+h+'" stroke-linecap="round" stroke-linejoin="round"><defs><linearGradient id="shade" x2="0" y2="1"><stop stop-color="#170e44" stop-opacity=".05"/><stop offset="1" stop-color="#191044" stop-opacity=".64"/></linearGradient><radialGradient id="glow"><stop stop-color="#fff7bd" stop-opacity=".93"/><stop offset="1" stop-color="#fff795" stop-opacity="0"/></radialGradient></defs>';
}
function finish(name) {
 const p=spawnSync('inkscape',['--pipe','--export-filename='+path.join(root,name+'.png'),'--export-background-opacity=1'],{input:xml+'</svg>',encoding:'utf8'});
 if(p.error||p.status) throw Error(p.error||p.stderr);
 console.log(name,w,h);
}
function art(n,x,y,width,height,align='xMidYMid meet',turn=0,flip=false){
 const file=path.join(root,n+'.png');
 if(!fs.existsSync(file))throw Error(n+' missing');
 const b=fs.readFileSync(file).toString('base64');
 xml+='<g transform="translate('+x+' '+y+') rotate('+turn+') scale('+(flip?-1:1)+' 1)"><image x="'+(-width/2)+'" y="'+(-height/2)+'" width="'+width+'" height="'+height+'" preserveAspectRatio="'+align+'" xlink:href="data:image/png;base64,'+b+'"/></g>';
}
const fit='xMidYMid meet';
function back(n,a='xMidYMid slice'){art(n,w/2,h/2,w,h,a)}
function rect(fill,opacity=1){xml+='<rect width="100%" height="100%" opacity="'+opacity+'" fill="'+fill+'"/>'}
function glow(x,y,r){xml+='<circle cx="'+x+'" cy="'+y+'" r="'+r+'" fill="url(#glow)"/>'}
function star(x,y,s,c='#ffeb63',a=0){
 xml+='<g transform="translate('+x+' '+y+') rotate('+a+') scale('+s/36+')"><path d="M0 -40Q4 -5 29 -2Q5 4 0 40Q-3 3 -29 0Q-4 -5 0 -40Z" fill="'+c+'" stroke="#381937" stroke-width="3"/><circle r="5" fill="white"/></g>'
}
function actor(h,x,y,height,turn=0,flip=false,frame=0){
 const k=height/160;
 xml+='<g transform="translate('+x+' '+y+') rotate('+turn+') scale('+(flip?-k:k)+' '+k+') translate(-96 -173)">'+pose(h,frame)+'</g>';
}
function oval(x,y,rx,ry,col='#29112b',a=.3){
 xml+='<ellipse cx="'+x+'" cy="'+y+'" rx="'+rx+'" ry="'+ry+'" fill="'+col+'" opacity="'+a+'"/>';
}
function confetti(seed=3){
 for(let i=0;i<46;i++){
 const x=(i*397+seed*31)%w,y=(i*311+seed*79)%(h*.67);
 if(x>200&&x<w-170&&y>150)continue;
 const c=['#ff5d76','#ffeb30','#6bdcff','#6afaab','#f7fdff'][i%5];
 xml+='<path transform="translate('+x+' '+y+') rotate('+i*41+')" d="M0 0 q12 8 9 24 l-10 2 q2 -16 -8 -21z" stroke="#332038" stroke-width="2.2" fill="'+c+'"/>'
 }
}
const names=['Street','Bartman','City','Tower','Blood','Temple','Temple2','Itchy','Itchy2'];
if(process.argv[2]!=='--cards'){
 // A separate 8:7 frame for each non-scrolling presentation and legacy preview.
 for(let i=0;i<9;i++){
  start(832,728);back('HD_'+names[i],i===3?'xMidYMax slice':'xMidYMid slice');finish(names[i]);
 }
 fs.copyFileSync(path.join(root,'NXT_Logo.png'),path.join(root,'Logo.png'));
 start();back('HD_Itchy2_C');rect('#ffbe43',.06);
 for(let [x,y,r] of [[186,736,122],[827,720,134],[328,808,94],[715,827,99],[547,808,97]])oval(x,y,r,17);
 actor(1,175,742,524,-3);actor(2,838,734,610,2,true);
 actor(0,540,808,411,-3,false,10);
 actor(3,325,808,363,-4);actor(4,715,823,262,4,true);
 art('Paper',547,269,262,216,fit,12);
 glow(514,239,174); art('Page',537,245,250,205,fit,-9);
 confetti(17);
 for(let [x,y,r] of [[402,194,36],[655,289,24],[650,114,31],[373,343,27],[184,109,34]])star(x,y,r);
 finish('Family');
 start();back('Bedroom');rect('url(#shade)');rect('#3a1260',.22);
 glow(675,414,471);
 art('Paper',662,436,642,600,fit,15);
 art('Page',642,398,647,551,fit,-11);
 actor(0,204,998,812,-7,false,10);
 for(let [x,y,s] of [[326,143,42],[390,102,20],[520,695,39],[795,96,27],[936,510,41],[847,619,28],[171,190,40],[63,489,32]])star(x,y,s);
 finish('Homework');
 start();back('HD_Itchy_B');rect('#101647',.68);rect('url(#shade)');
 for(let i=0;i<44;i++)oval((i*177)%1023,(i*71)%577,2+i%4,2+i%4,'#b6eeff',.72);
 glow(538,364,350);art('PageFlutter4',538,352,342,266,fit,-13);
 actor(0,209,970,560,-8);art('BlueZ',316,416,76,77,fit,9);art('BlueZ',371,335,107,107,fit,-8);
 for(let [x,y,r] of [[718,279,36],[486,168,26],[374,499,31],[709,475,22],[190,199,31]])star(x,y,r);
 finish('Night');
 start(); back('HD_Bartman');rect('url(#shade)');rect('#1f0c46',.47);
 glow(512,497,462);
 for(let i=0;i<44;i++)star((i*149)%1024,(i*227)%899,6+i%13,'#fff9c0');
 art('BartzillaRun3',823,681,346,573,fit,6,true);
 art('HeroBartRun1',155,414,331,240,fit,-19);
 art('Airship',871,247,211,246,fit,14);
 art('PageFlutter1',162,731,244,169,fit,-25);
 actor(0,443,859,536,8,true,10);
 art('Logo',484,147,585,258,fit,-5);
 finish('Title');
}
if(process.argv[2]==='--plates')process.exit(0);
// Each illustration is a reward unlocked by the first clear of its own adventure.
const lineup=[
 [['BartRun2',289,262,303,431,-8],['Mailbox',741,320,203,283,6],['PageFlutter4',525,132,212,146,19],['BlueZ',110,138,89,90,-23]],
 [['HeroBartRun2',270,252,468,332,-7],['Burns',728,171,338,237,7],['Twins',731,372,252,185,-4]],
 [['BartzillaRun0',282,292,426,574,-4],['Plane',681,115,320,156,12,1],['Radar',688,344,368,257,0]],
 [['TowerBartRun1',256,253,280,436,9],['Boss',662,210,469,412,2],['Debris',464,353,97,111,-28]],
 [['BloodBartRun3',296,261,511,330,-8],['Virus',741,219,315,319,11],['Shield',546,104,124,124,-5],['Germ',611,373,132,125,12]],
 [['TempleBartRun2',299,264,291,444,-8],['Egg',565,289,166,231,17],['Imp',774,248,225,253,8]],
 [['TempleBartRun1',344,267,330,458,5],['Imp',726,229,313,301,15],['PageFlutter0',557,129,167,145,-14]],
 [['ItchyBartRun1',352,252,358,444,-4,1],['Mouse',120,338,182,206,-12],['Cat',722,229,331,419,11,1]],
 [['ItchyBartRun3',271,260,350,427,-10],['Vacuum',735,286,358,366,12],['Tool',518,126,169,161,-14]]
];
for(let i=0;i<9;i++){
 start(960,480);back(i===8?'HD_Itchy2_C':'HD_'+names[i],i===3?'xMidYMin slice':'xMidYMid slice');
 rect('url(#shade)',.64);glow(413,243,370);
 for(let [n,x,y,ww,hh,a,f] of lineup[i])art(n,x,y,ww,hh,fit,a,!!f);
 for(let [x,y,s] of [[80,106,19],[450,82,17],[562,409,18],[861,372,20],[875,95,16]])star(x,y,s);
 finish('Reel_'+(i+1));
}
