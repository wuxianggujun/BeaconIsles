"""Paint the immutable distant sky plate from gradients, noise fields and silhouettes."""
from pathlib import Path
import random
from math import pi, cos, sin
import numpy as np
from PIL import Image, ImageDraw

OUT = Path(__file__).resolve().parents[1] / 'art'
W, H = 1920, 1080
rng = np.random.default_rng(915)
r = random.Random(312)
Y, X = np.mgrid[:H, :W].astype('f')

def noise(nx, ny):
    plane = Image.fromarray(rng.standard_normal((ny, nx), dtype='f'))
    return np.asarray(plane.resize((W, H), Image.Resampling.BICUBIC))

def mix(a, b, t):
    return a + (np.asarray(b, 'f') - a) * np.clip(t, 0, 1)[:, :, None]

def paint(a, name='Horizon.png'):
    Image.fromarray(np.uint8(np.clip(a, 0, 255))).save(OUT / name)

# Broken cloud contours at several scales and a pale sun low in the still blue sky.
stops = [(0, (12, 36, 69)), (240, (35, 94, 124)), (425, (108, 166, 177)),
         (571, (255, 196, 145)), (611, (247, 164, 125)), (799, (57, 108, 145)),
         (1080, (11, 38, 71))]
sky = np.stack([np.interp(Y, [s[0] for s in stops], [s[1][i] for s in stops]) for i in range(3)], axis=2).astype('f')
cloud = sum(amplitude * noise(3 * 2**k, 6 * 2**k) for k, amplitude in enumerate([1, .61, .36, .18, .10, .055, .028]))
sky += (cloud * 3)[:, :, None]
dist = np.hypot(X - 1488, Y - 257)
sky = mix(sky, [255, 201, 145], .35*np.exp(-dist/225))
sky = mix(sky, [240, 227, 171], .14*np.clip(1-(dist-139)/4, 0, 1))
sky = mix(sky, [255, 233, 168], .48*np.exp(-abs(dist-141)/1.1))
sky = mix(sky, [255, 239, 185], .37*np.exp(-dist/100))
sky = mix(sky, [255, 245, 202], 1-(dist-115)/1.3)
sky = mix(sky, [255, 207, 153], .38*(Y-145)/230 * (dist<114))
wisps = noise(8, 50) + .4*noise(28, 125) + .25*cloud
sky = mix(sky, [255, 210, 177], (wisps+.1)*.35*np.clip((Y-160)/250, 0, 1))
for y, shade in [(460,[204,159,157]),(510,[136,138,168]),(565,[106,125,158])]:
    edge = Y-y+noise(13,5)*42+cloud*12 + abs(X-W/2)*.08
    sky = mix(sky, shade, .6*np.clip(edge/4, 0, 1)*np.exp(-abs(edge)/93))

# High distant karsts. The eroded rock strata are drawn as asymmetrical facets.
def crag(img, x, y, size, col, accent, tower=False):
    d = ImageDraw.Draw(img)
    def pts(xys): return [(x+a*size, y+b*size) for a,b in xys]
    def poly(points, c): d.polygon(pts(points), c)
    def line(points, c, w=1): d.line(pts(points),c,max(1,int(w*size)))
    bottom = [(-98,3),(-83,40),(-72,42),(-72,65),(-45,89),(-31,128),(-23,105),(-3,163),
              (15,141),(24,95),(40,114),(59,61),(76,47),(93,8)]
    poly(bottom, col)
    for k in range(0,len(bottom)-1,2):
        a,b = bottom[k:k+2]
        poly([a,b,(b[0]+12,6),(a[0]+8,0)],accent)
    poly([(-106,7),(-85,-1),(-78,-11),(-18,-16),(12,-25),(65,-15),(92,-3),(102,8),(49,14),(-26,11)],col)
    for i in range(32):
        px=r.uniform(-92,90); hh=r.uniform(6,26) + (1-abs(px)/92)*11
        if 0<px<38: continue
        for j in range(3):
            yy=-hh*(1-j*.24); ww=hh*(.11+j*.046)
            poly([(px-ww,yy+10),(px,yy-12),(px+ww,yy+10)],col)
    if tower:
        poly([(8,-19),(14,-110),(29,-110),(39,-17)],col)
        poly([(9,-21),(15,-110),(21,-110),(18,-20)],'#d29a83')
        poly([(14,-108),(14,-128),(29,-128),(29,-108)],'#ffecae')
        for a in [13,21,29]: line([(a,-129),(a,-103)],col,1.5)
        for a in [-106,-129]: line([(9,a),(34,a)],col,4)
        poly([(7,-130),(21,-148),(36,-130)],col)
        line([(21,-143),(21,-165)],col,2)
        poly([(21,-165),(42,-161),(21,-157)],'#f78564')
        for j in range(3): line([(23,-86+j*21),(23,-80+j*21)],'#ffd596',3)
        for i in range(3):
            px=-64+i*4
            line([(px,10),(px-1,100),(px+8,250)],'#a3cccf',2)
        for i in range(10):
            xx=r.randint(-65,60)
            line([(xx,-12),(xx,-10)],'#ffdd91',2)

def raster(field): return Image.fromarray(np.uint8(np.clip(field,0,255)))
plate = raster(sky)
d = ImageDraw.Draw(plate)
for _ in range(205):
    x,y = r.randrange(W),r.randrange(340)
    if (x-1488)**2+(y-257)**2 < 125**2: continue
    k=r.choice([.5,.5,.5,1,1,1.5]); d.ellipse((x-k,y-k,x+k,y+k),r.choice(['#d7cbd0','#92c4c9','#e6debd']))
    if k>1 and y<210:
        d.line((x,y-4,x,y+4),'#ffeabd'); d.line((x-3,y,x+3,y),'#fff9d4')
for px,py,s in [(1275,466,.23),(1357,412,.18),(1860,330,.18),(1010,368,.13),(369,397,.28),(1785,459,.39),(491,358,.1)]:
    crag(plate,px,py,s,'#557a91','#648699')
crag(plate,1638,407,1.16,'#284965','#3c6479',True)
crag(plate,106,515,1.07,'#254561','#36617b')
crag(plate,255,451,.40,'#3b647d','#527898')
sky=np.asarray(plate).astype('f')
beam=np.hypot(X-1663, Y-270)
sky=mix(sky,[255,231,157],np.exp(-beam/32)*.63)
sky=mix(sky,[255,233,172],np.exp(-beam/189)*.33*np.exp(-abs(Y-270)/(abs(X-1663)*.047+1)))
for j,(y,col,rim) in enumerate([(595,[151,150,174],[255,210,175]),(646,[88,126,157],[232,185,164]),
            (726,[63,110,145],[174,166,171]),(842,[38,80,118],[121,155,167]),(986,[17,49,85],[63,110,143])]):
    f = noise(9,4)*32+noise(18,7)*16+cloud*18+noise(42,18)*5
    edge= Y-y+f+abs(X-W/2)*(.06+j*.043)
    body=mix(np.array(col, 'f'),rim,np.exp(-abs(edge)/(18+j*7))*.75)
    sky=mix(sky,body, np.clip(edge/4,0,1))
    sky=mix(sky,rim, np.exp(-abs(edge-1)/3)*.53)
    haze=noise(5,85)+.35*noise(29,140)
    sky=mix(sky,rim,.06*np.clip(edge/30,0,1)*haze)
# Aerial perspective and a subtle, fixed paper grain.
sky=mix(sky,[8,29,53],.42*((X-W*.53)/(W*.64))**2+.32*np.clip((Y-800)/270,0,1))
sky+=rng.normal(0,1.8,(H,W,1)).astype('f')
paint(sky)
