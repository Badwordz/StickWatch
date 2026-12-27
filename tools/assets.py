# Maakt StickWatch/fonts.h: letters met accenten en de pictogrammen.
# Gebruik: python assets.py <map met lettertypen>   (zie README.md in deze map)
import struct,io,os,sys,zlib
from fontTools.ttLib import TTFont
from PIL import Image,ImageDraw,ImageFont
import resvg_py
HERE=os.path.dirname(os.path.abspath(__file__)); OUT=os.path.join(HERE,'..','StickWatch','fonts.h'); N=os.path.join(sys.argv[1],'npm','package','files')
def ttf(p):
    f=TTFont(p);f.flavor=None;b=io.BytesIO();f.save(b);return b.getvalue()
B=lambda w:(ttf(os.path.join(N,f'barlow-condensed-latin-{w}-normal.woff2')),ttf(os.path.join(N,f'barlow-condensed-latin-ext-{w}-normal.woff2')))
def vlw(glyphs,size,asc,desc):
    glyphs=sorted(glyphs,key=lambda g:g[0]);h=struct.pack('>6i',len(glyphs),11,size,0,asc,desc);m=b''
    for u,w,hh,adv,dy,dx,bm in glyphs: h+=struct.pack('>7i',u,hh,w,adv,dy,dx,0);m+=bm
    return h+m
def font(data,size,chars):
    f0=ImageFont.truetype(io.BytesIO(data[0]),size);f1=ImageFont.truetype(io.BytesIO(data[1]),size);cm=set(TTFont(io.BytesIO(data[0])).getBestCmap());cx=set(TTFont(io.BytesIO(data[1])).getBestCmap());gl=[]
    for c in sorted(set(chars)):
        if ord(c) not in cm and ord(c) not in cx: raise SystemExit(f'teken ontbreekt: {c}')
        f=f0 if ord(c) in cm else f1
        adv=round(f.getlength(c));l,t,r,b=map(int,f.getbbox(c,anchor='ls'))
        if c==' ' or r<=l: gl.append((ord(c),1,1,adv,1,0,b'\0'));continue
        im=Image.new('L',(r-l,b-t),0);ImageDraw.Draw(im).text((-l,-t),c,font=f,fill=255,anchor='ls')
        gl.append((ord(c),r-l,b-t,adv,-t,l,im.tobytes()))
    a=-int(f0.getbbox('d',anchor='ls')[1]) if 'd' in chars else 1
    return vlw(gl,size,a,0)
IC={'wifi':'M6 20a26 26 0 0 1 36 0M13 27a16 16 0 0 1 22 0M20 34a6 6 0 0 1 8 0','shield':'M24 5l16 6v12c0 10-7 17-16 20C15 40 8 33 8 23V11zM17 24l5 5 9-10','bars':'M9 40V26M19 40V14M29 40V30M39 40V8','bt':'M14 15l20 18-10 9V6l10 9-20 18','tag':'M24 44s14-13 14-24a14 14 0 0 0-28 0c0 11 14 24 14 24zM24 14v8M24 28v.1',
'remote':'M16 4h16v40H16zM24 11v.1M21 20h6M21 27h6M21 34h6','ear':'M6 24h5l5-14 8 30 7-22 4 6h7','mic':'M24 6a6 6 0 0 0-6 6v11a6 6 0 0 0 12 0V12a6 6 0 0 0-6-6zM11 22a13 13 0 0 0 26 0M24 35v8M17 43h14','shoe':'M6 12v24h36v-5c0-4-4-6-9-7-5-1-8-6-10-10l-5 3c-4 1-8-1-12-5zM6 30h36','sw':'M24 10a16 16 0 1 0 .01 0M19 4h10M24 17v10l6 4',
'timer':'M12 6h24M12 42h24M15 6c0 10 5 13 9 18-4 5-9 8-9 18M33 6c0 10-5 13-9 18 4 5 9 8 9 18','bat':'M5 15h33v18H5zM43 21v6M12 21v6M19 21v6M26 21v6','set':'M8 12h32M8 24h32M8 36h32M16 8v8M32 20v8M20 32v8','power':'M24 6v18M14 12a16 16 0 1 0 20 0','vp':'M5 18v12h8l10 8V10l-10 8zM31 24h13M37.500 17.500v13','vm':'M5 18v12h8l10 8V10l-10 8zM31 24h13',
'mute':'M5 18v12h8l10 8V10l-10 8zM32 18l12 12M44 18l-12 12','bron':'M5 9h38v25H5zM15 42h18','leer':'M8 26a16 16 0 0 1 32 0M16 26a8 8 0 0 1 16 0M24 26v16','home':'M8 24L24 10l16 14M13 21v19h22V21','back':'M18 12L8 22l10 10M8 22h22a9 9 0 0 1 0 18h-8','ok':'M24 10a14 14 0 1 0 .01 0M24 20a4 4 0 1 0 .01 0','play':'M9 12v24l16-12zM32 12v24M40 12v24',
'left':'M30 10L16 24l14 14','up':'M10 30l14-14 14 14','down':'M10 18l14 14 14-14','right':'M18 10l14 14-14 14','gtv':'M5 9h38v26H5zM15 42h18M20 16v12l10-6z','weer':'M17 9v-4M8 13L5 10M26 13l3-3M5 22H2M10 25a8 8 0 1 1 14-6M16 40a8 8 0 1 1 1.500-15.800A10.500 10.500 0 0 1 37.500 26.500A7 7 0 0 1 37 40z',
'muziek':'M17 37V11l22-5v26M17 37a6 5 0 1 1-12 0a6 5 0 1 1 12 0M39 32a6 5 0 1 1-12 0a6 5 0 1 1 12 0M17 19l22-5','lamp':'M15 6h18v8l-5 6v20h-8V20l-5-6zM15 14h18M24 25v5','tel':'M14 5h20v38H14zM21 37h6','vorig':'M12 12v24M38 12L18 24l20 12z','volg':'M36 12v24M10 12l20 12-20 12z','cam':'M5 15h9l4-5h12l4 5h9v24H5zM24 20a7 7 0 1 0 .01 0z',
'zoek':'M6 8h18v32H6zM13 34.500h4M31 17a10 10 0 0 1 0 14M37 11a18 18 0 0 1 0 26'}
names=list(IC)            # zelfde volgorde als enum Ico in ui.cpp
def icons(size,sw,which):
    gl=[]
    for i,n in enumerate(names):
        if n not in which: continue
        svg=f'<svg xmlns="http://www.w3.org/2000/svg" viewBox="0 0 48 48" width="{size}" height="{size}"><path d="{IC[n]}" fill="none" stroke="#000" stroke-width="{sw}" stroke-linecap="round" stroke-linejoin="round"/></svg>'
        a=Image.open(io.BytesIO(bytes(resvg_py.svg_to_bytes(svg_string=svg)))).convert('RGBA').getchannel('A'); assert a.size==(size,size)
        gl.append((65+i,size,size,size,size,0,a.tobytes()))
    return vlw(gl,size,size,0)
LANG=open(os.path.join(HERE,'lang.txt'),encoding='utf8').read()
ACC=''.join(sorted({c for c in LANG if 0xA0<ord(c)<0x250}|set('ÀÂÄÅÆÇÉÈÊËÎÏÔÖØŒÙÛÜàâäåæçéèêëîïôöøœùûüßĄĆĘŁŃÓŚŹŻąćęłńóśźżñÑ')))
ASC=''.join(map(chr,range(32,127)))+'±°·–−×ëéèüöïáàçÉ…’'+ACC
S6,S7,S8=B(600),B(700),B(800)
F={'F16':font(S6,16,ASC),'F18':font(S6,18,ASC),'F20':font(S7,20,ASC),'F25':font(S8,25,ASC),'D23':font(S8,23,'0123456789-'),'M36':font(S8,36,ASC[:95]+ACC),'D56':font(S8,56,'0123456789:.%,-'),'D66':font(S7,66,'0123456789:-'),
'IC20':icons(20,4.8,['shoe']),'IC28':icons(28,4.5,names),'IC25':icons(25,4.5,names[13:28]+['wifi']),'IC70':icons(70,3.4,names[:13]+['gtv','weer','muziek','lamp','tel','zoek'])}
def carr(n,d):
    s=f'static const uint8_t {n}[] PROGMEM = {{\n';L=[str(x) for x in d]
    for i in range(0,len(L),32): s+=','.join(L[i:i+32])+',\n'
    return s+'};\n'
o='// Automatisch gemaakt met tools/assets.py. Letters: Barlow Condensed (SIL Open Font License 1.1).\n#pragma once\n#include <stdint.h>\n#ifndef PROGMEM\n#define PROGMEM\n#endif\n'
PAK=('M36','F25','IC28','IC70')      # grote sets: ingepakt opgeslagen, bij het opstarten uitgepakt
for n,d in F.items(): o+=f'#define {n}_LEN {len(d)}\n'+(carr(n+'_zip',zlib.compress(d,9)) if n in PAK else carr(n+'_data',d))
open(OUT,'w',newline='\n').write(o)
print({k:(len(v),len(zlib.compress(v,9))) for k,v in F.items()},sum(map(len,F.values())))
