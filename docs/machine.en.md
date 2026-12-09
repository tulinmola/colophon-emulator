---
title: The machines
description: The five machines the emulator builds, the parts they share, the files each reads and writes, and where each is set out part by part.
order: 1
---

Five machines are built here, out of parts that do not know which of them they are in. This page names the machines, says what they share, and points to the pages that set each one out.

## The five names

A name is listed once the machine behind it boots its own firmware to its own prompt.

| Name | Machine |
| --- | --- |
| `cpc6128` | Amstrad CPC 6128, 128K, BASIC 1.1 |
| `cpc664` | Amstrad CPC 664, 64K, BASIC 1.1 |
| `cpc464` | Amstrad CPC 464, 64K, BASIC 1.0 |
| `spectrum48` | Sinclair ZX Spectrum 48K |
| `spectrumplus2` | Sinclair ZX Spectrum +2, grey, 128K |

The three CPCs differ in their firmware, their memory and the disc interface, which a 464 has only when given a disc or a drive. A 64K CPC has no PAL, so a banking command written to it reaches an empty socket and nothing moves, as on the hardware.

- [The Amstrad CPC](cpc/index.en.md): the board, then video, the five CRTC types, sound and the keyboard, the cassette, discs and snapshots.
- [The ZX Spectrum](spectrum/index.en.md): the ULA, then the 48K, the +2, the tape and snapshots.
- [The limits](limits/index.en.md): everything either machine leaves out or approximates, and what that costs.

## The parts they share

Each chip is a file that names no machine, and each machine is one file of wiring.

| Part | In | Source |
| --- | --- | --- |
| Z80 | all five | `z80.c` |
| Monitor | all five | `monitor.c` |
| Key matrix | all five | `keyboard.c` |
| Tape deck | all five | `tape.c`, `tzx.c` |
| AY-3-8912 | the CPCs, the +2 | `ay38910.c` |
| 6845 | the CPCs | `crtc.c` |
| Gate Array | the CPCs | `gate_array.c` |
| 8255 | the CPCs | `ppi.c` |
| µPD765A | the CPCs | `upd765.c`, `drive.c`, `floppy.c`, `dsk.c` |
| ULA | the Spectrums | `ula.c` |

The wiring is `cpc.c` for the three CPCs and `spectrum.c` for the two Spectrums. [The core](core.en.md#what-is-a-chip-and-what-is-a-machine) says where the line between a chip and a machine is drawn.

## The processor

The Z80 is complete and stepped one clock cycle at a time. Every instruction is implemented, the undocumented ones included, over the full register set: the shadow registers, the halves of the index registers, and WZ, the internal latch the datasheet does not mention.

It is an NMOS part, as all five machines had, and a program can see that.

- **`OUT (C),0`** puts 0 on the bus.
- **`SCF` and `CCF`** take their two undocumented flag bits from A, and from the old flags as well when the instruction before them wrote none.
- **`LD A,I` and `LD A,R`** hit by an interrupt leave the parity flag saying interrupts were off when they were on, the fault Zilog acknowledged in 1989 and fixed in CMOS.

Interrupt modes 1 and 2 are implemented, and one case of mode 0: [the limits](limits/index.en.md#the-parts-every-machine-shares) say which.

*Basis:* graded: every instruction at every clock cycle by [SingleStepTests](evidence/index.en.md#the-conformance-tier), its flags by [ZEXALL](evidence/index.en.md#the-acceptance-tier), the `LD A,I` fault by IFF2 Bug on a 48K ([a Spectrum's programs](evidence/spectrum-programs.en.md#iff2-bug)); documented: the interrupt modes.

## What each reads and writes

| File | The CPCs | The 48K | The +2 |
| --- | --- | --- | --- |
| `.sna` | reads, writes | reads, writes | reads, writes |
| `.z80` | refuses | reads | reads |
| `.szx` | refuses | reads | reads |
| `.tzx`, `.cdt` | reads | reads | reads |
| `.tap` | refuses | reads | reads |
| `.dsk` | reads, writes | refuses | refuses |

The three `.sna` formats share a name and nothing else: a CPC's, a 48K's and a 128K's, and each machine refuses the others'. What each format keeps of a machine is on the snapshot pages, [a CPC's](cpc/snapshots.en.md) and [a Spectrum's](spectrum/snapshots.en.md). Tapes are on [the cassette](cpc/cassette.en.md) and [the tape](spectrum/tape.en.md), and discs on [discs](cpc/discs.en.md).

## The firmware

The firmware images are Amstrad's, and the CPC's are Locomotive Software's as well. They are fetched and not committed: Amstrad's permission of 1999 lets them be distributed with emulators, which is the ground every emulator of these machines stands on. A machine is built without them and cannot boot without them.
