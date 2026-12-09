---
title: The +2
description: Amstrad's grey +2 — the paging register at port 0x7FFD, what its ULA contends, its sound chip, its two sound outputs and its joystick sockets.
order: 2
---

Amstrad's grey +2 is the Spectrum 128 remade, and it is built here as such: a 7K010 ULA, 8 banks of RAM, 2 ROMs in one chip, and an AY-3-8912 sound chip on the bus beside the ULA. What its ULA shares with a 48K's is on [the ZX Spectrum](index.en.md).

## The machine

![A +2's screen after boot: its menu of Tape Loader, 128 BASIC, Calculator and 48 BASIC under a 128 banner with the Spectrum's stripes, over © 1986, © 1982 Amstrad Consumer Electronics plc](menu.png)

It boots to its menu, opens 128 BASIC and answers arithmetic spelt out letter by letter there, and opens 48 BASIC, which locks its paging and runs its copy of the 48K's ROM, amended, as a 48K would. *Basis:* graded: the +2's own ROMs ([the machine tier](../evidence/machine-tier.en.md)).

## The ULA

A [7K010](index.en.md#the-numbers), marked Amstrad 40056 on a grey +2. It draws lines of 228 T-states, 311 of them, 70908 T-states to a frame, and holds the interrupt for 36. The picture and its contention start 14363 T-states after the interrupt, which is the 128's frame run a T-state late.

*Basis:* graded: Patrik Rak's Timing Test, every entry of all 9 of its tables as Víctor Iborra photographed them on a Spanish grey +2 — a NOP in contended memory, INs from 6 ports and a RET at 0xC000 among them — and his photograph of Jan Bobrowski's minfo, which reads the frame as 70908 and the interrupt as 36 ([the Spectrum's test programs](../evidence/spectrum-programs.en.md)).

## Memory and paging

The ROM chip holds 32K: Amstrad's revision of the 128's ROM, and the 48K's ROM, amended. The RAM is 8 banks of 16K. Bank 5 always answers at 0x4000 and bank 2 at 0x8000.

**Port 0x7FFD.** The paging register: 6 bits, clear after reset.

| Bits | Chooses |
| --- | --- |
| 0 to 2 | the bank that answers at 0xC000 |
| 3 | the screen the ULA draws: bank 5's, or bank 7's when set |
| 4 | the ROM at 0x0000: the 128's, or the 48K's when set |
| 5 | the lock, which holds the register until reset |

**When it takes its byte.** As the write ends, on the access's last T-state. *Basis:* graded: Brendan Alford's run of Rak's ptime, which switches the screen at a T-state the user picks, matched at all 20 of the T-states he read.

**A read of port 0x7FFD.** The register is decoded from two address lines, A15 and A1 both low, on a read as readily as on a write. So a read pages the machine with whatever byte the processor takes, on most of the frame the floating bus's 0xFF: bank 7, the second screen and the 48K's ROM, all locked. That is the crash owners of +2s report. *Basis:* documented: [JL's reading of the paging logic](https://trastero.speccy.org/cosas/JL/Pal/PAL10H8.html) and the [owners' reports](https://worldofspectrum.org/forums/discussion/35523/please-test-your-zx128-2-grey-model).

## What the ULA contends

The ULA wants 0x4000 to 0x7FFF, as on a 48K, and 0xC000 to 0xFFFF as well whenever an odd bank is paged there — ports in that range included, locked or not. The paging logic shows the ULA an odd bank at 0xC000 as if it lay at 0x4000. *Basis:* documented: [Patrik Rak's measurement](https://worldofspectrum.org/forums/discussion/comment/215386/#Comment_215386) on a 128, whose paging logic a +2 carries; graded: Rak's Timing Test for 0x4000 to 0x7FFF and for an even bank at 0xC000, which it finds free.

## The sound chip

An AY-3-8912, the chip [a CPC](../cpc/sound.en.md) has. It is decoded from A15 high and A1 low, with A14 choosing between its two ports, and runs at half the processor's clock.

| Port | Written | Read |
| --- | --- | --- |
| 0xFFFD | selects a register | reads the register |
| 0xBFFD | writes the register | nothing: the floating bus |

On a real +2 the chip's port A carries the keypad and the RS232 socket; here nothing is plugged into either: [the +2's limits](../limits/spectrum.en.md). *Basis:* documented: the [Spectrum 128 Service Manual](https://archive.org/details/zx-spectrum-128-service-manual).

**`PLAY "c"`.** Sounds middle C on channel A, a wave every 13568 T-states. *Basis:* graded: the +2's ROM.

## The two sound outputs

A +2 has no loudspeaker. Three sources are mixed through resistors: the sound chip's three channels, through one transistor whose voltage falls as their currents add; the ULA's MIC pin, which carries bits 4 and 3 of [port 0xFE](index.en.md#port-0xfe) together, as a 48K's one pin does; and the tape's line, which the amplifier of the datacorder, the +2's own cassette deck, clips into a near square and the board divides to about 1.2V high and nothing low on the ULA's EAR pin.

**The television.** What a host plays is the voltage at the audio input of the modulator that sends the sound to the television.

**The SOUND socket.** A monitor takes its sound there instead, and a host can have that too. The same three sources meet through equal resistors, and the tape's line comes in before the board divides it for the EAR pin.

A loading tape is heard on both: the tape's line is part of what `spectrum_sound` gives for the television and of what `spectrum_sound_socket` gives for the SOUND socket.

### The levels

| Source | Television | SOUND socket |
| --- | --- | --- |
| At rest | 1.77V | 0.99V |
| Bit 4 | up 0.56V, to 2.33V | up 1.07V |
| Bit 3 alone | up 0.06V, to 1.83V | up 0.11V |
| Bits 4 and 3 | up 0.58V, to 2.35V | up 1.12V |
| One channel | down 0.19V | down 0.095V |
| Three channels | down 0.56V | down 0.284V |
| Tape high | up 0.21V | up 1.1V |

Each channel is at its loudest.

On the television bit 4 moves the mix about three times as far as one channel, and as far as all three together. A playing tape moves it three-eighths to two-fifths as far as bit 4 does, some 8 to 8.5dB below it as bit 3 stands. At the socket the beeper stands nearly four times as loud as all three channels together, and a playing tape about as loud as the beeper.

**`BEEP 1,0`.** In 48 BASIC it keeps the 48K's loop and its 13372 T-states a wave, on the MIC pin, which at the +2's faster clock is 265.25Hz, a little sharp of middle C. *Basis:* graded: the +2's ROM.

*Basis:* documented: [Ian Worsley's redraw](https://retroisle.com/sinclair/zxspectrum/Technical/Hardware/ZXSpectrum%2B2Schematics.png) of the board, with which [Amstrad's service manual](https://k1.spdns.de/Vintage/Sinclair/86/ZX%20Spectrum%2B2/Repair/Service%20Manual%20%2B2.pdf) and its parts list agree at the socket; ours: the MIC pin's levels and the tape's. What both outputs leave out: [the +2's limits](../limits/spectrum.en.md).

### What the manual and owners say

Of loading, the +2's [manual](https://archive.org/details/sinclair-zx-spectrum-plus-2-manual) says "If your TV's volume control is turned up, you will also hear a varying high-pitched tone", and that a lead-in "should produce a clear, steady high pitched note". [One restorer](https://retrorepairsandrefurbs.com/2021/07/07/sinclair-zx-spectrum-128k2-grey-restoration/) found the sound chip "significantly quieter than the beeper audio from the ULA". At the socket [Scott-Falk Hühn](http://s-huehn.de/spectrum/en/hardware1.htm#sp2-2b) found "the sound chip is much too quiet, the beeper too loud and the cassette recorder terribly loud when loading a program".

## The joystick sockets

The two sockets, on the left-hand side of the case, are read by a chip on the processor's side of the bus, which Worsley's redraw labels Amstrad's 40057. It pulls a bit low for each switch held when its own half-row is read, "designed to work exactly like the Interface Two", as the manual says.

| Switch | JOYSTICK 1 | JOYSTICK 2 |
| --- | --- | --- |
| left | 6 | 1 |
| right | 7 | 2 |
| down | 8 | 3 |
| up | 9 | 4 |
| fire | 0 | 5 |

JOYSTICK 1 reads on the half-row of 0 to 6 and JOYSTICK 2 on that of 1 to 5. Each direction reads as the number key on its bit, so "From BASIC, these read as the number keys", in 128 BASIC and in 48 BASIC alike. The keys still read with them. A direction is held and let go apart from the key it reads as, since the chip is not on the matrix. *Basis:* documented: the +2's manual; graded: the +2's ROM, in both BASICs.

A host holds a switch by setting its bit in the machine's `joysticks` field, one byte to a socket; [`src/spectrum.h`](https://github.com/tulinmola/colophon-emulator/blob/main/src/spectrum.h) names the bits.

The redraw shows the chip's pins and not its logic; what stands in for it: [the +2's limits](../limits/spectrum.en.md).

## Tape, snapshots and what is left out

- A tape loads through the Tape Loader, the menu's first choice, at the +2's own clock: [the tape](tape.en.md#the-clock).
- A snapshot is a 128K `.sna`, a `.z80` or a `.szx`: [snapshots](snapshots.en.md).
- What is left out: [the +2's limits](../limits/spectrum.en.md).

## The name on the case

A +2 bears Sinclair's name. The introduction of the manual that Amstrad published for it is headed "Sinclair ZX Spectrum +2" over "128K Home Computer". The case reads "sinclair", "128K" and "ZX Spectrum +2" across its top, as a [photograph](https://k1.spdns.de/Vintage/Sinclair/86/ZX%20Spectrum%2B2/Images/Sinclair%20ZX%20Spectrum%2B2%20128K.jpg) that k1.spdns.de credits to Dimitri Kokken shows. Sinclair User's [preview](https://oldwww.nvg.ntnu.no/sinclair/computers/zxspectrum/spec_su1086.htm) of October 1986 found "the only physical evidence that this is a machine manufactured by Amstrad (the Sinclair label is the only one used on the outside)" on the machine's ROM chip, "which has the Amstrad name stamped on to it".
