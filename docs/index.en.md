---
title: The emulator
description: The instrument — old machines built a chip at a time in C, stepped one clock at a time, and readable from outside without disturbing them.
---

A colophon is an argument, and an argument is worth no more than the instrument that made it. This is the instrument: old machines built one chip at a time, in C, with nothing beneath them but a compiler. An Amstrad CPC came first and is the fullest; a ZX Spectrum stands beside it; the shape is meant to take more.

They are machines before they are programs. The processor is not asked to run an instruction and report back: it is ticked once a clock cycle and drives its pins, and the wiring around it decides what those pins mean.

On one board a 6845 counts out the frame a character at a time, and a Gate Array turns bytes into colour, holds the processor off the memory three cycles in four, and raises the interrupt 300 times a second. On the other a single Ferranti array does all of it at once. A monitor is handed one composite sync wire and tells a line's retrace from a frame's by how long the sync is held, as a tube does. No chip knows which machine it is in; one file for each machine knows what they are soldered into.

That shape is not a matter of taste. A machine assembled from parts that each answer to their own datasheet can be graded part by part against those datasheets. A machine whose every value is a plain structure can be read while it runs by something that was never built into it. Together they are the difference between an emulator that looks right and one that can be used as evidence.

## The pages

- [The machines](machine.en.md): the five that are built, the parts they share, and what each reads and writes.
- [The limits](limits/index.en.md): what is missing or approximated, and what that costs a program.
- [The Amstrad CPC](cpc/index.en.md): its board, video, the Gate Array, the five CRTC types, sound, the cassette, discs and snapshots.
- [The ZX Spectrum](spectrum/index.en.md): its ULA, the 48K, the +2, the tape and snapshots.
- [The evidence](evidence/index.en.md): the tiers of tests, what each proves, and what each cannot see.
- [The command line](command-line.en.md): booting a machine, typing at it, and carrying away a picture, its sound or a snapshot.
- [The core](core.en.md): the interface a host builds on.
- [Observation](observation.en.md): how a debugger attaches to a machine that had nothing added to it.
- [The names](names.en.md): what R3, C4, type 3, "graded" and "ours" mean on every page.

## Where it stands

Each machine boots its own firmware to its own prompt and answers what is typed at it.

![A CPC 6128's screen after boot: the Amstrad 128K Microcomputer banner, the copyright lines, BASIC 1.1 and Ready over a cursor, in yellow on blue](cpc/ready@2x.png)

![A 48K Spectrum's screen after boot: © 1982 Sinclair Research Ltd at the foot of a grey screen](spectrum/sinclair.png)

| | The CPCs | The 48K | The +2 |
| --- | --- | --- | --- |
| Video | a 6845 and a Gate Array | its ULA | its ULA |
| Sound | AY-3-8912 | speaker | AY-3-8912 and beeper |
| Tape | loads | loads | loads |
| Disc | a µPD765A | none | none |
| Snapshot | resumes | resumes | resumes |

A CPC's sound is its stereo socket's; a 48K's is its speaker's; a +2's is the feed to its television, or its SOUND socket. Each Spectrum contends for its memory as its ULA did and loads a tape through its firmware's own loader, in both the formats a Spectrum's tapes came in.

[The limits](limits/index.en.md) is the other half of this table. It says, among the rest, that a 48K loads its tape in silence, that four of the five CRTC types are type 0 with 13 differences only partly built, and what each Spectrum still lacks.

The [player](https://github.com/tulinmola/colophon-player) carries these machines into a page and sets a debugger beside them: the processor, the memory, the screen, the drive and the track under its head, each on a panel of its own, and a few seconds of the recent past to step back through. That is where the games are played, and it is why the machine is built to be read while it runs.
