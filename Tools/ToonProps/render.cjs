// Springfield • props and pickups. Independent vector masters for each runtime texture.
// node Tools/ToonProps/render.cjs [output-directory]  (Inkscape 1.2+ on PATH)
// All strokes and lettering use paths. No platform fonts or external images are needed.
'use strict';
const {spawnSync} = require('node:child_process');
const {mkdirSync} = require('node:fs');
const {resolve,join} = require('node:path');
const dir=resolve(process.argv[2] || join(__dirname,'../../ArtSource'));
mkdirSync(dir,{recursive:true});
const ink='#201827',white='#fffef6', sun='#ffde1a',pink='#fd5497', aqua='#4fe4f4',navy='#352652';
let svg='',width=0,height=0;
function begin(w,h,s=3){
 width=w*s;height=h*s;
 svg='<svg xmlns="http://www.w3.org/2000/svg" width="'+width+'" height="'+height+'" viewBox="0 0 '+w+' '+h+'" stroke-linecap="round" stroke-linejoin="round">';
}
function finish(name){
 const opts=['--pipe','--export-filename='+join(dir,name+'.png'),'--export-background-opacity=0'];
 const r=spawnSync('inkscape',opts,{input:svg+'</svg>',encoding:'utf8'});
 if(r.error||r.status)throw Error(r.error||r.stderr);
 console.log(name,width,height);
}
function path(d,c='none',w=2.5,k=ink){svg+='<path d="'+d+'" fill="'+c+'" stroke="'+(w?k:'none')+'" stroke-width="'+w+'"/>'}
function fill(d,c){path(d,c,0)}
function line(d,w=1.6,k=ink){path(d,'none',w,k)}
function dot(x,y,r,c,w=0,k=ink){oval(x,y,r,r,c,w,k)}
function oval(x,y,a,b,c,w=2.5,k=ink){svg+='<ellipse cx="'+x+'" cy="'+y+'" rx="'+a+'" ry="'+b+'" fill="'+c+'" stroke="'+(w?k:'none')+'" stroke-width="'+w+'"/>'}
function box(x,y,w,h,r,c,q=2.5,k=ink){svg+='<rect x="'+x+'" y="'+y+'" width="'+w+'" height="'+h+'" rx="'+r+'" fill="'+c+'" stroke="'+(q?k:'none')+'" stroke-width="'+q+'"/>'}
function group(t,o=1){svg+='<g transform="'+t+'" opacity="'+o+'">'}
function end(){svg+='</g>'}
function at(x,y,r=0,s=1){group('translate('+x+' '+y+') rotate('+r+') scale('+s+')')}
function tube(d,w,c,a=2.3){line(d,w+2*a);line(d,w,c)}
function sparkle(x,y,s,c=white,w=0){at(x,y,0,s/10);path('M0 -10Q1.4 -1.5 8 0Q1.3 1.5 0 10Q-1.5 1.5 -8 0Q-1 -1.5 0 -10Z',c,w);end()}
function grad(name,stops,x=0,y=100){svg+='<defs><linearGradient id="'+name+'" x1="0%" y1="0%" x2="'+x+'%" y2="'+y+'%">'+stops.map((c,i)=>'<stop offset="'+100*i/(stops.length-1)+'%" stop-color="'+c+'"/>').join('')+'</linearGradient></defs>';return 'url(#'+name+')'}
function jewel(x,y,r,c){dot(x,y,r,c,1.6);dot(x-r*.3,y-r*.37,r*.29,white)}
// Every mark on the sheet follows the same virtual cloth surface. Loop closure at 2 pi.
function page(n){
 begin(80,60);
 const a=n*Math.PI/4, motion=n>=0, shear=motion?Math.sin(a)*3.4:0;
 function pt(x,y){
   const bend=motion?Math.sin(a-x*.074+y*.018)*5:0;
   const x2=40+(x-40)*(motion?.94+.035*Math.cos(a):.99) -(y-30)*.16 +shear*(y-30)/27;
   const y2=30+(y-30)*(motion?.90+.045*Math.cos(a-x*.05):.98)+bend+(x-40)*(n===-2?.063:-.044);
   return x2.toFixed(3)+' '+y2.toFixed(3);
 }
 function curve(arr){
   let d='M'+pt(...arr[0]);
   for(let j=1;j<arr.length;j++){
     const [x,y]=arr[j-1], [u,v]=arr[j],k=Math.ceil(Math.hypot(u-x,v-y)/4);
     for(let i=1;i<=k;i++)d+='L'+pt(x+(u-x)*i/k,y+(v-y)*i/k);
   }
   return d;
 }
 const shape=[[11,8],[58,8],[69,19],[69,52],[11,52],[11,8]];
 path(curve(shape)+'Z',grad('vellum',['#fffefb','#fffefb','#d5edff']),2.8);
 fill(curve([[12.5,48],[46,48],[56,46],[67.5,41],[67.5,50.5],[12.5,50.5]])+'Z','#b8d3f0');
 line(curve([[21,10],[21,49]]),1.35,'#f07b91');
 for(let i=0;i<4;i++)line(curve([[14,20+i*7],[65,20+i*7]]),1.15,'#8bc4ec');
 for(const y of [15,29,43]){
   let p=pt(16,y).split(' ').map(Number);dot(...p,1.38,'#6c759b');
 }
 line(curve([[26,19],[30,17],[29,20],[34,18],[34,20],[40,19]]),1.65,navy);
 line(curve([[26,26],[29,24],[30,26],[33,25],[36,26],[39,25]]),1.65,navy);
 line(curve([[26,33],[30,31],[32,33],[35,31],[36,33],[39,32]]),1.65,navy);
 line(curve([[26,40],[29,38],[32,40],[34,39]]),1.65,navy);
 const red='#ed152e';
 line(curve([[42,38],[47,20],[54,35]]),3.3,red);
 line(curve([[44,31],[51,29]]),3.2,red);
 line(curve([[55,26],[63,24]]),2.7,red);
 line(curve([[58,21],[60,30]]),2.7,red);
 line(curve([[42,43],[47,40],[58,37],[62,37]]),2.2,red);
 path(curve([[58,8],[58,19],[69,19],[58,8]])+'Z','#a8caf2',1.65);
 finish(n<0?(n===-1?'Page':'Paper'):'PageFlutter'+n);
}
module.exports={begin,finish,ink,white,sun,pink,aqua,navy,path,fill,line,dot,oval,box,group,end,at,tube,sparkle,grad,jewel};
if (require.main===module) {
for(let i=-2;i<8;i++)page(i);
// Puffy dream token with a bright rim for both road and grass backgrounds.
function zed(){
 const d='M11 9Q13 5 23 6L53 4Q57 4 57 8L56 17L31 42L53 40Q58 39 57 44L54 55L10 59Q5 59 6 54L8 45L33 20L11 22Q6 22 8 17Z';
 path(d,white,7);path(d,grad('blue',['#57e8ff','#2c82ff','#3339df']),3,white);
 line('M14 10L47 7M11 49L37 22',2,'#b6faff');
 fill('M10 53L54 49L53 54L10 57Z','#2925ab');
}
begin(64,64);at(2.6,2.6,0,.92);zed();end();finish('BlueZ');
begin(64,128);
path('M25 37H42V124H25Z','#c98252',3);
fill('M27 47H32V122H27Z','#fcb379');fill('M32 48L40 47V122H37V61L32 58Z','#925234');
line('M30 80V106M35 97V111M31 66V73',1,'#a15c41');
oval(35,88,2.4,4.8,'#c47345',1,'#7e493f');
path('M7 42L54 33V45L9 56Z','#e7ae79',2.8);fill('M12 53L53 40V44L12 54Z','#986343');
path('M4 48V29Q4 15 19 12L42 6Q58 3 60 19V39L32 48Z','#c7d2ae',3.2);
fill('M28 25Q28 20 21 15L43 9Q53 7 56 16Z','#f5ffdb');
fill('M29 38L58 31V38L30 45Z','#829173');
path('M4 48V30C4 11 32 10 32 29V48Z','#fff2a8',2.6);
fill('M6 44V36L30 33V46H6Z','#dbb678');
box(8,27,20,6,2,ink,0);
path('M11 31L25 31L28 38L10 40Z',white,1.4);
line('M11 32L18 36L25 32',1.2,'#7890b1');
path('M37 32V5L57 3V15L43 17V32Z','#ff3d3d',2.5);
line('M40 8L52 6',1.6,'#ffb77d');jewel(40,33,4.2,'#8c9ab7');dot(26,43,1.4,ink);finish('Mailbox');
begin(192,48,1);
oval(96,24,93,21,'#17132a',0);oval(96,23,77,19,'#100e21',0);finish('Shadow');
begin(96,96);
path('M9 21L31 28L29 6L46 23L59 3L61 27L87 14L75 38L93 47L73 54L87 78L63 69L54 92L43 72L20 89L25 66L4 68L19 51L3 41L24 39Z','#ff5725',3);
fill('M19 31L38 37L35 20L47 33L55 17L56 39L75 27L64 43L82 46L62 51L74 65L59 59L54 79L46 60L31 74L35 56L15 61L31 48Z',sun);
fill('M39 43L38 33L47 42L53 31L54 44L65 42L56 50L59 57L50 54L45 63L42 53L31 55L38 48L31 43Z',white);
sparkle(12,11,7,'#ffed58',2);sparkle(84,87,6,white,2.5);finish('Hit');
begin(100,100);
dot(50,50,46,'none',5.6,navy);
dot(50,50,46,'none',3.2,'#70fbff');
dot(50,50,41,'none',1.8,'#cffffd');
line('M16 37Q23 17 43 14M57 14L61 15M73 78Q83 69 85 59',3.8,'#fffbf6');
for(let i=0;i<6;i++){at(50,50,60*i);path('M-6 -46L0 -48.9L6 -46L0 -41Z','#f6ffff',1.5,navy);end()}
sparkle(78,16,8,white,1.35);sparkle(17,80,6);finish('Shield');
begin(76,144,4);
// The game tints this illustrated door separately for the left and right routes.
path('M5 139V41C5 -7 71 -7 71 41V139Z','#883465',3.7);
path('M9 135V42C9 -2 67 -2 67 42V135Z',grad('door',['#ff78b2','#e83e8d','#b42b77']),2.1);
line('M12 48V39Q14 16 35 13',2.5,'#ffb8cd');
path('M16 65V42C16 10 60 10 60 42V65Z','#b82f70',2.2);
path('M19 61V41C19 14 57 14 57 41V61Z','#e862a2',1.2);
box(16,84,44,43,3,'#a12860',2.1);box(19,87,38,36,2,'#dd4a88',1.4);
line('M22 120H54M22 58H54',2,'#ff8fbd');
path('M31 30Q23 34 25 44Q27 55 40 54Q48 54 51 47Q40 51 34 45Q27 40 31 30Z',sun,1.95);
sparkle(45,34,7,white,1.6);sparkle(38,39,3.5);
box(12,67,12,21,3,'#ffa820',2.1);dot(18,82,1.9,ink);line('M18 82V85',2.1);
jewel(18,74,6.6,'#ffd954');
box(3,135,70,6,2,'#ffc2a8',2.6);line('M10 137H54',1.2,white);finish('Door');
begin(72,96);
path('M4 58C4 40 19 4 36 4C53 4 68 42 68 58C68 104 4 104 4 58Z',grad('pearl',['#fffffc','#fff9d9','#ffd99a']),3.8);
fill('M8 65Q15 82 37 81Q60 80 66 57Q66 89 37 91Q13 90 8 65Z','#ffba6e');
line('M14 42Q18 27 28 19',6,white);line('M48 13L39 29L48 38L35 48L38 59L23 69L26 80',2.6,'#8c685d');
line('M37 57L48 58L49 64',2.2,'#8c685d');
sparkle(17,45,10,white);sparkle(56,70,7);finish('Egg');
begin(96,96);
at(39,36,-42,.955);path('M-6 8L-7 70Q-2 75 7 70L6 8Z','#2942b1',3);
line('M-3 25V65',2.7,'#92cbff');path('M-8 50H8V71Q0 76 -8 71Z','#293781',2.2);
for(let y=53;y<=66;y+=6)line('M-6 '+y+'l12 3',1.5,'#737cf3');
box(-28,-15,56,32,6,'#3358d6',3.2);
fill('M-26 5Q-7 13 26 4V11Q26 15 22 15H-22Q-26 15 -26 10Z','#232881');
line('M-22 -8H20',3.8,'#99eaff');for(let x of [-32,21]){box(x,-19,11,40,4,'#5c80fd',2.9);line('M'+(x+4)+' -14v19',2,'#c0e6ff')}
end();finish('Tool');
begin(80,48);
path('M3 24L30 18L14 8L44 12Q51 3 61 6C83 11 82 39 61 42Q51 44 43 36L15 40L31 31Z','#ff762b',3);
fill('M17 24L39 19L29 13L47 17C58 -1 79 21 70 31Q57 43 47 31L31 35L40 28Z',sun);sparkle(57,23,14);finish('Projectile');
// Bartzilla. The airborne kitchen sink is easy to spot against the apartment facade.
begin(96,104);
at(49,56,11,.945);
path('M-40 -11Q-46 29 -26 36L23 36Q42 32 40 -11Z','#6475a5',3.3);
path('M-42 -22L-35 -27H35L42 -22L44 19L37 24H-37L-44 19Z','#f5fffb',3);
box(-36,-14,72,32,5,'#708cb3',2.8);
box(-31,-6,62,21,4,'#b9dcf1',1.5);
oval(0,8,7,3.6,'#41577a',1.6);line('M-4 8H4',1.3,white);
for(let i of [-1,1]){
 box(i*22-6,-34,12,11,3,'#a4c9d5',2.2);box(i*22-10,-37,20,7,2,i<0?'#ff7466':'#50bfff',2.2);
 line('M'+(i*22-6)+' -34h7',1.5,white);
}
tube('M-6 -25V-37C-6 -49 10 -48 10 -35V-21',7,'#8aaaca',2.5);
line('M-8 -26V-36Q-7 -43 0 -43',2,white);
box(5,-24,10,6,1,'#d2fdff',2);
path('M10 -14Q0 -4 10 -2Q20 -3 10 -14Z','#38c9ff',1.8);
line('M-23 6L-17 1M-16 8L-11 4',2.5,white);
end();finish('Debris');
// The City objective names a radar car, so the large dish makes the finish unmistakable.
begin(144,104,4);
tube('M57 55L57 30L78 21',6,'#737698');
at(58,29,-24);
path('M-32 -12Q-33 16 0 20Q31 20 34 -12Z','#6389ac',3);
line('M-25 2Q-19 10 -8 13',2,'#c8edff');
oval(1,-11,33,10,'#edfaff',3);
oval(1,-11,27,6,'#8ebada',1.8);
line('M-3 -12V-22',4,ink);jewel(-3,-22,4.5,'#ff6c38');
end();
for(let i of [0,7,14])line('M'+(89+i)+' '+(13-i*.45)+'q'+(6+i*.6)+' '+(6+i*.6)+' 2 '+(14+i),3.8,ink);
for(let i of [0,7,14])line('M'+(89+i)+' '+(13-i*.45)+'q'+(6+i*.6)+' '+(6+i*.6)+' 2 '+(14+i),1.8,sun);
box(11,46,77,45,5,'#fcc538',3.6);
path('M85 52H105Q111 52 114 57L125 71L134 74L136 91H85Z','#ffbb2f',3.5);
path('M91 58H105L116 71H91Z','#90f1ff',2.5);
line('M98 69L104 60M104 69L108 63',2.5,white);
box(12,73,72,8,0,'#f06b23',0);line('M16 51H79',2.5,'#ffeb94');
box(6,86,132,7,2,'#8da2c0',2.8);
for(const x of [32,112]){jewel(x,89,12.2,ink);dot(x,89,7,'#8b9cb6',1.8);dot(x-1,88,3,'#d1f4ff')}
box(129,76,8,6,1,white,1.6);box(91,75,8,3,1,ink,0);
box(25,52,46,28,5,'#123543',2.2);
oval(48,66,19,11,'#137d65',1.2,'#a9ffab');oval(48,66,10,6,'none',1.1,'#90f692');
line('M48 56V76M31 66H66',.9,'#8ceaae');
fill('M48 66L61 58L66 65Z','#b1ff65');dot(39,69,2.7,sun);
box(96,45,11,7,3,'#fd485a',2.7);line('M95 48H90M98 40L95 36M108 40L111 36',2.3);finish('Radar');
// Fallback apartments and rooftop door in the compact city theme.
begin(92,128);
box(6,4,80,120,3,'#bf8b91',3.2);box(13,10,66,108,1,'#724f80',2.5);
box(17,15,58,98,1,'#523553',2.2);
path('M19 17H73V45Q36 29 19 53Z','#f3b974',0);
for(let i=0;i<4;i++){box(14,14+i*7,64,6,1,'#d3d3dc',1.5)}
line('M69 18V55',1.6);jewel(69,57,3.5,sun);
path('M16 111Q16 94 39 91L62 92Q76 96 76 111Z','#f455ab',2.5);
path('M29 78Q13 63 27 54Q23 43 38 44Q48 31 57 45Q74 48 67 60Q76 72 63 80Z','#d52588',2.2);
path('M28 75L28 61Q42 62 52 50Q54 61 63 62V76Q71 72 68 81Q66 86 62 86Q60 95 51 96V103L39 102V94Q30 90 30 86Q22 86 23 78Q24 74 28 75Z',sun,2.2);
for(const x of [39,53]){dot(x,71,7.5,white,1.55);dot(x+1,72.5,1.8,ink);line('M'+(x-4)+' 65l-2 -3',1.6)}
path('M43 77Q47 73 51 76Q55 79 47 80',sun,1.5);
oval(46,86,4.5,3.7,'#ae3049',1.65);
for(const x of [28,64])jewel(x,86,3.5,'#79ebff');
box(4,110,84,13,1,'#ded2d6',2.4);line('M8 114H81',1.8,white);finish('Window');
begin(144,128,4);
box(24,25,97,98,2,'#9769ae',3.2);
path('M5 42L25 25V123H5Z','#6b497a',3);
path('M96 5L121 24L24 24L42 5Z','#c098ca',2.6);
box(33,15,79,18,1,'#f1a683',2.5);
box(41,6,63,13,1,'#b7697e',2.4);
line('M47 12H98',3.4,'#fac481');
box(20,30,106,10,1,'#f5ca9e',2.2);
for(let row=0;row<4;row++){
 for(let col=0;col<6;col++){
   const x=32+col*14,y=45+row*17,c=(row*4+col*7)%5;
   if(row===3&&col>1&&col<4)continue;
   box(x,y,10,13,.7,c===3?'#ffe487':'#443564',1.65);
   if(c!==3)fill('M'+(x+1)+' '+(y+1)+'h8l-8 8Z','#6486b9');
 }
 box(11,46+row*17,7,11,.6,'#343159',1.3);
}
box(60,98,25,25,1,'#a9e0f0',2);line('M72 98V123',1.8);
box(56,92,33,8,1,'#f39d80',2.4);box(22,118,105,6,1,'#f6ba90',2.3);
box(56,115,33,5,1,'#ece5d7',1.7);
box(53,120,39,5,1,'#cecbd5',1.7);
path('M113 123V73L133 63L140 75V123Z','#f1b478',2.8);
for(let i=0;i<3;i++)box(119,79+i*13,15,8,.7,i===1?'#ffde61':'#63557e',1.5);
finish('Building');
begin(92,104);
path('M8 7L25 4H76L88 12V88L76 99H11L4 92V17Z','#825136',3.4);
path('M10 7L77 4L88 13L85 73L73 82H12L4 74V19Z','#cf8856',2.8);
path('M14 15L71 12L80 20L78 66L69 74H17L11 64V23Z','#f2b766',2.5);
path('M19 21L68 20L73 26L70 60L65 66H22L17 59Z','#d88e51',1.6);
line('M26 58V30H62V53H38V40H51',5,'#925736');
line('M24 56V28H60M36 50V38H49',1.8,'#ffe089');
line('M28 82L30 88L25 94L28 98M63 83L60 92L65 98M73 5L67 10L68 15L62 19',1.9,'#603824');finish('FloorTile');
begin(96,96);
tube('M46 33L34 21L13 13M46 33L63 6',2.4,'#a0aecc',1.5);dot(13,13,4.4,'#e463aa',2);dot(63,6,3.8,'#e463aa',2);
path('M14 72L25 71L20 91H12ZM69 69L78 70L86 90H76Z','#643c66',2.8);
box(4,27,88,56,9,'#ee53ab',3.3);fill('M7 69Q20 78 90 69V74Q90 81 82 81H14Q6 81 6 73Z','#b62e82');
line('M10 38Q10 32 16 32H68',2,'#ffbcdb');
box(12,35,56,41,8,'#413561',2.2);
path('M18 43Q21 36 58 40C65 41 67 67 58 70Q39 74 20 70C15 66 15 46 18 43Z',grad('glass',['#70f5ff','#54bcff','#5376c3']),2.5);
line('M23 55L35 43M31 55L39 47',3,white);
for(const y of [42,56]){dot(79,y,5.5,'#ffd664',2.1);line('M77 '+(y+3)+'l4 -6',1.8)}
for(let i=0;i<3;i++)line('M74 '+(66+i*3.4)+'h10',1.6);
finish('Television');
begin(88,88);dot(44,44,40,grad('leather',['#ffba45','#ff7426','#d33e24']),3.8);
line('M12 21Q25 47 74 69M67 12Q42 25 18 73M4 44Q29 61 46 82M44 5Q53 33 83 45',3.2);
line('M18 25Q26 12 38 13',3.6,'#ffdf86');finish('Basketball');
begin(16,16,1);box(0,0,16,16,0,'#ffffff',0);finish('White');
// Spare HUD art retains the original seeds, bubblegum and energy meter layout.
begin(304,60,3);
box(3,4,76,30,12,'#181d41',2.7);box(225,4,76,30,12,'#181d41',2.7);
box(66,22,172,34,12,'#181d41',2.9);
box(74,29,156,20,8,'#594472',1.5,'#f9e8a4');
for(let i=0;i<8;i++)box(78+i*19,33,15,12,3,i<3?'#ffd532':'#97ecdc',1.3);
for(let i of [0,1]){
 at(i*229,0);
 line('M26 12H15L14 18Q26 14 26 22Q25 29 17 26L14 24',3,white);
 if(i===0){path('M35 10Q34 37 63 25L66 8Z','#6af25b',2);path('M37 10Q38 32 62 22L65 8Z','#fc3e53',1.4);
  for(let [x,y] of [[44,14],[48,20],[56,14]])dot(x,y,1.35,ink);
 }else{path('M37 19L32 11L32 26ZM58 19L65 26L66 10Z','#ffb1d1',1.8);jewel(49,18,11,'#fa689e')}
 end();
}
for(let i=0;i<3;i++){at(122+i*24,4,0,.27+i*.024);zed();end()}
finish('HUD');
}
