# Maakt StickWatch/voice.h: losse woorden om de tijd mee uit te spreken, uit een vrije computerstem.
# Elk woord wordt uit een hele zin geknipt, zodat de toon klopt. Gebruik: python stem.py <map met stemmen> <nl-stem> <en-stem> [map voor luistervoorbeelden]
# Heeft een stembestand meer sprekers, zet dan het nummer erachter: a_nl_NL-mls.onnx#3
import sys,os,wave
import numpy as np
from piper_tts import PiperVoice
from piper_tts.config import SynthesisConfig
HERE=os.path.dirname(os.path.abspath(__file__)); OUT=os.path.join(HERE,'..','StickWatch','voice.h'); RATE=11025
NLN='een twee drie vier vijf zes zeven acht negen tien elf twaalf dertien veertien vijftien zestien zeventien achttien negentien'.split()
NLU=['eenentwintig','tweeëntwintig','drieëntwintig','vierentwintig','vijfentwintig','zesentwintig','zevenentwintig','achtentwintig','negenentwintig']; NLT=['eenentwintig','eenendertig','eenenveertig','eenenvijftig']
NLH=['één']+NLN[1:12]; NLM=['één']+NLN[1:]
ENN='one two three four five six seven eight nine ten eleven twelve thirteen fourteen fifteen sixteen seventeen eighteen nineteen'.split(); ENT=['twenty','thirty','forty','fifty']
MARK=set('ˈˌː')
def recipes(l):     # (zin, eerste woord, laatste woord + 1, deel)   deel: None, 'voor' of 'na' de tientallen
    if l=='nl': return [('Het is twee uur vijf.',0,2,None)]+[(f'Het is {h} uur vijf.',2,3,None) for h in NLH]+[('Het is zeven uur vijf.',3,4,None),('Het is zeven uur.',3,4,None)]+[(f'Het is zeven uur {m}.' if m!=NLM[0] else f'Het is zeven uur {m}, dank je.',4,5,None) for m in NLM]+[(f'Het is zeven uur {m}.',4,5,'voor') for m in NLU]+[(f'Het is zeven uur {m}.',4,5,'na') for m in NLT]+[('Het is kwart over zeven.',2,4,None),('Het is half zeven.',2,3,None),('Het is kwart voor zeven.',2,4,None)]
    return [('It is seven fifteen.',0,2,None)]+[(f'It is {h} fifteen.',2,3,None) for h in ENN[:12]]+[("It is seven o'clock.",3,4,None),('It is seven oh five.',3,4,None)]+[(f'It is seven {m}.',3,4,None) for m in ENN]+[(f'It is seven {t} five.',3,4,None) for t in ENT]+[(f'It is seven {t}.',3,4,None) for t in ENT]
def words(al):      # [(begin, eind, [(teken, begin, eind)])] per woord
    W=[];cur=[];p=0
    for a in al:
        n=int(a.num_samples)
        if a.phoneme in ('^','$','.',' ','?','!',','):
            if a.phoneme==' ' : p2=p+n//2
            else: p2=p if a.phoneme!='^' else p+n
            if cur: W.append([cur[0][1],p2 if a.phoneme==' ' else min(p+n//2,p+900),cur]); cur=[]
            start=p2 if a.phoneme==' ' else p+n-(700 if n>700 else n)
            p+=n; nxt=start; continue
        if not cur: cur=[(a.phoneme,nxt,p+n)]
        else: cur.append((a.phoneme,p,p+n))
        p+=n
    if cur: W.append([cur[0][1],p,cur])
    return W
def tens(ph):       # plek waar twintig/dertig/veertig/vijftig begint: na de laatste "ən" voor het eind van het woord
    q=[x for x in ph if x[0] not in MARK]
    for i in range(len(q)-4,0,-1):
        if q[i][0]=='ə' and q[i+1][0]=='n' and q[i+2][0] in 'tdfv': return q[i+2][1]
    raise SystemExit('geen splitsing in '+''.join(x[0] for x in ph))
def resample(x,a,b):
    n=len(x); m=int(round(n*b/a)); X=np.fft.rfft(x,2*n); k=int(len(X)*min(1,b/a)); Y=np.zeros(m+1,complex); Y[:min(k,m+1)]=X[:min(k,m+1)]; return np.fft.irfft(Y,2*m)[:m]*m/n
ST=[7,8,9,10,11,12,13,14,16,17,19,21,23,25,28,31,34,37,41,45,50,55,60,66,73,80,88,97,107,118,130,143,157,173,190,209,230,253,279,307,337,371,408,449,494,544,598,658,724,796,876,963,1060,1166,1282,1411,1552,1707,1878,2066,2272,2499,2749,3024,3327,3660,4026,4428,4871,5358,5894,6484,7132,7845,8630,9493,10442,11487,12635,13899,15289,16818,18500,20350,22385,24623,27086,29794,32767]; IX=[-1,-1,-1,-1,2,4,6,8]
def dec(st,c):
    s=ST[st[1]];d=s>>3
    if c&4:d+=s
    if c&2:d+=s>>1
    if c&1:d+=s>>2
    st[0]=max(-32768,min(32767,st[0]+(-d if c&8 else d))); st[1]=max(0,min(88,st[1]+IX[c&7])); return st[0]
def enc(x):
    st=[0,0];o=[]
    for v in x:
        s=ST[st[1]];d=int(v)-st[0];c=0
        if d<0:c=8;d=-d
        if d>=s:c|=4;d-=s
        if d>=s>>1:c|=2;d-=s>>1
        if d>=s>>2:c|=1
        dec(st,c);o.append(c)
    if len(o)&1:o.append(0)
    return bytes(o[i]|o[i+1]<<4 for i in range(0,len(o),2))
def decode(b):
    st=[0,0]; return np.array([dec(st,c) for y in b for c in (y&15,y>>4)],float)
def loud(x):        # voor het kleine luidsprekertje: lage tonen eruit, spraaktonen omhoog, zachte stukken harder en pieken begrensd
    n=len(x); X=np.fft.rfft(x,2*n); f=np.fft.rfftfreq(2*n,1/RATE); g=1/np.sqrt(1+(280/np.maximum(f,1))**6)*10**(5/20*np.exp(-(np.log2(np.maximum(f,1)/3000)/.9)**2)); y=np.fft.irfft(X*g,2*n)[:n]
    a=np.sqrt(np.convolve(y*y,np.hanning(RATE//40)/np.hanning(RATE//40).sum(),'same')+1e-9); top=np.percentile(a,95); y=y*np.clip((a/top+.03)**-.45,.8,2.6)
    y/=np.sqrt(np.percentile(y*y,80))+1e-9; return np.tanh(y*.62)
def build(path,l):
    path,_,sp=path.partition('#'); v=PiperVoice.load(path); cfg=SynthesisConfig(speaker_id=int(sp) if sp else None,length_scale=1.08,noise_scale=.333 if sp else .4,noise_w_scale=.2 if sp else .25,normalize_audio=False); cache={}; clips=[]
    pre='Goedemorgen, de zon schijnt vandaag, ' if sp else ''; k=len(pre.split())     # deze stem spreekt lange zinnen duidelijker uit
    for sent,a,b,part in recipes(l):
        if pre: sent=pre+'h'+sent[1:]; a+=k; b+=k
        if sent not in cache: ch=next(iter(v.synthesize(sent,cfg,include_alignments=True))); cache[sent]=(np.array(ch.audio_float_array,float),words(ch.phoneme_alignments),ch.sample_rate)
        x,W,sr=cache[sent]
        nw=len(sent.split()); assert len(W)==nw,(sent,len(W),[''.join(p[0] for p in w[2]) for w in W])
        s,e=W[a][0],W[b-1][1]
        if part: t=tens(W[a][2]); s,e=(s,t) if part=='voor' else (t,e)
        clips.append(resample(x[s:e],sr,RATE))
    clips=[loud(c) for c in clips]; pk=max(np.abs(c).max() for c in clips); return [c/pk*30000 for c in clips]
def seq(l,h,m):
    h=h%12 or 12
    if l=='nl':
        n=h%12+1
        if m==0: return [0,h,14]
        if m==15: return [0,47,14+h]
        if m==30: return [0,48,14+n]
        if m==45: return [0,49,14+n]
        if m<20: return [0,h,13,14+m]
        return [0,h,13]+([33+m%10] if m%10 else [])+[41+m//10]
    if m==0: return [0,h,13]
    if m<10: return [0,h,14,14+m]
    if m<20: return [0,h,14+m]
    return [0,h]+([32+m//10,14+m%10] if m%10 else [36+m//10])
XF=RATE//125            # 8 ms overvloeien; zelfde als voice.cpp
def join(parts):
    o=np.zeros(0)
    for p in parts:
        p=p.copy(); f=np.linspace(0,1,XF)
        if len(o): o[-XF:]=o[-XF:]*(1-f)+p[:XF]*f; o=np.concatenate([o,p[XF:]])
        else: p[:XF]*=f; o=p
    o[-XF:]*=np.linspace(1,0,XF); return o
def wav(p,x):
    with wave.open(p,'wb') as w: w.setnchannels(1);w.setsampwidth(2);w.setframerate(RATE);w.writeframes(np.clip(x,-32768,32767).astype('<i2').tobytes())
if __name__=='__main__':
    D=sys.argv[1]; T=[('nl',sys.argv[2]),('en',sys.argv[3])]; o='// Automatisch gemaakt met tools/stem.py. Losse woorden voor het voorlezen van de tijd (IMA ADPCM).\n#pragma once\n#include <stdint.h>\n#ifndef PROGMEM\n#define PROGMEM\n#endif\n#define VOX_RATE %d\n'%RATE; tot=0
    for l,name in T:
        if name=='-': continue
        E=[enc(c) for c in build(os.path.join(D,name),l)]; off=[0]
        for e in E: off.append(off[-1]+len(e))
        tot+=off[-1]; d=b''.join(E); print(l,name,'woorden',len(E),'seconden',round(off[-1]*2/RATE,1),'bytes',off[-1])
        o+=f'static const uint32_t VOX_{l.upper()}_OFF[{len(off)}]={{'+','.join(map(str,off))+'};\n'+f'static const uint8_t VOX_{l.upper()}[] PROGMEM={{\n'+',\n'.join(','.join(map(str,d[i:i+32])) for i in range(0,len(d),32))+'};\n'
        if len(sys.argv)>4:
            C=[decode(e) for e in E]
            for h,m in ((7,0),(7,15),(8,30),(22,45),(16,51),(13,7),(9,20),(12,38),(6,22),(1,1),(11,19),(17,59)): wav(os.path.join(sys.argv[4],f'{l}_{h:02d}{m:02d}.wav'),join([C[i] for i in seq(l,h,m)]))
    if len(sys.argv)<6: open(OUT,'w',newline='\n').write(o)     # een vijfde woord achter de opdracht: alleen voorbeelden maken
    print('totaal',tot)
