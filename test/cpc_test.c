/*
 * cpc_test — the memory map, driven through the bus.
 *
 * Every test runs a real program from a fabricated 16K lower ROM: the OUTs
 * that reprogram the map are executed by the CPU, not simulated around it.
 * RAM is pre-filled with HALT (&76), so the moment a banking switch pulls
 * the program out from under the CPU, the next fetch halts the machine and
 * the test inspects the aftermath.
 */
#include <string.h>

#include "cpc.h"
#include "dsk.h"
#include "test.h"
#include "tzx.h"

static uint8_t ram[0x20000];
static uint8_t lower_rom[0x4000];
static uint8_t basic_rom[0x4000];
static uint8_t extra_rom[0x4000];
static cpc_t cpc;

static void power_on_with_crtc(uint32_t ram_size, uint8_t crtc_type) {
  memset(ram, 0x76, sizeof ram);
  memset(lower_rom, 0x76, sizeof lower_rom);
  memset(basic_rom, 0, sizeof basic_rom);
  memset(extra_rom, 0, sizeof extra_rom);
  cpc_init(&cpc, ram, ram_size, lower_rom, crtc_type);
  cpc_set_upper_rom(&cpc, 0, basic_rom);
}

static void power_on(uint32_t ram_size) { power_on_with_crtc(ram_size, 0); }

static void rom_program(const uint8_t *code, size_t length) { memcpy(lower_rom, code, length); }

static size_t bank_start(int bank) { return (size_t)bank * 0x4000; }

/* A CRTC register written the way the board writes one, without asking the
   processor to do it. */
static void write_crtc(uint8_t which, uint8_t value) {
  crtc_access(&cpc.crtc, CRTC_CS | crtc_set_data(0, which));
  crtc_access(&cpc.crtc, CRTC_CS | CRTC_RS | crtc_set_data(0, value));
}

static bool run_to_halt(void) {
  for (int ticks = 0; ticks < 10000; ticks++) {
    if (cpc_tick(&cpc) & Z80_HALT) {
      return true;
    }
  }
  return false;
}

static void run_ticks(long count) {
  for (long tick = 0; tick < count; tick++) {
    cpc_tick(&cpc);
  }
}

/* Append a select-and-write pair for one CRTC register. */
static size_t append_crtc_write(uint8_t *program, size_t length, uint8_t number, uint8_t value) {
  program[length++] = 0x01; /* LD BC,&BC00+number */
  program[length++] = number;
  program[length++] = 0xBC;
  program[length++] = 0xED; /* OUT (C),C */
  program[length++] = 0x49;
  program[length++] = 0x01; /* LD BC,&BD00+value */
  program[length++] = value;
  program[length++] = 0xBD;
  program[length++] = 0xED; /* OUT (C),C */
  program[length++] = 0x49;
  return length;
}

/* The standard 50Hz screen, as the firmware programs it: every register of
   its table that is not already zero from reset. */
static size_t append_standard_screen(uint8_t *program, size_t length) {
  length = append_crtc_write(program, length, 0, 63);
  length = append_crtc_write(program, length, 1, 40);
  length = append_crtc_write(program, length, 2, 46);
  length = append_crtc_write(program, length, 3, 0x8E);
  length = append_crtc_write(program, length, 4, 38);
  length = append_crtc_write(program, length, 6, 25);
  length = append_crtc_write(program, length, 7, 30);
  length = append_crtc_write(program, length, 9, 7);
  length = append_crtc_write(program, length, 12, 0x30);
  return length;
}

/* One command byte to the Gate Array. */
static size_t append_gate_array_write(uint8_t *program, size_t length, uint8_t command) {
  program[length++] = 0x01; /* LD BC,&7F00+command */
  program[length++] = command;
  program[length++] = 0x7F;
  program[length++] = 0xED; /* OUT (C),C */
  program[length++] = 0x49;
  return length;
}

static void reset_shows_both_roms_and_the_base_map(void) {
  power_on(sizeof ram);
  lower_rom[0x123] = 0x11;
  basic_rom[0x234] = 0x22;
  ram[0x123] = 0x99;                 /* hidden beneath the lower ROM */
  ram[bank_start(1) + 0x111] = 0x44; /* configuration 0: bank 1 at &4000 */
  ram[bank_start(2) + 0x222] = 0x55; /* bank 2 at &8000 */
  TEST_EQUAL(cpc_peek(&cpc, 0x0123), 0x11);
  TEST_EQUAL(cpc_peek(&cpc, 0xC234), 0x22);
  TEST_EQUAL(cpc_peek(&cpc, 0x4111), 0x44);
  TEST_EQUAL(cpc_peek(&cpc, 0x8222), 0x55);
  TEST_EQUAL(cpc.mmr, 0xC0);
}

static void programs_fetch_from_the_lower_rom(void) {
  power_on(sizeof ram);
  const uint8_t program[] = {0x3E, 0x42, 0x76}; /* LD A,&42 : HALT */
  rom_program(program, sizeof program);
  TEST_CHECK(run_to_halt());
  TEST_EQUAL(cpc.cpu.a, 0x42);
}

static void write_falls_through_the_lower_rom(void) {
  power_on(sizeof ram);
  const uint8_t program[] = {
      0x3E, 0x99,       /* LD A,&99 */
      0x32, 0x02, 0x00, /* LD (&0002),A — into the range the ROM occupies */
      0x76,             /* HALT */
  };
  rom_program(program, sizeof program);
  TEST_CHECK(run_to_halt());
  TEST_EQUAL(ram[0x0002], 0x99);
  TEST_EQUAL(cpc_peek(&cpc, 0x0002), 0x32); /* the read still sees the ROM */
}

static void disabling_the_lower_rom_reveals_ram(void) {
  power_on(sizeof ram);
  ram[0] = 0xA7;
  const uint8_t program[] = {
      0x01, 0x84, 0x7F, /* LD BC,&7F84 — RMR: lower ROM off, upper on */
      0xED, 0x49,       /* OUT (C),C; the next fetch reads RAM and halts */
  };
  rom_program(program, sizeof program);
  TEST_EQUAL(cpc_peek(&cpc, 0), 0x01);
  TEST_CHECK(run_to_halt());
  TEST_EQUAL(cpc_peek(&cpc, 0), 0xA7);
}

static void configuration_maps_the_documented_banks(void) {
  /* The eight configurations, restated from "The Gate Array" MMR table
     independently of the copy remap() holds. */
  static const uint8_t banking[8][4] = {
      {0, 1, 2, 3}, {0, 1, 2, 7}, {4, 5, 6, 7}, {0, 3, 2, 7},
      {0, 4, 2, 3}, {0, 5, 2, 3}, {0, 6, 2, 3}, {0, 7, 2, 3},
  };
  for (int configuration = 0; configuration < 8; configuration++) {
    power_on(sizeof ram);
    for (int bank = 0; bank < 8; bank++) {
      ram[bank_start(bank)] = (uint8_t)(0xB0 + bank);
    }
    const uint8_t program[] = {
        0x01, (uint8_t)(0xC0 + configuration),
        0x7F,       /* LD BC,&7FC0+c */
        0xED, 0x49, /* OUT (C),C — the PAL banks */
        0x0E, 0x8C, /* LD C,&8C */
        0xED, 0x49, /* OUT (C),C — RMR: both ROMs off; the next fetch halts */
    };
    rom_program(program, sizeof program);
    TEST_CHECK(run_to_halt());
    for (int quadrant = 0; quadrant < 4; quadrant++) {
      TEST_EQUAL(cpc_peek(&cpc, (uint16_t)(quadrant * 0x4000)),
                 0xB0 + banking[configuration][quadrant]);
    }
  }
}

static void write_reaches_the_configured_bank(void) {
  power_on(sizeof ram);
  const uint8_t program[] = {
      0x01, 0xC4, 0x7F, /* LD BC,&7FC4 — configuration 4: bank 4 at &4000 */
      0xED, 0x49,       /* OUT (C),C */
      0x3E, 0x5A,       /* LD A,&5A */
      0x32, 0x00, 0x40, /* LD (&4000),A */
      0x76,             /* HALT */
  };
  rom_program(program, sizeof program);
  TEST_CHECK(run_to_halt());
  TEST_EQUAL(ram[bank_start(4)], 0x5A);
  TEST_EQUAL(ram[bank_start(1)], 0x76); /* bank 1, now hidden, untouched */
}

static void upper_rom_selects_and_absent_numbers_fall_back(void) {
  power_on(sizeof ram);
  cpc_set_upper_rom(&cpc, 7, extra_rom);
  basic_rom[0x10] = 0xBA;
  extra_rom[0x10] = 0xE7;
  const uint8_t select_seven[] = {
      0x01, 0x07, 0xDF, /* LD BC,&DF07 */
      0xED, 0x49,       /* OUT (C),C */
      0x76,             /* HALT */
  };
  rom_program(select_seven, sizeof select_seven);
  TEST_CHECK(run_to_halt());
  TEST_EQUAL(cpc_peek(&cpc, 0xC010), 0xE7);

  power_on(sizeof ram);
  cpc_set_upper_rom(&cpc, 7, extra_rom);
  basic_rom[0x10] = 0xBA;
  const uint8_t select_absent[] = {
      0x01, 0x2A, 0xDF, /* LD BC,&DF2A — ROM &2A is not fitted */
      0xED, 0x49,       /* OUT (C),C */
      0x76,             /* HALT */
  };
  rom_program(select_absent, sizeof select_absent);
  TEST_CHECK(run_to_halt());
  TEST_EQUAL(cpc_peek(&cpc, 0xC010), 0xBA);
}

static void an_empty_upper_socket_reads_high(void) {
  memset(ram, 0, sizeof ram);
  memset(lower_rom, 0x76, sizeof lower_rom);
  cpc_init(&cpc, ram, sizeof ram, lower_rom, 0);
  TEST_EQUAL(cpc_peek(&cpc, 0xC000), 0xFF);
  TEST_EQUAL(cpc_peek(&cpc, 0xFFFF), 0xFF);
  const uint8_t program[] = {
      0x3A, 0x00, 0xC0, /* LD A,(&C000) */
      0x32, 0x00, 0x40, /* LD (&4000),A */
      0x76,             /* HALT */
  };
  rom_program(program, sizeof program);
  TEST_CHECK(run_to_halt());
  TEST_EQUAL(ram[bank_start(1)], 0xFF);

  memset(ram, 0, sizeof ram);
  memset(lower_rom, 0x76, sizeof lower_rom);
  cpc_init(&cpc, ram, sizeof ram, lower_rom, 0);
  const uint8_t select_absent[] = {
      0x01, 0x07, 0xDF, /* LD BC,&DF07 — ROM 7 is not fitted, nor is ROM 0 */
      0xED, 0x49,       /* OUT (C),C */
      0x3A, 0x00, 0xC0, /* LD A,(&C000) */
      0x32, 0x00, 0x40, /* LD (&4000),A */
      0x76,             /* HALT */
  };
  rom_program(select_absent, sizeof select_absent);
  TEST_CHECK(run_to_halt());
  TEST_EQUAL(cpc_peek(&cpc, 0xC000), 0xFF);
  TEST_EQUAL(ram[bank_start(1)], 0xFF);
}

static void a_64k_machine_ignores_banking_commands(void) {
  power_on(0x10000);
  ram[bank_start(1) + 0x20] = 0x64;
  const uint8_t program[] = {
      0x01, 0xC2, 0x7F, /* LD BC,&7FC2 — configuration 2, were a PAL fitted */
      0xED, 0x49,       /* OUT (C),C */
      0x76,             /* HALT */
  };
  rom_program(program, sizeof program);
  TEST_CHECK(run_to_halt());
  TEST_EQUAL(cpc.mmr, 0xC0);
  TEST_EQUAL(cpc_peek(&cpc, 0x4020), 0x64);
}

static void one_write_reaches_every_device_its_address_selects(void) {
  power_on(sizeof ram);
  cpc_fit_disc_interface(&cpc, true);
  const uint8_t program[] = {
      0x01, 0x00, 0x00, /* LD BC,&0000 — A15=0 for the PAL, A13=0 for the latch */
      0x3E, 0xC1,       /* LD A,&C1 */
      0xED, 0x79,       /* OUT (C),A */
      0x76,             /* HALT */
  };
  rom_program(program, sizeof program);
  TEST_CHECK(run_to_halt());
  TEST_EQUAL(cpc.mmr, 0xC1);
  TEST_EQUAL(cpc.upper_rom_number, 0xC1);
  TEST_CHECK(cpc.gate_array.lower_rom_enabled);
  TEST_CHECK(cpc.gate_array.upper_rom_enabled);
  /* A14 is low too, so the CRTC heard the same write as a select. */
  TEST_EQUAL(cpc.crtc.address_register, 0xC1 & 0x1F);
  /* A11 is low with A9 and A8, which is the 8255's port A; A10, A8 and A7
     are low, which is the disc interface's motor, bit 0 of the byte. */
  TEST_EQUAL(cpc.ppi.output[PPI_PORT_A], 0xC1);
  TEST_CHECK(cpc.drive_motor);
}

static void the_gate_array_needs_address_bit_14(void) {
  power_on(sizeof ram);
  const uint8_t program[] = {
      0x01, 0x00, 0x00, /* LD BC,&0000 — not a Gate Array address */
      0x3E, 0x8C,       /* LD A,&8C — an RMR command, both ROMs off */
      0xED, 0x79,       /* OUT (C),A */
      0x76,             /* HALT */
  };
  rom_program(program, sizeof program);
  TEST_CHECK(run_to_halt());
  TEST_CHECK(cpc.gate_array.lower_rom_enabled);
  TEST_CHECK(cpc.gate_array.upper_rom_enabled);
  TEST_EQUAL(cpc_peek(&cpc, 0), 0x01); /* still the ROM's first byte */
}

static void the_crtc_learns_the_firmware_table(void) {
  power_on(sizeof ram);
  /* The values the 6128 firmware programs after boot, written 15 down to 0
     the way the ROM writes them (Compendium ch. 4.1; observed in our own
     boot trace). */
  static const uint8_t table[16] = {63, 40, 46, 0x8E, 38, 0, 25, 30, 0, 7, 0, 0, 48, 0x00, 0xC0, 0};
  uint8_t program[161];
  size_t length = 0;
  for (int number = 15; number >= 0; number--) {
    length = append_crtc_write(program, length, (uint8_t)number, table[number]);
  }
  program[length++] = 0x76; /* HALT */
  rom_program(program, length);
  TEST_CHECK(run_to_halt());
  for (int number = 0; number < 14; number++) {
    TEST_EQUAL(cpc.crtc.registers[number], table[number]);
  }
  /* R14 is six bits wide: the firmware's &C0 falls off the ends. */
  TEST_EQUAL(cpc.crtc.registers[14], 0);
}

static void the_cpu_reads_the_crtc_back(void) {
  power_on(sizeof ram);
  const uint8_t program[] = {
      0x01, 0x0C, 0xBC, /* LD BC,&BC0C — select R12 */
      0xED, 0x49,       /* OUT (C),C */
      0x01, 0x30, 0xBD, /* LD BC,&BD30 — R12 = &30 */
      0xED, 0x49,       /* OUT (C),C */
      0x01, 0x00, 0xBF, /* LD BC,&BF00 — the read port */
      0xED, 0x78,       /* IN A,(C) */
      0x76,             /* HALT */
  };
  rom_program(program, sizeof program);
  TEST_CHECK(run_to_halt());
  TEST_EQUAL(cpc.cpu.a, 0x30);
}

static void a_machine_tick_is_a_quarter_character(void) {
  power_on(sizeof ram);
  const uint8_t program[] = {
      0x01, 0x00, 0xBC, /* LD BC,&BC00 — select R0 */
      0xED, 0x49,       /* OUT (C),C */
      0x01, 0x3F, 0xBD, /* LD BC,&BD3F — R0 = 63 */
      0xED, 0x49,       /* OUT (C),C */
      0x76,             /* HALT */
  };
  rom_program(program, sizeof program);
  TEST_CHECK(run_to_halt());
  uint8_t c0_at_halt = cpc.crtc.c0;
  for (int tick = 0; tick < 4 * 64; tick++) {
    cpc_tick(&cpc);
  }
  /* 256 CPU ticks are 64 characters: one whole scanline, C0 back where it
     stood. */
  TEST_EQUAL(cpc.crtc.c0, c0_at_halt);
}

static void pens_and_inks_reach_the_gate_array(void) {
  power_on(sizeof ram);
  const uint8_t program[] = {
      0x01, 0x05, 0x7F, /* LD BC,&7F05 — PENR: pen 5 */
      0xED, 0x49,       /* OUT (C),C */
      0x01, 0x54, 0x7F, /* LD BC,&7F54 — INKR: colour &14 */
      0xED, 0x49,       /* OUT (C),C */
      0x01, 0x10, 0x7F, /* LD BC,&7F10 — PENR: the border */
      0xED, 0x49,       /* OUT (C),C */
      0x01, 0x4B, 0x7F, /* LD BC,&7F4B — INKR: colour &0B */
      0xED, 0x49,       /* OUT (C),C */
      0x76,             /* HALT */
  };
  rom_program(program, sizeof program);
  TEST_CHECK(run_to_halt());
  TEST_EQUAL(cpc.gate_array.inks[5], 0x14);
  TEST_EQUAL(cpc.gate_array.inks[16], 0x0B);
}

static void the_gate_array_interrupts_six_times_a_frame(void) {
  power_on(sizeof ram);
  /* The interrupt handler, at the mode-1 vector inside our fabricated
     ROM. */
  const uint8_t handler[] = {
      0x3C, /* INC A — count the interrupt */
      0xFB, /* EI */
      0xC9, /* RET */
  };
  memcpy(lower_rom + 0x38, handler, sizeof handler);
  uint8_t body[200];
  size_t length = 0;
  body[length++] = 0x31; /* LD SP,&C000 — the stack must live below the
                            upper ROM: pushes fall through to RAM anywhere,
                            but pops beneath an enabled ROM read the ROM */
  body[length++] = 0x00;
  body[length++] = 0xC0;
  length = append_standard_screen(body, length);
  body[length++] = 0xAF; /* XOR A */
  body[length++] = 0xED; /* IM 1 */
  body[length++] = 0x56;
  body[length++] = 0xFB; /* EI */
  body[length++] = 0x76; /* HALT */
  body[length++] = 0x18; /* JR back to the HALT */
  body[length++] = 0xFD;
  memcpy(lower_rom + 0x100, body, length);
  const uint8_t entry[] = {0xC3, 0x00, 0x01}; /* JP &0100 */
  memcpy(lower_rom, entry, sizeof entry);
  /* Two and a half frames of 312 lines at 256 T-states the line: at 300Hz
     that is 14 or 15 interrupts. */
  run_ticks(200000);
  TEST_CHECK(cpc.cpu.a >= 12 && cpc.cpu.a <= 16);
}

/* Ch. 27.6's diagrams, read for every type. The HSYNC begins where C0 meets
   R2 and runs R3 characters; the interrupt falls one character after it
   ends, which ch. 27.6.2 states as R3+1 microseconds after C0 reaches R2 —
   15 for an R3 of 14, 9 for 8, 2 for 1. An R3 of 0 is no HSYNC at all on
   types 0 and 1, and ch. 27.6.3 says of it only "No interruption"; types 2,
   3 and 4 read it as sixteen, ch. 27.6.4 drawing 17. And the two ASICs are
   a character later throughout: "the HSYNC begins at the start of the display
   by the GATE ARRAY of the CRTC character corresponding to C0=R2", so that
   "an interrupt occurs 1 µsec later on CRTC's 3 and 4 than on the other
   CRTC's" — 16, 10, 3 and 18 in ch. 27.6.5 (ch. 27.6.1). Inside that
   character the request rises on the processor's second cycle behind a Gate
   Array and on its first, the character clock, behind the two ASICs, whose
   line sync's black ch. 14.9 draws ending in the first of those cycles where
   a type 0's ends in the second (cpc.c). */
static void the_interrupt_falls_a_character_after_the_hsync(void) {
  static const struct {
    uint8_t type;
    uint8_t r3;
    int characters_after_r2; /* -1 where the diagram expects none at all */
  } widths[] = {
      {0, 14, 15}, {0, 8, 9},   {0, 1, 2},   {0, 0, -1}, {1, 14, 15}, {1, 8, 9},   {1, 1, 2},
      {1, 0, -1},  {2, 14, 15}, {2, 8, 9},   {2, 1, 2},  {2, 0, 17},  {3, 14, 16}, {3, 8, 10},
      {3, 1, 3},   {3, 0, 18},  {4, 14, 16}, {4, 8, 10}, {4, 1, 3},   {4, 0, 18},
  };
  static const uint8_t hsync_at = 8; /* R2, as the diagram draws it */

  for (size_t index = 0; index < sizeof widths / sizeof widths[0]; index++) {
    power_on_with_crtc(sizeof ram, widths[index].type);
    /* The ROM is filled with HALT, so the processor stops at the first
       instruction and never acknowledges what the Gate Array raises. */
    TEST_CHECK(run_to_halt());
    static const uint8_t frame[][2] = {{0, 63}, {1, 40}, {4, 38}, {6, 25}, {7, 30}, {9, 7}};
    for (size_t entry = 0; entry < sizeof frame / sizeof frame[0]; entry++) {
      write_crtc(frame[entry][0], frame[entry][1]);
    }
    write_crtc(2, hsync_at);
    write_crtc(3, widths[index].r3);

    int risen_at = -1;
    int risen_on_quarter = -1;
    for (long tick = 0; tick < 400000 && risen_at < 0; tick++) {
      bool standing = cpc.gate_array.interrupt_request;
      cpc_tick(&cpc);
      if (!standing && cpc.gate_array.interrupt_request) {
        risen_at = cpc.crtc.c0;
        risen_on_quarter = cpc.gate_array.cpu_phase;
      }
    }
    TEST_EQUAL(risen_at, widths[index].characters_after_r2 < 0
                             ? -1
                             : hsync_at + widths[index].characters_after_r2);
    if (risen_at >= 0) {
      TEST_EQUAL(risen_on_quarter, widths[index].type >= 3 ? 0 : 1);
    }
  }
}

/* Behind the two ASICs the frame sync is handed over a character late along
   with the line sync — "the entirety of what is sent by the CRTC to the GATE
   ARRAY" delayed alike (ch. 7.1) — so the two reach the Gate Array in the
   order they leave the chip. That order is what decides the frame's check:
   an HSYNC that ends on a line's last character, before a VSYNC begins on the
   next, is not among the two HSYNCs after it (ch. 27.3.2). Where R2+R3 is R0
   the check falls on the same line behind an ASIC as behind a Gate Array,
   and would come a line early were the line sync alone held back. */
static void the_frame_check_falls_on_the_same_line_behind_an_asic(void) {
  static const uint8_t types[] = {0, 3, 4};
  int check_line[3] = {-1, -1, -1};
  for (size_t index = 0; index < sizeof types; index++) {
    power_on_with_crtc(sizeof ram, types[index]);
    TEST_CHECK(run_to_halt());
    static const uint8_t frame[][2] = {{0, 63}, {1, 40}, {2, 49}, {3, 0x8E},
                                       {4, 38}, {6, 25}, {7, 30}, {9, 7}};
    for (size_t setting = 0; setting < sizeof frame / sizeof frame[0]; setting++) {
      write_crtc(frame[setting][0], frame[setting][1]);
    }
    /* The check clears the counter whether or not it raises an interrupt,
       so it is read off the counter going to 0 from anything but 51, which is
       its ordinary wrap. A frame of 312 lines is six of 52, so every check
       after the first finds it at 51, and the first is the one read. */
    bool vsync_seen = false;
    for (long tick = 0; tick < 400000 && check_line[index] < 0; tick++) {
      bool vsync_before = cpc.crtc.vsync;
      uint8_t counted = cpc.gate_array.r52;
      cpc_tick(&cpc);
      if (!vsync_before && cpc.crtc.vsync) {
        vsync_seen = true;
      }
      if (vsync_seen && cpc.gate_array.r52 == 0 && counted != 0 && counted != 51) {
        check_line[index] = cpc.crtc.c4 * 8 + cpc.crtc.c9;
      }
    }
    TEST_CHECK(check_line[index] >= 0);
  }
  TEST_EQUAL(check_line[1], check_line[0]);
  TEST_EQUAL(check_line[2], check_line[0]);
}

static void an_unheard_interrupt_is_held(void) {
  power_on(sizeof ram);
  uint8_t body[200];
  size_t length = append_standard_screen(body, 0);
  body[length++] = 0x76; /* HALT, interrupts never enabled */
  memcpy(lower_rom + 0x100, body, length);
  const uint8_t entry[] = {0xC3, 0x00, 0x01}; /* JP &0100 */
  memcpy(lower_rom, entry, sizeof entry);
  run_ticks(100000);
  TEST_CHECK(cpc.cpu.halted);
  TEST_CHECK(cpc.gate_array.interrupt_request); /* maintained, unheard */
}

static uint8_t framebuffer[CPC_FRAMEBUFFER_WIDTH * CPC_FRAMEBUFFER_HEIGHT];

/* Fill the screen with a full-brightness pattern, program the standard
   screen in mode 2, and run frames. Pen 1 is the only ink of its colour on
   the tube, so where it lands is where the display is. */
static void draw_a_full_screen_with_crtc(uint8_t crtc_type) {
  power_on_with_crtc(sizeof ram, crtc_type);
  memset(framebuffer, 0xEE, sizeof framebuffer); /* no colour code is &EE */
  memset(ram + 0xC000, 0xFF, 0x4000);
  cpc_connect_monitor(&cpc, framebuffer);
  uint8_t body[200];
  size_t length = append_standard_screen(body, 0);
  length = append_gate_array_write(body, length, 0x00); /* PENR: pen 0 */
  length = append_gate_array_write(body, length, 0x40 | GATE_ARRAY_BLACK);
  length = append_gate_array_write(body, length, 0x01);      /* PENR: pen 1 */
  length = append_gate_array_write(body, length, 0x40 | 11); /* bright white */
  length = append_gate_array_write(body, length, 0x10);      /* PENR: border */
  length = append_gate_array_write(body, length, 0x40 | 4);  /* blue */
  length = append_gate_array_write(body, length, 0x8A);      /* RMR: mode 2 */
  body[length++] = 0x18;                                     /* JR $ */
  body[length++] = 0xFE;
  rom_program(body, length);
  run_ticks(3 * CPC_TICKS_PER_STANDARD_FRAME);
}

static void draw_a_full_screen(void) { draw_a_full_screen_with_crtc(0); }

static void the_display_lands_where_the_syncs_put_it(void) {
  for (uint8_t type = 0; type < 5; type++) {
    draw_a_full_screen_with_crtc(type);
    int left = CPC_FRAMEBUFFER_WIDTH;
    int right = -1;
    int top = CPC_FRAMEBUFFER_HEIGHT;
    int bottom = -1;
    long white = 0;
    for (int y = 0; y < CPC_FRAMEBUFFER_HEIGHT; y++) {
      for (int x = 0; x < CPC_FRAMEBUFFER_WIDTH; x++) {
        if (framebuffer[(size_t)y * CPC_FRAMEBUFFER_WIDTH + x] != 11) {
          continue;
        }
        white++;
        if (x < left) {
          left = x;
        }
        if (x > right) {
          right = x;
        }
        if (y < top) {
          top = y;
        }
        if (y > bottom) {
          bottom = y;
        }
      }
    }
    /* 40 characters of 16 pixel clocks, 25 rows of 8 lines. */
    TEST_EQUAL(white, 640L * 200L);
    TEST_EQUAL(right - left + 1, 640);
    TEST_EQUAL(bottom - top + 1, 200);
    /* The beam starts its line when the Gate Array's sync does, two
       characters after the CRTC's HSYNC at R2=46, and the picture arrives a
       microsecond behind the address that fetched it. Behind the two ASICs the
       sync is handed over a character late, "at the start of the display"
       (ch. 27.6.1), and the picture sits that character further left, as
       ch. 15.1 has a type 4's on the monitor of a type 0, 1 or 2 machine. */
    int sync_late = type == 3 || type == 4 ? 1 : 0;
    TEST_EQUAL(left, (64 - 48 + 1 - sync_late) * 16);
    /* The beam's rows begin 48 characters into the CRTC's lines, so a line's
       display falls in the row its predecessor opened. */
    TEST_EQUAL(top, 70);
  }
}

/* The border byte ch. 17.6.2 puts at the end of a line R1 never reached has
   to reach the screen, not merely the pins: the Gate Array draws the two
   bytes of a character as the display enable found each of them. R1 one
   above R0 is the chapter's own case, and mode 2 with the screen full of
   ones paints a displayed byte in pen 1 and a bordered one in the border's
   own ink. */
static void the_border_byte_reaches_the_screen(void) {
  power_on(sizeof ram);
  memset(framebuffer, 0xEE, sizeof framebuffer);
  memset(ram + 0xC000, 0xFF, 0x4000);
  cpc_connect_monitor(&cpc, framebuffer);
  uint8_t body[200];
  size_t length = append_standard_screen(body, 0);
  length = append_crtc_write(body, length, 1, 64); /* R1 one above R0 */
  length = append_gate_array_write(body, length, 0x01);
  length = append_gate_array_write(body, length, 0x40 | 11); /* pen 1 white */
  length = append_gate_array_write(body, length, 0x10);
  length = append_gate_array_write(body, length, 0x40 | 4); /* border blue */
  length = append_gate_array_write(body, length, 0x8A);     /* RMR: mode 2 */
  body[length++] = 0x18;
  body[length++] = 0xFE;
  rom_program(body, length);
  run_ticks(3 * CPC_TICKS_PER_STANDARD_FRAME);

  /* A line well inside the frame. The display runs 64 characters where it
     ran 40, so the last of them ends 384 samples further right; its second
     byte is the eight samples before that. */
  const int row = 150 * CPC_FRAMEBUFFER_WIDTH;
  TEST_EQUAL(framebuffer[row + 912 + 384 - 9], 11); /* the first byte, shown */
  TEST_EQUAL(framebuffer[row + 912 + 384 - 1], 4);  /* the second, border */
  TEST_EQUAL(framebuffer[row + 912 + 384 - 8], 4);
}

/* A colour written to the Gate Array reaches the character it displays in the
   microsecond of the write part of the way in: from that character's second
   byte on types 0, 1, 2 and 4, and half way through its first on type 3, the
   samples before keeping the old colour (ch. 9.2.2). Mode 2 with characters
   alternately all pen 1 and all pen 0 shows the grid, and a loop a line long
   writes pen 1's ink blue and white again, so every edge between the two that
   falls inside a pen 1 character falls that far into it. */
static void a_colour_reaches_the_character_on_display_part_of_the_way_in(void) {
  for (uint8_t type = 0; type < 5; type++) {
    int into_a_character = -1;
    for (int phase = 0; phase < 2; phase++) {
      power_on_with_crtc(sizeof ram, type);
      memset(framebuffer, 0xEE, sizeof framebuffer);
      for (size_t address = 0xC000; address < 0x10000; address++) {
        ram[address] = ((address >> 1) & 1) == 0 ? 0xFF : 0x00;
      }
      cpc_connect_monitor(&cpc, framebuffer);
      uint8_t body[200];
      size_t length = append_standard_screen(body, 0);
      length = append_gate_array_write(body, length, 0x00); /* PENR: pen 0 */
      length = append_gate_array_write(body, length, 0x40 | GATE_ARRAY_BLACK);
      length = append_gate_array_write(body, length, 0x10); /* PENR: border */
      length = append_gate_array_write(body, length, 0x40 | GATE_ARRAY_BLACK);
      length = append_gate_array_write(body, length, 0x01);       /* PENR: pen 1 */
      length = append_gate_array_write(body, length, 0x40 | 11);  /* bright white */
      length = append_gate_array_write(body, length, 0x8A);       /* RMR: mode 2 */
      const uint8_t registers[] = {0x01, 0x44, 0x7F, 0x1E, 0x4B}; /* LD BC,&7F44; LD E,&4B */
      memcpy(body + length, registers, sizeof registers);
      length += sizeof registers;
      for (int nop = 0; nop < phase; nop++) {
        body[length++] = 0x00;
      }
      /* Sixty-four microseconds: two OUTs of four, fifty-three NOPs and a JR of
         three. */
      size_t loop = length;
      body[length++] = 0xED; /* OUT (C),C: blue */
      body[length++] = 0x49;
      memset(body + length, 0x00, 26);
      length += 26;
      body[length++] = 0xED; /* OUT (C),E: white */
      body[length++] = 0x59;
      memset(body + length, 0x00, 27);
      length += 27;
      body[length++] = 0x18; /* JR loop */
      body[length] = (uint8_t)(loop - (length + 1));
      length++;
      rom_program(body, length);
      run_ticks(3 * CPC_TICKS_PER_STANDARD_FRAME);

      const uint8_t *line = framebuffer + (size_t)150 * CPC_FRAMEBUFFER_WIDTH;
      for (int x = 1; x < CPC_FRAMEBUFFER_WIDTH; x++) {
        bool edge = (line[x] == 4 && line[x - 1] == 11) || (line[x] == 11 && line[x - 1] == 4);
        if (!edge) {
          continue;
        }
        int start = x - 1;
        while (start > 0 && (line[start - 1] == 4 || line[start - 1] == 11)) {
          start--;
        }
        into_a_character = x - start;
        TEST_EQUAL(into_a_character, type == 3 ? 4 : 8);
      }
    }
    TEST_EQUAL(into_a_character, type == 3 ? 4 : 8);
  }
}

static void the_border_surrounds_the_display(void) {
  draw_a_full_screen();
  TEST_EQUAL(framebuffer[70 * CPC_FRAMEBUFFER_WIDTH + 271], 4);  /* left of it */
  TEST_EQUAL(framebuffer[70 * CPC_FRAMEBUFFER_WIDTH + 912], 4);  /* right of it */
  TEST_EQUAL(framebuffer[69 * CPC_FRAMEBUFFER_WIDTH + 272], 4);  /* above it */
  TEST_EQUAL(framebuffer[270 * CPC_FRAMEBUFFER_WIDTH + 272], 4); /* below it */
}

static void the_beam_sweeps_every_line_below_the_flyback(void) {
  draw_a_full_screen();
  /* Rows 0 to 25 hold the frame flyback, where the beam's path is not a
     full line and its corners are never swept — as on a tube, and blanked
     black in any case. Everything below is covered edge to edge. */
  long unpainted = 0;
  for (int y = 26; y < CPC_FRAMEBUFFER_HEIGHT; y++) {
    for (int x = 0; x < CPC_FRAMEBUFFER_WIDTH; x++) {
      if (framebuffer[(size_t)y * CPC_FRAMEBUFFER_WIDTH + x] == 0xEE) {
        unpainted++;
      }
    }
  }
  TEST_EQUAL(unpainted, 0);
}

static void the_screen_is_read_from_the_base_ram_alone(void) {
  draw_a_full_screen();
  /* Bank in the extension over &C000 and blank what the CPU now sees
     there: the video hardware keeps reading the base 64K underneath. */
  uint8_t body[200];
  size_t length = append_gate_array_write(body, 0, 0xC2); /* MMR: banks 4-7 */
  body[length++] = 0x18;
  body[length++] = 0xFE;
  memcpy(lower_rom, body, length);
  cpc.cpu.pc = 0;
  memset(ram + bank_start(7), 0x00, 0x4000);
  memset(framebuffer, 0xEE, sizeof framebuffer);
  run_ticks(2 * CPC_TICKS_PER_STANDARD_FRAME);
  TEST_EQUAL(framebuffer[71 * CPC_FRAMEBUFFER_WIDTH + 272], 11);
}

/* One OUT to a PPI port: LD BC,&Fx00+value; OUT (C),C. */
static size_t append_ppi_write(uint8_t *program, size_t length, uint8_t port, uint8_t value) {
  program[length++] = 0x01;
  program[length++] = value;
  program[length++] = port;
  program[length++] = 0xED;
  program[length++] = 0x49;
  return length;
}

/* The keyboard scan exactly as cpctech documents it: name register 14, go
   inactive, turn port A around, choose a line, read, turn back. */
static void the_documented_scan_reads_a_line(void) {
  power_on(sizeof ram);
  keyboard_press(&cpc.keyboard, CPC_KEY(6, 3)); /* T */
  uint8_t body[80];
  size_t length = 0;
  length = append_ppi_write(body, length, 0xF7, 0x82); /* port A output */
  length = append_ppi_write(body, length, 0xF4, 14);   /* the register index */
  length = append_ppi_write(body, length, 0xF6, 0xC0); /* select it */
  length = append_ppi_write(body, length, 0xF6, 0x00); /* inactive */
  length = append_ppi_write(body, length, 0xF7, 0x92); /* port A input */
  length = append_ppi_write(body, length, 0xF6, 0x06); /* line 6 */
  length = append_ppi_write(body, length, 0xF6, 0x46); /* read, line 6 */
  body[length++] = 0x01;                               /* LD BC,&F400 */
  body[length++] = 0x00;
  body[length++] = 0xF4;
  body[length++] = 0xED; /* IN A,(C) */
  body[length++] = 0x78;
  body[length++] = 0x76; /* HALT */
  rom_program(body, length);
  TEST_CHECK(run_to_halt());
  TEST_EQUAL(cpc.cpu.a, 0xF7); /* bit 3 down, the rest released */
}

/* One PSG write as cpctech's write_to_psg makes it: the address to port
   A, select, inactive, the byte to port A, write, inactive. Port A must be
   an output. */
static size_t append_psg_write(uint8_t *program, size_t length, uint8_t address, uint8_t value) {
  length = append_ppi_write(program, length, 0xF4, address);
  length = append_ppi_write(program, length, 0xF6, 0xC0);
  length = append_ppi_write(program, length, 0xF6, 0x00);
  length = append_ppi_write(program, length, 0xF4, value);
  length = append_ppi_write(program, length, 0xF6, 0x80);
  length = append_ppi_write(program, length, 0xF6, 0x00);
  return length;
}

/* "A valid high order address latches the register address" (GI's data
   manual, §2.1.1): 16 is not one, and on the die it takes PSG_SEL low
   (ay38910.h), so the write after it reaches no register, and register 0 keeps
   the &11 written before. */
static void a_psg_address_above_fifteen_writes_no_register(void) {
  power_on(sizeof ram);
  uint8_t body[80];
  size_t length = 0;
  length = append_ppi_write(body, length, 0xF7, 0x82);
  length = append_psg_write(body, length, 0, 0x11);
  length = append_psg_write(body, length, 16, 0x55);
  body[length++] = 0x76;
  rom_program(body, length);
  TEST_CHECK(run_to_halt());
  for (int index = 0; index < 16; index++) {
    TEST_EQUAL(cpc.psg.registers[index], index == 0 ? 0x11 : 0);
  }
}

/* The scan of the_documented_scan_reads_a_line with register 14 named as
   30: the chip is left unselected and drives nothing, and port A, an input,
   reads the &FF its pins go to (ppi.h). Real machines agree, by the notes
   beside two tests Kevin Thacker's ACID psg.asm leaves disabled
   (https://github.com/floooh/emu-info/tree/93d132f/tests/cpc/acid/psg):
   CPCs with CRTC types 1 and 2 ("on type 1, expected c0-ff got ff", "on
   type 2: got ff") from addresses &F0 to &FF, the only ones that test tries, and a Plus reads "rest
   ff" from every address past 15; a KC Compact reads something else. */
static void an_unselected_psg_reads_high_through_the_8255(void) {
  power_on(sizeof ram);
  keyboard_press(&cpc.keyboard, CPC_KEY(6, 3));
  uint8_t body[80];
  size_t length = 0;
  length = append_ppi_write(body, length, 0xF7, 0x82);
  length = append_ppi_write(body, length, 0xF4, 30);
  length = append_ppi_write(body, length, 0xF6, 0xC0);
  length = append_ppi_write(body, length, 0xF6, 0x00);
  length = append_ppi_write(body, length, 0xF7, 0x92);
  length = append_ppi_write(body, length, 0xF6, 0x46);
  body[length++] = 0x01;
  body[length++] = 0x00;
  body[length++] = 0xF4;
  body[length++] = 0xED;
  body[length++] = 0x78;
  body[length++] = 0x76;
  rom_program(body, length);
  TEST_CHECK(run_to_halt());
  TEST_EQUAL(cpc.cpu.a, 0xFF);
}

static void an_unpressed_keyboard_reads_high_through_the_chips(void) {
  power_on(sizeof ram);
  uint8_t body[80];
  size_t length = 0;
  length = append_ppi_write(body, length, 0xF7, 0x82);
  length = append_ppi_write(body, length, 0xF4, 14);
  length = append_ppi_write(body, length, 0xF6, 0xC0);
  length = append_ppi_write(body, length, 0xF6, 0x00);
  length = append_ppi_write(body, length, 0xF7, 0x92);
  length = append_ppi_write(body, length, 0xF6, 0x42); /* read, line 2 */
  body[length++] = 0x01;
  body[length++] = 0x00;
  body[length++] = 0xF4;
  body[length++] = 0xED;
  body[length++] = 0x78;
  body[length++] = 0x76;
  rom_program(body, length);
  TEST_CHECK(run_to_halt());
  TEST_EQUAL(cpc.cpu.a, 0xFF);
}

static void port_b_carries_the_links_and_the_vsync(void) {
  power_on(sizeof ram);
  const uint8_t program[] = {
      0x01, 0x00, 0xF5, /* LD BC,&F500 — port B */
      0xED, 0x78,       /* IN A,(C) */
      0x76,             /* HALT */
  };
  rom_program(program, sizeof program);
  TEST_CHECK(run_to_halt());
  /* 50Hz and Amstrad, and nothing on the cassette, the printer or the
     expansion port, which is the #5E Shaker's D (R) names for such a
     machine. Bit 0 is the CRTC's VSYNC passed straight through, whatever it
     happens to be: an unprogrammed CRTC has R7 at zero and so never leaves
     its VSYNC, which is a degenerate frame but a real one. */
  TEST_EQUAL(cpc.cpu.a & 0xE0, 0x40);
  TEST_EQUAL(cpc.cpu.a & 0x10, 0x10);
  TEST_EQUAL((cpc.cpu.a >> 1) & 0x07, CPC_MANUFACTURER_AMSTRAD);
  TEST_EQUAL(cpc.cpu.a & 0x01, (cpc.crtc_pins & CRTC_VSYNC) ? 1 : 0);

  power_on(sizeof ram);
  cpc_set_links(&cpc, false, 5); /* 60Hz, Schneider */
  rom_program(program, sizeof program);
  TEST_CHECK(run_to_halt());
  TEST_EQUAL(cpc.cpu.a & 0x10, 0);
  TEST_EQUAL((cpc.cpu.a >> 1) & 0x07, 5);
  /* The three that answer no link at all stand where they stood. */
  TEST_EQUAL(cpc.cpu.a & 0xE0, 0x40);
}

static void port_b_follows_the_crtc_into_vsync(void) {
  power_on(sizeof ram);
  uint8_t body[200];
  size_t length = append_standard_screen(body, 0);
  /* Poll port B until VSYNC arrives, then halt. */
  size_t loop = length;
  body[length++] = 0x01; /* LD BC,&F500 */
  body[length++] = 0x00;
  body[length++] = 0xF5;
  body[length++] = 0xED; /* IN A,(C) */
  body[length++] = 0x78;
  body[length++] = 0xE6; /* AND 1 */
  body[length++] = 0x01;
  body[length++] = 0x28; /* JR Z,loop */
  uint8_t displacement = (uint8_t)(loop - (length + 1));
  body[length++] = displacement;
  body[length++] = 0x76; /* HALT */
  rom_program(body, length);
  for (int ticks = 0; ticks < 400000; ticks++) {
    if (cpc_tick(&cpc) & Z80_HALT) {
      break;
    }
  }
  TEST_CHECK(cpc.cpu.halted);
  TEST_CHECK((cpc.crtc_pins & CRTC_VSYNC) != 0);
}

/* Behind the two ASICs the Gate Array follows the frame sync a character late
   (cpc.c), and port B still carries the chip's own: ch. 27.6's diagrams count
   C0vs from the VSYNC a program reads. A poll eleven microseconds round walks
   three microseconds a frame against a frame of 19968, so within eleven
   frames some read lands on a character where the two disagree. A read
   spans several ticks, and each is checked. */
static void port_b_reads_the_chips_own_vsync_behind_an_asic(void) {
  static const uint8_t types[] = {3, 4};
  for (size_t index = 0; index < sizeof types; index++) {
    power_on_with_crtc(sizeof ram, types[index]);
    uint8_t body[200];
    size_t length = append_standard_screen(body, 0);
    body[length++] = 0x01; /* LD BC,&F500 */
    body[length++] = 0x00;
    body[length++] = 0xF5;
    size_t loop = length;
    body[length++] = 0xED; /* IN A,(C): four microseconds */
    body[length++] = 0x78;
    for (int nop = 0; nop < 4; nop++) {
      body[length++] = 0x00; /* NOP: one */
    }
    body[length++] = 0x18; /* JR loop: three */
    uint8_t displacement = (uint8_t)(loop - (length + 1));
    body[length++] = displacement;
    rom_program(body, length);
    int ticks_read_wrong = 0;
    int ticks_that_tell_them_apart = 0;
    for (long tick = 0; tick < 12L * CPC_TICKS_PER_STANDARD_FRAME; tick++) {
      uint64_t pins = cpc_tick(&cpc);
      bool read = (pins & (Z80_M1 | Z80_IORQ | Z80_RD)) == (Z80_IORQ | Z80_RD);
      if (!read || (z80_address(pins) & 0x0B00) != 0x0100) {
        continue;
      }
      bool vsync = (cpc.crtc_pins & CRTC_VSYNC) != 0;
      if ((z80_data(pins) & 0x01) != (vsync ? 1 : 0)) {
        ticks_read_wrong++;
      }
      if (vsync != cpc.gate_array.vsync_previous) {
        ticks_that_tell_them_apart++;
      }
    }
    TEST_EQUAL(ticks_read_wrong, 0);
    TEST_CHECK(ticks_that_tell_them_apart > 0);
  }
}

static void poke_lands_beneath_the_rom(void) {
  power_on(sizeof ram);
  lower_rom[0] = 0xAB;
  cpc_poke(&cpc, 0, 0x12);
  TEST_EQUAL(ram[0], 0x12);
  TEST_EQUAL(cpc_peek(&cpc, 0), 0xAB);
}

static void in_a_writes_the_crtc_register_the_accumulator_holds(void) {
  /* The CRTC is wired without a direction line, so a read of a write port
     writes whatever the CPU had on the address bus. IN A,(n) puts A there,
     which is the documented way to select and load a register in three
     microseconds (Compendium ch. 4.4.2). The document's own example. */
  uint8_t program[64];
  size_t length = 0;
  program[length++] = 0x01; /* LD BC,&BC02 — select R2 */
  program[length++] = 0x02;
  program[length++] = 0xBC;
  program[length++] = 0xED; /* OUT (C),C */
  program[length++] = 0x49;
  program[length++] = 0x3E; /* LD A,&19 */
  program[length++] = 0x19;
  program[length++] = 0xDB; /* IN A,(&FF) — the address bus carries &19FF */
  program[length++] = 0xFF;
  program[length++] = 0x76; /* HALT */

  power_on(0x20000);
  rom_program(program, length);
  TEST_CHECK(run_to_halt());
  TEST_EQUAL(cpc.crtc.registers[2], 0x19);
}

/* The disc interface answers at A10 and A7 low: the motor port with A8
   low, the controller with A8 high. One OUT is one byte to the chip
   however long the Gate Array holds the cycle, and one IN one read — the
   chip hands over its next byte on each, so a repeated dispatch would
   have shown here as a command with too many bytes. */
static void the_disc_interface_decodes_its_two_ports(void) {
  power_on(sizeof ram);
  cpc_fit_disc_interface(&cpc, true);
  const uint8_t program[] = {
      0x01, 0x7E, 0xFA, /* LD BC,&FA7E — the motor port */
      0x3E, 0x01,       /* LD A,1 */
      0xED, 0x79,       /* OUT (C),A: motor on */
      0x01, 0x7F, 0xFB, /* LD BC,&FB7F — the data register */
      0x3E, 0x04,       /* LD A,4 — Sense Drive Status, wanting one more byte */
      0xED, 0x79,       /* OUT (C),A */
      0x01, 0x7E, 0xFB, /* LD BC,&FB7E — the status register */
      0xED, 0x78,       /* IN A,(C) */
      0x32, 0x00, 0x40, /* LD (&4000),A */
      0x0C,             /* INC C — &FB7F */
      0x3E, 0x00,       /* LD A,0 — unit 0 */
      0xED, 0x79,       /* OUT (C),A: the command is complete */
      0x0D,             /* DEC C — &FB7E */
      0xED, 0x78,       /* IN A,(C) */
      0x32, 0x01, 0x40, /* LD (&4001),A */
      0x0C,             /* INC C */
      0xED, 0x78,       /* IN A,(C): the one result byte */
      0x32, 0x02, 0x40, /* LD (&4002),A */
      0x0D,             /* DEC C */
      0xED, 0x78,       /* IN A,(C) */
      0x32, 0x03, 0x40, /* LD (&4003),A */
      0x76,             /* HALT */
  };
  TEST_CHECK(cpc_connect_drive(&cpc, 1, 2));
  rom_program(program, sizeof program);
  TEST_CHECK(run_to_halt());
  TEST_CHECK(cpc.drives[0].motor);
  TEST_CHECK(cpc.drives[1].motor);
  TEST_EQUAL(cpc_peek(&cpc, 0x4000), UPD765_MSR_RQM | UPD765_MSR_CB); /* one byte in */
  TEST_EQUAL(cpc_peek(&cpc, 0x4001), UPD765_MSR_RQM | UPD765_MSR_DIO | UPD765_MSR_CB);
  TEST_EQUAL(cpc_peek(&cpc, 0x4002), /* no disc: not ready, protected, at track 0 */
             UPD765_ST3_WP | UPD765_ST3_TS | UPD765_ST3_T0);
  TEST_EQUAL(cpc_peek(&cpc, 0x4003), UPD765_MSR_RQM); /* idle again after the one byte */
}

/* Sense Drive Status for units 0 to 3, the four ST3s at &4000. */
static void sense_every_unit(void) {
  const uint8_t program[] = {
      0x01, 0x7F, 0xFB, /* LD BC,&FB7F — the data register */
      0x21, 0x00, 0x40, /* LD HL,&4000 */
      0x16, 0x00,       /* LD D,0 — the unit */
      0x3E, 0x04,       /* loop: LD A,4 — Sense Drive Status */
      0xED, 0x79,       /* OUT (C),A */
      0xED, 0x51,       /* OUT (C),D */
      0xED, 0x78,       /* IN A,(C): ST3 */
      0x77,             /* LD (HL),A */
      0x23,             /* INC HL */
      0x14,             /* INC D */
      0x7A,             /* LD A,D */
      0xFE, 0x04,       /* CP 4 */
      0x20, 0xF0,       /* JR NZ,loop */
      0x76,             /* HALT */
  };
  rom_program(program, sizeof program);
  TEST_CHECK(run_to_halt());
}

/* "the two disc drives being accessed as drives 0 (zero) and 1 (one) and
   again as drives 2 and 3" (SOFT 968, Appendix XII). Nothing in A and a
   writeable disc in B make the two drives answer differently. */
static void units_two_and_three_reach_drives_a_and_b_again(void) {
  power_on(sizeof ram);
  cpc_fit_disc_interface(&cpc, true);
  TEST_CHECK(cpc_connect_drive(&cpc, 1, 2));
  static floppy_t writeable_disc;
  floppy_init(&writeable_disc);
  TEST_CHECK(cpc_insert_disc(&cpc, 1, &writeable_disc));
  sense_every_unit();
  uint8_t drive_a = cpc_peek(&cpc, 0x4000);
  uint8_t drive_b = cpc_peek(&cpc, 0x4001);
  TEST_EQUAL(drive_a, UPD765_ST3_WP | UPD765_ST3_TS | UPD765_ST3_T0);
  TEST_EQUAL(drive_b, UPD765_ST3_T0 | 1);
  TEST_EQUAL(cpc_peek(&cpc, 0x4002), drive_a | 2);
  TEST_EQUAL(cpc_peek(&cpc, 0x4003), drive_b | 2);
}

/* A CPC comes with one drive on A, its own or "the first drive (DDI-1)",
   and nothing on B (cpc.h). B's units then answer with their number alone,
   which is how Kevin Thacker's "not connected: reports nothing" is read
   here. */
static void a_cpc_starts_with_drive_a_alone(void) {
  power_on(sizeof ram);
  cpc_fit_disc_interface(&cpc, true);
  sense_every_unit();
  uint8_t drive_a = cpc_peek(&cpc, 0x4000);
  TEST_EQUAL(drive_a, UPD765_ST3_WP | UPD765_ST3_TS | UPD765_ST3_T0);
  TEST_EQUAL(cpc_peek(&cpc, 0x4001), 1);
  TEST_EQUAL(cpc_peek(&cpc, 0x4002), drive_a | 2);
  TEST_EQUAL(cpc_peek(&cpc, 0x4003), 3);
  TEST_CHECK(!drive_two_sided(&cpc.drives[0]));
  static floppy_t disc;
  floppy_init(&disc);
  TEST_CHECK(!cpc_insert_disc(&cpc, 1, &disc));
  TEST_CHECK(cpc_insert_disc(&cpc, 0, &disc));
}

static void a_drive_has_one_head_or_two(void) {
  power_on(sizeof ram);
  cpc_fit_disc_interface(&cpc, true);
  TEST_CHECK(!cpc_connect_drive(&cpc, 1, 0));
  TEST_CHECK(!cpc_connect_drive(&cpc, 1, 3));
  TEST_CHECK(!cpc.drive_connected[1]);
  TEST_CHECK(cpc_connect_drive(&cpc, 1, 1));
  TEST_CHECK(!drive_two_sided(&cpc.drives[1]));
  TEST_CHECK(cpc_connect_drive(&cpc, 1, 2));
  TEST_CHECK(drive_two_sided(&cpc.drives[1]));
}

static const uint8_t motor_on[] = {
    0x01, 0x7E, 0xFA, /* LD BC,&FA7E — the motor port */
    0x3E, 0x01,       /* LD A,1 */
    0xED, 0x79,       /* OUT (C),A */
    0x76,             /* HALT */
};

/* The motor port is a latch whose output every connected drive follows: a
   drive connected while it is set turns at once. */
static void a_drive_connected_follows_the_motor_latch(void) {
  power_on(sizeof ram);
  cpc_fit_disc_interface(&cpc, true);
  rom_program(motor_on, sizeof motor_on);
  TEST_CHECK(run_to_halt());
  TEST_CHECK(cpc.drives[0].motor);
  TEST_CHECK(!cpc.drives[1].motor);
  TEST_CHECK(cpc_connect_drive(&cpc, 1, 2));
  TEST_CHECK(cpc.drives[1].motor);
}

/* Sense Interrupt Status, put to the controller directly; its ST0. */
static uint8_t sense_interrupt(void) {
  upd765_write(&cpc.fdc, UPD765_DATA, 0x08);
  uint8_t st0 = upd765_read(&cpc.fdc, UPD765_DATA);
  if (st0 != UPD765_ST0_INVALID) {
    upd765_read(&cpc.fdc, UPD765_DATA); /* the present cylinder */
  }
  return st0;
}

/* A drive taken off leaves READY unasserted, and the controller's polling
   reports that at both of the connector's units, as it reports a drive
   whose motor stops (upd765.h). The disc goes with the drive. */
static void a_drive_taken_off_is_reported_gone(void) {
  power_on(sizeof ram);
  cpc_fit_disc_interface(&cpc, true);
  TEST_CHECK(cpc_connect_drive(&cpc, 1, 2));
  static floppy_t disc;
  floppy_init(&disc);
  TEST_CHECK(cpc_insert_disc(&cpc, 1, &disc));
  rom_program(motor_on, sizeof motor_on);
  TEST_CHECK(run_to_halt());
  run_ticks(CPC_TICKS_PER_MILLISECOND * 700L); /* READY within 600ms (drive.h) */
  TEST_EQUAL(sense_interrupt(), UPD765_ST0_READY_CHANGED | 1);
  TEST_EQUAL(sense_interrupt(), UPD765_ST0_READY_CHANGED | 3);
  TEST_EQUAL(sense_interrupt(), UPD765_ST0_INVALID);
  cpc_disconnect_drive(&cpc, 1);
  run_ticks(CPC_TICKS_PER_MILLISECOND * 3L); /* a poll every 2.048ms */
  TEST_EQUAL(sense_interrupt(), UPD765_ST0_READY_CHANGED | UPD765_ST0_NR | 1);
  TEST_EQUAL(sense_interrupt(), UPD765_ST0_READY_CHANGED | UPD765_ST0_NR | 3);
  TEST_EQUAL(sense_interrupt(), UPD765_ST0_INVALID);
  TEST_CHECK(cpc.drives[1].floppy == NULL);
  TEST_CHECK(!cpc_insert_disc(&cpc, 1, &disc));
  TEST_CHECK(cpc_connect_drive(&cpc, 1, 1)); /* empty, so never ready */
  run_ticks(CPC_TICKS_PER_MILLISECOND * 3L);
  TEST_EQUAL(sense_interrupt(), UPD765_ST0_INVALID);
}

static void drive_a_can_be_taken_off_too(void) {
  power_on(sizeof ram);
  cpc_fit_disc_interface(&cpc, true);
  cpc_disconnect_drive(&cpc, 0);
  sense_every_unit();
  for (uint8_t unit = 0; unit < 4; unit++) {
    TEST_EQUAL(cpc_peek(&cpc, (uint16_t)(0x4000 + unit)), unit);
  }
  static floppy_t disc;
  floppy_init(&disc);
  TEST_CHECK(!cpc_insert_disc(&cpc, 0, &disc));
  TEST_CHECK(cpc_connect_drive(&cpc, 0, 2));
  TEST_CHECK(drive_two_sided(&cpc.drives[0]));
  TEST_CHECK(cpc_insert_disc(&cpc, 0, &disc));
}

/* A copy runs on its own drives, and on the connectors its own fields say
   are filled, not on the original's; a machine whose fields a host sets in
   place reaches what they say once cpc_remap has been called, as cpc.h
   asks. */
static void a_copied_machine_reaches_its_own_drives(void) {
  power_on(sizeof ram);
  cpc_fit_disc_interface(&cpc, true);
  static cpc_t copy;
  copy = cpc;
  copy.drive_connected[1] = true;
  for (int tick = 0; tick < 16; tick++) {
    cpc_tick(&copy);
  }
  TEST_CHECK(copy.fdc.drives[0] == &copy.drives[0]);
  TEST_CHECK(copy.fdc.drives[1] == &copy.drives[1]);
  TEST_CHECK(copy.fdc.drives[2] == &copy.drives[0]);
  TEST_CHECK(copy.fdc.drives[3] == &copy.drives[1]);
  TEST_CHECK(cpc.fdc.drives[1] == NULL);
  cpc.drive_connected[1] = true;
  cpc_remap(&cpc);
  TEST_CHECK(cpc.fdc.drives[1] == &cpc.drives[1]);
  TEST_CHECK(cpc.fdc.drives[3] == &cpc.drives[1]);
}

/* A copy made while a command reads the disc finishes it on its own drive,
   the only one turning: Read ID on a disc with nothing written, which ends
   after two passes of the index. */
static void a_copy_made_mid_command_finishes_it(void) {
  power_on(sizeof ram);
  cpc_fit_disc_interface(&cpc, true);
  static floppy_t disc;
  floppy_init(&disc);
  TEST_CHECK(cpc_insert_disc(&cpc, 0, &disc));
  rom_program(motor_on, sizeof motor_on);
  TEST_CHECK(run_to_halt());
  run_ticks(CPC_TICKS_PER_MILLISECOND * 700L);
  while (sense_interrupt() != UPD765_ST0_INVALID) {
  }
  const uint8_t amsdos_specify[] = {0x03, 0xA1, 0x03}; /* a 4ms head load */
  for (size_t index = 0; index < sizeof amsdos_specify; index++) {
    upd765_write(&cpc.fdc, UPD765_DATA, amsdos_specify[index]);
  }
  upd765_write(&cpc.fdc, UPD765_DATA, 0x4A); /* Read ID, MFM */
  upd765_write(&cpc.fdc, UPD765_DATA, 0x00); /* unit 0 */
  run_ticks(CPC_TICKS_PER_MILLISECOND * 5L);
  static cpc_t copy;
  copy = cpc;
  for (long tick = 0; tick < CPC_TICKS_PER_MILLISECOND * 600L; tick++) {
    cpc_tick(&copy);
  }
  TEST_CHECK(copy.fdc.drive == &copy.drives[0]);
  TEST_EQUAL(upd765_read(&copy.fdc, UPD765_STATUS),
             UPD765_MSR_RQM | UPD765_MSR_DIO | UPD765_MSR_CB);
}

/* One cylinder on two sides, in the extended DSK layout, each side's one
   identity naming its side. */
static void build_two_sided_disc(floppy_t *disc) {
  static uint8_t image[256 + 2 * 768];
  memcpy(image, "EXTENDED CPC DSK File\r\nDisk-Info\r\n", 34);
  image[0x30] = 1;
  image[0x31] = 2;
  for (uint8_t side = 0; side < 2; side++) {
    image[0x34 + side] = 768 / 256;
    uint8_t *track = image + 256 + (size_t)side * 768;
    memcpy(track, "Track-Info\r\n", 12);
    track[0x11] = side;
    track[0x14] = 2;
    track[0x15] = 1;
    track[0x16] = 0x52;
    track[0x17] = 0xE5;
    const uint8_t identity[] = {0, side, 0xC1, 2, 0, 0, 0x00, 0x02}; /* C H R N, 512 kept */
    memcpy(track + 0x18, identity, sizeof identity);
    memset(track + 256, 0xE5, 512);
  }
  const char *problem = NULL;
  TEST_CHECK(dsk_read(disc, image, sizeof image, &problem));
}

static void a_two_headed_b_ready_for_read_id(floppy_t *disc) {
  static const uint8_t program[] = {
      0x01, 0x7E, 0xFA, /* LD BC,&FA7E — the motor port */
      0x3E, 0x01,       /* LD A,1 */
      0xED, 0x79,       /* OUT (C),A */
      0x01, 0x7F, 0xFB, /* LD BC,&FB7F — the data register */
      0x3E, 0x04,       /* ready: LD A,4 — Sense Drive Status */
      0xED, 0x79,       /* OUT (C),A */
      0x3E, 0x01,       /* LD A,1 — unit 1 */
      0xED, 0x79,       /* OUT (C),A */
      0xED, 0x78,       /* IN A,(C) */
      0xCB, 0x6F,       /* BIT 5,A — RY */
      0x28, 0xF2,       /* JR Z,ready */
      0x3E, 0x4A,       /* LD A,&4A — Read ID, MFM */
      0xED, 0x79,       /* OUT (C),A */
      0x3E, 0x05,       /* LD A,5 — head 1, unit 1 */
      0xED, 0x79,       /* OUT (C),A: the byte that completes the command */
      0x76,             /* HALT */
  };
  power_on(sizeof ram);
  cpc_fit_disc_interface(&cpc, true);
  TEST_CHECK(cpc_connect_drive(&cpc, 1, 2));
  TEST_CHECK(cpc_insert_disc(&cpc, 1, disc));
  rom_program(program, sizeof program);
}

/* A copy whose first tick is the write that completes a command runs the
   command on its own drive, and leaves the original's as it was: Read ID
   from the second side of B, a two-headed drive. */
static void a_copy_completes_a_command_on_its_own_drive(void) {
  static floppy_t disc;
  build_two_sided_disc(&disc);
  a_two_headed_b_ready_for_read_id(&disc);
  long completing_write = -1;
  uint64_t before = 0;
  for (long tick = 0; tick < CPC_TICKS_PER_MILLISECOND * 2000L; tick++) {
    uint64_t pins = cpc_tick(&cpc);
    bool writing = (pins & (Z80_IORQ | Z80_WR)) == (Z80_IORQ | Z80_WR);
    if (writing && (before & (Z80_IORQ | Z80_WR)) != (Z80_IORQ | Z80_WR)) {
      completing_write = tick;
    }
    if (pins & Z80_HALT) {
      break;
    }
    before = pins;
  }
  TEST_CHECK(completing_write > 0);

  a_two_headed_b_ready_for_read_id(&disc);
  run_ticks(completing_write);
  static cpc_t copy;
  copy = cpc;
  for (long tick = 0; tick < CPC_TICKS_PER_MILLISECOND * 1000L; tick++) {
    cpc_tick(&copy);
  }
  uint8_t result[7];
  for (size_t index = 0; index < sizeof result; index++) {
    result[index] = upd765_read(&copy.fdc, UPD765_DATA);
  }
  TEST_EQUAL(result[0], UPD765_ST0_HD | 1);
  TEST_EQUAL(result[4], 1); /* H: the second side's identity */
  TEST_CHECK(!cpc.drives[1].side);
}

/* One byte past the head every 32µs, though two units reach the drive. */
static void a_disc_turns_once_however_many_units_reach_it(void) {
  power_on(sizeof ram);
  cpc_fit_disc_interface(&cpc, true);
  static floppy_t disc;
  floppy_init(&disc);
  cpc_insert_disc(&cpc, 0, &disc);
  drive_set_motor(&cpc.drives[0], true);
  run_ticks(CPC_TICKS_PER_MILLISECOND / 1000L * FLOPPY_MICROSECONDS_PER_BYTE * 100);
  TEST_EQUAL(cpc.drives[0].position, 100);
}

/* Without the interface those addresses are nobody's, and float. */
static void without_the_interface_the_ports_float(void) {
  power_on(sizeof ram);
  const uint8_t program[] = {
      0x01, 0x7E, 0xFA, /* LD BC,&FA7E */
      0x3E, 0x01,       /* LD A,1 */
      0xED, 0x79,       /* OUT (C),A */
      0x01, 0x7E, 0xFB, /* LD BC,&FB7E */
      0xED, 0x78,       /* IN A,(C) */
      0x32, 0x00, 0x40, /* LD (&4000),A */
      0x76,             /* HALT */
  };
  rom_program(program, sizeof program);
  TEST_CHECK(run_to_halt());
  TEST_CHECK(!cpc.drives[0].motor);
  TEST_EQUAL(cpc_peek(&cpc, 0x4000), 0xFF);
}

/* Spot checks against the matrix table, one per corner and a few in the
   middle, so a transcription slip shows up here rather than as a wrong
   letter three rungs later. */
static void the_keycaps_are_where_the_matrix_table_says(void) {
  bool shifted = false;
  TEST_EQUAL(cpc_key_for_character('1', &shifted), CPC_KEY(8, 0));
  TEST_CHECK(!shifted);
  TEST_EQUAL(cpc_key_for_character('!', &shifted), CPC_KEY(8, 0));
  TEST_CHECK(shifted);
  TEST_EQUAL(cpc_key_for_character('"', &shifted), CPC_KEY(8, 1));
  TEST_CHECK(shifted);
  TEST_EQUAL(cpc_key_for_character('#', &shifted), CPC_KEY(7, 1));
  TEST_CHECK(shifted);
  TEST_EQUAL(cpc_key_for_character('p', &shifted), CPC_KEY(3, 3));
  TEST_EQUAL(cpc_key_for_character('P', &shifted), CPC_KEY(3, 3));
  TEST_CHECK(shifted);
  TEST_EQUAL(cpc_key_for_character('z', &shifted), CPC_KEY(8, 7));
  TEST_EQUAL(cpc_key_for_character(' ', &shifted), CPC_SPACE);
  TEST_CHECK(!shifted);
  TEST_EQUAL(cpc_key_for_character('+', &shifted), CPC_KEY(3, 4));
  TEST_CHECK(shifted);
  TEST_EQUAL(cpc_key_for_character('[', &shifted), CPC_KEY(2, 1));
  TEST_EQUAL(cpc_key_for_character(']', &shifted), CPC_KEY(2, 3));
  TEST_EQUAL(cpc_key_for_character('@', &shifted), CPC_KEY(3, 2));
  TEST_CHECK(!shifted);
  /* Each of these pairs sits on one keycap, and the source table has them
     crossed; the firmware's own translation settles it. */
  TEST_EQUAL(cpc_key_for_character('.', &shifted), CPC_KEY(3, 7));
  TEST_EQUAL(cpc_key_for_character('>', &shifted), CPC_KEY(3, 7));
  TEST_CHECK(shifted);
  TEST_EQUAL(cpc_key_for_character(',', &shifted), CPC_KEY(4, 7));
  TEST_EQUAL(cpc_key_for_character('<', &shifted), CPC_KEY(4, 7));
  TEST_CHECK(shifted);
}

static void a_character_the_keyboard_lacks_is_refused(void) {
  bool shifted = false;
  TEST_EQUAL(cpc_key_for_character('~', &shifted), KEYBOARD_NO_KEY);
  TEST_EQUAL(cpc_key_for_character('\n', &shifted), KEYBOARD_NO_KEY);
  TEST_EQUAL(cpc_key_for_character('\0', &shifted), KEYBOARD_NO_KEY);
}

/* Every letter and digit must be reachable, and no two keys may claim the
   same character — the sort of thing a hand-copied table gets wrong once. */
static void the_layout_is_complete_and_unambiguous(void) {
  static const char *reachable = "abcdefghijklmnopqrstuvwxyz0123456789 "
                                 "ABCDEFGHIJKLMNOPQRSTUVWXYZ"
                                 "!\"#$%&'()_-=[]{}@|;+:*/?,<.>^\\`";
  for (const char *character = reachable; *character != '\0'; character++) {
    bool shifted = false;
    if (cpc_key_for_character(*character, &shifted) == KEYBOARD_NO_KEY) {
      TEST_FAIL("'%c' is on no key", *character);
    }
  }
  for (int first = 32; first < 127; first++) {
    bool shifted = false;
    keyboard_key key = cpc_key_for_character((char)first, &shifted);
    if (key == KEYBOARD_NO_KEY) {
      continue;
    }
    for (int second = first + 1; second < 127; second++) {
      bool other_shifted = false;
      keyboard_key other = cpc_key_for_character((char)second, &other_shifted);
      if (key == other && shifted == other_shifted && first != ' ') {
        TEST_FAIL("'%c' and '%c' claim the same key", first, second);
      }
    }
  }
}

/* Set a fresh program going without powering the machine down, which would
   take the tape out of the deck with it. */
static void restart_the_processor(void) { z80_init(&cpc.cpu); }

/* Driven at the 8255 rather than through a program: what is under test is
   the line, not the decode. */
static void set_motor(bool on) {
  ppi_write(&cpc.ppi, PPI_CONTROL, 0x82); /* A output, B input, C output */
  ppi_write(&cpc.ppi, PPI_PORT_C, on ? 0x10 : 0x00);
}

/* The whole of port B, read the way a program reads it. */
static uint8_t port_b(void) {
  static const uint8_t program[] = {
      0x01, 0x00, 0xF5, /* LD BC,&F500 — port B */
      0xED, 0x78,       /* IN A,(C) */
      0x76,             /* HALT */
  };
  rom_program(program, sizeof program);
  restart_the_processor();
  TEST_CHECK(run_to_halt());
  return cpc.cpu.a;
}

/* Bit 7 of port B, read the way a program reads it. */
static bool port_b_bit_7(void) { return (port_b() & 0x80) != 0; }

/* A CPC turns its own tape: bit 4 of port C is the motor, and bit 7 of port
   B is what is at the play head. The pulses below are long enough that the
   handful of T-states a read costs cannot fall across an edge. */
static void the_cassette_motor_turns_the_tape_and_port_b_reads_it(void) {
  power_on(sizeof ram);
  /* A .tzx of one tone: forty pulses of 50000 T-states. Those are a
     Spectrum's, as every timing in the format is, so on a 4MHz board each
     lasts 50000 * 4000 / 3500 of its own. */
  static const uint8_t image[] = {'Z', 'X', 'T',  'a',  'p',  'e',  '!', 0x1A,
                                  1,   20,  0x12, 0x50, 0xC3, 0x28, 0x00};
  static const uint32_t pulse_ticks = 57142;
  /* How late the reel follows the motor line: the floor images of Opera
     Soft's cassettes set (cpc.c). */
  static const uint32_t reel_lag_ticks = 50 * 4000;
  static tape_t tape;
  static tzx_t reader;
  const char *problem = NULL;
  TEST_CHECK(tzx_open(&reader, image, sizeof image,
                      (tzx_machine){.rules = TZX_AMSTRAD, .clock_hertz = CPC_CLOCK_HERTZ},
                      &problem));
  tape_init(&tape);
  tape_insert(&tape, tzx_next_pulse, &reader);
  cpc_insert_tape(&cpc, &tape);

  /* Nothing has written to port C yet, so its upper nibble is still an input
     — and an input port reads &FF. The reel stands still all the same: PC4
     drives the motor transistor's base and no pull-up drives PC4. */
  for (uint32_t tick = 0; tick < 1000; tick++) {
    cpc_tick(&cpc);
  }
  TEST_CHECK(!tape_playing(&tape));
  TEST_EQUAL(tape.ticks_left, 0);

  /* With the motor off the head does not move, and reads low. */
  set_motor(false);
  for (uint32_t tick = 0; tick < pulse_ticks; tick++) {
    cpc_tick(&cpc);
  }
  TEST_CHECK(!tape_playing(&tape));
  TEST_CHECK(!tape_level(&tape));
  TEST_CHECK(!port_b_bit_7());

  /* Turned on, the reel runs once the line has been high 50ms longer than
     it has been low, which is how late it follows the line either way
     (cpc.c). A drop on the way — the firmware's keyboard scan makes one twice
     a frame — costs the climb twice what the drop lasted and no more. The
     board sees the line on its next tick, not the write, and counts from
     there. */
  set_motor(true);
  for (uint32_t tick = 0; tick < reel_lag_ticks / 2; tick++) {
    cpc_tick(&cpc);
  }
  set_motor(false);
  for (uint32_t tick = 0; tick < 20; tick++) {
    cpc_tick(&cpc);
  }
  set_motor(true);
  for (uint32_t tick = 0; tick < reel_lag_ticks / 2 + 20 - 1; tick++) {
    cpc_tick(&cpc);
  }
  TEST_CHECK(!tape_playing(&tape));
  cpc_tick(&cpc);
  TEST_CHECK(tape_playing(&tape));

  /* The tape starts low, behind the cassette's leader (tzx.h). The deck
     alone plays it on to the first edge: the board, its line held high,
     would play it tick for tick the same, and nothing else it does over
     the leader is graded. */
  uint32_t guard = 0;
  while (!tape_level(&tape) && guard++ < 20000 * CPC_TICKS_PER_MILLISECOND) {
    tape_tick(&tape);
  }
  TEST_CHECK(tape_level(&tape));

  /* Edge to edge is the pulse itself, and it lasts the format's timing
     scaled to this board's clock. Nothing may run a program in here: the
     T-states one costs would be counted against the pulse. */
  uint32_t ticks = 0;
  while (tape_level(&tape) && ticks < 4 * pulse_ticks) {
    cpc_tick(&cpc);
    ticks++;
  }
  TEST_EQUAL(ticks, pulse_ticks);

  /* At the head of a pulse a program's T-states cannot carry the read over
     an edge, so port B can be set against the head twice. */
  TEST_CHECK(!port_b_bit_7());
  guard = 0;
  while (!tape_level(&tape) && guard++ < 4 * pulse_ticks) {
    cpc_tick(&cpc);
  }
  TEST_CHECK(port_b_bit_7());

  /* And it takes bit 7 and nothing else: the links, the manufacturer and the
     VSYNC read the same with the head high as with it low. */
  const uint8_t high = port_b();
  TEST_EQUAL(high & 0x80, 0x80);
  guard = 0;
  while (tape_level(&tape) && guard++ < 4 * pulse_ticks) {
    cpc_tick(&cpc);
  }
  const uint8_t low = port_b();
  TEST_EQUAL(low & 0x80, 0x00);
  TEST_EQUAL(low & 0x7E, high & 0x7E); /* everything but bit 0, which is VSYNC */
  TEST_EQUAL(high & 0x10, 0x10);       /* the 50Hz link is still there under it */
  TEST_EQUAL((high >> 1) & 0x07, CPC_MANUFACTURER_AMSTRAD);

  /* A line that drops for less than the lag never reaches the reel: the
     firmware drops it for microseconds twice a frame, and Opera Soft's
     loaders stop the motor and read on. */
  set_motor(false);
  for (uint32_t tick = 0; tick < reel_lag_ticks - 1; tick++) {
    cpc_tick(&cpc);
  }
  TEST_CHECK(tape_playing(&tape));
  set_motor(true);
  for (uint32_t tick = 0; tick < reel_lag_ticks; tick++) {
    cpc_tick(&cpc);
    if (!tape_playing(&tape)) {
      TEST_FAIL("the reel stopped %u ticks after the line came back", tick);
      break;
    }
  }

  /* Running down is counted the same way: a reel that has run down for most
     of the lag and is driven again for a moment has that moment's worth of
     running down to do again, not the whole lag. */
  set_motor(false);
  for (uint32_t tick = 0; tick < reel_lag_ticks - 1; tick++) {
    cpc_tick(&cpc);
  }
  set_motor(true);
  for (uint32_t tick = 0; tick < 1000; tick++) {
    cpc_tick(&cpc);
  }
  set_motor(false);
  for (uint32_t tick = 0; tick < 1000; tick++) {
    cpc_tick(&cpc);
  }
  TEST_CHECK(tape_playing(&tape));
  cpc_tick(&cpc);
  TEST_CHECK(!tape_playing(&tape));
  set_motor(true);
  for (uint32_t tick = 0; tick < reel_lag_ticks; tick++) {
    cpc_tick(&cpc);
  }
  TEST_CHECK(tape_playing(&tape));

  /* Turned off for longer, the reel runs on for the lag and then stops.
     Stopped mid-pulse the head stands where it was, and the pin holds what
     the head holds: a program that stops the motor on a high pulse goes on
     reading it high. The line falls on an edge into a low pulse, so the
     reel stops three and a half pulses on, in a high one. */
  guard = 0;
  while (!tape_level(&tape) && guard++ < 4 * pulse_ticks) {
    cpc_tick(&cpc);
  }
  guard = 0;
  while (tape_level(&tape) && guard++ < 4 * pulse_ticks) {
    cpc_tick(&cpc);
  }
  set_motor(false);
  for (uint32_t tick = 0; tick < reel_lag_ticks - 1; tick++) {
    cpc_tick(&cpc);
  }
  TEST_CHECK(tape_playing(&tape));
  cpc_tick(&cpc);
  TEST_CHECK(!tape_playing(&tape));
  for (uint32_t tick = 0; tick < 4 * pulse_ticks; tick++) {
    cpc_tick(&cpc);
  }
  TEST_CHECK(!tape_playing(&tape));
  TEST_CHECK(tape_level(&tape));
  TEST_CHECK(port_b_bit_7());
}

/* A whole machine copied into another object and run from there, which the
   suites do to set a state aside and come back to it. Nothing inside a
   machine may point at the machine it was copied from: such a pointer
   outlives the copying, and two machines sharing one place to keep a line's
   end would take each other's ends back. The CRTC's is the one field of that
   shape, and the checks with teeth are that it names the copy's own buffer,
   still keeping what the original kept, from the copy's first tick — from any quarter of a
   microsecond a first tick can fall on, since a host may write a register before the character
   clock next comes round. The frame that follows only says the copy runs and
   the original stands still, which a stale pointer would not by itself
   disturb. */
static void a_copied_machine_runs_as_the_one_it_was_copied_from(void) {
  static cpc_t copy;
  power_on(0x20000);
  cpc.crtc.type = 1;
  /* A screen of the firmware's shape, because a chip left at its power-on
     zeroes has a line of one character and counts nothing at all. */
  write_crtc(0, 63);
  write_crtc(1, 40);
  write_crtc(2, 46);
  write_crtc(3, 0x8E);
  write_crtc(4, 38);
  write_crtc(6, 25);
  write_crtc(7, 30);
  write_crtc(9, 7);
  for (int tick = 0; tick < 4 * 64 * 8; tick++) {
    cpc_tick(&cpc);
  }
  /* Copied on the clock that took a line's end, so that the copy has an end
     to keep: its rooms came with it, and so does what they hold. */
  for (int tick = 0; tick < 4 * 64 && !cpc.crtc.a_line_end_is_kept; tick++) {
    cpc_tick(&cpc);
  }
  TEST_CHECK(cpc.crtc.a_line_end_is_kept);
  copy = cpc;
  cpc_t left_behind = cpc;
  cpc_tick(&copy);
  TEST_CHECK(copy.crtc.a_line_end_is_kept);
  /* The copy's own place to keep a line's end is its own from its first
     tick, and from every quarter of a microsecond a first tick can fall on:
     a machine that reached into the one it was copied from would take a
     line's end back out of a chip nobody is running. */
  for (int quarter = 0; quarter < 4; quarter++) {
    cpc_tick(&copy);
    TEST_CHECK(copy.crtc.line_end_rooms == copy.crtc_line_end_rooms);
  }
  for (int tick = 0; tick < 4 * 64 * 40; tick++) {
    cpc_tick(&copy);
  }
  /* The copy has run a frame's worth of characters. */
  TEST_CHECK(copy.crtc.c4 != left_behind.crtc.c4 || copy.crtc.c9 != left_behind.crtc.c9 ||
             copy.crtc.c0 != left_behind.crtc.c0);
  /* And the machine it was copied from has not moved a character. */
  TEST_EQUAL(cpc.crtc.c0, left_behind.crtc.c0);
  TEST_EQUAL(cpc.crtc.c9, left_behind.crtc.c9);
  TEST_EQUAL(cpc.crtc.c4, left_behind.crtc.c4);
  TEST_EQUAL(cpc.cpu.pc, left_behind.cpu.pc);
}

/* A tape put in under a running motor starts from rest: the deck's motor
   needs a key down as well as the relay (cpc.c), so the reel climbs the
   whole lag whatever the line did while there was no tape in. */
static void a_tape_put_in_under_a_running_motor_starts_from_rest(void) {
  power_on(sizeof ram);
  static const uint8_t image[] = {'Z', 'X', 'T',  'a',  'p',  'e',  '!', 0x1A,
                                  1,   20,  0x12, 0x50, 0xC3, 0x08, 0x00};
  static const uint32_t reel_lag_ticks = 50 * 4000;
  static tape_t tape;
  static tzx_t reader;
  const char *problem = NULL;
  TEST_CHECK(tzx_open(&reader, image, sizeof image,
                      (tzx_machine){.rules = TZX_AMSTRAD, .clock_hertz = CPC_CLOCK_HERTZ},
                      &problem));
  tape_init(&tape);
  tape_insert(&tape, tzx_next_pulse, &reader);
  cpc_insert_tape(&cpc, &tape);
  set_motor(true);
  for (uint32_t tick = 0; tick < reel_lag_ticks; tick++) {
    cpc_tick(&cpc);
  }
  TEST_CHECK(tape_playing(&tape)); /* at speed under the first tape */

  cpc_insert_tape(&cpc, NULL);
  for (uint32_t tick = 0; tick < 1000; tick++) {
    cpc_tick(&cpc);
  }
  tape_insert(&tape, tzx_next_pulse, &reader);
  cpc_insert_tape(&cpc, &tape);
  for (uint32_t tick = 0; tick < reel_lag_ticks - 1; tick++) {
    cpc_tick(&cpc);
  }
  TEST_CHECK(!tape_playing(&tape));
  cpc_tick(&cpc);
  TEST_CHECK(tape_playing(&tape));
  cpc_insert_tape(&cpc, NULL);
}

int main(void) {
  TEST_RUN(reset_shows_both_roms_and_the_base_map);
  TEST_RUN(programs_fetch_from_the_lower_rom);
  TEST_RUN(write_falls_through_the_lower_rom);
  TEST_RUN(disabling_the_lower_rom_reveals_ram);
  TEST_RUN(configuration_maps_the_documented_banks);
  TEST_RUN(write_reaches_the_configured_bank);
  TEST_RUN(upper_rom_selects_and_absent_numbers_fall_back);
  TEST_RUN(an_empty_upper_socket_reads_high);
  TEST_RUN(a_64k_machine_ignores_banking_commands);
  TEST_RUN(one_write_reaches_every_device_its_address_selects);
  TEST_RUN(the_gate_array_needs_address_bit_14);
  TEST_RUN(the_crtc_learns_the_firmware_table);
  TEST_RUN(the_cpu_reads_the_crtc_back);
  TEST_RUN(a_machine_tick_is_a_quarter_character);
  TEST_RUN(pens_and_inks_reach_the_gate_array);
  TEST_RUN(the_gate_array_interrupts_six_times_a_frame);
  TEST_RUN(the_interrupt_falls_a_character_after_the_hsync);
  TEST_RUN(the_frame_check_falls_on_the_same_line_behind_an_asic);
  TEST_RUN(an_unheard_interrupt_is_held);
  TEST_RUN(the_display_lands_where_the_syncs_put_it);
  TEST_RUN(the_border_byte_reaches_the_screen);
  TEST_RUN(a_colour_reaches_the_character_on_display_part_of_the_way_in);
  TEST_RUN(the_border_surrounds_the_display);
  TEST_RUN(the_beam_sweeps_every_line_below_the_flyback);
  TEST_RUN(the_screen_is_read_from_the_base_ram_alone);
  TEST_RUN(the_documented_scan_reads_a_line);
  TEST_RUN(the_keycaps_are_where_the_matrix_table_says);
  TEST_RUN(a_character_the_keyboard_lacks_is_refused);
  TEST_RUN(the_layout_is_complete_and_unambiguous);
  TEST_RUN(an_unpressed_keyboard_reads_high_through_the_chips);
  TEST_RUN(a_psg_address_above_fifteen_writes_no_register);
  TEST_RUN(an_unselected_psg_reads_high_through_the_8255);
  TEST_RUN(port_b_carries_the_links_and_the_vsync);
  TEST_RUN(port_b_follows_the_crtc_into_vsync);
  TEST_RUN(port_b_reads_the_chips_own_vsync_behind_an_asic);
  TEST_RUN(the_cassette_motor_turns_the_tape_and_port_b_reads_it);
  TEST_RUN(a_tape_put_in_under_a_running_motor_starts_from_rest);
  TEST_RUN(poke_lands_beneath_the_rom);
  TEST_RUN(in_a_writes_the_crtc_register_the_accumulator_holds);
  TEST_RUN(the_disc_interface_decodes_its_two_ports);
  TEST_RUN(units_two_and_three_reach_drives_a_and_b_again);
  TEST_RUN(a_disc_turns_once_however_many_units_reach_it);
  TEST_RUN(a_cpc_starts_with_drive_a_alone);
  TEST_RUN(a_drive_has_one_head_or_two);
  TEST_RUN(a_drive_connected_follows_the_motor_latch);
  TEST_RUN(a_drive_taken_off_is_reported_gone);
  TEST_RUN(drive_a_can_be_taken_off_too);
  TEST_RUN(a_copied_machine_reaches_its_own_drives);
  TEST_RUN(a_copy_made_mid_command_finishes_it);
  TEST_RUN(a_copy_completes_a_command_on_its_own_drive);
  TEST_RUN(without_the_interface_the_ports_float);
  TEST_RUN(a_copied_machine_runs_as_the_one_it_was_copied_from);
  return TEST_REPORT("cpc");
}
