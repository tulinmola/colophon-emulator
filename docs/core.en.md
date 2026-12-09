---
title: The core
description: The interface a host builds on — the tick, the pin masks, the buffers it must hand over, and the two things the core refuses to do.
order: 7
---

The core is a machine, not an application. It has no `main`, it never asks the operating system for anything, and it cannot print. What it offers a host is a step function and a set of plain structures, and everything else — files, windows, the sound card, time — belongs to whoever is calling.

Two rules produce all of that, and they are worth stating before anything else.

**The core allocates nothing.** Every buffer it uses is handed to it: the RAM, the ROM images, the framebuffer, the disc images and the tape. It holds them by pointer and never copies them, so they must outlive the machine and must not move.

Three of those loans need a word more.

- **The tape is a function.** The deck asks the host for the next pulse and reads no image itself. The reader behind that function, and its bytes, are the host's to keep alive for as long as the machine runs.
- **A Spectrum's reader may hold a question.** It is a function the reader calls as the tape reaches the block that stops only in 48K mode, with a pointer to the machine the question is about. Both must stay good for as long as the tape can still come to that block.
- **The 6845 driven directly wants room.** The chip keeps a copy of itself as it stood before each of its last 2 line ends, so that a write arriving on its clock can take an ending back. A host lends it the room for those 2 copies and tells it which writes land on its clock, as `crtc.h` says. A chip given no room never takes an ending back, which is no type's behaviour.

A machine assembled here holds those 2 copies inside itself and points the chip at them on every step. So a copy of a whole machine keeps its own, and the line ends they hold go with it. A CPC's copy also points its disc controller at its own drives before the controller next runs or takes a byte, and never reaches the original's.

The core keeps nothing of its own that changes, either. What a machine writes lies in its own structure or in a buffer its host handed it, and what the core keeps for itself is constant. Two machines in one process therefore share nothing that changes but what their host gave to both. Two that were given nothing in common but what the core only reads, as it does a ROM image, may each be run on a thread of its own.

**The core does no I/O.** Nothing in `src/` opens a file or writes to a stream. That is what lets the same C run behind a command line and inside a browser without either host inheriting the other's assumptions.

## The tick

```c
uint64_t pins = cpc_tick(&cpc);
```

One call advances the machine by one T-state. The processor runs every time; the chips run on the character clock, which is every fourth. The return value is the bus after the machine has answered.

The processor is not a controller. `z80_tick` takes the current pins and returns the new ones, and the wiring around it decides what those pins mean. That is why the processor's file names a CPC only in comments that justify a choice, and why a CPC's 4T alignment comes from the Gate Array holding WAIT and not from a processor that knows where it is.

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
bool writing_memory = (pins & (Z80_MREQ | Z80_WR)) == (Z80_MREQ | Z80_WR);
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

A CPC's last argument is which of the five CRTC types the machine is built with, 0 to 4. Only type 0 behaves wholly as itself. The others follow their number in every case [the five CRTCs](cpc/crtc-types.en.md) does not mark missing, and are a type 0 in everything else. A number above 4 is neither refused nor corrected: it builds a chip that is none of the 5, part one type's and part another's.

A Spectrum wants its model, one ROM and has no links at all:

```c
spectrum_t spectrum;
spectrum_init(&spectrum, SPECTRUM_48K, ram, ram_size, rom);
spectrum_connect_monitor(&spectrum, framebuffer);
```

On a CPC the RAM's size is the machine's identity as far as the board is concerned: 64K means no PAL is fitted and banking commands die on the empty socket, 128K makes it a 6128. An upper ROM socket left empty resolves to ROM 0 when something selects it, as it does on the hardware.

A 48K Spectrum's is read the same way: 16K of RAM makes a 16K and 48K a 48K, and the firmware works out which it has by writing to the top of the address space and reading back. A +2 takes 128K, eight banks of 16K, and a ROM of 32K, its two ROMs end to end.

The framebuffer is the machine's own raster in colour codes — the whole beam path, not the picture — and its size is the machine's to say. Left unplugged, either machine runs on and draws into the void, as it would with the cable out.

A CPC's links are the ones soldered on its board: the refresh rate, which decides which of two tables in the firmware the machine programs the 6845 from, and the manufacturer, which software reads and cannot change. A Spectrum has none to read.

## Reading and writing a machine

Every field of every chip is public. This is deliberate and not an oversight: there is no encapsulation to work around anywhere in the core, which is the property [observation](observation.en.md) is built on.

A few functions exist anyway, because each encodes something a host would otherwise have to know for itself:

`cpc_peek` and `cpc_poke` resolve through the same mapping the processor's own memory cycles use, so a peek under an enabled ROM sees the ROM and a poke lands in the RAM beneath it.

`cpc_video_address` applies the board's rewiring of the 6845's address lines to the pins the chip put out on its last character clock. That rewiring is what scatters a character row across eight blocks 2K apart. The function takes the machine and not the chip: by the time a caller holds the pins, the chip's counters have moved past the values that went out on the wires, and a function reading the counters would name an address the machine never fetched from.

`z80_reading_operand` says whether the memory read on the bus takes one of the instruction's bytes after its opcode or a byte of data, which the pins cannot: both drive MREQ and RD without M1. A host watching what a program reads asks it, and keeps an instruction's operands out.

Three functions give a machine's sound, each in tenths of a millivolt.

| Function | On | Gives |
| --- | --- | --- |
| `cpc_sound_socket` | a CPC | the stereo socket, left and right |
| `spectrum_sound` | a 48K | the voltage across the loudspeaker |
| `spectrum_sound` | a +2 | the modulator's audio input, for the television |
| `spectrum_sound_socket` | a +2 | the SOUND socket |

The functions are the machines' and not the chips'. A sound chip gives levels from 0 to 15, as its pins are switched, and what a level is worth in volts depends on what the pin drives, which is the board's. What each function makes of them, and what it leaves out, is on [a CPC's sound](cpc/sound.en.md), [the 48K](spectrum/48k.en.md) and [the +2](spectrum/plus2.en.md). A 48K has no SOUND socket, and `spectrum_sound_socket` gives nothing for one.

A host that sets the registers behind the memory map from outside — restoring a snapshot, say — owes the machine a `cpc_remap` afterwards, and so does one that sets which of the disc interface's connectors have a drive.

## What is a chip and what is a machine

A chip module knows nothing about any machine. No chip's code names one and no chip depends on one: `ppi.c`, `ay38910.c`, `keyboard.c`, `monitor.c`, `upd765.c`, `drive.c` and `floppy.c` do not contain the word, and `crtc.c` has it only inside quotations from its source and in the paths of pages under `docs/cpc/`.

Nor does a chip hold a machine's data. The key matrix is a grid of switches and nothing more. How many lines a machine wires to it, which key sits where, and what is printed on the keycap all live with the machine whose keyboard it is; the chip declares only how much room to reserve for them.

A comment may name a machine to justify a decision, and three in `z80.c` do: why the processor implements the NMOS parity bug, why it leaves the general case of interrupt mode 0 alone, and why its acknowledge samples WAIT where it does. That is a comment explaining a choice, and not code making one.

Each machine's wiring gets a file of its own, the only one that knows what its chips are soldered into: its memory map, its I/O decode, and whatever else its board did. A CPC's file also holds the video address wiring and the motor line that runs from a port of its own to the drives, which a Spectrum has not. It holds the clock that divides between the chips, which a +2's file holds as well.

The monitor is not even that. It is a cathode ray tube, and a tube takes composite sync from anything that emits it.

Nor is the disc. The controller is the µPD765 the Spectrum +3 also used, the drive answers the Shugart lines any such controller reads, and the medium is the shape any of them finds. All three would go into a second machine as they are, so long as its board wires the controller as the CPCs' interfaces do: no interrupt, no DMA request, the two-side input fed from write protect, and the fault input shut.

That is no longer a claim. A ZX Spectrum was built beside the CPC out of the same processor, the same monitor and the same key matrix, none of which changed to accommodate it; what it needed of its own was one chip and one file of wiring. Whatever comes third should cost about the same.

## What this interface promises

It is young, and it is shaped by the hosts built on it: the command line in this repository, and every project that carries the same C beside a bridge of its own, the [player](https://github.com/tulinmola/colophon-player) among them, which compiles it to WebAssembly. It will change as the machine grows, and no version of it has been declared stable.

A host that needs to reach into a structure from another language should generate what it needs from these headers rather than write it down. The player does exactly that: the field offsets its panels read are produced by a generator at build time, so renaming a field breaks a build instead of leaving a table quietly reporting a number that is no longer true.
