"""Generate original, deterministic artwork for the Lou sample collection.
Requires Pillow and NumPy only when regenerating the checked-in assets.
"""
from pathlib import Path
import math
import numpy as np
from PIL import Image, ImageDraw, ImageFilter

OUT = Path(__file__).resolve().parents[1] / "ui" / "assets"
OUT.mkdir(parents=True, exist_ok=True)
W, H = 720, 400

def field(seed):
    rng = np.random.default_rng(seed)
    total = np.zeros((H, W))
    for size, weight in [(5,.39),(11,.25),(23,.16),(49,.10),(100,.06),(240,.04)]:
        small = Image.fromarray((rng.random((max(2, int(size*H/W)), size))*255).astype('uint8'))
        total += np.asarray(small.resize((W,H), Image.Resampling.BICUBIC))/255 * weight
    return total

def background(seed, red=False, silver=False):
    n = field(seed)
    yy, xx = np.mgrid[0:H,0:W]
    if red:
        ridge = .63 + .12*np.sin(xx/110 + seed) + .05*np.sin(xx/39)
        band = np.exp(-((yy/H-ridge)/.25)**2)
        density = np.clip((n-.37)*4,0,1) * band
        r = 8 + 195*density**1.6 + 18*np.clip(n-.4,0,1)
        g = 5 + 13*density**2
        b = 7 + 18*density**2
    else:
        grain = np.random.default_rng(seed).random((H,W))
        veins = np.clip((n-.47)*4,0,1)
        r = 7 + (95 if silver else 42)*veins**1.7 + 5*grain
        g = r * (.98 if silver else .83)
        b = r * (1.0 if silver else .88)
    return Image.fromarray(np.stack([r,g,b],axis=-1).clip(0,255).astype('uint8')).convert('RGB')

def emblem(im, kind):
    d = ImageDraw.Draw(im)
    red = (210,0,13)
    def pts(seq): return [(int(W/2+x*H),int(H/2+y*H)) for x,y in seq]
    def line(seq, width=8): d.line(pts(seq), fill=red, width=width, joint='curve')
    if kind == 'crown':
        line([(-.27,.15),(-.34,-.19),(-.10,.02),(.03,-.30),(.13,.00),(.32,-.25),(.24,.17),(-.27,.15)])
        line([(-.25,.21),(.23,.21)],5)
    if kind == 'star':
        points = [(math.sin(i*4*math.pi/5)*.33,-math.cos(i*4*math.pi/5)*.33) for i in range(6)]
        line(points,8)
    if kind == 'game':
        line([(-.30,.14),(-.27,-.13),(-.19,-.22),(-.06,-.20),(.06,-.20),(.19,-.22),(.27,-.13),(.30,.14),(.24,.19),(.12,.07),(-.12,.07),(-.24,.19),(-.30,.14)])
        line([(-.19,-.09),(-.19,.02)],5); line([(-.24,-.035),(-.14,-.035)],5)
        for x,y in [(.16,-.11),(.22,-.05),(.10,-.05),(.16,.01)]:
            X,Y = pts([(x,y)])[0]; d.ellipse((X-4,Y-4,X+4,Y+4),fill=red)
    if kind == 'cross':
        line([(-.19,-.22),(.19,.22)],13); line([(.19,-.22),(-.19,.22)],13)

for name,seed,red,silver,mark in [
    ('favoritas',12,True,False,''),('rap',23,False,False,'crown'),
    ('chill',32,True,False,''),('gaming',43,False,False,'game'),
    ('mejores',54,False,False,'star'),('obsidian',65,False,False,''),
    ('star',76,False,False,'star'),('silver',87,False,True,''),
    ('lines',98,False,False,''),('cross',109,False,False,''),
    ('eclipse',110,True,False,'')]:
    im = background(seed,red,silver)
    d = ImageDraw.Draw(im)
    if name in ('chill','eclipse'):
        x,y,r = (450,74,34) if name=='chill' else (360,165,100)
        d.ellipse((x-r,y-r,x+r,y+r),fill=(195,0,12))
        texture = background(seed+7,True)
        mask = Image.new('L',(W,H)); md=ImageDraw.Draw(mask)
        md.ellipse((x-r,y-r,x+r,y+r),fill=110)
        im = Image.composite(texture,im,mask)
    if name=='lines':
        d=ImageDraw.Draw(im)
        for k in range(8):
            d.line((70+k*18,H,350+k*18,0),fill=(70+k*12,0,6),width=2+k%3)
    if name=='cross': mark='cross'
    if mark: emblem(im,mark)
    im.save(OUT / (name+'.png'))

# A layered night skyline with a textured moon and reflections.
yy, xx = np.mgrid[0:H,0:W]
n = field(57)
glow = np.exp(-((xx-470)/190)**2-((yy-170)/100)**2)
haze = np.clip((n-.37)*3,0,1)
r = 9 + 76*glow + 35*haze*np.exp(-((yy-185)/105)**2)
g = 5 + 7*glow + 5*haze
b = 10 + 10*glow + 8*haze
im = Image.fromarray(np.stack([r,g,b],axis=-1).clip(0,255).astype('uint8'))
d=ImageDraw.Draw(im)
moon = Image.new('L',(W,H)); md=ImageDraw.Draw(moon)
md.ellipse((430,38,566,174),fill=255)
m = field(177)
brightness = np.clip((m-.28)*2.8,0,1)
moon_pixels = np.stack([125+120*brightness, 2+12*brightness, 8+17*brightness],axis=-1).astype('uint8')
im.paste(Image.fromarray(moon_pixels),(0,0),moon)
d=ImageDraw.Draw(im)
rng=np.random.default_rng(42)
for layer in range(2):
    x=0
    while x<W:
        width=int(rng.integers(12,32))
        h=int(rng.integers(27,100) if layer==0 else rng.integers(38,150))
        if 270<x<305 and layer==1: h=198
        base=280+layer*12
        top=base-h
        d.rectangle((x,top,x+width,base),fill=(22,10,15) if layer==0 else (8,8,12))
        if h>100: d.line((x+width//2,top,x+width//2,top-12),fill=(23,9,14),width=2)
        for y in range(top+7,base-3,7):
            for wx in range(x+3,x+width-2,5):
                if rng.random()>.58:
                    d.rectangle((wx,y,wx+1,y+2),fill=(int(rng.integers(60,175)),12,22))
        x+=width+int(rng.integers(1,5))
d.rectangle((0,294,W,H),fill=(12,6,11))
for _ in range(1200):
    x=int(rng.integers(0,W)); y=int(rng.integers(297,H))
    strength=max(0,1-(y-297)/130)
    d.line((x,y,x+int(rng.integers(2,25)),y),fill=(int(rng.integers(25,175)*strength),5,13),width=1)
im.save(OUT/'after-dark.png')

# Sparse transparent texture used only along the window edges.
rng=np.random.default_rng(18)
w,h=140,900
edge=Image.new('RGBA',(w,h)); d=ImageDraw.Draw(edge)
for _ in range(3600):
    x=int(rng.exponential(19)); y=int(rng.integers(0,h))
    if x>=w or rng.random() > .38 + .30*math.sin(y/57): continue
    alpha=int(rng.integers(18,100)*max(0,1-x/w))
    r=int(rng.choice([1,1,1,2,3]))
    d.ellipse((x,y,x+r,y+r),fill=(177,0,10,alpha))
edge.save(OUT/'edge.png')
