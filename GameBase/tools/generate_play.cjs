// Run with Node and pngjs from GameBase. One entry per game, in display order.
// Art functions paint an eight-frame loop inside a 156 x 110 window.
const fs=require('fs'),{PNG}=require('pngjs')
const root=process.env.GAMEBASE||process.cwd()
const read=id=>PNG.sync.read(fs.readFileSync(root+'/assets/'+id+'.png'))
const meadow=read('pet_meadow'),mei=read('sprite_mei_preview'),soot=read('sprite_catbus_soot_preview'),mole=read('sprite_soot_mole_preview'),nut=read('sprite_acorn_preview'),body=read('approved/stand0'),eyes=read('approved/parts')
const ink=0x44313d,deep=0x244846,white=0xfff9de,cream=0xffedbb,tan=0xe8ae63,wood=0xb56c42,brown=0x784633,green=0x37845d,mint=0x76b764,lime=0xc3e477,blue=0x5583a4,sky=0x91d7e3,red=0xe56051,gold=0xffce52
const letters={
 A:'0e11111f111111',B:'1e11111e11111e',C:'0f10101010100f',D:'1e11111111111e',E:'1f10101e10101f',F:'1f10101e101010',G:'0f10101311110f',H:'1111111f111111',I:'0e04040404040e',J:'0702020212120c',K:'11121418141211',L:'1010101010101f',M:'111b1515111111',N:'11191515131111',O:'0e11111111110e',P:'1e11111e101010',Q:'0e11111115120d',R:'1e11111e141211',S:'0f10100e01011e',T:'1f040404040404',U:'1111111111110e',V:'11111111110a04',W:'1111111515150a',X:'11110a040a1111',Y:'11110a04040404',Z:'1f01020408101f',"'":'04040800000000','-':'0000000e000000'
}
let p
function create(w,h){p=new PNG({width:w,height:h});p.data.fill(0)}
function dot(x,y,c){if(x>=0&&y>=0&&x<p.width&&y<p.height)p.data.writeUInt32BE(c*256+255,(p.width*y+x)*4)}
function r(x,y,w,h,c){for(let j=y;j<y+h;j++)for(let i=x;i<x+w;i++)dot(i,j,c)}
function box(x,y,w,h,d,c){for(let j=0;j<h;j++){let k=Math.max(0,d-Math.min(j,h-1-j));r(x+k,y+j,w-2*k,1,c)}}
function disc(x,y,w,h,c){for(let j=-h;j<=h;j++){let n=Math.floor((w+.35)*Math.sqrt(1-(j/(h+.35))**2));r(x-n,y+j,n*2+1,1,c)}}
function txt(s,x,y,z,c){x-=Math.floor((s.length*6-1)*z/2);for(let ch of s){let rows=letters[ch];if(rows)for(let j=0;j<7;j++)for(let i=0;i<5;i++)if(parseInt(rows.slice(j*2,j*2+2),16)&(16>>i))r(x+i*z,y+j*z,z,z,c);x+=6*z}}
function blit(a,x,y,u=0,v=0,w=a.width,h=a.height){for(let j=0;j<h;j++)for(let i=0;i<w;i++){let k=((v+j)*a.width+u+i)*4;if(a.data[k+3]>=128)dot(x+i,y+j,a.data.readUInt32BE(k)>>>8)}}
function tile(x,y,w,h,c,edge=ink,shine=white){box(x,y,w,h,3,edge);box(x+1,y+1,w-2,h-3,2,c);r(x+3,y+2,w-6,1,shine)}
function spark(x,y,c){r(x-2,y,5,1,c);r(x,y-2,1,5,c)}
function leaf(x,y,d){for(let j=0;j<8;j++){let h=Math.min(j+1,8-j,3);r(x+j*d,y-j-h,1,2*h+1,deep);r(x+j*d,y-j-h+1,1,h,lime);r(x+j*d,y-j+1,1,h-1,mint)}}
function button(x,y,w,h,c,edge,label){box(x,y,w,h,7,ink);box(x+1,y+1,w-2,h-3,6,edge);box(x+2,y+2,w-4,h-7,5,c);r(x+8,y+3,w-16,2,c===green?mint:white);txt(label,x+w/2,y+Math.floor((h-16)/2),2,c===green?white:ink)}
function shell(){
 create(240,320);blit(meadow,0,0)
 for(let x of [61,177]){r(x,0,4,22,brown);r(x+1,0,1,22,tan)}
 box(40,15,160,37,6,ink);box(41,16,158,34,5,brown);box(43,17,154,30,4,wood);box(44,18,152,27,3,tan)
 r(49,19,142,2,cream);txt("LET'S PLAY",120,25,2,ink)
 for(let x of [50,189]){disc(x,32,2,2,brown);dot(x,31,cream)}
 leaf(40,27,-1);leaf(40,27,1);leaf(199,27,1);leaf(199,27,-1)
 box(34,60,172,163,7,ink);box(35,61,170,160,6,wood);box(36,62,168,156,5,cream)
 box(38,64,164,152,4,white);r(40,66,160,114,deep)
 for(let d of [-1,1]){let x=d<0?0:207;button(x,112,33,55,cream,wood,'')
 for(let i=0;i<=9;i++){let u=x+16+d*(4-i);r(u-2,137-i,5,3,ink);r(u-2,137+i,5,3,ink)}}
 box(73,226,94,17,6,deep)
 button(10,253,104,54,cream,wood,'BACK')
 button(126,253,104,54,green,deep,'START')
 for(let i=0;i<7;i++)r(137+i,272+i,1,14-2*i,white)
 return p
}
function clearing(){r(0,0,156,110,sky);disc(37,19,23,4,white);disc(35,15,12,6,white);disc(128,12,16,3,white);disc(82,71,74,36,mint);disc(0,70,50,32,green);disc(156,68,44,30,green);r(0,61,156,49,lime);r(0,62,156,3,mint);for(let x of [12,50,96,130]){r(x,71,3,2,mint);r(x+3,69,1,2,mint)}}
function pet(x,y,t){disc(x,y,16,2,0x87b775);blit(body,x-20,y-54);blit(eyes,x-9,y-29,t===6?36:0,54,18,6)}
function catchGame(t){clearing();pet(36,99,t)
 let x=[62,70,78,86,94,102,110,118][t];blit(nut,x,Math.min(74,3+Math.floor(t*t*1.5)))
 blit(nut,3,8+(t+4)%8*10)
 let u=[68,73,80,90,99,107,112,116][t]
 for(let j=0;j<16;j++){let w=20-Math.floor(j/3);r(u-w,81+j,2*w,1,ink);r(u-w+2,81+j,2*w-4,1,j%5===0?wood:tan)}
 for(let i=-12;i<=12;i+=6)r(u+i,83,2,12,wood)
 tile(u-23,77,46,8,0xffc55e)
}

function felt(c,c2){r(0,0,156,110,c);for(let i=0;i<10;i++)for(let j=0;j<7;j++){let x=i*18+(j%2?8:0),y=6+j*16;disc(x,y,2,2,c2);dot(x,y,c)}}
function board(w,h,c,c2){felt(c,c2);tile(78-w/2,55-h/2,w,h,tan,brown);box(82-w/2,59-h/2,w-8,h-9,2,brown)}
function tic(t){board(100,100,0xaadbd3,0x86c6be)
 for(let i=0;i<9;i++){let x=33+i%3*30,y=10+Math.floor(i/3)*30;tile(x,y,30,30,cream,brown)
 if([0,4].includes(i)||i===8&&t>=4)for(let k=-8;k<=8;k++){r(x+13+k,y+12+k,4,4,red);r(x+13+k,y+12-k,4,4,red)}
 if([1,5,6].includes(i)){disc(x+15,y+14,10,10,blue);disc(x+15,y+14,6,6,cream)}}
 if(t>4){spark(118,73,white);spark(94,93,white)}}
function whack(t){clearing();for(let [i,x] of [28,78,128].entries()){
 let y=i===1?97:68;disc(x,y,24,8,wood);disc(x,y-2,24,8,tan);disc(x,y-2,21,6,ink)
 let h=[0,14,33,42,39,14,0,0][(t+i*3)%8];if(h)blit(mole,x-22,y-h,(h>=33?2:4)*44,0,44,h)
 if(h===42){spark(x+21,y-40,gold);spark(x-23,y-34,white)}}}
function cross(t){r(0,0,156,110,mint);for(let i=0;i<3;i++){let y=17+i*27;r(0,y,156,24,0xdca563);r(0,y,156,2,wood);r(0,y+2,156,2,cream)
 for(let j=0;j<6;j++)r(j*28,y+13,13,2,cream)
 let x=(t*13+i*47)%156;blit(soot,i===1?134-x:x,y+1)}
 blit(mei,65,79-Math.floor(t/2)*19);tile(54,0,48,16,wood);txt('GOAL',78,5,1,white)}
function slide(t){board(84,104,0xc0dd92,0xa2c879)
 for(let i=0;i<11;i++){
 let x=i%3*24+42,y=Math.floor(i/3)*23+9
 if(i===10)x+=[0,0,8,16,24,24,16,8][t]
 r(x,y,23,22,sky);blit(meadow,x,y,9+i%3*24,48+Math.floor(i/3)*23,23,22)
 }}
function four(t){felt(0x9ed7e6,0x83c0d1);tile(15,5,126,100,blue,deep);for(let i=0;i<7;i++)for(let j=0;j<6;j++){
 let x=27+17*i,y=91-j*15;disc(x,y,7,7,deep)
 let v=['yr','ryy','ryr','yrr','yy','yrr',''][i][j]
 if(v){disc(x,y,6,6,v==='r'?red:gold);r(x-3,y-4,4,1,cream)}}
 let y=[-6,8,23,38,55,63,60,61][t];disc(95,y,7,7,ink);disc(95,y,6,6,red);r(92,y-4,4,1,cream)}
const grove=read('descent_grove'),branches=read('descent_branches')
function descent(t){
 blit(grove,0,0,0,0,156,110)
 for(let j=0;j<3;j++){
  const x=j%2?76:-48,y=45+j*42-t*5
  blit(branches,x,y-24,0,[1,2,0][j]*44,128,44)
 }
 blit(mei,30+9*t,11-t*5+[0,0,0,0,0,8,23,42][t],24*(t%6),0,24,34)
}
const pathArt=read('forest_path')
function forestRun(t){
 blit(meadow,0,0,0,61,156,110)
 for(let x=-t*8;x<156;x+=64)blit(pathArt,x,50,0,0,64,60)
 blit(pathArt,102-8*t,58,128,0,40,30)
 blit(nut,88,16)
 blit(mei,25+t*7,53-[0,18,30,38,40,34,20,0][t],24*(t%6),0,24,34)
}
// Same assembled stand and walk poses as the race, from generate_growth.py.
// The sheet faces left. Mirror both strides and face forward on red.
const raceSheet=read('growth_runtime_preview')
function race(t){
 const light=t<5?2:t===5?1:0
 const step=Math.min(t,5)
 for(let y=0;y<26;y++)blit(meadow,0,y,0,101+y*3,156,1)
 tile(51,1,54,24,deep,brown)
 for(let i=0;i<3;i++){
   const x=62+i*16
   disc(x,12,7,7,ink)
   disc(x,12,5,5,i===light?[0xff4742,gold,0x57ff62][i]:0x485356)
   if(i===light)disc(x-2,10,1,1,white)
 }
 for(let [lane,stage] of [1,2,0].entries()){
   const y=26+28*lane,foot=y+25
   r(0,y,156,28,0xc2e46d)
   for(let x=0;x<156;x+=6){
     const edge=(x/6+lane)%3
     r(x,y+5+edge,6,21-edge,0xd6a360)
     r(x,y+7+edge,6,19-edge,0xf7ca84)
     dot(x+2,y+10+(x+lane)%13,cream)
   }
   for(let x=7+lane*10;x<156;x+=38){spark(x,y+2,white);dot(x,y+2,gold)}
   r(22,y+7,1,19,cream)
   for(let j=0;j<5;j++)for(let k=0;k<2;k++)r(136+k*4,y+6+j*4,4,4,(j+k)%2?cream:ink)
   const cx=24+step*[14,18,16][lane],pose=light===0?0:1+t%2
   const h=[19,23,27][stage],srcH=[54,78,112][stage],w=Math.round(100*h/srcH)
   disc(cx,foot,10,1,0xc28c52)
   if(pose){disc(cx-13,foot-2,2,1,cream);dot(cx-16,foot-4,white)}
   for(let v=0;v<h;v++)for(let u=0;u<w;u++){
     const sx=pose*100+Math.floor(((pose?w-1-u:u)+.5)*100/w)
     const sy=(stage+1)*116-srcH+Math.floor((v+.5)*srcH/h)
     const c=raceSheet.data.readUInt32BE((sy*raceSheet.width+sx)*4)>>>8
     if(c!==0xc6e8b0)dot(cx+u-Math.floor(w/2),foot-h+1+v,c)
   }
 }
}
const cafeArt=read('cafe')
function cafe(t){
 for(let y=0;y<110;y++)for(let x=0;x<156;x++){
  const u=7*x,v=7*y+Math.abs(4-t)*7
  dot(x,y,cafeArt.data.readUInt32BE((v*cafeArt.width+Math.min(u,cafeArt.width-1))*4)>>>8)
 }
}
const dashBus=read('crossing_bus')
function dash(t){
 blit(meadow,0,0,0,0,156,110)
 r(0,31,156,73,0xd58d49)
 for(let y of [34,57,80])for(let x=t*4-32;x<156;x+=32)r(x,y,26,4,0xeeb76a)
 const x=t*14-10
 r(x,80,30,12,red);r(x+6,74,17,8,red);r(x+8,76,13,5,sky)
 for(let i of [6,24])disc(x+i,92,4,4,ink)
 for(let i=0;i<3;i++){let cx=(x+30*i)%92;disc(cx,48,7,9,brown);disc(cx,48,6,8,gold);r(cx-2,45,4,6,cream)}
 for(let j=0;j<30;j++)for(let i=0;i<56;i++)blit(dashBus,144-i,54+[0,0,-10,-20,-23,-20,-10,0][t]+j,i,j,1,1)
}
const games=[['ACORN CATCH','SCENE_ACORN_CATCH',catchGame],['TIC-TAC-TOE','SCENE_TIC_TAC_TOE',tic],['SUSUWATARI HUNT','SCENE_WHACK_A_MOLE',whack],['CAT BUS CROSS','SCENE_CAT_BUS_CROSS',cross],['SLIDE PUZZLE','SCENE_SLIDE_PUZZLE',slide],['FOUR IN A ROW','SCENE_CONNECT_FOUR',four],['FOREST DESCENT','SCENE_FOREST_DESCENT',descent],['TRAFFIC RACE','SCENE_TRAFFIC_RACE',race],['FOREST RUN','SCENE_FOREST_RUN',forestRun],['FOREST CAFE','SCENE_FOREST_CAFE',cafe],['CAT BUS DASH','SCENE_BUS_DASH',dash]]
function card(i,t){create(156,144);r(0,0,156,144,white);games[i][2](t);r(0,110,156,2,deep);const name=games[i][0];
 const words=name.split(' ')
 if(name.length>13 && words.length===2 && words.every(w=>w.length<=13)){
  txt(words[0],78,113,2,ink)
  txt(words[1],78,129,2,ink)
 }else txt(name,78,name.length>13?124:121,name.length>13?1:2,ink)
 return p
}
const shellArt=shell(),cards=games.map((_,i)=>Array.from({length:8},(_,t)=>card(i,t)))
// Every row can reuse the left and right edges of a similar row.
// Store only the middle as [run length, palette index] pairs.
// The first palette entries keep the original RGB565 colours. Rare
// colours from the full-colour mini-game sprites use the closest match.
const all=[shellArt,...cards.flat()],hist=new Map()
function rgb(d,i){return (d[i]>>3)<<11|(d[i+1]>>2)<<5|(d[i+2]>>3)}
for(let im of all)for(let i=0;i<im.data.length;i+=4){
 const v=rgb(im.data,i);hist.set(v,(hist.get(v)||0)+1)
}
const pal=[...hist.keys()].sort((a,b)=>hist.get(b)-hist.get(a)).slice(0,256)
const distance=(a,b)=>((a>>11)-(b>>11))**2+(((a>>5&63)-(b>>5&63))/2)**2+((a&31)-(b&31))**2
const indices=new Map([...hist.keys()].map(c=>[c,pal.indexOf(pal.reduce((p,v)=>distance(v,c)<distance(p,c)?v:p))]))
const bytes=[],offsets=new Map(),pool=[]
function encode(im){
 const rows=[]
 for(let y=0;y<im.height;y++){
  const row=Buffer.alloc(im.width)
  for(let x=0;x<im.width;x++)row[x]=indices.get(rgb(im.data,4*(im.width*y+x)))
  const key=row.toString('base64')
  if(!offsets.has(key)){
   let cost=[0]
   for(let i=0;i<row.length;i++)cost.push(cost[i]+(row[i]===row[i-1]?0:2))
   let best={size:cost.at(-1),l:0,h:im.width,ref:0,depth:0}
   for(let other of pool){
    if(other.row.length!==im.width||other.depth>=5)continue
    let l=0,h=im.width
    while(l<h&&row[l]===other.row[l])l++
    while(h>l&&row[h-1]===other.row[h-1])h--
    let size=cost[h]-cost[l]+(cost[l]===cost[l+1]?2:0)
    if(size<best.size)best={size,l,h,ref:other.offset,depth:other.depth+1}
   }
   const {l,h,ref,depth}=best,offset=bytes.length/2
   if(offset>=65536)throw Error('Row offset overflow')
   pool.push({row,offset,depth});offsets.set(key,offset)
   bytes.push(l,h,ref&255,ref>>8)
   for(let i=l;i<h;){let j=i+1;while(j<h&&row[j]===row[i])j++
     bytes.push(j-i,row[i]);i=j}
  }
  rows.push(offsets.get(key))
 }
 return rows
}
const baseRows=encode(shellArt),frameRows=cards.flatMap(frames=>frames.flatMap(encode))
function table(type,name,arr){
 let lines=[]
 for(let j=0;j<arr.length;j+=24)lines.push('  '+arr.slice(j,j+24).join(',')+',')
 return 'static const '+type+' '+name+'[] PROGMEM = {\n'+lines.join('\n')+'\n};\n'
}
const header='// Generated by tools/generate_play.cjs. Add games to its games array.\n#pragma once\n#include "GameSceneIds.h"\nnamespace PlayArt {\n'+
'static const int scenes[] = {\n'+games.map(([title,id])=>'  '+id+', // '+title).join('\n')+'\n};\n'+
'constexpr int count = sizeof(scenes)/sizeof(scenes[0]);\nconstexpr int width=156, height=144, frames=8;\n'+
table('uint16_t','palette',pal)+table('uint16_t','base',baseRows)+table('uint16_t','cards',frameRows)+table('uint8_t','runs',bytes)+'}\n'
fs.writeFileSync(process.env.PREVIEW?'PlayArt.h':root+'/src/PlayArt.h',header)
console.log(bytes.length+512+2*(baseRows.length+frameRows.length),'bytes')
if(process.env.PREVIEW){
 const encodePNG=im=>PNG.sync.write(im).toString('base64')
 fs.writeFileSync('data.json',JSON.stringify({base:encodePNG(shellArt),images:cards.map(series=>series.map(encodePNG)),names:games.map(g=>g[0])}))
}
