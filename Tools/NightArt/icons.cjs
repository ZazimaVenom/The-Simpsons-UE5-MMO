// Springfield After Dark • animation props and reward icons
// Node 18+ with Inkscape 1.2+ on PATH. No fonts or linked images.
// node Tools/NightArt/icons.cjs [output-directory]
// Cells are indexed from zero, left-to-right. Never repack by visible bounds.
'use strict';
const {spawnSync}=require('node:child_process');
const {resolve,join}=require('node:path');
const {mkdirSync}=require('node:fs');
const dir=resolve(process.argv[2] || join(__dirname,'../../ArtSource'));
mkdirSync(dir,{recursive:true});
const ink='#20182d', white='#fffdf5', gold='#ffdf22', honey='#ff9f13',pink='#ff4983',
      cherry='#f53041',azure='#3da3ee',cyan='#4af4ed', violet='#a668ff', purple='#6635be',
      lime='#a7f034',silver='#becfe3',blue='#2264ca',navy='#393153',peach='#fff9b1';
let svg='<svg xmlns="http://www.w3.org/2000/svg" width="2048" height="1280" viewBox="0 0 1024 640" stroke-linecap="round" stroke-linejoin="round">';
const edge=(c,w,k=ink)=>' fill="'+c+'" stroke="'+(w?k:'none')+'" stroke-width="'+w+'"';
function p(d,c='none',w=3.5,k=ink){svg+='<path d="'+d+'"'+edge(c,w,k)+'/>'}
function f(d,c){p(d,c,0)}
function l(d,w=2.1,k=ink){p(d,'none',w,k)}
function face(x,y,w,h,r,c,sw=3.4,k=ink){svg+='<rect x="'+x+'" y="'+y+'" width="'+w+'" height="'+h+'" rx="'+r+'"'+edge(c,sw,k)+'/>'}
function oval(x,y,rx,ry,c,sw=0,k=ink){svg+='<ellipse cx="'+x+'" cy="'+y+'" rx="'+rx+'" ry="'+ry+'"'+edge(c,sw,k)+'/>'}
function dot(x,y,r,c,sw=0,k=ink){oval(x,y,r,r,c,sw,k)}
function at(x,y,r=0,s=1,t=s,o=1){svg+='<g transform="translate('+x+' '+y+') rotate('+r+') scale('+s+' '+t+')" opacity="'+o+'">'}
function close(){svg+='</g>'}
function tube(d,w,c,e=3){l(d,w+2*e);l(d,w,c)}
function gradient(n,colors,x2=0,y2=100){
 svg+='<defs><linearGradient id="'+n+'" x1="0%" y1="0%" x2="'+x2+'%" y2="'+y2+'%">'+colors.map((c,i)=>'<stop offset="'+100*i/(colors.length-1)+'%" stop-color="'+c+'"/>').join('')+'</linearGradient></defs>';
 return 'url(#'+n+')';
}
const yolk=gradient('yolk',['#fff16b',gold,'#ffad04']),chrome=gradient('chrome',[white,'#c7effc','#8492bb']),bubble=gradient('bubble',['#fff5ff','#7befff','#4e92ec']),
     red=gradient('red',['#ff8462','#fa3f34','#d91444']),frost=gradient('frost',['#ff9cc5','#ff5694','#f32b72']),aqua=gradient('aqua',['#bcfff6','#56e9fa','#209be9']),
     vanilla=gradient('vanilla',['#fff4ae','#ffc451','#de7a1d']),shadow='#331b4a';
function glint(x,y,size,c=white,sw=1.8,r=0){
 at(x,y,r,size/10);p('M0 -11 Q1 -1 9 0 Q1 1 0 11 Q-1 1 -9 0 Q-1 -1 0 -11Z',c,sw);close()
}
function jewel(x,y,r,c){dot(x,y,r,c,2);dot(x-r*.29,y-r*.34,r*.27,white)}
function star(x,y,r,c,w=0,t=0){
 at(x,y,t,r/50);
 p('M-3 -47 Q0 -54 4 -47 L17 -18 L47 -15 Q54 -14 48 -8 L26 13 L32 43 Q33 49 26 46 L0 31 L-27 46 Q-33 49 -32 42 L-26 13 L-48 -8 Q-54 -14 -47 -15 L-17 -18Z',c,w);close();
}
const slots=[];
function cell(id,name,draw){
 if(id!==slots.length)throw Error('Wrong cell order '+name);
 slots.push(name);at((id%8)*128,Math.floor(id/8)*128);draw();close()
}
cell(0,'Skateboard',()=>{
 // Deck top is y=58. The two sidewalls and front wheel read at 48 px.
 for(const x of [32,96]){
  face(x-9,59,18,9,3,chrome,2.8);dot(x,72,8.4,'#d82e48',3.1);dot(x,71.7,4.3,'#ff794b',1.8);dot(x,71.6,1.9,white)
 }
 p('M8 49Q10 47 14 49L29 55H99L114 48Q119 46 121 50Q122 53 119 56L107 64Q105 65 99 65H30Q25 65 21 63L9 56Q5 53 8 49Z','#53e845',3.3);
 f('M11 52L29 57H100L119 51L111 57L98 61H30L18 57Z','#c3ff44');
 l('M44 58L85 58',1.8,white);l('M17 57L28 62H99L111 58',1.6,'#019867');
 for(const x of [34,94]){dot(x,58.6,1.6,navy);dot(x+4,58.6,1.6,navy)}
});
cell(1,'Chimney',()=>{
 p('M28 114L29 36L81 34L102 38V109L81 118H29Z','#e95e36',4);
 f('M82 38H100V108L82 115Z','#a23634');f('M31 40H81V54H31Z','#af3436');
 l('M82 40V116',2.5);
 for(const y of [57,76,96]){l('M31 '+y+'H81L100 '+(y-6),2.3,'#803034');l('M31 '+(y+2)+'H80',1.3,'#ffb15a')}
 l('M56 41V56M46 59V75M71 59V75M57 77V95M44 98V116M71 98V116M91 55V73M91 94V112',2,'#843136');
 p('M16 29L39 17L109 20L110 43L87 51L16 47Z','#ef6c3b',4);
 f('M18 31L86 34L108 24V41L87 48L18 45Z','#d94936');
 f('M86 34L108 24V41L86 48Z','#9d3438');
 p('M16 29L38 16L109 19L86 33Z','#ff9960',3);
 p('M33 26L44 21L90 23L80 28Z',shadow,1.5);
 l('M86 34V49',2.8);l('M22 36L56 38M65 38L73 38',2.6,'#ffac6e');
 l('M36 66H40M50 86H54M36 105H39',2,'#ffa75f');
});
cell(2,'Pigeon',()=>{
 // A disapproving pigeon, flying left toward Bart.
 p('M55 67Q34 47 40 18L60 37L57 24Q68 31 77 56L85 72Z','#6f76ad',3);
 p('M69 75L112 59L110 73L117 78L86 92Z','#595786',3.9);
 l('M95 75L110 69',2.6,'#a7a5cf');
 tube('M67 95L78 106L88 106',4.1,'#ff9638',2);tube('M75 91L90 98L99 95',4.1,'#ff9638',2);
 p('M22 60Q14 33 38 32Q51 31 58 49L64 60L97 79Q90 105 49 98Q21 93 21 70Z','#929ad1',3.8);
 f('M24 78Q42 95 56 91Q75 90 91 80L95 81Q86 103 49 96Q27 91 24 78Z','#6673b6');
 p('M23 60Q39 68 54 52L61 61Q55 79 23 75Z','#31bbb4',2.5);
 l('M28 69Q43 72 55 61',2.7,'#b3eb57');
 p('M20 53L6 66L25 65L32 59Z','#ffaf1b',3);l('M12 63L23 60',1.6);
 dot(32,48,9.6,white,2.3);dot(29,48,3.7,ink);l('M22 43L40 40',3.1);
 p('M56 71Q57 50 70 41Q90 24 110 16Q110 29 97 39L110 35Q111 47 96 55L105 55Q102 64 85 72Q66 81 56 71Z','#a6b7e4',3.6);
 f('M60 70L61 66Q82 69 100 57Q96 65 85 70Q71 78 60 70Z','#6977ae');
 l('M82 48L98 38M85 59L97 54M70 48Q84 34 102 25',2.5,'#5e5994');
 l('M74 60L78 62M68 53L71 56',3.3,white);
});
cell(3,'Ramp',()=>{
 p('M9 98Q68 83 91 31L115 37V100L98 106L10 105Z','#d24a27',3.8);
 p('M16 98Q75 86 114 38L114 100L96 105H16Z','#d41e52',3.2);
 f('M94 64L112 45V98L95 102Z','#822354');
 p('M8 97Q62 81 90 27L116 35Q77 91 13 105H8Z','#ffcc2b',3.6);
 l('M13 97Q65 81 91 33',2.6,'#fff48b');
 l('M96 63V102M84 74L92 97L62 97Z',2.5);
 for(let [x,y,a] of [[48,87,-25],[69,73,-32],[89,54,-42]]){at(x,y,a);p('M-5 -6L6 0L-5 6L-2 0Z',ink,1);close()}
 for (const x of [23,100])dot(x,99,2.2,chrome,1.1);
});
// Four distinct silhouettes, so the music game does not depend on hue.
const tones=[['#52eafb','#128acf','#acfffe'],['#ff66a3','#dd1d63','#ffcce1'],['#ffdf27','#ff8316','#fff8a1'],['#bf86ff','#7840d8','#f3c8ff']];
for(let j=0;j<4;j++)cell(4+j,['Aqua eighth','Pink pair','Golden quarter','Violet double flag'][j],()=>{
 const [main,shade,hi]=tones[j];
 function head(x,y){
  at(x,y,-24);oval(0,0,25,17,shade,4);oval(0,-3,22,12.4,main);l('M-16 -6Q-9 -13 1 -11',4,white);dot(8,-10,2.4,hi);close()
 }
 at(64,64,[-5,0,10,-6][j]);at(-64,-64);
 if(j===1){
  p('M43 94V29L106 14V82H93V40L56 50V94Z',main,4);
  f('M45 45L104 26V80H100V36L53 48V89H50V44Z',shade);
  l('M49 33L96 22M49 53V67',3.2,hi);head(31,94);head(81,82);
 }else{
  const dx=j===2?12:0;at(dx,0);
  if(j===2){p('M49 92V18L64 14V94Z',main,4);glint(81,46,12,hi,2.6);glint(25,60,8,white,2.4)}
  else{
   p(j===3?'M49 92V17L64 14Q72 22 87 27Q106 34 99 59Q92 46 67 42L81 51Q98 60 90 79Q82 66 63 63V94Z':'M49 92V16L64 14Q69 28 87 35Q108 44 96 71Q90 56 63 51V94Z',main,4);
   f(j===3?'M60 32L96 46L98 52Q90 43 65 40L60 39ZM60 52Q79 57 88 72Q80 64 61 61Z':'M60 39Q84 43 96 60L96 65Q83 52 60 49Z',shade);
   l('M67 26Q72 31 83 35',2.6,hi)
  }
  l('M54 22V64',3.8,hi);l('M60 54V87',3.7,shade);head(39,91);close()
 }
 close();close();
 if(j===0||j===3)glint(94,95,9,hi,2.4);if(j===1)glint(23,38,10,hi,2.2)
});
const icingCap='M14 60Q9 46 26 32Q36 18 52 18Q68 10 80 18Q101 19 107 36Q121 46 113 64Q116 80 102 79Q98 91 86 91Q81 101 68 96Q57 107 48 95Q33 99 30 84Q15 84 18 69Z M42 59Q41 76 64 77Q85 78 84 58Q85 43 63 43Q47 43 42 59Z';
function sprinkles(){
  [[31,47,39,44,white],[30,59,35,67,gold],[45,35,42,28,cyan],[55,31,65,29,white],[82,34,89,29,gold],[91,43,99,48,cyan],[93,70,99,61,white],[74,83,85,80,'#71fe38'],[48,81,52,86,cyan],[34,76,42,73,white],[70,25,73,31,'#ac45fb'],[54,92,60,87,gold],[104,54,109,52,'#612449']].forEach(([x,y,u,v,c])=>{tube('M'+x+' '+y+'L'+u+' '+v,3.5,c,.9)});
}
// Opposing winding directions leave the doughnut hole transparent.
function donut(glazed){
 at(64,64,-13);at(-64,-64);
 const ring='M10 63C10 33 33 14 64 14C96 14 118 35 118 65C118 95 95 115 64 115C33 115 10 93 10 63Z M46 64C46 74 55 80 66 80C75 80 82 72 82 64C82 56 74 50 64 50C54 50 46 55 46 64Z';
 p(ring,vanilla,4.3);
 f('M13 72Q18 93 52 99Q90 106 115 73Q104 119 53 112Q20 106 13 72Z','#cf6d20');
 f('M40 62Q43 43 61 42Q80 40 86 60Q75 46 62 48Q49 48 40 62Z','#c66519');
 if(glazed){

  p(icingCap,frost,3.2);f('M20 73Q26 81 34 77Q37 94 50 88Q60 100 68 88Q85 94 92 80Q103 83 111 65Q112 78 101 77Q97 89 85 89Q77 98 67 94Q57 104 50 93Q36 97 32 82Q22 85 20 73Z','#d0235c');
  sprinkles();
  l('M19 53Q19 40 35 35',4,'#fffaff');
 }else{
  l('M19 52Q24 33 44 26',6,'#fff3ab');l('M25 46Q27 39 35 35',3,white);
  l('M55 22L62 21M83 91Q102 86 107 69',4,'#ffe67b');
  for(const [x,y] of [[42,83],[31,71],[53,29],[102,49],[91,38],[68,99],[26,57],[80,37],[100,60],[33,78],[94,82]])oval(x,y,2.6,1.8,'#b45a24')
 }
 close();close()
}
cell(8,'Plain donut',()=>donut(false));
cell(9,'Chocolate',()=>{
 at(64,64,24);at(-64,-64);
 face(33,12,62,97,5,'#652e2a',3.8);
 for(let i=0;i<2;i++)for(let j=0;j<3;j++){
  at(37+28*i,16+28*j);
  face(0,0,25,25,3,'#72352c',2.4);
  f('M2 2H23L18 7H7L7 18L2 23Z','#bf7656');
  face(5,5,15,15,2,'#8f4730',1.5,'#5b2529');l('M7 7H16',2,'#ef9c69');close()
 }
 p('M28 65L38 58L49 67L60 56L77 63L92 54L100 60V104L92 114H32Z',chrome,3);
 p('M29 69L39 75L57 69L75 76L98 64L99 108L95 113L89 109L84 114L76 109L67 114L58 109L52 114L46 109L38 113L30 108Z',red,3.6);
 l('M37 81L49 80M79 81L90 77',2.7,'#ffbd97');
 star(65,91,15,gold,5,-8);close();close();
});
cell(10,'Pink icing',()=>{
 at(64,64,42);at(-64,-64);
 p('M58 30L43 16L55 10L62 17L68 9L82 15L69 30Z',frost,3.5);
 l('M57 19L62 26M69 19L66 26',2.3,'#af2d68');
 p('M58 25H69Q98 38 90 61L72 96H56L35 55Q30 35 58 25Z',frost,3.7);
 f('M79 35Q99 47 79 78L70 93H58L55 87Q85 75 79 35Z','#cc205a');
 l('M56 33Q42 39 43 53',5.3,'#fff2ef');l('M45 61L48 66',4,white);
 face(54,23,20,8,3,yolk,2.7);
 star(65,60,14,'#fff3a4',4.8,-6);
 p('M54 89L75 89L69 107H61Z',chrome,3);
 face(51,85,25,9,3,'#ecf3fb',2.9);l('M59 97L61 102',2.2,white);
 p('M61 108Q39 105 43 115Q50 119 61 116Q71 114 68 107Z','#ff6cab',2.8);
 close();close()
});
cell(11,'Sprinkles',()=>{
 at(64,64,-15);at(-64,-64);
 face(31,25,66,87,12,'#b4ecff',3.9);
 face(37,32,54,73,9,'#fff6ef',2.4,'#4da5c6');
 f('M38 66Q58 55 90 48V96Q90 103 84 103H45Q38 103 38 95Z','#ffda9e');
 const cs=[cherry,'#41daff','#7de233','#fef353','#ff77c6','#9d56ec'];
 for(let j=0;j<5;j++)for(let i=0;i<4;i++){
  if(!j&&i<2)continue;
  at(45+i*12+(j%2),56+j*10+(3-i)*.8,((i*51+j*89)%150)-66);
  tube('M-3.5 0H3.5',3.7,cs[(j*3+i*5)%6],1.05);close()
 }
 l('M40 42V69',4,white);l('M41 79V85',3,white);
 face(33,14,62,19,5,'#e23669',3.6);face(38,17,52,6,2,'#ff7298',0);
 for(let i=0;i<7;i++)l('M'+(43+i*7)+' 24V30',2,'#ac164b');
 l('M71 39L84 40',3.7,white);close();close();glint(103,79,11,'#fff354',2.6)
});
cell(12,'Cherries',()=>{
 tube('M33 69Q49 25 81 15Q80 36 88 73',5,'#6ba61a',1.9);
 p('M69 21Q36 1 17 30Q40 45 69 21Z','#93db33',3.5);
 l('M64 21L39 25L32 29M50 23L39 19',2,'#489f23');l('M30 21L36 18',2.4,'#e9ff98');
 for (const [x,y,r] of [[40,80,-16],[86,86,10]]){
  at(x,y,r);
  p('M0 -22C-36 -36 -40 18 -9 27Q16 35 27 9Q38 -20 10 -25Q4 -25 0 -22Z',red,4);
  f('M-24 9Q-7 23 13 11Q23 5 26 -7Q30 12 14 22Q-10 35 -24 9Z','#bd1640');
  l('M-10 -18Q-22 -16 -22 -4',4.8,white);dot(-20,3,2.5,'#ffb281');
  l('M-5 -19Q0 -13 8 -19',2.4);close()
 }
 glint(107,50,9,'#ffedb1',2.6)
});
cell(13,'Mr Plow',()=>{
 // A battered red pickup. The driver and nose face right.
 l('M12 53L17 30',2.6);dot(17,29,2.1,chrome,1.6);
 p('M8 52H39L45 32Q47 29 53 29H70L85 50L102 53Q106 54 106 59V84H10Z',red,3.7);
 f('M12 71L103 68V82H12Z','#b42140');
 l('M9 52H40L44 51L49 33H69M87 53L101 56',3,'#ffb286');
 p('M48 51L53 35H67L78 51Z',bubble,2.5);
 l('M59 39L55 46M64 44L62 47',2.2,white);
 l('M44 54V73L51 78H76L80 54M15 59H39',2,'#97213c');
 face(49,55,9,4,1.5,silver,1.6);face(93,57,12,8,2,gold,2);
 face(6,73,17,10,3,chrome,2.4);face(97,70,15,10,3,chrome,2.4);
 face(48,23,18,7,2,'#f8ad2d',2.3);face(51,18,12,7,3,'#ffb834',2.2);l('M55 20L58 20',1.5,white);
 for(const x of [30,80]){
  dot(x,83,14,navy,3.2);dot(x,83,8,chrome,2.7);dot(x,83,3.3,'#7a7f9f',1.5);l('M'+(x-9)+' 78l4 -4',2.5,'#8984a2');
 }
 p('M97 78L106 66L114 87L97 84Z','#eab845',2.1);
 p('M99 56L113 53Q110 78 121 91L109 98Q96 84 99 56Z',yolk,3.3);
 l('M100 65L111 60M102 79L113 73M108 93L118 86',4,ink);
 star(64,66,9,white,5,-6)
});
cell(14,'Snowdrift',()=>{
 p('M8 90Q8 68 27 66Q29 37 55 33Q76 30 86 60Q100 55 106 75Q121 75 121 92Q92 105 71 98Q43 111 15 99Z','#d9f8ff',3.8);
 f('M10 91Q23 82 42 87Q49 90 56 81Q67 88 83 84Q94 91 117 86V91Q99 102 71 95Q37 107 16 97Z','#8ec9f5');
 f('M16 79Q20 67 34 69Q40 35 61 37Q76 39 81 59Q60 42 47 68Q29 70 16 79Z',white);
 l('M27 66Q36 66 40 72M87 60Q81 61 78 66M51 85Q57 89 65 85',2.6,'#83b6d6');
 jewel(85,29,5.8,'#aeebff');jewel(22,48,4.3,'#dcfaff');glint(104,45,9,white,1.9);glint(39,28,10,white,2.1);
});
cell(15,'Traffic cone',()=>{
 p('M9 94L44 78L116 87L119 101L81 115L10 108Z','#db2f23',3.6);
 p('M8 93L43 77L116 85L79 101Z','#ff7930',3.1);l('M79 102V114',2.7);
 p('M30 87L54 19Q64 11 74 19L96 88Q62 102 30 87Z','#ff6828',3.6);
 f('M68 19L73 21L94 87L80 91Z','#e7331d');
 p('M47 40Q65 48 81 40L87 59Q67 68 40 59Z',white,2.6);
 f('M73 44L80 42L85 58L77 60Z','#cadae1');
 l('M52 34L57 23M36 83L42 67',3,'#ffb95a');oval(64,19,10,4,'#ffad39',2.7);oval(64,19,4,1.5,ink)
});
cell(16,'Rigellian saucer',()=>{
 oval(64,78,36,22,'#635898',3.8);
 oval(64,86,27,13,'#251c5d',2.9);
 oval(64,89,19,8,cyan,2.6);oval(64,89,12,4,white);
 p('M15 59L30 51Q37 20 61 20Q88 18 98 50L114 59L117 71Q105 83 65 84Q19 84 9 71Z','#2fc465',3.8);
 oval(64,64,55,15,'#90ec36',3.5);
 f('M17 59Q64 71 107 57Q95 74 65 74Q30 73 17 59Z','#e8fc57');
 p('M31 55Q31 23 62 20Q91 18 97 55Q68 70 31 55Z',bubble,3.5);
 p('M44 55Q50 49 52 41Q57 30 68 35Q76 38 76 49L84 56Q74 63 44 55Z','#96dc4c',2.7);
 dot(64,43,7,white,2.2);dot(65,44,2.7,ink);l('M58 53L72 53',2.3);
 l('M39 44Q42 29 58 27',5,white);dot(66,26,2.3,white);
 for(const x of [21,41,64,87,107])jewel(x,71-((x-64)/20)**2*1.8,4.6,x===64?gold:'#ff3a68');
 l('M42 84L45 92M84 85L81 93',2.1);
});
cell(17,'Rigellian visitor',()=>{
 // Little green tentacles and a single enormous eye.
 tube('M41 72Q18 66 14 82Q12 92 23 88',9,'#81d934',2.8);
 tube('M84 70Q108 57 111 73Q115 85 106 85',9,'#81d934',2.8);
 tube('M38 83Q24 111 46 109L49 106',10,'#92e943',2.8);
 tube('M77 80Q82 118 100 100',11,'#92e943',2.8);
 tube('M65 87L65 105Q65 115 55 114',10,'#92e943',2.8);
 p('M38 65Q27 85 51 95Q76 101 91 80L81 60Z','#6fbf28',3.2);
 oval(63,70,39,15,violet,3.6);oval(63,67,35,11,purple,2.5);
 for(const x of [35,50,67,84])dot(x,79-((x-64)/18)**2*1.8,2.5,pink,1.6);
 p('M43 69Q35 66 34 54Q24 14 62 11Q99 10 91 53L89 66Q74 79 43 69Z','#8dda33',3.8);
 f('M36 49Q34 23 51 17L70 15Q43 25 44 47Z','#c2ff67');
 p('M41 53Q65 48 87 55Q78 70 64 68Q48 69 41 53Z','#812a3e',2.6);
 p('M42 53L49 60L54 52L60 60L66 52L72 60L78 53L82 59L86 55Q67 47 42 53Z',white,1.7);
 p('M73 64Q81 64 83 61L85 71Q82 80 78 72L78 68Q70 71 73 64Z',cyan,1.7);
 oval(62,34,21,16,white,3.1);dot(65,35,9,'#d95338',2);dot(65,35,5.3,ink);dot(62,32,2.5,white);
 l('M41 24Q58 32 80 18',3);l('M43 24Q60 30 78 19',2,'#599132');
});
cell(18,'Tractor beam',()=>{
 const light=gradient('beam',['#dbff6b','#74ffc7','#2bfbf5']);
 at(0,0,0,1,1,.29);f('M53 10L75 10L94 110Q64 127 34 110Z',light);close();
 at(0,0,0,1,1,.32);f('M58 10H70L81 111Q64 119 47 111Z',light);close();
 at(0,0,0,1,1,.77);l('M53 10L34 110Q64 126 94 110L75 10',1.5,cyan);
 for(let i=0;i<4;i++){const y=30+21*i;oval(64,y,13+i*4.1,3+i*.55,'none',1.35,'#e9ffac')}
 l('M59 22L55 65M71 31L79 90',1.5,white);close();
 glint(68,58,8,white,0);glint(52,87,6,peach,0);glint(56,34,4,white,0);
 oval(64,11,11,4,white,1.7,cyan);oval(64,110,28,7,'none',2,white)
});
cell(19,'Landing pad',()=>{
 p('M9 63L12 79C24 107 106 106 116 79L119 62Z','#413366',4);
 oval(64,63,55,24,violet,3.8);oval(64,63,44,18,cyan,2.5);oval(64,63,36,14,navy,2);
 for(const x of [25,43,64,85,103]){let y=91-(x-64)**2*.006;face(x-5,y-2,10,4,1.5,cyan,1.5)}
 l('M36 58Q53 48 82 53',2,white);
 p('M56 67V43H41L64 21L87 43H72V67Z',gold,3.2);
 f('M64 25L82 41H70V65H64Z',honey);l('M52 38L62 29',2.6,white)
});
cell(20,'Evergreen Terrace couch',()=>{
 for(const x of [24,91])face(x,93,13,14,3,'#8b442b',3);
 p('M19 75V39Q18 20 37 23L61 25L93 22Q110 22 108 44L109 76Z','#df734a',3.8);
 f('M25 65L23 43Q22 27 38 28L64 29L92 26Q105 26 104 41L103 66Z','#f78c56');
 f('M23 46Q57 55 65 48Q72 56 106 43L106 72H23Z','#ce613e');
 l('M64 27Q61 46 64 65M29 36Q30 31 38 32L52 33M71 32L93 30',2.6,'#ffbc7c');
 l('M64 28Q61 43 64 61',2.3,'#9d3828');
 face(16,68,96,31,9,'#bf5034',3.7);face(23,59,82,23,8,'#fd955e',3);
 f('M26 69Q55 76 64 69Q77 75 101 68Q106 80 95 80H31Q25 80 26 69Z','#e07547');
 l('M64 61Q60 70 64 80M29 86H101',2.2,'#772d2b');
 for(const x of [17,110]){
  face(x-9,55,19,40,7,'#d96941',3.3);oval(x,60,11,9,'#f8894b',3);l('M'+(x-6)+' 59q2 -5 8 -4',2.2,'#ffcf89')
 }
 l('M36 64H54M73 64H94',2.5,'#ffc78c')
});
cell(21,'Living room TV',()=>{
 tube('M58 41L34 12M64 40L80 9',2.5,silver,1.8);dot(34,12,3.8,white,2);dot(80,9,3.8,white,2);
 oval(62,39,18,8,purple,3);
 for(const x of [27,93]){at(x,101,x<50?19:-19);face(-4,0,8,16,2,'#9f6137',2.9);close()}
 p('M12 48Q13 34 31 35L100 33Q116 33 116 49V92Q116 106 98 106L25 105Q10 104 10 88Z','#9e47af',3.8);
 f('M14 49Q15 37 30 38L102 36Q112 37 113 42L100 42L89 50L18 56Z','#e490e6');
 f('M13 86Q25 101 105 94L114 88Q116 104 99 104L25 103Q12 101 13 86Z','#753477');
 p('M20 51Q23 43 52 43Q80 42 83 48Q89 75 83 91Q79 99 50 97Q24 98 20 89Q15 69 20 51Z','#542956',3);
 p('M24 54Q28 47 51 48Q75 46 79 53Q83 65 79 86Q75 93 51 92Q28 93 24 85Q20 72 24 54Z',aqua,2.5);
 f('M25 58Q29 49 58 50L29 81Q24 79 25 58ZM33 86L65 50L72 51L41 89Z','#86fff8');
 for(const y of [53,72]){jewel(100,y,8,gold);l('M98 '+(y+3)+'l5 -7',2.1)}
 l('M93 86H107M93 91H107M93 96H107',2.2)
});
cell(22,'Jazz saxophone',()=>{
 at(65,64,14);at(-65,-64);
 tube('M65 26Q73 8 88 16L98 24',7,gold,2.7);
 p('M87 12L104 15L111 24L94 24Z',navy,3);l('M94 17L102 19',2.1,white);
 tube('M66 26L68 85Q69 104 51 104Q31 104 31 83L33 74',17,yolk,3.7);
 l('M60 33L63 87Q62 99 50 97',3.6,peach);
 p('M24 88Q26 71 9 50Q31 59 53 40Q40 62 41 88Q35 93 24 88Z',yolk,3.3);
 f('M36 88L37 63L46 51L50 48Q39 71 40 87Z','#f18a02');
 l('M21 60Q28 70 29 82',3.1,white);
 at(31,46,-15);oval(0,0,24,10,'#ffca09',3.4);oval(0,0,18,6,'#b75418',2.2);l('M-13 -2Q-7 -6 7 -4',2.2,'#fb8630');close();
 tube('M79 35V85',4.3,honey,1.8);
 for(let i=0;i<4;i++){
  const y=38+13.3*i;l('M75 '+y+'h9',3);jewel(81-i%2*6,y,5.2,i%2?gold:peach)
 }
 face(55,22,21,7,3,honey,2.4);l('M44 108Q56 115 69 104',2.3,'#f98b08');close();close();
 glint(94,62,10,white,2);glint(103,79,6,peach,2)
});
cell(23,'Pacifier',()=>{
 at(64,64,-32);at(-64,-64);
 p('M53 47Q54 39 48 32Q33 13 57 10Q81 7 78 25Q75 34 73 48Z','#ffc180',3.6);
 f('M60 43Q69 33 69 13Q83 17 72 36L71 43Z','#ed8554');
 l('M50 24Q50 16 61 16',3.8,'#fff5c0');
 oval(64,53,50,21,'#cb1445',3.8);oval(64,49,50,18,red,3.5);
 oval(32,49,7,4,'#b11a45',2.2);oval(96,49,7,4,'#b11a45',2.2);
 tube('M64 60C103 59 104 111 65 111C27 111 24 61 64 60Z',12,'#fb2937',3.8);
 l('M42 74Q29 98 51 107M82 104Q93 98 91 87',3,white);
 face(45,43,38,26,11,'#de1745',3.3);oval(64,51,19,12,red,3.2);l('M54 49Q58 44 69 46',3.2,white);
 l('M24 42Q29 39 42 37',3,'#ffb797');close();close()
});
cell(24,'Marquee star',()=>{
 at(64,64,-7);
 star(0,3,55,honey,4);star(0,-2,55,yolk,3.5);
 f('M0 -51L0 3L-18 -19L-48 -15L-16 -16Z','#fffca3');
 f('M0 2L49 -15L26 10L32 45ZM0 2L0 31L-32 44Z','#ffb200');
 l('M-42 -11L-12 -16L-3 -37',3.6,white);
 oval(-10,2,3.3,7.3,ink);oval(10,2,3.3,7.3,ink);
 l('M-6 14Q1 19 7 13',2.7);close();
 glint(98,26,10,white,2);glint(19,90,8,white,2.6);
});
cell(25,'Show ticket',()=>{
 at(64,64,-21);
 const shape='M-48 -31H48V-11C34 -11 34 11 48 11V31H-48V11C-34 11 -34 -11 -48 -11Z';
 at(0,4);p(shape,'#c7164d',3.6);close();p(shape,red,3.6);
 p('M-40 -24H40L40 -16Q24 -1 40 16V24H-40V16Q-24 0 -40 -16Z','#ff9861',2.2);
 face(-25,-23,44,46,4,'#ff3750',2.2);star(-3,0,19,peach,5,-4);
 for(let i=-25;i<=26;i+=9)l('M26 '+i+'v4',2);
 l('M-42 -27H15M-28 27H27',2.2,peach);close()
});
cell(26,'Golden trophy',()=>{
 for(const m of [1,-1]){
  at(64,0,0,m,1);
  tube('M29 28Q63 16 47 47Q41 60 22 61',7,gold,3);
  l('M34 24Q53 18 51 30',2.5,white);close()
 }
 p('M58 69Q58 90 44 95H84Q71 88 71 69Z',honey,3.3);
 f('M61 75H67L66 90L57 92Z',peach);
 face(36,92,56,12,5,yolk,3);
 p('M34 102H94L100 115H28Z',navy,3.9);face(47,103,34,10,2,gold,1.8);
 p('M31 19H97Q97 78 64 78Q32 77 31 19Z',yolk,3.9);
 f('M90 22H95Q93 76 65 76Q54 74 51 71Q80 72 90 22Z','#ef8618');
 l('M40 31Q42 51 48 58',4,white);
 star(65,46,16,honey,6);star(65,46,10,peach);
 face(26,12,76,13,6,yolk,3.6);l('M35 16H63',3.1,white);glint(93,18,12,white,2)
});
cell(27,'Power bolt',()=>{
 at(64,64,8);at(-64,-64);
 p('M60 10L100 12L73 49L103 47L39 118L54 73L26 76Z','#f67512',4.1);
 p('M56 9H96L68 45L99 43L39 118L49 68L22 71Z',yolk,3.8);
 f('M37 67L85 18L64 46L93 46L44 109L53 66Z','#ffbf05');l('M32 59L59 15H76',3.9,white);
 close();close();glint(99,82,10,white,2);glint(26,33,7,peach,2)
});
cell(28,'Vinyl record',()=>{
 dot(64,64,53,'#554170',4);dot(64,64,49,'#17172f',2.4);
 f('M18 48L64 64L39 22Q24 31 18 48ZM89 106L64 64L110 80Q105 96 89 106Z','#424675');
 f('M19 45L64 64L27 33ZM96 100L64 64L107 86Z','#6976a9');
 for(let r of [27,32,37,42,47])dot(64,64,r,'none',1.1,'#352d57');
 dot(64,64,22,pink,2.8);p('M43 66Q74 68 84 56A21 21 0 0 1 43 66Z',gold,1.6);
 dot(64,64,6.3,white,2.4);dot(64,64,2.5,ink);
 l('M55 52Q65 45 74 51',2.7,peach);glint(98,27,9,white,2)
});
cell(29,'Pink donut',()=>donut(true));
cell(30,'Homework',()=>{
 at(64,64,11);at(-64,-64);
 p('M24 13L84 13L104 34V115H29Q21 115 24 108Z','#f2dc9b',3.8);
 p('M24 13L83 13L104 34L102 109L32 111L24 115Z','#fff8ce',3.4);
 p('M83 13L104 34L81 36Z','#ffc973',3.2);
 l('M39 16V109',1.9,'#ee7586');
 for(let y of [42,54,66,78,90,102])l('M27 '+y+'H99',1.5,'#8ecbd6');
 for(let y of [29,67,99])dot(31,y,3,navy,1);
 l('M47 30Q49 22 52 29T59 28T64 29L72 28M47 48Q51 41 54 47T60 47L67 46L72 48M47 60Q51 54 56 58L61 58M47 72L54 70',1.9,navy);
 at(77,79,-15);dot(0,0,20,'#fffcde',2.8,'#e7394e');l('M-12 10L-6 -10L0 10M-10 3H-3M3 -1H13M8 -6V4',3.5,'#e7394e');close();close();close();
 glint(99,90,10,gold,2);
});
cell(31,'Spotlight',()=>{
 tube('M43 70L53 96L80 94',8,purple,3);
 face(48,85,24,19,5,'#6156a2',3.3);
 p('M34 99H84L96 112H23Z',navy,3.5);l('M36 103H75',2.5,silver);
 at(63,58,-28);at(-63,-58);
 face(16,38,26,39,6,'#413968',3.4);
 p('M27 32L89 21V95L27 84Q19 56 27 32Z',violet,3.7);
 f('M26 65L89 62V93L29 82Z','#663591');
 l('M33 36L77 28',3.3,'#d1a0ff');
 for(let x of [34,40,46])l('M'+x+' 45V62',2.5);
 oval(89,58,21,37,'#4f457c',3.5);oval(91,58,17,32,silver,2.6);oval(92,58,14,28,yolk,2.4);
 oval(95,58,8,21,'#fff9ae');oval(97,54,5,14,white);
 jewel(56,72,10,chrome);dot(56,72,4.4,navy);close();close();
 glint(96,25,13,white,2);glint(111,45,8,gold,2)
});
// In-game layering uses the exact aperture and pivot of cell 8 in all cases.
// Chocolate sets the base. Pink icing threads, sprinkles and fruit can also
// be applied independently so that all fifteen non-empty orders are distinct.
cell(32,'Chocolate topping',()=>{
 at(64,64,-13);at(-64,-64);
 const cocoa=gradient('cocoa',['#c46032','#8e3826','#602038']);
 p(icingCap,cocoa,3.2);
 f('M20 73Q26 81 34 77Q37 94 50 88Q60 100 68 88Q85 94 92 80Q103 83 111 65Q112 78 101 77Q97 89 85 89Q77 98 67 94Q57 104 50 93Q36 97 32 82Q22 85 20 73Z','#46152d');
 l('M20 57Q19 42 35 34M40 30Q44 25 52 26M78 25Q98 26 103 40',4.5,'#e48c47');
 l('M28 40L35 34M90 30L95 33',2.5,'#ffcea5');
 close();close()
});
cell(33,'Strawberry topping',()=>{
 at(64,64,-13);at(-64,-64);
 for(const d of ['M20 41Q14 59 26 61C38 64 28 28 42 26Q53 24 47 44','M58 37Q59 22 66 21C78 19 69 45 79 42Q85 42 89 27','M102 37Q84 62 97 60Q105 59 112 46','M109 71Q103 77 95 75Q90 73 89 68','M85 79Q81 94 74 91Q69 90 67 84','M57 84Q51 97 45 89C36 81 54 68 36 73Q26 79 22 73']){
  tube(d,6.9,'#ff4d92',1.2);at(-.5,-1.6);l(d,2.1,'#ffa2ce');close()
 }
 close();close()
});
cell(34,'Rainbow topping',()=>{
 at(64,64,-13);at(-64,-64);sprinkles();close();close()
});
cell(35,'Cherry topping',()=>{
 at(78,33,0,.91);
 p('M5 -5Q7 -16 25 -21Q22 -8 5 -5Z',lime,2.3);
 tube('M0 5Q10 -10 -7 -24',3.2,'#8bc234',1.9);
 p('M0 0C-16 -10 -24 12 -11 22Q-3 31 8 27C25 17 22 -6 6 -2Z',red,2.8);
 f('M-12 17Q2 29 17 12Q13 31 -2 26Q-9 25 -12 17Z','#d41055');
 l('M-10 11Q-10 4 -5 4',3.9,white);l('M-3 2Q2 5 7 1',1.5);close()
});
cell(36,'All-night wristband',()=>{
 at(64,64,-23);
 oval(0,-9,51,28,'#dd2e79',3.8);oval(0,-9,43,20,'#453459',2.7);
 p('M-49 -18Q-27 2 0 -1Q34 -2 50 -19V15Q43 36 -3 37Q-43 38 -50 15Z',aqua,3.6);
 f('M-47 4Q-15 29 48 2V14Q38 34 0 35Q-40 35 -47 15Z','#2594c5');
 l('M-44 -9Q-30 -1 -17 0M22 0Q37 -3 45 -9',3.4,white);
 for(const x of [-39,-28,28,39])dot(x,(x*x>1000?8:13),3.1,navy,1.4);
 face(-19,-7,38,46,7,frost,3.5);star(0,15,15,yolk,6,3);close();
 glint(99,25,9,white,2);glint(31,95,7,white,2)
});
cell(37,'Fireworks',()=>{
 const colors=[gold,pink,cyan,'#ff8841','#cf71ff'];
 for(let i=0;i<12;i++){
  at(64,64,i*30-4,1,i%2?.79:1);
  tube('M0 -18Q4 -25 0 -40',4.3,colors[i%5],1.7);
  dot(-2,-50,4.2,colors[i%5],1.7);close()
 }
 star(64,64,19,yolk,5,11);
 for(const [x,y,c] of [[27,22,cyan],[105,40,pink],[23,93,white],[88,103,gold]])glint(x,y,10,c,2.3)
});
cell(38,'Extra heart',()=>{
 p('M64 112Q14 79 11 48C9 15 46 4 64 31C88 2 124 21 117 53Q110 83 64 112Z',red,4.2);
 f('M26 72Q51 90 63 94Q101 71 113 34C125 60 89 93 64 109Q41 93 26 72Z','#c81753');
 l('M20 49Q18 30 35 27M43 27L47 29',6,'#ffb184');
 l('M23 40Q24 35 30 32',3.2,white);glint(94,33,11,white,1.9);
});
cell(39,'Order complete',()=>{
 dot(63,65,51,'#259b54',4.1);dot(63,61,49,'#8be72e',3.5);
 f('M18 59Q54 100 108 53Q109 101 64 108Q20 105 18 59Z','#37c96c');
 l('M24 45Q32 23 56 20M65 19L74 21',4.4,'#e8ff9d');
 tube('M35 61L56 83L103 29',15,white,3.6);
 l('M32 65L56 89L106 34',3.1,'#bde8ff');
 glint(101,89,10,peach,2.1)
});
if(slots.length!==40)throw Error('The Night_Icons atlas must have 40 slots');
const file=join(dir,'Night_Icons.png');
const r=spawnSync('inkscape',['--pipe','--export-filename='+file,'--export-background-opacity=0'],{input:svg+'</svg>',encoding:'utf8'});
if(r.error||r.status)throw Error(r.error||r.stderr);
console.log(file,slots.length,'sprites');
