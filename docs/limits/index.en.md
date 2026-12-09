---
title: The limits
description: What the machines leave out or approximate, one entry to a limit, and what each costs a program that depends on it.
order: 2
---

A part that quietly does nothing is worse than a part that is missing: the missing part is a question, and the quiet one is an answer that happens to be wrong. These pages collect what each machine leaves out or approximates, for a reader who is not going to open the headers.

An entry leaves these pages the day it stops being true.

## Where they are

- [A CPC's video limits](cpc-video.en.md): the 6845, the Gate Array, the monitor and the CRTC types.
- [A CPC's limits](cpc.en.md): memory and timing, sound and the keyboard, the cassette, discs and snapshots.
- [A Spectrum's limits](spectrum.en.md): the ULA, the 48K, the +2, the tape and snapshots.
- This page: the parts every machine shares, and the evidence.

## Reading an entry

Each limit is one entry. Its bold words say what is left out or approximated. The rest says what the hardware does, what happens here, and what a program that depends on it will see.

*Basis:* says which kind of limit it is, in the words [the names](../names.en.md#what-a-claim-rests-on) defines. Most entries carry one of two. **Missing** is something a source describes and nothing here builds. **Ours** is a reading of our own where the sources are silent or disagree, which nothing from outside checks. An entry that says graded, documented or photographed names what does check its reading, and the limit is what that check leaves out.

## The parts every machine shares

**Interrupt mode 0 is built for one case.** Mode 0 executes whatever a device puts on the data bus at the acknowledge. Nothing on these machines drives the bus there, so the processor reads `0xFF`, an `RST 0x38` as in mode 1, and only that case is built. A machine with a device that answers the acknowledge would need the rest. *Basis:* missing.

**No keyboard clash.** On hardware, three keys held at the corners of a rectangle in the matrix conjure the fourth, because the switches are a grid of wires with nothing to stop a current going the long way round. Here every key reads alone, on a CPC and on a Spectrum. Kevin Thacker's Reading the keyboard and Joysticks states the rule exactly for a CPC, and nothing run here yet would notice its absence. *Basis:* missing.

**The monitor has no flywheel.** Every sync edge retraces, so a frame that outruns the tube clamps at the bottom of the screen where a real monitor would lose vertical hold and roll. *Basis:* missing.

## The evidence

**Where inside a microsecond an instruction ends is graded by 2 Shaker groups alone.** The fast tier's durations on a CPC are whole microseconds. Whether an interrupt landing in an instruction's last microsecond is taken before it or after it rests on Shaker B (R) and D (I), and no test of ours holds it. *Basis:* graded: Shaker B (R), D (I).

**The photograph surveys are repeated by no tier.** 1,858 of Shakerland's photographs were set beside the machine's pages by eye, in surveys. The record keeps an ungraded group's standing and its count of pages, not its pages: a picture that changes moves no line, and whether it still matches its photograph is for a human to look at again. *Basis:* photographed.

**Most Shaker groups are recorded and not graded.** They state their verdict in a picture or a legend. On a type 0 under Shaker 2.7, 11 of the 65 groups run print lines that can be scored. The tier passing means that no line of a record moved, not that the machine is right. *Basis:* what such a group bears on is documented, photographed or ours, and never graded.

**The demo's records grade nothing.** The type 0 record of Batman Forever was accepted by eye, against a capture on a real CPC and CPCEC's run. The type 1 record has been compared with nothing, and types 2, 3 and 4 have no record. A wrong frame that does not move passes. *Basis:* photographed for type 0; ours for type 1.
