---
title: Sync and interlace by CRTC type
description: Differences 2 to 4 between the CRTC types — HSYNC and VSYNC, row height under interlace, and frame parity — case by case.
order: 4
---

Where a sync starts and how long it lasts is the first thing a program built for one CRTC loses on another, and interlace is the second. These are differences 2, 3 and 4 of [the 13](crtc-types.en.md#the-13-differences), and an entry reads as [that page says](crtc-types.en.md#reading-an-entry). Chapters are those of [the Compendium](../names.en.md#the-sources), and groups those of [Shaker](../names.en.md#the-sources).

## HSYNC and VSYNC

The types differ in what an R3l of 0 means, in what a write of R3l does to a running HSYNC, in how long a VSYNC lasts, and in when C4 = R7 raises one.

### HSYNC width and R3l

**R3l = 0.** Types 0 and 1 raise no HSYNC; types 2, 3 and 4 raise one 16 characters long, which tells them apart (ch. 14.1, 28.1.5). On types 0 and 1 only an R3l of 0 standing before the character where C0 meets R2 gives no HSYNC; a 0 written into a running HSYNC is told in the next 2 entries. *Here:* as documented. *Basis:* documented; no line Shaker grades moves on it.

**R3l written during an HSYNC.** As on type 0: a value C3l has yet to reach ends the HSYNC, and one it has reached or passed runs it round ([Counters and their limits](video.en.md#counters-and-their-limits)). *Here:* so on every type, type 1's 0 included. *Basis:* documented.

**R3l = 0 during an HSYNC, type 1.** A type 1 ends the HSYNC outright (ch. 14.5). *Here:* it runs on to 16 characters. *Basis:* missing.

**R3.JIT.** The Compendium's name for R3l written by an OUT with the value C3l stands at, on that character: it stops the HSYNC on types 0, 1 and 2, and not on types 3 and 4 (ch. 14.5.4). *Here:* on types 0, 1 and 2 the HSYNC runs on until C3l comes round. On types 3 and 4 an OUT's R3 is compared on the character it lands on, as ch. 14.5.3 draws: a value C3l reaches there ends the HSYNC, and one it has passed runs it on ([When a write arrives on types 3 and 4](crtc-clock.en.md#when-a-write-arrives-on-types-3-and-4)). *Basis:* missing on types 0, 1 and 2.

**R3l = 0 in an HSYNC's first microsecond.** On types 0 and 1 an OUT there cuts the HSYNC to less than a character, and an OUTI keeps it from starting (ch. 14.5.4). *Here:* it runs on to 16 characters; pins reported once a character cannot carry a shorter pulse. *Basis:* missing.

Shaker A (Y), B (I), B (T) and D (5) are aimed at these writes, and none grades itself.

### VSYNC length and R3h

**R3h on types 1 and 2.** Types 0, 3 and 4 take the VSYNC's length from R3h, 0 counting 16 lines. Types 1 and 2 hold it at 16 lines whatever R3h says (ch. 16). *Here:* as documented. *Basis:* graded: Shaker D (R).

**VSYNC begun by writing R7.** On a type 0 it keeps the rest of the line it began in besides its own lines. Types 1 and 2 count that part line as a whole one and end 1 line sooner (ch. 16.4.1 to 16.4.3). *Here:* as documented. *Basis:* documented; no line Shaker grades moves on it.

**MID-VSYNC length, types 1 and 2.** A MID-VSYNC is the VSYNC of an even frame in either interlace mode (R8 bit 0 set): it starts where C0 reaches R0/2, half way along the line (ch. 19.7.2). *Here:* on types 1 and 2 it keeps all 16 lines, where a VSYNC begun by writing R7 ends 1 line sooner. Ch. 28.1.4 says nothing of the half line. *Basis:* ours.

**VSYNC a line late.** In the interlace video mode (R8 bits 1 and 0 both set, written R8 = 3 on this page) with rows of an odd number of lines, types 0, 3 and 4 start an odd frame's VSYNC 1 line late on an odd C4. Types 1 and 2 do not, which helps put their 2 frames out of step (ch. 19.7.1, 19.5.3). *Here:* as documented. *Basis:* documented; no line Shaker grades moves on it.

### VSYNC by writing R7

**R7 = C4 written at C0 = 0 or 1.** A type 0 gives a BLOCKED VSYNC: none is raised, and the comparison is spent until C4 moves or a line beginning with C9 = 0 finds R7 away from C4 (ch. 16.4.1.1). A type 1 raises the VSYNC at once (ch. 16.4.2). So does a type 2 outside its HSYNC (ch. 16.4.3). *Here:* as documented. *Basis:* documented; graded for type 0: Shaker A (I).

**R7 written during a VSYNC.** The first of ch. 16.3's 2 protections: no VSYNC can be triggered during a VSYNC, so R7 = C4 written there causes no new one. *Here:* R7 is compared as at any other time. Once the block has lifted during the VSYNC, R7 = C4 written from C0 = 2 on a type 0, or anywhere in the line on types 1 and 2, starts a second VSYNC as the first ends, if C4 still stands there. Types 3 and 4 start none: they compare only at a row's corner, and never while a VSYNC runs (ch. 16.4.4). *Basis:* missing on types 0, 1 and 2; documented on types 3 and 4.

**One VSYNC to an equality.** The second protection: C4 = R7 must change before it raises another VSYNC, by C4 moving, or by a line beginning with C9 = 0 finding R7 away from C4 (ch. 16.3). *Here:* kept on types 0, 1 and 2. *Basis:* documented.

Shaker B (6)'s "R7 LAST CHANCE" lines pass on types 1 and 2 with or without type 0's block: the early reading of C4 = R7 carries them, which is under [An R7 written on the clock](crtc-clock.en.md#an-r7-written-on-the-clock).

### GHOST VSYNC on type 2

**GHOST VSYNC.** C4 = R7 made while the HSYNC runs or on the character it ends on, by a write of R7 or by C4 moving, starts a VSYNC that counts its 16 lines and holds another off but never reaches the pin. An HSYNC that only begins on the character C4 reaches R7 on does not count (ch. 16.4.3, 15.4.4). *Here:* as documented: no frame on the monitor, no R52 set back, no blanking, and the 8255 reads the pin low. *Basis:* graded: Shaker C (P), 1 line, for the write; documented for the rest.

**FAKE VSYNC.** The Compendium's name for a program that turns the 8255's port B round and drives VSYNC itself, through bit 0. With R2 = 50 and R3 = 14 a type 2 raises no VSYNC (ch. 7.3, 15.6); Shaker B (3), "FAKE VSYNC ON CRTC 2", sets them and then drives one that way. *Here:* the type 2 raises none, as documented. The 8255 never drives bit 0 of port B, a limit of the board: [a CPC's limits](../limits/cpc.en.md#sound-and-the-keyboard). *Basis:* documented.

**MID-VSYNC as a GHOST.** *Here:* a MID-VSYNC is a GHOST VSYNC where the HSYNC runs into or ends on the character C0 = R0/2. No chapter describes it. *Basis:* ours; nothing grades it.

### VSYNC on types 3 and 4

**The corner.** A VSYNC starts only where C4 = R7 with C9 = C0 = 0. R7 = C4 written anywhere else is spent, and the VSYNC waits for the next frame's corner (ch. 16.4.4, 19.7.1). *Here:* as documented, save "R7 written after the corner". *Basis:* documented; nothing on any Shaker record moves on it.

**R7 = 0.** The corner is then the character ParityFrame, [the frame's parity](#parityframe), turns on. Types 3 and 4 read the VSYNC first and turn the parity after (ch. 19.7.3); types 0, 1 and 2 turn it first (ch. 19.7.2). So on types 3 and 4 the MID-VSYNC falls on the odd frame, not the even. *Here:* as documented. *Basis:* documented; Shaker C (S) and C (O) are silent on both records.

**R7 written after the corner.** The Compendium compares C4 with R7 at the corner and delays only the start: to C0 = R0/2 for a MID-VSYNC, to the row's second line for a VSYNC a line late (ch. 16.4.4, 19.7.1, 19.7.3). *Here:* the comparison is made on the character the delayed VSYNC starts on. So R7 written onto C4 between the corner and that character, from C0 = 2 on, starts a VSYNC where ch. 16.4.4 starts none. R7 moved off C4 there loses the VSYNC the Compendium raises. So does R8 written out of the mode that delays it, and that frame then has no VSYNC. *Basis:* missing; nothing grades it.

### The VSYNC block on types 3 and 4

**No reentrancy protection.** A C4 = R7 renewed unchanged at C9 = C0 = 0 starts a VSYNC again if none is running (ch. 16.4.4). *Here:* every line beginning with C9 = 0 lifts the block, which matters at a frame's head (its C4 = C9 = C0 = 0) with R4 = 0, and at the first of the adjustment lines that hold C4 there. *Basis:* documented; no line Shaker grades moves on it. D (R) reads the endless VSYNC of its legend on a line it does not grade.

**Type 0's block.** *Here:* on types 3 and 4, R7 = C4 written at C0 = 0 or 1 blocks the VSYNC as on a type 0, which ch. 16.4.4 does not ask for. It shows only where the start leaves the corner. *Basis:* ours.

**The block lifted by R7.** *Here:* on types 3 and 4 any write of R7 that does not set the block lifts it. No chapter asks for it. It reaches only a VSYNC starting after the corner: a delayed one, or one at a C0 brought to 0 by an R0 written under it. *Basis:* ours; nothing grades it.

Shaker E (4) watches VSYNC to catch C4 overflowing, and is silent on both records by 2 other rules, which [the frame end on types 3 and 4](crtc-frame.en.md#the-frame-end-on-types-3-and-4) gives.

## Row height under interlace

With R8 = 3, the interlace video mode, a type 1 wants a different R9 from a type 0 for the same rows, and a type 2 keeps an interlace of its own. No case of this difference is missing. What is ours in it, and the 1 photograph the picture here does not match, are said in their entries.

### Type 1

**R9 for a row of N lines over the 2 frames.** A type 0 wants R9 = N-2 and a type 1 N-1: 6 and 7 for 8 lines, 4 in each frame (ch. 19.4.1, 19.4.2, 28.1.7). A type 1 makes its odd-lined rows from an even R9 and reads R9 down to the row's parity, where a type 0 uses an odd R9 and reads it up (ch. 19.5.3, 19.8.2). A picture built for one has its rows a line adrift on the other. *Here:* as documented. *Basis:* documented; Shaker C (S) and C (O) are silent on the type 1 record.

**R8 = 3 written inside a row.** *Here:* a type 1 takes up the doubling, the raster address as C9 doubled, at the next C0 = 0 and not at the write, as ch. 19.8.1 gives a type 0. The parity that write fixes on a type 1 is under [An R8 write sets the parities on type 1](#an-r8-write-sets-the-parities-on-type-1). *Basis:* ours; ch. 19.8.1 gives it to type 0.

### Rows and addresses on type 2

**Row height.** Rows are not halved: C9 is compared with R9 as without interlace, so R9 = 7 gives rows of 8 lines in each frame (ch. 19.8.3, 19.4.3). *Here:* as documented. *Basis:* documented.

**C9.IVM.** A type 2 keeps a second counter for the display: the raster address is C9.IVM × 2 with the parity in bit 0, so it steps by 2 and a row shows each address twice (ch. 19.8.3). *Here:* as documented. *Basis:* documented.

**VMA' under C9.IVM.** VMA' takes VMA where C9.IVM comes round: twice in a row with an odd R9, once with an even R9, whose row ends a line before the counter comes round and loses the second (ch. 19.4.3, 19.8.3). *Here:* as documented. *Basis:* documented.

**Parity.** The parity in the address is ParityFrame alone, where types 0, 1, 3 and 4 balance a pair of rows between 2 frames. A row's addresses do not alternate with the row before (ch. 19.5.4, 19.8.3). Ch. 19.5.4 lists no ParityC9, the other types' parity for bit 0 of the raster address, among type 2's parities, and ch. 19.8.3's diagrams give an even frame's C4 = 1 row the same 8 addresses as its C4 = 0 row. *Here:* as documented. *Basis:* documented.

**R8 written inside a line.** The address takes the mode at once, where a type 0 waits for the next C0 = 0; C9 and its comparison with R9 go on as before (ch. 19.8.3). *Here:* as documented. *Basis:* documented; photographed: Shaker C (8) F on a real type 2. The photograph of C (6) is not matched: its white segment stands 1 character further left than here, which is not yet understood ([Shaker, group by group](../evidence/shaker-groups.en.md#module-c)). Shaker C (6) and B (2) are aimed at this rule, and neither grades itself.

### The first line and the interlace line on type 2

The interlace line is the 1 line either interlace mode adds after a frame's adjustment lines. On a type 2 a frame's first line can become one, and either can be taken back.

**R8 = 3 on the first line of an odd frame.** That line becomes an interlace line: the frame begins again beneath it, C9 and C9.IVM at 0, and runs 1 line longer (ch. 19.6.3, 19.5.4, 19.8.3). A program reads the line to learn which frame it is on. *Here:* as those 3 passages say; the first of ch. 19.8.3's switching diagrams draws no such line, its odd frame running on to C9 = 1. *Basis:* graded: Shaker C (P); C (S) and C (O) are silent on the type 2 record by this rule ([Shaker, group by group](../evidence/shaker-groups.en.md#module-c)). Every graded line is the same whichever parity the chip wakes on.

**R8 taken off 3 inside that first line.** *Here:* to 1 as to 0, the line is taken back and the count goes on as it would have, which ch. 19.6.3 says only of the interlace line a frame's end adds. *Basis:* ours; nothing grades it.

**Interlace given up on the interlace line.** R8 = 0 written while the interlace line a frame's end adds is displayed makes it no interlace line: the frame goes on, C4 climbing to R4, or ends there where the program has made that line the frame's last (ch. 11.9). *Here:* as documented. Ch. 19.6.3 names the video mode alone; ch. 11.9 is followed, so R8 taken from 3 to 1 gives nothing up, and nothing grades that choice. *Basis:* graded: Shaker C (P), 2 frames: #0020 where R4 is moved onto C4, #0B1C where C4 is left past R4 with R5 = 1 and runs 711 lines round to 0.

**Adjustment lines past R4.** A type 0 gives adjustment lines to a row whose C4 has passed R4 (ch. 12.2). A type 2 does not, and C4 runs on round to 0. *Here:* as Shaker has it for type 2; types 1, 3 and 4 keep type 0's rule, which no chapter gives them. *Basis:* graded: Shaker C (P), for type 2; documented for type 0; ours for types 1, 3 and 4. Taken from those 4 types, the rule moves no line Shaker grades.

## Frame parity under interlace

Types 1, 3 and 4 anticipate no parity: ParityFrame turns at every frame's head, where C4 = C9 = C0 = 0, and an R8 write sets ParityC9 outright. Type 2 keeps type 0's ParityFrame; its own interlace is under [Rows and addresses on type 2](#rows-and-addresses-on-type-2).

### ParityFrame

**ParityFrame.** The frame's parity. Types 0 and 2 take it at the frame's first character from ParityR6, the next frame's parity, which is set where C4 = R6. So an R6 above R4 freezes both: the 2 frames stop alternating, and the interlace line can be had on every frame (ch. 19.5.2, 19.5.4). Types 1, 3 and 4 turn it at each C4 = C9 = C0 = 0 whatever R8 holds; no register freezes it (ch. 19.5.3, 19.5.5). *Here:* as documented. *Basis:* documented.

**Interlace line.** Types 0 and 2 add it where ParityR6 is odd; types 1, 3 and 4 where ParityFrame is even, whatever C4 and R6 hold (ch. 19.6.1 to 19.6.4). *Here:* as documented. *Basis:* documented.

**First frame.** Silicon wakes on either parity. *Here:* types 0 and 2 begin even, types 1, 3 and 4 odd; every later frame inherits it. *Basis:* ours.

### An R8 write sets the parities on type 1

Shaker C (S), C (O) and C (3) print only where a machine is wrong and are silent on type 1: they grade nothing here.

**Interlace video mode pulsed on an even C9.** R8 = 3 then R8 = 0 on an even C9 leaves the parity even, whatever R9 holds; the updates fall on the 3rd and 4th microseconds of `OUT (C),C` (ch. 19.5.3). *Here:* as documented, both updates in 1 write. *Basis:* documented.

**C9 moved by the R8 write.** The write gives ParityC9 bit 0 of C9, reversed where C4 is odd and R9 even: type 1's correction for C4 (ch. 19.5.3). It then sets bit 0 of C9, which is ParityC9 while the mode stands (ch. 19.8.2). A pulse on an odd C9 of an even frame puts C9 back 1 line, and that frame runs 1 line longer than its neighbour (ch. 19.5.3). *Here:* as documented. *Basis:* documented.

**C9 as the address.** Type 1's C9 is the address itself and steps by 2 in the mode (ch. 19.8.2). *Here:* a count and a parity kept apart, as ch. 19.8.1 gives type 0, and converted wherever the mode is taken up or given up inside a row. An R8 write does not move C9 while the doubling stands. *Basis:* documented; the write leaving C9 alone ours. Test M of Shaker C (3), its 13th, reaches the conversion: its pulse spans a line, so the doubling starts between its 2 writes.

**The 16 diagrams.** Ch. 19.5.3 draws 16 pulses with C9, ParityC9 and ParityFrame, each named for the Shaker test that makes it. *Here:* all 16 are checked, and every rule but 1 fails that check when taken away. The 1 is ParityFrame taking ParityC9 when the mode is left: a pulse cannot show it, because ParityC9's turn and the correction for C4 cancel. Shaker moves on it only in a group whose verdict is a picture. *Basis:* documented.

### ParityC9 on types 3 and 4

No line on any Shaker record reaches these rules. They rest on the algorithm of ch. 19.8.4, its 2 worked frames and 2 of its 22 counting cases.

**R8 = 3 written.** ParityC9 takes bit 0 of C9 at once, without [type 1's correction for C4](#an-r8-write-sets-the-parities-on-type-1); ParityFrame and C9 do not move (ch. 19.5.5, 19.8.4). *Here:* as documented, but only on the write that turns the interlace video mode on. The Compendium says "when R8 changes to 1 or 3"; no program can tell the readings apart. *Basis:* documented; the narrowing is ours.

**Counting in the mode.** ParityC9 reverses at each change of C4 where R9 is odd; type 1's where R9 is even. C9 is the address, as on type 1 (ch. 19.8.4). *Here:* as documented, a count and a parity converted at the mode's edges as [for type 1](#an-r8-write-sets-the-parities-on-type-1), under "C9 as the address". *Basis:* documented.

**C9 of the interlace line.** The line leaves C4 on R4 and takes no parity: its C9 "will always be 0, even if the other lines are odd" (ch. 19.6.4). *Here:* C4 holds on R4, but C9 and its parity count on as on any adjustment line. *Basis:* missing. Shaker C (P) shows only its menu on types 3 and 4.
