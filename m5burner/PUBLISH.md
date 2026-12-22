# Publishing on M5Burner

1. Open M5Burner and log in (top right) with your M5Stack community account.
2. Click USER CUSTOM at the bottom left, then Publish.
3. Fill in the fields below and click Upload.
4. The firmware now appears in your list. **Share** gives a code for testing with others. **Publish** makes it public.

| Field | Value |
|---|---|
| Name | StickWatch |
| Version | 1.0.0 |
| Device Type | StickS3 |
| Github | https://github.com/Badwordz/StickWatch |
| Firmware | `StickWatch_1.0.0_merged_0x0.bin` |
| Cover | `cover.png` |

**Description:**

> Smartwatch firmware for the StickS3, worn sideways. Five watch faces, Google TV remote over Bluetooth, infrared TV remote that can learn codes, Wi-Fi scan, deauth warning, channel meter, Bluetooth scan, tracker warning, sound level, voice memos, steps, stopwatch, timer and alarm. English and Dutch.
>
> First start: scan the QR code on the watch with your phone to connect it to Wi-Fi. The time zone is set for you.
>
> Buttons: KEY1 = select, KEY2 = next or back, hold KEY2 = back to the clock.
>
> If the screen stays black after burning, press the power button once.

The firmware file is a merged image for address 0x0. Burning it clears the saved settings.
