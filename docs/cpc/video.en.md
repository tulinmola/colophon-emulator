---
title: Video
description: How a CPC's picture is made here — the 6845 as a type 0, the Gate Array that counts its syncs and colours its bytes, and the monitor that draws them.
order: 1
---

Three parts make a CPC's picture, and each sees only the pins of the one before it.

- The **6845** counts characters, rows and scanlines, and once per character puts out a memory address, HSYNC, VSYNC and DISPTMG. It is emulated as a type 0, the HD6845S and UM6845; [The five CRTCs](crtc-types.en.md) has types 1 to 4.
- The [**Gate Array**](gate-array.en.md) turns the 2 bytes fetched for each character into 16 colour samples, the smallest pieces of picture a monitor is handed, counts HSYNCs for the interrupt, and makes 1 composite sync of the 6845's 2.
- The **monitor** paints the samples where its beam stands and retraces on that sync.

Chapters are those of [the Compendium](https://shaker.logonsystem.eu/ACCC1.11-EN.pdf). After *Basis:* comes one of the [5 words](../names.en.md#what-a-claim-rests-on): "graded" names a [Shaker](https://shaker.logonsystem.eu/) group on the type 0 record, "photographed" one of [Shakerland's photographs](https://shaker.logonsystem.eu/tests), and [The Shaker tier](../evidence/shaker.en.md) describes both. What is missing or approximated is in [the limits](../limits/cpc-video.en.md#the-6845).

## The 6845

The chip is stepped once per character. C0 names the character being drawn for its whole microsecond. "Written at C0 = 1" names the character a write is made on, and the comparisons of C0 = 2 are the first to read it.

### The frame the firmware programs

The firmware's 50Hz table (ch. 4.1) is the Compendium's standard frame (ch. 6.1.5): 312 lines of 64µs, 19968 characters.

| Register | Value | Gives |
| --- | --- | --- |
| R0 | 63 | 64 characters a line: 64µs |
| R1 | 40 | 40 characters displayed |
| R2, R3l | 46, 14 | HSYNC from C0 = 46, 14 characters |
| R4, R9 | 38, 7 | 39 rows of 8 scanlines: 312 lines |
| R6 | 25 | 25 rows displayed: 200 lines |
| R7, R3h | 30, 8 | VSYNC from C4 = 30, 8 lines |
| R5, R8 | 0, 0 | no adjustment lines, interlace or skew |

![The frame the firmware programs, as the CRTC drives it: 64 characters by 312 lines; the first 40 characters of the first 200 lines displayed; HSYNC from character 46 for 14 characters; VSYNC from line 240 for 8 lines](frame.svg)

That frame is recorded from a booted 6128's CRTC, character by character.

![The whole raster of a CPC 6128 after BORDER 6: sync and blanking in black down the left and across the top, a red border, and inside it the blue picture with its text](raster@2x.png)

That is the frame as the monitor draws it after `BORDER 6`, flyback included, each line drawn twice. Black is sync and blanking, red the border, and blue the 40 by 25 characters displayed. Measured off the picture:

| Along a line | Characters | Down the frame | Lines |
| --- | --- | --- | --- |
| black | 12 | black | 24 |
| border | 5 | border | 46 |
| displayed, R1 | 40 | displayed, 8 × R6 | 200 |
| border | 5 | border | 41 |
| black | 2 | black | 1 |
| the line, R0 + 1 | 64 | the frame | 312 |

The last of the 41 lines of border is 4 characters long, not 5: VSYNC begins there, and the rest of that line is black. The grey dash at the top right is left from the machine's first frame: no later frame's beam passes there.

Each measure follows from the registers above and from [the Gate Array](gate-array.en.md#the-composite-sync):

| Measure | Comes from |
| --- | --- |
| black, 12 + 2 | HSYNC, R3l = 14: the beam returns 2 characters into it |
| border, 5 left | R0 + 1 - R2 - R3l = 4 after HSYNC, and 1 |
| border, 5 right | R2 - R1 = 6 before HSYNC, less 1 |
| black, 24 + 1 | 26 lines from VSYNC, which begins on line R7 × 8 = 240 |
| border, 46 | the lines after that black: 312 - 240 - 26 |
| border, 41 | (R7 - R6) × 8 = 40, and the part line |

The 1 is the Gate Array's: it draws a character 1µs after the 6845 hands over its address (ch. 7.1) and blacks the beam with no such wait. Its frame pulse sends the beam to the top about 2 lines into the 26. R3h does not show: the pulse and the black are counted from VSYNC's start.

### Counters and their limits

Writes are masked to the widths ch. 4.3 gives a type 0.

**A register written below its counter.** C0 has 8 bits, C4 has 7 and C9 has 5. A counter past its limit runs to 255, 127 or 31 and returns to 0 (ch. 10.3.1.1, 12.1). *Here:* as documented. *Basis:* documented; graded for C9: Shaker A (U).

**R0 = 0 written while C0 > 0.** The Compendium describes R0 = 0 only from C0 = 0 (ch. 13.2.6). *Here:* C0 goes to 0 at once and does not climb its 8 bits. *Basis:* ours; graded: Shaker B (6) on types 0, 1, 2 and 4, not on type 3.

**R0 written as a line ends (R0.JIT).** A write that finishes on the character clock that ended the line cancels the ending, and the line runs on. *Here:* as Shaker measures it; [The line-end window](crtc-clock.en.md#the-line-end-window) gives each type's window and its cost. *Basis:* graded: Shaker B (6).

**VMA and VMA'.** Both take R12/R13 when C4, C9 and C0 go to 0 together (ch. 20.3.1). VMA reloads from VMA' at every C0 = 0. VMA' takes VMA where C0 = R1 on a row's last scanline, so the next row starts R1 characters on (ch. 17.4.1). *Here:* as documented. *Basis:* documented.

**R3l.** HSYNC begins where C0 = R2 and lasts R3l characters, counted on C3l across a line's end: a line shorter than its HSYNC ends before the sync does. R3l = 0 raises none (ch. 14.1). *Here:* as documented. *Basis:* documented.

**R3l written during an HSYNC.** A value C3l has not reached ends the HSYNC there; one it has reached or passed, 0 included, runs it round C3l's 4 bits (ch. 14.5, drawn in ch. 14.5.1 to 14.5.3). *Here:* as documented, but for R3.JIT and R3l = 0 in the HSYNC's first microsecond, in [the limits](../limits/cpc-video.en.md#the-6845). *Basis:* documented.

### The last line of a frame

**Decided at C0 = 0 and C0 = 1.** A line is the frame's last, the Compendium's Last Line, if C4 = R4 and C9 = R9 while C0 is 0 or 1; C4 and C9 return to 0 after it. R4 or R9 written at C0 = 2 or later neither ends the frame nor takes its end back (ch. 10.3.1.2, 12.2). *Here:* as documented. *Basis:* documented; graded: Shaker E (6).

**R4 or R9 written at C0 = 1.** Read at C0 = 2, it can make a last line of an ordinary one (ch. 12.2). Or it can unmake a last line, which becomes the first adjustment line though R5 asks for none (ch. 10.3.1.2). *Here:* as documented. *Basis:* documented; graded: Shaker E (6).

**R4 or R9 moved after C0 = 2 on a last line, R5 > 0.** C4 does not move and C9 is not zeroed; with R4 moved it counts on to R5 (ch. 11.2.2). *Here:* as documented. *Basis:* documented; graded: Shaker E (1).

**R4 or R9 written at C0 = R0.** The write lands as the line ends, after the chip has compared. C4 moves if its comparison held before the write (ch. 10.3.1.2) or holds after it; C9 takes the register as written, so R9 moved there can move both counters. R4 moved off C4 there on a last line still opens the adjustment lines as if unwritten, where ch. 11.2.2 would count them another way. *Here:* as Shaker measures it. *Basis:* graded: Shaker E (1), E (3).

### Adjustment lines and R5

**Counted on C9.** A type 0 has no C5. After a last line C4 moves once to R4 + 1 and C9 starts from 0; when C9 + 1 = R5 both return to 0 (ch. 11.2.1, 11.3.1). *Here:* as documented. *Basis:* documented; graded: Shaker E (1).

**Armed at C0 < 2, disarmed at C0 = 2.** Every last line arms the adjustment (ch. 12.1). At C0 = 2 the chip disarms it if R5 = 0 and no interlace line, the 1 line an interlace mode adds to a frame, is asked for (ch. 13.2.5), a write made on that character included. *Here:* as documented; after a line of 3 characters, which has no C0 = 3, the disarm is read at the next line's head, its first character (ch. 11.2.2, 12.2). *Basis:* documented; graded for a cancel in time: Shaker E (1).

**R5 written on a last line.** R5 raised from 0 is obeyed up to C0 = 2 and ignored after (ch. 11.2.2, 13.2.1); cancelled after, the line stays armed but a late 0 still adds no line. *Here:* as documented. *Basis:* documented; graded for the late cancel: Shaker E (1).

**C4 above R4 with R5 > 0.** A row's last scanline still begins the adjustment, and C4 returns to 0 after it (ch. 12.2). *Here:* as documented. *Basis:* documented.

**An adjustment already begun.** It cannot be cancelled (ch. 13.2.6). It ends only where C9 + 1 = R5, so R5 written below the count sends C9 round its 5 bits. *Here:* as documented. *Basis:* graded: Shaker C (E).

### VSYNC and R7

**One equality, one VSYNC.** VSYNC begins where C4 = R7 and lasts R3h lines, 16 where R3h = 0 (ch. 6.1.2). The equality is then blocked, which is the VSYNC block, until C4 moves, or a line beginning with C9 = 0 finds R7 away from C4 (ch. 16.3). *Here:* as documented, on types 1 and 2 as on type 0, but for R7 written during a VSYNC, in [the limits](../limits/cpc-video.en.md#the-6845). *Basis:* documented; graded: Shaker D (R).

**Authorised at C0 = 2.** Each C0 = 2 lets the next C0 = 0 compare C4 with R7, which is the VSYNC authorisation (ch. 13.2.2). After a line too short to reach C0 = 2 the next line gets no VSYNC, and the equality is blocked as if used: widening the line does not bring it back (ch. 16.4.1.2). A screen built of 2-character lines loses a VSYNC this way. *Here:* as documented. *Basis:* documented.

**R7 written with the value of C4.** At C0 = 2 or later VSYNC begins at once, unless the equality is blocked, and lasts R3h lines and the rest of that line (ch. 16.4.1). At C0 = 0 or 1 the write is what the Compendium names a BLOCKED VSYNC: no pulse, and none on that value until the block lifts (ch. 16.4.1.1). *Here:* as documented. *Basis:* graded: Shaker A (I).

### Interlace and R8

**ParityFrame and ParityR6.** ParityFrame says whether a frame is odd or even. ParityR6 anticipates the next frame's parity where C4 = R6, whatever R8 holds, and ParityFrame takes it on the frame's first character (ch. 19.5.2). With R6 above R4 both freeze. *Here:* as documented. *Basis:* documented.

**The interlace line.** With bit 0 of R8 set, an even frame ends with 1 more line, after any adjustment lines: 312 and 313 lines, 19968µs and 20032µs (ch. 19.3.1, 19.6.1). With ParityR6 frozen odd, every frame takes it. *Here:* as documented. *Basis:* documented.

**Where the interlace line is asked for.** At C0 = R0 of the frame's last line, which may be an adjustment line (ch. 11.9). A program can add or cancel it inside an adjustment, long after R5's deadline; types 1 to 4 read R5 until the last line ends, 1 character later. *Here:* as documented. *Basis:* documented; graded on a type 2: Shaker C (P). It fails 2 more lines if the question is never put on an adjustment line, and at least 1 if put at C0 = 41 or before; it cannot tell 42 to 63 apart.

**MID-VSYNC.** On an even frame with bit 0 of R8 set, VSYNC begins where C0 reaches R0/2 (ch. 19.7.2), and so lasts R3h lines and the rest of that line. *Here:* as documented. *Basis:* documented.

### The interlace video mode

**R8 bits 1 and 0 = 3.** This is the interlace video mode. The raster address is C9 doubled, with the parity bit the Compendium names ParityC9 in bit 0: a row covers twice the lines of memory, and the 2 frames address alternate lines. R9 is read up to that parity (ch. 19.8.1). Shaker C (S) times a 313-line frame in this mode at 20032µs and is silent: it names a real machine's figure only where the two differ. *Here:* as documented. *Basis:* documented.

**Odd R9.** ParityC9 is ParityFrame xor bit 0 of C4, not ParityFrame alone, so rows are alternately 5 and 4 lines at R9 = 7 (ch. 19.5.2). On an odd C4 of an odd frame VSYNC begins a line late, which keeps the 2 frames' syncs half a line apart (ch. 19.7.1). *Here:* as documented. *Basis:* documented.

**R8 written inside a row.** The parity joins R9's limit at once; the doubling waits for the next C0 = 0 (ch. 19.8.1). A row entered or left off its parity misses its limit and C9 counts round its 5 bits, which is how a program learns which frame it is on. *Here:* as documented. *Basis:* documented.

### The border from R1 and R6

DISPTMG is off, and the Gate Array draws border, from C0 = R1 to the line's end and from C4 = R6 to the frame's end (ch. 17.1, 18.2.1).

**R1 written with the value of C0.** R1 is compared as it is written as well as where C0 next meets it (ch. 17.3). *Here:* as documented; [R1 written during a character](crtc-clock.en.md#r1-written-during-a-character) tells it type by type. *Basis:* documented; photographed: Shaker A (O).

**A line where C0 never meets R1.** The second byte of its last character is border, the border coming half a character after C0 = R0 (ch. 17.6.2). Under a skew it is a whole character, delayed (ch. 19.2.4). Types 0 and 2 only. *Here:* as documented; DISPTMG is reported for each of a character's 2 bytes. *Basis:* documented.

**R6 = 0 on a frame's first line.** Displayed and bordered bytes alternate along it (ch. 18.3.2). Types 0 and 2 only. *Here:* as documented. *Basis:* documented.

### The border bits of R8

Bits 5 and 4 are the Compendium's SKEW-DISPTMG, on types 0, 3 and 4 (ch. 19.1). The firmware's screen uses none of it; demos do.

**R8 bits 5 and 4 = 1 or 2.** DISPTMG leaves the chip 1 or 2 characters late at both edges of the R1 border (ch. 19.2). The delay is on the signal, not on the comparisons: removed after the border it deferred, it leaves the rest of the line whole (ch. 19.2.3). *Here:* as documented; placed 1µs off Shakerland's photograph of the "R8 STORIES 1" page of Shaker A (2), which writes R8 = `&10` from C0 = 55 to 62, a line at a time: in [the limits](../limits/cpc-video.en.md#the-6845). *Basis:* documented.

**R8 bits 5 and 4 = 3.** The display is shut while they stand, and the interlace bits are not considered, a sentence ch. 19.2 marks for further investigation. *Here:* as documented. *Basis:* documented.

### Two HSYNCs cannot touch

**C0 = R2 on the character an HSYNC ends on.** A type 0 refuses the second HSYNC (ch. 15.3.1), so a line shorter than its HSYNC gets one every other line: with R0 = 0, R2 = 0 and R3l = 1, on every other character (ch. 15.3.2). Types 1 to 4 make 1 endless HSYNC there, and R52 counts nothing. *Here:* as documented. *Basis:* graded: Shaker B (R).

**R3 written on that character.** The second HSYNC is let through and carries C3l on instead of starting at 0, the start of an R2.JIT HSYNC (ch. 15.3.3). That chapter's own example moves R2 as well and never reaches the exception: the new R3l carries the old HSYNC past its ending comparison. *Here:* as documented, whatever value is written. *Basis:* documented; ours for a write of the value R3l holds.

### Lines of two characters

With R0 = 1, C0 never reaches 2, where a type 0 settles the VSYNC and the adjustment (ch. 13.2), and the next line's VSYNC is lost, [as above](#vsync-and-r7). Types 1 to 4 count narrow lines like any other.

**R0 = 1 on a last line.** The line cannot be disarmed and keeps its adjustment with R5 = 0: 1 line of 2µs at C4 + 1 and C9 = 0, both counters at 0 on the next (ch. 11.2.2, 13.2.5). A narrow line is entered, then measured. A wider one is measured first and may add none; the other order fails 4 of Shaker E (1)'s 7 timings of a cancelled R5. *Here:* as documented. *Basis:* documented; graded for the wider line: Shaker E (1).

**How that line ends.** Ch. 13.2.5 stops it "when the calculated C9 becomes equal to R5", which cannot draw the 1 line it describes, C9 not being zeroed once C4 has left R4. *Here:* the picture is followed and the mechanism is not, in [the limits](../limits/cpc-video.en.md#the-6845). *Basis:* ours.

**R0 = 1 widened at C0 = 1.** C0 is compared with the old R0 and counts on with the new. Where C9 = R9, C4 increments at C0 = 2 with neither C0 nor C9 returning to 0, whatever R4 holds; on a frame's last line C9 then runs on to R5 (ch. 13.7.2). *Here:* as documented. *Basis:* documented; photographed: Shaker B (7), A (4).

### Lines of one character

**R0 = 0: the counters stop.** C0 never reaches 1, where the management of C9, the Compendium's "C9 processing management", withdrawn at each C0 = 0, is returned (ch. 13.2.4). C4, C9 and C3h stand still, and a VSYNC running there never ends (ch. 16.4.1.2). R8 is still read (ch. 13.2.1). One C4 increment still lands, if the last managed line armed it. Type 0 alone. *Here:* as documented. *Basis:* graded: Shaker D (R); photographed: Shaker B (P).

**R0 = 0 on a frame's last line.** That C4 increment begins the adjustment (ch. 13.2.6). C4 holds at R4 + 1, and once the line is widened C9 counts on until C9 + 1 = R5: the adjustment outlives the stopped picture. *Here:* as documented. *Basis:* documented.

**R0 = 0 on a frame's first character.** No frame begins: ParityFrame does not turn, R12/R13 are not loaded (ch. 13.8.3), and a border R6 raises there stands for the frame (ch. 18.3.2). That chapter's last note, a BORDER/CHARACTER alternation "on CRTC 0 with R0=0", is read as the frame's head, that first character. *Here:* as documented. *Basis:* photographed: Shaker B (U) E to K.

**R0 = 0 under a skew.** *Here:* the line is all border. It reaches type 0 alone, the one type with both the border that comes after C0 = R0 and a skew (ch. 17.6.2, 19.2.4). *Basis:* photographed: Shaker B (U) F to K.

## The Gate Array

The Gate Array takes the 6845's signals once a character. It draws the 2 fetched bytes as 16 samples, or as border where DISPTMG is off, and counts HSYNC ends to raise the interrupt. It makes of HSYNC and VSYNC the 1 composite sync the monitor follows, and blacks the beam through every HSYNC and for 26 lines from a VSYNC's start. [The Gate Array](gate-array.en.md) has all of it, and what changes behind a type 3 or a type 4.

## The monitor

The monitor is a cathode ray tube and knows nothing about computers. It receives colour samples and 1 composite sync, and paints each sample where its beam stands, on a raster of 1024 samples by 312 lines.

### Line retrace and frame retrace

The monitor tells the two apart by how long the sync is held, which is what a tube's own circuit does.

**A sync begins.** The beam returns to the left and steps down 1 line. *Here:* at every edge; a real tube's flywheel is not modelled. *Basis:* ours; the flywheel missing.

**A sync is held 12µs.** The frame is over: the beam goes to the top-left corner and is held there (Grim's [The CRTC](https://www.grimware.org/doku.php/documentations/devices/crtc)). A CTM monitor cannot anchor an image on a sync shorter than 11 to 12µs (ch. 16.2.4). A frame pulse retraces once: a short pulse must end before a long one retraces again. *Basis:* documented.

### Timing from the middle of the HSYNC

A line is timed from the middle of its pulse, not from its edge (ch. 14.3, 14.4). When a pulse of 4µs or less ends, the beam is placed as if the pulse's middle had fallen 2µs from the raster's left.

So a program that trims the pulse moves the picture: 1µs off its end puts the middle half a microsecond earlier and the picture half a character to the right. That is 1 byte, the step R12/R13 cannot make. *Basis:* documented.

What the tube leaves out is in [the shared limits](../limits/index.en.md#the-parts-every-machine-shares) and [a CPC's](../limits/cpc-video.en.md#the-monitor).
