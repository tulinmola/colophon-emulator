---
title: The evidence
description: The tiers of tests behind the machines — what judges each, what each needs, and what each cannot see.
order: 5
---

An emulator that looks right and an emulator that is right are different things, and the difference surfaces years later, in the one game nobody tried. So every claim here has a check behind it.

Wherever possible the check comes from outside, written by someone who did not know what we believe. A test written from our own understanding agrees with our own mistakes. The checks that matter are the ones that can disagree.

A claim on a machine page rests on one of [five words](../names.en.md#what-a-claim-rests-on). These pages stand behind three of them:

- **graded**: a program or a corpus from outside holds it, in one of the tiers below.
- **documented**: a test of ours in [the fast tier](fast-tier.en.md), transcribed from a named source, holds it.
- **photographed**: it was compared by eye with [photographs of a real machine](shaker.en.md#the-photographs), and no tier repeats the comparison.

## The tiers

The tiers are separated by what they answer and what they cost. The fast tier is hermetic and runs on every change; the others fetch what they need on first use.

| Tier | `make` target | Judged by | Needs |
| --- | --- | --- | --- |
| fast | `test` | ours, from named sources | nothing |
| sanitized | `test-sanitized` | the sanitizers | nothing |
| machine | `test-firmware` | the firmware | the firmware; Shaker's disc, 190 KB |
| test programs | `test-spectrum-programs` | real Spectrums, measured and photographed | the firmware; 14 files of 11 programs, 40 KB |
| Shaker | `test-shaker` | Longshot's real CPCs | the firmware; a disc of 190 KB a version |
| software | `test-demos` | nobody: it keeps a record | the firmware; the demo's disc, 838 KB |
| figures | `test-figures` | nobody: it keeps the pictures | the firmware |
| conformance | `test-single-step` | SingleStepTests | a corpus of 1.3 GB |
| acceptance | `test-exerciser` | CRCs from real hardware | two programs, 9 KB each |

The firmware is 7 images, 160 KB in all, fetched by `make roms` and pinned by hash. `make test-all` runs every tier, Shaker against all 10 of its records and the demo against both of its.

Four tiers have pages of their own: [the fast tier](fast-tier.en.md), [the machine tier](machine-tier.en.md), [the Spectrum's test programs](spectrum-programs.en.md) and [the Shaker tier](shaker.en.md), with a page for what [single groups of Shaker](shaker-groups.en.md) show. The other five follow.

## The sanitized tier

`make test-sanitized` is the fast tier again, compiled under the address and undefined-behaviour sanitizers. It is hermetic too, and slow enough to be its own target.

It exists for one class of fault the other tiers cannot see: a read that strays outside the bytes it was given. Tape images, disc images, snapshots and the firmware all arrive from outside. Without a sanitizer a read past the end of an image returns a number like any other. The checks that keep a truncated or hostile image inside its own buffer are held here.

**What it cannot see.** Whether the core's object files hold a variable that is not constant. Under the sanitizers the compiler puts writable data of its own into those files, so that question is put only to the fast tier's ordinary build ([the core's object files](fast-tier.en.md#the-object-files-of-the-core)).

## The conformance tier

`make test-single-step` runs [SingleStepTests](https://github.com/SingleStepTests/z80) against the processor.

- 1,604 files, one per opcode across every prefix page.
- 1,000 randomised cases in each: 1,604,000 in all.
- Every case fixes the processor and memory before and after, and the state of the bus after each clock cycle. That is what earns its 1.3 GB: it tests timing, not only results.
- The corpus is pinned to a commit, so "passes the complete suite" names something exact.

Today every instruction the Z80 knows passes it, per cycle. The first run downloads the corpus, which takes a few minutes.

We did not write it, and it has already caught a real error. We had concluded that an undocumented behaviour under the `DD CB` prefix did not exist, and 168 files said otherwise.

The tier grades one thing the corpus does not mark: which reads take an instruction's own operands. A case's memory holds the instruction's bytes from its program counter on, among the bytes it reads and writes as data, so the fewest bytes any case of a file holds there are the instruction that file tests. Each must be fetched once and in order, by an opcode fetch or by a read the processor calls an operand, and no other read may be called one.

**What it cannot see.** Wait states: the corpus runs the processor with its WAIT pin released throughout, so it proves nothing about them. They are held by the fast tier, in [instruction durations](fast-tier.en.md#instruction-durations) and [the ULA's contention](fast-tier.en.md#the-contention-of-the-ula). Nor can it see a program: it tests each instruction alone, from a clean state.

## The acceptance tier

`make test-exerciser` runs [Frank Cringle's Z80 instruction set exerciser](https://github.com/agn453/ZEXALL), from 1994, in both its forms:

- **ZEXDOC** checks the documented flags.
- **ZEXALL** checks all 8 bits of the flags, the undocumented 2 included.

It sweeps each instruction across long runs of operands and flags and checks the result against a CRC recorded from real hardware. Its method is independent of the corpus, and it is a program: millions of instructions in sequence, each inheriting whatever the last one left behind. That is the failure the corpus cannot see, and the one that decides whether real software runs.

It is slow: hours of 4MHz machine time, minutes of ours. So it runs by the group, 12 unless told otherwise. Running all 67 is a deliberate act: `EXERCISER_GROUPS=0`.

**What it cannot see.** Timing, interrupts and I/O. It proves that the arithmetic survives a long run of itself, and nothing else.

## The software tier

A demo breaks on anything less than exact. It is the only kind of test written by people trying to make the hardware do something beautiful, not something correct. `make test-demos` fetches [Batman Forever](https://www.pouet.net/prod.php?which=56761), Batman Group's demo of 2011, which reprograms the 6845 line by line, splits its frames and blanks its screen between parts.

- The disc is started from the second drive, as its image requires.
- It is played to the end: 34,000 frames, 11 minutes of machine time.
- Every frame is taken where the monitor begins a new one, the only moment the picture is whole, give or take a character.
- 2 frames a second are kept, 1,360 in all, each as a hash of the entire raster, sync and blanking included, and set against a record.
- A frame that moves is also written out as a picture, so the first thing a reader sees is what changed and not a number.

A frame read between 2 retraces holds the top of one frame above the rest of the one before, and anything redrawing the whole screen each frame looks broken when it is not.

### What the record is worth

The record grades nothing, and says so at its head. Its worth is the comparison made when it was accepted:

- every part of the demo beside a capture of the same demo running on a real CPC, part by part, and frame by frame where the two looked least alike;
- the whole 11 minutes beside [CPCEC](http://cngsoft.no-ip.org/cpcec.htm)'s run of it, at 2 samples a second.

That comparison is the evidence; the record is kept so that the next change has to answer for moving it.

The disc is named and hashed in the record, because a different release of the same demo is a record of its own and not a machine that has moved. The capture it was accepted against is one such release, and differs in its greetings.

It catches what acid tests cannot: the rule that blanks a screen while a part loads is worth one line of Shaker and 11 minutes of this.

### The type 1 record

A second record holds the demo played on a machine built as a type 1: `make test-demos CRTC=1`. It is worth less on purpose: no capture of the demo on a real type 1 has been set beside it, which it says at its own head. It keeps the frames of a run nobody has judged, so that work on the type 1's rules has something to move.

By hash none of its 1,360 frames is the type 0 record's. The two chips bring the machine up to the demo at a different phase, besides drawing by rules of their own.

Types 2, 3 and 4 have no record: `make test-demos` on one of them plays the whole demo and then fails, finding nothing to set it against.

**What it cannot see.** Whether the machine is right. A record that has not moved says only that nothing the demo draws has changed since a human last looked. The 2 records cannot be compared frame for frame.

## The figures

Every picture on these pages was taken by [the command line](../command-line.en.md) from the machine it shows, and every diagram drawn by `tools/diagrams.c` from the part it shows, run. `make figures` makes them all again and writes them beside their pages.

`make test-figures` makes them again somewhere else and holds each to the copy beside its page, byte for byte. A change that moves what a machine draws or does fails it, and the pictures are then looked at and made again.

**What it cannot see.** Whether a picture is right. It says only that the page shows what the machine draws today.
