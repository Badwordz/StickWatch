#include "hw.h"
#include <Arduino.h>
#include <driver/gpio.h>
#include <hal/gpio_ll.h>
#include <esp_cpu.h>
extern "C" {
#include "src/bmi270/bmi270.h"
}
static constexpr uint8_t PM1=0x6E, IMU=0x68; static constexpr uint32_t F1=100000, F4=400000;
static auto& bus=M5.In_I2C;

void i2cStart(){ bus.begin(I2C_NUM_1,47,48); }
static uint8_t rd(uint8_t r){ return bus.readRegister8(PM1,r,F1); }
static void wr(uint8_t r,uint8_t v){ if(!bus.writeRegister8(PM1,r,v,F1)){ delay(5); bus.writeRegister8(PM1,r,v,F1); } }
static void rmw(uint8_t r,uint8_t mask,uint8_t v){ wr(r,(rd(r)&~mask)|(v&mask)); }
void pm1ClearIrq(){ wr(0x40,0); wr(0x41,0); wr(0x42,0); }
void pm1Wake(){ for(int i=0;i<5;i++){ uint8_t b; bool ok=bus.readRegister(PM1,0x00,&b,1,F1); delay(3); if(ok) break; } wr(0x09,0x00); }   // de eerste aanroep na slaap wekt de chip alleen
void pm1Setup(){
  pm1Wake();
  wr(0x09,0x00);
  rmw(0x16,0b00001100,0b00000100);          // G1: onderbreking naar ESP32 (GPIO13)
  rmw(0x17,0b00000011,0);                   // G4: gewone ingang, komt van de bewegingssensor
  rmw(0x10,0b00010010,0b00000010);
  rmw(0x13,0b00000010,0);
  rmw(0x15,0b00000011,0b00000001);
  wr(0x43,0x0F); wr(0x44,0x3F); wr(0x45,0x07); // alleen G4 mag melden
  pm1ClearIrq();
}
void pm1Led(bool on){                       // register PWR_CFG, bit 4. In hetzelfde register zitten laden en voeding, dus alleen schrijven na een geslaagde lezing
  uint8_t v=0; bool ok=false; for(int i=0;i<3&&!ok;i++){ ok=bus.readRegister(PM1,0x06,&v,1,F1); if(!ok) delay(4); } if(!ok||!(v&0x07)||(v&0xE0)) return; uint8_t n=on?v|0x10:v&~0x10; if(n!=v) wr(0x06,n); }
void pm1BeforeSleep(){
  rmw(0x11,0b00001100,0);                   // versterker (G3) en L3B (G2: scherm, microfoon, speaker) uit
  pm1ClearIrq();
  wr(0x09,0x01);                            // voedingschip slaapt na 1 seconde stilte op de bus
}
static uint16_t rd16(uint8_t r){ uint8_t b[2]={0,0}; if(!bus.readRegister(PM1,r,b,2,F1)){ delay(3); bus.readRegister(PM1,r,b,2,F1);} return b[0]|(b[1]&0x3F)<<8; }
uint16_t batteryMv(){ return rd16(0x22); }
bool usbPower(){ return rd16(0x24)>4000; }
uint8_t batteryPct(uint16_t mv){
  static const uint16_t v[]={3300,3500,3600,3680,3740,3770,3800,3850,3920,4000,4080,4150}; static const uint8_t p[]={0,4,8,15,25,35,45,57,70,82,93,100};
  if(mv<=v[0]) return 0; for(int i=1;i<12;i++) if(mv<v[i]) return p[i-1]+(p[i]-p[i-1])*(mv-v[i-1])/(v[i]-v[i-1]); return 100;
}

// ---- BMI270 -------------------------------------------------------------
static int8_t bRead(uint8_t r,uint8_t* d,uint32_t n,void*){ return bus.readRegister(IMU,r,d,n,F4)?0:-2; }
static int8_t bWrite(uint8_t r,const uint8_t* d,uint32_t n,void*){ return bus.writeRegister(IMU,r,d,n,F4)?0:-2; }
static void bDelay(uint32_t us,void*){ if(us>=2000) delay(us/1000+1); else delayMicroseconds(us); }
bool imuSetup(uint8_t wrist,bool rightArm){          // wrist: 0 uit, 1 normaal, 2 gevoelig, 3 extra
  static bmi2_dev d; memset(&d,0,sizeof d); d.intf=BMI2_I2C_INTF; d.read=bRead; d.write=bWrite; d.delay_us=bDelay; d.read_write_len=64; d.config_file_ptr=nullptr;
  if(bmi270_init(&d)!=BMI2_OK) return false;
  if(rightArm){ bmi2_remap m; m.x=BMI2_NEG_X; m.y=BMI2_NEG_Y; m.z=BMI2_Z; bmi2_set_remap_axes(&m,&d); }
  bmi2_sens_config a; memset(&a,0,sizeof a); a.type=BMI2_ACCEL; a.cfg.acc.odr=wrist>=2?BMI2_ACC_ODR_100HZ:BMI2_ACC_ODR_50HZ; a.cfg.acc.range=BMI2_ACC_RANGE_4G; a.cfg.acc.bwp=BMI2_ACC_NORMAL_AVG4; a.cfg.acc.filter_perf=BMI2_POWER_OPT_MODE;
  int8_t e=bmi270_set_sensor_config(&a,1,&d);
  uint8_t on[3]={BMI2_ACCEL,BMI2_STEP_COUNTER,BMI2_WRIST_WEAR_WAKE_UP}; e|=bmi270_sensor_enable(on,wrist?3:2,&d);
  if(wrist>=2){                                // kleinere draaiing nodig (30/25 graden) en ruimere kijkhoek dan de fabriekswaarden
    bmi2_sens_config w; memset(&w,0,sizeof w); w.type=BMI2_WRIST_WEAR_WAKE_UP; e|=bmi270_get_sensor_config(&w,1,&d); auto& q=w.cfg.wrist_wear_wake_up;
    q.min_angle_focus=1774; q.min_angle_nonfocus=1856; q.max_tilt_lr=1024; q.max_tilt_ll=1024; q.max_tilt_pd=179; q.max_tilt_pu=1978;
    if(wrist==3){ q.min_angle_focus=1924; q.min_angle_nonfocus=1978; q.max_tilt_lr=1316; q.max_tilt_ll=1316; q.max_tilt_pd=866; q.max_tilt_pu=2028; }   // draaiing 20/15 graden, opzij 40, achterover 25: ruimer dan Bosch opgeeft
    e|=bmi270_set_sensor_config(&w,1,&d); }
  if(wrist){
    bmi2_int_pin_config p; memset(&p,0,sizeof p); p.pin_type=BMI2_INT1; p.int_latch=BMI2_INT_NON_LATCH; p.pin_cfg[0].lvl=BMI2_INT_ACTIVE_LOW; p.pin_cfg[0].od=BMI2_INT_PUSH_PULL; p.pin_cfg[0].output_en=BMI2_INT_OUTPUT_ENABLE; p.pin_cfg[0].input_en=BMI2_INT_INPUT_DISABLE;
    e|=bmi2_set_int_pin_config(&p,&d); bmi2_sens_int_config si; si.type=BMI2_WRIST_WEAR_WAKE_UP; si.hw_int_pin=BMI2_INT1; e|=bmi270_map_feat_int(&si,1,&d);
  }
  e|=bmi2_set_adv_power_save(BMI2_ENABLE,&d); return e==BMI2_OK;
}
bool imuSteps(uint32_t& count){                // rechtstreeks uit het geheugen van de sensor, zonder hem opnieuw te starten
  uint8_t c=bus.readRegister8(IMU,0x7C,F4); bus.writeRegister8(IMU,0x7C,c&~1,F4); delayMicroseconds(500); bus.writeRegister8(IMU,0x2F,0,F4);
  uint8_t b[4]={0}; bool ok=bus.readRegister(IMU,0x30,b,4,F4); bus.writeRegister8(IMU,0x7C,c|1,F4); if(ok) count=b[0]|b[1]<<8|b[2]<<16|(uint32_t)b[3]<<24; return ok;
}

void wakeRead(uint8_t* o){ uint8_t c=0; pm1Wake(); o[0]=rd(0x40); o[1]=rd(0x41); o[2]=rd(0x42); c=bus.readRegister8(IMU,0x1C,F4); o[3]=c; o[4]=rd(0x12); }   // wie heeft er gemeld? lezen voordat alles gewist wordt
uint8_t imuPoll(int16_t* v){                   // versnelling plus: heeft de sensor net een polsbeweging gezien?
  uint8_t b[6]; bus.readRegister(IMU,0x0C,b,6,F4); for(int i=0;i<3;i++) v[i]=b[2*i]|b[2*i+1]<<8; return bus.readRegister8(IMU,0x1C,F4)&8; }
void imuDump(){                                // onderzoek via USB: instellingen en uitgang van de stappenteller
  uint8_t c=bus.readRegister8(IMU,0x7C,F4); bus.writeRegister8(IMU,0x7C,c&~1,F4); delayMicroseconds(500); uint8_t b[16];
  for(int p:{0,1,3,6,7}){ bus.writeRegister8(IMU,0x2F,p,F4); delayMicroseconds(200); bus.readRegister(IMU,0x30,b,16,F4); Serial.printf("\nBLAD%d",p); for(int i=0;i<16;i++) Serial.printf(" %02X",b[i]); }
  bus.readRegister(IMU,0x0C,b,6,F4); Serial.printf("\nACC %d %d %d conf=%02X rng=%02X pwr=%02X status=%02X fout=%02X\n",(int16_t)(b[0]|b[1]<<8),(int16_t)(b[2]|b[3]<<8),(int16_t)(b[4]|b[5]<<8),bus.readRegister8(IMU,0x40,F4),bus.readRegister8(IMU,0x41,F4),bus.readRegister8(IMU,0x7D,F4),bus.readRegister8(IMU,0x21,F4),bus.readRegister8(IMU,0x02,F4)); bus.writeRegister8(IMU,0x7C,c,F4);
}

// ---- Infrarood ----------------------------------------------------------
static float irDuty=0.5f; static volatile bool irCount=false; static void IRAM_ATTR irEdge();
void irPower(bool on){ static bool was=false; if(on==was&&on) return; M5.Power.setExtOutput(on); if(on) delay(120); was=on; }   // de 5V voor de led heeft tijd nodig
bool irSendRaw(const uint16_t* us,uint16_t n,uint32_t hz){
  static rmt_data_t it[130]; uint16_t k=0; if(n>256) n=256;
  for(uint16_t i=0;i<n;i+=2){ it[k].level0=1; it[k].duration0=us[i]; it[k].level1=0; it[k].duration1=i+1<n?us[i+1]:600; k++; }
  if(!rmtInit(PIN_IR_TX,RMT_TX_MODE,RMT_MEM_NUM_BLOCKS_2,1000000)) return false;
  rmtSetCarrier(PIN_IR_TX,true,false,hz,irDuty); gpio_set_drive_capability((gpio_num_t)PIN_IR_TX,GPIO_DRIVE_CAP_3); if(irCount){ gpio_ll_input_enable(&GPIO,(gpio_num_t)PIN_IR_TX); gpio_install_isr_service(0); gpio_set_intr_type((gpio_num_t)PIN_IR_TX,GPIO_INTR_POSEDGE); gpio_isr_handler_add((gpio_num_t)PIN_IR_TX,[](void*){ irEdge(); },nullptr); gpio_intr_enable((gpio_num_t)PIN_IR_TX); }
  bool ok=rmtWrite(PIN_IR_TX,it,k,200); if(irCount){ gpio_intr_disable((gpio_num_t)PIN_IR_TX); gpio_isr_handler_remove((gpio_num_t)PIN_IR_TX); } rmtDeinit(PIN_IR_TX); pinMode(PIN_IR_TX,OUTPUT); digitalWrite(PIN_IR_TX,LOW); return ok;
}
static uint16_t pw[200]; static int pn; static bool plast;
static void lev(bool m,uint16_t us){ if(!pn){ if(!m) return; pw[pn++]=us; plast=m; } else if(m==plast) pw[pn-1]+=us; else { pw[pn++]=us; plast=m; } }
static void bits(uint64_t v,int n,uint16_t m1,uint16_t s1,uint16_t m0,uint16_t s0){ for(int i=n-1;i>=0;i--){ bool b=v>>i&1; lev(true,b?m1:m0); lev(false,b?s1:s0); } }
// Merken: 0 Samsung 1 LG 2 Sony 3 Philips 4 Panasonic 5 Toshiba 6 Hisense.  Toetsen: aan/uit, volume +, volume -, dempen, bron
bool irSendKey(uint8_t brand,uint8_t key){
  static const uint64_t code[TV_BRANDS][5]={{0xE0E040BF,0xE0E0E01F,0xE0E0D02F,0xE0E0F00F,0xE0E0807F},{0x20DF10EF,0x20DF40BF,0x20DFC03F,0x20DF906F,0x20DFD02F},{0xA90,0x490,0xC90,0x290,0xA50},{0x0C,0x10,0x11,0x0D,0x38},
    {0x40040100BCBDULL,0x400401000405ULL,0x400401008485ULL,0x400401004C4DULL,0x40040100A0A1ULL},{0x02FD48B7,0x02FD58A7,0x02FD7887,0x02FD08F7,0x02FDF00F},{0x00FDB04F,0x00FD22DD,0x00FDC23D,0x00FD708F,0x00FD48B7}};
  if(brand>=TV_BRANDS||key>4) return false; uint64_t v=code[brand][key]; pn=0; uint32_t hz=38000; int rep=1,gap=40; static bool tog=false;
  switch(brand){
    case 0: lev(true,4500); lev(false,4500); bits(v,32,560,1690,560,560); lev(true,560); rep=3; gap=46; break;
    case 2: hz=40000; lev(true,2400); lev(false,600); bits(v,12,1200,600,600,600); pn--; rep=3; gap=25; break;
    case 3: { hz=36000; tog=!tog; lev(true,2666); lev(false,889); auto b=[&](bool x,int t){ lev(x,t); lev(!x,t); }; b(1,444); b(0,444); b(0,444); b(0,444); b(tog,889); for(int i=7;i>=0;i--) b(0,444); for(int i=7;i>=0;i--) b(v>>i&1,444); if(!(pn&1)) pn--; break; }
    case 4: hz=37000; lev(true,3456); lev(false,1728); bits(v,48,432,1296,432,432); lev(true,432); rep=2; gap=75; break;
    case 6: { uint8_t c[5]={0x0D,0x44,0x43,0x0E,0x12}; uint8_t by[4]={0x00,0xBF,c[key],(uint8_t)~c[key]}; lev(true,9000); lev(false,4500); for(int k=0;k<4;k++) for(int i=0;i<8;i++){ bool x=by[k]>>i&1; lev(true,560); lev(false,x?1690:560); } lev(true,560); break; }
    default: lev(true,9000); lev(false,4500); bits(v,32,560,1690,560,560); lev(true,560); }
  bool ok=true; for(int i=0;i<rep;i++){ if(i) delay(gap); ok=irSendRaw(pw,pn,hz)&&ok; } return ok;
}
// Een echte code begint met een lange startpuls (NEC, Samsung, Sony, RC6, Panasonic) of is zuiver RC5. De rest is storing van lampen en voeding.
// Leest een 32-bits code (Samsung, LG, NEC) vanaf het einde: het begin is vaak vervormd omdat de ontvanger nog op sterkte moet komen.
bool irDecode32(const uint16_t* us,uint16_t n,uint32_t& code){
  if(!(n&1)) n--; if(n<65) return false; uint32_t v=0; const uint16_t* p=us+n-65;           // 33 pulsen met 32 pauzes ertussen
  for(int i=0;i<32;i++){ uint16_t m=p[2*i],sp=p[2*i+1]; if(m<150||m>1000||sp<200||sp>2400) return false; v=v<<1|(sp>1150); }
  if((((v>>8)^v)&0xFF)!=0xFF) return false; uint8_t a1=v>>24,a2=v>>16; if(a1!=a2&&(uint8_t)~a1!=a2&&a1==0&&a2==0) return false; code=v; return true; }
bool irValid(const uint16_t* us,uint16_t n){ if(n<11) return false; if(us[0]>=1800&&us[1]>=400&&us[1]<=6000) return true; for(int i=0;i<n;i++) if(!((us[i]>680&&us[i]<1080)||(us[i]>1500&&us[i]<2050))) return false; return n>=15&&n<=28; }
static volatile uint32_t laT[160]; static volatile uint8_t laL[160]; static volatile int laN;
static void IRAM_ATTR laIsr(){ int n=laN; if(n<160){ laT[n]=micros(); laL[n]=gpio_ll_get_level(&GPIO,(gpio_num_t)PIN_IR_RX); laN=n+1; } }
void irLearnStart(){ M5.Speaker.end(); irPower(true); pinMode(PIN_IR_RX,INPUT_PULLUP); laN=0; attachInterrupt(PIN_IR_RX,laIsr,CHANGE); }
void irLearnStop(){ detachInterrupt(PIN_IR_RX); irPower(false); }
// Klaar zodra het 12 ms stil is. Een 32-bits code wordt schoon opgebouwd, de rest blijft zoals ontvangen.
bool irLearnPoll(uint16_t* us,uint16_t& n,uint16_t maxN){
  int e=laN; if(!e||(e<160&&micros()-laT[e-1]<12000)) return false;
  static uint16_t d[160]; int m=0,i=0; while(i<e&&laL[i]) i++;
  for(;i+1<e;i++){ uint32_t v=laT[i+1]-laT[i]; d[m++]=v>65000?65000:v; }
  laN=0; n=0; uint32_t code;
  if(maxN>=67&&irDecode32(d,m,code)){ us[n++]=(code>>24)==(code>>16&0xFF)?4500:9000; us[n++]=4500; for(int k=31;k>=0;k--){ us[n++]=560; us[n++]=code>>k&1?1690:560; } us[n++]=560; return true; }
  int st=0; while(st+1<m&&!(d[st]>=1800&&d[st+1]>=400)) st+=2; if(st+1>=m) st=0;
  while(st<m&&n<maxN) us[n++]=d[st++]; return irValid(us,n);
}
static volatile uint32_t irEdges, irE0, irE100; static void IRAM_ATTR irEdge(){ uint32_t n=irEdges+1; irEdges=n; if(n==1) irE0=esp_cpu_get_cycle_count(); else if(n==101) irE100=esp_cpu_get_cycle_count(); }
static void laShow(const char* w){ int n=laN; Serial.printf("\n%s rust=%d n=%d:",w,digitalRead(PIN_IR_RX),n); for(int i=0;i+1<n&&i<44;i++) Serial.printf(" %c%u",laL[i]?'h':'L',(unsigned)(laT[i+1]-laT[i])); Serial.println(); }
int irSelfTest(){                              // logic analyzer op de ontvanger + tempo van de draaggolf
  M5.Speaker.end(); uint8_t bl=M5.Display.getBrightness(); pinMode(PIN_IR_RX,INPUT_PULLUP);
  auto listen=[&](const char* w,int ms){ laN=0; attachInterrupt(PIN_IR_RX,laIsr,CHANGE); delay(ms); detachInterrupt(PIN_IR_RX); laShow(w); };
  irPower(false); delay(300); listen("5V uit",400); irPower(true); delay(300); listen("5V aan",400); M5.Display.setBrightness(0); delay(100); listen("5V aan, scherm donker",400); M5.Display.setBrightness(bl); delay(50);
  for(int k=0;k<3;k++){ irDuty=k==2?0.33f:0.5f; irEdges=0; irCount=true; uint32_t t=micros(); irSendKey(k==1?0:1,3); t=micros()-t; irCount=false; float us=(irE100-irE0)/100.f/getCpuFrequencyMhz(); delay(120);
    laN=0; attachInterrupt(PIN_IR_RX,laIsr,CHANGE); irSendKey(k==1?0:1,3); delay(30); detachInterrupt(PIN_IR_RX); Serial.printf("\nZEND merk=%d duur=%uus golven=%u periode=%.2fus",k==1?0:1,(unsigned)t,(unsigned)irEdges,us); laShow("ONTVANG"); delay(120); }
  irDuty=0.5f; irPower(false); return 0; }
int irMirror(uint32_t code,uint32_t* seenCode){          // zend een Samsung-code en lees de weerkaatsing terug
  M5.Speaker.end(); irPower(true); pinMode(PIN_IR_RX,INPUT_PULLUP); pn=0; lev(true,4500); lev(false,4500); bits(code,32,560,1690,560,560); lev(true,560); int ok=0;
  for(int k=0;k<3;k++){ laN=0; attachInterrupt(PIN_IR_RX,laIsr,CHANGE); irSendRaw(pw,pn); delay(8); detachInterrupt(PIN_IR_RX); int n=laN,m=0; static uint16_t d[160]; int i=0; while(i<n&&laL[i]) i++; for(;i+1<n;i++) d[m++]=laT[i+1]-laT[i]; uint32_t c=0; bool g=irDecode32(d,m,c); if(g){ *seenCode=c; if(c==code) ok++; } Serial.printf("SPIEGEL n=%d %s %08X\n",n,g?"gelezen":"-",(unsigned)c); delay(40); }
  return ok; }
void irSniff(uint32_t ms){                      // legt alles vast wat de ontvanger ziet, voor onderzoek via USB
  M5.Speaker.end(); irPower(true); pinMode(PIN_IR_RX,INPUT_PULLUP); laN=0; attachInterrupt(PIN_IR_RX,laIsr,CHANGE); Serial.println("\nLUISTER"); uint32_t e=millis()+ms; int c=0;
  while(millis()<e){ int n=laN; if(n>1&&micros()-laT[n-1]>30000){ Serial.printf("OPNAME %d n=%d:",++c,n); for(int i=0;i+1<n;i++) Serial.printf(" %c%u",laL[i]?'h':'L',(unsigned)(laT[i+1]-laT[i])); Serial.println(); noInterrupts(); laN=0; interrupts(); } delay(3); }
  detachInterrupt(PIN_IR_RX); irPower(false); Serial.println("KLAAR"); }
