---
title: A Spectrum's limits
description: What the ZX Spectrum 48K and +2 here leave out or approximate, part by part, and what each costs a program.
order: 3
---

What a Spectrum here leaves out, or does only in part, is set out below: first what is the ULA's on both machines, then each machine's own, then the tape and snapshots. An entry reads as [the limits](index.en.md#reading-an-entry) says.

## The ULA

**The EAR socket hears nothing the machine itself writes.** On a 48K the EAR and MIC sockets and the speaker share one ULA pin, so a write to bit 4 of port 0xFE changes what bit 6 reads back, by a path that separates an issue 2 board from an issue 3. A +2's ULA has a pin for each, and its path is left out too. Here bit 6 hears the deck alone. Loading is unaffected, but the handful of programs that measure the machine by writing and reading their own bit will not find what they wrote. *Basis:* missing.

**Snow is not modelled.** A program that points the processor's I register into the screen's 16K, 0x4000 to 0x7FFF, makes the ULA misread the screen on hardware, scattering it across the picture; Vectron does it on purpose. Here the screen stays clean. *Basis:* missing.

**The 5C102 is not built apart from the 6C001.** Ferranti's own timing diagram of the 5C102 begins its line sync 4 T-states sooner than the 6C001's, so that on a television its picture would stand a character further right, though a note beside that edge puts the sync where the 6C001 has it. Every 48K here has the 6C001's sync. Nothing a program reads is changed by it. *Basis:* missing.

**A late 48K and an early +2 are not built.** Each model has one timing: the 48K early, the +2 late. A program timed to the T-state on a machine of the other kind finds the contention, the screen and the beam a T-state from where it expects them. *Basis:* missing.

**The picture is drawn half a T-state early against the syncs.** The beam here steps a T-state at a time from the clocks the 6C001's syncs change on, and the chip's picture changes half a T-state after those. Its borders of 22 and a half and 25 and a half T-states are drawn as 22 and 26, so the picture stands one sample left of the chip's. *Basis:* missing.

**The +2's sync and blanking are less sure than the 48K's.** The line's blanking and sync are read off one oscillogram of a Spectrum 128's video, to about a T-state either way. The frame sync is taken to be the 48K's, and how the border divides either side of the picture is libspectrum's; nothing found measures either. Where a +2's picture stands in its raster rests on these. *Basis:* ours.

**Whether an interrupt acknowledge is charged for contention is not known.** It is charged nothing here, and no program can show otherwise: the acknowledge always falls in the frame sync above the picture, where nothing is owed under any rule. *Basis:* ours.

**The colours are chosen, not measured.** The shape of the answer is fixed by the hardware: a +2's ULA drives one line per gun and one more for brightness, a 48K's a luminance and two colour differences. No measurement of what those lines reach was found, so the levels are the ones the field has settled on, 0xD7 and 0xFF. A real reading would replace them, and the colours would shift a little. *Basis:* ours.

**The length of sync a monitor takes for a frame's is chosen.** No measurement of what a television needs was in hand. A sync held for one line's worth of samples is taken to end the frame: longer than a line's own sync, far shorter than the frame's 4 lines. *Basis:* ours.

**The beam never reaches the raster's last 2 lines.** The frame sync has no line pulses inside it, so the monitor steps down once as it begins and returns to the top a line's length later, where the ULA counts 4 lines. The framebuffer's last 2 lines, and the rest of the line the frame sync begins on, are never drawn. They keep what the host put there: black, if the framebuffer began as zeros. *Basis:* ours.

## The 48K

**The pin's levels are one board's.** The pin's four voltages were measured on an Issue 3. An Issue 2's stand a little higher by the same measurement, and Sinclair's service manual draws its speaker hanging off two diodes in place of a diode and a transistor. Neither is modelled, so every 48K sounds as an Issue 3. *Basis:* missing.

**The speaker's voltage is reasoned from the pin's.** The two junctions between the pin and the speaker are taken at the textbook 0.7V each. The little current they let through below that, which the service manual calls barely sufficient to drive the speaker while a SAVE runs, is left out: a SAVE is silent here. *Basis:* ours.

**Every edge is square.** On hardware the capacitors between the pin and the tape sockets slow its fall: with bit 3 set, bit 6 was measured reading high for about 180 to 2800 T-states after bit 4 fell, longer the longer bit 4 had been set, and at once when it rose. Bit 6 turns at 0.7V, just above where that write leaves the pin, and the speaker at twice that, so its tail is shorter, by an amount nothing measures. Here the speaker follows the port at once. *Basis:* missing.

**The tape is not heard.** On hardware the EAR socket reaches the speaker's pin through a resistor and a capacitor, and nothing switches it, so a playing tape reaches the speaker whether or not anything is loading; Sinclair's introduction booklet says one played too loud may be heard there. How loud turns on the recorder's volume and on the ULA's output stage. Here a tape loads in silence. *Basis:* missing.

**What the speaker makes of its voltage is not modelled.** It is a small moving coil, and no measurement of its response was found. A host is given the voltage across it and nothing after. *Basis:* ours.

**No joystick.** A 48K has no joystick socket, and none of the interfaces that gave one a joystick is built here. *Basis:* missing.

**What a 16K reads above its RAM is assumed.** Nothing answers above the RAM that is fitted, and a read there gives 0xFF, the idle bus. No measurement of what a 16K reads there was found; the Sinclair Wiki expects the floating bus. *Basis:* ours.

## The +2

**The keypad and the RS232 socket.** On a real +2 the sound chip's port A carries both. Here nothing is plugged into either, the port reads as empty with every line high, and the ROM finds no keypad. *Basis:* missing.

**The sound chip has no port B.** A +2's chip is the AY-3-8912 a CPC has, and it holds for a +2 as for a CPC: [a CPC's limits](cpc.en.md#sound-and-the-keyboard).

**Where nothing measured the sound chip, it follows the die.** It holds for a +2 as for a CPC, whose chip it is: [a CPC's limits](cpc.en.md#sound-and-the-keyboard).

**The crash after I points at contended memory.** A 128 is reported to crash soon after the I register points at memory the ULA wants, where the snow begins. Here there is neither snow nor crash. *Basis:* missing.

**The paging logic that ignores a read of port 0x7FFD.** One report has some +2s carry it, and no owner confirmed it. Every +2 here pages on a read of the port, and crashes as owners report. *Basis:* missing.

**One length of interrupt.** How long the interrupt is held, as a processor reads it, depends on the processor too: Brendan Alford's +2 read 34 T-states with its own NEC, running early, and 36 with three Zilogs. Here it is always 36. *Basis:* missing.

**The 40057's logic is read from elsewhere.** Ian Worsley's redraw shows the joystick chip's pins and not its logic, so two rules are read from elsewhere: that it answers only an even port, from the manual's two ports; and that it only ever pulls a line low, from the number keys on its half-rows, which still read with it on the bus. *Basis:* ours.

**The 40057's low is taken to win over the sound chip's byte.** On a port the sound chip answers too, both drive the processor's side of the bus, and nothing found measures which wins. *Basis:* ours.

**The sound chip's clock against the frame.** Contention stops the processor's clock and is taken to leave the sound chip's running. Where the chip's clock edges fall against the frame was not found; here they fall on the even T-states. *Basis:* ours.

**Bits 5 and 7 of port 0xFE.** A +2 is taken to read them high, as a 48K does, for want of a source on one. *Basis:* ours.

**The capacitors before the modulator.** Each of the three sources reaches the modulator through a capacitor, which keeps only what changes faster than a few times a second. They are left out, so what a host is given carries a DC the modulator never sees. *Basis:* missing.

**The modulator and the television.** Everything after the modulator's audio input is left out, and none of the sources cited gives the response of either. A host is given the voltage at that input and nothing after. *Basis:* ours.

**The deck's amplifier where nothing clips it.** It rests, by inference, at about 0.6V on the EAR pin, to which the line drifts back in a silence on the tape and when the deck stops, with the hiss and hum it amplifies there. Here a silence, and a tape that stops itself, leave the line low, and a deck stopped by hand holds it where it stood. *Basis:* missing.

**The tape's edges are square.** The deck's amplifier draws them out over some 13 microseconds, by a reading of its datasheet's curve of swing against frequency, and a capacitor across the EAR pin rounds them further. Neither is modelled. *Basis:* missing.

**The tape's level is worked out, not measured.** The datacorder's amplifier clips a recording into a near square at a gain worked out from the values in Amstrad's service manual. The 1.2V on the EAR pin is the limit the amplifier's datasheet gives, 1.5V below a supply taken at 4.8V, through the board's resistors. No measurement of the line was found. *Basis:* ours.

**The EAR pin is taken to draw no current.** Any it draws would lower the tape's share of the mix. *Basis:* ours.

**The MIC pin's levels are a 48K's.** No measurement of the 7K010's pin was found, so bits 4 and 3 move a +2's sound by the voltages measured on a 48K's Issue 3 board. *Basis:* ours.

**The mixing transistor is taken as a straight line.** The few per cent by which it is not, and by which a loud channel lets the others push less, are left out. *Basis:* ours.

**Boards whose mixing resistors differ.** The mix follows Ian Worsley's redraw of the board, and owners report boards that differ from it. One reports the sound chip's resistor to the SOUND socket at 2.2K, unmodified, where the parts list gives 10K; that would bring the socket near the manual's 200mV and its BEEP as loud as PLAY. *Basis:* missing.

**The SOUND socket's capacitors.** Each source reaches the socket through 100nF, which keeps the sources' DC off it, so that a listener finds it resting at nothing, and which, once the listener draws current, weakens the lowest notes, below some 40Hz into 10K. Here the socket carries its DC and rests at 0.99V. *Basis:* missing.

**The SOUND socket is not measured, and the manual's figures are not the board's.** The +2's manual promises "200mV pk-pk at approximately 5kohms impedance" there, and BEEP as loud as all three channels of PLAY. By the board's values the beeper alone swings some five times the 200mV. Scott-Falk Hühn found the tape louder there than the board's values make it. *Basis:* ours.

## The tape

**Blocks a `.tzx` can hold that are refused.** Direct Recording (0x15) and CSW Recording (0x18), a waveform recorded sample by sample; Generalized Data Block (0x19), data built from a table of symbols; Jump to block (0x23), Call sequence (0x26), Return from sequence (0x27) and Select block (0x28), which visit blocks out of order by a jump, a call or a menu. A tape that holds one is refused whole when it goes in, not played wrongly. *Basis:* missing.

**A block ID the reader does not know refuses the tape.** The format gives a block's length nowhere but its own table, so an unknown block cannot be stepped over, and everything behind it would be read as something else. *Basis:* missing.

**A loop the format forbids or leaves without a meaning refuses the tape.** One inside another, one never closed, one closed without being opened, one asking for no passes at all. *Basis:* ours.

**An image that does not hold together is refused.** A `.tzx` whose blocks run off its end, or whose last byte of data claims to carry more than 8 bits, or none. A `.tap` likewise when it does not divide into blocks, or holds a block of no bytes. A tape read past its own bytes is worse than a tape not read. *Basis:* ours.

**Every image is given leader tape.** 5.7 seconds of it, though some cassettes were sold with none. It holds for a Spectrum's tape as for a CPC's: [a CPC's limits](cpc.en.md#the-cassette).

**Nothing records.** What the machine writes to tape goes nowhere, as on the CPC: bit 3 of a write to port 0xFE is the MIC socket, and past the little it moves the sound it goes no further. Nothing a program saves can be loaded back. *Basis:* missing.

**Nothing presses PLAY a second time.** A tape stopped at a multiload's mark carries on from the next block when played again, but nothing here plays it again. From the command line a multiload loads its first part and waits. *Basis:* missing.

**48K mode is a reading.** The format names the machine block 0x2A stops by the machine in one place and by the mode in another. Here it is a machine that cannot page: a 48K, or a +2 whose paging is locked. An unlocked +2 is taken to be in 128K mode whichever ROM it has paged in; the ROMs' own flag for the mode is not what is read. *Basis:* ours.

**A pulse scaled to a +2's clock is rounded down.** Each pulse loses less than one of the machine's T-states, and the loss is not carried to the next. *Basis:* ours.

## Snapshots

**A `.z80` and a `.szx` are read and never written.** A Spectrum writes only its own `.sna`, which keeps the least of the three. *Basis:* missing.

**A `.sna` does not keep where the beam stood.** A machine picked up from one begins its frame again from the top, as one just switched on does: its monitor waiting at the top and its flashing characters at the start of their count. It picks its program up exactly, but it cannot be set running beside the machine it was taken from and expected to keep step. A CPC's snapshot keeps no beam either, though a load there restarts nothing: [a CPC's limits](cpc.en.md#snapshots). *Basis:* documented: the format has no field.

**No format keeps the monitor or FLASH's count.** From a `.z80` or a `.szx` the beam may resume where it stood, but the monitor waits for the next frame's sync and the flashing characters start their count again. *Basis:* documented: the formats have no field.

**No format keeps what the ULA had fetched.** A load places the beam and leaves what the chip had fetched and was drawing from as it was. Up to 2 characters after the load are drawn from the machine as it stood before it, until the fetches catch up. *Basis:* documented: the formats have no field.

**A `.sna` and a `.z80` do not keep bits 4 and 3 of port 0xFE.** The sound rests until the program next writes to the port. *Basis:* documented: the formats have no field.

**A `.sna` keeps one interrupt flip-flop.** Both are set from it. A machine caught after a non-maskable interrupt taken with interrupts enabled, and before its RETN, comes back with interrupts enabled where they were still masked. *Basis:* documented: the format has one bit.

**A 48K `.sna` spends two bytes of the stack.** The program counter goes where a PUSH would put it, so the two bytes below the stack pointer are lost in the snapshot, though not in the machine. A machine whose stack was full when it was caught loses two bytes of whatever lay beneath. *Basis:* documented: the format has no field.

**A `.sna` cannot say the processor is halted.** A machine caught halted is written with its program counter on the HALT, as Fuse writes one, and runs that HALT again, which halts it where it was. *Basis:* documented: the format has no bit.

**A `.sna` and a `.z80` keep neither WZ nor Q.** Both come back as reset leaves them, as WZ does from a `.szx` older than version 1.4 and Q from one older than 1.5. They reach the 2 undocumented flags, WZ after a BIT n,(HL) and Q after an SCF or a CCF, so a program that reads those flags just after the load may find other bits there. *Basis:* documented: the formats have no field.

**A `.sna` and a `.z80` do not keep the hold of an EI, a RETN or a RETI just run, nor a `.z80` a halted processor.** A machine caught just after one of them may take an interrupt at once, where the original held it off for one instruction. A halted machine from a `.z80` runs on from the file's program counter. *Basis:* documented: the formats have no field.

**A 128K `.sna` keeps no register of the sound chip.** A +2 picked up from one has the chip as reset leaves it, silent until the program writes to it again. *Basis:* documented: the format has no field.

**No format keeps how far the sound chip's generators had run.** From a `.z80` or a `.szx` the tones, the noise and the envelope start afresh, the envelope where a shape that ends or holds would rest. *Basis:* documented: the formats have no field.

**A 128K's file resumes in the +2's ROMs.** A Sinclair 128 is not built, so a file taken on one resumes in the +2's revisions of its ROMs, whose routines stand at other addresses. Of 244 128K `.z80` files in a draw from World of Spectrum's archive, 6 reset, having run into what Amstrad changed; all 6 ran on with a 128's ROMs. *Basis:* missing.

**A `.z80` often does not say where the beam stood.** Its first two versions hold no count, and 89 of 297 third-version files in the draw hold one out of range, 79 for no reason found: all begin the frame at the top. Many counts in range record the beam only to about a line. *Basis:* ours.

**WinZ80's files resume a T-state early.** WinZ80 writes the low count of a `.z80`'s beam one higher than World of Spectrum's description of the format has it. Its files resume a T-state early, or at the top when taken on the first T-state of a quarter of the frame. *Basis:* ours.

**A 16384-byte block in a `.z80` is read two ways.** WinZ80 stores a page raw at that length when compressing would not shorten it; at least one other writer leaves a page compressed even so. It is read compressed when it expands to exactly one page and raw when not, so a raw page whose bytes happen to expand to a page is misread. Of 24 such blocks in the draw, 23 read alike either way. *Basis:* ours.

**A first-version `.z80` with a SamRam's ROM switched in is taken.** Bit 4 of its byte 12 says so and changes nothing here: the file runs on in Sinclair's ROM. Of the 271 first-version files in the draw, 16 set the bit, and all 16 ran on, 14 of them picked up inside the ROM. *Basis:* ours.

**Two HALTs in a row in a `.szx`.** The format does not say where a halted processor's program counter stands, and Fuse and JSpeccy write it differently. A file from a writer other than JSpeccy that keeps it past the HALT, caught halted on the first of two HALTs, resumes on the second, a frame short of its wait. Which way Spectaculator, SpecEmu and ZX Miracle write it, no file found shows. *Basis:* ours.

**The `.szx` flag for a late machine is passed over.** Each model has one timing. A 48K's or a 16K's file that says it ran late resumes a T-state off the timing it was taken on; so does a 128K's file that does not say so, and a +2's file may, since the flag does not apply to a +2. *Basis:* missing.

**A `.szx` flag for a DD or FD prefix is restored as EI's hold.** One flag says the last instruction was an EI, or a DD or FD prefix the next byte does not take, or a run of them. Either holds off an interrupt for one instruction. Both come back as EI's hold, and the next byte then runs unprefixed, as it would have. *Basis:* ours.

**A `.szx`'s byte for how long the interrupt is still held is passed over.** Its writers fill it at least three ways: 2 of SpecEmu's 3 files hold the interrupt's length less the count, Fuse's library writes 48 less the count, and ZX Miracle's one file fits neither. Here the beam's T-state says when the interrupt ends, so a file resumes with this machine's length of interrupt, whatever its writer's was. *Basis:* ours.

**An interface paged out runs as the bare machine.** No interface is built. Most of those a `.szx` records page themselves in when the processor reaches addresses of their own — the +D and the Opus Discovery within every interrupt in mode 1, the DivIDE and the DivMMC there too with automatic paging on — and there this machine runs the ROM's code where the original ran the interface's. *Basis:* missing.

**Files that name machines and hardware not built are refused.** A SamRam, a +2A, a +3, a +3e, a Pentagon, a Scorpion, a Didaktik, a Timex, an SE, a 128Ke and an NTSC 48K; a file taken with an interface's ROM or RAM paged in, a ROM of its own, an Interface II cartridge or ULAplus's palette on; a 128K `.sna` that asks for TR-DOS. Each is refused by name, and the machine is left as it was. *Basis:* missing.

**A `.sna` that contradicts itself is refused.** A 48K's that is not 49179 bytes long, or whose stack stands where the program counter cannot have been pushed. A 128K's whose length does not fit the bank it pages, or whose two copies of bank 5 or 2 differ: the format does not say which copy to believe. Such a file does not load at all. *Basis:* ours.

**A `.z80` that contradicts itself is refused.** One with a page that does not expand to exactly 16K, held twice or missing, or a page its machine is not written with: a ROM's, the Multiface's, a 128K's bank on a 48K. WinZ80 takes any page from 2 to 10, and Fuse passes over 1, 2 and 11, so a file they load may not load here. None of the 773 files drawn holds one. *Basis:* ours.

**A `.szx` that contradicts itself is refused.** One that lacks its processor's or its ULA's block, holds a block of registers twice or at the wrong length, or ends inside a block. One with a page missing, held twice, not exactly 16K, or not its machine's. One that says the processor is halted where no HALT stands, or halted and holding off an interrupt at once. So is a major version other than 1. *Basis:* ours.

**A malformed zlib stream refuses a `.szx`.** A compressed page must expand to exactly 16K. A stream that ends early, has bytes after its end, fails its checksum or is malformed in any way Mark Adler's puff names is refused, as is a header naming another method, a larger window or a preset dictionary. A header's window is not held against the distances its copies reach. *Basis:* documented: RFC 1950, RFC 1951 and puff; missing: the window's check.

**An interrupt mode above 2 is refused.** Each format has room for modes no instruction sets, and a file naming one does not load. One `.z80` of the draw names mode 3, with interrupts disabled. *Basis:* ours.

**What a `.z80` and a `.szx` hold beyond the machine is passed over.** In a `.z80`, the settings of the emulator that wrote it. In a `.szx`, the keyboard, the joysticks, a tape and the printer. In either, a sound chip on a 48K, as some interfaces gave one. Nothing of them reaches the machine. *Basis:* missing.
