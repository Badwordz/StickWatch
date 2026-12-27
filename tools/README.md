# Tools

Python scripts that generate parts of the firmware. You only need them to change fonts, translations or voices.

`pip install pillow fonttools brotli resvg_py numpy piper-tts onnx`

- **`lang.txt`**: all translations. Corrections are welcome here. Left of the first `=` is the English text from the code, right of it German, French, Polish, Norwegian, Danish, Swedish, Chinese, Japanese and Korean, separated by `|`.
- **`lang.py <folder>`**: makes `lang.h` and `cjk.h` from `lang.txt`. The folder holds the Noto Sans CJK fonts as `cjk/SC-Medium.otf` and so on. It stops when a translation is missing.
- **`assets.py <folder>`**: makes `fonts.h` (letters and icons). The folder holds `npm/package/files` from `@fontsource/barlow-condensed`.
- **`stem.py <folder> <dutch voice> <english voice>`**: makes `voice.h` from two Piper voices that were patched with `piper_tts.patch_voice_with_alignment`. For a voice with several speakers, add the number: `voice.onnx#14`.
- **`gebruik.json`**: which characters are needed at which font size.
