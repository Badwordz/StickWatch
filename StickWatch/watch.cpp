// Hoofdprogramma
#include <Arduino.h>
#include <M5Unified.h>
#include <Preferences.h>
#include <LittleFS.h>
#include <WiFi.h>
#include <sys/time.h>
#include <esp_sleep.h>
#include <driver/rtc_io.h>
#include "ui.h"
#include "hw.h"
#include "radio.h"
#include "phone.h"
#include "weer.h"
#include "sound.h"
#include "sayseq.h"

SET_LOOP_TASK_STACK_SIZE(24*1024);        // de letters en netwerkfuncties hebben meer nodig dan de standaard 8 kB

// ---- Blijvende gegevens ---------------------------------------------------
struct Cfg { uint8_t ver, light, off, wrist, rightArm, sound, alarmOn, alarmH, alarmM, alarmDays, trackers, sync, night, tv, face; uint32_t goal; /* vanaf versie 3: */ uint8_t lang, h12, region, locSet; float lat, lon; char tz[48]; /* vanaf versie 5: */ uint8_t theme, font, bg, motion, nred; /* vanaf versie 6: */ uint8_t tone, click; uint32_t menuOff; };
static Cfg cfg={6,1,0,3,0,1,0,7,0,0x3E,0,1,1,0,FACE_TOEREN,8000,0,0,0,0,52.1f,5.3f,"UTC0",0,0,0,1,1,0,0,0};
static constexpr size_t CFG_V2=20, CFG_V4=80, CFG_V5=88;
static_assert(offsetof(Cfg,theme)==CFG_V4&&offsetof(Cfg,menuOff)==CFG_V5,"oude instellingen passen niet meer");
struct Trk { uint8_t addr[6]; uint8_t tag, n; uint32_t first, last, steps0, steps1; bool ignored; };
RTC_DATA_ATTR struct Rtc { uint32_t magic, stepRaw, steps; uint16_t hist[24]; int16_t yday; uint8_t lastHour; float mScreen, mRadio, mSleep, mTotal, hours; int64_t sleepAt, lastSync; float ppm; bool syncTry;
  uint32_t timerEnd, timerTotal, timerLeft; bool timerRun; int64_t swBase; uint32_t swMs; bool swRun; uint32_t laps[3], lapFrom; uint8_t lapCount; int32_t alarmDone; Trk trk[12]; uint8_t trkN; uint32_t trkNext; int8_t trkAlert; bool trkShown, imuOk; uint8_t bat; uint32_t snoozeAt; } rt;
RTC_DATA_ATTR static Weer wxRtc; RTC_DATA_ATTR static Np npRtc;      // laatste weer en laatste nummer, ook na de slaap
static constexpr uint32_t MAGIC=0x57A7C406;
struct Learned { uint16_t n; uint16_t us[132]; }; static Learned learned[5];

static Ui u; static Cv canvas(&M5.Display); static Screen scr=S_FACE; static uint32_t lastTouch, lastDraw, scrT0; static uint32_t bootMs=0, tm_[4]; RTC_DATA_ATTR static uint32_t wakeMs=0; static bool coldBoot=false, dirty=true, dark=false, onUsb=false, displayOn=false;
static const uint8_t LIGHT[4]={40,95,160,255}; static const uint8_t OFFS[3]={5,10,20};
static const char* const LIGHT_T[4]={"20%","40%","70%","100%"}; static const char* const OFF_T[3]={"5 s","10 s","20 s"};  static const char* const TV_T[TV_BRANDS]={"Samsung","LG","Sony","Philips","Panasonic","Toshiba","Hisense"}; 

static uint32_t nowS(){ return (uint32_t)time(nullptr); }
static int64_t nowMs(){ timeval t; gettimeofday(&t,nullptr); return (int64_t)t.tv_sec*1000+t.tv_usec/1000; }
static void cfgSave(){ Preferences p; p.begin("watch",false); p.putBytes("cfg",&cfg,sizeof cfg); p.end(); }
static void cfgLoad(){ Preferences p; p.begin("watch",true); size_t n=p.getBytesLength("cfg"); if(n==sizeof cfg||n==CFG_V5||n==CFG_V4||n==CFG_V2){ p.getBytes("cfg",&cfg,n); cfg.tz[47]=0; if(cfg.ver<2&&cfg.wrist) cfg.wrist=2; if(n==CFG_V2){ cfg.lang=1; cfg.region=1; cfg.locSet=1; strcpy(cfg.tz,"CET-1CEST,M3.5.0,M10.5.0/3"); } if(cfg.ver<4&&cfg.wrist==2) cfg.wrist=3; if(n<sizeof cfg){ cfg.tone=cfg.click=0; cfg.menuOff=0; } cfg.tone%=SND_ALARMS; cfg.click%=4; cfg.ver=6; cfg.theme%=THEME_COUNT; cfg.font%=fontCount(); cfg.bg%=BG_COUNT; if(cfg.motion>2) cfg.motion=1; cfg.nred=cfg.nred?1:0; if(cfg.lang>=LANG_COUNT) cfg.lang=0; if(cfg.tv>=TV_BRANDS) cfg.tv=0; if(cfg.wrist>3) cfg.wrist=3; } if(p.getBytesLength("ir")==sizeof learned) p.getBytes("ir",learned,sizeof learned); p.end(); for(auto& q:learned) if(q.n>132||!irValid(q.us,q.n)) q.n=0; }
static bool uiReady=false;
static void cfgApply(){ gLang=cfg.lang; if(uiReady) uiLang(); gRegion=cfg.region; strlcpy(gTz,cfg.tz,sizeof gTz); setenv("TZ",cfg.tz,1); tzset(); u.h12=cfg.h12; u.menuOff=cfg.menuOff; }
RTC_DATA_ATTR static bool redPause=false;               // zelf een thema gekozen tijdens Nachtrood: pas morgennacht weer rood
static bool redNow(){ bool n=u.timeOk&&(u.now.tm_hour>=23||u.now.tm_hour<7); if(!n) redPause=false; return n&&cfg.nred&&!redPause; }
static void look(){ u.theme=redNow()?THEME_RED:cfg.theme; u.font=cfg.font; u.bg=cfg.bg; }
static bool moving(){ return cfg.motion&&(onUsb||(cfg.motion==1&&u.bat>=20)); }
static void nextTheme(){ if(redNow()) redPause=true; else cfg.theme=(cfg.theme+1)%THEME_COUNT; }
static bool nightNow(){ time_t t=time(nullptr); tm l; localtime_r(&t,&l); return cfg.night&&(l.tm_hour>=23||l.tm_hour<7); }

// USB telt als aanwezig zolang de voedingschip 5 V ziet of een computer via USB met de chip praat.
static bool hostSeen(){ return HWCDC::isPlugged(); }
static bool usbNow(){ if(hostSeen()||usbPower()) return true; delay(5); return usbPower()||batteryMv()<2500; }   // onleesbaar = niet gaan slapen

// ---- Geluid ---------------------------------------------------------------
static void spk(){ if(!M5.Speaker.isRunning()){ M5.Mic.end(); M5.Speaker.begin(); } M5.Speaker.setVolume(cfg.sound==1?70:150); }   // ruim onder 75%
static float* sndTmp; float* sndWork(int n){ return sndTmp; }
static const int16_t* sndGet(uint8_t id,int& n){             // elke klank wordt één keer berekend en dan bewaard
  static int16_t* buf[SND_COUNT]; static int len[SND_COUNT]; if(id>=SND_COUNT) return nullptr;
  if(!buf[id]){ int16_t* o=(int16_t*)ps_malloc(SND_MAX*2); sndTmp=(float*)ps_malloc(SND_MAX*sizeof(float)); if(o&&sndTmp){ uint32_t f=getCpuFrequencyMhz(); setCpuFrequencyMhz(240); len[id]=sndRender(id,o); setCpuFrequencyMhz(f); } free(sndTmp); sndTmp=nullptr; if(!o||!len[id]){ free(o); return nullptr; } int16_t* q=(int16_t*)ps_realloc(o,len[id]*2); buf[id]=q?q:o; }
  n=len[id]; return buf[id]; }
static void snd(uint8_t id,int vol=0){ if(!cfg.sound&&!vol) return; int n; const int16_t* b=sndGet(id,n); if(!b) return; spk(); if(vol) M5.Speaker.setVolume(vol); M5.Speaker.playRaw(b,n,SND_RATE,false,1,0,true); }
static bool lateNow(){ return u.timeOk&&(u.now.tm_hour>=23||u.now.tm_hour<7); }
static void say(){                                       // de tijd voorlezen: Nederlands als dat de taal is, anders Engels
  if(!u.timeOk){ snd(SND_FOUT,70); return; } static int16_t* b; const int mx=sayRate()*5; if(!b) b=(int16_t*)ps_malloc(mx*2); if(!b) return; if(M5.Speaker.isRunning()) M5.Speaker.stop(); time_t t=time(nullptr); tm l; localtime_r(&t,&l);
  int n=sayRender(cfg.lang==L_NL,l.tm_hour,l.tm_min,b,mx); if(!n) return; spk(); M5.Speaker.setVolume(lateNow()?130:190); M5.Speaker.playRaw(b,n,sayRate(),false,1,0,true); }
static void beep(int f,int ms){ if(!cfg.sound) return; spk(); M5.Speaker.tone(f,ms); }

// ---- Tijd, stappen en verbruik ----------------------------------------------
static void account(float sec,float mA,float& part){ float m=mA*sec/3600; part+=m; rt.mTotal+=m; rt.hours+=(&part==&rt.mRadio)?0:sec/3600; }
struct WLog { uint32_t t, dur; uint8_t why, pin, armed, irq0, tries, pm[5]; }; RTC_DATA_ATTR static WLog wlog_[24]; RTC_DATA_ATTR static uint8_t wlogN; RTC_DATA_ATTR static uint8_t slArmed, slIrq, slTries;
struct SLog { uint32_t t, raw, steps; uint8_t ok, why, cold, usb; }; RTC_DATA_ATTR static SLog slog[60]; RTC_DATA_ATTR static uint8_t slogN; RTC_DATA_ATTR static uint32_t stSaved; static uint8_t bootWhy, bootCold;
static void stepsSave(){ Preferences p; p.begin("watch",false); p.putUInt("t",nowS()); p.putUInt("st",rt.steps); p.putShort("yd",rt.yday); p.end(); stSaved=rt.steps; }
static void stepsUpdate(){
  uint32_t r=0; time_t t=time(nullptr); tm l; localtime_r(&t,&l); bool ok=imuSteps(r);
  if(ok){ uint32_t d=r>=rt.stepRaw?r-rt.stepRaw:r; if(d<20000){ rt.steps+=d; int h=rt.hist[rt.lastHour%24]+d; rt.hist[rt.lastHour%24]=h>65535?65535:h; } rt.stepRaw=r; }
  { SLog& g=slog[slogN%60]; g={nowS(),r,rt.steps,(uint8_t)ok,bootWhy,bootCold,(uint8_t)onUsb}; slogN=(slogN+1)%60; }
  if(l.tm_yday!=rt.yday){ if(rt.yday>=0){ rt.steps=0; memset(rt.hist,0,sizeof rt.hist); rt.mScreen=rt.mRadio=rt.mSleep=0; } rt.yday=l.tm_yday; }
  if(l.tm_hour!=rt.lastHour){ rt.lastHour=l.tm_hour; stepsSave(); }
}
static void drift(){                                     // de slaapklok loopt niet precies; corrigeer met de gemeten afwijking
  if(!rt.sleepAt) return; int64_t n=nowMs(),d=n-rt.sleepAt; if(d>0&&d<90000000LL){ account(d/1000.f,0.11f,rt.mSleep); int64_t c=(int64_t)(d*rt.ppm/1e6f); if(c){ n+=c; timeval t={(time_t)(n/1000),(suseconds_t)(n%1000*1000)}; settimeofday(&t,nullptr); } } rt.sleepAt=0;
}
static bool doSync(){
  int64_t b=nowMs(); uint32_t m0=millis(); bool ok=wifiConnectKnown(9000,nullptr)&&timeSync(7000); radioOff(); uint32_t used=millis()-m0; account(used/1000.f,100,rt.mRadio);
  if(ok){ int64_t n=nowMs(),err=n-(b+used),el=n-rt.lastSync; if(rt.lastSync&&el>6*3600000LL&&llabs(err)<el/20){ rt.ppm+=0.7f*err*1e6f/el; if(rt.ppm>30000) rt.ppm=30000; if(rt.ppm<-30000) rt.ppm=-30000; } rt.lastSync=n; } return ok;
}
static int64_t nextAlarm();
static int64_t nextDue(){ int64_t a=nextAlarm(); if(rt.snoozeAt&&(!a||rt.snoozeAt<a)) a=rt.snoozeAt; return a; }     // wekker of sluimeren, wat het eerst komt
static int64_t nextAlarm(){ if(!cfg.alarmOn) return 0; time_t t=time(nullptr); for(int i=0;i<8;i++){ tm l; localtime_r(&t,&l); l.tm_mday+=i; l.tm_hour=cfg.alarmH; l.tm_min=cfg.alarmM; l.tm_sec=0; l.tm_isdst=-1; time_t a=mktime(&l); if(!(cfg.alarmDays>>l.tm_wday&1)) continue; if(a>t-60&&a!=rt.alarmDone) return a; } return 0; }
static void sunTimes(){                                  // zon op/onder voor de ingestelde plaats
  float d=u.now.tm_yday+1,g=2*PI/365*(d-1+.5f),eq=229.18f*(0.000075f+0.001868f*cosf(g)-0.032077f*sinf(g)-0.014615f*cosf(2*g)-0.040849f*sinf(2*g)),dec=0.006918f-0.399912f*cosf(g)+0.070257f*sinf(g)-0.006758f*cosf(2*g)+0.000907f*sinf(2*g)-0.002697f*cosf(3*g)+0.00148f*sinf(3*g);
  time_t t=time(nullptr); tm z; gmtime_r(&t,&z); int off=(u.now.tm_hour-z.tm_hour)*60+u.now.tm_min-z.tm_min; if(off>840) off-=1440; if(off<-720) off+=1440;
  float la=constrain(cfg.lat,-89.f,89.f)*DEG_TO_RAD,ha=acosf(constrain(cosf(90.833f*DEG_TO_RAD)/(cosf(la)*cosf(dec))-tanf(la)*tanf(dec),-1.f,1.f))*RAD_TO_DEG,noon=720-4*cfg.lon-eq+off; u.sunriseMin=noon-4*ha; u.sunsetMin=noon+4*ha; }
static void refresh(){
  static uint32_t slow=0; time_t t=time(nullptr); localtime_r(&t,&u.now); u.timeOk=t>1767225600; look(); if(slow&&millis()-slow<15000){ u.steps=rt.steps; return; } slow=millis();
  u.wxFresh=u.wx.at&&nowS()-u.wx.at<21600; bool was=onUsb; onUsb=usbNow(); static int8_t led=-1; if(led!=(int8_t)onUsb){ led=onUsb; pm1Led(onUsb); } if(onUsb&&!was&&rt.steps!=stSaved) stepsSave(); uint8_t b=batteryPct(batteryMv()); rt.bat=rt.bat&&!onUsb&&abs((int)rt.bat-b)<4?(rt.bat*3+b)/4:b; u.bat=rt.bat; u.charging=onUsb; stepsUpdate(); if(onUsb&&rt.steps>=stSaved+10) stepsSave(); u.steps=rt.steps; memcpy(u.hist,rt.hist,sizeof u.hist); u.goal=cfg.goal;
  float perDay=rt.hours>12?rt.mTotal/rt.hours*24:9; if(perDay<2.7f) perDay=2.7f; u.daysLeft=212*u.bat/100.f/perDay; u.mAhScreen=rt.mScreen; u.mAhRadio=rt.mRadio; u.mAhSleep=rt.mSleep; sunTimes();
}

// ---- Trackers --------------------------------------------------------------
static void trkMerge(){                                  // alarm: dezelfde losse tag, 30+ min, 3+ keer gezien, terwijl jij 500+ stappen liep
  uint32_t t=nowS(); static uint32_t total; total=rt.stepRaw; for(int i=0;i<seenCount;i++){ int k=0; while(k<rt.trkN&&memcmp(rt.trk[k].addr,seen[i].addr,6)) k++; if(k==12){ k=0; for(int j=1;j<12;j++) if(rt.trk[j].last<rt.trk[k].last) k=j; }
    if(k>=rt.trkN||memcmp(rt.trk[k].addr,seen[i].addr,6)){ memset(&rt.trk[k],0,sizeof(Trk)); memcpy(rt.trk[k].addr,seen[i].addr,6); rt.trk[k].first=t; rt.trk[k].steps0=total; rt.trk[k].tag=seen[i].tag; if(k==rt.trkN) rt.trkN++; }
    Trk& x=rt.trk[k]; if(t-x.last>120&&x.n<250) x.n++; x.last=t; x.steps1=total; u.trackRssi=seen[i].rssi; }
  rt.trkAlert=-1; for(int k=0;k<rt.trkN;k++){ Trk& x=rt.trk[k]; if(!x.ignored&&t-x.last<3600&&x.n>=3&&x.last-x.first>=1800&&x.steps1-x.steps0>=500) rt.trkAlert=k; } if(rt.trkAlert<0) rt.trkShown=false;
}
static void trkUi(){ u.trackFound=rt.trkAlert>=0; if(u.trackFound){ Trk& x=rt.trk[rt.trkAlert]; u.trackMin=(x.last-x.first)/60; strcpy(u.trackKind,tagName(x.tag)); } }

// ---- Slapen ----------------------------------------------------------------
static void deepSleep(){
  radioOff(); if(displayOn){ M5.Speaker.end(); M5.Mic.end(); irPower(false); M5.Display.setBrightness(0); M5.Display.sleep(); M5.Display.waitDisplay(); }
  uint32_t t0=millis(); while((!digitalRead(PIN_KEY1)||!digitalRead(PIN_KEY2))&&millis()-t0<3000) delay(10);
  uint32_t t=nowS(),w=t-t%3600+3601; if(rt.timerRun&&rt.timerEnd<w) w=rt.timerEnd; int64_t a=nextDue(); if(a&&a<w) w=a; if(cfg.trackers&&!nightNow()){ if(rt.trkNext<t) rt.trkNext=t+900; if(rt.trkNext<w) w=rt.trkNext; }
  int64_t us=((int64_t)w*1000-nowMs())*1000; us-=(int64_t)(us*(rt.ppm/1e6f)); if(us<1000000) us=1000000;
  uint64_t mask=1ULL<<PIN_KEY1|1ULL<<PIN_KEY2; pm1Setup(); pm1Led(false); pm1BeforeSleep(); pinMode(PIN_IRQ,INPUT_PULLUP); delay(2); slIrq=digitalRead(PIN_IRQ); slTries=0; for(int i=0;i<6&&!digitalRead(PIN_IRQ);i++){ slTries++; pm1Wake(); pm1BeforeSleep(); delay(15); }   // een net gemaakte polsbeweging mag het wekken niet blokkeren
  if(cfg.wrist&&!nightNow()&&digitalRead(PIN_IRQ)) mask|=1ULL<<PIN_IRQ;
  slArmed=mask>>PIN_IRQ&1;
  if(rt.steps>stSaved+100) stepsSave();             // zo kost een herstart hooguit 100 stappen
  rt.sleepAt=nowMs(); Serial.flush(); esp_sleep_enable_timer_wakeup(us); esp_sleep_enable_ext1_wakeup(mask,ESP_EXT1_WAKEUP_ANY_LOW); esp_deep_sleep_start();
}

// ---- Spraakmemo (IMA ADPCM, 8 kHz, 4 kB per seconde) --------------------------
static const int16_t ST[89]={7,8,9,10,11,12,13,14,16,17,19,21,23,25,28,31,34,37,41,45,50,55,60,66,73,80,88,97,107,118,130,143,157,173,190,209,230,253,279,307,337,371,408,449,494,544,598,658,724,796,876,963,1060,1166,1282,1411,1552,1707,1878,2066,2272,2499,2749,3024,3327,3660,4026,4428,4871,5358,5894,6484,7132,7845,8630,9493,10442,11487,12635,13899,15289,16818,18500,20350,22385,24623,27086,29794,32767};
static const int8_t IX[8]={-1,-1,-1,-1,2,4,6,8}; struct Ad { int p,i; };
static int16_t adDec(Ad& a,uint8_t c){ int s=ST[a.i],d=s>>3; if(c&4) d+=s; if(c&2) d+=s>>1; if(c&1) d+=s>>2; a.p+=c&8?-d:d; a.p=constrain(a.p,-32768,32767); a.i=constrain(a.i+IX[c&7],0,88); return a.p; }
static uint8_t adEnc(Ad& a,int16_t v){ int s=ST[a.i],d=v-a.p; uint8_t c=0; if(d<0){ c=8; d=-d; } if(d>=s){ c|=4; d-=s; } if(d>=s>>1){ c|=2; d-=s>>1; } if(d>=s>>2) c|=1; adDec(a,c); return c; }
static constexpr uint32_t MEMO_MAX=300, MEMO_N=400; static uint8_t* memoBuf; static uint32_t memoLen, memoPos; static int16_t mic[3][800]; static uint8_t micIx; static Ad ad; static File memoF; static bool fsOk;
static bool fsBegin(){ if(!fsOk) fsOk=LittleFS.begin(true); return fsOk; }
static void micOn(){ M5.Speaker.end(); if(!M5.Mic.isRunning()) M5.Mic.begin(); micIx=0; }
static void memoInfo(){ u.memoMax=MEMO_MAX; u.memoHas=false; u.memoSecs=0; if(fsBegin()&&LittleFS.exists("/memo.adp")){ File f=LittleFS.open("/memo.adp","r"); u.memoHas=f.size()>200; u.memoSecs=f.size()/4000; f.close(); } }
static void memoRec(){ if(!memoBuf) memoBuf=(uint8_t*)ps_malloc(MEMO_MAX*4000); if(!memoBuf||!fsBegin()){ beep(300,200); return; } memoLen=0; ad={0,0}; memset(u.memoHist,0,24); micOn(); M5.Mic.record(mic[0],MEMO_N,8000); M5.Mic.record(mic[1],MEMO_N,8000); u.memoState=1; }
static void levelPush(const int16_t* s,int n){ int m=0; for(int i=0;i<n;i++) if(abs(s[i])>m) m=abs(s[i]); memmove(u.memoHist,u.memoHist+1,23); u.memoHist[23]=m>8000?255:m*255/8000; }
static void memoStop(){
  if(u.memoState==2){ M5.Speaker.stop(); memoF.close(); }
  else if(u.memoState==1){ M5.Mic.end(); u.memoState=3; uiDraw(canvas,scr,u); canvas.pushSprite(0,0); File f=LittleFS.open("/memo.adp","w"); for(uint32_t o=0;o<memoLen;o+=4096) f.write(memoBuf+o,min<uint32_t>(4096,memoLen-o)); f.close(); }
  u.memoState=0; memoInfo(); dirty=true; }
static void memoPlay(){ if(!u.memoHas) return; memoF=LittleFS.open("/memo.adp","r"); M5.Mic.end(); M5.Speaker.begin(); M5.Speaker.setVolume(170); ad={0,0}; memoPos=0; micIx=0; memset(u.memoHist,0,24); u.memoState=2; }
static void memoTick(){
  if(u.memoState==1&&M5.Mic.isRecording()<2){ int16_t* s=mic[micIx]; if(memoLen+MEMO_N/2<=MEMO_MAX*4000) for(uint32_t i=0;i<MEMO_N;i+=2){ uint8_t a=adEnc(ad,s[i]); memoBuf[memoLen++]=a|adEnc(ad,s[i+1])<<4; } levelPush(s,MEMO_N); M5.Mic.record(mic[(micIx+2)%3],MEMO_N,8000); micIx=(micIx+1)%3; u.memoSecs=memoLen/4000; dirty=true; if(memoLen+MEMO_N>MEMO_MAX*4000) memoStop(); }
  else if(u.memoState==2&&M5.Speaker.isPlaying(0)<2){ uint8_t b[MEMO_N/2]; int n=memoF.read(b,sizeof b); if(n<=0){ if(!M5.Speaker.isPlaying(0)) memoStop(); return; } int16_t* s=mic[micIx]; for(int i=0;i<n;i++){ s[2*i]=adDec(ad,b[i]&15); s[2*i+1]=adDec(ad,b[i]>>4); } levelPush(s,n*2); M5.Speaker.playRaw(s,n*2,8000,false,1,0); micIx=(micIx+1)%3; memoPos+=n; u.memoSecs=memoPos/4000; dirty=true; }
}
static float micRms;
static void soundTick(){ static uint32_t sec=0; static float pk=0; static uint32_t pt=0; if(M5.Mic.isRecording()>=2) return; int16_t* s=mic[micIx]; float m=0,q=0; for(int i=0;i<800;i++) m+=s[i]; m/=800; for(int i=0;i<800;i++) q+=(s[i]-m)*(s[i]-m); micRms=sqrtf(q/800); M5.Mic.record(mic[(micIx+2)%3],800,16000); micIx=(micIx+1)%3;
  if(millis()-scrT0<600) return;                          // inschakelplop overslaan
  float d=20*log10f(micRms+1)-5; if(d<25) d=25; if(d>110) d=110; u.db=u.db?(u.db*2+d)/3:d; if(d>pk) pk=d; if(d>u.dbPeak||millis()-pt>20000){ u.dbPeak=d; pt=millis(); } if(millis()-sec>1000){ sec=millis(); memmove(u.dbHist,u.dbHist+1,19); u.dbHist[19]=pk; pk=0; } dirty=true; }

// ---- Schermen --------------------------------------------------------------
static uint8_t capN; static Learned cap; static bool follow; static uint32_t radioT0; static bool radioBusy;
static void setVals(){ const char *on=TR("aan","on"),*off=TR("uit","off"); const char* wr[4]={off,TR("normaal","normal"),TR("gevoelig","sensitive"),"extra"}; const char* sn[3]={off,TR("zacht","soft"),TR("normaal","normal")};
  look(); static const char* const M[2][3]={{"off","on","on charger"},{"uit","aan","aan de lader"}}; const char** v=u.setVal; v[0]=themeName(cfg.theme); v[1]=fontName(cfg.font); v[2]=bgName(cfg.bg); v[3]=Pick{M[0],M[1]}[cfg.motion]; v[4]=cfg.nred?(cfg.h12?TR("11–7 u","11pm–7am"):TR("23–7 u","23–7 h")):off; v+=SET_NEW;
  v[0]=LIGHT_T[cfg.light]; v[1]=OFF_T[cfg.off]; v[2]=wr[cfg.wrist]; v[3]=cfg.rightArm?"180°":"0°"; v[4]=sn[cfg.sound]; v[5]=cfg.alarmOn?on:off; v[6]=cfg.trackers?"15 min":off; v[7]=cfg.sync?TR("1× dag","daily"):off; v[8]=cfg.night?(cfg.h12?TR("11–7 u","11pm–7am"):TR("23–7 u","23–7 h")):off; v[9]=TV_T[cfg.tv]; v[10]=cfg.h12?TR("12 uur","12 h"):TR("24 uur","24 h"); v[11]=LANG_NAME[gLang]; v[12]=TR("koppel","pair");
  static const char* const TN[2][4]={{"Bell","Marimba","Dawn","Beep"},{"Bel","Marimba","Dageraad","Piep"}}; static const char* const CN[2][4]={{"off","Tick","Pop","Click"},{"uit","Tik","Plop","Klik"}}; v[13]=Pick{TN[0],TN[1]}[cfg.tone]; v[14]=Pick{CN[0],CN[1]}[cfg.click]; v[15]=TR("kies","custom");
  u.trackOn=cfg.trackers; u.tvName=TV_T[cfg.tv]; u.learned=0; for(int i=0;i<5;i++) if(learned[i].n) u.learned|=1<<i; u.alarmOn=cfg.alarmOn; u.alarmH=cfg.alarmH; u.alarmM=cfg.alarmM; u.alarmDays=cfg.alarmDays; }
static PairCfg pairCfg(){ PairCfg c={(bool)cfg.alarmOn,cfg.alarmH,cfg.alarmM,cfg.alarmDays,cfg.goal,cfg.lang,cfg.h12,cfg.region,cfg.locSet,cfg.lat,cfg.lon,""}; strlcpy(c.tz,cfg.tz,sizeof c.tz); return c; }
static void radioBill(){ if(radioBusy){ account((millis()-radioT0)/1000.f,95,rt.mRadio); radioBusy=false; } }
static void radioStart(){ radioBill(); radioT0=millis(); radioBusy=true; }
static void leave(){
  switch(scr){ case S_SPOT: case S_ZOEK: if(u.zoek){ gbFind(false); delay(40); u.zoek=false; } gbStop(); break; case S_TEL: case S_GTV: case S_WIFI: case S_CHAN: case S_GUARD: case S_BLE: case S_TRACK: case S_WDETAIL: radioOff(); follow=false; break; case S_REMOTE: irPower(false); break; case S_LEARN: irLearnStop(); break; case S_MEMO: if(u.memoState) memoStop(); M5.Mic.end(); break; case S_SOUND: M5.Mic.end(); break; case S_PAIR: pairStop(); break; default: break; }
  radioBill(); u.busy=false; }
static void go(Screen s){
  if(!((scr==S_WIFI&&s==S_WDETAIL)||(scr==S_WDETAIL&&s==S_WIFI))) leave(); Screen from=scr; scr=s; dirty=true; lastTouch=scrT0=millis(); setVals();
  switch(s){
    case S_WIFI: if(from!=S_WDETAIL){ u.sel=0; u.netCount=0; u.busy=true; radioStart(); wifiScanStart(); } break;
    case S_CHAN: u.busy=true; u.chanBest=0; memset(u.chanLoad,0,13); memset(u.chanAps,0,13); radioStart(); chanStart(); break;
    case S_TEL: u.telState=255; u.telFlash=0; radioStart(); telStart(u); telTick(u); break;
    case S_SPOT: case S_ZOEK: u.zoek=false; u.spFlash=0; u.spState=255; radioStart(); gbStart(&npRtc); gbTick(u); break;
    case S_WEER: u.wxPage=0; u.wxState=!knownCount||!cfg.locSet?0:u.wx.at&&nowS()-u.wx.at<1800?2:1; break;
    case S_MENU: if(u.menuOff>>u.menu&1) u.menu=menuStep(u.menuOff,u.menu,1); break;
    case S_MENUSET: u.msSel=0; break;
    case S_GTV: u.gtvState=255; u.gtvFlash=0; radioStart(); gtvStart(u); gtvTick(u); break;
    case S_WDETAIL: u.pmf=-1; u.busy=u.nets[u.sel].auth>=2; break;
    case S_GUARD: memset(u.guardHist,0,sizeof u.guardHist); u.guardRate=0; u.guardTotal=0; u.guardAlert=false; u.guardTarget[0]=0; u.guardSecs=0; u.guardCh=1; radioStart(); guardStart(); break;
    case S_BLE: u.sel=0; u.devCount=0; u.busy=true; radioStart(); bleStart(5000,true); break;
    case S_TRACK: u.trackRssi=0; trkUi(); break;
    case S_REMOTE: irPower(true); break;
    case S_LEARN: capN=0; u.rawLen=0; u.learnState=0; irLearnStart(); break;
    case S_SOUND: u.db=u.dbPeak=0; memset(u.dbHist,0,20); micOn(); M5.Mic.record(mic[0],800,16000); M5.Mic.record(mic[1],800,16000); break;
    case S_MEMO: u.memoState=0; memoInfo(); break;
    case S_PAIR: { strcpy(u.msg1,TR("Koppelen","Pairing")); strcpy(u.msg2,TR("netwerken zoeken…","looking for networks…")); uiDraw(canvas,S_MSG,u); canvas.pushSprite(0,0); radioStart(); pairStart(u,pairCfg()); lastTouch=millis(); break; }
    default: break; }
}
static void alarmNow(const char* t,bool snooze=false){ go(S_ALARM); u.alarmText=t; u.alarmSnooze=snooze; }
static uint8_t lightNow(){ return scr==S_LAMP?255:LIGHT[cfg.light]; }
static void sendIr(){ bool ok; if(learned[u.fn].n){ ok=true; for(int i=0;i<3;i++){ if(i) delay(46); ok=irSendRaw(learned[u.fn].us,learned[u.fn].n)&&ok; } } else ok=irSendKey(cfg.tv,u.fn); u.irFlash=ok?6:0; }
static void setChange(){
  switch(u.setSel){ case 0: nextTheme(); break; case 1: cfg.font=(cfg.font+1)%fontCount(); break; case 2: cfg.bg=(cfg.bg+1)%BG_COUNT; break; case 3: cfg.motion=(cfg.motion+1)%3; break; case 4: cfg.nred^=1; redPause=false; break; }
  switch(u.setSel-SET_NEW){ case 0: cfg.light=(cfg.light+1)%4; M5.Display.setBrightness(LIGHT[cfg.light]); break; case 1: cfg.off=(cfg.off+1)%3; break; case 2: cfg.wrist=(cfg.wrist+3)%4; rt.imuOk=false; break; case 3: cfg.rightArm^=1; M5.Display.setRotation(cfg.rightArm?3:1); rt.imuOk=false; break; case 4: cfg.sound=(cfg.sound+1)%3; snd(SND_OK); break; case 5: cfg.alarmOn^=1; rt.snoozeAt=0; break; case 6: cfg.trackers^=1; break; case 7: cfg.sync^=1; break; case 8: cfg.night^=1; break; case 9: cfg.tv=(cfg.tv+1)%TV_BRANDS; irPower(true); irSendKey(cfg.tv,0); irPower(false); break; /* stuurt meteen aan/uit, zodat je merkt welk merk past */ case 10: cfg.h12^=1; break; case 11: cfg.lang=(cfg.lang+1)%LANG_COUNT; break; case 12: go(S_PAIR); return;
    case 13: cfg.tone=(cfg.tone+1)%SND_ALARMS; snd(cfg.tone,100); break; case 14: cfg.click=(cfg.click+1)%4; if(cfg.click) snd(SND_TIK+cfg.click-1,90); break; case 15: go(S_MENUSET); return; }
  cfgApply();
  if(!rt.imuOk){ stepsUpdate(); rt.imuOk=imuSetup(cfg.wrist,cfg.rightArm); rt.stepRaw=0; } cfgSave(); setVals(); }
static uint32_t swNow(){ return rt.swMs+(rt.swRun?(uint32_t)(nowMs()-rt.swBase):0); }
static void lapAdd(){ uint32_t m=swNow(); rt.laps[2]=rt.laps[1]; rt.laps[1]=rt.laps[0]; rt.laps[0]=m-rt.lapFrom; rt.lapFrom=m; if(rt.lapCount<99) rt.lapCount++; }
static void timerUi(){ if(!rt.timerTotal){ rt.timerTotal=rt.timerLeft=300; } u.timerTotal=rt.timerTotal; u.timerRun=rt.timerRun; uint32_t t=nowS(); u.timerLeft=rt.timerRun?(rt.timerEnd>t?rt.timerEnd-t:0):rt.timerLeft; }

static void wxDo(){ radioStart(); setCpuFrequencyMhz(240); Weer w; bool ok=wifiConnectKnown(9000,nullptr)&&wxFetch(w,cfg.lat,cfg.lon); radioOff(); setCpuFrequencyMhz(80); radioBill(); if(ok){ u.wx=wxRtc=w; u.wxFresh=true; } u.wxState=ok?2:3; dirty=true; lastTouch=millis(); }
static void gbPlay(){ npRtc.pos=u.spPos; npRtc.at=nowS(); npRtc.play=!npRtc.play; }
static void key(int k,bool lng){
  lastTouch=millis(); dirty=true; if(dark){ dark=false; M5.Display.setBrightness(LIGHT[cfg.light]); return; }
  if(scr==S_ALARM){ if(k==2&&u.alarmSnooze) rt.snoozeAt=nowS()+540; M5.Speaker.stop(); go(S_FACE); return; }
  if(cfg.click&&scr!=S_SOUND&&scr!=S_MEMO&&scr!=S_LEARN&&!(scr==S_FACE&&k==1&&lng)) snd(SND_TIK+cfg.click-1,lateNow()?45:90); if(k==2&&lng){ if(scr==S_FACE){ cfg.font=(cfg.font+1)%fontCount(); cfgSave(); look(); } else go(S_FACE); return; }
  switch(scr){
    case S_FACE: if(k==1&&lng) say(); else if(k==1) go(S_MENU); else { cfg.face=(cfg.face+1)%FACE_COUNT; u.face=cfg.face; cfgSave(); } break;
    case S_MENU: if(k==2) u.menu=menuStep(u.menuOff,u.menu,1); else { static const Screen m[]={S_WEER,S_SPOT,S_TEL,S_ZOEK,S_LAMP,S_WIFI,S_GUARD,S_CHAN,S_BLE,S_TRACK,S_GTV,S_REMOTE,S_SOUND,S_MEMO,S_STEPS,S_STOPW,S_TIMER,S_BATT,S_SETTINGS}; static_assert(sizeof m/sizeof m[0]==MENU_COUNT,"menu en schermen lopen niet gelijk"); go(m[u.menu]); } break;
    case S_WIFI: if(k==2) go(S_MENU); else if(u.netCount){ if(lng) go(S_WDETAIL); else u.sel=(u.sel+1)%u.netCount; } break;
    case S_WDETAIL: if(k==2) go(S_WIFI); break;
    case S_CHAN: if(k==2) go(S_MENU); else go(S_CHAN); break;
    case S_WEER: if(k==2) go(S_MENU); else if(lng||(!u.wx.at&&u.wxState==3)){ if(knownCount&&cfg.locSet){ u.wxState=1; scrT0=millis(); } } else u.wxPage=(u.wxPage+1)&3; break;
    case S_SPOT: if(u.spState!=2&&u.spState!=3){ if(k==2) go(S_MENU); } else if(k==2){ if(gbMusic("next")) u.spFlash=2; } else if(lng){ if(gbMusic("previous")) u.spFlash=3; } else if(gbMusic("playpause")){ gbPlay(); u.spFlash=1; } break;
    case S_ZOEK: if(k==2) go(S_MENU); else if((u.spState==2||u.spState==3)&&gbFind(!u.zoek)) u.zoek=!u.zoek; break;
    case S_TEL: if(u.telState!=2){ if(k==2) go(S_MENU); else if(lng) telForget(); } else if(k==2) u.tfn=(u.tfn+1)&7; else if(lng) go(S_MENU); else if(telKey(u.tfn)) u.telFlash=2; break;
    case S_LAMP: if(k==2) go(S_MENU); else { u.lamp=(u.lamp+1)%3; } break;
    case S_MENUSET: if(k==2) u.msSel=(u.msSel+1)%(MENU_COUNT-1); else if(lng) go(S_SETTINGS); else { cfg.menuOff^=1u<<u.msSel; u.menuOff=cfg.menuOff; cfgSave(); } break;
    case S_GTV: if(u.gtvState!=2){ if(k==2) go(S_MENU); else if(lng) gtvForget(); } else if(k==2) u.gfn=(u.gfn+1)%12; else if(lng) go(S_MENU); else if(gtvKey(u.gfn)) u.gtvFlash=2; break;
    case S_BLE: if(k==2) go(S_MENU); else if(u.devCount) u.sel=(u.sel+1)%u.devCount; break;
    case S_TRACK: if(k==2){ go(S_MENU); break; } if(lng&&rt.trkAlert>=0){ rt.trk[rt.trkAlert].ignored=true; rt.trkAlert=-1; radioOff(); follow=false; trkUi(); break; } radioStart(); if(rt.trkAlert>=0){ follow=true; bleFollow(rt.trk[rt.trkAlert].addr); } else { u.busy=true; bleStart(5000,false); } break;
    case S_REMOTE: if(k==2) u.fn=(u.fn+1)%6; else if(lng) go(S_MENU); else if(u.fn==5){ u.learnFn=0; go(S_LEARN); } else sendIr(); break;
    case S_LEARN: if(k==2) go(S_REMOTE); else { u.learnFn=(u.learnFn+1)%5; capN=0; u.learnState=0; u.rawLen=0; } break;
    case S_MEMO: if(k==2) go(S_MENU); else if(u.memoState) memoStop(); else if(lng) memoPlay(); else memoRec(); break;
    case S_STOPW: if(k==2) go(S_MENU); else if(lng){ if(rt.swRun) lapAdd(); else { rt.swMs=0; rt.lapFrom=0; rt.lapCount=0; } } else if(rt.swRun){ rt.swMs=swNow(); rt.swRun=false; } else { rt.swBase=nowMs(); rt.swRun=true; } break;
    case S_TIMER: if(k==2) go(S_MENU); else if(lng){ static const uint16_t p[]={60,180,300,600,900,1800,3600}; int i=0; while(i<7&&p[i]<=rt.timerTotal) i++; rt.timerRun=false; rt.timerTotal=rt.timerLeft=p[i%7]; } else if(rt.timerRun){ timerUi(); rt.timerLeft=u.timerLeft; rt.timerRun=false; } else { if(!rt.timerLeft) rt.timerLeft=rt.timerTotal; rt.timerEnd=nowS()+rt.timerLeft; rt.timerRun=true; } break;
    case S_SETTINGS: if(k==2) u.setSel=(u.setSel+1)%SET_COUNT; else if(lng) go(S_MENU); else setChange(); break;
    case S_PAIR: if(k==2) go(S_SETTINGS); break;
    case S_GUARD: if(k==2) go(S_MENU); else go(S_GUARD); break;
    default: if(k==2) go(S_MENU); break; }
}
static void tick(){
  uint32_t t=millis(); static uint32_t half=0, beepT=0; static uint8_t spT=0; bool h=t-half>=500; if(h) half=t;
  switch(scr){
    case S_CHAN: if(chanTick(u)){ u.busy=false; dirty=true; } break;
    case S_TEL: if(telTick(u)){ dirty=true; lastTouch=t; } if(h&&u.telFlash){ u.telFlash--; dirty=true; } break;
    case S_SPOT: case S_ZOEK: { uint8_t was=u.spState; if(gbTick(u)) dirty=true; if(was!=u.spState) lastTouch=t; if(h&&u.spFlash&&++spT>2){ u.spFlash=0; dirty=true; } if(!u.spFlash) spT=0; if(t-lastDraw>=((moving()&&(u.zoek||(scr==S_SPOT&&u.spState==3&&u.spPlay)))?80u:1000u)) dirty=true; } break;
    case S_WEER: if(u.wxState==1&&t-scrT0>80) wxDo(); if(t-lastDraw>=(moving()&&(u.wxPage==0||u.wxPage==3)?80u:1000u)) dirty=true; break;
    case S_LAMP: if(t-scrT0<3200&&t-lastDraw>=200) dirty=true; break;
    case S_GTV: if(gtvTick(u)){ dirty=true; lastTouch=t; } if(h&&u.gtvFlash){ u.gtvFlash--; dirty=true; } break;
    case S_WIFI: if(u.busy&&wifiScanPoll(u)){ u.busy=false; dirty=true; lastTouch=t; radioBill(); WiFi.mode(WIFI_OFF); } break;
    case S_WDETAIL: if(u.busy&&t-scrT0>60){ radioStart(); u.pmf=pmfMeasure(u.nets[u.sel]); radioOff(); radioBill(); u.busy=false; dirty=true; } break;
    case S_GUARD: { bool was=u.guardAlert; if(guardTick(u)){ dirty=true; if(u.guardAlert&&(!was||u.guardSecs%5==0)) snd(SND_DEAUTH); if(u.guardAlert&&!was&&dark){ dark=false; M5.Display.setBrightness(LIGHT[cfg.light]); lastTouch=t; } } } break;
    case S_BLE: if(u.busy&&!bleBusy()){ u.busy=false; bleFill(u); bleStop(); radioBill(); dirty=true; lastTouch=t; } else if(h) dirty=true; break;
    case S_TRACK: if(follow){ int r=bleFollowRssi(4000); u.trackRssi=r>-127?r:0; if(r>-127&&t-beepT>(uint32_t)constrain(map(r,-95,-45,1400,130),130,1400)){ beepT=t; beep(r>-60?2800:2000,40); } if(h) dirty=true; } else if(u.busy&&!bleBusy()){ stepsUpdate(); trkMerge(); trkUi(); bleStop(); radioBill(); u.busy=false; dirty=true; lastTouch=t; } break;
    case S_REMOTE: if(h&&u.irFlash){ u.irFlash=u.irFlash>2?u.irFlash-2:0; dirty=true; } break;
    case S_LEARN: { static uint16_t raw[200]; uint16_t n; if(irLearnPoll(raw,n,131)&&t-lastTouch>60&&u.learnState!=2){ lastTouch=t; dirty=true; bool same=capN==1&&n==cap.n; for(int i=0;same&&i<n-1;i++) if(abs((int)raw[i]-cap.us[i])>150+cap.us[i]/4) same=false;
        bool clean=n==67&&raw[2]==560&&raw[1]==4500; if(clean){ cap.n=n; memcpy(cap.us,raw,n*2); } if(clean||(capN&&same)){ learned[u.learnFn]=cap; Preferences p; p.begin("watch",false); p.putBytes("ir",learned,sizeof learned); p.end(); setVals(); u.learnState=2; capN=0; } else { u.learnState=capN?3:1; cap.n=n; memcpy(cap.us,raw,n*2); capN=1; } u.raw=cap.us; u.rawLen=cap.n; } } break;
    case S_SOUND: soundTick(); break; case S_MEMO: memoTick(); break;
    case S_STOPW: u.swMs=swNow(); u.swRun=rt.swRun; memcpy(u.laps,rt.laps,sizeof u.laps); u.lapCount=rt.lapCount; if(rt.swRun) dirty=true; break;
    case S_TIMER: timerUi(); if(h) dirty=true; break;
    case S_PAIR: { PairCfg c=pairCfg(); bool ch=false; uint8_t old=u.pairState; bool more=pairTick(u,c,ch); if(ch){ cfg.alarmOn=c.alarmOn; cfg.alarmH=c.h; cfg.alarmM=c.m; cfg.alarmDays=c.days; cfg.goal=c.goal; cfg.lang=c.lang; cfg.h12=c.h12; cfg.region=c.region; cfg.locSet=c.locSet; cfg.lat=c.lat; cfg.lon=c.lon; strlcpy(cfg.tz,c.tz,sizeof cfg.tz); cfgSave(); cfgApply(); setVals(); dirty=true; } if(u.pairState==3&&old!=3){ rt.lastSync=nowMs(); snd(SND_OK); } if(u.pairState==4&&old!=4) snd(SND_FOUT); if(old!=u.pairState||h) dirty=true; if(!more) go(S_FACE); } break;
    case S_ALARM: if(cfg.sound){ int top=cfg.sound==1?110:180,v=35+(int)((t-scrT0)/200); if(v>top) v=top; if(!M5.Speaker.isPlaying(0)) snd(cfg.tone,v); else M5.Speaker.setVolume(v); } if(t-lastDraw>=1000) dirty=true; if(t-scrT0>60000){ M5.Speaker.stop(); go(S_FACE); } break;   // begint zacht en wordt in een halve minuut harder
    case S_FACE: if(moving()&&uiAnimated(u)&&t-lastDraw>=80) dirty=true; [[fallthrough]];
    default: if(t-lastDraw>=1000||(scr==S_FACE&&u.now.tm_sec!=(int)(nowS()%60))) dirty=true; break; }
}
static void checkDue(){
  uint32_t t=nowS(); if(rt.timerRun&&t>=rt.timerEnd){ rt.timerRun=false; rt.timerLeft=rt.timerTotal; alarmNow(TR("Timer klaar","Timer done")); return; } if(rt.snoozeAt&&t>=rt.snoozeAt){ rt.snoozeAt=0; alarmNow(TR("Wekker","Alarm"),true); return; } int64_t a=nextAlarm(); if(a&&a<=t){ rt.alarmDone=a; rt.snoozeAt=0; alarmNow(TR("Wekker","Alarm"),true); }
}

// ---- Bediening via USB, voor testen: 1 2 = knoppen, ! @ = lang, s = schermafdruk, i = info, z = slaap 8 s ---
static uint32_t drawMs, pushMs, frames;
static void usbCmd(){ while(Serial.available()){ int c=Serial.read(); if(c=='1'||c=='2') key(c-'0',false); else if(c=='!') key(1,true); else if(c=='@') key(2,true);
  else if(c=='s'){ uint8_t* b=(uint8_t*)canvas.getBuffer(); Serial.print("\nSHOT"); for(int o=0;o<64800;){ int w=Serial.write(b+o,min(512,64800-o)); if(w<=0) delay(2); else o+=w; } Serial.flush(); }
  else if(c=='i'){ Serial.printf("\nINFO bord=%d paneel=%dx%d licht=%d bat=%umV usb=%d imu=%d stappen=%u rtc=%d psram=%u heap=%u scherm=%d rms=%.0f netten=%u ble=%u ppm=%.0f wek=%d irq=%d\n",(int)M5.getBoard(),M5.Display.width(),M5.Display.height(),M5.Display.getBrightness(),batteryMv(),usbPower(),rt.imuOk,(unsigned)rt.steps,M5.Rtc.isEnabled(),(unsigned)ESP.getFreePsram(),(unsigned)ESP.getFreeHeap(),scr,micRms,u.netCount,u.devCount,rt.ppm,(int)esp_sleep_get_wakeup_cause(),digitalRead(PIN_IRQ)); }
  else if(c=='p'){ Serial.print("\nPM1"); for(int a=0;a<0x46;a++) if(a<0x1A||a>0x3F) Serial.printf(" %02X=%02X",a,M5.In_I2C.readRegister8(0x6E,a,100000)); Serial.printf("\nIMU int=%02X feat=%02X ctrl=%02X io=%02X map=%02X pwr=%02X irq=%d vrij=%u\n",M5.In_I2C.readRegister8(0x68,0x1C,400000),M5.In_I2C.readRegister8(0x68,0x21,400000),M5.In_I2C.readRegister8(0x68,0x7D,400000),M5.In_I2C.readRegister8(0x68,0x53,400000),M5.In_I2C.readRegister8(0x68,0x56,400000),M5.In_I2C.readRegister8(0x68,0x7C,400000),digitalRead(PIN_IRQ),(unsigned)uxTaskGetStackHighWaterMark(nullptr)); }
  else if(c=='l'){ for(int q=0;q<5;q++){ Serial.printf("\nCODE%d n=%u:",q,learned[q].n); for(int w=0;w<learned[q].n&&w<132;w++) Serial.printf(" %u",learned[q].us[w]); } Serial.printf("\nSTART %u %u %u %u\n",(unsigned)tm_[0],(unsigned)tm_[1],(unsigned)tm_[2],(unsigned)tm_[3]); }
  else if(c=='f'){ static uint32_t f0,t0; uint32_t n=millis(); Serial.printf("\nBEELD teken=%ums stuur=%ums fps=%.1f wijzerplaat=%d thema=%d letter=%d achtergrond=%d beweging=%d nachtrood=%d pols=%d draai=%d\n",(unsigned)drawMs,(unsigned)pushMs,t0?(frames-f0)*1000.f/(n-t0):0.f,cfg.face,cfg.theme,cfg.font,cfg.bg,cfg.motion,cfg.nred,cfg.wrist,cfg.rightArm); f0=frames; t0=n; }
  else if(c=='F'||c=='H'||c=='B'||c=='L'){ int v=Serial.parseInt(); if(c=='F') cfg.face=u.face=v%FACE_COUNT; else if(c=='H'){ cfg.theme=v%THEME_COUNT; redPause=true; } else if(c=='B') cfg.bg=v%BG_COUNT; else cfg.font=v%fontCount(); look(); dirty=true; lastTouch=millis(); }   // alleen kijken, wordt niet bewaard
  else if(c=='V'){ int v=Serial.parseInt(); static int16_t* b; if(!b) b=(int16_t*)ps_malloc(sayRate()*10); int n=sayRender(cfg.lang==L_NL,v/100%24,v%100,b,sayRate()*5); spk(); M5.Speaker.setVolume(lateNow()?130:190); M5.Speaker.playRaw(b,n,sayRate(),false,1,0,true); lastTouch=millis(); } else if(c=='S') snd(Serial.parseInt(),100); else if(c=='G') go((Screen)(Serial.parseInt()%(S_MENUSET+1)));   // V1651 = tijd uitspreken, S4 = klank, G21 = scherm
  else if(c=='c') pm1ClearIrq(); else if(c=='g'){ Preferences q; q.begin("diag",true); Serial.printf("\nHERSTART n=%u %s\n",(unsigned)q.getUInt("n",0),q.getString("h","").c_str()); q.end(); for(int i=0;i<24;i++){ WLog& g=wlog_[(wlogN+i)%24]; if(g.t) Serial.printf("WEK %u sliep=%us oorzaak=%u knop1=%u knop2=%u pols=%u | gewapend=%u irq_vooraf=%u pogingen=%u | pm1=%02X %02X %02X bmi=%02X in=%02X\n",(unsigned)g.t,(unsigned)g.dur,g.why,g.pin&1,g.pin>>1&1,g.pin>>2&1,g.armed,g.irq0,g.tries,g.pm[0],g.pm[1],g.pm[2],g.pm[3],g.pm[4]); } for(int i=0;i<60;i++){ SLog& g=slog[(slogN+i)%60]; if(g.t) Serial.printf("LOG %u ruw=%u totaal=%u ok=%u wek=%u koud=%u usb=%u\n",(unsigned)g.t,(unsigned)g.raw,(unsigned)g.steps,g.ok,g.why,g.cold,g.usb); } } else if(c=='W'){ stepsUpdate(); for(int m=0;m<2;m++){ bool ra=m==0?cfg.rightArm:!cfg.rightArm; imuSetup(cfg.wrist,ra); delay(300);
      for(int k=0;k<12;k++){ bool look=k&1; strcpy(u.msg1,look?TR("KIJK","LOOK"):TR("Arm omlaag","Arm down")); sprintf(u.msg2,TR("ronde %d van 12","round %d of 12"),m*6+k/2+1); uiDraw(canvas,S_MSG,u); canvas.pushSprite(0,0); spk(); M5.Speaker.tone(look?2600:1300,look?250:120); uint32_t e=millis()+3500; int hit=0; while(millis()<e){ int16_t v[3]; if(imuPoll(v)) hit++; Serial.printf("P %d %d %d %d %d %d\n",(int)ra,(int)look,v[0],v[1],v[2],hit); delay(60); } } }
    rt.imuOk=imuSetup(cfg.wrist,cfg.rightArm); rt.stepRaw=0; lastTouch=millis(); dirty=true; Serial.println("KLAAR"); } else if(c=='q'){ uint32_t n=0; bool ok=imuSteps(n); Serial.printf("\nSTAP ok=%d ruw=%u vorige=%u totaal=%u",ok,(unsigned)n,(unsigned)rt.stepRaw,(unsigned)rt.steps); imuDump(); } else if(c=='r') irSelfTest(); else if(c=='M'){ static char mb[40]; uint32_t e=millis()+90000; int good=0,tot=0; while(millis()<e){ uint32_t got=0; int k=irMirror(0xE0E0E01F,&got); tot++; if(k) good++; strcpy(u.msg1,k?TR("Signaal goed!","Signal OK!"):TR("Niets terug","Nothing back")); sprintf(u.msg2,TR("houd wit papier voor de led  %d/%d","hold white paper near the LED  %d/%d"),good,tot); uiDraw(canvas,S_MSG,u); canvas.pushSprite(0,0); delay(350); } irPower(false); lastTouch=millis(); dirty=true; Serial.println("KLAAR"); } else if(c=='R'){ strcpy(u.msg1,TR("Infrarood-opname","Infrared capture")); strcpy(u.msg2,TR("druk op je afstandsbediening","press a remote button")); uiDraw(canvas,S_MSG,u); canvas.pushSprite(0,0); irSniff(60000); lastTouch=millis(); dirty=true; }
  else if(c=='k'){ Serial.print("\nKANAAL"); for(int q=0;q<13;q++) Serial.printf(" %d:%u%%/%u",q+1,u.chanLoad[q],u.chanAps[q]); Serial.printf(" gtv=%u bonds=%d boot=%ums wek=%ums\n",u.gtvState,0,(unsigned)bootMs,(unsigned)wakeMs); }
  else if(c=='T'){ long v=Serial.parseInt(); if(v>1767225600){ timeval q={(time_t)v,0}; settimeofday(&q,nullptr); Serial.println("\nTIJD"); } }
  else if(c=='z'){ rt.timerRun=true; rt.timerTotal=60; rt.timerEnd=nowS()+8; Serial.println("\nSLAAP"); deepSleep(); } } }

static void wakeLog(int why){ WLog& g=wlog_[wlogN%24]; memset(&g,0,sizeof g); g.t=nowS(); g.dur=rt.sleepAt?(nowMs()-rt.sleepAt)/1000:0; g.why=why; uint64_t e=why==ESP_SLEEP_WAKEUP_EXT1?esp_sleep_get_ext1_wakeup_status():0; g.pin=(e>>PIN_KEY1&1)|(e>>PIN_KEY2&1)<<1|(e>>PIN_IRQ&1)<<2; g.armed=slArmed; g.irq0=slIrq; g.tries=slTries; wakeRead(g.pm); wlogN=(wlogN+1)%24; }
static void background(){                                // gewekt door de klok: alleen bijwerken, scherm blijft uit
  setCpuFrequencyMhz(80);
  i2cStart(); pm1Setup(); stepsUpdate(); uint32_t t=nowS(); if(rt.timerRun&&t+1>=rt.timerEnd) return; int64_t a=nextDue(); if(a&&a<=t+1) return;
  bool low=batteryPct(batteryMv())<8; tm l; time_t tt=t; localtime_r(&tt,&l); knownLoad();
  if(cfg.sync&&knownCount&&!low&&(l.tm_hour==4||(l.tm_hour==12&&nowMs()-rt.lastSync>20*3600000LL))&&nowMs()-rt.lastSync>6*3600000LL) doSync();
  if(cfg.trackers&&!nightNow()&&!low&&t+1>=rt.trkNext){ rt.trkNext=t+900; uint32_t m=millis(); bleStart(6000,false); while(bleBusy()&&millis()-m<8000) delay(50); trkMerge(); bleStop(); account((millis()-m)/1000.f,85,rt.mRadio); if(rt.trkAlert>=0&&!rt.trkShown) return; }
  account(millis()/1000.f,30,rt.mScreen); deepSleep();
}
void setup(){
  esp_sleep_wakeup_cause_t why=esp_sleep_get_wakeup_cause(); for(int p:{PIN_KEY1,PIN_KEY2,PIN_IRQ}){ rtc_gpio_deinit((gpio_num_t)p); } pinMode(PIN_KEY1,INPUT_PULLUP); pinMode(PIN_KEY2,INPUT_PULLUP); pinMode(PIN_IRQ,INPUT_PULLUP); cfgLoad(); cfgApply();
  bool cold=rt.magic!=MAGIC||why==ESP_SLEEP_WAKEUP_UNDEFINED; bootWhy=why; bootCold=cold; if(!cold){ i2cStart(); wakeLog(why); drift(); if(why==ESP_SLEEP_WAKEUP_TIMER) background(); }
  Serial.begin(115200); Serial.setTxTimeoutMs(50);
  tm_[0]=millis(); i2cStart(); pm1Wake(); M5.In_I2C.release(); tm_[1]=millis();            // voedingschip eerst wekken, anders wordt het scherm niet gevonden
  auto c=M5.config(); c.internal_imu=false; c.output_power=false; c.clear_display=false; c.led_brightness=0; c.fallback_board=m5::board_t::board_M5StickS3; M5.begin(c); tm_[2]=millis(); displayOn=true; M5.Display.setBrightness(0); M5.Display.setRotation(cfg.rightArm?3:1); M5.BtnA.setHoldThresh(500); M5.BtnB.setHoldThresh(500);
  canvas.setColorDepth(16); canvas.createSprite(240,135); uiInit(); uiReady=true; u.wx=wxRtc; pm1Setup(); knownLoad(); tm_[3]=millis();
  coldBoot=cold;
  if(cold){ memset(&rt,0,sizeof rt); memset(&wxRtc,0,sizeof wxRtc); memset(&npRtc,0,sizeof npRtc); u.wx=wxRtc; rt.magic=MAGIC; rt.yday=-1; rt.trkAlert=-1; Preferences p; p.begin("watch",true); uint32_t t=p.getUInt("t",0); 
    struct tm b={}; char mo[4]; int d,y,h,m,s; sscanf(__DATE__,"%3s %d %d",mo,&d,&y); sscanf(__TIME__,"%d:%d:%d",&h,&m,&s); static const char* MM="JanFebMarAprMayJunJulAugSepOctNovDec"; b.tm_mon=(strstr(MM,mo)-MM)/3; b.tm_mday=d; b.tm_year=y-1900; b.tm_hour=h; b.tm_min=m; b.tm_sec=s; b.tm_isdst=-1; uint32_t bt=mktime(&b)+25; uint32_t now=nowS(); uint32_t best=max(now>1767225600?now:0,max(t,bt)); if(best!=now){ timeval v={(time_t)best,0}; settimeofday(&v,nullptr); }
    time_t tt=best; tm l; localtime_r(&tt,&l); if(p.getShort("yd",-1)==l.tm_yday){ rt.steps=stSaved=p.getUInt("st",0); rt.yday=l.tm_yday; } else stSaved=0; p.end(); { Preferences q; q.begin("diag",false); q.putUInt("n",q.getUInt("n",0)+1); String h=q.getString("h",""); h+=String(best)+":"+String((int)esp_reset_reason())+" "; if(h.length()>300) h=h.substring(h.length()-300); q.putString("h",h); q.end(); }
    rt.lastHour=l.tm_hour; rt.imuOk=imuSetup(cfg.wrist,cfg.rightArm); }
  u.face=cfg.face; setVals(); refresh(); lastTouch=millis();
  if(cold&&knownCount){ strcpy(u.msg1,"StickWatch"); strcpy(u.msg2,TR("tijd gelijkzetten…","setting the time…")); uiDraw(canvas,S_MSG,u); canvas.pushSprite(0,0); M5.Display.setBrightness(LIGHT[cfg.light]); doSync(); refresh(); }
  else if(cold) go(S_PAIR);
  if(rt.trkAlert>=0&&!rt.trkShown&&why==ESP_SLEEP_WAKEUP_TIMER){ rt.trkShown=true; go(S_TRACK); snd(SND_TAG); }
  if(scr!=S_ALARM) checkDue(); uiDraw(canvas,scr,u); canvas.pushSprite(0,0); M5.Display.setBrightness(LIGHT[cfg.light]); lastTouch=bootMs=millis(); setCpuFrequencyMhz(80);      /* op volle snelheid opstarten, daarna zuinig */ if(!cold) wakeMs=bootMs;
}
void loop(){
  static uint32_t awake=0; static bool armed=false; M5.update(); uint32_t t=millis(); if(!awake) awake=t;
  if(!armed){ if(!M5.BtnA.isPressed()&&!M5.BtnB.isPressed()) armed=true; }           // de knop die het horloge wekte telt niet mee
  else { if(M5.BtnA.wasClicked()) key(1,false); if(M5.BtnA.wasHold()) key(1,true); if(M5.BtnB.wasClicked()) key(2,false); if(M5.BtnB.wasHold()) key(2,true); }
  usbCmd(); refresh(); if(scr!=S_ALARM&&u.memoState!=1) checkDue(); tick();
  if(t-awake>=5000){ account((t-awake)/1000.f,(dark?28:28+LIGHT[cfg.light]*0.09f)+(scr==S_FACE&&moving()&&uiAnimated(u)?8:0),rt.mScreen); awake=t; }
  if(dirty&&!dark){ dirty=false; lastDraw=t; u.ms=scr==S_LAMP?t-scrT0+1:moving()?(uint32_t)(nowMs()%3600000LL)+1:0; uiDraw(canvas,scr,u); uint32_t d=millis(); canvas.pushSprite(0,0); drawMs=d-t; pushMs=millis()-d; frames++; }
  if(!onUsb&&u.bat<2&&scr!=S_PAIR&&!usbNow()){ deepSleep(); }
  t=millis(); uint32_t idle=t-lastTouch,lim=OFFS[cfg.off]*1000; bool stay=(coldBoot&&t<45000&&scr==S_FACE)||scr==S_PAIR||scr==S_ALARM||u.busy||(scr==S_WEER&&u.wxState==1)||(scr==S_MEMO&&u.memoState);
  if(scr!=S_FACE) lim=20000; if(scr==S_SOUND||scr==S_CHAN||(scr==S_TRACK&&follow)||(scr==S_GTV&&u.gtvState==0)) lim=120000; if((scr==S_GTV&&u.gtvState==2)||(scr==S_TEL&&u.telState==2)||scr==S_SPOT||scr==S_ZOEK) lim=45000; if((scr==S_TEL&&u.telState==0)||((scr==S_SPOT||scr==S_ZOEK)&&u.spState==0)||(scr==S_ZOEK&&u.zoek)) lim=120000; if(scr==S_LAMP) lim=180000;
  if(!stay&&idle>lim){
    if(scr==S_GUARD){ if(!dark&&idle>30000){ dark=true; M5.Display.setBrightness(0); } }     // wacht loopt door met scherm uit
    else if(onUsb){ if(scr!=S_FACE) go(S_FACE); else if(idle>60000&&M5.Display.getBrightness()>20) M5.Display.setBrightness(20); }   // aan de lader: gedimde klok
    else if(!usbNow()){ leave(); scr=S_FACE; deepSleep(); } }
  else if(!dark&&M5.Display.getBrightness()!=lightNow()) M5.Display.setBrightness(lightNow());
  delay(scr==S_MEMO||scr==S_SOUND||scr==S_PAIR||scr==S_LEARN?2:12);
}
