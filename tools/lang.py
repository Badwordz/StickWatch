# lang.txt -> StickWatch/lang.h (teksten) en StickWatch/cjk.h (Chinese, Japanse en Koreaanse tekens, ingepakt)
# Gebruik: python lang.py <map met lettertypen>
import re,struct,zlib,json,os,sys
from PIL import Image,ImageDraw,ImageFont
from keys import keys
HERE=os.path.dirname(os.path.abspath(__file__)); OUT=os.path.join(HERE,'..','StickWatch',''); CJKDIR=os.path.join(sys.argv[1],'cjk','')
NAMES=['English','Nederlands','Deutsch','Français','Polski','Norsk','Dansk','Svenska','中文','日本語','한국어']
T={}
for l in open(os.path.join(HERE,'lang.txt'),encoding='utf8'):
    l=l.rstrip('\n')
    if not l or l[0]=='#': continue
    m=re.match(r'^(.*?)=([^=]*)$',l); k,v=m[1],m[2].split('|'); assert len(v)==9,(k,len(v)); assert k not in T,k; T[k]=v
    f=lambda x:re.findall(r'%[0-9.]*[dusf%]',x)
    for x in v: assert f(x)==f(k),(k,x)
U=keys(); mist=[k for k in U if k not in T]; print('teksten',len(U),'vertaald',len(T),'ontbreekt:',mist,'ongebruikt:',[k for k in T if k not in U])
if '--ok' not in sys.argv and mist: sys.exit(1)
K=sorted(T,key=lambda k:k.encode())
q=lambda x:'"'+x.replace('\\','\\\\').replace('"','\\"')+'"'
o='// Automatisch gemaakt uit tools/lang.txt met tools/lang.py. Verbeteringen horen in lang.txt.\n#pragma once\n#define LANG_N %d\nconst char* const LANG_NAME[LANG_COUNT]={%s};\nstatic const char* const LANG_KEY[LANG_N]={\n%s};\nstatic const char* const LANG_TXT[9][LANG_N]={\n'%(len(K),','.join(map(q,NAMES)),',\n'.join(map(q,K)))
o+=',\n'.join('{'+','.join(q(T[k][i]) for k in K)+'}' for i in range(9))+'};\n'
open(OUT+'lang.h','w',encoding='utf8',newline='\n').write(o)
# tekens per letterformaat: gebruik.json komt uit de schermcontrole; F18 krijgt altijd alles
WORD={8:'上午下凌晨晚零一二三四五六七八九十点分半整刻两',9:'午前後一二三四五六七八九十時分半ちょうど',10:'오전후한두세네다섯여섯일곱여덟아홉열하나시분반정각이십오사삼'}
p=os.path.join(HERE,'gebruik.json'); use=json.load(open(p,encoding='utf8')) if os.path.exists(p) else {}
SZ=[('F16',15,'Medium'),('F18',17,'Medium'),('F20',18,'Bold'),('F25',22,'Bold'),('M36',31,'Bold')]
o='// Automatisch gemaakt met tools/lang.py. Tekens: Noto Sans CJK (SIL Open Font License 1.1), ingepakt met zlib.\n#pragma once\n#include <stdint.h>\n#ifndef PROGMEM\n#define PROGMEM\n#endif\n'; tot=0; tab=[]
for li,fl in ((8,'SC'),(9,'JP'),(10,'KR')):
    allc={c for k in K for c in T[k][li-2] if ord(c)>0x2FFF}|set(c for n in NAMES[8:] for c in n)|set('年月日周月年월일')|set(WORD[li]); row=[]
    for fi,(n,px,w) in enumerate(SZ):
        ch=allc if n=='F18' else {c for c in use.get(f'{li}/{fi}','') if ord(c)>0x2FFF}
        f=ImageFont.truetype(CJKDIR+f'{fl}-{w}.otf',px); fk=ImageFont.truetype(CJKDIR+f'KR-{w}.otf',px); fs=ImageFont.truetype(CJKDIR+f'SC-{w}.otf',px); tb=b'';bm=b'';ch=sorted(ch)
        for c in ch:
            g=fk if '\uac00'<=c<='\ud7a3' else fs if c in '中文' and fl=='KR' else f
            adv=round(g.getlength(c));l,t,r,b=map(int,g.getbbox(c,anchor='ls')); r=max(r,l+1);b=max(b,t+1)
            im=Image.new('L',(r-l,b-t),0);ImageDraw.Draw(im).text((-l,-t),c,font=g,fill=255,anchor='ls'); im=im.point(lambda v:(v>>4)*17)
            tb+=struct.pack('>7i',ord(c),b-t,r-l,adv,-t,l,0);bm+=im.tobytes()
        raw=struct.pack('<II',len(ch),len(bm))+tb+bm; z=zlib.compress(raw,9); tot+=len(z); row.append((len(z),len(raw))); nm=f'cjk{li}_{fi}'
        o+=f'static const uint8_t {nm}[] PROGMEM={{\n'+',\n'.join(','.join(map(str,z[i:i+32])) for i in range(0,len(z),32))+'};\n'
        print(li,n,len(ch),'ruw',len(raw),'ingepakt',len(z))
    tab.append('{'+','.join(f'{{cjk{li}_{i},{a},{b}}}' for i,(a,b) in enumerate(row))+'}')
o+='struct CjkPak { const uint8_t* z; uint32_t n, raw; };\nstatic const CjkPak CJK_PAK[3][5]={'+',\n'.join(tab)+'};\n'
open(OUT+'cjk.h','w',encoding='utf8',newline='\n').write(o); print('totaal ingepakt',tot)
