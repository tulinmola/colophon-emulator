---
title: The tape
description: A Spectrum's tape as a `.tap` or a `.tzx` — when it starts, how its loops and stops play, and each TZX block that is refused, by name and ID.
order: 3
---

A tape plays, in both the formats a Spectrum's came in. The deck plays the edges and the firmware measures the time between them, exactly as it did on hardware: nothing here decodes a byte or hands one over. The machine reads the tape's line on bit 6 of [port 0xFE](index.en.md#port-0xfe).

## The two formats

| Format | Holds | Played to |
| --- | --- | --- |
| `.tap` | bytes, at the ROM's own timings | a Spectrum |
| `.tzx` | the timings themselves, block by block | a Spectrum, or a CPC as a `.cdt` |

**`.tap`.** Bare blocks of bytes, each behind its length in two bytes. It is replayed at the ROM's timings: a pilot of 2168 T-states a pulse, 8063 pulses before a header and 3223 before data; two syncs of 667 and 735; each bit as two pulses, of 855 for a zero and 1710 for a one; a second of silence between blocks. So it carries only what the ROM's loader can read.

![The end of a header's pilot, its two syncs and its first two bytes, as a .tap is played: pulses of 2168, then of 667 and 735, then a 0 bit as two pulses of 855 and a 1 bit as two of 1710](pulses.svg)

**`.tzx`.** What a tape that brought a loader of its own needs, and most commercial releases brought one, for speed and to be hard to copy. The two are told apart by the signature a `.tzx` opens with and a `.tap` has not got.

*Basis:* documented: the [TZX format](https://worldofspectrum.net/TZXformat.html), version 1.20, and World of Spectrum's [Emulator file formats](https://worldofspectrum.org/faq/reference/formats.htm); graded: the ROM's own loader, which takes blocks and a whole program off each machine's tape ([the machine tier](../evidence/machine-tier.en.md)).

## When a tape starts

A Spectrum has no motor line. The tape turns from the moment it starts and the machine cannot stop it, which is why loading was always a race the program had to win. When PLAY is pressed is the host's to say; [the command line](../command-line.en.md) says when it presses it.

A tape begins with the cassette's leader tape in front of the image, as every tape here does: 5.7 seconds of silence, less whatever silence the image kept before its first edge. [The CPC's cassette](../cpc/cassette.en.md) says where the figure comes from.

## The clock

Every timing in a `.tzx`, and each of the ROM's own that a `.tap` is replayed at, is counted in a 48K's T-states, 3500000 a second. A +2's T-states are about one and a third per cent shorter, so each pulse is held for proportionally more of them, rounded down. A +2 loads a tape through its Tape Loader, the menu's first choice, at its own clock. *Basis:* documented: the TZX format; graded: the +2's ROM, which loads a program through the Tape Loader and runs it.

## What a .tzx block does

| ID | Block | Here |
| --- | --- | --- |
| 0x10 | Standard Speed Data Block | played |
| 0x11 | Turbo Speed Data Block | played |
| 0x12 | Pure Tone | played |
| 0x13 | Pulse sequence | played |
| 0x14 | Pure Data Block | played |
| 0x20 | Pause (silence) or 'Stop the Tape' command | played; one asking for none stops a Spectrum |
| 0x24, 0x25 | Loop start, Loop end | played |
| 0x2A | Stop the tape if in 48K mode | stops a machine in 48K mode |
| 0x2B | Set signal level | sets the level |
| 0x21, 0x22 | Group start, Group end | stepped over |
| 0x30 to 0x35 | Text description to Custom info block | stepped over |
| 0x40, 0x5A | Snapshot block, "Glue" block | stepped over |

The names are the TZX format's own. The blocks stepped over only describe a tape, and say nothing to the deck. Every other ID is refused: [below](#asked-for-and-not-given).

## Loops

A loop is played, its blocks as many times as it asks. That is how most images of Speedlock tapes write the leader in front of a block — Match Day, Hyper Sports and Daley Thompson's Decathlon among them. A loop of a single pass is played once, though the format asks for more. *Basis:* documented: the TZX format; graded: the ROM's loader, which takes a block whose leader is a loop.

## Stops and the final edge

**A stop.** A tape can stop before it ends: a multiload marks the point between its parts, and there the reel stops where a real one would have. Playing it again carries on from the next block.

**48K mode.** Block 0x2A stops a machine in 48K mode, read here as a machine that cannot page: a 48K always stops there, and a +2 only once its paging is locked, as 48 BASIC locks it. A +2 in 128 BASIC plays straight past it and loads the whole tape at once, as such a multiload asks of a 128. *Basis:* ours; what the reading rests on: [the limits](../limits/spectrum.en.md#the-tape).

**The final edge.** Where the last pulse before a stop was low, the deck's fall to low would swallow the edge that ends it. So the reader first holds the other level for a millisecond, as a pause begins: a loader timing edges needs that edge for its last bit, and some images of Speedlock 4 tapes run straight from a block into a stop. The end of the tape is met the same way. *Basis:* documented: the TZX format's millisecond "of the opposite level"; graded: the ROM's loader, on a block that ends low before a stop.

## Elements of no length

A pulse of no T-states, or a run of none, is not refused. Rippers leave those in the tails of blocks and distributed tapes carry them, so they are passed over in silence, as they sound: no pulse and no edge. *Basis:* ours.

## Asked for and not given

All of these are refused when the tape goes in, not played wrongly, and a refusal is the whole tape and not one block. The refusal is a sentence that says which.

**Direct Recording (0x15), CSW Recording (0x18).** A waveform recorded sample by sample. *Basis:* missing.

**Generalized Data Block (0x19).** Data built from a table of symbols. *Basis:* missing.

**Jump to block (0x23), Call sequence (0x26), Return from sequence (0x27), Select block (0x28).** Blocks visited out of order by a jump, a call or a menu. *Basis:* missing.

**A block ID the reader does not know.** Its length is unknown with it, so it cannot be stepped over. *Basis:* missing.

**A loop the format forbids or leaves without a meaning.** One inside another, one never closed, one closed without being opened, one asking for no passes at all. *Basis:* ours.

**An image that does not hold together.** A `.tzx` whose blocks run off its end, or whose last byte of data carries more than 8 bits or none; a `.tap` that does not divide into blocks, or holds a block of no bytes. *Basis:* ours.

What each costs: [the limits](../limits/spectrum.en.md#the-tape). They say too what else a tape cannot do here: be recorded, or be played a second time from the command line.
