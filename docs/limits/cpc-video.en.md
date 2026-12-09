---
title: A CPC's video limits
description: What the 6845, the Gate Array and the monitor of the Amstrad CPCs here leave out or approximate, and the cases of the other four CRTC types that are not built.
order: 1
---

What a CPC's video here leaves out, or does only in part: the 6845 as type 0, the Gate Array, the monitor, and then the cases types 1 to 4 do not follow. An entry reads as [the limits](index.en.md#reading-an-entry) says. The monitor's missing flywheel is every machine's, and stands [with the shared parts](index.en.md#the-parts-every-machine-shares). The rest of a CPC is on [a CPC's limits](cpc.en.md).

## The 6845

**No cursor and no light pen.** No board wires their pins, so nothing they do ever leaves the chip. R8's bits 7 and 6, which delay the cursor as bits 5 and 4 delay the display, are stored and read by nothing. *Basis:* missing.

**Only 3 of the states a line's first characters settle are kept.** Ch. 13.2.1 of [the Compendium](../names.en.md#the-sources) has a type 0 settle things at C0 = 0, 1 and 2 and act on them later in the line. Kept here: the last line with its adjustment, the VSYNC's authorisation, and the management of C9. Every other comparison is made afresh at each character, which agrees wherever no register moves inside a line and can part where one does. *Basis:* missing.

**Power-on is ours.** Silicon wakes holding whatever it holds. Here every register wakes at 0, a type 0's first frame is even, and the VSYNC's authorisation and the management of C9 wake granted, as on a chip already running. Every frame inherits the first one's parity, so a program that reads the parity instead of setting it can be a frame out here and right on a real machine. *Basis:* ours.

**The skew is placed from diagrams, and 1µs out on a type 0.** No line [Shaker](../names.en.md#the-sources) grades covers bits 5 and 4 of R8; their placement follows ch. 19.2's diagrams. In Shakerland's photograph of the "R8 STORIES 1" page of Shaker A (2) on a type 0, the border the delay cuts falls on the lines written from C0 = 58 to 61. Here it falls on those written from 57 to 60. Not yet understood. *Basis:* documented: ch. 19.2's diagrams; the photograph parts from them by 1µs.

**2 answers about the skew are ours.** Shutting the display (R8 bits 5 and 4 = 3) does not cancel a border R6 has already raised; the Compendium asks that question and leaves it open. And the byte-by-byte alternation of R6 = 0 follows the delayed DISPTMG, not the undelayed one. Nothing grades either. *Basis:* ours.

**The order inside a skewed line of 1 character is ours.** With R0 = 0 the line's head opens the display before the border of C0 = R0 shuts it, half a character in (ch. 17.6.2, 19.2.4), so under a skew the line is all border. Shaker B (U) F to K are photographed so on a type 0; the order that gives it is ours. *Basis:* ours.

**The gap in an R2.JIT HSYNC is not drawn.** The chip begins the second HSYNC about 3.5 mode 2 pixels after the first ends. HSYNC is reported once a character here and stays high, so the Gate Array is given 1 sync where the chip gives it 2. A new R3l written on that character is also read a character early, by the comparison that ends the first sync as well as the one that starts the second. *Basis:* missing.

**R3 written where an HSYNC ends counts whatever its value.** Ch. 15.3 does not say whether a write of the value R3l already holds is the modification that lets a second HSYNC through. Here any write is. *Basis:* ours.

**R2 written onto the character C0 stands on waits a line.** The Compendium raises that character's HSYNC all the same: later in the character for an OUT on types 0, 1 and 2, as if written before for an OUTI (ch. 14.7.1), and for an OUTI on types 3 and 4 (ch. 14.9). Here only an OUT on types 3 and 4 is in time. Otherwise that line gets no HSYNC and the next one does. *Basis:* missing.

**R3.JIT does not stop the HSYNC.** R3l written by an OUT with the value C3l stands at, on that character, stops the HSYNC on types 0, 1 and 2 (ch. 14.5.4). Here the HSYNC runs on until C3l comes round its 4 bits. Types 3 and 4 differ: [HSYNC width and R3l](../cpc/crtc-sync.en.md#hsync-width-and-r3l). *Basis:* missing.

**R3l = 0 in an HSYNC's first microsecond does not cut it.** On types 0 and 1 an OUT there cuts the HSYNC to less than a character, and an OUTI keeps it from starting (ch. 14.5.4). Here the HSYNC runs on to 16 characters: pins reported once a character cannot carry a shorter pulse. By type: [HSYNC width and R3l](../cpc/crtc-sync.en.md#hsync-width-and-r3l). *Basis:* missing.

**R7 written during a VSYNC can start a second.** Ch. 16.3 lets no VSYNC be triggered during a VSYNC. Here R7 is compared as at any other time: once the block has lifted during the VSYNC, R7 written with the value of C4 at C0 = 2 or later starts a second VSYNC as the first ends, if C4 still stands there. By type: [VSYNC by writing R7](../cpc/crtc-sync.en.md#vsync-by-writing-r7). *Basis:* missing.

**Line endings sit 1 character late against ch. 13.6.** An OUTI's write to R0 is accepted 1 character later than ch. 13.6's chronograms draw it, because Shaker B (6) has the line run on where they draw it wrapping, and Shaker is followed. That leaves an OUT and an OUTI 1µs apart on types 0 and 2 and level on type 1, where ch. 13.3 sets them 2 "in principle". Nothing yet explains the shift; [which writes reach the window](../cpc/crtc-clock.en.md#which-writes-reach-the-window) has the rule. *Basis:* graded: Shaker B (6); unexplained.

**R4 and R9 are read under a stopped chip.** With R0 = 0, ch. 13.2.1 says they are no longer considered, and ch. 13.2.4 then wants them for the last line it assesses at C0 = 0. Here they are read. *Basis:* ours.

**A last line unmade at C0 = 0 takes its interlace line with it.** It loses its arming (ch. 12.2), and the interlace line is not asked for either: that question is put "on the last line of a frame" (ch. 11.9), which this no longer is. Nothing grades it. *Basis:* ours.

**The adjustment of a 2-character line follows the Compendium's picture.** Ch. 13.2.5 says that adjustment stops "when the calculated C9 becomes equal to R5", which cannot draw the 1 line of 2µs it describes 2 sentences later. The picture is followed and the mechanism is not. Nothing outside this repository grades the narrow line. *Basis:* ours.

**R9 written onto C9 at C0 = R0 inside an adjustment.** Shaker E (3) grades that write on an ordinary row, where C4 moves on at once. That it does the same inside an adjustment is ours. *Basis:* ours.

**The adjustment begun under R0 = 0 is thinly checked.** It follows ch. 13.2.6's table. Shaker C (P) prints its graded line on it only at some boot phases, with the right answer whenever it does. *Basis:* documented.

**2 readings of the parities are ours.** The Compendium turns ParityR6 "when C4 reaches R6"; here the comparison is read standing, which differs only for R6 written onto the row the chip already stands on. ParityC9 is read from C4 where the Compendium keeps a state, which differs only where R9's own parity changes inside a line. Nothing grades either. *Basis:* ours.

## The Gate Array

**Mode 2 does not start a pixel early.** The 40010 starts mode 2 a pixel early, and so does type 4 (ch. 9.1). On type 4 a colour written in that mode changes a pixel sooner with it (ch. 9.2.2). Neither is drawn here. Shaker E (5) draws those edges in a picture and nothing grades them. *Basis:* missing.

**A new mode begins on a character boundary.** On the chip it begins a few pixels into the character it is taken on (ch. 9.3.4.1). Here a mode is taken a whole character at a time. *Basis:* missing.

**The interrupt 2 HSYNC ends after a VSYNC begins waits the same microsecond.** It is given the 1µs delay R52's own has. Ch. 27.3.2 does not say either way, and nothing run here tells the two apart. *Basis:* ours.

**Requests on the edge of an acknowledge or a reset.** A request R52 raises in the microsecond an acknowledge is heard is left standing: the acknowledge answered the interrupt the processor was offered. RMR bit 4 withdraws a request asked for by an HSYNC end not yet 1µs old. Nothing grades either. *Basis:* ours.

**The cycle R52 counts on behind types 3 and 4 is ours.** Ch. 14.9 draws an HSYNC's black ending in the first cycle on type 4 and draws none for type 3. Ch. 14.7.2 assumes type 3's black begins a little before type 4's, and as wide it would end there too. Where it sees half a pixel more displayed, type 4's black begins a sixteenth later, which leans the other way. *Basis:* ours; graded: Shaker D (I) on types 3 and 4.

**The interrupt race has one answer per board.** The Compendium times it to a sixteenth of a microsecond, finds type 1 parts differing from one another on that scale, and finds types 2, 3 and 4 "generally" like type 0 "with a few small differences" (ch. 27.7.2). A program on the boundary gets type 0's answer on types 0, 1 and 2, and on types 3 and 4 the answer an interrupt a quarter sooner gives. *Basis:* missing.

**VSYNC is delayed with HSYNC behind types 3 and 4.** The Compendium has HSYNC begin a character late there. That VSYNC goes with it, so that the two arrive in the order they left, is ours. *Basis:* ours.

**Colour boxes end late on types 3 and 4.** Shakerland's photographs of Shaker A (9) agree with this Gate Array on every type within what they resolve, except that on types 3 and 4 its boxes end a column or so later than here. Not yet understood. *Basis:* photographed.

## The monitor

**One monitor for all 5 types.** It is set up once. Behind types 3 and 4 the picture sits a character further left, as the Compendium says of a type 4 plugged into the monitor of one of the other 3 (ch. 15.1). The monitor sold with the type 4's machine was set to centre its frame. *Basis:* ours.

## The CRTC types

A machine built as type 1, 2, 3 or 4 does what each case's *Here:* says wherever its own behaviour is not built, and is a type 0 in everything the CRTC pages do not list. There are 16 such cases across [the 13 differences](../cpc/crtc-types.en.md#the-13-differences), each marked *Basis:* missing where it is told, and 3 of them are missing on a type 0 as well. Type 3 answers as type 4: nothing of a CPC Plus but its CRTC is here.

| Types | Not built | Told in |
| --- | --- | --- |
| 0, 1 | R3l = 0 in an HSYNC's first microsecond | [HSYNC width and R3l](../cpc/crtc-sync.en.md#hsync-width-and-r3l) |
| 0, 1, 2 | R3.JIT | [HSYNC width and R3l](../cpc/crtc-sync.en.md#hsync-width-and-r3l) |
| 0, 1, 2 | R7 written during a VSYNC | [VSYNC by writing R7](../cpc/crtc-sync.en.md#vsync-by-writing-r7) |
| 1 | R3l = 0 written during an HSYNC | [HSYNC width and R3l](../cpc/crtc-sync.en.md#hsync-width-and-r3l) |
| 1 | The "invisible" end of a run-on HSYNC | [An HSYNC that ends where it starts](../cpc/crtc-clock.en.md#an-hsync-that-ends-where-it-starts) |
| 1 | The slanted band of Shaker D (H) PG 2 | [An HSYNC that ends where it starts](../cpc/crtc-clock.en.md#an-hsync-that-ends-where-it-starts) |
| 2 | R4 or R9 moved before or during the adjustment lines | [Where type 2 reads a write and an HSYNC](../cpc/crtc-frame.en.md#where-type-2-reads-a-write-and-an-hsync) |
| 2 | The pattern of Shaker A (O) I | [The reload address on the last line of a row](../cpc/crtc-clock.en.md#the-reload-address-on-the-last-line-of-a-row) |
| 3 | What parts a type 3 from a type 4 | [Types 3 and 4](../cpc/crtc-types.en.md#types-3-and-4) |
| 3 | R4 = 0 at C0 = 0 during a ROM selection | [The frame end on types 3 and 4](../cpc/crtc-frame.en.md#the-frame-end-on-types-3-and-4) |
| 3, 4 | Status 1 bit 5 | [Types 3 and 4](../cpc/crtc-types.en.md#types-3-and-4) |
| 3, 4 | R7 written after the corner | [VSYNC on types 3 and 4](../cpc/crtc-sync.en.md#vsync-on-types-3-and-4) |
| 3, 4 | C9 of the interlace line | [ParityC9 on types 3 and 4](../cpc/crtc-sync.en.md#parityc9-on-types-3-and-4) |
| 3, 4 | R5 written below the count in the interlace video mode | [Counting the adjustment lines](../cpc/crtc-frame.en.md#counting-the-adjustment-lines) |
| 3, 4 | R2 or R3 written by an OUTI | [When a write arrives on types 3 and 4](../cpc/crtc-clock.en.md#when-a-write-arrives-on-types-3-and-4) |
| 3, 4 | One plot of Shaker D (U), status 1 bit 7 | [R0 under C0 on types 3 and 4](../cpc/crtc-clock.en.md#r0-under-c0-on-types-3-and-4) |

[Shaker](../evidence/shaker.en.md) says how much of its record for each type is graded, and [the evidence's own limits](index.en.md#the-evidence) say what the demo's records are worth.
