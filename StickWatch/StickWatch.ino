/* StickWatch - a smartwatch for the M5Stack StickS3 (worn sideways, 240x135)
   Board: "ESP32S3 Dev Module", USB CDC On Boot: Enabled, Flash: 8MB, Partition: 8M with spiffs, PSRAM: OPI
   Libraries: M5Unified, M5GFX, NimBLE-Arduino 2.x

   KEY1 = select   KEY2 = next/back   hold KEY2 = always back to the clock
   On the clock: hold KEY1 = hear the time                                                                    */
// The code lives in watch.cpp (main program), ui.cpp (screens), radio.cpp (Wi-Fi/Bluetooth), phone.cpp (Gadgetbridge), weer.cpp (weather), sound.cpp and voice.cpp (sound) and hw.cpp (hardware).
#include <M5Unified.h>
