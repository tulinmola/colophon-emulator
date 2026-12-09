---
title: Discs
description: The CPC's discs — the medium and its two DSK layouts, the drive that turns it, the µPD765A that reads it, and the interface that joins them to the machine.
order: 9
---

A disc is three things here, and each is its own part: the medium, the drive that turns it, and the controller that reads it. What is left out of all three is in [the limits](../limits/cpc.en.md#discs).

## The medium

The medium is a sectored floppy as an IBM System 34 controller finds it: sectors announcing themselves with four identity bytes, C, H, R and N, each followed by a data field that may be shorter, longer or less certain than the identity claims. Protected discs are built out of those disagreements, so none of them is corrected. A medium holds up to 102 cylinders, 2 sides, and 29 sectors a track.

### The two DSK layouts

| Layout | A track has | A sector has |
| --- | --- | --- |
| Original | the one length all tracks share | the one allotment its track gives |
| Extended | a length of its own | the length it truly occupies |

Both are read. The extended layout is what lets an image describe a disc that lies:

- a sector announcing a size it does not hold;
- an identity with nothing recorded behind it;
- a data field that reads differently on each revolution, stored as several readings.

*Basis:* documented: Kevin Thacker's [Disk image file format](https://cpctech.cpcwiki.de/docs/dsk.html) and the [Extended DiSK image definition](https://cpctech.cpcwiki.de/docs/extdsk.html).

**Size code.** N announces 128 << N bytes up to 7, and 32K from 8 on, which is how the chip itself counts. The image definition's older rule that only three bits counted was retracted by its own author, and Arnold's table measured on a chip agrees. *Basis:* documented: Simon Owen's [Further EDSK extensions](https://simonowen.com/misc/extextdsk.txt).

**A track these machines cannot read.** A track recorded at any rate or in any mode but the one these machines read holds nothing a head can find. It keeps its place and its bytes, so an image written back still carries it, padded with zeros to a whole number of the extended layout's 256-byte units when the original layout's one length left it short of one.

### Where the sectors lie

**Offset-Info.** An image that records where its sectors lay, in the Offset-Info block [SAMdisk](https://github.com/simonowen/samdisk) writes, is believed, unless its marks are out of order or past the track's end; that track is laid out as a formatter would have laid it. So is a track whose first sector's sync began before the index, which is in [the limits](../limits/cpc.en.md#discs).

The block's entries are counted and measured as SAMdisk does: one for every cylinder and side, each offset measured to a sector's identity mark. The block's definition gives an entry to each track the image holds and does not say which byte an offset measures to; SAMdisk is its author's own program. *Basis:* documented: SAMdisk's source.

**A sector running past the index.** A sector whose bytes reach past its track's end carries on into the next revolution, as it was written. That is one placed so near the end that its data runs past the index, or a last sector stored with more of the gap behind it than the revolution has room for, which is how SAMdisk reads a last sector, on past the index up to the first sector's identity.

What passes after the index is the same reading as what passed before it, so the field is one reading and passes or fails its check as it did on the disc. *Basis:* documented: SAMdisk's source.

**An image without positions.** Its sectors are laid out where a formatter would have put them, gaps and all, the gaps shortened evenly when the revolution has no room for them. Every byte of a track then has a position, so a controller told to read past a data field finds the check, the gap and the next sector's identity, which is what some protections read past the end to look for. *Basis:* documented: MAME's `build_pc_track_mfm`, for the System 34 layout.

![A track formatted with nine sectors of 512 bytes, &C1 to &C9: a preamble of 146 bytes; each sector 574 from its sync to its data's check, the first eight followed by a gap of 82 and the last by 282 to the index. Below, sector &C1 byte by byte: sync, identity mark, C H R N, check, a gap of 22, sync, data mark, the data, its check and a gap of 82](track.svg)

That is a track as the formatter lays it out, read back byte by byte, numbered and with the format gap of 82 (&52) that AMSDOS's ROM gives its data format.

### Writing and formatting

**Writing and formatting.** A disc is written in place: a data field rewritten, or a track formatted again into the room its image already gives it. A track formatted larger than it was takes fresh room past the image's end, as far as the host said its buffer reaches, and so does a track the image never had, since a format is how every track of a blank disc is made. A track formatted past the image's last cylinder or side makes the disc that much larger. [The command line](../command-line.en.md) gives every disc room to format each track once more.

**Writing an image back.** An image is written in the extended layout, with the sector positions, and reads back as the same disc. A disc is not written at all if it holds a track that layout cannot describe:

- one taking more than 65280 bytes of image, header and all;
- one whose revolution is longer than 65535 bytes;
- one with a sector whose identity mark comes round only after the index.

*Basis:* ours, held by a round trip. Graded: AMSDOS saves a file onto a disc through it ([the machine tier](../evidence/machine-tier.en.md)).

## The drive

The drive owns the motor, the head, the side and the turning. The disc turns at 300 rpm: a revolution is 200ms and 6250 bytes, and a byte passes every 32µs. So a sector is found when its identity comes round and not before.

### Connectors and units

**Connectors A and B.** The interface has two connectors, and a drive on either has one head or two. A machine starts with the drive it came with on A and nothing on B: the 664's or the 6128's own, or the DDI-1's, each a one-headed 3" drive that reaches a disc's other side when the disc is turned over. A host connects a drive to either connector or takes one off. A drive taken off takes its disc with it, and one connected comes with none. *Basis:* documented: the [CPC664](https://archive.org/details/amstrad-cpc-664-service-manual) and [CPC6128](https://archive.org/details/Amstrad_CPC6128_Service_Manual_1985_Amstrad_Consumer_Electronics_a) service manuals and [the DDI-1's](https://cpcrulez.fr/hardware-service_manual-dd1_fd1.htm).

**Units 2 and 3.** The interface leaves the controller's US1 line unconnected, so a program that selects unit 2 or 3 reaches drive A or B again. *Basis:* documented: [SOFT 968](https://archive.org/details/SOFT968TheAmstrad6128FirmwareManual), Amstrad's firmware manual.

**The motor.** The motor port is a latch every connected drive follows, so a drive connected while it is set starts at once. *Basis:* documented: Kevin Thacker's [Floppy disc controller and Floppy disc drives](https://cpctech.cpcwiki.de/docs/fdc.html).

**How many heads.** The cable carries no line saying how many heads a drive has, so a program learns it only by asking for the second side. *Basis:* documented: SOFT 968's pin list for the cable.

### Empty drives and connectors

**No disc in.** Every drive answers as a 3" drive does, whatever its heads: with no disc in, it reports itself write protected. *Basis:* documented: the CPC6128 service manual's interface sheet.

**A connector with nothing on it.** It gives Sense Drive Status nothing but the head and unit asked about, and is never ready. Kevin Thacker's note has such a drive report nothing, and his [drive test](https://github.com/floooh/emu-info/blob/93d132f/tests/cpc/acid/disc/drivetest/drivetest.asm) expects it not ready. SOFT 968 has every signal from a drive "active low" and "terminated by 680Ω resistors to +5v at the controller", so a line with no drive on it is unasserted. The test expects such a drive write protected too, which his note does not bear out and is not followed. *Basis:* documented: his note and SOFT 968.

**A drive taken off while ready.** It is reported not ready, at both of its units, at the controller's next poll, as the datasheet has the chip report any change of READY. *Basis:* ours: nobody is known to have recorded what a CPC says when it happens.

### READY

READY waits for the disc to turn. It rises at the third index pulse after the motor starts or a disc goes in: 400 to 600ms on, as the disc stands, and always 600ms after a disc goes in. It falls the moment the motor stops.

*Basis:* ours: a reading of the CPC6128 service manual. [The limits](../limits/cpc.en.md#the-drive) give the manual's words, the reading, and Kevin Thacker's timing of a 6128's own drive, which rules out the second pulse and fits the third.

## The controller

The controller is the µPD765A, the floppy disc controller (FDC), ticked in microseconds. A command has three phases, command, execution and result, and every byte crosses one data register under the handshake the main status register shows: RQM, DIO, EXM and CB. The operating system polls that handshake, since neither the chip's interrupt nor its DMA request is wired on these boards.

The datasheet gives every timing for an 8MHz clock, and each doubles at the 4MHz these boards give the chip. A check on that is that AMSDOS programs a step rate of 6ms in the datasheet's units and documents it as 12.

*Basis:* documented: the [µPD765A datasheet](https://cpctech.cpcwiki.de/docs/upd765a/necfdc.htm) and the [AMSDOS ROM's listing](https://cpctech.cpcwiki.de/docs/amsdos.asm). Every entry below rests on the datasheet too, held by a test of ours ([the fast tier](../evidence/fast-tier.en.md)), unless it names another basis.

### The commands

Every command of the chip's is implemented:

- Read Data, Read Deleted Data, Write Data, Write Deleted Data
- Read a Track, Read ID, Format a Track
- Scan Equal, Scan Low or Equal, Scan High or Equal
- Seek, and Recalibrate with its limit of 77 steps
- Sense Interrupt Status, Sense Drive Status, Specify

A test holds each command but Scan Low or Equal and Scan High or Equal, which share Scan Equal's path and differ only in the comparison. Graded: AMSDOS catalogues a disc and loads a file through the chip (the machine tier).

### Reading and writing

**Overrun.** The data moves one byte every 32µs, and a processor that has not collected one in time has overrun.

**Checks.** Every field is judged by the bytes that pass. The chip runs its check over the marks, the identity or the data, and the two check bytes, and reads the data mark for itself. So a sector a formatter wrote at one length under an identity announcing another fails its check here as it does on the disc. A command in FM finds nothing on these discs, which are MFM.

**Terminal count.** Terminal count (TC) is wired to the controller's reset on the 664's interface, the 6128's and the DDI-1's, and nothing here resets the controller after power-on, so the machine never raises it. A read that reaches EOT, the last sector it was asked for, therefore steps past it and ends with the end-of-cylinder flag set. That is what every read on a CPC looks like, and what AMSDOS tests for. *Basis:* documented: the service manuals and the AMSDOS listing.

**Read ID with no address mark.** It answers as Kevin Thacker's rows for an NEC chip have it: C and N as the last command left them, the cylinder as H, and 2 as R. The cylinder is the one the chip counts that unit at, which his tests cannot tell from the one last asked for. *Basis:* documented: his [controller tests](https://github.com/floooh/emu-info/tree/93d132f/tests/cpc/acid/disc).

### Drives and seeks

**Sense Drive Status.** Two of the chip's pins carry two inputs each, told apart by whether the chip is in its seek mode. On these boards the pin for a drive's two sides carries its write protect line instead, so Sense Drive Status reports the two together. The board keeps the fault input shut, so it never shows a fault. *Basis:* documented: the interface sheets of the three service manuals.

**READY polling.** The drives are polled for a change of READY between commands, at the datasheet's interval doubled. The chip polls all four units, so a drive's change is reported at both of its units.

**Seek on two units at once.** The controller keeps a count of where the head stands for each of its four units, so units 0 and 2 can disagree about drive A's head. Two seeks at once through both from cylinder 20, to 15 and to 24, leave that head at 19, as Kevin Thacker's table for an NEC chip has it. *Basis:* documented: his controller tests.

## The interface on a CPC

The interface answers where A10 and A7 are both low. With A8 low it is the motor latch, at `&FA7E`. With A8 high it is the controller's two registers: the main status register at `&FB7E` and the data register at `&FB7F`. A write reaches the data register at either address; the motor is bit 0 of the byte written to `&FA7E`.

*Basis:* documented: Mark Rison and Kevin Thacker's [I/O port allocation](https://cpctech.cpcwiki.de/docs/iopord.html), and Kevin Thacker's Floppy disc controller and Floppy disc drives. The second prints the selecting bit as 11 where the first says 10; `&FB7E` has bit 10 low and bit 11 high, which settles it for A10.

The interface is built into the 664 and the 6128. A 464 gets it plugged in as the DDI-1, with the AMSDOS ROM as upper ROM 7, the day a disc or a drive for B is given to it. It has the same two connectors, since the DDI-1's ribbon has a socket for each. Without the interface its ports float.

An access held by the Gate Array's wait line reaches a device once ([port decoding](index.en.md#port-decoding)), which matters here more than anywhere: the controller hands over its next byte on every read.
