---
title: The ZX Spectrum
description: The ULA that is nearly the whole of a Spectrum — its frame, sync, contention, interrupt and floating bus — and the numbers that set a 48K and a +2 apart.
order: 4
---

A Spectrum is one chip where a CPC is two. The Ferranti ULA counts out the frame, reads the screen, turns bytes into pixels, raises the interrupt, holds the border colour and gates the keyboard. The board around it has almost no wiring to get wrong, and everything interesting happens inside the one part.

Two are built: Sinclair's [48K](48k.en.md) and Amstrad's grey [+2](plus2.en.md). Each boots its firmware, shows the copyright message its makers put in it, and answers arithmetic typed at the keyboard. *Basis:* graded: each machine's own ROM ([the machine tier](../evidence/machine-tier.en.md)).

## The numbers

| Number | 48K | +2 |
| --- | --- | --- |
| ULA | 5C102 or 6C001 | 7K010 |
| Timing | early | late |
| Clock | 3.5MHz | 3.546895MHz |
| T-states a line | 224 | 228 |
| Lines a frame | 312 | 311 |
| T-states a frame | 69888 | 70908 |
| Interrupt held | 32 T-states | 36 T-states |
| Picture's line | 64 | 63 |
| Contention from | T-state 14336 | T-state 14363 |
| First pixel drawn | T-state 14342 | T-state 14369 |
| Whole raster | 448 by 312 samples | 456 by 311 samples |

Lines count from the one the interrupt falls in. "Contention from" is the T-state after the interrupt at which the picture's first slot begins; the chip draws the slot's first pixel 6 T-states later. A 48K's netlist puts that pixel half a T-state later still. A sample is half a T-state, one pixel.

**48K.** *Basis:* documented: [libspectrum's timings.c](https://sourceforge.net/p/fuse-emulator/libspectrum/ci/master/tree/timings.c). The 14336 is graded by [the Butlers' 48K timing tests](https://www.zxspectrum4.net/op_timing.php), which fail at 14335.

**+2.** *Basis:* documented: Patrik Rak's and Brendan Alford's measurements. The 70908, the 36 and the 14363 are graded by Jan Bobrowski's minfo and Rak's Timing Test, as Víctor Iborra photographed them on a grey +2 ([the Spectrum's test programs](../evidence/spectrum-programs.en.md)).

Sources: [`src/ula.h`](https://github.com/tulinmola/colophon-emulator/blob/main/src/ula.h).

![The whole raster of a 48K after BORDER 2: black sync and blanking down the left edge, a red border, and inside it the grey picture, whose 2 bottom character rows BASIC has painted red under the report 0 OK, 0:1](raster.png)

That is a 48K's whole raster after `BORDER 2`, a sample to a pixel. Black is sync and blanking, and at the foot 2 lines the beam never reaches. Red is the border, and the rest the picture's 256 by 192 pixels, the 2 bottom character rows of which BASIC paints in the border's colour. Measured off the picture:

| Along a line | T-states | Down the frame | Lines |
| --- | --- | --- | --- |
| black | 36 | black | 1 |
| border | 22 | border | 59 |
| picture | 128 | picture | 192 |
| border | 26 | border | 57 |
| black | 12 | black | 3 |
| the line | 224 | the frame | 312 |

The last line of border stops 16 T-states into the border, where the frame sync begins. Of the 3 black lines at the foot, the frame sync draws the first, and the beam never reaches the other 2: [the limits](../limits/spectrum.en.md#the-ula).

Along a line, the 36 and the 12 T-states of black are one blanking of 48. A line of the framebuffer starts at the line sync, 12 T-states into the blanking, so the blanking's first 12 T-states end the line above. [In the framebuffer](#in-the-framebuffer) says where each part lands.

## Sync and blanking

A line begins at its blanking.

| Part of a line | 48K | +2 |
| --- | --- | --- |
| Blanking | 48 T-states | 49 T-states |
| Line sync | 16, starting 12 into the blanking | 16, starting 8 into the blanking |
| Left border | 22 | 24 |
| Picture | 128 | 128 |
| Right border | 26 | 27 |

The line sync lies inside the blanking. The frame sync is 4 whole lines on both machines, begun with the interrupt, with no line pulses inside it. The beam is black through both.

**48K.** The sync and blanking are the 6C001's, as its netlist, traced from the die, has them: a line sync a third as long as the line's blanking. *Basis:* documented: [the 6C001's netlist](https://github.com/emu-russia/ula).

**+2.** The line's blanking and sync are read off an oscillogram in the [Spectrum 128 Service Manual](https://archive.org/details/zx-spectrum-128-service-manual), the left border is libspectrum's, and the frame sync is taken to be the 48K's. *Basis:* documented for the line; ours for the frame sync. How sure each is: [the limits](../limits/spectrum.en.md#the-ula).

## Contention

The screen and the processor share one bank of memory, and the ULA settles it by stopping the processor's clock, not by asserting a wait line: a held T-state is one the processor does not run, while the beam runs on. The cost depends on when. An instruction that reads and writes the screen can take twice as long as the book says, and the same instruction begun a few T-states later costs nothing. A program's speed is a property of where in the frame it began, and one that needs its timing to hold waits for the interrupt.

From its first contended T-state the ULA owes 6, 5, 4, 3, 2, 1, 0 and 0 T-states across each slot of 8, for 128 T-states on each of the picture's 192 lines, starting 6 before its first pixel, and nothing anywhere else. It wants 0x4000 to 0x7FFF on both machines; [a +2](plus2.en.md#what-the-ula-contends) adds to that.

![One line of a 48K and of a +2, from the first contended T-state: 6 T-states of border, the picture's 128, then border, a blanking with the line sync inside it, and border again. Over 128 T-states from the first contended one the ULA holds an access 6, 5, 4, 3, 2, 1, 0 and 0 T-states in each 8, and fetches a bitmap byte and an attribute byte twice in each 8](line.svg)

Both lines are the ULA's own, run T-state by T-state. The contention begins 6 T-states before the picture and ends 6 before it does, and the fetches fall on each slot's fourth to seventh T-states.

### What each access is charged

**A memory access.** Charged once, at the T-state it begins.

**An internal T-state.** One that only holds an address is charged like an access of its own, because these ULAs weigh the address and not the request.

**A port.** Charged by a rule of its own, at up to 4 of the T-states of the one access, turning on the port's low bit as well as its address.

| Port's address | A0 low | A0 high |
| --- | --- | --- |
| Contended | T-states 1 and 2 | all 4 |
| Not contended | T-state 2 | none |

**An interrupt acknowledge.** Charged nothing. It always falls in the frame sync above the picture, where nothing is owed under any rule. *Basis:* ours.

*Basis:* documented: the Sinclair Wiki's [Contended memory](https://sinclair.wiki.zxnet.co.uk/wiki/Contended_memory) and [Contended I/O](https://sinclair.wiki.zxnet.co.uk/wiki/Contended%20I/O); graded: the Butlers' 48K timing tests on the 48K, Rak's Timing Test on the +2.

## The interrupt

The interrupt is a window, not an event. The ULA holds the line low for the first 32 T-states of a frame on a 48K, 36 on a +2, and no longer. The processor looks at it only on the last T-state of an instruction, so an instruction that ends on the last of them takes it and one that ends a T-state later waits a whole frame.

Nothing on either board answers the acknowledge. What the processor reads is the floating bus, which carries nothing that early in the frame and reads 0xFF. In mode 2 that is what makes a Spectrum's vector table 257 bytes long and read at I:0xFF.

*Basis:* documented: libspectrum's timings.c for the 32, the [comp.sys.sinclair FAQ](https://worldofspectrum.org/faq/reference/48kreference.htm) for the 0xFF; graded: minfo for the +2's 36.

## Early and late machines

On some Spectrums every timing falls a T-state later after the interrupt — the contention, the screen, the beam — and a program timed to the T-state can tell which kind it is running on.

**48K.** Early. *Basis:* graded: the Butlers' 48K timing tests.

**+2.** Late, as the [redcode wiki](https://github.com/redcode/ZXSpectrum/wiki/ZX-Spectrum-Timing-Tests-128K) reckons a grey +2 typically runs. *Basis:* graded: Rak's Timing Test, as Iborra photographed it, and the Butlers' 128K timing tests.

**Counting.** A T-state here is counted from the one the ULA raises the interrupt on, as Bobrowski's and Rak's test programs count. Fuse lets its processor answer the interrupt a T-state sooner, so Fuse's numbers, the FAQ's and the Sinclair Wiki's are each one lower than the same moment here: the 48K FAQ's first contended T-state, 14335, is 14336.

A late 48K and an early +2 are not built: [the limits](../limits/spectrum.en.md#the-ula).

## The screen and the border

The screen is read in slots of 8 T-states that begin where contention does. On a slot's fourth to seventh T-states the ULA reads a byte, its attribute, the next byte and its attribute, and for the other 4 it leaves the bus alone. Each byte is drawn from what was read, so a write to the screen just behind the fetch shows a frame later, as it does on hardware.

The border colour is taken every 4 T-states, at the same steps as each character, so a change of border lands on a character's edge, 8 pixels at a time.

*Basis:* documented: the Sinclair Wiki's [Floating bus](https://sinclair.wiki.zxnet.co.uk/wiki/Floating_bus); graded on the 48K: Bobrowski's btime and stime and Rak's atime, against [Rak's table of 2019](https://worldofspectrum.org/forums/discussion/comment/958908/#Comment_958908).

### In the framebuffer

The raster does not land in the framebuffer where the ULA counts it.

**Across.** A line of the framebuffer starts at the line sync's leading edge, not at the blanking. The blanking that comes before the sync ends the line above.

| Along a line | 48K, samples | +2, samples |
| --- | --- | --- |
| Line sync | 0 to 31 | 0 to 31 |
| Blanking | 32 to 71 | 32 to 81 |
| Left border | 72 to 115 | 82 to 129 |
| Picture | 116 to 371 | 130 to 385 |
| Right border | 372 to 423 | 386 to 439 |
| Next blanking | 424 to 447 | 440 to 455 |

**Down.** The monitor steps down a line at each sync. The frame sync is one pulse 4 lines long, with no line pulses inside it. So the monitor steps down once as it begins and returns to the top a line's length later, where the ULA counts 4 lines. Every line after it lands 4 higher than its number: the ULA's line 5 is the framebuffer's line 1.

| Down the frame | 48K, lines | +2, lines |
| --- | --- | --- |
| Frame sync | 0 | 0 |
| Top border | 1 to 59 | 1 to 58 |
| Picture | 60 to 251 | 59 to 250 |
| Bottom border | 252 to 308 | 251 to 307 |
| Frame sync | 309 | 308 |
| Never reached | 310 and 311 | 309 and 310 |

The frame sync is drawn on the line under the bottom border and then, from the top, on line 0. The bottom border's last line stops where the sync begins, 104 samples in on a 48K and 120 on a +2. *Basis:* ours: the monitor's rules are chosen, not measured ([the limits](../limits/spectrum.en.md#the-ula)).

## Port 0xFE

The ULA answers every port with A0 low, on a +2 as on a 48K.

| Bits | Written | Read |
| --- | --- | --- |
| 0 to 2 | border colour | keys |
| 3 | MIC socket | keys |
| 4 | sound | keys |
| 5 and 7 | nothing | high |
| 6 | nothing | the tape's line |

The 40 keys are wired as 8 half-rows of 5, each selected by one of the address lines A8 to A15 held low ([the 48K](48k.en.md#the-board)). The keys read are those of every half-row whose line is low. *Basis:* documented: the [comp.sys.sinclair FAQ](https://worldofspectrum.org/faq/reference/48kreference.htm) and the Sinclair Wiki's [ZX Spectrum ULA](https://sinclair.wiki.zxnet.co.uk/wiki/ZX%20Spectrum%20ULA).

## The floating bus

A port nothing answers reads the floating bus: whatever the ULA is fetching at that moment, or 0xFF between its fetches and outside the picture. The byte is taken on the read's last T-state, where the processor takes it — after the ULA's holds, when the port's address is one it slows.

A program that finds the beam that way finds it where a real machine has it. *Basis:* graded: Ramsoft's Floating Spy, which holds every T-state of the picture's first 8 lines to Ramsoft's measurement of a 48K or a 128, on both machines, and on the 48K reads a slowed port where Chris Smith's real 48K did; the Butlers' 48K timing tests, which without the floating bus stop at their contended test 36.

## Colours

Red, green and blue are each worth 0xD7 when lit, or 0xFF when bright as well, so bright black is still black. The levels are chosen, not measured: [the limits](../limits/spectrum.en.md#the-ula). *Basis:* ours.

## The parts

- [The 48K](48k.en.md): the board, the speaker, what else a 48K takes.
- [The +2](plus2.en.md): paging, sound, joysticks.
- [The tape](tape.en.md): `.tap` and `.tzx`.
- [Snapshots](snapshots.en.md): `.sna`, `.z80` and `.szx`.
- [The limits](../limits/spectrum.en.md#the-ula).
