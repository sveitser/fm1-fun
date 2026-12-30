# fm1-fun: 玩具房 (Wanjufang, "toy room")

A toy firmware in Mandarin Chinese for the [M-VAVE FM-1](https://m-vave.com) pocket synthesiser, for a child who
cannot read yet. Press any key and an animal or a dinosaur sings the note. Turn a knob and a voice says who it is.
Nothing can be saved, lost or broken.

It is an unofficial fork of [Playroom](https://github.com/BrianGreenbaum/fm-1-playroom) by Brian Greenbaum, which
did nearly all of the work.

![Pony, Spinosaurus, Tyrannosaurus and Triceratops](docs/creatures.png)

## What is different from Playroom

- **Mandarin.** All 81 names, and the four prompts of the copy-me game, are spoken and written in Mandarin (simplified characters).
- **Dinosaurs** (恐龙): 棘龙 Spinosaurus, 霸王龙 Tyrannosaurus, 异龙 Allosaurus and 三角龙 Triceratops, each with its own roar, in tune.
- **New animals**: 犀牛 rhino and 河马 hippo; the horse is a pony, 小马.
- **Whole bodies.** Pony, rhino, lion, hippo and the dinosaurs are drawn side-on, head to tail.
- **Favourites first**: animals, dinosaurs, vehicles (plane, then train), instruments (piano), then the rest.

## The controls

| Control | What it does |
|---|---|
| Keys | The creature sings that note. Bashing six at once starts a party |
| PRESETS | The next box: 动物 animals, 恐龙 dinosaurs, 交通工具 vehicles, 乐器 instruments, 打鼓 drums, 海底世界 sea, 太空 space, 怪兽 monsters |
| ALGORITHM | The next one in the box |
| SELECT, PLAY | Pick one of 12 songs, and play or stop it. The keys light up in time |
| REC | Tap: the lit key is the next note of the song. Hold: a copy-me game |
| SEQ | Hold to hear the last tune played on the keys |
| ARP | One note or a chord for each key |
| OCT−, OCT+ | Lower, higher |
| KNOB1 to 4 | Weather, friends who sing along, silliness, echo |
| MASTER | Volume, limited to about 70% |
| The other buttons | Toy sounds |

After a minute without a touch it dims and naps, and any key wakes it. KNOB1 all the way up is night, the darkest screen.

## Install

You need a computer with Chrome or Edge, Python 3 for the little local web server, and a USB cable that carries data.

1. Open the newest green run on the [Actions page](https://github.com/sveitser/fm1-fun/actions/workflows/build.yml) and download `simulator` at the bottom. It holds the simulator, the installer and the firmware. Unzip it.
2. In that folder run `python3 -m http.server 8820`, then open <http://localhost:8820/install/> in Chrome or Edge.
3. Charge the FM-1, switch it on and connect it. Press Connect, allow MIDI, and press Install. **Do not unplug it while it writes.** It restarts by itself.

The `wanjufang` download is the firmware file alone (`wanjufang.fwsc`), for fm1-base's `fm1_install.py`. M-VAVE's
M-UPGRADE program does not take it: version 3.11 wants a three-digit version number, and says "Invalid OTA firmware".

**"No USB MIDI device found"** means the computer does not see the FM-1 at all, before any firmware is involved:

- Quit M-UPGRADE and any music program, then switch the FM-1 off and on.
- Use a cable that carries data (many only charge), straight into the computer, not through a hub.
- On a Mac, allow the accessory if macOS asks. Audio MIDI Setup → Window → Show MIDI Studio should show the FM-1. If it does not, restart the Mac.

**To go back**, use "Back to official V15" on the [Firmware Hub](https://thefirmwarehub.com). If the FM-1 does not
start, hold OCT− while switching it on, then install again. The hub's [rescue guide](https://thefirmwarehub.com/kb/#the-usb-rescue)
covers the rest. Read it before the first install, and back up any sounds you want to keep.

FM-1s sold since autumn 2026 have a newer flash chip. This firmware supports both chips; some older firmwares do not.

This build has been tested in the simulator, not on a real FM-1. You install it at your own risk.

## Change it

```sh
./build.sh --host                      # the simulator, for tests
mkdir -p app/build/host/checks
app/build/host/wanjufang_host tests/smoke.txt app/build/host/checks    # every bank, knob and game; saves pictures
python3 tools/level_audit.py           # nothing distorts, in any setup
./build.sh --web && python3 tools/preview.py     # play it in the browser (needs Emscripten)
FM1B_TOOLCHAIN=jieli ./build.sh        # the firmware: app/build/wanjufang.fwsc
```

The firmware build needs the JieLi tools once: `.deps/fm1-base/tools/setup_toolchain.sh --only jieli,ac79-sdk`.

- **Use your own voice.** Save a recording as `sounds/voice/<bank>/<name>.wav` (or `.m4a`, `.mp3`) beside the
  `.flac` it replaces, then run `python3 tools/make_voice.py`. It needs ffmpeg and numpy.
- **Change a word on the screen.** Edit it in `app/`, then run `python3 tools/make_zh_font.py` with a Noto Sans SC ExtraBold font file.
- **Change a roar.** `tools/make_roars.py`.
- **Change a drawing.** `app/side.c`.

## Licence

[MIT](LICENSE), as Playroom. The other parts and their licences are in [THIRD_PARTY_NOTICES.md](THIRD_PARTY_NOTICES.md).
