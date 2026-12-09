---
title: A CPC's limits
description: What the Amstrad CPCs here leave out or approximate, part by part, and what each costs a program.
order: 2
---

What a CPC here leaves out, or does only in part, is set out below by the part it belongs to. An entry reads as [the limits](index.en.md#reading-an-entry) says. Its video has a page of its own: [a CPC's video limits](cpc-video.en.md).

## Memory and timing

**No RAM past 128K.** The PAL decodes bits 2–0 of a banking command, as a 6128's does. Bits 5–3, which address the 64K pages only larger expansions fit, select nothing. A program written for a larger expansion finds a 6128's 128K and no more. *Basis:* missing.

**A bus nothing drives reads `&FF`.** A port no device answers, an enabled ROM with nothing fitted to answer for it, and the byte at an interrupt acknowledge all read `&FF`, by convention. On hardware the bus floats: the Compendium finds the acknowledge byte undetermined (ch. 27.5), and Grim's The Gate Array has a read of the Gate Array's port taken as a command. A program that depends on what the bus holds reads `&FF`. *Basis:* ours.

**The upper ROM enabled and configuration 0 at power-on are conventions.** The silicon must wake with the lower ROM enabled, since the reset vector is fetched through it. The rest is chosen here: the upper ROM enabled, the PAL at configuration 0, and the Gate Array's other registers at 0. The firmware writes the ROM enables and the configuration before anything could observe them, so only a program standing in the firmware's place could tell. *Basis:* ours.

## Sound and the keyboard

**No keyboard clash**, on a CPC as on every machine: [the shared limits](index.en.md#the-parts-every-machine-shares).

**The 8255's control register reads back.** The datasheet makes it write-only and calls a read an illegal condition. Here a read returns the last mode word, `&9B` after reset, which no source gives. *Basis:* ours.

**The 8255 cannot drive VSYNC.** Bit 0 of port B is the CRTC's VSYNC, taken in and never driven. A program that turns the port round to drive the line itself, the FAKE VSYNC of the Compendium (ch. 7.3), reads back its own latch and reaches neither the Gate Array nor the CRTC's pin. Shaker B (3), FAKE VSYNC ON CRTC 2, tries to raise a type 2's VSYNC that way and raises none here. *Basis:* missing.

**Nothing is on the printer port or the expansion port.** Bit 6 of the 8255's port B stands high, as with no printer on the far end, and bit 5 reads low. Bit 5 is low on Kevin Thacker's 8255 PPI and in the two values Shaker D (R) names for the port; Amstrad's own CPC6128 circuit diagram pulls that pin up, and the sheet that would settle it has not been seen. *Basis:* graded: Shaker D (R); Amstrad's diagram disagrees about bit 5.

**The 8255 has mode 0 only.** A control word carries a mode for each of the chip's two groups of ports. Here only mode 0, plain input and output, is built: a word asking for mode 1 or 2 sets the directions it carries, clears the latches, and leaves the ports in mode 0. Kevin Thacker's 8255 PPI observes that no program uses the other two, so nothing known loses by it. *Basis:* missing.

**The levels become voltages by one measurement.** An output's voltage depends on what it drives, and the one published measurement with its loads stated is of an AY-3-8910 into 983Ω, the nearest of them to a CPC's; that column is used. How the three outputs pull on one another through the board, a few tens of millivolts, is left out, and the socket is taken as a listener that draws no current would find it. *Basis:* ours.

**The CPC's speaker is not heard.** Its path filters, amplifies and has a volume control, and none of that is modelled. What a host plays is the stereo socket. *Basis:* missing.

**Where nothing measured the sound chip, it follows the die.** A period of 0 behaves as 1, a period written below the count is reached at the next step, any write to register 13 restarts the envelope and its period count, and reset clears the divider's phase. All of it is what the chip's reconstruction from photographs of its die does, and no published measurement of an AY checks it. *Basis:* documented: deathsoft and lvd's model of the die.

**The sound clock's phase is a guess.** The board's diagrams name the net, SOUND CLOCK (1MHZ), and its rate, and not its phase against the processor's clock. Here it is the character clock. Nothing a program reads depends on it. *Basis:* ours.

**The sound chip has no port B.** Only the AY-3-8910 has that port; the AY-3-8912 these boards fit has port A alone, and port A is all that is built. Bit 7 of register 7, which would turn port B round, is kept and read by nothing. A program on a CPC loses nothing by it. *Basis:* missing.

A snapshot carries none of the sound chip's generators: [Snapshots](#snapshots) has that entry.

## The cassette

**The reel's 50ms is a floor, not a measurement.** No source measures how long a CPC's deck takes to come up to speed or to run down, and the reel is as late rising as falling for want of a measurement of either. Three of Opera Soft's tapes set the figure, in runs made when it was chosen, which no tier repeats. A deck whose reel runs on longer may load tapes this one refuses. *Basis:* ours.

**Every image is given leader tape.** Some cassettes were sold with no leader tape at all, and nothing here can tell which kind an image was taken from. An image of one plays behind 5.7 seconds of silence its cassette never had, less whatever silence the image kept. *Basis:* ours.

**No blank tape after the leader tape, and no silence between blocks.** A duplicated cassette may carry blank tape after its leader tape; none is supplied, nor silence between the firmware's blocks, each a header record and its data record. Between two the firmware stops the motor for a fraction of a millisecond, which the reel's lag absorbs, then waits 2.5 seconds with the tape running. A block whose leader tone does not outlast that wait is lost. *Basis:* ours.

**`battro.cdt` does not load.** Its image leaves 1ms between blocks, and its third block keeps about 15ms too little leader tone to outlast the firmware's wait, less the silence in front of it. It fails there, as the arithmetic says it would on the machine at the tape's nominal speed, in a run no tier repeats. It would load only on a deck running more than 0.6% slow. *Basis:* ours.

**Nothing is recorded.** What the machine writes to tape, bit 5 of the 8255's port C, goes nowhere. A program that saves to cassette runs and nothing is kept. *Basis:* missing.

**A `.cdt` is refused for what a `.tzx` is.** One reader serves both machines, so a CPC's deck refuses the same blocks, loops, unknown block IDs and broken images, each tape whole as it goes in: [a Spectrum's limits](spectrum.en.md#the-tape) list them. A pulse scaled to a CPC's 4MHz is rounded down as a +2's is there. Its entries on a second PLAY and on 48K mode are a Spectrum's alone. *Basis:* missing; ours where that list says so.

## Discs

### The image

**A track holds at most 29 sectors.** That is as many as an image's track header describes. An image listing more is refused, and a format asking for more is reported as a write-protected disc. *Basis:* missing.

**A defective image is refused whole.** Every offset is proved to lie inside the image before it is read. One cut short, claiming no sides or more than 2, or no cylinders or more than 102, with a track that does not begin where it says or a sector running past its track's end, is refused with a sentence saying why. A damaged image another reader would half-load gives no disc here. *Basis:* ours.

**A data field cannot be written where the image recorded none.** A byte lands only inside a sector's recorded data, the only place the image has room for it. Written behind an identity with nothing recorded after it, it is lost. *Basis:* missing.

**A format with no room left is reported as a write-protected disc.** A track that fits neither the room its image gave it nor the room the host left past the image's end is not formatted, and a write-protected disc is the nearest thing the software can show. *Basis:* ours.

**A first sector whose sync began before the index is not modelled.** An image records one by putting that sector's identity mark fewer than 15 bytes after the index. The track then loses every position its image gives and is laid out as a formatter would have laid it, so its sectors pass under the head where a formatter would have put them, not where the disc had them. *Basis:* missing.

### The drive

**Every drive is a 3" drive.** With no disc in, it reports itself write protected, whatever its heads. A 5¼" drive would not, and is not modelled. *Basis:* missing.

**No third or fourth drive.** A board modified to take them is not modelled: units 2 and 3 reach drives A and B again. *Basis:* missing.

**A drive connected has its head at track 0.** A real drive's head stands wherever it was left. *Basis:* ours.

**The disc turns at full speed from the moment the motor starts.** How it comes up to speed is not modelled, and READY is all a controller sees of it. *Basis:* missing.

**READY's three index pulses are a reading.** Amstrad's service manual says the 6128's drive "is normally not ready until 2 revolutions are made after the disk insertion". Counting that as three index pulses, and as holding after MOTOR ON as well, is ours. *Basis:* ours.

**One drive's timing stands behind READY.** Kevin Thacker's drive test on a 6128's own drive counted 1735 to 2564 polls of Sense Drive Status before READY rose. A poll takes 213µs here and no less there, so his longest wait was at least 0.55s, and the second index pulse comes within 0.4s. The whole range fits the third pulse if a poll there took 8 to 10% longer than here. *Basis:* ours.

**Every drive takes the same time to READY.** Run here by hand, in a run no tier repeats, Kevin Thacker's drive test counts 2048 to 2305 polls before READY rises and none before it falls; his 6128's drive counted none before it fell either. The 6128 Plus's drive in his notes rises sooner, so drives differ, and here they do not. *Basis:* ours.

**No drive holds READY after its motor stops.** No measurement shows one that does. A loader that seeks with the motor off is told the drive is not ready, as that 6128's drive would tell it. *Basis:* ours.

**No mechanical stop.** A real head hits a stop past its last cylinder. Here a head steps as far as the medium is wide and finds unformatted tracks there. *Basis:* missing.

### The controller

**Only MFM is recorded.** A disc here holds MFM alone: a command in FM finds no sector, and a Format in FM lays its track out as MFM. A CPC's own discs are all MFM. *Basis:* missing.

**DMA mode is taken as non-DMA mode.** The boards cannot use it. The one difference kept is that EXM stays low. *Basis:* missing.

**The controller answers at once.** The microseconds the chip takes between one command byte and the next RQM, and between the end of execution and the first result byte, are not modelled. A loop that polls the chip runs a little faster than on a CPC. *Basis:* missing.

**No Version command.** This revision of the part does not have it, and a program that sends it is told the command is invalid. *Basis:* missing.

**DTL on a write is ignored.** A write always takes the whole field from the processor. *Basis:* missing.

**Two changes of READY before a program asks are reported one after the other.** Where one unit's READY changes twice before Sense Interrupt Status collects the first, a program reads the first and then the second. A 6128 Plus, in Kevin Thacker's test of it, reported one, carrying the second's state. *Basis:* missing.

**Read ID on a drive that is not ready is not settled.** It answers C, H, R and N as the last command left them. Kevin Thacker's tables show a Zilog chip and a UM8272 giving the cylinder last sought as C and 1 as R, and for the NEC chip only repeat another test's rows. *Basis:* ours.

**Two seeks the same way at once through units 0 and 2 overshoot.** Every step of both moves drive A's head, so two from cylinder 20 to 5 leave it at 0 here. Kevin Thacker's table for an NEC chip shows it at 5, which none of the sources read here explains. *Basis:* missing.

**The Scans' result is an approximation.** The three Scans compare sector by sector, but what they report approximates the datasheet's table, and no test holds Scan Low or Equal or Scan High or Equal. *Basis:* ours.

## Snapshots

**No CRTC counters.** Version 1 cannot carry the CRTC's internal counters. Version 3 has room for them, at `&A9` and `&AB`, and they are not read. A load restarts nothing: C0, C4, C9 and VMA stay as the machine loaded into had them, which is the start of a first frame in a machine just built, as the command line's is. A program caught mid-raster resumes with the beam somewhere else. *Basis:* missing.

**R52 and a pending interrupt are not carried.** Version 1 has no room for the Gate Array's R52 or for an interrupt raised and not yet taken, and what version 3 adds is not read. Both stay as the machine loaded into had them: 0 and none in a machine just built. A Gate Array byte with bit 4 set clears both; no snapshot written here has it. A resumed machine's interrupts fall elsewhere than the original's. *Basis:* missing.

**WZ, Q and the hold after EI, RETN or RETI are not carried.** No field read holds the Z80's WZ and Q, or the hold on interrupts for one instruction that an EI, a RETN or a RETI leaves. A load leaves WZ and Q at 0 and no hold, as reset does. A machine caught just after one of them can take an interrupt one instruction early; an `SCF` or `CCF` first after the load, or a `BIT n,(HL)` before WZ next changes, can set flag bits 5 and 3 otherwise. *Basis:* ours.

**The CRTC type is not read.** Version 3 has room for it. A machine is built with its type, so a snapshot resumes on whichever type the machine was built as, whatever it was taken on. *Basis:* missing.

**None of the sound chip's generators.** The format holds the registers and not where the counters stand, so a machine resumed from a snapshot starts its tones and its noise afresh, as from reset, whatever it held before. An envelope whose shape ends or holds is put where it rests, as one started long before would be, and one that repeats starts its cycle again. *Basis:* ours.

**No cassette reel.** No version has room for the reel, which follows the motor a little late. A machine picked up from a snapshot has its reel at speed if the motor line is high and still if it is low. So a snapshot taken while the reel ran on after the line fell, the moment an Opera Soft loader reads its last bits, comes back with the reel stopped. *Basis:* ours.

**The drive's motor and head are not read.** Version 3 has room for them. They are worth reading the day there is something here that can act on them; until then a resumed machine keeps the motor and the head it had. *Basis:* missing.

**One byte each for the 8255's ports A and B.** The format stores what those two ports read. A latch written to port B as an output is lost, the board driving that port whatever its direction. So is port A's latch while a selected sound chip is read through the port as an output, the byte then being the chip's. *Basis:* ours.
