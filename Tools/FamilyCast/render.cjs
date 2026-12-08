/*
 * Family Road Trip • vector puppet source
 * Run "node render.cjs" from any folder with Inkscape 1.2+ on PATH.
 * Draws the untrimmed 4 x 3 transparent gameplay atlases used by FamilyCast.h.
 * Use "node render.cjs --proof /tmp/cast.png" for a contact sheet.
 * Coordinates are in half-resolution atlas pixels. Local x=0 is the hip.
 */
'use strict';
const {join,resolve} = require('node:path');
const {spawnSync} = require('node:child_process');
const out=resolve(__dirname,'..','..','ArtSource');
const names=['Bart','Homer','Marge','Lisa','Maggie'];
const ink='#211b28', skin='#ffdc25', low='#eda71b', light='#fff27e', white='#fffdf6', red='#f43d22', deep='#bd2019', blue='#1776d8';
const PI=Math.PI;
let svg='', W=1.9;
function begin(w,h,scale=1){svg='<svg xmlns="http://www.w3.org/2000/svg" width="'+w*scale+'" height="'+h*scale+'" viewBox="0 0 '+w+' '+h+'" stroke-linecap="round" stroke-linejoin="round">'}
function dump(file){
 const p=spawnSync('inkscape',['--pipe','--export-filename='+file,'--export-background-opacity=0'],{input:svg+'</svg>',encoding:'utf8'});
 if(p.error||p.status) throw Error(p.error||p.stderr);console.log(file);
}
function group(t,o=1){svg+='<g transform="'+t+'" opacity="'+o+'">'}
function close(){svg+='</g>'}
function move(x,y,a=0,sx=1,sy=sx){group('translate('+x+' '+y+') rotate('+a+') scale('+sx+' '+sy+')')}
function path(d,fill='none',sw=W,stroke=ink){svg+='<path d="'+d+'" fill="'+fill+'" stroke="'+(sw?stroke:'none')+'" stroke-width="'+sw+'"/>'}
function flat(d,c){path(d,c,0)}
function line(d,sw=1.55,c=ink){path(d,'none',sw,c)}
function oval(x,y,rx,ry,c,sw=W,col=ink){svg+='<ellipse cx="'+x+'" cy="'+y+'" rx="'+rx+'" ry="'+ry+'" fill="'+c+'" stroke="'+(sw?col:'none')+'" stroke-width="'+sw+'"/>'}
function dot(x,y,r,c,sw=0){oval(x,y,r,r,c,sw)}
function star(x,y,r,c=light){move(x,y,10,r/10);path('M0 -10 Q1 -1 9 0 Q1 1 0 10 Q-1 1 -9 0 Q-1 -1 0 -10Z',c,1.5);close()}
function tube(d,c,w,edge=W){line(d,w+2*edge,ink);line(d,w,c)}
function bead(x,y,r,c){dot(x,y,r,c,1.4);dot(x-r*.27,y-r*.35,r*.31,'#fff7dc')}
function eyes(x,y,s,female,focus=false,blink=false){
 move(x,y,0,s);
 for(const [xx,yy,rr,front] of [[17.7,-1,11.8,1],[0,0,12.7,0]]){
  if(female)for(const i of [-1,0,1]){const a=(i*.53-1.58+front*.40);line('M'+(xx+Math.cos(a)*rr*.8)+' '+(yy+Math.sin(a)*rr*.8)+'l'+Math.cos(a)*6+' '+Math.sin(a)*6,1.85)}
  if(blink){line('M'+(xx-9)+' '+yy+'q9 5 18 -1',2.3);continue}
  dot(xx,yy,rr,'#fff',1.6);dot(xx+4,yy+(focus?1:0),2.05,ink);
  if(focus)path('M'+(xx-11.5)+' '+(yy-4)+'q11 -17 23 0l-1 3Z',skin,1.5)
 }
 close();
}
function ear(x,y,s=1){move(x,y,0,s);path('M4 -5C1 -10 -8 -7 -7 0S3 9 5 4',skin,1.65);line('M-3 0Q-2 -4 1 -1Q-2 0 1 3',1.35);close()}
function nose(x,y,s=1){move(x,y,0,s);path('M-3 -3Q5 -4 8 -2C13 2 8 7 1 6L-3 5',skin,1.55);close()}
function smile(open=false){
 if(open){path('M3 18Q14 23 30 18Q21 30 14 28Q8 26 3 18Z','#852931',1.45);path('M12 26Q16 22 21 25Q16 30 12 26Z','#f38b8c',.9)}
 else line('M4 18Q14 23 30 18',1.7);
 line('M3 21Q2 19 5 16',1.4)
}
function bart(power){
 path('M-13 31L-14 18Q-24 14 -24 5L-31 -44L-24 -38L-20 -47L-14 -40L-9 -48L-3 -41L2 -49L8 -42L13 -49L18 -42L24 -48L26 -39L33 -44L32 -32L32 -14Q34 -5 28 5L35 15Q37 18 30 19Q29 26 22 27L12 27L13 31Q0 36 -13 31Z',skin);
 flat('M-29 -39L-21 -30L-17 -2L-12 14L-8 21L-7 31L-12 30L-13 17Q-23 14 -23 3Z',low);
 flat('M13 27L5 24Q9 30 12 31Z',low);
 eyes(6,-4,1.045,false,power);nose(26,4);ear(-19,6);smile(power)
}
function homer(power){
 path('M-20 29L-20 17Q-31 12 -30 -10C-31 -30 -19 -39 -2 -38Q23 -38 26 -15L29 7Q33 10 33 19Q32 33 13 32L13 35L2 39L-20 29Z',skin);
 flat('M-25 -22Q-28 1 -15 6L-15 31L-19 29L-19 16Q-30 7 -29 -11Z',low);
 line('M-24 -28Q-22 -52 4 -38M-15 -35Q-20 -51 12 -37',1.45);
 line('M-30 5L-24 -7L-20 4L-15 -7L-11 6',2.05);
 ear(-22,9,1.06);
 path('M2 7Q14 -1 29 6C37 8 40 16 35 19Q37 24 32 28C25 37 9 36 2 29Q-7 21 2 7Z','#d6a174',1.8);
 flat('M0 20Q6 32 21 30Q29 30 34 24Q30 34 16 33Q2 32 0 20','#b97656');
 if(power){path('M9 17Q24 15 34 17L33 23Q20 21 9 23Z',white,1.4);line('M14 18V21M20 17V21M26 17V21',1)}
 else line('M4 18Q16 22 35 18M4 16Q2 18 4 21',1.45);
 eyes(3,-6,1,false,power);nose(25,2,1.22);
}
function marge(power){
 // The beehive is a single swept silhouette so its edge stays solid even at gameplay size.
 path('M-18 6Q-26 6 -26 0Q-32 -3 -28 -10Q-35 -14 -30 -21Q-37 -26 -31 -33Q-37 -41 -31 -44Q-36 -53 -29 -56Q-30 -63 -23 -63Q-20 -71 -12 -68Q-7 -75 0 -71Q9 -75 13 -68Q21 -70 23 -64Q31 -64 30 -56Q36 -52 31 -46Q38 -40 33 -35Q39 -26 33 -21Q39 -14 32 -9Q35 -2 27 1L3 13Z','#285cca');
 flat('M-27 -54Q-23 -47 -24 -43Q-18 -38 -23 -33Q-17 -28 -21 -21Q-15 -17 -18 -12Q-10 -6 -6 -13Q1 -7 5 -15Q13 -10 16 -16Q25 -13 31 -19Q35 -11 28 -8L23 0L-20 4L-25 -2Q-30 -3 -27 -11Q-33 -15 -29 -21Q-35 -27 -29 -33Q-35 -40 -29 -44Q-33 -50 -27 -54Z','#2046a3');
 flat('M-23 -55Q-23 -63 -16 -61Q-11 -69 -5 -65Q3 -70 10 -64Q17 -66 20 -59Q13 -61 8 -58Q3 -63 -4 -58Q-10 -61 -15 -56Z','#528beb');
 line('M-19 -35Q-15 -42 -10 -38M13 -30Q16 -35 21 -32M-5 -51Q-2 -55 2 -52',1.2,'#183989');
 path('M-10 28L-10 10Q-18 8 -16 1Q-19 -5 -13 -8Q-14 -14 -7 -14Q-3 -20 3 -15Q9 -21 13 -15Q19 -17 21 -11L22 5L28 13Q33 18 24 18Q28 23 18 23L10 23L10 30Z',skin);
 flat('M-10 4Q-10 11 -6 14L-5 26L-9 26Z',low);
 ear(-14,5,.77);eyes(3,-2,.84,true,false);nose(19,4,.88);
 line('M2 15Q10 19 25 17M1 17Q0 15 3 13',1.4);
}
function spiky(baby,power){
 path('M-13 33L-14 23L-32 31L-30 16L-48 13L-37 -2L-49 -14L-33 -21L-37 -39L-18 -36L-13 -53L1 -41L16 -53L20 -34L40 -36L35 -18L44 -10L33 -3L30 5L36 14Q40 19 31 19Q32 26 23 27L12 27L13 33Q0 38 -13 33Z',skin);
 flat('M-45 12L-34 0L-43 -12L-32 -11Q-28 13 -9 20L-8 33L-12 32L-13 21L-31 29L-29 15Z',low);
 ear(-22,8);eyes(6,-5,baby?1.12:1.075,true,power&&!baby);
 nose(26,4,baby?.8:1);
 if(baby){
  move(-4,-37,-5);path('M0 0Q-23 -17 -19 5Q-20 18 0 6Q22 21 20 1Q20 -14 0 0Z','#68ceff');line('M-11 3L0 4L11 2',1.3,'#2267ad');dot(0,4,5,'#5ebcf3',1.5);close();
  oval(28,19,10,12,'#ed4138',1.7);dot(32,17,6,'#b62b36',1.35);oval(37,20,6,7,'none',5,ink);oval(37,20,6,7,'none',2.4,'#ff795d');
 }else if(power){line('M4 19Q16 15 32 19M4 17Q2 19 5 22',1.35)}
 else smile(false);
}
function shoe(h,x,y,angle,far){
 const k=[1,1.24,.79,.87,.94][h], dy=[7,8.5,6,7,7][h]*k;
 move(x,y-dy,angle,k);
 if(h===0){
  path('M-10 -6L1 -6Q5 -3 12 -2Q18 0 16 5Q11 8 -11 6Q-13 2 -10 -6Z',far?'#2152b8':'#1a71ea',1.75);
  path('M-11 2Q2 4 16 2L16 6Q5 8 -11 6Z',white,1.35);line('M3 -4L1 -1M7 -3L5 0',1.5,white);dot(-6,-1,2,white,1);
 }else if(h===1){
  path('M-10 -5Q-4 -6 2 -5C10 -5 16 -2 15 4Q10 7 -10 6Q-12 2 -10 -5Z',far?'#363549':'#494557',1.6);
  line('M-10 3Q2 5 14 3',1.3);line('M5 -3L10 -1',1.5,'#81798e')
 }else if(h===4){
  path('M-11 -8Q-4 -6 4 -6Q16 -4 14 3Q14 8 -9 6Q-14 2 -11 -8Z',far?'#4697d7':'#88daff');
 }else{
  path('M-10 -7Q-1 -1 6 -5Q14 -5 14 3Q12 7 -9 6Q-13 3 -10 -7Z',far?'#c73121':'#fa4229');
  if(h===3){line('M-2 -9Q3 -7 4 -3',2.5,deep);line('M7 -2L10 0',1.55,white)}
 }
 close()
}
function leg(h,side,phase,bob,air,power,run){
 const far=side>0, stride=Math.cos(phase)*side, lift=Math.max(0,-Math.sin(phase)*side),len=[29,30,22,26,17][h];
 const hipX=side*[9,12,6,7,9][h],hipY=[134,133,144,139,146][h]+bob;
 let x=hipX+side*3,y=172,ang=0;
 if(run){
  x=stride*len+side*2-lift*6;
  y-=lift*[18,16,13,17,12][h]+Math.abs(stride)**3*(h===1?.35:1.9);
  ang=-stride*12+lift*27;
 }
 if(air){x=side*len-side*4;y-=far?13:7;ang=far?12:-28}
 if(power){
  if(h===0){x=side*26;y-=far?18:10;ang=far?24:-20}
  if(h===1){x=side*35-5;y-=far?4:10;ang=far?10:-28}
  if(h===2){x=side*10-9;y-=far?2:9;ang=far?8:-34}
  if(h===3){x=side*17;y=172;ang=0}
  if(h===4){x=side*14;y-=6}
 }
 const ankle=y-[11,12,8,9,10][h],kneeX=(hipX+x)*.5+(air?10:run?4+lift*12:1),kneeY=(hipY+ankle)*.5-(air?6:0)-(run?lift*3:0);
 const d='M'+hipX+' '+hipY+'L'+kneeX+' '+kneeY+'L'+x+' '+ankle;
 const c=h===1?(far?'#3263a5':'#4385cf'):h===4?(far?'#409bd4':'#80d4fc'):(far?'#edb51c':skin);
 tube(d,c,[10,21,8,10,13][h],1.65);
 if(h===0){
  tube('M'+hipX+' '+hipY+'L'+(hipX*.65+kneeX*.35)+' '+(hipY*.65+kneeY*.35),far?'#1268ba':blue,17,1.55);
  tube('M'+x+' '+(ankle+1)+'l'+(kneeX-x)*.24+' '+(kneeY-ankle)*.24,white,10,1.45);
 }
 shoe(h,x,y,ang,far)
}
function hand(x,y,theta,s,far,open){
 move(x,y,theta,s);
 const c=far?'#f6bd1d':skin;
 if(open){
 path('M-5 -2Q-10 -11 -5 -10L0 -5L5 -12Q9 -14 9 -10L6 -5L13 -7Q17 -5 14 -2L8 0L13 2Q15 6 11 6L5 5Q0 10 -5 5Z',c,1.65);
 line('M-1 -4Q4 -2 2 2',1.2)
 }else{
 path('M-5 -3Q-5 -10 2 -8Q8 -10 8 -5Q12 -3 9 1Q11 5 6 6Q4 10 -2 7Q-8 5 -5 -3Z',c,1.65);
 line('M-3 -3Q-1 -7 4 -4Q7 -1 1 0M9 1L5 1M6 6L3 4',1.25)
 }
 close()
}
function arm(h,side,phase,air,power,run,rest){
 const far=side===1,ax=[-13,-18,-10,-12,-17][h]*(far?-1:1), ay=[105,95,113,106,119][h];
 const a=[18,22,14,16,16][h],reach=[28,36,21,25,20][h],swing=-Math.cos(phase)*side;
 let ex=ax+side*6,ey=ay+a,wx=ex+6+rest,wy=ey+a*.80,turn=68;
 if(run){
  ex=ax+swing*a-4;ey=ay+a*(1-.45*Math.abs(swing));
  wx=ex+reach*(.57+.42*swing);wy=ey-a*(.25+swing*.88);
  turn=-38*swing;
 }
 if(air){
  ex=ax+side*16;ey=ay-7;wx=ex+side*(far?8:14);wy=ey-(far?20:8);turn=far?-65:-130;
 }
 if(power){
  if(h===0){ex=ax+side*17;ey=ay-12;wx=ex+side*11;wy=ey-17;turn=far?-55:-125}
  if(h===1){ex=ax+side*24;ey=ay+6;wx=ex+side*22;wy=ey-(far?20:5);turn=far?-30:-155}
  if(h===2){ex=ax+side*20;ey=ay-6;wx=ex+side*20;wy=ey-7;turn=far?-20:-165}
  if(h===3){ex=far?27:2;ey=far?118:134;wx=far?40:32;wy=far?112:123;turn=-15}
  if(h===4){ex=ax+side*18;ey=ay-3;wx=ex+side*13;wy=ey-10;turn=far?-10:-155}
 }
 const c=far?'#f4bf1b':skin,width=[10.5,14,8,10,13][h];
 const d='M'+ax+' '+ay+'L'+ex+' '+ey+'L'+wx+' '+wy;
 tube(d,h===4?(far?'#479edb':'#83d5fb'):c,width,1.65);
 if(h<2){
  const length=Math.hypot(ex-ax,ey-ay),angle=Math.atan2(ey-ay,ex-ax)*180/PI-90;
  move(ax,ay,angle,h===1?1.15:1);
  const end=Math.min(13,length*.67);
  path('M-9 '+end+'L-10 1C-10 -11 8 -12 9 0L10 '+end+'Q0 '+(end-2)+' -9 '+end+'Z',h===0?(far?deep:red):(far?'#c2d2e0':white),1.6);
  flat('M-8 '+(end-1.5)+'L-9 1Q-9 -5 -4 -6Q-6 3 -2 '+(end-2)+'Z',h===0?deep:'#cfdeeb');
  close()
 }
 hand(wx,wy,turn,[.88,1.15,.73,.82,.89][h],far,(power&&(h===2||h===4))||air)
}
function body(h){
 if(h===0){
  path('M-20 124L19 124Q24 133 19 140Q4 144 -21 139Z',blue);
  path('M-12 94Q-2 98 12 94C26 101 18 113 25 128Q4 134 -22 129C-19 120 -25 99 -12 94Z',red);
  flat('M-15 99Q-9 113 -8 124Q10 130 23 126L23 128Q3 133 -21 128Q-17 111 -15 99Z',deep);
  line('M-9 96Q0 102 12 96',1.3,deep)
 }
 if(h===1){
  path('M-28 122L29 126L25 143Q-2 149 -28 140Z','#4684cd');
  path('M-20 82C-38 88 -36 114 -33 134Q-11 130 4 136Q27 142 38 133C44 118 31 99 14 88Z',white);
  flat('M-29 95Q-24 119 -14 130Q-24 129 -32 132Q-34 109 -29 95Z','#c6d8e7');
  flat('M-18 130Q6 136 21 133Q32 132 39 126L37 132Q27 140 6 135Q-10 131 -18 130Z','#dae5f1');
  path('M-21 80L2 93L-10 102L-25 86Z',white,1.65);
  path('M2 93L16 87L27 101L11 96L9 107',white,1.65);
  dot(12,105,1.6,ink)
 }
 if(h===2){
  path('M-10 105Q-20 108 -14 118Q-7 125 -16 136L-20 151Q-5 155 19 152Q19 140 13 129L13 123Q24 119 14 111L10 105Z',skin);
  path('M-15 115Q1 119 16 114C21 122 14 123 14 128Q22 142 20 154Q5 158 -21 153Q-20 141 -13 130Q-9 123 -15 115Z','#9eda3e');
  flat('M-12 117L-7 118Q-5 130 -10 139L-13 152L-19 152Q-19 143 -12 131Q-8 125 -12 117Z','#5aaf37');
 }
 if(h===3){
  path('M-12 96Q-20 103 -15 112L17 112Q18 101 11 97Z',skin);
  path('M-16 107Q0 113 16 107L19 121L30 144L19 140L15 149L7 142L-2 150L-9 142L-20 148L-21 139L-30 143L-18 120Z',red);
  flat('M-15 109L-7 111Q-4 121 -18 144L-20 137L-27 141L-16 119Z',deep)
 }
 if(h===4){
  path('M-14 107C-32 115 -18 129 -31 148L-43 161L-17 159Q9 164 30 157L16 115Q8 107 -14 107Z','#83d8ff');
  flat('M-18 116Q-14 134 -26 151L-33 157L-15 154Q5 161 28 154L29 157Q12 162 -16 158L-40 160L-30 149Q-23 141 -22 130Z','#479fda');
  line('M-11 110Q0 119 12 111',1.55,'#318ac9')
 }
}
function sax(){
 // Mouthpiece terminates at the smile, and the far hand sits behind the brass.
 tube('M31 88L42 90Q47 92 42 102L34 132C30 148 54 159 59 139L63 122','#ffb81e',8,1.7);
 line('M31 88L39 90',6,ink);
 line('M44 96L34 135Q33 142 42 146',1.85,'#fff8a7');
 path('M55 137Q58 124 52 114L80 126Q69 126 63 140Z','#ffb325');
 move(66,119,22);oval(0,0,16,5,'#ffdc38',1.7);oval(0,0,12,3,'#a96328',1);close();
 for(let i=0;i<4;i++)bead(39-i*2,103+i*8,2.7,'#ffed70');
 for(const [x,y,r] of [[65,89,1],[76,74,.82]]){
  move(x,y,12,r);oval(0,0,5,3,ink,0);line('M4 0V-14L11 -12',2.5);close()
 }
}
function puppet(h,f){
 const run=f>=2&&f<=9, air=f===10, power=f===11,phase=(f-2)*PI/4;
 const bob=run?Math.sin(2*phase)*2.4:air?-3:power?[0,3,-2,0,-2][h]:f*1.7;
 const angle=run?5+Math.cos(phase)*1.7:air?-6:power?[5,17,2,0,0][h]:0;
 move(96,0);
 if(power&&h===4){
  group('',.28);oval(0,93,81,85,'#53deff',0);close();
  oval(0,93,81,85,'none',5,ink);oval(0,93,81,85,'none',3.2,'#66dcff');
  line('M-67 74Q-64 47 -40 31',6,white);line('M49 151Q63 138 68 123',4,'#bfffff');
  star(65,43,10,'#c5ffff');star(-66,140,9,white)
 }
 if(power&&h===1)for(const [x,y,l] of [[-60,83,24],[-42,96,42],[-54,110,22],[-44,125,38]]) {line('M'+x+' '+y+'h-'+l,5,ink);line('M'+x+' '+y+'h-'+l,2.2,'#ffd64a')}
 if(power&&h===0){
  star(-53,141,9);star(46,151,6);
  path('M-36 161L-12 164L-18 156L10 168L6 161L35 157L13 173L-13 173Z','#ffcc2a',1.5);
 }
 if(power&&h===2){
  line('M-77 130Q-48 135 -38 127M34 142Q65 147 73 132',3.4,'#92edff');
  line('M-68 140Q-60 143 -55 141M31 148L46 148',2.4,white)
 }
 leg(h,1,phase,bob,air,power,run);
 leg(h,-1,phase,bob,air,power,run);
 group('translate(0 '+bob+') rotate('+angle+' 0 136)');
 arm(h,1,phase,air,power,run,f===1?2:0);
 body(h);
 const ox=[1,0,0,0,0][h],oy=[65,54,85,68,80][h];
 move(ox,oy,run?-2+Math.sin(phase)*1.8:air?-3:power&&h===1?-5:0,h===4?1.18:1);
 if(h===0)bart(power);else if(h===1)homer(power);else if(h===2)marge(power);else spiky(h===4,power);
 close();
 if(h===2||h===3){
  const pear=h===3;
  for(let i=-2;i<=2;i++)bead(i*(pear?6.6:5.7), (pear?102:111)-i*i*.98,pear?3.9:3.45,pear?white:'#f14723')
 }
 if(power&&h===3)sax();
 arm(h,-1,phase,air,power,run,f===1?2:0);
 close();close()
}
// Export a pose for other vector scenes without baking an intermediate texture.
if(require.main!==module){
 module.exports=(h,f)=>{
  svg=''; puppet(h,f);return svg;
 };
}else if(process.argv[2]==='--proof'){
 const frames=process.argv[4]?process.argv[4].split(',').map(Number):[0,2,5,10,11];
 const w=frames.length*192;
 begin(w,5*192,.80);flat('M0 0H'+w+'V960H0Z','#879cc3');
 for(let h=0;h<5;h++){
  line('M0 '+(h*192+173)+'h'+w,1,'#dae6fe');
  frames.forEach((f,i)=>{move(i*192,h*192);puppet(h,f);close()})
 }
 dump(resolve(process.argv[3]))
}else for(let h=0;h<5;h++){
 begin(192*4,192*3,2);
 for(let f=0;f<12;f++){move(f%4*192,Math.floor(f/4)*192);puppet(h,f);close()}
 dump(join(out,'Trip_'+names[h]+'.png'))
}
