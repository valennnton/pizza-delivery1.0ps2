#!/usr/bin/env python3
"""Genera generated/font_ui.h: tipografia de pixeles (ASCII 32..126) de 6x12 a partir de DejaVu Sans Mono Bold.
Cada glifo = 10 bytes (una fila por byte, bit 5 = pixel de la izquierda). Se dibuja con rectangulos (pz_text.c)."""
import sys,os
from PIL import Image,ImageDraw,ImageFont
W,H=6,12
path=None
for p in ('/usr/share/fonts/truetype/dejavu/DejaVuSansMono-Bold.ttf','/usr/share/fonts/truetype/dejavu/DejaVuSans-Bold.ttf'):
    if os.path.exists(p): path=p; break
font=ImageFont.truetype(path,10)
rows=[]
for c in range(32,127):
    im=Image.new('L',(W,H),0); d=ImageDraw.Draw(im)
    d.text((0,0),chr(c),font=font,fill=255)          # el origen (0,0) es la linea de ascendentes
    g=[]
    for y in range(H):
        v=0
        for x in range(W):
            if im.getpixel((x,y))>100: v|=1<<(W-1-x)
        g.append(v)
    rows.append(g)
out=['/* AUTOGENERADO por tools/make_font.py (fuente: %s). Glifos ASCII 32..126, 6x12. */'%os.path.basename(path),'#ifndef PZ_FONT_UI_GUARD\n#define PZ_FONT_UI_GUARD','#define FONT_UI_W %d\n#define FONT_UI_H %d'%(W,H),'static const unsigned char font_ui[95][%d] = {'%H]
for i,g in enumerate(rows): out.append('  {%s}, /* %r */'%(','.join('0x%02x'%v for v in g),chr(32+i)))
out+=['};','#endif']
open(sys.argv[1] if len(sys.argv)>1 else 'ps2/generated/font_ui.h','w').write('\n'.join(out)+'\n')
# vista previa
lines=["(Better place the pizza on the table)","Mam! Is everything OK up there!?","HELP ME!!! 0123456789 'CALL ENDED'","LISTEN TO ME YOU ASS!!!! >Who is it?"]
S=4; im=Image.new('RGB',(W*S*40,(H*S+10)*len(lines)),(20,20,30))
for li,txt in enumerate(lines):
    for k,ch in enumerate(txt):
        g=rows[ord(ch)-32]
        for y in range(H):
            for x in range(W):
                if g[y]>>(W-1-x)&1:
                    for dy in range(S):
                        for dx in range(S): im.putpixel(((k*W+x)*S+dx,li*(H*S+10)+y*S+dy),(240,240,240))
im.save('/tmp/font_preview.png'); print('fuente',path)
