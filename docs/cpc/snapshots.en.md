---
title: Snapshots
description: The CPC's `.sna` snapshot — which versions are read and written, what a snapshot must match to load, the one field written against the format's notes, and what a machine resumed from one keeps.
order: 10
---

A machine writes itself out as a `.sna` snapshot, and another reads it back and carries on. A snapshot is a 256-byte header of every register the CPC has, then a dump of its RAM. It carries no ROMs, only the number of the upper one, so the ROMs are fitted first and the snapshot goes into a machine that is already the right shape. What a snapshot loses is in [the limits](../limits/cpc.en.md#snapshots).

## Versions

| Version | Read | Written |
| --- | --- | --- |
| 1 | yes | yes |
| 2 | the fields it shares with version 1 | no |
| 3 | the fields it shares with version 1 | no |

Version 1 is written because every emulator can read it. The later versions place the shared fields at the same offsets and add their own after them, and none of what they add is read. A file of any version is refused unless its header declares a dump of 64K or 128K.

A snapshot is written only between instructions. The format records a program counter and no way to say the instruction at it is half done, so a machine caught in the middle of one is refused; a host finishes the instruction first.

*Basis:* documented: Kevin Thacker's [Snapshot file format](https://cpctech.cpcwiki.de/docs/snapshot.html). The tests are a round trip of our own: a snapshot loaded into a second machine gives it the registers and the RAM of the first, and two machines restored from one snapshot go on computing the same thing. No test holds a restored machine to the one it was taken from, tick for tick, and no tier loads a snapshot another emulator wrote.

## What a snapshot must match

A snapshot loads only into a machine that can hold it. It is refused, with a sentence saying why, unless:

- it opens with `MV - SNA` and gives version 1, 2 or 3;
- its header declares a dump of 64K or 128K, and the file is long enough to hold it;
- the dump is no larger than the machine's RAM, so a 128K dump will not go into a 64K machine;
- going into a 64K machine, it records the PAL holding 0. A 64K machine has no PAL, so a snapshot that records anything else was taken on a machine of another shape.

The CRTC type is not matched. A machine is built with its type, and a snapshot goes into whichever type that is.

## The sound chip's selected register

One field is written against the format's own notes. Note 17 asks for the sound chip's selected register, at `&5A`, to be 0 to 15, "For CPCEMU compatibility". A chip a program has left unselected, with [an address above 15](sound.en.md#an-address-above-15), has none.

Such a chip is written as the register it last selected plus 16, so that a reader keeping four bits finds that register. Any byte above 15 is read back as a chip unselected. [CPCEC](http://cngsoft.no-ip.org/cpcec.htm) and [Caprice32](https://github.com/ColinPitrat/caprice32) write the whole latched byte there instead.

*Basis:* ours. CPCEC's source says beside its write of that byte: "INDEX can be invalid, it's the emulator's duty to behave accordingly".

## What a snapshot carries

| Thing | In the file | A resumed machine gets |
| --- | --- | --- |
| Z80 registers | all but WZ, Q and EI's hold | them; those three as reset leaves them |
| A halted Z80 | no field; PC is left on the HALT | the HALT again, halting where it was |
| Gate Array | pen, 17 inks, ROM enables, mode | them, the mode taken at once |
| RAM | 64K or 128K, and the PAL's configuration | it |
| Upper ROM | its number, not its bytes | whatever is fitted at that number |
| CRTC registers | all 18, and the one selected | R0 to R15 and the selection, as many bits as the chip keeps |
| 8255 | ports A and B as read, C as written, control | them |
| AY registers | all 16, and the one selected | them |

R16 and R17 are read only, and a file's are not taken.

**What is not carried.** Either no version has room for these or this reader passes them over: the CRTC's counters and its type, R52 and a pending interrupt, the sound chip's generators and where its envelope stands, the cassette reel, and the drive's motor and head. [The limits](../limits/cpc.en.md#snapshots) say what a resumed machine has in place of each.

### At the moment of loading

**A halted processor.** No version can say the processor is halted. A machine caught halted is written with its program counter on the HALT, as CPCEC writes one, and comes back running that HALT again, which halts it where it was.

**The mode.** A change of mode waits for the next HSYNC on a running machine. A machine being restored has no such moment coming, so the snapshot's mode is in force from the first character.
