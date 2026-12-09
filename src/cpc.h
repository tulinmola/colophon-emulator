/*
 * cpc.h — the Amstrad CPC, wired.
 *
 * This is the machine file: the one place that knows the chips are soldered
 * into a CPC. It owns the memory map, the I/O decode, the board's video
 * address wiring and the clock that divides between the chips; the chips it
 * wires know nothing about it.
 *
 * Bit 0 of the 8255's port B is the CRTC's VSYNC, taken in and never driven:
 * a program that turns the port round to drive the line itself, the FAKE
 * VSYNC of Compendium ch. 7.3, reads back its own latch and reaches neither
 * the Gate Array nor the CRTC's pin.
 *
 * Sources:
 * - "The Gate Array" (Grim),
 *   https://www.grimware.org/doku.php/documentations/devices/gatearray — the
 *   &7Fxx command dispatch the wiring routes by, and the eight MMR banking
 *   configurations.
 * - "Amstrad CPC Ram Paging" (Kevin Thacker's cpctech),
 *   https://cpctech.cpcwiki.de/docs/rampage.html — the 6128's PAL decodes
 *   only MMR bits 2-0.
 * - "I/O port allocation" (Mark Rison & Kevin Thacker),
 *   https://cpctech.cpcwiki.de/docs/iopord.html — devices decode single
 *   address bits, so one I/O access can reach several devices at once.
 * - "Expansion ROM Selection" (Kevin Thacker's cpctech),
 *   https://cpctech.cpcwiki.de/docs/exprom.html — the &DFxx ROM number
 *   latch; selecting an absent ROM resolves to ROM 0.
 * - "The CRTC" (Grim),
 *   https://www.grimware.org/doku.php/documentations/devices/crtc — the
 *   board's wiring of the CRTC bus: A14 low selects the chip, RS is A8 and
 *   R/W is A9, giving the four ports &BC00-&BF00.
 * - "Screen memory addressess" (Kevin Thacker's cpctech),
 *   https://cpctech.cpcwiki.de/docs/scraddr.html — the board's rewiring of
 *   the CRTC's address lines on their way to RAM, which is what scatters a
 *   character row across eight blocks two kilobytes apart.
 * - "8255 PPI" (Kevin Thacker's cpctech),
 *   https://cpctech.cpcwiki.de/docs/8255cpc.html — what each port is wired
 *   to here: the PSG's bus on A, VSYNC, the board's links and the cassette's
 *   play head on B, and the PSG's function lines, the keyboard line, the
 *   cassette motor and the write line on C.
 * - "Reading the keyboard and Joysticks" (Kevin Thacker's cpctech),
 *   https://cpctech.cpcwiki.de/docs/keyboard.html — the matrix table: which
 *   line and bit each key sits on, the UK legends printed on them, and the
 *   two joystick lines.
 * - "Floppy disc controller and Floppy disc drives" (Kevin Thacker's
 *   cpctech), https://cpctech.cpcwiki.de/docs/fdc.html — the disc
 *   interface's decode: A10 and A7 low select it, A8 and A0 then choose
 *   between the drive motor and the controller's two registers; the motor
 *   port drives every drive at once from bit 0; INT left unconnected. It
 *   says the same of "the signals for DMA transfer", /DACK, DRQ and TC, of
 *   which Amstrad's drawings bear out DRQ alone. It prints the selecting
 *   bit as 11 where "I/O port allocation" says 10; &FB7E has bit 10 low and
 *   bit 11 high, which settles it.
 * - The CPC664 and CPC6128 service manuals and the DDI-1's (Amstrad, 1984
 *   and 1985), https://archive.org/details/amstrad-cpc-664-service-manual,
 *   https://archive.org/details/Amstrad_CPC6128_Service_Manual_1985_Amstrad_Consumer_Electronics_a
 *   and https://cpcrulez.fr/hardware-service_manual-dd1_fd1.htm — the same
 *   interface circuit in all three, on which /DACK is held high, and the
 *   controller's TC is wired to its RESET, the pair drawn low in operation,
 *   so terminal count rises only with a reset. Nothing here resets the
 *   controller after power-on, so the pin is never raised. US1 ends
 *   unconnected on all three and both drive selects are made from US0; the
 *   DDI-1's ribbon is drawn with a socket for drive A and one for B. The
 *   specifications on the 664's last leaf and the DDI-1's p. 2 both say
 *   "The system is designed to control a maximum of 2 drives", and that
 *   either side of a disc is reached "depending on which way round the disc
 *   is inserted": a drive that reads the other side once the disc is turned
 *   over. The drive board drawn in the 664's, and under the same drawing
 *   number in the 6128's, labels its side line "SIDE 1 SELECT (NOT USED)".
 *   The DDI-1's specification calls its own drive "the first drive
 *   (DDI-1)" and says "The
 *   DDI-1 is supplied complete with plug-on interface controller and
 *   cable", so a 464 given the interface has a drive on A.
 * - SOFT 968, Amstrad's firmware manual for the CPCs,
 *   https://archive.org/details/SOFT968TheAmstrad6128FirmwareManual —
 *   Appendix XII, section I, "Disc Interface", which covers the DDI-1, the
 *   664 and the 6128 alike: "Only two disc drives are supported, since the
 *   US1 line from the µPD765A is ignored. This results in the two disc
 *   drives being accessed as drives 0 (zero) and 1 (one) and again as
 *   drives 2 and 3." The same section: "Signals originating in the drives
 *   are terminated by 680Ω resistors to +5v at the controller", and of the
 *   cable, "All signals are active low", so a line with no drive on it is
 *   not asserted.
 * - Kevin Thacker's drive test, from Arnold's test programs (mirrored by
 *   Andre Weissflog),
 *   https://github.com/floooh/emu-info/blob/93d132f/tests/cpc/acid/disc/drivetest/drivetest.asm
 *   — his note under ";; 6128 and 6128Plus?:", "drive 1 (3.5) not
 *   connected: reports nothing", taken here as Sense Drive Status giving
 *   nothing but the head and unit it was asked about; and the program's
 *   own expectation that "drive is not ready if it's not connected". The
 *   same list expects "drive is write protected when drive is not
 *   connected", which his note and the 680Ω above do not bear out, and
 *   which is not followed.
 */
#ifndef COLOPHON_CPC_H
#define COLOPHON_CPC_H

#include <stdbool.h>
#include <stdint.h>

#include "ay38910.h"
#include "crtc.h"
#include "drive.h"
#include "gate_array.h"
#include "keyboard.h"
#include "monitor.h"
#include "ppi.h"
#include "tape.h"
#include "upd765.h"
#include "z80.h"

/* The whole raster the beam covers: 64µs of line at the Gate Array's
   16MHz pixel clock, and the 312 lines of a 50Hz frame. The picture is the
   middle of it; the rest is border, sync and blanking. */
#define CPC_FRAMEBUFFER_WIDTH 1024
#define CPC_FRAMEBUFFER_HEIGHT 312
/* A CTM monitor cannot anchor an image vertically on a sync shorter than
   11-12µs (Compendium ch. 16.2.4); 12µs is 192 pixel clocks. */
#define CPC_FRAME_SYNC_SAMPLES 192
/* Half of the Gate Array's own 4µs line sync, which is where the middle of
   that pulse lands once the beam is timed from it. A pulse the Gate Array
   cut short walks its middle left and the picture right, half a microsecond
   for each one taken off (Compendium ch. 14.3, 14.4). */
#define CPC_LINE_SYNC_CENTRE 32

/* One frame of the screen the firmware programs: 312 lines of 64 characters
   at four T-states each. Unlike the raster above, which the monitor fixes,
   this is a convention and not an invariant — the CRTC's frame is whatever
   its registers say, and a demo that reprograms them makes frames of any
   length it likes. It is here because running "about a second" is a thing
   callers want, not because the machine guarantees it. */
#define CPC_TICKS_PER_STANDARD_FRAME (312L * 64L * 4L)

/* The board's clock, 4MHz. A tape counts its timings in a 48K Spectrum's
   T-states, and the reader scales them to this (tzx.h). */
#define CPC_CLOCK_HERTZ 4000000
#define CPC_TICKS_PER_MILLISECOND (CPC_CLOCK_HERTZ / 1000)

/* A key, as the line that selects it and the bit that reads it. Ten lines of
   eight, numbered as the CPC's own documentation numbers its key codes;
   lines past the tenth are not wired and read &FF.

   Two of them carry a joystick as well. Joystick 0 has line 9 to itself, all
   but its top bit, which is DEL; joystick 1 shares line 6 with the letters,
   which is why its directions can be played from the keyboard and why
   two-player games pick their keys carefully. */
#define CPC_KEY(line, bit) KEYBOARD_KEY(line, bit)
#define CPC_KEYBOARD_LINES 10

/* A matrix one line short loses a whole row of keys without a word. */
typedef char cpc_keyboard_fits_the_matrix[CPC_KEYBOARD_LINES <= KEYBOARD_MAX_LINES ? 1 : -1];

/* The keys a caller needs by name; the rest it finds through
   cpc_key_for_character, which reaches only SPACE among these: the rest
   print nothing, but for FUNCTION_0, which repeats the 0 it already
   returns. */
#define CPC_RETURN CPC_KEY(2, 2)
#define CPC_SHIFT CPC_KEY(2, 5)
#define CPC_SPACE CPC_KEY(5, 7)
#define CPC_TAB CPC_KEY(8, 4)
#define CPC_ESCAPE CPC_KEY(8, 2)
#define CPC_DELETE CPC_KEY(9, 7)
#define CPC_CURSOR_UP CPC_KEY(0, 0)
#define CPC_CURSOR_RIGHT CPC_KEY(0, 1)
#define CPC_CURSOR_DOWN CPC_KEY(0, 2)
#define CPC_CURSOR_LEFT CPC_KEY(1, 0)
#define CPC_CONTROL CPC_KEY(2, 7)
#define CPC_COPY CPC_KEY(1, 1)
#define CPC_CAPS_LOCK CPC_KEY(8, 6)
#define CPC_FUNCTION_0 CPC_KEY(1, 7)

/* Where a character lives on a UK CPC keyboard, and whether shift is held to
 * reach it. Returns KEYBOARD_NO_KEY for a character the keyboard cannot
 * produce. */
keyboard_key cpc_key_for_character(char character, bool *shifted);

typedef struct {
  z80_t cpu;
  uint64_t pins; /* the bus between ticks */

  crtc_t crtc;
  /* Where the CRTC keeps its last two line ends while a write could still
     cancel them. */
  crtc_t crtc_line_end_rooms[2];
  uint64_t crtc_pins; /* the CRTC's outputs as of its last character clock */
  /* The CRTC's syncs a character ago, which are the ones the Gate Array
     follows where the chip is one of the two ASICs (Compendium ch. 7.1,
     15.1, 27.6.1). */
  bool crtc_hsync_a_character_ago;
  bool crtc_vsync_a_character_ago;
  /* A write the CRTC has yet to take where the chip is one of the two ASICs,
     which this board takes on the first character clock its I/O cycle spans
     (cpc.c): an OUT (C),r's a microsecond after a Gate Array would
     (Compendium ch. 4.4.4), an OUTI's where one does. */
  bool crtc_write_awaits_the_clock;
  /* The character the Gate Array drew at the last clock, the sample from
     which a colour written since still reaches it (Compendium ch. 9.2.2) and
     that part of it is held back from the monitor, the composite sync it was
     drawn with, and the inks it was drawn in. */
  uint8_t character_held[GATE_ARRAY_SAMPLES_PER_CHARACTER];
  uint8_t character_held_from;
  bool character_held_csync;
  uint8_t character_held_inks[17];
  bool a_character_is_held;
  gate_array_t gate_array;
  monitor_t monitor;
  ppi_t ppi;
  ay38910_t psg;
  keyboard_t keyboard;

  /* The deck, host-owned as a disc is, and NULL when there is none. */
  tape_t *tape;
  /* Whether its reel turns, which follows the motor line late (cpc.c), and
     how far it has come: T-states of drive, counted up while the line is
     high and down while it is low, between none and the whole lag. */
  bool reel_turning;
  uint32_t reel_momentum;

  /* The disc interface: built into the 664 and 6128, plugged into a 464
     as the DDI-1. Absent, its ports are nobody's and float. It has two
     connectors, A and B, and a drive on either has one head or two; the
     664's and 6128's own drives, and the DDI-1's, are one-headed 3" drives
     on A. A connector with nothing on it leaves both of its units with no
     drive. The motor port is a latch every connected drive follows. */
  bool disc_interface;
  bool drive_connected[2];
  bool drive_motor;  /* the motor port's latch */
  drive_t drives[2]; /* by connector; zeroed where none is connected */
  upd765_t fdc;
  uint8_t fdc_bus; /* the controller's answer, held for the rest of a read */

  /* Links soldered on the board, which software reads and cannot change.
     The refresh rate decides which of the two tables in the firmware's ROM
     it programs the CRTC from. */
  bool fifty_hz;
  uint8_t manufacturer; /* 0-7; seven is Amstrad, see cpc_manufacturer */

  /* Host-provided storage; the core allocates nothing. 64K means no PAL is
     fitted and banking commands die on the empty socket; 128K is a 6128,
     banks 0-3 the base 64K the video hardware will read, banks 4-7 the
     extension. */
  uint8_t *ram;
  uint32_t ram_size;
  const uint8_t *lower_rom;       /* 16K; reset fetches from it */
  const uint8_t *upper_roms[256]; /* sparse; absent numbers resolve to ROM 0 */
  uint8_t upper_rom_number;

  /* MMR, the PAL's memory-mapping register. The 6128's PAL decodes only
     bits 2-0, the configuration; bits 5-3 address 64K pages that only larger
     expansions fit. */
  uint8_t mmr;

  /* Derived from MMR and the Gate Array's ROM enables by remap(); cache,
     never the state. A read page is NULL where a ROM is enabled and none is
     fitted to answer: the upper ROM with its socket and ROM 0's both empty,
     or a machine given no lower ROM. The processor and cpc_peek read &FF
     there, and a host indexing it must look first. */
  const uint8_t *read_page[4];
  uint8_t *write_page[4];

  /* The address of the machine whose drives the disc controller's units
     were last pointed at; a copy is not that machine, and so points them at
     its own. */
  uintptr_t drives_wired_in;
} cpc_t;

/* Power-on with a CRTC built as the given type. What follows the number is
 * set out at the head of crtc.h, and the board adds three things where the
 * chip is one of the two ASICs: the microsecond it holds an OUT's write for,
 * both syncs a character late, and the interrupt raised a quarter of a
 * microsecond sooner after them; and a fourth on a type 3 alone, a colour
 * written to the Gate Array showing half a byte sooner (cpc.c, ch. 9.2.2).
 * The lower ROM is readable at &0000 — it must be, or no first instruction
 * could ever be fetched. Upper ROM enabled and configuration 0 are
 * conventions: the firmware writes both registers before anything could
 * observe their reset state. */
void cpc_init(cpc_t *cpc, uint8_t *ram, uint32_t ram_size, const uint8_t *lower_rom,
              uint8_t crtc_type);

/* Fit a 16K ROM as upper ROM `number`; NULL empties the socket. */
void cpc_set_upper_rom(cpc_t *cpc, uint8_t number, const uint8_t *rom);

/* Fit the disc interface, or take it out. The AMSDOS ROM that comes with
 * it is a ROM like any other and goes in as upper ROM 7. */
void cpc_fit_disc_interface(cpc_t *cpc, bool fitted);

/* Connect a drive with one head or two to connector 0 (A) or 1 (B), in
 * place of whatever was there, which goes with any disc in it. It comes
 * with no disc and its head at track 0, and its motor follows the latch
 * from the moment it is on the cable. Returns false, connecting nothing,
 * for any other number of heads. A machine starts with a one-headed drive
 * on A and nothing on B. */
bool cpc_connect_drive(cpc_t *cpc, uint8_t connector, uint8_t heads);

/* Take the drive off connector 0 (A) or 1 (B), and any disc with it. Both
 * of the connector's units then give Sense Drive Status nothing but the
 * head and unit asked about and are never ready, so a drive that was ready
 * is reported not ready at the controller's next poll (upd765.h). */
void cpc_disconnect_drive(cpc_t *cpc, uint8_t connector);

/* Put a disc in the drive on connector 0 (A) or 1 (B), or take it out with
 * NULL. The disc is borrowed: it must outlive the machine, or be taken out
 * or its drive taken off or replaced first. Returns false, doing nothing,
 * where no drive is connected. */
bool cpc_insert_disc(cpc_t *cpc, uint8_t connector, floppy_t *floppy);

/* Put a tape in the deck, or take it out with NULL. Bit 4 of port C is the
 * motor, so the machine starts and stops the tape itself, the reel following
 * the line a little late and starting from rest when a tape goes in (cpc.c);
 * bit 7 of port B is the play head. Bit 5 of port C is what the machine
 * writes to tape, and it goes nowhere: nothing here records. */
void cpc_insert_tape(cpc_t *cpc, tape_t *tape);

/* Plug in a monitor: CPC_FRAMEBUFFER_WIDTH * CPC_FRAMEBUFFER_HEIGHT bytes
 * of hardware colour codes, host-owned. Unplugged, the machine runs on and
 * draws into the void, as it would with the cable out. */
void cpc_connect_monitor(cpc_t *cpc, uint8_t *framebuffer);

/* The board's links. A machine is 50Hz and made by Amstrad unless someone
 * resoldered it, and the firmware reads both before it programs anything. */
#define CPC_MANUFACTURER_AMSTRAD 7
void cpc_set_links(cpc_t *cpc, bool fifty_hz, uint8_t manufacturer);

/* Advance the machine one T-state: the CPU every time, the chips on the
 * character clock every fourth. Returns the bus for the host to watch. */
uint64_t cpc_tick(cpc_t *cpc);

/* Tick until the CPU is between instructions. A snapshot has nowhere to
 * record a half-executed one, so anything about to take one owes the
 * machine this call first. */
void cpc_finish_instruction(cpc_t *cpc);

/* Recompute which memory answers where, and which drive each of the disc
 * controller's units reaches. The machine does this itself whenever the CPU
 * writes one of the registers behind the map, and a host's connecting or
 * taking off a drive does it too; anything that sets those registers or
 * drive_connected from outside — restoring a snapshot or a saved state —
 * owes the machine this call afterwards. */
void cpc_remap(cpc_t *cpc);

/* Put the cassette's reel where the motor line says it has stood all along:
 * at speed if the line is high, still if it is low. The machine moves the
 * reel itself as the line changes, a little late (cpc.c), while a tape is
 * in; anything that replaces the line without its history — restoring a
 * snapshot, which has no room for the reel — owes the machine this call
 * afterwards. */
void cpc_settle_reel(cpc_t *cpc);

/* Where the video hardware last read for a character: the board's rewiring
 * of the CRTC's address lines, applied to the pins the chip put out on the
 * last character clock. The byte it names and the one beside it are the
 * pair the Gate Array puts on screen a microsecond later, which is what a
 * host must allow for when lining a byte up against the picture. */
uint16_t cpc_video_address(const cpc_t *cpc);

/* The CPU's view without the CPU: reads and writes resolve through the same
 * mapping the CPU's memory cycles use, so a peek under an enabled ROM sees
 * the ROM and a poke lands in the RAM beneath it. */
uint8_t cpc_peek(const cpc_t *cpc, uint16_t address);
void cpc_poke(cpc_t *cpc, uint16_t address, uint8_t value);

/* The sound chip's steps a second: its 1MHz clock over eight. */
#define CPC_SOUND_STEPS_PER_SECOND 125000

/* The stereo socket's two sides, in tenths of a millivolt, as a listener
 * that draws no current would find them. Each side is two of the sound
 * chip's outputs, A with B on one and C with B on the other, B through the
 * larger resistor; the socket has no capacitor and no filter, so a side
 * carries the outputs' DC as they do. cpcwiki puts A on the left ("PSG",
 * https://www.cpcwiki.eu/index.php/PSG), and no Amstrad document names the
 * sides. The speaker's path, filtered and amplified, is not modelled. */
void cpc_sound_socket(const cpc_t *cpc, uint16_t *left, uint16_t *right);

#endif
