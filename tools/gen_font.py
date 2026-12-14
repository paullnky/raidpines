# Erzeugt den Schrift-Atlas (font_data.h) aus DejaVu Sans Bold.
# Aufruf: python3 tools/gen_font.py
from PIL import Image, ImageDraw, ImageFont
import os
FONT="/usr/share/fonts/truetype/dejavu/DejaVuSans-Bold.ttf"
SIZE=30; CW,CH=34,40; COLS=15; AW,AH=512,512
chars=[chr(c) for c in range(32,127)]+list("ÄÖÜäöüß°·–…")
f=ImageFont.truetype(FONT,SIZE)
img=Image.new("L",(AW,AH),0); d=ImageDraw.Draw(img)
asc,desc=f.getmetrics()
metrics=[]
for i,ch in enumerate(chars):
    cx=(i%COLS)*CW; cy=(i//COLS)*CH
    d.text((cx+2,cy+2),ch,font=f,fill=255)
    adv=f.getlength(ch)
    metrics.append((ord(ch),cx,cy,adv))
# weißer Block für Flächen
d.rectangle([AW-8,AH-8,AW-1,AH-1],fill=255)
px=img.tobytes()
packed=bytearray()
for k in range(0,len(px),2):
    packed.append((px[k]>>4)|((px[k+1]>>4)<<4))
out=os.path.join(os.path.dirname(__file__),"..","app","src","main","cpp","font_data.h")
with open(out,"w") as o:
    o.write("// Automatisch erzeugt von tools/gen_font.py (Schrift: DejaVu Sans Bold, freie Lizenz)\n#pragma once\n#include <cstdint>\n")
    o.write(f"static const int FONT_AW={AW}, FONT_AH={AH}, FONT_CW={CW}, FONT_CH={CH}, FONT_SIZE={SIZE}, FONT_ASC={asc};\n")
    o.write("struct FontGlyph{ int code; int x,y; float adv; };\nstatic const FontGlyph FONT_GLYPHS[]={\n")
    o.write(",\n".join(f"{{{c},{x},{y},{a:.2f}f}}" for c,x,y,a in metrics))
    o.write("};\nstatic const int FONT_GLYPH_COUNT=%d;\n"%len(metrics))
    o.write("static const uint8_t FONT_PIXELS4[]={\n")
    for k in range(0,len(packed),40):
        o.write(",".join(str(b) for b in packed[k:k+40])+",\n")
    o.write("};\n")
print("ok",len(chars),"Zeichen, max Zeile",(len(chars)-1)//COLS)
