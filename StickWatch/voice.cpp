#include "sayseq.h"
#include "voice.h"
#include <string.h>
static const int16_t ST[89]={7,8,9,10,11,12,13,14,16,17,19,21,23,25,28,31,34,37,41,45,50,55,60,66,73,80,88,97,107,118,130,143,157,173,190,209,230,253,279,307,337,371,408,449,494,544,598,658,724,796,876,963,1060,1166,1282,1411,1552,1707,1878,2066,2272,2499,2749,3024,3327,3660,4026,4428,4871,5358,5894,6484,7132,7845,8630,9493,10442,11487,12635,13899,15289,16818,18500,20350,22385,24623,27086,29794,32767};
static const int8_t IX[8]={-1,-1,-1,-1,2,4,6,8};
int sayRate(){ return VOX_RATE; }
// Volgorde van de woorden; de nummers horen bij recipes() in tools/stem.py.
int saySeq(bool nl,int h,int m,uint8_t* o){
  int n=0; h%=12; if(!h) h=12; o[n++]=0;
  if(nl){ int nx=h%12+1; if(m==0){ o[n++]=h; o[n++]=14; } else if(m==15){ o[n++]=47; o[n++]=14+h; } else if(m==30){ o[n++]=48; o[n++]=14+nx; } else if(m==45){ o[n++]=49; o[n++]=14+nx; }
    else { o[n++]=h; o[n++]=13; if(m<20) o[n++]=14+m; else { if(m%10) o[n++]=33+m%10; o[n++]=41+m/10; } } return n; }
  o[n++]=h; if(m==0) o[n++]=13; else if(m<10){ o[n++]=14; o[n++]=14+m; } else if(m<20) o[n++]=14+m; else if(m%10){ o[n++]=32+m/10; o[n++]=14+m%10; } else o[n++]=36+m/10; return n; }
int sayRender(bool nl,int h,int m,int16_t* out,int max){
  uint8_t q[6]; int c=saySeq(nl,h,m,q),k=0; const int XF=VOX_RATE/125; const uint32_t* off=nl?VOX_NL_OFF:VOX_EN_OFF; const uint8_t* d=nl?VOX_NL:VOX_EN;
  for(int w=0;w<c;w++){ int p=0,ix=0; uint32_t a=off[q[w]],b=off[q[w]+1]; int len=(b-a)*2; if(k>XF) k-=XF; if(k+len>max) return 0;
    for(int i=0;i<len;i++){ uint8_t y=d[a+i/2],v=i&1?y>>4:y&15; int s=ST[ix],e=s>>3; if(v&4) e+=s; if(v&2) e+=s>>1; if(v&1) e+=s>>2; p+=v&8?-e:e; if(p>32767) p=32767; if(p<-32768) p=-32768; ix+=IX[v&7]; if(ix<0) ix=0; if(ix>88) ix=88;
      if(i<XF) out[k+i]=(w?out[k+i]*(XF-i)/XF:0)+p*i/XF; else out[k+i]=p; } k+=len; }
  for(int i=0;i<XF&&i<k;i++) out[k-1-i]=out[k-1-i]*i/XF; return k; }
