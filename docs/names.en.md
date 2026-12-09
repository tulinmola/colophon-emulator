---
title: The names
description: What each name in these pages stands for — the five CRTC types, the 6845's registers, counters and states, the sources, and the five words that say what a claim rests on.
order: 9
---

A thing with two names is two things to whoever searches for it. These pages call every part by the name its own documentation gives it, and this page says each of them once.

## The five CRTC types

The numbers are the [Compendium](#the-sources)'s (ch. 4.2), and every page uses them.

| Type | Part | Fitted in |
| --- | --- | --- |
| 0 | Hitachi HD6845S, UMC UM6845 | the CPCs |
| 1 | UMC UM6845R | the CPCs |
| 2 | Motorola MC6845 | the CPCs |
| 3 | An Amstrad ASIC that emulates a 6845 | the CPC Plus |
| 4 | An Amstrad ASIC that emulates a 6845 | the cost-reduced CPCs, the Compendium's "CPC LOWCOST" |

A CPC may hold any of types 0, 1 and 2, and a program learns which by reading the chip. The Compendium splits type 1 into a 1-A and a 1-B, two behaviours seen of the one part. [The five CRTCs](cpc/crtc-types.en.md) says what each type does here.

## The 6845's registers

The names are the datasheet's. A page writes the number and, where it helps, the role beside it: "R7 (VSYNC position)".

| Register | Holds |
| --- | --- |
| R0 | Horizontal total: the last character of a line |
| R1 | Horizontal displayed: the character the border begins on |
| R2 | HSYNC position: the character HSYNC begins on |
| R3 | Sync widths: HSYNC in the low nibble (R3l), VSYNC in the high (R3h) |
| R4 | Vertical total: the last character row of a frame |
| R5 | Vertical total adjust: the adjustment lines after the last row |
| R6 | Vertical displayed: the row the border begins on |
| R7 | VSYNC position: the row VSYNC begins on |
| R8 | Interlace and skew: the interlace mode in bits 1 and 0, the display's skew in bits 5 and 4 |
| R9 | Maximum raster address: the last scanline of a character row |
| R10, R11 | Cursor start and end |
| R12, R13 | Display start address, high and low |
| R14, R15 | Cursor address |
| R16, R17 | Light pen address, read only |

R8's low 2 bits choose the interlace mode: 1 is interlace sync, and 3 is interlace sync and video, which these pages call the **interlace video mode**. Its bits 5 and 4 are the SKEW-DISPTMG functions: the display delayed by 1 or 2 characters, or shut (ch. 19.2).

A name such as R0.JIT, R2.JIT or R3.JIT is the Compendium's for a trick: a register written on the very character the chip compares it on.

## The counters and the pointers

The Compendium asks emulator authors to use these names (ch. 3.1), and the code does.

| Name | Counts |
| --- | --- |
| C0 | Characters along a line, compared with R0, R1 and R2 |
| C4 | Character rows down a frame, compared with R4, R6 and R7 |
| C9 | Scanlines within a row, compared with R9 |
| C5 | The adjustment lines, on types 1 and 2; types 0, 3 and 4 count them on C9 |
| C3l, C3h | The width of a running HSYNC, and of a running VSYNC |
| VMA | The video memory address the chip is putting out |
| VMA' | The address VMA reloads from as each line begins |
| R52 | The Gate Array's count of HSYNC ends, which raises the interrupt every 52 (ch. 27.1) |

A line's **head** is its first character, where C0 is 0.

## The states the Compendium names

Beside its counters a 6845 keeps states, and programs play tricks on them. The Compendium names both, and the CRTC pages use its names.

| Name | Is |
| --- | --- |
| ParityFrame | Whether a frame is odd or even, which the interlace modes go by. Types 0 and 2 take it from ParityR6 at a frame's first character; types 1, 3 and 4 turn it over there (ch. 19.5) |
| ParityR6 | On types 0 and 2, the next frame's parity, turned where C4 stands on R6 (ch. 19.5.2, 19.5.4) |
| ParityC9 | In the interlace video mode, the bit that fills the low bit of a scanline's address under the doubled C9 (ch. 19.5, 19.8) |
| C9.IVM | A type 2's second scanline counter, which gives the address in the interlace video mode (ch. 19.8.3) |
| interlace line | The 1 line an interlace mode adds to a frame after the adjustment lines (ch. 11.9, 19.6.1) |
| Last Line | The state that says this line ends the frame. A type 2 keeps 2 more beside it, Previous Last Line and Last Line Management (ch. 12.4.1) |
| MID-VSYNC | On an even frame in either interlace mode, a VSYNC that begins where C0 reaches R0/2 on the row C4 = R7, not at that row's first character (ch. 19.7.2); on types 3 and 4 with R7 = 0, on the odd frame (ch. 19.7.3) |
| the VSYNC block | One equality of C4 and R7 raises one VSYNC, and no other until the comparison has changed (ch. 16.3) |
| the VSYNC authorisation | What a type 0 raises at C0 = 2 so that the next C0 = 0 may compare C4 with R7 (ch. 13.2.2) |
| the management of C9 | The Compendium's "C9 processing management", which a chip disables at C0 = 0 and enables again at C0 = 1, so that a line of 1 character leaves it disabled and a type 0's C4 and C9 where they stand (ch. 13.2.4) |
| BLOCKED VSYNC | On a type 0, an R7 written to equal C4 while C0 is 0 or 1, which begins no VSYNC (ch. 16.4.1.1) |
| GHOST VSYNC | On a type 2, a VSYNC begun during an HSYNC: it counts its lines and holds another off, and the pin never rises (ch. 16.4.3) |
| FAKE VSYNC | A program turning the 8255's port B round to drive the VSYNC line itself (ch. 7.3) |
| placement | The character of a line an OUT or an OUTI begins on, in ch. 13.6's timing diagrams |
| rupture | A frame ended early so that another begins lower on the same screen, with its own R12 and R13 |
| RFD | "Rupture for Dummies", a bug of type 1: after an R5 raised from 0 on a line's last character, or a last line widened at C0 = R0 and then unmade (ch. 13.7.1.2), VMA takes R12 and R13 again as every line begins, until the C9 = R9 test at C0 = R1 passes (ch. 11.6) |
| status 1, status 2 | What types 3 and 4 answer when R10 and R11 are read: bits that trace events of the frame (ch. 21.3.4) |

## Signals and units

- **HSYNC** and **VSYNC** are the 6845's two sync pins. **DISPTMG** is its display enable: border while it is off.
- A **character** is one cycle of the 6845's clock. On a CPC that is 1µs, four T-states, and two bytes of screen memory.
- A **T-state** is one cycle of the processor's clock.
- **µs** is a microsecond, written so after a figure and in full elsewhere. On a CPC it is 1 character.
- A **sample** is the smallest piece of picture a machine hands the monitor: 16 to a character on a CPC, 2 to a T-state on a Spectrum.
- A Spectrum's **line sync** and **frame sync** are the 2 pulses its ULA joins into one composite sync. HSYNC and VSYNC are said of a 6845 alone.
- **Contention** is a Spectrum's ULA stopping the processor's clock while it reads the screen. The **floating bus** is what a Spectrum reads from a port nothing answers.
- A Spectrum's ULA is named by its part: the **5C102** and **6C001** of a 48K, the **7K010** of a +2.

## Other parts and terms

- The **40010** is the Gate Array's part number. Of its registers, as Grim's "The Gate Array" names them, **RMR** sets the mode and the ROM enables, and its bit 4 returns R52 to 0.
- The **PAL** is the 6128's memory-banking chip, and **MMR** its register; a 64K CPC has none.
- **CTM** is Amstrad's colour monitor for the CPCs.
- **FM** and **MFM** are the two ways a floppy disc's bits are recorded. A CPC's discs are MFM.
- **EOT**, **DTL**, **EXM** and **EN** are the µPD765A datasheet's names: the last sector a command reads, the length of a sector whose N is 0, the main status register's bit for a command running without DMA, and the status bit for the end of a cylinder.
- **Q** is the Z80's hidden record of whether the last instruction set the flags, which `SCF` and `CCF` read.
- **puff** is Mark Adler's reference inflater, distributed with zlib.
- **Issue 2** and **Issue 3** are revisions of the 48K's board.
- A row's **corner** is its first line's head, where C9 and C0 stand at 0. A frame's corner is the one where C4 does as well.

## The sources

- **The Compendium** is Longshot's [Amstrad CPC CRTC Compendium, version 1.11](https://shaker.logonsystem.eu/ACCC1.11-EN.pdf). It is cited by chapter: "ch. 14.1".
- **Shaker** is Longshot's [suite of CRTC tests](https://shaker.logonsystem.eu/), written against real machines of every type. A group of its tests is named by its module's letter and the key its menu gives it: `B (6)`. A letter or `PG n` after it is one of the group's pages: `A (O) G`, `D (H) PG 2`. Version 2.7 is meant unless 2.6 is said. A **record** is the file under `test/` that keeps what Shaker said on one type, and a group is **silent** on it when it printed nothing because it found nothing wrong; [Shaker](evidence/shaker.en.md) says how a verdict is read.
- **Shakerland's photographs** are [pictures of Shaker's screens on real machines](https://shaker.logonsystem.eu/tests), group by group and type by type.
- Every other source is cited where it is used, and the [README's Sources](https://github.com/tulinmola/colophon-emulator#sources) lists them all.

## What a claim rests on

Each claim about a machine says which of five things it rests on.

| Word | Means |
| --- | --- |
| graded | A program or a corpus someone else wrote checks it, and a tier runs that check. |
| documented | A named source states it, and a test of ours transcribed from that source holds it. |
| photographed | It was read off photographs of a real machine and compared by eye. No tier repeats the comparison. |
| ours | The sources are silent or disagree, and this is our reading. Nothing from outside checks it. |
| missing | A source describes it and it is not implemented. |

[The evidence](evidence/index.en.md) says what each tier checks, and [the limits](limits/index.en.md) collects what is missing.
