// Hardware van de StickS3: voedingschip M5PM1, bewegingssensor BMI270, infrarood.
#pragma once
#include <M5Unified.h>
#define PIN_KEY1 11
#define PIN_KEY2 12
#define PIN_IRQ  13
#define PIN_IR_TX 46
#define PIN_IR_RX 42

void     i2cStart();                       // alleen nodig als M5.begin() niet is aangeroepen
void     pm1Wake();
void     pm1Setup();                       // bewegingssignaal doorgeven aan GPIO13
void     pm1ClearIrq();
void     pm1Led(bool on);                 // groen lampje aan de zijkant
void     pm1BeforeSleep();                 // scherm- en geluidsvoeding uit, voedingschip laten slapen
uint16_t batteryMv();
bool     usbPower();
uint8_t  batteryPct(uint16_t mv);

bool     imuSetup(uint8_t wristWake, bool rightArm);
bool     imuSteps(uint32_t& count);
void     imuDump();
uint8_t  imuPoll(int16_t* v);
void     wakeRead(uint8_t* o);

void     irPower(bool on);
bool     irSendRaw(const uint16_t* us, uint16_t n, uint32_t hz = 38000);
#define TV_BRANDS 7
int      irSelfTest();                     // zendt en luistert tegelijk; aantal ontvangen pulsen
bool     irSendKey(uint8_t brand, uint8_t key);
void     irLearnStart();
bool     irLearnPoll(uint16_t* us, uint16_t& n, uint16_t maxN);  // true zodra er een code binnen is
void     irLearnStop();
void     irSniff(uint32_t ms);
int      irMirror(uint32_t code, uint32_t* seenCode);
bool     irDecode32(const uint16_t* us, uint16_t n, uint32_t& code);
bool     irValid(const uint16_t* us, uint16_t n);
