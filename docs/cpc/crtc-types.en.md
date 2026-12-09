---
title: The five CRTCs
description: The 13 ways CRTC types 1 to 4 part from type 0, which cases of each are built here, and what each one rests on.
order: 3
---

Five chips did the 6845's work in one CPC or another, and no two of them agree on everything. A careful program asks which it has; an ambitious one depends on the answer.

[Video](video.en.md) sets out type 0, the one built whole here. This page and the three after it set out where types 1, 2, 3 and 4 part from it, in 13 differences numbered for reference.

## Choosing a type

A host names the type when it builds the machine: the last argument of `cpc_init`, or `--crtc-type` on [the command line](../command-line.en.md#the-options). [The names](../names.en.md#the-five-crtc-types) says which part each number is and which computers it was fitted in.

The command line builds a type 0 unless `--crtc-type` names another, and refuses a number outside 0 to 4. `cpc_init` neither refuses nor corrects one: such a number builds a chip that is none of the 5, part one type's and part another's.

A machine built as type 1, 2, 3 or 4 follows its type in every case not marked *Basis:* missing. A case marked missing does what its *Here:* says; in everything these pages do not list, it is a type 0.

## Reading an entry

Each case is one entry of 4 parts.

- **The handle**, in bold, names the case.
- **What the chip does** follows, with the chapter of the Compendium that says so.
- ***Here:*** is what this emulator does: as documented, something narrower, or nothing.
- ***Basis:*** is what that rests on, in one of the [5 words](../names.en.md#what-a-claim-rests-on): graded, documented, photographed, ours or missing.

A Shaker group is named as Shaker names it: `C (P)` is the test under key P of module C. [Shaker](../evidence/shaker.en.md) says what its record holds for each type. A group that prints only where a machine is wrong is silent on a record where it printed nothing, and grades nothing there.

## The 13 differences

The fourth column is the types that part from type 0. The fifth counts the cases no type here follows yet; each is marked *Basis:* missing where it stands.

| # | Difference | Registers | Types | Missing |
| --- | --- | --- | --- | --- |
| 1 | [Reading the chip](#reading-the-chip) | R12 to R17 | 1 2 3 4 | 2 |
| 2 | [HSYNC and VSYNC](crtc-sync.en.md#hsync-and-vsync) | R3, R7 | 1 2 3 4 | 5 |
| 3 | [Row height under interlace](crtc-sync.en.md#row-height-under-interlace) | R9 | 1 2 | none |
| 4 | [Frame parity under interlace](crtc-sync.en.md#frame-parity-under-interlace) | R8 | 1 3 4 | 1 |
| 5 | [The end of the frame and the adjustment lines](crtc-frame.en.md#the-end-of-the-frame-and-the-adjustment-lines) | R4, R9, R5 | 1 2 3 4 | 3 |
| 6 | [The border when R6 is 0](crtc-frame.en.md#the-border-when-r6-is-0) | R6 | 1 3 4 | none |
| 7 | [Taking the display start address](crtc-frame.en.md#taking-the-display-start-address) | R12, R13 | 1 2 | none |
| 8 | [Writes that land on the character clock](crtc-clock.en.md#writes-that-land-on-the-character-clock) | R0, R7 | 1 2 3 4 | 2 |
| 9 | [Display skew](crtc-clock.en.md#display-skew) | R8 | 1 2 3 4 | none |
| 10 | [An HSYNC that ends where it starts](crtc-clock.en.md#an-hsync-that-ends-where-it-starts) | R2, R3 | 1 2 3 4 | 2 |
| 11 | [Lines of 1 or 2 characters](crtc-clock.en.md#lines-of-1-or-2-characters) | R0 | 1 2 3 4 | none |
| 12 | [The border byte where R1 is never reached](crtc-clock.en.md#the-border-byte-where-r1-is-never-reached) | R1 | 1 3 4 | none |
| 13 | [R1 written during a character](crtc-clock.en.md#r1-written-during-a-character) | R1 | 1 2 3 4 | 1 |

## Reading the chip

A program names its CRTC by what the chip hands back on a read ([the Compendium](https://shaker.logonsystem.eu/ACCC1.11-EN.pdf), ch. 28.1.8, 28.1.9). All 5 types answer here, and [Shaker](https://shaker.logonsystem.eu/) names types 0, 1, 2 and 4 correctly from the answers.

### Types 0 to 2

**Read port.** Type 0 reads R12 to R17. Types 1 and 2 read R14 to R17 and 0 from any other number, save register 31 of a type 1, which returns 127 or 255 (ch. 21.2.1, 21.2.2). *Here:* as documented. Register 31 reads 255, the larger of the 2. R16 and R17 read 0 on every type, no light pen being wired. *Basis:* documented; register 31's 255 ours.

**Status port.** Only type 1 has a status register: bit 5 reports the R6 border, bit 6 the light pen (ch. 21.3.3). On types 0 and 2 nothing drives the bus (ch. 21.3.2). *Here:* as documented. Bit 6 reads 0, no light pen being wired, and on types 0 and 2 a CPC reads `&FF`. *Basis:* documented.

### Types 3 and 4

**Table of 8.** The low 3 bits of the register number choose among R16, R17, R10, R11, R12, R13, R14 and R15, so several numbers name one register. The R10 and R11 rows hold no register: they answer with 2 bytes, the Compendium's "Asic CRTC Status 1" and "Asic CRTC Status 2", status 1 and status 2 on this page. The status port mirrors the read port (ch. 21.2.3, 21.3.1). *Here:* as documented. *Basis:* documented.

**Status 1 and status 2.** The 2 bytes trace the counters, and a program reads them to wait for an event to the microsecond (ch. 21.3.4). *Here:* traced, save status 1 bit 5; status 2 bit 4 is traced as photographed. *Basis:* documented.

**Status 1 bit 5.** It counts lines from the VSYNC. Ch. 21.3.4.1 gives it 2 rows that cannot share an idle value: with R3h above 0 the bit is 0 on the line R3h from the VSYNC, and with R3h = 0 it is 1 over 15 lines from it. The chapter settles neither the character the count begins at nor why 15 lines, where a VSYNC with R3h = 0 lasts 16. *Here:* it stands at 1 whatever R3h holds, and a program reading it learns nothing. *Basis:* missing.

**Status 2 bit 4.** "Always 1" in ch. 21.3.4.2. [Shakerland's photographs](https://shaker.logonsystem.eu/tests) of Shaker D (U) show 0 through a frame with adjustment lines and, by its search for R5, 1 on their last character. *Here:* 1 without adjustment lines; with them, as photographed, the interlace line (the 1 line either interlace mode adds after them) counting as the last. In the interlace video mode (R8 bits 1 and 0 both set) it is 0 wherever the raster address has passed R9, which wins over that last character. *Basis:* photographed; the reading is ours.

**Status 2 bit 3.** It turns over every 16 frames (ch. 21.3.4.2). *Here:* as documented. *Basis:* documented; the count of frames behind it is ours.

**Type 3 or type 4.** The computer parts them, not the chip: a CPC Plus (type 3) has a further ASIC, an unlock sequence and an imperfect copy of the 8255 (ch. 29.1). Ch. 28.1.10 believes 1 bit of status 2 differs and does not say how. *Here:* none of those, and nothing acts on that bit. A machine built as type 3 is a chip in a computer that was never sold, and Shaker names it a type 4. *Basis:* missing.
