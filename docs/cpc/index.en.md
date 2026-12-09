---
title: The Amstrad CPC
description: The CPC's board — its chips, its memory map, how its ports are decoded and why its instructions last whole microseconds — and where each of its parts is described.
order: 3
---

A CPC is a handful of chips with one job each. The Z80 is the processor. The 6845 CRTC counts out the frame, and the Gate Array draws it, pages the ROMs, raises the interrupt and makes the processor's clock and the character clock. The 8255 joins the processor to the AY-3-8912 sound chip, the keyboard and the cassette.

Those 5 are the whole of a bare 464. The µPD765A, which reads discs, is a sixth wherever the disc interface is fitted: a 664 and a 6128 have it built in, and a 464 gains it with the DDI-1. A 6128 alone has a PAL as well, which selects its second 64K of RAM. [The machines](../machine.en.md) says how `cpc6128`, `cpc664` and `cpc464` differ.

## Memory

The address space is four quadrants of 16K. RAM takes every write. A ROM answers reads over the RAM beneath it while the Gate Array enables it. The lower ROM is enabled at reset, since the reset vector is fetched through it; the upper ROM enabled and banking configuration 0 are [conventions](../limits/cpc.en.md#memory-and-timing).

| Addresses | A read finds | A write lands in |
| --- | --- | --- |
| `&0000`–`&3FFF` | the lower ROM if enabled, else RAM | RAM |
| `&4000`–`&BFFF` | RAM | RAM |
| `&C000`–`&FFFF` | the selected upper ROM if enabled, else RAM | RAM |

**ROM selection.** The upper ROM is chosen by a number latched at `&DFxx`. A number with no ROM in its socket resolves to ROM 0, which is BASIC, so an unfitted expansion answers with something rather than nothing.

### Banking

A 128K machine's RAM is 8 banks of 16K, and the PAL holds one of 8 configurations of them, taken from bits 2–0 of a byte written with A15 low and its own bits 7 and 6 set. Banks 0–3 are the base 64K, the only memory the video hardware reads.

| Configuration | `&0000` | `&4000` | `&8000` | `&C000` |
| --- | --- | --- | --- | --- |
| 0 | 0 | 1 | 2 | 3 |
| 1 | 0 | 1 | 2 | 7 |
| 2 | 4 | 5 | 6 | 7 |
| 3 | 0 | 3 | 2 | 7 |
| 4 | 0 | 4 | 2 | 3 |
| 5 | 0 | 5 | 2 | 3 |
| 6 | 0 | 6 | 2 | 3 |
| 7 | 0 | 7 | 2 | 3 |

**64K machines.** A 664 and a 464 have no PAL. A banking command written to one falls into an empty socket and nothing moves, which is what a program written for 128K finds on the hardware.

*Basis:* documented: Grim's [The Gate Array](https://www.grimware.org/doku.php/documentations/devices/gatearray), and Kevin Thacker's [Amstrad CPC Ram Paging](https://cpctech.cpcwiki.de/docs/rampage.html) and [Expansion ROM Selection](https://cpctech.cpcwiki.de/docs/exprom.html). Graded: each machine's own firmware boots through this map ([the machine tier](../evidence/machine-tier.en.md)).

## Port decoding

The board decodes ports by single address bits, not by whole port numbers. One access can therefore reach several devices at once, and a program that relies on it is doing nothing unusual: a write of `&C1` to port `&0000` on a 6128 sets the PAL's configuration, the upper ROM's number, the CRTC's selected register, the 8255's port A and the disc motor together.

| Device | Selected by | Ports |
| --- | --- | --- |
| PAL | A15 low, data bits 7 and 6 set | written only |
| Gate Array | A15 low and A14 high | `&7Fxx`, written only |
| CRTC | A14 low | `&BC00` select, `&BD00` write, `&BE00` status, `&BF00` read |
| ROM number | A13 low | `&DFxx`, written only |
| 8255 | A11 low | `&F4xx` port A, `&F5xx` B, `&F6xx` C, `&F7xx` control |
| Disc interface | A10 and A7 low | `&FA7E` motor, `&FB7E` and `&FB7F` controller |

The Gate Array's wait line holds an I/O access over several T-states, and each device is still reached once: it is written when the write first appears on the bus, and a device that changes on being read is read once too.

*Basis:* documented: Mark Rison and Kevin Thacker's [I/O port allocation](https://cpctech.cpcwiki.de/docs/iopord.html).

## Timing

The machine runs at the right speed, and the reason is the Gate Array, not the processor. From 16MHz it makes the processor's 4MHz clock and the 1MHz character clock, and it holds the processor off the memory for three cycles in four, leaving it the fourth. That holds each memory or I/O access until the fourth cycle comes round. Every instruction then lasts whole microseconds, often more than its T-states rounded up, and the processor loses a quarter of its nominal speed. It is why a program that counts instructions to reach a raster line reaches it.

**Whole microseconds.** The Gate Array knows nothing about which cycle the processor is in. It generates the same pattern continually, and the processor meets it wherever its own sampling falls. An access is held inside an instruction as at its start, and an instruction whose T-states do not divide by four leaves the next one to be stretched at its opcode fetch, so instructions of every length end up on the microsecond. *Basis:* documented: the [Compendium](https://shaker.logonsystem.eu/ACCC1.11-EN.pdf) (ch. 4.4.4) for the pattern; Kevin Thacker's [Timings](https://cpctech.cpcwiki.de/docs/instrtim.html) and the Compendium (ch. 26) for the durations of 84 instructions.

![NOP, INC HL, LD A,(HL), PUSH BC and OUT (C),A on a CPC and on a Z80 alone. Alone they take 4, 6, 7, 11 and 12 T-states; on a CPC 1, 2, 2, 4 and 4 microseconds, the Gate Array's WAIT holding an opcode fetch, a memory write or an I/O access until the fourth cycle of a microsecond](microseconds.svg)

Both rows are the processor's own, run T-state by T-state. On a CPC every opcode's read ends with a microsecond, so every instruction is whole microseconds long.

**A byte written to the screen.** A byte written into screen memory is read for the picture in the microsecond the write is made, on all five CRTC types. On the fourth cycle the Gate Array reads a character's two bytes after the processor's own access, and every memory cycle finishes there. So a write the hold never stretched, such as the one `LD (HL),r` makes, is seen on that cycle like any other. *Basis:* documented: ch. 8.1 to 8.3, for `LD (HL),r`, `LD (nn),HL` and `PUSH`; photographed: [Shakerland's photographs](https://shaker.logonsystem.eu/tests) of [Shaker](https://shaker.logonsystem.eu/) A (1), for the other instructions it tries.

## The parts

- [Video](video.en.md): the 6845 as type 0, and the monitor.
- [The Gate Array](gate-array.en.md): the modes and colours, the composite sync and the interrupt.
- [The five CRTCs](crtc-types.en.md): what types 1 to 4 do differently, and how much of it is here. Its cases fill three pages: [the syncs and interlace](crtc-sync.en.md), [the end of the frame](crtc-frame.en.md) and [writes on the character clock](crtc-clock.en.md).
- [Sound and the keyboard](sound.en.md): the AY-3-8912, the 8255 and the key matrix.
- [The cassette](cassette.en.md): the deck, the motor the machine turns, and the `.cdt`.
- [Discs](discs.en.md): the medium, the drive and the µPD765A.
- [Snapshots](snapshots.en.md): the `.sna`, and what a machine resumed from one keeps.

What the board leaves out is in [the limits](../limits/cpc.en.md#memory-and-timing).
