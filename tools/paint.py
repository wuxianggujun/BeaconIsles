"""Build the island sprite sheet and a subset of the UI glyphs. No downloaded art."""
from pathlib import Path
import math
import os
import random
import re
import string
from PIL import Image, ImageDraw, ImageFont

OUT = Path(__file__).resolve().parents[1] / 'art'
FONTS = Path(os.getenv('WINDIR', 'C:/Windows')) / 'Fonts'
r = random.Random(762)
items = {}
S = 3


def begin(w, h, x=None, y=None):
    global im, d, cx, cy
    im = Image.new('RGBA', (w*S,h*S))
    d = ImageDraw.Draw(im)
    cx, cy = w//2 if x is None else x, h//2 if y is None else y


def xy(x, y): return round(S*(x+cx)), round(S*(y+cy))
def poly(points, col): d.polygon([xy(*p) for p in points], col)
def line(points, col, width=1): d.line([xy(*p) for p in points], col, max(1, round(width*S)), joint='curve')
def oval(x, y, w, h, c): d.ellipse([xy(x-w,y-h),xy(x+w,y+h)],c)
def dia(x, y, a, b, c): poly([(x-a,y),(x,y-b),(x+a,y),(x,y+b)], c)
def ring(x,y,w,h,c,b=2): d.ellipse([xy(x-w,y-h),xy(x+w,y+h)],outline=c,width=round(S*b))
def rect(a,b,c,e,col,rad=0): d.rounded_rectangle([xy(a,b),xy(c,e)],rad*S,fill=col)
def finish(name):
    items[name] = (im.resize((im.width//S,im.height//S),Image.Resampling.LANCZOS),cx,cy)

def star(x,y,a,c):
    poly([(x+math.sin(i*math.pi/4)*a*(.32 if i%2 else .74),y+math.cos(i*math.pi/4)*a*(.32 if i%2 else 1)) for i in range(8)],c)

ink='#172c43'; ivory='#fff6ca'; gold='#ffd373'; sun='#ff9b43'; leaf='#59b891'; red='#ea5341'
for j in range(4):
    # The lower crag is a separate layer so no overhang can cover walkable stone.
    begin(196,218,98,10)
    depth=[133,158,119,165][j]
    for sign in [-1,1]:
        x=sign*90
        poly([(x,0),(0,32),(0,depth+21),(.38*x,depth-15),(.92*x,68)],'#1b344b' if sign<0 else '#274c61')
        for i in range(6):
            u=15*i*sign; v=u+16*sign
            y=depth-i*14+r.randint(-16,16)
            col=r.choice(['#30526a','#223e56','#26465b','#315566'] if sign==1 else ['#152d44','#213853','#1c3548','#253d54'])
            poly([(u,22),(v,20),(v-sign*3,y),(u+sign*4,y+36),(u,y)],col)
            line([(v,39),(v-3*sign,y-4)],'#38576b' if sign>0 else '#30475d',1.7)
            if i%2:
                dia(u+7*sign,y+20,3,6,'#31526a')
    finish('Cliff'+str(j))
    begin(192,134,96,49)
    # Solid basalt rim topped with a moss-lipped, engraved slab.
    for y,c in [(20,'#172d42'),(16,'#3d5962'),(12,'#426365'),(6,'#648777'),(1,'#254f55')]:
        dia(0,y,91,45.6,c)
    poly([(0,43),(90,0),(90,13),(0,61)],'#406565')
    poly([(-90,0),(0,45),(0,61),(-90,13)],'#25404e')
    dia(0,-1,90,45,['#7ab59a','#77ad93','#82b79c','#89bba0'][j])
    dia(0,-2,85,42,'#b5d4a0')
    dia(0,-1,84,41,['#88bba0','#81b798','#8ebfa2','#89b89b'][j])
    for i in range(41):
        x=r.randint(-70,70); y=r.uniform(-1,1)*(36-abs(x)/2)
        dia(x,y,r.randint(1,8),r.uniform(.5,2),r.choice(['#7eaf92','#99c59f','#a5caa1','#82b69a']))
    for s in [-1,1]:
        line([(0,42),(s*88,-1)],'#4b8172',2)
        for a in [14,62]:
            x=s*(a+r.randint(-6,8)); y=45-abs(x)/2
            line([(x,y+2),(x-3*s,y+8),(x-3*s,y+13)],'#1d4152',1.5)
            for k in range(6):
                px=x+r.uniform(-7,7); py=43-abs(px)*.5
                oval(px,py,r.uniform(1,4),r.uniform(1,3),r.choice(['#6d9d5b','#93be65','#c0d875']))
    for a in range(j):
        x=r.uniform(-57,57); y=r.uniform(-10,12)
        line([(x,y),(x+5,y-3),(x+12,y-3)],'#709f8b',1.2)
    finish('Tile'+str(j))

begin(192,126,96,49)
for y,c in [(12,'#234764'),(6,'#468ca1'),(0,'#ccfff2'),(-1,'#87e1ec')]: dia(0,y,91,45,c)
dia(0,-1,83,41,'#5fbacc')
for j in [-1,1]:
    poly([(-66*j,-1),(-30*j,-20),(12*j,-12),(-27*j,6)],'#a0e9ec')
    line([(-45*j,18),(-18*j,5),(-4*j,4),(16*j,-5)],'#d4fff9',2)
line([(-13,20),(34,-3),(46,-3),(61,-13)],'#a5f7f6',2)
finish('Ice')
for state in range(2):
    begin(194,126,97,50)
    for a in range(-2,3):
        x,y = -18*a,9*a
        if not state and abs(a)<2: continue
        for k,c in [(7,'#663d36'),(3,'#bd7240'),(0,'#ffc465')]:
            poly([(x-53,y-18+k),(x-37,y-26+k),(x+53,y+18+k),(x+37,y+26+k)],c)
        line([(x-40,y-21),(x+19,y+9)],'#fff2a4',1.6)
        for s in [-1,1]: oval(x+32*s,y+16*s,3,2,ink)
    finish('Bridge'+str(state))

for j in range(3):
    begin(154,92)
    c=[gold,'#96fff3','#d6a0ff'][j]
    for y,a,k in [(4,59,ink),(0,59,c),(-1,52,'#314457'),(-2,43,'#466268')]: oval(0,y,a,a*.50,k)
    ring(0,-1,44,22,c,2)
    for s in (-1,1):
        dia(53*s,0,11,6,c); dia(0,27*s,9,5,c)
    if j==2:
        ring(0,0,32,16,'#be74ff',4); oval(0,0,27,13,'#7135be'); ring(0,0,23,11,'#e8caff',2)
    else:
        dia(0,-1,32,16,c); dia(0,-1,20,10,ink); dia(0,-1,10,5,c)
    finish(['Socket','Live','Portal'][j])

def lantern(state):
    # A paper lantern, with a lacquered cage, lifting ring, feet and enamel diamond.
    bright = '#82ffeb' if state else '#ffbd54'
    mid = '#14bdab' if state else '#ff6932'
    for h,s,c in [(0,48,ink),(-5,49,'#925038'),(-9,48,'#f8b960'),(-12,42,'#522e30')]: dia(0,h,s,s*.43,c)
    rect(-35,-66,35,-12,ink,11)
    rect(-31,-65,31,-16,mid,8)
    rect(-23,-64,23,-15,bright,10)
    for h in range(-57,-17,9): line([(-29,h),(0,h+5),(30,h)],mid,1.8)
    oval(0,-37,15,23,bright)
    star(0,-37,18,ivory)
    for x in [-35,35]:
        line([(x,-71),(x,-12)],ink,6); line([(x+2,-68),(x+2,-14)],'#b35c3a',2)
        oval(x,-14,4,4,gold)
    for h,s,c in [(-63,46,ink),(-68,46,'#a64a31'),(-71,38,'#ec6640'),(-75,30,'#ffb344'),(-78,21,ink)]: dia(0,h,s,s*.40,c)
    ring(0,-85,9,11,ink,6); ring(0,-85,9,11,gold,3)
    oval(0,-77,7,3,ivory)

for state in range(2):
    begin(122,134,61,105)
    lantern(state)
    finish('Lamp'+str(state))
    begin(170,240,85,197)
    # The end beacon is taller and thinner than the movable lanterns.
    for y,w,c in [(0,68,ink),(-5,65,'#386074'),(-10,60,'#a3b2a3'),(-13,51,ink)]: dia(0,y,w,w*.47,c)
    poly([(-40,-14),(-22,-114),(22,-114),(40,-14),(0,4)],'#1f394d')
    poly([(-34,-13),(-19,-112),(18,-112),(32,-12),(0,-2)],'#89acb7')
    poly([(0,-2),(0,-108),(18,-111),(32,-12)],'#f7e2b0')
    poly([(-28,-52),(-25,-73),(24,-84),(27,-59)],'#bf4c39')
    rect(-14,-40,14,-6,ink,11); rect(-14,-22,14,-3,ink)
    if state:
        rect(-10,-36,10,-4,gold,9); rect(-10,-26,10,-3,ivory)
    for y in [-1,4,9,14]:
        line([(-20,y-4),(0,y+4),(20,y-4)],'#e5c188',3)
    rect(-23,-140,23,-96,ink)
    for x in [-12,10]: rect(x-8,-137,x+9,-105,ivory if state else '#456683',3)
    for y,w,c in [(-98,40,ink),(-106,38,'#d16c43'),(-110,36,ink),(-141,40,ink),(-144,40,'#ea5f40')]:
        oval(0,y,w,6,c)
    poly([(-40,-145),(0,-175),(40,-145)],'#c83e37')
    poly([(0,-175),(0,-142),(36,-145)],'#ff9753')
    line([(0,-171),(0,-191)],ink,4); poly([(1,-190),(31,-185),(1,-180)],red)
    oval(0,-172,5,5,gold)
    finish('Tower'+str(state))

# Cypress trees, maple crowns and scattered pebbles.
def stone(x,y,a):
    def p(points,c): poly([(x+i*a,y+j*a) for i,j in points], c)
    p([(-49,-11),(-28,-55),(1,-71),(37,-56),(52,-20),(34,1),(-20,6)],'#263e57')
    p([(-43,-18),(-25,-54),(1,-68),(0,-34),(-23,-15)],'#50697a')
    p([(1,-68),(36,-54),(46,-25),(10,-16),(0,-35)],'#789194')
    p([(-24,-54),(0,-70),(36,-55),(2,-44)],'#b0bcaa')
    p([(-18,-59),(0,-70),(32,-55),(9,-49)],'#83ad75')
    p([(-22,-50),(-7,-51),(-20,-27)],'#638873')

for j in range(3):
    begin(188,260,94,222)
    if not j:
        stone(-6,0,1.2); stone(37,12,.52); stone(-38,13,.36)
    else:
        poly([(-14,9),(-5,-30),(-5,-104),(6,-101),(10,-12),(25,7)],'#44313a')
        line([(4,-12),(1,-84)],'#92513a',4)
        if j==1:
            for k in range(4):
                w=64-k*12; y=-37-k*30
                poly([(-w,y),(0,y-88),(w,y),(15,y+17),(-19,y+12)],'#174c55')
                poly([(-w,y),(0,y-88),(0,y-11),(-w*.52,y)],'#216365')
                poly([(0,y-88),(w,y),(18,y-13),(13,y-2),(-3,y-29)],'#3e9680')
                for i in range(16):
                    x=r.uniform(-.85,.85)*w; b=y-r.uniform(4,24)*(1-abs(x)/w)
                    poly([(x,b),(x+5,b-14),(x+11,b+6)],r.choice(['#459577','#2d7b72','#79b285']))
        else:
            for x,y,a in [(-39,-82,34),(28,-84,45),(-48,-120,29),(2,-114,55),(45,-127,35),(-10,-156,32)]:
                line([(0,-44),(x,y)],'#693539',7)
                for m in range(54):
                    phase=r.uniform(0,math.tau); w=r.uniform(0,a*.84)
                    u=x+w*math.cos(phase); v=y+.68*w*math.sin(phase)-m*.31
                    col=r.choice([['#9d3842','#b7383f'],['#d74236','#e85638'],['#ff7446','#ff9f4b']][m//18])
                    oval(u,v,r.uniform(7,17),r.uniform(6,14),col)
                    if m>44: dia(u,v-6,4,2,'#ffbd69')
        stone(-21,9,.39); stone(16,13,.30)
    finish('Rock'+str(j))

begin(96,80,48,59)
for i in range(25):
    x=r.randint(-34,34); y=r.randint(-2,6); h=r.randint(11,33)
    poly([(x-3,y),(x+r.randint(-10,7),y-h),(x+5,y)],r.choice(['#2f6556','#5a9458','#92bd69','#b5c861']))
    if i%4==1:
        oval(x,y-h,4,3,r.choice(['#ffcf6f',ivory,'#fffce9'])); oval(x,y-h,1,2,sun)
finish('Tuft')

# Hooded keeper. Poses share a foot pivot. Front/back and mirrored variants cover four headings.
for facing in range(2):
    for f in range(3):
        begin(152,160,76,138)
        foot=[0,8,-8][f]
        for i in [-1,1]:
            x=i*(13+abs(foot)*.45); y=min(0,foot*i)
            line([(x*.8,-26),(x,y-3)],ink,13); oval(x+2,y-3,11,6,'#331f32')
            line([(x-4,y-11),(x+4,y-11)],'#c87845',4)
        poly([(-16,-58),(-33,-17),(-5,-12),(30,-19),(20,-56)],ink)
        poly([(-14,-55),(-29,-20),(1,-15),(26,-21),(15,-51)],'#237985')
        poly([(10,-52),(21,-22),(0,-18)],'#62c7b4')
        line([(-26,-22),(1,-18),(24,-23)],gold,2.4)
        for i in [-1,1]:
            x=26*i; y=-34-i*foot
            oval(x,y,7.5,10,ink); oval(x,y-1,6,7,'#e18d50')
        tail=[(-17,-49),(-37,-41),(-57,-47+foot),(-71,-37+foot),(-65,-50+foot),(-71,-58+foot),(-47,-59+foot),(-34,-55),(-18,-65)]
        poly(tail,'#aa3136'); line(tail[4:],red,6)
        oval(0,-54,32,11,ink); oval(0,-56,32,11,red); oval(12,-50,6,6,gold)
        oval(0,-86,41,36,ink); oval(0,-87,38,34,'#d0c3a0')
        oval(4,-90,34,30,'#fff2cb')
        poly([(-36,-97),(-32,-116),(-15,-126),(9,-118),(23,-107)],'#ffedbf')
        line([(-26,-121),(-33,-128)],'#d19656',4)
        oval(-36,-128,8,7,'#ff6d40'); oval(-33,-130,4,3,gold)
        if not facing:
            oval(9,-81,29,22,'#b5885b'); oval(10,-80,27,20,ink)
            for x in [2,23]:
                oval(x,-80,4,8,'#54aaaa'); oval(x,-81,3,6,'#ddfff2')
            star(10,-107,8,sun)
            line([(-33,-93),(-24,-98),(-21,-89),(-31,-83)],'#d79c64',3)
        else:
            line([(-28,-115),(-13,-95),(-10,-68)],'#d5b683',3)
            rect(-20,-55,12,-28,ink,7); rect(-17,-52,9,-32,'#b75632',5)
            rect(-17,-52,9,-41,'#f19943',4); oval(-4,-41,3,3,ivory)
        finish(f'Keeper{facing}{f}')

begin(120,120)
for i in range(60,0,-1): oval(0,0,i,i,(255,255,255,round(255*(1-i/60)**2.2)))
finish('Glow')
begin(140,70)
for i in range(69,0,-1): oval(0,0,i,i*.46,(255,255,255,round(248*(1-i/69)**.62)))
finish('Shadow')
begin(106,110)
for a,c in [(49,ink),(44,sun),(38,gold),(27,ivory)]: star(0,0,a,c)
star(0,0,14,'#ffffff'); finish('Spark')
begin(70,76); star(0,0,35,'white'); finish('Shine')
begin(48,48); oval(0,0,22,22,'white'); finish('Round')
begin(20,20); rect(-10,-10,10,10,'white'); finish('Square')
begin(190,100); dia(0,0,89,44,(255,255,255,85)); line([(0,-43),(88,0),(0,43),(-88,0),(0,-43)],'white',4); finish('Focus')
begin(78,76); line([(-24,-17),(1,10),(26,-17)],ink,16); line([(-25,-22),(1,5),(27,-22)],ivory,10); finish('Arrow')
begin(84,51); poly([(-40,-14),(-18,-10),(0,3),(22,-11),(40,-12),(15,-1),(0,12),(-17,-3)],'white'); finish('Bird')
begin(124,166)
for i in range(120):
    rect(-62+i,-83,-61+i,83,(255,255,255,round(255*(1-i/120)**1.5)))
finish('Shade')
begin(194,130)
for i in range(12):
    x=r.uniform(-64,65); y=r.uniform(-9,10); w=r.uniform(18,32)
    oval(x,y,w,w*.48,(255,255,255,80))
finish('Mist')
# Water streaks start on an exposed ledge. Fade out towards the cloud layer.
begin(86,284,43,0)
for i in range(270):
    a=(1-i/270)**1.8
    y=math.sin(i*.03)*2
    for k in range(9):
        x=-20+k*4+y
        rect(x,i,x+4,i+1,(205,250,245,int(a*(215 if k%3 else 115))))
finish('Fall')

# The title, a compass rose and the small red seal are bespoke graphic elements.
begin(184,126)
for rad in [38,49]: ring(0,0,rad,rad,gold,1.5)
for i in range(24):
    a=i*math.pi/12; x,y=math.cos(a),math.sin(a)
    line([(42*x,42*y),(47*x,47*y)],gold,2 if i%3==0 else 1)
line([(-89,0),(89,0)],gold,1.4); dia(-84,0,5,4,gold); dia(84,0,5,4,gold)
star(0,0,60,gold); star(0,0,37,ink); star(0,0,23,ivory); finish('Crest')
def noto(family, size, weight):
    face=ImageFont.truetype(str(FONTS/('Noto'+family+'SC-VF.ttf')),size)
    face.set_variation_by_axes([weight])
    return face

begin(708,182)
titlefont=noto('Serif',S*144,800)
for i,c in enumerate('浮灯群岛'):
    d.text(xy(-255+169*i,-6+[4,-7,6,-4][i]),c,font=titlefont,anchor='mm',fill=ivory)
finish('Title')
begin(66,104); rect(-27,-48,27,48,'#d94e38',5); d.rounded_rectangle([xy(-23,-44),xy(23,44)],3*S,outline=ivory,width=2*S)
for i,c in enumerate('云海'):
    d.text(xy(0,i*39-21),c,font=noto('Serif',S*35,800),anchor='mm',fill=ivory)
finish('Seal')

# Collect only characters that the game can show. The release never needs a system font file.
letters=set(string.ascii_letters+string.digits+' -+./!?<>')
for path in [OUT/'Levels.inc',*sorted((OUT.parent/'src').glob('*.*'))]:
    for txt in re.findall('L"([^"\\n]*)"',path.read_text(encoding='utf8')):
        letters.update(txt)
font=noto('Sans',44,650)
metrics={}
for c in sorted(letters):
    name='g'+str(ord(c))
    g=Image.new('RGBA',(62,64)); pen=ImageDraw.Draw(g)
    pen.text((31,29),c,anchor='mm',fill='white',font=font)
    items[name]=(g,31,32)
    metrics[ord(c)] = round(font.getlength(c)*100)

# Pack the sheet and emit source rectangles, anchors and advance widths beside it.
sheet=Image.new('RGBA',(2048,2048))
meta=['// Generated by tools/paint.py', 'namespace art {',
      'struct Image { int x,y,w,h,ax,ay; };', 'struct Glyph { int code; Image img; float advance; };']
x=y=4; edge=0; glyphs=[]
for name,(img,ax,ay) in sorted(items.items(),key=lambda p:-p[1][0].height):
    w,h=img.size
    if x+w+4>2048: x=4; y=edge+6
    assert y+h<=2044, name
    sheet.paste(img,(x,y)); edge=max(edge,y+h)
    data=f'{{{x},{y},{w},{h},{ax},{ay}}}'
    if name.startswith('g'):
        n=int(name[1:]); glyphs.append((n, '    {'+f'{n},{data},{metrics[n]/100:.2f}f'+'},'))
    else: meta.append(f'inline constexpr Image {name}{data};')
    x+=w+6
meta+=['inline constexpr Glyph glyphs[] = {',*[s for _,s in sorted(glyphs)],'};','} // namespace art']
sheet.save(OUT/'Island.png')
(OUT/'Atlas.inc').write_text('\n'.join(meta)+'\n', encoding='utf8', newline='\n')
# Re-render the lamp paths at icon resolution. Android crops the independent layers
# to each launcher's mask, so keep the silhouette inside its central 66 dp safe zone.
S=8
begin(224,224)
rect(-112,-112,112,112,'#081932')
for n in range(112,0,-1):
    t=(1-n/112)**1.85
    oval(0,4,n,n,(8+int(29*t),25+int(192*t),50+int(148*t)))
for y,color in [(0,'#136078'),(6,'#194963'),(15,'#12324f'),(31,'#0c223e')]:
    for sign in [-1,1]:
        for x,h,radius in [(88,19,37),(72,27,30),(49,33,23),(31,40,18),(12,46,15)]:
            oval(x*sign,y+h+sign*6,radius,radius,color)
    rect(-112,49+y,112,112,color)
ring(0,-3,57,57,'#4e9c9f',1)
ring(0,-3,53,53,'#ffd782',2)
for x,y,radius in [(-43,-44,7),(37,-47,4),(56,3,6),(-51,20,3),(46,31,4),(-28,47,3),(22,53,5)]:
    star(x,y,radius,ivory)
night=im
begin(224,224,112,150)
lantern(False)
star(0,-37,22,'#ff862d'); star(0,-37,19,'#fffbd8')
lamp=im
res=OUT.parent/'android/res'
layers=res/'drawable-xxxhdpi'
legacy=res/'mipmap-xxxhdpi'
for directory in [layers,legacy]: directory.mkdir(parents=True,exist_ok=True)
def sized(image,side): return image.resize((side,side),Image.Resampling.LANCZOS)
sized(night,432).convert('RGB').save(layers/'night.png')
sized(lamp,432).save(layers/'lantern.png')
icon=Image.alpha_composite(night,lamp).crop((38*S,38*S,186*S,186*S))
sized(icon,512).convert('RGB').save(OUT/'Beacon.png')
mask=Image.new('L',icon.size)
ImageDraw.Draw(mask).rounded_rectangle((0,0,icon.width-1,icon.height-1),radius=S*31,fill=255)
icon.putalpha(mask)
sized(icon,192).save(legacy/'beacon.png')
sized(icon,256).save(OUT/'Beacon.ico',sizes=[(n,n) for n in (16,20,24,32,40,48,64,96,128,256)])
print(len(items)-len(glyphs),'sprites,',len(glyphs),'glyphs, atlas height',edge)
