# Third-party software and fonts

The MIT license in this repository covers the StickWatch code. These parts keep their own license:

| Part | License | Where |
|---|---|---|
| Barlow Condensed (rendered into `fonts.h`) | SIL Open Font License 1.1 | `StickWatch/OFL-Barlow.txt` |
| Nixie One (rendered into `nixie.h`) | SIL Open Font License 1.1 | `StickWatch/OFL-NixieOne.txt` |
| DSEG7 Modern, Press Start 2P, Orbitron, Righteous, Fredoka, DM Serif Display and Monoton (digits only, rendered into `fonts2.h`) | SIL Open Font License 1.1 | `StickWatch/OFL-Cijfers.txt` |
| Noto Sans CJK, © Adobe, Reserved Font Name 'Source' (only the characters used, rendered into `cjk.h`) | SIL Open Font License 1.1 | `StickWatch/OFL-NotoSansCJK.txt` |
| Dutch voice in `voice.h`: made with the Piper voice [nl_NL-mls](https://huggingface.co/rhasspy/piper-voices/tree/main/nl/nl_NL/mls/medium), speaker 14, trained on [Multilingual LibriSpeech](https://openslr.org/94/). Cut into words, filtered and made louder | [CC BY 4.0](https://creativecommons.org/licenses/by/4.0/) | [openslr.org/94](https://openslr.org/94/) |
| English voice in `voice.h`: made with the Piper voice [en_US-kristin](https://huggingface.co/rhasspy/piper-voices/tree/main/en/en_US/kristin/medium), from LibriVox recordings | Public domain | [librivox.org](https://librivox.org/) |
| Weather data by [Open-Meteo.com](https://open-meteo.com/) | [CC BY 4.0](https://creativecommons.org/licenses/by/4.0/) | fetched by the watch, not included |
| BMI270 driver by Bosch Sensortec | BSD-3-Clause | `StickWatch/src/bmi270/LICENSE` |
| M5Unified, M5GFX | MIT | [m5stack/M5Unified](https://github.com/m5stack/M5Unified), [m5stack/M5GFX](https://github.com/m5stack/M5GFX) |
| NimBLE-Arduino | Apache-2.0 | [h2zero/NimBLE-Arduino](https://github.com/h2zero/NimBLE-Arduino) |
| Arduino core for ESP32 | LGPL-2.1 | [espressif/arduino-esp32](https://github.com/espressif/arduino-esp32) |
| ESP Web Tools 10.5.2, unmodified, in `docs/esp-web-tools` | Apache-2.0 | [esphome/esp-web-tools](https://github.com/esphome/esp-web-tools) |

Product names such as Samsung, Google TV, Bangle.js, Gadgetbridge and M5Stack belong to their owners. This project is not affiliated with them.
