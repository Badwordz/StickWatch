#include "radio.h"
#include "phone.h"
#include <Arduino.h>
#include <WiFi.h>
#include <esp_wifi.h>
#include <esp_sntp.h>
#include <esp_random.h>
#include <esp_mac.h>
#include <WebServer.h>
#include <DNSServer.h>
#include <Preferences.h>
#include <NimBLEDevice.h>
#include <NimBLEHIDDevice.h>

char gTz[48]="UTC0"; uint8_t gRegion=0;
static void region(){ esp_wifi_set_country_code(gRegion==2?"US":gRegion==1?"NL":"01",true); }   // geldt voor zenden; meeluisteren mag op alle kanalen
Known known[MAX_KNOWN]; uint8_t knownCount=0;
static bool bleOn=false, promisc=false;

void knownLoad(){ Preferences p; p.begin("wifi",true); knownCount=p.getUChar("n",0); if(knownCount>MAX_KNOWN) knownCount=0; if(knownCount) p.getBytes("k",known,sizeof(Known)*knownCount); p.end(); }
static void knownAdd(const char* s,const char* w){            // nieuwste vooraan, zonder dubbelen
  static Known out[MAX_KNOWN]; memset(out,0,sizeof out); strlcpy(out[0].ssid,s,33); strlcpy(out[0].pass,w,65); int n=1;
  for(int i=0;i<knownCount&&n<MAX_KNOWN;i++) if(strcmp(known[i].ssid,s)) out[n++]=known[i];
  memcpy(known,out,sizeof known); knownCount=n; Preferences p; p.begin("wifi",false); p.putUChar("n",n); p.putBytes("k",known,sizeof(Known)*n); p.end();
}
static void modeOnFrame(); static void promiscOff(){ if(promisc){ esp_wifi_set_promiscuous(false); promisc=false; } modeOnFrame(); }
void radioOff(){ promiscOff(); gtvStop(); gbStop(); bleStop(); if(WiFi.getMode()!=WIFI_OFF){ WiFi.scanDelete(); WiFi.disconnect(true); WiFi.mode(WIFI_OFF); } }

// ---- Wifi-scan ----------------------------------------------------------
void wifiScanStart(){ bleStop(); promiscOff(); WiFi.persistent(false); WiFi.mode(WIFI_STA); region(); WiFi.disconnect(); WiFi.scanDelete(); WiFi.scanNetworks(true,true,false,180); }
static uint8_t authOf(wifi_auth_mode_t a){ switch(a){ case WIFI_AUTH_OPEN: return 0; case WIFI_AUTH_WEP: return 1; case WIFI_AUTH_WPA_PSK: return 2; case WIFI_AUTH_WPA2_PSK: case WIFI_AUTH_WPA_WPA2_PSK: return 3; case WIFI_AUTH_WPA2_WPA3_PSK: return 4; case WIFI_AUTH_WPA3_PSK: return 5; case WIFI_AUTH_WPA2_ENTERPRISE: return 6; default: return 7; } }
bool wifiScanPoll(Ui& u){
  int n=WiFi.scanComplete(); if(n==WIFI_SCAN_RUNNING) return false; if(n<0) n=0; int load[13]={0}; u.netCount=0; u.myChan=-1; int best=-127;
  for(int i=0;i<n;i++){ int ch=WiFi.channel(i),r=WiFi.RSSI(i); int w=r>-95?r+95:0; for(int k=-3;k<=3;k++){ int c=ch-1+k; if(c>=0&&c<13) load[c]+=w*(4-abs(k))/4; }
    for(int k=0;k<knownCount;k++) if(WiFi.SSID(i)==known[k].ssid&&r>best){ best=r; u.myChan=ch; }
    if(u.netCount<24){ Net& t=u.nets[u.netCount++]; strlcpy(t.ssid,WiFi.SSID(i).c_str(),33); memcpy(t.bssid,WiFi.BSSID(i),6); t.rssi=r; t.ch=ch; t.auth=authOf(WiFi.encryptionType(i)); } }
  int mx=100; for(int c=0;c<13;c++) if(load[c]>mx) mx=load[c]; for(int c=0;c<13;c++) u.chanLoad[c]=load[c]*100/mx; WiFi.scanDelete(); if(u.sel>=u.netCount) u.sel=0; return true;
}

// ---- Meeluisteren (alleen beheerframes) ----------------------------------
static volatile uint32_t gCount,gTotal; static uint8_t gTarget[6]; static volatile bool gHit;
struct Bs { uint8_t b[6]; char s[33]; }; static Bs bss[24]; static volatile uint8_t bssN;
static uint8_t pmfB[6]; static volatile int8_t pmfR;
static void IRAM_ATTR onFrame(void* buf,wifi_promiscuous_pkt_type_t type){
  if(type!=WIFI_PKT_MGMT) return; auto* p=(wifi_promiscuous_pkt_t*)buf; const uint8_t* d=p->payload; int len=p->rx_ctrl.sig_len-4; if(len<26) return; uint8_t st=d[0]&0xFC;
  if(st==0xC0||st==0xA0){ gCount=gCount+1; gTotal=gTotal+1; memcpy(gTarget,d+16,6); gHit=true; return; }
  if(st!=0x80&&st!=0x50) return; const uint8_t* e=d+36; const uint8_t* end=d+len;
  bool want=!memcmp(d+16,pmfB,6); int k=0; while(k<bssN&&memcmp(bss[k].b,d+16,6)) k++; bool add=k==bssN&&bssN<24; if(want&&pmfR==-1) pmfR=-2;
  while(e+2<=end&&e+2+e[1]<=end){ const uint8_t* v=e+2; uint8_t l=e[1];
    if(e[0]==0&&add&&l<=32){ memcpy(bss[k].b,d+16,6); memcpy(bss[k].s,v,l); bss[k].s[l]=0; bssN=k+1; add=false; }
    if(e[0]==48&&want&&l>=8){ int o=6; int pc=v[o]|v[o+1]<<8; o+=2+4*pc; if(o+2<=l){ int ac=v[o]|v[o+1]<<8; o+=2+4*ac; if(o+2<=l) pmfR=v[o]&0x40?2:v[o]&0x80?1:0; else pmfR=0; } }
    e+=2+l; }
}
static uint32_t pFilter=WIFI_PROMIS_FILTER_MASK_MGMT; static wifi_promiscuous_cb_t pCb=onFrame;
static void listen(uint8_t ch){ if(!promisc){ bleStop(); WiFi.persistent(false); WiFi.mode(WIFI_STA); WiFi.disconnect(); esp_wifi_set_country_code("NL",true); esp_wifi_set_ps(WIFI_PS_NONE); wifi_promiscuous_filter_t f={.filter_mask=pFilter}; esp_wifi_set_promiscuous_filter(&f); esp_wifi_set_promiscuous_rx_cb(pCb); esp_wifi_set_promiscuous(true); promisc=true; } esp_wifi_set_channel(ch,WIFI_SECOND_CHAN_NONE); }
int8_t pmfMeasure(const Net& n){ memcpy(pmfB,n.bssid,6); pmfR=-1; listen(n.ch); uint32_t t=millis(); while(pmfR<0&&millis()-t<600) delay(10); int8_t r=pmfR; memset(pmfB,0,6); promiscOff(); return r<0?-1:r; }
static uint32_t gHop,gSec,gStart,gLock; static uint8_t gCh; static bool gAlertOld;
void guardStart(){ gCount=gTotal=0; gHit=false; bssN=0; gCh=1; gStart=gSec=gHop=millis(); gLock=0; listen(1); }
bool guardTick(Ui& u){
  uint32_t t=millis(); if(gHit){ gHit=false; gLock=t; for(int k=0;k<bssN;k++) if(!memcmp(bss[k].b,gTarget,6)){ strlcpy(u.guardTarget,bss[k].s,33); break; } }
  if(t-gHop>300&&(!gLock||t-gLock>4000)){ gHop=t; gCh=gCh%13+1; listen(gCh); }
  if(t-gSec<1000) return false; gSec+=1000; uint32_t c=gCount; gCount=0; memmove(u.guardHist,u.guardHist+1,12*sizeof(uint16_t)); u.guardHist[12]=c; u.guardRate=c; u.guardTotal=gTotal; u.guardCh=gCh; u.guardSecs=(t-gStart)/1000;
  uint32_t last10=0; for(int i=3;i<13;i++) last10+=u.guardHist[i]; u.guardAlert=last10>=15; return true;   // losse deauths horen bij normaal verkeer
}

static void modeOnFrame(){ pCb=onFrame; pFilter=WIFI_PROMIS_FILTER_MASK_MGMT; }

// ---- Kanaalmeter ----------------------------------------------------------
struct Ap { uint8_t b[6]; uint8_t ch; }; static Ap aps[60]; static volatile uint8_t apN; static volatile uint32_t airUs; static volatile int8_t mine;
static void IRAM_ATTR onAir(void* buf,wifi_promiscuous_pkt_type_t type){
  static const uint16_t leg[16]={10,20,55,110,10,20,55,110,480,240,120,60,540,360,180,90}, mcs[8]={65,130,195,260,390,520,585,650};   // 0,1 Mbit/s
  auto* p=(wifi_promiscuous_pkt_t*)buf; auto& x=p->rx_ctrl; uint32_t rate=x.sig_mode?mcs[x.mcs&7]*(x.cwb?2:1):leg[x.rate&15]; airUs=airUs+(x.sig_mode?40:rate<=110?192:24)+x.sig_len*80/rate;
  if(type!=WIFI_PKT_MGMT) return; const uint8_t* d=p->payload; int len=x.sig_len-4; uint8_t st=d[0]&0xFC; if((st!=0x80&&st!=0x50)||len<38) return;
  const uint8_t *e=d+36,*end=d+len; uint8_t ch=x.channel; const uint8_t* ss=nullptr; uint8_t sl=0; while(e+2<=end&&e+2+e[1]<=end){ if(e[0]==0&&e[1]<=32){ ss=e+2; sl=e[1]; } if(e[0]==3&&e[1]==1) ch=e[2]; e+=2+e[1]; }
  if(ch<1||ch>13) return; int k=0; while(k<apN&&memcmp(aps[k].b,d+16,6)) k++; if(k<60){ if(k==apN){ memcpy(aps[k].b,d+16,6); apN=k+1; } aps[k].ch=ch; }
  if(ss&&sl) for(int i=0;i<knownCount;i++) if(strlen(known[i].ssid)==sl&&!memcmp(known[i].ssid,ss,sl)) mine=ch;
}
static float busy_[13]; static uint8_t cCh, cSweep; static uint32_t cT;
void chanStart(){ promiscOff(); pCb=onAir; pFilter=WIFI_PROMIS_FILTER_MASK_MGMT|WIFI_PROMIS_FILTER_MASK_DATA|WIFI_PROMIS_FILTER_MASK_CTRL; apN=0; mine=-1; memset(busy_,0,sizeof busy_); cCh=0; cSweep=0; listen(1); airUs=0; cT=micros(); }
bool chanTick(Ui& u){                                  // 150 ms per kanaal, hele ronde in 2 seconden
  uint32_t el=micros()-cT; if(el<150000) return false; float b=100.f*airUs/el; if(b>100) b=100; busy_[cCh]=cSweep?busy_[cCh]*.6f+b*.4f:b;
  u.chanLoad[cCh]=busy_[cCh]+.5f; memset(u.chanAps,0,13); for(int i=0;i<apN;i++) if(u.chanAps[aps[i].ch-1]<99) u.chanAps[aps[i].ch-1]++; u.myChan=mine; u.chanNow=cCh;
  float bs=1e9f; for(int k:{0,5,10}){ float t=0; for(int i=k-2;i<=k+2;i++) if(i>=0&&i<13) t+=(busy_[i]+u.chanAps[i]*1.5f)*(3-abs(i-k))/3.f; if(t<bs-.5f){ bs=t; u.chanBest=k; } }
  if(++cCh>12){ cCh=0; if(cSweep<200) cSweep++; } listen(cCh+1); airUs=0; cT=micros(); return cSweep>0; }

// ---- Google TV (bluetooth HID) ---------------------------------------------
static bool gtvOn=false, isPhone=false; static volatile bool gUp=false,gPair=false,gNew=false; static NimBLEHIDDevice* hid; static NimBLECharacteristic* hin; static uint16_t gConn=0xFFFF;
static uint8_t HMAP[]={0x05,0x0C,0x09,0x01,0xA1,0x01,0x85,0x01,0x15,0x00,0x26,0xFF,0x03,0x19,0x00,0x2A,0xFF,0x03,0x75,0x10,0x95,0x01,0x81,0x00,0xC0};
static uint8_t HMAP2[]={0x05,0x0C,0x09,0x01,0xA1,0x01,0x85,0x01,0x15,0x00,0x26,0xFF,0x03,0x19,0x00,0x2A,0xFF,0x03,0x75,0x10,0x95,0x01,0x81,0x00,0xC0,          // mediaknoppen
  0x05,0x01,0x09,0x06,0xA1,0x01,0x85,0x02,0x05,0x07,0x19,0xE0,0x29,0xE7,0x15,0x00,0x25,0x01,0x75,0x01,0x95,0x08,0x81,0x02,0x95,0x01,0x75,0x08,0x81,0x01,0x95,0x06,0x75,0x08,0x15,0x00,0x25,0x65,0x19,0x00,0x29,0x65,0x81,0x00,0xC0};   // toetsenbord, voor de pijltjestoets
static NimBLECharacteristic* hkb; static NimBLEAddress telA; static bool telHas=false,telRd=false; static volatile bool telNew=false;   // de gekoppelde telefoon; alle andere koppelingen zijn van de tv
static void telLoad(){ if(telRd) return; telRd=true; uint8_t b[7]; Preferences p; p.begin("ble",true); if(p.getBytes("tel",b,7)==7){ telA=NimBLEAddress(b+1,b[0]); telHas=true; } p.end(); }
static void telSave(){ uint8_t b[7]; b[0]=telA.getType(); memcpy(b+1,telA.getVal(),6); Preferences p; p.begin("ble",false); if(telHas) p.putBytes("tel",b,7); else p.remove("tel"); p.end(); }
static bool isTel(const NimBLEAddress& a){ return telHas&&a==telA; }
static bool myBond(const NimBLEAddress& a){ return NimBLEDevice::isBonded(a)&&isTel(a)==isPhone; }
static int myBonds(){ int n=0; for(int i=0;i<NimBLEDevice::getNumBonds();i++) if(isTel(NimBLEDevice::getBondedAddress(i))==isPhone) n++; return n; }
class GtvCb: public NimBLEServerCallbacks {
  void onConnect(NimBLEServer* s,NimBLEConnInfo& i) override { gConn=i.getConnHandle(); if(!gPair&&!myBond(i.getIdAddress())){ s->disconnect(gConn); return; } NimBLEDevice::startSecurity(gConn); }   // alleen de gekoppelde tv of telefoon mag verbinden
  void onDisconnect(NimBLEServer*,NimBLEConnInfo&,int) override { gUp=false; gNew=true; }
  void onAuthenticationComplete(NimBLEConnInfo& i) override { if(i.isEncrypted()){ if(isPhone&&gPair){ telA=i.getIdAddress(); telHas=true; telNew=true; } gUp=true; gPair=false; } gNew=true; } };
static GtvCb gtvCb;
static void hidStart(Ui& u,bool phone){
  const char* nm=phone?"StickWatch Phone":"StickWatch"; radioOff(); telLoad(); isPhone=phone; NimBLEDevice::init(nm); if(phone) ownAddr(1); else NimBLEDevice::setOwnAddrType(BLE_OWN_ADDR_PUBLIC); gtvOn=true; gUp=false; gNew=true; NimBLEDevice::setPower(3); NimBLEDevice::setSecurityAuth(true,false,true); NimBLEDevice::setSecurityIOCap(BLE_HS_IO_NO_INPUT_OUTPUT); gPair=myBonds()==0;
  auto* s=NimBLEDevice::createServer(); s->setCallbacks(&gtvCb,false); s->advertiseOnDisconnect(true); hid=new NimBLEHIDDevice(s); hid->setManufacturer("StickWatch"); hid->setPnp(0x02,0x303A,phone?0x8254:0x8253,0x0100); hid->setHidInfo(0x00,0x03); if(phone) hid->setReportMap(HMAP2,sizeof HMAP2); else hid->setReportMap(HMAP,sizeof HMAP); hin=hid->getInputReport(1); hkb=phone?hid->getInputReport(2):nullptr; hid->setBatteryLevel(u.bat); s->start();
  auto* a=NimBLEDevice::getAdvertising(); a->setAppearance(phone?0x03C0:0x03C1); a->addServiceUUID(hid->getHidService()->getUUID()); a->enableScanResponse(true); a->setName(nm); a->start();
}
void gtvStart(Ui& u){ hidStart(u,false); }
void telStart(Ui& u){ hidStart(u,true); }
bool gtvTick(Ui& u){ uint8_t st=gUp?2:gPair?0:1; bool ch=gNew||st!=u.gtvState; gNew=false; u.gtvState=st; return ch; }
bool telTick(Ui& u){ if(telNew){ telNew=false; telSave(); } uint8_t st=gUp?2:gPair?0:1; bool ch=gNew||st!=u.telState; gNew=false; u.telState=st; return ch; }
bool gtvKey(uint8_t f){ static const uint16_t us[12]={0x30,0xE9,0xEA,0xE2,0x223,0x224,0x41,0xCD,0x44,0x42,0x43,0x45}; if(!gUp||f>11) return false; uint8_t r[2]={(uint8_t)us[f],(uint8_t)(us[f]>>8)}; bool ok=hin->notify(r,2); delay(f==0?120:35); r[0]=r[1]=0; return hin->notify(r,2)&&ok; }
bool telKey(uint8_t f){ static const uint16_t us[7]={0xB6,0xCD,0xB5,0xE9,0xEA,0xE2,0xE9}; if(!gUp||f>7) return false;      // camera: volume + is op vrijwel elke telefoon de ontspanknop
  if(f==7){ uint8_t k[8]={0,0,0x4F,0,0,0,0,0}; bool ok=hkb->notify(k,8); delay(35); k[2]=0; return hkb->notify(k,8)&&ok; } uint8_t r[2]={(uint8_t)us[f],0}; bool ok=hin->notify(r,2); delay(35); r[0]=0; return hin->notify(r,2)&&ok; }
void gtvForget(){ if(!gtvOn) return; for(int i=NimBLEDevice::getNumBonds()-1;i>=0;i--){ NimBLEAddress a=NimBLEDevice::getBondedAddress(i); if(isTel(a)==isPhone) NimBLEDevice::deleteBond(a); } if(isPhone){ telHas=false; telNew=false; telSave(); } gPair=true; gUp=false; gNew=true; auto* s=NimBLEDevice::getServer(); if(s->getConnectedCount()) s->disconnect(gConn); else NimBLEDevice::getAdvertising()->start(); }
void telForget(){ gtvForget(); }
void gtvStop(){ if(!gtvOn) return; gtvOn=false; auto* s=NimBLEDevice::getServer(); s->advertiseOnDisconnect(false); NimBLEDevice::getAdvertising()->stop(); if(s->getConnectedCount()){ s->disconnect(gConn); delay(80); } NimBLEDevice::deinit(true); delete hid; hid=nullptr; hin=nullptr; hkb=nullptr; gUp=false; if(telNew){ telNew=false; telSave(); } }

// ---- Bluetooth LE --------------------------------------------------------
const char* tagName(uint8_t t){ switch(t){ case TAG_FINDMY: return TR("Find My-tag","Find My tag"); case TAG_SMART: return "SmartTag"; case TAG_TILE: return "Tile"; case TAG_GOOGLE: return TR("Google-tag","Google tag"); case TAG_OTHER: return TR("Volgtag","Tracker tag"); default: return ""; } }
Seen seen[12]; volatile uint8_t seenCount; static Dev list_[24]; static uint8_t listA[24][6]; static volatile uint8_t listN; static uint8_t folA[6]; static volatile int folR=-127; static volatile uint32_t folT; static bool fol;
static uint8_t tagOf(const NimBLEAdvertisedDevice* d,char* kind){
  if(d->haveManufacturerData()){ std::string m=d->getManufacturerData(); if(m.size()>=3){ uint16_t id=(uint8_t)m[0]|(uint8_t)m[1]<<8; uint8_t t=m[2];
    if(id==0x004C){ if(t==0x12&&m.size()>=4&&(uint8_t)m[3]==0x19){ strcpy(kind,TR("Find My-tag, los","Find My tag, separated")); return TAG_FINDMY; } strcpy(kind,t==0x12?TR("Find My, bij eigenaar","Find My, with owner"):t==0x07?"AirPods":t==0x02?"iBeacon":t==0x09?"AirPlay":TR("Apple-apparaat","Apple device")); return 0; }
    if(id==0x0006) strcpy(kind,TR("Windows-apparaat","Windows device")); else if(id==0x0075) strcpy(kind,TR("Samsung-apparaat","Samsung device")); else if(id==0x00E0) strcpy(kind,TR("Google-apparaat","Google device")); } }
  auto has=[&](uint16_t u){ NimBLEUUID x(u); if(d->isAdvertisingService(x)) return true; for(int i=0;i<d->getServiceDataCount();i++) if(d->getServiceDataUUID(i)==x) return true; return false; };
  if(has(0xFD5A)){ strcpy(kind,"Samsung SmartTag"); return TAG_SMART; } if(has(0xFEED)||has(0xFD84)){ strcpy(kind,TR("Tile-tag","Tile tag")); return TAG_TILE; } if(has(0xFCB2)){ strcpy(kind,TR("Volgtag, los","Tracker tag, separated")); return TAG_OTHER; }
  if(has(0xFEAA)){ std::string s=d->getServiceData(NimBLEUUID((uint16_t)0xFEAA)); if(s.size()&&(((uint8_t)s[0]&0xFE)==0x40)){ strcpy(kind,TR("Google-volgtag","Google tracker tag")); return TAG_GOOGLE; } }
  if(has(0x180D)) strcpy(kind,TR("hartslagmeter","heart rate sensor")); else if(has(0xFE2C)) strcpy(kind,TR("Android-accessoire","Android accessory")); return 0;
}
class ScanCb: public NimBLEScanCallbacks { void onResult(const NimBLEAdvertisedDevice* d) override {
  uint8_t a[6]; memcpy(a,d->getAddress().getVal(),6); int r=d->getRSSI(); if(r>-1) r=-1; if(fol){ if(!memcmp(a,folA,6)){ folR=r; folT=millis(); } return; }
  int i=0; while(i<listN&&memcmp(listA[i],a,6)) i++; bool nw=i==listN; if(nw&&listN>=24) return; Dev& v=list_[i]; char k[52]=""; uint8_t tag=tagOf(d,k);
  if(nw){ memset(&v,0,sizeof v); memcpy(listA[i],a,6); } v.rssi=r; if(d->haveName()) strlcpy(v.name,d->getName().c_str(),24); if(!v.name[0]) sprintf(v.name,"%02X:%02X:%02X:%02X:%02X:%02X",a[5],a[4],a[3],a[2],a[1],a[0]);
  if(k[0]) strlcpy(v.kind,k,52); else if(!v.kind[0]) strcpy(v.kind,d->getAddress().getType()==0||(a[5]&0xC0)==0xC0?TR("vast adres","fixed address"):TR("wisselend adres","rotating address")); v.warn=v.warn||tag; if(nw) listN=listN+1;
  if(tag){ int s=0; while(s<seenCount&&memcmp(seen[s].addr,a,6)) s++; if(s<12){ memcpy(seen[s].addr,a,6); seen[s].tag=tag; seen[s].rssi=r; if(s==seenCount) seenCount=seenCount+1; } }
} };
static ScanCb scanCb;
static void bleBegin(){ if(bleOn) return; promiscOff(); if(WiFi.getMode()!=WIFI_OFF) WiFi.mode(WIFI_OFF); NimBLEDevice::init(""); NimBLEDevice::setOwnAddrType(BLE_OWN_ADDR_PUBLIC); bleOn=true; }
void bleStart(uint32_t ms,bool active){ bleBegin(); auto* s=NimBLEDevice::getScan(); if(s->isScanning()) s->stop(); fol=false; listN=0; seenCount=0; s->setScanCallbacks(&scanCb,true); s->setDuplicateFilter(0); s->setMaxResults(0); s->setActiveScan(active); s->setInterval(100); s->setWindow(95); s->start(ms,false,true); }
bool bleBusy(){ return bleOn&&NimBLEDevice::getScan()->isScanning(); }
void bleFill(Ui& u){ uint8_t n=listN; uint8_t ix[24]; for(int i=0;i<n;i++) ix[i]=i; for(int i=1;i<n;i++) for(int j=i;j>0&&(list_[ix[j]].warn>list_[ix[j-1]].warn||(list_[ix[j]].warn==list_[ix[j-1]].warn&&list_[ix[j]].rssi>list_[ix[j-1]].rssi));j--) std::swap(ix[j],ix[j-1]); for(int i=0;i<n;i++) u.devs[i]=list_[ix[i]]; u.devCount=n; if(u.sel>=n) u.sel=0; }
void bleFollow(const uint8_t* a){ bleStart(0,false); memcpy(folA,a,6); folT=0; fol=true; }
int bleFollowRssi(uint32_t age){ return folT&&millis()-folT<age?folR:-127; }
void bleStop(){ if(!bleOn) return; NimBLEDevice::getScan()->stop(); NimBLEDevice::deinit(true); bleOn=false; fol=false; }

// ---- Tijd ----------------------------------------------------------------
static bool waitConn(uint32_t ms){ uint32_t t=millis(); while(millis()-t<ms){ if(WiFi.status()==WL_CONNECTED) return true; delay(50); } return false; }
bool wifiConnectKnown(uint32_t ms,char* name){
  if(!knownCount) return false; bleStop(); promiscOff(); WiFi.persistent(false); WiFi.mode(WIFI_STA); region(); int n=WiFi.scanNetworks(false,true,false,150); int best=-1,br=-127; for(int i=0;i<n;i++) for(int k=0;k<knownCount;k++) if(WiFi.SSID(i)==known[k].ssid&&WiFi.RSSI(i)>br){ br=WiFi.RSSI(i); best=k; } WiFi.scanDelete();
  if(best<0) best=0; WiFi.begin(known[best].ssid,known[best].pass[0]?known[best].pass:nullptr); if(name) strlcpy(name,known[best].ssid,33); return waitConn(ms);
}
bool timeSync(uint32_t ms){ if(esp_sntp_enabled()) esp_sntp_stop(); sntp_set_sync_status(SNTP_SYNC_STATUS_RESET); configTzTime(gTz,"pool.ntp.org","time.cloudflare.com"); uint32_t t=millis(); while(millis()-t<ms){ if(sntp_get_sync_status()==SNTP_SYNC_STATUS_COMPLETED){ esp_sntp_stop(); return true; } delay(50); } esp_sntp_stop(); return false; }

// ---- Koppelen ------------------------------------------------------------
static WebServer* web; static DNSServer* dns; static String netJson; static uint32_t pairT0,connT0; static int pairSt; static char wantS[33],wantP[65]; static bool cfgNew; static PairCfg pc;
static const char PAGE[] PROGMEM=R"HTML(<!doctype html><html lang="en"><head><meta charset="utf-8"><meta name="viewport" content="width=device-width,initial-scale=1"><title>StickWatch</title><style>
*{box-sizing:border-box}body{margin:0;background:#C9D3D6;color:#14161A;font:17px/1.4 system-ui,sans-serif}main{max-width:480px;margin:auto;padding:24px 16px 48px}h1{font-size:32px;line-height:1.05;margin:0 0 6px}h2{font-size:21px;margin:32px 0 8px}p{margin:0 0 14px}small{color:#46525A}
#l{display:grid;gap:2px;border-radius:14px;overflow:hidden}#l button{display:flex;justify-content:space-between;gap:12px;width:100%;padding:15px 16px;border:0;background:#fff;color:inherit;font:inherit;font-weight:600;text-align:left}#l button[aria-pressed=true]{background:#7CC4F2}#l span{font-weight:400;color:#46525A;white-space:nowrap}
label{display:block;margin:14px 0 4px;font-weight:600}input,select{width:100%;padding:13px;border:1px solid #7C8A92;border-radius:10px;font-size:17px;background:#fff;color:#14161A}.go{width:100%;margin-top:18px;padding:16px;border:0;border-radius:12px;background:#14161A;color:#fff;font:700 18px system-ui}.m{margin-top:16px;font-weight:600}.c{display:flex;align-items:center;gap:10px}.c input{width:24px;height:24px}</style></head><body><main>
<h1 data-t="0">Choose your Wi-Fi network</h1><p data-t="1">The watch only sees 2.4 GHz networks.</p><div id="l"></div>
<form id="f"><label for="s" data-t="2">Network name</label><input id="s" maxlength="32" autocomplete="off" autocapitalize="none" required><label for="p" data-t="3">Password</label><input id="p" type="password" maxlength="64" autocomplete="off"><label class="c"><input type="checkbox" id="v"><span data-t="4">Show password</span></label><button class="go" data-t="5">Connect</button><div id="m" class="m" role="status"></div></form>
<h2 data-t="6">Watch settings</h2><form id="g"><label for="la" data-t="7">Language</label><select id="la"></select><label for="h" data-t="8">Clock</label><select id="h"><option value="0" data-t="9">24 hours</option><option value="1" data-t="10">12 hours</option></select>
<label class="c"><input type="checkbox" id="ao"><span data-t="11">Alarm on</span></label><label for="at" data-t="12">Time</label><input id="at" type="time" required><label for="ad" data-t="13">Days</label><select id="ad"><option value="62" data-t="14">Monday to Friday</option><option value="127" data-t="15">Every day</option><option value="65" data-t="16">Saturday and Sunday</option></select>
<label for="go" data-t="17">Step goal</label><input id="go" type="number" min="1000" max="50000" step="500" required><label for="lo" data-t="18">Location for the weather and sunrise</label><input id="lo" inputmode="text" autocomplete="off"><small data-t="19">Latitude, longitude. Only sent to Open-Meteo, to get the weather.</small><button class="go" data-t="20">Save</button><div id="n" class="m" role="status"></div></form>
<p style="margin-top:28px"><small><span data-t="21">Time zone from your phone:</span> <span id="zn"></span> · StickWatch <span id="ve"></span></small></p>
<script>const $=i=>document.getElementById(i),post=(u,o)=>fetch(u,{method:'POST',body:new URLSearchParams(o)});
const LN=["English","Nederlands","Deutsch","Français","Polski","Norsk","Dansk","Svenska","中文","日本語","한국어"],LC=["en","nl","de","fr","pl","no","da","sv","zh","ja","ko"],
X=[0,
["Kies je wifi-netwerk","Het horloge ziet alleen 2,4 GHz-netwerken.","Netwerknaam","Wachtwoord","Wachtwoord tonen","Koppelen","Instellingen van het horloge","Taal","Klok","24 uur","12 uur","Wekker aan","Tijd","Dagen","Maandag t/m vrijdag","Elke dag","Zaterdag en zondag","Stappendoel","Plaats voor het weer en de zon","Breedtegraad, lengtegraad. Gaat alleen naar Open-Meteo, om het weer op te halen.","Opslaan","Tijdzone van je telefoon:"],
["Wähle dein WLAN","Die Uhr sieht nur 2,4-GHz-Netze.","Netzwerkname","Passwort","Passwort anzeigen","Verbinden","Einstellungen der Uhr","Sprache","Uhr","24 Stunden","12 Stunden","Wecker an","Zeit","Tage","Montag bis Freitag","Jeden Tag","Samstag und Sonntag","Schrittziel","Ort für Wetter und Sonnenaufgang","Breitengrad, Längengrad. Geht nur an Open-Meteo, um das Wetter zu laden.","Speichern","Zeitzone deines Handys:"],
["Choisis ton réseau Wi-Fi","La montre ne voit que les réseaux 2,4 GHz.","Nom du réseau","Mot de passe","Afficher le mot de passe","Connecter","Réglages de la montre","Langue","Horloge","24 heures","12 heures","Réveil activé","Heure","Jours","Du lundi au vendredi","Tous les jours","Samedi et dimanche","Objectif de pas","Lieu pour la météo et le soleil","Latitude, longitude. Envoyées seulement à Open-Meteo, pour la météo.","Enregistrer","Fuseau horaire du téléphone :"],
["Wybierz swoją sieć Wi-Fi","Zegarek widzi tylko sieci 2,4 GHz.","Nazwa sieci","Hasło","Pokaż hasło","Połącz","Ustawienia zegarka","Język","Zegar","24 godziny","12 godzin","Budzik włączony","Godzina","Dni","Od poniedziałku do piątku","Codziennie","Sobota i niedziela","Cel kroków","Miejsce dla pogody i słońca","Szerokość, długość geograficzna. Trafia tylko do Open-Meteo, aby pobrać pogodę.","Zapisz","Strefa czasowa telefonu:"],
["Velg Wi-Fi-nettverket ditt","Klokken ser bare 2,4 GHz-nettverk.","Nettverksnavn","Passord","Vis passord","Koble til","Innstillinger for klokken","Språk","Klokke","24 timer","12 timer","Alarm på","Tid","Dager","Mandag til fredag","Hver dag","Lørdag og søndag","Skrittmål","Sted for vær og soloppgang","Breddegrad, lengdegrad. Sendes bare til Open-Meteo for å hente været.","Lagre","Tidssone fra telefonen:"],
["Vælg dit Wi-Fi-netværk","Uret ser kun 2,4 GHz-netværk.","Netværksnavn","Adgangskode","Vis adgangskode","Forbind","Urets indstillinger","Sprog","Ur","24 timer","12 timer","Alarm til","Tid","Dage","Mandag til fredag","Hver dag","Lørdag og søndag","Skridtmål","Sted til vejr og solopgang","Breddegrad, længdegrad. Sendes kun til Open-Meteo for at hente vejret.","Gem","Tidszone fra telefonen:"],
["Välj ditt wifi-nätverk","Klockan ser bara 2,4 GHz-nätverk.","Nätverksnamn","Lösenord","Visa lösenord","Anslut","Klockans inställningar","Språk","Klocka","24 timmar","12 timmar","Alarm på","Tid","Dagar","Måndag till fredag","Varje dag","Lördag och söndag","Stegmål","Plats för väder och soluppgång","Latitud, longitud. Skickas bara till Open-Meteo för att hämta vädret.","Spara","Tidszon från telefonen:"],
["选择你的 Wi-Fi 网络","手表只能看到 2.4 GHz 网络。","网络名称","密码","显示密码","连接","手表设置","语言","时钟","24 小时制","12 小时制","开启闹钟","时间","日期","周一至周五","每天","周六和周日","步数目标","天气和日出日落的位置","纬度, 经度。仅发送给 Open-Meteo 以获取天气。","保存","手机的时区："],
["Wi-Fi ネットワークを選択","時計は 2.4 GHz のみ対応しています。","ネットワーク名","パスワード","パスワードを表示","接続","時計の設定","言語","時計の表示","24 時間","12 時間","アラームをオン","時刻","曜日","月曜～金曜","毎日","土曜と日曜","歩数の目標","天気と日の出の場所","緯度, 経度。天気の取得のため Open-Meteo にのみ送信します。","保存","スマホのタイムゾーン："],
["Wi-Fi 네트워크 선택","시계는 2.4 GHz 네트워크만 볼 수 있어요.","네트워크 이름","비밀번호","비밀번호 표시","연결","시계 설정","언어","시계","24시간","12시간","알람 켜기","시간","요일","월요일~금요일","매일","토요일과 일요일","걸음 목표","날씨와 일출 위치","위도, 경도. 날씨를 받기 위해 Open-Meteo에만 전송됩니다.","저장","휴대폰 시간대:"]],
S=[
["open","strong","good","weak","Connecting… look at your watch.","Done. You can close this page.","That did not work. Check the password.","Saved.","Not saved, please try again.","Enter the location like this: 52.1, 5.3"],
["open","sterk","goed","zwak","Verbinden… kijk op je horloge.","Gelukt. Je kunt deze pagina sluiten.","Niet gelukt. Controleer het wachtwoord.","Opgeslagen.","Niet opgeslagen, probeer opnieuw.","Vul de plaats zo in: 52.1, 5.3"],
["offen","stark","gut","schwach","Verbinden… schau auf deine Uhr.","Fertig. Du kannst diese Seite schließen.","Das hat nicht geklappt. Prüfe das Passwort.","Gespeichert.","Nicht gespeichert, bitte erneut versuchen.","Gib den Ort so ein: 52.1, 5.3"],
["ouvert","fort","bon","faible","Connexion… regarde ta montre.","Terminé. Tu peux fermer cette page.","Échec. Vérifie le mot de passe.","Enregistré.","Non enregistré, réessaie.","Saisis le lieu ainsi : 52.1, 5.3"],
["otwarta","silny","dobry","słaby","Łączenie… spójrz na zegarek.","Gotowe. Możesz zamknąć tę stronę.","Nie udało się. Sprawdź hasło.","Zapisano.","Nie zapisano, spróbuj ponownie.","Wpisz miejsce tak: 52.1, 5.3"],
["åpent","sterkt","bra","svakt","Kobler til… se på klokken.","Ferdig. Du kan lukke denne siden.","Det gikk ikke. Sjekk passordet.","Lagret.","Ikke lagret, prøv igjen.","Skriv stedet slik: 52.1, 5.3"],
["åbent","stærkt","godt","svagt","Forbinder… se på uret.","Færdig. Du kan lukke denne side.","Det lykkedes ikke. Tjek adgangskoden.","Gemt.","Ikke gemt, prøv igen.","Skriv stedet sådan: 52.1, 5.3"],
["öppet","starkt","bra","svagt","Ansluter… titta på klockan.","Klart. Du kan stänga sidan.","Det gick inte. Kontrollera lösenordet.","Sparat.","Inte sparat, försök igen.","Skriv platsen så här: 52.1, 5.3"],
["开放","强","良好","弱","正在连接… 请看手表。","完成。可以关闭此页面。","连接失败。请检查密码。","已保存。","未保存，请重试。","请这样输入位置：52.1, 5.3"],
["オープン","強い","良好","弱い","接続中… 時計を見てください。","完了しました。このページを閉じられます。","接続できませんでした。パスワードを確認してください。","保存しました。","保存できませんでした。もう一度お試しください。","場所はこのように入力：52.1, 5.3"],
["개방","강함","좋음","약함","연결 중… 시계를 보세요.","완료되었습니다. 이 페이지를 닫아도 됩니다.","연결하지 못했습니다. 비밀번호를 확인하세요.","저장했습니다.","저장하지 못했습니다. 다시 시도하세요.","위치는 이렇게 입력하세요: 52.1, 5.3"]],T=[...document.querySelectorAll('[data-t]')],EN=T.map(e=>e.textContent);
let L=0,D={nets:[]},zone='';try{zone=Intl.DateTimeFormat().resolvedOptions().timeZone||''}catch(e){}
/*TZ*/function posix(){const off=t=>-new Date(t).getTimezoneOffset(),p=n=>String(n).padStart(2,'0'),nm=o=>'<'+(o<0?'-':'+')+p(Math.floor(Math.abs(o)/60))+(o%60?p(Math.abs(o)%60):'')+'>',of=o=>(o>0?'-':'')+Math.floor(Math.abs(o)/60)+(o%60?':'+p(Math.abs(o)%60):''),Y=new Date().getFullYear(),H=36e5;
const year=y=>{const r=[];for(let t=Date.UTC(y,0,1),e=Date.UTC(y+1,0,1);t<e;t+=24*H){let a=t,b=t+24*H;if(off(a)==off(b))continue;while(b-a>6e4){const m=(a+b)/2;off(m)==off(a)?a=m:b=m}b=Math.round(b/9e5)*9e5;const w=new Date(b+off(a)*6e4);r.push({f:off(a),t:off(b),m:w.getUTCMonth()+1,d:w.getUTCDate(),n:w.getUTCDay(),h:w.getUTCHours(),i:w.getUTCMinutes(),e:new Date(Date.UTC(w.getUTCFullYear(),w.getUTCMonth()+1,0)).getUTCDate()})}return r};
const now=year(Y);if(now.length!=2)return nm(off(Date.now()))+of(off(Date.now()));const all=[];for(let y=Y;y<Y+7;y++){const q=year(y);if(q.length==2)all.push(q)}
const rule=k=>{const x=now[k],last=all.every(q=>q[k].d+7>q[k].e);return'M'+x.m+'.'+(last?5:Math.ceil(x.d/7))+'.'+x.n+'/'+x.h+(x.i?':'+p(x.i):'')},s=now[0].t>now[0].f?0:1;return nm(now[s].f)+of(now[s].f)+nm(now[s].t)+of(now[s].t)+','+rule(s)+','+rule(1-s)}/*END*/
function text(){T.forEach((e,i)=>e.textContent=L?X[L][i]:EN[i]);document.documentElement.lang=LC[L];$('l').textContent='';D.nets.forEach(n=>{const b=document.createElement('button');b.type='button';b.textContent=n.s;const t=document.createElement('span');t.textContent=(n.o?S[L][0]+' · ':'')+S[L][n.r>-55?1:n.r>-70?2:3];b.append(t);b.setAttribute('aria-pressed',$('s').value===n.s);b.onclick=()=>{$('s').value=n.s;document.querySelectorAll('#l button').forEach(x=>x.setAttribute('aria-pressed',x===b));$('p').focus()};$('l').append(b)})}
function common(){const o={la:$('la').value,h:$('h').value,z:posix(),rg:/^(America|US|Canada)\/|Honolulu/.test(zone)?2:1};const q=$('lo').value.split(/[,;\s]+/).map(Number);if(q.length>1&&isFinite(q[0])&&isFinite(q[1])&&Math.abs(q[0])<=90&&Math.abs(q[1])<=180&&$('lo').value.trim()){o.lat=q[0];o.lon=q[1]}return o}
LN.forEach((n,i)=>$('la').add(new Option(n,i)));L=Math.max(0,LC.indexOf(navigator.language.slice(0,2).toLowerCase().replace(/nb|nn/,'no')));$('zn').textContent=zone||posix();text();
fetch('/info').then(r=>r.json()).then(d=>{D=d;if(d.set){L=S[d.la]?d.la:0;$('la').value=d.la;$('h').value=d.h;$('lo').value=d.lat+', '+d.lon}else{$('la').value=L;let h=0;try{h=new Intl.DateTimeFormat(navigator.language,{hour:'numeric'}).resolvedOptions().hour12?1:0}catch(e){}$('h').value=h;const y=new Date().getFullYear(),a=-new Date(y,0,1).getTimezoneOffset(),b=-new Date(y,6,1).getTimezoneOffset();$('lo').value=/Amsterdam/.test(zone)?'52.1, 5.3':(a>b?-33:45)+', '+Math.max(-180,Math.min(a,b)/4)}
$('ao').checked=d.on;$('at').value=d.t;$('ad').value=d.d;$('go').value=d.g;$('ve').textContent=d.v;text()});
$('la').onchange=()=>{L=+$('la').value;text()};$('v').onchange=()=>$('p').type=$('v').checked?'text':'password';
$('f').onsubmit=async e=>{e.preventDefault();$('m').textContent=S[L][4];await post('/wifi',{s:$('s').value,p:$('p').value,...common()}).catch(()=>{});let i=0;const h=setInterval(async()=>{if(++i>25)return clearInterval(h);try{const r=await(await fetch('/status')).text();if(r=='3'){$('m').textContent=S[L][5];clearInterval(h)}if(r=='4'){$('m').textContent=S[L][6];clearInterval(h)}}catch(x){}},1000)};
$('g').onsubmit=async e=>{e.preventDefault();const c=common();if(!('lat'in c)){$('n').textContent=S[L][9];return}const r=await post('/cfg',{on:$('ao').checked?1:0,t:$('at').value,d:$('ad').value,g:$('go').value,...c}).catch(()=>0);$('n').textContent=S[L][r&&r.ok?7:8]};</script></main></body></html>)HTML";
static void jstr(String& o,const char* s){ o+='"'; for(;*s;s++){ uint8_t c=*s; if(c=='"'||c=='\\'){ o+='\\'; o+=(char)c; } else if(c<0x20){ char b[8]; sprintf(b,"\\u%04x",c); o+=b; } else o+=(char)c; } o+='"'; }
static void common(){                                      // taal, klok, tijdzone, regio en plaats: de pagina stuurt ze bij beide formulieren mee
  String z=web->arg("z"); bool ok=z.length()>3&&z.length()<sizeof pc.tz; for(size_t i=0;ok&&i<z.length();i++) if(!isalnum(z[i])&&!strchr("<>+-,./:",z[i])) ok=false; if(ok) strlcpy(pc.tz,z.c_str(),sizeof pc.tz);
  if(web->hasArg("la")) { int l=web->arg("la").toInt(); pc.lang=l>=0&&l<LANG_COUNT?l:0; } if(web->hasArg("h")) pc.h12=web->arg("h")=="1"; if(web->hasArg("rg")) pc.region=web->arg("rg")=="2"?2:1;
  if(web->hasArg("lat")&&web->hasArg("lon")){ float a=web->arg("lat").toFloat(),o=web->arg("lon").toFloat(); if(fabsf(a)<=90&&fabsf(o)<=180){ pc.lat=a; pc.lon=o; pc.locSet=1; } } cfgNew=true; }
void pairStart(Ui& u,const PairCfg& c){
  pc=c; cfgNew=false; radioOff(); WiFi.persistent(false); WiFi.mode(WIFI_STA); region(); int n=WiFi.scanNetworks(false,false,false,200); netJson="["; int put=0; for(int i=0;i<n&&put<15;i++){ String s=WiFi.SSID(i); if(!s.length()) continue; bool dup=false; for(int k=0;k<i;k++) if(WiFi.SSID(k)==s) dup=true; if(dup) continue; if(put++) netJson+=','; netJson+="{\"s\":"; jstr(netJson,s.c_str()); netJson+=",\"r\":"+String(WiFi.RSSI(i))+",\"o\":"+(WiFi.encryptionType(i)==WIFI_AUTH_OPEN?"1":"0")+"}"; } netJson+="]"; WiFi.scanDelete();
  uint8_t mac[6]; esp_read_mac(mac,ESP_MAC_WIFI_STA); sprintf(u.apSsid,"StickWatch-%02X%02X",mac[4],mac[5]); static const char A[]="abcdefghjkmnpqrstuvwxyz23456789"; for(int i=0;i<10;i++) u.apPass[i]=A[esp_random()%31]; u.apPass[10]=0; sprintf(u.qr,"WIFI:T:WPA;S:%s;P:%s;;",u.apSsid,u.apPass);
  WiFi.mode(WIFI_AP_STA); WiFi.softAP(u.apSsid,u.apPass,1,0,2); delay(100); dns=new DNSServer; dns->start(53,"*",WiFi.softAPIP()); web=new WebServer(80);
  web->on("/",HTTP_GET,[]{ web->sendHeader("Cache-Control","no-store"); web->send_P(200,"text/html; charset=utf-8",PAGE); });
  web->on("/info",HTTP_GET,[]{ char b[240]; sprintf(b,",\"on\":%s,\"t\":\"%02u:%02u\",\"d\":%u,\"g\":%u,\"la\":%u,\"h\":%u,\"set\":%u,\"lat\":%.3f,\"lon\":%.3f,\"v\":\"" SW_VERSION "\"}",pc.alarmOn?"true":"false",pc.h,pc.m,pc.days,(unsigned)pc.goal,pc.lang,pc.h12,pc.locSet,pc.lat,pc.lon); web->send(200,"application/json","{\"nets\":"+netJson+b); });
  web->on("/status",HTTP_GET,[]{ web->send(200,"text/plain",String(pairSt)); });
  web->on("/wifi",HTTP_POST,[]{ common(); String s=web->arg("s"),p=web->arg("p"); if(!s.length()||s.length()>32||p.length()>64||(p.length()&&p.length()<8)){ pairSt=4; web->send(400,"text/plain","error"); return; } strlcpy(wantS,s.c_str(),33); strlcpy(wantP,p.c_str(),65); web->send(200,"text/plain","ok"); pairSt=2; connT0=0; });
  web->on("/cfg",HTTP_POST,[]{ common(); int h=-1,m=-1; sscanf(web->arg("t").c_str(),"%d:%d",&h,&m); long d=web->arg("d").toInt(),g=web->arg("g").toInt(); if(h<0||h>23||m<0||m>59||d<1||d>127||g<1000||g>50000){ web->send(400,"text/plain","error"); return; } pc.alarmOn=web->arg("on")=="1"; pc.h=h; pc.m=m; pc.days=d; pc.goal=g; cfgNew=true; web->send(200,"text/plain","ok"); });
  web->onNotFound([]{ web->sendHeader("Location","http://192.168.4.1/"); web->send(302,"text/plain",""); }); web->begin(); pairT0=millis(); pairSt=0; u.pairState=0; u.pairLeft=300; u.pairNet[0]=0;
}
bool pairTick(Ui& u,PairCfg& c,bool& ch){
  if(!web) return false; dns->processNextRequest(); web->handleClient(); if(cfgNew){ cfgNew=false; c=pc; ch=true; } uint32_t t=millis();
  if(pairSt<=1) pairSt=WiFi.softAPgetStationNum()?1:0;
  if(pairSt==2){ strcpy(u.pairNet,wantS); if(!connT0){ connT0=t; WiFi.disconnect(); WiFi.begin(wantS,wantP[0]?wantP:nullptr); } else if(WiFi.status()==WL_CONNECTED){ knownAdd(wantS,wantP); memset(wantP,0,65); timeSync(6000); pairSt=3; connT0=millis(); } else if(t-connT0>15000){ WiFi.disconnect(); pairSt=4; memset(wantP,0,65); connT0=t; } }
  u.pairState=pairSt; if(pairSt==3&&t-connT0>8000) return false; u.pairLeft=t-pairT0<300000?(300000-(t-pairT0))/1000:0; return u.pairLeft>0||pairSt==2||pairSt==3;
}
void pairStop(){ if(web){ web->stop(); delete web; web=nullptr; dns->stop(); delete dns; dns=nullptr; } netJson=""; WiFi.softAPdisconnect(true); radioOff(); }
