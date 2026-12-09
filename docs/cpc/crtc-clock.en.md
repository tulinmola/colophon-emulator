---
title: The character clock by CRTC type
description: Differences 8 to 13 between the CRTC types — writes that land on the character clock, display skew, an HSYNC that ends where C0 meets R2 again, lines of 1 or 2 characters, and R1 — case by case.
order: 6
---

The rest are matters of a single character: a write that lands on the clock a comparison is made on, and a line too short for the chip to count. These are differences 8 to 13 of [the 13](crtc-types.en.md#the-13-differences), and an entry reads as [that page says](crtc-types.en.md#reading-an-entry).

## Writes that land on the character clock

No type has finished deciding a line's end on the character clock that took it, so a write finishing on that clock can take the ending back. That window is 2 characters wide on type 1 and 1 on the others. Types 1 and 2 also read an R7 written on the clock a character early, and types 3 and 4 take an OUT's write 1µs late.

### The line-end window

**R0.JIT on the clock, every type.** R0.JIT is R0 written on the character it is compared on. The line did not end: C0 goes on from the character it stood on ([the Compendium](../names.en.md#the-sources), ch. 13.3 note 3). *Here:* as documented, 1 placement later ([which writes reach the window](#which-writes-reach-the-window)); a placement is the character an OUT or OUTI starts on. *Basis:* graded: [Shaker](../names.en.md#the-sources) B (6) `OUTI ON R0.JIT 4TH uSec ON C0=0`, type 0, 1 and 2 records. Type 4's record agrees, for a reason [Shaker, group by group](../evidence/shaker-groups.en.md#module-b) gives; type 3's does not run B (6).

**R0.JIT a character later, type 1.** Type 1 alone still takes the ending back: ch. 13.6.2 has 5 placements where ch. 13.6.1 and 13.6.3 have 4, by "an internal processing phase shift" (ch. 13.7.1). On type 1's OUTI "the comparison of C0 with R0 ... takes place after R0 is updated at the 5th µsecond" (ch. 13.7.1.1). C0 goes on from the character drawn meanwhile. *Here:* as documented, 1 placement later. *Basis:* graded: Shaker B (6) `OUTI ON R0.JIT 5TH uSec ON C0=0`, type 1 record.

**R0.JIT on a line of R0 = 0, type 1.** The window's second character is the next line's end, and the write reaches past it to the end before (ch. 13.6.2). *Here:* as documented, 1 placement later; the chip keeps 2 line ends for it. *Basis:* graded: Shaker B (6) `OUTI ON C0=0,R0=0`, type 1 record.

**R0 raised by 1 in the second character, type 1.** The new R0 names the character the ending was taken on: the line ends there after all, and the character drawn since begins the next (ch. 13.3 note 3). *Here:* as documented. *Basis:* documented.

**R0 set to the character just left.** *Here:* the window makes no ending, so an OUTI landing on the clock with that R0 ends no line there, on any type. *Basis:* ours; nothing grades it.

### Which writes reach the window

**The board says which accesses finish on the clock.** The 6845 has no pin that tells an access finished on the character clock from one finished inside the microsecond after it; the board says which. *Here:* a host passes the board's answer with each access, as `CRTC_ON_THE_CHARACTER_CLOCK`. A board that cannot say leaves it low, which costs every type its window, type 1 its second character, and types 1 and 2 their early R7. *Basis:* ours.

**OUT and OUTI behind a Gate Array.** *Here:* on types 0, 1 and 2 an OUTI's write finishes on the clock and an OUT's does not, so only the OUTI is rescued. Their last placements stand 1µs apart on types 0 and 2, where ch. 13.3 sets them 2 "in principle", and level on type 1. *Basis:* ours, from Shaker B (6).

**Placements against ch. 13.6.** *Here:* every OUTI placement sits 1 character later than ch. 13.6 draws it, which is unexplained: ch. 13.6.1's last OUTI row, ch. 13.6.3's third and ch. 13.6.2's fifth draw a wrap where Shaker B (6) has the line run on. Type 1's OUTI still reaches 1 placement beyond the other types'. *Basis:* ours, against ch. 13.6; graded: Shaker B (6)'s 3 R0.JIT lines, type 0, 1 and 2 records. No frame of the demo records moves on this or on the entry above.

### What a taken-back line costs

**Characters already drawn.** *Here:* their address and syncs had left the chip, so 1 character of the line that did not end is spent, or 2 on type 1. *Basis:* ours.

**Comparisons not made.** *Here:* the characters the line runs on through make none of the comparisons they would have, with 2 exceptions. A line of 1 character that runs on is given back the management of C9, which ch. 13.2.4 has the chip withdraw at C0 = 0 and return at C0 = 1, and without which a type 0's C4, C9 and C3h stand still ([Lines of one character](video.en.md#lines-of-one-character)). And type 1 compares the new R0, as under [the line-end window](#the-line-end-window). *Basis:* ours.

**Type 0's VSYNC authorisation.** A type 0 raises the VSYNC authorisation at C0 = 2, so that the next C0 = 0 may compare C4 with R7 (ch. 13.2.2; [VSYNC and R7](video.en.md#vsync-and-r7)). *Here:* a line of 2 characters, the width this trick is used at, never asks for it once taken back, so the next line gets no VSYNC, where a line given the new width from the start raises the authorisation. Whether silicon gives the authorisation back is unknown. *Basis:* ours; Shaker B (6) does not grade it.

**The R1 border.** *Here:* a line that ends on the character before R1 and is taken back skips the comparison with R1, and the rest of it stays displayed where a line so long from the start is border. *Basis:* ours; Shaker B (6) does not grade it.

### An R7 written on the clock

**R7 written onto C4 on the clock.** Type 1 reads C4 = R7 on the character the write lands on; types 0, 3 and 4 on the next. Read through the 8255, the VSYNC shows "at the earliest 5 μsec after" the write on type 1 (ch. 16.4.2) and "6 µsec later" on type 0 (ch. 16.4.1.1). Ch. 16.4.3 gives type 2 only "triggered immediately", and ch. 13.7.1 sets its phase with type 0's. *Here:* type 2 reads it as type 1 does. *Basis:* documented for type 1; graded: Shaker B (6) `OUTI ON R7 LAST CHANCE 4TH uSec ON C0=0`, `#1F` on types 1 and 2, `#1E` on types 0 and 4; type 2's reading rests on it alone.

**R7's last chance.** Any type may write R7 "up to the last µsecond preceding" C4 = R7 (ch. 16.4). *Here:* types 1 and 2 have 1µs more, C4 already standing on the value written. Types 0, 3 and 4 read the equality on the next character, where the VSYNC block has spent it: the block lets one C4 = R7 raise one VSYNC, and an R7 written onto C4 at C0 = 0 or 1 sets it with none raised ([VSYNC by writing R7](crtc-sync.en.md#vsync-by-writing-r7), [the VSYNC block on types 3 and 4](crtc-sync.en.md#the-vsync-block-on-types-3-and-4)). *Basis:* graded: the same B (6) line; that it parts from ch. 16.4 is ours.

### When a write arrives on types 3 and 4

**OUT.** Its write is taken on the instruction's 4th microsecond, not its 3rd (ch. 4.4.4, 13.5); ch. 13.6.3 draws it for a line widened at its end and for a line of R0 = 0. *Here:* as documented: the board holds the write for the next character clock and lands it after the clock's comparisons, past the window. *Basis:* documented; photographed: Shaker B (P), which starts its OUTs 1µs early on these types ([Shaker, group by group](../evidence/shaker-groups.en.md#module-b)).

**OUTI.** *Here:* its write is taken on the clock its I/O begins on and reaches the window, [as behind a Gate Array](#which-writes-reach-the-window). Its last placement stands level with the OUT's, where ch. 13.6.3 draws it 1µs sooner. Ch. 4.4.4 names no instant inside the microsecond. *Basis:* graded on type 4: Shaker B (6)'s 3 R0.JIT lines; ours on type 3.

**A read of a CRTC write port.** It writes the register. *Here:* taken where it falls, not held for the clock. *Basis:* ours; nothing grades it.

**R2 or R3 by OUT.** Compared on the character the write lands on (ch. 14.5.3, 14.7.2, 14.9). *Here:* as documented: the board hands the write over ahead of that clock's comparisons. *Basis:* documented; photographed: Shaker A (2), A (3), A (R), A (Y), B (4) and B (I).

**R2 or R3 by OUTI.** Shaker B (I) is photographed drawing its OUTI pages as its OUT pages. *Here:* missing: the OUTI's write still lands after the comparisons. *Basis:* missing.

**R3h.** *Here:* handed over with R3l, so an R3 that an OUT holds to a line's end during a VSYNC is counted a line sooner. *Basis:* ours; nothing grades it.

### R0 under C0 on types 3 and 4

**R0 lowered onto or below C0 by OUT.** Shaker B (R) writes R0 = 1 on C0 = 1, and silicon ends the line there. *Here:* the board hands such a write over ahead of the clock's comparison; landing after the comparison, it would end the line a character late. *Basis:* graded: Shaker B (R) `R0=1/R3=1/R52 CALC=#34`, type 3 and 4 records; photographed on both. That a lowering write is taken 1µs sooner than a raising one is ours, from B (R) and B (P). [Shaker, group by group](../evidence/shaker-groups.en.md#module-b) says how B (R) is built for these types.

**R0 written under C0.** C0 "never exceeds the value of R0" (ch. 13.6.3), said of an R0 that is raised. *Here:* the line ends on the next character, where types 0, 1 and 2 run C0 the long way round; and such an R0 written on the clock takes no ending back. *Basis:* ours; photographed: Shaker D (U) under an R0 of 1 or 2 so written ([Shaker, group by group](../evidence/shaker-groups.en.md#module-d) gives its readings), A (5) and A (6).

**Other readers of C0 = R0.** [Status 1 and status 2](crtc-types.en.md#types-3-and-4) are the 2 bytes types 3 and 4 answer in place of R10 and R11. Status 1's bit 0, status 2's bits 0, 1, 2, 4 and 7, and the question ch. 11.9 puts at C0 = R0, whether the frame takes the 1 line an interlace mode adds ([Interlace and R8](video.en.md#interlace-and-r8)), keep the equality. *Here:* a C0 left past a lowered R0 reads to them as a line not at its end. *Basis:* ours; nothing grades it.

**Shaker D (U), status 1 bit 7.** One plot, under the interlace video mode, R8's bits 1 and 0 both set ([The interlace video mode](video.en.md#the-interlace-video-mode)), is photographed with 8 dashes a line sooner than drawn here. *Here:* not matched. *Basis:* missing; the photograph is read at moderate confidence.

## Display skew

R8's bits 5 and 4 delay DISPTMG on types 0, 3 and 4 only. Types 3 and 4 part from type 0 on a line where C0 never reaches R1.

**Skew on types 1 and 2.** None (ch. 19.1, 19.2). *Here:* they keep R8's bits 1 and 0 alone, and a skew written to them does nothing. *Basis:* documented; photographed: Shaker A (2), where the border the skew bends on types 0, 3 and 4 stands straight on both.

**Skew where C0 never reaches R1, types 3 and 4.** Type 0 gives such a line 1 character of border; types 3 and 4 send none (ch. 19.2.4). *Here:* as documented. *Basis:* documented; photographed: Shaker A (2), its skewed bars unbroken on both.

## An HSYNC that ends where it starts

Where C0 meets R2 on the character an HSYNC ends on, type 0 refuses a second HSYNC and types 1, 2, 3 and 4 run the first on round C3l's 4 bits.

**C0 = R2 where an HSYNC ends.** Type 0 raises no second HSYNC unless R3 is written on that character ([type 0's rule](video.en.md#two-hsyncs-cannot-touch)). On types 1, 2, 3 and 4 the HSYNC does not end: C3l overflows and counts round to R3l (ch. 15.3.1, 15.3.2, 15.3.4, 15.3.5). *Here:* as documented. *Basis:* documented.

**R0 = 0, R2 = 0, R3l = 1.** On types 1, 2, 3 and 4 the HSYNC never ends, and the Gate Array, which [counts its interrupts on HSYNC ends](gate-array.en.md#the-interrupt-generator), raises none (ch. 15.3.2, 27.1). *Here:* as documented. *Basis:* graded: Shaker B (R) `R0=0/R3=1/R52 CALC=#FF`, type 1, 2, 3 and 4 records; photographed on all 4.

**R3l written during a run-on.** It is taken at once (ch. 15.3.4), so a value C3l has passed is counted round to. *Here:* as documented. *Basis:* documented; photographed: Shaker D (H) PG 2 on types 3 and 4, where a 6-character HSYNC written R3 = 1 as it runs on lasts 17 characters. A letter or `PG n` after a group's name is one of its pages, and [Shaker, group by group](../evidence/shaker-groups.en.md#module-d) says what this one sets up. Type 2's photograph shows the same 1 character further from the text, types 3 and 4 [handing their syncs on a character late](gate-array.en.md#behind-a-type-3-or-a-type-4); type 0's shows the refusal, 6 characters.

**The "invisible" end, type 1.** A run-on HSYNC falls and rises inside 1 character, and the Gate Array restarts its count and sends the monitor a second sync (ch. 15.3.4). *Here:* missing: HSYNC is reported once a character and stays high. Shaker B (R) finds silicon counting no interrupt there. *Basis:* missing.

**The slanted band, type 1.** Shaker D (H) PG 2 is photographed on type 1 with its band slanting. *Here:* missing. *Basis:* missing.

## Lines of 1 or 2 characters

The Compendium gives type 0 alone its rules for a line too narrow for C0 to reach 1 or 2 (ch. 13.2; [Lines of two characters](video.en.md#lines-of-two-characters), [Lines of one character](video.en.md#lines-of-one-character)). Types 1, 2, 3 and 4 count such a line as any other.

### Counting on a line of 1 character

**R0 = 0: C9 and C4.** Type 0 stands still; types 1, 2, 3 and 4 count a line every character (ch. 13.2.7, 13.3, 13.4.1, 13.5). *Here:* as documented. *Basis:* documented; photographed: Shaker B (P), the row its search finds after 74µs of R0 = 0, on types 0, 1, 3 and 4 ([Shaker, group by group](../evidence/shaker-groups.en.md#module-b) gives the rows).

**Shaker B (P) on type 2.** Its search finds nothing whatever the counting: R2 at 0 starts an HSYNC on every C0 = 0, so that Last Line, the state that says a line ends the frame, is never set (ch. 12.4.1; [Type 2 and the Last Line state](crtc-frame.en.md#type-2-and-the-last-line-state)). It prints "UNABLE TO FIX" on silicon. *Here:* the same. *Basis:* photographed.

**A frame of 1 character.** A line of 1 character that brings C4 and C9 home at every end is a frame to types 1, 3 and 4, and [ParityFrame](crtc-sync.en.md#parityframe), which says whether a frame is odd or even, turns every character (ch. 19.5.3, 19.5.5). *Here:* as documented. *Basis:* documented.

**Screens drawn under R0 = 0.** *Here:* Shaker A (7) and B (CAPS) come to their photographs on type 1 by this difference and [the next](#the-border-byte-where-r1-is-never-reached); B (CAPS) on type 2 by this alone, except its 2 end columns. *Basis:* photographed.

**Boot phase.** *Here:* power-on leaves R0 at 0 until the firmware sets it, so a demo that runs no such line itself moves with this difference only by the phase of its boot. *Basis:* ours.

### VSYNC around a narrow line

**VSYNC after a narrow line.** Only type 0 needs C0 to have reached 2 on the line before (ch. 16.4.1.2; [VSYNC and R7](video.en.md#vsync-and-r7)); ch. 16.4.2, 16.4.3 and 16.4.4 ask nothing of that line on types 1, 2, 3 and 4. *Here:* as documented. *Basis:* documented; photographed: Shaker A (I) on types 1 and 2.

**C3h under R0 = 0, types 1 and 2.** The Compendium does not say. *Here:* type 1's C3h holds while C9 and C4 count on; type 2 spends a line every character. *Basis:* ours, from photographs of Shaker A (I): type 1 still in its VSYNC at every read, type 2 out of it.

**C3h under R0 = 0, types 3 and 4.** *Here:* spent as type 2's. On the page of Shaker A (I) that writes R0 = 0 on the line before C4 meets R7, 6 of the 16 reads differ from its photographs: at 4 silicon is in its VSYNC and this is not, at 2 the reverse. *Basis:* ours; unsettled.

## The border byte where R1 is never reached

On a line where C0 never reaches R1, types 0 and 2 put 1 byte of border at C0 = R0 and types 1, 3 and 4 put none (ch. 17.6.2).

**Border byte, types 0 and 2.** The second byte of the character at C0 = R0 is border; with R0 = 0, displayed and border bytes alternate. *Here:* as documented. *Basis:* documented; photographed: the alternation, in Shaker B (CAPS) on type 2.

**No border byte, types 1, 3 and 4.** Screens 1, 2 or 4 characters wide are unbroken, and so is a display R1 never ends as it runs on into the next line. *Here:* as documented. *Basis:* documented; photographed: Shaker A (2), A (5), A (6), A (7) and B (CAPS) on type 1; A (5), A (6), A (7) and A (O) on types 3 and 4.

## R1 written during a character

An R1 written during a character is compared with C0 there as well as where C0 next meets it (ch. 17.3). Each type reads that character's 2 comparisons, the old R1's and the new one's, its own way.

### The border an R1 write makes

**R1 written onto C0, types 0, 1 and 2.** The rest of the line is border, and so is the character the write lands on (ch. 17.5.1). *Here:* as documented; that character's DISPTMG has already left the chip, so the board borders it. *Basis:* documented; photographed: Shaker A (O) G and H ([Shaker, group by group](../evidence/shaker-groups.en.md#module-a) says what each page of A (O) writes).

**R1 written onto C0 under a skew.** The skew hands out DISPTMG as it stood 1 or 2 characters before (ch. 19.2.3), so the character the write lands on keeps its picture. *Here:* as documented. *Basis:* documented.

**R1 written onto C0, types 3 and 4.** No equality is taken from the write (ch. 17.5.2); the border waits for C0 to meet the new R1. *Here:* as documented. *Basis:* documented; photographed: Shaker A (O) G and H.

### The reload address on the last line of a row

VMA' takes VMA where C0 meets R1 on a row's last line.

**VMA', type 1.** It reads the new R1 alone: an R1 written onto C0 has VMA' take VMA there, and an R1 moved off C0 on the character where they met undoes it (ch. 17.4.2). *Here:* as documented. *Basis:* documented; photographed: Shaker A (O) B.

**VMA', type 2.** It reads the old R1 alone: a write on C0 = R1 "arrives too late" (ch. 17.4.3). *Here:* as documented. *Basis:* documented.

**VMA', types 3 and 4.** *Here:* the old R1 alone. *Basis:* ours, ch. 17.4.3 being type 2's chapter; photographed: Shaker A (O).

**VMA', type 0.** The Compendium does not say. *Here:* both: where C0 met the old R1, and where a write makes it meet the new. *Basis:* ours; photographed: Shaker A (O) I.

**Shaker A (O) I on type 2.** Silicon draws a fine pattern repeating at the row's pitch. *Here:* black; not yet understood. *Basis:* missing.
