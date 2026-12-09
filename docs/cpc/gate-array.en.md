---
title: The Gate Array
description: What the Amstrad 40010 does on a CPC's board — the colours and modes it draws in, the interrupt it raises every 52 HSYNCs, and the one sync it sends the monitor.
order: 2
---

The Gate Array stands between the 6845 and the monitor. It turns the 2 bytes fetched for each character into 16 colour samples, the smallest pieces of picture a monitor is handed. It counts the 6845's HSYNCs to raise the processor's interrupt, and it makes of HSYNC and VSYNC the 1 composite sync the monitor follows. [Video](video.en.md) has the 6845 before it and the monitor after it.

The Amstrad 40010 holds the 17 colour registers (16 pens and the border), the 2 ROM enables, the video mode and the interrupt generator. Its commands are named as in Grim's [The Gate Array](https://www.grimware.org/doku.php/documentations/devices/gatearray); RMR is the one that sets the mode and the ROM enables. It is also the machine's clock, which [The Amstrad CPC](index.en.md#timing) describes.

Chapters are those of [the Compendium](https://shaker.logonsystem.eu/ACCC1.11-EN.pdf). After *Basis:* comes one of the [5 words](../names.en.md#what-a-claim-rests-on): "graded" names a [Shaker](https://shaker.logonsystem.eu/) group, on the type 0 record unless a type is said, and "photographed" one of [Shakerland's photographs](https://shaker.logonsystem.eu/tests); [The Shaker tier](../evidence/shaker.en.md) describes both. What is missing or approximated is in [the limits](../limits/cpc-video.en.md#the-gate-array).

## The interrupt generator

**R52 reaches 52.** R52 is a 6-bit counter of HSYNC ends. At 52 it returns to 0 and raises the interrupt, which stands until acknowledged (ch. 27.3.1). *Here:* as documented. *Basis:* documented; graded: Shaker B (R).

**1µs after the HSYNC.** R52 counts an HSYNC's end 1µs after it, on the second of that microsecond's 4 processor cycles: R3l + 1 microseconds after C0 = R2 (ch. 27.6.1, 27.6.2). *Here:* as documented. *Basis:* documented.

**2 HSYNC ends after a VSYNC begins.** R52 returns to 0, and an interrupt is raised only if its bit 5 was set (ch. 27.3.2). *Here:* as documented. *Basis:* documented.

**RMR bit 4.** It returns R52 to 0 and withdraws a pending request (Kevin Thacker's [Interrupts on the CPC/CPC+ and KC Compact](https://cpctech.cpcwiki.de/docs/ints.html)). *Here:* as documented. *Basis:* documented.

## The acknowledge

**Bit 5 of R52.** The acknowledge drops the request and clears bit 5, so the next interrupt comes no sooner than 32 lines, or 20 if R52 had passed 32 (ch. 27.7.1). The Gate Array hears it where its M1 ends, always on a microsecond's second cycle: 1µs after an acknowledge cycle begun in the first half of a microsecond, 2µs after one begun in the second. *Here:* as documented. *Basis:* documented.

**R52 at 31.** Heard before the count that takes R52 to 32, the acknowledge clears a bit not yet set, and the next interrupt can come 20 lines later instead of 52. Heard after, the full 52 stand (ch. 27.7.1). In the same microsecond the count comes first. The length of the instruction the interrupt was accepted on decides: the one place the processor's timing reaches inside the generator. *Here:* as documented. *Basis:* graded: Shaker B (R).

**An interrupt raised in an instruction's last microsecond.** It rises on the second cycle, a NOP's T3 (ch. 27.7.2). An instruction whose last T-state comes before that does not see it, and 1 more runs first. *Here:* as documented. *Basis:* graded: Shaker D (I).

**The cost of an interrupt.** 5µs after a 1µs instruction, where RST `&38` from code costs 4µs (ch. 27.4). *Here:* as documented. *Basis:* documented.

## Behind a type 3 or a type 4

The same Gate Array stands behind every CRTC type here. Types 3 and 4 are Amstrad's ASICs that emulate a 6845 ([The five CRTCs](crtc-types.en.md)), and behind them the board hands it the syncs differently.

**The syncs arrive a character late.** HSYNC begins "at the start of the display" of the character C0 = R2 (ch. 15.1, 27.6.1). *Here:* both syncs reach the Gate Array a character late. Interrupts come 1µs later than on types 0, 1 and 2, less the quarter below. The black over each sync and a change of mode come a character later, and the picture sits a character further left. The VSYNC a program reads through the 8255 is undelayed. *Basis:* documented; that VSYNC goes with HSYNC is ours.

**R52 counts a cycle sooner.** *Here:* R52 counts on the first of the microsecond's 4 cycles on types 3 and 4, not the second, read off ch. 14.9's drawing as [the limits](../limits/cpc-video.en.md#the-gate-array) tell; so the instruction that misses a late interrupt on types 0, 1 and 2 catches it. *Basis:* ours; graded: Shaker D (I) on types 3 and 4.

## Modes and colours

**16 samples a character.** Each pair of fetched bytes becomes 16 colour samples in whichever of the 4 modes is in force, 1µs after the 6845 hands over their address (ch. 7.1). A byte whose DISPTMG is off is border. *Here:* as documented. *Basis:* documented.

**A mode written to RMR.** It is taken at the next HSYNC: at its end if that is within 6µs of its beginning, 6µs in if it is longer, and never from an HSYNC of 1µs (ch. 9.3.1). *Here:* as documented, on a character boundary. *Basis:* documented; photographed: Shaker A (E) on a type 2.

**A colour written while a character is displayed.** It shows from that character's second byte, the samples before keeping the old colour; on a type 3, from half way through the first byte (ch. 9.2.2). *Here:* as documented. *Basis:* documented; photographed: Shaker A (9), save on types 3 and 4, in [the limits](../limits/cpc-video.en.md#the-gate-array).

**The palette.** *Here:* each colour code's RGB is the one measured on the outputs of a real 40010 (The Gate Array): the colours a machine produced, not those its logic implies. *Basis:* documented.

## The composite sync

The Gate Array counts the 6845's syncs out again (ch. 16.2.2, 16.2.3). The Compendium names its 2 counters for the values they stop at: H06 counts characters from an HSYNC's start, and V26 counts HSYNC ends from a VSYNC's start (ch. 16.2.2).

Its line pulse begins 2 characters after HSYNC and lasts 4µs, or less if HSYNC ends sooner. Its frame pulse begins 2 HSYNC ends after VSYNC and lasts 4 lines. The monitor is sent the two XNORed, so line pulses stay, inverted, inside the frame pulse. The beam is black through every HSYNC and for 26 lines from a VSYNC's start. *Here:* as documented. *Basis:* documented.

[The monitor](video.en.md#the-monitor) says what a tube does with that sync.
