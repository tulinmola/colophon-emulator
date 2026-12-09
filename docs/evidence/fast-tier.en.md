---
title: The fast tier
description: What `make test` checks in each part of the machines, and the source each check is held against.
order: 1
---

`make test` is hermetic: no network, no firmware, and it runs on every change. It restates nothing a suite from outside already proves. Of the processor it covers only what no such suite can see: the reset contract, the invariants of our own machinery, and the proof that every opcode on every prefix page finishes without outgrowing its micro-program.

Timing is the one place this tier cannot defer. [SingleStepTests](index.en.md#the-conformance-tier) runs the processor with its WAIT pin released throughout and proves nothing about wait states, so what they cost is held here.

Each part of a machine is held against its documentation: a section names the source and lists what is checked. That is what *documented* means in [the names](../names.en.md#what-a-claim-rests-on); a line resting on something else says so.

## The memory map

Held against: the CPC board's own map, its banking as the MMR table of Grim's ["The Gate Array"](https://www.grimware.org/doku.php/documentations/devices/gatearray) gives it.

- The 8 banking configurations.
- The ROM paging.
- The I/O decode.

Each is exercised through the bus by a program running from a fabricated ROM, not by reaching into the machine's fields.

## The 6845

Held against: [the Compendium](https://shaker.logonsystem.eu/ACCC1.11-EN.pdf)'s frame (ch. 6.1.5), on the chip alone.

- The frame is 312 scanlines of 64µs, HSYNC and VSYNC where the registers put them, VMA walking the documented rows.
- The last line is decided while C0 is still 0 or 1, and a register written at C0=1 still reaches that decision at C0=2 (ch. 10.3.1.2, 12.2).
- C9 and C4 run to their own tops, 31 and 127, when R9 or R4 is written beneath them (ch. 10.3.1.1, 12.1).
- R5's adjustment lines bring a C4 that has run past R4 back to 0 (ch. 12.1, 12.2).
- DISPTMG is a latch the equalities throw, not a comparison standing (ch. 6.1.3, 17.1).
- R3l = 0 leaves types 0 and 1 no HSYNC and gives types 2, 3 and 4 one of 16 characters (ch. 14.1).
- Type 2's last line is decided as ch. 12.4.1 decides it, save its rule that R4 and R9 moved before or during the adjustment lines are compared through them ([the frame's end](../cpc/crtc-frame.en.md#where-type-2-reads-a-write-and-an-hsync)).
- The case study of ch. 12.4.2 holds a type 2's C4 and C9 at 0 line after line, by moving R9 through each HSYNC.

**The monitor** is timed from the middle of HSYNC, which is what turns a trimmed pulse into half a character of scroll (ch. 14.4).

## The Gate Array

Held against: the Compendium ch. 27 for the interrupt, and Grim's "The Gate Array" for the pixels.

- R52 loops at 52.
- The acknowledge clears bit 5 of R52.
- On the one count that sets bit 5, an acknowledge arriving in front of the count leaves the bit set, and the next interrupt comes 20 lines on, not 52 (ch. 27.7.1).
- 2 HSYNCs after a VSYNC begins, an interrupt is raised only if bit 5 is set (ch. 27.3.2), on the same line behind the later syncs of types 3 and 4 as behind a type 0.
- An interrupt waits a microsecond after the HSYNC that asked for it (ch. 27.6).
- A byte becomes pixels in each of the 4 modes.

Grim's page states the rule 2 HSYNCs after a VSYNC inverted. The Compendium is the one tested on silicon, and is followed.

### The microsecond an interrupt waits

Ch. 27.6 draws the wait at 4 widths of HSYNC for every type, and every row is transcribed, in microseconds from the character where C0 meets R2.

| R3l | Types 0 and 1 | Type 2 | Types 3 and 4 |
| --- | --- | --- | --- |
| 14 | 15 | 15 | 16 |
| 8 | 9 | 9 | 10 |
| 1 | 2 | 2 | 3 |
| 0 | no interrupt | 17 | 18 |

Types 3 and 4 come a microsecond after the others at every width, less the quarter of one the same test pins.

## The video path

Held against: the place the syncs put the picture, a character further left on types 3 and 4 (ch. 27.6.1, 15.1).

- A screen of pixels goes through the whole machine and lands as 640 by 200, exactly where the syncs put it, on each of the 5 types.

## Instruction durations

Held against: two tables of measured durations, made independently of each other and of us: Kevin Thacker's ["Timings"](https://cpctech.cpcwiki.de/docs/instrtim.html) and the Compendium ch. 26.

- 84 instructions take the microseconds the tables give them.
- The tables differ on one row, POP IX, where the Compendium's 4µs is followed over Thacker's 5.
- OUT (C),r reaches the 6845 on its 3rd microsecond, its 4th on types 3 and 4, and OUTI on its 5th on every type (ch. 4.4.4).
- An interrupt costs 5µs where an RST #38 from code costs 4: the Compendium's own comparison (ch. 27.4), and both halves agree.
- The Gate Array hears the acknowledge on the second quarter of a microsecond. *Basis:* graded: [Shaker](shaker-groups.en.md#module-b) B (R), not the chapter.

No duration can say where inside its run an instruction's write lands, and every trick that moves a register on the character it is read at depends on those 2 OUTs. The race for bit 5 of R52 is run on that quarter.

## The tape reader and the deck

Held against: the [TZX specification, v1.20](https://worldofspectrum.net/TZXformat.html), transcribed in the test, not worked out from the code that plays the pulses.

- The pilot is 8063 pulses before a header and 3223 before data.
- The 2 syncs, the 2 bit lengths, and the second of silence between blocks.
- The cassette's leader tape, 5.7 seconds by GOST 20492-87 as the test restates it ([the cassette](../cpc/cassette.en.md)), is played first, less whatever silence the image kept, and not at all where the image kept more.
- Loops play as the specification's own words say.
- Of the 3 loop images [libspectrum](https://sourceforge.net/p/fuse-emulator/libspectrum/ci/master/tree/test/) keeps for bugs its own reader once had, the 2 it plays play to their end here too. The third, a loop's end with no start, is refused where libspectrum steps over it.

**The deck** is graded apart, on pulses written out by hand, so what is proved there is the timing alone.

**The CPC's wiring** is graded too:

- The motor line turns the reel and stops it 50ms late.
- A shorter drop delays the reel without stopping it.
- A pulse arriving at bit 7 of port B is held for the longer count a 4MHz board owes it.

## The contention of the ULA

Held against: the tables the Sinclair Wiki publishes, [Contended memory](https://sinclair.wiki.zxnet.co.uk/wiki/Contended_memory) and [Contended I/O](https://sinclair.wiki.zxnet.co.uk/wiki/Contended%20I/O).

- The delay owed at each T-state of a Spectrum's frame.
- The length of instructions whose operands lie in the screen's memory, which fixes which of an instruction's T-states are charged.

It is a walk, not a handful of positions: 27 shapes of instruction, one for every place a cycle can fall, each of the 4 rows an I/O access is charged by, a conditional taken and not taken, and the internal T-states these ULAs charge for, which hold the IR pair and not an address the instruction chose.

Each is begun at every T-state of the first line to carry picture, a line in the middle, the last, and the border either side: 23,004 durations, every one worked out from the published rule and none asked of the chip being graded.

Durations cannot tell whether a hold comes before the T-state it is charged to or after: the instruction ends on the same T-state either way. Where that shows, in a read of a port the ULA slows, it is settled by reads worked out by hand from the same rule, and by [Floating Spy](spectrum-programs.en.md#floating-spy).

## The interrupt

Held against: libspectrum's [`timings.c`](https://sourceforge.net/p/fuse-emulator/libspectrum/ci/master/tree/timings.c) for the 32 T-states a Spectrum's interrupt is held, and Sean Young's [The Undocumented Z80 Documented](https://raw.githubusercontent.com/floooh/emu-info/master/z80/z80-documented.pdf) for an acceptance.

The interrupt is graded as the machine delivers it, not as the processor takes it.

- What an acceptance costs in each mode: 13 T-states in mode 1, 19 in mode 2.
- Where it sends the processor.
- What it pushes, and what it leaves in R, IFF1 and IFF2.
- The window, walked T-state by T-state with instructions of 2 lengths, so the last that catches a frame's interrupt and the first that misses it are both pinned.
- A halted processor is woken by it, and a repeating instruction is interrupted between its iterations and pushed at its own address.

## The disc

The disc is graded in 3 parts: the medium, the drive and the controller.

**The medium** must lay a track out where a formatter would, answer every position on it, and read back as the same disc after being written out. Its CRCs were checked against a CRC-16 computed outside this code.

**The drive** raises READY at the third index pulse after its motor comes on, our reading of the service manual's 2 revolutions, which Kevin Thacker's [drive test](https://github.com/floooh/emu-info/blob/93d132f/tests/cpc/acid/disc/drivetest/drivetest.asm) on a 6128 fits and the second pulse does not; it drops the moment the motor stops, as that test found.

### The controller

Held against: NEC's [datasheet](https://cpctech.cpcwiki.de/docs/upd765a/necfdc.htm) for the µPD765. A loop plays the processor through the chip's own handshake, one microsecond of disc at a time.

- A byte crosses every 32µs, and one taken late is an overrun.
- A sector is found only when its identity comes round.
- A read without terminal count runs into the end of the cylinder.
- The flags for a sector that is not there and a track with nothing on it.
- A seek steps at the specified rate and leaves its interrupt.
- Polling reports a change of READY, at both units a drive answers when US1 is left unconnected.

Held against: [Kevin Thacker's tests](https://github.com/floooh/emu-info/tree/93d132f/tests/cpc/acid/disc) and their results from real machines.

- **Sense Drive Status.** Write protect and two side are set together, on a protected disc or with none in. A unit with no drive shows nothing.
- **Two seeks at once**, in opposite directions through the 2 units of one drive, are held to his table for an NEC chip. Each reports its own cylinder, the shorter seek's first, and the head stands where the table's Read ID finds it.
- **Read ID with no address mark** is held to his rows for the same chip: the cylinder in H, 2 in R, and C and N as they were.
- **A read that does not find its sector** hands back the identity it was asked for, as his read test has it.

What the datasheet leaves open was settled by the [AMSDOS ROM's own listing](https://cpctech.cpcwiki.de/docs/amsdos.asm): a read is one sector with EOT set to R, and success is an abnormal end carrying EN. Its absences are in [the limits](../limits/cpc.en.md#the-controller).

## The command line

Held against: the command line's own binary, run as a user runs it, on firmware the test writes. What each CRTC type answers is the Compendium's (ch. 21).

- `--crtc-type` outside 0 to 4 is refused, and on a Spectrum any type, even 0.
- A CPC given no type is built as a type 0.
- Each of the 5 types reaches the machine, named as a program names its CRTC: by what the chip answers on its read port and its status port.
- Types 3 and 4 answer alike, and are told apart by the colour a write to the Gate Array shows half a byte sooner on a type 3.
- A snapshot given to `run` goes into the type named, as that half byte shows. The answers it carries, still in memory after the run, show its program picked up, not begun again.
- A +2 is built from its 2 ROM images, the second paged in where the first asks for it, and its 128K snapshot picked up by `run` resumes in that ROM.
- Each cursor escape `--type` takes, with a Spectrum's DELETE and BREAK, is typed at a program that records every key it sees, which must find that key down and no other: a Spectrum's with CAPS SHIFT, a CPC's on their own.

## The other tests

`make test` runs 11 more tests.

| Test | Held against |
| --- | --- |
| `ppi_test` | the 8255's directions and latches, as `src/ppi.h` reads OKI's MSM82C55A-2 datasheet |
| `ay38910_test` | GI's data manual, Kevin Thacker's ACID tests, the die's model clock by clock |
| `keyboard_test` | the matrix alone; ours |
| `ula_test` | the published frame numbers of each ULA, none derived from the code |
| `spectrum_test` | the board's decode, the keyboard, the raster's layout and the Sinclair Wiki's contention at positions picked by hand; on the +2, the paging and its lock, the odd banks' contention, the sound chip's ports and clock, the joysticks, and the levels of BEEP and PLAY |
| `spectrum_snapshot_test` | a round trip run side by side; `.z80` and `.szx` files built from their formats' descriptions |
| `cpc_snapshot_test` | a round trip of every field; two machines restored from one file compute alike |
| `inflate_test` | streams zlib 1.3 made, checked under puff; malformed ones refused |
| `png_test` | the tests' own reader; its CRC to the published check value |
| `wav_test` | the canonical 44-byte PCM header, field by field |
| `resampler_test` | what the filter passes, what folds back, where it puts a step: flat within 0.01dB to 15kHz, and nothing folding back below 20kHz within 80dB at 48kHz |

These are what *documented* rests on where a machine page gives it for one of these parts, as [sound and the keyboard](../cpc/sound.en.md) and [a Spectrum's snapshots](../spectrum/snapshots.en.md) do.

## The lists of sources

Held against: the `.c` files on disk. The build's lists of sources are written by hand, and `sources-agree` fails `make test` where a file is in one and not the other, so a new file cannot be formatted, linted and built into nothing.

## The object files of the core

Held against: one question, put to each of them. Does it hold a variable that is not constant?

- Such a variable would belong to every machine in the process at once, and might be written by one while another read it. The tier fails a build that has one.
- The question is put only to the tier's ordinary build. Given other flags a compiler may put writable data of its own into those files, as it does under the sanitizers, so [the sanitized tier](index.en.md#the-sanitized-tier) does not ask.

## These pages

Held against: the rules a reader pays for, and the headers.

- No paragraph runs past 120 words and no page past 5,000.
- Every link finds its page and its heading, every picture is there and has words to stand for it, and no two sibling pages claim one place.
- Every C example on a page is compiled against the headers and never run, so a signature cannot change and leave a page showing the old one.

It cannot see whether a sentence is true. That is what review is for.

## What the tier cannot see

- **Four durations on a CPC.** The test of [instruction durations](#instruction-durations) leaves untimed DJNZ not taken, RET cc taken, CALL cc taken and CALL. A plain RET is timed only as a pair with an RST #38, in the interrupt's comparison.
- **Where inside a microsecond an instruction ends**, which only Shaker grades ([the limits](../limits/index.en.md#the-evidence)).
