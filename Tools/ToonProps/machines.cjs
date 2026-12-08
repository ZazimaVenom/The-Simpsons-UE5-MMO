// Native path masters for the Springfield parade and street action.
// node Tools/ToonProps/machines.cjs [output-directory]  (Inkscape 1.2+ on PATH)
'use strict';
const {begin,finish,ink,white,sun,pink,aqua,navy,path,fill,line,dot,oval,box,group,end,at,tube,sparkle,grad,jewel}=require('./render.cjs');
// Krusty's inflatable parade float. The long curly string keeps it legible against the horizon.
begin(136,164,4);
line('M68 99Q58 118 83 124C116 131 103 143 88 145Q67 149 80 160',2.2);
line('M69 100Q60 117 84 123',.9,'#f1e4bd');
path('M65 94L61 106Q69 109 75 105L71 95Z','#dc4e40',2.4);
const scalp=grad('hair',['#56e4a5','#19b684','#117a67']);
for(const side of [-1,1]){
 group('translate(68 4) scale('+side+' 1)');
 path('M25 31Q35 28 43 21L42 28Q56 20 63 7C67 27 59 44 52 48L57 47Q48 61 29 59Z',scalp,3);
 line('M35 38Q51 34 59 21M42 44L48 40',2.3,'#a0f6d3');
 end();
}
path('M53 15C46 7 56 3 61 8Q64 1 70 7Q76 2 81 11Q85 11 82 18Z','#26cd96',2.6);
oval(68,54,37,44,grad('clown',['#ffed51','#ffd326','#e89924']),3.2);
for(const i of [-1,1]){
 group('translate(68 0) scale('+i+' 1)');
 path('M32 49C43 42 48 54 42 61Q40 65 35 64',sun,2.4);
 line('M36 56Q40 51 40 57',1.5);
 end();
}
path('M37 59C33 39 45 15 69 14Q96 12 100 47Q100 53 96 60L94 73L81 89Q65 103 50 87Z',white,2.1);
path('M35 60C27 45 47 42 55 48Q68 55 80 48C96 41 108 53 100 64L82 88Q65 106 50 84Z','#d7a375',2.4);
fill('M47 75Q63 86 90 74L80 88Q65 102 51 83Z','#bd7956');
for(let x of [56,79]){dot(x,38,13.7,white,2.1);dot(x+(x===56?2:-2),39.3,2.55,ink)}
line('M43 30Q49 22 57 24M78 23Q86 22 91 31',2.5);
oval(68,49,9.7,8.5,'#ef352a',2.2);oval(65,46,3.3,2.1,'#ffae88',0);
path('M41 59Q66 66 95 58Q81 87 67 86Q52 85 41 59Z','#672434',2.3);
path('M43 60Q64 65 93 59L86 69Q68 74 49 69Z',white,1.7);
line('M56 63L58 70M68 63V71M80 62L79 70',1.3);
path('M57 80Q61 74 68 77Q73 73 78 80Q69 91 57 80Z','#fd696a',1.4);
line('M39 63Q38 59 44 57M91 56Q97 56 97 61',1.9);
line('M42 28Q46 20 57 18',3.2,white);sparkle(34,36,5);
finish('Airship');
function helo(news){
 begin(168,100,3);
 const base=news?'#ee5a34':'#61be68',low=news?'#b93b4d':'#31837d',accent=news?sun:'#ffdf48';
 // Contrasting rim and broad white swipes keep the revolving shapes legible on blue and purple skies.
 tube('M71 64L11 36L14 28L76 44',9,base,2.2);
 path('M16 44L8 14L20 15L36 45Z',base,2.6);line('M13 20L22 21',2.2,accent);
 dot(18,36,14,'#235475',2.4);
 for(const angle of [0,120,240]){
  at(18,36,angle);
  path('M-2 0L-5 -11L1 -12L2 0Z',white,1.2);end();
 }
 dot(18,36,3.7,accent,1.4);
 line('M88 69L80 90M130 72L124 89',4.5);tube('M63 90H142Q150 90 153 84',3.4,'#718eab',2);
 box(98,9,9,23,2,'#a1b1c9',2.6);
 box(84,20,37,13,4,low,2.8);
 path('M102 10C84 4 48 4 40 11Q57 17 102 13Q138 17 164 11Q154 4 102 10Z','#d9f8ff',2.9);
 line('M60 18Q73 20 82 18M120 17Q131 19 145 17',1.6,'#effefc');
 dot(102,11,5.5,accent,2);
 path('M59 42Q66 28 90 27H119C141 27 158 46 159 60Q161 78 141 81L92 80Q55 78 59 42Z',base,3.5);
 fill('M63 59Q83 72 156 66Q149 83 111 78Q69 80 63 59Z',low);
 line('M66 62Q108 70 153 63',4,accent);
 path('M120 32C136 34 148 41 153 57L122 58Z',grad('window',['#b0fffd','#54bfe6','#2f729f']),2.6);
 path('M100 32H114L116 58H100Z','#56c3e9',2.4);line('M103 47L111 36M129 48L137 39M131 55L143 43',2.5,white);
 line('M95 33V71H119V62M102 62H108',1.8);
 oval(78,49,15,14,news?'#444488':'#2c7263',2.3);
 if(news){
  path('M85 39C72 34 64 56 77 58C90 60 90 42 75 47Q79 41 85 43ZM74 51Q82 46 82 52Q82 57 74 54Z',sun,1.4);
 }else{
  path('M78 37L81 45L90 45L83 51L86 59L78 54L70 59L73 51L66 45L75 45Z',sun,1.7);
 }
 jewel(148,70,4.5,'#fff68c');
 finish(news?'Helicopter':'Rotor');
}
helo(true);helo(false);
// Nose to the right for the planet flyover. The City renderer mirrors its incoming flights.
begin(168,90,3);
path('M67 32L38 9Q37 5 44 5L70 6L111 36Z','#c63132',3.1);
path('M6 12L25 14L47 37L67 45L18 53Z','#ee3f38',3);
line('M15 21L28 24M18 27L34 31',3.5,'#ffdc54');
path('M78 35Q78 17 99 16Q113 15 122 35Z',grad('roof',['#b3faff','#67c7ef','#448fca']),3);
line('M88 29L96 20M98 28L104 21',2.6,white);
path('M13 37Q70 25 141 32Q151 33 150 45Q149 58 139 61C98 70 45 49 17 48Z','#f84734',3.2);
fill('M28 45L146 51Q142 64 104 61Q86 60 28 45Z','#b42737');
line('M49 36Q87 29 130 36',2.4,'#ff9f83');
path('M22 40L66 41L112 45L133 40V52L76 49Z',sun,1.5);
path('M21 41L4 50L9 55L42 45Z','#ffe544',2.3);
path('M74 49L37 80Q34 86 49 85L78 82L116 51Z','#f4453b',3.3);
path('M47 72L82 68L94 69L86 76L40 80Z',sun,1.9);
line('M76 54L58 68',2.4,'#ffbaa4');
dot(58,42,9,'#1662b5',2);
path('M58 35L60 40H65L61 43L63 48L58 45L53 48L55 43L51 40H56Z',white,0);
box(133,31,14,30,5,sun,2.7);
tube('M145 46H157',6,'#9095b6',2);
path('M156 47Q147 15 157 14Q165 15 159 45Q166 77 157 77Q148 77 156 47Z','#9edde9',2.4);
line('M149 19L148 33M164 53V69',1.7,'#b4f5ff');
jewel(158,46,6.8,'#f85241');finish('Plane');
// A wind-up toy on caterpillar treads. The spring key, smile and sprinkle donut read at small sizes.
begin(144,108,4);
tube('M93 46L104 21',5,'#fbc550',2.5);
at(104,20,20);for(const i of [-1,1]){oval(i*10,-2,11,10,'#ffcf39',2.5);dot(i*10,-2,4.2,'#a96c37',1.5)}end();
path('M29 58Q33 28 50 26H75Q94 26 108 54Z','#3ec9c2',3.1);
path('M29 54L37 33Q39 28 48 29H70L67 54Z','#2682a0',2.8);
for(let x of [44,57]){oval(x,42,7.2,9,white,2);dot(x-1.5,44,3.2,ink)}
box(16,66,117,36,17,'#3d3651',3.3);
for(let k=0;k<12;k++)line('M'+(27+8*k)+' 97l3 4',1.5,'#9f8ea5');
for(let x of [33,60,88,115]){
 jewel(x,85,11.4,'#70acc7');dot(x,85,5,'#fbc836',1.5);dot(x-1,84,1.5,white);
}
path('M7 61Q8 54 20 53L116 49Q131 49 137 63L138 73L6 75Z','#43cfbc',3.5);
fill('M10 67L134 63L136 71L8 73Z','#208895');
line('M19 58L120 54',3.2,'#9dffc9');
path('M23 60Q33 66 45 60Q42 69 35 69Q28 69 23 60Z',white,1.8);
jewel(13,64,4.3,'#ffcf39');jewel(128,61,5,'#ff5574');
at(84,47,-11);dot(0,0,18,'#fa9c3f',2.9);
path('M-15 1Q-18 -13 -6 -14Q4 -20 13 -9Q17 -4 15 6Q14 10 10 6Q6 3 5 10Q4 15 -1 9Q-6 6 -7 10Q-12 14 -13 5Z','#f06ba5',1.9);dot(0,0,6,'#a04355',2);line('M-11 -4l3 -4M5 -10l4 3M10 0h2',2,white);line('M-5 -11h4M-10 3l2 2',2,sun);end();
finish('Tank');
// Upright vacuum with a crooked handle, a pair of angry eyes, a snarling brush and an unruly cord.
begin(112,112,4);at(3,3,0,.98);
path('M32 76C14 81 2 77 6 59C12 38 35 48 21 63Q16 68 11 60', 'none',3);
tube('M54 25L47 11Q42 3 28 6L19 10',5,'#b8e7fc',2.4);
tube('M31 6L17 11',8,'#ce3e6c',2.6);
at(61,54,-15);
box(-24,-32,48,67,10,'#ee443e',3.3);
fill('M12 -29Q22 -30 22 -20V25Q19 34 10 32Z','#b82946');
line('M-18 -14V-23Q-18 -26 -9 -26',3.7,'#ffb06d');
for(let x of [-12,0,12])line('M'+x+' -20l6 0',2.1);
for(let i of [-1,1]){
 group('scale('+i+' 1)');
 path('M0 -3L19 -12Q23 11 9 10Q0 10 0 -3Z',white,2.1);dot(6,2,3,ink);line('M0 -4L19 -14',3);
 end();
}
path('M-14 22Q-6 8 11 18L15 25Q2 20 -14 22Z',ink,2);
line('M-9 19Q-2 14 10 19',1.7,white);
end();
for(let x of [28,92]){dot(x,94,12,navy,3);dot(x,94,6.2,'#b6c6df',2)}
path('M33 79L88 78Q94 77 96 86L101 103H12Q11 90 33 79Z','#f75646',3.2);
fill('M24 93L94 88L96 96H22Z','#c5283f');
line('M34 84H79',2.4,'#ffbf88');
box(9,94,91,10,2,'#64678b',2.8);for(let x=16;x<98;x+=10)line('M'+x+' 97l-3 4',2.7,'#cdcce5');
end();finish("Vacuum");
// Compact gust with a warm bolt and cold cloud for the twilight sky.
begin(132,96,4);
path('M37 55Q4 55 6 36Q9 20 25 23Q32 -1 55 6Q71 0 84 14Q104 7 110 27C134 28 132 60 106 60Q94 70 79 60Q60 71 50 58Q40 60 37 55Z',grad('storm',['#9a9acc','#7568aa','#454275']),3.4);
fill('M10 39Q16 46 34 43Q50 53 65 46Q89 52 98 46Q114 51 125 41Q123 57 106 58Q94 66 79 58Q63 68 51 56Q39 59 36 53Q14 52 10 39Z','#4d407e');
line('M14 32Q17 26 26 28M31 21Q38 7 53 11M59 11Q69 7 77 15',3.5,'#dee4ff');
path('M29 26L54 32Q39 51 29 26ZM84 23L60 32Q78 45 84 23Z',white,2.4);
dot(44,33,2.6,ink);dot(68,32,2.6,ink);
line('M47 45Q55 39 63 44',2.5);
path('M58 48L80 47L65 63H82L45 92L55 72L37 74Z',sun,3.5);
line('M59 53L46 68L58 67',2.5,white);sparkle(22,70,8,'#ffe670',2.2);sparkle(105,77,9,white,2);
finish('Hazard');
