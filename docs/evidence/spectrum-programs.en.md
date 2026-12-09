---
title: The Spectrum's test programs
description: Programs written by others to test a Spectrum's timing, the real machine each is held to, and the expectations that are ours.
order: 3
---

Others wrote these programs to test a Spectrum's timing, and each is judged by what a real machine showed. One more was written for a machine not built here, and must be refused.

`make test-spectrum-programs` fetches them, loads each off its tape through the ROM as a person would, or from the snapshot it was released as, and reads back what it says or draws. A +2 loads each tape through its Tape Loader.

## The programs

| Program | Author | Machine | Measures | Held to |
| --- | --- | --- | --- | --- |
| Floating Spy | Ramsoft | 48K, +2 | the floating bus | Ramsoft's real 48K and 128; Chris Smith's 48K |
| Butlers' 48K | Richard and Tim Butler | 48K | where the interrupt stops an instruction | values stored from real machines |
| btime | Jan Bobrowski | 48K | a border change | Patrik Rak's table of 2019 |
| stime | Jan Bobrowski | 48K | a write to the screen | Rak's table |
| atime | Patrik Rak | 48K | a write to the attributes | Rak's table |
| IFF2 Bug | Mark Woodmass | 48K | LD A,I either side of the interrupt | Ricardo Martínez Cantero's photographs of 2 recreated 48Ks |
| minfo | Jan Bobrowski | +2 | the frame, EI, the interrupt | Víctor Iborra's photograph of a grey +2 |
| Timing Test | Patrik Rak | +2 | instruction lengths at 160 T-states | Iborra's photographs of a grey +2 |
| ptime | Patrik Rak | +2 | a switch of the screen shown | Brendan Alford's run |
| Butlers' 128K | Richard and Tim Butler | +2 | where the interrupt stops an instruction | 3 grey +2s and Alford's 2 toastracks |
| Screen switching | Weiv | +2A, +3 | nothing here | ours: a +2 must refuse it |

Two expectations are ours: the character btime's change moves, and the refusal. Every other expected value came from the programs and the people named.

A toastrack is a toastrack 128, the Spectrum 128 the +2 remade.

## On the 48K

### Floating Spy

Ramsoft's program reads an unattached port at every T-state of the picture's first 8 lines and holds each byte to their measurement of a real 48K. It must take the machine for a 48K and print that the floating bus is OK.

It is also stepped by hand, as a person would step it, through 40 T-states of port 16639, a port the ULA slows. It must read the screen where Chris Smith's real 48K did, in his two reports of 2007 ([the first](https://web.archive.org/web/20141225102821/http://www.zxdesign.info/softwareTest.shtml), [the second](https://web.archive.org/web/20141207122034/http://www.zxdesign.info/contentionTest2.shtml)), and 0xFF everywhere between.

| T-state | Smith's 48K read |
| --- | --- |
| 14344 | a byte of the screen |
| 14346 | 67 |
| 14354 | 69 |
| 14362 | 71 |
| 14370, 14378 | a byte of the screen |

### The 48K timing tests

[Richard and Tim Butler's tests](https://www.zxspectrum4.net/op_timing.php) run groups of instructions until the interrupt stops them, and hold where it caught them to values stored from real machines. They must take the machine for an early one and pass it whole.

### The three ZXTests

Three of the [ZXTests](https://zxe.io/depot/software/ZX%20Spectrum/ZXTests%20v3p%20%282014-03-20%29%28Rak,%20Patrik%29%5B%21%5D.zip): Jan Bobrowski's btime and stime, and atime, Patrik Rak's slight modification of stime. Each draws its event at a T-state chosen through the program's own BASIC, which the tier breaks into and sets.

[Rak's table of 2019](https://worldofspectrum.org/forums/discussion/comment/958908/#Comment_958908) records where a real 48K shows each, and the tier reads the beam to see whether this one shows it there.

- **btime** draws a border change. It must meet the picture's left edge for an OUT whose machine cycle begins on any of 4 T-states, 14112 to 14115.
- **stime** draws a write to the screen. It must be seen when its cycle begins at 14335 and missed at 14336.
- **atime** draws a write to the attributes, held to the same 2 T-states.
- **Ours.** An OUT a T-state either side of btime's 4, at 14111 or 14116, must move the change a character. Rak's table does not say so: it is what a colour taken every 4 T-states makes of the table. *Basis:* ours.

The T-states the three print are their own, set against Rak's table with nothing converted between.

### IFF2 Bug

Mark Woodmass's program runs LD A,I at T-states either side of the interrupt and prints the parity flag each found. An interrupt taken during the instruction clears it.

Ricardo Martínez Cantero photographed the table its 2021 release prints on a recreated 48K with an ST Z84C00, and its 2012 release on one with a GoldStar Z8400. It is the same table on both, and the [Z80 wiki](https://github.com/redcode/Z80/wiki/IFF2-Bug) gives it as the 2023 release's too. The tier runs that release and holds all 21 rows to it.

It is run 3 times: from its tape, from the `.z80` of its 2023 release, and from the `.szx` of its 2021 one, which prints the same table. So each snapshot reader is graded by a program it restores. Registers, memory or interrupts restored wrong would leave the table unprinted or printed otherwise.

## On the +2

### Floating Spy again

Floating Spy finds a 128 for itself, and must print the floating bus OK against Ramsoft's measurement of one.

### minfo

Jan Bobrowski's minfo must read the frame, the EI and the interrupt as Víctor Iborra's photograph of it on a grey +2 reads them.

| minfo prints | Value |
| --- | --- |
| Frame time | 70908 |
| EI is prefix | yes |
| INT time | 36 |

### The Timing Test

Patrik Rak's Timing Test times an instruction started at each of 160 T-states and prints how long each took, less the RET that ends it. Iborra photographed all 9 of its tables on a grey +2, and the tier holds every entry to [them](https://github.com/redcode/ZXSpectrum/wiki/Timing-Test):

- a NOP in contended memory;
- the snow-effect NOP, which is timed and not drawn: [snow is not modelled](../limits/spectrum.en.md#the-ula);
- INs from 6 ports;
- a RET at 0xC000.

### ptime

Rak's ptime switches the screen shown with an OUT at a T-state it prints. The tier steps it from the 14361 it starts at down to 14358 and up again. At each of 20 T-states it holds the bar left on the picture's first line, by the screen shown before the OUT, to [Brendan Alford's run](https://worldofspectrum.org/forums/discussion/comment/759591/#Comment_759591).

| T-states | Bar, in pixels |
| --- | --- |
| 14358 | none |
| 14359, 14360 | 16 |
| 14361 to 14368 | 32 |
| 14369 to 14376 | 48 |
| 14377 | 64 |

On this machine the loop does not begin the OUT on the T-state it prints. The IN that ends the loop is placed, by our reading of its code, to bring the OUT's contention to a multiple of 4. It lands where this machine's contention does not, and that contention is graded by the Timing Test's photographs. So the OUT begins up to 3 T-states after the one printed. The bars are read as the screen shows them, as Alford read his.

Alford ran it on a toastrack and found his grey +2 identical. That the tape fetched is the version he ran is an inference, and how he stepped it is not recorded. *Basis:* graded: Alford's run. Why the loop lands where it does is ours.

### The 128K timing tests

Richard and Tim Butler's 128K tests were released as a `.szx` taken at the program's own prompt in 48 BASIC. They run 36 groups of instructions, contended and not, until the interrupt stops them, and hold where it caught them to values stored in the program.

The [redcode wiki](https://github.com/redcode/ZXSpectrum/wiki/ZX-Spectrum-Timing-Tests-128K) records that 3 grey +2s, Alford's, Sevillano's and Iborra's, failed none. 3 toastracks failed the same 5: tests 4, 17, 18, 26 and 33.

- **As a +2.** The tier runs them from the `.szx`, so the `.szx` reader is graded with the machine, and they must fail none.
- **A T-state early.** It runs them again on the +2 made a T-state early, as the wiki has a toastrack running early where a +2 typically runs late. The 34 tests before the program's STOP must fail those 5 and no others, each with the readings Alford's 2 toastracks printed.

The tests tell one timing from the other, and the +2 here keeps the +2's.

### The refusal

A +2 must refuse Weiv's screen switching test for the +2A and +3, as a `.z80` and as a `.szx`. Each says it is a +3's, and the refusal must name that machine. *Basis:* ours, as a refusal is.
