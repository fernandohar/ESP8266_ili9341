// Run from GameBase with pngjs. Branch row order matches ForestRun::Kind.
const {PNG}=require('pngjs'), fs=require('fs')
let im,base=0
function start(width,height){im=new PNG({width,height});im.data.fill(0)}
function save(id){fs.writeFileSync('assets/'+id+'.png',PNG.sync.write(im))}
function rect(c,x,y,w,h){
 for(let j=y+base;j<y+base+h;j++)for(let i=x;i<x+w;i++)
  if(i>=0&&j>=0&&j<im.height&&i<im.width)im.data.writeUInt32BE(c*256+255,(i+j*im.width)*4)
}
function oval(c,x,y,w,h){
 for(let a=-h;a<=h;a++){
  let n=Math.floor((w+.35)*Math.sqrt(1-(a/(h+.35))**2))
  rect(c,x-n,y+a,n*2+1,1)
 }
}
const ink=0x392734,bark=0x723935,wood=0xad5432,sun=0xe38c43,light=0xffd478,
 pine=0x205545,leaf=0x428342,grass=0x83c73e,lime=0xdaf369
start(128,6*44)
for(let i=0;i<6;i++){
 base=i*44
 for(let y=0;y<16;y++){
  let end=[4,2,1,0,0,0,0,0,0,0,0,0,1,2,4,7][y]
  rect(ink,end,24+y,128-end*2,1)
  if(y&&y<15)rect(y===1?light:y<4?sun:y<12?wood:bark,end+1,24+y,126-end*2,1)
 }
 for(let j=0;j<7;j++){
  let x=6+j*17,y=29+j%3
  rect(bark,x,y+3,10,1);rect(sun,x+2,y,12,1);rect(bark,x+10,y+2,5,1)
 }
 for(let x of [18,92]){oval(bark,x,32,5,3);oval(sun,x,31,4,2);rect(wood,x-2,31,5,1)}
 if(i===1||i===5){
  for(let x=4;x<128;x+=8){
   let h=3+(x*11%7)
   rect(pine,x-4,24,8,h);rect(leaf,x-4,24,8,h-2)
   rect(grass,x-4,24,8,3);rect(lime,x-4,24,6,1)
   rect(grass,x,22,2,3);rect(lime,x+2,21,1,2)
  }
  if(i===5)for(let x of [20,46,90,108]){
   rect(pine,x,13,1,11);oval(0xfff5cf,x,13,4,2);oval(0xfff5cf,x,13,2,4);oval(sun,x,13,1,1)
  }
 }
 if(i===2||i===3){
  for(let x of [32,66,104])for(let y=0;y<16;y++){
   let a=x+(y<6?y:y<10?11-y:y-8)
   rect(ink,a,24+y,i===3?4:2,1);rect(light,a-1,24+y,1,1)
   if(i===3&&y>6)rect(ink,x+10-y,24+y,2,1)
  }
 }
 if(i===4){
  rect(ink,3,6,23,19);rect(bark,4,6,21,18)
  for(let x of [6,10,18,21])rect(wood,x,8,2,14-x%4)
  for(let j=0;j<4;j++)oval([ink,light,wood,sun][j],14,6,11-2*j,5-j)
  rect(bark,12,6,5,1)
 }
}
save('descent_branches')
base=0
start(240,160)
rect(0xbde6c3,0,0,240,160)
for(let x of [25,47,54,95,143,170,202]){
 const c=x%2?0x98d4b3:0x78bda1
 rect(c,x,0,5+x%9,160)
 for(let j=0;j<29;j++)rect(c,x+(x%2?-j:j),95+x%60-j,6,4)
}
for(let x of [0,240]){
 let d=x?-1:1
 for(let y=0;y<160;y++){
  let w=14+Math.round(4*Math.sin(y*Math.PI/80))
  for(let i=0;i<w;i++)rect(i===w-1?0x376557:i>w-5?0x699476:0x46775e,x+i*d,y,1,1)
 }
 for(let j=0;j<11;j++){
  let cx=x+d*(10+(j*17)%27),cy=(j*37+x)%160
  for(let offset of [-160,0,160]){
   oval(0x376557,cx,cy+offset,17,11);oval(0x468965,cx,cy+offset-1,16,9)
   oval(0x68ad65,cx+d*4,cy+offset-4,10,6);rect(0xa3d871,cx-2,cy+offset-9,6,2)
  }
 }
}
save('descent_grove')
