# fm1-fun: 玩具房 (Wanjufang, "toy room")

A toy firmware in Mandarin Chinese for the [M-VAVE FM-1](https://m-vave.com) pocket synthesiser, for a child who
cannot read yet. Press any key and an animal or a dinosaur sings the note. It is about the sound: the picture holds still. Turn a knob and somebody new sings; a voice names the animals, dinosaurs and vehicles.
Nothing a child does can break it, and the one song it builds with the band is kept by itself.

**[Play it in the browser](https://sveitser.github.io/fm1-fun/)** · **[Install it on an FM-1](https://sveitser.github.io/fm1-fun/install/)**

It is an unofficial fork of [Playroom](https://github.com/BrianGreenbaum/fm-1-playroom) by Brian Greenbaum, which
did nearly all of the work.

![Giraffe, Tyrannosaurus, Brachiosaurus and Pteranodon; a piper, a drummer, a Guggemusig player and a Waggis at Basel Fasnacht](docs/creatures.png)

## What is different from Playroom

- **A calm screen.** The picture shows who is singing and holds still. Nothing on it answers a note, a song or a button; only rain and snow move. Its colours are muted to 70%, and grown-ups can [change that](#for-grown-ups).
- **Songs go round** until PLAY stops them, with no fanfare at the end.
- **Mandarin.** Every name is written in Mandarin (simplified characters), and the ones a small child knows are spoken: 19 animals, 8 dinosaurs and 9 vehicles.
- **Dinosaurs** (恐龙): 棘龙 Spinosaurus, 霸王龙 Tyrannosaurus, 异龙 Allosaurus, 三角龙 Triceratops (pink, like the FM-1), 腕龙 Brachiosaurus, 梁龙 Diplodocus,
  翼龙 Pteranodon and 风神翼龙 Quetzalcoatlus, each with its own roar, in tune.
- **New animals**: 犀牛 rhino, 河马 hippo and 长颈鹿 giraffe; the horse is a pony, 小马.
- **Whole bodies.** Pony, rhino, lion, hippo, giraffe and the dinosaurs are drawn side-on, head to tail.
- **Basel Fasnacht** (狂欢节): 短笛 the piccolo, 巴塞尔鼓 the Basel drum (single stroke, flam, ruff, five-stroke roll, and a
  long roll for as long as the key is held), 古格乐 the Guggemusig, never quite in tune, and 瓦吉斯 a Waggis who throws Räppli.
- **Analog synths** (合成器): 锯齿琴 two fat saws, 酸酸琴 an acid bass, 云朵琴 a cloud of strings, 尖叫琴 a screaming sync lead and
  果冻琴 a wobbling jelly. Pressing a held key harder opens them up.
- **Other songs**: Chinese, Basel, Swiss and German ones (below).
- **A band on a double-decker train**: SEQ opens it, and a child builds a song out of players and wagons, without playing a note (below).
- **A fuller sound**: a smooth room instead of a tinny one, a chorus on strings, synths and ghosts, quiet sounds brought up beside loud ones, and synths that drift a little, like old ones.
- **FM drums**: all nine kits are frequency modulation, with pitch drops, metal and snares, and a channel of their own so that they stay tight.
- **Songs to tear up**: hold a toy button while a song plays (below).
- **Three strengths of snow**: snow, heavy snow with wind, and a blizzard.
- **Favourites first**: animals, dinosaurs, vehicles (plane, then train), instruments (piano), then the rest.

## The controls

| Control | What it does |
|---|---|
| Keys | The creature sings that note. Bashing six at once starts a party of sounds and key lights |
| PRESETS | The next box: 动物 animals, 恐龙 dinosaurs, 交通工具 vehicles, 乐器 instruments, 合成器 synths, 打鼓 drums, 海底世界 sea, 太空 space, 怪兽 monsters, 狂欢节 Fasnacht (one click left of the animals) |
| ALGORITHM | The next one in the box |
| SELECT, PLAY | Pick one of 21 songs, and play or stop it. It goes round and round, and the keys light up in time |
| REC | Tap: the lit key is the next note of the song. Hold: a copy-me game |
| SEQ | Opens and closes the [band](#the-band) |
| ARP | One note or a chord for each key |
| OCT−, OCT+ | Lower, higher |
| GLO | Turns the four knobs into a [synth](#glo-the-knobs-become-a-synth), and back |
| KNOB1 to 4 | Weather (sun, rain, snow, heavy snow, blizzard, sunset, night), friends who sing along, silliness, echo |
| MASTER | Volume, limited to about 70% |
| The other buttons | Toy sounds. While a song plays, a way to tear it up; in the band, its players |

After a minute without a touch it dims and naps, and any key wakes it. A song or a band nobody has touched for half an hour stops, too. KNOB1 all the way up is night, the darkest screen.

### The band

Tap SEQ, and there is an empty wagon behind a locomotive. Its five decks are the five buttons FX, SEL, ENV, LFO and EDIT, from the bottom up.
Press one, and somebody gets on and starts to play: whoever is picked now, then drums, bass, piano, strings, a dinosaur.
Nobody has to play a note: every player has eight tunes for its kind, and they all fit together.

![A wagon with two decks, one with five, and a train being built](docs/train.png)

| Control | What it does |
|---|---|
| FX, SEL, ENV, LFO, EDIT | A dark one: somebody gets on. Another player: take that one in hand (yellow frame, bright button). The one in hand: it rests, or plays again. Held: it gets off |
| PRESETS, ALGORITHM | Somebody else takes the place of the player in hand, with the same tune |
| KNOB1 | Which tune, 1 to 8 |
| KNOB2, KNOB3 | Few or many notes; low, middle or high |
| KNOB4 | The speed of the whole band |
| Keys, then REC | Play along in the sound of the player in hand. REC keeps the last two bars as that player's own tune, a ninth on KNOB1 |
| SAVE | Hooks on another wagon, a copy of this one to change. Held: unhooks this one. A train has up to eight |
| SELECT | Walks along the train. The wagon you stop at goes round and round |
| PLAY | The whole train from the first wagon, again and again. Once more: quiet |
| GLO | Its [synth](#glo-the-knobs-become-a-synth) works on the whole band |
| Hold SEQ | A new song. Hold it again before anybody gets on, and the old one is back |

SEQ again, and the band is put away. The song is saved by itself, a few seconds after the last touch, and is there again after
the FM-1 was off. There is one song.

### Tearing up a song

Start a song with PLAY, then hold a button. Let go, and the song carries on. Two at once work too.

| Hold | What happens to the song |
|---|---|
| FX | It sticks on one note, like a scratched record |
| SEL | Twice as fast and an octave higher |
| ENV | It runs down like a tape, and up again when you let go |
| LFO | It swings up and down like a siren |
| EDIT | Its notes come in any order |
| SAVE | It runs backwards |
| SEQ | It crackles like a broken radio |

### GLO: the knobs become a synth

Press GLO: it lights up, and the four knobs shape the whole sound, songs and keys alike. Press it again, and the sound glides back to
clean and the knobs are weather, friends, silliness and echo again. GLO itself makes no sound. The knobs work on each other, as on an analog synth:

| Knob | What it does | Turned up |
|---|---|---|
| KNOB1 detune | Adds a second copy, out of tune | Thick, then seasick, then a fifth apart |
| KNOB2 feedback | Drives the filter's output back into it | Warm, fuzzy, growling, and ringing when the cutoff is low |
| KNOB3 cutoff | One resonant low-pass filter | From under a blanket to wide open |
| KNOB4 wobble | Moves the cutoff by itself | Slow waves, then a fast wub-wub |

A card shows all four while one of them is turned, with its number: an empty bar is zero. They stay where they were turned until a nap. The buttons that tear up a song still work on top.

### For grown-ups

Hold OCT− and OCT+ together for three seconds, until the screen says COLOUR. Keep holding and turn SELECT: left for less colour,
down to grey, right for more. One click below 0% is SCREEN OFF: a black screen, also at the next start, while sounds, voices and lights carry on
(the FM-1 cannot switch its backlight off and on again, so a faint glow stays in a dark room). Let go to save it; it stays after a restart. (HOME, while you hold, shows or hides how hard the sound engine works.)

### The songs

1. **Chinese**: 两只老虎, 小毛驴, 找朋友, 新年好, 茉莉花, 卖报歌
2. **Basel**: Z'Basel an mym Rhy, Glaine Zottelbär (to the tune of "Ich bin ein dicker Tanzbär"), Rite, rite, Rössli, Hans im Schnäggeloch
3. **Swiss**: Det äne am Bergli, Es Buurebüebli, Vo Luzern gäge Wäggis, Ramseiers wei go grase
4. **German**: Ich geh mit meiner Laterne, Laterne, Laterne (Sonne, Mond und Sterne), Das Krokodil-Lied (Ei, was kommt denn da?), Hopp, hopp, hopp, Schwäbsche Eisebahne, Alle meine Entchen
5. 生日快乐, Happy Birthday

## Install

You need a computer with Chrome or Edge, and a USB cable that carries data.

1. Charge the FM-1, switch it on and connect it.
2. Open **<https://sveitser.github.io/fm1-fun/install/>** in Chrome or Edge. It says which version it holds.
3. Press Connect, allow MIDI, and press Install. **Do not unplug it while it writes.** It restarts by itself.

**Which version is on the FM-1?** For the first six seconds after it is switched on, the screen shows it at the bottom:
`v11`. No number means version 1 or 2.

The `wanjufang` download of a [build](https://github.com/sveitser/fm1-fun/actions/workflows/build.yml) is the firmware file alone (`wanjufang.fwsc`), for fm1-base's `fm1_install.py`. M-VAVE's
M-UPGRADE program does not take it: version 3.11 wants a three-digit version number, and says "Invalid OTA firmware".

**"No USB MIDI device found"** means the computer does not see the FM-1 at all, before any firmware is involved:

- Quit M-UPGRADE and any music program, then switch the FM-1 off and on.
- Use a cable that carries data (many only charge), straight into the computer, not through a hub.
- On a Mac, allow the accessory if macOS asks. Audio MIDI Setup → Window → Show MIDI Studio should show the FM-1. If it does not, restart the Mac.

**To go back**, use "Back to official V15" on the [Firmware Hub](https://thefirmwarehub.com). If the FM-1 does not
start, hold OCT− while switching it on, then install again. The hub's [rescue guide](https://thefirmwarehub.com/kb/#the-usb-rescue)
covers the rest. Read it before the first install, and back up any sounds you want to keep.

FM-1s sold since autumn 2026 have a newer flash chip. This firmware supports both chips; some older firmwares do not.

An earlier version of this firmware runs on a real FM-1; each new build is tested in the simulator only. You install it at your own risk.

## Change it

```sh
./build.sh --host                      # the simulator, for tests
mkdir -p app/build/host/checks
app/build/host/wanjufang_host tests/smoke.txt app/build/host/checks    # every bank, knob and game; saves pictures
app/build/host/wanjufang_host tests/band.txt app/build/host/checks     # the band
python3 tools/level_audit.py           # nothing distorts, in any setup
./build.sh --web && python3 tools/preview.py     # play it in the browser (needs Emscripten)
FM1B_TOOLCHAIN=jieli ./build.sh        # the firmware: app/build/wanjufang.fwsc
python3 tools/space.py                 # what takes how much space in it, and how much is left
```

The firmware build needs the JieLi tools once: `.deps/fm1-base/tools/setup_toolchain.sh --only jieli,ac79-sdk`.

- **See what fills it up.** `python3 tools/space.py` lists each part of the last firmware built; `--all` adds the biggest things in each, and `--than old.elf` shows what changed since another build.
- **Use your own voice.** Save a recording as `sounds/voice/<bank>/<name>.wav` (or `.m4a`, `.mp3`) beside the
  `.flac` it replaces, then run `python3 tools/make_voice.py`. It needs ffmpeg and numpy.
- **Change a word on the screen.** Edit it in `app/`, then run `python3 tools/make_zh_font.py` with a Noto Sans SC ExtraBold font file.
- **Give it a version.** `id_prefix` in `app/fm1.toml`: the two digits after `7831`.
- **Change a roar.** `tools/make_roars.py`.
- **Change a drawing.** `app/side.c` (animals and dinosaurs), `app/fasnacht.c`, `app/songpics.c`.
- **Change a synth, or what GLO does.** `app/synth_sound.c`.
- **Change the band's tunes.** `app/band.c`: tunes, basses, chords and beats are tables of letters at the top.
- **Change a drum.** `app/drum_sound.c`: each kit is a table of five drums.
- **Change the room, the chorus or the loudness.** `app/bus_sound.c`.
- **Change a song.** `app/songs.c`; its picture is in `app/songpics.c`.

## Licence

[MIT](LICENSE), as Playroom. The other parts and their licences are in [THIRD_PARTY_NOTICES.md](THIRD_PARTY_NOTICES.md).
