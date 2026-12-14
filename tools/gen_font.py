# Erzeugt den Schrift-Atlas (font_data.h): links Fließtext (Fira Sans SemiBold), rechts Titel (Anton, leicht abgenutzt)
# Beide Schriften stehen unter der SIL Open Font License (siehe tools/fonts).
from PIL import Image, ImageDraw, ImageFont
import os, random
BODY="/usr/share/fonts/truetype/google-fonts/ofl/firasans/FiraSans-SemiBold.ttf"
HEAD="/usr/share/fonts/truetype/google-fonts/ofl/anton/Anton-Regular.ttf"
AW,AH=1024,512
chars=[chr(c) for c in range(32,127)]+list("ÄÖÜäöüß°·–…")
img=Image.new("L",(AW,AH),0); d=ImageDraw.Draw(img)
def bake(fontpath,size,cw,ch,ox,cols,distress):
    f=ImageFont.truetype(fontpath,size); asc,desc=f.getmetrics(); out=[]
    for i,c in enumerate(chars):
        cx=ox+(i%cols)*cw; cy=(i//cols)*ch
        g=Image.new("L",(cw,ch),0); gd=ImageDraw.Draw(g); gd.text((2,2),c,font=f,fill=255)
        if distress:
            random.seed(i*7+3); px=g.load()
            for k in range(int(cw*ch*0.007)):
                x=random.randrange(cw); y=random.randrange(ch); r=random.choice([1,1,1,2])
                for yy in range(max(0,y-r),min(ch,y+r)):
                    for xx in range(max(0,x-r),min(cw,x+r)): px[xx,yy]=int(px[xx,yy]*random.uniform(0.35,0.75))
        img.paste(g,(cx,cy))
        out.append((ord(c),cx,cy,f.getlength(c)))
    return out,asc
body,basc=bake(BODY,30,34,40,0,15,False)
head,hasc=bake(HEAD,36,32,50,512,16,True)
d.rectangle([AW-8,AH-8,AW-1,AH-1],fill=255)
px=img.tobytes(); packed=bytearray()
for k in range(0,len(px),2): packed.append((px[k]>>4)|((px[k+1]>>4)<<4))
out=os.path.join(os.path.dirname(__file__),"..","app","src","main","cpp","font_data.h")
with open(out,"w") as o:
    o.write("// Automatisch erzeugt von tools/gen_font.py (Fira Sans SemiBold + Anton, SIL Open Font License)\n#pragma once\n#include <cstdint>\n")
    o.write("static const int FONT_AW=%d, FONT_AH=%d;\n"%(AW,AH))
    o.write("struct FontGlyph{ int code; int x,y; float adv; };\n")
    o.write("static const int FONT_CW=34, FONT_CH=40, FONT_SIZE=30;\nstatic const FontGlyph FONT_GLYPHS[]={\n"+",\n".join("{%d,%d,%d,%.2ff}"%g for g in body)+"};\n")
    o.write("static const int FONTH_CW=32, FONTH_CH=50, FONTH_SIZE=36;\nstatic const FontGlyph FONTH_GLYPHS[]={\n"+",\n".join("{%d,%d,%d,%.2ff}"%g for g in head)+"};\n")
    o.write("static const int FONT_GLYPH_COUNT=%d;\n"%len(body))
    o.write("static const uint8_t FONT_PIXELS4[]={\n")
    for k in range(0,len(packed),48): o.write(",".join(str(b) for b in packed[k:k+48])+",\n")
    o.write("};\n")
img.save("/tmp/font_atlas.png")
print("ok")
