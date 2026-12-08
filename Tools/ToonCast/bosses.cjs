/*
 * Bartman's five encounters and the top of Bartzilla Tower.
 * Original vector character, costume and vehicle drawings.
 * Run node Tools/ToonCast/bosses.cjs with Inkscape on PATH.
 * Use --proof /tmp/cast.png for a plate without changing any game art.
 */
'use strict';
const {join,resolve}=require('node:path');
const {spawnSync}=require('node:child_process');
const out=resolve(__dirname,'..','..','ArtSource');
const ink='#221a2d',skin='#ffdb24',shade='#eda51e',lit='#fff277',white='#fffdf9',ice='#b2f8ff',aqua='#37eae3';

let svg;
function begin(w,h,k) {
 svg='<svg xmlns="http://www.w3.org/2000/svg" width="'+Math.round(w*k)+'" height="'+Math.round(h*k)+'" viewBox="0 0 '+w+' '+h+'" stroke-linecap="round" stroke-linejoin="round">';
}
function save(file){
 const p=spawnSync('inkscape',['--pipe','--export-filename='+file,'--export-background-opacity=0'],{input:svg+'</svg>',encoding:'utf8'});
 if(p.error||p.status) throw Error(p.error||p.stderr);console.log(file);
}
function group(t,op=1){svg+='<g transform="'+t+'" opacity="'+op+'">'}
function end(){svg+='</g>'}
function move(x,y,a=0,k=1,j=k){group('translate('+x+' '+y+') rotate('+a+') scale('+k+' '+j+')')}
function path(d,c='none',w=2,s=ink){svg+='<path d="'+d+'" fill="'+c+'" stroke="'+(w?s:'none')+'" stroke-width="'+w+'"/>'}
function flat(d,c){path(d,c,0)}
function line(d,w=1.7,c=ink){path(d,'none',w,c)}
function oval(x,y,r,h,c,w=0,s=ink){svg+='<ellipse cx="'+x+'" cy="'+y+'" rx="'+r+'" ry="'+h+'" fill="'+c+'" stroke="'+(w?s:'none')+'" stroke-width="'+w+'"/>'}
function dot(x,y,r,c,w=0){oval(x,y,r,r,c,w)}
function tube(d,c,w,edge=1.8){line(d,w+2*edge,ink);line(d,w,c)}
function eye(x,y,r,blink=0,off=-.29){
 dot(x,y,r,'#fff',1.8);
 if(blink) {
  move(x,y,blink*12,r/12);
  path('M-12 0A12 12 0 0 1 12 0L-12 0Z',skin,1.8);end()
 }
 dot(x+off*r,y+(blink?.25:.05)*r,Math.max(1.8,r*.18),ink);
}
function ear(x,y,k=1){
 move(x,y,0,k);path('M-4 -5C2 -10 9 -7 8 1C8 6 2 9 -3 6',skin,1.8);
 line('M5 0Q3 -4 0 0Q3 -1 2 3',1.4);end();
}
function nose(x,y,k=1){
 move(x,y,0,k);path('M3 -2Q-9 -5 -11 0Q-13 7 2 5',skin,1.75);end();
}
function fingerTips(x,y,k=1){
 move(x,y,0,k);
 path('M-11 3Q-11 -5 -7 -5Q-4 -10 1 -7Q6 -8 7 -5Q12 -5 11 1Q11 6 8 6Q5 9 2 7Q-1 9 -5 6Q-10 8 -11 3Z',skin,2);
 line('M-5 6L-5 0M2 7L2 1M8 6L8 0',1.5);end()
}
function saucerHalo(){
 group('',.26);path('M27 96C25 -21 190 -20 190 96Z','#5ee3ff',2.5);end();
 line('M27 90C29 -21 184 -21 190 90',2.6);
 line('M30 91C32 -17 181 -17 187 91',3.1,'#a5f7ff');
 line('M41 62Q47 42 63 31M69 26L75 23',4.6,white)
}
function saucer(burns){
 const hi=burns?'#ffd356':'#e596ff',body=burns?'#ffa128':'#9b59d4',dim=burns?'#ce5f1d':'#633e94';
 const glow=burns?'#aeff31':aqua;
 // Three vitreous landing lights and a deep metal rim.
 for(const [x,y,s] of [[64,130,.79],[151,130,.79],[107.5,137,1]]){
  move(x,y,0,s);
  path('M-20 0Q-16 18 0 18Q16 18 20 0Z',glow,2.3);
  flat('M-14 3Q-8 19 6 15L16 3Z',burns?'#62dc2d':'#1e9ee8');line('M-10 9L-6 12',2.5,white);
  end()
 }
 path('M31 106Q44 143 107 143Q173 143 184 106Z','#374870',2.8);
 line('M58 131Q108 150 157 131',2.7,glow);
 path('M5 105Q11 92 34 80Q112 98 180 80Q203 91 210 105L207 112C184 134 32 134 8 112Z',body,2.7);
 flat('M7 106C51 125 156 125 208 106L205 112C180 132 39 132 10 112Z',dim);
 line('M9 105C53 125 162 124 206 105',2.1);
 line('M14 101Q23 93 34 89M194 96L199 100',3.2,hi);
 path('M29 78Q109 95 186 78L188 88Q104 108 28 88Z',hi,2.4);
 line('M39 84Q62 90 86 90',2.15,white);
 for(const [x,y,a] of [[28,103,15],[62,110,6],[153,110,-6],[187,103,-15]]){
  move(x,y,a);oval(0,0,10,5,ink,1);oval(0,-.4,7.5,3.6,glow);oval(-2,-1,3,1.2,white);end()
 }
 if(!burns){
  move(107,109);oval(0,0,23,15,dim,2.3);
  path('M0 -11L4 -4L14 -4L7 2L9 10L0 6L-9 10L-7 2L-14 -4L-4 -4Z','#ffe45d',1.8);end();
 }else{
  move(107,108);dot(0,0,18,'#282435',2.4);dot(0,0,3,glow);
  for(let i=0;i<3;i++){move(0,0,i*120);flat('M-2.6 -4.7L-7.4 -12.5A14.5 14.5 0 0 1 7.4 -12.5L2.6 -4.7Q0 -6 -2.6 -4.7Z',glow);end()}end()
 }
}
function twin(x,y,which){
 move(x,y,which?3:-3,.94);
 // Sherri and Terri wear matching purple pageboys, white beads and pink shifts.
 path('M-27 1Q-31 -26 -5 -30C29 -35 32 -14 32 8L34 27L26 24L24 30L18 25L10 29L-22 28L-31 24Z','#794198',2.4);
 path('M-10 23L11 22Q26 26 28 55H-26Q-28 26 -10 23Z',which?'#ed529d':'#fe83b2',2.1);
 path('M-20 -16L21 -17L21 5Q18 17 8 21L10 30Q2 36 -10 30V23Q-25 23 -24 14L-27 12L-25 -1Z',skin,2);
 flat('M19 -12H11Q18 16 -4 21L-3 29L8 31L7 20Q20 14 19 -12Z',shade);
 for(let xx=-12;xx<=12;xx+=6)dot(xx,33-xx*xx/35,3.1,white,1.3);
 for(const xc of [-21,-6]){
  for(let j=-1;j<=1;j++)line('M'+(xc+j*5-1)+' -8l'+(j*2-2)+' -5',1.6);
  eye(xc,-2,10,0,which?-.22:-.38)
 }
 nose(-23,4,.76);ear(17,8,.8);
 path('M-31 -13Q-31 -31 -3 -32Q27 -34 30 -13L29 11L22 22L21 3L15 5L13 -13L6 -9L2 -14L-5 -10L-8 -15L-16 -11L-19 -15L-26 -11Z','#9862b5',1.9);
 flat('M11 -27Q25 -24 29 -12V10L23 18L22 2L16 3L15 -16Q22 -20 11 -27Z','#714094');
 line('M-22 -20Q-14 -26 -5 -25M0 -25L5 -25',2.7,'#dfa2f2');
 line('M-29 -7L-34 -10M-31 -4L-35 -5M3 -6L7 -9M4 -3L8 -4',1.65);
 if(which)path('M-23 13Q-13 15 -6 10Q-10 24 -23 13Z','#9a2c48',1.5);
 else line('M-23 14Q-14 16 -6 11M-7 10L-5 13',1.65);
 end();
}
function twins(){
 saucerHalo();oval(107.5,79,79,12,'#503271',2);
 twin(77,45,false);twin(137,45,true);
 saucer(false);fingerTips(61,85,.82);fingerTips(156,85,.82)
}
function balloon(x,y,a,col,dim,s){
 move(x,y,a,s);path('M-3 31L-6 38L6 38L2 31Z',col,1.8);
 path('M0 34C-23 30 -40 -17 -15 -30C6 -43 31 -28 27 -4Q23 27 0 34Z',col,2.3);
 flat('M14 -29C34 -19 26 22 0 33L-10 26Q16 23 20 -5Q22 -22 14 -29Z',dim);
 line('M-18 -10Q-16 -20 -9 -23M-5 -25L-1 -26',4,white);end()
}
function barney(){
 // Short balloon cords are silhouette lines. They attach behind the basket.
 for(const [x,y,ex] of [[22,68,78],[50,72,78],[178,63,138],[191,72,138],[156,64,133]])line('M'+x+' '+y+'L'+ex+' 123',2.4);
 balloon(58,40,-16,'#ffa72b','#ee5628',1.02);
 balloon(155,42,12,'#83ecbf','#36b4bb',1.1);
 balloon(31,56,-11,'#ed3787','#bc2565',.94);
 balloon(182,54,15,'#8e67fa','#642cbe',.97);
 move(111,53);
 path('M-18 12C-33 11 -46 28 -41 61L-37 79H41C50 26 34 13 17 11Z','#fa8c91',2.6);
 flat('M38 33Q36 60 5 69L39 71Q43 46 38 33','#dc485d');
 line('M-11 40L-7 61',2,'#992d41');dot(-7,51,1.7,'#882942');
 path('M-24 21L-13 14H14L22 20L3 37L-8 30L-19 38Z','#f57689',1.9);
 // A round muzzle with a few uneven beard dots, a stray forelock and a pink polo.
 path('M-31 -14Q-32 -35 -14 -39L23 -36Q38 -24 31 -6Q38 16 22 24L20 30Q9 35 -11 29L-22 19L-33 7Z',skin,2.4);
 flat('M26 -26Q32 16 12 23L7 30L20 29L21 23Q38 14 30 -11Z',shade);
 path('M-33 -20L-42 -27L-34 -31L-39 -39L-25 -37L-25 -46L-12 -43L-7 -49L2 -44L14 -48L18 -42L29 -43L28 -35L38 -31L33 -24L39 -17L31 -13L30 -5L20 -8L17 1L9 -10L3 -23L-4 -19L-11 -24L-18 -19L-24 -22Z','#b76d28',2.4);
 flat('M-32 -36L-20 -33L-21 -41L-10 -38L-6 -44L1 -40L12 -43L16 -38L-1 -35L-13 -36L-22 -31Z','#f9b141');
 ear(26,0,1.1);path('M-33 1C-49 6 -45 28 -24 31C-8 38 12 29 13 14Q10 0 -3 0Z','#d3a472',2.1);
 eye(-28,-9,12,-.5);eye(-9,-8,13,-.7);nose(-28,-1,1.36);
 path('M-38 13Q-20 19 1 12Q-3 28 -20 27Q-34 27 -38 13Z','#642133',1.8);
 path('M-27 25Q-21 19 -12 24Q-18 29 -27 25Z','#ed7087',1.35);
 path('M-36 14Q-24 18 -18 16L-19 21L-28 20L-28 17L-31 19Z',white,1.1);
 for(const [x,y] of [[2,5],[5,9],[7,15],[1,22],[-5,27],[-32,8],[-38,9],[-13,9],[-5,9]])dot(x,y,.96,'#64422d');
 // One hand grips an overflowing root beer float.
 tube('M-36 46L-50 48L-59 35',skin,14);
 path('M-45 50L-31 41L-37 30Q-48 31 -49 40Z','#ff99a2',2);
 move(-62,32,-10);path('M8 -9Q26 -12 23 4Q23 13 9 13',ice,4);path('M-14 -15L15 -15L13 16H-12Z','#ffd84e',2.3);
 line('M-8 -6L-7 11M1 -4V11',2.2,'#e88722');
 path('M-14 -10Q-22 -13 -17 -20Q-15 -24 -9 -22Q-7 -30 1 -26Q9 -28 11 -22Q21 -21 17 -13Q18 -10 11 -10Q12 -2 8 -1Q3 0 3 -10L-9 -11Q-11 -8 -14 -10Z',white,1.9);end();
 fingerTips(-46,38,.8);end();
 path('M64 110H158L150 148Q114 160 71 148Z','#c97b31',2.6);
 flat('M68 126L75 146L112 152L111 126Z','#ffbc48');
 for(const x of [79,95,111,127,143])line('M'+x+' 123L'+(x+(111-x)*.17)+' 149',1.7,'#8f4e2d');
 line('M71 135Q109 142 151 135M72 142Q111 149 150 142',1.7,'#8f4e2d');
 path('M61 107Q110 114 159 107L158 119Q111 126 63 119Z','#fca647',2.4);
 line('M68 112L97 115',2.2,'#ffe780');fingerTips(141,113);
}
function smithers(encore){
 const main=encore?'#23ab79':'#f44837',dark=encore?'#13735f':'#b22231',shine=encore?'#82ef97':'#ffa150';
 const trim=encore?'#ffc52d':'#fff3d7', trimLow=encore?'#ed7a21':'#d7a583';
 // Tail rudders, gondola and polished motor.
 path('M149 76L179 39L205 41L195 88L203 135L172 135L146 106Z',main,2.6);
 path('M164 58L187 28H208L196 68Z',main,2.3);
 path('M171 55L188 33L194 33L184 53Z',trim,1.45);
 path('M156 109L180 133H199L189 111Z',dark,2.2);
 path('M55 122L69 149H122Q138 144 145 123Z','#32405c',2.7);
 for(const x of [77,95,113]){oval(x,139,6.5,6,ice,1.8);line('M'+(x-3)+' 141l5 -4',1.75,white)}
 path('M175 74L194 71V111L175 104Z','#39435d',2.3);
 oval(194,91,7,21,'#ffe09a',2.1);oval(197,91,4,15,ink);line('M204 81L210 77M205 91L211 91M204 101L210 106',2.6,shine);
 // Character silhouette and open cockpit. The second sortie gets an aviator cap.
 oval(92,77,56,16,'#423044',2.3);
 move(94,44,encore?-6:0);
 path('M-15 12Q-44 16 -48 43L39 48Q33 11 10 13Z','#198b66',2.4);
 path('M-22 17L-5 42L7 17Z',white,1.9);
 path('M-24 13L-33 24L-25 25L-29 31L-10 43Z','#5cbe8c',1.65);
 path('M15 10L-1 39L17 31L14 25L23 22Z','#62bb8d',1.65);
 path('M-32 -14Q-32 -31 -4 -32C22 -35 32 -20 22 -1Q19 10 10 12L10 19Q-4 27 -19 21L-19 16Q-30 17 -31 11L-35 7L-32 -1Z',skin,2.1);
 flat('M17 -21L21 -12Q19 9 7 11L7 18L-1 20L0 12Q9 10 10 -12Z',shade);
 path('M-31 -15L-36 -26L-30 -25L-29 -31L-24 -29L-20 -35L-16 -31L-8 -37L-5 -33L3 -37L8 -34L16 -36L22 -31L30 -30L29 -24L36 -17L30 -14L34 -8L29 -4L30 2L20 9L15 -1L8 0L7 -15L-1 -12L-6 -17L-12 -14L-15 -19L-22 -16L-24 -20Z','#656577',2.2);
 line('M-23 -25L-18 -28L-15 -26L-10 -29M-3 -28Q8 -32 17 -27',2.1,'#9fa6ae');
 ear(18,1,.93);
 for(const [x,r] of [[-30,10.7],[-6,12.1]]){
  dot(x,-7,r,white,3.3);
  if(encore){
   move(x,-7,x===-30?12:-12,r/12);
   path('M-11 -3A12 12 0 0 1 11 -3L-11 -3Z',skin,1.5);end()
  }
  dot(x-4.4,-6,2.15,ink)
 }
 line('M6 -7L16 -3',3.2);nose(-24,1,1);
 if(!encore)line('M-31 9Q-22 12 -14 8M-15 6L-13 9',1.85);
 else path('M-31 9Q-22 6 -14 9L-15 13Q-24 11 -31 13Z',white,1.5);
 move(-1,-5);path('M-9 24Q-26 12 -25 25Q-26 37 -10 30Q7 38 6 25Q5 14 -9 24Z','#a262c3',2);
 dot(-10,27,4.2,'#cb83d7',1.5);end();
 if(encore){
  path('M-32 -23Q-16 -47 11 -38Q29 -35 32 -15L28 -2L19 -8L14 -20Z','#5a3840',2.3);
  line('M-3 -38L1 -23',3,'#c8884f');
  path('M-25 -25L-47 -22Q-51 -17 -31 -18L2 -21L11 -25Z','#925333',2);
  dot(11,-30,5,trim,1.5)
 }
 end();
 // Blunt red blimp, then an emerald express with gilt fins.
 path('M5 95C7 64 56 62 99 68Q154 72 180 87L180 99Q163 124 110 133C64 141 4 135 5 95Z',main,2.9);
 flat('M8 99Q41 132 106 117Q147 107 178 91L178 99Q155 128 89 134Q14 137 8 99Z',dark);
 line('M16 84Q27 72 52 73M62 73H66',3.8,shine);
 path('M14 117Q56 131 111 110L167 82L177 87L107 123Q47 139 19 123Z',trim,2);
 for(let i=0;i<3;i++)line('M'+(120+i*12)+' 86l6 5l-6 6',2.8,trim);
 move(75,100,-4);oval(0,0,26,23,dark,2.3);oval(0,0,22,19.5,trim,1.65);
 if(!encore){
  // A winged S.
  line('M9 -10C4 -17 -9 -13 -9 -6Q-9 -1 0 0Q11 1 10 7C9 15 -6 16 -10 10',6.4,ink);
  line('M9 -10C4 -17 -9 -13 -9 -6Q-9 -1 0 0Q11 1 10 7C9 15 -6 16 -10 10',3.2,main)
 }else{
  path('M-12 -11H12V-7H9V7H12V11H-12V7H-9V-7H-12ZM-3 -7V7H3V-7Z',main,1.7)
 }
 end();
 path('M174 86L205 79L210 85L193 97L173 99L162 94Z',trim,2.3);
 line('M169 94L193 90',2.1,trimLow);
 fingerTips(47,68,.86);fingerTips(114,72,.90)
}
function burns(){
 saucerHalo();oval(107.5,79,79,11,'#403465',2.1);
 move(116,48,-6);
 // Thin shoulders, tucked elbows and the tented fingertips of a familiar schemer.
 path('M-8 9L17 6Q36 8 43 45L-34 44Q-26 15 -8 9Z','#177d71',2.3);
 path('M-12 13L-27 20L-21 22L-24 26L-11 43L11 17Z','#4eb899',1.8);
 path('M-8 11L-1 39L15 13Z',white,1.8);
 path('M-4 21L-10 25L-6 30L-9 42L-1 43L0 30L4 25Z','#ef5548',1.5);
 path('M-24 -13C-24 -39 19 -47 29 -21Q35 -4 13 9L15 18L4 24L-7 18L-5 11Q-16 14 -23 10L-31 9Q-37 4 -29 0Z',skin,2.1);
 flat('M23 -26Q29 -1 6 6L5 19L13 17L11 8Q34 -6 23 -26',shade);
 line('M-12 -25Q-4 -31 3 -30',3,lit);
 path('M20 -11L33 -21L32 -17L40 -17L35 -12L39 -9L34 -6L36 0L31 -1L29 4L26 2L21 10L16 8Z','#afcde0',1.8);
 line('M26 -6L33 -11M27 -1L31 -5',1.4,'#6f8fbc');ear(16,-1,.91);
 eye(-28,-11,10,1);eye(-10,-10,11,-1);
 // Heavy lids, hooked nose and cheek wrinkles.
 path('M-38 -19Q-34 -20 -26 -15L-21 -11L-34 -15Z','#979cba',1.65);
 path('M-20 -11Q-14 -21 2 -21L-2 -17L4 -16L-11 -13Z','#a7b8d1',1.7);
 path('M-19 -7Q-25 -5 -42 5Q-48 12 -37 11Q-24 10 -15 1',skin,2.1);
 line('M-27 9Q-17 11 -10 4M-12 3L-7 7M4 -10L8 -12M4 -6L9 -5M-14 12L-8 11',1.55);
 tube('M27 21L18 38L-10 30','#158273',13);
 path('M-18 23L-8 24L-11 36L-19 33Z',white,1.7);
 path('M-12 25L-25 18L-32 12Q-36 10 -36 15L-29 25L-42 14Q-47 13 -45 18L-40 27Q-40 34 -34 36L-21 38L-14 33Z',skin,1.9);
 line('M-29 25L-23 28M-39 20L-30 30M-38 26L-33 32',1.4);end();
 saucer(true)
}
function kong(){
 // The tower uses a 46x42 hit area. Keep the silhouette inside it on each side.
 const fur='#503653',dark='#352538',hi='#87536c';
 move(92,0);
 path('M-62 143Q-81 134 -68 109L-84 114L-76 91L-84 94Q-79 72 -63 66L-70 60L-44 53Q-28 30 0 36Q37 26 49 56L74 68L65 71Q84 74 87 102L79 99L87 116L73 112Q82 136 64 145Z',fur,3.1);
 flat('M-34 70Q-63 84 -64 122L-60 140H67L71 101L75 103L66 82Q62 114 42 126L6 105Z',dark);
 flat('M-61 64L-41 58L-32 44L-25 53L-47 72L-63 80L-56 69Z',hi);
 path('M-43 99Q-61 122 -36 148L42 146Q53 124 39 99L23 82L-20 76Z','#bd795b',2.6);
 path('M-36 117Q-18 103 0 114Q20 101 35 119M0 115V128', 'none',1.9,'#8d4b41');
 // Legs planted astride the summit with bare toes.
 for(const s of [-1,1]){
  move(0,0,0,s,1);
  path('M18 134Q31 104 57 111Q73 119 60 143L43 151L17 152L20 145L9 144Z',fur,2.6);
  flat('M33 121Q55 102 62 124Q53 119 48 125L46 121L38 129Z',hi);
  path('M27 145Q37 131 46 139Q67 137 70 148L62 157Q49 165 27 161Q16 159 20 153Z',skin,2.3);
  for(const [x,y,r] of [[58,152,8],[49,154,8.4],[38,155,8.8]]){
   oval(x,y,r,8,skin,1.8);oval(x+1,y+2,4,2.4,'#fff1bb',1.1)
  }
  end()
 }
 path('M-35 72L-46 81L-36 84L-40 97L-24 94L-15 108L-3 93L12 108L20 91L36 97L32 84L46 80L30 70Z',white,2.5);
 // Bald scalp, two strands and the familiar M at the temple.
 move(0,52.5,-4,1.09);
 path('M-33 -6Q-34 -37 -9 -40Q23 -45 29 -20L32 6L24 32L-13 35L-36 15Z',skin,2.55);
 flat('M17 -34Q24 -22 18 -5L13 15L25 22L31 6L28 -18Q25 -29 17 -34Z',shade);
 line('M-21 -36Q-9 -52 10 -38M-11 -40Q5 -51 18 -35',2.05);
 line('M16 1L20 -12L25 1L29 -12L33 0',2.15);ear(29,7,1.16);
 path('M-32 2Q-20 -3 -5 0Q15 2 18 19Q19 37 -5 39C-24 41 -43 35 -44 22Q-46 9 -32 2Z','#d79c71',2.25);
 flat('M14 13Q14 35 -10 35Q-34 35 -43 24Q-39 40 -6 38Q19 37 16 18Z','#b97255');
 path('M-38 17Q-21 11 4 17Q8 34 -13 33Q-29 34 -38 17Z','#662135',2);
 path('M-37 17Q-23 12 2 17L0 22Q-2 25 -4 20L-27 20L-30 25Z',white,1.45);
 path('M-26 29Q-20 23 -8 28Q-5 33 -15 32Q-21 32 -26 29Z','#ef6876',1.3);
 line('M3 14Q8 16 8 21',1.7);
 eye(-27,-6,12,1,-.2);eye(-7,-5,13,-1,-.12);nose(-26,3,1.3);
 line('M-36 -13Q-29 -10 -17 -8M-16 -7Q-7 -9 4 -14',2.15);
 line('M-12 -24L-5 -26M-14 -21L-4 -22',1.4,'#c87d2c');end();
 // Huge curved knuckles frame the face clear of the health meter.
 for(const s of [-1,1]){
  move(0,0,0,s,1);
  path('M41 72Q55 76 61 91L78 79L83 100Q91 114 83 130Q74 142 55 133L47 139L47 130Q27 121 34 101L28 108Q26 90 41 72Z',fur,2.65);
  flat('M36 111L40 96L46 101L44 91L57 98Q50 98 48 108L45 105Z',hi);
  // Ripped sleeve edge.
  path('M42 86L48 94L53 90L58 99L64 94L73 99L75 91L83 94L84 77L50 70Z',white,2.1);
  move(65,s===1?55:58,s*6);
  path('M-16 -8C-18 -22 -10 -27 -4 -22Q0 -29 7 -23Q14 -25 16 -16Q23 -15 21 -5L21 6Q22 16 13 24L14 31L-14 29L-14 20Q-25 11 -21 0Z',skin,2.4);
  flat('M15 -14L19 -9L19 6Q19 16 11 23L12 29L-12 27L-12 22Q6 20 10 7Z',shade);
  line('M-4 -22L-3 -9Q0 -5 5 -8L7 -23M6 -8Q10 -4 15 -7L16 -16M15 -7Q17 -4 20 -6',1.8);
  path('M-13 16Q-26 12 -22 2L-14 -9Q-11 -13 -6 -10L5 -4Q11 1 3 5L-3 4Q-9 2 -8 8',skin,2);
  line('M-4 4Q-2 8 -4 12M0 4L7 8',1.45);
  line('M-13 -14L-11 -18M0 -17L0 -19',2.1,lit);end();end()
 }
 end();
}
const cast=[['Twins',twins],['Barney',barney],['Smithers',()=>smithers(false)],['SmithersEncore',()=>smithers(true)],['Burns',burns],['Boss',kong]];
if(process.argv[2]==='--proof'){
 begin(645,338,2);
 flat('M0 0H645V338H0Z','#91abd0');
 cast.forEach(([name,draw],i)=>{move(i%3*215+(i===5?15:0),Math.floor(i/3)*170);draw();end()});
 save(resolve(process.argv[3]))
}else{
 for(const [name,draw] of cast){
  if(name==='Boss')begin(184,168,3);else begin(215,160,3.2);
  draw();save(join(out,name+'.png'))
 }
}
