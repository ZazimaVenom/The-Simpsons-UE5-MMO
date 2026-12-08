/*
 * Bart's Nightmare • key drawings for the street, Temple and cartoon rooms.
 * Run node Tools/ToonCast/bart.cjs with Inkscape on PATH to render 19 RGBA frames.
 * --proof /tmp/poses.png draws the exposure sheet without writing to ArtSource.
 *
 * Uses the same local coordinate system, palette, contour and expression
 * primitives as FamilyCast/render.cjs. All frames are drawn at the same
 * baseline (the Stage's feet position) with a centre anchor for mirroring.
 */
'use strict';
const {join,resolve}=require('node:path');
const {spawnSync}=require('node:child_process');
const out=resolve(__dirname,'..','..','ArtSource');
const ink='#201827', skin='#ffdc25', low='#eda71b', light='#fff27e', white='#fffdf6',
      red='#f43d22', deep='#bd2019', blue='#1776d8', navy='#144ab6';
let svg;
function begin(w,h,k) {
 svg='<svg xmlns="http://www.w3.org/2000/svg" width="'+Math.round(w*k)+'" height="'+Math.round(h*k)+'" viewBox="0 0 '+w+' '+h+'" stroke-linecap="round" stroke-linejoin="round">';
}
function save(file){
 const p=spawnSync('inkscape',['--pipe','--export-filename='+file,'--export-background-opacity=0'],{input:svg+'</svg>',encoding:'utf8'});
 if(p.error||p.status) throw Error(p.error||p.stderr);console.log(file);
}
function group(t){svg+='<g transform="'+t+'">'}
function end(){svg+='</g>'}
function move(x,y,a=0,k=1){group('translate('+x+' '+y+') rotate('+a+') scale('+k+')')}
function path(d,c='none',w=2,s=ink){svg+='<path d="'+d+'" fill="'+c+'" stroke="'+(w?s:'none')+'" stroke-width="'+w+'"/>'}
function flat(d,c){path(d,c,0)}
function line(d,w=1.7,c=ink){path(d,'none',w,c)}
function oval(x,y,r,h,c,w=0,s=ink){svg+='<ellipse cx="'+x+'" cy="'+y+'" rx="'+r+'" ry="'+h+'" fill="'+c+'" stroke="'+(w?s:'none')+'" stroke-width="'+w+'"/>'}
function dot(x,y,r,c,w=0){oval(x,y,r,r,c,w)}
function tube(d,c,w,edge=1.8){line(d,w+2*edge,ink);line(d,w,c)}
function head(mode,f){
 const scare=mode===2, weary=mode===0, focus=mode===1;
 // Tilt the flat top back and carry the near cheek into the mouth line.
 path('M-13 34L-13 19Q-23 13 -24 3L-31 -45L-24 -39L-20 -48L-14 -41L-10 -49L-4 -42L1 -50L6 -43L11 -50L15 -43L20 -50L23 -42L29 -48L28 -38L34 -42L32 -18Q33 -10 29 4L35 14Q38 18 31 19Q30 25 24 27L12 27L13 34Q0 38 -13 34Z',skin,2.25);
 flat('M-29 -41L-22 -34L-18 -7Q-17 5 -10 15L-8 23L-7 33L-12 32L-12 18Q-22 13 -23 3Z',low);
 flat('M12 27L3 23Q7 31 12 31Z',low);
 line('M-17 -36L-14 -21',1.85,light);
 path('M-15 -1C-24 -7 -30 3 -24 10Q-20 15 -15 11',skin,1.9);
 line('M-23 4Q-19 0 -18 4Q-21 5 -18 8',1.4);
 for (const back of [1,0]){
  const x=back?23:5,y=back?-6:-5,r=(back?12.1:13.1)+(scare?.6:0);
  move(x,y,0,r/13);
  dot(0,0,13,'#ffffff',1.95);
  if(weary){
   // Let the heavy lids oscillate with his sleepy walk.
   const h=(f===1||f===5)?0:-1.9;
   path('M-12.9 -1.6 A13 13 0 0 1 12.35 -4.05Q0 '+h+' -12.9 -1.6Z',skin,1.65);
   dot(4.6,1.7,2.3,ink)
  }else{
   if(focus && f!==2) path('M-12 -5A13 13 0 0 1 12 -5L10 -2Q2 -1 -12 -5Z',skin,1.6);
   dot(scare?5.2:4.5,scare?-1.2:.9,scare?1.9:2.25,ink)
  }
  end();
 }
 path('M23 0C28 -1 39 0 37 6Q36 11 25 8',skin,1.9);
 if(scare){
  path('M7 13Q13 12 21 15Q28 17 34 17Q33 21 28 21Q24 21 22 26Q17 32 10 28Q6 25 7 13Z','#722032',1.65);
  path('M10 27Q12 22 21 25Q19 30 10 27Z','#f1807e',1.1);
  flat('M9 14Q13 12 18 15L23 17Q15 17 9 14',white);
  line('M5 15Q5 11 10 11M-8 -19Q-4 -23 1 -23M18 -23Q24 -24 27 -21',1.4);
 }else if(focus&&f===1){
  path('M7 17Q18 15 31 18Q25 18 23 23L10 22Z',white,1.6);line('M14 18L14 21M19 18V21',1.1)
 }else{
  line(weary?'M7 18Q16 18 31 18':'M5 20Q16 15 31 18',1.85);
  line(weary?'M6 20Q5 18 8 16':'M5 22Q3 21 5 18',1.5);
 }
}
function sneakers(x,y,a,far){
 move(x,y,a);
 path('M-10 -11L1 -11Q4 -8 13 -7Q19 -6 18 -1Q17 2 -10 0Q-13 -4 -10 -11Z',far?navy:blue,1.95);
 path('M-11 -4Q4 -2 18 -4L18 0Q5 2 -11 0Z',far?'#b4d6f6':white,1.5);
 line('M4 -9L2 -6M8 -8L6 -5',1.55,white);dot(-6.1,-7,2.3,white,1.1);
 end()
}
function boot(x,y,a,far){
 move(x,y,a);
 path('M-10 -16L3 -16L5 -9Q18 -10 17 -2Q13 1 -10 0Q-12 -4 -10 -16Z',far?'#753924':'#a2522c',1.9);
 flat('M-9 -15L-5 -15L-5 -4L-10 -4Z','#6e2c23');
 path('M-10 -4Q3 -2 17 -4L17 0Q2 1 -10 0Z','#5b3334',1.7);
 line('M1 -13H5M2 -10H6',1.4,'#f0ad56');
 line('M9 -7Q12 -8 14 -6',1.4,'#ef975d');
 end()
}
function leg(mode,far,bob,data){
 const [x,y,a,kx,ky]=data, hx=far?8:-9, hy=127+bob;
 const ankle=x+Math.sin(a*Math.PI/180)*8;
 const d='M'+hx+' '+hy+'L'+kx+' '+ky+'L'+ankle+' '+(y-9);
 if(mode===1){
  tube(d,far?'#824134':'#a85a39',16,1.9);
  line('M'+(kx-5)+' '+ky+'l'+(ankle-kx)+' '+(y-ky-11),2.4,'#743321');
  line('M'+(kx-3)+' '+(ky-2)+'l7 -1',1.6,'#743321');
  boot(x,y,a,far);
 }else{
  tube(d,far?'#edb51c':skin,10.8,1.9);
  const dx=(kx-hx)*.4, dy=(ky-hy)*.4;
  tube('M'+hx+' '+hy+'l'+dx+' '+dy,far?navy:blue,17.8,1.5);
  tube('M'+ankle+' '+(y-9)+'l'+(kx-ankle)*.32+' '+(ky-y+9)*.32,far?'#cadbe8':white,10.8,1.5);
  sneakers(x,y,a,far);
 }
}
function hand(x,y,angle,far,pose){
 move(x,y,angle,.95);
 const c=far?'#f9c21a':skin;
 if(pose==='splay'){
  path('M-5 -2Q-10 -12 -5 -10L0 -5L5 -12Q9 -15 9 -10L6 -5L13 -7Q18 -6 14 -2L8 0L13 2Q16 6 11 6L5 5Q0 10 -5 5Z',c,1.8);
  line('M-1 -4Q4 -2 2 2',1.4)
 }else if(pose==='loose'){
  path('M-4 -4Q-1 -8 4 -5L9 -7Q13 -7 12 -4L10 -2Q18 -2 15 2Q14 4 11 4Q13 7 9 8L1 7Q-7 6 -4 -4Z',c,1.85);
  line('M10 -2L6 -2M11 4L6 3',1.4);
 }else{
  path('M-6 -2Q-6 -9 2 -8Q8 -10 9 -5Q13 -3 10 1Q11 6 6 6Q4 10 -2 7Q-8 5 -6 -2Z',c,1.85);
  line('M-3 -3Q-1 -7 4 -4Q7 -1 1 0M10 1L5 1M6 6L3 4',1.5)
 }
 end()
}
function arm(mode,far,pose){
 const [ex,ey,x,y,a,palm]=pose, ax=far?13:-14, ay=98;
 const d='M'+ax+' '+ay+'L'+ex+' '+ey+'L'+x+' '+y;
 if(mode===1){
  tube(d,far?'#67302b':'#8c4430',15.5,1.75);
  line('M'+(ax-4)+' '+(ay-1)+'Q'+(ex-7)+' '+(ey-5)+' '+(ex-4)+' '+ey,2.5,'#bb6940');
  line('M'+(ex-4)+' '+(ey-4)+'l6 3',1.5,'#5f2d2b');
  move(x,y,Math.atan2(y-ey,x-ex)*180/Math.PI);
  path('M-9 -8H-4V8H-9Z','#5d2a24',1.3);end();
 }else{
  tube(d,far?'#efb11e':skin,10.6,1.9);
  move(ax,ay,Math.atan2(ey-ay,ex-ax)*180/Math.PI-90);
  path('M-9 12L-10 1C-10 -11 8 -12 9 0L10 12Q1 10 -9 12Z',far?deep:red,1.8);
  flat('M-8 11L-9 1Q-9 -5 -4 -6Q-6 3 -2 10Z',deep);
  line('M-4 -6Q0 -9 4 -5',1.6,'#ff8055');
  end();
 }
 hand(x,y,a,far,palm)
}
function torso(temple){
 if(!temple){
  path('M-20 117L19 117Q23 127 20 133Q4 137 -21 132Z',blue);
  path('M-12 88Q-2 92 12 88C26 95 18 108 25 122Q4 128 -22 123C-19 114 -25 92 -12 88Z',red,2.2);
  flat('M-15 93Q-9 107 -8 118Q10 124 23 120L23 122Q3 127 -21 122Q-18 105 -15 93Z',deep);
  line('M-9 90Q0 96 12 90',1.3,deep);
 }else{
  // Two-tone field jacket, shirt, belt buckle and crossing satchel strap.
  path('M-18 119H19L20 134Q4 137 -21 132Z','#995334');
  path('M-17 89Q0 92 12 87Q23 93 23 123L-14 125Z','#ffe8a9');
  flat('M-10 90L9 96L16 116L6 120Z','#e5ab64');
  path('M-19 119Q2 122 22 118L22 125Q8 129 -19 126Z','#592820',1.7);
  path('M10 119H19V126H10Z','#ffb730',1.4);line('M13 122H18',1.35,'#a75620');
  path('M-13 87L-4 88L1 125Q-14 133 -26 127Q-21 115 -24 99Z','#8c422c',2);
  path('M-16 92L-11 85L-3 88L1 114L-13 103L-9 99Z','#bc7041',1.6);
  path('M9 86L16 87Q24 90 23 105L27 125L22 126L19 105Z','#83422c',1.8);
  path('M14 88L20 92L17 97L21 99L19 105L9 87Z','#bc7041',1.4);
  tube('M-11 88Q-2 104 22 116','#693627',4.4,1.3);
  line('M-9 88Q-2 102 22 115',1,'#d78148');
  path('M-1 100L4 96L9 101L4 105Z','#f6c055',1.3);
 }
}
function coil(x,y,a,f){
 move(x,y,a);
 // Coiled expedition rope swings around the hand, independently of the torso.
 const tail=f===0||f===1?'M8 5Q7 14 -2 16L-8 21':'M7 3Q10 13 -1 16L-6 19';
 line(tail,3.7,ink);line(tail,1.7,'#8d553b');
 for(const [dx,dy,r] of [[0,0,12],[.8,.8,8.6]]){
  oval(dx,dy,r,r-1,'none',4.6,ink);oval(dx,dy,r,r-1,'none',1.85,'#99623f');
 }
 line('M4 -11Q9 -10 11 -5',1.55,'#ffbd70');
 end()
}
// Poses are [lift, spine angle, head angle, far & near legs, far & near arms].
// Leg keys are [heel x/y, sole angle, knee x/y]. Arm keys use elbow and wrist.
// Keep the grounded foot in contact while the pelvis rises and falls.
const street=[
 [0,-3,-5,[12,166,0,13,142],[-12,166,0,-9,144],[16,114,15,126,40],[-25,113,-14,121,45]],
 [2,-4,-5,[-15,154.5,43,4,145],[9,166,0,9,145],[15,112,8,130,84,'loose'],[-16,116,-7,132,70,'loose']],
 [0,-2,-6,[-24,154,45,-1,143],[13,166,0,9,144],[19,115,17,132,68,'loose'],[-19,115,-22,133,105,'loose']],
 [-2,0,-6,[-5,151,24,12,136],[3,166,0,3,144],[23,111,30,129,55,'loose'],[-25,112,-33,127,110,'loose']],
 [-3,1,-6,[23,161,-12,17,135],[-16,163,12,-9,142],[24,112,32,128,40,'loose'],[-27,110,-35,125,115,'loose']],
 [2,0,-5,[16,166,0,14,145],[-18,154,45,-1,145],[20,114,26,131,63,'loose'],[-25,111,-34,128,113,'loose']],
 [0,-2,-5,[8,166,0,7,143],[-23,154,43,-5,140],[17,114,20,133,67,'loose'],[-24,115,-26,132,99,'loose']],
 [-2,-3,-6,[0,166,0,3,144],[-3,150,24,12,136],[14,114,11,130,92,'loose'],[-20,115,-12,132,65,'loose']],
 [-3,-4,-6,[-17,163,12,-6,140],[20,161,-12,13,135],[10,113,7,128,96,'loose'],[-16,114,-3,128,57,'loose']]
];
const temple=[
 [1,3,-1,[-13,166,0,-8,146],[9,166,0,12,144],[27,109,33,121,10],[-17,118,7,122,10]],
 [3,3,-5,[9,166,0,16,144],[-15,166,0,-8,147],[24,109,33,120,0],[-16,117,5,122,8]],
 [-2,2,-2,[5,166,0,10,143],[-14,158,22,3,137],[28,109,32,120,-10],[-16,114,7,117,-8]],
 [-1,-2,3,[-16,166,0,-4,143],[15,166,0,12,146],[20,115,19,127,71],[-19,114,-19,131,83]],
 [1,-1,0,[-9,157,25,9,139],[6,166,0,5,144],[22,115,22,128,74],[-18,116,-14,132,70]]
];
const rooms=[
 [0,-3,-4,[12,166,0,14,145],[-10,166,0,-8,145],[15,114,17,129,70],[-20,115,-18,133,83,'loose']],
 [4,6,1,[-43,155,27,-25,146],[23,163,-20,14,144],[18,107,27,118,19,'loose'],[10,104,41,103,-8,'splay']],
 [1,8,-9,[11,166,0,13,146],[-17,152,37,8,141],[27,105,42,108,10],[-34,92,-54,88,178,'loose']],
 [-4,1,-4,[4,156,25,15,132],[-17,160,23,-6,141],[27,90,39,82,-16,'loose'],[9,85,36,72,-37,'splay']],
 [0,-6,-4,[29,165,-11,18,139],[-2,157,23,14,136],[29,111,38,125,27],[-33,110,-26,129,55,'splay']]
];
const walks=[['Bart',352,street],['TempleBart',312,temple],['ItchyBart',424,rooms]];
function draw(mode,key){
 const [bob,angle,tilt,farLeg,nearLeg,farArm,nearArm]=walks[mode][2][key];
 leg(mode,true,bob,farLeg);leg(mode,false,bob,nearLeg);
 group('translate(0 '+bob+') rotate('+angle+' 0 128)');
 arm(mode,true,farArm);torso(mode===1);
 move(1,57,tilt,.953);head(mode,key);end();
 if(mode===1){
  const down=key>=3;
  coil(nearArm[2]+(down?-5:9),nearArm[3]+5,down?key===3?22:8:key===2?-16:-7,key);
 }
 arm(mode,false,nearArm);
 end();
}
if(process.argv[2]==='--proof'){
 begin(147*9,182*3,1.2);
 flat('M0 0H1323V546H0Z','#90afd8');
 for(const [m,[,w,seq]] of walks.entries()){
  line('M0 '+(m*182+171)+'h1323',.75,'#f7ecd7');
  seq.forEach((_,f)=>{move(72+147*f,5+182*m);draw(m,f);end()})
 }
 save(resolve(process.argv[3]))
}else{
 for(const [m,[name,width,seq]] of walks.entries()) for(let i=0;i<seq.length;i++){
  begin(width/3,512/3,3);move(width/6,0);draw(m,i);end();
  save(join(out,name+(i?'Run'+(i-1):'')+'.png'))
 }
}
