# Erzeugt das App-Symbol von Raidpines (alle Android-Größen)
from PIL import Image, ImageDraw, ImageFilter
import math, os
S=1024
def make(size_full, adaptive_fg=False):
    im=Image.new("RGBA",(S,S),(0,0,0,0))
    d=ImageDraw.Draw(im)
    if not adaptive_fg:
        # Hintergrund: Abenddämmerung
        for y in range(S):
            t=y/S
            c=(int(235-120*t), int(120-70*t), int(45+10*t)) if t<0.62 else (int(40-20*(t-0.62)), int(46-20*(t-0.62)), int(38-15*(t-0.62)))
            d.line([(0,y),(S,y)],fill=c+(255,))
        # Sonne
        sun=Image.new("RGBA",(S,S),(0,0,0,0)); sd=ImageDraw.Draw(sun)
        sd.ellipse([S*0.3,S*0.28,S*0.7,S*0.68],fill=(255,214,120,255))
        sun=sun.filter(ImageFilter.GaussianBlur(6)); im.alpha_composite(sun)
    # Berge
    d=ImageDraw.Draw(im)
    d.polygon([(0,S*0.66),(S*0.22,S*0.46),(S*0.38,S*0.58),(S*0.55,S*0.42),(S*0.78,S*0.6),(S,S*0.5),(S,S),(0,S)],fill=(58,48,44,255))
    # Kiefern
    def pine(cx,base,h,col):
        w=h*0.42
        for k in range(4):
            y0=base-h*(0.18+k*0.2); ww=w*(1-k*0.2)
            d.polygon([(cx-ww,y0+h*0.12),(cx+ww,y0+h*0.12),(cx,y0-h*0.22)],fill=col)
        d.rectangle([cx-h*0.035,base-h*0.12,cx+h*0.035,base],fill=col)
    pine(S*0.2,S*0.98,S*0.55,(22,34,24,255)); pine(S*0.8,S*0.98,S*0.6,(22,34,24,255))
    pine(S*0.5,S*1.0,S*0.78,(14,22,16,255))
    # Fadenkreuz
    cx,cy,r=S*0.5,S*0.47,S*0.2
    col=(255,240,210,235); w=int(S*0.022)
    d.ellipse([cx-r,cy-r,cx+r,cy+r],outline=col,width=w)
    for a in range(4):
        ang=a*math.pi/2; x1=cx+math.cos(ang)*r*0.55; y1=cy+math.sin(ang)*r*0.55; x2=cx+math.cos(ang)*r*1.25; y2=cy+math.sin(ang)*r*1.25
        d.line([(x1,y1),(x2,y2)],fill=col,width=w)
    d.ellipse([cx-w*0.8,cy-w*0.8,cx+w*0.8,cy+w*0.8],fill=col)
    return im
base=os.path.join(os.path.dirname(__file__),"..","app","src","main","res")
full=make(S)
sizes={"mdpi":48,"hdpi":72,"xhdpi":96,"xxhdpi":144,"xxxhdpi":192}
for k,v in sizes.items():
    p=os.path.join(base,"mipmap-"+k); os.makedirs(p,exist_ok=True)
    # eckig mit runden Ecken
    m=Image.new("L",(S,S),0); ImageDraw.Draw(m).rounded_rectangle([0,0,S,S],radius=int(S*0.18),fill=255)
    sq=full.copy(); sq.putalpha(m); sq.resize((v,v),Image.LANCZOS).save(os.path.join(p,"ic_launcher.png"))
    m2=Image.new("L",(S,S),0); ImageDraw.Draw(m2).ellipse([0,0,S,S],fill=255)
    rd=full.copy(); rd.putalpha(m2); rd.resize((v,v),Image.LANCZOS).save(os.path.join(p,"ic_launcher_round.png"))
    # adaptives Symbol: Vordergrund (108dp, Motiv in der inneren Zone), Hintergrund
    # Motiv füllt die ganze Ebene; der Launcher schneidet die Ränder passend zu
    fv=int(v*108/48); full.resize((fv,fv),Image.LANCZOS).save(os.path.join(p,"ic_launcher_foreground.png"))
full.resize((512,512),Image.LANCZOS).save(os.path.join(os.path.dirname(__file__),"..","icon_512.png"))
print("Symbole erzeugt")
