"""Compose original box art from the game's generated layers, without starting the game."""
from pathlib import Path
from PIL import Image, ImageDraw, ImageFont
from math import cos, sin, pi
import os
import re

root=Path(__file__).resolve().parents[1]
art=root/'art'
frames={}
for name,rect in re.findall(r'Image (\w+)\{([\d,]+)\}',(art/'Atlas.inc').read_text()):
    frames[name]=tuple(map(int,rect.split(',')))
sheet=Image.open(art/'Island.png')
cover=Image.new('RGBA',(1920,1080))
cover.alpha_composite(Image.open(art/'Horizon.png').convert('RGBA'))


def place(name,x,y,s=1.0,tint=None,alpha=1):
    u,v,w,h,ox,oy=frames[name]
    a=sheet.crop((u,v,u+w,v+h))
    if tint is not None:
        mask=a.getchannel('A')
        a=Image.new('RGBA',a.size,tint)
        a.putalpha(mask.point(lambda value:int(value*alpha)))
    cover.alpha_composite(a.resize((round(w*s),round(h*s)), Image.Resampling.LANCZOS), (round(x-ox*s),round(y-oy*s)))


def drawtext(txt, y, size, spacing, color):
    font=ImageFont.truetype(str(Path(os.getenv('WINDIR','C:/Windows'))/'Fonts/NotoSans-Bold.ttf'), size)
    pen=ImageDraw.Draw(cover)
    x=421-sum(font.getlength(c)+spacing for c in txt)/2+spacing/2
    for c in txt:
        pen.text((x,y),c,font=font,fill=color,anchor='lm')
        x+=font.getlength(c)+spacing


def cell(c,r): return 1280+(c-r)*102, 321+(c+r)*51
island=['_#.T._','#...+.','.#..o.','.*..@.','_...._']
points=sorted([(c,r) for r,row in enumerate(island) for c,ch in enumerate(row) if ch!='_'],key=lambda p:sum(p))
for c,r in points:
    if (c+1,r) not in points or (c,r+1) not in points:
        x,y=cell(c,r)
        place('Cliff'+str((c+r)%4),x,y,1.16)
        if (c,r) in [(1,4),(5,2)]: place('Fall',x+(-43 if r==4 else 49),y+28,1.15)
for c,r in points:
    x,y=cell(c,r)
    place('Tile'+str((c+3*r)%4),x,y,1.15)
for c,r in points:
    x,y=cell(c,r)
    if (c,r) in [(0,1),(0,3),(5,1),(2,4),(5,3)]: place('Tuft',x-27,y+9,.86)
    item=island[r][c]
    if item=='.': continue
    place('Shadow',x,y,.9,'#092337',.61)
    if item=='#': place('Rock'+str({0:2,1:1,2:0}[r]),x,y,.94)
    if item=='T':
        place('Tower1',x,y,1.17); place('Glow',x,y-129,2.8,'#ffc360',.36); place('Shine',x,y-139,.68)
    if item=='+': place('Socket',x,y,1.23)
    if item=='o':
        place('Lamp0',x,y,1.24); place('Glow',x,y-48,2,'#ffc15c',.28)
    if item=='*':
        place('Glow',x,y-40,2,'#ffcf69',.68); place('Spark',x,y-40,.94)
    if item=='@': place('Keeper01',x,y,1.19)
shade=Image.new('RGBA',cover.size)
p=ImageDraw.Draw(shade)
for x in range(960): p.line([(x,0),(x,1080)],fill=(7,23,46,int((.5+.5*cos(pi*x/960))*.82*255)))
cover.alpha_composite(shade)
place('Crest',421,302,1.22)
place('Title',420,480,1.02,'#10233e',.83)
place('Title',421,470,1.02)
place('Seal',775,466,.91)
drawtext('BEACON ISLES',614,39,12,'#fff2c4')
drawtext('TINA    /    0.6.0',791,20,7,'#ffe09c')
pen=ImageDraw.Draw(cover)
for s in [-1,1]: pen.line((421+s*170,791,421+s*237,791),'#efc588',2)
for i in range(25):
    x,y=(289*i+103)%1870, (803*i+38)%1050
    if x>807 or y<210 or y>863: place('Shine',x,y,.18+i%4*.034,'#fff5c0')
cover.convert('RGB').save(root/'BeaconIsles.jpg',quality=92,subsampling=0,optimize=True)
