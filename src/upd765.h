/*
 * upd765.h — the NEC µPD765A floppy disc controller.
 *
 * A command is three phases: the processor writes the command bytes, the
 * chip executes, and the processor reads the result bytes. Every byte
 * crosses one data register under the handshake the main status register
 * shows — RQM says the chip wants a byte moved, DIO says which way, EXM
 * that an execution phase is under way in non-DMA mode, CB that a command
 * is in progress — and the boards this chip was fitted to wired neither
 * its interrupt nor its DMA request, so the handshake is all there is.
 *
 * Time is the disc's. The chip finds a sector when its identity passes
 * under the head and moves each byte of the data field as it goes by, one
 * every 32µs; a processor that has not collected the last byte by then has
 * overrun, and the chip says so and stops. Seeks step at the rate Specify
 * set, and the drives are polled for a change of READY between commands.
 * A tick is one microsecond, which at the 4MHz clock these machines gave
 * the chip is four of its own; the datasheet's timings are all given for
 * an 8MHz clock and double at 4MHz, and that is what is implemented — a
 * check on it is that the CPC's operating system programs a step rate of
 * 6ms in the datasheet's units and documents it as 12.
 *
 * Every field is judged by its bytes: the chip runs its check over the
 * marks, the identity or data, and the two check bytes as they pass, and
 * reads the data mark to know a deleted field from a plain one — so a
 * sector a formatter wrote at one length under an identity announcing
 * another fails its check here as it does on the disc.
 *
 * Terminal count is a pin here because it is a pin on the chip, and a
 * machine that never raises it gets the behaviour its board has: a read
 * that reaches the last sector it was asked for steps past it, finds the
 * end of the cylinder, and ends abnormally with EN set. That is not a
 * fault; it is what every read on such a board looks like, and the
 * operating system tests for it.
 *
 * Two of the pins facing the drives take two inputs each, told apart by
 * RW/SEEK, low for read/write and high for seek: WPRT/2SIDE is write
 * protect in read/write mode and two side in seek mode, FLT/TRK0 a fault or
 * track 0. On Amstrad's CPC interfaces, the 664's, the 6128's and the
 * DDI-1's, WPRT/2SIDE is fed from WRITE PROTECT alone and FLT/TRK0 from
 * TRACK 0 through a gate RW/SEEK opens, and that wiring is what is
 * modelled: TS copies WP, and ST3 never shows a fault.
 *
 * What is not modelled: DMA mode, which the boards cannot use, is taken
 * as non-DMA mode except that EXM stays low; the µs the chip takes between
 * a command byte and the next RQM, and between execution and result; the
 * Version command, which this revision of the part does not have; the
 * Scans' result table, which is approximated; DTL on a write, which
 * always takes the whole field from the processor; two changes of READY
 * on a unit before Sense Interrupt Status collects the first: the second
 * is found only at the first poll the chip makes idle after that, so a
 * program asking at once reads the first, where a 6128 Plus gave one
 * interrupt carrying the second's state; a Read ID on a drive that is not
 * ready, which answers C, H, R and N as they were, where Kevin Thacker's
 * table for a Z0765A and a UM8272 shows the cylinder sought as C and 1 as
 * R, and his table for a D765AC-2 repeats another test's rows; and two
 * seeks the same way at once through two units wired to one drive: every
 * step of both moves its head here, so two from 20 to 5 leave it at 0,
 * where his table for a D765AC-2 shows it at 5, which none of the sources
 * here explains. A format the medium has no room for is reported as not
 * writeable, the nearest thing the chip can say.
 *
 * Sources:
 * - µPD765A/µPD765B datasheet (NEC), mirrored at
 *   https://cpctech.cpcwiki.de/docs/upd765a/necfdc.htm — everything a
 *   name here comes from: the command set and its byte counts, the phases,
 *   the main status register, ST0-ST3 bit by bit, the meaning of MT, MF and
 *   SK, N and DTL, EOT, the 77-step limit of Recalibrate, the polling of
 *   READY and the interrupt it raises, the doubling of every timing at
 *   4MHz, and the two inputs each of WPRT/2SIDE and FLT/TRK0 that RW/SEEK
 *   chooses between.
 * - The CPC664 and CPC6128 service manuals and the DDI-1's (Amstrad),
 *   https://archive.org/details/amstrad-cpc-664-service-manual,
 *   https://archive.org/details/Amstrad_CPC6128_Service_Manual_1985_Amstrad_Consumer_Electronics_a
 *   and https://cpcrulez.fr/hardware-service_manual-dd1_fd1.htm —
 *   WPRT/2SIDE fed from the drive's WRITE PROTECT alone, and FLT/TRK0 from
 *   its TRACK 0 through an AND gate with RW/SEEK, on all three interface
 *   sheets.
 * - "Floppy disc controller and Floppy disc drives" (Kevin Thacker's
 *   cpctech), https://cpctech.cpcwiki.de/docs/fdc.html — INT and DRQ left
 *   unconnected on the Amstrad interface, and the 4MHz clock.
 * - "I/O port allocation" (Mark Rison & Kevin Thacker),
 *   https://cpctech.cpcwiki.de/docs/iopord.html — a write with A0 low,
 *   which the datasheet calls illegal, reaches the data register.
 * - AMSDOS ROM disassembly (Kevin Thacker's cpctech),
 *   https://cpctech.cpcwiki.de/docs/amsdos.asm — the operating system as
 *   the judge of this chip: one sector per read with EOT set to R, success
 *   tested as a normal end or an abnormal one carrying EN, interrupts
 *   drained by Sense Interrupt Status until one comes back invalid, and
 *   the step rate it programs.
 * - Kevin Thacker's controller tests, from Arnold's test programs
 *   (mirrored by Andre Weissflog),
 *   https://github.com/floooh/emu-info/tree/93d132f/tests/cpc/acid/disc —
 *   programs for real machines and the results they expect. In fdc_wp,
 *   under "D765AC-2 results", Sense Drive Status on a protected disc:
 *   "%01001000" masked, "%01101000" whole, WP and TS together. In
 *   fdc_gen, "run on a real computer with a real drive", a writeable disc
 *   at track 0: "&10" with the motor off, "&30" with it on, track 0 and
 *   no fault, and unit 2 "&12" and "&32"; and, in tests its list leaves
 *   commented out, Read ID finding no address mark. Under
 *   "d765a_res_read_id_unform", at cylinder 8, which its code reaches for
 *   a D765AC-2 through read2_id_res, a Read Data before each Read ID, of
 *   which it sends two: "&40", "&01", "&00", then "&10,8,2,5",
 *   "&11,8,2,4" and "&12,8,2,3", noted "C = previous C", "H = track",
 *   "R = 2" and "N = previous read N"; under "res_read_id_fm_mfm", the
 *   table left to a chip that is neither a Z0765A nor a UM8272, a Read ID
 *   in FM at cylinder 28: "&12,&1c,2,3" three times. upd765.c answers so,
 *   taking PCN for the track, which the tests cannot tell from NCN.
 *   Beside those rows, the tables for a Z0765A and a UM8272 have the
 *   track as C and 1 as R, with the drive not ready as well
 *   ("read id not ready", which the list runs), where the D765AC-2's
 *   table repeats its rows for cylinder 8 after a seek to 28. In
 *   fdc_poweron, "Tested on 6128Plus" with a Zilog part named there
 *   "Z7065A", the motor started and stopped before anything asked, then
 *   four Sense Interrupt Status: "&c8,&00", "&ca,&00", "&80", "&80". In
 *   fdc_seek, whose tables for a D765AC-2 in its two-unit tests, unlike
 *   its default ones, give the cylinders its code seeks to, one drive on
 *   units 0 and 2 at cylinder 20, a seek through unit 0 to 15 and at once
 *   one through unit 2 to 24: "&22" at "&18" first, "&20" at "&0f" after,
 *   and Read ID at "&13" through either; two seeks through them from 20
 *   to 5: "&05" for each, and Read ID at "&5". In fdc_read, "run on a
 *   real computer with a real drive. (Slow 3inch drive)", a Read Data
 *   asking for C 3, H 0, R &40 and N 2, a sector not on the track: no
 *   data, and "&3,&00,&40,2" back.
 * - MAME, src/devices/machine/upd765.cpp, and Arnold, src/cpc/fdc.c — two
 *   independent implementations agreeing that a read ending at EOT without
 *   terminal count leaves C, H, R and N as they were, and that a change of
 *   READY reports as interrupt code 11 with the unit and NR.
 */
#ifndef COLOPHON_UPD765_H
#define COLOPHON_UPD765_H

#include <stdbool.h>
#include <stdint.h>

#include "drive.h"
#include "floppy.h"

/* The chip's A0 pin: which of its two registers the bus is talking to. */
typedef enum {
  UPD765_STATUS = 0,
  UPD765_DATA = 1,
} upd765_selection;

/* The main status register. */
#define UPD765_MSR_RQM 0x80                        /* request for master: a byte wants moving */
#define UPD765_MSR_DIO 0x40                        /* direction: set when the chip is sending */
#define UPD765_MSR_EXM 0x20                        /* execution mode: transfer under way, non-DMA */
#define UPD765_MSR_CB 0x10                         /* controller busy: a command is in progress */
#define UPD765_MSR_DRIVE_BUSY(unit) (1u << (unit)) /* that drive is seeking */

/* Status register 0. */
#define UPD765_ST0_NORMAL 0x00        /* IC: the command ended as asked */
#define UPD765_ST0_ABNORMAL 0x40      /* IC: it ended early */
#define UPD765_ST0_INVALID 0x80       /* IC: it was no command */
#define UPD765_ST0_READY_CHANGED 0xC0 /* IC: READY changed under it */
#define UPD765_ST0_SE 0x20            /* seek end */
#define UPD765_ST0_EC 0x10            /* equipment check: no track 0 in 77 steps */
#define UPD765_ST0_NR 0x08            /* not ready */
#define UPD765_ST0_HD 0x04            /* head address */
#define UPD765_ST0_US 0x03            /* unit select */

/* Status register 1. */
#define UPD765_ST1_EN 0x80 /* end of cylinder: a sector past the last */
#define UPD765_ST1_DE 0x20 /* data error: a check failed */
#define UPD765_ST1_OR 0x10 /* overrun: the processor was late */
#define UPD765_ST1_ND 0x04 /* no data: the sector was not found */
#define UPD765_ST1_NW 0x02 /* not writeable */
#define UPD765_ST1_MA 0x01 /* missing address mark */

/* Status register 2. */
#define UPD765_ST2_CM 0x40 /* control mark: the other kind of data mark */
#define UPD765_ST2_DD 0x20 /* data error in the data field */
#define UPD765_ST2_WC 0x10 /* wrong cylinder */
#define UPD765_ST2_SH 0x08 /* scan equal hit */
#define UPD765_ST2_SN 0x04 /* scan not satisfied */
#define UPD765_ST2_BC 0x02 /* bad cylinder: C read as &FF */
#define UPD765_ST2_MD 0x01 /* missing address mark in the data field */

/* Status register 3. */
#define UPD765_ST3_FT 0x80 /* fault */
#define UPD765_ST3_WP 0x40 /* write protected */
#define UPD765_ST3_RY 0x20 /* ready */
#define UPD765_ST3_T0 0x10 /* track 0 */
#define UPD765_ST3_TS 0x08 /* two side */
#define UPD765_ST3_HD 0x04 /* head address */
#define UPD765_ST3_US 0x03 /* unit select */

#define UPD765_UNITS 4
#define UPD765_COMMAND_BYTES 9
#define UPD765_RESULT_BYTES 7

typedef enum {
  UPD765_PHASE_IDLE,
  UPD765_PHASE_COMMAND,
  UPD765_PHASE_EXECUTION,
  UPD765_PHASE_RESULT,
} upd765_phase;

/* Where an execution phase has got to on the track. */
typedef enum {
  UPD765_STAGE_NONE,
  UPD765_STAGE_LOADING_HEAD,
  UPD765_STAGE_FINDING_IDENTITY,   /* watching for a sector's sync */
  UPD765_STAGE_READING_IDENTITY,   /* its identity and check passing */
  UPD765_STAGE_TO_DATA,            /* the gap, sync and mark before its data */
  UPD765_STAGE_DATA,               /* moving the field, byte by byte */
  UPD765_STAGE_SKIPPING,           /* a field passing untouched */
  UPD765_STAGE_CHECK,              /* the two check bytes after it */
  UPD765_STAGE_WAITING_INDEX,      /* a command that begins at the index */
  UPD765_STAGE_FORMAT_TO_IDENTITY, /* writing up to where the identity goes */
  UPD765_STAGE_FORMAT_IDENTITY,    /* taking C, H, R and N from the processor */
  UPD765_STAGE_FORMAT_FIELD,       /* writing the field and the gap after it */
  UPD765_STAGE_FORMAT_ENDING,      /* the rest of the revolution to the index */
} upd765_stage;

typedef struct {
  /* A seek in progress, and the interrupt a seek's end or a change of
     READY leaves behind until Sense Interrupt Status collects it. */
  bool seeking; /* stepping */
  bool busy;    /* in seek mode as the main status register shows it: from
                   the command until Sense Interrupt Status hears its end */
  bool recalibrating;
  uint8_t head;    /* HD, as the seek named it; reported with its end */
  uint8_t target;  /* NCN */
  uint8_t present; /* PCN */
  uint8_t steps;
  uint32_t until_step; /* microseconds */
  bool interrupt;
  uint8_t interrupt_st0;
  bool ready_seen; /* what polling last found */
} upd765_unit_t;

typedef struct {
  drive_t *drives[UPD765_UNITS]; /* by unit select; NULL where none is wired */
  upd765_unit_t units[UPD765_UNITS];

  upd765_phase phase;
  uint8_t command[UPD765_COMMAND_BYTES];
  uint8_t command_length;
  uint8_t command_received;
  uint8_t result[UPD765_RESULT_BYTES];
  uint8_t result_length;
  uint8_t result_sent;

  /* The data register and the handshake over it during execution. */
  uint8_t data;
  bool request;
  bool to_processor;
  bool terminal_count; /* the TC pin */

  /* The status registers of the command under way, and the identity
     registers, which keep what the last command left. */
  uint8_t st0;
  uint8_t st1;
  uint8_t st2;
  uint8_t c;
  uint8_t h;
  uint8_t r;
  uint8_t n;

  /* Specify, in microseconds at this clock. */
  uint32_t step_time;
  uint32_t head_unload_time;
  uint32_t head_load_time;
  bool non_dma;
  bool head_loaded;
  uint32_t until_head_unload;
  uint32_t until_poll;
  uint8_t seeking_units; /* how many are stepping, so that none is a quick tick */

  /* The execution phase on the track. */
  upd765_stage stage;
  uint8_t unit;
  uint8_t head; /* HD as the command named it, and the other after MT crosses */
  drive_t *drive;
  uint32_t wait;      /* microseconds to go before the stage moves */
  uint32_t countdown; /* bytes to go before it does */
  uint32_t index_pulses;
  int sector; /* the one the search settled on, on the track it stood over */
  uint8_t sector_cylinder;
  bool sector_side;
  uint32_t transferred;
  uint32_t transfer_length; /* bytes that cross the data register */
  uint32_t field_length;    /* bytes the field takes on the track */
  uint16_t crc;             /* the check running over the field under the head */
  uint8_t mark;             /* the data address mark the field began with */
  bool identity_seen;
  bool control_mark;
  bool scan_satisfied;
  bool scan_failed;
  uint8_t sectors_done;
  uint8_t identity_bytes;
  uint8_t identities[FLOPPY_MAX_SECTORS][FLOPPY_IDENTITY_BYTES];
} upd765_t;

/* Reset. Nothing is in progress and no drive is wired. */
void upd765_init(upd765_t *fdc);

/* Wire a drive to a unit select. A board that leaves US1 unconnected wires
 * each of its drives to two. */
static inline void upd765_attach(upd765_t *fdc, uint8_t unit, drive_t *drive) {
  fdc->drives[unit & UPD765_ST0_US] = drive;
}

/* The bus. A read with A0 low is the main status register; with it high,
 * the data register. A write reaches the data register whichever way A0
 * lies: the datasheet calls a write with A0 low illegal, and on the boards
 * it was fitted to it writes the data register regardless. */
uint8_t upd765_read(upd765_t *fdc, upd765_selection selection);
void upd765_write(upd765_t *fdc, upd765_selection selection, uint8_t byte);

/* The TC pin. Held high, a transfer ends with the sector in hand. */
void upd765_set_terminal_count(upd765_t *fdc, bool high);

/* One microsecond of the chip. The drives wired to it are not its to turn:
 * whoever owns them ticks each one once, before this. */
void upd765_tick(upd765_t *fdc);

#endif
