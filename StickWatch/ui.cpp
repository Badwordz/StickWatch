#include "ui.h"
#include "fonts.h"
#include "nixie.h"
#include "fonts2.h"
#include "lang.h"
#include "cjk.h"
#include <stdlib.h>
#include <math.h>
#include <string.h>
#include <stdio.h>

static constexpr uint32_t INK=0x14161A, FG=0xF4F1EA, MUT=0xA9B1B8, BG=0x0B0D10, 
  CRED=0xFF6B4A, OK=0x7FE0B0, DIM=0x4A525A, LINE=0x2A2F35;
// Kleurenthema's: achtergrond, tekst, gedempt, accent 1 en 2, twee vlakken met tekstkleur, analoge plaat, en de vijf menukleuren.
struct Theme { const char *nl,*en; uint32_t bg,fg,mut,a1,a2,pa,ia,pb,ib,dial,m[5]; };
static const Theme THEMES[THEME_COUNT]={
 {"Origineel","Original",0x101214,0xF4F1EA,0xA9B1B8,0xFF6B4A,0xF2C230,0xF2C230,0x14161A,0xB5330F,0xFFF3D6,0x17395C,{0x7CC4F2,0xBDA9F5,0xF5A9C4,0xF2C230,0xC9D3D6}},
 {"Neon","Neon",0x0B0620,0xF3EDFF,0xA79BD0,0xFF3D9A,0x2BE4FF,0x2BE4FF,0x0B0620,0xE0187C,0xFFFFFF,0x1D0E4A,{0x2BE4FF,0xB18CFF,0xFF7AB8,0xF6F36B,0xCFC6F2}},
 {"Zee","Ocean",0x04161F,0xE9F8FA,0x86AEB8,0x35D6C4,0x7FD4FF,0x7FE3E0,0x04222B,0x0A5B7D,0xE9F8FA,0x07405A,{0x7FD4FF,0x8FB8FF,0x7FE3D0,0xCDEB9A,0xBCD6DC}},
 {"Bos","Forest",0x0D150F,0xF1F3E4,0x9DAE98,0xA4D65E,0xE9C46A,0xCFE39B,0x15210F,0x2F6A3D,0xF1F3E4,0x1C4029,{0xA8D8B0,0xCBD98A,0xE8B48A,0xE9C46A,0xCAD2C0}},
 {"Vuur","Fire",0x150805,0xFFF1E3,0xBF9C8B,0xFF7A1A,0xFFC93C,0xFFC93C,0x220C04,0xC22F0B,0xFFF1E3,0x56170A,{0xFFB36B,0xFF9A8A,0xFF8FA3,0xFFC93C,0xDCC9BE}},
 {"Papier","Paper",0xF1EDE2,0x1A1C1E,0x676B6C,0xCF2E3A,0x1F5FBF,0xFFFFFF,0x1A1C1E,0xCF2E3A,0xFFFFFF,0xE4DECB,{0x9CC7EE,0xC5B6F0,0xF2AFC6,0xF0C94A,0xCFD3D2}},
 {"Nachtrood","Night red",0x000000,0xFF4A3A,0x9C2A20,0xFF4A3A,0xC2362A,0x8E1D14,0x000000,0x1C0504,0xFF4A3A,0x1A0403,{0xB8352A,0xB8352A,0xB8352A,0xB8352A,0xB8352A}},
 {"Zwart-wit","Mono",0x000000,0xFFFFFF,0x9B9B9B,0xFFFFFF,0xBDBDBD,0xFFFFFF,0x000000,0x262626,0xFFFFFF,0x141414,{0xE8E8E8,0xD6D6D6,0xC4C4C4,0xF4F4F4,0xCCCCCC}}};
static const Theme* th=&THEMES[0]; static uint8_t zf=0;
#define CBLU (th->m[0])
#define LIL (th->m[1])
#define PNK (th->m[2])
#define YEL (th->m[3])
#define GRY (th->m[4])
const char* themeName(int i){ return TR(THEMES[i%THEME_COUNT].nl,THEMES[i%THEME_COUNT].en); }
static uint32_t mix(uint32_t a,uint32_t b,int p){ uint32_t o=0; for(int k=0;k<24;k+=8) o|=(uint32_t)((((a>>k)&255)*(100-p)+((b>>k)&255)*p)/100)<<k; return o; }
enum Ico { I_WIFI, I_SHIELD, I_BARS, I_BT, I_TAG, I_REMOTE, I_EAR, I_MIC, I_SHOE, I_SW, I_TIMER, I_BAT, I_SET, I_POWER, I_VP, I_VM, I_MUTE, I_BRON, I_LEER, I_HOME, I_BACK, I_OK, I_PLAY, I_LEFT, I_UP, I_DOWN, I_RIGHT, I_GTV, I_WEER, I_MUZIEK, I_LAMP, I_TEL, I_VORIG, I_VOLG, I_CAM, I_ZOEK };

uint8_t gLang=0;
const char* fontName(int i){ return Pick{ZNAME[0],ZNAME[1]}[i%ZCOUNT]; }
int fontCount(){ return ZCOUNT; }
const char* faceName(int i){ static const char* const n[2][FACE_COUNT]={{"Rev counter","Block","Analog","Nixie","Horizon","Digital","Rings","Sunset","Words"},{"Toeren","Blok","Analoog","Nixie","Horizon","Digitaal","Ringen","Zonsondergang","Woorden"}}; return Pick{n[0],n[1]}[i%FACE_COUNT]; }
static const char* const MENU_T[2][MENU_COUNT]={{"Weather","Music","Phone","Find phone","Flashlight","Wi-Fi scan","Wi-Fi guard","Channels","BT scan","Trackers","Google TV","Infrared","Sound","Memo","Steps","Stopwatch","Timer","Battery","Settings"},{"Weer","Muziek","Telefoon","Zoek telefoon","Zaklamp","Wifi-scan","Wifi-wacht","Kanalen","BT-scan","Trackers","Google TV","Infrarood","Geluid","Memo","Stappen","Stopwatch","Timer","Batterij","Instellingen"}};
static const char* const SET_T[2][SET_COUNT]={{"Theme","Digits","Background","Motion","Red at night","Brightness","Screen off after","Raise to wake","Rotate screen","Sound","Alarm","Trackers","Time sync","Night mode","TV brand","Clock","Language","Pair Wi-Fi","Alarm tone","Button sound","Menu items"},{"Thema","Cijfers","Achtergrond","Beweging","Nachtrood","Licht","Scherm uit na","Pols optillen","Scherm draaien","Geluid","Wekker","Trackers","Tijd sync","Nachtrust","Tv-merk","Klok","Taal","Wifi koppelen","Wekkertoon","Knopgeluid","Menu kiezen"}};
#define MENU_NAMES (Pick{MENU_T[0],MENU_T[1]})
#define SET_NAMES (Pick{SET_T[0],SET_T[1]})
static const uint8_t MENU_COL[MENU_COUNT]={0,2,2,2,3,0,0,0,1,1,2,2,2,2,3,3,3,4,4};
static const uint8_t MENU_ICO[MENU_COUNT]={I_WEER,I_MUZIEK,I_TEL,I_ZOEK,I_LAMP,I_WIFI,I_SHIELD,I_BARS,I_BT,I_TAG,I_GTV,I_REMOTE,I_EAR,I_MIC,I_SHOE,I_SW,I_TIMER,I_BAT,I_SET};
static const char* const DAY_T[2][7]={{"Sun","Mon","Tue","Wed","Thu","Fri","Sat"},{"zo","ma","di","wo","do","vr","za"}};
#define DAY (Pick{DAY_T[0],DAY_T[1]})
static const char* const MON_T[2][12]={{"Jan","Feb","Mar","Apr","May","Jun","Jul","Aug","Sep","Oct","Nov","Dec"},{"jan","feb","mrt","apr","mei","jun","jul","aug","sep","okt","nov","dec"}};
#define MON (Pick{MON_T[0],MON_T[1]})

struct Fnt { lgfx::VLWfont f; lgfx::PointerWrapper w; };
#define FONTS(X) X(F16) X(F18) X(F20) X(F25) X(D23) X(M36) X(D56) X(D66) X(IC20) X(IC28) X(IC25) X(IC70)
#define X(n) static Fnt n;
FONTS(X)
ZFONTS(X)
#undef X
#define X(n) &n,
static Fnt* const ZF[]={ ZFONTS(X) };
#undef X
static Fnt& Zs(){ return *ZF[zf*4]; }
static Fnt& Zm(){ return *ZF[zf*4+1]; }
static Fnt& Zx(){ return *ZF[zf*4+2]; }
static Fnt& Zb(){ return *ZF[zf*4+3]; }
// Chinees, Japans en Koreaans: de tekens staan ingepakt in het geheugen en worden alleen voor de gekozen taal uitgepakt en achter de Latijnse letters gezet.
#ifdef HOST_TEST
  static void* big(size_t n){ return malloc(n); }
  bool unz(uint8_t* o,uint32_t no,const uint8_t* i,uint32_t ni);
#else
  #include <rom/miniz.h>
  static void* big(size_t n){ return heap_caps_malloc(n,MALLOC_CAP_SPIRAM); }
  static bool unz(uint8_t* o,uint32_t no,const uint8_t* i,uint32_t ni){ auto* d=(tinfl_decompressor*)malloc(sizeof(tinfl_decompressor)); if(!d) return false; tinfl_init(d); size_t a=ni,b=no; int st=tinfl_decompress(d,i,&a,o,o,&b,TINFL_FLAG_PARSE_ZLIB_HEADER|TINFL_FLAG_USING_NON_WRAPPING_OUTPUT_BUF); free(d); return st==TINFL_STATUS_DONE&&b==no; }
#endif
static const uint8_t *M36_data,*F25_data,*IC28_data,*IC70_data;   // staan ingepakt in fonts.h
static uint8_t* pak[5]; static uint32_t be32(const uint8_t* p){ return (uint32_t)p[0]<<24|p[1]<<16|p[2]<<8|p[3]; }
void uiLang(){ static uint8_t now=255; if(now==gLang) return; now=gLang; Fnt* const f[5]={&F16,&F18,&F20,&F25,&M36}; const uint8_t* const d[5]={F16_data,F18_data,F20_data,F25_data,M36_data}; const uint32_t n[5]={F16_LEN,F18_LEN,F20_LEN,F25_LEN,M36_LEN};
  for(int k=0;k<5;k++){ const uint8_t* use=d[k]; uint32_t len=n[k]; uint8_t* np=nullptr;
    if(CJK){ const CjkPak& p=CJK_PAK[gLang-L_ZH][k]; uint8_t* t=(uint8_t*)big(p.raw); if(t&&unz(t,p.raw,p.z,p.n)){ uint32_t cn=*(uint32_t*)t,cb=*(uint32_t*)(t+4),ln=be32(d[k]),lt=ln*28,lb=n[k]-24-lt; len=n[k]+cn*28+cb; np=(uint8_t*)big(len); if(np){ memcpy(np,d[k],24); uint32_t c=ln+cn; np[0]=0; np[1]=0; np[2]=c>>8; np[3]=c; uint8_t* o=np+24; memcpy(o,d[k]+24,lt); o+=lt; memcpy(o,t+8,cn*28); o+=cn*28; memcpy(o,d[k]+24+lt,lb); o+=lb; memcpy(o,t+8+cn*28,cb); use=np; } else len=n[k]; } free(t); }
    f[k]->f.unloadFont(); f[k]->w.set(use,len); f[k]->f.loadFont(&f[k]->w); if(pak[k]) free(pak[k]); pak[k]=np; } }
const char* trx(const char* en){ int a=0,b=LANG_N-1; while(a<=b){ int m=(a+b)/2,q=strcmp(en,LANG_KEY[m]); if(!q) return LANG_TXT[gLang-L_DE][m]; if(q<0) b=m-1; else a=m+1; } return en; }
void uiInit() {
#define Z(n) { uint8_t* p=(uint8_t*)big(n##_LEN); if(p&&unz(p,n##_LEN,n##_zip,sizeof n##_zip)) n##_data=p; }
  Z(M36) Z(F25) Z(IC28) Z(IC70)
#undef Z
#define X(n) n.w.set(n##_data,n##_LEN); n.f.loadFont(&n.w);
  FONTS(X)
#undef X
#define X(n) n.w.set(n##_data,sizeof(n##_data)); n.f.loadFont(&n.w);
  ZFONTS(X)
#undef X
  uiLang();
}
enum Al { L, C_, R_ };
static uint32_t K(Cv& c,uint32_t v){ return c.color888(v>>16,v>>8&255,v&255); }
static bool has(const Fnt& f,const char* s){ uint16_t g; while(*s){ uint8_t a=*s; uint32_t u=a; int n=1; if(a>=0xE0&&s[1]&&s[2]){ u=(a&15)<<12|(s[1]&63)<<6|(s[2]&63); n=3; } else if(a>=0xC0&&s[1]){ u=(a&31)<<6|(s[1]&63); n=2; } if(u>0x7F&&!f.f.getUnicodeIndex(u,&g)) return false; s+=n; } return true; }
void uiClean(char* s){ char* o=s; uint16_t g; while(*s){ uint8_t a=*s; int n=a>=0xE0&&s[1]&&s[2]?3:a>=0xC0&&s[1]?2:1; uint32_t u=n==3?(a&15)<<12|(s[1]&63)<<6|(s[2]&63):n==2?(a&31)<<6|(s[1]&63):a; if(u==0x2019||u==0x2018){ *o++='\''; } else if(u<0x7F?u>=0x20:F18.f.getUnicodeIndex(u,&g)) for(int i=0;i<n;i++) *o++=s[i]; s+=n; } *o=0; }
static Fnt& low(Fnt& f){ return &f==&M36?F25:&f==&F25?F20:&f==&F20?F18:F16; }
static bool txt(const Fnt& f){ return &f==&F16||&f==&F18||&f==&F20||&f==&F25||&f==&M36; }
static Fnt& ok(const char* s,Fnt& f0){ Fnt* f=&f0; if(gLang>L_NL&&txt(*f)) while(f!=&F18&&!has(*f,s)){ if(f==&F16){ f=&F18; break; } f=&low(*f); } return *f; }   // F18 heeft altijd alle tekens
#ifdef HOST_TEST
void probe(const char* s,int f,int x0,int x1,int y,int h); static int fid(const Fnt& f){ return &f==&F16?0:&f==&F18?1:&f==&F20?2:&f==&F25?3:&f==&M36?4:9; }
#endif
static int T(Cv& c,int x,int y,const char* s,Fnt& f0,uint32_t col=FG,Al a=L) {
  Fnt* f=&ok(s,f0); c.setFont(&f->f); int w=c.textWidth(s); if(gLang>L_NL&&txt(*f)) while(f!=&F16&&(a==L?x+w>239:a==R_?x-w<37&&x>150:w>204)&&has(low(*f),s)){ f=&low(*f); c.setFont(&f->f); w=c.textWidth(s); }
#ifdef HOST_TEST
  probe(s,fid(f0),a==L?x:a==R_?x-w:x-w/2,a==L?x+w:a==R_?x:x+w/2,y,fid(*f));
#endif
  c.setTextColor(K(c,col)); c.setTextDatum(a==L?lgfx::baseline_left:a==C_?lgfx::baseline_center:lgfx::baseline_right); c.drawString(s,x,y); return w;
}
static int W(Cv& c,const char* s,Fnt& f){ c.setFont(&ok(s,f).f); return c.textWidth(s); }
// Kort een tekst in tot hij past.
static void TF(Cv& c,int x,int y,const char* s,Fnt& f,uint32_t col,int maxW,Al a=L) {
  char b[96]; strncpy(b,s,95); b[95]=0;
  if (W(c,b,f)>maxW) { int n=strlen(b);
    while(n>1){ do{ n--; }while(n>0 && (b[n]&0xC0)==0x80); b[n]=0; char t[104]; snprintf(t,104,"%s…",b); if(W(c,t,f)<=maxW){ T(c,x,y,t,f,col,a); return; } } }
  T(c,x,y,b,f,col,a);
}
static void R(Cv& c,int x,int y,int w,int h,uint32_t v){ if(w>0&&h>0) c.fillRect(x,y,w,h,K(c,v)); }
static void I(Cv& c,int x,int y,Ico i,Fnt& f,uint32_t col){ char s[2]={(char)(65+i),0}; c.setFont(&f.f); c.setTextColor(K(c,col)); c.setTextDatum(lgfx::top_left); c.drawString(s,x,y); }
static void bar(Cv& c,int x,int y,int w,int h,float p,uint32_t col){ if(p<0)p=0; if(p>1)p=1; R(c,x,y,w,h,LINE); R(c,x,y,(int)(w*p+.5f),h,col); }
static void seg(Cv& c,float x0,float y0,float x1,float y1,float r,uint32_t col){ c.drawWideLine(x0,y0,x1,y1,r,K(c,col)); }
static void thou(char* b,uint32_t v){ if(v>=1000) sprintf(b,TR("%u.%03u","%u,%03u"),(unsigned)(v/1000),(unsigned)(v%1000)); else sprintf(b,"%u",(unsigned)v); }
static int H12(const Ui& u,int h){ return u.h12?(h+11)%12+1:h; }
static void hhmm(char* h,char* m,const Ui& u){ if(u.timeOk){ sprintf(h,u.h12?"%d":"%02d",H12(u,u.now.tm_hour)); sprintf(m,"%02d",u.now.tm_min);} else { strcpy(h,"--"); strcpy(m,"--"); } }
static void date(char* b,const Ui& u){ if(!u.timeOk) strcpy(b,TR("geen tijd","no time")); else if(gLang==L_KO) sprintf(b,"%d월 %d일 %s",u.now.tm_mon+1,u.now.tm_mday,DAY[u.now.tm_wday%7]); else if(CJK) sprintf(b,"%d月%d日 %s",u.now.tm_mon+1,u.now.tm_mday,DAY[u.now.tm_wday%7]); else sprintf(b,"%s %d %s",DAY[u.now.tm_wday%7],u.now.tm_mday,MON[u.now.tm_mon%12]); }
static void day1(char* o,int mon0){ const char* d=DAY[(mon0+1)%7]; if(gLang==L_ZH) d+=3; int n=(uint8_t)d[0]<0x80?1:(uint8_t)d[0]<0xE0?2:3; memcpy(o,d,n); o[n]=0; if(n==1&&o[0]>='a') o[0]-=32; else if(n==2&&(uint8_t)o[0]==0xC3&&(uint8_t)o[1]>=0xA0) o[1]-=32; else if(n==2&&(uint8_t)o[0]==0xC5) o[1]-=1; }   // eerste letter van de dag, als hoofdletter
static void rail(Cv& c,const Ui& u,Ico i,uint32_t col){ char h[4],m[4]; hhmm(h,m,u); c.fillScreen(K(c,BG)); R(c,0,0,36,135,col); I(c,4,7,i,IC28,INK); T(c,18,106,h,D23,INK,C_); T(c,18,127,m,D23,INK,C_); }
static void sig(Cv& c,int x,int y,int rssi){ int n=rssi>-55?4:rssi>-67?3:rssi>-78?2:1; for(int j=0;j<4;j++){ int h=6+j*5; R(c,x+(int)(j*6.5f),y-h,5,h,j<n?FG:DIM);} }
static void batTxt(char* b,const Ui& u){ sprintf(b,"%u%%",u.bat); }
static uint32_t batCol(const Ui& u,uint32_t n){ return th==&THEMES[THEME_RED]?n:u.charging?OK:u.bat<=15?CRED:n; }

const char* bgName(int i){ static const char* const n[2][BG_COUNT]={{"Off","Stars","Waves","Snow","Code rain","Aurora"},{"Uit","Sterren","Golven","Sneeuw","Coderegen","Noorderlicht"}}; return Pick{n[0],n[1]}[i%BG_COUNT]; }
static void wxIcon(Cv& c,float x,float y,float s,uint8_t code,bool day,uint32_t ms,uint32_t bg); static int Tdeg(Cv& c,int x,int y,int v,Fnt& f,uint32_t col,Al a=L);
static bool bgFace(uint8_t f){ return f==FACE_TOEREN||f==FACE_DIGI||f==FACE_RINGEN||f==FACE_WOORD; }
bool uiAnimated(const Ui& u){ return u.face==FACE_HORIZON||u.face==FACE_RETRO||(u.bg&&bgFace(u.face)); }
static uint32_t rnd(uint32_t x){ x^=x>>15; x*=0x2C1B3C6Du; x^=x>>12; x*=0x297A2D39u; return x^(x>>15); }
// Bewegende achtergrond in de kleuren van het thema. Alles volgt uit u.ms, er wordt niets onthouden.
static void backdrop(Cv& c,const Ui& u){
  c.fillScreen(K(c,th->bg)); float t=u.ms/1000.f;
  switch(u.bg){
    case BG_STERREN: for(int i=0;i<46;i++){ uint32_t q=rnd(i*77+5); int d=i%3; float x=fmodf((q%2600)/10.f+260-fmodf(t*(6+d*9),260),260)-10; int y=(q>>12)%135; uint32_t k=K(c,mix(th->bg,i%7?th->fg:th->a2,24+d*17)); if(d==2) c.fillRect((int)x,y,2,2,k); else c.drawPixel((int)x,y,k); } break;
    case BG_GOLVEN: for(int w=0;w<3;w++){ uint32_t k=K(c,mix(th->bg,w==1?th->a2:th->a1,10+w*7)); for(int x=0;x<240;x+=2){ int y=(int)(62+w*25+sinf(x*.026f+t*(.9f+w*.35f)+w*2)*9+sinf(x*.011f-t*.6f+w)*7); c.fillRect(x,y,2,135-y,k); } } break;
    case BG_SNEEUW: for(int i=0;i<42;i++){ uint32_t q=rnd(i*131+9); int d=i%3; float y=fmodf((q>>8)%150+t*(12+d*9),150)-8,x=q%240+sinf(t*(.7f+d*.2f)+i)*6; uint32_t k=K(c,mix(th->bg,th->fg,20+d*14)); if(d) c.fillSmoothCircle((int)x,(int)y,d,k); else c.fillRect((int)x,(int)y,2,2,k); } break;
    case BG_CODE: for(int i=0;i<24;i++){ uint32_t q=rnd(i*53+3); float v=24+q%34; int len=6+(q>>9)%6,span=135+len*8,head=(int)fmodf((q>>14)%span+t*v,span)/8; for(int j=0;j<len;j++){ int row=head-j; if(row<0||row>16) continue; uint32_t g=rnd(i*97+row*31+(j?0:(uint32_t)(t*6))); uint32_t k=K(c,mix(th->bg,j?th->a1:th->fg,j?28*(len-j)/len:30)); int x=i*10+2,y=row*8; for(int b=0;b<6;b++) if(g>>b&1||b==(int)(g>>8)%6) c.fillRect(x+(b&1)*3,y+(b>>1)*2,2,2,k); } } break;
    case BG_LICHT: for(int x=0;x<240;x+=3){ float a=sinf(x*.021f+t*.5f)+sinf(x*.047f-t*.8f)*.6f,g=.55f+.45f*sinf(x*.06f+t*1.1f+a); int top=(int)(34+a*14),hh=58+(int)(a*10); uint32_t col=mix(th->a1,th->m[1],(int)(50+45*sinf(x*.015f+t*.4f))); for(int j=0;j<hh;j+=4){ float f=j<10?j/10.f:1-(j-10)/(float)hh; int y=top+hh-10-j; if(y>-4) c.fillRect(x,y,3,4,K(c,mix(th->bg,col,(int)(34*f*g)))); } } break;
  }
}
static void toeren(Cv& c,const Ui& u){
  backdrop(c,u); const float cx=64,cy=70,r=60; int s=u.now.tm_sec; char b[96],h[4],m[4]; uint32_t track=mix(th->bg,th->fg,14);
  for(int i=0;i<=40;i++){ float v=i*1.5f,a=(-135+v*4.5f)*(float)M_PI/180; bool on=v<=s; uint32_t col=v>=50?(on?th->a1:mix(th->bg,th->a1,50)):(on?th->fg:mix(th->bg,th->fg,22)); float r1=r-(i%5==0?14:9);
    seg(c,cx+sinf(a)*r1,cy-cosf(a)*r1,cx+sinf(a)*(r-1),cy-cosf(a)*(r-1),1.3f,col); }
  sprintf(b,"%02d",s); T(c,cx,70+ZH[zf][0]/2-(zf?3:1),b,Zs(),th->a1,C_); T(c,cx,121,TR("sec","sec"),F18,th->mut,C_);
  hhmm(h,m,u); sprintf(b,"%s:%s",h,m); T(c,233,34+(ZH[zf][0]+1)/2,b,Zs(),th->fg,R_); date(b,u); T(c,233,78,b,F20,th->mut,R_);
  T(c,136,98,u.charging?TR("Laden","Charging"):TR("Accu","Battery"),F18,th->mut); batTxt(b,u); T(c,233,98,b,F20,batCol(u,th->fg),R_); R(c,136,102,97,4,track); R(c,136,102,97*u.bat/100,4,batCol(u,th->fg));
  thou(b,u.steps); if(W(c,TR("Stappen","Steps"),F18)+W(c,b,F20)<95) T(c,136,122,TR("Stappen","Steps"),F18,th->mut); else I(c,136,105,I_SHOE,IC20,th->mut); T(c,233,122,b,F20,th->fg,R_); R(c,136,126,97,4,track); float p=u.goal?(float)u.steps/u.goal:0; R(c,136,126,(int)(97*(p>1?1:p)),4,th->a1);
}
static void blok(Cv& c,const Ui& u){ char h[4],m[4],b[96]; hhmm(h,m,u); int y=54+(ZH[zf][3]+1)/2; R(c,0,0,120,135,th->pa); R(c,120,0,120,135,th->pb); T(c,60,y,h,Zb(),th->ia,C_); T(c,180,y,m,Zb(),th->ib,C_); date(b,u); T(c,10,127,b,F20,th->ia); batTxt(b,u); T(c,230,127,b,F20,th->ib,R_); }
static void analoog(Cv& c,const Ui& u){
  c.fillScreen(K(c,th->dial)); const float cx=120,cy=67.5f; char b[96]; uint32_t fine=mix(th->dial,th->fg,50),lab=mix(th->a2,th->fg,10);
  for(int i=0;i<60;i++){ if(i<2||(i>28&&i<32)||i==59||i==15||i==45) continue; float a=i*6*(float)M_PI/180,dx=sinf(a),dy=-cosf(a);
    float k=fminf(fabsf(dx)>1e-4f?116/fabsf(dx):1e9f,fabsf(dy)>1e-4f?63/fabsf(dy):1e9f),l=i%5==0?13:5;
    seg(c,cx+dx*k,cy+dy*k,cx+dx*(k-l),cy+dy*(k-l),i%5==0?1.4f:.55f,i%5==0?th->fg:fine); }
  T(c,120,22,"12",F25,th->fg,C_); T(c,120,130,"6",F25,th->fg,C_); T(c,6,76,"9",F25,th->fg); T(c,234,76,"3",F25,th->fg,R_);
  if(u.timeOk){ sprintf(b,"%s %d",DAY[u.now.tm_wday%7],u.now.tm_mday); T(c,62,74,b,F20,lab,C_); T(c,182,74,MON[u.now.tm_mon%12],F20,lab,C_); }
  auto hand=[&](float deg,float l,float w,uint32_t col,float bk){ float a=deg*(float)M_PI/180; seg(c,cx-sinf(a)*bk,cy+cosf(a)*bk,cx+sinf(a)*l,cy-cosf(a)*l,w,col); };
  hand((u.now.tm_hour%12+u.now.tm_min/60.f)*30,34,4,th->fg,9); hand(u.now.tm_min*6+u.now.tm_sec*.1f,54,2.5f,th->fg,9); hand(u.now.tm_sec*6,58,1,th->a1,15); c.fillSmoothCircle(120,67,6,K(c,th->a1));
}
// Grote tijd met weekbalk; bij het segmentlettertype zie je de uitgeschakelde segmenten, net als op een echt lcd.
static void digi(Cv& c,const Ui& u){ backdrop(c,u); char b[96],h[4],m[4];
  int wd=(u.now.tm_wday+6)%7; for(int i=0;i<7;i++){ int x=9+i*21; bool on=u.timeOk&&i==wd; if(on) R(c,x,6,19,20,th->a1); char wl[5]; day1(wl,i); T(c,x+10,22,wl,F18,on?th->bg:th->mut,C_); } if(!u.timeOk) b[0]=0; else if(CJK) sprintf(b,"%d/%d",u.now.tm_mon+1,u.now.tm_mday); else sprintf(b,"%d %s",u.now.tm_mday,MON[u.now.tm_mon%12]); T(c,232,23,b,F20,th->fg,R_);
  int y=66+(ZH[zf][2]+1)/2; hhmm(h,m,u); sprintf(b,"%s:%s",h,m); if(zf==1){ int x=120+W(c,"88:88",Zx())/2; T(c,x,y,"88:88",Zx(),mix(th->bg,th->fg,8),R_); T(c,x,y,b,Zx(),th->fg,R_); } else T(c,120,y,b,Zx(),th->fg,C_);
  int sx=u.now.tm_sec*222/59; R(c,9,111,222,2,mix(th->bg,th->fg,16)); R(c,9,110,sx,4,th->a1);
  thou(b,u.steps); I(c,6,113,I_SHOE,IC20,th->a2); T(c,29,130,b,F18,th->fg); if(u.wx.at&&u.wxFresh){ wxIcon(c,122,123,.36f,u.wx.code,u.wx.day,u.ms,th->bg); Tdeg(c,139,130,u.wx.t,F20,th->fg); } else { int l=u.now.tm_hour*60+u.now.tm_min; bool set=l>=u.sunriseMin&&l<u.sunsetMin; int v=set?u.sunsetMin:u.sunriseMin; sprintf(b,"%s %d:%02d",gLang==L_DE?set?"Sonne bis":"Sonne ab":set?TR("Zon onder","Sunset"):TR("Zon op","Sunrise"),H12(u,v/60),v%60); T(c,134,130,b,F18,th->mut,C_); } batTxt(b,u); T(c,232,130,b,F18,batCol(u,th->fg),R_); }
static void ringen(Cv& c,const Ui& u){ backdrop(c,u); char b[96],h[4],m[4]; const int cx=63,cy=67; float p[3]={u.goal?(float)u.steps/u.goal:0,(u.now.tm_hour*60+u.now.tm_min)/1440.f,u.bat/100.f}; uint32_t col[3]={th->a1,th->a2,batCol(u,th->m[1])};
  for(int i=0;i<3;i++){ int ro=62-i*16,ri=ro-12; float v=p[i]>1?1:p[i]; c.fillArc(cx,cy,ri,ro,0,360,K(c,mix(th->bg,col[i],20))); if(v>.004f){ c.fillArc(cx,cy,ri,ro,-90,-90+360*v,K(c,col[i])); float a=v*2*(float)M_PI,rm=(ro+ri)/2.f; c.fillSmoothCircle(cx,(int)(cy-rm+.5f),6,K(c,col[i])); c.fillSmoothCircle((int)(cx+sinf(a)*rm+.5f),(int)(cy-cosf(a)*rm+.5f),6,K(c,col[i])); } }
  hhmm(h,m,u); sprintf(b,"%s:%s",h,m); T(c,233,28+(ZH[zf][0]+1)/2,b,Zs(),th->fg,R_); date(b,u); T(c,233,70,b,F18,th->mut,R_);
  const char* n[3]={TR("Stappen","Steps"),TR("Dag","Day"),TR("Accu","Battery")}; for(int i=0;i<3;i++){ int y=92+i*19; c.fillSmoothCircle(134,y-6,4,K(c,col[i])); if(!i) thou(b,u.steps); else sprintf(b,"%d%%",(int)(p[i]*100)); if(W(c,n[i],F18)+W(c,b,F18)<87) T(c,143,y,n[i],F18,th->mut); else I(c,143,y-17,I_SHOE,IC20,th->mut); T(c,233,y,b,F18,th->fg,R_); } }
static void retro(Cv& c,const Ui& u){ uint32_t top=mix(th->bg,th->a1,8),low=mix(th->bg,th->a1,45); char b[96],h[4],m[4]; bool light=th==&THEMES[5];
  for(int y=0;y<92;y+=4) R(c,0,y,240,4,mix(top,low,y));
  float t=u.ms/1000.f; if(!light) for(int i=0;i<26;i++){ uint32_t q=rnd(i*41+7); int p=(int)(28+24*sinf(t*(1.2f+i%4*.5f)+i)); c.fillRect(q%240,(q>>10)%62,1+i%5/4,1+i%5/4,K(c,mix(top,0xFFFFFF,p))); }
  for(int y=-40;y<=40;y++){ int Y=60+y; if(Y>=92) break; if(y>2){ float q=fmodf(y+90-fmodf(t*5,9),9); if(q<(y-2)/8.f) continue; } int w=(int)sqrtf(1600-y*y); c.drawFastHLine(120-w,Y,2*w,K(c,mix(th->a2,th->a1,(y+40)*100/80))); }
  uint32_t fl=light?mix(th->bg,th->a1,14):mix(0x000000,th->bg,70),ln=th->a1; R(c,0,92,240,43,fl); R(c,0,91,240,2,ln); for(int i=0;i<9;i++){ float z=1+i-fmodf(t*1.4f,1); if(z<.5f) z=.5f; int y=(int)(92+26/z); if(y<135) c.drawFastHLine(0,y,240,K(c,mix(fl,ln,z>6?30:66-(int)(z*6)))); } for(int i=-9;i<=9;i++) c.drawLine(120+i*9,93,120+i*34,134,K(c,mix(fl,ln,60)));
  hhmm(h,m,u); sprintf(b,"%s:%s",h,m); int y=54+(ZH[zf][2]+1)/2; uint32_t sh=light?th->bg:mix(0x000000,th->bg,60); T(c,122,y+2,b,Zx(),sh,C_); T(c,119,y-1,b,Zx(),sh,C_); T(c,120,y,b,Zx(),light||th==&THEMES[THEME_RED]?th->fg:0xFFFFFF,C_);
  date(b,u); R(c,0,113,W(c,b,F20)+16,22,fl); T(c,8,130,b,F20,th->fg); batTxt(b,u); int w=W(c,b,F20); R(c,224-w,113,w+16,22,fl); T(c,232,130,b,F20,batCol(u,th->fg),R_); }
// De tijd in woorden, op vijf minuten nauwkeurig. De puntjes rechts tellen de minuten ertussen.
// De klok in gewone taal. q = aantal keer vijf minuten na het hele uur, H = uur. a, b en l3 zijn de drie regels; b mag leeg zijn.
static void zeg(int H,int q,const char*& a,const char*& b,char* l3){
  int h=H%12,n=(H+1)%12; b="";
  switch(gLang){
    case L_NL: { static const char* const U[12]={"twaalf","een","twee","drie","vier","vijf","zes","zeven","acht","negen","tien","elf"}; static const char* const A[12]={"het is","vijf","tien","kwart","tien","vijf","half","vijf","tien","kwart","tien","vijf"}; static const char* const B[12]={"","over","over","over","voor half","voor half","","over half","over half","voor","voor","voor"}; a=A[q]; b=B[q]; strcpy(l3,U[q>=4?n:h]); return; }
    case L_DE: { static const char* const U[12]={"zwölf","eins","zwei","drei","vier","fünf","sechs","sieben","acht","neun","zehn","elf"}; static const char* const A[12]={"es ist","fünf","zehn","viertel","zwanzig","fünf","halb","fünf","zwanzig","viertel","zehn","fünf"}; static const char* const B[12]={"","nach","nach","nach","nach","vor halb","","nach halb","vor","vor","vor","vor"}; a=A[q]; b=B[q]; strcpy(l3,U[q>=5?n:h]); return; }
    case L_FR: { static const char* const U[12]={"","une","deux","trois","quatre","cinq","six","sept","huit","neuf","dix","onze"}; static const char* const M[12]={"","cinq","dix","et quart","vingt","vingt-cinq","et demie","moins vingt-cinq","moins vingt","moins le quart","moins dix","moins cinq"}; int x=q>=7?(H+1)%24:H; bool nm=x%12==0; const char* w=nm?(x?"midi":"minuit"):U[x%12]; const char* uu=x%12==1?"heure":"heures"; if(!q){ if(nm){ a="il est"; strcpy(l3,w); } else { a="il est"; b=w; strcpy(l3,uu); } } else { a=nm?"il est":w; b=nm?w:uu; strcpy(l3,q==6&&nm?"et demi":M[q]); } return; }
    case L_PL: { static const char* const U[12]={"dwunasta","pierwsza","druga","trzecia","czwarta","piąta","szósta","siódma","ósma","dziewiąta","dziesiąta","jedenasta"}; static const char* const A[12]={"jest","pięć po","dziesięć po","kwadrans po","dwadzieścia po","za pięć","wpół do","pięć po","za dwadzieścia","za kwadrans","za dziesięć","za pięć"}; a=A[q]; if(q==5||q==7) b="wpół do"; strcpy(l3,U[q>=5?n:h]); if(q>=1&&q<=7) strcpy(l3+strlen(l3)-(((uint8_t)l3[strlen(l3)-1]=='a')?1:0),"ej"); if(q>=1&&q<=7){ int m=q>=5?n:h; if(m==2) strcpy(l3,"drugiej"); if(m==3) strcpy(l3,"trzeciej"); } return; }
    case L_NO: { static const char* const U[12]={"tolv","ett","to","tre","fire","fem","seks","sju","åtte","ni","ti","elleve"}; static const char* const A[12]={"klokka er","fem","ti","kvart","ti","fem","halv","fem","ti","kvart","ti","fem"}; static const char* const B[12]={"","over","over","over","på halv","på halv","","over halv","over halv","på","på","på"}; a=A[q]; b=B[q]; strcpy(l3,U[q>=4?n:h]); return; }
    case L_DA: { static const char* const U[12]={"tolv","et","to","tre","fire","fem","seks","syv","otte","ni","ti","elleve"}; static const char* const A[12]={"klokken er","fem","ti","kvart","tyve","fem","halv","fem","tyve","kvart","ti","fem"}; static const char* const B[12]={"","over","over","over","over","i halv","","over halv","i","i","i","i"}; a=A[q]; b=B[q]; strcpy(l3,U[q>=5?n:h]); return; }
    case L_SV: { static const char* const U[12]={"tolv","ett","två","tre","fyra","fem","sex","sju","åtta","nio","tio","elva"}; static const char* const A[12]={"klockan är","fem","tio","kvart","tjugo","fem","halv","fem","tjugo","kvart","tio","fem"}; static const char* const B[12]={"","över","över","över","över","i halv","","över halv","i","i","i","i"}; a=A[q]; b=B[q]; strcpy(l3,U[q>=5?n:h]); return; }
    case L_ZH: { static const char* const U[12]={"十二点","一点","两点","三点","四点","五点","六点","七点","八点","九点","十点","十一点"}; static const char* const M[12]={"整","零五分","十分","一刻","二十分","二十五分","半","三十五分","四十分","四十五分","五十分","五十五分"}; a=H<6?"凌晨":H<12?"上午":H<18?"下午":"晚上"; b=U[h]; strcpy(l3,M[q]); return; }
    case L_JA: { static const char* const U[12]={"十二時","一時","二時","三時","四時","五時","六時","七時","八時","九時","十時","十一時"}; static const char* const M[12]={"ちょうど","五分","十分","十五分","二十分","二十五分","半","三十五分","四十分","四十五分","五十分","五十五分"}; a=H<12?"午前":"午後"; b=U[h]; strcpy(l3,M[q]); return; }
    case L_KO: { static const char* const U[12]={"열두 시","한 시","두 시","세 시","네 시","다섯 시","여섯 시","일곱 시","여덟 시","아홉 시","열 시","열한 시"}; static const char* const M[12]={"정각","오 분","십 분","십오 분","이십 분","이십오 분","반","삼십오 분","사십 분","사십오 분","오십 분","오십오 분"}; a=H<12?"오전":"오후"; b=U[h]; strcpy(l3,M[q]); return; }
    default: { static const char* const U[12]={"twelve","one","two","three","four","five","six","seven","eight","nine","ten","eleven"}; static const char* const A[12]={"it is","five","ten","quarter","twenty","twenty-five","half","twenty-five","twenty","quarter","ten","five"}; a=A[q]; b=q==0?"":q<=6?"past":"to"; strcpy(l3,U[q>6?n:h]); } } }
static void woord(Cv& c,const Ui& u){ backdrop(c,u); int t=u.now.tm_hour*60+u.now.tm_min,q=t%60/5,rest=t%5; const char *a="",*b=""; char l3[40]="";
  if(u.timeOk) zeg(u.now.tm_hour,q,a,b,l3); else { a=TR("geen","no"); b=TR("tijd","time"); }
  if(b[0]){ T(c,12,35,a,M36,th->fg); T(c,12,69,b,M36,th->mut); T(c,12,103,l3,M36,th->a1); } else { T(c,12,54,a,M36,th->mut); T(c,12,92,l3,M36,th->a1); }
  if(u.timeOk) for(int i=0;i<4;i++) c.fillSmoothCircle(226,24+i*20,5,K(c,i<rest?th->a2:mix(th->bg,th->fg,16)));
  char d[96]; date(d,u); T(c,12,130,d,F18,th->mut); batTxt(d,u); T(c,232,130,d,F18,batCol(u,th->mut),R_); }
static void nixie(Cv& c,const Ui& u){
  c.fillScreen(K(c,0x120C09)); int nh=H12(u,u.now.tm_hour); int d[4]={nh/10,nh%10,u.now.tm_min/10,u.now.tm_min%10}; const int x[4]={5,59,130,184}; char b[96];
  c.setSwapBytes(true); for(int i=0;i<4;i++) c.pushImage(x[i],4,NIXIE_W,NIXIE_H,(const uint16_t*)nixie_data[u.timeOk?d[i]:0]); c.setSwapBytes(false);
  for(int y=42;y<=70;y+=28){ c.fillSmoothCircle(120,y,7,K(c,0x4A2310)); c.fillSmoothCircle(120,y,3,K(c,0xFFB066)); }
  date(b,u); T(c,8,128,b,F20,0xFFB066); batTxt(b,u); T(c,232,128,b,F20,0xFFB066,R_);
}
static void horizon(Cv& c,const Ui& u){
  int t=u.now.tm_hour*60+u.now.tm_min,ds=t-u.sunsetMin,dr=t-u.sunriseMin; char b[96],h[4],m[4];
  int mode=(abs(ds)<50||abs(dr)<50)?1:(t>u.sunriseMin&&t<u.sunsetMin)?0:2;       // dag, schemer, nacht
  static const uint32_t sky[3][5]={{0x2F7FC1,0x4F9BD6,0x77B6E3,0xA3CFEC,0xCFE6F3},{0x27305F,0x4B3C78,0x8B4A7C,0xCF5F5B,0xF2A25A},{0x0C1230,0x121A3E,0x19234C,0x202C58,0x293764}};
  static const int yy[6]={0,44,66,83,96,112}; for(int i=0;i<5;i++) R(c,0,yy[i],240,yy[i+1]-yy[i],sky[mode][i]);
  if(mode) for(int i=0;i<5;i++){ static const uint8_t sx[5]={150,172,228,188,140},sy[5]={12,26,14,8,34}; c.fillRect(sx[i],sy[i],2,2,K(c,mix(sky[mode][0],FG,(int)(72+28*sinf(u.ms/500.f+i*2))))); }
  float p=(float)(t-u.sunriseMin)/(float)(u.sunsetMin-u.sunriseMin); 
  if(mode==0) c.fillSmoothCircle(180,(int)(104-72*sinf((float)M_PI*p)),13,K(c,0xFFE9A8)); else if(mode==1) c.fillSmoothCircle(158,106,18,K(c,0xFFE0A0)); else { c.fillSmoothCircle(204,22,12,K(c,FG)); c.fillSmoothCircle(210,18,11,K(c,sky[2][0])); }
  for(int i=0;i<2;i++){ int x=(int)fmodf((i?150:20)+u.ms/1000.f*(i?5:3),300)-40,y=i?30:92; uint32_t k=K(c,mix(sky[mode][i?0:3],0xFFFFFF,mode==0?70:mode==1?22:10)); c.fillSmoothRoundRect(x,y,40,7,3,k); c.fillSmoothRoundRect(x+9,y-5,20,9,4,k); }
  uint32_t land=mode==0?0x3F6B3A:mode==1?0x2A2340:0x0A0E22,mill=mode==0?0x3A2C28:0x1B1730;
  for(int x=0;x<240;x++){ static const int px[5]={0,50,110,180,240},py[5]={105,102,106,101,104}; int i=0; while(x>=px[i+1]) i++; int y=py[i]+(py[i+1]-py[i])*(x-px[i])/(px[i+1]-px[i]); c.drawFastVLine(x,y,113-y,K(c,land)); }
  c.fillTriangle(196,107,199,72,211,72,K(c,mill)); c.fillTriangle(196,107,211,72,214,107,K(c,mill)); c.fillSmoothCircle(205,71,6,K(c,mill));
  float wa=(float)M_PI/4+fmodf(u.ms/1000.f*.55f,2*(float)M_PI); for(int i=0;i<2;i++){ float a=wa+i*(float)M_PI/2,dx=cosf(a)*30,dy=sinf(a)*30; seg(c,205-dx,68-dy,205+dx,68+dy,1.4f,mill); } R(c,0,112,240,23,0x1B1730);
  hhmm(h,m,u); sprintf(b,"%s:%s",h,m); T(c,9,35+(ZH[zf][1]+1)/2,b,Zm(),0xFFFFFF); date(b,u); int dw=T(c,10,82,b,F20,mode==0?0x10304A:0xFFE0A0); if(u.wx.at&&u.wxFresh){ wxIcon(c,30+dw,73,.42f,u.wx.code,u.wx.day,u.ms,sky[mode][1]); Tdeg(c,45+dw,82,u.wx.t,F20,mode==0?0x10304A:0xFFFFFF); }
  bool nextSet=t<u.sunsetMin&&t>=u.sunriseMin; int v=(nextSet||(mode==1&&abs(ds)<50))?u.sunsetMin:u.sunriseMin; v=(v+1440)%1440; sprintf(b,"%s %d:%02d",nextSet||v==(u.sunsetMin+1440)%1440?TR("Zon onder","Sunset"):TR("Zon op","Sunrise"),H12(u,v/60),v%60); T(c,9,130,b,F18,0xFFE0A0); batTxt(b,u); T(c,231,130,b,F20,batCol(u,0xFFFFFF),R_);
}
int menuStep(uint32_t off,int i,int d){ for(int k=0;k<MENU_COUNT;k++){ i=(i+d+MENU_COUNT)%MENU_COUNT; if(!(off>>i&1)||i==MENU_COUNT-1) break; } return i; }   // Instellingen blijft altijd staan
static void menu(Cv& c,const Ui& u){ int i=u.menu,pv=menuStep(u.menuOff,i,-1),nx=menuStep(u.menuOff,i,1); c.fillScreen(K(c,th->m[MENU_COL[i]])); I(c,9,32,(Ico)MENU_ICO[i],IC70,INK);
  T(c,92,30,MENU_NAMES[pv],F20,INK); int mw=W(c,MENU_NAMES[i],M36); T(c,mw>126&&mw<150?83:92,79,MENU_NAMES[i],mw<150?M36:F25,INK); T(c,92,121,MENU_NAMES[nx],F20,INK);
  seg(c,222,28,228,22,1.2f,INK); seg(c,228,22,234,28,1.2f,INK); seg(c,222,111,228,117,1.2f,INK); seg(c,228,117,234,111,1.2f,INK); }

static const char* const AUTH_T[2][8]={{"open","WEP","WPA","WPA2","WPA2/3","WPA3","enterprise","unknown"},{"open","WEP","WPA","WPA2","WPA2/3","WPA3","bedrijf","onbekend"}};
#define AUTH (Pick{AUTH_T[0],AUTH_T[1]})
static uint32_t authCol(uint8_t a){ return a<=2?CRED:a==4||a==5?OK:MUT; }
static void wait(Cv& c,const char* a,const char* b){ T(c,138,64,a,F25,FG,C_); T(c,138,90,b,F18,MUT,C_); }
template<class Fn> static void rows(Cv& c,int count,int sel,uint32_t hi,Fn fn){ int off=sel>2?sel-2:0; for(int r=0;r<3&&r+off<count;r++){ int y=r*45; if(r+off==sel) R(c,36,y,204,45,hi); else if(r) R(c,45,y,187,1,LINE); fn(r+off,y); } }
static void wifi(Cv& c,const Ui& u){ rail(c,u,I_WIFI,CBLU); if(u.busy){ wait(c,TR("Zoeken…","Searching…"),TR("een paar seconden","a few seconds")); return; } if(!u.netCount){ wait(c,TR("Geen netwerken","No networks"),TR("alleen 2,4 GHz","2.4 GHz only")); return; }
  rows(c,u.netCount,u.sel,0x21384A,[&](int i,int y){ const Net& n=u.nets[i]; char b[96]; TF(c,45,y+20,n.ssid[0]?n.ssid:TR("(verborgen)","(hidden)"),F20,FG,156); sprintf(b,TR("kanaal %d · %s","channel %d · %s"),n.ch,AUTH[n.auth]); T(c,45,y+38,b,F18,authCol(n.auth)); sig(c,207,y+26,n.rssi); sprintf(b,"−%d",-n.rssi); T(c,232,y+41,b,F16,MUT,R_); }); }
static void wdetail(Cv& c,const Ui& u){ rail(c,u,I_WIFI,CBLU); const Net& n=u.nets[u.sel]; char b[96]; int pmf=n.auth==5?2:u.pmf;
  uint32_t col=n.auth<=2?CRED:pmf==2||n.auth==4||n.auth==5?OK:YEL; const char *a,*d;
  if(n.auth==0){a=TR("Niet veilig","Not secure");d=TR("Geen wachtwoord nodig","No password needed");} else if(n.auth<=2){a=TR("Niet veilig","Not secure");d=TR("Verouderde beveiliging","Outdated security");} else if(pmf==2){a=TR("Goed beveiligd","Well secured");d=TR("Nep-deauth geblokkeerd","Fake deauth blocked");} else if(n.auth==4||pmf==1){a=TR("Goed beveiligd","Well secured");d=TR("Deauth-bescherming deels","Partial deauth protection");} else if(pmf==0){a=TR("Redelijk beveiligd","Fairly secure");d=TR("Gevoelig voor deauth","Vulnerable to deauth");} else {a=TR("Redelijk beveiligd","Fairly secure");d=TR("PMF niet gemeten","PMF not measured");}
  TF(c,45,25,n.ssid[0]?n.ssid:TR("(verborgen)","(hidden)"),F25,FG,190); R(c,36,34,204,43,col); T(c,45,54,a,F20,INK); T(c,45,71,d,F18,INK);
  T(c,45,94,TR("Slot","Lock"),F18,MUT); T(c,82,94,AUTH[n.auth],F18); T(c,45,112,"PMF",F18,MUT); T(c,82,112,u.busy?TR("meten…","checking…"):pmf==2?TR("verplicht","required"):pmf==1?TR("optioneel","optional"):pmf==0?TR("uit","off"):TR("onbekend","unknown"),F18);
  T(c,160,94,TR("Kanaal","Channel"),F18,MUT); sprintf(b,"%d",n.ch); T(c,232,94,b,F18,FG,R_); T(c,160,112,"dBm",F18,MUT); sprintf(b,"−%d",-n.rssi); T(c,232,112,b,F18,FG,R_);
  sprintf(b,"%02X:%02X:%02X:%02X:%02X:%02X",n.bssid[0],n.bssid[1],n.bssid[2],n.bssid[3],n.bssid[4],n.bssid[5]); T(c,45,130,"MAC",F18,MUT); T(c,82,130,b,F18); }
static void guard(Cv& c,const Ui& u){ uint32_t col=u.guardAlert?CRED:CBLU; rail(c,u,I_SHIELD,col); char b[96];
  T(c,45,24,u.guardAlert?TR("Mogelijke aanval","Possible attack"):TR("Alles rustig","All quiet"),F25,u.guardAlert?CRED:OK); sprintf(b,"%u",u.guardRate); int w=T(c,44,79,b,D56); T(c,50+w,58,"deauth",F18); T(c,50+w,77,"per sec",F18);
  uint16_t mx=20; for(int i=0;i<13;i++) if(u.guardHist[i]>mx) mx=u.guardHist[i]; for(int i=0;i<13;i++){ int h=u.guardHist[i]*48/mx; if(h<2)h=2; R(c,155+i*6,79-h,4,h,u.guardHist[i]>=5?CRED:0x6A737B); }
  R(c,45,88,187,1,LINE); if(u.guardAlert||u.guardTotal){ T(c,45,108,TR("Doel","Target"),F18,MUT); TF(c,232,108,u.guardTarget[0]?u.guardTarget:TR("onbekend","unknown"),F18,FG,140,R_); } else { T(c,45,108,TR("Luistert op","Listening on"),F18,MUT); sprintf(b,TR("kanaal %u","channel %u"),u.guardCh); T(c,232,108,b,F18,FG,R_); }
  T(c,45,128,TR("Actief","Active"),F18,MUT); sprintf(b,TR("%u:%02u · %u totaal","%u:%02u · %u total"),(unsigned)(u.guardSecs/60),(unsigned)(u.guardSecs%60),(unsigned)u.guardTotal); T(c,232,128,b,F18,FG,R_); }
static void chan(Cv& c,const Ui& u){ rail(c,u,I_BARS,CBLU); if(u.busy){ wait(c,TR("Meten…","Measuring…"),TR("alle 13 kanalen","all 13 channels")); return; } char b[96]; int best=u.chanBest;
  sprintf(b,TR("Rustigst: %d","Quietest: %d"),best+1); T(c,45,24,b,F20,OK); if(u.myChan>0){ sprintf(b,TR("jij: %d","you: %d"),u.myChan); T(c,232,24,b,F20,YEL,R_); } else { sprintf(b,TR("%u%% bezet","%u%% busy"),u.chanLoad[u.chanNow]); T(c,232,24,b,F18,MUT,R_); }
  int mx=8; for(int i=0;i<13;i++) if(u.chanLoad[i]>mx) mx=u.chanLoad[i];
  for(int i=0;i<13;i++){ int x=45+(int)(i*14.5f),h=u.chanLoad[i]*62/mx; if(h<2)h=2; bool k=i==best||i+1==u.myChan; R(c,x,112-h,12,h,i==best?OK:i+1==u.myChan?YEL:CBLU); if(u.chanAps[i]){ sprintf(b,"%u",u.chanAps[i]); T(c,x+6,109-h,b,F16,MUT,C_); } sprintf(b,"%d",i+1); T(c,x+6,129,b,F16,k?FG:MUT,C_); if(i==u.chanNow) R(c,x,132,12,2,FG); } R(c,45,113,187,1,DIM); }
static void ble(Cv& c,const Ui& u){ rail(c,u,I_BT,LIL); if(u.busy){ wait(c,TR("Zoeken…","Searching…"),TR("ongeveer 5 seconden","about 5 seconds")); return; } if(!u.devCount){ wait(c,TR("Niets gevonden","Nothing found"),TR("alleen Bluetooth LE","Bluetooth LE only")); return; }
  rows(c,u.devCount,u.sel,0x352D52,[&](int i,int y){ const Dev& d=u.devs[i]; char b[96]; TF(c,45,y+20,d.name,F20,FG,156); TF(c,45,y+38,d.kind,F18,d.warn?YEL:MUT,156); sig(c,207,y+26,d.rssi); sprintf(b,"−%d",-d.rssi); T(c,232,y+41,b,F16,MUT,R_); }); }
static void track(Cv& c,const Ui& u){ char b[96]; if(!u.trackFound){ rail(c,u,I_TAG,LIL); if(u.busy){ wait(c,TR("Zoeken…","Searching…"),TR("naar tags in de buurt","for tags nearby")); return; } T(c,45,48,TR("Geen tag","No tag"),F25,OK); T(c,45,74,TR("die met je meereist","following you"),F25,OK); T(c,45,106,!u.trackOn?TR("Controle staat uit","Background check is off"):TR("Controle elk kwartier","Checks every 15 minutes"),F18,MUT); T(c,45,127,TR("KEY1: nu zoeken","KEY1: scan now"),F18,YEL); return; }
  char h[4],m[4]; c.fillScreen(K(c,CRED)); c.fillSmoothCircle(56,54,43,K(c,INK)); c.fillSmoothCircle(56,54,41,K(c,CRED)); c.fillSmoothCircle(56,54,30,K(c,INK)); c.fillSmoothCircle(56,54,27,K(c,CRED)); c.fillSmoothCircle(56,54,15,K(c,INK));
  T(c,110,36,TR("Een tag reist","A tag is"),F25,INK); T(c,110,61,TR("met je mee","tracking you"),F25,INK); if(u.trackRssi) sprintf(b,"%u min · −%d dBm",u.trackMin,-u.trackRssi); else sprintf(b,TR("al %u min gezien","seen for %u min"),u.trackMin); T(c,110,82,b,F18,INK); TF(c,110,99,u.trackKind,W(c,u.trackKind,F18)<=126?F18:F16,INK,126);
  R(c,0,104,240,31,INK); hhmm(h,m,u); sprintf(b,"%s:%s",h,m); T(c,9,126,b,F20); T(c,231,126,u.busy?TR("zoeken…","searching…"):TR("KEY1: zoek hem","KEY1: find it"),F20,CRED,R_); }
static const char* const FN_T[2][6]={{"Power","Volume +","Volume −","Mute","Source","Learn"},{"Aan/uit","Volume +","Volume −","Dempen","Bron","Leren"}};
#define FN (Pick{FN_T[0],FN_T[1]})
static void remote(Cv& c,const Ui& u){ rail(c,u,I_REMOTE,PNK); char b[96]; sprintf(b,TR("Tv %s","TV: %s"),u.tvName?u.tvName:""); T(c,45,22,b,F20); if(u.irFlash) T(c,232,22,TR("verstuurd","sent"),F18,OK,R_);
  for(int i=0;i<6;i++){ int x=44+i%3*64,y=31+i/3*51; bool s=i==u.fn; uint32_t f=s?INK:FG; c.fillSmoothRoundRect(x,y,61,48,6,K(c,s?PNK:0x262A31)); I(c,x+18,y+4,(Ico)(I_POWER+i),IC25,f); T(c,x+30,y+43,FN[i],F16,f,C_); if(i<5&&(u.learned>>i&1)) c.fillSmoothCircle(x+53,y+8,3,K(c,s?INK:OK)); } }
static const char* const GFN_T[2][12]={{"Power","Volume +","Volume −","Mute","Home","Back","OK","Play/pause","Left","Up","Down","Right"},{"Aan/uit","Volume +","Volume −","Dempen","Home","Terug","OK","Start/pauze","Links","Omhoog","Omlaag","Rechts"}};
#define GFN (Pick{GFN_T[0],GFN_T[1]})
static void gtv(Cv& c,const Ui& u){ rail(c,u,I_GTV,PNK);
  if(u.gtvState==0){ T(c,45,24,TR("Google TV koppelen","Pair Google TV"),F20,PNK); T(c,45,48,TR("Op je tv: Instellingen","On your TV: Settings"),F18); T(c,45,67,TR("Afstandsbedieningen en","Remotes & accessories"),F18); T(c,45,86,TR("accessoires, Koppelen.","Pair accessory."),F18); T(c,45,112,TR("Kies daar:","Then pick:"),F18,MUT); T(c,232,112,"StickWatch",F20,YEL,R_); return; }
  if(u.gtvState==1){ T(c,45,48,TR("Verbinden…","Connecting…"),F25); T(c,45,74,TR("met je Google TV","to your Google TV"),F18,MUT); T(c,45,107,TR("Lukt het niet?","Not working?"),F18,MUT); T(c,45,126,TR("Lang KEY1: opnieuw koppelen","Hold KEY1: pair again"),F16,YEL); return; }
  static const uint8_t ic[12]={I_POWER,I_VP,I_VM,I_MUTE,I_HOME,I_BACK,I_OK,I_PLAY,I_LEFT,I_UP,I_DOWN,I_RIGHT}; T(c,45,21,"Google TV",F18,MUT); T(c,232,22,GFN[u.gfn%12],F20,u.gtvFlash?OK:PNK,R_);
  for(int i=0;i<12;i++){ int x=44+i%4*48,y=30+i/4*35; bool s=i==u.gfn; c.fillSmoothRoundRect(x,y,45,32,5,K(c,s?PNK:0x262A31)); I(c,x+10,y+4,(Ico)ic[i],IC25,s?INK:FG); } }
static void learn(Cv& c,const Ui& u){ rail(c,u,I_LEER,PNK); char b[96]; sprintf(b,TR("Leren: %s","Learn: %s"),FN[u.learnFn%5]); T(c,45,24,b,F20,PNK);
  if(u.rawLen){ uint32_t tot=0; for(int i=0;i<u.rawLen;i++) tot+=u.raw[i]; float x=45; if(!tot)tot=1; for(int i=0;i<u.rawLen;i++){ float x2=x+187.f*u.raw[i]/tot; if(!(i&1)) R(c,(int)x,44,x2-x<1?1:(int)(x2-x),30,FG); x=x2; } R(c,45,74,187,1,DIM); } else R(c,45,60,187,1,DIM);
  const char *a=TR("Druk op de knop","Press the button"),*d=TR("Vanaf 30 cm, kort drukken","From 30 cm, short press"); uint32_t col=FG; if(u.learnState==1){a=TR("Code ontvangen","Code received");d=TR("Druk nog 1 keer","Press once more");col=OK;} else if(u.learnState==2){a=TR("Opgeslagen","Saved");d=TR("KEY1: volgende knop","KEY1: next button");col=OK;} else if(u.learnState==3){a=TR("Klopt niet, opnieuw","No match, try again");d=TR("Druk op dezelfde knop","Press the same button");col=CRED;}
  T(c,45,101,a,F20,col); T(c,45,124,d,F18,MUT); }
static void sound(Cv& c,const Ui& u){ rail(c,u,I_EAR,PNK); char b[96]; sprintf(b,"%u",u.db); int w=T(c,44,51,b,D56); T(c,48+w,51,"dB",F25,MUT); sprintf(b,TR("piek %u","peak %u"),u.dbPeak); T(c,232,26,b,F20,YEL,R_); T(c,232,49,TR("schatting","estimate"),F18,MUT,R_);
  for(int i=0;i<20;i++){ int h=(u.dbHist[i]-30)*52/65; if(h<2)h=2; if(h>52)h=52; R(c,45+(int)(i*9.45f),114-h,7,h,u.dbHist[i]>75?YEL:PNK); } T(c,45,131,TR("20 sec geleden","20 sec ago"),F16,MUT); T(c,232,131,TR("nu","now"),F16,MUT,R_); }
static void memo(Cv& c,const Ui& u){ bool rec=u.memoState==1; uint32_t col=rec?CRED:PNK; rail(c,u,I_MIC,col); char b[96]; const char* const t[4]={TR("Spraakmemo","Voice memo"),TR("Opname","Recording"),TR("Afspelen","Playing"),TR("Opslaan…","Saving…")}; int x=45; if(rec){ c.fillSmoothCircle(52,17,6,K(c,CRED)); x=64; } T(c,x,24,t[u.memoState&3],F20,col);
  if(rec){ uint32_t l=u.memoMax-u.memoSecs; sprintf(b,TR("nog %u:%02u","%u:%02u left"),(unsigned)(l/60),(unsigned)(l%60)); T(c,232,24,b,F18,MUT,R_); }
  if(u.memoState==1||u.memoState==2) for(int i=0;i<24;i++){ int h=2+u.memoHist[i]*38/255; R(c,45+(int)(i*7.85f),56-h/2,5,h,FG); } else { T(c,45,52,u.memoHas?TR("Lang KEY1: afspelen","Hold KEY1: play"):TR("Nog geen opname","No recording yet"),F18,MUT); T(c,45,72,TR("Nieuwe opname wist de oude","A new memo replaces the old"),F16,MUT); }
  sprintf(b,"%u:%02u",(unsigned)(u.memoSecs/60),(unsigned)(u.memoSecs%60)); T(c,44,123,b,D56); if(u.memoState!=3){ R(c,160,82,80,42,col); T(c,200,111,u.memoState?TR("Stop","Stop"):TR("Opnemen","Record"),u.memoState?F25:F20,INK,C_); } }
static void steps(Cv& c,const Ui& u){ rail(c,u,I_SHOE,YEL); char b[96]; thou(b,u.steps); T(c,44,46,b,D56); T(c,232,28,TR("doel","goal"),F18,MUT,R_); thou(b,u.goal); T(c,232,46,b,F20,FG,R_); bar(c,45,55,187,9,u.goal?(float)u.steps/u.goal:0,YEL);
  int last=u.now.tm_hour,first=last>10?last-10:0; uint16_t mx=200; for(int i=0;i<11;i++) if(u.hist[first+i>23?23:first+i]>mx) mx=u.hist[first+i]; for(int i=0;i<11;i++){ int v=u.hist[first+i],h=v*42/mx; if(h<2)h=2; R(c,45+(int)(i*17.2f),114-h,14,h,v>mx*2/3?YEL:0x8A7430); }
  sprintf(b,TR("%d uur","%d h"),first); T(c,45,130,b,F16,MUT); sprintf(b,TR("%d uur","%d h"),first+10); T(c,232,130,b,F16,MUT,R_); }
static void lap(char* b,uint32_t ms){ sprintf(b,TR("%u:%02u,%u","%u:%02u.%u"),(unsigned)(ms/60000),(unsigned)(ms/1000%60),(unsigned)(ms/100%10)); }
static void stopw(Cv& c,const Ui& u){ rail(c,u,I_SW,YEL); char b[96]; uint32_t m=u.swMs/60000; sprintf(b,"%02u:%02u",(unsigned)m,(unsigned)(u.swMs/1000%60)); T(c,44,58,b,D66); sprintf(b,TR(",%u",".%u"),(unsigned)(u.swMs/100%10)); T(c,232,58,b,M36,YEL,R_);
  for(int i=0;i<3&&i<u.lapCount;i++){ sprintf(b,TR("Ronde %u","Lap %u"),u.lapCount-i); T(c,45,86+i*20,b,F18,MUT); lap(b,u.laps[i]); T(c,168,86+i*20,b,F20,FG,R_); } if(!u.lapCount){ T(c,45,90,u.swRun?TR("Lang KEY1: ronde","Hold KEY1: lap"):TR("Lang KEY1: wissen","Hold KEY1: reset"),F18,MUT); }
  R(c,184,76,56,48,YEL); T(c,212,107,u.swRun?TR("Stop","Stop"):TR("Start","Start"),F20,INK,C_); }
static void timer_(Cv& c,const Ui& u){ rail(c,u,I_TIMER,YEL); char b[96]; sprintf(b,"%02u:%02u",(unsigned)(u.timerLeft/60),(unsigned)(u.timerLeft%60)); T(c,44,56,b,D66); { const char* q=u.timerRun?TR("loopt","active"):u.timerLeft<u.timerTotal?TR("pauze","paused"):TR("timer","timer"); T(c,233,24,q,W(c,q,F18)>42?F16:F18,MUT,R_); } sprintf(b,TR("%u min","%u min"),(unsigned)(u.timerTotal/60)); T(c,232,54,b,F20,YEL,R_);
  bar(c,45,67,187,10,u.timerTotal?(float)u.timerLeft/u.timerTotal:0,YEL); R(c,45,91,187,1,LINE); T(c,45,119,TR("Wekker","Alarm"),F20,MUT); if(u.alarmOn){ sprintf(b,"%02u:%02u",u.alarmH,u.alarmM); T(c,232,120,b,F25,FG,R_); const char* q=u.alarmDays==0x3E?TR("ma–vr","Mon–Fri"):u.alarmDays==0x7F?TR("elke dag","every day"):u.alarmDays==0x41?TR("za–zo","Sat–Sun"):TR("dagen","days"); T(c,166,119,q,W(c,q,F18)+W(c,TR("Wekker","Alarm"),F20)>116?F16:F18,MUT,R_);} else T(c,232,120,TR("uit","off"),F25,MUT,R_); }
static void batt(Cv& c,const Ui& u){ rail(c,u,I_BAT,GRY); char b[96]; batTxt(b,u); T(c,44,48,b,D56,batCol(u,FG)); if(u.charging){ T(c,232,26,TR("aan de lader","on charger"),F18,MUT,R_); const char* q=u.bat>=99?TR("Vol","Full"):TR("Laden","Charging"); T(c,232,49,q,W(c,q,F25)>92?F20:F25,OK,R_);} else { T(c,232,26,TR("nog ongeveer","about"),F18,MUT,R_); if(u.daysLeft>=2) sprintf(b,TR("%d dagen","%d days"),(int)(u.daysLeft+.5f)); else sprintf(b,TR("%d uur","%d h"),(int)(u.daysLeft*24+.5f)); T(c,232,49,b,F25,u.daysLeft<2?CRED:OK,R_); }
  float t=u.mAhScreen+u.mAhRadio+u.mAhSleep; if(t<=0) t=1; int w1=(int)(183*u.mAhScreen/t),w2=(int)(183*u.mAhRadio/t); R(c,45,62,w1,14,YEL); R(c,47+w1,62,w2,14,CBLU); R(c,49+w1+w2,62,183-w1-w2,14,0x8D969E);
  const char* n[3]={TR("Scherm","Screen"),TR("Radio","Radio"),TR("Slaap","Sleep")}; float v[3]={u.mAhScreen,u.mAhRadio,u.mAhSleep}; uint32_t cl[3]={YEL,CBLU,MUT}; for(int i=0;i<3;i++){ int x=45+i*68; T(c,x,94,n[i],F18,cl[i]); sprintf(b,TR("%d,%d","%d.%d"),(int)v[i],(int)(v[i]*10)%10); T(c,x,112,b,F20); } T(c,45,130,TR("mAh vandaag, geschat","mAh today, estimated"),F16,MUT); }
static void settings(Cv& c,const Ui& u){ rail(c,u,I_SET,GRY); int off=u.setSel>3?u.setSel-3:0; for(int r=0;r<4;r++){ int i=r+off,y=(int)(r*33.75f); bool s=i==u.setSel; if(s) R(c,36,y,204,34,0x2B3338); else if(r) R(c,45,y,181,1,LINE); const char *n1=SET_NAMES[i],*v1=u.setVal[i]?u.setVal[i]:""; Fnt* ff=&F20; if(W(c,n1,F20)+W(c,v1,F20)>173) ff=&F18; if(ff==&F18&&W(c,n1,F18)+W(c,v1,F18)>173) ff=&F16; T(c,45,y+24,n1,*ff); T(c,226,y+24,v1,*ff,s?YEL:FG,R_); }
  R(c,234,4,3,127,LINE); R(c,234,4+off*127/SET_COUNT,3,4*127/SET_COUNT,GRY); }
static void pair(Cv& c,const Ui& u){ rail(c,u,I_WIFI,CBLU); char b[96];
  if(u.pairState==0){ R(c,36,0,135,135,0xFFFFFF); c.qrcode(u.qr,45,9,117,3); T(c,178,24,TR("Scan","Scan"),F20); T(c,178,44,TR("met je","with a"),F18,MUT); T(c,178,62,TR("telefoon","phone"),F18,MUT); T(c,178,94,TR("sluit over","closes in"),F16,MUT); sprintf(b,"%u:%02u",u.pairLeft/60,u.pairLeft%60); T(c,178,114,b,F20,YEL); }
  else if(u.pairState==1){ T(c,45,28,TR("Telefoon verbonden","Phone connected"),F20,OK); T(c,45,56,TR("Kies je netwerk op de","Pick your network on"),F18); T(c,45,75,TR("pagina die opent.","the page that opens."),F18); T(c,45,103,TR("Opent er niets? Ga naar","Nothing opens? Go to"),F18,MUT); T(c,45,125,"192.168.4.1",F20,YEL); }
  else if(u.pairState==2){ wait(c,TR("Verbinden…","Connecting…"),u.pairNet); } else if(u.pairState==3){ T(c,45,54,TR("Verbonden","Connected"),M36,OK); TF(c,45,84,u.pairNet,F20,FG,187); T(c,45,110,TR("De tijd is gelijkgezet","The time has been set"),F18,MUT); }
  else { T(c,45,40,TR("Niet gelukt","Didn't work"),F25,CRED); TF(c,45,66,u.pairNet,F20,FG,187); T(c,45,92,TR("Controleer het wachtwoord","Check the password"),F18,MUT); T(c,45,112,TR("en probeer het opnieuw","and try again"),F18,MUT); } }
static void alarm_(Cv& c,const Ui& u){ char h[4],m[4],b[96]; c.fillScreen(K(c,YEL)); hhmm(h,m,u); I(c,9,18,I_TIMER,IC70,INK); T(c,92,32,u.alarmText?u.alarmText:"",F25,INK); sprintf(b,"%s:%s",h,m); T(c,90,84,b,D66,INK);
  if(u.alarmSnooze){ R(c,0,97,119,38,INK); R(c,121,97,119,38,INK); T(c,60,122,TR("Uit","Stop"),F20,YEL,C_); T(c,180,122,TR("Nog 9 min","9 more min"),F20,YEL,C_); } else T(c,92,121,TR("Druk op een knop","Press any button"),F20,INK); }

// ---- Weer -------------------------------------------------------------
enum { WX_ZON, WX_HALF, WX_WOLK, WX_MIST, WX_MOTREGEN, WX_REGEN, WX_SNEEUW, WX_ONWEER };
static uint8_t wxKind(uint8_t w){ if(w<=1) return WX_ZON; if(w==2) return WX_HALF; if(w==3) return WX_WOLK; if(w<=48) return WX_MIST; if(w<=57) return WX_MOTREGEN; if(w<=67||(w>=80&&w<=82)) return WX_REGEN; if(w<=77||w==85||w==86) return WX_SNEEUW; return WX_ONWEER; }
const char* wxText(uint8_t w){ static const char* const n[2][8]={{"Clear","Partly cloudy","Cloudy","Fog","Drizzle","Rain","Snow","Thunder"},{"Helder","Half bewolkt","Bewolkt","Mist","Motregen","Regen","Sneeuw","Onweer"}}; if(w==1) return TR("Vrij helder","Mostly clear"); if(w==65||w==82) return TR("Zware regen","Heavy rain"); if(w>=80&&w<=81) return TR("Buien","Showers"); return Pick{n[0],n[1]}[wxKind(w)]; }
#define SUN 0xF9C440
#define MOON 0xDCE4F2
#define DROP 0x5AB4F0
static void cloud(Cv& c,float x,float y,float s,uint32_t col){ uint32_t k=K(c,col); c.fillSmoothCircle(x-11*s,y+3*s,8*s,k); c.fillSmoothCircle(x+1*s,y-4*s,12*s,k); c.fillSmoothCircle(x+13*s,y+3*s,8*s,k); c.fillRect(x-11*s,y+3*s,24*s,8*s+1,k); }
// s=1 is ongeveer 46 beeldpunten breed. ms=0: stilstaand.
static void wxIcon(Cv& c,float x,float y,float s,uint8_t code,bool day,uint32_t ms,uint32_t bg){
  uint8_t k=wxKind(code); float t=ms/1000.f; bool alone=k==WX_ZON;
  if(k==WX_ZON||k==WX_HALF){ float sx=alone?x:x-9*s,sy=alone?y:y-9*s,sr=(alone?12:9)*s;
    if(day){ for(int i=0;i<8;i++){ float a=i*(float)M_PI/4+t*.35f; seg(c,sx+cosf(a)*(sr+4*s),sy+sinf(a)*(sr+4*s),sx+cosf(a)*(sr+9*s),sy+sinf(a)*(sr+9*s),1.1f*s+.3f,SUN); } c.fillSmoothCircle(sx,sy,sr,K(c,SUN)); }
    else { c.fillSmoothCircle(sx,sy,sr+3*s,K(c,MOON)); c.fillSmoothCircle(sx+6*s,sy-4*s,sr+1*s,K(c,bg)); } }
  if(alone) return;
  float dx=ms?sinf(t*.8f)*2*s:0; bool wet=k>=WX_MOTREGEN; float cy=wet?y-7*s:k==WX_MIST?y-8*s:y+(k==WX_HALF?5*s:0); if(k==WX_WOLK) cloud(c,x+9*s-dx,cy-6*s,s*.8f,0x6C7884); if(k==WX_HALF) cloud(c,x+3*s+dx,cy,s*1.02f+.06f*s,bg);
  cloud(c,x+(k==WX_HALF?3*s:0)+dx,cy,s*(k==WX_HALF?.92f:1),k==WX_ONWEER?0x8A95A3:k==WX_REGEN||k==WX_MOTREGEN?0xAEBAC6:0xDDE4EA);
  if(k==WX_MIST) for(int i=0;i<3;i++){ float q=ms?sinf(t*.9f+i*1.7f)*4*s:0; seg(c,x-15*s+q,y+(8+i*6)*s,x+15*s+q,y+(8+i*6)*s,1.1f*s,0xAEBAC6); }
  if(k==WX_REGEN||k==WX_MOTREGEN||k==WX_ONWEER){ int n=k==WX_MOTREGEN?3:4; for(int i=0;i<n;i++){ float p=fmodf(t*1.7f+i*.37f+.1f,1),px=x+(-12+i*(24.f/(n-1)))*s-p*3*s,py=y+(7+p*12)*s; float l=(k==WX_MOTREGEN?2.5f:5)*s; if(k==WX_ONWEER&&i==1) continue; seg(c,px,py,px-l*.3f,py+l,.8f*s+.2f,DROP); } }
  if(k==WX_SNEEUW) for(int i=0;i<5;i++){ float p=fmodf(t*.5f+i*.41f+.1f,1); c.fillSmoothCircle(x+(-13+i*6.5f)*s+sinf(t*2+i)*2*s,y+(7+p*13)*s,1.8f*s,K(c,0xFFFFFF)); }
  if(k==WX_ONWEER&&(!ms||fmodf(t,2.2f)<1.5f)){ seg(c,x-1*s,y+5*s,x-6*s,y+13*s,1.4f*s,SUN); seg(c,x-6*s,y+13*s,x+0*s,y+13*s,1.4f*s,SUN); seg(c,x+0*s,y+13*s,x-5*s,y+21*s,1.4f*s,SUN); } }
static int degs(int v){ return v>=0?(v+5)/10:-((-v+5)/10); }
static int Tdeg(Cv& c,int x,int y,int v,Fnt& f,uint32_t col,Al a){ char b[96]; snprintf(b,96,"%d",degs(v)); int d=(&f==&D56)?6:3,w=W(c,b,f)+d*2+1; if(a==C_) x-=W(c,b,f)/2; else if(a==R_) x-=w; T(c,x,y,b,f,col); int h=&f==&D56?40:&f==&F25?18:&f==&F20?14:13; int cx=x+W(c,b,f)+d,cy=y-h+d; if(d>3) c.fillArc(cx,cy,3,6,0,360,K(c,col)); else c.drawCircle(cx,cy,2,K(c,col)); return w; }
static void weer(Cv& c,const Ui& u){ rail(c,u,I_WEER,CBLU); const Weer& w=u.wx; char b[96];
  if(u.wxState==1&&!w.at){ wait(c,TR("Ophalen…","Loading…"),"Open-Meteo"); return; }
  if(u.wxState==0&&!w.at){ T(c,45,40,TR("Nog geen weer","No weather yet"),F25,FG); T(c,45,68,TR("Koppel eerst wifi en","Pair Wi-Fi first and"),F18,MUT); T(c,45,88,TR("vul je locatie in.","set your location."),F18,MUT); return; }
  if(!w.at){ T(c,45,40,TR("Geen verbinding","No connection"),F25,CRED); T(c,45,68,TR("Het weer kon niet","The weather could not"),F18,MUT); T(c,45,88,TR("opgehaald worden.","be loaded."),F18,MUT); T(c,45,118,TR("KEY1: opnieuw","KEY1: try again"),F18,YEL); return; }
  int p=u.wxPage&3; for(int i=0;i<4;i++) c.fillSmoothCircle(233,10+i*10,i==p?3:2,K(c,i==p?CBLU:DIM));
  if(p==0){ wxIcon(c,75,37,1.2f,w.code,w.day,u.ms,BG); Tdeg(c,121,52,w.t,D56,FG); TF(c,45,87,wxText(w.code),F20,YEL,110); int x=T(c,160,87,TR("voelt","feels"),F18,MUT); Tdeg(c,163+x,87,w.feel,F20,FG); R(c,45,97,187,1,LINE);
    static const char* const DR[2][8]={{"N","NE","E","SE","S","SW","W","NW"},{"N","NO","O","ZO","Z","ZW","W","NW"}}; T(c,45,112,TR("Wind","Wind"),F16,MUT); sprintf(b,"%s %u",(Pick{DR[0],DR[1]}[w.dirN&7]),w.bft); T(c,45,131,b,F20); T(c,107,112,TR("Vocht","Humidity"),F16,MUT); sprintf(b,"%u%%",w.hum); T(c,107,131,b,F20); T(c,170,112,TR("Vandaag","Today"),F16,MUT); int q=Tdeg(c,170,131,w.dMax[0],F20,FG); Tdeg(c,176+q,131,w.dMin[0],F20,MUT); return; }
  if(p==1){ int first=-1,last=-1; for(int i=0;i<9;i++) if(w.rain[i]){ if(first<0) first=i; last=i; } char tb[12]; auto tm_=[&](int i){ int m=(w.rainT0+i*15)%1440; snprintf(tb,12,"%d:%02d",H12(u,m/60),m%60); return tb; };
    if(first<0) T(c,45,24,TR("Droog, komende 2 uur","Dry for the next 2 hours"),F20,OK); else if(first>0){ sprintf(b,TR("Droog tot %s","Dry until %s"),tm_(first)); T(c,45,24,b,F20,OK); } else if(last<8){ sprintf(b,TR("Regen tot %s","Rain until %s"),tm_(last+1)); T(c,45,24,b,F20,DROP); } else T(c,45,24,TR("Regen, komende 2 uur","Rain for the next 2 hours"),F20,DROP);
    const int Y=112; for(int g=0;g<3;g++) R(c,45,Y-1-g*34,184,1,LINE); T(c,45,40,TR("mm per uur","mm per hour"),F16,MUT);
    for(int i=0;i<9;i++){ float mm=w.rain[i]/10.f; int hh=(int)(sqrtf(mm>10?10:mm)/sqrtf(10)*66); int x=46+i*20; if(hh<2) hh=2; c.fillRoundRect(x,Y-hh,16,hh,hh>4?3:0,K(c,!w.rain[i]?DIM:mm>5?0x2F6FE0:mm>1?0x3F93EC:DROP)); if(!(i%4)) T(c,x+8+(i==0?-8:i==8?9:0),130,tm_(i),F16,MUT,i==0?L:i==8?R_:C_); } return; }
  if(p==2){ int mn=999,mx=-999; for(int i=0;i<24;i++){ if(w.hT[i]<mn) mn=w.hT[i]; if(w.hT[i]>mx) mx=w.hT[i]; } if(mx-mn<30){ mx+=15; mn-=15; } auto X=[&](int i){ return 50+i*7.55f; }; auto Y=[&](int v){ return 80-(v-mn)*36.f/(mx-mn); };
    for(int i=0;i<24;i++){ int hh=w.hP[i]*28/100; if(hh) R(c,(int)X(i)-3,113-hh,6,hh,mix(BG,DROP,30+w.hP[i]*55/100)); } R(c,45,113,184,1,LINE);
    for(int i=1;i<24;i++) seg(c,X(i-1),Y(w.hT[i-1]),X(i),Y(w.hT[i]),1.3f,SUN); int im=0,in=0; for(int i=0;i<24;i++){ if(w.hT[i]>w.hT[im]) im=i; if(w.hT[i]<w.hT[in]) in=i; }
    auto L2=[&](int i,bool up){ float x=X(i); if(x<56) x=56; if(x>214) x=214; c.fillSmoothCircle(X(i),Y(w.hT[i]),3,K(c,FG)); Tdeg(c,(int)x,(int)Y(w.hT[i])+(up?-7:19),w.hT[i],F20,FG,C_); }; L2(im,true); L2(in,true);
    T(c,45,16,TR("24 uur","24 hours"),F16,MUT); { int m=0; for(int i=0;i<24;i++) if(w.hP[i]>m) m=w.hP[i]; sprintf(b,TR("regenkans %d%%","rain %d%%"),m); T(c,222,16,b,F16,DROP,R_); }
    for(int i=0;i<24;i++){ int q=(w.h0+i)%24; if(q%6==0&&i>0&&i<23){ if(u.h12) sprintf(b,"%d%s",(q+11)%12+1,q<12?" am":" pm"); else sprintf(b,"%d:00",q); T(c,(int)X(i),130,b,F16,MUT,C_); R(c,(int)X(i),113,1,4,MUT); } } return; }
  for(int i=0;i<5;i++){ int x=62+i*36; int wd=w.dW[i]%7; T(c,x,22,wd==u.now.tm_wday?TR("nu","now"):DAY[wd],F18,i?FG:YEL,C_); wxIcon(c,x,48,.62f,w.dC[i],true,u.ms,BG); Tdeg(c,x,88,w.dMax[i],F20,FG,C_); Tdeg(c,x,107,w.dMin[i],F18,MUT,C_); sprintf(b,"%u%%",w.dP[i]); T(c,x,128,b,F16,w.dP[i]>=30?DROP:DIM,C_); } }

// ---- Muziek en telefoon zoeken via Gadgetbridge ---------------------------
static void wrap2(const char* s,Cv& c,Fnt& f,int w,char* a,char* b){ int n=strlen(s),cut=0; b[0]=0; if(W(c,s,f)<=w){ strcpy(a,s); return; } for(int i=1;i<n;i++) if(s[i]==' '){ memcpy(a,s,i); a[i]=0; if(W(c,a,f)<=w) cut=i; else break; } if(!cut){ strcpy(a,s); return; } memcpy(a,s,cut); a[cut]=0; strcpy(b,s+cut+1); }
static bool gbWait(Cv& c,const Ui& u,Ico ic){                // uitleg of wachten; geeft true als er verder niets te tekenen is
  if(u.spState>1&&u.spState!=4) return false; rail(c,u,ic,PNK);
  if(u.spState==0){ T(c,45,24,ic==I_ZOEK?TR("Zoek je telefoon","Find your phone"):TR("Muziek van je telefoon","Music from your phone"),F20,PNK); T(c,45,50,TR("Installeer Gadgetbridge","Install Gadgetbridge"),F18); T(c,45,69,"Android: f-droid.org",F18); T(c,45,88,TR("en voeg toe:","and add:"),F18); T(c,45,118,"Bangle.js StickWatch",F20,YEL); }
  else if(u.spState==1) wait(c,TR("Verbinden…","Connecting…"),TR("met je telefoon","to your phone"));
  else { T(c,45,46,TR("Geen verbinding","No connection"),F25,CRED); T(c,45,73,TR("Staat bluetooth aan?","Is Bluetooth on?"),F18,MUT); T(c,45,93,TR("Open Gadgetbridge.","Open Gadgetbridge."),F18,MUT); } return true; }
static void spot(Cv& c,const Ui& u){ char b[96],h[4],m[4]; uint32_t col=u.spCol?u.spCol:PNK; if(gbWait(c,u,I_MUZIEK)) return;
  if(u.spState==2){ rail(c,u,I_MUZIEK,PNK); T(c,45,46,TR("Geen muziek","Nothing playing"),F25,FG); T(c,45,73,TR("Start iets op je telefoon,","Start something on your"),F18,MUT); T(c,45,93,TR("dan zie je het hier.","phone to see it here."),F18,MUT); T(c,45,120,TR("KEY1: afspelen","KEY1: play"),F18,YEL); return; }
  uint32_t bg=mix(0x0B0D10,col,22); c.fillScreen(K(c,bg));
  R(c,0,0,135,135,mix(bg,col,30)); c.fillSmoothCircle(67,67,58,K(c,0x101114)); for(int q=0;q<4;q++) c.drawCircle(67,67,54-q*8,K(c,0x24262B)); float a=u.spPlay?u.ms/1000.f*2.2f:.6f; for(int q=0;q<2;q++){ float g=a+q*(float)M_PI; for(int z=-3;z<=3;z++) seg(c,67+cosf(g+z*.05f)*27,67+sinf(g+z*.05f)*27,67+cosf(g+z*.05f)*55,67+sinf(g+z*.05f)*55,.7f,0x3A3D44); } c.fillSmoothCircle(67,67,24,K(c,col)); for(int q=0;q<3;q++){ float g=a+q*2.094f; c.fillSmoothCircle(67+cosf(g)*14,67+sinf(g)*14,3,K(c,mix(col,INK,55))); } c.fillSmoothCircle(67,67,4,K(c,bg));
  if(!u.spFlash){ hhmm(h,m,u); sprintf(b,"%s:%s",h,m); T(c,232,19,b,F20,mix(bg,FG,75),R_); } if(u.spFlash){ static const char* const F2[2][4]={{"","pause","next","previous"},{"","pauze","volgende","vorige"}}; T(c,144,19,u.spFlash==1&&u.spPlay?TR("speelt","playing"):Pick{F2[0],F2[1]}[u.spFlash&3],F18,col); } else if(!u.spPlay) T(c,144,19,TR("pauze","paused"),F18,MUT);
  char l1[90],l2[90]; wrap2(u.spTitle,c,F20,90,l1,l2); int y=l2[0]?45:54; TF(c,144,y,l1,F20,FG,90); if(l2[0]){ y+=21; TF(c,144,y,l2,F20,FG,90); } TF(c,144,y+21,u.spArtist,F18,mix(bg,FG,68),90);
  float p=u.spDur?(float)u.spPos/u.spDur:0; if(p>1) p=1; c.fillRoundRect(144,103,89,5,2,K(c,mix(bg,FG,22))); c.fillRoundRect(144,103,(int)(89*p)<4?4:(int)(89*p),5,2,K(c,col)); c.fillSmoothCircle(144+(int)(89*p),105,4,K(c,FG));
  sprintf(b,"%u:%02u",(unsigned)(u.spPos/60),(unsigned)(u.spPos%60)); T(c,144,126,b,F16,mix(bg,FG,68)); if(u.spDur){ sprintf(b,"%u:%02u",(unsigned)(u.spDur/60),(unsigned)(u.spDur%60)); T(c,233,126,b,F16,mix(bg,FG,68),R_); } }
static void zoek(Cv& c,const Ui& u){ if(gbWait(c,u,I_ZOEK)) return; rail(c,u,I_ZOEK,PNK);
  if(u.zoek){ float t=u.ms/1000.f; for(int i=0;i<3;i++){ float p=u.ms?fmodf(t*.7f+i/3.f,1):(i+1)/3.f; c.drawCircle(138,40,(int)(10+p*26),K(c,mix(PNK,BG,(int)(p*100)))); } c.fillSmoothRoundRect(130,26,17,29,3,K(c,PNK)); T(c,138,94,TR("Je telefoon klinkt","Your phone is ringing"),F20,FG,C_); T(c,138,122,TR("KEY1: stoppen","KEY1: stop"),F18,YEL,C_); }
  else { T(c,45,34,TR("Telefoon kwijt?","Lost your phone?"),F25,PNK); T(c,45,62,TR("Dit horloge laat hem","This watch can make it"),F18,MUT); T(c,45,82,TR("hard klinken.","ring out loud."),F18,MUT); T(c,45,116,TR("KEY1: laat klinken","KEY1: make it ring"),F20,YEL); } }

// ---- Telefoon, zaklamp, menu kiezen -----------------------------------
static const char* const TFN_T[2][8]={{"Previous","Play/pause","Next","Camera","Volume −","Mute","Volume +","Next slide"},{"Vorige","Start/pauze","Volgende","Camera","Volume −","Dempen","Volume +","Volgende dia"}};
#define TFN (Pick{TFN_T[0],TFN_T[1]})
static void tel(Cv& c,const Ui& u){ rail(c,u,I_TEL,PNK);
  if(u.telState==0){ T(c,45,24,TR("Telefoon koppelen","Pair your phone"),F20,PNK); T(c,45,50,TR("Op je telefoon: Instellingen,","On your phone: Settings,"),F18); T(c,45,69,TR("Bluetooth, nieuw apparaat.","Bluetooth, new device."),F18); T(c,45,97,TR("Kies daar:","Then pick:"),F18,MUT); T(c,45,121,"StickWatch Phone",F20,YEL); return; }
  if(u.telState==1){ T(c,45,48,TR("Verbinden…","Connecting…"),F25); T(c,45,74,TR("met je telefoon","to your phone"),F18,MUT); T(c,45,107,TR("Lukt het niet?","Not working?"),F18,MUT); T(c,45,126,TR("Lang KEY1: opnieuw koppelen","Hold KEY1: pair again"),F16,YEL); return; }
  static const uint8_t ic[8]={I_VORIG,I_PLAY,I_VOLG,I_CAM,I_VM,I_MUTE,I_VP,I_RIGHT}; T(c,45,22,TR("Telefoon","Phone"),F18,MUT); T(c,232,22,TFN[u.tfn&7],F20,u.telFlash?OK:PNK,R_);
  for(int i=0;i<8;i++){ int x=44+i%4*48,y=32+i/4*51; bool s=i==u.tfn; c.fillSmoothRoundRect(x,y,45,47,6,K(c,s?PNK:0x262A31)); I(c,x+9,y+10,(Ico)ic[i],IC28,s?INK:FG); } }
static void lamp(Cv& c,const Ui& u){ static const uint32_t L3[3]={0xFFFFFF,0xFFC070,0xFF1000}; c.fillScreen(K(c,L3[u.lamp%3])); if(u.ms&&u.ms<2500){ uint32_t k=mix(L3[u.lamp%3],INK,70); T(c,120,72,TR("KEY1: wit, warm, rood","KEY1: white, warm, red"),F20,k,C_); } }
static void menuset(Cv& c,const Ui& u){ rail(c,u,I_SET,GRY); int n=MENU_COUNT-1,off=u.msSel>3?u.msSel-3:0; for(int q=0;q<4;q++){ int i=q+off,y=(int)(q*33.75f); bool s=i==u.msSel,on=!(u.menuOff>>i&1); if(s) R(c,36,y,204,34,0x2B3338); else if(q) R(c,45,y,181,1,LINE); T(c,45,y+24,MENU_NAMES[i],F20,on?FG:MUT); c.fillSmoothRoundRect(192,y+9,34,17,8,K(c,on?OK:DIM)); c.fillSmoothCircle(on?217:201,y+17,6,K(c,on?INK:FG)); }
  R(c,234,4,3,127,LINE); R(c,234,4+off*127/n,3,4*127/n,GRY); }

void uiDraw(Cv& c,Screen s,const Ui& u){
  th=&THEMES[u.theme%THEME_COUNT]; zf=u.font%ZCOUNT;
  switch(s){
    case S_FACE: switch(u.face){ case FACE_BLOK: blok(c,u); break; case FACE_ANALOOG: analoog(c,u); break; case FACE_NIXIE: nixie(c,u); break; case FACE_HORIZON: horizon(c,u); break; case FACE_DIGI: digi(c,u); break; case FACE_RINGEN: ringen(c,u); break; case FACE_RETRO: retro(c,u); break; case FACE_WOORD: woord(c,u); break; default: toeren(c,u);} break;
    case S_MENU: menu(c,u); break; case S_WIFI: wifi(c,u); break; case S_WDETAIL: wdetail(c,u); break; case S_GUARD: guard(c,u); break; case S_CHAN: chan(c,u); break;
    case S_BLE: ble(c,u); break; case S_TRACK: track(c,u); break; case S_REMOTE: remote(c,u); break; case S_LEARN: learn(c,u); break; case S_SOUND: sound(c,u); break; case S_MEMO: memo(c,u); break;
    case S_STEPS: steps(c,u); break; case S_STOPW: stopw(c,u); break; case S_TIMER: timer_(c,u); break; case S_BATT: batt(c,u); break; case S_SETTINGS: settings(c,u); break; case S_PAIR: pair(c,u); break;
    case S_ALARM: alarm_(c,u); break; case S_GTV: gtv(c,u); break; case S_WEER: weer(c,u); break; case S_SPOT: spot(c,u); break; case S_TEL: tel(c,u); break; case S_ZOEK: zoek(c,u); break; case S_LAMP: lamp(c,u); break; case S_MENUSET: menuset(c,u); break; case S_MSG: c.fillScreen(K(c,BG)); T(c,120,64,u.msg1,F25,FG,C_); T(c,120,92,u.msg2,F18,MUT,C_); break;
  }
}
