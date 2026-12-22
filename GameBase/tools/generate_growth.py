"""Compile the five blank poses and reusable expression strips for each stage."""
from pathlib import Path
from PIL import Image, ImageDraw
from generate_totoro_adult_sheet import append_metadata, BODY_REGIONS
from sprite_encoding import encode_sheet, write_asset_header

source = Image.open('assets/totoro_growth_parts_draft.png').convert('RGBA')
assert source.size == (1536, 1024)
preview = Image.new('RGBA', (9*100, 3*116), '#c6e8b0')
ink = '#26212c'
# Pose indices in the draft: stand, walk A/B, sit, seated profile.
poses = [1, 2, 3, 0, 3, 0, 5, 6, 4]
stages = [
    ('white', 40, 54, 0, 200, 6, 3, [24,25,25,24,25], [14,14,16]),
    ('blue', 62, 78, 200, 432, 9, 3, [23,24,24,23,24], [20,20,24]),
    ('grey', 96, 112, 432, 760, 13, 4, [32,33,33,32,33], [30,30,33]),
]


def body(col, w, h, top, bottom):
    xs = [60,365,645,902,1195,1500]
    part = source.crop((xs[col], top, xs[col+1], bottom))
    mask = part.getchannel('A').point(lambda a: 255 if a > 150 else 0)
    part.putalpha(mask)
    part = part.crop(mask.getbbox())
    width = min(w, round(part.width*h/part.height))
    part = part.resize((width,h), Image.Resampling.BOX)
    out = Image.new('RGBA',(w,h))
    # Snap edge pixels to ink and use flat game palette colors.
    palette = [(253,248,248),(217,210,224),(108,136,198),(85,105,162),
               (166,153,153),(141,130,135),(255,240,198),(143,184,74),
               (206,183,166),(41,35,44)]
    for y in range(h):
        for x in range(width):
            r,g,b,a = part.getpixel((x,y))
            if a < 110:
                continue
            color = min(palette,key=lambda c: sum((p-q)**2 for p,q in zip(c,(r,g,b))))
            if a < 215 or max(r,g,b)<102:
                color = palette[-1]
            out.putpixel(((w-width)//2+x,y),color+(255,))
    return out


def baby_feet(cell, pose):
    # Replace the draft's large slippers with a round belly and small toes.
    d = ImageDraw.Draw(cell)
    start = [46,42,43,41,39][pose]
    d.rectangle((0,start,39,53),fill=(0,0,0,0))
    for y in range(start,52):
        inset = [2,2,2,2,2,3,3,4,5,6,8,11,15][y-39]
        left = inset - (pose == 3)
        right = 39-inset + (pose != 0)
        d.line((left,y,right,y),ink)
        if y<50:
            d.line((left+2,y,right-2,y),'#d9d2e0')
            if y<48:
                d.line((left+2,y,right-5,y),'#fdf8f8')
    flat = ('  ###### ',' ##pppp##','##p#p#p##','#p#p#p###')
    lifted = (' # # #  ','#p#p#p# ','#ppppp##',' ##pppp#','   #### ')
    feet = [
        [(7,50,flat),(24,50,flat)],
        [(0,44,lifted),(23,50,flat)],
        [(5,50,flat),(31,46,lifted)],
        [(3,46,lifted),(28,46,lifted)],
        [(0,44,lifted),(9,47,lifted)],
    ]
    for x,y,rows in feet[pose]:
        for j,row in enumerate(rows):
            for i,c in enumerate(row):
                if c != ' ':
                    d.point((x+i,y+j),ink if c=='#' else '#ceb7a6')


def face(stage, gap, radius, side, mood):
    mid = gap+radius+1
    strip = Image.new('RGBA',(mid*2+1, radius*2+10))
    d = ImageDraw.Draw(strip)
    y = radius+1
    for x in ([9] if side else [mid-gap,mid+gap]):
        if mood in (1,2):
            dy = -2 if mood == 1 else 1
            d.line([(x-radius+1,y),(x,y+dy),(x+radius-1,y)],ink,2)
        else:
            # Even diameters leave a centered 2x2 pupil instead of a plus.
            d.ellipse((x-radius,y-radius,x+radius-1,y+radius-1),'white',ink,1)
            dx = -1 if mood == 4 and radius > 3 else 0
            d.rectangle((x-1+dx,y-1,x+dx,y),ink)
            if mood == 3:
                d.line((x-2,y-radius-1,x+1,y-radius),ink)
    if stage == 0:
        return strip  # white Totoro emotes entirely with the eyes
    x = 3 if side else mid
    d.ellipse((x-2,y-2,x+2,y),ink)
    y += 4
    if mood in (1,4):
        d.polygon([(x-4,y),(x+4,y),(x+2,y+4),(x-2,y+4)],'#f79b9a',ink,2)
    elif mood == 2:
        d.line((x-2,y,x+2,y),ink,1)
    else:
        d.line([(x-3,y),(x,y+(-2 if mood==3 else 2)),(x+3,y)],ink,2)
    return strip


for stage,(suffix,w,h,top,bottom,gap,radius,centers,profiles) in enumerate(stages):
    name = 'sprite_growth_'+suffix
    bodies = [body(i,w,h,top,bottom) for i in range(5)]
    if stage == 0:
        for pose,cell in enumerate(bodies):
            baby_feet(cell,pose)
    # Add paws on the belly for hunger and a raised arm for dancing.
    fur = ['#fdf8f8','#6c88c6','#a69999'][stage]
    for dance in (False,True):
        cell = bodies[0].copy()
        draw = ImageDraw.Draw(cell)
        for sign in (-1,1):
            x = w//2 + sign*w//3
            y = h*2//3
            tip = (x-sign*w//6,y+h//12)
            if dance:
                tip = (x+sign*w//11,y-h//6 if sign==1 else y-h//15)
            arm_radius = w//15+1
            for r,color in ((arm_radius+2,ink),(arm_radius,fur)):
                draw.line([(x,y),tip],color,2*r)
                a,b = tip
                draw.ellipse((a-r,b-r,a+r,b+r),color)
        bodies.append(cell)
    faces = [face(stage,gap,radius,side,m) for side in (False,True) for m in range(5)]
    fw,fh = faces[0].size
    # Pack faces into unused space beside smaller rows when necessary.
    cols = min(10, 7*w//fw)
    sheet = Image.new('RGBA',(7*w,h+((9//cols)+1)*fh))
    for i,b in enumerate(bodies):
        sheet.paste(b,(i*w,0))
    regions = [(label,p*w,0,w,h) for (label,_),p in zip(BODY_REGIONS,poses)]
    for i,strip in enumerate(faces):
        x,y = i%cols*fw,h+i//cols*fh
        sheet.paste(strip,(x,y))
        regions.append(('face'+str(i),x,y,fw,fh))
    ox = [w//2-fw//2,profiles[0]-9,profiles[1]-9,w//2-fw//2,profiles[2]-9]
    ox += [ox[0]]*2
    centers = centers + [centers[0]]*2
    oy = [v-radius-1 for v in centers]
    meta = dict(pair_base=9,single_base=14,variants=5,
                eye_base=[14 if p in (1,2,4) else 9 for p in poses],
                eye_offset_x=[ox[p] for p in poses],eye_offset_y=[oy[p] for p in poses])
    path = Path('src')/(name+'.h')
    write_asset_header(path,name,encode_sheet(sheet,regions,4,None))
    append_metadata(path,name,meta,9)
    for col,(p,m) in enumerate([(0,0),(1,0),(2,0),(3,1),(4,2),(0,3),(0,4),(5,3),(6,1)]):
        assert 0<=ox[p]<=w-fw and 0<=oy[p]<=h-fh
        cell = bodies[p].copy()
        cell.alpha_composite(faces[m+(5 if p in (1,2,4) else 0)],(ox[p],oy[p]))
        preview.alpha_composite(cell,(col*100+(100-w)//2,(stage+1)*116-h))
preview.save('assets/growth_runtime_preview.png')
