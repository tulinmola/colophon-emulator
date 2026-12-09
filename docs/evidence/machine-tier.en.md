---
title: The machine tier
description: What the real firmware is asked to do on each of the 5 machines, and why its answer is evidence.
order: 2
---

This tier boots the real thing. `make test-firmware` fetches the firmware and Shaker's disc, runs each of the 5 machines from reset, and reads the screen back as text.

None of it is judged by us. The firmware is the judge, and it was written by people who had the hardware: Amstrad, Locomotive Software and Sinclair. What this tier holds is *graded* in the sense of [the names](../names.en.md#what-a-claim-rests-on), by the firmware.

## How the screen is read

- **By the ROM's own letters.** Each glyph is looked up in the character table the ROM itself carries: a CPC's at &3800, a Spectrum's at 0x3D00 of the 48K ROM, which a +2 carries as its second. A test that recognised letters by our own table would only prove we agree with ourselves.
- **Twice, on a Spectrum.** Its screen, and the +2's menu as well, is read once out of the display file and once out of the framebuffer the beam painted. So the serialiser and the sync separator are in the path that is checked, and not only the memory beneath them.

## The prompt and the sum

Each machine is run from reset and its screen must say what its makers wrote.

| Machine | The screen must read | Typed at it |
| --- | --- | --- |
| CPC 464 | `Amstrad 64K Microcomputer`, `(v1)`, `BASIC 1.0`, `Ready` | `RUN"`, for [the tape](#through-the-cassette-manager) |
| CPC 664 | `Amstrad 64K Microcomputer`, `(v2)`, `BASIC 1.1`, `Ready` | nothing |
| CPC 6128 | `Amstrad 128K Microcomputer`, `(v3)`, `BASIC 1.1`, `Ready` | `PRINT 2+2` |
| 48K | `© 1982 Sinclair Research Ltd` | `PRINT 2+2` |
| +2 | its menu of 4 items | `print 2+2`, in 128 BASIC |

To `PRINT 2+2` BASIC must answer `4`. That one line is the strictest test here. The key matrix, the 8255's direction flipping, the sound chip, the scan 50 times a second and the interrupt that drives it must all be right at once, and the firmware judges all of it.

The 6128 is typed at further:

- Every character its keyboard claims to have must type as itself. The firmware's own key table is the judge.
- `BORDER 26` and `BORDER 0` must reach the Gate Array as the hardware colours 11 and 20.
- The ROM must choose its table of 6845 values by the 50Hz or 60Hz link the 8255 reports: R4 = 38 and R7 = 30 at 50Hz, R4 = 31, R5 = 6 and R7 = 27 at 60Hz.

## The menu and the joysticks

A +2 is typed at as its owner would type.

- Its menu is read: Tape Loader, 128 BASIC, Calculator, 48 BASIC.
- 128 BASIC is chosen with the cursor and the sum spelt out letter by letter.
- 48 BASIC is chosen. It must lock the paging and show its own copyright line, `© 1982 Amstrad`.
- A joystick's switches are held in each of the +2's 2 sockets: left, right, down, up and fire in turn. In both BASICs the ROM's own scan of the keyboard must type the number keys the +2's manual says they read as, `6789012345`.

## The tape

A tape is judged the same way, and more sharply.

### Through LD-BYTES

The deck plays a block and the Spectrum's own `LD-BYTES` reads it. That routine measures the time between edges on the EAR line and has no other way of knowing what it has been handed. It returns with the carry set only if every bit arrived and the checksum agreed. So the 16 bytes that turn up in memory were put there by Sinclair's arithmetic and not by ours.

It must take 3 blocks whole:

- A plain block, as a `.tap` holds one.
- A block whose leader is a loop of short tones.
- A block that runs with no pause into a stop on a low pulse. Only the reader's finishing millisecond supplies its last edge.

The last 2 are wrapped the way images of protected tapes wrap theirs.

A whole program is then loaded the way a person loads one: typed for on a 48K, and chosen from the menu's Tape Loader on a +2, whose tape plays at its own clock. It must run and print `TAPE OK` for itself.

With a tape in the +2's datacorder and the Tape Loader reading it, the sound must turn over with the lead-in: a wave every 2 of its pilot pulses, 4394 of the +2's T-states. That is the "clear, steady high pitched note" its manual says the television gives.

### Through the cassette manager

A CPC's tape is judged by its own firmware.

- A program is written in the format chapter 8 of [SOFT 968](https://archive.org/details/SOFT968TheAmstrad6128FirmwareManual) gives for the cassette manager's records.
- Its leader tone is 2 seconds, too short to outlast the 464's 2.5 seconds of waiting for its motor, and the image has nothing in front of it.
- The 464 has to find it behind the cassette's leader tape, check every CRC and run it.

What prints `TAPE OK` is Locomotive's code, not ours.

## Sound

Sound is held to what the firmware plays.

| Typed | Machine | Must measure | Which is |
| --- | --- | --- | --- |
| `SOUND 1,142` | 6128 | 1,136µs to each half of channel A's wave | 440.14Hz, the manual's international A |
| `BEEP 1,0` | 48K | 13,372 T-states to a cycle of the speaker | middle C within a twentieth of a percent |
| `BEEP 1,0` | +2, 48 BASIC | 13,372 T-states to a cycle of its MIC pin | 265.25Hz, a little sharp |
| `PLAY "c"` | +2, 128 BASIC | 13,568 T-states to a wave of channel A | the 128's note table's middle C |

- **The 6128's A.** 142 is the tone period its user manual gives for international A. The firmware writes it, and the board's 1MHz and the chip's division by 16 make the rest. No recording of a real CPC was found to set it against.
- **The 48K's C.** 13,372 is what the ROM's own loop comes to when its instructions are counted out at their documented timings. A contended write may stretch a cycle, but never shorten one.
- **The +2's two.** In 48 BASIC it runs the 48K's loop at its own faster clock, hence the sharp note. `PLAY` goes through the sound chip, at the period the 128's note table gives middle C.

## The disc through AMSDOS

The 6128 is given a disc: Shaker's, written by somebody else's tool.

- **`CAT`.** The names and sizes AMSDOS prints are set against what a reader written in the test finds in the same bytes. That reader knows nothing of floppies or controllers, and walks the image's own directory.
- **A load.** A file is loaded through the controller, the ROM and BASIC and compared byte for byte with that reader's copy of it. Two routes to the same 27,004 bytes, only one of them through the chip.
- **A run.** `RUN"SHAKE27A` must leave the machine in mode 2 with its program counter inside the module.
- **A save.** A program saved through the ROM must turn up in the directory the test's reader walks, and in the ROM's own `CAT`.
- **No disc.** The ROM must find the drive not ready and say so.

## What it cannot see

- **Shaker's menu.** The module draws it in the ROM's own characters, but mode 2 halves their width on the screen. This tier can tell whose code is running without being able to read a word of it. [The Shaker tier](shaker.en.md) reads it in mode 2.
- **The 464 and the 664 at the keyboard.** The 664 is booted and read, and nothing is typed at it. The 464 is typed only the `RUN"` that loads its tape. The sum is typed on the 6128, the 48K and the +2.
- **A real CPC's sound.** The 6128's 440.14Hz is the manual's period and the board's arithmetic, not a measurement of a machine.
