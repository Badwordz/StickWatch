// Muziek van de telefoon en "telefoon zoeken" via de app Gadgetbridge (Android). Het horloge praat dezelfde taal als een Bangle.js:
// tekstregels over de Nordic UART-dienst. Er gaat niets via internet en er is geen account nodig.
#include "phone.h"
#include "gbjson.h"
#include <Arduino.h>
#include <Preferences.h>
#include <NimBLEDevice.h>
#include <esp_mac.h>
static const char *SVC="6E400001-B5A3-F393-E0A9-E50E24DCCA9E",*CH_RX="6E400002-B5A3-F393-E0A9-E50E24DCCA9E",*CH_TX="6E400003-B5A3-F393-E0A9-E50E24DCCA9E";
static bool on=false,linked=false; static volatile bool sub=false,gone=false; static volatile uint16_t conn=0xFFFF; static NimBLECharacteristic* tx; static uint32_t t0;
static constexpr int RB=8192; static char* ring; static volatile uint32_t wr_,rd_; static char line[2048]; static int ln; static bool over; static bool hello;
static Np* np;
class SrvCb: public NimBLEServerCallbacks {
  void onConnect(NimBLEServer*,NimBLEConnInfo& i) override { conn=i.getConnHandle(); }
  void onDisconnect(NimBLEServer*,NimBLEConnInfo&,int) override { sub=false; gone=true; conn=0xFFFF; } };
class RxCb: public NimBLECharacteristicCallbacks { void onWrite(NimBLECharacteristic* c,NimBLEConnInfo&) override { NimBLEAttValue v=c->getValue(); const uint8_t* d=v.data(); for(size_t i=0;i<v.size();i++){ if(wr_-rd_>=RB) return; ring[wr_%RB]=d[i]; wr_=wr_+1; } } };
class TxCb: public NimBLECharacteristicCallbacks { void onSubscribe(NimBLECharacteristic*,NimBLEConnInfo&,uint16_t v) override { sub=v&1; } };
static SrvCb srvCb; static RxCb rxCb; static TxCb txCb;
void ownAddr(uint8_t which){ uint8_t a[6]; esp_read_mac(a,ESP_MAC_BT); std::swap(a[0],a[5]); std::swap(a[1],a[4]); std::swap(a[2],a[3]); a[0]^=which*0x35; a[5]=(a[5]^which)|0xC0; NimBLEDevice::setOwnAddr(a); NimBLEDevice::setOwnAddrType(BLE_OWN_ADDR_RANDOM); }   // elk "apparaat" een eigen adres, anders haalt de telefoon ze door elkaar

static bool send(const char* j){ if(!on||!sub) return false; static char b[256]; int n=snprintf(b,sizeof b,"\r\n%s\r\n",j); if(n>=(int)sizeof b) return false; int m=NimBLEDevice::getServer()->getPeerMTU(conn)-3; if(m<20) m=20; if(m>128) m=128; for(int o=0;o<n;o+=m){ if(!tx->notify((const uint8_t*)b+o,min(m,n-o))){ delay(20); if(!tx->notify((const uint8_t*)b+o,min(m,n-o))) return false; } delay(4); } return true; }   // Gadgetbridge wil \r\n: het laatste teken voor \n valt weg
bool gbLinked(){ static bool rd=false; if(!rd){ rd=true; Preferences p; p.begin("ble",true); linked=p.getBool("gb",false); p.end(); } return linked; }
void gbStart(Np* store){
  if(on) return; np=store; gbLinked(); if(!ring) ring=(char*)ps_malloc(RB); if(!ring) return; wr_=rd_=0; ln=0; over=false; sub=gone=hello=false; conn=0xFFFF; t0=millis();
  NimBLEDevice::init("Bangle.js StickWatch"); on=true; ownAddr(2); NimBLEDevice::setMTU(247); NimBLEDevice::setPower(3); auto* s=NimBLEDevice::createServer(); s->setCallbacks(&srvCb,false); s->advertiseOnDisconnect(true);
  auto* v=s->createService(SVC); tx=v->createCharacteristic(CH_TX,NIMBLE_PROPERTY::NOTIFY); tx->setCallbacks(&txCb); v->createCharacteristic(CH_RX,NIMBLE_PROPERTY::WRITE|NIMBLE_PROPERTY::WRITE_NR)->setCallbacks(&rxCb); s->start();
  NimBLEAdvertisementData a,r; a.setFlags(0x06); a.setName("Bangle.js StickWatch"); r.addServiceUUID(NimBLEUUID(SVC)); auto* ad=NimBLEDevice::getAdvertising(); ad->enableScanResponse(true); ad->setAdvertisementData(a); ad->setScanResponseData(r); ad->start(); }
void gbStop(){ if(!on) return; on=false; auto* s=NimBLEDevice::getServer(); s->advertiseOnDisconnect(false); NimBLEDevice::getAdvertising()->stop(); if(s->getConnectedCount()){ s->disconnect(conn); delay(80); } NimBLEDevice::deinit(true); tx=nullptr; sub=false; }
bool gbOn(){ return on; }
static bool handle(const char* l){                       // geeft true als er iets te zien is
  const char* p=strstr(l,"GB("); if(!p) return false; p+=3; char t[16]; if(!gbGet(p,"t",t,16)) return false; uint32_t now=(uint32_t)time(nullptr);
  if(!linked){ linked=true; Preferences q; q.begin("ble",false); q.putBool("gb",true); q.end(); }
  if(!strcmp(t,"musicinfo")){ char a[80],b[64]; gbGet(p,"track",a,80); gbGet(p,"artist",b,64); if(!a[0]) return false; bool nw=strcmp(a,np->title)||strcmp(b,np->artist); strcpy(np->title,a); strcpy(np->artist,b); long d=gbInt(p,"dur",0); np->dur=d>0&&d<360000?d:0; if(nw){ np->pos=0; np->at=now; } return true; }
  if(!strcmp(t,"musicstate")){ char s[12]; gbGet(p,"state",s,12); np->play=!strcmp(s,"play"); long o=gbInt(p,"position",0); np->pos=o>0&&o<360000?o:0; np->at=now; return true; }
  return false; }
bool gbTick(Ui& u){
  if(!on) return false; bool ch=false; uint32_t now=(uint32_t)time(nullptr);
  if(gone){ gone=false; hello=false; u.zoek=false; t0=millis(); ln=0; over=false; rd_=wr_; ch=true; }
  if(sub&&!hello){ hello=true; char b[200]; int n=snprintf(b,sizeof b,"{\"t\":\"ver\",\"fw\":\"" SW_VERSION "\",\"hw\":\"StickS3\",\"pad\":\""); while(n<116) b[n++]='-'; strcpy(b+n,"\"}"); send(b); snprintf(b,sizeof b,"{\"t\":\"status\",\"bat\":%u,\"chg\":%d}",u.bat,u.charging?1:0); send(b); ch=true; }   // het lange eerste bericht laat de telefoon grotere pakketjes sturen
  while(rd_!=wr_){ char c=ring[rd_%RB]; rd_=rd_+1; if(c=='\n'){ line[ln]=0; if(!over&&handle(line)) ch=true; ln=0; over=false; } else if(ln<(int)sizeof line-1) line[ln++]=c; else over=true; }
  uint8_t st=hello?((np->title[0]||np->play)&&now-np->at<1800?3:2):!gbLinked()?0:millis()-t0<25000?1:4; if(st!=u.spState){ u.spState=st; ch=true; }
  if(st==3){ strcpy(u.spTitle,np->title); strcpy(u.spArtist,np->artist); uiClean(u.spTitle); uiClean(u.spArtist); if(!u.spTitle[0]) strcpy(u.spTitle,TR("Muziek","Music")); u.spPlay=np->play; u.spDur=np->dur; u.spPos=np->pos+(np->play?now-np->at:0); if(u.spDur&&u.spPos>u.spDur) u.spPos=u.spDur;
    static const uint32_t C[7]={0xF2914A,0x6FD3C1,0xF5A9C4,0x8FB8FF,0xF2C230,0xA4D65E,0xBDA9F5}; uint32_t h=0; for(const char* q=np->title;*q;q++) h=h*31+(uint8_t)*q; u.spCol=C[h%7]; }
  return ch; }
bool gbMusic(const char* what){ char b[48]; snprintf(b,48,"{\"t\":\"music\",\"n\":\"%s\"}",what); return send(b); }
bool gbFind(bool ring_){ return send(ring_?"{\"t\":\"findPhone\",\"n\":true}":"{\"t\":\"findPhone\",\"n\":false}"); }
