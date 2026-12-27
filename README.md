![StickWatch: smartwatch firmware for the M5Stack StickS3](docs/img/banner.jpg)

# StickWatch

A smartwatch for the **M5Stack StickS3**, worn sideways on your wrist. Nine watch faces, eight colour themes, weather, music and remote control for your phone, a TV remote, and defensive Wi-Fi and Bluetooth tools. In 11 languages.

[Nederlandse uitleg](README.nl.md)

![The nine watch faces](docs/img/faces.gif)

## New in 1.2

![Weather, now playing, phone remote and find my phone](docs/img/new.gif)

- **Weather** in four pages: now, rain for the next two hours, 24 hours and five days
- **Now playing** from your Android phone, with play, pause, next and previous
- **Phone remote**: music, volume and camera button, without an app
- **Find my phone**: the watch makes it ring
- **Hear the time**: hold KEY1 on the clock
- **Alarm** with new sounds and 9 more minutes, **flashlight**, and a menu you arrange yourself
- **11 languages**

The full list is in the [changelog](CHANGELOG.md).

## Install

Open **https://badwordz.github.io/StickWatch/** in Chrome or Edge on a computer and press Install.

You can also find StickWatch on [M5Burner](https://burner.m5stack.com/firmwares?keyword=StickWatch). Updating that way resets your settings, the web page above keeps them.

This replaces the firmware on your StickS3. You can always put the factory firmware back from M5Stack's website, [burner.m5stack.com](https://burner.m5stack.com/).

If the StickS3 isn't found, hold the reset button on the side for about 2 seconds until the green LED blinks. It is then in download mode. If the screen stays black after installing, press the power button once.

## First start

1. The watch shows a QR code. Scan it with your phone to join the watch's own Wi-Fi.
2. Pick your network on the page that opens and enter the password.
3. The watch sets the time. It takes the time zone, 12 or 24 hour clock and language from your phone.

On the same page you can set the alarm, your step goal and your location for the weather and the Horizon face.

## What it does

| | |
|---|---|
| **Watch faces** | Rev counter, Block, Analog, Nixie, Horizon (follows the real sunrise and sunset), Digital, Rings, Sunset and Words |
| **Weather** | Now, rain for the next two hours, 24 hours and five days. Also on the Digital and Horizon faces |
| **Music** | Shows what your Android phone is playing and controls it, through [Gadgetbridge](https://gadgetbridge.org/) |
| **Phone** | Bluetooth remote for music, volume and the camera |
| **Find phone** | Makes your Android phone ring, through Gadgetbridge |
| **Hear the time** | Hold KEY1 on the clock. Spoken in Dutch or English |
| **Flashlight** | White, warm or red |
| **Themes and digits** | Eight colour themes and eight digit styles. Red at night switches to a dim red theme from 11 pm to 7 am |
| **Moving backgrounds** | Stars, Waves, Snow, Code rain and Aurora on four of the faces. Sunset and Horizon move by themselves |
| **Wi-Fi scan** | Nearby networks and how well each is secured, including protection against fake deauth frames (PMF) |
| **Wi-Fi guard** | Listens for deauth floods and warns you |
| **Channels** | Live airtime per 2.4 GHz channel and the quietest choice |
| **BT scan** | Nearby Bluetooth LE devices |
| **Trackers** | Warns when the same Find My, SmartTag, Tile or Google tag keeps moving with you, and helps you find it |
| **Google TV** | Bluetooth remote |
| **Infrared** | TV remote for Samsung, LG, Sony, Philips, Panasonic, Toshiba and Hisense, and it learns other codes |
| **Sound, Memo** | Sound level meter (an estimate) and voice memos up to 5 minutes |
| **Steps, Stopwatch, Timer, Alarm, Battery** | The everyday things. The alarm starts softly, gets louder and can give you 9 more minutes |

![The four weather pages](docs/img/weather-pages.png)

![Moving backgrounds](docs/img/motion.gif)

![Eight colour themes](docs/img/themes.png)

![Eight digit styles](docs/img/digits.png)

The Wi-Fi and Bluetooth tools only listen and scan. They don't attack, jam or disconnect anything.

## Buttons

KEY1 is the big front button, KEY2 the one on the edge. **Hold KEY2** to go back to the clock from any other screen.

| Where | KEY1 | Hold KEY1 | KEY2 |
|---|---|---|---|
| Clock | menu | hear the time | next watch face (hold: next digit style) |
| Menu | open | open | next |
| Weather | next page | refresh | back |
| Music | play / pause | previous | next |
| Phone | send | back (not connected: pair again) | next button |
| Find phone | ring / stop | | back |
| Flashlight | white, warm, red | | back |
| Alarm ringing | stop | | 9 more minutes |
| Lists | next row | details (Wi-Fi) | back |
| Infrared | send | back | next button |
| Google TV | send | back (not connected: pair again) | next button |
| Learn | next button | next button | back |
| Memo | record / stop | play | back |
| Stopwatch | start / stop | lap / reset | back |
| Timer | start / pause | other time | back |
| Trackers | scan | ignore this tag | back |
| Settings | change | back | next |
| Menu items (in Settings) | show / hide | back | next |

The colour theme is now the first item in Settings.

## Connect your phone

**Phone remote.** Open Phone on the watch, then pick **StickWatch Phone** in your phone's Bluetooth settings. No app needed. The camera button sends volume up, which takes a photo in most camera apps.

**Music and Find phone (Android).**

1. Install [Gadgetbridge from F-Droid](https://f-droid.org/packages/nodomain.freeyourgadget.gadgetbridge/). The regular version is the right one, you don't need the separate Bangle.js edition.
2. Open Music or Find phone on the watch.
3. In Gadgetbridge, add a device and choose **Bangle.js StickWatch**.
4. Give Gadgetbridge access to your notifications. Without it, the watch can't see what is playing.

The watch only connects to Gadgetbridge while Music or Find phone is open. That saves battery. The watch can't play your phone's audio, because its chip only has Bluetooth LE.

## Languages

English, Dutch, German, French, Polish, Norwegian, Danish, Swedish, Chinese, Japanese and Korean, on the watch and on the setup page.

![The menu in eleven languages](docs/img/languages.png)

The new translations have not been checked by native speakers yet. Found a mistake? Corrections to [`tools/lang.txt`](tools/lang.txt) are welcome.

## Good to know

- **Tested on** one StickS3, with a Samsung UE47ES7200 (infrared, up to about 3 m), a Google TV and an Android 15 phone with Gadgetbridge. iPhones have not been tried. The other TV brands use known codes but have not been tried either.
- **Wearing it:** if the infrared LED points at your arm, turn the StickS3 around in its holder and set **Rotate screen** to the other value. This also turns raise to wake, which only works when the screen is the right way up.
- **Raise to wake** has three levels: normal, sensitive and extra (the default). It is off at night while Night mode is on. Choose a lower level if it wakes too often.
- **Steps** are counted from about 8 steps in a row, also while the watch sleeps.
- **Infrared:** point the side with the IR LED at the TV. Changing the TV brand in Settings sends that brand's power code right away, so you can see whether it matches.
- **Tracker warnings** can miss a tag or be wrong. Don't rely on them alone for your safety.
- **Weather** comes from [Open-Meteo](https://open-meteo.com/), without an account. The watch sends your location, rounded to about a kilometre, only when you open Weather and the data is older than half an hour, or when you refresh it.
- **Hear the time** is softer from 11 pm to 7 am. Languages other than Dutch use the English voice.
- **The green power LED** turns off when you take the watch off USB, to save battery.
- **Themes** colour seven of the nine faces and the menu. Nixie and Horizon keep their own colours. The digit style applies to Rev counter, Block, Horizon, Digital, Rings and Sunset.
- **Red at night** can be turned off in Settings. Pick another theme during the night and it stays off until the next night.
- **Motion** only runs while the screen is on and costs some extra battery. In Settings you can turn it off or limit it to the charger. It stops by itself below 20%.
- **Battery life** is still being measured. The number on the Battery screen is an estimate.
- The watch only sees **2.4 GHz** Wi-Fi.
- Your Wi-Fi password is stored on the watch, unencrypted. Use Erase in the web flasher before you give the watch away.

## Build it yourself

Arduino IDE, board **ESP32S3 Dev Module** with esp32 core 3.0.2:

- USB CDC On Boot: Enabled, USB Mode: Hardware CDC and JTAG
- Flash Size: 8MB, Partition Scheme: 8M with spiffs, PSRAM: OPI PSRAM
- Libraries: M5Unified 0.3.2, M5GFX 0.3.2, NimBLE-Arduino 2.6.1

Or with arduino-cli:

```
arduino-cli compile -b esp32:esp32:esp32s3:CDCOnBoot=cdc,USBMode=hwcdc,FlashSize=8M,PartitionScheme=default_8MB,PSRAM=opi StickWatch
```

The comments in the source are in Dutch. Texts on screen look like `TR("Nederlands","English")` and live mostly in `ui.cpp`. The other languages are in `tools/lang.txt`, see [tools](tools/README.md).

## License

MIT, see [LICENSE](LICENSE). Fonts and libraries have their own licenses, see [THIRD_PARTY.md](THIRD_PARTY.md).
