// Run from GameBase with Node and pngjs. Both pieces use the same 56x48 cell.
const fs=require('fs'), {PNG}=require('pngjs')
const colors={k:0x352332,h:0x593034,b:0x894333,c:0xc77136,o:0xf7a340,y:0xffe661,
 w:0xfff9e7,p:0xff7890,r:0xc73957,s:0xffd0a1,d:0xe99571,g:0xffedb2,t:0xedb956,
 a:0x9c593b,v:0x255043,l:0x6aba54}
let pic, mirror=false
function start(width,height){pic=new PNG({width,height});pic.data.fill(0)}
function save(name){fs.writeFileSync('assets/'+name+'.png',PNG.sync.write(pic))}
function dot(c,x,y){
 if(x<0||x>=pic.width||y<0||y>=pic.height)throw Error([x,y])
 pic.data.writeUInt32BE(colors[c]*256+255,(y*pic.width+x)*4)
 if(mirror)pic.data.writeUInt32BE(colors[c]*256+255,(y*pic.width+55-x)*4)
}
function rect(c,x,y,w,h){for(let j=y;j<y+h;j++)for(let i=x;i<x+w;i++)dot(c,i,j)}
function line(c,x,y,u,v){
 let n=Math.max(1,Math.abs(u-x),Math.abs(v-y))
 for(let i=0;i<=n;i++)dot(c,Math.round(x+(u-x)*i/n),Math.round(y+(v-y)*i/n))
}
function stamp(x,y,rows){rows.forEach((r,j)=>[...r].forEach((k,i)=>{if(k!=='.')dot(k,x+i,y+j)}))}
function half(c,y,left){left.forEach((x,i)=>rect(c,x,y+i,28-x,1))}
function outline(color='k'){
 let b=Buffer.from(pic.data)
 for(let j=0;j<pic.height;j++)for(let i=0;i<pic.width;i++){
 let k=4*(j*pic.width+i)+3
 if(!b[k]&&((i>0&&b[k-4])||(i+1<pic.width&&b[k+4])||b[k-4*pic.width]||b[k+4*pic.width]))dot(color,i,j)
 }
}
// Mei: broad straw hat, ribbon, tied pigtails and a simple badge-size face.
start(56,48);mirror=true
stamp(2,20,[
'........hhhhh','......hbbbhhh','....hbbbbbbhh','...hbbbbbbbhh','..hbbbbbbbhhh',
'.hbbbabbbbhhh','.hbbbbbbbhhhh','hbbbbbbbhhhhh','hbbbhbbhhhhhh',
'bbbhbbhhhhhh.','hbhhhhhhhhh..','hhhhhhhhhh...','hh.hhhhh.....','h..hhh.......'])
half('h',15,[18,15,14,13,12,12,12,12,12,12,12,13,13,13,14,14,15,15])
stamp(11,28,['.kkkk','kddss','kssds','kssds','kddds','.kdds','..kkk'])
half('d',20,[18,16,16,16,16,15,15,15,15,15,15,15,15,15,15,15,16,16,17,19,21,24])
half('s',20,[19,17,17,17,16,16,16,16,16,16,16,16,16,16,16,16,17,17,18,20,23])
stamp(18,26,['.hhhhh','h.....','......','..kkk.','..kwk.','..kkk.','..kkk.','...k..'])
rect('d',17,34,4,2);rect('p',18,34,2,1)
rect('h',25,37,2,1);rect('h',27,38,1,1)
stamp(15,20,['hhhhhhhhhhhhh','hhhhhhh.hhhhh','hhh..hh...hh.','hh...h....h..','h............'])
stamp(9,20,['.kkk.','kprrk','krrrk','.khk.'])
half('t',4,[24,21,19,17,16,15,14,14,13,13,13,13,12])
half('g',5,[24,21,19,18,17,16,16,15,15])
rect('t',19,10,2,1);rect('t',23,8,2,1)
rect('r',13,14,15,4);rect('p',15,14,13,2)
half('k',17,[9,6,5,6,10])
half('t',18,[9,6,8]);rect('g',10,18,18,1)
outline();outline('g');save('ttt_mei_head')
// Cat Bus: orange ears, jagged dark crown, golden eyes and the wide grin.
start(56,48)
half('o',10,[20,16,12,10,9,8,8,8,8,8,8,7,7,7,7,7,7,7,7,7,8,8,9,10,11,12,13,14,16,18,20,22,25])
stamp(7,5,['oo','oo oo'.replace(' ',''),'ooooo','oocooo','ooccooo','oocccooo','ooccccooo','oocccccooo','oooccccoooo','ooocccooooo','oooccoooooo','ooccooooooo','ocooooooooo'])
half('b',10,[22,18,16,14,13,15,19,20,21,22,23,24,25,27])
stamp(17,14,['...h......h','..hhh....hh','.hhh.h...hh','hh...h..hh.','......hhh..','.......h...'])
stamp(13,18,['...kkk...','..kyyyk..','.kyyyyyk.','cyyyyyyyc','yyyyykyyy','yyyyykyyy','yyyyykyyy','cyyyykyyy','.cyyyyyyc','..cyyyyc.'])
rect('p',25,25,3,2);rect('p',24,25,1,1);rect('b',26,27,2,1)
rect('c',10,28,4,2)
for(let [x,y,a,b] of [[1,21,10,25],[1,25,10,27],[2,31,9,29]])line('k',x,y,a,b)
for(let i=0;i<14;i++){
 let top=[29,29,29,30,30,30,31,31,31,31,32,32,32,32][i]
 let bot=[30,32,33,34,35,36,36,37,37,38,38,38,38,38][i]
 rect('k',14+i,top,1,bot-top+2)
 if(i>0)rect('w',14+i,top+1,1,bot-top)
}
rect('h',18,31,1,4);rect('h',24,33,1,5)
outline();outline('g');save('ttt_catbus_head')
mirror=false
const heads=['mei','catbus'].map(n=>PNG.sync.read(fs.readFileSync('assets/ttt_'+n+'_head.png')))
start(112,48)
heads.forEach((h,i)=>PNG.bitblt(h,pic,0,0,56,48,i*56,0));save('sprite_ttt_tokens_preview')
// Transparent wooden lattice. Its four rails use the same pitch as touch input.
start(210,210)
for(let vertical of [false,true])for(let index=0;index<4;index++){
 const pos=[0,67,137,203][index]
 function rail(c,x,y,w,h){vertical?rect(c,pos+y,x,h,w):rect(c,x,pos+y,w,h)}
 rail('k',1,0,208,7);rail('a',1,1,208,5);rail('t',1,1,208,1);rail('o',1,2,208,2)
 for(let n=0;n<6;n++){let x=12+n*32+(index*9+n*3)%12;rail('c',x,3,7,1);rail('g',x+2,1,4,1)}
}
for(let x of [3,70,140,206])for(let y of [3,70,140,206]){
 rect('k',x-3,y-3,7,7);rect('a',x-2,y-2,5,5);rect('o',x-2,y-2,5,3)
 rect('h',x-1,y-1,3,3);rect('t',x-1,y-1,2,2)
}
save('ttt_grid_preview')
