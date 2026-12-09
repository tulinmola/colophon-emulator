---
title: The command line
description: Booting a machine, giving it a disc or a tape, typing at it, and carrying away a picture, its sound, a snapshot, or a map of everything it wrote.
order: 6
---

The command line is the plainest host there is: it builds a machine, runs it for a fixed number of frames, types what it was told to, and writes out what it was asked for. Nothing consults a clock, so the same command writes the same bytes every time.

A C compiler and `make` are the whole toolchain. `make` builds `build/emulator`, and `make roms` fetches the firmware once, the AMSDOS ROM the disc interface brings among it.

## The two commands

```sh
build/emulator boot --machine NAME [options]
build/emulator run SNAPSHOT --machine NAME [options]
```

`boot` starts a machine from reset. `run` picks one up from a snapshot. Both then run their frames, type and wait in the order given, and write.

The machine must always be named. There is no default, because none of the machines is the ordinary case; asked without one, the tool lists what it has. A snapshot's format is decided by its name: a `.sna`, or for a Spectrum a `.z80` or a `.szx`, in capitals or not. The file is never sniffed.

```sh
build/emulator boot --machine cpc6128 --screenshot ready.png
build/emulator boot --machine cpc464 --type 'PRINT 2+2\n' --screenshot sum.png
build/emulator boot --machine cpc6128 --type 'MODE 0\n' --save state.sna
build/emulator run state.sna --machine cpc6128 --type 'BORDER 6\n' --screenshot resumed.png
build/emulator run state.sna --machine cpc6128 --crtc-type 1 --screenshot as-type-1.png
build/emulator boot --machine cpc6128 --full-raster --screenshot raster.png
build/emulator boot --machine cpc6128 --type 'PRINT 2+2\n' --writes heat.png
build/emulator boot --machine cpc6128 --disc shaker27.dsk --type 'CAT\n' --wait 150 --screenshot catalogue.png
build/emulator boot --machine spectrum48 --screenshot sinclair.png
build/emulator boot --machine spectrum48 --type 'p2+2\n' --wait 10 --screenshot sum.png
build/emulator boot --machine spectrum48 --tape game.tap --type 'j""\n' --wait 3000 --screenshot loaded.png
build/emulator boot --machine spectrum48 --save state.sna
build/emulator run state.sna --machine spectrum48 --screenshot resumed.png
build/emulator boot --machine spectrumplus2 --screenshot menu.png
build/emulator boot --machine spectrumplus2 --type '\d\n' --wait 18 --type 'print 2+2\n' --wait 10 --screenshot sum.png
build/emulator boot --machine spectrumplus2 --type '\d\d\d\n' --wait 117 --type 'p2+2\n' --wait 10 --screenshot sum48.png
build/emulator boot --machine spectrumplus2 --tape game.tzx --type '\n' --wait 3000 --screenshot loaded.png
build/emulator boot --machine spectrumplus2 --type '\d\n' --wait 18 --save plus2.sna
build/emulator run plus2.sna --machine spectrumplus2 --screenshot resumed.png
build/emulator run game.z80 --machine spectrumplus2 --wait 50 --screenshot game.png
```

The first of them writes this:

![A CPC 6128's screen after boot: the Amstrad 128K Microcomputer banner, the copyright lines, BASIC 1.1 and Ready over a cursor, in yellow on blue](cpc/ready@2x.png)

## The options

| Option | Effect |
| --- | --- |
| `--machine NAME` | Which machine: `cpc6128`, `cpc664`, `cpc464`, `spectrum48` or `spectrumplus2`. Required. |
| `--crtc-type N` | A CPC's. Which of [the five CRTCs](cpc/crtc-types.en.md) to build it with, 0 to 4. The default is 0. |
| `--roms DIRECTORY` | Where the ROM images are. The default is `roms`. |
| `--frames N` | Frames to run before typing. The default is 78 on a CPC, 128 on a 48K, 89 on a +2. |
| `--type TEXT` | Type this once the machine has booted. See [typing](#typing). |
| `--wait N` | Run this many frames more. |
| `--sixty-hz` | A CPC's. Wire the refresh link for 60Hz. |
| `--screenshot PATH` | Write [the picture](#the-picture) here as a PNG. |
| `--full-raster` | The whole beam path and not only the picture. |
| `--no-double` | One image line for each raster line. |
| `--writes PATH` | A CPC's. Write [a map of memory writes](#the-map-of-writes) here as a PNG. |
| `--sound PATH` | Write [the sound](#the-sound) here as a 48kHz WAV. |
| `--sound-steps PATH` | Write the sound here at every step of it, unfiltered. |
| `--save PATH` | Write the machine here as a `.sna` snapshot. |
| `--tape PATH` | Put this `.tzx`, `.cdt` or `.tap` in the deck. |
| `--disc PATH` | A CPC's. Put this `.dsk` in drive A. |
| `--disc-b PATH` | A CPC's. Put this `.dsk` in a drive on connector B. |
| `--drive-b HEADS` | A CPC's. Connect a drive with 1 or 2 heads to connector B. |
| `--save-disc PATH` | A CPC's. Write drive A's disc here when the run is done. |

`emulator --help` prints the same list, and is the copy that cannot fall behind the code.

`--type` and `--wait` may each be given more than once, up to 64 of them together, and are done in the order given, after the frames. An option marked a CPC's is refused on a Spectrum, and the tool says which one it will not do.

The command line traces nothing and sets no breakpoint. [Observation](observation.en.md) says how a host watches a machine, and the [player](https://github.com/tulinmola/colophon-player) carries the debugger.

## Typing

`--type` holds keys down; it does not inject characters. What arrives is what the firmware makes of the keypress, through the key matrix, as a typist's keystroke would.

- **A 48K's keywords.** Its 40 keys carry over 200 meanings, and at the start of a line a letter is a keyword: `p` is PRINT and `j` is LOAD.
- **A +2's menu.** It is the picture below. It moves on the cursor keys and chooses on ENTER: `\n` alone chooses the Tape Loader, `\d\n` 128 BASIC, and `\d\d\d\n` 48 BASIC. 128 BASIC takes its keywords letter by letter, "you type each word in full", as Sinclair's [Spectrum 128 Introduction](https://jacekmatulewski.fizyka.umk.pl/zx/doc/man128.txt) puts it. 48 BASIC is a 48K's.
- **Escapes.** On every machine `\n` is Return or ENTER, `\b` Del or DELETE, and `\u`, `\d`, `\l`, `\r` the cursor keys. `\e` is Escape on a CPC and BREAK on a Spectrum. A CPC also takes `\t` for Tab and `\\` for a backslash.
- **A Spectrum's shifted keys.** All its escapes but `\n` are a key held with CAPS SHIFT, as the legends above a 48K's keys read: the arrows over 5 to 8, DELETE over 0, BREAK over SPACE.
- **What cannot be typed.** A character or an escape the machine's keyboard cannot produce is refused, not dropped. A Spectrum has no Tab, and its backslash is in extended mode, where `--type` does not go.

![A +2's screen after boot: its menu of Tape Loader, 128 BASIC, Calculator and 48 BASIC under a 128 banner with the Spectrum's stripes, over © 1986, © 1982 Amstrad Consumer Electronics plc](spectrum/menu.png)

The firmware scans the keyboard once a frame, so a key is held for at least one scan and released for at least one more. A CPC takes 3 frames each way, about 8 characters a second of the machine's time. A Spectrum wants 6 frames of release, because its ROM holds a key for 5 before it can be pressed again.

A machine that has been given something to do needs a `--wait` before the next thing typed. A +2's menu reads the keyboard again 12 frames after 128 BASIC is chosen and 78 after 48 BASIC is; the examples wait half as long again.

## Tapes and discs

**A tape** on a CPC starts when the machine turns its motor. A Spectrum has no motor line, so its tape starts when the machine is first left to run after something is typed, or once the boot's frames have run if nothing is. Either way the cassette's leader passes first: 5.7 seconds of silence, about 285 frames, less whatever silence the image kept. A `--wait` has to allow for it. A `.tap` goes only into a Spectrum. [The cassette](cpc/cassette.en.md) and [the tape](spectrum/tape.en.md) say what plays and what is refused.

**A disc** is read whole into memory, with room after it for every track to be formatted once more. What the machine writes lands in that copy and reaches a file only through `--save-disc`, in the extended layout; the image named by `--disc` is never touched, and `--save-disc` without a disc in drive A is refused. Drive B's disc is not saved. A 464 given a disc or a drive gets the disc interface plugged in to take it. `--disc-b` connects a drive with two heads unless `--drive-b` says otherwise.

**A snapshot** is written as a `.sna`, each machine in its own format. A `.z80` or a `.szx` is read and never written, and a Spectrum refuses to write a `.sna` under a name ending in either. A snapshot given to `run` goes into a machine of the CRTC type `--crtc-type` names, or a type 0 without it, whatever it was taken on.

## Why those frame counts

Each default is measured, then lengthened to leave room: a CPC's to nearly twice its measure, a Spectrum's to half as much again.

| Machine | What was measured | Default |
| --- | --- | --- |
| `cpc6128` | The boot screen stops changing at frame 42 | 78 |
| `spectrum48` | The first keystroke is taken at frame 85 | 128 |
| `spectrumplus2` | A key held from frame 59 is taken | 89 |

- **A CPC** was measured by counting the text's pixels frame by frame; the 664 and the 464 settle sooner. Wait states moved the figure only from 39, because the firmware's boot waits on its 300Hz ticker far more than it computes. So a successful boot is no evidence about timing.
- **A 48K** shows its copyright message by frame 50 and its cursor by 65, and drops a key typed before 85. It was measured by typing `p2+2` one frame later each time and reading the answer off the screen. A screenshot alone would not show the failure.
- **A +2** shows its menu by frame 62. It was measured by typing `\d\n` one frame later each time and looking for 128 BASIC; a frame too soon, the cursor is dropped and the ENTER opens the Tape Loader.

## The picture

By default the screenshot is the window a monitor shows: the picture with a border around it, and the flyback left out.

| Machine | The window | The whole raster |
| --- | --- | --- |
| A CPC | 768 by 544 | 1024 by 624 |
| A 48K | 352 by 264 | 448 by 312 |
| A +2 | 352 by 264 | 456 by 311 |

A CPC's raster lines are drawn twice, so the image stands at the proportions a screen had. `--no-double` gives them once: 768 by 272, or 1024 by 312 for the whole raster. A Spectrum's are never doubled, because at two samples to a T-state they already stand right.

`--full-raster` crops nothing: sync and blanking, the whole border, and the corner the flyback never sweeps.

![The whole raster of a CPC 6128 after BORDER 6: sync and blanking in black down the left and across the top, a red border, and inside it the blue picture with its text](cpc/raster@2x.png)

In that picture black is sync and blanking, red the border, and blue the 640 by 200 pixels a program draws in. [Video](cpc/video.en.md) says what places each of them.

The PNGs are compressed only as far as a machine's picture repeats, which is far: a 6128's boot screen is 13KB and a 48K's 3KB.

## The map of writes

This is a CPC's alone, because what it records is read off the 6845.

`--writes` draws every write the machine made, on the screen where the beam put it. It uses the same crop and the same line doubling as the screenshot, so the two images lie over one another exactly.

![A CPC 6128's screen after PRINT 2+2: the boot banner, the command, its answer 4 and Ready](cpc/sum@2x.png)

![The map of writes for the same run: bands of orange, yellow and white where bytes were written, two of them above the banner where the screen is now empty, on a magenta ground where each byte was written twice, and black where the border is](cpc/writes@2x.png)

- **Where a byte lands is recorded, not calculated.** Each character the host reads the address the 6845 put out and gives it to the samples the beam has just painted, a microsecond after the fetch. Inverting the address formula would need the CRTC's registers to hold still for a frame, and the programs worth reading do not let them.
- **The scale is logarithmic and taken over displayed bytes alone.** Black was never written. From dark blue, a byte written once, the colour runs through magenta and yellow to white, the most-written byte on show. The firmware's stack is written far harder than any pixel, and would flatten everything else.
- **It shows history.** Two bands stand above the banner, where the screenshot shows nothing: writes the boot made and then scrolled away. The whitest band is the line that was typed. The screenshot shows the end state, and the map what happened.

The machine is told nothing about any of this. [Observation](observation.en.md) says why there is nothing to switch on.

## The sound

Both files are in tenths of a millivolt and cover the whole run, typing included.

| Machine | What the file holds | A value to know it by |
| --- | --- | --- |
| A CPC | The stereo socket, two channels | A alone at full volume: 636mV, 6359 in the file |
| A 48K | The voltage across the speaker | Bit 4 of port `0xFE` set: 2.16V, 21600 |
| A +2 | The modulator's audio input | At rest: 1.77V, 17702 |

The levels and what each leaves out are on [a CPC's sound](cpc/sound.en.md), [the 48K](spectrum/48k.en.md) and [the +2](spectrum/plus2.en.md). A file's full scale is 32767: a CPC's loudest single channel reaches about a fifth of it, and a 48K's beeper about seven tenths. A CPC's socket carries its DC, and so does its file. A +2's file carries a DC its modulator never sees: each source reaches that input through a capacitor, which is left out.

**`--sound-steps`** is the sound at each of the machine's steps and nothing more: integers from integers, the same bytes on every compiler, and the file to measure a game's sound with. A CPC's step is its sound chip's, 125,000 a second. A Spectrum's is the T-state, 3,500,000 a second on a 48K and 3,546,895 on a +2. That is about 7MB for each second a Spectrum runs and 0.5MB for a CPC's, and a WAV holds 4GiB, about 10 minutes of a Spectrum. Few players open a WAV at these rates.

**`--sound`** is the same sound at 48kHz, to be heard. A step that falls between two samples is laid down where it fell, as a low-pass filter at 24kHz passes it. A tone keeps its pitch, whatever folds back below 20kHz is at least 80dB down, and a sharp edge rings and overshoots by about a tenth. The machine's time begins at the file's first sample.

The machine is told nothing here either: what it sounds is read from its fields after every tick.
