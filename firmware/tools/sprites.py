"""Black-and-white 264x176 drawings for the four characters."""
from PIL import Image, ImageDraw, ImageChops, ImageFilter, ImageFont
import math, random
from functools import lru_cache
W,H=264,176
B4=[[0,8,2,10],[12,4,14,6],[3,11,1,9],[15,7,13,5]]

def M(): m=Image.new('L',(W,H),0); return m,ImageDraw.Draw(m)
@lru_cache(maxsize=None)
def tone(level):  # 0=black .. 16=white
    t=Image.new('L',(W,H)); p=t.load()
    for y in range(H):
        for x in range(W): p[x,y]=255 if B4[y%4][x%4]<level else 0
    return t
def layer(img,mask,fill=255,line=2):
    if line:
        big=mask.filter(ImageFilter.MaxFilter(2*line+1))
        img.paste(0,(0,0),ImageChops.subtract(big,mask))
    img.paste(fill if isinstance(fill,Image.Image) else Image.new('L',(W,H),fill),(0,0),mask)
def ell(img,box,fill=255,line=2):
    m,d=M(); d.ellipse(box,fill=255); layer(img,m,fill,line); return m
def rr(img,box,r,fill=255,line=2):
    m,d=M(); d.rounded_rectangle(box,r,fill=255); layer(img,m,fill,line); return m
def poly(img,pts,fill=255,line=2):
    m,d=M(); d.polygon(pts,fill=255); layer(img,m,fill,line); return m
def shade(img,mask,cut,level):
    m=ImageChops.subtract(mask,ImageChops.offset(mask,*cut))
    img.paste(tone(level),(0,0),m)

def sparkle(d,x,y,r):
    d.line((x-r,y,x+r,y),fill=0); d.line((x,y-r,x,y+r),fill=0)
    if r>3: d.rectangle((x-1,y-1,x+1,y+1),fill=0)
def sky(img,seed):
    d=ImageDraw.Draw(img); r=random.Random(seed)
    for _ in range(38): d.point((r.randrange(W),r.randrange(8,130)),fill=0)
    for x,y,s in [(22,24,5),(236,40,6),(52,70,3),(214,92,3),(196,14,4),(70,16,2)]: sparkle(d,x,y,s)

def eye(img,x,y,happy=False):
    d=ImageDraw.Draw(img)
    if happy: d.arc((x-6,y-4,x+6,y+8),200,340,fill=0,width=3); return
    d.ellipse((x-5,y-7,x+5,y+7),fill=0); d.rectangle((x-2,y-5,x+1,y-2),fill=255); d.point((x+2,y+3),fill=255)
def mouth(img,x,y):
    d=ImageDraw.Draw(img); d.chord((x-6,y-6,x+6,y+6),0,180,fill=0)
def blush(img,x,y):
    d=ImageDraw.Draw(img)
    for i in range(3): d.line((x+i*4,y+3,x+i*4+3,y),fill=0)

def headphones(img,cx,cy,rx,ry,k=1.0):
    d=ImageDraw.Draw(img)
    d.arc((cx-rx-3,cy-ry-3,cx+rx+3,cy+ry+3),180,360,fill=0,width=max(7,round(9*k)))
    d.arc((cx-rx,cy-ry,cx+rx,cy+ry),205,335,fill=255,width=2)
    w,u,v=round(9*k),round(14*k),round(16*k)
    for side in (-1,1):
        x=cx+side*rx
        rr(img,(x-w,cy-u,x+w,cy+v),round(7*k),0,0)
        d.arc((x-w+3,cy-u+3,x+w-3,cy+3),180 if side<0 else 270,270 if side<0 else 360,fill=255,width=2)

def deck(img):
    d=ImageDraw.Draw(img)
    poly(img,[(34,138),(230,138),(246,170),(18,170)],255,2)
    d.rectangle((18,166,246,172),fill=0)
    for cx in (68,196):
        ell(img,(cx-32,139,cx+32,163),0,0)
        d.arc((cx-25,142,cx+25,160),190,260,fill=255); d.arc((cx-25,142,cx+25,160),10,80,fill=255)
        d.ellipse((cx-9,147,cx+9,155),fill=255); d.ellipse((cx-2,150,cx+2,152),fill=0)
    for i,h in enumerate((8,14,5,11,16,7,10)):
        x=111+i*6; d.rectangle((x,158-h,x+3,158),fill=0)
    d.line((110,163,154,163),fill=0,width=2); d.rectangle((134,160,140,166),fill=0)

def note(d,x,y):
    d.ellipse((x-4,y+8,x+3,y+13),fill=0); d.line((x+3,y+10,x+3,y-6),fill=0,width=2); d.line((x+3,y-6,x+10,y-2),fill=0,width=3)


CHARACTERS=('star','astronaut','planet','dog')
STAGES=('egg','baby','teen','adult')
_KEY=128  # background marker: pixels left at this value are transparent

def _closed(d,x,y,color):  # sleeping eye
    d.arc((x-6,y-7,x+6,y+3),20,160,fill=color,width=3)

def _face(img,cx,y,dx,mouth_dy,mood,default):
    """Face for star, planet and dog eyes. default: 'open' or 'happy'."""
    d=ImageDraw.Draw(img)
    for s in (-1,1):
        x=cx+s*dx
        if mood=='sleep': _closed(d,x,y,0)
        elif mood=='happy' or (mood=='normal' and default=='happy'): eye(img,x,y,True)
        else: eye(img,x,y)
        if mood=='hungry': d.line((x-s*7,y-13,x+s*5,y-9),fill=0,width=2)
    if mouth_dy is None: return
    if mood=='hungry': d.arc((cx-6,y+mouth_dy,cx+6,y+mouth_dy+10),200,340,fill=0,width=3)
    else: mouth(img,cx,y+mouth_dy)

def _star_shape(img,cx,cy,R):
    pts=[]
    for i in range(10):
        a=-math.pi/2+i*math.pi/5; r=R if i%2==0 else R*.56
        pts.append((cx+r*math.cos(a),cy+r*math.sin(a)))
    m,d=M(); d.polygon(pts,fill=255)
    m=m.filter(ImageFilter.GaussianBlur(max(2,R*.07))).point(lambda v:255 if v>118 else 0)
    layer(img,m,255,3); shade(img,m,(-max(3,R//10),-max(3,R//10)),12)

def star(img,cx,stage,mood,dy):
    if stage=='egg':
        m,d=M()
        for x,y,r in [(0,92,40),(-30,104,24),(32,102,26),(-20,72,24),(20,70,22),(2,116,26)]:
            d.ellipse((cx+x-r,y+dy-r,cx+x+r,y+dy+r),fill=255)
        layer(img,m,255,3); shade(img,m,(-9,-9),10)
        d=ImageDraw.Draw(img)
        for r,a in ((12,0),(20,120),(28,240)): d.arc((cx-r,92+dy-r,cx+r,92+dy+r),a,a+210,fill=0,width=2)
        d.ellipse((cx-5,87+dy,cx+5,97+dy),fill=0)
    elif stage=='baby':
        _star_shape(img,cx,98+dy,38); _face(img,cx,97+dy,10,11,mood,'open')
    else:
        R,cy=(60,96) if stage=='teen' else (73,80)
        _star_shape(img,cx,cy+dy,R)
        if stage=='teen': headphones(img,cx,80+dy,52,29,.85); _face(img,cx,96+dy,12,12,mood,'happy')
        else: headphones(img,cx,60+dy,63,35); _face(img,cx,82+dy,16,13,mood,'open')

def _visor_face(img,cx,cy,s,mood,default):
    d=ImageDraw.Draw(img); dx=round(14*s)
    for x in (cx-dx,cx+dx):
        if mood=='sleep': d.arc((x-7*s,cy-8*s,x+7*s,cy+4*s),20,160,fill=255,width=2)
        elif mood=='happy' or (mood=='normal' and default=='happy'):
            d.arc((x-7*s,cy-6*s,x+7*s,cy+8*s),195,345,fill=255,width=3)
        else:
            d.ellipse((x-5*s,cy-7*s,x+5*s,cy+7*s),fill=255); d.ellipse((x-2*s,cy-3*s,x+3*s,cy+4*s),fill=0)
    if mood=='hungry': d.arc((cx-6*s,cy+8*s,cx+6*s,cy+18*s),200,340,fill=255,width=2)
    else: d.chord((cx-6*s,cy+2*s,cx+6*s,cy+15*s),0,180,fill=255)

def _helmet(img,cx,cy,r,mood,default,s):
    helm=ell(img,(cx-r,cy-r,cx+r,cy+r),255,3); shade(img,helm,(-max(3,r//6),-max(3,r//8)),11)
    a,b=round(r*.75),round(r*.63)
    rr(img,(cx-a,cy-b,cx+a,cy+b),round(r*.54),0,0)
    ImageDraw.Draw(img).arc((cx-a+5,cy-b+4,cx-a+5+r*.7,cy-b+4+r*.7),185,260,fill=255,width=3)
    _visor_face(img,cx,cy,s,mood,default)

def _suit(img,box,panel=True):
    rr(img,box,(box[2]-box[0])//3,255,2)
    if panel:
        x=(box[0]+box[2])//2; y=box[1]+(box[3]-box[1])//3
        rr(img,(x-13,y,x+13,y+13),3,0,0)
        ImageDraw.Draw(img).line((x-10,y+7,x-6,y+7,x-3,y+2,x+1,y+11,x+4,y+5,x+10,y+7),fill=255)

def astronaut(img,cx,stage,mood,dy):
    if stage=='egg':
        pod=ell(img,(cx-38,30+dy,cx+38,142+dy),255,3); shade(img,pod,(-10,-10),10)
        ell(img,(cx-22,58+dy,cx+22,102+dy),0,3)
        d=ImageDraw.Draw(img)
        for x in (cx-10,cx+10): d.arc((x-6,74+dy,x+6,84+dy),20,160,fill=255,width=2)
        for x in (cx-20,cx,cx+20): d.ellipse((x-2,120+dy,x+2,124+dy),fill=0)
    elif stage=='baby':
        _suit(img,(cx-14,110+dy,cx+14,134+dy),False)
        for x in (cx-16,cx+16): ell(img,(x-7,114+dy,x+7,128+dy),255,2)
        _helmet(img,cx,86+dy,30,mood,'open',.7)
    elif stage=='teen':
        _suit(img,(cx-24,110+dy,cx+24,152+dy))
        for x in (cx-30,cx+30): ell(img,(x-10,118+dy,x+10,138+dy),255,2)
        for x in (cx-12,cx+12): rr(img,(x-9,148+dy,x+9,164+dy),7,255,2)
        _helmet(img,cx,82+dy,38,mood,'happy',.85)
        headphones(img,cx,82+dy,41,39,.85)
    else:
        _suit(img,(cx-29,100+dy,cx+29,146+dy))
        _helmet(img,cx,65+dy,43,mood,'happy',1.0)
        headphones(img,cx,62+dy,48,45)

def _ball(img,cx,cy,r,stripes=True):
    p=ell(img,(cx-r,cy-r,cx+r,cy+r),255,3)
    if stripes:
        for y0 in (cy-r*.84,cy-r*.64):
            m,md=M(); md.arc((cx-r*1.4,y0-r*.4,cx+r*1.4,y0+r*.28),20,160,fill=255,width=max(3,r//10))
            img.paste(tone(8),(0,0),ImageChops.multiply(m,p))
    shade(img,p,(-max(3,r//5),-max(3,r//5)),9)

def _ring(img,cx,cy,rx,start,end,w):
    d=ImageDraw.Draw(img); box=(cx-rx,cy,cx+rx,cy+rx*.46)
    d.arc(box,start,end,fill=0,width=w)
    d.arc((box[0]+3,box[1]+3,box[2]-3,box[3]-3),start,end,fill=255,width=2)

def planet(img,cx,stage,mood,dy):
    if stage=='egg':
        d=ImageDraw.Draw(img); d.arc((cx-72,62+dy,cx+72,122+dy),180,360,fill=0,width=2)
        _ball(img,cx,88+dy,28,False)
        _face(img,cx,86+dy,10,None,'sleep','open')
        ImageDraw.Draw(img).arc((cx-72,62+dy,cx+72,122+dy),0,180,fill=0,width=2)
        r=random.Random(3)
        for i in range(14):
            a=i*math.tau/14; x=cx+74*math.cos(a); y=92+31*math.sin(a); s=r.randrange(2,6)
            if not (abs(x-cx)<38 and y<92): ell(img,(x-s,y+dy-s,x+s,y+dy+s),0 if i%3 else 255,1)
    elif stage=='baby':
        _ball(img,cx,96+dy,30); _face(img,cx,96+dy,10,10,mood,'open')
    else:
        big=stage=='adult'
        cy,r,rx,ry_,w=(80,50,88,84,11) if big else (90,40,66,92,8)
        _ring(img,cx,ry_+dy,rx,180,360,w)
        _ball(img,cx,cy+dy,r)
        if big: headphones(img,cx,72+dy,52,50); _face(img,cx,72+dy,17,9,mood,'happy')
        else: headphones(img,cx,84+dy,42,40,.85); _face(img,cx,88+dy,12,10,mood,'happy')
        _ring(img,cx,ry_+dy,rx,0,180,w)

def _cups(img,cx,cy,rx,k):
    d=ImageDraw.Draw(img); w,u,v=round(9*k),round(14*k),round(16*k)
    for s in (-1,1):
        x=cx+s*rx
        d.rounded_rectangle((x-w-2,cy-u-2,x+w+2,cy+v+2),round(8*k),outline=255,width=2)

# The space dog: brindle coat, dark muzzle, folded ears, white chest, collar with triangles.
def _smooth(pts,r):
    m,d=M(); d.polygon(pts,fill=255)
    return m.filter(ImageFilter.GaussianBlur(r)).point(lambda v:255 if v>127 else 0)
def _both(cx,cy,half,s=1.0):
    """A shape that is the same on both sides: give the right half from top to bottom."""
    return ([(cx+s*x,cy+s*y) for x,y in half]+[(cx-s*x,cy+s*y) for x,y in reversed(half)])
def _side(cx,cy,pts,k,s=1.0): return [(cx+k*s*x,cy+s*y) for x,y in pts]
def _brindle(img,cx,mask,seed,n):
    img.paste(tone(11),(0,0),mask)
    stripes,d=M(); r=random.Random(seed); b=mask.getbbox()
    for _ in range(n):
        x=r.randrange(b[0],b[2]); y=r.randrange(b[1],b[3]); l=r.randrange(4,10); t=1 if x<cx else -1
        d.line((x,y,x+2*t,y+l*.45,x+5*t,y+l*.7),fill=255,width=r.choice((1,2,2)))
    img.paste(0,(0,0),ImageChops.multiply(stripes,mask))
def _muzzle(img,pts,r):
    m=_smooth(pts,r); layer(img,m,0,0)
    img.paste(255,(0,0),ImageChops.subtract(m.filter(ImageFilter.MaxFilter(3)),m))
def _dog_eyes(img,cx,y,dx,rx,ry,mood):
    d=ImageDraw.Draw(img)
    for k in (-1,1):
        x=cx+k*dx
        d.ellipse((x-rx,y-ry,x+rx,y+ry),fill=255,outline=0,width=2)
        if mood=='happy': d.arc((x-6,y-3,x+6,y+9),200,340,fill=0,width=3)
        elif mood=='sleep': d.arc((x-6,y-7,x+6,y+3),20,160,fill=0,width=3)
        else:
            d.ellipse((x-rx+4,y-ry+3,x+rx-4,y+ry-1),fill=0); d.rectangle((x-2,y-2,x-1,y-1),fill=255)
def _tongue(img,cx,top,half,h):
    ell(img,(cx-half,top,cx+half,top+h),tone(10),2)
    ImageDraw.Draw(img).line((cx,top+2,cx,top+h-6),fill=0)
def _paw(img,x,y):
    ell(img,(x-11,y-7,x+11,y+7),255,2)
    d=ImageDraw.Draw(img)
    for o in (-3,3): d.line((x+o,y+1,x+o,y+6),fill=0)
def _collar(img,cx,y,half,h,step):
    d=ImageDraw.Draw(img)
    d.rectangle((cx-half,y,cx+half,y+h),fill=255,outline=0,width=2)
    w=step-2
    for i,x in enumerate(range(cx-half+2,cx+half-w+2,step)):
        up=[(x,y+2),(x+w,y+2),(x+w//2,y+h-2)]; down=[(x,y+h-2),(x+w,y+h-2),(x+w//2,y+2)]
        d.polygon(up if i%2==0 else down,fill=0)

def _dog_head(img,cx,cy,s,mood):
    """Head of the young and the grown dog. s is the size, 1 for the grown dog."""
    skull=_smooth(_both(cx,cy,[(0,-34),(20,-32),(31,-20),(34,0),(30,16),(18,30),(0,34)],s),3)
    layer(img,skull,255,3); _brindle(img,cx,skull,5,round(95*s*s))
    _muzzle(img,_both(cx,cy,[(0,-2),(9,1),(14,10),(23,20),(22,32),(13,41),(0,43)],s),2)
    ey=round(cy-7*s); dx=round(17*s)
    _dog_eyes(img,cx,ey,dx,8,7,mood)
    d=ImageDraw.Draw(img)
    for k in (-1,1):
        x=cx+k*dx
        if mood=='hungry': d.line((x-k*8,ey-14,x+k*6,ey-9),fill=0,width=3)
        else: d.line((x-k*7,ey-11,x+k*6,ey-12),fill=0,width=3)
    d.polygon(_both(cx,cy,[(0,9),(6,9),(10,13),(4,20),(0,20)],s),fill=0,outline=255)
    d.line((cx-5*s,cy+12*s,cx-2*s,cy+11*s),fill=255,width=2)
    d.line((cx,cy+20*s,cx,cy+28*s),fill=255)
    if mood=='hungry': d.arc((cx-9*s,cy+29*s,cx+9*s,cy+41*s),200,340,fill=255,width=2)
    else:
        d.arc((cx-12*s,cy+20*s,cx,cy+32*s),20,110,fill=255); d.arc((cx,cy+20*s,cx+12*s,cy+32*s),70,160,fill=255)
def _dog_ears(img,cx,cy,s):
    for k in (-1,1):
        m=_smooth(_side(cx,cy,[(15,-33),(33,-38),(49,-27),(53,-8),(48,10),(40,-2),(30,-14)],k,s),1.5)
        layer(img,m,tone(4),3)
        ImageDraw.Draw(img).line(_side(cx,cy,[(18,-30),(33,-33),(44,-24)],k,s),fill=255,width=2)

def _dog_egg(img,cx,dy):
    """A rocket with the sleeping dog in the window."""
    for k in (-1,1): poly(img,[(cx+k*26,104+dy),(cx+k*52,140+dy),(cx+k*22,132+dy)],0,0)
    m=_smooth([(cx+x,y+dy) for x,y in [(0,20),(18,36),(30,62),(32,104),(20,134),(-20,134),(-32,104),(-30,62),(-18,36)]],4)
    layer(img,m,255,3); shade(img,m,(-9,-5),10)
    ell(img,(cx-24,54+dy,cx+24,102+dy),0,3)
    cy=79+dy
    skull=_smooth(_both(cx,cy,[(0,-18),(11,-17),(17,-8),(18,3),(14,13),(7,18),(0,19)]),1.5)
    layer(img,skull,255,0); _brindle(img,cx,skull,5,22)
    _muzzle(img,_both(cx,cy,[(0,1),(5,2),(9,8),(9,14),(4,18),(0,19)]),1)
    for k in (-1,1):
        e=_smooth(_side(cx,cy,[(8,-17),(17,-19),(22,-12),(22,-2),(19,4),(16,-3),(13,-10)],k),1)
        layer(img,e,tone(4),1)
    d=ImageDraw.Draw(img)
    for k in (-1,1):
        x=cx+k*8; d.ellipse((x-6,cy-7,x+6,cy+3),fill=255); d.arc((x-4,cy-8,x+4,cy),20,160,fill=0,width=2)
    d.ellipse((cx-3,cy+6,cx+3,cy+10),outline=255); d.line((cx,cy+10,cx,cy+13),fill=255)
    for x,y,r in [(-14,146,9),(0,152,11),(16,146,8)]: ell(img,(cx+x-r,y+dy-r,cx+x+r,y+dy+r),tone(12),2)

def _dog_puppy(img,cx,dy,mood):
    cy=80+dy
    body=_smooth(_both(cx,dy,[(0,100),(16,100),(24,118),(27,140),(20,148),(0,148)]),3)
    layer(img,body,255,3); _brindle(img,cx,body,11,55)
    layer(img,_smooth([(cx+x,y+dy) for x,y in [(-10,112),(-3,109),(0,113),(5,109),(11,113),(6,124),(0,131),(-7,122)]],1),255,0)
    for k in (-1,1):
        ell(img,(cx+k*30-9,139+dy,cx+k*30+9,151+dy),255,2)
        leg=_smooth(_side(cx,dy,[(11,128),(21,128),(20,148),(12,148)],k),1)
        layer(img,leg,255,2); _brindle(img,cx,leg,40+k,7)
        x=cx+k*16; ell(img,(x-9,142+dy,x+9,155+dy),255,2)
        for o in (-3,3): ImageDraw.Draw(img).line((x+o,150+dy,x+o,154+dy),fill=0)
    _puppy_head(img,cx,cy,mood)

def _puppy_head(img,cx,cy,mood,s=1.0):
    """The puppy's head and collar. s is smaller than 1 where there is little room."""
    skull=_smooth(_both(cx,cy,[(0,-32),(20,-30),(32,-16),(34,6),(26,22),(14,30),(0,32)],s),3)
    layer(img,skull,255,3); _brindle(img,cx,skull,5,round(80*s*s))
    _muzzle(img,_both(cx,cy,[(0,3),(9,6),(17,16),(16,27),(8,33),(0,34)],s),2)
    ey=round(cy-3*s)
    _dog_eyes(img,cx,ey,round(16*s),round(9*s),round(9*s),mood)
    d=ImageDraw.Draw(img)
    if mood=='hungry':
        for k in (-1,1): d.line((cx+k*8*s,cy-19*s,cx+k*22*s,cy-14*s),fill=0,width=3)
    d.polygon(_both(cx,cy,[(0,11),(4,11),(7,14),(3,19),(0,19)],s),fill=0,outline=255)
    d.line((cx,cy+19*s,cx,cy+24*s),fill=255)
    if mood=='hungry': d.arc((cx-7*s,cy+25*s,cx+7*s,cy+33*s),200,340,fill=255,width=2)
    else:
        d.arc((cx-9*s,cy+17*s,cx,cy+27*s),20,110,fill=255); d.arc((cx,cy+17*s,cx+9*s,cy+27*s),70,160,fill=255)
    for k in (-1,1):
        e=_smooth(_side(cx,cy,[(16,-30),(31,-33),(43,-22),(46,-6),(40,8),(34,-2),(27,-16)],k,s),1.5)
        layer(img,e,tone(4),3)
        ImageDraw.Draw(img).line(_side(cx,cy,[(19,-27),(31,-29),(39,-20)],k,s),fill=255,width=2)
    _collar(img,cx,int(cy+34*s),round(18*s),7,7)
    if mood=='happy': _tongue(img,cx,int(cy+26*s),round(4*s),round(13*s))

def _dog_young(img,cx,dy,mood):
    s=.9; cy=66+dy
    body=_smooth(_both(cx,cy,[(0,30),(18,30),(22,46),(31,60),(32,100),(24,108),(0,108)],s),3)
    layer(img,body,255,3); _brindle(img,cx,body,9,80)
    layer(img,_smooth([(cx+s*x,cy+s*y) for x,y in [(-14,59),(-5,56),(0,60),(6,56),(15,61),(9,73),(2,82),(-3,77),(-10,71)]],1.5),255,0)
    for k in (-1,1):
        h=_smooth(_side(cx,cy,[(20,82),(40,90),(46,104),(40,112),(20,112)],k,s),3)
        layer(img,h,255,3); _brindle(img,cx,h,20+k,22)
        ell(img,(cx+k*40-10,152+dy,cx+k*40+10,166+dy),255,2)
    for k in (-1,1):
        leg=_smooth(_side(cx,cy,[(11,80),(25,80),(23,108),(13,108)],k,s),1.5)
        layer(img,leg,255,2); _brindle(img,cx,leg,30+k,12)
        _paw(img,cx+k*18,163+dy)

def _dog_phones(img,cx,cy,s,mood):
    """Ears and headphones: the ears in front of the band, the headphones over the ears when happy, none asleep."""
    if mood=='sleep': _dog_ears(img,cx,cy,s)
    elif mood=='happy':
        _dog_ears(img,cx,cy,s)
        headphones(img,cx,round(cy-2*s),round(44*s),round(42*s),s); _cups(img,cx,round(cy-2*s),round(44*s),s)
    else:
        headphones(img,cx,round(cy+4*s),round(39*s),round(45*s),round(.9*s,2)); _dog_ears(img,cx,cy,s)

def dog(img,cx,stage,mood,dy):
    if stage=='egg': _dog_egg(img,cx,dy)
    elif stage=='baby': _dog_puppy(img,cx,dy,mood)
    else:
        if stage=='teen':
            _dog_young(img,cx,dy,mood); s,cy=.9,66+dy
        else:
            s,cy=1.0,62+dy
            body=_smooth(_both(cx,0,[(0,cy+30),(19,cy+30),(23,cy+46),(34,cy+60),(36,160),(0,160)]),3)
            layer(img,body,255,3); _brindle(img,cx,body,9,120)
            top=cy+30
            layer(img,_smooth([(cx+x,top+y) for x,y in [(-15,31),(-5,27),(0,31),(6,27),(16,32),(10,44),(2,52),(-3,47),(-11,42)]],1.5),255,0)
        _dog_head(img,cx,cy,s,mood)
        _dog_phones(img,cx,cy,s,mood)
        _collar(img,cx,int(cy+44*s)+(2 if mood=='happy' and stage=='adult' else 0),23,9,8)
        if mood=='happy': _tongue(img,cx,int(cy+31*s),round(6*s),round(16*s))

FIGURES={'star':star,'astronaut':astronaut,'planet':planet,'dog':dog}

def _font(size):
    try: return ImageFont.truetype('DejaVuSans-Bold.ttf',size)
    except OSError: return ImageFont.load_default(size)

def _wrap(d,text,font,width):
    lines=['']
    for word in text.split():
        while d.textlength(word,font=font)>width: word=word[:-1]
        trial=(lines[-1]+' '+word).strip()
        if d.textlength(trial,font=font)<=width: lines[-1]=trial
        else: lines.append(word)
    return lines

def _bubble(img,text):
    m,md=M(); md.rounded_rectangle((132,14,256,138),14,fill=255); md.polygon([(134,66),(123,74),(134,82)],fill=255)
    layer(img,m,255,2)
    d=ImageDraw.Draw(img); d.fontmode='1'
    for size in (13,12,11,10):
        font=_font(size); lines=_wrap(d,text,font,104)
        if len(lines)*(size+4)<=108: break
    y=76-len(lines)*(size+4)//2
    for i,line in enumerate(lines): d.text((142,y+i*(size+4)),line,font=font,fill=0)

FRAMES=3
_HOP=(0,-4,2)            # how far the figure moves in each frame

def _figure(img,character,stage,mood,frame,cx,dy):
    """Paste one character onto img. In the third frame it blinks."""
    if frame==2 and mood=='normal': mood='happy' if character in ('star','dog') else 'sleep'
    layer_=Image.new('L',(W,H),_KEY)
    FIGURES[character](layer_,132,stage,mood,dy)
    if cx!=132: layer_=ImageChops.offset(layer_,cx-132,0)
    img.paste(layer_,(0,0),layer_.point(lambda v:0 if v==_KEY else 255))

def render(character,stage,mood='normal',frame=0,say=None):
    """Return the 264x176 screen as a 1-bit image."""
    frame%=FRAMES
    img=Image.new('L',(W,H),255)
    sky(img,CHARACTERS.index(character)*4+STAGES.index(stage)+1)
    talking=bool(say) and stage!='egg'
    # When talking, use the compact figure and move it left to make room.
    shown='teen' if talking and stage=='adult' else stage
    _figure(img,character,shown,mood,frame,67 if talking else 132,_HOP[frame])
    if talking: _bubble(img,say)
    elif stage=='adult':
        deck(img)
        # the hands tap the records in turn
        for x,lift in ((88,(0,0,-3)[frame]),(176,(0,-3,0)[frame])): ell(img,(x-11,130+lift,x+11,147+lift),255,2)
    d=ImageDraw.Draw(img)
    if mood=='sleep' or stage=='egg' and character in ('astronaut','dog'):
        up=(0,-3,-6)[frame]
        d.fontmode='1'; d.text((196,34+up),'Z',font=_font(18),fill=0); d.text((186,52+up),'z',font=_font(11),fill=0)
    elif not talking and stage in ('teen','adult'):
        note(d,40,(92,84,98)[frame]); note(d,218,(70,78,62)[frame])
    return img.point(lambda v:255 if v>127 else 0).convert('1')

def _canvas():
    img=Image.new('L',(W,H),255); d=ImageDraw.Draw(img); d.fontmode='1'
    return img,d

def _centred(d,y,text,size,width=W-12):
    font=_font(size)
    while size>9 and d.textlength(text,font=font)>width: size-=1; font=_font(size)
    d.text(((W-d.textlength(text,font=font))/2,y),text,font=font,fill=0)

def _finish(img):
    return img.point(lambda v:255 if v>127 else 0).convert('1')

def _corners(d):
    for x,y,r in ((14,14,4),(250,14,4),(250,150,3),(14,162,3)): sparkle(d,x,y,r)

SETUP = {
    'en': ('Connect to my network', 'to edit my settings and', 'connect me to Wi-Fi', 'Network', 'Password',
           'Double press a button to skip'),
    'es': ('Conéctate a mi red', 'para cambiar mis ajustes', 'y conectarme al wifi', 'Red', 'Clave',
           'Pulsa dos veces para saltar'),
}

def setup_screen(language, password):
    """Start screen when there is no known Wi-Fi."""
    img,d=_canvas()
    line1,line2,line3,network,key,skip=SETUP[language]
    _centred(d,8,line1,17); _centred(d,31,line2,13); _centred(d,47,line3,13)
    d.rounded_rectangle((16,68,248,148),10,outline=0,width=2)
    _centred(d,76,f'{network}: TVgotchi',14); _centred(d,99,f'{key}: {password}',14)
    _centred(d,124,'http://10.42.0.1',13); _centred(d,157,skip,11)
    _corners(d)
    return _finish(img)

def welcome_screen(character, language, message, hint_line=True):
    """The very first screen the new owner sees."""
    img,d=_canvas()
    for size in (22,19,16,14):
        font=_font(size); lines=_wrap(d,message,font,236)
        if len(lines)*(size+5)<=104: break
    y=60-len(lines)*(size+5)//2
    for i,line in enumerate(lines): _centred(d,y+i*(size+5),line,size)
    layer_=Image.new('L',(W,H),_KEY)
    if character=='dog': _puppy_head(layer_,132,140,'happy',.8)   # only the head fits under the words
    else: FIGURES[character](layer_,132,'baby','happy',44)
    img.paste(layer_,(0,0),layer_.point(lambda v:0 if v==_KEY else 255))
    d=ImageDraw.Draw(img); d.fontmode='1'
    _corners(d); sparkle(d,58,140,5); sparkle(d,206,134,5)
    hint='press a button' if language=='en' else 'pulsa un botón'
    if hint_line: d.text((W-4-d.textlength(hint,font=_font(10)),164),hint,font=_font(10),fill=0)
    return _finish(img)

MENU_HELP={'en':'Right: down   Left: up   Double: choose','es':'Der: bajar  Izq: subir  Doble: elegir'}

def menu_screen(language, items, index):
    img,d=_canvas()
    _centred(d,8,'Menu' if language=='en' else 'Menú',17)
    step,high,size=(29,24,14) if len(items)<=4 else (24,21,13)
    for i,label in enumerate(items):
        y=(36 if len(items)<=4 else 32)+i*step
        chosen=i==index
        d.rounded_rectangle((20,y,244,y+high),8,fill=0 if chosen else 255,outline=0,width=2)
        d.text((34,y+(high-size)//2-1),label,font=_font(size),fill=255 if chosen else 0)
    _centred(d,160,MENU_HELP[language],10)
    return _finish(img)

def goodbye_screen(language):
    img,d=_canvas()
    text={'en':('Good night!','Wait 30 seconds','before you unplug me.'),
          'es':('¡Buenas noches!','Espera 30 segundos','antes de desenchufarme.')}[language]
    _centred(d,46,text[0],24); _centred(d,92,text[1],15); _centred(d,114,text[2],15)
    _corners(d)
    return _finish(img)

UPDATE_TEXT={
    'en':{'title':'Update','checking':'Searching...','latest':'You have the newest version.','offline':'No internet.',
          'failed':'The update failed.','installing':'Updating...','wait':'Do not unplug me.','available':'Version {v} is here!',
          'yes':'Update','back':'Back','close':'Press a button'},
    'es':{'title':'Actualizar','checking':'Buscando...','latest':'Ya tienes la última versión.','offline':'Sin internet.',
          'failed':'La actualización ha fallado.','installing':'Actualizando...','wait':'No me desenchufes.','available':'¡Hay versión {v}!',
          'yes':'Actualizar','back':'Volver','close':'Pulsa un botón'},
}

def update_screen(language, info):
    img,d=_canvas(); t=UPDATE_TEXT[language]; state=info['state']
    _centred(d,8,t['title'],17)
    _centred(d,50,t[state if state in t else 'checking'].format(v=info['version']),16)
    if state=='installing': _centred(d,84,t['wait'],15)
    elif state=='available' and info['can_install']:
        for i,label in enumerate((t['yes'],t['back'])):
            y=92+i*29; chosen=i==info['index']
            d.rounded_rectangle((20,y,244,y+24),8,fill=0 if chosen else 255,outline=0,width=2)
            d.text((34,y+4),label,font=_font(14),fill=255 if chosen else 0)
        _centred(d,160,MENU_HELP[language],10)
    elif state!='checking': _centred(d,160,t['close'],10)
    return _finish(img)

def birthday_screen(character, language, name, frame=0):
    frame%=FRAMES
    hop=(0,-5,2)[frame]; bob=(0,-4,3)[frame]; drift=(0,4,8)[frame]
    img,d=_canvas()
    r=random.Random(5)
    for i in range(70):                                   # confetti, kept away from the middle
        x,y=r.randrange(4,W-4),48+(r.randrange(48,H-4)-48+drift)%(H-52)
        if 62<x<202: continue
        k=i%4
        if k==0: d.rectangle((x,y,x+2,y+2),fill=0)
        elif k==1: d.line((x,y,x+4,y+3),fill=0,width=2)
        elif k==2: d.ellipse((x,y,x+4,y+4),outline=0)
        else: sparkle(d,x,y,3)
    for bx,by,fill in ((30,78+bob,tone(8)),(52,102-bob,255)):      # balloons
        d.line((bx,by+17,bx-4,by+30,bx+2,by+48,bx-2,by+66),fill=0)
        ell(img,(bx-14,by-17,bx+14,by+17),fill,2)
        d=ImageDraw.Draw(img); d.fontmode='1'
        d.arc((bx-9,by-12,bx+5,by+6),180,260,fill=0 if fill==255 else 255,width=2)
        poly(img,[(bx,by+17),(bx-4,by+22),(bx+4,by+22)],0,0)
    rr(img,(200,134,250,162),5,255,2); rr(img,(208,116,242,136),5,255,2)   # cake
    d=ImageDraw.Draw(img); d.fontmode='1'
    for x0,y0,x1 in ((200,142,250),(208,122,242)):
        for x in range(x0+4,x1-4,9): d.chord((x,y0-5,x+9,y0+4),0,180,fill=0)
    for i,x in enumerate((216,225,234)):
        lean=((0,0,0),(-3,2,-2),(2,-3,3))[frame][i]
        d.line((x,104,x,116),fill=0,width=2); d.polygon([(x+lean,94),(x-3,101),(x,104),(x+3,101)],fill=0)
    d.line((192,164,256,164),fill=0,width=3)
    if character=='star':
        _star_shape(img,132,126+hop,48)
        headphones(img,132,111+hop,41,23,.75)
        _face(img,132,126+hop,11,11,'happy','happy')
        top=89+hop
    else:
        dy,top={'astronaut':(26,83),'planet':(30,97),'dog':(20,80)}[character]
        layer_=Image.new('L',(W,H),_KEY)
        FIGURES[character](layer_,132,'baby','happy',dy+hop)
        img.paste(layer_,(0,0),layer_.point(lambda v:0 if v==_KEY else 255))
        top+=hop
    m,md=M(); md.polygon([(132,top-32),(113,top),(151,top)],fill=255); layer(img,m,255,2)   # party hat
    stripes,sd=M()
    for o in range(-40,60,14): sd.line((112+o,top,142+o,top-38),fill=255,width=6)
    img.paste(0,(0,0),ImageChops.multiply(stripes,m))
    ell(img,(126,top-38,138,top-26),255,2); rr(img,(111,top-3,153,top+4),3,255,2)
    d=ImageDraw.Draw(img); d.fontmode='1'
    greeting='Happy birthday' if language=='en' else '¡Feliz cumpleaños'
    end='!'
    _centred(d,3,greeting+(',' if name else end),19)
    if name: _centred(d,25,name+end,17)
    return _finish(img)

def screen(status, frame=0):
    """The picture to show for a Game.status()."""
    view,extra,language,character=status['view'],status['extra'],status['language'],status['character']
    if view=='setup': return setup_screen(language,extra)
    if view=='welcome': return welcome_screen(character,language,extra)
    if view=='menu': return menu_screen(language,extra['items'],extra['index'])
    if view=='goodbye': return goodbye_screen(language)
    if view=='update': return update_screen(language,extra)
    if view=='birthday': return birthday_screen(character,language,status['name'],frame)
    return render(character,status['stage'],status['mood'],frame,status['say'])
