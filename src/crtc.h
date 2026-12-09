/*
 * crtc.h — the 6845 CRTC, stepped at its character clock.
 *
 * One crtc_tick() call advances the chip by one character (one CCLK cycle)
 * and returns its output pins: the memory address, the raster address, the
 * syncs and the display enable. The machine wiring decides what those pins
 * mean; this file knows nothing about any machine. Register access arrives
 * asynchronously through crtc_access(), the way the E strobe reaches the
 * chip regardless of CCLK.
 *
 * Type 0 is the type implemented, save what "Not built on any type" lists
 * below. Types 1 to 4 are a type 0 except in the thirteen differences below,
 * each built as far as its item says: "Not built" names what a type does and
 * this chip does not, "Ours" a reading no chapter gives, and "Ours,
 * photographed" one read against photographs of silicon as well. A number
 * naming none of the five is neither refused nor corrected: it builds a chip
 * that is none of them, part one type's and part another's. The account of
 * each case, what stands behind it and what is left out is in
 * docs/cpc/crtc-types.en.md and the three pages after it (crtc-sync,
 * crtc-frame, crtc-clock), and is not repeated here. Chapters are the
 * Compendium's.
 *
 * 1. What a machine can read of the chip, which is what a program names it by
 *    (ch. 28.1.8, 28.1.9). Types 0, 1 and 2 answer from ch. 21.2's table,
 *    with the status register type 1 alone has; types 3 and 4 from the table
 *    of eight ch. 21.2.3 prints, whose R10 and R11 rows are "Asic CRTC Status
 *    1" and "Asic CRTC Status 2". Not built: bit 5 of status 1, whose two
 *    rows in ch. 21.3.4.1 cannot share an idle value; what tells a type 3
 *    from a type 4 (ch. 28.1.10, 29.1). Ours, photographed: where bit 4 of
 *    status 2 reads 0, ch. 21.3.4.2 having it "Always 1".
 * 2. The syncs. R3l=0 is 16 characters of HSYNC on types 2, 3 and 4 (ch.
 *    14.1, 28.1.5). Types 1 and 2 fix the VSYNC at 16 lines (ch. 16). R7
 *    written onto C4 at C0<2, blocked on type 0, is a VSYNC on types 1 and 2,
 *    a GHOST VSYNC in type 2's HSYNC; types 3 and 4 start one only at C9=C0=0
 *    (ch. 16.4.1 to 16.4.4). Not built: R3l=0 ending type 1's HSYNC (ch.
 *    14.5); R3.JIT and R3l=0 in an HSYNC's first microsecond (ch. 14.5.4);
 *    the first of ch. 16.3's protections; types 3 and 4 comparing at C9=C0=0
 *    a start they delay (ch. 16.4.4, 19.7.1).
 * 3. R9 in the interlace video mode. Type 1 reads R9 down to the row's parity
 *    where type 0 reads it up, a character of N lines wanting N-1 where type
 *    0 asks N-2 (ch. 19.4.1, 19.4.2, 19.8.2, 28.1.7). Type 2 compares C9 with
 *    R9 "in a conventional way" and keeps a display counter of its own,
 *    C9.IVM, the address being "(C9.IVM*2) or Parity" from the C0 R8 is
 *    written on (ch. 19.4.3, 19.8.3); the mode given on an odd frame's first
 *    line makes that line an additional one (ch. 19.6.3). Ours: the mode
 *    given up again on that line taking it back.
 * 4. The frame parity. On types 1, 3 and 4 ParityFrame turns at every
 *    C4=C9=C0=0 whatever R8 holds, where types 0 and 2 take the parity R6
 *    anticipated (ch. 19.5.2 to 19.5.5); the interlace line follows each
 *    type's own (ch. 19.6.1 to 19.6.4). An R8 write that turns the interlace
 *    video mode on or off sets ParityC9 outright on type 1 and moves C9's low
 *    bit with it (ch. 19.5.3, 19.8.2); one that turns it on sets it to C9's
 *    low bit on types 3 and 4 and leaves C9 alone (ch. 19.5.5, 19.8.4). Not
 *    built: the C9 that "will always be 0" on types 3 and 4's interlace line
 *    (ch. 19.6.4). Ours: the write leaving type 1's C9 alone while the
 *    doubling stands.
 * 5. The frame's end and its additional lines. Types 1 and 2 count them on C5
 *    while C9 and C4 go on; type 0 holds C4 on R4+1, types 3 and 4 on R4,
 *    reading R5 reached or passed (ch. 11.1, 11.2.1, 11.3.3). Types 1, 3 and
 *    4 decide the last line where the line ends (ch. 10.3.2.2, 12.3, 12.5),
 *    type 2 by ch. 12.4.1's rules. Not built: types 3 and 4's R5 read against
 *    the address in the interlace video mode (ch. 11.3.3); type 3's R4=0 on
 *    C0=0 during a ROM selection (ch. 12.5); type 2 comparing through the
 *    lines an R4 or R9 moved before or during them (ch. 12.4.1).
 * 6. The border R6 asks for at 0. On types 0 and 2 a frame's first line is a
 *    conflict, bordered and displayed bytes alternating, cancellable until C0
 *    meets R1 (ch. 18.3.2). Type 1 borders outright, "without the condition
 *    C4=R6 being required", and gives the border up with the register unless
 *    the write was made while C4 stood at 0 (ch. 18.2.3, 18.3.3). Types 3 and
 *    4 have no conflict and test R6 where a line begins (ch. 18.2.4, 18.3.4).
 * 7. Where R12/R13 are taken. Types 0, 3 and 4 load both pointers where C4,
 *    C9 and C0 stand together at 0 (ch. 20.3.1, 20.3.4). On type 1 VMA takes
 *    them at every C0=0 while C4 is 0 (ch. 17.4.2, 20.3.2), through the C4 of
 *    1 of additional lines begun there (ch. 11.2.4), and past C4 after its
 *    RFD (ch. 11.6, 13.7.1.2). On type 2 VMA' takes them where C0 meets R1 on
 *    the last line and VMA takes VMA' at every C0=0 (ch. 17.4.3, 20.3.3).
 *    Ours: every load a type 2 makes at a line's head, R1 being 0, cut to the
 *    AND of ch. 17.4.3.
 * 8. A write finishing on the character clock that ended a line still moves
 *    R0 under the comparison: the line that had ended did not end (ch. 13.6).
 *    Type 1 holds that window a character longer (ch. 13.3 note 3, 13.7.1),
 *    and types 1 and 2 read C4=R7 on the character an R7 so written lands on
 *    (ch. 16.4.2; for type 2 no chapter gives the character). Not built: on
 *    types 3 and 4, an OUTI's R2 (ch. 14.9) or R3 compared where it lands, as
 *    an OUT's is; status 1's bit 7 in the interlace video mode, which silicon
 *    seems to give a line sooner in places. Ours, photographed: their R0
 *    written under C0 ending the line a character on.
 * 9. R8's display delay. Types 1 and 2 keep R8's interlace bits alone, and a
 *    delay written to them does nothing (ch. 19.1, 19.2). Under a delay type
 *    0 gives a line R1 never reached a character of border, and types 3 and 4
 *    give it none (ch. 19.2.4).
 * 10. An HSYNC ending where C0 meets R2 again. Type 0 refuses the second sync
 *     unless R3 is written on that character (ch. 15.3.1). On types 1 to 4
 *     "the HSYNC does not end and C3 will overflow", counting round to R3l,
 *     an R3l written during the run taken at once (ch. 15.3.2, 15.3.4,
 *     15.3.5); R0=0, R2=0 and R3l=1 make a sync that never ends (ch. 27.1).
 *     Not built: on type 1, the "invisible" end of a run-on, the pin falling
 *     and rising inside a character (ch. 15.3.4); the band of such syncs that
 *     silicon draws slanting.
 * 11. A line too narrow for C0 to reach 1 or 2, which type 0 spends on ch.
 *     13.2's rules. Types 1 to 4 count it as any other (ch. 13.2.7, 13.3,
 *     13.4.1, 13.5) and ask nothing of the line before a VSYNC (ch. 16.4.2 to
 *     16.4.4). A line of one character that returns C4 and C9 to 0 is a frame
 *     to types 1, 3 and 4, whose ParityFrame turns at every character (ch.
 *     19.5.3, 19.5.5). Ours, photographed: on a line of one character type
 *     1's VSYNC line count holds while C9 and C4 go on, and types 2, 3 and 4
 *     spend it a line a character, which the photographs leave unsettled on
 *     types 3 and 4.
 * 12. The byte of border at C0=R0 on a line R1 never reached, which ch.
 *     17.6.2 gives to "CRTC 0, 2". Types 1, 3 and 4 generate none, so a
 *     display R1 never ends runs unbroken into the next line.
 * 13. R1 written during a character is compared with C0 there as well as
 *     where C0 next meets it (ch. 17.3). On types 0, 1 and 2 an equality the
 *     write makes borders that character and the rest of the line (ch.
 *     17.5.1); types 3 and 4 take none (ch. 17.5.2). Where VMA' takes VMA on
 *     a row's last line, type 1 reads the new comparison alone (ch. 17.4.2),
 *     type 2 the old (ch. 17.4.3). Ours, photographed: types 3 and 4 the old,
 *     type 0 both. Not built: the pattern silicon's type 2 draws for an R1 of
 *     #3F written on C0=#3F, black here.
 *
 * Type 0 itself is the frame construction of ch. 6 as an HD6845S or UM6845
 * performs it: its register widths (ch. 4.3) and the counter widths a program
 * can overrun (ch. 10.3.1.1, 12.1); its VMA/VMA' reload rules (ch. 20); the
 * last line decided while C0 is 0 or 1 and made at C0=2 by a write that lands
 * there (ch. 10.3.1.2, 12.2); the vertical adjustment spent on C9, armed on
 * every last line, taken back where R5 is cancelled in time or the last line
 * unmade, and past taking back once begun (ch. 12.1, 12.2, 13.2.5, 13.2.6);
 * the VSYNC authorized at C0=2 for the next C0=0 (ch. 13.2.2), and the block
 * that stops one C4=R7 serving twice (ch. 16.3, 16.4.1.1); a line of one
 * character freezing C4, C9 and the VSYNC's line count (ch. 13.2.4, 13.2.6,
 * 16.4.1.2), a line of two keeping the adjustment it was armed with for one
 * line (ch. 11.2.2, 13.2.1, 13.2.5); R3l written during an HSYNC as C3l
 * counts it (ch. 14.5), and no second HSYNC on the character one ends on
 * unless R3 is written there (ch. 15.3.1 to 15.3.3). Of R8 everything but the
 * cursor's skew is read: the frame parity in two states (ch. 19.5.2), the
 * line either interlace mode adds to an even frame, asked for at C0=R0 (ch.
 * 11.9, 19.6.1), the MID-VSYNC and the whole line an odd frame's VSYNC waits
 * on an odd row, where the interlace video mode gives rows an odd number of
 * lines (ch. 19.5.2, 19.7.1), the interlace video mode (ch. 19.8.1) and the
 * SKEW-DISPTMG functions (ch. 19.2).
 * Not built on any type: the cursor, its skew and the light pen, which no
 * host here wires; the rest of what ch. 13.2.1 gives a line's first three
 * microseconds, the counter updates those characters schedule for a later
 * one; the gap an R2.JIT HSYNC leaves, the second sync beginning "around 3.5
 * Pixel-M2 after the one that has just ended" (ch. 15.3.3), and an R3l
 * written on that character, read here by the comparison that ends the sync
 * as well; an R2 written onto the character C0 stands on, whose HSYNC waits
 * for the line after (ch. 14.7.1, 14.9), an OUT's on types 3 and 4 excepted;
 * and R3.JIT, R3l=0 in an HSYNC's first microsecond and the first of ch.
 * 16.3's protections, against an R7 written during a VSYNC starting a second,
 * which types 3 and 4 need none of, comparing only at a row's corner
 * (difference 2). Every OUTI's line ending sits a character later than ch.
 * 13.6 draws it, as silicon's does, unexplained.
 *
 * Technical information sourced from the "Amstrad CPC CRTC Compendium" by
 * Longshot (CC BY-NC-ND).
 *
 * Sources:
 * - "The Amstrad CPC CRTC Compendium" v1.11 (Longshot / Logon System),
 *   https://shaker.logonsystem.eu/ACCC1.11-EN.pdf — the counter names we
 *   adopt as it asks (ch. 3.1), the frame construction (ch. 6), the type-0
 *   register file and access ports (ch. 4.3), VMA/VMA' and their reload
 *   rules (ch. 20).
 * - "The CRTC" (Grim),
 *   https://www.grimware.org/doku.php/documentations/devices/crtc — the
 *   register overview and the five types.
 */
#ifndef COLOPHON_CRTC_H
#define COLOPHON_CRTC_H

#include <stdbool.h>
#include <stdint.h>

/* Bus pin layout in the 64-bit pin mask:
 * bits 0..13  MA0..MA13 (memory address, a character/word address)
 * bits 16..23 D0..D7    (data bus, the same lanes z80.h uses)
 * bits 24..28 RA0..RA4  (raster address)
 * bits 29..   control pins, names as the datasheets print them, and two the
 *             chip has no pin for: the second byte of DISPLAY ENABLE, and
 *             the character clock an access landed on (both below) */
/* DISPLAY ENABLE. The chip has one such pin, and this reports it twice: two
 * rules a type 0 and a type 2 keep move it half a character — one of them
 * only while no skew stands ready to defer that border to a whole character
 * of its own — and the machine fetches two bytes for every character the chip
 * names, so what a tick owes the machine is the pin as each byte finds it
 * (ch. 17.6.2, 18.3.2, 19.2.4). The datasheet's name is kept for the first,
 * which is where the pin stands when the character begins; the second wears a
 * name of its own because the datasheet has none for it. */
#define CRTC_DISPTMG (1ULL << 29)
#define CRTC_DISPTMG_SECOND_BYTE (1ULL << 35)
#define CRTC_HSYNC (1ULL << 30)
#define CRTC_VSYNC (1ULL << 31)
#define CRTC_CS (1ULL << 32) /* input: chip select */
#define CRTC_RS (1ULL << 33) /* input: register select (0 address, 1 data) */
#define CRTC_RW (1ULL << 34) /* input: direction; the datasheet's R/W, 1 = read */
/* No pin of the chip's, and no name in any datasheet: an access the board
 * finished on the edge the character clock falls on rather than inside the
 * microsecond that follows it. The chip's own timing turns on the
 * difference — ch. 13.7.1 names "an internal processing phase shift between
 * this CRTC and CRTCs 0 and 2" — and a board that cannot say which edge an
 * access landed on simply leaves this low, which costs every type the window
 * its line ending is kept in, a type 1 the second character of that window
 * besides, and types 1 and 2 their early C4/R7 reading. */
#define CRTC_ON_THE_CHARACTER_CLOCK (1ULL << 36)

static inline uint16_t crtc_ma(uint64_t pins) { return (uint16_t)(pins & 0x3FFF); }
static inline uint8_t crtc_ra(uint64_t pins) { return (uint8_t)((pins >> 24) & 0x1F); }
static inline uint8_t crtc_data(uint64_t pins) { return (uint8_t)((pins >> 16) & 0xFF); }
static inline uint64_t crtc_set_data(uint64_t pins, uint8_t data) {
  return (pins & ~0xFF0000ULL) | ((uint64_t)data << 16);
}

typedef struct crtc_t {
  /* Which of the five types this is, numbered as ch. 4.2's table numbers
     them: 0 is Hitachi's HD6845S and UMC's UM6845, 1 UMC's UM6845R, 2
     Motorola's MC6845, and 3 and 4 the Amstrad ASICs that emulate one. That
     table splits type 1 into a 1-A and a 1-B, two behaviours observed of
     the one part, and this chip answers as a 1-B in its RFD (crtc.c). */
  uint8_t type;

  /* R0-R17, selected through the address register. Writes are masked to the
     documented type-0 widths (Compendium ch. 4.3), save that types 1 and 2
     keep only R8's two interlace bits (ch. 4.3, 19.1); R16/R17 ignore
     writes. */
  uint8_t registers[18];
  uint8_t address_register; /* AR, 5 bits: the register number a select names */

  /* Counters, named as the Compendium names them (ch. 3.1). Each is
     narrower than the byte holding it, and a program can leave one above
     its limit; the widths are what bring it back (ch. 10.3.1.1, 12.1). */
  uint8_t c0; /* horizontal character counter, 8 bits; after a tick it names
                 the character that tick drew */
  /* The scanline within the character row. On a type 1 its low bit is not
     the count's alone: an R8 write settles it with ParityC9 (ch. 19.5.3),
     and where the interlace video mode stands the address is this doubled
     with that parity filling the bit — a type 2 doubling c9_ivm in its place
     — which c9_vma answers and this does not (ch. 19.8.1, 19.8.3). */
  uint8_t c9;
  /* C9.IVM, a type 2's display counter, held in the five bits C9 has because
     the Compendium gives this one no width of its own: that chip measures R9
     against C9 "in a conventional way to process C4" and keeps this second
     counter for "displaying and managing video pointer updating", the
     address being "(C9.IVM*2) or Parity" (ch. 19.8.3). It is why "when R9 =
     7, we have C4 characters of 8 lines for each frame with an update of
     video pointer every 4 lines" (ch. 19.4.3): the row keeps the height R9
     asks for, where the other four are programmed half of one, and it is
     this counter rather than the row that halves. Only a type 2 reads it, and
     only the paths a type 2 takes maintain it, which the others share in
     part: a type 1 counts its frames' additional lines on C5 as a type 2
     does and carries the field on through them, zeroing it where a run it
     holds open brings C4 round to R4, and types 0, 3 and 4, which count those
     lines on C9, leave it standing there. */
  uint8_t c9_ivm;
  uint8_t c4; /* character row counter, 7 bits */
  /* C5, the Vertical Total Adjust Counter, 5 bits: the counter types 1 and
     2 keep the frame's additional lines on, "used in conjunction with C9 to
     allow management of characters within the adjustment lines", where
     types 0, 3 and 4 have none and spend C9 on those lines (ch. 11.1). */
  uint8_t c5;
  uint8_t c3l; /* HSYNC width counter, 4 bits: R3 low nibble. A nibble of 0
                  is no HSYNC at all on types 0 and 1, where types 2, 3 and 4
                  read it as 16 (ch. 14.1, 28.1.5) */
  uint8_t c3h; /* VSYNC scanline counter, 4 bits: R3 high nibble, 0 counts 16,
                  and types 1 and 2 never read that nibble at all (ch. 16) */
  /* Frames since power-on, kept for the one status bit that counts them:
     "bit 3 of status 2 toggles from 1 to 0 and vice versa over the entire
     frame every 16 frames" on types 3 and 4 (ch. 21.3.4.2). It is ours
     rather than the Compendium's, which names no counter behind that bit. */
  uint8_t frames_counted;

  /* This line ends the frame. Decided while C0 is 0 or 1 and held for the
     rest of the line, so a register written afterwards cannot take it back;
     and once more at C0=2 where it is not yet true, which is where a write
     made at C0=1 lands (ch. 10.3.1.2, 12.2). A type 1 and the two ASICs
     decide it again where the line ends, and that is the answer the frame
     ends on (ch. 10.3.2.2, 12.3, 12.5). A type 2 decides it at the head and
     wherever R4 or R9 is written, by rules of its own (ch. 12.4.1). */
  bool last_line;
  /* The two states a type 2 keeps beside it (ch. 12.4.1). "Previous Last
     Line" is the comparison the last character of a line's HSYNC found, and
     it refuses the next line's head; "Last Line Management" lets an R4 or R9
     write make a last line where the head did not. The same character takes
     it away where it finds the comparison true and gives it back where it
     finds it false, and a frame's first line waits for the second. */
  bool previous_last_line;
  bool last_line_management;
  /* And the state the line before ended on, which a type 2 reads where C0
     meets an R1 of 0 at a line's head, before the head's own evaluation
     (ch. 17.4.3). */
  bool line_before_was_last;
  /* And whether the line before was a padding's last, the frame beginning
     after it, which a type 2 reads there likewise; the line ch. 19.6.3
     begins a frame again after counts as one. */
  bool line_before_ended_its_padding;
  /* Whether a type 2 took R12/R13 into VMA' where C0 met R1 on the
     character just drawn, a line's head being no such place, which an R12
     or R13 written during that same character still reaches (ch.
     20.3.3). */
  bool offset_taken_where_c0_met_r1;
  /* R9 as a type 2's line head found it, which an R4 written during the
     head's own character has the head compare C9 with again: "the
     comparison uses the updated value of R4, but the previous value of R9"
     (ch. 12.4.1). */
  uint8_t r9_at_the_line_head;
  /* And whether that head was refused, the line before having been last or
     an HSYNC standing on it, which the comparison made again keeps. */
  bool line_head_refused;

  bool vertical_adjustment_armed;
  /* Whether an adjustment has actually begun, as against being armed for
     one: "the additional management being in progress, it can no longer be
     cancelled on C0=2" (ch. 13.2.6), which is the character this file reads
     at C0=3, where a write made at C0=2 has landed, and again at the head of
     the line after one of three characters. */
  bool vertical_adjustment_in_progress;
  /* And whether the line it is giving is the last of them, which only a line
     too narrow to be disarmed can need: such an adjustment lasts "1 line of
     2 usec before ceasing (C4+1, C9=0)", and it is the line after that on
     which "the end of additional management reset C4 and C9 to 0" (ch.
     13.2.1). */
  bool adjustment_on_its_last_line;
  /* Whether the last run to open took the state ch. 11.3.2 has a type 1
     latch — "if R5>0 when C4 should return to 0 at the end of the frame
     (C4=R4, C9=R9)" — which an R5 taken back to 0 does not clear. Taken
     afresh wherever that comparison holds, so that no frame is held by the
     R5 of the frame before it, and false on the other four types. */
  bool r5_opened_the_run;
  /* And whether that run began where a type 1's offset carries into it: "if
     C4=0 before the additional management, then VMA is updated with R12/R13
     and not VMA', and this as long as C4=1" (ch. 11.2.4), the C4 read being
     the one before the run's own increment. Ch. 11.2.4 takes it away again
     where the run was made by an R4 moved at C0=R0 above 0, which
     r4_moved_at_a_lines_end carries to the open. The decision is taken there
     and not retaken, so a hold that brings C4 round to 0 inside a standing
     run under ch. 11.3.2 keeps the answer the open gave; nothing grades
     that. */
  bool adjustment_opened_at_c4_of_zero;
  /* A type 1's RFD, "Rupture for Dummies" (ch. 11.6): an R5 raised from 0
     where C0 names R0, or R0 widened on that character of a frame's last
     line whose last-line condition an R4 or R9 write then cancels (ch.
     13.7.1.2), sets two states at the line's end. VMA then takes R12/R13 at
     every C0=0 until the C9=R9 test made where C0 meets R1 passes; and that
     test takes in the frame's parity as the RFD found it, so that after an
     RFD on an even frame it never passes again until the frame ends, and the
     row it stands on repeats. */
  bool r0_widened_on_the_last_line;
  bool rfd_at_the_line_end;
  bool rfd_takes_the_parity;
  bool vma_takes_the_offset;
  bool row_end_test_is_faulty;
  /* The last R4 write of this frame, and whether it was the one the
     exception names: above 0 — the seven bits R4 keeps, so a written &80 is
     not — and made where C0 stood on R0. Written afresh by every R4 write,
     so a later one anywhere takes an earlier one's answer away. */
  bool r4_moved_at_a_lines_end;
  /* An R4 or R9 write made while C0 names R0 lands as the line ends, and
     what the line's last character compared before it is kept for the
     comparisons that write cannot take back: on a type 0 the two that move
     C4, "when R9 is modified exactly at the position C0 equals R0, while C9
     was equal to R9 before C0 reached R0. In this case, C4 is still
     incremented" (ch. 10.3.1.2); on a type 1 the last line an adjustment
     stands on, "if C4==R4 and C9==R9 in position C0==R0, and R4 or R9 is
     modified in this position, then the additional management remains true"
     (ch. 11.2.4). Taken by the first such write of the character and cleared
     after the tick that reads it. */
  bool r4_or_r9_written_on_the_last_character;
  bool row_ended_before_that_write;
  bool c4_stood_on_r4_before_that_write;

  /* Whether the chip stood on a frame's first character last time it was
     asked. ParityFrame turns, R12/R13 are loaded and the R6 border is lifted as
     that character is entered (ch. 19.5.2, 20.3.1, 18.3.2), and a type 0
     frozen on it enters nothing: without this the parity would turn under a
     still picture every microsecond. The other four enter a frame's first
     character at every end of a line of one character that brings C4 and C9
     home. */
  bool stood_on_the_frame_head;

  /* Frame parity, which the Compendium keeps in two states rather than one
     on a type 0 and a type 2 (ch. 19.5.2, 19.5.4). ParityFrame is this
     frame's, taken from ParityR6 at the frame's first character; ParityR6
     anticipates the next frame's where C4 stands on R6, and it does so
     whatever R8 holds. Where R6 stands above R4 C4 never reaches it, and
     both freeze — which is how a program stops those two alternating, and
     how it asks for the extra line on every frame rather than every other.
     Types 1, 3 and 4 keep the one state: ParityFrame turns over at each
     frame's own head, ParityR6 goes unread, and no R6 can stop them
     (ch. 19.5.3, 19.5.5). True is odd, and the power-on zeroes leave a type
     0 or a type 2 on an even first frame where the other three turn at that
     first head and so begin odd; real silicon wakes on whatever it wakes
     on, and every frame after inherits the phase. The document turns
     ParityR6 "when C4 reaches R6" and we read that comparison standing, as
     the same C4/R6 comparison is read for DISPLAY ENABLE (ch. 18.2.1); the
     two part company only for an R6 written mid-frame onto the row the chip
     already stands on, and nothing we can run grades that. */
  bool parity_frame;
  bool parity_r6;
  /* ParityC9 as the three types that are handed it keep it: a state of
     their own rather than a sum of the others, because an R8 write sets
     it outright on those and a sum cannot be told what to hold. On a
     type 1 the write takes it either way the mode is going, corrects it
     for C4 where R9 is even, and reaches C9 itself — the write settles
     that counter's low bit, except while the doubling stands, where the
     bit it would settle is the one c9_vma fills (ch. 19.5.3). Types 3
     and 4 take it only on the way in and bare: "when R8 changes to 1 or
     3, Parityc9=C9.0" (ch. 19.5.5, 19.8.4), with no ParityFrame moved,
     no correction for C4, and their own C9 left where it stands — "as
     CRTC 0, C9 does not change during the line" — and they reverse it on
     an odd R9 where a type 1 reverses it on an even one, their R9 being
     programmed a type 0's way. Ch. 19.8.4 gives those two a type 1's
     counting in the mode, one counter that is the address, so the count
     and the parity are handed back to each other at the mode's edges for
     them as well. Types 0 and 2 are answered by parity_c9(): a type 0 from
     R9, C4 and ParityFrame, a type 2 from ParityFrame alone, that chip
     respecting its parity "whatever the values of R9 and C4" (ch. 19.5.4).
     No line on any record reaches the two ASICs' share of
     this: what stands behind it is ch. 19.8.4's algorithm, the two frames it
     works by hand, two of the twenty-two counting cases it draws beside
     them, and tests of ours. A row of theirs whose counter is sent past its
     limit comes home rather than walking to 31, which is ch. 10.3.4.1's
     "more complex" comparison and ch. 19.8.4's "C9 >= R9", graded by the
     disc's A (U), and C (O) silent on it. The line an interlaced frame adds
     holds their C4 on R4, as ch. 19.6.4 has it, but takes its C9 and parity here as any
     additional line would, where that chapter says "the additional line
     generated does not consider parity states as on other CRTC's. C9 will
     always be 0, even if the other lines are odd on C4=R4"; no record
     grades that. */
  bool parity_c9_held;
  /* What R8 answered at C0=R0, which is where ch. 11.9 asks it and a
     microsecond before the line it decides could begin. */
  bool interlace_line_owed;
  /* The one line interlace adds after the R5 lines, and one to a frame
     however the adjustment carrying it ends (ch. 11.9, 19.6.1) — save on a
     type 2 that gives interlace up on it, which makes it "no longer
     considered as an interlace line" (ch. 11.9). */
  bool interlace_line_given;
  /* The interlace video mode as the counters see it, which is not quite as
     R8 holds it: the mode a write asks for is taken up at the next C0=0,
     after that line's own R9 test (ch. 19.8.1). A type 2's address takes it
     from R8 at once (ch. 19.8.3). */
  bool interlace_video_mode;
  /* Whether the interlace video mode was switched on during a type 2's
     first line under an odd frame, so that the frame begins again after that
     line unless the mode is given up first: "this line will become an
     additional line, and a new line 0 will follow the old line 0, which will
     extend the size of the frame by R0 µsec" (ch. 19.6.3). */
  bool frame_begins_again;
  /* A chip that has drawn nothing has no character to leave behind, so the
     first tick draws one instead of advancing past one. Zero is the
     power-on state, which is what leaves the first tick drawing a line's
     first character rather than its second. */
  bool has_drawn_a_character;
  /* No type has quite finished deciding a line's end on the clock that took
     it, so a write landing there can still cancel the wrap; a type 1 keeps
     the clock after that one as well (ch. 13.3, note 3). Two rooms, because
     on a line of one character a type 1's write reaches the end taken a
     character before the one standing: the first holds the end just taken,
     the second the one before it. A host that copies the chip together with
     its rooms points the copy at its own by this field, which keeps what they
     keep; crtc_give_line_end_rooms is for rooms that hold nothing of the
     chip's. */
  struct crtc_t *line_end_rooms;
  bool a_line_end_is_kept;
  bool the_line_end_before_is_kept;
  /* And whether a character has been drawn since it ended, which a type 1
     lets happen: its window is two characters wide, and the counter goes on
     from what was drawn rather than from the ending (ch. 13.3, note 3). */
  bool a_character_was_drawn_since;
  /* One C4/R7 equality raises one VSYNC: the comparison must change before
     it raises another, by C4 moving or by a line C9 begins at 0 finding R7
     away from C4, so an R7 moved off C4 and back between two lines C9 begins
     at 0 changes nothing (ch. 16.3, 16.4.1.1). The two ASICs lift the block
     at every line C9 begins at 0, changed or not (ch. 16.4.4), and at every
     R7 write that does not set it, a reading of ours (crtc.c). */
  bool vsync_blocked;
  /* The state ch. 13.2.2 has a type 0 raise at C0=2 so that the next C0=0
     may read C4 against R7; the other four read it without one (crtc.c). No
     line has run at power-on and nothing has raised it, so this chip wakes
     holding it, which is the state a chip that has been running is in. */
  bool vsync_armed;
  /* "C9 processing management", which ch. 13.2.4 has the chip disable at
     C0=0 and enable again at C0=1, so that a line of one character leaves
     it disabled and a type 0's C4, C9 and VSYNC line count frozen where they
     stand, a type 1's VSYNC line count alone, and nothing on the other three
     (crtc.c). It wakes standing for the same reason the one above does. */
  bool c9_processing_managed;
  /* And the one thing that still lands while it is disabled: "if C9 had
     reached R9 on the first C0=0, then the reset of C9 had been armed as
     well as the increment to C4. With C9 being frozen, only C4 will
     increment" (ch. 13.2.4). */
  bool c4_increment_armed;
  /* A VSYNC can begin anywhere in a line — where R7 is written the value C4
     already holds, and on every even frame of an interlace mode. C3h is
     then initialized at the next C0=0 instead of being advanced there, so
     the part line it began in is not one of R3's (ch. 16.4.1). */
  bool vsync_began_mid_line;
  /* And whether that late start was the half line an even interlaced frame
     raises its VSYNC on rather than an R7 written to meet C4, which is the
     only one of the two the shortened count belongs to (ch. 16.4.2). */
  bool vsync_began_on_its_half_line;

  /* DISPLAY ENABLE is two latches rather than two comparisons (ch. 6.1.3,
     18.2.1). The R1 one opens at the head of every line and shuts where C0
     meets R1, on that same character when R1 is 0 (ch. 17.1); the R6 one,
     once shut, is shut for the frame, and it outranks the other. */
  bool display_r1;
  /* What that latch was one character ago and two, because the SKEW-DISPTMG
     functions hold the display enable back by one or the other before it
     leaves the chip (ch. 19.2.3). */
  bool display_r1_earlier[2];
  bool display_r6;
  /* And the same condition as the type 1 status register reports it, which
     turns over at a line's head with C9 at 0, on the tick the border is
     thrown or lifted there, and nowhere else: an R6 written onto C4 inside a
     line throws the border and leaves the bit. Ch. 21.3.3's sentence has the
     bit "updated when C0=R0", a character sooner; its two diagrams have the
     change seen first by the read that lands on C0=0, and those are
     followed. The two are kept apart so that reading the port cannot move
     the picture. */
  bool status_border_r6;
  /* The line ran its length. Only the C0 that returns to 0 from R0 opens the
     display again — one that got there by overflowing 255 does not (ch.
     17.1). */
  bool c0_reached_r0;

  /* VMA and VMA', the two internal pointers (ch. 20): VMA runs, one
     character per tick; VMA' is the transient row latch that captures VMA
     at C0=R1 on a row's last scanline. The underscore renders the prime
     mark. */
  uint16_t vma;
  uint16_t vma_;
  /* Whether VMA' captured VMA where C0 met R1 on the character just drawn,
     and what it and the taking of R12/R13 an RFD leaves held before, which a
     type 1 goes back to where R1 is written away from C0 during that same
     character (ch. 17.4.2). */
  bool pointer_left_on_this_character;
  uint16_t latch_before_the_pointer_was_left;
  bool offset_taken_before_the_pointer_was_left;
  /* Whether a write since the tick borders this character, whose pins have
     already left the chip: on types 0, 1 and 2 an R1 written onto C0 borders
     the character it lands on (ch. 17.5.1). A host reads it after each write
     it makes. */
  bool display_shut_since_the_tick;

  bool hsync;
  /* Whether the character being drawn is the one an HSYNC ended on: "two
     HSYNC's cannot be contiguous if position C0=R2 is encountered when C3l
     reaches R3l, and R3l has not been modified on this position" on a type 0,
     where on the other four "there is a bug if C0=R2 on C0=R2+R3" and the
     sync runs on (ch. 15.3.1). */
  bool hsync_ended_here;
  /* Whether R3 was written in time to be read on that character, which is
     the modification that same sentence exempts on a type 0. */
  bool r3_written_for_this_character;
  bool vsync;
  /* A type 2's VSYNC begun while its HSYNC is in progress, which counts its
     lines and holds another off as any VSYNC does, "but without the VSYNC
     pin being enabled" (ch. 16.4.3, 15.4.4): the GHOST VSYNC. */
  bool vsync_is_a_ghost;
  /* Whether an R7 a type 2 took off the character clock made the C4/R7
     equality while its HSYNC was in progress. The equality is read on the
     next character, and ch. 15.4.4 draws every such write from C0=R2 to
     C0=R2+R3 triggering a GHOST, the last included; a write that makes no
     equality leaves C4 to walk into one on its own terms. */
  bool r7_was_written_in_the_hsync;
} crtc_t;

/* Power-on as the given type. Real silicon leaves the register file
 * undefined; zeroes here, for determinism, which leaves the chip before a
 * line's first character — with the VSYNC's authorization and the
 * management of C9 the two states that wake standing. */
void crtc_init(crtc_t *crtc, uint8_t type);

/* Advance one character clock. Returns the output pins. */
uint64_t crtc_tick(crtc_t *crtc);

/* Somewhere for the chip to keep the character boundaries it may have to take
 * back: two chips' worth, rooms[0] and rooms[1]. No type has quite finished
 * deciding a line's end on the clock that took it, so a write arriving there
 * can still cancel the wrap, and a type 1 keeps the clock after that one as
 * well — which on a line of one character is the clock of the next end, so
 * the chip keeps what it stood on before each of the last two wraps. A chip
 * given none never takes a wrap back, which is no type's behaviour here and
 * what a host that cannot time its accesses gets. */
void crtc_give_line_end_rooms(crtc_t *crtc, crtc_t rooms[2]);

/* One bus transaction: CS, RS, RW and the data lanes in; the data lanes out
 * when the chip drives them. Where it does not — a read this type never
 * answers — the data passes through untouched, the bus left floating for
 * the machine to interpret. */
uint64_t crtc_access(crtc_t *crtc, uint64_t pins);

#endif
