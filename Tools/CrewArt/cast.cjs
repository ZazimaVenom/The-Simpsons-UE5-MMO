// The Simpsons NXT • Neighbourhood training club
// node Tools/CrewArt/cast.cjs [output-directory]   (Node 18+, Inkscape 1.2+)
// Every frame is a new vector drawing evaluated at the same foot origin.
// Rows follow crew IDs 3 ... 9. Never crop blank margins from these cells.
'use strict';
const {join,resolve}=require('node:path'),{spawnSync}=require('node:child_process');
const out=resolve(process.argv[2] || join(__dirname,'../../ArtSource'));
require('node:fs').mkdirSync(out,{recursive:true});
const black='#21192a',skin='#ffdc25',shade='#efa719',lit='#fff59c',white='#fffef6',shoe='#e7ecfa',steel='#98a8c5',blue='#2285e9',red='#ec303f',ice='#73f0f0',rose='#ff5e9b',mint='#39edba',sand='#f8ad45',brown='#713b28';
let svg='<svg xmlns="http://www.w3.org/2000/svg" width="2048" height="1792" viewBox="0 0 2048 1792" stroke-linecap="round" stroke-linejoin="round">';
const W=3.15;
function group(x,y,ang=0,sx=1,sy=sx){svg+='<g transform="translate('+x+' '+y+') rotate('+ang+') scale('+sx+' '+sy+')">'}
function end(){svg+='</g>'}
function attr(c,w,k){return ' fill="'+c+'" stroke="'+(w?k:'none')+'" stroke-width="'+w+'"'}
function p(d,c='none',w=W,k=black){svg+='<path d="'+d+'"'+attr(c,w,k)+'/>'}
function fill(d,c){p(d,c,0)}
function l(d,w=2.3,k=black){p(d,'none',w,k)}
function oval(x,y,a,b,c,w=0,k=black){svg+='<ellipse cx="'+x+'" cy="'+y+'" rx="'+a+'" ry="'+b+'"'+attr(c,w,k)+'/>'}
function dot(x,y,a,c,w=0,k=black){oval(x,y,a,a,c,w,k)}
function rr(x,y,a,b,r,c,w=W){svg+='<rect x="'+x+'" y="'+y+'" width="'+a+'" height="'+b+'" rx="'+r+'"'+attr(c,w,black)+'/>'}
function tube(d,c,w,b=2.7){l(d,w+2*b);l(d,w,c)}
const clothes=['#ff6daa','#21bd79','#ff8c18','#24d4d4','#af56ed','#2985ef','#ed2c4e'];
const dark=['#ce3670','#107960','#d94713','#097e90','#612ea2','#2141af','#a51443'];
const hair=['#f95e96','#915037','#f59521','#d83426','#7328a8','#8a4b2b','#292336'];
const hollow=['#efabdb','#c8f774','#ffd24c','#95fff1','#fd97dc','#7bdbff','#ffbc35'];
const shadow=['#c11e64','#553421','#d4601d','#8e2232','#401c67','#472330','#121322'];
const female=[true,false,false,true,true,false,true];
const broad=[1.02,1.13,.91,.91,.89,1.13,.91];
function spark(x,y,k,c=white){
 group(x,y,0,k/10);p('M0 -11Q2 -1 9 0Q2 1 0 10Q-1 1 -9 0Q-2 -1 0 -11Z',c,1.8);end();
}
function stamp(x,y,r,c=skin,turn=0){
 group(x,y,turn,r/10);p('M0 -11L3 -4L11 -3L5 2L7 10L0 6L-7 10L-5 2L-11 -3L-3 -4Z',c,1.8);end()
}
function bolt(x,y,k,c=skin,w=2.5){
 group(x,y,0,k);p('M-1 -15L-12 4L-2 3L-6 16L13 -5L3 -4L10 -15Z',c,w);end()
}
function eyes(i,frame){
 const grit=frame===5, squint=frame===7, wide=frame===6;
 const base=[1,1,1.02,.98,1.08,1,1][i];
 group(5,-3.8,0,base);
 for(const a of [1,0]){
  const x=a?24:0,y=a?-1:0, r=(a?16.2:17.8)+(wide?1.0:0);
  if(female[i]) for(let j=-1;j<=1;j++){
   const angle=-1.65+.47*j+.34*a;
   l('M'+(x+(r-1)*Math.cos(angle))+' '+(y+(r-1)*Math.sin(angle))+'l'+(7*Math.cos(angle))+' '+(7*Math.sin(angle)),2.8);
  }
  if(squint){l('M'+(x-10)+' '+(y-5)+'l19 6l-18 6',3.4);continue}
  dot(x,y,r,'#fff',2.9);dot(x+(grit?7:4.8),y+(wide?-2:0),3.3,black);
  if(i===5 && !grit && !wide){group(x,y,0,r/17);p('M-16 -6Q-11 -20 6 -16Q11 -16 15 -8Z',skin,2.3);end()}
  if(grit){
   group(x,y,0,r/17);p('M-16 -7Q-7 -24 8 -15Q17 -10 17 0Z',skin,2.35);end()
  }
 }
 end()
}
function curl(x,y,scale=1){
 group(x,y,0,scale);
 p('M6 -7C-2 -16 -14 -6 -9 4Q-6 13 5 8',skin,2.9);
 l('M-5 0Q-2 -5 1 -1Q-2 1 2 5',2.1);end()
}
function smile(i,f){
 if(i===4 && f!==7){oval(36,22,5,3,'#832244',1.9);l('M26 19Q27 22 25 24',1.6);return}
 const wide=f===6||f===5||i===0||i===6;
 if(f===7){oval(22,22,7.5,5,'#6c2639',2.5);return}
 if(wide){
  p('M4 19Q21 24 40 19Q34 31 20 31Q10 30 4 19Z','#672635',2.4);
  p('M13 28Q21 24 27 29Q21 33 13 28Z','#fa8691',1.35);
  p('M6 19Q21 23 40 19L37 24Q21 27 9 24Z',white,1.65);
 }else if(i===2){
  p('M4 17Q19 22 42 19Q36 29 24 29Q11 28 4 17Z',white,2.4);
  l('M13 20L16 26M22 21L23 28M32 21L31 27',1.5)
 }else l('M4 18Q17 23 42 20',2.45);
 l('M3 22Q1 19 6 16',2.25);
}
function head(i,f){
 const h=hair[i],s=shadow[i],att=f===5,hurt=f===7;
 const a=[.96,1,.98,.97,.94,1,.98][i];
 group(0,0,hurt?-9:att?5:f===6?-6:0,a);
 if(i===0){
  p('M-32 11Q-52 11 -50 -8Q-62 -18 -51 -33Q-47 -52 -21 -49L21 -41L32 -5L-11 26Q-24 33 -32 25Q-42 30 -46 16Z',h);
  fill('M-50 -24Q-52 2 -29 0L-23 24Q-30 26 -32 20Q-42 27 -44 16L-35 12Q-48 9 -46 -6Q-57 -13 -50 -24Z',s);
 }
 if(i===3){
  group(-35,-26,(f===7?-19:f===6?26:f%2?9:1));
  p('M-1 0C-22 -22 -47 -12 -46 14Q-44 31 -63 30Q-57 43 -42 42Q-43 50 -54 51Q-27 61 -15 41Q-7 31 -8 18L9 9Z',h);
  fill('M-59 33Q-45 36 -39 20Q-34 33 -17 22Q-13 40 -42 51L-28 51Q-12 45 -9 19L1 6L-15 8Q-19 42 -59 33',s);
  l('M-38 10Q-35 -3 -22 -2',4,'#ff7945');
  rr(-8,-6,14,23,6,ice,2.7);end()
 }
 if(i===4){
  for(let z of [1,-1]){
   group(z*35,-27,z*(f%2?-10:2),z,1);
   p('M-15 0Q6 -23 26 -7Q37 0 36 20L28 14Q29 38 12 49L13 39Q6 50 -6 47Q4 39 -4 24L-14 9Z',h);
   fill('M-2 1Q5 -9 18 -5Q2 2 18 30Q7 34 11 39L2 45Q5 33 -5 17Z',s);
   l('M15 0Q25 1 27 10',3.6,'#b564eb');rr(-8,-8,15,23,6,rose,2.5);end()
  }
 }
 if(i===5){
  p('M-25 22Q-47 25 -48 10Q-59 5 -53 -9Q-65 -18 -54 -29Q-61 -43 -42 -45Q-39 -59 -20 -54Q-6 -68 7 -57Q25 -61 31 -46Q51 -43 43 -23Q58 -10 42 1L10 10L-15 27Z',h);
  fill('M-48 -30Q-42 -16 -32 -24L-25 18Q-45 23 -45 7Q-56 10 -50 -10Q-61 -18 -48 -30Z',s);
  l('M-39 -41Q-36 -52 -20 -47M-10 -50Q-2 -56 7 -50',4,'#bf7950');
 }
 if(i===6){
  p('M-4 -54Q28 -56 40 -33Q51 -15 40 7Q32 17 45 18L33 26Q-19 48 -57 20L-46 18L-59 9Q-41 9 -44 -18Q-41 -51 -4 -54Z',h);
  fill('M-40 -11Q-39 17 -53 10L-38 19L-47 21Q-31 34 -11 28L-22 4Z',s)
 }
 // Broad overbite and a straight back to the neck anchor.
 p('M-17 43L-18 24Q-38 17 -34 -10Q-38 -46 -3 -46Q33 -46 35 -19L37 6L45 16Q50 20 42 21Q39 34 18 34L15 34L16 45Q-2 51 -17 43Z',skin);
 fill('M-30 -19Q-35 6 -20 11L-11 22L-10 44L-16 43L-17 23Q-37 14 -30 -19Z',shade);
 fill('M14 34L5 29Q7 37 13 42Z',shade);
 if(i===0){
  p('M-36 14Q-44 -6 -41 -22L-31 -38L32 -41Q42 -16 24 -20Q19 -8 4 -23Q-5 -11 -15 -16Q-12 0 -29 3Z',h,2.8);
  l('M-28 -22Q-17 -30 -7 -28',3.7,'#ffadd5');
  p('M-38 -32L-44 -45Q-64 -72 -39 -78Q-33 -80 -26 -77Q-14 -95 3 -85Q16 -81 15 -75Q42 -85 48 -62Q51 -44 31 -38L28 -32Z',white);
  fill('M-50 -58Q-42 -48 -25 -57Q-19 -45 -10 -48Q13 -42 44 -55Q40 -42 30 -40L25 -30L-38 -35Z','#d6dbe9');
  l('M-28 -61Q-27 -53 -22 -48M-7 -58L-7 -51M22 -59L19 -51',2.35,steel);
  p('M-41 -44Q-8 -55 32 -47L34 -31Q-7 -36 -38 -26Z',white);
  l('M-37 -33Q-18 -40 28 -38',3,rose)
 }
 if(i===1){
  p('M-35 9L-40 -20L-33 -36L27 -34L17 -24L0 -21L-15 -14L-17 1L-24 6L-28 19Z',h);
  p('M-43 -22Q-47 -66 -7 -69Q32 -70 40 -32L47 -26L-34 -15Z',clothes[i]);
  fill('M-40 -27Q-43 -55 -18 -63Q-26 -50 -23 -25Z',dark[i]);
  p('M-18 -25Q-24 -68 -4 -72L7 -72Q1 -62 3 -52L4 -26Z','#4fd684',2.5);
  l('M-12 -60Q-15 -52 -12 -42',4.3,'#bafc81');
  p('M-46 -28Q-1 -34 35 -32L54 -25Q65 -21 56 -17Q9 -24 -44 -16Q-49 -18 -46 -28Z',clothes[i]);
  l('M-40 -22Q-12 -29 43 -25',2.9,mint);
  dot(20,-46,12,white,2.6);bolt(20,-46,.61,skin,2.9)
 }
 if(i===2){
  p('M-20 -36Q-51 -36 -47 -19L-54 -17L-46 -8L-55 -3L-42 4L-45 15L-32 11L-25 19L-19 -1L-14 -24Z',h);
  p('M-43 -25Q-47 -58 -12 -60Q16 -66 34 -42L36 -28Z',clothes[i]);
  fill('M-40 -27Q-42 -50 -12 -58Q-30 -43 -23 -22Z',dark[i]);
  dot(-10,-61,5,dark[i],2.55);
  l('M-6 -58Q8 -56 7 -28',2.5,dark[i]);
  p('M-44 -26Q12 -46 55 -34Q67 -30 62 -23Q41 -28 21 -24L-42 -14Z',clothes[i]);
  fill('M-7 -21Q33 -37 62 -26L62 -23Q23 -28 -7 -21',dark[i]);
  l('M-34 -27Q-19 -32 -1 -33',3,'#ffdc63');stamp(21,-46,10,skin,-8)
 }
 if(i===3){
  p('M-35 14Q-46 -15 -37 -35Q-22 -54 8 -50Q32 -50 40 -25Q32 -17 15 -23L10 -28Q-2 -12 -15 -15L-20 3L-26 8Z',h);
  fill('M-35 -24Q-31 -3 -15 -15L-22 4L-33 8Z',s);
  p('M-38 -38L-40 -53Q-12 -65 39 -51L38 -38L57 -31Q70 -24 50 -23Q13 -35 -38 -27Z',clothes[i]);
  fill('M-36 -38Q-14 -43 38 -39Q55 -33 58 -26Q16 -35 -36 -30Z',dark[i]);
  l('M-29 -46Q-15 -49 11 -47',3,mint);p('M10 -54L27 -51L24 -42L8 -44Z',white,1.9);l('M14 -49L21 -47',2,red);
 }
 if(i===4){
  p('M-38 10Q-52 -33 -28 -47Q-6 -66 25 -48Q38 -42 40 -22L29 -25L27 -19L12 -25L5 -18L-6 -24L-15 -13L-18 6Z',h);
  fill('M-41 -18Q-37 -35 -31 -35Q-30 -11 -17 -13L-20 5L-36 5Z',s);
  l('M-17 -43Q-3 -52 13 -43',5,'#b458ed');
  l('M-10 -34L-17 -26',4,'#ee92f1');stamp(18,-36,9.5,'#ff98ab',-12)
 }
 if(i===5){
  p('M-33 11Q-44 1 -38 -10Q-51 -19 -36 -33Q-37 -48 -21 -45Q-12 -53 3 -45Q21 -51 25 -38Q44 -39 40 -24Q34 -17 24 -23Q16 -14 3 -23Q-15 -12 -17 -21Q-13 -5 -22 -1L-23 10Z',h,2.9);
  l('M-34 -22Q-29 -32 -22 -26M-10 -35Q-6 -41 1 -33M17 -32Q21 -29 17 -26',2.9,'#5d2c25');
 }
 if(i===6){
  p('M-40 12Q-49 -35 -22 -48Q8 -65 35 -40L44 -21L25 -24L14 -33L17 -23L-12 -17L-22 -4L-19 14Z',h,2.6);
  fill('M-34 -27Q-16 -54 9 -47Q-11 -44 -22 -29L-17 -30L-23 -23Z','#565278');
  p('M-31 -12L-17 -12L-14 -22Q3 -34 18 -23Q31 -28 46 -22L51 -31L48 -4Q45 17 23 13Q18 18 9 18Q-5 21 -16 2L-31 0Z',red,2.65);
 }
 curl(-27,7,.96);
 if(i===0||i===3||i===6)dot(-28,16,4,i===3?ice:i===6?skin:white,2.1);
 eyes(i,f);
 group(33.5,6,0,i===1?1.2:i===5?1.08:i===4?.83:.95);
 p('M-4 -4Q5 -5 11 -2C20 3 12 10 6 9L-3 7',skin,2.5);end()
 if(i===1 && !hurt && f!==6 && f!==5){l('M-12 12L-10 15M-5 15L-3 18M-9 20L-6 23M4 25L7 28M14 28L16 30M25 28L27 29',1.65,'#985238')}
 if(i===2||i===3)for (let [x,y] of [[-13,10],[-8,14],[-3,11]])dot(x,y,1.25,brown);
 smile(i,f);end()
}
function legs(i,f,near,dy){
 const s=near?-1:1;
 const walk=f>0 && f<5;
 const slide=[13,31,1,-31,2,22,19,20][f], lift=walk&&((f===2&&near)||(f===4&&!near));
 const kneeX=s*slide*.35+3+(lift?15:0);
 const x=slide*s+(lift?-13:0)+(f===7?7:0);
 const y=225-(lift?20:0);
 const pants=i===1||i===3||i===5;
 const pant=i===1?'#284866':i===3?'#2a597b':'#353068';
 const shoeColor=i===1?'#914732':i===3?'#224e61':clothes[i];
 const off= (i===2?5:i===4?6:0);
 const hip=s*11;
 const d='M'+hip+' '+(170+dy+off)+'Q'+kneeX+' '+(201+dy+(lift?-19:0))+' '+x+' '+y;
 tube(d,pants?pant:near?skin:shade,pants?20:15);
 if(!pants){
  group(x,y,lift?-24:0);
  p('M-9 -14L9 -14L10 3L-10 3Z',near?white:shoe,2.4);l('M-8 -10H8',2.3,clothes[i]);end();
 }else l('M'+(x-9)+' '+(y-7)+'l18 0',2.3,'#7187a1');
 group(x,y,0,near?1:.95,1);
 p('M-13 -5Q-7 -2 2 -7L9 -3Q23 -4 24 7Q26 16 -13 13Q-18 11 -13 -5Z',near?shoeColor:dark[i]);
 fill('M-12 3L-7 -1L1 6L-9 8Z',dark[i]);
 p('M-15 6Q-3 10 24 6L24 12Q19 16 -14 14Z',i===1?'#403748':white,2.6);
 if(i===6)stamp(-5,.5,5);else l('M5 -3L2 1M10 -1L7 3',2.4,white);
 end();
}
function torso(i,f){
 const cloth=clothes[i],line=dark[i];
 group(0,0,0,broad[i],1);
 if(i===0) {
  p('M-23 124Q-4 115 14 121Q32 128 34 161L40 181Q7 193 -37 183L-28 152Z',cloth);
  fill('M-23 128Q-14 163 -34 181L2 183L0 168Z',line);
  p('M-15 125L-3 142L23 140L23 129L27 127L32 141L39 181Q8 187 -21 181L-14 143L-21 126Z',white,2.9);
  fill('M-13 147Q-2 164 27 178L-18 178Z','#d4d9e9');
  p('M-7 158L17 158Q20 178 4 176Q-7 176 -7 158Z',white,2.2);
  dot(6,166,4.6,rose,1.6);dot(6,166,1.6,white);
 } else if(i===1) {
  p('M-28 129Q-11 117 9 120Q31 120 35 167L30 180Q-3 183 -35 178Z',ice);
  p('M-17 123L-7 122L0 141L19 141L19 121L28 126L30 139L35 152L35 177L-31 180L-29 154L-13 148Z',cloth);
  fill('M-27 154L-18 151L-8 171L28 171L23 178L-27 178Z',line);
  rr(-33,168,70,12,3,'#65412b',2.8);rr(4,167,17,14,2,skin,2.4);
  p('M3 148H24L23 159L13 164L4 160Z',line,2);l('M7 152H21',2,mint);
  for(let x of [-3,24])dot(x,142,3.6,skin,1.75)
 } else if (i===2) {
  p('M-30 165Q-10 156 28 166L35 189L6 191L0 181L-5 193L-34 189Z','#41816c');
  p('M-26 125Q-9 115 14 121Q29 126 31 160L33 174Q0 179 -34 174Z','#ffd361');
  fill('M-24 145L-6 173L-30 171Z','#dc8924');
  p('M-26 130L-3 121L35 161L29 174Z',cloth);
  for(let [x,y,c] of [[-8,137,mint],[3,149,white],[16,160,'#f6443e']])dot(x,y,5,c,2);
  stamp(3,149,3.5,blue);
  p('M-12 125L5 145L20 124L4 128Z',red,2.25)
 }else if(i===3) {
  p('M-25 128Q-20 115 8 119Q34 120 32 175L-30 176Z',cloth);
  fill('M-26 134L-5 174H-29Z',line);l('M20 132L22 174',2.2);
  p('M-15 119L0 138L12 128L22 138L25 125L18 119Z',white,2.5);
  rr(2,142,20,11,2,white,1.9);l('M7 147H17',2.7,red);
  tube('M-26 185L25 126','#854532',9,2.1);
  group(-30,171,-9);rr(-17,-12,42,34,4,'#a6562a',3);p('M-18 -10L23 -11L23 2Q5 10 -18 4Z','#dc843c',2.8);rr(0,0,8,10,1,skin,1.8);end()
 }else if(i===4){
  p('M-22 124Q-7 116 17 123L38 185L18 182L15 190L0 185L-8 191L-19 186L-38 190Z',cloth);
  fill('M-30 171Q-18 180 30 175L17 182L14 187L-2 182L-9 188L-17 181L-33 186Z',line);
  p('M-10 122L-5 146L12 145L17 122L24 126L23 153Q11 162 -16 154L-19 126Z','#ff92cd',2.3);
  stamp(5,167,10,skin,8);
  for(let x of [-10,18])dot(x,149,3,white,1.7)
 }else if(i===5){
  p('M-30 128Q-3 111 18 122Q37 129 38 175Q14 184 -34 175Z',cloth);
  fill('M-27 141L-10 176L-31 172Z',line);
  p('M-10 120Q-3 140 1 178Q20 180 28 176L25 132L17 119Z',white,2.4);
  l('M12 130L15 176',1.7);for(let y of [146,156,166])dot(10,y,1.8,black);
  p('M-15 121L-1 140L8 131L20 140L25 126L18 118Z',line,2.5);
  dot(26,152,5.8,'#162559',1.6);dot(24,150,1.5,white)
 }else{
  p('M-30 165L29 164L34 187L5 190L0 182L-3 191L-34 186Z',line);
  p('M-23 125Q-7 117 14 124Q27 124 31 175L-31 175Z',cloth);
  fill('M-26 140L-3 172H-28Z',line);
  rr(-29,166,62,10,2,skin,2.8);rr(3,165,18,11,2,white,2);
  stamp(8,146,16,skin,5);stamp(8,146,7.5,white);
  p('M-24 118L2 126L21 119L16 132L-16 134Z',line,2.3);dot(-6,130,5.3,skin,2.4)
 }
 end()
}
function object(i,f){
 if(i===0){
  dot(0,0,23,'#e38b37',3.3);
  p('M-20 -4Q-18 -22 -1 -22Q19 -23 22 -5L18 1L11 3L8 10Q2 14 -3 9Q-8 8 -13 13Q-25 9 -20 -4Z',rose,2.3);
  oval(0,-4,7.5,6.5,'#9d493a',2.4);oval(0,-2,4.7,3,skin);
  for(let [x,y,a,b,c] of [[-14,-7,3,-4,ice],[-4,-17,4,1,lit],[10,-12,3,4,white],[2,6,3,-2,mint],[-13,4,-2,-3,skin],[14,-2,3,-1,red]])
   l('M'+x+' '+y+'l'+a+' '+b,3.2,c);
  l('M-10 18Q0 22 11 15',2.25,'#ffcf64')
 }else if(i===1){
  rr(-12,5,23,13,4,'#283d61',3);l('M-7 10L7 10',2.5,mint);
  bolt(0,-9,1.45,skin);l('M0 -25L-8 -9L-1 -10',2.8,lit);
  if(f===5||f===6){l('M-11 -10L-24 -14L-27 -24M10 -14L22 -17L21 -23',3,black);l('M-11 -10L-24 -14L-27 -24M10 -14L22 -17L21 -23',1.6,ice)}
 }else if(i===2){
  p('M-22 -16L28 -4L-12 16L-10 5L-25 -1L-14 -6Z',white);
  p('M-10 5L25 -4L-6 2L-22 -15Z','#afcefc',2.4);
  p('M-10 5L-12 16L-2 7L26 -4Z','#8ba1d4',2.25);
  l('M-6 -9L9 -6',2.4,red)
 }else if(i===3){
  p('M-17 -10L-21 -19L-13 -17L-8 -21L-4 -17L1 -21L7 -17L13 -21L20 -18L15 -8L19 18L-17 18Z','#f3ad59');
  fill('M-15 -9L-6 -7L-5 16L-15 16Z','#b66939');l('M-15 -10L13 -11M-6 -9V16',2.2);
  dot(5,3,10,white,2);bolt(5,3,.55,red,3)
 }else if(i===4){
  group(0,0,9);rr(-11,-16,25,33,3,'#ea4e8a',2.9);
  p('M-13 -17L-7 -22L-2 -18L2 -22L8 -18L15 -22L15 -13L-12 -12Z','#ffd1f0',2.25);
  oval(3,2,10,9,'#feaddb',2.2);dot(0,-1,2.8,white);end()
 }else if(i===5){
  dot(0,0,23.5,'#1e469f',3.5);
  fill('M-21 0Q1 24 21 -4Q17 18 0 22Q-18 20 -21 0Z','#152764');
  l('M-16 -8Q-13 -16 -4 -17',4,'#80b9ff');
  for(let [x,y] of [[-3,-7],[7,-8],[3,1]])dot(x,y,3.5,'#0b1130',.7);
  l('M-15 1L-13 4',2.4,'#64a3fa')
 }else{
  p('M-18 -24L13 -23L18 16L-13 19Z','#7f3155');
  p('M-14 -21L13 -23L18 13L-10 16Z',white,2);
  p('M-15 -25L13 -23L18 9L-11 12Z',red,2.7);
  l('M-10 -18L10 -17',4,white);
  stamp(2,-4,11,skin,8)
 }
}
function hand(x,y,far,ang=0){
 group(x,y,ang,far?1:.98,1);
 p('M-11 -6Q-3 -15 9 -10Q17 -8 12 -3Q19 3 12 6Q13 12 5 12Q-4 16 -9 9L-12 5',skin,2.8);
 l('M4 -2Q9 -5 13 -3M5 5Q10 3 13 6',2.15);
 p('M-8 -6Q0 -15 7 -8Q10 -1 5 0L0 -1',skin,2.5);
 end()
}
function arm(i,f,near){
 const s=near?-1:1, stride=[0,1,0,-1,0,0,0,0][f];
 const x0=s*21*broad[i],y0=136;
 let x1,y1,x2,y2,ang;
 if(near){
  x1=[-44,-20,-43,-57,-41,-52,-50,-43][f];
  y1=[161,163,162,151,163,150,111,154][f];
  x2=[-20,12,-24,-68,-31,-72,-60,-56][f];
  y2=[174,159,175,131,175,164,82,178][f];
  ang=[10,-4,12,-125,22,150,-106,98][f]
 }else{
  x1=[36,28,37,43,38,46,48,42][f];
  y1=[160,159,162,154,162,138,128,152][f];
  x2=[58,48,58,68,57,77,65,56][f];
  y2=[169,174,166,158,170,134,100,178][f];
  ang=17;
 }
 const path='M'+x0+' '+y0+'L'+x1+' '+y1+'L'+x2+' '+y2;
 tube(path,near?skin:shade,15);
 const t=.58,dx=(x1-x0)*t,dy=(y1-y0)*t;
 group(x0,y0,Math.atan2(-dx,dy)*180/Math.PI);
 const c=i===2?'#ffd361':i===0?white:i===1?ice:clothes[i];
 p('M-13 0Q-10 -13 0 -12Q13 -10 13 0L15 15L-14 15Z',near?c:i===0?shoe:dark[i],2.8);
 if(near){
  fill('M-10 1Q-9 -10 0 -10Q-6 -6 -5 10L-10 12Z',i===0?'#cbd2e6':dark[i]);
  l('M-11 10L11 10',3,i===0?rose:hollow[i]);
 }
 end();
 hand(x2,y2,!near,ang);
 if(!near){
  const px=x2+(f===5?10:3),py=y2-(f===5?11:16);
  group(px,py,(i===2?-10:0)+(f===7?28:f===5?-7:f===6?11:stride*7),i===5?1.04:1);
  object(i,f);end();
  if(f!==5)l('M'+(x2-7)+' '+(y2-5)+'q-2 -7 4 -7q5 1 5 7',5.85,black);
  if(f!==5)l('M'+(x2-7)+' '+(y2-5)+'q-2 -7 4 -7q5 1 5 7',2.8,skin);
 }
}
function draw(i,f){
 const dy=[0,1,-4,2,-4,1,-3,5][f], swing=[0,2,0,-2,0,7,0,-11][f];
 const hy=[104,96,97,96,102,95,98][i];
 // The near and far feet share a planted baseline even as the torso bobs.
 if(i===6){
  group(122,dy);
  let lift=[0,15,35,22,12,46,9,-5][f];
  p('M-18 119Q-48 132 -57 '+(166-lift)+'Q-78 '+(203-lift)+' -102 '+(194-lift)+'Q-69 '+(216-lift)+' -28 191L0 143Z',red);
  fill('M-22 140Q-43 184 -92 '+(196-lift)+'Q-67 '+(213-lift)+' -30 190Z',dark[i]);
  l('M-30 143Q-45 '+(187-lift*.8)+' -77 '+(194-lift),3.2,'#ff7657');
  end()
 }
 group(124,0);legs(i,f,false,dy);legs(i,f,true,dy);end();
 group(124,173+dy,swing);group(0,-173);
 arm(i,f,false);torso(i,f);
 p('M-15 111L-16 127Q-11 134 6 132L18 128L14 110Z',skin,2.6);
 fill('M-13 116L-13 127L-6 130L-7 117Z',shade);
 group(0,hy,0,1,i===0?.99:1);
 head(i,f);end();
 arm(i,f,true);
 if(i===4 && f!==7){
  const r=[17,14,16,19,17,29,24][f];
  const x=34+r,y=hy+(f===5?26:21);dot(x,y,r,'#ff80be',3);
  group(x,y,0,r/20);fill('M-15 9Q1 18 17 -4Q16 11 7 15Q-6 23 -15 9Z','#e74a99');end();
  oval(x-r*.33,y-r*.41,r*.27,r*.22,'#ffd3ec');dot(x-r*.51,y,r*.11,white)
 }
 end();end();
 if(f===6){
  const glows=[rose,mint,lit,ice,'#fb92f2',ice,skin];
  spark(218,52,8.5,glows[i]);spark(229,72,5.5);spark(49,59,6.5,glows[i]);
 }
 if(f===7){stamp(59,44,9,skin,8);stamp(178,46,8,skin,27);l('M63 33Q83 16 113 21M162 30L172 32',2.2,black)}
}
for(let i=0;i<7;i++)for(let f=0;f<8;f++){
 group(f*256,i*256);draw(i,f);end()
}
const file=join(out,'Crew_Cast.png');
const r=spawnSync('inkscape',['--pipe','--export-filename='+file,'--export-background-opacity=0'],{input:svg+'</svg>',encoding:'utf8',maxBuffer:4*1024*1024});
if(r.status||r.error) throw Error(r.error||r.stderr);
console.log(file,'7 crew, 56 poses');
