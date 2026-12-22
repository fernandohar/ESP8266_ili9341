"""Run from GameBase after editing assets/approved. All pixel sizes are native."""
from pathlib import Path
import json,re
from PIL import Image, ImageSequence
from sprite_encoding import encode_sheet, write_asset_header
from generate_totoro_adult_sheet import append_metadata
root=Path('assets/approved')
def image(name):
    return Image.open(root/(name+'.png')).convert('RGBA')
def emit(name,im,regs,bpp=8):
    path=Path('src')/(name+'.h')
    write_asset_header(path,name,encode_sheet(im,regs,bpp,None))
    return path

rest=image('parts')
motion=json.loads((root/'frames.json').read_text())
cells=[]
def add(im,x,y,profile=False):
    cells.append((im,x,y,profile))
for i in range(4): add(image('stand'+str(i)),11,25-i)
for i in range(3): add(rest.crop((40*i,0,40*i+40,54)),11,30-i)
for key in ['walk','jump']:
    strip=image(key+'_bodies')
    for i,f in enumerate(motion[key]):
        add(strip.crop((40*i,0,40*i+40,54)),f['eye_x'],f['eye_y'],True)
# Keep the original nine body region IDs. Duplicated poses share storage.
order=[7,8,4,0,4,0,4,3,4]+list(range(len(cells)))
atlas=Image.new('RGBA',(280,228))
for i,(im,*_) in enumerate(cells):atlas.paste(im,((i%7)*40,(i//7)*54))
regs=[('pose'+str(k),i%7*40,i//7*54,40,54) for k,i in enumerate(order)]
n=len(order)
for i,strip in enumerate([rest.crop((0,54,54,60)),image('eyes')]):
    w,h=[(18,6),(5,8)][i]
    atlas.paste(strip,(i*54,216))
    for j in range(strip.width//w):regs.append((f'eye{i}_{j}',i*54+j*w,216,w,h))
atlas.paste(image('hands'),(64,216))
for i in range(4):regs.append(('paw'+str(i),64+i*16,216,16,11))
path=emit('white_home',atlas,regs,4)
append_metadata(path,'white_home',dict(pair_base=n,single_base=n+3,variants=3,
    eye_base=[n+3*cells[i][3] for i in order],eye_offset_x=[cells[i][1] for i in order],
    eye_offset_y=[cells[i][2] for i in order]),n)
# Keep the grocery's new/half/eaten indexing, with thumbnails for small paws.
s=Path('src/sprite_grocery_food.h').read_text()
def array(symbol):
    return [int(v,16) for v in re.findall('0x[0-9a-fA-F]+',s.split('sprite_grocery_food'+symbol+'[')[1].split('};')[0])]
pixels,mask=array(''),array('Mask')
food=Image.new('RGBA',(864,24))
for i,p in enumerate(pixels):
    if mask[i//8] & (128>>(i%8)):
        food.putpixel((i%864,i//864),((p>>11)*255//31,(p>>5&63)*255//63,(p&31)*255//31,255))
small=Image.new('RGBA',(36*14,12))
for i in range(36):
    x=i*24
    a,b,c,d=(2,5,22,24) if i//3==4 else (0,0,24,24)
    tile=food.crop((x+a,b,x+c,d)).resize((14,12),Image.Resampling.NEAREST)
    small.paste(tile,(14*i,0))
small=small.quantize(128,method=Image.Quantize.FASTOCTREE).convert('RGBA')
emit('white_food',small,[('food'+str(i),14*i,0,14,12) for i in range(36)])
icons=image('icons')
menu=Image.new('RGBA',(icons.width,70+32*((icons.width//70+2)//3)))
menu.paste(icons)
for i in range(icons.width//70):
    menu.paste(image('label'+str(i)),(114*(i%3),70+32*(i//3)))
menu=menu.quantize(128,method=Image.Quantize.FASTOCTREE).convert('RGBA')
emit('home_menu',menu,[('menu',0,0,*menu.size)])
with open('src/home_sequences.h','w') as o:
    def table(name,typ,values):
        print('static const',typ,name,'PROGMEM = {',file=o)
        for i in range(0,len(values),24):print('  '+','.join(map(str,values[i:i+24]))+',',file=o)
        print('};',file=o)
    print('#pragma once\n#include <Arduino.h>',file=o)
    print('struct MealKey { int16_t ms,body,eyes,hands,food,y; };',file=o)
    rows=json.loads((root/'timeline.json').read_text())['frames']
    table('whiteMeal[]','MealKey',['{'+','.join(str(-1 if v is None else v) for v in row)+'}' for row in rows])
    for key in ['duration_ms','lift_px','blink']:
        table('hop_'+key+'[]','uint16_t',[int(v[key]) for v in motion['jump']])
    # First image plus changed horizontal spans only. Each span is
    # little-endian pixel offset, length, palette indices.
    pal={}; data=[]; offsets=[0]; prev=[-1]*4800
    for frame in ImageSequence.Iterator(Image.open(root/'bath.gif')):
        assert frame.size==(62,82)
        rgb=frame.convert('RGB').crop((1,1,61,81))
        cur=[pal.setdefault((r>>3)<<11|(g>>2)<<5|(b>>3),len(pal)) for r,g,b in rgb.getdata()]
        for y in range(80):
            i=y*60; end=i+60
            while i<end:
                if prev[i]==cur[i]:i+=1;continue
                j=i+1
                while j<end and prev[j]!=cur[j]:j+=1
                data.extend([i&255,i>>8,j-i]+cur[i:j]);prev[i:j]=cur[i:j];i=j
        assert prev==cur
        offsets.append(len(data))
    assert len(pal)<=256 and len(offsets)==41
    table('bathColors[]','uint16_t',list(pal))
    table('bathStart[]','uint32_t',offsets)
    table('bathChanges[]','uint8_t',data)
    print('Bath bytes',len(data))
