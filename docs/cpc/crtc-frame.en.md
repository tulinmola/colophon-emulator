---
title: The end of the frame by CRTC type
description: Differences 5 to 7 between the CRTC types — the frame's last line and its adjustment lines, the border an R6 of 0 asks for, and where R12 and R13 are taken — case by case.
order: 5
---

A frame ends where C4 meets R4, and then the types stop agreeing: on which counter the adjustment lines are counted, where the last line is settled, and when the next frame's address is taken. These are differences 5, 6 and 7 of [the 13](crtc-types.en.md#the-13-differences), and an entry reads as [that page says](crtc-types.en.md#reading-an-entry). Chapters are those of [the Compendium](../names.en.md#the-sources), and groups those of [Shaker](../names.en.md#the-sources).

## The end of the frame and the adjustment lines

Types 0, 3 and 4 count the adjustment lines on C9; types 1 and 2 on C5, while C9 and C4 go on counting rows (ch. 11.1). A picture built for one comes out of the other with its last rows numbered differently. Types 1, 3 and 4 settle the frame's last line where the line ends, type 2 by [3 states of its own](#type-2-and-the-last-line-state).

### Counting the adjustment lines

**C4 through the adjustment lines.** Type 0 holds C4 on R4 + 1; types 3 and 4 on R4 (ch. 11.1, 11.2.1). On types 1 and 2 C4 increments at each C9 = R9, whatever R4 holds, until C5 reaches R5 (ch. 11.1, 11.2.3). *Here:* as documented. *Basis:* types 3 and 4 graded: Shaker E (1). Types 1 and 2 documented; no graded line moves on C5 itself.

**VMA' through the adjustment lines.** Types 3 and 4 capture VMA' before them and leave it alone through them (ch. 11.2.6). Type 0 captures it where C9 meets R9 (ch. 11.2.2); types 1 and 2 at the end of each row they complete (ch. 11.2.1, 11.2.3), except that type 2's last adjustment line takes R12/R13 instead ([Type 2 with adjustment lines](#type-2-with-adjustment-lines)). *Here:* as documented. *Basis:* documented; type 2's exception photographed.

**R5 written below the count, types 0, 1 and 2.** They test equality: the counter (C9 on type 0, C5 on types 1 and 2) overflows, and the adjustment lines run 32 lines round to the new R5 (ch. 11.3.1, 11.3.2). Types 0 and 2 latch no state; type 1 latches one ([Type 1 with a frame held open](#type-1-with-a-frame-held-open)). *Here:* as documented. *Basis:* graded: Shaker C (E).

**R5 written below the count, types 3 and 4.** R5 is read as R9 is, reached or passed: an R5 written below C9 + 1 ends the adjustment lines there (ch. 11.3.3). *Here:* as documented, except in the interlace video mode (bits 1 and 0 of R8 both set), where R5 is compared with the count and not with the address the chapter's C9 is. *Basis:* graded: Shaker C (E); the interlace case missing.

### Asking for adjustment lines

**R5 written on the last line.** Type 0 takes a raise of R5 only up to C0 = 2 ([Adjustment lines and R5](video.en.md#adjustment-lines-and-r5)). Types 1, 2, 3 and 4 ask where the line ends, so an R5 written on any character is taken (ch. 11.4.1). The interlace line, the 1 line either interlace mode adds after the adjustment lines, is asked for at C0 = R0 on every type (ch. 11.9). *Here:* as documented; an R5 written at C0 = R0 is taken, which nothing grades. *Basis:* documented.

**R5 raised from 0 at C0 = R0 on type 1.** It sets off the RFD, a bug of type 1 that leaves VMA taking R12/R13 at every C0 = 0 ([Type 1 and the RFD](#type-1-and-the-rfd)). *Here:* as documented. *Basis:* documented.

**R5 on type 2's Last Line.** Type 2 asks R5 only of the line its Last Line state names (ch. 12.4.1). Last Line is the state that says this line ends the frame, and type 2 settles it by rules of its own ([Type 2 and the Last Line state](#type-2-and-the-last-line-state)). *Here:* as documented. *Basis:* graded: Shaker C (P).

**R0 below 2.** A line too narrow to reach the character where type 0 takes its adjustment back gives type 0 an adjustment line, and types 1 and 2 none (ch. 13.2). Types 3 and 4 give a line of 2 characters none either: their R0 "accepts all values without causing any problems for other counters" (ch. 13.5). A line of 1 character is a line to them ([Lines of 1 or 2 characters](crtc-clock.en.md#lines-of-1-or-2-characters)). *Here:* as documented. *Basis:* documented.

**C4 past R4.** Type 0 gives adjustment lines to a row whose C4 has passed R4 (ch. 12.2), and type 2 does not: its C4 runs on round to 0. The entry, with what it rests on, is "Adjustment lines past R4" under [the first line and the interlace line on type 2](crtc-sync.en.md#the-first-line-and-the-interlace-line-on-type-2).

### Type 1 with a frame held open

**R5 = 0 on type 1.** Type 1 latches a state when adjustment lines open with R5 > 0 on C4 = R4 and C9 = R9. R5 taken back to 0 does not clear it: C4 does not return to 0 and C5 loops, until C5 + 1 reaches an R5 above 0. A program can hold a frame open and close it on the line it chooses (ch. 11.3.2). *Here:* as documented; the state is taken afresh at each opening. *Basis:* graded: Shaker C (E), 6 lines.

**Frame left open.** C4 goes on being compared with R4; where it comes round to R4 it returns to 0, and the adjustment lines go on (ch. 11.3.2). *Here:* they end where C5 comes round to the 0 in R5. *Basis:* documented; the ending is ours.

### The frame end on type 1

**Decided where the line ends.** Type 1 has none of [type 0's exceptions](video.en.md#the-last-line-of-a-frame): "everything is pure logic" (ch. 10.3.2.2). R4 = C4 written on a row's last line ends the frame wherever on the line it lands (ch. 12.3). R4 or R9 moved off C4 or C9 there postpones the frame's end, with or without adjustment lines (ch. 11.2.4). *Here:* as documented. *Basis:* graded: Shaker E (1), the postponing; photographed: Shaker A (U) on type 1, where R4 written onto C4, and moved off it, on a last line's last 4 characters is taken ([Shaker, group by group](../evidence/shaker-groups.en.md#module-a)).

**R4 or R9 written at C0 = R0.** Too late for 1 thing: the adjustment lines the last line stood on still run, counted against the registers as written (ch. 11.2.4). *Here:* as documented. That an owed interlace line is kept likewise, and the state of [a frame held open](#type-1-with-a-frame-held-open) taken with it, is ours. *Basis:* graded: Shaker E (1).

### The frame end on types 3 and 4

**C9 ≥ R9.** A row ends where C9 has reached or passed R9, so C9 cannot overflow (ch. 10.3.4.1, 19.8.4). Types 0, 1 and 2 test equality, and a C9 above R9 counts round through 31. *Here:* as documented. *Basis:* graded: Shaker A (U).

**Decided where the line ends.** R4 and R9 are read as they stand at each line's end (ch. 12.5). Type 0 decides at C0 = 0 or 1 and holds the answer ([The last line of a frame](video.en.md#the-last-line-of-a-frame)); its last line unmade at C0 = 1 and spent as an adjustment line is not theirs. *Here:* as documented. *Basis:* documented.

Shaker E (4) reads this rule 12 times on each of the 2 types' records and is silent on both, so it grades nothing here. 2 rules keep it silent: this one, and the later microsecond the board gives an OUT on these types ([When a write arrives on types 3 and 4](crtc-clock.en.md#when-a-write-arrives-on-types-3-and-4)). Without that microsecond the later of its 2 writes would land on the line's last character and overflow C4; silicon has it on the next line's first, too late ([Shaker, group by group](../evidence/shaker-groups.en.md#module-e)).

**R4 written below C4.** C4 overflows: it counts on past R4 (ch. 12.5). *Here:* as documented. *Basis:* documented.

**R4 = C4 written.** On the row's last line, at any C0, the frame ends on the next line; earlier in the row, where the row ends (ch. 12.5). *Here:* as documented. *Basis:* documented.

**R9 ≤ C9 written on the last row.** The frame ends on the next line (ch. 10.3.4.1). *Here:* as documented. *Basis:* documented.

**R4 = 0 at C0 = 0 during a ROM selection.** Type 3 alone takes this write before C4 goes to 0 when the same I/O selects a ROM, bit 5 of the Z80's B being 0 (ch. 12.5). *Here:* not implemented: nothing tells the chip what else an access selects, so type 3 answers as type 4. *Basis:* missing. Shaker calls both types 4 and does not ask for it.

### Type 2 and the Last Line state

Type 2 keeps 3 states (ch. 12.4.1). Last Line says this line ends the frame. Previous Last Line is set where the last character of a line's HSYNC finds C4 = R4 and C9 = R9; the next line's head, its first character, where C0 is 0, then makes no Last Line. Last Line Management lets an R4 or R9 write make a Last Line where the head made none.

Shaker E (7) is silent on type 2's record and grades nothing here: it prints silicon's value only beside a timing it finds wrong, and its own readings carry no value of silicon's ([Shaker, group by group](../evidence/shaker-groups.en.md#module-e)).

**Last Line at C0 = 0.** Decided at C0 = 0 from R4 and R9 as earlier writes left them; once true it cannot be cancelled during the line (ch. 12.4.1). *Here:* as documented. *Basis:* documented.

**R4 written during C0 = 0.** The comparison is made again with the new R4 and the R9 the head found; an R9 written there is too late (ch. 12.4.1). *Here:* as documented. That either write can still make the line last, as a later one can, is ours. *Basis:* documented.

**Head refused.** No Last Line where the last character of the HSYNC before found C4 = R4 and C9 = R9 (Previous Last Line), nor where an HSYNC begins on C0 = 0 or runs over it (ch. 12.4.1, 15.4.4, 15.6). A machine whose HSYNC sits there ends no frame, and C4 counts round. *Here:* as documented. *Basis:* documented; photographed: Shaker B (P) on type 2.

**R4 or R9 written later in the line.** Outside the HSYNC, while Last Line Management stands, a write that makes C4 = R4 and C9 = R9 makes the line last. The HSYNC's last character gives the Management back where it finds the comparison false; a frame's first line has none until then (ch. 12.4.1, 15.6). *Here:* as documented. *Basis:* documented.

**Management taken away.** *Here:* the HSYNC's last character takes the Management away where it finds the comparison true. *Basis:* ours, from a later paragraph of ch. 12.4.1 that assumes it; photographed: Shaker C (RETURN) on type 2, where an R9 written after such an HSYNC makes no Last Line ([Shaker, group by group](../evidence/shaker-groups.en.md#module-c)).

### Where type 2 reads a write and an HSYNC

**Character a write is judged on.** *Here:* an R4 or R9 write is judged on the character it is made on, where other written registers are read 1 character later. A write on the character before the HSYNC counts, one on its last character does not, one on the line's last character counts for that line. *Basis:* photographed: Shaker 2.6 C (7) and A (U) on type 2.

**HSYNC running into the next line.** Ch. 12.4.1 puts the reading of C4 = R4 and C9 = R9 at the HSYNC's last character "within the limit of R0", which may bound it by the line's end. *Here:* it is taken on the HSYNC's last character, on the next line. *Basis:* ours; photographed: Shaker C (RETURN) on type 2.

**Write on the HSYNC's last character.** *Here:* the comparison is read before the write, and the HSYNC refuses the write, so the write changes neither that reading nor the Last Line. *Basis:* the order is ours; the refusal photographed.

**Line-to-line rupture.** A rupture is a frame ended early so that another begins lower on the same screen, with its own R12/R13. With R4 and R9 on C4 and C9 every line would be a Last Line, but the head after a Last Line is refused. Moving R9 off C9 through each HSYNC's last character, and back after it, gets round the refusal: C4 and C9 stay at 0 line after line, and each line takes R12/R13 (ch. 12.4.2). *Here:* as documented. *Basis:* documented.

**Border under an HSYNC on C0 = 0.** A line's head lifts no border where an HSYNC begins on it or runs over it (ch. 15.5.2, 15.6). Whether C0 = R1 is skipped there too the Compendium leaves open. *Here:* the head as documented; C0 = R1 borders as on any line, which is ours. *Basis:* documented.

**R4 or R9 moved before or during the adjustment lines.** The moved values are compared through them, so an R9 moved there leaves C9 counting on after them (ch. 12.4.1). *Here:* not implemented: C4 and C9 return to 0 when the adjustment lines are spent, whatever R4 and R9 hold. *Basis:* missing.

## The border when R6 is 0

An R6 of 0 puts C4 = R6 on the frame's first row, and the types answer it 3 ways. No graded line moves on any of them: Shaker A (P) draws pictures.

**R6 = 0 on types 0 and 2.** C4 = R6 = 0 with C9 = 0 is a conflict: the frame's first line comes out as alternate displayed and bordered bytes. An R6 written above 0 cancels the border, until C0 meets R1 with R6 still 0; after that the border stands for the frame (ch. 18.3.2). *Here:* as documented. *Basis:* documented.

**R6 = 0 on type 1.** The border is on for as long as R6 holds 0, without C4 = R6 being required, and goes when R6 changes (ch. 18.2.3, 18.3.3). *Here:* as documented. *Basis:* documented.

**R6 = 0 written while C4 = 0 on type 1.** The border then stands for the rest of that frame, whatever R6 is written with next (ch. 18.2.3, 18.3.3). *Here:* as documented. *Basis:* documented; photographed: Shaker A (P) C and E on type 1.

**R6 = 0 on types 3 and 4.** No conflict. R6 is tested only at C0 = 0, the frame's first line included, so an R6 written inside a line waits for the next line (ch. 18.2.4, 18.3.4). *Here:* as documented. *Basis:* documented.

## Taking the display start address

Types 0, 3 and 4 load VMA and VMA' from R12/R13 once a frame, where C4, C9 and C0 are all 0 (ch. 20.3.1, 20.3.4). Type 1 loads VMA itself and goes on loading it; type 2 loads VMA' where the display ends on its [Last Line](#type-2-and-the-last-line-state).

### Type 1

**C4 = 0.** VMA takes R12/R13 at every C0 = 0 while C4 = 0, whatever C9 holds (ch. 17.4.2, 20.3.2). A program written for another type that sets the next frame's address while C4 is still 0 has it taken at once: the Compendium gives this as why Domark's 007 The Living Daylights (1987) loses the scenery behind its score on type 1. *Here:* as documented. *Basis:* documented.

**Adjustment lines opened at C4 = 0.** The loading carries through the C4 = 1 the adjustment lines give, and no further (ch. 11.2.4, 17.4.2). An R4 written above 0 at C0 = R0 takes the carry away. *Here:* as documented; the exception reads the frame's latest R4 write, and the carry is decided once, as the adjustment lines open, which nothing grades. *Basis:* graded: Shaker E (2), the carry; the exception documented.

### Type 1 and the RFD

**RFD.** The Compendium's "Rupture for Dummies", a bug of type 1 (ch. 11.6). A rupture ends a frame early so that the next takes its own R12/R13 lower on the screen; an RFD has type 1 take R12/R13 on line after line with no frame ended. R5 raised from 0 at C0 = R0 sets it off, and so does a last line widened and then unmade, below. *Here:* as documented. The chapter has it happen on "some C9s" and names none; here any line sets it off. *Basis:* documented; on which lines is ours.

**RFD by a widened last line.** R0 widened at C0 = R0 of a frame's last line with R5 = 0, and R4 or R9 then moved before that line ends so that it is no longer the last, sets off an RFD (ch. 13.7.1.2). *Here:* as documented. *Basis:* documented.

**VMA after an RFD.** From the end of the line that set it off, VMA takes R12/R13 at every C0 = 0, whatever C4 holds. The taking ends where the C9 = R9 test at C0 = R1 passes: VMA' captures VMA there, and the rows run on from the new address (ch. 11.6). An RFD set off on a row's last line, where C9 = R9, takes no R12/R13 at all if that test passes as the line ends (ch. 11.6.1). *Here:* as documented. *Basis:* documented; photographed: Shaker D (9) on type 1, matched on all 9 pages, and Shaker B (COPY), on 4 of 5.

**RFD and the frame's parity.** After an RFD the C9 = R9 test takes in ParityFrame, the frame's parity, odd or even. On 1 frame of 2 it never passes before the frame ends: VMA' is not captured, and the row repeats (ch. 11.6.1, 11.6.2). *Here:* the frame that fails is the one the RFD found even, whatever the parity does afterwards. *Basis:* documented; which frame fails is ours, from the photographs of Shaker D (9).

**RFD where R1 is above R0.** C0 never meets R1, and C9 = R9 alone ends the loading (ch. 11.6). *Here:* as documented; that the parity is taken into this test too is ours. *Basis:* documented.

**CRTC 1-B.** The Compendium splits type 1 into a 1-A and a 1-B, 2 behaviours seen of the one part (ch. 4.2). On a 1-B an RFD made with R5 = &10 leaves the parity out of the test (ch. 11.6.2). *Here:* the chip answers as a 1-B. *Basis:* photographed: 1 of the 2 photographs of Shaker B (O) on type 1 shows a 1-B; the other shows what this chip would draw without the exception.

### Type 2

No graded line moves on any of type 2's part.

**VMA' at C0 = R1 on the Last Line.** Type 2 loads nothing for C4 = C9 = C0 = 0. VMA' takes R12/R13 where C0 meets R1 on the [Last Line](#type-2-and-the-last-line-state), and VMA takes VMA' at every C0 = 0, the frame's first line included (ch. 17.4.3). Ch. 20.3.3 opens on type 0's rule, then gives type 2 its own, which is followed. *Here:* as documented. VMA also takes VMA' at a C0 that reached 0 by overflowing, which is ours. *Basis:* documented.

**Address written on the Last Line.** One written after the R1 character is too late for the next frame (ch. 13.4.1); one written during that character is in time (ch. 20.3.3). *Here:* as documented. *Basis:* documented.

**Line made last at C0 = R1 or later.** The next frame begins from whatever VMA' then holds (ch. 12.4.2). *Here:* as documented. *Basis:* documented.

**R1 above R0.** No line takes R12/R13, and every line begins at the address VMA' was left at, where type 0 repeats the screen's first row (ch. 17.4.3). *Here:* as documented. *Basis:* documented; photographed: Shaker A (O) on type 2, every row repeating the label kept at VMA' ([Shaker, group by group](../evidence/shaker-groups.en.md#module-a)).

### Type 2 with adjustment lines

**Adjustment lines after the Last Line.** Ch. 11.9 counts an adjustment line as a frame's last line, and gives type 2's interlace line the [Last Line](#type-2-and-the-last-line-state) condition. *Here:* the last adjustment line takes R12/R13 in the last row's stead, so an address too late for the last line is still in time; the last row and the adjustment rows before it capture VMA' as any row does. *Basis:* photographed: Shaker B (RETURN), after 24 adjustment lines, and A (P) J on type 2.

**Last adjustment line that ends no row.** Ch. 12.1 has the load fall "(when C9=R9)" and leaves the other case open. *Here:* the last adjustment line takes R12/R13 wherever its C9 stands, and R5 is read as it stands at C0 = R1. *Basis:* ours.

**Adjustment lines ended at C0 = R1 or later.** *Here:* adjustment lines made to end only by a write on the R1 character or later hand the next frame whatever VMA' then holds. *Basis:* ours.

**Interlace line.** Type 2's interlace line holds the Last Line condition (ch. 11.9). *Here:* after adjustment lines the interlace line is the one that takes R12/R13, where its C0 meets R1. With R5 = 0 the last row's last line takes them as if no line followed it, and the interlace line takes them again. *Basis:* documented; the R5 = 0 case is ours.

**First line begun again.** R8 = 3 written on the first line of an odd frame makes that line an interlace line, and the frame begins again beneath it (ch. 19.6.3; [The first line and the interlace line on type 2](crtc-sync.en.md#the-first-line-and-the-interlace-line-on-type-2)). *Here:* written before the line's C0 = R1, the line takes R12/R13 as an interlace line does; written later, the frame begun again starts where the old first line did. Where adjustment lines are still running on that line they come first: no frame begins again, and the line takes nothing. *Basis:* ours.

**Interlace given up after the load.** R8 = 0 written on the interlace line cancels its Last Line condition, and the frame goes on (ch. 11.9). *Here:* written on the R1 character or later, it comes after the load: VMA' already holds R12/R13, and the line after begins there though no frame begins. A first line begun again and then given up does the same for the frame's second line. *Basis:* ours.

### Type 2 where R1 is 0

**R1 = 0.** C0 meets R1 at C0 = 0, a line's head, before the head's own Last Line evaluation and before VMA takes VMA', so the line after the Last Line takes the address. The load is 2 operations, VMA' AND R12/R13, then VMA' OR R12/R13, and at a head only the AND is made: VMA' keeps only the bits R12/R13 also hold (ch. 17.4.3). *Here:* as documented. *Basis:* documented.

**Every load at a line's head cut to the AND.** The Compendium tells the AND of an address written after the last line's head, and ch. 20.3.3 has the head take R12/R13 whole. *Here:* every load made at a line's head is cut to the AND, and is closed to an address written during its own character. A load at a C0 that overflowed to 0 is whole. *Basis:* ours.

**Where a line begins under R1 = 0.** *Here:* at every other head VMA' takes VMA as the head hands it to the line, so a line begins where the line before began. The order the Compendium gives the head's 2 assignments would hand on where the line before ran to, but it also has a new frame's first line repeat the old frame's last. *Basis:* ours; photographed: Shaker A (O) G and C (T) C and D on type 2.

**R1 = 0 through a whole frame.** *Here:* VMA' is only ever cut by the AND, the next frame begins from what the AND has left, and the screen is border meanwhile. *Basis:* ours.
