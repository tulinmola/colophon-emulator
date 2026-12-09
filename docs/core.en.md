---
title: The core
description: The interface a host builds on — the tick, the pin masks, the buffers it must hand over, and the two things the core refuses to do.
order: 4
---

The core is a machine, not an application. It has no `main`, it never asks the operating system for anything, and it cannot print. What it offers a host is a step function and a set of plain structures, and everything else — files, windows, the sound card, time — belongs to whoever is calling.

Two rules produce all of that, and they are worth stating before anything else.

**The core allocates nothing.** Every buffer it uses is handed to it: the RAM, the ROM images, the framebuffer, the disc images and the tape. It holds them by pointer and never copies them, so they must outlive the machine and must not move. The tape adds a function to that list — the deck asks the host for the next pulse rather than reading an image itself — and the reader behind it, and its bytes, are the host's to keep alive for as long as the machine runs. A Spectrum's reader may also hold a question of the host's, a function it calls as the tape reaches the block that stops only in 48K mode, and a pointer to the machine the question is about, and both must stay good for as long as the tape can still come to that block. A host driving the display chip directly lends it two chips' worth of room as well, for the last two line ends a write could still cancel, and tells it which writes land on its clock, as `crtc.h` says. A machine assembled here holds those rooms inside itself and points the chip at them on every step, so that a copy of a whole machine keeps rooms of its own, and the line ends they hold go with it. A CPC's copy points its disc controller at its own drives before the controller next runs or takes a byte, so that a copy reaches its own drives and never the original's.

The core keeps nothing of its own that changes, either. What a machine writes lies in its own structure or in a buffer its host handed it, and what the core keeps for itself is constant. Two machines in one process therefore share nothing that changes but what their host gave to both. Two that were given nothing in common but what the core only reads, as it does a ROM image, may each be run on a thread of its own.

**The core does no I/O.** Nothing in `src/` opens a file or writes to a stream. That is what lets the same C run behind a command line and inside a browser without either host inheriting the other's assumptions.

## The tick

```c
uint64_t pins = cpc_tick(&cpc);
```

One call advances the machine by one T-state. The processor runs every time; the chips run on the character clock, which is every fourth. The return value is the bus after the machine has answered.

The processor is not a controller. `z80_tick` takes the current pins and returns the new ones, and the wiring around it decides what those pins mean — which is why the same CPU file names the CPC only in comments justifying a choice, and why the machine's 4T alignment is produced by the Gate Array holding a wait line rather than by the processor knowing anything about a CPC.

A machine stopped mid-instruction has a program counter that belongs to no instruction anyone can name, so anything that wants an instruction boundary asks for one:

```c
cpc_finish_instruction(&cpc);
```

A snapshot has nowhere to record a half-executed instruction, so anything about to take one owes the machine that call first.

## Pin masks

A bus is a 64-bit mask. Address lines sit at the bottom, the data lanes above them, and the control pins above those. **A set bit means the pin is asserted, not that a wire is high** — most of these are active-low on silicon, and the mask models assertion so that reading the code does not require holding the inversion in your head.

Pins are touched through the accessors and never by their bit positions:

```c
uint16_t address = z80_address(pins);
uint8_t data = z80_data(pins);
if ((pins & (Z80_MREQ | Z80_WR)) == (Z80_MREQ | Z80_WR)) { … }
```

The 6845 has its own mask with its own accessors — `crtc_ma`, `crtc_ra`, `crtc_data` — sharing the data lanes with the processor's so that a byte crossing between them needs no shifting.

The names are the datasheets'. A pin, a register or a counter that has a page in the primary documentation carries the name that page gives it: `Z80_MREQ`, `wz`, the CRTC's `c0`, `c4` and `c9` as the Compendium asks emulator authors to call them. Where we deviate — an active level, a prime mark spelled as a trailing underscore — the deviation is declared where the thing is defined.

## Building a machine

Each machine is built by its own name, and what it asks for is what its board asked for. A CPC wants two ROM images and the links soldered on it:

```c
cpc_t cpc;
cpc_init(&cpc, ram, ram_size, lower_rom, 0);
cpc_set_upper_rom(&cpc, 0, basic_rom);
cpc_connect_monitor(&cpc, framebuffer);
cpc_set_links(&cpc, true, CPC_MANUFACTURER_AMSTRAD);
```

A CPC's last argument is which of the five CRTCs the machine is built with. Only type 0 behaves as itself. What a program can read of the chip follows the number given, and so does each of the other exceptions the video section of [the machine page](machine.en.md) sets out; in everything else the chip is a type 0 whatever it is built as.

A Spectrum wants its model, one ROM and has no links at all:

```c
spectrum_t spectrum;
spectrum_init(&spectrum, SPECTRUM_48K, ram, ram_size, rom);
spectrum_connect_monitor(&spectrum, framebuffer);
```

On a CPC the RAM's size is the machine's identity as far as the board is concerned: 64K means no PAL is fitted and banking commands die on the empty socket, 128K makes it a 6128. An upper ROM socket left empty resolves to ROM 0 when something selects it, as it does on the hardware.

A 48K Spectrum's is read the same way: sixteen kilobytes makes a 16K and forty-eight a 48K, and the firmware works out which it has by writing to the top of the address space and reading back. A +2 takes 128K, eight banks of 16K, and a ROM of 32K, its two ROMs end to end.

The framebuffer is the machine's own raster in colour codes — the whole beam path, not the picture — and its size is the machine's to say. Left unplugged, either machine runs on and draws into the void, as it would with the cable out.

A CPC's links are the ones soldered on its board: the refresh rate, which decides which of two tables in the firmware the machine programs the 6845 from, and the manufacturer, which software reads and cannot change. A Spectrum has none to read.

## Reading and writing a machine

Every field of every chip is public. This is deliberate and not an oversight: there is no encapsulation to work around anywhere in the core, which is the property [observation](observation.en.md) is built on.

A few functions exist anyway, because each encodes something a host would otherwise have to know for itself:

`cpc_peek` and `cpc_poke` resolve through the same mapping the processor's own memory cycles use, so a peek under an enabled ROM sees the ROM and a poke lands in the RAM beneath it.

`cpc_video_address` applies the board's rewiring of the 6845's address lines — which is what scatters a character row across eight blocks two kilobytes apart — to the pins the chip put out on its last character clock. It takes the machine and not the chip, and that is not an accident: by the time a caller holds the pins, the chip's counters have already moved past the values that went out on the wires, so a function reading the counters would name an address the machine never fetched from.

`z80_reading_operand` says whether the memory read on the bus takes one of the instruction's bytes after its opcode or a byte of data, which the pins cannot: both drive MREQ and RD without M1. A host watching what a program reads asks it, and keeps an instruction's operands out.

`cpc_sound_socket` turns the sound chip's three levels into voltages, by a measurement of one output into about a CPC's load, applies the board's resistors to them and gives the stereo socket's two sides in tenths of a millivolt. The chip's outputs are levels from 0 to 15, as its pins are switched; what a level comes to in volts depends on what the pin drives, and that is the board's.

`spectrum_sound` does the same for a Spectrum, wherever its board sends the sound to be heard, in tenths of a millivolt. On a 48K that is the loudspeaker: the ULA keeps the last write's bits 4 and 3 as it was given them, and the function turns them into the voltage across the speaker, by a measurement of the ULA's pin less the textbook drop of the two silicon junctions between it and the speaker. A +2 has no loudspeaker, and its sound goes to the television: the function gives the voltage at the modulator's audio input, where the sound chip's channels, by way of the transistor that sums them, are mixed with the ULA's MIC and EAR pins through the board's resistors.

`spectrum_sound_socket` gives a +2's SOUND socket, the one its manual sends a monitor's sound to, in the same tenths of a millivolt and into no current, as `cpc_sound_socket` gives a CPC's: the television's three sources again, joined there through equal resistors, the tape's line among them before the board divides it for the EAR pin. A 48K has no such socket, and gives nothing.

A host that sets the registers behind the memory map from outside — restoring a snapshot, say — owes the machine a `cpc_remap` afterwards, and so does one that sets which of the disc interface's connectors have a drive.

## What is a chip and what is a machine

A chip module knows nothing about any machine. No chip's code names one and no chip depends on one: `ppi.c`, `ay38910.c`, `keyboard.c`, `monitor.c`, `upd765.c`, `drive.c` and `floppy.c` do not contain the word, and `crtc.c` has it only inside quotations from its source. Nor does a chip hold a machine's data. The key matrix is a grid of switches and nothing more — how many lines a machine wires to it, which key sits where, and what is printed on the keycap all live with the machine whose keyboard it is, and the chip declares only how much room to reserve for them. A comment may name a machine to justify a decision, and three in `z80.c` do — why the processor implements the NMOS parity bug, why it leaves the general case of interrupt mode 0 alone, and why its acknowledge samples WAIT where it does — but that is the comment explaining a choice, not the code making one.

Each machine's wiring gets a file of its own, and that file is the only one that knows what its chips are soldered into: its memory map, its I/O decode, and whatever else its board did — a CPC's file also holds the video address wiring and the motor line running from a port of its own to the drives, which a Spectrum has not, and the clock that divides between the chips, which a +2's file holds as well. The monitor is not even that — it is a cathode ray tube, and a tube will take composite sync from anything that emits it. Nor is the disc: the controller is the µPD765 the Spectrum +3 also used, the drive answers the Shugart lines any such controller reads, and the medium is the shape any of them finds, so all three would go into a second machine as they are, so long as its board wires the controller as the CPCs' interfaces do: no interrupt, no DMA request, the two-side input fed from write protect, and the fault input shut.

That is no longer a claim. A ZX Spectrum was built beside the CPC out of the same processor, the same monitor and the same key matrix, none of which changed to accommodate it; what it needed of its own was one chip and one file of wiring. Whatever comes third should cost about the same.

## What this interface promises

It is young, and it is shaped by the hosts built on it: the command line in this repository, and every project that carries the same C beside a bridge of its own, the [player](https://github.com/tulinmola/colophon-player) among them, which compiles it to WebAssembly. It will change as the machine grows, and no version of it has been declared stable.

A host that needs to reach into a structure from another language should generate what it needs from these headers rather than write it down. The player does exactly that: the field offsets its panels read are produced by a generator at build time, so renaming a field breaks a build instead of leaving a table quietly reporting a number that is no longer true.
