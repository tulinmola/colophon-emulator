---
title: Snapshots
description: Which Spectrum reads and writes which snapshot — `.sna`, `.z80`, `.szx` — and what each format keeps of a running machine.
order: 4
---

A snapshot is a machine caught mid-flight: its registers, then its RAM. It carries no ROM, so the ROM is fitted first. Each model takes only the snapshots that describe it, and a snapshot refused leaves the machine as it was. No file is sniffed: the caller says which format it holds.

## Who reads and writes what

| Format | 48K | +2 |
| --- | --- | --- |
| 48K `.sna` | reads and writes | refuses |
| 128K `.sna` | refuses | reads and writes |
| `.z80` | reads | reads |
| `.szx` | reads | reads |

**`.sna`.** 27 bytes of registers, then the RAM. The two formats have neither signature nor version and are told by length alone: 49179 bytes for a 48K, 131103 or 147487 for a 128K. They share their extension with the CPC's and nothing else. A machine is written between instructions, and writing does not change it. *Basis:* documented: World of Spectrum's [Emulator file formats](https://worldofspectrum.org/faq/reference/formats.htm).

**`.z80`.** Gerton Lunter's format, in which World of Spectrum's archive keeps its snapshots, in three versions. A 48K takes a 48K's file, and one taken with an Interface 1 or an MGT disc interface whose ROM was not paged in; a 48K with only 16K fitted takes a 16K's. A +2 takes a 128K's file, a +2's, or a 128K's taken with an interface whose ROM was not paged in. *Basis:* documented: Lunter's manual and World of Spectrum's [Z80 File Format](https://worldofspectrum.org/faq/reference/z80format.htm); graded: Mark Woodmass's IFF2 Bug, run from its `.z80` ([the Spectrum's test programs](../evidence/spectrum-programs.en.md)).

**`.szx`.** Jonathan Needle's [zx-state](https://www.spectaculator.com/docs/zx-state/intro.html), which Spectaculator, SpecEmu and Fuse write. A 48K takes a 48K's file, and a 48K with 16K fitted a 16K's; a +2 takes a 128K's or a +2's. *Basis:* documented: the zx-state description, version 1.5; graded: IFF2 Bug from its `.szx` on the 48K, and the Butlers' 128K timing tests from theirs on the +2.

## What each format keeps

A cell says "kept", or what a resumed machine gets instead.

| Of the machine | `.sna` | `.z80` | `.szx` |
| --- | --- | --- | --- |
| Program counter | 48K: on the stack; 128K: kept | kept | kept |
| IFF1 and IFF2 | one bit sets both | kept | kept |
| Halted processor | written on its HALT, halts again | runs on from the file's program counter | kept |
| EI just run | an interrupt may be taken at once | an interrupt may be taken at once | kept |
| WZ (MEMPTR) | as reset leaves it | as reset leaves it | kept, from version 1.4 |
| Q | as reset leaves it | as reset leaves it | kept, from version 1.5 |
| The beam | the top of the frame | version 3: where its count says | kept, to the T-state |
| Port 0xFE | the border only | the border only | the border and bits 4 and 3 |
| FLASH, monitor | as at power-on | as at power-on | as at power-on |
| Paging register | 128K: kept | kept | kept |
| Sound chip | as reset leaves it | registers kept | registers kept, if the file has them |
| Tape | no field | no field | passed over |

Q is whether the last instruction set the flags. At power-on the flashing characters are at the start of their count and the monitor waits for the next frame. With bits 4 and 3 of port 0xFE clear, the sound rests until the program next writes to the port. With the sound chip as reset leaves it, a +2 is silent until the program writes to the chip again.

The sections below say each loss in a line. What each costs: [the limits](../limits/spectrum.en.md#snapshots).

## The processor

**Program counter in a 48K `.sna`.** It goes where a PUSH would put it, which spends two bytes of the stack. The 128K `.sna` has a field of its own and spends none.

**IFF1 and IFF2 in a `.sna`.** The format keeps one of the two interrupt flip-flops, in bit 2 of its byte, and both are set from it, as the RETN it expects would leave them. The same flag is written into bit 0, which the format never defined, because [MAME](https://github.com/mamedev/mame/blob/d66c1c7/src/mame/sinclair/spec_snqk.cpp) takes IFF1 from there and would otherwise resume with interrupts shut any machine taken here with them open. Reading looks at bit 2 alone.

## A halted processor

**In a `.sna`.** A machine caught halted is written with its program counter on the HALT, as Fuse writes one, and halts there again.

**In a `.z80`.** The machine runs on from the file's program counter, and halts again only where its writer kept that on the HALT.

**In a `.szx`.** The format does not say where a halted processor's program counter stands, and its writers disagree: Fuse keeps it on the HALT and JSpeccy past it. The bytes in the file settle which, except on two HALTs in a row. There a file JSpeccy wrote is read as JSpeccy writes, and any other as Fuse does. On a +2 the bytes are looked for in the ROM and the bank the file's own paging selects.

**Two HALTs in a row.** A file from a writer other than JSpeccy that keeps the counter past the HALT resumes a frame short of its wait.

## The beam

**`.sna`.** Neither `.sna` has room for where the beam stood, and a machine picked up from one begins its frame again from the top.

**`.z80`.** Its third version keeps a count of where the beam stood, and a machine resumes with the beam where the count puts it, on a +2 along its longer frame. A file without a count, or with one outside the range it counts in, begins the frame at the top, as a `.sna` does. How often that is, and what WinZ80's files do: [the limits](../limits/spectrum.en.md#snapshots).

**Fuse's reading of the `.z80` counter.** The count is read as Fuse's libspectrum reads it, and names a T-state as Fuse counts, one less than [the T-state here](index.en.md#early-and-late-machines). Wherever the count is in range Fuse puts the beam in the same place. A file without a count it places at its T-state 69664: 224 T-states before a 48K's frame ends and 1244 before a +2's. One out of range it places where its arithmetic lands, or at its T-state 0. Here both begin at the top.

### In a .szx

**The count.** A `.szx` keeps the beam to the T-state, counted as Fuse counts. A count past the frame begins it at the top.

**Early and late.** A file may say it was taken on a machine running every timing a T-state later, as some emulators offer. The flag is passed over: each model here has one timing, the 48K early and the +2 late.

| File | Says | Resumes |
| --- | --- | --- |
| 48K or 16K | early | on its timing |
| 48K or 16K | late | a T-state off |
| 128K | early | a T-state off |
| 128K | late | on its timing |
| +2 | nothing | perhaps a T-state off |

The format's flag does not apply to a +2's file, and Fuse reads every one as early.

## Paging, ROMs and the sound chip

**The paging register.** All three formats bring it back, lock and all. The 128K `.sna` holds the bank paged at 0xC000 twice when that bank is 5 or 2.

**The sound chip from a `.z80` or a `.szx`.** Its registers go back through the chip's own bus, so each keeps only the bits it has, and its tones, noise and envelope start afresh. A `.szx` without the registers leaves the chip as reset does.

**Which 128K machine.** A 128K `.sna` does not say which 128K machine it was taken from, and is read as a +2's. A `.z80` or a `.szx` may say it is a 128K's, and a +2 takes it all the same, in the +2's revisions of the 128's ROMs.

## Interfaces and other hardware

**An interface paged out.** A file taken with an interface whose ROM was paged out runs as on the bare machine.

**Passed over.** A `.z80`'s emulator settings; a `.szx`'s keyboard, joysticks, tape and printer; in either, a sound chip on a 48K.

## Refusals

A refusal is a sentence that says why, such as "is a snapshot of a Pentagon, a machine not built here".

**A file of the other model.** A 128K's on a 48K, a 48K's or a 16K's on a +2; a 16K's on a 48K with 48K fitted, or a 48K's on one with 16K.

**A file of a machine not built here.** Each by name, a +3, a Pentagon and a Timex among them.

**A file taken with hardware not built here.** An interface's ROM or RAM paged in, a ROM of its own, an Interface II cartridge, ULAplus's palette on, or TR-DOS in a 128K `.sna`.

**A file that contradicts itself.** A length, a page, a block or a flag that does not fit the rest of the file.

**An interrupt mode above 2.** No instruction sets one.

Which machines, which hardware and which contradictions, and what each costs: [the limits](../limits/spectrum.en.md#snapshots). Sources: [`src/spectrum_snapshot.h`](https://github.com/tulinmola/colophon-emulator/blob/main/src/spectrum_snapshot.h).
