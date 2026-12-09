---
title: The cassette
description: The CPC's cassette deck — the pins it is wired to, the motor the machine turns, the 50ms the reel follows it by, the 5.7 seconds of leader tape, and the `.cdt` it plays.
order: 8
---

A CPC turns its own tape. The deck is the one a Spectrum has, wired to the pins a CPC brings it to, and the motor is the difference between the two machines: a CPC starts and stops the tape itself, so a program may take as long as it likes between blocks, where a Spectrum has no such line and must keep up with a reel that never waits. What the deck leaves out is in [the limits](../limits/cpc.en.md#the-cassette).

## The pins

All three are the [8255](sound.en.md#the-8255)'s.

| Pin | Carries |
| --- | --- |
| Port B, bit 7 | the level at the play head |
| Port C, bit 4 | the motor |
| Port C, bit 5 | what the machine writes to tape |

A tape is played, not read. What reaches the head are the edges the bytes were recorded as, and a loader measures the time between edges; nothing here decodes a byte or knows what a block is.

Bit 7 of port B reads low with no tape in the deck. A reel stopped in the middle of a pulse stands where it was, and the pin holds what the head holds: a program that stops the motor on a high pulse goes on reading it high.

## The motor

Bit 4 of port C drives the motor only while the upper half of port C is an output. The line runs through a resistor to the base of the motor's transistor and nothing pulls it up, so while the port is an input, which is how the 8255 comes out of reset, the reel stands still.

The line is held, not sampled: the motor is driven for as long as the bit is set, whether or not the processor is looking at the 8255. *Basis:* documented: the circuit diagrams of the CPC464, CPC664 and [CPC6128](https://archive.org/details/Amstrad_CPC6128_Service_Manual_1985_Amstrad_Consumer_Electronics_a) service manuals, and Kevin Thacker's [8255 PPI](https://cpctech.cpcwiki.de/docs/8255cpc.html).

A tape put in is played from rest, whatever the line did before it went in. The 464's deck runs its motor only while a key holds a leaf switch closed as well as the relay, so PLAY pressed under a line already high starts the motor from a standstill. PLAY is taken to be down from the moment the tape goes in. *Basis:* documented: the CPC464 service manual's cassette deck circuit diagram; taking PLAY as down from then is ours.

## The reel

The reel follows the motor line 50ms late, when the line rises and when it falls. A real deck does not start or stop the instant its relay switches. On a 464 the relay switches a motor that drives a flywheel through a belt, and a 664 or a 6128 switches a deck of its owner's through the remote socket. Two things say the reel does not follow at once.

**The firmware's keyboard scan** drops the line twice a frame. It sets the 8255's mode to turn port A round, which clears port C's latches, and puts the motor bit back a few microseconds later. A reel that stopped each time would lose time no real one loses.

**Opera Soft's loaders** stop the motor at the end of a block and read on. Images of Goody, The Last Mission and Livingstone Supongo, sampled from the original cassettes, load only when the reel runs on after the line falls: one of them at 40ms, all three at 50ms.

The lag is counted as drive, not as time since the line last changed. A count rises while the line is high and falls while it is low, between nothing and the whole 50ms; the reel comes up to speed when the count is full and runs down when it is empty. A drop in the middle of a climb costs the climb twice what the drop lasted, so the firmware's drops of a few microseconds never reach the reel.

*Basis:* ours. 50ms is the floor those three tapes set, not a measurement, and [the limits](../limits/cpc.en.md#the-cassette) say what that leaves open.

## The leader tape

A tape begins with the cassette's leader tape. Rewound, a cassette has clear leader tape in front of the head, which carries nothing, and an image begins at its first sound or wherever its maker cut it; many begin at their first edge. So 5.7 seconds of silence is played first, less whatever silence the image kept before its first edge. An image that kept more plays as it is.

The figure is the standards' nominal cassette. [GOST 20492-87](https://files.stroyinf.ru/Data/289/28917.pdf) gives the leader tape as 350±100mm and the [NAB cassette standard](https://www.richardhess.com/tape/history/NAB/NAB_Cassette_Tape_Standard_1976_searchable.pdf) of 1976 as 12 to 15 inches. Of the nominal 350mm, 79mm has already passed the head: the run from the take-up hub round the corner roller, measured on the drawings of [ECMA-34](https://ecma-international.org/wp-content/uploads/ECMA-34_3rd_edition_september_1976.pdf) and, for the one roller the standards leave unplaced, on photographs of opened cassettes. The remaining 271mm at 4.76cm a second is 5.7 seconds.

It matters on a CPC. The firmware starts the motor and waits 2.5 seconds for it to come up to speed before it listens, so a leader tone that opens an image would be gone before anything heard it.

*Basis:* documented: the three standards. Graded: a 464's own firmware finds, checks and runs a program whose image opens on a leader tone of 3000 pulses, about 2 seconds, too short to outlast that wait without the leader tape in front of it ([the machine tier](../evidence/machine-tier.en.md)).

## The formats

The format is the `.cdt`, which is a `.tzx` under another name, so one reader serves both machines and refuses the same blocks. [The Spectrum's tape page](../spectrum/tape.en.md) says what a `.tzx` can ask for and not get. Three things in the format are a CPC's own.

**The clock.** Every timing in a `.tzx` is a 48K Spectrum's T-state, at 3.5MHz, whatever machine the tape was made for. On a CPC each is scaled to the board's 4MHz, by 4/3.5.

**A pause of 0** stops a Spectrum's tape. On a CPC it is no pause at all.

**Block `&2A`**, Stop the tape if in 48K mode, has no effect on a CPC.

*Basis:* documented: Kevin Thacker's [Tape-Image (.CDT) file format](https://cpctech.cpcwiki.de/docs/cdtcpc.html) and the [TZX format](https://worldofspectrum.net/TZXformat.html), version 1.20.

**A `.tap` is refused.** It is bare blocks of bytes replayed at the Spectrum ROM's own timings, which no CPC firmware can read, so it is refused here, not played into a machine that will never make sense of it. The two are told apart by the signature a `.cdt` opens with and a `.tap` has not got.

The firmware's loader is graded on one program, written for the test in the format chapter 8 of [SOFT 968](https://archive.org/details/SOFT968TheAmstrad6128FirmwareManual), the firmware manual, gives. No tier loads an image of a real cassette.
