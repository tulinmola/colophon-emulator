/*
 * cpc.c — the machine wiring: memory map and I/O decode.
 */
#include <stddef.h>
#include <string.h>

#include "cpc.h"

/* US1 is left unconnected and the drive selects come from US0 alone, so
   units 2 and 3 reach drives A and B again. A command in progress keeps
   the connector it began on, whose drive is empty and not ready if it has
   been taken off since. */
static void wire_drives(cpc_t *cpc) {
  for (uint8_t unit = 0; unit < UPD765_UNITS; unit++) {
    uint8_t connector = unit & 0x01;
    upd765_attach(&cpc->fdc, unit,
                  cpc->drive_connected[connector] ? &cpc->drives[connector] : NULL);
  }
  if (cpc->fdc.drive != NULL) {
    cpc->fdc.drive = &cpc->drives[cpc->fdc.unit & 0x01];
  }
  cpc->drives_wired_in = (uintptr_t)cpc;
}

/* A copy of a machine points its controller at its own drives before the
   controller next runs or takes a byte. */
static void rewire_a_copy(cpc_t *cpc) {
  if (cpc->drives_wired_in != (uintptr_t)cpc) {
    wire_drives(cpc);
  }
}

/* A NULL page is a socket with nothing in it, which leaves the data bus
   floating; reads return &FF by convention. */
static uint8_t read_memory(const cpc_t *cpc, uint16_t address) {
  const uint8_t *page = cpc->read_page[address >> 14];
  return page == NULL ? 0xFF : page[address & 0x3FFF];
}

static void remap(cpc_t *cpc) {
  /* The eight PAL configurations: which 16K RAM bank answers each quadrant
     of the CPU address space — "The Gate Array" (Grim), MMR table, with the
     6128's single 64K page. */
  static const uint8_t banking[8][4] = {
      {0, 1, 2, 3}, {0, 1, 2, 7}, {4, 5, 6, 7}, {0, 3, 2, 7},
      {0, 4, 2, 3}, {0, 5, 2, 3}, {0, 6, 2, 3}, {0, 7, 2, 3},
  };
  const uint8_t *banks = banking[cpc->mmr & 0x07];
  for (int quadrant = 0; quadrant < 4; quadrant++) {
    uint8_t *bank = cpc->ram + (size_t)banks[quadrant] * 0x4000;
    cpc->read_page[quadrant] = bank;
    cpc->write_page[quadrant] = bank;
  }
  /* An enabled ROM answers reads; writes keep falling through to the RAM
     beneath it — "The Gate Array", Upper ROM section. */
  if (cpc->gate_array.lower_rom_enabled) {
    cpc->read_page[0] = cpc->lower_rom;
  }
  if (cpc->gate_array.upper_rom_enabled) {
    const uint8_t *rom = cpc->upper_roms[cpc->upper_rom_number];
    if (rom == NULL) {
      rom = cpc->upper_roms[0]; /* absent numbers resolve to ROM 0 */
    }
    cpc->read_page[3] = rom;
  }
}

void cpc_remap(cpc_t *cpc) {
  remap(cpc);
  wire_drives(cpc);
}

#define PORT_B_CASSETTE 0x80

/* Port B is wired to the outside world and to the CRTC: bit 7 the cassette,
   bit 6 the printer's ready line inverted, bit 5 the expansion port, bit 4
   the refresh-rate link, bits 3-1 the manufacturer's, and bit 0 the CRTC's
   VSYNC straight through ("8255 PPI"). Bit 7 is driven by the tape circuit
   rather than pulled anywhere, so it reads what is at the play head and
   reads low with no tape in the deck, and bit 6 is pulled up and stands high
   with no printer on the far end.

   Bit 5 is low on a measurement rather than on a derivation. "8255 PPI"
   gives it as 0 where no device is connected, and Shaker's D (R) names #5E
   for a 50Hz Amstrad with the VSYNC down and #5F with it up, which is what
   these levels answer. Amstrad's own CPC6128 circuit diagram nevertheless
   pulls that pin up through NR101 and carries it to the expansion connector
   and nowhere else, which would leave it high on a bare board; the disc
   interface's link to the same pin is the likeliest reconciliation, and the
   sheet that would settle it is one we have not seen. */
static void present_port_b(cpc_t *cpc) {
  uint8_t levels = 0x40;
  if (cpc->tape != NULL && tape_level(cpc->tape)) {
    levels |= PORT_B_CASSETTE;
  }
  if (cpc->fifty_hz) {
    levels |= 0x10;
  }
  levels |= (uint8_t)(cpc->manufacturer << 1);
  if (cpc->crtc_pins & CRTC_VSYNC) {
    levels |= 0x01;
  }
  ppi_present(&cpc->ppi, PPI_PORT_B, levels);
}

/* The nibble selects sixteen lines and the board wires ten, so the six above
   them are open and read &FF. Which lines exist is the board's to know, not
   the matrix's. */
static uint8_t selected_line(const cpc_t *cpc, uint8_t line) {
  return line < CPC_KEYBOARD_LINES ? keyboard_line(&cpc->keyboard, line) : 0xFF;
}

/* Port C's low nibble selects a keyboard line, bit 4 turns the cassette
   motor, bit 5 is what the machine writes to tape, and the top two bits are
   the PSG's BDIR and BC1 ("8255 PPI"). Nothing here records, so bit 5 goes
   nowhere; the motor is taken up in cpc_tick, where the reel is turned. */
#define PORT_C_MOTOR 0x10

/* How long the reel goes on doing what it did after the motor line changes;
   cpc_tick says where the figure comes from. */
#define REEL_LAG_TICKS (50 * CPC_TICKS_PER_MILLISECOND)

/* PC4 drives the motor only while the upper nibble of port C is an output
   (cpc_tick). */
static bool motor_line_high(const cpc_t *cpc) {
  return !cpc->ppi.port_c_upper_input && (ppi_output_of(&cpc->ppi, PPI_PORT_C) & PORT_C_MOTOR) != 0;
}

void cpc_settle_reel(cpc_t *cpc) {
  cpc->reel_turning = motor_line_high(cpc);
  cpc->reel_momentum = cpc->reel_turning ? REEL_LAG_TICKS : 0;
}

static void run_psg(cpc_t *cpc) {
  uint8_t port_c = ppi_output_of(&cpc->ppi, PPI_PORT_C);
  ay38910_present_port_a(&cpc->psg, selected_line(cpc, port_c & 0x0F));
  ay38910_function function = (ay38910_function)(port_c >> 6);
  uint8_t bus = ay38910_access(&cpc->psg, function, ppi_output_of(&cpc->ppi, PPI_PORT_A));
  ppi_present(&cpc->ppi, PPI_PORT_A, bus);
}

/* The board wires the CRTC bus from the address lines: RS is A8 and R/W is
   A9, so &BC00-&BF00 are select, write, status and read — "The CRTC" (Grim),
   I/O ports. The direction comes from the address and not from the CPU, so
   the chip is strobed by any I/O request when A14 is low, and a CPU read of
   one of the two write ports latches whatever the address bus carried. */
static uint64_t crtc_bus_pins(uint16_t address, uint8_t data) {
  uint64_t pins = CRTC_CS | crtc_set_data(0, data);
  if (address & 0x0100) {
    pins |= CRTC_RS;
  }
  if (address & 0x0200) {
    pins |= CRTC_RW;
  }
  return pins;
}

/* The Gate Array holds a character's display enable for a microsecond before
   drawing it, so a write that shuts it during that character is still in time
   to border it. */
static void border_what_a_write_shut(cpc_t *cpc) {
  if (cpc->crtc.display_shut_since_the_tick) {
    gate_array_shut_the_display(&cpc->gate_array);
  }
}

static uint64_t crtc_bus(cpc_t *cpc, uint16_t address, uint8_t data) {
  uint64_t pins = crtc_bus_pins(address, data);
  /* Which edge of the character the access finished on, which every type's
     line-ending comparison turns on, and the C4/R7 comparison of types 1 and 2
     besides (ch. 13.3, note 3; ch. 13.7.1 for a type 1, the disc for a type 2,
     crtc.c). */
  if (gate_array_character_clock(&cpc->gate_array)) {
    pins |= CRTC_ON_THE_CHARACTER_CLOCK;
  }
  pins = crtc_access(&cpc->crtc, pins);
  border_what_a_write_shut(cpc);
  return pins;
}

/* Whether the CRTC takes a write on the first character clock its I/O cycle
   spans rather than where the cycle begins, which is how the two ASICs that
   emulate one are clocked: "an output entry with an 'OUT(C),R8' occurs on the
   3rd NOP for a CRTC equipped with a GATE ARRAY, and on the 4th NOP for an
   ASIC that emulates a CRTC (CRTC's 3 and 4)", the ASICs not clocking the
   chip "exactly like the GATE ARRAY", while "the update of a CRTC register
   takes place on the 5th µsec of the OUTI instruction, regardless of the type
   of CRTC" (Compendium ch. 4.4.4). An OUT(C),r holds its I/O cycle across the
   next character clock and is taken there, a microsecond later; an OUTI's
   cycle begins on a character clock and is taken where it begins, as it is on
   a Gate Array. The chronograms fix the microsecond each lands in: ch. 13.6.3
   has an OUT writing R0 a microsecond after ch. 13.6.1 has a type 0's or 2's
   — its last placement in time on a line of width #3F starting at #3C
   rather than #3D, and C0 leaving a width of nothing on its fifth microsecond
   rather than its fourth — and ch. 13.5 says as much, "the I/O takes place
   with 1 μs delay, which implies placing the OUT 1 μsec before those that
   would be done on a CRTC 1"; Shaker's B (P) starts its OUTs a microsecond
   early on these two to make up for it. So an OUT's held write lands after
   the tick of the clock that takes it, inside the microsecond that follows,
   and takes back no line end that tick made (land_a_held_crtc_write); an R0
   lowered onto or below the character C0 stands on, and an R2 or an R3, are the
   exceptions (hand_over_a_held_write). An OUTI's write is taken on the clock
   its cycle begins on, through the window the chip keeps a line's end in, as
   behind a Gate Array: ch. 13.6.3 puts its last placement in time at #3B, as
   ch. 13.6.1 does a type 0's, and the window gives it a microsecond more on
   every type, which Shaker's B (6) grades on type 4
   (docs/cpc/crtc-clock.en.md). Ch. 4.4.4's diagram C draws the ASIC's
   sampling window straddling each edge and names no instant inside it. A
   read of one of the CRTC's write ports, which writes it (io_read), is taken
   where it falls, as behind a Gate Array: the chapter speaks of OUTs, and
   nothing grades it. */
static bool crtc_takes_writes_on_its_clock(const cpc_t *cpc) {
  return cpc->crtc.type == 3 || cpc->crtc.type == 4;
}

/* A write held from a cycle begun before this clock lands in the microsecond
   after the clock's tick rather than on its edge, so the chip has no line end
   of that tick to take back for it. */
static void land_a_held_crtc_write(cpc_t *cpc, uint16_t address, uint8_t data) {
  crtc_access(&cpc->crtc, crtc_bus_pins(address, data));
  border_what_a_write_shut(cpc);
}

/* An R0 written by an OUT the board holds to this clock, lowering the width
   onto or below the character C0 stands on, is handed to the chip ahead of
   the clock's tick, so that the comparison of C0 with R0 made there ends the
   line. Shaker's B (R) writes R0=1 with an OUT on C0=1 on every type, its
   build for these two a microsecond shorter to make up for their later
   interrupt, and silicon's two ASICs end that line there: Shakerland
   photographs "R0=1/R3=1/R52 CALC=#34 (Exp:#34)(REF #0169)" on both, the other
   types' #0168 and the microsecond of ch. 27.6.1. Landing after the tick, the
   write would find C0 already moved to 2 and end the line a character later
   (never_runs_past_r0, crtc.c). A width written above C0 lands after the tick
   as every other held write does, as ch. 13.6.3 draws it and as Shaker's B
   (P) needs it, whose 74 microseconds of R0=0 end where Shakerland
   photographs #48 and #7A on both. That a lowering write is taken a
   microsecond sooner than a raising one is ours, from those two groups. It
   reaches the chip off the clock, the ending the clock before took being no
   longer the chip's to take back.

   R2 and R3 are handed over too: the line sync's comparisons take the OUT's
   write on the character its fourth microsecond lands on. Ch. 14.9's CRTC 4
   schematic draws "R2-JIT / OUT(C),r8" with the I/O on C0=R2 and the sync
   starting there, and ch. 14.7.2 says an "R2.JIT ... does not cause the HSYNC
   black zone to appear later ..." on these two; ch. 14.5.3's "OUT CRTC-R3,5",
   landing on the character C3l reaches 5 on, ends a five-character sync, and
   ch. 14.5.4.4's first diagram an R3 of 1 landing on C0=R2+1 a one-character
   one, where R3 below the count overflows as on every row of ch. 14.5.3.
   Shakerland photographs Shaker's A (3) R0=3 pages and B (4) with the sync on
   the line R2 is written on, A (2)'s R0=7 page, A (R)'s R2=#0A page, A (Y)'s
   R3=5 page, a sync five microseconds long, and B (I)'s R3=1 page as these draw
   them. R3's VSYNC width comes over with it, counted a line sooner where the
   write is held to a line's end during a VSYNC, which nothing grades. Every
   other register keeps the microsecond ch. 4.4.4 gives these two: Shaker's E
   (4), which prints a reading only where the machine differs, prints none on
   either 2.7 ASIC record by it, and six of its readings on both if every held
   write is handed over ahead of the tick. Only a write whose
   instruction is still under way is handed over, a processor restarted under
   one having left nothing to hand. */
static void hand_over_a_held_write(cpc_t *cpc) {
  uint16_t address = z80_address(cpc->pins);
  bool to_the_data_port = (address & 0x4000) == 0 && (address & 0x0300) == 0x0100;
  uint8_t number = cpc->crtc.address_register;
  bool lowers_r0_onto_c0 = number == 0 && z80_data(cpc->pins) <= cpc->crtc.c0;
  bool moves_the_line_sync = number == 2 || number == 3;
  if (cpc->crtc_write_awaits_the_clock && !z80_instruction_complete(&cpc->cpu) &&
      to_the_data_port && (lowers_r0_onto_c0 || moves_the_line_sync)) {
    cpc->crtc_write_awaits_the_clock = false;
    crtc_access(&cpc->crtc, CRTC_CS | CRTC_RS | crtc_set_data(0, z80_data(cpc->pins)));
  }
}

/* Whether the syncs the Gate Array follows are the CRTC's a character late,
   which is the two ASICs' way. A character is displayed a microsecond after
   its address is handed over, and "this display time lag of the GATE ARRAY
   with respect to the CRTC would not be a problem if the entirety of what is
   sent by the CRTC to the GATE ARRAY were always delayed by 1 μsec. But this
   is not always the case, especially for HSYNC signal management for
   machines equipped with CRTC's 0, 1 and 2" (Compendium ch. 7.1). Behind a
   Gate Array "the HSYNC visually begins approximately 1 µsec before the
   display of the corresponding CRTC character", where "on CRTC's 3 and 4,
   the HSYNC begins at the start of the display by the GATE ARRAY of the CRTC
   character corresponding to C0=R2", so that "an interrupt occurs 1 µsec
   later on CRTC's 3 and 4 than on the other CRTC's" (ch. 27.6.1; the
   diagrams of ch. 27.6.5 draw the count beginning a character later at every
   width, and ch. 13.1 says the same). Ch. 15.1 says it of the picture: the
   ASICs "manage a HSYNC consistent with the C0 value displayed, delaying the
   display of the HSYNC by 1 μsec", and on the monitor of a type 0, 1 or 2
   machine a type 4's "image is shifted to the left because HSYNC occurs
   1 µsec later". The frame sync going with it is our reading of ch. 7.1's
   "entirety", which no diagram draws: it keeps the two meeting the Gate Array
   in the order they leave the chip. What the PPI reads of the frame sync is
   the chip's own, which is what ch. 27.6's diagrams count C0vs from. */
static bool syncs_follow_the_display(const cpc_t *cpc) {
  return cpc->crtc.type == 3 || cpc->crtc.type == 4;
}

/* Whether the interrupt generator acts on a line sync's end a quarter of a
   microsecond sooner than behind a Gate Array: on the character clock that
   hands the end over, which on the two ASICs is itself a character late
   (above). The Compendium draws a line sync's black to the mode 2 pixel, a
   sixteenth of a microsecond, and ch. 14.9's schematics show where it ends:
   four pixels into a character on a type 0 and a type 2, five on a type 1,
   two on a type 4. That is the second of the processor's four cycles on the
   first three, which is where a Gate Array here acts, and the first on a
   type 4. No end is drawn for a type 3, whose black ch. 14.7.2 assumes
   begins on the 17th pixel of the displayed character before C0=R2, two
   before a type 4's 19th (where ch. 14.7.1 gives a type 0 the 5th); as wide
   as a type 4's, it would end in the first cycle too. Where the chapters see
   half a pixel more displayed, a type 4's black begins a sixteenth later,
   which leans the other way, and ch. 27.7.2 finds types 2, 3 and 4 "generally
   give results identical to the CRTC 0, with a few small differences". That
   the interrupt keeps the cycle the sync's black ends in is our reading.
   Shaker's D (I), racing the interrupt against a DEC DE's last T-state, finds
   silicon's ASICs catching it where the other three types miss it, which is
   what this gives (gate_array.h). Read on every character clock, as the type
   is. */
static bool acts_on_a_sync_end_at_the_clock(const cpc_t *cpc) {
  return cpc->crtc.type == 3 || cpc->crtc.type == 4;
}

/* The sample of a displayed character from which a colour written in the
   microsecond it is displayed in shows. Ch. 9.2.2 draws an OUT (C),r8, an
   OUT (n),A and an OUTI to the Gate Array's port on every type: on types 0,
   1, 2 and 4 the new colour begins with the second byte of the character the
   Gate Array displays in the microsecond the write is made in, the first
   keeping the old; on type 3 it begins half way through the first byte,
   four mode 2 pixels sooner. Where mode 2 starts a pixel early on types 0-2
   the chapter leaves that byte's first pixel in the old colour, and a type
   4 changes a pixel sooner in mode 2 alone; both wait on the early mode 2
   pixel this Gate Array does not yet draw (gate_array.h). Shaker's E (5)
   "SPLIT RAST COLOR POS" draws these edges with their expected pictures, and
   Shakerland photographs Shaker's A (9) on every type with its boxes beginning
   where this puts them; on the two ASICs they end a column or so later than
   here, which is not yet understood. */
static uint8_t colour_write_reaches_sample(const cpc_t *cpc) { return cpc->crtc.type == 3 ? 4 : 8; }

/* The redraw reads only the inks and the sources the draw fixed, so with the
   inks as they were it would change nothing. */
static bool an_ink_changed_since_the_character_was_drawn(const cpc_t *cpc) {
  const uint8_t *inks = cpc->gate_array.inks;
  return memcmp(cpc->character_held_inks, inks, sizeof cpc->character_held_inks) != 0;
}

/* Devices decode single address bits, so one access can reach several at
   once; every test in the two functions below is independent, and their
   order is the address lines' and carries no meaning — "I/O port
   allocation" (Rison & Thacker). */
static void io_write(cpc_t *cpc, uint16_t address, uint8_t data) {
  bool pal_fitted = cpc->ram_size >= 0x20000;
  if ((address & 0x8000) == 0 && (data & 0xC0) == 0xC0 && pal_fitted) {
    cpc->mmr = data;
    remap(cpc);
  }
  if ((address & 0xC000) == 0x4000) {
    gate_array_write(&cpc->gate_array, data);
    if ((data & 0xC0) == 0x80) {
      remap(cpc); /* RMR may have moved the ROM enables */
    }
  }
  if ((address & 0x4000) == 0) {
    if (crtc_takes_writes_on_its_clock(cpc)) {
      cpc->crtc_write_awaits_the_clock = true;
    } else {
      crtc_bus(cpc, address, data);
    }
  }
  if ((address & 0x2000) == 0) {
    cpc->upper_rom_number = data;
    remap(cpc);
  }
  if ((address & 0x0800) == 0) {
    /* The PPI, its two low address lines choosing the port. Writing any of
       them can change what the PSG is being told, so the chip is run
       afterwards. */
    ppi_write(&cpc->ppi, (ppi_selection)((address >> 8) & 0x03), data);
    run_psg(cpc);
  }
  if (cpc->disc_interface && (address & 0x0480) == 0) {
    /* A10 and A7 low reach the disc interface; A8 low is the motor port,
       A8 high the controller, whose data register takes a write whichever
       way A0 lies ("Floppy disc controller and Floppy disc drives"). */
    if (address & 0x0100) {
      rewire_a_copy(cpc);
      upd765_write(&cpc->fdc, (upd765_selection)(address & 0x01), data);
    } else {
      cpc->drive_motor = (data & 0x01) != 0;
      if (cpc->drive_connected[0]) {
        drive_set_motor(&cpc->drives[0], cpc->drive_motor);
      }
      if (cpc->drive_connected[1]) {
        drive_set_motor(&cpc->drives[1], cpc->drive_motor);
      }
    }
  }
}

/* The bus floats at &FF by convention, and the last device to drive it wins.
   On hardware the Gate Array would execute the floating byte as a command
   ("The Gate Array"); &FF dispatches to the write-only PAL, so even that is
   silence. */
static uint8_t io_read(cpc_t *cpc, uint16_t address, bool first_tick) {
  uint8_t data = 0xFF;
  if ((address & 0x4000) == 0) {
    /* The CRTC is given no direction line here, so a read of a write port
       writes: whatever the CPU happened to put on the address bus lands in
       the selected register. For IN A,(n) that byte is A, which is the
       documented three-microsecond way to write a register (Compendium ch.
       4.4.2); for IN r,(C) it is B, which the document leaves undefined.
       The two read ports write nothing, so what goes in is only what comes
       back where the chip declines to drive: a bus at rest, which is what a
       real machine reads there — "my CPC CRTC 2 always returns 255 ... my
       CPC CRTC 0 randomly returns 255 or 127" (ch. 21.3.2). A write port is
       written once, where RD falls, however long the cycle is held. */
    uint8_t floating = (address & 0x0200) ? 0xFF : (uint8_t)(address >> 8);
    data = floating;
    if ((address & 0x0200) != 0 || first_tick) {
      data = crtc_data(crtc_bus(cpc, address, floating));
    }
  }
  if ((address & 0x0800) == 0) {
    present_port_b(cpc);
    run_psg(cpc);
    data = ppi_read(&cpc->ppi, (ppi_selection)((address >> 8) & 0x03));
  }
  if (cpc->disc_interface && (address & 0x0580) == 0x0100) {
    /* The controller's status register with A0 low, its data register
       with A0 high; the motor port reads as nothing. The chip takes a read
       when RD falls and holds its answer while the Gate Array stretches
       the cycle: a second read would hand over the next byte. */
    if (first_tick) {
      cpc->fdc_bus = upd765_read(&cpc->fdc, (upd765_selection)(address & 0x01));
    }
    data = cpc->fdc_bus;
  }
  return data;
}

void cpc_init(cpc_t *cpc, uint8_t *ram, uint32_t ram_size, const uint8_t *lower_rom,
              uint8_t crtc_type) {
  *cpc = (cpc_t){0};
  z80_init(&cpc->cpu);
  crtc_init(&cpc->crtc, crtc_type);
  crtc_give_line_end_rooms(&cpc->crtc, cpc->crtc_line_end_rooms);
  gate_array_init(&cpc->gate_array);
  ppi_init(&cpc->ppi);
  ay38910_init(&cpc->psg);
  keyboard_init(&cpc->keyboard);
  upd765_init(&cpc->fdc);
  cpc_connect_drive(cpc, 0, 1);
  cpc->fifty_hz = true;
  cpc->manufacturer = CPC_MANUFACTURER_AMSTRAD;
  cpc->ram = ram;
  cpc->ram_size = ram_size;
  cpc->lower_rom = lower_rom;
  cpc->mmr = 0xC0;
  cpc_remap(cpc);
}

void cpc_set_upper_rom(cpc_t *cpc, uint8_t number, const uint8_t *rom) {
  cpc->upper_roms[number] = rom;
  cpc_remap(cpc);
}

void cpc_fit_disc_interface(cpc_t *cpc, bool fitted) { cpc->disc_interface = fitted; }

bool cpc_connect_drive(cpc_t *cpc, uint8_t connector, uint8_t heads) {
  if (heads != 1 && heads != 2) {
    return false;
  }
  drive_t *drive = &cpc->drives[connector & 0x01];
  drive_init(drive, heads);
  drive_set_motor(drive, cpc->drive_motor);
  cpc->drive_connected[connector & 0x01] = true;
  wire_drives(cpc);
  return true;
}

void cpc_disconnect_drive(cpc_t *cpc, uint8_t connector) {
  cpc->drives[connector & 0x01] = (drive_t){0};
  cpc->drive_connected[connector & 0x01] = false;
  wire_drives(cpc);
}

bool cpc_insert_disc(cpc_t *cpc, uint8_t connector, floppy_t *floppy) {
  if (!cpc->drive_connected[connector & 0x01]) {
    return false;
  }
  drive_insert(&cpc->drives[connector & 0x01], floppy);
  return true;
}

void cpc_connect_monitor(cpc_t *cpc, uint8_t *framebuffer) {
  monitor_init(&cpc->monitor, framebuffer, CPC_FRAMEBUFFER_WIDTH, CPC_FRAMEBUFFER_HEIGHT,
               CPC_FRAME_SYNC_SAMPLES, CPC_LINE_SYNC_CENTRE);
}

void cpc_set_links(cpc_t *cpc, bool fifty_hz, uint8_t manufacturer) {
  cpc->fifty_hz = fifty_hz;
  cpc->manufacturer = manufacturer & 0x07;
}

/* The CRTC's address lines do not reach the RAM in order. The board sends
   MA13 and MA12 to A15 and A14, the three raster lines to A13-A11, and the
   low ten of MA to A10-A1, leaving A0 for the Gate Array to toggle between
   the two bytes of the character ("Screen memory addressess"). That is why
   a character row lives in eight blocks two kilobytes apart. */
uint16_t cpc_video_address(const cpc_t *cpc) {
  uint16_t ma = crtc_ma(cpc->crtc_pins);
  uint8_t ra = crtc_ra(cpc->crtc_pins);
  return (uint16_t)(((ma & 0x3000) << 2) | ((ra & 0x07) << 11) | ((ma & 0x03FF) << 1));
}

/* A tape put in is played from rest. The 464's deck runs its motor only
   while a key holds a leaf switch closed as well as the relay (CPC464 service
   manual, cassette deck circuit diagram), so PLAY pressed under a line
   already high starts the motor from a standstill; PLAY is taken to be down
   from the moment the tape goes in. */
void cpc_insert_tape(cpc_t *cpc, tape_t *tape) {
  cpc->tape = tape;
  cpc->reel_turning = false;
  cpc->reel_momentum = 0;
}

uint64_t cpc_tick(cpc_t *cpc) {
  /* Pointed again on every tick, not only at power-on: a host may copy a
     whole machine and copy it back — the test suites do — and a pointer into
     the copy it came from would outlive the copying. The rooms are copied
     with the machine, so a line end they keep is still kept. */
  cpc->crtc.line_end_rooms = cpc->crtc_line_end_rooms;
  gate_array_advance_phase(&cpc->gate_array);
  /* The motor line is held, not sampled: the board drives the motor for as
     long as the bit is set, whether or not the processor is looking at the
     8255 ("8255 PPI"). It turns for no other reason: PC4 runs through R113 to
     the base of Q101, the motor transistor, and no pull-up is fitted anywhere
     on that line — Amstrad fitted six on port B and none at all on port C —
     so while the nibble is an input, which is how the 8255 comes out of
     reset, the transistor has no base current and the reel stands still
     (CPC464, CPC664 and CPC6128 service manuals, circuit diagrams).

     PLAY is pressed on every tick the reel turns rather than once, as a
     held line would press it. A source that stopped the tape short of its
     end would therefore be started again on the next tick — no Amstrad
     block stops one, and tzx.c sends both candidates to the next block
     instead.

     The reel follows the line late. On a 464 the relay switches a motor
     that drives a flywheel through a belt (CPC464 service manual: relay
     RY301, motor 170208, flywheel 809156), and a 664 or a 6128 switches a
     deck of its owner's through the remote socket; no source measures how
     long any of them takes to come up to speed or to run down. Two things
     say it is not at once. The firmware's own keyboard scan drops the line
     twice a frame: it sets the 8255's mode to turn port A round (the 464's
     ROM writes &92 and then &82 to &F7xx, at &085B and &087A), which clears
     port C's latches (ppi.c), and puts the motor bit back a few
     microseconds later; a reel that stopped each time would lose time no
     real one loses. And Opera Soft's loaders stop the motor at the end of a
     block and read on. Images of Goody, The Last Mission and Livingstone
     Supongo sampled from the original cassettes and converted with CSW2CDT
     (VincentGR's collection,
     https://archive.org/details/amstrad-cpc-cdt-collection) load here only
     when the reel runs on after the line falls — one of them at 40ms, all
     three at 50ms — and those cassettes loaded on the machine. So the reel
     follows the line 50ms late, the floor those tapes set and not a
     measurement, and as late rising as falling, for want of a measurement
     of either.

     The lag is counted as drive, not as time since the line last changed: a
     count rises while the line is high and falls while it is low, between
     none and the whole lag, and the reel comes up to speed when the count is
     full and runs down when it is empty. So a drop in the middle of a climb
     costs it twice what the drop lasted — or, if the drop outlasts what had
     been climbed, that much climbing and the drop besides — and the
     firmware's drops of a few microseconds cost nothing a loader could see. */
  if (cpc->tape != NULL) {
    const bool motor_driven = motor_line_high(cpc);
    if (motor_driven && cpc->reel_momentum < REEL_LAG_TICKS) {
      cpc->reel_momentum++;
    } else if (!motor_driven && cpc->reel_momentum > 0) {
      cpc->reel_momentum--;
    }
    if (cpc->reel_momentum == REEL_LAG_TICKS) {
      cpc->reel_turning = true;
    } else if (cpc->reel_momentum == 0) {
      cpc->reel_turning = false;
    }
    if (cpc->reel_turning) {
      tape_play(cpc->tape);
    } else {
      tape_stop(cpc->tape);
    }
    tape_tick(cpc->tape);
  }
  if (gate_array_character_clock(&cpc->gate_array)) {
    if (cpc->a_character_is_held) {
      /* A public field and a count here: past the character, nothing is
         held. */
      uint8_t from = cpc->character_held_from < GATE_ARRAY_SAMPLES_PER_CHARACTER
                         ? cpc->character_held_from
                         : GATE_ARRAY_SAMPLES_PER_CHARACTER;
      if (an_ink_changed_since_the_character_was_drawn(cpc)) {
        gate_array_redraw_with_colours_since(&cpc->gate_array, from, cpc->character_held);
      }
      monitor_receive(&cpc->monitor, cpc->character_held + from,
                      (uint8_t)(GATE_ARRAY_SAMPLES_PER_CHARACTER - from),
                      cpc->character_held_csync);
    }
    hand_over_a_held_write(cpc);
    cpc->crtc_pins = crtc_tick(&cpc->crtc);
    bool hsync = (cpc->crtc_pins & CRTC_HSYNC) != 0;
    bool vsync = (cpc->crtc_pins & CRTC_VSYNC) != 0;
    bool late = syncs_follow_the_display(cpc);
    cpc->gate_array.acts_on_a_sync_end_at_the_clock = acts_on_a_sync_end_at_the_clock(cpc);
    gate_array_tick(&cpc->gate_array, late ? cpc->crtc_hsync_a_character_ago : hsync,
                    late ? cpc->crtc_vsync_a_character_ago : vsync);
    cpc->crtc_hsync_a_character_ago = hsync;
    cpc->crtc_vsync_a_character_ago = vsync;
    gate_array_video(&cpc->gate_array, (cpc->crtc_pins & CRTC_DISPTMG) != 0,
                     (cpc->crtc_pins & CRTC_DISPTMG_SECOND_BYTE) != 0, cpc->character_held);
    cpc->character_held_from = colour_write_reaches_sample(cpc);
    cpc->character_held_csync = gate_array_csync(&cpc->gate_array);
    memcpy(cpc->character_held_inks, cpc->gate_array.inks, sizeof cpc->character_held_inks);
    cpc->a_character_is_held = true;
    monitor_receive(&cpc->monitor, cpc->character_held, cpc->character_held_from,
                    cpc->character_held_csync);
    /* The controller counts in microseconds, which is the character
       clock; the discs turn on it too. */
    if (cpc->disc_interface) {
      rewire_a_copy(cpc);
      drive_tick(&cpc->drives[0]);
      drive_tick(&cpc->drives[1]);
      upd765_tick(&cpc->fdc);
    }
    /* The sound chip's clock pin is the net the circuit diagrams label
       "SOUND CLOCK (1MHZ)" (CPC464 and CPC6128 service manuals), taken
       here at the character clock. Its phase against the processor's clock
       is not documented, and nothing a program reads depends on it. */
    ay38910_tick(&cpc->psg);
  }

  /* The Gate Array's INT line runs to the CPU; the machine holds it until
     the acknowledge below drops it. READY runs to the CPU's WAIT, which is
     what keeps the CPU off the RAM the video hardware is using. */
  uint64_t bus = cpc->pins;
  if (gate_array_interrupt(&cpc->gate_array)) {
    bus |= Z80_INT;
  } else {
    bus &= ~Z80_INT;
  }
  if (gate_array_ready(&cpc->gate_array)) {
    bus |= Z80_WAIT;
  } else {
    bus &= ~Z80_WAIT;
  }

  /* The Gate Array's WAIT holds an I/O cycle over several ticks with its
     pins up throughout. A device is written once, when WR first falls;
     one that changes on being read is read once too, when RD does. */
  uint64_t before = cpc->pins;
  uint64_t pins = z80_tick(&cpc->cpu, bus);
  if ((pins & (Z80_M1 | Z80_IORQ)) == (Z80_M1 | Z80_IORQ)) {
    /* Interrupt acknowledge: the data bus floats, &FF by convention (in
       mode 1 the byte is ignored; the Compendium ch. 27.5 finds it
       undetermined on hardware). */
    pins = z80_set_data(pins, 0xFF);
  } else if ((pins & (Z80_MREQ | Z80_RD)) == (Z80_MREQ | Z80_RD)) {
    uint16_t address = z80_address(pins);
    pins = z80_set_data(pins, read_memory(cpc, address));
  } else if ((pins & (Z80_MREQ | Z80_WR)) == (Z80_MREQ | Z80_WR)) {
    uint16_t address = z80_address(pins);
    cpc->write_page[address >> 14][address & 0x3FFF] = z80_data(pins);
  } else if ((pins & (Z80_IORQ | Z80_WR)) == (Z80_IORQ | Z80_WR)) {
    if ((before & (Z80_IORQ | Z80_WR)) != (Z80_IORQ | Z80_WR)) {
      io_write(cpc, z80_address(pins), z80_data(pins));
    }
    if (cpc->crtc_write_awaits_the_clock && gate_array_character_clock(&cpc->gate_array)) {
      cpc->crtc_write_awaits_the_clock = false;
      if ((before & (Z80_IORQ | Z80_WR)) != (Z80_IORQ | Z80_WR)) {
        crtc_bus(cpc, z80_address(pins), z80_data(pins));
      } else {
        land_a_held_crtc_write(cpc, z80_address(pins), z80_data(pins));
      }
    }
  } else if ((pins & (Z80_IORQ | Z80_RD)) == (Z80_IORQ | Z80_RD)) {
    bool first_tick = (before & (Z80_IORQ | Z80_RD)) != (Z80_IORQ | Z80_RD);
    pins = z80_set_data(pins, io_read(cpc, z80_address(pins), first_tick));
  }
  /* A write whose cycle ended before any clock met it is never taken. The Gate
     Array's WAIT stretches every I/O cycle across one, so only a processor
     reset under it ends one early — a snapshot loaded mid-instruction — and
     the write it leaves waiting must not be handed to whatever the next I/O
     cycle addresses. */
  if ((pins & (Z80_IORQ | Z80_WR)) != (Z80_IORQ | Z80_WR)) {
    cpc->crtc_write_awaits_the_clock = false;
  }
  /* The Gate Array reads the character's two bytes after the processor's
     access on this cycle, the one READY lets every memory cycle finish on:
     "the RAM reading by the GATE ARRAY/ASIC for data modified by the Z80A
     is the same for all CPC's" (Compendium ch. 8), and an LD (HL),r begun
     at C0vs 00 changes the bytes of C0vs 01 (ch. 8.1). A write is made
     here where its WR first falls, which is this cycle for one no wait
     stretched, as LD (HL),r's is, and an earlier one for one that waited,
     as LD (nn),HL's does; read before the processor, the first would go
     unseen for a microsecond. Shakerland's photographs of Shaker's A (1)
     show it seen, on every type. The video hardware reads the base 64K and
     nothing else: no ROM, no banked RAM, whatever the CPU is looking at
     ("The Gate Array", MMR). */
  if (gate_array_character_clock(&cpc->gate_array)) {
    uint16_t address = cpc_video_address(cpc);
    gate_array_fetch(&cpc->gate_array, cpc->ram[address], cpc->ram[address | 1]);
  }
  /* The Gate Array hears the acknowledge where M1 ends, and drops INT and
     kills R52's bit 5 there: "the end of the M1 signal during an interrupt
     occurs after the TWait cycles of the Z80A" (Compendium ch. 27.7.1).
     Heard where IORQ begins instead, it reaches that chapter's race early,
     and Shaker's B (R) prints #C4 for every instruction it times, where
     silicon gives #CC for all but five. */
  if ((before & (Z80_M1 | Z80_IORQ)) == (Z80_M1 | Z80_IORQ) &&
      (pins & (Z80_M1 | Z80_IORQ)) != (Z80_M1 | Z80_IORQ)) {
    gate_array_interrupt_acknowledged(&cpc->gate_array);
  }
  cpc->pins = pins;
  return pins;
}

void cpc_finish_instruction(cpc_t *cpc) {
  /* Longer than any instruction can take, wait states and all, so a CPU
     wedged by a machine that never releases WAIT cannot hang the caller. */
  for (int guard = 0; guard < 256 && !z80_instruction_complete(&cpc->cpu); guard++) {
    cpc_tick(cpc);
  }
}

/* The UK layout, positions from the matrix table in "Reading the keyboard
   and Joysticks". Keys that carry no character — cursors, function keys,
   Copy, Caps Lock, the joystick lines — are absent. */
typedef struct {
  keyboard_key key;
  char plain;
  char shifted;
} legend;

static const legend legends[] = {
    {CPC_KEY(2, 1), '[', '{'},
    {CPC_KEY(2, 3), ']', '}'},
    {CPC_KEY(2, 6), '\\', '`'},
    {CPC_KEY(3, 0), '^', '\0'}, /* shift gives the pound sign, not ASCII */
    {CPC_KEY(3, 1), '-', '='},
    {CPC_KEY(3, 2), '@', '|'},
    {CPC_KEY(3, 3), 'p', 'P'},
    {CPC_KEY(3, 4), ';', '+'},
    {CPC_KEY(3, 5), ':', '*'},
    {CPC_KEY(3, 6), '/', '?'},
    /* The source crosses these two keys, printing "> ," here and "< ." on
       line 4 bit 7; the firmware's own translation puts the full stop
       here and the comma there. */
    {CPC_KEY(3, 7), '.', '>'},
    {CPC_KEY(4, 0), '0', '_'},
    {CPC_KEY(4, 1), '9', ')'},
    {CPC_KEY(4, 2), 'o', 'O'},
    {CPC_KEY(4, 3), 'i', 'I'},
    {CPC_KEY(4, 4), 'l', 'L'},
    {CPC_KEY(4, 5), 'k', 'K'},
    {CPC_KEY(4, 6), 'm', 'M'},
    {CPC_KEY(4, 7), ',', '<'},
    {CPC_KEY(5, 0), '8', '('},
    {CPC_KEY(5, 1), '7', '\''},
    {CPC_KEY(5, 2), 'u', 'U'},
    {CPC_KEY(5, 3), 'y', 'Y'},
    {CPC_KEY(5, 4), 'h', 'H'},
    {CPC_KEY(5, 5), 'j', 'J'},
    {CPC_KEY(5, 6), 'n', 'N'},
    {CPC_KEY(5, 7), ' ', ' '},
    {CPC_KEY(6, 0), '6', '&'},
    {CPC_KEY(6, 1), '5', '%'},
    {CPC_KEY(6, 2), 'r', 'R'},
    {CPC_KEY(6, 3), 't', 'T'},
    {CPC_KEY(6, 4), 'g', 'G'},
    {CPC_KEY(6, 5), 'f', 'F'},
    {CPC_KEY(6, 6), 'b', 'B'},
    {CPC_KEY(6, 7), 'v', 'V'},
    {CPC_KEY(7, 0), '4', '$'},
    {CPC_KEY(7, 1), '3', '#'},
    {CPC_KEY(7, 2), 'e', 'E'},
    {CPC_KEY(7, 3), 'w', 'W'},
    {CPC_KEY(7, 4), 's', 'S'},
    {CPC_KEY(7, 5), 'd', 'D'},
    {CPC_KEY(7, 6), 'c', 'C'},
    {CPC_KEY(7, 7), 'x', 'X'},
    {CPC_KEY(8, 0), '1', '!'},
    {CPC_KEY(8, 1), '2', '"'},
    {CPC_KEY(8, 3), 'q', 'Q'},
    {CPC_KEY(8, 5), 'a', 'A'},
    {CPC_KEY(8, 7), 'z', 'Z'},
};

keyboard_key cpc_key_for_character(char character, bool *shifted) {
  for (size_t index = 0; index < sizeof legends / sizeof legends[0]; index++) {
    if (legends[index].plain == character) {
      *shifted = false;
      return legends[index].key;
    }
  }
  for (size_t index = 0; index < sizeof legends / sizeof legends[0]; index++) {
    if (legends[index].shifted == character && character != '\0') {
      *shifted = true;
      return legends[index].key;
    }
  }
  return KEYBOARD_NO_KEY;
}

/* One output's voltage at each level, in tenths of a millivolt: Couriersud's
   2014 measurement of an AY-3-8910's channel B into a 983 Ω load, as MAME's
   ay8910.cpp quotes it
   (https://github.com/mamedev/mame/blob/dd06c01/src/devices/sound/ay8910.cpp).
   The output is a source follower, so its curve depends on its load, and
   983 Ω is the nearest he measured to a CPC's: each output has 1K to ground
   (R121-R123) beside the 10K and 22K paths to the speaker's line and the
   socket (CPC6128 service manual, CPU circuit diagram). */
static const uint16_t output_tenths_of_millivolts[16] = {
    0, 106, 150, 222, 320, 466, 665, 1039, 1237, 1986, 2803, 3548, 4702, 6030, 7530, 9250,
};

/* A side of the socket is A or C through 10K (R120, R117) joined to B
   through 22K (R119, R118). Into no current the join stands at the two
   voltages weighted by the other path's resistance, 22 and 10 parts in 32.
   How each output's load pulls on the others, a few tens of millivolts, is
   left out. */
void cpc_sound_socket(const cpc_t *cpc, uint16_t *left, uint16_t *right) {
  uint32_t a = output_tenths_of_millivolts[cpc->psg.output[0] & 0x0F];
  uint32_t b = output_tenths_of_millivolts[cpc->psg.output[1] & 0x0F];
  uint32_t c = output_tenths_of_millivolts[cpc->psg.output[2] & 0x0F];
  *left = (uint16_t)((22 * a + 10 * b + 16) / 32);
  *right = (uint16_t)((22 * c + 10 * b + 16) / 32);
}

uint8_t cpc_peek(const cpc_t *cpc, uint16_t address) { return read_memory(cpc, address); }

void cpc_poke(cpc_t *cpc, uint16_t address, uint8_t value) {
  cpc->write_page[address >> 14][address & 0x3FFF] = value;
}
