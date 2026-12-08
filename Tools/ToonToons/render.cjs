// Springfield • supporting cast. Run node Tools/ToonToons/render.cjs with
// Inkscape on PATH to draw the nine transparent sprites, or use
// --proof /tmp/toons.png to render an exposure sheet without changing the game.
'use strict';
const {spawnSync}=require('node:child_process');
const {join,resolve}=require('node:path');
const out=resolve(__dirname,'..','..','ArtSource');
const ink='#221c2c',white='#fffefa',shadow='#d5d9f2',red='#f43b24',deep='#bd1c21',
      skin='#ffdc25',amber='#efa81b',blue='#4265ee',navy='#3235a4',lilac='#799aff',
      cat='#555667',coal='#393749',silver='#858699',green='#7cd82f',leaf='#329530',
      candy='#f6808b',wine='#6a263f';
let svg;
function begin(w,h,k){
 svg='<svg xmlns="http://www.w3.org/2000/svg" width="'+Math.round(w*k)+'" height="'+Math.round(h*k)+'" viewBox="0 0 '+w+' '+h+'" stroke-linecap="round" stroke-linejoin="round">';
}
function save(file){
 const r=spawnSync('inkscape',['--pipe','--export-filename='+file,'--export-background-opacity=0'],{input:svg+'</svg>',encoding:'utf8'});
 if(r.error||r.status)throw Error(r.error||r.stderr);console.log(file);
}
function path(d,c='none',w=2.9,e=ink){svg+='<path d="'+d+'" fill="'+c+'" stroke="'+(w?e:'none')+'" stroke-width="'+w+'"/>'}
function flat(d,c){path(d,c,0)}
function line(d,w=2,c=ink){path(d,'none',w,c)}
function el(x,y,rx,ry,c=white,w=2.7,e=ink){svg+='<ellipse cx="'+x+'" cy="'+y+'" rx="'+rx+'" ry="'+ry+'" fill="'+c+'" stroke="'+(w?e:'none')+'" stroke-width="'+w+'"/>'}
function dot(x,y,r,c=ink,w=0){el(x,y,r,r,c,w)}
function tube(d,c,w,e=2.7){line(d,w+e*2,ink);line(d,w,c)}
function g(x=0,y=0,a=0,k=1,b=k){svg+='<g transform="translate('+x+' '+y+') rotate('+a+') scale('+k+' '+b+')">'}
function end(){svg+='</g>'}
function gleam(x,y,k=1,c=white){
 g(x,y,0,k);path('M0 -11 Q2 -1 9 0 Q2 1 0 11 Q-2 1 -9 0 Q-2 -1 0 -11Z',c,1.4);end();
}
function eye(x,y,rx,ry,dx,dy,c=white,rad=3.4){
 el(x,y,rx,ry,c,2.5);
 dot(x+dx,y+dy,rad);
}
function nose(x,y,k=1){
 g(x,y,-8,k);
 el(0,0,8,6,ink,2);el(1,-2,3.6,1.3,white,0);end();
}
function hammer(x,y,a,k,c){
 g(x,y,a,k);
 path('M-7 -6 L103 -5 Q109 0 103 5 L-7 6Z',c?'#ffc43c':'#ce8343',2.9);
 flat('M10 1H104L103 4L10 5Z',c?'#e9870a':'#98512c');
 line('M23 -2L59 -2M68 -2L75 -2',1.45,c?'#fff4a1':'#ffbd7b');
 path('M-17 -31 Q-1 -37 16 -31 L19 -22 L19 23 L16 31 Q-2 37 -18 31 L-21 24 V-24Z',c?'#ffce25':'#bb7139');
 flat('M6 -32 L15 -30 L18 -22V21L14 30Q9 32 3 32Q12 7 6 -32Z',c?'#f2980c':'#914725');
 path('M-20 -24L-17 -31Q-2 -37 16 -31L19 -23Q0 -18 -20 -24Z',c?'#fff38b':'#ffbe72',2.3);
 line('M-19 23 Q-4 29 18 23',2);
 line('M-14 -16V6M-14 11V15',3.2,c?'#fff8a5':'#e89c57');
 if(!c)line('M-5 -9Q2 -1 -5 13M2 3V17M-9 5L-8 18',1.6,'#8b411e');
 end();
}
function glove(x,y,a,k,fill=white){
 g(x,y,a,k);
 path('M-8 -4Q-13 -10 -8 -13Q-4 -16 0 -11Q-1 -17 4 -17Q10 -17 10 -10Q13 -14 16 -11Q20 -8 15 -3Q21 -2 19 3Q18 7 10 8Q7 14 1 14L-6 13Q-13 11 -13 4Q-13 -2 -8 -4Z',fill,2.8);
 line('M0 -11L1 -7M10 -10L9 -7M-8 -4Q-3 -9 4 -5Q9 -2 4 2L-1 3M15 -3Q11 -6 8 -1Q6 4 12 5',2.1);
 end();
}
function mouseHead(){
 // Round lobes, two cheek tufts and a long tapered muzzle keep the
 // silhouette readable against the busiest Krustyland booth.
 el(16,-28,19,24,blue,3);
 el(19,-29,10,14,navy,2.1);
 path('M-20 -16Q1 -38 21 -16Q28 -10 29 -1Q40 6 53 5Q59 8 51 14Q44 20 30 20L35 25L27 25Q23 38 9 36Q-4 34 -8 26L-22 29L-17 20L-31 21L-23 12Q-36 0 -20 -16Z',blue);
 flat('M-23 4Q-12 22 2 23L10 34Q-5 33 -8 24L-20 27L-15 18L-27 20L-21 12Z',navy);
 el(-22,-19,22,25,blue,3);
 path('M-31 -8 Q-45 -33 -24 -35 Q-9 -35 -10 -14Q-14 -24 -21 -21Q-11 -10 -24 -7',navy,2.1);
 line('M-36 -30Q-30 -41 -17 -38',2.9,lilac);
 eye(23,-8,9.4,13,5,3);
 eye(10,-6,10.3,14,4,2);
 path('M2 -12Q2 -27 12 -26L35 -21L32 -13Q26 -9 17 -10L2 -15Z',blue,2.6);
 line('M2 -16Q-2 -18 -5 -15',2.3);
 path('M-1 9Q13 21 34 14Q25 32 15 31Q6 31 -1 9Z',wine,2.4);
 path('M6 24Q14 19 24 25Q15 37 6 24Z',candy,1.4);
 path('M19 16L30 15L30 24L25 24L24 22L23 24L18 23Z',white,1.9);
 line('M-5 11Q-1 5 3 7M32 4Q44 8 51 5M31 13L53 23M34 11L59 14',1.8);
 nose(53,6,.96);
}
function mouse(chase){
 const back=chase?navy:blue;
 // Tail and far leg overlap the jacket under the near arm.
 tube(chase?'M112 139C80 158 84 199 57 176Q48 167 40 174':'M116 137C85 145 85 178 64 164Q53 153 65 143',blue,3.6,1.85);
 if(chase){
  tube('M124 138Q134 143 132 160L99 167',back,8.2);
  path('M105 162Q95 156 89 156Q83 158 83 166Q81 178 87 183Q92 187 96 181L96 174L107 170Z',white);
  line('M86 174L94 175M89 167L96 169',1.9);
  tube('M122 140Q130 151 146 164L164 155',blue,8.7);
  path('M159 150Q166 142 170 145L175 151Q180 154 184 152Q192 150 196 155Q199 162 191 167L175 173Q168 175 166 170L159 160Q154 155 159 150Z',white);
  flat('M166 161Q170 168 192 162Q191 166 176 171Q170 174 167 169Z',shadow);
  line('M189 154Q185 156 187 161M182 154Q179 156 181 161M159 160L171 153',2);
 }else{
  tube('M110 138L95 158L113 171',navy,8.2);
  path('M111 164L98 175Q95 180 105 184L124 187Q134 185 129 178Q124 171 116 172Z',white);
  line('M120 175Q116 177 117 182M125 175Q122 179 123 183',1.8);
  tube('M126 139L131 157L125 191',blue,9);
  path('M117 183Q125 180 133 185L132 193Q148 185 155 193Q161 200 148 204L120 205Q113 204 115 194Z',white);
  flat('M116 197Q134 201 155 196Q152 202 146 202L119 203Z',shadow);
  line('M117 192L134 194M143 192Q139 193 141 199M150 192Q145 194 147 199',2);
 }
 path('M95 92Q89 89 88 81L85 64L97 60L110 87Z',back);
 tube(chase?'M131 106L158 122L187 113':'M134 108L147 123L164 116',blue,9);
 glove(chase?187:165,113,10,.72);
 path('M102 85Q111 78 132 87L146 104L138 111L143 137Q136 148 124 147L116 145L104 149L94 141Q93 127 99 110L88 99L90 86Z',red);
 flat('M98 101Q107 104 108 131L118 144L105 147L96 140Q95 126 101 108Z',deep);
 path('M115 93L129 92L137 144L120 144Z',white,2.2);
 line('M109 90L104 103L112 110L108 115L119 143M132 95L138 101L134 107L138 112',2.1);
 if(chase)hammer(37,131,-42,.91,true);else hammer(39,110,-40,.90,true);
 const xx=chase?93:89,yy=chase?80:69;
 tube('M102 100L'+xx+' '+yy,blue,9.6);
 path('M119 99Q111 110 101 112L91 100L104 87Z',red);
 glove(xx-2,yy-4,-32,.69);
 g(chase?132:126,chase?71:62,chase?5:-6,1.02);mouseHead();end();
}
function scratchy(){
 // A dark value range keeps Scratchy distinct from the bright blue mouse.
 tube('M112 137Q88 130 68 148C52 165 24 168 21 141',cat,13);
 line('M16 139Q18 155 35 154',3,silver);
 path('M114 132Q97 151 94 160L86 187Q74 185 69 190Q66 195 73 199Q79 204 98 201L108 179L129 156Z',coal);
 line('M79 192Q75 195 78 199M87 192Q83 196 86 201',2.3);
 path('M127 128L151 156Q157 163 146 171L130 186Q143 188 146 196Q147 202 137 204H108Q98 201 104 192L125 163L107 152Z',cat);
 flat('M121 155L129 163L110 193Q108 198 115 202L107 202L104 197L106 192L125 163L108 151Z',coal);
 line('M139 193Q132 193 134 202M130 192Q124 192 125 202',2.3);
 path('M99 86Q115 79 133 87C152 94 157 130 140 145Q125 156 104 147Q87 141 96 118L93 98Z',cat);
 flat('M99 101Q91 152 133 146Q119 153 102 144Q91 140 98 117Z',coal);
 path('M126 98Q141 92 147 119Q152 143 133 147Q120 151 115 133Q110 109 126 98Z','#dfdfe9',2.3);
 tube('M126 103L98 88L89 52',coal,12);
 hammer(45,66,-27,1.04,false);
 glove(90,46,-30,.83,white);
 tube('M106 105L88 80L110 41',cat,13);
 line('M89 82L104 103',3,silver);
 glove(109,37,-30,.86,white);
 g(144,68,-3);
 path('M-33 -15L-38 -54L-15 -35Q-5 -39 8 -34L27 -55L29 -16L32 -3L40 -7L36 5L43 8L26 17L19 30L4 36L-10 28L-30 30L-27 21L-44 19L-34 10L-42 4L-33 2Z',cat);
 flat('M-36 -51L-17 -34L-25 -32Z',silver);
 path('M-32 -42L-21 -30L-31 -24Z',candy,2);
 path('M14 -30L24 -43L23 -23Z',candy,2);
 flat('M-31 -16Q-25 13 -8 19L-1 30L-10 26L-27 28L-24 20L-39 18L-30 10L-37 6L-30 4Z',coal);
 path('M-11 6Q12 21 30 10Q23 29 14 35Q-4 42 -11 6Z',wine);
 path('M-1 28Q6 21 18 31Q11 41 -1 28Z',candy,1.8);
 path('M-7 9L1 12L1 22ZM20 14L29 10L22 23Z',white,1.9);
 eye(21,-7,11,14,5,3,'#ffe64d');eye(0,-5,13,15.5,5,1,'#ffe64d');
 path('M-15 -19L-21 -24Q-7 -24 10 -13L33 -25L32 -17L12 -7Z',cat,2.5);
 path('M-8 13Q-3 2 15 4Q34 -1 38 9Q40 15 30 15L19 13Q5 20 -8 13Z','#dadbe6',2.3);
 nose(20,4,1);
 line('M-5 9L-24 2M-6 12L-27 13M-5 15L-26 24M30 7L49 1M31 10L51 13M29 13L47 23',2.1);
 dot(3,10,1.3);dot(9,8,1.3);dot(7,13,1.3);
 end();
}
function imp(){
 const sea='#6ad4ff',dusk='#3f7cd3',trim='#284495',hoof='#4a4658';
 // Thin looping tail and two leathery wings.
 tube('M154 149Q188 141 185 117C181 86 204 85 195 55',sea,5.5,2.4);
 path('M198 40L205 62L195 57L185 62Z',sea);
 path('M156 98L175 74Q173 94 184 104Q167 97 162 113Z',dusk);
 path('M128 134Q116 151 118 159L130 170L114 184L94 185Q84 193 91 202L114 201L146 176L143 145Z',hoof);
 line('M98 191L97 201M105 191L107 201',2);
 path('M149 137Q152 162 163 169Q154 182 141 184Q129 187 130 201Q142 204 161 201L183 171L169 129Z',hoof);
 line('M139 193L139 201M146 192L148 200',2);
 tube('M143 96L108 117L73 117',dusk,9);
 path('M122 74Q143 71 151 83L168 121L175 142L165 138L164 148L155 141L151 151L144 142L134 150L132 142L120 145Q115 131 128 117L116 91Z',sea);
 flat('M149 93Q139 112 151 127L141 136L148 143L151 139L154 142L155 137L161 143L163 135L170 139L166 125Z',dusk);
 line('M128 131Q134 131 133 136',2);
 tube('M24 118L132 118','#f7c764',5.5,2.4);
 path('M14 98L35 102L29 106L46 114L46 122L28 131L35 135L14 139L16 122L22 126L31 121L9 118L31 114L21 109L16 114Z','#d5dbe8',2.4);
 glove(77,117,0,.7,sea);
 tube('M151 99L169 115L152 131',sea,10);
 glove(151,132,12,.71,sea);
 g(125,73,-4);
 path('M8 -39L28 -47L23 -34L40 -28L32 -22L45 -8L34 -4L40 6L26 6L31 20L12 14Z',ink);
 path('M-16 -32Q-30 -37 -25 -56Q-13 -47 -5 -41Z',white);
 path('M-36 -10Q-40 -34 -17 -42Q7 -49 22 -29L32 -32L27 -18L34 -7L23 -4Q25 7 9 13L10 19Q-3 21 -11 14L-19 8Q-29 13 -41 7Q-53 3 -46 -3Z',sea);
 flat('M11 -35Q23 -23 13 -9L4 7L8 16L13 16L9 12Q22 5 21 -6L30 -8L24 -18L29 -28L20 -25Z',dusk);
 path('M5 -34Q12 -53 23 -57Q27 -39 15 -28Z',white);
 path('M12 -18Q18 -24 26 -21L14 -10Z',candy,2.1);
 eye(-29,-17,10,12,-4,1,skin,2.9);
 eye(-9,-15,12.2,13,-4,0,skin,3);
 path('M-41 -30L-20 -24L3 -32L1 -26L-19 -19L-39 -25Z',trim,2.4);
 path('M-25 -7Q-48 -10 -51 -3Q-55 6 -33 4L-18 3',sea);
 dot(-44,-2,1.8);dot(-36,-3,1.7);
 path('M-37 5Q-16 9 2 -1Q-13 19 -37 5Z',wine,2);
 path('M-32 5L-24 6L-28 14ZM-12 5L-5 2L-7 11Z',white,1.6);
 line('M0 -4Q4 -4 6 0',2);
 end();
}
function frog(){
 const lime='#63cf39',light='#bcef5a',belly='#faf675';
 path('M110 129Q143 116 169 142Q183 154 153 179L179 181Q195 185 176 193L119 192L98 172Z',leaf);
 path('M64 92Q72 53 124 57Q164 64 172 95Q199 98 201 113Q201 134 161 134Q162 171 125 179Q86 195 47 167Z',lime);
 path('M103 128Q131 146 184 126Q148 142 164 163L175 186H135Q110 186 89 163L89 141',belly);
 path('M151 136L155 164L173 179L192 178Q199 184 191 188L161 193L133 165',lime);
 path('M166 179Q194 172 195 178Q197 183 188 184Q204 186 197 191Q195 193 182 191L171 192',lime,2.5);
 path('M73 162Q55 151 74 140Q92 132 114 152L122 180L142 186Q158 191 145 196L98 196L90 185L61 185Q27 179 21 154Q15 132 35 118Q58 101 80 114Q92 120 91 134',lime);
 flat('M25 136Q27 174 83 179L70 183Q23 183 22 153Z',leaf);
 path('M104 126Q100 140 114 154L137 176L163 178Q179 181 169 187L155 187Q168 195 155 196Q152 196 144 194Q149 202 138 201Q131 201 120 192L98 173L80 149',lime);
 line('M136 182L155 187M131 188L144 194',2.1);
 path('M40 150Q33 130 58 129Q75 129 88 141M52 147Q57 155 75 159', 'none',2.7);
 for (const [x,y,r] of [[44,127,5],[52,119,3],[68,121,4],[99,104,4],[89,99,6],[79,108,3]])dot(x,y,r,leaf);
 el(144,75,33,36,lime,3);
 path('M66 110Q65 42 99 33Q132 18 148 60L152 88',lime);
 eye(159,78,19,23,9,2,white,7);
 eye(116,76,31,33,15,2,white,8.5);
 line('M110 111Q139 130 179 122L200 115M114 107Q108 108 106 117',3);
 line('M78 69Q80 44 105 38',4,light);
 dot(187,108,2.4);dot(176,107,2.8);
}
function germ(bad){
 const c=bad?'#48df43':green,d=bad?'#169344':leaf,hi=bad?'#a4ff60':'#c7f866';
 const hand=(x,y,a,k)=>{
  g(x,y,a,k);
  path('M-14 0Q-16 -11 -7 -9Q-8 -20 -2 -21Q5 -22 5 -12Q13 -20 17 -15Q22 -10 12 -4Q24 -6 24 2Q23 9 11 8L1 14Q-7 16 -12 9Z',c);
  line('M-7 -9Q2 -9 1 -3L-5 1M5 -12L5 -9',2);end();
 };
 tube('M66 112L35 136',d,15);hand(29,139,131,.85);
 tube('M152 109L182 89',c,15);hand(186,84,-23,.86);
 path('M67 151L47 176Q30 180 32 194Q35 204 61 199L93 178Z',d);
 path('M127 168L142 195Q156 202 181 192Q189 185 181 178Q176 173 159 173L150 150Z',c);
 line('M43 188Q42 194 45 198M56 188Q54 194 56 199M166 181Q173 183 172 194M155 184Q162 186 161 197',2);
 path('M47 110Q55 66 99 62Q152 59 171 97Q190 135 164 163Q144 185 105 184Q64 184 45 155Q35 136 47 110Z',c,3.4);
 flat('M49 111Q44 174 123 173Q151 172 170 152Q155 184 102 182Q50 181 44 143Q41 126 49 111Z',d);
 // Aluminium hat, outward highlights and little riveted rim.
 path('M59 78L95 43L101 15L106 10L112 13L118 42L157 76Z','#e7eafa');
 flat('M106 15L111 15L117 44L151 75L120 72L109 44Z','#8a92b5');
 line('M80 64L97 47',5,white);
 path('M57 75Q110 60 157 74L162 84Q103 76 55 86Z','#b7bfdd');
 for(const x of [67,87,108,130,150])dot(x,76+.002*(x-109)**2,2,white,1.2);
 if(bad){
  eye(86,102,19,15,3,1,white,4.8);
  eye(128,102,19,15,-3,1,white,4.8);
  path('M65 84L106 101L149 82L151 91L108 108L64 94Z',c,2.9);
  line('M58 99L64 104M151 102L157 97',2);
  path('M48 116Q97 138 169 113Q163 168 113 170Q55 171 48 116Z',ink,3.2);
  path('M51 118L59 134L66 124L75 141L84 126L94 144L104 127L114 144L124 126L134 141L143 123L151 135L158 119L162 127L168 115Q107 139 51 118Z',white,1.9);
  path('M62 145L67 138L77 149L86 140L96 155L105 143L115 155L124 143L133 151L142 139L150 147L157 133L159 139Q115 191 62 145Z',white,1.8);
 }else{
  eye(123,102,18,22,6,0,white,4.8);eye(88,103,20,24,6,0,white,5);
  path('M61 125Q118 142 158 116Q150 166 113 165Q80 166 61 125Z',wine);
  path('M66 126Q113 139 154 119L149 132Q105 147 73 136Z',white,2.3);
  path('M86 153Q104 140 113 152Q126 143 137 155Q112 174 86 153Z',candy,1.8);
  line('M54 128Q56 120 67 121M151 112Q158 108 164 119',2.8);
 }
 for(const [x,y,r] of [[53,102,3],[59,110,2.4],[157,106,3.2],[161,95,2.4]])dot(x,y,r,hi);
}
function rival(){
 const c='#6ce2a3',d='#32aa81',metal='#37876f',trim='#b4f6bd';
 path('M54 129L66 178Q44 181 44 193Q44 204 83 202L91 162Z',d);
 path('M105 167L120 198Q143 206 175 196Q186 188 175 179Q166 175 147 175L146 150Z',c);
 line('M58 189L60 201M69 188L70 202M165 183Q171 188 168 198M151 186Q158 190 155 201',2.4);
 el(103,123,68,61,d);
 path('M78 77Q130 59 165 97Q195 143 149 170Q115 186 75 171',c);
 tube('M76 116Q56 133 77 151',d,19);
 glove(87,152,-15,1,c);
 path('M129 128Q148 119 159 128L178 143L156 150L136 152Q123 150 129 128Z',d);
 glove(169,142,28,.93,c);
 eye(143,100,17,23,8,2,white,5);
 eye(109,100,22,25,8,1,white,5);
 path('M102 117Q139 123 165 112Q167 126 148 133Q123 139 102 117Z',white,2.5);
 line('M122 120L129 133M137 119L141 133M151 116L153 129',1.7);
 path('M30 109Q10 54 58 28Q108 3 148 40Q161 50 167 64L182 72Q191 85 168 86Q110 63 64 97L61 113Q41 119 30 109Z',metal,3);
 flat('M34 97Q15 34 94 22Q28 36 53 102Z','#23635c');
 path('M46 92Q105 46 171 67L180 72Q118 55 51 104Z','#68c891',2.6);
 path('M51 95L42 65L56 61L72 89L72 117Q59 132 44 118Z',metal);
 dot(58,108,5,'#a9f5d8',1.8);
 line('M51 47Q71 28 103 31',5,trim);
 g(121,49,20,.87);
 path('M0 -17L5 -6L17 -5L8 3L10 15L0 9L-10 15L-8 3L-17 -5L-5 -6Z',skin,2.4);
 end();
}
function fairy(){
 // Princess Lisa flies left. Rear wings and slippers sit behind the dress.
 const pearl='#fffdfb',frost='#c6e8fd',bluegrey='#9faadc';
 path('M121 99C118 73 166 39 190 45C211 50 199 86 172 100C205 91 203 122 175 131Q153 138 127 119Z',pearl);
 flat('M130 99Q177 90 195 56Q198 75 170 100L149 109Q175 105 194 109Q189 127 166 129Q149 128 132 118Z',frost);
 line('M138 105Q171 92 185 69M138 111Q154 102 173 114M143 114L162 122',2.2,bluegrey);
 path('M150 136L170 157L188 167L183 179L159 171L135 151Z',amber);
 path('M172 160Q181 146 190 155Q193 157 191 164L202 172Q209 180 196 184L178 182L176 178L185 169Z',pearl);
 flat('M182 178L205 176Q200 184 183 181Z',frost);line('M187 167L191 164',2);
 path('M115 142L137 169L159 191L170 183L152 154L140 135Z',skin);
 path('M155 177L165 170L174 183Q179 189 173 198Q170 205 157 207Q144 209 146 198L157 191Z',pearl);
 flat('M146 201Q162 201 174 186Q171 201 154 205Q147 206 146 201Z',frost);
 line('M157 191L170 182',2);
 tube('M136 100Q158 106 174 92',skin,10);
 glove(176,89,-5,.62,skin);
 path('M105 85L130 83L142 97Q136 108 147 120Q170 129 173 152Q168 162 155 160Q148 168 136 163Q121 168 116 158Q105 159 99 153Q109 131 117 118Q113 109 106 107Q96 105 105 85Z',pearl);
 flat('M136 96Q121 104 135 120L154 155Q164 160 171 151Q158 158 157 149L145 125Q161 134 171 146Q164 129 145 121L137 108Z',frost);
 line('M126 133L116 157M139 136L140 152M149 134L158 156',2.5,bluegrey);
 path('M111 117L143 112L149 121Q129 124 109 129Z','#f391c3',2.4);
 path('M143 117Q153 99 165 108Q176 116 160 120Q175 130 163 135Q153 136 144 121Z','#fb8db2',2.5);
 dot(146,118,6,'#ffc6db',2);
 // Scalloped hair, long lashes and a tiny princess crown.
 g(111,64,7,-.986,.986);
 path('M-13 33L-14 23L-32 31L-30 16L-48 13L-37 -2L-49 -14L-33 -21L-37 -39L-18 -36L-13 -53L1 -41L16 -53L20 -34L40 -36L35 -18L44 -10L33 -3L30 5L36 14Q40 19 31 19Q32 26 23 27L12 27L13 33Q0 38 -13 33Z',skin,2.9);
 flat('M-45 12L-34 0L-43 -12L-32 -11Q-28 13 -9 20L-8 33L-12 32L-13 21L-31 29L-29 15Z',amber);
 path('M-18 1Q-27 -7 -30 4Q-31 15 -18 12',skin,2.3);
 line('M-26 6Q-25 2 -22 5L-24 7',1.9);
 line('M-5 -15L-9 -20M2 -19L1 -25M10 -19L12 -24M20 -19L19 -25M28 -18L30 -24M35 -15L39 -20',2.35);
 eye(25,-7,12.6,13.4,5,1,white,2.6);eye(6,-5,14,14.4,5,1,white,2.6);
 path('M22 1Q36 -2 39 4Q41 10 32 10L26 9',skin,2.2);
 line('M4 17Q16 24 34 17M4 20Q2 17 6 14',2.2);
 path('M-16 -31L-23 -51L-8 -44L-3 -58L7 -44L18 -54L15 -34Q1 -37 -16 -31Z','#fff9dc',2.4);
 dot(-23,-51,3,white,1.7);dot(-3,-58,3,white,1.7);dot(18,-54,3,white,1.7);
 path('M-2 -49L3 -42L-1 -37L-7 -41Z','#e35d98',1.8);
 end();
 for(let i=0;i<7;++i)dot(102+5.6*i,94+4*Math.sin(i*.53),3.2,white,1.6);
 tube('M113 106Q92 115 71 93',skin,11);
 path('M118 94Q130 102 122 112Q117 116 104 113Q99 109 102 100Q106 93 118 94Z',pearl,2.4);
 flat('M103 105Q112 113 124 102Q123 113 111 112Q104 112 103 105Z',frost);
 tube('M25 65L83 100',white,3.4,1.8);
 glove(69,91,28,.7,skin);
 g(23,63,-12,.92);
 path('M0 -19L6 -7L19 -5L9 4L12 18L0 11L-12 18L-9 4L-19 -5L-6 -7Z',skin,2.7);
 gleam(0,0,.8);
 end();
 gleam(39,36,.73);gleam(17,97,.55);gleam(191,33,.66);
}
// Keep the silhouettes optically centred for Slate, mirrored raids and stage quads.
function pose(draw,x,y){return ()=>{g(x,y);draw();end()}}
const entries=[
 ['ItchyMouse',pose(()=>mouse(false),11,4)],['Mouse',pose(()=>mouse(true),6,8)],
 ['Cat',pose(scratchy,5,2)],['Imp',pose(imp,3,1)],['Frog',pose(frog,-1,-5)],
 ['Germ',pose(()=>germ(false),0,4)],['Virus',pose(()=>germ(true),0,4)],
 ['GreenRival',pose(rival,4,0)],['FairyLisa',pose(fairy,5,4)]
];
if(process.argv[2]==='--proof'){
 begin(660,660,1.5);flat('M0 0H660V660H0Z','#91afd5');
 entries.forEach(([name,draw],i)=>{g(i%3*220,Math.floor(i/3)*220);draw();end()});
 save(resolve(process.argv[3]));
}else{
 for(const [name,draw]of entries){begin(220,220,512/220);draw();save(join(out,name+'.png'))}
}
