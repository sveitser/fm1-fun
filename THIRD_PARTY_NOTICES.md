# What this firmware is made of

- **Playroom** by Brian Greenbaum, [MIT License](LICENSE): the firmware this one is a fork of (from [revision e930479](https://github.com/BrianGreenbaum/fm-1-playroom)). The changes are under the same licence.

- **fm1-base** by Charles Vestal and contributors, and **felucca-bsp** by Leo Kuroshita and contributors. The MPL-2.0 source used for this build is available at the exact [fm1-base revision](https://github.com/charlesvestal/fm1-base/tree/c191340ae6b302e0eb8bd5645d76b09b946ba83e) and [felucca-bsp revision](https://github.com/hugelton/felucca-bsp/tree/34a15b91507691be3cec026fb39f41b902e8379a). [MPL-2.0 text](licenses/MPL-2.0.txt) · [Upstream component notices](https://github.com/charlesvestal/fm1-base/blob/c191340ae6b302e0eb8bd5645d76b09b946ba83e/LICENSING.md).
- **JieLi AC79 AIoT SDK** package components, copyright Zhuhai Jieli Technology Co., Ltd. The build uses the SDK's `uboot.boot`, `cfg_tool.bin` and `eq_cfg_hw.bin`. [SDK source](https://gitee.com/Jieli-Tech/fw-AC79_AIoT_SDK) · [Apache-2.0 text](licenses/Apache-2.0.txt).
- **Mutable Instruments** Clouds and Rings, copyright 2014 Emilie Gillet: the room and the chorus in `app/bus_sound.c` are rewritten in C from their [reverb and chorus](https://github.com/pichenettes/eurorack). [MIT text](licenses/MutableInstruments-MIT.txt).
- **Barlow Semi Condensed**, copyright The Barlow Project Authors. [SIL Open Font License 1.1 and copyright notice](licenses/Barlow-OFL-1.1.txt).

- **Press Start 2P**, copyright The Press Start 2P Project Authors: the headings of the web pages. [SIL Open Font License 1.1](licenses/PressStart2P-OFL-1.1.txt).
- **Noto Sans SC** ExtraBold, copyright Adobe: the characters the firmware uses, drawn as small pictures in `app/zh_font_gen.h`. [SIL Open Font License 1.1](licenses/NotoSansSC-OFL-1.1.txt).

## Sounds and songs

- Sixteen animal calls in `sounds/animals/` were generated for Playroom with Google Gemini, then trimmed, denoised and converted to 8-bit mu-law by `tools/pick_calls.py`.
- The calls of the rhino, the hippo, the giraffe and the eight dinosaurs are synthesised by `tools/make_roars.py`.
- The 101 Mandarin clips in `sounds/voice/` (packed into `app/voice_gen.h` by `tools/make_voice.py`) were spoken by [Kokoro-82M v1.1-zh](https://huggingface.co/hexgrad/Kokoro-82M-v1.1-zh) (Apache-2.0), run by `tools/speak_names.py`. Playroom's English voice is not included.
- Every instrument, drum, vehicle, Under the Sea and toy sound is synthesized in `app/sound.c`, and the Fasnacht instruments in `app/fasnacht_sound.c`.
- The 20 melodies in `app/songs.c` are traditional, or by composers who died more than 70 years ago: 卖报歌 by Nie Er (1912–1935), "Z'Basel an mym Rhy" by Franz Abt (1819–1885), "Vo Luzern gäge Wäggis" by Johann Lüthi (1832), "Hopp, hopp, hopp" by Carl Gottlieb Hering (1766–1853). Our sources give the others as traditional or anonymous. Only melodies are used, no words or arrangements.
