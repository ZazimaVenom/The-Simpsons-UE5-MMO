/* Bart's Nightmare • Nine vector cels on the existing adventure prop sheet.
 * Run node Tools/ToonGiants/adventure.cjs with Inkscape 1.2+ on PATH.
 * Every region uses its original exclusive UV rectangle. The export never
 * reads the old artwork and doesn't require a cartridge or the Unreal editor.
 */
'use strict';
const {resolve,join}=require('node:path');
const {spawnSync}=require('node:child_process');
const {readFileSync}=require('node:fs');
const dir=resolve(__dirname,'..','..','ArtSource');
const cells=JSON.parse(readFileSync(join(dir,'MidwayManifest.json'),'utf8')).regions.AdventureProps;
const ink='#23192c',white='#fffdf6',light='#fff7aa',gold='#ffba1f',blue='#4676b5',red='#e9263c';
let svg='<svg xmlns="http://www.w3.org/2000/svg" width="1254" height="1254" stroke-linejoin="round" stroke-linecap="round">';
const group=(x,y,r=0,s=1)=>svg+='<g transform="translate('+x+' '+y+') rotate('+r+') scale('+s+')">';
const end=()=>svg+='</g>';
function edge(c,w,k=ink){return ' fill="'+c+'" stroke="'+(w?k:'none')+'" stroke-width="'+w+'"';}
function path(d,c,w=3,k=ink){svg+='<path d="'+d+'"'+edge(c,w,k)+'/>'}
function flat(d,c){path(d,c,0)}
function line(d,w=2,c=ink){path(d,'none',w,c)}
function oval(x,y,rx,ry,c,w=3,k=ink){svg+='<ellipse cx="'+x+'" cy="'+y+'" rx="'+rx+'" ry="'+ry+'"'+edge(c,w,k)+'/>'}
function dot(x,y,r,c,w=0){oval(x,y,r,r,c,w)}
function rect(x,y,width,height,r,c,w=3){svg+='<rect x="'+x+'" y="'+y+'" width="'+width+'" height="'+height+'" rx="'+r+'"'+edge(c,w)+'/>'}
function spark(x,y,size,c=white,w=1.8){
 group(x,y,0,size/10);path('M0 -10Q1 -1 10 0Q1 1 0 10Q-1 1 -10 0Q-1 -1 0 -10Z',c,w);end();
}
function glass(x,y,r){group(x,y,r);line('M0 0V15',3.6,white);line('M5 2V9',1.9,white);end()}
function sedan(){
 // Rounded 1980s Springfield sedan, driver's side. Its chrome trim,
 // mirror and bumper stay readable at traffic-lane scale.
 const rose='#ff80ab',dark='#c54275',chrome='#becddd';
 path('M10 34L42 32L56 10Q58 7 64 7H117Q123 7 127 12L145 33L182 37Q193 38 195 44L196 68L189 72H14L6 68V40Q6 35 10 34Z',rose,3.3);
 flat('M8 55Q99 62 194 55V67L189 70H12L8 67Z',dark);
 flat('M12 37L44 35L59 11L63 10H119L123 13H62L48 38H11Z','#ffd3df');
 line('M55 35L65 14H86V35ZM92 14H118L137 35H92Z',5,ink);
 path('M55 35L65 14H86V35ZM92 14H118L137 35H92Z','#58c7ee',2.35);
 flat('M64 19L66 15H85V20ZM93 15H117L121 19H93Z','#278ece');
 glass(74,18,29);glass(110,18,29);
 line('M52 35L56 48L70 67H135L139 35M90 35V67',1.45,'#862350');
 line('M61 51L137 51M149 49L185 49',1.9,'#ffccdc');
 for(const x of [61,98])rect(x,39,11,4,1.8,chrome,1.5);
 path('M132 35Q131 30 136 29L142 30Q147 34 142 37H136L135 39Z',rose,1.7);
 line('M154 24L146 34',1.55);dot(155,23,1.5,ink);
 path('M7 42H15L17 51H7Z',red,2.1);
 path('M195 42H185Q181 43 181 50L195 52Z','#ffe559',2.1);
 line('M185 45L191 45',2,white);
 rect(3,57,17,10,3.2,chrome,2.45);rect(178,57,19,10,3.4,chrome,2.45);
 line('M6 60H16M182 60H194',2.4,white);
 for(const x of [42,157]){
   group(x,70);
   path('M-24 2Q-24 -22 0 -23Q23 -22 24 2Z',dark,2.3);
   dot(0,0,18.5,'#3c3045',3);
   line('M-14 -5Q-10 -15 1 -15',2.1,'#706479');
   dot(0,0,10,chrome,2.2);dot(0,0,5,'#8491b1',1.2);
   line('M-6 -4L-3 -7M3 3L5 4',2,white);end();
 }
 line('M154 39L176 41',2.1,'#ffe0e9');
}
function heart(){
 path('M52 95C37 84 4 59 4 32C4 4 37 -6 52 18C69 -6 101 6 101 32Q101 53 79 73Z','#ff2962',3.9);
 flat('M12 51Q41 91 76 57Q95 39 95 18Q111 46 73 75L52 92Q24 71 12 51Z','#cd124e');
 flat('M9 37Q7 12 30 9Q41 9 47 19Q24 13 9 37Z','#ff849a');
 line('M15 32Q17 18 27 17',5.3,white);
 dot(34,17,2.4,white);line('M64 19Q69 13 76 14',3.1,'#ffadb8');
 spark(77,54,8.2,'#ffccdc',0);
}
function helper(){
 // Small enough for the bloodstream level. The open palms make this a
 // friend at a glance. His eyes lead toward the next objective.
 for(const k of [-1,1]){
  svg+='<g transform="translate(65 0) scale('+k+' 1)">';
  path('M12 76L26 77L28 86Q37 85 36 93Q24 98 13 95Z','#80c62c',3.5);
  path('M33 47Q47 55 50 42Q51 35 56 39Q64 37 62 47Q59 62 36 62Z','#baea39',3.5);
  line('M56 39L55 45M55 44Q48 42 51 48',1.5);end();
 }
 oval(65,46,41,42,'#bcf138',3.8);
 flat('M27 50Q43 77 71 72Q93 68 103 40Q108 77 73 85Q38 91 27 50Z','#80c52c');
 line('M36 30Q42 17 55 14',4.5,white);dot(61,12,2.2,white);
 dot(79,38,13.2,white,2.6);dot(57,38,14.6,white,2.6);
 dot(83,39,4,ink);dot(61,39,4.1,ink);
 path('M51 56Q66 61 83 55Q80 74 68 74Q56 74 51 56Z','#72304f',2.45);
 path('M57 67Q63 61 69 65Q74 62 78 66Q68 81 57 67Z','#fc6e92',1.4);
 line('M49 58L52 54M84 53L86 57',1.75);
}
function lava(){
 // Complete central fill. Molten channels stay visible with red hit tint.
 rect(2.5,2.5,95,95,5.3,'#ffab05',3.5);
 const rocks=[
 ['M4 5L42 4L39 15L24 26L13 25L4 18Z','M9 8L20 16L31 13L23 22H13Z'],
 ['M51 4H79L73 22L61 30L41 23L45 11Z','M49 10Q57 18 72 10L67 21L58 24L47 20Z'],
 ['M88 5L96 7V33L83 28L80 20Z','M90 11L94 27L87 24L85 19Z'],
 ['M4 29L16 31L30 47L22 62L4 72Z','M5 38L21 48L14 60L5 63Z'],
 ['M24 32L34 25L54 33L60 41L48 46L32 43Z','M32 32L43 36L52 36L46 42L35 40Z'],
 ['M63 35L76 26L96 42V67L79 63L67 50Z','M70 40L90 45L92 59L80 57Z'],
 ['M36 50L54 52L67 64L62 79L42 83L28 70Z','M37 56L50 63L60 61L56 75L43 78L34 70Z'],
 ['M4 80L23 69L35 86L29 96H6Z','M8 84L20 79L29 86L24 93H10Z'],
 ['M45 89L66 81L78 96H40Z','M49 91L64 88L69 94H46Z'],
 ['M72 69L83 70L96 76V95L86 96L71 82Z','M76 73L92 80V91L84 88Z']];
 for(const [d,facet] of rocks){path(d,'#cb331b',2.1,'#ff6014');flat(facet,'#991829');}
 line('M4 24L21 29L32 47L25 66L4 76M32 47L54 49L65 42L61 33L77 23L85 5M61 33L37 23L47 6M65 42L72 60L95 72M71 60L67 82L35 96M35 96L40 85L25 66',2.5,'#ffe94d');
 line('M32 42L32 46L41 47M51 48L56 47L62 43M65 35L74 27M68 69L67 78M16 70L22 67',1.5,'#fff7bd');
 for(const [x,y,r] of [[15,20,2.3],[11,16,1.2],[40,55,1.7],[72,48,1.7],[87,83,2.3],[50,85,1.5]])dot(x,y,r,'#ff7c0e');
}
function oven(){
 const cream='#fff3d8', shadow='#d1b2a7';
 rect(10,97,20,18,4,'#777799',2.6);rect(69,97,20,18,4,'#777799',2.6);
 rect(6,30,88,79,4,cream,3.3);
 rect(11,4,77,25,4,cream,3.4);
 rect(38,8,24,8,2,'#384761',2);
 line('M43 10L42 14M49 10H52L51 14H48ZM55 10H58L57 14H54Z',1.3,'#84fcc3');
 path('M11 19H88L96 41V58H4V41Z',cream,3.3);
 flat('M6 44H94V48H6Z',shadow);line('M5 42H95',1.8);
 for(const [x,y]of [[31,24],[69,24],[28,35],[71,35]]){
   oval(x,y,13,4,'#69627b',2.1);oval(x,y,6,1.9,ink,0);
 }
 for(let i=0;i<4;i++){
  dot(21+i*19,50,4.45,'#9294b4',1.9);line('M'+(20+i*19)+' 49l2 -2',1.45,white);
 }
 rect(14,69,72,32,4,'#413451',2.5);
 rect(19,73,62,23,3,'#665775',1.6);
 flat('M23 94Q30 80 41 87Q47 75 54 86Q66 78 73 94Z','#fe8a26');
 flat('M34 94Q46 84 49 91Q58 85 65 94Z','#ffe06b');
 line('M26 82L32 76M33 83L40 76M67 85L75 77',2.3,'#d6d7ea');
 rect(15,62,70,7,3,'#b2bada',2.35);
 line('M19 64H80',1.8,white);
 line('M10 105H90',2.8,shadow);
}
function pad(){
 rect(3,26,94,55,4,'#676185',3.2);
 rect(3,21,94,51,5,'#b6c4de',3.2);
 line('M7 63V31Q7 24 14 25H84',2.3,'#f9f7ff');
 for(const [x,y] of [[11,29],[89,29],[11,64],[89,64]]){
  dot(x,y,3.7,'#7781a4',1.8);line('M'+(x-1.2)+' '+(y+1.2)+'l2.4 -2.4',1.3,white);
 }
 oval(50,45,35,21,'#666685',3.2);oval(50,42,35,19,'#ced8e9',2.6);
 path('M21 39V21H79V39Q77 56 50 56Q23 56 21 39Z','#cc1022',3.2);
 flat('M24 34L33 37L33 51Q23 47 24 34Z','#ff4838');
 flat('M61 31L77 24V40Q75 51 61 53Z','#961028');
 oval(50,22,29,18,'#ff3128',3.1);
 line('M31 19Q35 11 48 10',4.3,'#ffded7');
 dot(55,10,2,white);line('M45 36Q64 39 73 27',2.7,'#ff7964');
}
function page(){
 path('M29 8L94 25Q90 54 71 86L54 96L4 82Q24 58 29 8Z',gold,3.5);
 path('M32 13L89 28Q83 54 70 77L55 91L10 80Q26 53 32 13Z',white,1.35,'#d46d1b');
 path('M54 91L59 75L71 77Z','#ffe66c',1.8,'#b66c1e');
 line('M39 20Q34 52 19 80',1.4,'#ff9b93');
 for(let i=0;i<6;i++)line('M'+(37-i*2.6)+' '+(28+i*8)+'l'+(i===5?23:38)+' '+(i===5?6:10),2.25,'#6fa0de');
 spark(14,21,10,'#fff168',2.5);spark(85,10,7.8,'#fff168',2.5);spark(87,81,10,'#fff168',2.5);
}
function drop(){
 path('M50 4C44 40 4 62 4 91Q4 132 50 134Q94 132 96 91C96 60 58 38 50 4Z','#16bbf8',4.6);
 flat('M9 99Q59 131 83 74L89 66Q107 114 62 130Q22 137 9 99Z','#1469de');
 flat('M26 65Q42 45 50 25Q53 38 67 54Q52 43 26 65Z','#62e8ff');
 line('M18 87Q16 77 30 63',6.5,white);dot(20,99,3.6,white);
 line('M59 124Q81 116 85 97',3.8,'#76f7ff');
}
function flash(){
 path('M58 3L62 30L91 18L75 40L103 51L75 57L88 84L61 71L47 97L42 71L15 83L28 59L3 46L30 41L18 15L44 28Z','#ff3172',3.6);
 flat('M55 15L59 36L81 26L70 43L91 50L68 54L78 75L58 64L49 86L45 64L24 74L35 55L14 48L37 44L27 25L46 35Z','#ffdf27');
 flat('M54 27L56 44L70 36L62 47L80 50L60 53L68 65L55 58L50 75L49 56L34 64L42 53L26 48L43 46L36 35L49 43Z',white);
}
const actors=[[200,94,sedan],[105,100,heart],[130,100,helper],[100,100,lava],[100,120,oven],[100,84,pad],[100,101,page],[100,138,drop],[106,100,flash]];
if(cells.length!==actors.length)throw Error('The adventure sheet must have nine regions.');
for(const [i,{xyxy:[x,y,r,b]}]of cells.entries()){
 const [w,h,pose]=actors[i];
 svg+='<svg x="'+x+'" y="'+y+'" width="'+(r-x)+'" height="'+(b-y)+'" viewBox="0 0 '+w+' '+h+'" preserveAspectRatio="none" overflow="hidden">';
 pose();svg+='</svg>';
}
const file=join(dir,'AdventureProps.png');
const run=spawnSync('inkscape',['--pipe','--export-filename='+file,'--export-background-opacity=0'],{input:svg+'</svg>',encoding:'utf8'});
if(run.error||run.status)throw Error(run.error||run.stderr);
console.log(file);
