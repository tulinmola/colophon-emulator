---
title: Sound and the keyboard
description: The CPC's key matrix, the 8255 and the AY-3-8912 it is read through, the sound that chip makes, and the voltages at the stereo socket.
order: 7
---

A CPC reads its keyboard the long way round: the processor asks the 8255, which asks the sound chip, which reads the grid. So the three parts share a page. What is left out of them is in [the limits](../limits/cpc.en.md#sound-and-the-keyboard).

## The keyboard

The matrix is 10 lines of 8 switches. A program selects a line with the low four bits of the 8255's port C and reads it through the AY-3-8912's port A, which is that chip's register 14. A pressed key pulls its bit to 0, so an untouched keyboard reads `&FF`. Four bits can name 16 lines and the board wires 10: lines 10 to 15 read `&FF`.

Port A answers with the matrix only while the AY-3-8912's register 7 leaves it an input. Turned to an output, register 14 reads back its own latch.

Both joysticks are in the matrix. Joystick 0 has line 9 to itself, all but bit 7, which is DEL. Joystick 1 shares line 6 with the letters, which is why its directions can be played from the keyboard and why two-player games pick their keys carefully.

A key is named by its line and its bit, numbered as the CPC's own documentation numbers its key codes. The legends are a UK keyboard's.

*Basis:* graded: the firmware's own scan reads every character typed at it ([the machine tier](../evidence/machine-tier.en.md)). Documented: Kevin Thacker's [Reading the keyboard and Joysticks](https://cpctech.cpcwiki.de/docs/keyboard.html) for the matrix table. That table prints the comma and full stop keys crossed; the firmware's own translation is followed.

## The 8255

The 8255 has three 8-bit ports and a control register, at `&F4xx` to `&F7xx`. Mode 0, plain input and output, is the only mode implemented, and the only one any program on these machines selects.

| Port | Bits | Wired to |
| --- | --- | --- |
| A | 7–0 | the AY-3-8912's data bus |
| B | 7 | the cassette's play head |
| B | 6 | the printer's ready line, inverted; high with no printer |
| B | 5 | the expansion port; low |
| B | 4 | the refresh-rate link; high is 50Hz |
| B | 3–1 | the manufacturer's links; 7 is Amstrad |
| B | 0 | the CRTC's VSYNC |
| C | 7, 6 | the AY-3-8912's BDIR and BC1 |
| C | 5 | the cassette's write line |
| C | 4 | the cassette's motor |
| C | 3–0 | the keyboard line selected |

The links are soldered on the board: software reads them and cannot change them. A machine is 50Hz and Amstrad's unless a host says otherwise, and the firmware chooses between the two CRTC tables in its ROM by the refresh-rate link. Such a machine, with nothing connected, reads port B as `&5E` with VSYNC down and `&5F` with it up, the two values [Shaker](https://shaker.logonsystem.eu/) D (R) names for it. The cassette's three pins are on [the cassette's page](cassette.en.md).

### Directions and latches

**A port set to input.** Its outputs go to high impedance and the pull-ups win, so it presents `&FF` to whatever is wired to it. That is what the device on the other side reads while the processor is reading, and getting it wrong stays invisible until something depends on it. *Here:* as documented. *Basis:* documented: Kevin Thacker's [8255 PPI](https://cpctech.cpcwiki.de/docs/8255cpc.html).

**Reset.** Every port is an input and every latch is cleared to 0. *Here:* as documented. *Basis:* documented: OKI's [MSM82C55A-2 datasheet](https://cpctech.cpcwiki.de/docs/datasheet/msm82c55a.pdf).

**A control word.** With bit 7 set it configures the ports and clears the output latches. Without it, the word sets or clears a single bit of port C. *Here:* as documented. *Basis:* documented: the MSM82C55A-2 datasheet.

**A read of the control register.** "8255 PPI" calls the register write only, and the datasheet calls reading it an illegal condition. *Here:* it reads as the last mode word, `&9B` since reset. *Basis:* ours.

## The AY-3-8912

The AY-3-8912 sounds. It has 16 registers and one 8-bit port, and is addressed through function lines: BDIR and BC1 say do nothing, latch a register number, write the latched register, or read it. The CPC ties the chip's BC2 and A8 high.

Its clock is the board's sound clock, 1MHz. The chip moves its generators once every 8 clocks, 125000 steps a second.

| Generator | Period | One cycle |
| --- | --- | --- |
| Tone A, B, C | TP, 12 bits | 16·TP clocks: a whole wave |
| Noise | NP, 5 bits | 16·NP clocks: one move of a 17-bit shift register |
| Envelope | EP, 16 bits | 256·EP clocks: 16 steps of its level |

A channel's tone and its noise, each unless register 7 disables it, gate the channel's amplitude onto its output. The amplitude is the channel's own or the envelope's level, and the output is a level from 0 to 15. A channel with both disabled gives its amplitude steadily.

*Basis:* documented: General Instrument's [AY-3-8910/8912 data manual](https://github.com/floooh/emu-info/blob/93d132f/gi/GI_AY-3-8910_Feb-1979.pdf) of February 1979 (§3.1 to §3.5), and deathsoft and lvd's [model of the chip's die](https://github.com/lvd2/ay-3-8910_reverse_engineered/blob/cf8d14d/rtl/ay_model.v) for the timing to the clock, held clock by clock over 47 scenarios.

**`SOUND 1,142`** plays 440Hz. The firmware writes a tone period of 142, channel A turns over every 1136µs, and a whole wave is 440.14Hz. That is the international A of the 6128's [user manual](https://archive.org/details/amstrad-cpc-6128-user-manual), by its `PERIOD = ROUND(62500/FREQUENCY)`. [SOFT 968](https://archive.org/details/SOFT968TheAmstrad6128FirmwareManual), the firmware manual, gives `Tone period = 125 000 / Frequency`, an octave higher. *Basis:* graded: the 6128's firmware plays it (the machine tier). The pitch rests on the 1MHz the board's diagram names and the chip's division by 16; no recording of a real CPC was found.

### An address above 15

An address above 15 selects nothing. An address on the chip's bus is 8 bits and a register number 4, and the chip takes the top four as its own select, matched against 0000. An address that fails it latches nothing and leaves the chip deaf to writes and silent on reads until one passes, as the silicon does, and a reset leaves it so too. A program reading it then gets `&FF`, the lines between the two chips standing high with neither driving them. *Basis:* documented: the data manual (§2.1.1) and the die's model.

Real machines are on record for that read. Notes in Kevin Thacker's [ACID test of the sound chip](https://github.com/floooh/emu-info/tree/93d132f/tests/cpc/acid/psg) have `&FF` from CPCs with CRTC types 1 and 2, at addresses `&F0` to `&FF`, the only ones it tries, and from a Plus at every address past 15. A KC Compact gives something else.

## The stereo socket

A level is not yet a voltage: what it makes depends on what the pin drives. The levels become voltages by one measurement, Couriersud's of an AY-3-8910's channel B into 983Ω in 2014, as [MAME's `ay8910.cpp`](https://github.com/mamedev/mame/blob/dd06c01/src/devices/sound/ay8910.cpp) quotes it. Each of a CPC's outputs has 1K to ground beside its paths to the speaker and the socket, and 983Ω is the nearest load he measured.

| Level | mV | Level | mV |
| --- | --- | --- | --- |
| 0 | 0 | 8 | 123.7 |
| 1 | 10.6 | 9 | 198.6 |
| 2 | 15.0 | 10 | 280.3 |
| 3 | 22.2 | 11 | 354.8 |
| 4 | 32.0 | 12 | 470.2 |
| 5 | 46.6 | 13 | 603.0 |
| 6 | 66.5 | 14 | 753.0 |
| 7 | 103.9 | 15 | 925.0 |

A side of the socket is two outputs joined as the board's resistors join them: A through 10K with B through 22K on one side, C through 10K with B through 22K on the other. To a listener that draws no current, a side stands at 22 parts in 32 of A's or C's voltage and 10 of B's. So A or C alone at full volume swings its side between 0 and 636mV, and B alone gives each side 289mV.

The socket has no capacitor and no filter, so a side carries the outputs' DC. A's side is taken as the left, as [cpcwiki](https://www.cpcwiki.eu/index.php/PSG) has it; no Amstrad document names the sides. `cpc_sound_socket` hands a host the two sides, left and right, in tenths of a millivolt, and [the command line](../command-line.en.md) writes them to a file.

*Basis:* ours: Couriersud's measurement and the resistors of the CPU circuit diagram in the [CPC6128 service manual](https://archive.org/details/Amstrad_CPC6128_Service_Manual_1985_Amstrad_Consumer_Electronics_a); no test holds a voltage.
