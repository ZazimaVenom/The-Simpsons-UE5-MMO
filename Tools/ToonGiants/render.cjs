/*
 * Dream transformations. Original layered vector animation for the town,
 * host, guest, adventure and world-map renderers. No bitmap dependencies.
 * Run node Tools/ToonGiants/render.cjs with Inkscape 1.2 or later on PATH.
 * Pass --proof /tmp/poses.png to see the twenty drawings at game scale.
 * The foot / waterline / flight anchors remain fixed across each loop.
 */
'use strict';
const {join,resolve}=require('node:path');
const {spawnSync}=require('node:child_process');
const out=resolve(__dirname,'..','..','ArtSource');
let svg='',W=2;
const ink='#211b28', snow='#fffdf6', skin='#ffdc25', gold='#ea9f14', light='#fff487', red='#ed3e31', pink='#fc8083',
      blue='#1c76e5', darkBlue='#1a47a5', cool='#c1dcf0', metal='#93a6bc',
      purple='#9f28b4', raisin='#62217e', violet='#d762e2';
function move(x,y,a=0,s=1,t=s){svg+='<g transform="translate('+x+' '+y+') rotate('+a+') scale('+s+' '+t+')">'}
function end(){svg+='</g>'}
function shape(d,fill,sw=W,stroke=ink){svg+='<path d="'+d+'" fill="'+fill+'" stroke="'+(sw?stroke:'none')+'" stroke-width="'+sw+'"/>'}
function ln(d,sw=W,c=ink){shape(d,'none',sw,c)}
function cel(d,c){shape(d,c,0)}
function oval(x,y,rx,ry,c,sw=W,col=ink){svg+='<ellipse cx="'+x+'" cy="'+y+'" rx="'+rx+'" ry="'+ry+'" fill="'+c+'" stroke="'+(sw?col:'none')+'" stroke-width="'+sw+'"/>'}
function dot(x,y,r,c,sw=0){oval(x,y,r,r,c,sw)}
function tube(d,width,c,e=W){ln(d,width+2*e);ln(d,width,c)}
function start(w,h,t){svg='<svg xmlns="http://www.w3.org/2000/svg" width="'+w*t+'" height="'+h*t+'" viewBox="0 0 '+w+' '+h+'" stroke-linecap="round" stroke-linejoin="round">'}
function render(file){
 const run=spawnSync('inkscape',['--pipe','--export-filename='+file,'--export-background-opacity=0'],{input:svg+'</svg>',encoding:'utf8'});
 if(run.status||run.error) throw Error(run.error||run.stderr);
 console.log(file);
}
function eye(x,y,r,t=0){
 dot(x,y,r,'#fff',1.7);
 dot(x+r*.42,y+t,2.25,ink);
}
function ear(x,y,col,shade){
 move(x,y);shape('M5 -6C2 -10 -8 -9 -7 0Q-6 10 5 6',col,1.8);
 cel('M-6 -1Q-5 6 4 5Q-5 8 -6 -1',shade);
 ln('M-3 -1Q-2 -5 2 -2Q-2 -1 1 2',1.45);end();
}
function face(mask,smirk){
 shape('M-13 32L-14 18Q-23 15 -24 5L-32 -43L-24 -38L-21 -47L-14 -41L-10 -49L-3 -42L1 -50L8 -42L13 -49L18 -42L24 -48L26 -39L33 -44L32 -16Q34 -5 28 5L35 15Q37 18 30 19Q29 26 22 27L12 27L13 32Q0 38 -13 32Z',skin,2.25);
 cel('M-29 -39L-21 -30L-17 -2L-12 14L-8 21L-7 31L-12 30L-13 17Q-23 14 -23 3Z',gold);
 cel('M13 27L1 24Q7 31 12 31Z',gold);
 cel('M-20 -36L-16 -41L-10 -36L-6 -43L1 -36L5 -44L12 -36L15 -42L20 -36L17 -33L-9 -31Z',light);
 if(mask){
  shape('M-27 7L-33 -45L-25 -38L-22 -49L-15 -42L-11 -50L-4 -43L1 -51L8 -43L13 -50L19 -43L25 -49L27 -40L34 -45L33 -19Q38 -14 38 -5L34 5Q25 2 13 8Q6 12 -2 8Q-10 5 -14 9L-24 12Z',purple,2.3);
  cel('M-31 -41L-23 -33L-19 -15Q-11 -14 -2 -16L-2 6Q-7 4 -15 8L-25 10Z',raisin);
  cel('M-20 -41L-14 -35L-10 -45L-4 -37L2 -47L8 -36L14 -45L18 -38L23 -44L25 -35Q1 -38 -20 -31Z',violet);
  ln('M-23 -28Q-13 -31 4 -31',2,'#e496fd');
  oval(15,-4,24,16,raisin,1.55);
 }
 eye(24,-5,12.3,smirk?1:0);eye(5,-4,13.15,smirk?1:0);
 shape('M23 1Q29 -1 35 2C43 8 34 12 24 9',skin,1.7);
 ear(-19,6,skin,gold);
 if(smirk){ln('M4 16Q15 23 32 18M3 19Q3 15 6 15',1.9)}
 else {ln('M4 20Q13 16 32 18M3 18Q2 21 5 22',1.75)}
}
function fist(x,y,angle,scale,colour=skin){
 move(x,y,angle,scale);
 shape('M-10 -5C-7 -10 -2 -11 3 -11C8 -16 12 -10 10 -6C15 -5 14 1 11 2C14 6 10 10 6 9Q4 14 -1 11L-10 8',colour,2);
 cel('M-7 1Q-4 8 10 6L5 8Q1 13 -8 7Z',gold);
 shape('M-8 -4Q-8 -10 2 -9C11 -10 11 -4 4 -3L0 -2Q-1 1 -4 3',colour,1.9);
 ln('M11 2L5 2M6 9Q8 4 3 5',1.6);end();
}
function sneaker(x,y,a,far){
 move(x,y,a,far?.84:1);
 shape('M-11 -6Q-6 -10 2 -8Q3 -4 11 -3Q20 -1 17 6Q8 9 -12 7Z',far?darkBlue:blue,2);
 shape('M-12 3Q-3 5 17 3L17 7Q8 10 -12 8Z',far?cool:snow,1.5);
 ln('M2 -5L1 -2M6 -3L5 0',1.8,snow);dot(-6,-2,2.1,snow,1);end();
}
function cape(i){
 const ends=[
  'C72 63 39 84 4 39Q12 95 48 103C69 109 86 98 118 98',
  'C68 68 40 45 4 26Q7 85 44 102C66 112 91 94 118 98',
  'C77 71 40 63 4 55Q14 104 49 104C72 105 85 89 118 98',
  'C72 72 36 53 4 75Q12 84 27 96C56 120 78 92 118 98',
  'C69 59 35 77 4 45Q18 95 49 104C69 110 92 91 118 98'
 ];
 const d='M129 81'+ends[i]+'Z';
 svg+='<defs><clipPath id="wing'+i+'"><path d="'+d+'"/></clipPath></defs><g clip-path="url(#wing'+i+')">';
 shape(d,purple,2.35);
 const y=[39,26,55,75,45][i],trail=[85,88,72,60,81][i];
 cel('M7 '+(y+5)+'Q37 '+(trail+20)+' 75 87Q85 85 118 90L116 97Q91 94 66 101Q24 110 7 '+(y+5),raisin);
 ln('M21 '+(y+[21,18,11,5,17][i])+'Q38 '+(trail+1)+' 69 80',2.1,violet);
 ln('M65 90Q90 83 110 85',1.3,ink);end();ln(d,2.35);
}
function hero(i){
 W=2.3;
 const dip=[1,1,7,15,8][i],pitch=[-1,0,4,7,2][i],foot=[6,0,-9,-20,2][i];
 move(0,dip);
 // The far foot draws a small counterstroke as the cape lifts.
 tube('M77 121L46 124L27 '+(129-foot/3),12,gold);
 tube('M35 '+(127-foot/4)+'L27 '+(129-foot/3),13,cool,1.65);
 sneaker(23,129-foot/3,133,true);
 shape('M75 106Q61 106 44 115L49 136L83 128L94 110Z',darkBlue);
 cape(i);
 tube('M112 96L139 89L170 79',13,gold);
 const y=147+foot;
 tube('M68 126Q54 128 32 '+y,13,skin);
 tube('M41 '+(y-6)+'L32 '+y,14,snow,1.7);
 sneaker(27,y+5,110+foot/2,false);
 shape('M83 108L48 126L55 147Q80 144 95 131L106 112Z',blue);
 cel('M50 127L73 116L80 121L87 132L78 136Z',darkBlue);
 ln('M53 125L61 144',1.6);ln('M60 132L64 140',1.5,'#72bef9');
 shape('M68 109Q78 101 91 91Q104 79 118 80L136 99Q116 123 91 140L71 131Q77 119 68 109Z',metal);
 cel('M90 94L117 83L128 98Q113 108 84 119Q82 108 74 109Z',cool);
 cel('M87 137Q102 119 104 100L129 95Q114 121 91 139Z','#647593');
 ln('M78 108Q88 100 99 99',1.7);
 shape('M99 77Q117 77 128 69L137 89L112 99Q104 96 99 77Z',purple);
 dot(126,90,6,'#ffbc23',1.7);dot(124,88,2,'#fff4a1');
 move(140,61,-15+pitch,.975);face(true,true);end();
 // Bent elbow and hand framing the red-and-honey comic prop.
 move(177,90,pitch*.6);tube('M3 8L20 -2L28 -32',6,'#c77627',1.8);
 tube('M3 8L32 13',6,'#ffab39',1.8);
 tube('M28 -32L9 -28L-5 -19',3.4,red,1.2);
 ln('M25 -30L21 -8',1.3,'#ffe17e');
 dot(28,-32,4,'#ecaf3d',1.5);dot(32,13,4,'#ecaf3d',1.5);end();
 tube('M121 101Q125 109 137 107L177 98',15,skin);
 ln('M126 106Q132 111 143 107L170 101',2.7,gold);
 shape('M102 96Q103 82 118 84Q126 83 132 92L124 110Q105 113 102 96Z',cool,2);
 cel('M104 98Q105 105 125 104L123 109Q107 112 104 98Z',metal);
 ln('M123 106L130 91',1.7);
 fist(177,97,-17,.93);end();
}
function flipper(x,y,angle,far){
 move(x,y,angle,far?.95:1);
 shape('M7 -4Q6 -11 -5 -11L-31 -12Q-41 -12 -49 -17L-52 6Q-37 9 -25 5L-3 7Q6 8 7 -4Z',far?darkBlue:blue,2.35);
 cel('M-48 -14L-38 -10L-9 -8L-17 -4L-47 -7Z',far?blue:'#65beff');
 ln('M-47 3Q-24 0 -8 2M-47 -7Q-26 -7 -11 -6',1.7);
 oval(0,-3,6.7,6.7,far?gold:skin,1.75);end();
}
function swimmer(i){
 const phases=[[[49,109,-56],[56,106,-9]],[[50,110,-66],[55,107,-23]],[[52,124,-74],[56,88,14]],[[55,93,25],[52,114,-37]],[[49,99,-17],[50,117,-61]]];
 const d=[0,0,-3,0,7][i], tilt=[-2,-1,-6,-4,2][i];
 W=2.35;
 move(8,d);
 for(const j of [1,0]){
  const [x,y,a]=phases[i][j];
  const bend=[85,92,103,89,105][i]+(j?1:7);
  tube('M105 107Q76 '+bend+' '+x+' '+y,14,j?gold:skin);
  flipper(x,y,a,!!j);
 }
 shape('M112 81Q89 78 77 89L68 117L86 126L90 137L116 133Q112 98 124 91Z',blue);
 cel('M72 115L89 115L90 102Q96 119 111 121L112 131L92 135L87 124Z',darkBlue);
 ln('M75 112L83 90M94 132L91 119',1.8);
 ln('M87 88Q94 85 101 86',2.6,'#65beff');
 tube('M145 92L173 109L198 101',13,gold);
 shape('M106 80C123 80 136 74 148 74Q167 81 167 96Q166 121 142 123Q123 127 111 131Q108 111 106 80Z',skin);
 cel('M108 86Q117 104 115 123L151 112L148 121L112 129Z',gold);
 ln('M126 94Q134 87 140 93',1.55);
 move(154,60,-18+tilt,.955);face(false,i!==2);end();
 // Pocket-sized, silver-coloured dream machine.
 move(196,106,tilt/3);
 shape('M15 0L35 1L21 28Q14 33 7 27L5 23Z',metal);
 oval(16,22,8,8,cool,2);dot(15,21,3.5,'#66758f',1.4);
 shape('M56 -8L87 -6L96 0L89 5L56 8Z',metal);
 shape('M70 -9H82L85 -6V6L81 9L70 10Z',snow);
 ln('M78 -6V6',1.6,metal);
 shape('M-4 -10Q-12 0 -4 10H65Q74 0 65 -10Z',cool,2.4);
 cel('M-5 3H68L65 9H-4Z',metal);
 ln('M3 -6H57',2.1,snow);ln('M59 -8V9M62 -8V9',1.3);
 ln('M12 -8V8',1.5);
 for(let j=0;j<3;j++)ln('M'+(22+6*j)+' -3l-2 5',2);
 dot(48,0,4,red,1.6);dot(47,-1,1.3,snow);
 end();
 tube('M131 97Q144 108 151 117Q156 123 186 106',14,skin);
 ln('M150 120Q155 126 179 112',3.1,gold);
 ln('M129 94L137 103',13,skin);ln('M123 98Q129 87 138 91',2);
 fist(185,106,-26,.92);end();
}
// Bartzilla. Hand-set extremities, joint turns and tail sweeps keep his
// enormous steps legible even with a four-frame loop and five-pixel claws.
const green='#55b936', shade='#278641', glow='#92df51', mint='#b0ed68',
      dark='#18673d', scale='#badc36', belly='#e8ee68', tan='#93be31';
function scute(x,y,rotation,size){
 move(x,y,rotation,size);
 shape('M-6 1Q-5 -3 1 -10Q3 -5 6 1Q1 7 -6 1Z',scale,1.65);
 cel('M-3 1L1 -8L1 2Z',belly);end();
}
function scales(x,y,s=1,a=0){
 move(x,y,a,s);
 for(const [r,c,d] of [[-5,0,2.35],[1,-3,1.9],[3,2,1.45],[-3,5,1.25]]){
  oval(r,c,d,d*.8,shade,0);
  ln('M'+(r-d*.67)+' '+(c+d*.8)+'q1 1 '+d*1.4+' -.2',.8,glow);
 }
 end();
}
function bite(i){
 const gape=[0,1.3,-2.5,1.4,-2][i];
 // Behind the chin the throat opens into a terraced, pale chest.
 shape('M-18 28L-22 16Q-29 10 -27 1L-33 -40L-25 -35L-22 -44L-15 -37L-11 -46L-5 -39L0 -47L7 -39L12 -46L17 -39L23 -45L26 -37L32 -42L31 -13Q35 -3 31 7L41 16Q43 21 31 22L8 21L10 30L30 31Q32 38 22 41L0 43Q-14 44 -18 28Z',green,2.4);
 cel('M-30 -36L-24 -30Q-23 1 -10 15L-8 36L-14 34L-17 27L-21 15Q-29 6 -25 -2Z',shade);
 cel('M-20 -37L-15 -32L-10 -41L-4 -33L1 -42L7 -33L12 -40L17 -33L21 -39L24 -32Q-6 -34 -20 -25Z',glow);
 ln('M-13 -28Q0 -32 15 -30',1.45,mint);
 ear(-20,7,green,shade);
 scales(-11,-14,.79);scales(-8,13,.55,14);scales(21,-24,.66);
 eye(24,-4,11,.5);eye(6,-3,12.75,.5);
 shape('M-7 -5Q-3 -22 14 -15L19 -9L17 -4Q5 -7 -7 -5Z',green,1.85);
 shape('M19 -9Q21 -17 32 -20L35 -14L19 -5Z',green,1.85);
 ln('M5 -18Q12 -20 17 -14',1.7);
 shape('M20 2Q26 -1 34 0Q41 1 41 7Q41 12 35 13L24 11',green,1.9);
 oval(33,5,1.5,2.1,dark,0);dot(38,5,1.2,dark);
 ln('M24 3Q28 1 31 2',1.2,glow);
 move(3,18,0,1,1+gape*.08);
 shape('M0 7Q3 -3 17 1L30 3Q22 10 28 14Q21 19 10 15Q-3 14 0 7Z','#532140',1.95);
 shape('M3 11Q10 5 22 11L25 15Q15 18 3 11Z','#f25967',1.05);
 shape('M3 2L9 0L8 8ZM12 0L18 1L15 7ZM21 1L28 3L23 9ZM10 15L14 8L15 16ZM18 16L21 9L24 16Z',snow,1.15);
 end();
 ln('M-1 27Q-3 23 2 20M-1 33L2 30',1.6);
}
function tail(i){
 const p=[[[63,189],[32,151],[30,87],[6,45]],[[63,188],[34,153],[32,83],[6,34]],[[64,186],[28,149],[18,76],[11,21]],[[66,184],[26,152],[14,87],[29,23]],[[64,186],[29,155],[25,88],[16,19]]][i];
 const mix=(a,b,f)=>a.map((v,j)=>v+(b[j]-v)*f);
 const point=t=>{
  const [a,b,c,d]=p;
  return mix(mix(mix(a,b,t),mix(b,c,t),t),mix(mix(b,c,t),mix(c,d,t),t),t);
 };
 const here=(t,side)=>{
  const [x,y]=point(t),[u,v]=point(t+.002),alpha=Math.atan2(v-y,u-x),rad=1+19*(1-t)**.88;
  return [x-Math.sin(alpha)*rad*side,y+Math.cos(alpha)*rad*side,alpha*180/Math.PI+90]
 };
 for(let n=1;n<12;n++){
  const t=n/12,[x,y,a]=here(t,.84);
  scute(x,y,a+68,1.4-t*.99);
 }
 const sweep=(side,reverse)=>Array.from({length:32},(_,n)=>here((reverse?31-n:n)/31,side).slice(0,2).join(' ')).join('L');
 shape('M'+sweep(-1,false)+'L'+sweep(1,true)+'Z',green,2.35);
 cel('M'+sweep(-.89,false)+'L'+sweep(-.27,true)+'Z',shade);
 cel('M'+sweep(.42,false)+'L'+sweep(.68,true)+'Z',glow);
 for(const t of [.18,.46,.68]){
  const [x,y,a]=here(t,.14);scales(x,y,1-t,a);
 }
}
function talons(far){
 const c=far?cool:snow;
 for(let i=0;i<3;i++){
  const x=11+2*i,y=-7+5*i;
  move(x,y,0,.92);
  shape('M0 0Q8 -2 11 3L1 5Z',c,1.55);end();
 }
}
function paw(x,y,a,far){
 move(x,y,a,1);
 shape('M-15 -15L5 -16Q12 -9 16 -7Q21 -5 17 0Q24 1 20 6Q17 9 12 8L-13 8Q-19 5 -15 -15Z',far?shade:green,2.15);
 cel('M-14 -9Q-8 5 15 2L17 7L-13 7Q-17 4 -14 -9',far?dark:shade);
 ln('M5 -8Q12 -10 15 -7M8 -2Q14 -5 17 -3M10 4Q15 2 18 4',1.6);
 talons(far);end();
}
function zLeg(i,far){
 const near=[[109,244,-8,85,211],[119,242,-18,87,213],[87,245,0,90,211],[60,224,23,93,215],[80,245,1,92,214]];
 const rear=[[62,241,4,81,211],[55,224,33,84,215],[77,244,3,87,212],[108,242,-17,95,211],[82,241,4,91,211]];
 const [x,y,a,k,m]=(far?rear:near)[i], c=far?shade:green, u=far?87:70;
 const d='M'+u+' 181Q'+(k+9)+' '+(m-13)+' '+k+' '+m+'L'+(x-3)+' '+(y-11);
 tube(d,far?24:28,c,2.2);
 paw(x,y,a,far);
 ln('M'+u+' 180Q'+(k+8)+' '+(m-13)+' '+k+' '+m+'L'+(x-3)+' '+(y-11),far?23:27,c);
 if(!far){
  ln('M'+(u-7)+' 186Q'+(k-9)+' '+(m-14)+' '+(k-9)+' '+(m-2)+'L'+(x-10)+' '+(y-9),5,shade);
  scales(k-1,m-8,.98,36);
  ln('M'+(k+6)+' '+(m-13)+'q3 4 2 10',2.2,glow);
 }
}
function monsterHand(x,y,a,far,s=1){
 move(x,y,a,s);
 const edge=far?shade:green;
 shape('M-5 -7Q-7 -14 0 -15Q5 -15 4 -8L12 -10Q19 -12 18 -4Q24 -2 19 4Q22 9 13 10L-3 8',edge,2.1);
 cel('M-3 2Q4 6 16 6L16 8L-3 7Z',far?dark:shade);
 shape('M-1 -15L4 -20L4 -13ZM14 -10L22 -12L17 -5ZM18 -4L26 -4L20 1ZM18 3L25 6L18 8Z',far?cool:snow,1.45);
 ln('M11 -4L18 -5M12 2L19 2M4 -8L1 -5',1.55);end();
}
function zArm(i,far){
 const [x,y,a,b,c]=(far?[[127,125,-24,112,136],[127,124,-18,112,139],[117,151,26,109,146],[130,130,-23,111,147],[114,149,38,110,148]]
                       :[[135,140,-16,108,154],[135,141,-20,105,151],[90,166,73,85,153],[89,157,89,82,140],[95,164,61,88,151]])[i];
 const startX=far?105:83;
 const d='M'+startX+' 123Q'+(b-2)+' '+(c+4)+' '+(b+3)+' '+c+'L'+x+' '+y;
 tube(d,16,far?shade:green,2.25);
 if(!far){
  ln('M82 121L89 134',10,green);
  scales(87,130,.67);
  if (i<2) ln('M'+(b+7)+' '+(c-6)+'L'+(x-4)+' '+(y-4),2.1,glow);
 }
 monsterHand(x,y,a,far,.89);
}
function zilla(i){
 W=2.25;
 const nod=[1,0,3,0,4][i];
 tail(i);zLeg(i,true);zArm(i,true);
 move(0,nod);
 for(const [x,y,a,s] of [[78,49,-72,.95],[82,65,-76,1],[87,81,-76,.9],[86,97,-74,1.05],[81,112,-64,1.1],[72,126,-62,1.3],[61,140,-55,1.35],[51,154,-60,1.3],[47,169,-85,1.35]])
   scute(x,y,a,s);
 shape('M84 71C99 113 60 129 49 157Q42 174 47 192C55 210 89 205 106 192C125 174 112 148 110 137Q103 117 118 80Z',green,2.5);
 cel('M85 77Q98 108 73 132Q54 161 53 180Q63 194 82 199Q63 205 48 192Q34 162 74 122Q91 102 85 77Z',shade);
 shape('M107 77Q99 92 101 118Q105 135 94 154Q82 182 96 198Q116 190 117 166Q115 149 110 135Q104 111 118 80Z',belly,1.85);
 cel('M106 90Q100 116 104 128Q105 145 96 161Q87 183 98 194Q102 190 102 177Q99 165 107 153Q111 141 108 126Q106 108 114 91Z',scale);
 for(const [x,y,w] of [[103,97,7],[102,108,6],[102,119,5],[103,129,6],[101,140,11],[97,151,17],[93,162,23],[91,174,25],[92,185,18]])
   ln('M'+x+' '+y+'q'+(w/2)+' 3 '+w+' 1',1.55);
 scales(70,149,1,45);scales(59,166,.75);scales(94,107,.7);
 move(110,57,[-15,-15,-11,-14,-10][i],1.055);bite(i);end();
 end();
 zLeg(i,false);
 // Merge the near thigh with the silhouette.
 ln('M66 174L74 184',19,green);
 ln('M57 177Q57 187 62 192',3.3,shade);
 scales(66,179,.94);
 zArm(i,false);
}
// The climb is drawn from behind. The reaching hand and its opposite foot
// trade weight, while the tail makes a delayed counter-sweep.
function reach(handX,handY,bendX,bendY,angle) {
 const curve='M28 137Q'+bendX+' '+bendY+' '+handX+' '+handY;
 tube(curve,22,green,2.65);
 ln(curve,9,glow);
 move(handX,handY,angle);
 shape('M-10 7Q-18 2 -18 -5L-19 -12Q-16 -18 -10 -15L-9 -21Q-2 -28 1 -19Q9 -27 13 -16Q22 -17 19 -8L14 1L11 8',green,2.6);
 cel('M-16 -10Q-13 3 11 2L9 8L-8 6L-16 -2Z',shade);
 shape('M-8 -21Q-6 -28 -2 -28L-2 -22ZM3 -21L10 -26L10 -20ZM14 -16L20 -20L18 -13Z',snow,1.6);
 ln('M-10 -15L-8 -8M1 -19V-11M13 -16L10 -8M-17 -4L-11 -1',1.85);
 scales(0,-3,.74);end();
}
function grip(footX,footY,kneeX,kneeY,angle){
 const d='M19 188Q'+kneeX+' '+kneeY+' '+(kneeX-7)+' '+(kneeY+12)+'L'+footX+' '+footY;
 tube(d,34,green,2.6);
 ln('M19 192Q'+(kneeX-12)+' '+(kneeY+4)+' '+(kneeX-16)+' '+(kneeY+11)+'L'+(footX-6)+' '+footY,10,shade);
 scales(kneeX-14,kneeY+5,.92);
 move(footX,footY,angle);
 shape('M-17 -7Q-12 -11 -5 -9Q16 -8 18 3L18 14Q4 21 -18 14Z',green,2.8);
 shape('M-15 15Q-16 21 -10 23L-6 15ZM-4 16Q-1 24 4 23L7 15ZM8 15Q12 22 17 21L16 12Z',snow,1.8);
 oval(0,8,18,8,shade,2.25);
 oval(-2,8,11,4,dark,0);
 ln('M-9 -3L-3 0M3 -4L6 0',1.65);end();
}
function climber(i){
 const sway=[0,-2,3,8,-8][i], climb=[8,5,2,3,4][i];
 const arms=[
 [[65,109,55,161,5],[65,109,55,161,5]],
 [[66,105,62,166,8],[60,108,56,165,5]],
 [[64,95,64,164,12],[62,96,51,163,13]],
 [[59,146,51,172,32],[44,45,49,97,2]],
 [[48,53,53,95,1],[59,138,55,174,38]]];
 const legs=[
 [[46,218,70,203,-38],[46,218,70,203,-38]],
 [[44,218,69,204,-30],[45,218,70,205,-37]],
 [[43,213,72,202,-30],[43,215,72,202,-30]],
 [[34,244,48,214,-6],[55,168,74,163,-47]],
 [[55,168,74,163,-47],[33,241,49,211,-6]]];
 W=2.65;
 move(88,climb,0,.926,1);
 for(const s of [-1,1]){
  move(0,0,0,s,1);reach(...arms[i][(s+1)/2]);grip(...legs[i][(s+1)/2]);end();
 }
 move(0,0,sway*.45);
 shape('M-23 99C-18 123 -45 136 -43 172Q-42 200 0 207Q41 201 43 172C45 136 18 123 23 99Z',green);
 cel('M-21 110Q-11 119 -24 143Q-42 181 -16 201L-14 192Q6 202 28 191Q-1 209 -30 195Q-51 177 -35 142Z',shade);
 ln('M-23 139Q-28 147 -29 157M29 140Q35 150 35 164',3.4,glow);
 scales(-20,157,1.08);scales(22,171,1.2);scales(23,134,.88);scales(-22,183,.81);
 // Head and ear silhouettes maintain a clear crown at small display sizes.
 shape('M-23 121Q-36 108 -33 82L-39 14L-30 24L-25 8L-17 19L-12 5L-4 17L1 4L8 17L15 6L20 20L27 9L30 22L38 13L33 85Q36 112 23 121',green);
 cel('M-36 21L-28 32L-20 92Q-16 111 -6 117L-23 118Q-33 108 -31 84Z',shade);
 cel('M-25 16L-16 26L-11 13L-5 24L2 12L9 25L15 13L20 26L26 17L30 30Q-4 24 -27 34Z',glow);
 ln('M-10 34Q8 29 24 36',2.5,glow);
 for(const s of [-1,1]){
  move(0,0,0,s,1);
  shape('M33 80Q45 76 41 90Q39 97 31 95',green,2.45);
  ln('M37 85Q37 88 34 88',1.9);end();
 }
 scales(-13,49,1.15);scales(16,59,.85);scales(16,99,1.04);scales(-17,89,.77);
 for(let k=0;k<8;k++)scute(1,184-15*k,0,1.6-k*.115);
 end();
 const tip=[19,23,1,-23,23][i],kink=[-23,-21,0,27,-27][i];
 const a='M-20 185C-17 226 '+(kink-13)+' 262 '+tip+' 295C'+(kink+8)+' 258 19 221 20 186';
 shape(a,green);
 cel('M-18 188C-16 225 '+(kink-10)+' 261 '+tip+' 294C'+(kink-7)+' 258 4 221 0 189Z',shade);
 for(let j=0;j<5;j++){
  const p=j/6;
  scute(tip*p*p*p+kink*3*p*p*(1-p),198+17*p*6,0,1.32-p*.98);
 }
 end();
}
// Two stand-alone cels share the actor palette. The badge appears at
// multiple UI scales, so its face and its halo have separate keylines.
function sparkle(x,y,r,colour,sw=1.5){
 move(x,y,0,r/10);
 shape('M0 -11Q1 -2 10 0Q2 1 0 11Q-1 1 -10 0Q-2 -1 0 -11Z',colour,sw);end();
}
function portrait(){
 W=2.4;
 svg+='<defs><clipPath id="round-window"><circle cx="64" cy="64" r="53"/></clipPath></defs>';
 dot(64,65,60,'#ed7c14',3.4);
 dot(64,62,58.3,'#ffbe23',1.4);
 ln('M12 60Q13 26 47 13M81 11Q107 20 114 43',3.8,'#fff178');
 dot(64,63,53.4,'#16d8ee',2.75);
 svg+='<g clip-path="url(#round-window)">';
 cel('M4 50Q41 91 121 56V125H0Z','#0896d7');
 cel('M0 88Q49 113 116 68L125 115L18 133Z','#1566c3');
 ln('M22 47Q28 25 55 18',4.5,'#82fff6');
 move(57,70,-8,1.005);
 shape('M-43 55Q-35 22 -12 24L11 23Q34 29 37 57Z',red);
 cel('M-40 50Q-28 28 -19 31L-17 51Z','#bc283a');
 face(false,true);
 end();
 end();
 oval(64,64,53.2,53.2,'none',2.65);
 sparkle(24,27,11,'#fffaf2',1.7);
 sparkle(109,91,12.5,'#fffaf2',1.65);
 dot(101,25,3.1,snow,1.3);
 dot(98,102,2.5,'#ffe56a',1.25);
}
function carpet(){
 // Two raised corners, woven border, centre medallion and knotted fringe.
 const rug='M8 110L63 81Q81 106 110 104Q140 104 163 116Q183 125 198 118L208 133L145 156Q123 141 98 147Q75 151 57 134Q43 121 25 129Z';
 svg+='<defs><clipPath id="rug"><path d="'+rug+'"/></clipPath></defs>';
 for(let i=0;i<6;i++){
  const x=12+10*i,y=110-5.1*i;
  tube('M'+x+' '+y+'l-6 -5',2,'#ffd962',.8);
  dot(x-6.5,y-5.2,1.9,'#f6ae21',.85);
 }
 shape(rug,'#ec2337');
 svg+='<g clip-path="url(#rug)">';
 cel('M1 105Q33 117 75 119Q128 121 163 134L229 116L216 150L130 167L4 142Z','#b01143');
 ln('M6 108L22 123Q46 112 63 127Q79 143 99 141Q128 135 146 149L206 128',3.8,'#ffa920');
 ln('M13 107L64 82Q74 108 113 109Q153 109 169 122Q184 131 203 121',2.7,'#ffce49');
 ln('M25 120L70 96M145 143L191 126',2,'#ffc85c');
 ln('M36 115L50 104L62 103L57 111L44 110L56 99L66 99L61 105M147 139L150 132L160 134L162 128L172 131L174 125L184 128',1.35,'#ffd871');
 for(let i=0;i<6;i++)dot(80+8*i,134+Math.sin(i)*2,1.65,'#fff7a5');
 end();ln(rug,1.95);
 for(let i=0;i<6;i++){
  const x=150+10*i,y=153-3.8*i;
  tube('M'+x+' '+y+'l5 3',1.8,'#ffcf3d',.8);
  dot(x+5,y+3,1.65,'#ffce4d',.8);
 }
}
function apu(){
 W=1.9;
 const brown='#b76a35', caramel='#d78848', brownDark='#874128', jacket='#14a153', seam='#176538',
       cloth='#fff5cb', fold='#d9be7d', hair='#24202c';
 // Mirror the whole drawing toward the player's approach.
 move(212,0,0,-1,1);
 carpet();
 // Black loafers and crossed trouser legs.
 shape('M116 120Q128 122 135 125Q147 124 146 132Q139 138 117 134Z',hair);
 shape('M124 117Q150 115 155 119Q166 118 168 124Q159 131 139 130Z',hair);
 ln('M145 120L153 121M135 128L141 129',1.7,'#60596e');
 shape('M98 105Q99 99 123 99Q140 96 155 110L137 125Q110 128 99 124Z',fold);
 shape('M131 108L155 101Q170 97 173 108Q176 118 162 122L128 128L123 117Z',cloth);
 cel('M134 122Q164 116 172 108Q176 120 154 122L131 126Z',fold);
 shape('M102 103Q93 108 94 119Q94 134 108 135Q122 134 138 122L154 122L154 107Q127 105 118 113Z',cloth);
 cel('M96 121Q99 133 119 127L139 119L153 118L153 121L138 121Q109 142 96 129Z',fold);
 ln('M116 113L132 109M140 111L148 111M156 105L155 119',1.5);
 // Far arm at rest on the knee.
 tube('M123 74Q133 88 149 98',11,seam);
 shape('M142 100L149 92L152 94L146 102Z','#ffca35',1.45);
 shape('M147 102Q148 95 154 95Q160 93 161 98Q166 98 164 103L153 105Z',brown,1.7);
 ln('M157 99L156 103M161 99L161 102',1.3);
 shape('M99 68Q104 61 114 62Q127 64 130 75L133 103Q121 103 115 111L96 114L94 82Z',jacket);
 cel('M97 79Q103 87 103 105L114 99L114 109L97 112Z',seam);
 shape('M108 64L120 64Q129 70 129 81L129 103L116 109L111 90Z',hair,1.65);
 shape('M105 60L111 61L115 80L106 76L102 68Z',hair,1.65);
 shape('M122 62L126 65L131 80L125 75Z',hair,1.5);
 ln('M114 82L115 107L94 114M129 82L130 102',2,'#ffbb25');
 shape('M101 76L114 74L114 80L102 82Z',snow,1.1);
 ln('M104 79L111 77.7',1,'#b8342b');
 // High wave of dark hair, long upper lip and a gap-toothed grin.
 move(120,39,-6);
 shape('M-13 23Q-22 14 -20 3L-20 -16Q-12 -31 13 -25L18 -15L18 0L24 6L19 12Q22 22 7 24L4 24L4 35L-1 42L-8 32L-8 26Z',brown);
 cel('M-16 -12L-11 0L-10 18L0 30L0 37L-7 32L-7 25L-14 21L-19 4Z',brownDark);
 cel('M-4 -21L14 -20L16 -13Q10 -16 0 -12Z',caramel);
 shape('M-19 5L-23 -5Q-33 -12 -24 -21Q-22 -29 -13 -30Q-7 -39 11 -32Q25 -34 27 -26Q34 -20 27 -14Q20 -11 14 -19Q2 -25 -10 -16L-9 5L-14 10Z',hair);
 cel('M-23 -19Q-19 -29 -12 -27Q2 -36 17 -29Q7 -31 -5 -24Q-15 -26 -23 -19Z','#5c4e65');
 shape('M-14 -1C-22 -9 -27 0 -22 7Q-20 11 -15 9',brown,1.7);
 ln('M-20 3Q-19 0 -17 3L-19 5',1.25);
 oval(15,-4,6.2,7.1,'#fff',1.5);oval(2,-4,7.3,7.6,'#fff',1.6);
 dot(17.4,-3.5,1.7,ink);dot(4.6,-3.5,1.75,ink);
 ln('M-6 -12Q1 -18 8 -12M11 -13Q15 -17 20 -12',2.1);
 shape('M9 -5Q12 -3 22 4Q26 8 11 7',brown,1.6);
 ln('M14 3L18 5',1.2,caramel);
 shape('M-6 9Q7 8 20 12Q19 20 6 19Q-5 19 -6 9Z',snow,1.65);
 ln('M0 10L1 18M6 11L7 19M12 12L12 18',1.4);
 shape('M-9 11Q-6 3 3 7Q10 10 21 8Q28 6 32 12Q29 16 13 14L-1 10Z',brown,1.7);
 shape('M-9 8Q-5 2 4 5Q11 8 19 7L22 9Q15 12 3 9Q-6 6 -9 11Z',hair,1.1);
 ln('M-10 12Q-10 9 -8 8',1.3);
 end();
 // Foreground sleeve folds toward the opposite corner of the carpet.
 shape('M100 67Q96 66 91 74L76 91Q73 96 81 104L90 110L99 102L89 94L103 81',jacket);
 cel('M78 97Q87 102 96 101L89 108Z',seam);
 ln('M79 92L94 75',2,'#55d979');
 shape('M87 109L96 99L99 101L91 112Z','#ffce43',1.45);
 shape('M94 109Q92 104 100 103Q103 100 108 104Q115 104 113 109Q113 115 103 114Q97 115 94 109Z',brown,1.6);
 ln('M103 108L103 113M108 108L108 113M98 106Q106 107 106 104',1.25);
 end();
}

const drawings=[
 ['HeroBart',230,185,2,hero],['BloodBart',305,180,2,swimmer],
 ['Bartzilla',164,256,3,zilla],['TowerBart',176,308,2,climber]
];
if(process.argv[2]==='--proof'){
 if(!process.argv[3])throw Error('Supply the proof PNG path.');
 start(1600,1120,1);
 for(let row=0;row<4;row++){
  const [,w,h,,pose]=drawings[row];
  const zoom=Math.min(300/w,270/h);
  cel('M0 '+(row*280)+'h1600v280H0Z',['#9dccf9','#fdac9e','#9cdcee','#bebde3'][row]);
  for(let i=0;i<5;i++){
   move(160+320*i-zoom*w/2,140+row*280-zoom*h/2,0,zoom);pose(i);end();
  }
 }
 render(resolve(process.argv[3]));
}else{
 start(212,160,3);apu();render(join(out,'Apu.png'));
 start(128,128,4);portrait();render(join(out,'Life.png'));
 if(process.argv[2]==='--icons')process.exit(0);
 for(const [name,w,h,pixels,pose] of drawings)for(let i=0;i<=4;i++){
  start(w,h,pixels);pose(i);render(join(out,name+(i?'Run'+(i-1):'')+'.png'));
 }
}
