---
title: Shaker, group by group
description: What single groups of Shaker do, how each stands in the records on each CRTC type, and what Shakerland's photograph of it shows.
order: 5
---

Shaker says most of what it knows one group at a time. This page sets out what each group the code cites does, how it stands in the records on each CRTC type, and what Shakerland's photographs of it show. [The Shaker tier](shaker.en.md) says how the records are made, and [the five CRTCs](../cpc/crtc-types.en.md) sets out the rules.

## Reading an entry

- The handle is a group's key and Shaker's title for it, in the records' order, without the "ALL :" four of module C's titles begin with. Further entries under a key follow its first, headed by a page of the group (a letter, or `PG n`), a line it prints, or a type. 44 of 2.7's 86 groups have an entry.
- A standing is in the records' words, less its count of pages. Where it names some types only, the group is "another CRTC type's" on the rest. The 2 versions agree unless one is named.
- **Silent**: the group prints a value or a verdict only where the machine is wrong, and prints none. It stands as "recorded, ungraded".
- A photograph is [Shakerland's](https://shaker.logonsystem.eu/tests), of a real machine of the type named. Chapters are [the Compendium](https://shaker.logonsystem.eu/ACCC1.11-EN.pdf)'s.

## Module A

**A (2), SKEW DISP ON R0 RUPTURE (4 TST).** Recorded, ungraded. Photographed: the border an R8 of &10 bends on types 0, 3 and 4 stands straight on types 1 and 2 (ch. 19.1); on types 3 and 4 its skewed R0 = 3 bars are unbroken and "R8 STORIES 2" (R0 = 63, R1 = 64) has no border over the text (ch. 19.2.4); on type 1 no border byte shows at C0 = R0 (ch. 17.6.2).

**A (2), R8 STORIES 1.** On type 0 it writes R8 = &10 at C0 = 55 to 62, a line each. The border is cut here on the lines written at 57 to 60, on silicon at 58 to 61. Not yet understood.

**A (3), CRTC 2 RVMB (22 TST).** Recorded, ungraded, on type 2. Photographed on types 3 and 4 with its HSYNCs as drawn here, an R2 or R3 an OUT writes being compared on the character it lands on (ch. 14.9, 14.7.2, 14.5.3). So are A (2), A (R), A (Y), B (4) and B (I).

**A (4), UPDATE CRTC R0 TIMING (17 TST).** Recorded, ungraded. Photographed on type 0 reading what B (7) is built on: an R0 of 1 widened on C0 = 1 where C9 = R9 moves C4 on from C0 = 2, C0 and C9 not reset, and on a frame's last line C9 runs on to R5 (ch. 13.7.2).

**A (5), R13 UPDATE IN 4 USEC SCREENS (R0=3) (5 TST).** Recorded, ungraded; showed only the menu on type 2. Photographed with no border byte at C0 = R0 on types 1, 3 and 4 (ch. 17.6.2). On types 3 and 4 it matches its photographs only where an R0 written under C0 ends the line on the next character, which is ours (ch. 13.6.3).

**A (6), R13 UPDATE IN 2 USEC SCREENS (R0=1) (5 TST).** As A (5).

**A (7), R13 UPDATE IN 1 USEC SCREENS (R0=0) (5 TST).** Standings as A (5)'s. Photographed with no border byte on types 1, 3 and 4. On type 1 it matches its photographs by that and by a line of 1 character counted as any other (ch. 13.2.7).

**A (R), MODE UPD >HSYNC DELAY< (2.1.0)(3 TST).** Recorded, ungraded. Photographed as A (3) is.

**A (Y), R3 UPD DURING HSYNC (8 TST).** Recorded, ungraded. Photographed as A (3) is.

**A (U), R4 & R9 CHECKING (54 TST).** Graded, 1 line: `PREV R9=7 >> UPD R9=1 WHEN C9=3>>C9=0 (OK FOR CRT 3+4 ONLY)` ends `xKOx` on types 0, 1 and 2 and `OK` on types 3 and 4, whose C9 sent past R9 returns to 0 (ch. 10.3.4.1).

**A (U) photographed.** Its photographs are of 2.6. On type 1, R4 written onto C4 or moved off it on characters 60 to 63 of a last line is taken (ch. 12.3). On type 2, R4 written onto C4 at C0 = 63 of a row's last line ends the frame on the next line (ch. 12.4.1).

**A (I), VSYNC CONDITIONS (413 TST).** Graded: 8 lines on type 0, 1 on each other type. Photographed on type 0: an R7 written onto C4 at C0 = 0 or 1, then moved off and back on that line and the next, raises no VSYNC in the row; the same writes begun at C0 = 2 raise it at the first (ch. 16.4.1.1).

**A (I), a narrow line before C4 meets R7.** Written R0 = 0 or 1 there, types 1 and 2 are photographed raising the VSYNC (ch. 16.4.2, 16.4.3). After R0 = 0 a type 1 is in the pulse at every read and a type 2 out of it, its lines spent a microsecond each. On types 3 and 4, 6 of the page's 16 reads differ from silicon's: 4 where silicon is in the pulse, 2 where this is. The count held on type 1, and spent on types 3 and 4 as on type 2, is ours.

**A (O), R1 STORIES (8 TST).** Recorded, ungraded. It writes R1 during a character (ch. 17.3), and matches its photographs on every type, save page I on type 2. On types 3 and 4 no border byte shows at C0 = R0 (ch. 17.6.2).

**A (O), pages G and H.** They write R1 = 0 on C0 = 62, 63, 0 and 1. Types 0, 1 and 2 border the character written on (ch. 17.5.1); types 3 and 4 draw the whole row (ch. 17.5.2).

**A (O), pages I and B.** I writes R1 = 63 on C0 = 63: type 0 draws the rows the pointer left there gives. On type 2 silicon draws a fine pattern at the row's pitch where this draws black, not yet understood. B, on type 1, moves R1 off C0 on that character and draws the row VMA' was not left for (ch. 17.4.2).

**A (O) on type 2.** With R1 moved past R0 on row 24's last line, every row repeats the label it keeps at VMA', `CRTC-VMA'=#C000+(80x24)`, where a type 0 repeats the screen's first row. Page G, like C (T) C and D, draws VMA' taking VMA as the head hands it to the line, which is ours (ch. 17.4.3).

**A (P), R6 STORIES (13 TST).** Recorded, ungraded. Photographed on type 1: pages C and E, R6 = 0 written on C4 = 0 at C9 = 1, draw the thin line that leaves (ch. 18.3.3). On type 2 page J shows the last row before adjustment lines taking no R12/R13 (ch. 11.2.3).

## Module B

**B (3), FAKE VSYNC ON CRTC 2.** Recorded, ungraded. It sets R2 to 50 and R3 to 14, under which a type 2 raises no VSYNC (ch. 7.3), and none is raised here. The VSYNC it then asks of port B of the 8255 is not wired.

**B (4), CRTC 2 FIND C0 MIN.** Recorded, ungraded, on type 2. Photographed as A (3) is.

**B (6), CRTC 1 BUG OUTI R0.** Graded, 6 lines, on types 0, 1, 2 and 4. Its menu line gives it to type 1, and its screen on a type 0 is headed "CRTC 0  OUTI STORY", with a different expectation behind every line.

**B (6), the R0.JIT lines.** `4TH uSec ON C0=0` grades the first character a line's end is held open on, on types 0, 1 and 2, and `5TH uSec ON C0=0` the second, on type 1 (ch. 13.6, 13.7.1). Neither cost of [the window](../cpc/crtc-clock.en.md#the-line-end-window) is graded ([what a taken-back line costs](../cpc/crtc-clock.en.md#what-a-taken-back-line-costs)). Type 4's record agrees in all 3, the board giving types 3 and 4 their syncs a character late and the group counting from an interrupt. Ch. 13.6's chronograms draw a wrap where B (6) has the line run on, so every OUTI placement here sits a character late against them.

**B (6), OUTI ON C0=0,R0=0.** It writes R0 = 0 7 microseconds before the OUTI's write lands and reads that write landing on C0 = 0: `#27` on types 0, 2 and 4, `#26` on type 1, whose OUTI goes a character further (ch. 13.6.2). An R0 of 0 putting a C0 past 0 back at 0 is ours, on this line alone.

**B (6), R7 LAST CHANCE 4TH uSec.** The write lands on the last character of the row C4 stands on. Types 1 and 2 read C4 = R7 on that character, the other types on the one after (ch. 16.4.2, 16.4.3). Graded on the type 0, 1, 2 and 4 records: `#1F` on types 1 and 2, `#1E` on types 0 and 4; that types 1 and 2 reach a microsecond past ch. 16.4's last chance is ours, from this line.

**B (7), CRTC 0 BUG OVF C4.** Recorded, ungraded, on type 0, and photographed there. It is built on what A (4) reads (ch. 13.7.2).

**B (O), CRTC 1-A OR 1-B?** Recorded, ungraded, on type 1. It answers 1-B here, as 1 of Shakerland's 2 photographs of it does: an R5 of &10 leaves the parity out of the C9 = R9 test (ch. 11.6.2).

**B (RETURN), R5 STORIES.** Recorded, ungraded. Photographed on type 2 drawing its frame from an R12 written too late for the last line itself, after 24 adjustment lines, the last of which takes R12/R13 (ch. 11.9, 11.2.3).

**B (CAPS), RVNI LTD.** Recorded, ungraded. It draws under R0 = 0. On type 1 it matches its photographs by a line of 1 character counted as any other (ch. 13.2.7) and no border byte at C0 = R0 (ch. 17.6.2); on type 2 by the first alone, save its 2 end columns, with the alternation ch. 17.6.2 gives that type.

**B (P), ANALYZER / FORCED STAB CRTC 0 R0=0 (4 CONF).** Recorded, ungraded. The R4 its search finds counts the rows a 74-microsecond stretch of R0 = 0 leaves. Photographed: `#20` and `#41` on type 0, the standstill; `#2B` and `#79` on type 1 and `#48` and `#7A` on types 3 and 4, a line every microsecond (ch. 13.2.7), all as here. On types 3 and 4 it starts its OUTs a microsecond early (ch. 13.5).

**B (P) on type 2.** The search sets R2 at 0, so an HSYNC begins on every C0 = 0 and no last line is set (ch. 12.4.1). It prints `UNABLE TO FIX`, as photographed.

**B (R), INTERRUPT DELAY FROM R2 (18 CALC).** Graded, 20 lines. `R0=0/R3=1/R52 CALC` reads `#34` on type 0 and `#FF` on types 1 to 4, whose HSYNC never ends with R0 = 0, R2 = 0 and R3l = 1 (ch. 15.3.2, 27.1); photographed on all 4. On a real type 1 it reads no interrupt counted at the "invisible" end of ch. 15.3.4. With D (I) it grades [where inside a microsecond an instruction ends](../limits/index.en.md#the-evidence).

**B (R), R0 = 1 on C0 = 1.** It writes that on every type, its build for types 3 and 4 a microsecond shorter for their later interrupt. Silicon ends the line there on both: `R0=1/R3=1/R52 CALC=#34 (Exp:#34)(REF #0169)`, photographed. An OUT lowering R0 taken a microsecond sooner than one raising it is ours, from B (R) and B (P).

**B (U), CRT 000 (CRTC 0).** Recorded, ungraded. Photographed on type 0, standing still under R0 = 0 on a frame's first character. E to K draw R12/R13 not loaded (ch. 13.8.3) and an R6 border thrown there standing for the frame (ch. 18.3.2). I to K, written R13 at every line, draw the address the head took. "R0=0 AFTER ADD LINE ... UPDATE R6 TWICE" is bordered from its first write of R6 to the frame's end. F to K, written R8 = &10 or &20, border every line (ch. 17.6.2, 19.2.4).

**B (I), R3 JIT (8 TST).** Recorded, ungraded. Photographed as A (3) is, its OUTI pages as its OUT pages. Here an OUTI's write still lands after the tick, so its OUTI pages do not match: missing.

**B (COPY), R5 T2.** Recorded, ungraded. On type 1, 4 of its 5 pages match their photographs, by a type 1's taking of R12/R13 (ch. 11.2.4, 11.6).

## Module C

**The parity routine.** Before C (O), C (P), C (S) and C (8) Shaker reads the frame's parity off the line a type 2 adds where R8 = 3 is written during an odd frame's first line (ch. 19.5.4, 19.6.3), and turns it once where it is not the one wanted. C (P), which is graded, and C (S) and C (O), which are silent, agree with silicon only with that line built. The scoreboard is the same whichever parity the chip wakes on.

**C (3), CRTC 1 : PARITY SWITCH STATUS.** Recorded, ungraded, on type 1, and silent there, by the parities an R8 write sets on that type (ch. 19.5.3). Its 13th test, M, sends a pulse that spans a line, so the doubling starts between its 2 writes: it measures the count and the parity handed back to each other where the mode is taken up or given up inside a row.

**C (6), CRTC 2 : C9.IVM SWITCH.** Recorded, ungraded, on type 2. Its line's white segment is 4 microseconds wide, as photographed, and a microsecond right of where silicon puts it. Not yet understood.

**C (7), CRTC 2 : LAST LINE COND (OPEN TO OTHER CRTC'S).** Recorded, ungraded. It writes R4 and R9 onto C4 and C9 at each of a line's 64 characters around an HSYNC from C0 = 46 to 59. Photographed under 2.6 on type 2: a write at C0 = 45 makes the line last, one at 59 does not, one at 63 does (ch. 12.4.1, 15.6).

**C (8), CRTC 2 : ADD LINE ON PARITY BUG.** Recorded, ungraded, on type 2. Its picture stands still with the line the parity routine reads. Page F, photographed on type 2, draws the raster address taking the mode in the middle of the line that writes R8 (ch. 19.8.3).

**C (T), CRTC 2 : VMA' ON R1=0 (OPEN TO OTHER CRTC'S).** Recorded, ungraded. Pages C and D, photographed on type 2, draw what A (O) G draws (ch. 17.4.3).

**C (RETURN), CRT2: GHOST VSYNC VS LAST LINE (OPEN TO OTHER CRTC'S).** Recorded, ungraded. Photographed on type 2: "R3=15 ON C4=R4/C9=R9 (7), THEN R9=0/7 TO FORCE LAST LINE EVAL" carries an HSYNC from C9 = 6 onto the head of C9 = 7. R9 written to 0 and back to 7 outside it then makes no last line: C4 runs on, and no VSYNC is raised where the program looks, `5E,5E` on silicon. The HSYNC's last character taking Last Line Management away is ours, from this (ch. 12.4.1).

**C (E), ADD LINE R5 ON LAST LINE.** Graded: 3 lines on types 0 and 2, 8 on type 1, 7 on types 3 and 4. On types 3 and 4 an R5 lowered under C9 + 1 ends the adjustment lines at once (ch. 11.3.3): its 3 lines that change R5 on an adjustment line all read `#0004`, where a type 0 reads `#0004`, `#0080` and `#0080`.

**C (P), ADD LINE R8.** Graded: 1 line on types 0 and 1, 16 on type 2; showed only the menu on types 3 and 4. On type 0 its line, on the standstill of a line of 1 character (ch. 13.2.6), is printed only at some boot phases, right whenever it is: weak evidence either way.

**C (P) on type 2, the interlace line.** It grades the line the parity routine reads. It writes R8 = 0 on the line a frame's end adds, and 2 frames agree: `#0020`, R4 moved onto C4 there, and `#0B1C`, C4 left past R4 with R5 at 1. A type 2 asks no adjustment lines of a row past R4 and C4 runs round to 0 (ch. 12.1): `#0B1C` stands to `#0020` as the 711 lines of C4's climb round to 0 stand to 8, R4 being 38 and R9 7.

**C (P) on type 2, the deadline.** The interlace line is asked for on a frame's last line, which may be an adjustment line (ch. 11.9): read only on the last row's last line, 2 more graded lines would be wrong. Read at C0 = 41, where a test writes R8, or sooner, at least 1 more would; from C0 = 42 to R0, 63 there, it cannot tell the characters apart. It writes R5 at C0 = 38 of a last line, and holds R5 to being asked to the line's end (ch. 11.4.1).

**C (P) on type 2, the GHOST VSYNC.** Of its 6 lines tagged `UPD R7 IN HSYNC`, the one for R8 = 3, R9 = 6 and C4 = 38 reads `#0431`, as silicon, with the GHOST VSYNC and `#0001` without (ch. 16.4.3). The one for R8 = 0, R9 = 6 and C4 = 39, which the GHOST VSYNC does not move, turns on an R5 written late in its last line and reads `#0449`, as silicon.

**C (S), R5 AND INTERLACE MANAGEMENT.** Recorded, ungraded. Silent on types 1 to 4, each by its own rule: on type 1 the parities an R8 write sets (ch. 19.5.3), on type 2 the line the parity routine reads, on types 3 and 4 an R7 of 0 read before ParityFrame turns (ch. 19.7.3).

**C (O), INTERLACE VSYNC NIGHTMARE.** Recorded, ungraded. Silent on types 1 and 2 by the rules C (S) is. On types 3 and 4 its 1 test at an R7 of 0 is silent by the same order (ch. 19.7.3), and it is silent on a C9 sent past R9 returning to 0 (ch. 19.8.4).

## Module D

**D (U), CRTC 3/4 : STATUS (DEADLOCK MAY HAPPEN IF BAD EMULATION).** Recorded, ungraded, on types 3 and 4, and photographed on both. Bit 4 of status 2, "Always 1" in ch. 21.3.4.2, reads 0 all through a frame with 8 adjustment lines, and its R5 search finds the 8 by counting lines after "last char of screen" until the bit reads 1 (R4 37, R5 8, R6 25, R7 30). That the bit reads 1 only on their last character is ours.

**D (U) under R8 = 3.** With R9 = 6 its plot of bit 4 shows 0 in a lattice a row apart in alternate frames, read as the odd field's line address passing R9 (ch. 19.8.4), and on the line the interlace adds to an even frame. The reading is ours. Another plot, bit 7 of status 1, is photographed with 8 dashes a line sooner than drawn here, by a fit of the lens's distortion, at moderate confidence.

**D (U), bit 0 and status 1.** It reads bit 0 of status 2, "Last char of screen", once a frame, and finds that silicon does not set it at the frame's last microsecond where that falls in the adjustment lines, as the table's equality would. Under an R0 of 1 or 2 written under C0 it reads status 1 as `#FC` or `#F8`, C0 back at 0 (ch. 13.6.3).

**D (I), SHAKER KILLER 2 (WARNING : NOT RELIABLE ON CRTC 1).** Graded, 3 lines. `TEST INT ON INST DEC DE` reads `#59` on types 0, 1 and 2 and `#58` on types 3 and 4, as its legend gives each. With B (R) it grades [where inside a microsecond an instruction ends](../limits/index.en.md#the-evidence).

**D (R), VSYNC TORTURE (LOCK MECHANISM).** Graded: 10 lines on type 0, 7 on types 1 and 2, 6 on types 3 and 4. It alone is graded against a title, `TST COMP C4/R7 ACTIVE DURING VSYNC FOR DEADLOCK (EXP #5F)`, silicon's value there and the machine's on the rows beneath. On types 3 and 4 it reads, on a line it does not grade, the endless VSYNC its legend gives them, `3.4:#FFFF=DEADLOCK`: an R4 of 0 brings C4 back to the frame's corner and a VSYNC starts again, those types having no protection (ch. 16.4.4).

**D (H), HSYNC GATE ARRAY.** Recorded, ungraded. On its `PG 2`, lines of 2 characters with R2 = 0, a 6-character HSYNC ends on C0 = 0, where R3 = 1 is written.

**D (H), page 2 photographed.** On types 3 and 4 the HSYNC runs on: C3l, already past 1, counts round to it, 17 characters (ch. 15.3.2, 15.3.4). In the page's first form its end is black at the band's visible left edge; in the second, with 2 HSYNCs a line, all of it is a block of black. On type 0 that block is 6 characters, the second HSYNC refused. On type 2 the first form's tail stands at the band's edge as on types 3 and 4, a character further from the text, those types handing their syncs on a character late. On type 1 the band slants, not drawn here.

**D (9), CRTC 1 : RFD ROUND 2.** Recorded, ungraded, on type 1, and all 9 of its pages match their photographs. After an RFD the C9 = R9 test where C0 meets R1 takes in the frame's parity (ch. 11.6.1): it passes on an odd frame at C9 = R9 = 14, fails on an even one at 14, 7 and 6, and still passes after an IVM ON/OFF has made the frame even below the RFD. The failing frame being the one the RFD found even is ours, from these.

## Module E

**E (1), R5 STORIES 2ND ROUND.** Graded: 47 lines on type 0, 37 on types 1 to 4, 39 on type 1 under 2.6. On type 0 it times an R5 cancelled on a 64-character last line: a chip giving that line an adjustment line, as a line with R0 under 2 gets one, would answer 4 of its 7 a line too long (ch. 13.2.4). With R5 at 20 and R4 moved off C4 at C0 = R0 of a frame's last line, silicon runs the 20 from R4 + 1, C9 at 0 (ch. 10.3.1.2).

**E (1) on types 1, 3 and 4.** On type 1, R4 or R9 moved on a frame's last line postpones the frame's end, graded on 14 lines; moved on its last character, silicon still runs the 20 adjustment lines, C9 counted against the R9 written (ch. 11.2.4). On types 3 and 4 C4 stays on R4 through them: an R9 moved on a frame's last line carries C9 on to a later last line, and C4 never reaches R4 + 1 behind it (ch. 11.1, 11.2.1).

**E (2), CRTC 1 VMA TRT C4=R4=0 ON ADJ LINE C4=1 ON NO-EXTENT FRAME.** Graded, 3 lines, on type 1. It prints `YOU'VE WON THIS STAGE` where R12/R13 still reach VMA through the C4 of 1 that adjustment lines opened at C4 = 0 give (ch. 11.2.4), and `IF YOU CAN READ THIS...YOUR EMULATOR HAS A PROBLEM` without. Nothing else in Shaker moves either way.

**E (3), CRTC 0 C4/C9 COUNTER LOGIC BUG.** Graded, 4 lines, on type 0. It writes R9 onto C9 at C0 = R0 of an ordinary row, and silicon's C4 moves on at once (ch. 10.3.1.2).

**E (4), CRTC 3/4 : C4 OVERFLOW.** In 2.7 alone. Recorded, ungraded, on types 3 and 4, and silent. It reads the frame's end taken where the line ends 12 times. The later of its 2 writes lands on the next line's first character, too late, as on silicon, by the microsecond the board gives an OUT on these types (ch. 4.4.4); otherwise it would land on the line's last character and overflow C4 (ch. 12.5). Shaker's own detection names both types a type 4.

**E (7), CRTC 2 : LAST LINE/HSYNC MECH.** In 2.7 alone. Recorded, ungraded, on type 2. It names silicon's value beside any of its timings the machine gets wrong, and names none. Its other readings carry no value of silicon's.

## Not named

One group that speaks in pictures runs further through its tests on types 3 and 4 with the 16-character HSYNC an R3l of 0 gives types 2, 3 and 4 (ch. 14.1, 28.1.5). Which group was not written down. No graded line moves on that rule.
