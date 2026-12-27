#include "sound.h"
#include <math.h>
#include <string.h>
// Elke noot is een paar zuivere tonen die elk in hun eigen tempo uitsterven. Zo klinkt een bel als een bel en hout als hout.
enum { V_BEL, V_HOUT, V_ZACHT, V_PIEP, V_POP };
struct Noot { uint16_t t, f; uint8_t v, vol; uint16_t len; };       // tijd ms, toonhoogte, klank, sterkte 0-100, lengte ms
static void noot(float* o,int max,const Noot& n){
  static const float P[4][4][3]={ {{1,1,1.0f},{2.0f,.45f,.75f},{2.99f,.28f,.45f},{5.4f,.14f,.22f}}, {{1,1,1.0f},{3.93f,.32f,.28f},{9.2f,.10f,.10f},{0,0,1}}, {{1,1,1},{2,.30f,1},{3,.10f,1},{1.006f,.6f,1}}, {{1,1,1},{3,.30f,1},{5,.14f,1},{0,0,1}} };
  int s0=n.t*(SND_RATE/1000),len=n.len*(SND_RATE/1000); float g=n.vol/100.f;
  if(n.v==V_POP){ float ph=0; for(int i=0;i<len&&s0+i<max;i++){ float x=(float)i/len,f=n.f*(1+1.1f*x); ph+=f/SND_RATE; float e=sinf((float)M_PI*powf(x,.35f)); o[s0+i]+=g*e*sinf(2*(float)M_PI*ph); } return; }
  for(int k=0;k<4;k++){ float fr=n.f*P[n.v][k][0],am=P[n.v][k][1]*g; if(am<=0||fr>SND_RATE*.45f) continue; float w=2*(float)M_PI*fr/SND_RATE,c=2*cosf(w),a=0,b=-sinf(w); float tau=n.v==V_BEL?len*.32f*P[n.v][k][2]:len*.24f*P[n.v][k][2],e=1,de=expf(-1/tau);
    for(int i=0;i<len&&s0+i<max;i++){ float y=c*a-b; b=a; a=y; float env; if(n.v<=V_HOUT){ env=e; e*=de; if(i<48) env*=i/48.f; } else if(n.v==V_ZACHT){ float x=(float)i/len; env=x<.35f?x/.35f:1-(x-.35f)/.65f; } else { env=i<96?i/96.f:len-i<240?(len-i)/240.f:1; } if(len-i<120) env*=(len-i)/120.f; o[s0+i]+=am*env*y; } } }
static const Noot BEL[]={{0,1047,V_BEL,60,1500},{180,1319,V_BEL,60,1500},{360,1568,V_BEL,64,1600},{540,2093,V_BEL,72,2000},{1500,1760,V_BEL,60,1500},{1680,1568,V_BEL,60,1500},{1860,1319,V_BEL,64,2000}};
static const Noot MAR[]={{0,784,V_HOUT,80,420},{150,1047,V_HOUT,80,420},{300,1319,V_HOUT,85,420},{450,1047,V_HOUT,75,420},{600,1568,V_HOUT,95,600},{1050,1319,V_HOUT,80,420},{1200,1568,V_HOUT,90,700},{1800,880,V_HOUT,80,420},{1950,1175,V_HOUT,80,420},{2100,1397,V_HOUT,85,420},{2250,1175,V_HOUT,75,420},{2400,1760,V_HOUT,95,600},{2850,1568,V_HOUT,85,900}};
static const Noot ZON[]={{0,523,V_ZACHT,40,2000},{300,784,V_ZACHT,42,2000},{700,1047,V_ZACHT,46,2200},{1300,1319,V_ZACHT,46,2200},{1900,1568,V_ZACHT,44,2000},{1500,2093,V_BEL,18,1600},{2100,2637,V_BEL,16,1500},{2600,3136,V_BEL,14,1300}};
static const Noot DIG[]={{0,2093,V_PIEP,60,70},{110,2093,V_PIEP,60,70},{220,2093,V_PIEP,60,70},{330,2637,V_PIEP,66,130},{1000,2093,V_PIEP,60,70},{1110,2093,V_PIEP,60,70},{1220,2093,V_PIEP,60,70},{1330,2637,V_PIEP,66,130}};
static const Noot TAG_[]={{0,1568,V_HOUT,90,260},{140,1568,V_HOUT,90,260},{420,2093,V_BEL,80,800}};
static const Noot OK_[]={{0,1319,V_BEL,60,500},{110,1976,V_BEL,70,800}};
static const Noot FOUT[]={{0,784,V_HOUT,95,260},{160,523,V_HOUT,95,420}};
static const Noot TIK[]={{0,2400,V_HOUT,75,28}};
static const Noot BLUB[]={{0,620,V_POP,80,55}};
static const Noot KLIK[]={{0,3200,V_HOUT,60,12},{26,2100,V_HOUT,55,16}};
struct Lijst { const Noot* n; uint8_t c; uint16_t ms; };
#define LL(a,ms) {a,sizeof(a)/sizeof(a[0]),ms}
static const Lijst LST[SND_COUNT]={LL(BEL,3900),LL(MAR,3800),LL(ZON,4000),LL(DIG,2000),{nullptr,0,1500},LL(TAG_,1250),LL(OK_,950),LL(FOUT,600),LL(TIK,32),LL(BLUB,60),LL(KLIK,46)};
int sndRender(uint8_t id,int16_t* out){
  if(id>=SND_COUNT) return 0; int n=LST[id].ms*(SND_RATE/1000); if(n>SND_MAX) n=SND_MAX;
  float* w=sndWork(n); if(!w) return 0; memset(w,0,n*sizeof(float));
  if(id==SND_DEAUTH){ float ph=0; for(int i=0;i<n;i++){ float t=(float)i/SND_RATE,x=fmodf(t,.5f)/.5f,f=1100+1500*(x<.5f?x*2:2-x*2); ph+=f/SND_RATE; ph-=(int)ph; float s=sinf(2*(float)M_PI*ph)+.35f*sinf(6*(float)M_PI*ph)+.15f*sinf(10*(float)M_PI*ph),e=1; int d=i<n-i?i:n-i; if(d<240) e=d/240.f; w[i]=s*e; } }
  else for(int k=0;k<LST[id].c;k++) noot(w,n,LST[id].n[k]);
  float pk=.001f; for(int i=0;i<n;i++){ float a=fabsf(w[i]); if(a>pk) pk=a; } float g=27000/pk; for(int i=0;i<n;i++) out[i]=(int16_t)(w[i]*g); return n; }
