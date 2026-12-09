/*
 * crtc.c — counters and triggers, as the Compendium teaches.
 */
#include "crtc.h"

/* Type 0 — Compendium ch. 4.3. R3 carries the VSYNC width in its high
   nibble and the HSYNC width in its low one; of R8 the two interlace bits
   and the two that skew the display are read, and the cursor's own skew is
   stored and no more, no host here wiring that pin. R16/R17 are the
   lightpen latches, read-only. */
static const uint8_t writable_bits[18] = {
    0xFF, 0xFF, 0xFF, 0xFF, 0x7F, 0x1F, 0x7F, 0x7F, 0xF3,
    0x1F, 0x7F, 0x1F, 0x3F, 0xFF, 0x3F, 0xFF, 0x00, 0x00,
};

/* R8's high nibble on the two types ch. 19.1's table marks x there: they keep
   its interlace bits alone, ch. 19.2 giving the SKEW-DISPTMG functions to
   "CRTC's 0, 3 and 4" only. Shakerland's photographs of Shaker's A (2) on
   both show the border an R8 of #10 bends on the other three standing
   straight. */
static uint8_t writable_bits_of(const crtc_t *crtc, uint8_t address) {
  if (address == 8 && (crtc->type == 1 || crtc->type == 2)) {
    return 0x03;
  }
  return writable_bits[address];
}

/* The counters are narrower than the bytes that hold them. This is what a
   program overruns when it writes a limit below the counter watching it:
   the counter runs to its own top and loops, rather than never matching
   again (ch. 10.3.1.1, 12.1). */
#define C4_BITS 0x7F
#define C9_BITS 0x1F
#define C5_BITS 0x1F

void crtc_init(crtc_t *crtc, uint8_t type) {
  *crtc = (crtc_t){0};
  crtc->type = type;
  crtc->vsync_armed = true;
  crtc->c9_processing_managed = true;
}

/* The types an R8 write hands ParityC9 outright, which is why they cannot read it back off the row.
   A type 2 is not one of them: ch. 19.5.4 lists every parity state that chip keeps and ParityC9 is
   not among them — it names ParityFrame and ParityR6 and says only that "C9 parity is managed only
   when R8 = 3 to update C9" — so there is no state for a write to set, and the parity is the
   frame's own, which is what parity_c9 answers. A type 1 takes it either way the mode is going and
   with C4's correction (ch. 19.5.3); types 3 and 4 take it only on the way in and bare — "when R8
   changes to 1 or 3, Parityc9=C9.0", and again in ch. 19.8.4: "when R8 goes from 0 to 3 (mode IVM
   on), ParityC9 state is immediately assigned with the parity of the current C9" (ch. 19.5.5,
   19.8.4). */
static bool holds_its_c9_parity(const crtc_t *crtc) {
  return crtc->type == 1 || crtc->type == 3 || crtc->type == 4;
}

/* And whether R9 as it stands is the parity that row makes the two frames
   share, which is where the state turns over with C4: an even R9 on a type
   1, an odd one on types 3 and 4, whose R9 is programmed a type 0's way. */
static bool reverses_its_parity_on_this_r9(const crtc_t *crtc) {
  return holds_its_c9_parity(crtc) && ((crtc->registers[9] & 1) != 0) != (crtc->type == 1);
}

/* Moving C4 lifts the VSYNC block, because the comparison with R7 has
   changed; setting it to the value it already held does not (ch. 16.3). */
static void enter_character_row(crtc_t *crtc, uint8_t row) {
  uint8_t next = row & C4_BITS;
  if (next != crtc->c4) {
    crtc->vsync_blocked = false;
    /* "ParityC9 is reversed with each C4 increasing when R9 is peer", which
       on a type 1 is an even R9 (ch. 19.5.3); types 3 and 4 reverse it on an
       odd one — "if R9 is odd, C9's parity switches each time C4 changes"
       (ch. 19.8.4) — which is the same balancing read off the other parity,
       as their R9 is programmed a type 0's way. */
    if (reverses_its_parity_on_this_r9(crtc)) {
      crtc->parity_c9_held = !crtc->parity_c9_held;
    }
  }
  crtc->c4 = next;
}

/* R8's bits 5 and 4 carry the SKEW-DISPTMG field. Ch. 19.1's table gives
   it to types 0, 3 and 4 and withholds it from 1 and 2, and names its four
   values: Non Skew, one-character skew, two-character skew, and the
   Non-output that ch. 19.2 calls the BORDER ON function. */
#define SKEW_NONE 0
#define SKEW_ONE_CHARACTER 1
#define SKEW_TWO_CHARACTERS 2
#define SKEW_BORDER_ON 3

static uint8_t display_skew(const crtc_t *crtc) { return (crtc->registers[8] >> 4) & 3; }

/* Either interlace mode is asked for by R8's low bit, and the BORDER ON
   function takes that half of the register with it: "if the BORDER ON
   function is activated, the INTERLACE function on the 2 least significant
   bits is not considered", which ch. 19.2 marks as wanting further
   investigation and no evidence from outside this repository grades. */
static bool interlace_asked(const crtc_t *crtc) {
  return display_skew(crtc) != SKEW_BORDER_ON && (crtc->registers[8] & 1) != 0;
}

/* Whether this type counts the frame's additional lines on a counter of
   their own, leaving the row to go on counting itself: "on CRTCs 0, 3 and
   4, there is no specific C5 counter and C9 is used for comparison with R5.
   On CRTCs 1 and 2, there is a specific counter C5 used in conjunction with
   C9" (ch. 11.1). What the two do with C4 follows from that — "on CRTC's 1
   and 2, C4 increments regardless of the value of R4 each time C9=R9, as
   long as C5 has not reached R5", where a type 0 "is incremented only on
   the last line" and types 3 and 4 not at all (below). */
static bool counts_the_adjustment_on_c5(const crtc_t *crtc) {
  return crtc->type == 1 || crtc->type == 2;
}

/* Whether this type leaves C4 on R4 through the frame's additional lines:
   "on CRTC's 3 and 4, C4 does not increment and is equal to R4. C9 is only
   compared with R5" (ch. 11.1), and "additional management just set's C9 to
   0 and compare's C9 with R5 to deactivate this management" (ch. 11.2.6).
   Ch. 11.2.1's table draws them at C4=10 through all sixteen lines where a
   type 0 stands at 11. Shaker's E (1) grades it on both: its R9 moved on a
   frame's last line carries C9 on to a later last line, and silicon's C4
   never reaches R4+1 behind it. */
static bool holds_c4_on_r4_through_the_adjustment(const crtc_t *crtc) {
  return crtc->type == 3 || crtc->type == 4;
}

/* A frame's first line, C4 and C9 both at 0 — which the first line of a
   padding held on an R4 of 0 reads as well on the two ASICs, without being
   one: "ParityFrame switch between each frame when C4 = C9 = C0 = 0" (ch.
   19.5.5), and the padding goes on "without updating the video pointer"
   (ch. 11.2.6). */
static bool on_a_frames_first_line(const crtc_t *crtc) {
  return crtc->c4 == 0 && crtc->c9 == 0 &&
         !(holds_c4_on_r4_through_the_adjustment(crtc) && crtc->vertical_adjustment_in_progress);
}

/* Whether this type settles the coming frame's parity ahead of the frame, on
   the row R6 names. Types 0 and 2 do (ch. 19.5.2, 19.5.4); types 1, 3 and 4
   keep no such state and turn the parity over at each frame's own head
   (ch. 19.5.3, 19.5.5). */
static bool anticipates_the_parity(const crtc_t *crtc) {
  return crtc->type == 0 || crtc->type == 2;
}

/* The line either interlace mode adds at the end of a frame is added on the
   parity R6 anticipated, on a type 0 and a type 2 (ch. 19.6.1, 19.6.3).
   Types 1, 3 and 4 anticipate nothing and ask on the frame's own parity:
   "if ParityFrame is even, then an additional line and a MID-VSYNC are
   scheduled" (ch. 19.5.3, 19.5.5), and for those three the line "does not
   depend on the C4=R6 equivalence, unlike CRTC's 0 and 2" (ch. 19.6.2,
   19.6.4). Ch. 19.6.4 asks two things more of a type 3 or 4 on that line.
   That "C4 is not incremented (unlike all other CRTC's)" is here, those two
   holding C4 on R4 through every additional line
   (holds_c4_on_r4_through_the_adjustment). That the line takes no parity
   with it is not — "the additional line generated does not consider parity
   states as on other CRTC's. C9 will always be 0, even if the other lines
   are odd on C4=R4" — its C9 and parity being here what any additional
   line's would be. */
static bool interlace_line_asked_for(const crtc_t *crtc) {
  return interlace_asked(crtc) &&
         (anticipates_the_parity(crtc) ? crtc->parity_r6 : !crtc->parity_frame);
}

/* The interlace video mode as R8 holds it, which is not always as the
   counters have it: R8's two low bits both set ask for it, and the chip
   takes it up at the head of the next line (ch. 19.1, 19.8.1). */
static bool interlace_video_asked(const crtc_t *crtc) {
  return interlace_asked(crtc) && (crtc->registers[8] & 2) != 0;
}

/* ParityC9, which fills bit 0 of the raster address in the interlace video
   mode: "ParityC9 = C4.0 xor ParityFrame" (ch. 19.5.2). Where R9 is odd the
   rows come out alternately even-lined and odd-lined as C4 advances on a
   type 0, which
   is how a pair of them keeps the same length on both frames; where R9 is
   even every row takes the frame's own parity. The Compendium holds this in
   a state it updates at a row's end and only while R9 is odd, which leaves
   it stale where R9 is even; read from C4 it says the same thing, except
   where R9's own parity is changed inside a line — the stored state would
   carry the old parity to the row's end, and this one moves the raster
   address under the line being drawn, which is the very thing ch. 19.8.1
   gives the delayed take-up to prevent. Nothing we can run grades it. */
static bool parity_c9(const crtc_t *crtc) {
  if (holds_its_c9_parity(crtc)) {
    return crtc->parity_c9_held;
  }
  /* A type 2 takes the frame's parity and nothing besides. Its "C9
     management has been carried out in a simple way, not without introducing
     some constraints (R9 odd for example)", and so "parity is respected
     whatever the values of R9 and C4", where "on the other CRTCs, R9 defines
     a total number of lines to share between 2 frames, which is a problem
     when this number of lines is odd, and requires some adjustments in order
     to balance the lines between 2 frames" (ch. 19.5.4). Its own tables show
     the difference: ch. 19.8.3's switching diagrams give an even frame's C4=1
     row the same eight addresses as its C4=0 row, where the balancing below
     would alternate them. */
  if (crtc->type == 2) {
    return crtc->parity_frame;
  }
  /* A type 0 takes it from the row instead: where a row is an odd number of
     lines the two frames must share them, so an odd C4 runs on the
     parity opposite the frame's. The three above never reach here — a
     type 1 reads the same rule off an even R9 rather than an odd one,
     which the reversal above carries, and all three keep the state
     instead because a write can set it against the row. */
  bool odd_lined_rows = (crtc->registers[9] & 1) != 0;
  if (odd_lined_rows && (crtc->c4 & 1) != 0) {
    return !crtc->parity_frame;
  }
  return crtc->parity_frame;
}

/* C9.VMA, the raster address (ch. 19.8.1). It is what leaves the chip on
   RA and what the late VSYNC of an odd row is timed by, and on every type
   but one it is also what R9 is measured against. In the interlace video
   mode a row covers two rows' worth of memory and the two frames take
   alternate lines of it, while the counter itself goes on counting by one,
   as ch. 19.8.1's tables print it on page 222 and in its exit tables, where
   its switching tables on page 223, and page 224's even frame, step it by two
   after the first row. The shift
   carries out of five bits rather than widening, so a row entered off its
   parity comes round to its limit instead of missing it: for an R9 of 6, at
   C9=19, which is a comparison a type 2 does not make. */
static uint8_t c9_vma(const crtc_t *crtc) {
  /* A type 2 takes the mode into the address the moment R8 asks for it or
     gives it up, the count going on as it was: "Activation of the IVM mode
     during the line immediately uses C9.IVM for the display", "this
     translation between C9 and C9.VMA is immediately considered during the
     creation of the displayed address, including during the line, from
     position C0 where R8 is modified" (ch. 19.8.3). */
  bool video_mode = crtc->type == 2 ? interlace_video_asked(crtc) : crtc->interlace_video_mode;
  if (!video_mode) {
    return crtc->c9;
  }
  /* "Another counter, C9.IVM, is used for displaying and managing video
     pointer updating ... C9.VMA=(C9.IVM*2) or Parity" (ch. 19.8.3), and it is
     a type 2's alone. */
  unsigned count = crtc->type == 2 ? crtc->c9_ivm : crtc->c9;
  return (uint8_t)(((count << 1) | (parity_c9(crtc) ? 1u : 0u)) & C9_BITS);
}

/* The line the count goes on from, where the doubling is about to start or
   stop under it. Ch. 19.8.2 gives a type 1 one counter and it is the
   address, and ch. 19.8.4 gives types 3 and 4 the same one — "C9 = C9+2",
   then "C9 = C9 or ParityC9": in the mode it steps by two with ParityC9 in the bit it leaves,
   and "as soon as R8 returns to 0, the counting logic normally resumes" —
   from the line the address had reached. This chip keeps that as a count
   and a parity, ch. 19.8.1's arrangement, so the two have to be handed back
   to each other wherever a mode is taken up or given up in the middle of a
   row: doubled where the doubling stops, halved where it starts, which is
   also where the bit ch. 19.5.3 has the write settle arrives when the write
   was too early to see it. At a row's head both are zero and neither moves,
   which is every frame that asks for the mode and keeps it. The frame's
   padding is measured against whatever this hands back, so an edge inside
   R5's lines reconciles that comparison too — and the count it is measured
   against while the mode stands is the count and not the address, where ch.
   11.3.3 asks for "the number of the next additional line (C9+1)" with C9
   the address. That reading is not here. */
static uint8_t c9_the_count_goes_on_from(const crtc_t *crtc) {
  bool asked = interlace_video_asked(crtc);
  if (!holds_its_c9_parity(crtc) || crtc->interlace_video_mode == asked) {
    return crtc->c9;
  }
  return asked ? (uint8_t)(crtc->c9 >> 1) : c9_vma(crtc);
}

/* R9 read to the nearest line of ParityC9's own parity — up on a type 0
   and on types 3 and 4, whose rows end where the address reaches or passes
   R9 ("If C9 >= R9", ch. 19.8.4), which is the first line of the row's own
   parity at R9 or above; down on a type 1 below — which is the limit a row
   ends on while the
   raster address carries parity in bit 0. On a type 0: The
   Compendium says this three ways that do not agree — "R9 + ParityFrame"
   (ch. 19.8.1), "R9 or ParityC9" (its note), and ch. 19.3.3's "it suffices
   to ignore bit 0 ... and to manage this bit 0 as that of frame parity" —
   and all three coincide where R9 is even. Where it is odd only this one
   answers the table in ch. 19.5.2, which for R9=7 runs a row of even lines
   to 8 and a row of odd lines to 7: the five-then-four that holds a pair of
   rows at nine lines. Reading up carries out of five bits at an R9 of 31,
   where it gives a limit of 0 and rows one line long — undocumented, and
   the alternative is a limit no address can reach and a frame that never
   ends. */
static uint8_t r9_with_parity(const crtc_t *crtc) {
  unsigned r9 = crtc->registers[9];
  unsigned off_by_one = (r9 ^ (parity_c9(crtc) ? 1u : 0u)) & 1u;
  /* A type 1 reads it down to that parity where a type 0 reads it up. Ch.
     19.8.2 gives that type's counting outright and ends a row on "(C9 and
     %11110) == (R9 and %11110) (test C9/R9 excluding parity)", which is the
     limit read down; ch. 19.4.2 says the same from the programmer's side,
     R9 wanting "the value N-1" for a character of N lines where ch. 19.4.1
     asks a type 0 for "value N-2". It is why the two want R9 "programmed
     respectively with 6 and 7" for the same four lines (ch. 28.1.7).
     Reading down carries out of five bits at an R9 of 0, where ch. 19.8.2's
     own counting also runs a row of sixteen, as reading up does at 31. */
  if (crtc->type == 1) {
    return (uint8_t)((r9 - off_by_one) & C9_BITS);
  }
  return (uint8_t)((r9 + off_by_one) & C9_BITS);
}

/* Writing R8 moves two things and they do not move together (ch. 19.8.1):
   the parity in the limit follows R8 at once — "the parity is however
   considered immediately for R9" — while the doubling of what is measured
   against it waits for the next C0=0. So the line a mode is entered on
   measures C9 against a limit that already carries parity, and the line it
   is left on measures the raster address against one that no longer does.
   Both counting bugs the Compendium offers a program as a way of reading
   its current parity are those two lines: a mode entered on C9=R9 with an
   odd parity finds the limit a line higher and overruns, and one left on
   C9.VMA=R9+1 finds it a line lower (ch. 19.5.2).

   On the line a mode is entered the limit takes ParityC9 and not
   ParityFrame. The two differ only where R9 is odd, and every table that
   enters a mode does so either with an even R9 or at C9=0, where the
   comparison cannot bite — so the Compendium settles this nowhere.
   ParityC9 is the bit that will fill the address, and a limit of the other
   parity is one no address of that row could ever meet. All of this is the
   four types that halve a row; the first lines below are a type 2's. */
static bool row_is_on_its_last_scanline(const crtc_t *crtc) {
  /* A type 2 measures the count and not the address: "in 'Interlace' mode, C9
     is compared with R9 in a conventional way to process C4" (ch. 19.8.3), so
     its row is R9+1 lines whatever the mode — "when R9 = 7, we have C4
     characters of 8 lines for each frame" (ch. 19.4.3, a chapter about this
     type). The other four ask their programmer for half of it instead, R9
     holding a pair of frames' lines rather than one frame's: "value N-2" on a
     type 0 and on types 3 and 4, which "shares this feature with CRTC 0", and
     "the value N-1 in the 2 interlace modes" on a type 1 (ch. 19.4.1, 19.4.2,
     19.4.4). */
  if (crtc->type == 2) {
    return crtc->c9 == crtc->registers[9];
  }
  /* The two ASICs end a row wherever the address has reached or passed R9 —
     ch. 19.8.4's "C9 >= R9" — and a counter sent beyond it comes home rather
     than walking the five bits round: "if R9 is changed with a value less than
     or equal to C9, then C9 changes to 0 on the next line, and C4 goes to 0
     (if C4=R4) otherwise C4=C4+1 ... it is impossible to 'overflow' C9 on
     these CRTC's" (ch. 10.3.4.1), which ch. 11.3.3 says of R5 and R9 both.
     The register is compared bare because the address carries ParityC9 in its
     low bit: the first address at or past R9 is R9 read up to that parity, so
     the comparison finds the parity limit without being given it. */
  if (crtc->type == 3 || crtc->type == 4) {
    return c9_vma(crtc) >= crtc->registers[9];
  }
  /* The other three end a row on an equality, which is their own counting: ch.
     10.3.1.1 gives a type 0 the walk outright, "it will count to its maximum
     value (31) before looping back to 0". The limit keeps the parity only for
     as long as the register asks for the mode — read against the bare register
     the line a mode is left on misses its limit by one — and a type 0's limit
     loses that parity the moment the register does, which is the counting its
     own chapter describes. A type 1's row ends on ch. 19.8.2's comparison with
     the parity left out. */
  bool parity_in_the_limit = interlace_video_asked(crtc);
  return c9_vma(crtc) == (parity_in_the_limit ? r9_with_parity(crtc) : crtc->registers[9]);
}

/* C9.IVM goes on, which it does on every line of every row: "if (C9==R9/2)
   then C9.IVM=0 ... else C9.IVM=C9.IVM+1", and a row's own end zeroes it
   beside C9 — "C9=0 ; Management of C4 (C4++ or C4=0) ; C9.IVM=0". "This
   management of C9.IVM takes place all the time, including when the IVM mode
   is not activated" (ch. 19.8.3). The chapter gives the reset twice and not
   in the same terms: the algorithm turns it on C9 reaching R9/2, ch. 19.4.3
   on the counter itself reaching "the value of R9 'outside parity'". The two
   name the same line of every row whose head has zeroed the counter, and part
   only on a row entered out of phase with it, which is nowhere here. The
   algorithm is what is taken. */
static void c9_ivm_goes_on(crtc_t *crtc) {
  crtc->c9_ivm =
      crtc->c9 == (crtc->registers[9] >> 1) ? 0 : (uint8_t)((crtc->c9_ivm + 1) & C9_BITS);
}

/* Whether an R5 above 0 asks padding of a row's end whose C4 has gone past
   R4, as well as of the last line itself. Ch. 12.2's note gives it to a type
   0, "if C4 exceeds R4 on at least one of these events, it will return to 0
   once the additional line handling is complete". A type 2 does not: Shaker's
   C (P) leaves R5 at 1 with C4 carried past R4, and silicon runs C4 on round
   to 0, as ch. 12.1 has any C4 past R4 outside an adjustment do — "C4 counts
   up to its limit (127) and loops back". Types 1, 3 and 4 keep a type 0's
   here, which no chapter gives them; taken from them, and from a type 0,
   it moves no line Shaker grades. */
static bool pads_a_row_past_r4(const crtc_t *crtc) { return crtc->type != 2; }

static bool r5_asks_padding_here(const crtc_t *crtc) {
  const uint8_t *registers = crtc->registers;
  bool row_asked =
      crtc->c4 == registers[4] || (crtc->c4 > registers[4] && pads_a_row_past_r4(crtc));
  return registers[5] != 0 && row_asked && row_is_on_its_last_scanline(crtc);
}

/* Whether a type 0's line end moves C4 on comparisons its last character
   found holding, whatever an R4 or R9 write made on that character did to
   them: "there is a special case in this counting logic when R9 is modified
   exactly at the position C0 equals R0, while C9 was equal to R9 before C0
   reached R0. In this case, C4 is still incremented. This impacts the
   results of C4 and C9, as it can result in a situation where both C4 and
   C9 are incremented simultaneously" (ch. 10.3.1.2). C9's own comparison
   takes the register written, and ch. 11.2.2 draws the same on a frame's
   last line that padding follows, "we end up with C4==39 and C9==8". R4 is
   kept the same way, which is Shaker's E (1): R4 moved off C4 on that
   character of a frame's last line with R5 at 20, and silicon opens the
   adjustment on R4+1 and C9 at 0 and runs its twenty lines, as though
   nothing had been written. Ch. 11.2.2 puts that character in the window
   where an R4 write turns C9's comparison over to R5 instead; silicon does
   not. A write there can still make the comparisons hold, as a write
   anywhere earlier in the line can: Shaker's E (3) writes R9 onto C9 on
   that character of an ordinary row, and silicon's C4 moves on at once.
   Inside an adjustment that is ours, and nothing grades it. A line of two
   characters is left out (crtc_access): its C0=1 is also the character ch.
   10.3.1.2's own exception names, which spends an unmade last line on an
   adjustment, and that this exception rather than the C0==R0 case governs
   it there is ours. */
static bool keeps_its_last_characters_comparisons(const crtc_t *crtc) {
  return crtc->type == 0 && crtc->r4_or_r9_written_on_the_last_character;
}

static bool row_ends_for_c4(const crtc_t *crtc) {
  return row_is_on_its_last_scanline(crtc) ||
         (keeps_its_last_characters_comparisons(crtc) && crtc->row_ended_before_that_write);
}

static bool c4_stands_on_r4_for_c4(const crtc_t *crtc) {
  return crtc->c4 == crtc->registers[4] ||
         (keeps_its_last_characters_comparisons(crtc) && crtc->c4_stood_on_r4_before_that_write);
}

static void count_a_line_on(crtc_t *crtc) {
  if (row_is_on_its_last_scanline(crtc)) {
    crtc->c9 = 0;
    crtc->c9_ivm = 0;
    enter_character_row(crtc, (uint8_t)(crtc->c4 + 1));
  } else {
    bool c4_moves = row_ends_for_c4(crtc);
    c9_ivm_goes_on(crtc);
    crtc->c9 = (uint8_t)((c9_the_count_goes_on_from(crtc) + 1) & C9_BITS);
    if (c4_moves) {
      enter_character_row(crtc, (uint8_t)(crtc->c4 + 1));
    }
  }
}

/* "On CRTC 2, if the interlace mode is disabled (R8=0) while the 'Interlace'
   line is displayed, then the 'Last Line' condition is cancelled. The current
   line is no longer considered as an interlace line. C9 then continues to
   count to R9, and C4 is increasing if it is different from R4" (ch. 11.9).
   Ch. 19.6.3 gives it again as the other half of "a noticeable bug on the
   management of the additional line", and names the mode differently: "if
   the IVM mode is disabled during the additional line ... C4 will increment
   until it reaches R4". Both write R8=0. Where they part, R8 taken from 3 to
   1 or from 1 to 0, ch. 11.9 is taken, it being the chapter about this line
   and the mode it names, "(IVM/non-IVM)", being what adds the line at all.
   Disabled while the line is displayed is read as not asked for at the
   line's end, a character after the C0=R0 read that asks for the line after
   it: a write made on the line's last character, after that read, gives it
   up, and one given up and asked for again inside the line is not given up.
   Nothing grades those. */
static bool gives_up_interlace_on_its_interlace_line(const crtc_t *crtc) {
  return crtc->type == 2 && !interlace_asked(crtc);
}

/* A frame begins where the last one is done with, whatever the counters
   read on the way: C4 of 127 carries the interlace line itself to a C0, C4
   and C9 all zero, and a frame that read its own head off those would renew
   the line under the line it had just given and never end. One interlace
   line to a frame (ch. 11.9), and the frame it was given to is what spends
   it, not the adjustment that carried it — save a type 2's line given up,
   which was no interlace line after all. */
static void begin_frame(crtc_t *crtc) {
  /* "When the IVM state which authorizes the consideration of parity in the
     test C9 = R9 becomes active with a RFD, it is no longer possible to
     deactivate it until the frame is finished" (ch. 11.6.2). */
  crtc->row_end_test_is_faulty = false;
  crtc->vertical_adjustment_in_progress = false;
  crtc->adjustment_opened_at_c4_of_zero = false;
  crtc->r4_moved_at_a_lines_end = false;
  crtc->adjustment_on_its_last_line = false;
  crtc->c9 = 0;
  /* A frame ends on the branch that zeroes both, "C9=0 ; Management of C4
     (C4++ or C4=0) ; C9.IVM=0" (ch. 19.8.3), and a counter carried into a row
     would show it the four addresses of a row it is not on. */
  crtc->c9_ivm = 0;
  crtc->c5 = 0;
  crtc->interlace_line_given = false;
  crtc->frames_counted++;
  enter_character_row(crtc, 0);
}

/* "The additional management only becomes definitively irreversible if
   C4==R4 and C9==R9 when C0 reaches R0. However, if C4==R4 and C9==R9 in
   position C0==R0, and R4 or R9 is modified in this position, then the
   additional management remains true. The values of R4 and R9 are used for
   counting and the lines thus calculated are part of the additional lines"
   (ch. 11.2.4). Shaker's E (1) grades it on a type 1: R4 or R9 moved on
   the last character of a frame's last line with R5 at 20, and silicon runs
   the twenty lines it would have run, counting C9 against the R9 written. A
   last line with no padding asked of it is unmade there as readily as
   earlier in the line, which is A (U)'s photograph on a real type 1. */
static bool a_type_1s_padding_outlives_the_write(const crtc_t *crtc) {
  return crtc->type == 1 && crtc->r4_or_r9_written_on_the_last_character &&
         crtc->c4_stood_on_r4_before_that_write && crtc->row_ended_before_that_write;
}

/* "CRTC 1 activates an internal additional management state if R5>0 when C4
   should return to 0 at the end of the frame (C4=R4, C9=R9)" (ch. 11.3.2).
   The parenthesis is read here rather than assumed from the run, because the
   chip reaches this rule at characters where it does not hold: a run opened
   because an R4 or R9 write unmade the last line under it is a frame
   postponed rather than ended, and one the R5 window admits with C4 already
   past R4 was never going to return C4 to 0 either. It also holds inside a
   run already standing, where C4 comes back round to R4. Ch. 11.3.1 is
   headed "CRTC's 0, 2" and gives those two the plain overflow and no state
   at all, which is why only a type 1 takes anything. */
static bool takes_the_r5_state(const crtc_t *crtc) {
  bool c4_should_return_to_0 =
      (crtc->c4 == crtc->registers[4] && row_is_on_its_last_scanline(crtc)) ||
      a_type_1s_padding_outlives_the_write(crtc);
  return crtc->type == 1 && crtc->registers[5] != 0 && c4_should_return_to_0;
}

/* A run of additional lines opening. Taking the state here rather than
   reading it line by line is what keeps a frame from being decided by the R5
   of the frame before it. */
static void open_the_adjustment(crtc_t *crtc) {
  if (crtc->vertical_adjustment_in_progress) {
    return;
  }
  crtc->vertical_adjustment_in_progress = true;
  crtc->r5_opened_the_run = takes_the_r5_state(crtc);
  /* "However, if R4 was modified to C0==R0 with R4>0, then VMA is not
     updated with R12/R13 when C4=1" (ch. 11.2.4), read from the last R4 the
     frame was given: a later write anywhere takes an earlier one's answer
     away, which is wider than the chapter's own sentence and what nothing
     here tells apart, since an R4 above 0 left standing from an earlier line
     moves the row the run opens on instead. */
  crtc->adjustment_opened_at_c4_of_zero = crtc->c4 == 0 && !crtc->r4_moved_at_a_lines_end;
}

/* How many lines a VSYNC lasts. "This number of lines can be programmed on
   CRTC's 0, 3 and 4 (via register R3h). It is fixed at 16 for CRTC's 1 and
   2 (and for CRTC's 0, 3, 4 when R3h=0)" (ch. 16). C3h counts on four bits,
   so a limit of 0 is the same comparison as a limit of 16, and the two
   types that cannot be programmed simply never read R3h. */
static uint8_t vsync_lines(const crtc_t *crtc) {
  if (crtc->type == 1 || crtc->type == 2) {
    return 0;
  }
  return (uint8_t)(crtc->registers[3] >> 4);
}

/* Whether this type decides the frame's end, and the padding after it, where
   the line ends rather than at its head. The two ASICs do: "the modification
   of register 4 is considered immediately at the end of the line", so that
   "if R4 is updated with a value less than C4, then there is overflow of the
   C4 counter" (ch. 12.5), and an R9 written at or under C9 on a frame's last
   row ends the frame on the next line, ch. 10.3.4.1's table giving the next
   line 0 in both C9 and C4 whatever C9 the write found. The padding follows
   from the same moment: "R5 management is considered on each C0 position" on
   types 1 to 4 (ch. 11.4.1). Type 0 decides both while C0 is 0 or 1 and holds
   them, turns a last line unmade at C0=1 into an adjustment, and gives R5 a
   deadline of its own (ch. 10.3.1.2, 12.2, 13.2) — its own chapters'
   exceptions, which the ASICs' do not share. A type 1 has none of them:
   "everything is pure logic" (ch. 10.3.2.2), R4 written with the value of C4
   on a row's last line ends the frame — "if we were on the last line
   (C9=R9), then C9 goes to 0, C4=0" (ch. 12.3) — and an R4 or R9 moved on a
   frame's last line while R5 asks for padding "is taken into account
   immediately to postpone the end of the frame (in other words the
   additional management is deactivated)" (ch. 11.2.4). Shaker's A (U),
   photographed on a real type 1, reads both R4 written onto C4 and R4 moved
   off it on characters #3C to #3F of a last line as taken; its E (1) grades
   the postponing on fourteen lines. A type 2 keeps a last line of its own
   (decide_a_type_2s_last_line). */
static bool takes_the_frame_end_where_the_line_ends(const crtc_t *crtc) {
  return crtc->type == 1 || crtc->type == 3 || crtc->type == 4;
}

/* Whether this type asks R5 of its last line to the line's end, the frame's
   end itself being settled earlier: a type 2, whose "Last Line" state "can no
   longer be modified during the current line" (ch. 12.4.1) while "R5
   management is considered on each C0 position" (ch. 11.4.1). Shaker's C (P)
   holds it to that, with R5 written at C0=#26 of a last line. Only the line
   that state names is padded, R5's lines following a last line (ch. 12.4.1),
   so one unmade at C0=0 is not — save a given-up interlace line (below) —
   and one an R4 or R9 write makes last later in the line is. An R5 written
   while C0 names R0 is taken, as on the ASICs and a type 1, which nothing
   grades; on a type 1 an R5 raised from 0 there also sets off "a bug
   described in chapter 11.6", the RFD (notice_an_rfd). */
static bool asks_r5_to_the_end_of_the_last_line(const crtc_t *crtc) { return crtc->type == 2; }

/* Whether a last line unmade at C0=1 is spent on an adjustment, which is a
   type 0's exception (ch. 10.3.1.2, 12.2). A type 2's cannot be unmade —
   "when the 'Last Line' state has become true, it can no longer be canceled
   during the current line" (ch. 12.4.1) — and the other three settle theirs
   where the line ends. */
static bool spends_an_unmade_last_line_on_an_adjustment(const crtc_t *crtc) {
  return crtc->type == 0;
}

/* Whether the block is lifted without the comparison changing, which is the
   two ASICs' exception. Ch. 16.3's second protection, the equality having to
   change, "was not renewed" on them: "There is no VSYNC reentrancy protection
   mechanism on these circuits. If the condition C4=R7 and C9=C0=0 has not
   changed and is renewed in the absence of an active VSYNC, then a VSYNC
   starts again" (ch. 16.4.4). So every line C9 begins at 0 lifts their block
   (enter_scanline). Every R7 write that does not set it lifts it as well
   (crtc_access), a reading of ours that no chapter asks for and nothing
   grades, ch. 16.4.4 speaking only of the condition renewed at C9=C0=0. */
static bool has_no_vsync_reentrancy_protection(const crtc_t *crtc) {
  return crtc->type == 3 || crtc->type == 4;
}

/* Whether a line that never reaches C0=1 stands the counters still, which is
   a type 0's alone: "On CRTC's 1, 2, 3 and 4, this value (R0=0) is not a
   problem. Neither blocking C9 nor additional line C4=1, but it is more
   subtle for CRTC 2" (ch. 13.2.7), "if R0 is 0, then C9 and R4 continue to be
   managed normally" (ch. 13.3, 13.5), and a type 2 "doesn't have any problem
   for the counting of C9 and C4 when R0=0" (ch. 13.4.1). Shaker's B (P)
   measures it: the R4 its search finds counts the rows a 74-microsecond
   stretch of R0=0 leaves behind, and Shakerland photographs a type 1's #2B
   and the ASICs' #48, a line every microsecond, where a type 0's #20 is the
   standstill. */
static bool stands_still_on_a_line_of_one_character(const crtc_t *crtc) { return crtc->type == 0; }

/* Whether the VSYNC's line count holds on a line that never reaches C0=1
   while C9 and C4 go on, which a type 1's does by a reading of ours: the
   chapters do not say what clocks C3h there. Shaker's A (I) writes R0=0 on
   the last line before C4 meets R7 and reads the pulse after the stretch,
   and Shakerland photographs a type 1 still in it at every read and a type 2
   out of it, its lines spent a microsecond each. */
static bool holds_the_vsync_count_on_a_line_of_one_character(const crtc_t *crtc) {
  return crtc->type == 1;
}

/* The C9=R9 test a type 1 makes where C0 meets R1, which captures VMA' and
   ends VMA's taking of R12/R13. An RFD takes the parity into it: "The
   activation of an RFD implies a test of R9 carried out with the current
   parity. On the first frame (case 1), VMA' is no longer updated when C0
   reaches R1 (because the test C9=R9 is faulty) ... On the second frame (case
   2), VMA' is updated when C0 reaches R1 and C9=R9" (ch. 11.6.1), and an "IVM
   ON/OFF", which sets an even parity, gives case 1 on every frame where it
   comes before the RFD and case 2 where it comes after (ch. 11.6.2). That the
   faulty frame is the one the RFD found even, whatever R9 holds and whatever
   the parity does after, is ours, from Shakerland's photographs of Shaker's D
   (9) on a type 1: the test passes on an odd frame at C9=R9=14, fails on an
   even one at 14, 7 and 6, and still passes after an IVM ON/OFF has made the
   frame even below the RFD. */
static bool the_row_end_test_passes(const crtc_t *crtc) {
  return row_is_on_its_last_scanline(crtc) && !crtc->row_end_test_is_faulty;
}

/* An RFD owed is set off where the line ends: "this paradox will generate an
   RFD state, which will be triggered at the end of the line" (ch. 13.7.1.2).
   The C9=R9 test is made again there with the parity taken in, so that on
   case 2 "a RFD triggered on the last line C9=R9 disables the state allowing
   VMA to be updated with R12/R13" (ch. 11.6.1) and on case 1 the state
   stands. "If R4 is modified (but C9==R9) ... R12/R13 are considered 1 frame
   out of 2" (ch. 13.7.1.2). An R5 of #10 leaves the parity out on a CRTC
   1-B, as one of the two machines Shakerland photographs Shaker's B (O) on
   does. Where C0 never meets R1, "the condition C9=R9 is enough to deactivate
   the update of VMA with R12/R13" (ch. 11.6); that it is the same test, the
   parity taken in, is ours. */
static void trigger_an_rfd(crtc_t *crtc) {
  bool triggered = crtc->rfd_at_the_line_end;
  crtc->rfd_at_the_line_end = false;
  crtc->r0_widened_on_the_last_line = false;
  if (triggered) {
    crtc->row_end_test_is_faulty =
        crtc->row_end_test_is_faulty || (crtc->rfd_takes_the_parity && !crtc->parity_frame);
    crtc->vma_takes_the_offset = true;
  }
  bool c0_never_meets_r1 = crtc->registers[1] > crtc->registers[0];
  if ((triggered || c0_never_meets_r1) && the_row_end_test_passes(crtc)) {
    crtc->vma_takes_the_offset = false;
  }
}

/* On a type 0 a line that never reaches C0=1 leaves C9's management
   disabled, and then "all of the CRTC counters are frozen as long as R0=0"
   (ch. 13.2.1) — the VSYNC's line counter with them, which is why a VSYNC
   begun there "is not deactivated if R3h was worth 1" (ch. 16.4.1.2); on a
   type 1 that line counter alone stands. On a type 0 one thing still lands:
   the C4 increment the last managed boundary armed, and once only, because
   "this increment is deactivated because it has taken place" (ch. 13.2.4) —
   and where it falls on a last line an adjustment begins with it (ch.
   13.2.6). In a line that does reach C0=1 the arming and the landing fall on the
   same boundary, so nothing here is felt. */
static void enter_scanline(crtc_t *crtc) {
  const uint8_t *registers = crtc->registers;
  crtc->line_before_ended_its_padding = false;
  trigger_an_rfd(crtc);
  /* The disarm is read at C0=3 because a write made at C0=2 lands there, and
     a line of three characters has no C0=3 to read it at — so it is read
     here, where that write has landed just the same. The chip parts its
     narrow lines at "R0 < 2" (ch. 11.2.2, 12.2) and so does this. */
  if (registers[0] == 2 && registers[5] == 0 && !interlace_line_asked_for(crtc) &&
      !crtc->vertical_adjustment_in_progress) {
    crtc->vertical_adjustment_armed = false;
  }
  if (!crtc->c9_processing_managed && stands_still_on_a_line_of_one_character(crtc)) {
    if (crtc->c4_increment_armed) {
      crtc->c4_increment_armed = false;
      /* On a last line that increment is the additional management
         beginning, not a row advance: "C4 is incremented (i.e. 1). We are on
         additional management", and it "will remain so when C0 can once
         again exceed 1" (ch. 13.2.6). The chapter's condition is C9=R9 and
         C4=R4, which is the last line itself — an arm the R5 window admitted
         with C4 already past R4 is the neighbouring case, "C4's last
         hiccup", which that page gives the increment and no management.
         Saying so is what keeps the C0<2 assessment later in this tick from
         taking the arming back, C4 having just moved off R4 and the last
         line with it. */
      if (crtc->last_line) {
        open_the_adjustment(crtc);
      }
      enter_character_row(crtc, (uint8_t)(crtc->c4 + 1));
    }
    /* The one register the freeze does not shut out: "updates to registers
       R4, R5 and R9 are no longer considered as long as R0=0. On the other
       hand, R8 continues to be considered each time C0=0" (ch. 13.2.1). A
       frozen chip's address stands where it stood, so the count and the
       parity are handed back to each other here as they are at a running
       line's end, or the doubling would move an address the freeze is
       holding still. C9.IVM stands with them, a counter going on under a
       frozen line being another way to move that address. */
    crtc->c9 = c9_the_count_goes_on_from(crtc);
    crtc->interlace_video_mode = interlace_video_asked(crtc);
    return;
  }
  /* C3h counts VSYNC scanlines on its 4 bits, so a width of 0 runs the full
     16 (ch. 6.1.2), which is every VSYNC on the two types that cannot
     program one. */
  if (crtc->vsync_began_mid_line) {
    /* A VSYNC that began away from the head of a line has its counter
       initialized at the next C0=0 rather than advanced there, which leaves
       the pulse longer than R3's high nibble by the rest of the line it
       began in: one begun during line 1 of 16 ends at the end of line 17
       (ch. 16.4.1). Types 1 and 2 initialize it with 1 instead and spend a
       line fewer, "the 'triggered' activation of the VSYNC count(ing) the
       line as if the VSYNC had started when C0=0" (ch. 16.4.2, 16.4.3;
       ch. 28.1.3 says the same of a type 1 alone, being a chapter about
       telling the types apart rather than about all of them). Both chapters
       scope it to a VSYNC begun because R7 was written to meet C4, which
       the half line an even interlaced frame begins on is not: one of those
       "starts when R7 was programmed before C4=R7" and so "lasts 16 lines"
       (ch. 28.1.4). */
    bool counts_from_one =
        (crtc->type == 1 || crtc->type == 2) && !crtc->vsync_began_on_its_half_line;
    crtc->c3h = counts_from_one ? 1 : 0;
    crtc->vsync_began_mid_line = false;
  } else if (crtc->vsync && (crtc->c9_processing_managed ||
                             !holds_the_vsync_count_on_a_line_of_one_character(crtc))) {
    crtc->c3h = (crtc->c3h + 1) & 0x0F;
    if (crtc->c3h == vsync_lines(crtc)) {
      crtc->vsync = false;
    }
  }

  if (takes_the_frame_end_where_the_line_ends(crtc) && !crtc->vertical_adjustment_in_progress) {
    bool row_ends = row_is_on_its_last_scanline(crtc);
    crtc->last_line = crtc->c4 == registers[4] && row_ends;
    /* The padding the head of the line armed by default is asked again of R5
       as it now stands, and of the interlace line as C0=R0 answered it, which
       is where ch. 11.9 puts that question on every type. R5 admitting a row
       whose C4 has gone past R4 is a type 0's rule (ch. 12.2), carried
       over, the ASICs' chapters saying nothing of it (pads_a_row_past_r4). */
    crtc->vertical_adjustment_armed = (row_ends && crtc->last_line && crtc->interlace_line_owed) ||
                                      r5_asks_padding_here(crtc) ||
                                      ((registers[5] != 0 || crtc->interlace_line_owed) &&
                                       a_type_1s_padding_outlives_the_write(crtc));
  }
  /* A type 2's padding is settled again where the line ends, for the line
     its last-line state names and no other: from R5 as it then stands and
     from the interlace line as C0=R0 answered it. */
  if (asks_r5_to_the_end_of_the_last_line(crtc) && !crtc->vertical_adjustment_in_progress) {
    crtc->vertical_adjustment_armed =
        crtc->last_line && (crtc->interlace_line_owed || registers[5] != 0);
  }
  /* The line was no interlace line after all: the adjustment carrying it is
     over, and the line is the frame's own, going on to the next unless the
     program has made it a last line too, when it ends the frame as any last
     line does. R5 asks padding of it only there, C4 standing on R4 at its
     row's end (pads_a_row_past_r4), read from the row's own comparison where
     a type 2's last line is read from its settled state; that is ours, and
     nothing grades it. */
  if (crtc->interlace_line_given && gives_up_interlace_on_its_interlace_line(crtc)) {
    crtc->vertical_adjustment_in_progress = false;
    crtc->interlace_line_given = false;
    crtc->vertical_adjustment_armed = r5_asks_padding_here(crtc);
  }
  /* The first line a type 2 turned into an additional line ends as that line
     ends a frame, and a new line 0 follows it. An adjustment armed on that
     same line comes first, which is our ordering and nothing grades. */
  bool frame_begins_again = crtc->frame_begins_again;
  crtc->frame_begins_again = false;
  if (crtc->vertical_adjustment_armed && counts_the_adjustment_on_c5(crtc)) {
    /* The row keeps its own count through all of it — "C9 is zeroed when
       C9=R9 and C4 is incremented" (ch. 11.2.3) — and C5 alone counts the
       lines, the run ending "when the number of the next additional line
       (C5+1 on CRTC 2, C9+1 on CRTC 0) reaches R5" (ch. 11.3.1, 11.3.2).
       The first line is entered before it is counted, ch. 11.2.3's table
       opening at C5=0 on it. Interlace asks for its own "after the R5 lines
       if necessary" (ch. 19.6.2, 19.6.3), which makes it the last of them. */
    uint8_t next_c5 =
        crtc->vertical_adjustment_in_progress ? (uint8_t)((crtc->c5 + 1) & C5_BITS) : 0;
    open_the_adjustment(crtc);
    /* The state a type 1 latches is not cleared by taking R5 back to 0:
       "the state is not deactivated, C4 does not return to 0 and C5 loops".
       Only a later R5 closes it — "if C5+1 reaches an R5>0, then the
       additional management changes C4 to 0 before deactivating its state"
       (ch. 11.3.2) — so a program can hold a frame open as long as it likes
       and close it on a line of its own choosing, which is what that
       chapter offers it.

       The hold is not endless, because "C4, however, continues to be
       compared to R4 to process the change from C4 to 0": C4 climbs the
       seven bits it has and comes back round to R4, which is where the
       state is read again. */
    bool r5_taken_to_zero_mid_run = crtc->r5_opened_the_run && registers[5] == 0;
    bool c4_came_round_to_r4 =
        r5_taken_to_zero_mid_run && crtc->c4 == registers[4] && row_is_on_its_last_scanline(crtc);
    bool r5_lines_spent = next_c5 == registers[5] && !r5_taken_to_zero_mid_run;
    bool interlace_line_falls_here =
        r5_lines_spent && crtc->interlace_line_owed && !crtc->interlace_line_given;
    if (crtc->interlace_line_given || (r5_lines_spent && !interlace_line_falls_here)) {
      crtc->vertical_adjustment_armed = false;
      begin_frame(crtc);
      crtc->line_before_ended_its_padding = true;
    } else {
      crtc->interlace_line_given = crtc->interlace_line_given || interlace_line_falls_here;
      crtc->c5 = next_c5;
      if (c4_came_round_to_r4) {
        /* "The additional management, however, remains activated": the run
           does not end on that comparison, the state is only taken afresh
           on it — and the R5 the program cancelled is the R5 it reads, so
           the state is not taken again. C5 goes on counting from where it
           stood, and the run ends where it wraps round to the 0 R5 now
           holds, which is ch. 11.3.1's overflow arriving late. */
        crtc->r5_opened_the_run = takes_the_r5_state(crtc);
        crtc->c9 = 0;
        crtc->c9_ivm = 0;
        enter_character_row(crtc, 0);
      } else {
        count_a_line_on(crtc);
      }
    }
  } else if (crtc->vertical_adjustment_armed) {
    /* This is the counting of the three that keep no C5 (ch. 11.1), though
       ch. 11.3.3 (below) parts the ASICs from a type 0.
       R5 is a quantity of lines, and C9 is compared with R9 before its
       increment: the line the chip would move to becomes the adjustment's
       own unless that line has reached R5 (ch. 13.2.4). Once C4 has left R4
       behind, C9 can no longer be zeroed, which is what lets it climb past
       R9 to reach an R5 larger than a row (ch. 11.2.2). "If C9==R9 then
       C4=C4+1 (and in additional management one [sic] only once if C4 was
       worth R4)" (ch. 13.2.1) — so both the zeroing and the increment ride
       on the row having reached its last line, and C4 returns to 0 when the
       adjustment is done whatever R4 holds by then. The two ASICs zero C9 as
       the run opens and compare it with R5 alone after that, C4 standing on
       R4 throughout. A type 0 moves C4 on what the line's last character
       compared (keeps_its_last_characters_comparisons), and zeroes C9 on R9
       as it stands. */
    bool holds_c4 = holds_c4_on_r4_through_the_adjustment(crtc);
    bool compared_with_r9 = !(holds_c4 && crtc->vertical_adjustment_in_progress);
    bool c4_on_r4 = c4_stands_on_r4_for_c4(crtc);
    bool c4_moves = compared_with_r9 && !holds_c4 && c4_on_r4 && row_ends_for_c4(crtc);
    bool c9_zeroes = compared_with_r9 && c4_on_r4 && row_is_on_its_last_scanline(crtc);
    uint8_t next_c9 = c9_zeroes ? 0 : (uint8_t)((c9_the_count_goes_on_from(crtc) + 1) & C9_BITS);
    /* The two ASICs end the run wherever the count has reached or passed R5,
       which is the comparison their row's own limit takes: "if R5 is modified
       with a value below C9+1, then the line is considered the last and
       additional management ends", and "whether with R5 or R9, it is
       impossible to overflow C9" (ch. 11.3.3). The other three are left the
       equality and spend the counter's whole round getting back to it. What
       keeps this off an ordinary frame is the zeroing above: a frame's own
       last line hands this a count of 0, which no R5 above it can meet. */
    bool ends_on_the_count_reached = crtc->type == 3 || crtc->type == 4;
    bool r5_lines_spent =
        ends_on_the_count_reached ? next_c9 >= registers[5] : next_c9 == registers[5];
    /* An adjustment a narrow line brought is entered before it is measured.
       Ch. 11.2.2 lists the ways one comes about with R5 at 0 — an R4 or R9
       moved at C0=1, "or if C0 can never reach 2 because R0 < 2" — and ch.
       13.2.1 and ch. 13.2.5, both of them inside their own R0=1 case, give
       that one a line: it lasts "1 line of 2 usec before ceasing (C4+1,
       C9=0)", and only "on the next line" does "the end of additional
       management reset C4 and C9 to 0". Wider lines measure first, which is
       ch. 13.2.4's reminder and what Shaker's graded E (1) holds us to — it
       times an R5 cancelled on a 64-character last line, and a chip that
       gave a line there would answer four of its seven a line too long. */
    bool entered_by_a_narrow_line =
        registers[0] < 2 && registers[5] == 0 && !crtc->vertical_adjustment_in_progress;
    if (r5_lines_spent && crtc->interlace_line_owed && !crtc->interlace_line_given) {
      /* The R5 lines are spent and interlace asks for one more, which is
         the last of them (ch. 19.6.1). C4 has already been incremented once
         for all the additional lines there are. */
      crtc->interlace_line_given = true;
      open_the_adjustment(crtc);
      crtc->c9 = next_c9;
      if (c4_moves) {
        enter_character_row(crtc, (uint8_t)(crtc->c4 + 1));
      }
    } else if ((r5_lines_spent && !entered_by_a_narrow_line) || crtc->adjustment_on_its_last_line ||
               crtc->interlace_line_given) {
      crtc->vertical_adjustment_armed = false;
      begin_frame(crtc);
    } else {
      /* And the ceasing after one line is the R0=1 case's alone. A line of
         one character keeps its run instead: "it will remain so when C0 can
         once again exceed 1. It is then R5 which controls the end ... To
         stop this management, program R5 with C9+1" (ch. 13.2.6). */
      crtc->adjustment_on_its_last_line = r5_lines_spent && registers[0] == 1;
      open_the_adjustment(crtc);
      crtc->c9 = next_c9;
      if (c4_moves) {
        enter_character_row(crtc, (uint8_t)(crtc->c4 + 1));
      }
    }
  } else if (crtc->last_line || frame_begins_again) {
    begin_frame(crtc);
    crtc->line_before_ended_its_padding = frame_begins_again;
  } else {
    count_a_line_on(crtc);
  }

  /* And the doubling R8 asks for is taken up here rather than where it was
     written: the status it sets "will be performed on the next C0=0, after
     the C9/R9 test of the line" (ch. 19.8.1), which is what keeps the
     raster address from moving under a line already being drawn. */
  crtc->interlace_video_mode = interlace_video_asked(crtc);

  /* A line C9 begins at 0 with R7 away from C4 lifts the block: "If R7 is
     modified and C4 is different from R7 when C9 goes back to 0, this allows
     the VSYNC blocking mechanism to be lifted" (ch. 16.3). Ch. 16.3's "if R7
     is changed" and ch. 16.4.1.2's "(C4 or R7 update)" are read as this
     condition shortened, ch. 13.2.2 allowing "two specific conditions" and
     no more. C4 moving has lifted the block already, so what this reads is
     an R7 written off C4 since the block was set, and one moved off and back
     before the next line C9 begins at 0 lifts nothing: in a BLOCKED VSYNC
     the VSYNC "can no longer occur on the value of C4=R7 until an unblocking
     condition is produced" (ch. 16.4.1.1). The two ASICs' block is lifted at
     every line C9 begins at 0, the equality changed or not. That moves
     nothing where C4 has moved; it matters at a frame's head on an R4 of 0
     and at the head of a padding held there. */
  if (crtc->c9 == 0 && (crtc->c4 != registers[7] || has_no_vsync_reentrancy_protection(crtc))) {
    crtc->vsync_blocked = false;
  }

  /* What the next boundary would do to C4, tested here as the chip tests it
     on the characters C0 names 0, 1 and 2, and kept against a boundary that
     finds C9 frozen (ch. 13.2.4). It must ask what the body above asks, or
     it does not predict it: an adjustment moves C4 once for all its lines
     together, "and in additional management one only once if C4 was worth
     R4" (ch. 13.2.1). */
  crtc->c4_increment_armed =
      row_is_on_its_last_scanline(crtc) &&
      (!crtc->vertical_adjustment_armed || crtc->c4 == registers[4] ||
       counts_the_adjustment_on_c5(crtc)) &&
      !(holds_c4_on_r4_through_the_adjustment(crtc) && crtc->vertical_adjustment_in_progress);
  crtc->c9_processing_managed = false;
}

/* Drawing a character advances the address and any HSYNC riding on it, and
   the latch that says the sync ended there is this character's alone. */
static void pass_a_character(crtc_t *crtc) {
  crtc->vma = (crtc->vma + 1) & 0x3FFF;
  crtc->hsync_ended_here = false;
  if (crtc->hsync) {
    crtc->c3l = (crtc->c3l + 1) & 0x0F;
    if (crtc->c3l == (crtc->registers[3] & 0x0F)) {
      crtc->hsync = false;
      crtc->hsync_ended_here = true;
    }
  }
}

/* Whether a line ends where C0 has gone past R0 as well as where it meets
   it, which is the two ASICs' way: "The C0 counter never exceeds the value
   of R0 when R0 is updated according to the timing described in the
   previous diagrams. If R0=0 and C0 is 0, it will not overflow" (ch.
   13.6.3). Those diagrams only widen R0, so that a width written under C0
   ends the line on the next character, where the other three run the
   counter the long way round, is ours. Shaker's D (U) reads it on both,
   status 1 under widths of 1 and 2 written so, photographed as #FC and #F8,
   and Shaker's A (5) and A (6) draw their 4 and 2 microsecond screens as
   photographed only with it; one of D (U)'s status plots is photographed a
   line from where this puts it (docs/cpc/crtc-clock.en.md). */
static bool never_runs_past_r0(const crtc_t *crtc) { return crtc->type == 3 || crtc->type == 4; }

/* C0 names the character being drawn and holds it for the whole of that
   microsecond, which is the position the Compendium gives a register write
   (ch. 13.2.1).

   The first tick draws rather than advances, because a chip that has drawn
   nothing has no character to leave behind. That cannot be a sentinel in
   C0: R0 takes all 256 values C0 does, and 255 is one a program can write,
   so a sentinel there would read as the end of a 256-character line. */
static void enter_character(crtc_t *crtc) {
  /* The first room holds what the ending stood on for the character it was
     taken on, and on a type 1 for the character after that as well. Shaker's
     B (6) is what sets both widths: its "4TH uSec ON C0=0" wants the first of
     every type and its "5TH uSec ON C0=0" the second of a type 1. */
  bool a_line_end_enters_its_second_character =
      crtc->a_line_end_is_kept && crtc->type == 1 && !crtc->a_character_was_drawn_since;
  crtc->the_line_end_before_is_kept = false;
  if (a_line_end_enters_its_second_character) {
    crtc->a_character_was_drawn_since = true;
  } else {
    crtc->a_line_end_is_kept = false;
    crtc->a_character_was_drawn_since = false;
  }
  if (!crtc->has_drawn_a_character) {
    crtc->has_drawn_a_character = true;
    return;
  }
  const uint8_t *registers = crtc->registers;
  pass_a_character(crtc);
  if (crtc->c0 != registers[0] && !(crtc->c0 > registers[0] && never_runs_past_r0(crtc))) {
    crtc->c0++;
    if (crtc->c0 == 1) {
      /* "C9 processing management ... would in principle be activated on
         C0=1 if C0 succeeded in reaching this value" (ch. 13.2.4). */
      crtc->c9_processing_managed = true;
    }
    if (crtc->c0 == 0) {
      /* R0 was moved under C0 and the counter came back the long way. */
      crtc->c0_reached_r0 = false;
    }
    return;
  }
  /* The chip has not quite finished deciding: a write landing on this same
     character clock is still in time to move R0 under the comparison that
     has just been made, so what the chip stood on is kept where it can be
     taken back. Ch. 13.6 draws every type a placement where "Update of R0 ok
     (just in time)" leaves the line running on and the next one where it is
     "not considered (too late)"; which of our microseconds those two land in
     is a question this chip cannot yet answer, its OUTI placements measuring
     one late against all three chronograms. The window is what carries that
     microsecond, and crtc.h says what it leaves unsettled. */
  if (crtc->line_end_rooms != 0) {
    /* A line of one character ends again on the second character of a
       type 1's window, and the end before stays within that type's reach:
       ch. 13.6.2 draws its OUTI on the "Previous R0=0" line going on a
       character further than ch. 13.6.1 draws a type 0's or 2's, at both
       placements it gives. */
    if (a_line_end_enters_its_second_character) {
      crtc->line_end_rooms[1] = crtc->line_end_rooms[0];
      crtc->the_line_end_before_is_kept = true;
    }
    crtc->line_end_rooms[0] = *crtc;
    /* One latch in the copy belongs to the character rather than to the
       line: this tick is about to spend the R3 write it records, and a
       line's end is no such write, so the copy carries none back. */
    crtc->line_end_rooms[0].r3_written_for_this_character = false;
    crtc->a_line_end_is_kept = true;
    crtc->a_character_was_drawn_since = false;
  }
  crtc->c0 = 0;
  crtc->c0_reached_r0 = true;
  enter_scanline(crtc);
}

/* Whether an HSYNC begins on this character, where C0 meets R2 with a width
   asked for (begin_the_hsync). Where it meets R2 on the character a sync has
   just ended on, the types part ways. "On CRTC 0, two HSYNC's cannot be
   contiguous if position C0=R2 is encountered when C3l reaches R3l, and R3l
   has not been modified on this position" (ch. 15.3.1), which is how a line
   shorter than its own sync avoids the endless one: at R0=0, R2=0 and an R3l
   of 1, "on a CRTC 0, the HSYNC will not take place. It will occur on the 3rd
   C0=0" (ch. 15.3.2). A write to R3 there is a type 0's exception, taken as
   the modification whatever value it carries: an OUT lands a whole byte on
   R3, and ch. 15.3 does not say whether one carrying the value R3l holds
   counts, so that is our reading. "On the CRTC's 1, 2, 3 and 4, there is a
   bug if C0=R2 on C0=R2+R3" (ch. 15.3.1), and there "the HSYNC does not end
   and C3 will overflow" (ch. 15.3.2): the sync runs on with C3l not zeroed,
   which counts on round to R3l, as ch. 15.3.4 and 15.3.5 draw it. */
static bool hsync_begins_here(const crtc_t *crtc) {
  const uint8_t *registers = crtc->registers;
  bool refused = crtc->type == 0 && crtc->hsync_ended_here && !crtc->r3_written_for_this_character;
  bool width_of_nothing_is_sixteen = crtc->type == 2 || crtc->type == 3 || crtc->type == 4;
  bool a_width_asked = (registers[3] & 0x0F) != 0 || width_of_nothing_is_sixteen;
  return crtc->c0 == registers[2] && !crtc->hsync && !refused && a_width_asked;
}

/* A type 2 keeps a "Last Line" of its own, which ch. 12.4.1 describes: it is
   evaluated "at the beginning of the line, on position C0==0" and "during an
   update of R4 and/or R9, if the 'Last Line Management' state is active", and
   "when the 'Last Line' state has become true, it can no longer be canceled
   during the current line". The head refuses "if the previous line was itself a
   last line" — the latch a line's HSYNC leaves (latch_the_previous_last_line) —
   and "if a HSYNC starts on position C0==0", which ch. 15.4.4 widens to a sync
   carried onto it from the line before: "we also have an active HSYNC on C0=0
   and the 'Last Line' condition is then not evaluated", and ch. 15.6 has a last
   line "cancelled if a HSYNC is placed on position C0=0". The management is
   "normally active, except when C4==0 and C9==0, that is to say when the
   current line is a first line of a frame". The head compares R4 and R9 as
   every write made before it left them; one made during its own character is
   read where it is made (read_a_type_2s_r4_or_r9_write). A C0 come round to 0
   by overflowing ends no line (enter_character), so it is taken for no head,
   and the line it is in goes on; that is ours. */
static void decide_a_type_2s_last_line(crtc_t *crtc) {
  if (crtc->c0 != 0 || !crtc->c0_reached_r0) {
    return;
  }
  const uint8_t *registers = crtc->registers;
  crtc->line_before_was_last = crtc->last_line;
  crtc->r9_at_the_line_head = registers[9];
  crtc->line_head_refused = crtc->previous_last_line || crtc->hsync || hsync_begins_here(crtc);
  crtc->last_line =
      crtc->c4 == registers[4] && crtc->c9 == registers[9] && !crtc->line_head_refused;
  crtc->last_line_management = crtc->c4 != 0 || crtc->c9 != 0;
}

/* And a write of R4 or R9 is judged on the character it is made on: against
   that character's HSYNC, its line's counters and the management as they then
   stand — "a modification of R4 and/or R9 outside HSYNC can allow satisfying
   the condition C4==R4 and C9==R9 and thus activate the 'Last Line' state", and
   "an update of R4 or R9 is ignored if it occurs during a HSYNC to set the
   'Last Line' state to true" (ch. 12.4.1, 15.6). The character is silicon's,
   from two photographs of Shaker 2.6 on a real type 2
   (https://shaker.logonsystem.eu/tests). Its C (7) writes R4 and R9 onto C4 and
   C9 at each of a line's 64 characters around an HSYNC from C0=46 to 59, R4
   first or R9 first, the two put back after or not: a write made at C0=45 makes
   the line last, one made at 59 does not, and one made at 63 still does. Its A
   (U) writes R4 onto C4 on a row's last line at C0=#3F, and the frame ends on
   the next line. Read a character later, where this chip reads a write's
   register for the comparisons a character clock makes, every one of those
   comes out a character early. "At the beginning of a line (C0==0), the
   comparison uses the updated value of R4, but the previous value of R9 (an
   update of R9 on C0==0 occurs too late for this evaluation)": an R4 written
   during the head's own character has the head compare again with R9 as it
   found it, which can unmake the head's answer, as the chapter's own example of
   R4 moved to 10 there does; an R9 written there cannot. That either register
   written there can still make the line last, as a write later in the line can,
   is ours. */
static void read_a_type_2s_r4_or_r9_write(crtc_t *crtc) {
  const uint8_t *registers = crtc->registers;
  if (crtc->address_register == 4 && crtc->c0 == 0 && crtc->c0_reached_r0) {
    crtc->last_line = crtc->c4 == registers[4] && crtc->c9 == crtc->r9_at_the_line_head &&
                      !crtc->line_head_refused;
  }
  if (crtc->last_line_management && !crtc->hsync && crtc->c4 == registers[4] &&
      crtc->c9 == registers[9]) {
    crtc->last_line = true;
  }
}

/* Decided while C0 is 0 or 1, and this type "no longer repeats this test on
   the other values of C0>1" (ch. 12.2, 10.3.1.2). A write still reaches that
   window from outside it: here a write is in force on the character after
   the one it was made on, so one made while C0 names 1 is read while it
   names 2. That, and reading the chapter's window at the character a write
   lands on where the chapter counts the character it was made on, are
   ours.

   What such a write does there the chapter gives both ways. It can make the
   comparison hold — "It is therefore not necessary to anticipate the
   programming of R4 (or R9) on the current line for the last line condition
   to be true on the following line. It is possible to modify R4 or R9 on the
   current line as long as C0<2 to validate the 'Last Line' state (and thus
   validate the reset of C4 on the following line)" — and it can break one,
   which "activates the vertical adjustment ... and the current line becomes
   the 'first' additional line": that is the adjustment below rather than a
   state taken back here, so only the making is read at C0=2. Later than that
   it reaches neither: "If R4 and/or R9 are modified mid-line when C0 > 1
   while the last line state is true (and there are no additional lines via
   vertical adjustment), this does not change C4 and C9, which will remain at
   0" (ch. 12.2). A type 2 decides by rules of its own, above.

   R8 reaches this comparison as it reaches the converse below, by moving
   the parity the row's limit is read up to, and the chapter names only R4
   and R9. Whether the chip lets it is the same open question that comment
   puts, answered the same way and graded by nothing. */
static void decide_last_line(crtc_t *crtc) {
  const uint8_t *registers = crtc->registers;
  if (crtc->type == 2) {
    decide_a_type_2s_last_line(crtc);
    return;
  }
  if (crtc->c0 < 2 || (crtc->c0 == 2 && !crtc->last_line)) {
    crtc->last_line = crtc->c4 == registers[4] && row_is_on_its_last_scanline(crtc);
  }
}

/* An R5 seen before C0 reaches 3 spends the line on a vertical adjustment
   instead of ending the frame, which is why the two states are exclusive.
   On every type but a type 2, C4 standing past R4 does not disqualify the
   line: the overflow rule is written "excluding vertical adjustment", and an
   adjustment that finishes returns C4 to 0 from wherever it had climbed (ch.
   11.2.2, 12.1, 12.2). This is the way back for a program that moved R4
   under its own counter, and the reason a split screen resynchronises
   instead of drifting; a type 2's counter goes the long way round to R4
   (pads_a_row_past_r4). */
static void begin_vertical_adjustment(crtc_t *crtc) {
  const uint8_t *registers = crtc->registers;
  /* A last line whose comparison held while C0 was 0 and 1 and does not
     hold now, because R4 or R9 moved under it, spends itself on an
     adjustment instead of ending the frame, and no R5 above 0 is wanted for
     that (ch. 10.3.1.2, 12.2, 13.2.1). Only a write made during the
     character C0 named 1 can leave things so: one made at C0=0 would have
     been seen by the last line's own second look, which is why the state
     and the comparison can disagree here and nowhere else. R8 is a third
     register that can do it, by moving the parity the limit is read up to,
     and the Compendium does not say whether the chip does: it names this
     comparison only where a row ends and where VMA' is captured, and one
     comparator makes it so everywhere. */
  if (crtc->c0 == 2 && crtc->last_line && spends_an_unmade_last_line_on_an_adjustment(crtc) &&
      (crtc->c4 != registers[4] || !row_is_on_its_last_scanline(crtc))) {
    /* "The current line becomes the 'first' adjustment line" (ch. 10.3.1.2),
       and a line already begun is past the disarm below (ch. 13.2.6). The
       arming itself was done on the characters C0 named 0 and 1. */
    open_the_adjustment(crtc);
  }
  /* The chip arms on any last line and asks what it is for afterwards: ch.
     12.1 gives the window, "this management of additional line(s) is managed
     when C0<2", ch. 13.2.5 what happens in it — "the CRTC assesses whether
     it is on the last line, and if so, arms an internal flag by default" —
     and leaves C0=2 to "assess the conditions for disarming ... in
     particular by testing the value of R5". The assessment takes an arm back
     on R5 alone, which is what lets a last line unmade at C0=0 unmake the
     arming with it (ch. 12.2). The interlace line is left out: its own
     question is put "on the last line of a frame" (ch. 11.9), and a line
     whose last-line state has just been unmade is not one. That reading is
     ours, and nothing we can run grades it. */
  if (crtc->c0 < 2 && crtc->last_line) {
    crtc->vertical_adjustment_armed = true;
  } else if (crtc->c0 < 2 && registers[5] == 0 && !crtc->vertical_adjustment_in_progress) {
    crtc->vertical_adjustment_armed = false;
  }
  /* R5 admits a line whose C4 has already gone past R4, which that
     assessment cannot see, on the types that pad one (pads_a_row_past_r4).
     It counts on the characters C0 names 0, 1 and 2, and a write lands in
     the microsecond after the tick that named it, so the last tick that sees
     one in time is the one naming 3 (ch. 11.2.2, 12.2, 13.2.1). */
  if (crtc->c0 < 4 && r5_asks_padding_here(crtc)) {
    crtc->vertical_adjustment_armed = true;
  }
  /* And the same deadline read the other way: a line armed on an R5 that
     the same line goes on to cancel is disarmed, and the last line it stood
     in front of is simply left standing. What is tested there is both of
     the things that ask for an additional line — "the additional management
     state is deactivated if there was no line programmed (R5=0 or no
     'Interlace Line'" — so a frame the interlace still asks a line of keeps
     its state whatever R5 has become (ch. 13.2.1, 13.2.5). It asks nothing
     of the counters, so it reaches a line the R5 arm admitted with C4
     already past R4 as readily as any other. What it cannot reach is an
     adjustment already begun (ch. 13.2.6). */
  if (crtc->c0 == 3 && registers[5] == 0 && !interlace_line_asked_for(crtc) &&
      !crtc->vertical_adjustment_in_progress) {
    crtc->vertical_adjustment_armed = false;
  }
  /* The line interlace adds is additional-line handling too, and asks for
     no R5 at all (ch. 19.6.1). Ch. 11.9 gives it a deadline of its own,
     later than a type 0's R5: the condition "is evaluated on the last line
     of a frame, when C0=R0", and "this latest line can be one of the
     adjustment lines displayed via R5" — so a program may turn the line on
     or off from inside an adjustment, long after R5's own window has shut
     on a type 0; a type 2 reads R5 a character later still (above). The answer
     is kept because the line it decides cannot begin until the next
     character. A frame that would have ended here is held open for it, and
     one already held open by R5 needs no holding. Shaker's C (P) grades that
     reach on a type 2 and bounds the deadline's character to C0=#2A..R0
     (docs/evidence/shaker-groups.en.md); R0 is the chapter's word. */
  if (crtc->c0 == registers[0]) {
    crtc->interlace_line_owed = interlace_line_asked_for(crtc);
    if (crtc->interlace_line_owed && crtc->last_line) {
      crtc->vertical_adjustment_armed = true;
    }
  }
}

/* A run of additional lines opened while C4 stood at 0 carries a type 1's
   offset into the C4 of 1 the run itself gives it: "if C4=0 before the
   additional management, then VMA is updated with R12/R13 and not VMA', and
   this as long as C4=1 (new value of C4 in additional management) ... it is
   then possible to modify the offset on each line C9 of C4=1 as one would do
   when C4=0" (ch. 11.2.4). Ch. 17.4.2 says the same of the same lines: "if
   C4 is 0 and additional row management begins (because R4=0 and R5>0), then
   C4 will be 1 for the first additional rows ... it is possible to modify the
   offset (R12/R13) on each line of this C4, but not of the following ones".
   The paragraph's own exception is taken at the open above. The RFD the
   sentence after it points at (ch. 11.6), where the same taking outlives C4
   altogether, is vma_takes_the_offset.

   Between the two quoted halves stands "in other words, the management of R1
   for the update of the video pointer no longer takes place", which ch. 11's
   other chapters use for the capture of VMA' at C0=R1 rather than for this
   load. It is read here as the reason the carry ends rather than as a rule
   of its own: ch. 11.6 has that update status put out by the C9=R9 test made
   at C0=R1, which is the line C4 leaves 1 behind on. The capture still
   happens, and a chip that withheld it would pass everything here. */
static bool offset_carries_into_the_adjustment(const crtc_t *crtc) {
  return crtc->type == 1 && crtc->vertical_adjustment_in_progress &&
         crtc->adjustment_opened_at_c4_of_zero && crtc->c4 == 1;
}

/* The scanline VMA' takes VMA on: a row's last, except that a type 2 in the
   interlace video mode leaves the pointer wherever its display counter is
   about to be zeroed instead. "The specific management of assignment of VMA'
   with VMA when C0==R1 is only processed when R8 is equal to 3. When R8 is
   equal to 0 or 2, this assignment takes place only when C9==R9" (ch.
   19.8.3). The line it is processed on is the counter's own: ch. 19.4.3 has
   that counter "initialized ... when it reaches the value of R9 'outside
   parity', in order to update the VMA video pointer without C4 being
   incremented", and the update "no longer takes place when C4 is inc[remented]
   because it takes place only when C9.IVM = R9 (excluding parity)". An odd R9
   meets that twice to a row, at the halfway line and again at the row's end,
   which is the "update of video pointer every 4 lines" an R9 of 7 is described
   by; an even R9 meets it once, the row ending a line before the counter comes
   round, and ch. 19.8.3 says what that costs: "If R9 is even, C9 reaches R9
   before C9.IVM reaches R9 (out of parity) and the VMA' video pointer is not
   transferred into VMA".

   The algorithm alone answers neither R9. It puts VMA'=VMA inside its
   "If (C9==R9/2)" branch and names no transfer at the row's end, which gives an
   odd R9 one update where the chapter's prose asks for two, and — kept beside
   the ordinary row-end capture — gives an even R9 two where that prose says the
   row's end loses it. The counter's own coming-round is the one reading that
   satisfies both. */
static bool the_pointer_is_left_on_this_scanline(const crtc_t *crtc) {
  if (crtc->type == 2 && crtc->interlace_video_mode) {
    return crtc->c9_ivm == (crtc->registers[9] >> 1);
  }
  /* The two ASICs leave the pointer once before a frame's padding and on none
     of the padding itself: "the video pointer is updated before the start of
     the additional lines (VMA'=VMA) when C0=R1. Additional management just
     set's C9 to 0 and compare's C9 with R5 to deactivate this management,
     without updating the video pointer" (ch. 11.2.6). A type 0 does capture
     through its padding, which is ch. 11.2.2's own table walking its pointer a
     row's worth at each of those lines, and the predicate below is that
     chapter's. Their row ending wherever C9 has reached or passed R9 is what
     makes the two part: every padding line meets that, and would leave the
     pointer a row further on for each one of them. */
  if ((crtc->type == 3 || crtc->type == 4) && crtc->vertical_adjustment_in_progress) {
    return false;
  }
  return row_is_on_its_last_scanline(crtc);
}

/* R12/R13, the address a frame begins at, in the fourteen bits the
   pointers have. */
static uint16_t the_offset(const crtc_t *crtc) {
  return (uint16_t)(((crtc->registers[12] << 8) | crtc->registers[13]) & 0x3FFF);
}

/* Whether a type 2's padding ends with the line being drawn, the frame
   beginning after it: the R5 lines spent with no interlace line asked for, or
   the interlace line given, unless given up, which cancels its "Last Line"
   condition (ch. 11.9) — enter_scanline's count, read where C0 meets R1 with R5
   and R8 as they then stand rather than as the line's end will find them. */
static bool a_type_2s_padding_ends_with_this_line(const crtc_t *crtc) {
  if (!crtc->vertical_adjustment_in_progress) {
    return false;
  }
  bool r5_lines_spent = ((crtc->c5 + 1) & C5_BITS) == crtc->registers[5];
  bool interlace_line_kept =
      crtc->interlace_line_given && !gives_up_interlace_on_its_interlace_line(crtc);
  return interlace_line_kept || (r5_lines_spent && !interlace_line_asked_for(crtc));
}

/* A type 2 takes the offset into VMA' alone, and where C0 meets R1 rather than
   at the frame's head: "VMA' itself is affected by R12/R13 when C0 reach R1 on
   the last frame line", and "the last line status determines whether VMA' will
   be assigned with VMA (false status) or R12/R13 (true status)"; VMA takes VMA'
   at every C0=0, the frame's first line's included, "On the first line, when
   C0=0, VMA is affected by VMA'" (ch. 17.4.3). So an offset written once C0 has
   passed R1 on the last line is too late for the next frame (ch. 13.4.1,
   20.3.3), a line made last only by a write on the R1 character or later hands
   the next frame whatever the latch then holds (ch. 12.4.2's note: the
   assignment "depends on the 'last line' state when C0==R1"), and where R1
   stands beyond R0 "neither pointer is updated with R12/R13 anymore". Where R1
   is 0 the comparison is made at the line's head before the head's own
   last-line evaluation and before VMA=VMA' — "it occurs after processing the
   C0=R1 evaluation when R1=0 ... The VMA'=VMA or R12/R13 assignment (depending
   on status) therefore takes place before VMA=VMA' assignment on position C0=0"
   — so a frame's last line leaves the pointer as its head found it and the
   line after it takes the offset. VMA'=VMA at a head takes VMA as the head
   hands it to the line, the line's own start, rather than where the line before
   ran to: of an R1 moved off 0 on a frame's last line the chapter has VMA' keep
   "the value that VMA had on position C0=0 of the last line of the previous
   frame", so that "the first line of the new frame is identical to the last
   line of the previous frame". Shakerland's photographs of Shaker's A (O) G and
   C (T) C and D on a real type 2 draw what that reading draws, and not what the
   pointer taken where the line before ran to does; the reading is ours, the
   order the chapter gives the two assignments handing on that other value. That
   load at C0=0 is cut short: of its two operations, "VMA'=VMA' AND (R12 x 256 +
   R13)" and "VMA'=VMA' OR (R12 x 256 + R13)", "only the first logical operation
   (AND) is performed". The chapter tells it of the offset a program writes
   after the last line's head, and ch. 20.3.3 has the head take R12/R13 there
   whole; every load made at a head is taken to be cut short here, and one at a
   C0 come round to 0 by overflowing, no head, to be whole, which is ours. A
   load made where C0 meets R1 elsewhere stays open, in crtc_access, to an R12
   or R13 written during that same character, as ch. 20.3.3's figure draws it.

   Where padding follows the last line, the line the frame ends on is the
   padding's last, and that line takes the offset instead — "VMA' itself is
   affected by R12/R13 when C0 reach R1 on the last frame line" — while the
   last row itself and the padding's rows hand VMA on as any row does: "the
   C9=R9 management considers the video pointer (VMA'=VMA) when C0=R1" (ch.
   11.2.3, for types 1 and 2), its table advancing the pointer a row at a time
   through the padding (ch. 11.2.1). Ch. 11.9 has "the last line of a frame" be
   one that "can be one of the adjustment lines displayed via R5", and gives the
   interlace line on this type the "Last Line" condition, which R8=0 written
   while it is displayed cancels. A photograph bears it out: Shaker's B (RETURN)
   on a real type 2 (https://shaker.logonsystem.eu/tests, "R5 STORIES") draws
   the frame after twenty-four lines of padding from an R12 written too late for
   the last line itself. That padding's last line ends a row as well, R9 having
   been moved to meet C9 inside it, which is how ch. 12.1's sentence for this
   type glosses the last line: VMA' "is itself updated with R12/R13 when C0=R1
   from the last line (when C9=R9)". Another has the last row itself load
   nothing: Shaker's A (P) J on a real type 2, whose last row given R12/R13
   draws a frame the photograph does not. That R5 is read as it stands where C0
   meets R1, and that an interlace line asked for with R5 at 0 leaves the last
   row its load, is ours. That the load reads a padding's last line's state
   wherever its C9 stands is ours. So is a padding made to end only by a write
   on the R1 character or later handing the next frame whatever the latch then
   holds, as ch. 12.4.2 has a last line made so late do, and an interlace line
   given up only that late leaving the offset it took to the line after it. The
   line ch. 19.6.3 turns into "an additional line" at a frame's head, a new line
   0 following it, is read as the interlace line it is and takes the offset as
   that line does, given up on the R1 character or later leaving it to the
   frame's second line likewise, save on a line a padding already holds, which
   enter_scanline lets come first: ours too. */
static void move_a_type_2s_video_pointer(crtc_t *crtc, uint16_t offset) {
  if (crtc->c0 == crtc->registers[1]) {
    bool at_a_head = crtc->c0 == 0 && crtc->c0_reached_r0;
    bool a_padding_holds_the_line =
        crtc->vertical_adjustment_in_progress && crtc->vertical_adjustment_armed;
    bool begins_the_frame_again = crtc->frame_begins_again && !a_padding_holds_the_line;
    bool ends_the_frame =
        at_a_head ? crtc->line_before_was_last || crtc->line_before_ended_its_padding
                  : (crtc->last_line && crtc->registers[5] == 0) || begins_the_frame_again ||
                        a_type_2s_padding_ends_with_this_line(crtc);
    if (ends_the_frame) {
      crtc->vma_ = at_a_head ? (uint16_t)(crtc->vma_ & offset) : offset;
      crtc->offset_taken_where_c0_met_r1 = !at_a_head;
    } else if (!at_a_head && the_pointer_is_left_on_this_scanline(crtc)) {
      crtc->vma_ = crtc->vma;
    }
  }
  if (crtc->c0 == 0) {
    crtc->vma = crtc->vma_;
  }
}

/* VMA' captures VMA, which ends a type 1's taking of R12/R13 after an RFD
   (trigger_an_rfd), keeping what both held for a write of R1 on the same
   character to give back (compare_c0_with_a_written_r1). */
static void leave_the_pointer(crtc_t *crtc) {
  if (!crtc->pointer_left_on_this_character) {
    crtc->pointer_left_on_this_character = true;
    crtc->latch_before_the_pointer_was_left = crtc->vma_;
    crtc->offset_taken_before_the_pointer_was_left = crtc->vma_takes_the_offset;
  }
  crtc->vma_ = crtc->vma;
  crtc->vma_takes_the_offset = false;
}

/* VMA reloads from the VMA' latch where a scanline begins, and on the
   frame's first character both take R12/R13 — type 0 reloads when C4, C9
   and C0 stand at zero (ch. 20.3.1), where a type 1 reloads VMA alone and
   goes on doing it all through the row C4 spends at 0 (ch. 20.3.2, below).
   VMA' then captures VMA where C0 reaches R1 on the scanline the predicate
   above names, so the next row starts R1 characters further on (ch. 11.2.2,
   17.4.1, 17.4.2). A type 2 takes the offset its own way, above. */
static void move_video_pointer(crtc_t *crtc, bool stands_still_on_the_frame_head) {
  uint16_t offset = the_offset(crtc);
  if (crtc->type == 2) {
    move_a_type_2s_video_pointer(crtc, offset);
    return;
  }
  if (crtc->c0 == 0) {
    /* The load is taken "when the counters C4, C9 and C0 change to 0" (ch.
       20.3.1), and a type 0 standing still on the frame's head changes none of
       them: "R12/R13 cannot be considered until C4 and C9 both go back to 0"
       (ch. 13.8.3). Shaker's B (U) I to K, written R13 at every line of such a
       stretch, are photographed drawing the address the head took. */
    if (crtc->type != 1 && on_a_frames_first_line(crtc) && !stands_still_on_the_frame_head) {
      crtc->vma_ = offset;
    }
    crtc->vma = crtc->vma_;
    /* A type 1 takes the offset into the pointer itself — "the VMA pointer
       (and not VMA' as on CRTC 0) is updated using the content of R12/R13"
       (ch. 17.4.2) — and takes it on every line of the frame's first
       character row rather than on that row's first line alone: "CRTC 1 then
       loads VMA with R12/R13 as long as C4=0 and each time C0 returns to 0,
       regardless of the value of C9" (ch. 20.3.2). The chapter names what it
       costs a program written for another chip: the vegetation in Domark's
       "007 The Living Daylights" goes because the address of the score is
       set while C4 is still 0 and lands on the scenery.

       VMA' is left where it was, which is what tells the two chips apart
       where C0 can never reach R1: a type 0 reloads both and repeats one
       line down the frame, and this one draws its first line from R12/R13
       and the rest from a VMA' "frozen on the last known pointer" (ch.
       17.4.2, 11.6). C4 standing at 0 is this chip's plainest case and not
       its rule: ch. 11.2.4 keeps the same taking through the C4 of 1 that a
       run of additional lines gives it, which the predicate above carries,
       and ch. 11.6's RFD keeps it past any C4 at all (trigger_an_rfd). */
    if (crtc->type == 1 &&
        (crtc->c4 == 0 || offset_carries_into_the_adjustment(crtc) || crtc->vma_takes_the_offset)) {
      crtc->vma = offset;
    }
  }
  if (crtc->c0 == crtc->registers[1] && the_pointer_is_left_on_this_scanline(crtc) &&
      !crtc->row_end_test_is_faulty) {
    leave_the_pointer(crtc);
  }
}

/* The equality both ch. 13.2.2 and ch. 16.3 turn on. */
static bool c4_stands_on_r7(const crtc_t *crtc) { return crtc->c4 == crtc->registers[7]; }

/* "Each time C0=2, a state validates the update of C4=R7 on the next C0=0.
   This state is cancelled when C0=0" (ch. 13.2.2). It governs the equality
   C4 walks into and nothing else: "the counter C0 needs to reach the value
   2 on the line preceding that where C4=R7 for a VSYNC to be considered ...
   the VSYNC will be blocked for the condition C4=R7, as if it had had
   place" (ch. 16.4.1.2). Unread is therefore spent, and the block is what
   carries it, so the comparison itself is left to stand as it stands and
   only the liftings of ch. 16.3 bring it round again. C4 moves inside a line
   only by ch. 13.7.2's widening, and lifts the block there too. The block is
   set only where the equality stands at the unarmed line's head, "to block
   for the value C4=R7" (ch. 13.2.2): an R7 written onto C4 later in a line
   whose head found R7 away from C4 triggers as ch. 16.4.1.1 has it past
   C0vs=1. The state is a type 0's, ch. 16.4.1.2 standing under "16.4.1 CRTC
   0", and the chapters for the others, which start a type 1's VSYNC "when
   C4=R7" (ch. 16.4.2), consider a type 2's "on all values of C0 and C9 when
   C4=R7" (ch. 16.4.3) and start an ASIC's "when C4=R7 and C9=C0=0" (ch.
   16.4.4), ask nothing of the line before. Shaker's A (I) writes R0=0 or 1
   on the line before C4 meets R7, and Shakerland photographs a type 1 and a
   type 2 raising the VSYNC there. */
static bool authorizes_its_vsync_at_c0_2(const crtc_t *crtc) { return crtc->type == 0; }

static void authorize_vsync(crtc_t *crtc) {
  if (!authorizes_its_vsync_at_c0_2(crtc)) {
    return;
  }
  if (crtc->c0 == 2) {
    crtc->vsync_armed = true;
    return;
  }
  if (crtc->c0 != 0) {
    return;
  }
  if (!crtc->vsync_armed && c4_stands_on_r7(crtc)) {
    crtc->vsync_blocked = true;
  }
  crtc->vsync_armed = false;
}

/* HSYNC begins on the character where C0 meets R2 (ch. 6.1.2). A sync asked
   for with a width of zero is none at all on types 0 and 1, and sixteen
   characters on the other three: "on CRTC's 2, 3 and 4, the HSYNC lasts
   16 µsec when R3=0", which is what a program uses to tell them apart
   (ch. 14.1, 14.6, 28.1.5), and ch. 27.6.4 and 27.6.5 draw it, the interrupt
   coming 17 and 18 microseconds after C0 reaches R2. C3l counts on four bits,
   so a width of 0 is met again after sixteen, and a zero written into a sync
   already running runs it on to sixteen on every type, as ch. 14.5 has it on
   all but a type 1; what a type 1 does instead, and ch. 14.5.4's first
   microsecond, are not here (crtc.h). VSYNC begins where C4 meets R7, which
   is why writing R7 the value C4 already holds starts one where it stands;
   the block keeps that same equality from starting a second (ch. 16.3,
   16.4.1). Each width is counted off where the counter it rides advances, so
   the ends are in enter_character and enter_scanline rather than here. */
static void begin_the_hsync(crtc_t *crtc) {
  /* The sync an R3 write lets through carries the old count on: "a new
     HSYNC-CRTC begins without C3l being zeroed", which is where an R2.JIT
     HSYNC begins (ch. 15.3.3). */
  if (hsync_begins_here(crtc)) {
    crtc->hsync = true;
    if (!crtc->hsync_ended_here) {
      crtc->c3l = 0;
    }
  }
}

/* Whether an equality a program makes by hand is a blocked VSYNC rather than
   a triggered one. At the head of a line it is on a type 0: "the VSYNC is
   triggered immediately if it was not already in progress, except if this
   modification occurs when C0vs=0 or C0vs=1 ... we are in a BLOCKED VSYNC"
   belongs to ch. 16.4.1.1, a type 0's chapter, and ch. 16.4.2 answers for a
   type 1 with no exception at all — "if R7 is modified with the value of C4,
   then VSYNC is triggered immediately". A type 2 is never blocked either:
   "triggered immediately, except during the HSYNC period (C0=R2 to C0=R2+R3),
   which triggers the GHOST VSYNC" (ch. 16.4.3), and begin_the_vsync says
   what a GHOST is.

   The two ASICs keep a type 0's block for no reason in their own chapter,
   which gives them "VSYNC starts when C4=R7 and C9=C0=0 ... if R7 is modified
   with the value of C4 while C0>0 and/or C9>0, it will not trigger CRTC
   VSYNC" (ch. 16.4.4), kept in begin_the_vsync. The block tells where their
   start leaves the frame's corner — a MID-VSYNC's R0/2, or the delayed line.
   Every line C9 begins at 0 lifts it on these two (enter_scanline), so an
   R4 of 0 bringing C4 back to the corner unmoved starts a sync there again:
   Shaker's D (R) reads that endless sync on both, on a line it does not grade,
   as its own legend gives them, "3.4:#FFFF=DEADLOCK". */
static bool blocks_an_equality_made_by_hand(const crtc_t *crtc) {
  return crtc->type != 1 && crtc->type != 2 && crtc->c0 < 2;
}

/* The C4/R7 equality, read on every character. Types 1 and 2 read it on the
   character a write lands on as well, where the write lands on the character
   clock (crtc_access).

   A type 2's VSYNC begun while its HSYNC is in progress is a GHOST: "the CRTC
   counts the lines as if a VSYNC were taking place by preventing a new VSYNC
   from occurring, but without the VSYNC pin being enabled" (ch. 16.4.3), for
   the equality C4 walks into as for the one a write makes. It is not the
   condition ignored, which "would occur immediately when leaving HSYNC", and
   the chip "will therefore only be able to accept a new VSYNC condition when
   GHOST VSYNC is completed" (ch. 15.4.4); so it runs and counts as any VSYNC
   does, and the pin alone is withheld. Shaker's C (P) bears it out: of the
   six lines it tags "UPD R7 IN HSYNC", the one for R8=3, R9=6 and C4=#26
   reads #0431 against silicon's #0431 with the GHOST, and #0001 with the
   equality left to trigger. The one for R8=0, R9=6 and C4=#27, which the
   GHOST does not move, turns on an R5 written late in its last line and reads
   #0449 as silicon does (asks_r5_to_the_end_of_the_last_line). */
static void begin_the_vsync(crtc_t *crtc, bool a_sync_is_in_progress) {
  const uint8_t *registers = crtc->registers;
  /* The two ASICs start one only at a frame's own corner: "VSYNC starts when
     C4=R7 and C9=C0=0" (ch. 16.4.4), which ch. 19.7.1 draws as the exception
     to every other type — "VSYNC occurs when C4 is equal to R7 on any position
     of C0 (except on CRTC's 3 and 4, which dictate that C4=C9=C0=0)". A
     MID-VSYNC is the one thing that moves the character, its own chapter
     keeping the line and giving up C0: "the VSYNC will start when C0 reaches
     R0/2" (ch. 19.7.3). */
  bool starts_at_a_frames_corner = crtc->type == 3 || crtc->type == 4;
  /* On an even frame in either interlace mode the VSYNC is a MID-VSYNC:
     the C4/R7 equality does not start it where it falls, but where C0
     reaches R0/2, which is the half line the second field is raised by
     (ch. 19.7.2). Where an R7 of 0 puts the equality on the character the
     frame's parity turns on, the two ASICs read it first: "the management of
     the VSYNC has priority over the assignment of ParityFrame ... If
     ParityFrame was odd, then there will be no MID-VSYNC, and VSYNC will
     start on C4=C9=C0=0, although ParityFrame has change to Even" (ch.
     19.7.3), where the other three turn the parity first, "ParityFrame
     management takes priority over VSYNC management" (ch. 19.7.2). Their
     parity turns over at every frame's head whatever R8 holds (ch. 19.5.5),
     so the one an R7 of 0 is read under is the opposite of the one the frame
     stands on. */
  bool read_before_the_parity_turns = starts_at_a_frames_corner && registers[7] == 0;
  bool parity_read = read_before_the_parity_turns ? !crtc->parity_frame : crtc->parity_frame;
  bool mid_vsync = interlace_asked(crtc) && !parity_read;
  /* And where the video mode gives a row an odd number of lines, an odd C4
     of an odd frame starts its VSYNC a line late, on the row's second line
     rather than its first: the two frames' rows are of unequal length there,
     and this is what still leaves their syncs half a line apart (ch. 19.5.2,
     19.7.1). The second line is what the chapters ask for and not the
     address 2 one of them names: ch. 19.5.2 gives a type 0 "C4=R7 and
     C9.VMA=2 on the odd C4s", where a row of that type always runs the even
     addresses and 2 is its second line, while of types 3 and 4 ch. 19.5.5
     says only that "the VSYNC is delayed by 1 line" and ch. 19.7.1 that it
     "can then be delayed by one line" — and their ParityC9 is a state a
     write can set against the row, leaving it to walk 1, 3, 5, 7 and never
     reach 2 at all. The two readings part on a type 0 only where a row is
     carried past its limit and frozen with C9 at 17, whose doubling comes
     back round to 2: a sync fifteen lines late answers neither reading, and
     no chapter draws the row that would ask for it. Read as the literal address, such a frame
     raises no VSYNC whatsoever; read as the second line, it takes one on 3, a line late, as the
     chapter asks. The delay never meets a MID-VSYNC, which happens only on an even frame
     or, on the two ASICs, on an odd one at an R7 of 0, whose C4 is even: "MID-VSYNC is not
     cumulative with this line because it cannot occur on an odd frame with an odd C4" (ch. 19.7.1).
     A row of one line has no second line and so raises no VSYNC at all, which an R9 of 31 makes of
     every even-parity row; the Compendium describes that case nowhere. */
  /* Three of the five take that delay at all: "there is also an exception
     on CRTC's 0, 3 and 4 when the line count of a C4 character is odd on an
     odd frame and an odd C4" (ch. 19.7.1), and of a type 1 ch. 19.5.3 says
     outright that "the VSYNC is not delayed from a line on odd C4s when R9
     is even". R9 even is where that type's rows come out odd, where a type
     0's do at R9 odd, which parity_c9 reads for itself. */
  bool delays_a_whole_line = crtc->type != 1 && crtc->type != 2;
  bool late_vsync = delays_a_whole_line && crtc->interlace_video_mode && (registers[9] & 1) != 0 &&
                    (crtc->c4 & 1) != 0 && crtc->parity_frame;
  /* The line it starts on: a row's first, except where the exception above
     holds it back to the second. */
  bool at_the_line_it_starts_on =
      late_vsync ? crtc->c9 == 1 : !starts_at_a_frames_corner || crtc->c9 == 0;
  /* And the character: a line's first on the two ASICs, except where a
     MID-VSYNC gives up C0 for half a line instead. */
  bool at_the_character_it_starts_on =
      mid_vsync ? crtc->c0 == registers[0] / 2 : !starts_at_a_frames_corner || crtc->c0 == 0;
  if (c4_stands_on_r7(crtc) && !crtc->vsync && !crtc->vsync_blocked && at_the_line_it_starts_on &&
      at_the_character_it_starts_on) {
    crtc->vsync = true;
    crtc->vsync_is_a_ghost = crtc->type == 2 && a_sync_is_in_progress;
    crtc->vsync_blocked = true;
    crtc->c3h = 0;
    crtc->vsync_began_mid_line = crtc->c0 != 0;
    crtc->vsync_began_on_its_half_line = mid_vsync;
  }
}

static void begin_syncs(crtc_t *crtc) {
  /* For the equality C4 walks into, a type 2's HSYNC is in progress on this
     character where it ran into it or ended on it, "C0=R2 to C0=R2+R3"
     (ch. 16.4.3), and not where it only begins here: "When R2=0, the HSYNC
     starts on C0=0, but the VSYNC has had time to be processed and it occurs
     normally" (ch. 15.4.4). An R7 written off the clock is read here too, and
     brings the period it was written in with it. */
  bool a_sync_is_in_progress =
      crtc->hsync || crtc->hsync_ended_here || crtc->r7_was_written_in_the_hsync;
  crtc->r7_was_written_in_the_hsync = false;
  begin_the_hsync(crtc);
  begin_the_vsync(crtc, a_sync_is_in_progress);
}

static bool on_a_type_2s_hsyncs_last_character(const crtc_t *crtc) {
  return crtc->type == 2 && crtc->hsync && ((crtc->c3l + 1) & 0x0F) == (crtc->registers[3] & 0x0F);
}

/* "The last character of the HSYNC is used to determine whether the current
   line must be considered as a last line for the following line ... At this
   position, if C4==R4 and C9==R9, then the 'Previous Last Line' state is
   activated, otherwise 'Previous Last Line' is cleared and 'Last Line
   Management' is re-authorized" (ch. 12.4.1). Where the comparison holds the
   management is taken away, the state a later paragraph of the chapter assumes:
   "if 'Last Line' was false and its management was also inactive because of
   a previous line already considered as a last line, this reactivation allows
   forcing a new evaluation". Shaker's C (RETURN), photographed on a real type
   2, reads it so: "R3=15 ON C4=R4/C9=R9 (7), THEN R9=0/7 TO FORCE LAST LINE
   EVAL" carries a sync from C9=6 onto the head of C9=7, refusing that head and
   latching there with the comparison true, and R9 written to 0 and back to 7
   outside the sync then makes no last line: C4 runs on, and the next C4=R7
   raises no VSYNC where the program looks for it, "5E,5E" on silicon. A line
   with no HSYNC moves neither. The chapter puts that character at
   "C0=R2+R3-1, within the limit of R0, as a HSYNC can overflow onto the
   following line", which may bound it by R0 or let it fall on the next line;
   the second is taken here, and the same photograph asks for it: bounded by
   R0, the latch would find C9=6 and give the management back. The character
   is foreseen from R3 as it stands, so an R3 written to land after it, moving
   the sync's end, has the latch taken again on the new last character, the
   later taking standing over the earlier and a management the earlier gave back
   outlasting it. Both are ours, and nothing grades either. So is the latch
   being taken in the character's own tick, before a write made during that
   character; the sync refuses such a write besides, as silicon does
   (read_a_type_2s_r4_or_r9_write), so an R4 or R9 written there reaches
   neither. */
static void latch_the_previous_last_line(crtc_t *crtc) {
  const uint8_t *registers = crtc->registers;
  if (!on_a_type_2s_hsyncs_last_character(crtc)) {
    return;
  }
  crtc->previous_last_line = crtc->c4 == registers[4] && crtc->c9 == registers[9];
  crtc->last_line_management = !crtc->previous_last_line;
}

/* Whether this type sends the border of a line R1 never reached half a
   character early, the first of the two rules pins_of carries. Ch. 17.6.2
   gives it to "CRTC 0, 2" and denies it the rest: "CRTC 1, 3, 4 ... On these
   CRTC's, no BORDER bytes are generated between the 'frames'". Shakerland
   photographs Shaker's A (2), A (5) and A (6) on a type 1 and its A (O) on the
   two ASICs with no such byte, and its B (CAPS) on a type 2 alternating as the
   chapter has it under R0=0. */
static bool sends_its_border_half_a_character_early(const crtc_t *crtc) {
  return crtc->type == 0 || crtc->type == 2;
}

/* The other character the R1 border is raised on: where C0 meets R0 having
   not met R1 all line, since "the condition C0=R1 not being
   met during the line ... the condition C0=R0 therefore replaces the
   condition C0=R1" (ch. 19.2.4). R1 standing beyond the line's end is the
   common way to miss it, but not the only one: an R1 moved behind C0 is
   never met again either, so what is read here is the latch rather than
   the registers.

   The substitution needs somewhere for the border to go. Only a delay gives
   it a character of its own; with none the chip sends the half character of
   ch. 17.6.2 early instead and this latch is left alone, and the BORDER ON
   function is no delay and gets no character either. Where the border is
   handed out is a separate question, which the skew answers.

   The two ASICs have no border there to defer: "On CRTC's 1, 3 and 4, in the
   same context (R1>R0 ...), the condition C0=R1 is not met, and the CRTC does
   not send BORDER ON signal to GATE ARRAY" (ch. 19.2.4). Shakerland
   photographs Shaker's A (2) on both with its skewed R0=3 bars unbroken and
   its "R8 STORIES 2" (R0=63, R1=64) with no border over the text. */
static bool r0_stands_in_for_r1(const crtc_t *crtc) {
  uint8_t skew = display_skew(crtc);
  bool delayed = skew == SKEW_ONE_CHARACTER || skew == SKEW_TWO_CHARACTERS;
  return delayed && sends_its_border_half_a_character_early(crtc) && !crtc->display_r1 &&
         crtc->c0 == crtc->registers[0];
}

/* Whether an R6 of 0 on a frame's first line is a conflict for this type:
   "when C4=R6=0 and C9=0 on CRTC's 0 and 2, a conflict occurs (this conflict
   does not exist when R6>0)" (ch. 18.3.2), which is both the alternation the
   line comes out as and the deadline it can be taken back before. A type 1
   meets the same standing and settles it the other way, with a border that
   stands for the rest of the frame (ch. 18.3.3) on top of the one an R6 of 0
   gives it outright, and types 3 and 4 never meet it: "no conflict exists since the management of
   R6=0 does not exist during the line and is tested only once" (ch. 18.3.4). */
static bool takes_the_r6_conflict(const crtc_t *crtc) { return crtc->type == 0 || crtc->type == 2; }

/* And whether C4 is measured against R6 at every character of a line or only
   where the line begins: "the R6 test is done at the beginning of the line
   only. The update of R6 during the line is therefore not considered ... the
   BORDER is activated only when C0 goes to 0 when C4=R6" (ch. 18.2.4), which
   leaves an R6 written mid-line on those two waiting for the next line. That
   same test falls on a frame's own head, where the three others hold the
   equality back: "setting R6 to 0 when C4 and C9 are 0, but C0>0 will have
   no effect before the new frame (or the BORDER will be activated)" (ch.
   18.3.4). */
static bool tests_r6_every_character(const crtc_t *crtc) {
  return crtc->type != 3 && crtc->type != 4;
}

static bool takes_r6_on_a_frames_first_line(const crtc_t *crtc) {
  return crtc->type == 3 || crtc->type == 4;
}

/* A type 1 borders on an R6 of 0 wherever C4 stands: "the value 0 is
   specifically considered and triggers a BORDER without the condition C4=R6
   being required" (ch. 18.2.3). It lasts as long as the register does —
   "when R6 is updated with 0, the BORDER is activated as long as the
   register value is 0" (ch. 18.3.3) — so it is read and not latched, and
   what the same chapter does latch is the write made while C4 is 0. */
static bool r6_of_zero_borders_outright(const crtc_t *crtc) {
  return crtc->type == 1 && crtc->registers[6] == 0;
}

/* DISPLAY ENABLE is two latches the equalities throw rather than two
   comparisons standing (ch. 6.1.3, 17.1, 18.1). R1's opens where the line
   begins and shuts where C0 meets R1; when R1 is 0 both fall on the same
   character and the border wins: "If R1 is zeroed then no more characters
   are displayed, regardless of the CRTC of a CPC" (ch. 17.1), which ch.
   17.3's last diagram draws as whole rows of DISP-OFF and ch. 17.5.1 as
   BORDER for types 0, 1 and 2. Ch. 18.3.1 names the same conflict and
   says "it is the deactivation of the BORDER which is activated", which
   read alone could give the opening the character; the drawings and the
   plain sentence outweigh it. R6's shuts where C4 meets R6
   and nothing but a new frame opens it, and while it is shut R1 has no say
   (ch. 18.2.1, 18.2.2). The first line of a frame is exempt, which is what
   leaves an R6 of 0 cancellable there (ch. 18.3.2). */
static void throw_display_latches(crtc_t *crtc, bool stands_still_on_the_frame_head) {
  const uint8_t *registers = crtc->registers;
  /* What lifts the R6 border on a frame's first line is the new frame
     itself: "BORDER R6 passes to true because C4=R6 and C9=0 / BORDER R6
     returns to false because for a new frame (C4=C9=0)" (ch. 18.3.2). A type 0
     standing still on the frame's head enters no new frame, so an equality
     made there is a border that stands for the frame. Shaker's B (U) "R0=0
     AFTER ADD LINE ... UPDATE R6 TWICE" writes R6=0 and back during such a
     stretch, and is photographed bordered from the first write to the frame's
     end. Ch. 18.3.2's last note ("possible to achieve a BORDER/CHARACTER
     alternation on CRTC 0 with R0=0") is read as the frame's head itself. */
  bool first_line = on_a_frames_first_line(crtc) && !stands_still_on_the_frame_head;
  /* A skew holds the signal back on its way out rather than moving the
     equalities that throw it, so the latch is thrown where the registers
     say and read out a character or two later. That is what leaves the line
     whole when a delay is taken off after the border it deferred: the
     opening was recorded where the equality fell, and the skew only chooses
     which character hands it to the pin (ch. 19.2.3, 19.2.5.3). */
  crtc->display_r1_earlier[1] = crtc->display_r1_earlier[0];
  crtc->display_r1_earlier[0] = crtc->display_r1;
  /* Where R0 is 0 the stand-in and the line's head share every character,
     and C0=R1 itself outranks both. The stand-in's border falls half a
     character into its character, "0.5 µsec after the condition C0=R0 is
     satisfied" (ch. 17.6.2, 19.2.4), so the head opens the character first
     and the stand-in borders it after, and under a skew such a line is border:
     Shaker's B (U) F to K, photographed on a type 0, border every line of an
     R0=0 stretch written R8=#10 or #20. A type 2's head opens nothing while
     its HSYNC runs over it: "during HSYNC, this C0=0 test is not performed
     ... In this condition, BORDER is not disabled" (ch. 15.5.2), and "a
     HSYNC placed on position C0=0 does not allow the BORDER to be deactivated
     before a next C0=0" (ch. 15.6). */
  bool the_head_is_under_a_type_2s_hsync = crtc->type == 2 && crtc->hsync;
  if (crtc->c0 == 0 && crtc->c0_reached_r0 && !the_head_is_under_a_type_2s_hsync) {
    crtc->display_r1 = false;
  }
  if (r0_stands_in_for_r1(crtc)) {
    crtc->display_r1 = true;
  }
  if (crtc->c0 == registers[1]) {
    crtc->display_r1 = true;
  }
  if (first_line && crtc->c0 == 0) {
    crtc->display_r6 = false;
  }
  /* An R6 of 0 on a type 1 throws no latch: that chip's border is read from
     the register and given up with it, and the only thing that outlives the
     register is the write ch. 18.3.3 keeps for the frame. */
  if (crtc->c4 == registers[6] && !r6_of_zero_borders_outright(crtc) &&
      (tests_r6_every_character(crtc) || crtc->c0 == 0) &&
      (!first_line || takes_r6_on_a_frames_first_line(crtc))) {
    crtc->display_r6 = true;
  }
  /* The one thing that makes the first line's cancellable border stand: "in
     this situation however, if R6 is 0 when C0=R1, the BORDER becomes
     definitive" (ch. 18.3.2). Nothing inside the frame opens it again. */
  if (first_line && registers[6] == 0 && crtc->c0 == registers[1] && takes_the_r6_conflict(crtc)) {
    crtc->display_r6 = true;
  }
}

/* The type 1 status register's bit 5, which reports the BORDER R6 condition
   on the two heads of line the chapter names: "False: C4=C9=C0=0 / True:
   C4=R6 & C9=C0=0" (ch. 21.3.3). It is read at a line's head and not where
   the border itself is thrown, which is why a program is answered for the
   line being drawn rather than for the picture in front of it — "this does
   not necessarily mean that BORDER or CHARACTERS are displayed". An R6 of
   0, written while C4 stands above it, is never seen: the equality does not
   come round again inside the frame, and "if R6=0 while C4>0 and the status
   is 0 (Characters displayed), bit 5 of the status register will continue
   to be 0". */
static void latch_status_border(crtc_t *crtc) {
  const uint8_t *registers = crtc->registers;
  if (crtc->c0 != 0 || crtc->c9 != 0) {
    return;
  }
  if (crtc->c4 == 0) {
    crtc->status_border_r6 = false;
  } else if (crtc->c4 == registers[6]) {
    crtc->status_border_r6 = true;
  }
}

/* Two rules move DISPLAY ENABLE half a character, and both move it the same
   way: the byte a character begins with is displayed and the byte it ends
   with is border.

   The first is the line's last character where R1 was never reached, on a
   type 0 or 2. Such a chip runs ahead of the characters the Gate Array is
   drawing and sends its BORDER ON "0.5 µsec too early", so one byte of
   border stands before C0 goes to 0 and the BORDER OFF follows on the next
   character. Where R1 was reached the display is off already and there is
   nothing to move (ch. 17.6.2). Never reached is wider than R1 standing
   above R0: an R1 moved out of C0's way mid-line has not shut the display
   either. The Compendium does not settle that case outright, and nothing we
   can run grades it.

   The second is a frame's first line where R6 is 0. C4 reaching R6 asks for
   the border and the new frame takes it away again; the two land a byte
   apart, so the line comes out an alternation of displayed and bordered
   bytes with the video pointer counting through both (ch. 18.3.2). */
static uint64_t pins_of(const crtc_t *crtc) {
  const uint8_t *registers = crtc->registers;
  /* The BORDER ON function is not a count and takes no place among the
     delays: it shuts the display where it stands and leaves the video
     pointer and the R6 border carrying on as they were (ch. 19.2.1). */
  uint8_t skew = display_skew(crtc);
  bool border_r1 = crtc->display_r1;
  if (skew == SKEW_ONE_CHARACTER || skew == SKEW_TWO_CHARACTERS) {
    border_r1 = crtc->display_r1_earlier[skew - 1];
  }
  bool display = !border_r1 && !crtc->display_r6 && !r6_of_zero_borders_outright(crtc) &&
                 skew != SKEW_BORDER_ON;
  bool r6_conflict =
      takes_the_r6_conflict(crtc) && crtc->c4 == 0 && crtc->c9 == 0 && registers[6] == 0;
  /* Where a delay is programmed the border of a line R1 never reached is a
     character of its own at the deferred place, not the half character the
     chip would otherwise send early (ch. 17.6.2, 19.2.4). */
  bool border_takes_the_second_byte = skew == SKEW_NONE && crtc->c0 == registers[0] &&
                                      sends_its_border_half_a_character_early(crtc);
  bool second_byte = display && !border_takes_the_second_byte && !r6_conflict;
  return (uint64_t)(crtc->vma & 0x3FFF) | ((uint64_t)c9_vma(crtc) << 24) |
         (display ? CRTC_DISPTMG : 0) | (second_byte ? CRTC_DISPTMG_SECOND_BYTE : 0) |
         (crtc->hsync ? CRTC_HSYNC : 0) | (crtc->vsync && !crtc->vsync_is_a_ghost ? CRTC_VSYNC : 0);
}

/* ParityFrame takes what ParityR6 anticipated, at the frame's first
   character; ParityR6 then anticipates the next frame's, which is why it is
   read from ParityFrame and settled after it (ch. 19.5.2). Both come before
   the VSYNC is looked at, because "ParityFrame management takes priority
   over VSYNC management" — the case that turns on it is an R7 of 0, where
   the equality and the switch fall on the same character (ch. 19.7.2). */
static bool settle_parity(crtc_t *crtc) {
  bool on_the_frame_head = crtc->c0 == 0 && on_a_frames_first_line(crtc);
  bool stands_still_on_the_frame_head = on_the_frame_head && crtc->stood_on_the_frame_head &&
                                        stands_still_on_a_line_of_one_character(crtc);
  if (on_the_frame_head && !stands_still_on_the_frame_head) {
    /* The other three keep no such anticipation and simply turn over:
       "ParityFrame switch between each frame when C4 = C9 = C0 = 0" and do
       so "whatever the value of R8" (ch. 19.5.3, 19.5.5). Where a type 0 or
       a type 2 holds its parity for ever once C4 can no longer reach R6,
       those three cannot be frozen at all. */
    crtc->parity_frame = anticipates_the_parity(crtc) ? crtc->parity_r6 : !crtc->parity_frame;
    /* "At the beginning of the Frame, ParityC9=ParityFrame" (ch. 19.5.3),
       and the same sentence for types 3 and 4 in ch. 19.5.5. */
    crtc->parity_c9_held = crtc->parity_frame;
  }
  crtc->stood_on_the_frame_head = on_the_frame_head;
  if (crtc->c4 == crtc->registers[6]) {
    crtc->parity_r6 = !crtc->parity_frame;
  }
  return stands_still_on_the_frame_head;
}

void crtc_give_line_end_rooms(crtc_t *crtc, crtc_t rooms[2]) {
  /* A line's end kept in one room is not kept in another, and a chip given
     none has nowhere to go back to: the end stands only while the room
     holding it does. A host re-pointing the chip at the rooms it already has
     changes nothing. */
  if (crtc->line_end_rooms != rooms) {
    crtc->a_line_end_is_kept = false;
    crtc->the_line_end_before_is_kept = false;
  }
  crtc->line_end_rooms = rooms;
}

/* The decisions a character's tick makes once the chip has entered it. They
   read latches that entering it and the character before leave, and a caller
   outside the tick sets the sync's end as the tick would and clears the
   frame's head, the character before having decided nothing; what it would
   have decided is among the comparisons docs/cpc/crtc-clock.en.md counts
   lost. */
static void decide_on_the_character(crtc_t *crtc) {
  /* A type 0 standing still on a frame's first character enters nothing:
     the parity does not turn, the offset is not loaded and the R6 border is
     not lifted (settle_parity, move_video_pointer, throw_display_latches). */
  bool stands_still_on_the_frame_head = settle_parity(crtc);
  decide_last_line(crtc);
  begin_vertical_adjustment(crtc);
  move_video_pointer(crtc, stands_still_on_the_frame_head);
  authorize_vsync(crtc);
  begin_syncs(crtc);
  latch_the_previous_last_line(crtc);
  latch_status_border(crtc);
  throw_display_latches(crtc, stands_still_on_the_frame_head);
}

/* Whether the character meets none of the comparisons decide_on_the_character
   makes, as most of a line's characters do. C0 past 3 is past the highest
   constant a phase compares it with, begin_vertical_adjustment's R5 deadline;
   the other conditions restate the phases' own, so a phase that comes to
   compare anything else must be given its condition here. */
static bool has_nothing_to_decide(const crtc_t *crtc) {
  const uint8_t *registers = crtc->registers;
  return crtc->c0 >= 4 && crtc->c0 != registers[0] && crtc->c0 != registers[1] &&
         crtc->c0 != registers[2] && crtc->c4 != registers[6] &&
         !(c4_stands_on_r7(crtc) && !crtc->vsync && !crtc->vsync_blocked) &&
         !on_a_type_2s_hsyncs_last_character(crtc);
}

uint64_t crtc_tick(crtc_t *crtc) {
  crtc->offset_taken_where_c0_met_r1 = false;
  crtc->pointer_left_on_this_character = false;
  crtc->display_shut_since_the_tick = false;
  enter_character(crtc);
  if (has_nothing_to_decide(crtc)) {
    /* What the phases move on every character: settle_parity's frame-head
       latch, the R7 write begin_syncs reads and throw_display_latches' R1
       history. A phase that comes to move anything else on every character
       must move it here too. */
    crtc->stood_on_the_frame_head = false;
    crtc->r7_was_written_in_the_hsync = false;
    crtc->display_r1_earlier[1] = crtc->display_r1_earlier[0];
    crtc->display_r1_earlier[0] = crtc->display_r1;
  } else {
    decide_on_the_character(crtc);
  }
  /* Cleared after the phases rather than before them, a write being made
     between two ticks and read by the second of the two. */
  crtc->r3_written_for_this_character = false;
  crtc->r4_or_r9_written_on_the_last_character = false;
  return pins_of(crtc);
}

/* STATUS 1, which types 3 and 4 answer in place of R10. "The designers of
   these ASIC's used R10 and R11 as status registers in order to trace a large
   number of events", and ch. 21.3.4.1 tabulates this one bit by bit: each
   names the value the bit takes while its event holds, so all but the first
   stand at 1 and fall to 0 on their character. Ch. 28.1.10 confirms the
   reading of the first, "bit 0 of status 1 which is worth 1 when C0=R0 (0
   otherwise)". The chapter warns what precision they are written at: "several
   bits only change state for 1 µsec". */
static uint8_t status_1(const crtc_t *crtc) {
  const uint8_t *registers = crtc->registers;
  /* Ch. 4.3's own view of the register gives this byte one fixed bit and
     seven traced ones — "s 1 s s s s s s" against R10's CRTC 3,4 column — so
     every bit but the sixth idles here and is pulled to its event's value. */
  uint8_t status = 0xFE;
  if (crtc->c0 == registers[0]) {
    status |= 0x01;
  }
  if (crtc->c0 == registers[0] / 2) {
    status &= (uint8_t)~0x02;
  }
  /* "C0=R1-1 (if R0>=R1)", taken at its arithmetic: an R1 of 0 puts the event
     at 255, which only a line of 256 characters ever reaches. */
  if (registers[0] >= registers[1] && crtc->c0 == (uint8_t)(registers[1] - 1)) {
    status &= (uint8_t)~0x04;
  }
  if (crtc->c0 == registers[2]) {
    status &= (uint8_t)~0x08;
  }
  /* "C0=R2+R3", where the R3 that ends an HSYNC is its low nibble alone —
     the same table names the other half R3h where it means it — and a nibble
     of 0 ends one sixteen characters on, which is our reading: ch. 28.1.5
     gives the sync that length, and no chapter gives the bit's. */
  uint8_t hsync_width = (registers[3] & 0x0F) != 0 ? (uint8_t)(registers[3] & 0x0F) : 16;
  if (crtc->c0 == (uint8_t)(registers[2] + hsync_width)) {
    status &= (uint8_t)~0x10;
  }
  /* Bit 5 counts lines from the VSYNC and is not answered here. The chapter
     gives it two rows that cannot share an idle value — "R3h>0 : C0=0..R0 on
     the line R3h from Vsync (C4=R7)" takes the bit to 0 on its event where
     "R3h=0 : C0=0..R0 over 15 lines from Vsync (C4=R7)" takes it to 1 — and
     settles neither the character the count begins at nor why the second
     spans fifteen lines where a width of nothing runs sixteen. It stands at
     the idle the rest of this byte keeps, whatever R3h holds. */
  /* "Bit 7 is used to indicate that on the next CRTC character, the less
     significant byte of the video pointer will be reset to 0 (either from an
     overrun on the current VMA pointer, or when this pointer is going to be
     reloaded from VMA' at the end of the line)" (ch. 21.3.4.1). */
  bool pointer_wraps =
      crtc->c0 < registers[0] ? (crtc->vma & 0xFF) == 0xFF : (crtc->vma_ & 0xFF) == 0x00;
  if (pointer_wraps) {
    status &= (uint8_t)~0x80;
  }
  return status;
}

/* STATUS 2, answered in place of R11 (ch. 21.3.4.2). Three of its bits name a
   frame's last character of a kind, one is a timer, one is wired, and one the
   table calls wired is not. */
static uint8_t status_2(const crtc_t *crtc) {
  const uint8_t *registers = crtc->registers;
  uint8_t status = 0x37; /* bit 6 "Always 0", the rest idle */
  /* "C9=R9" is the documented counter, and on these two in the interlace
     video mode this chip keeps a count and a parity where ch. 19.8.4 keeps
     the address, so the line the chapter means is the one the row actually
     ends on rather than the bare comparison. */
  bool row_and_line_ending = row_is_on_its_last_scanline(crtc) && crtc->c0 == registers[0];
  /* C4 stands on R4 through a frame's padding on these two
     (holds_c4_on_r4_through_the_adjustment), and no row ends there, "C9 is
     only compared with R5" (ch. 11.1), so the three bits that name a row's
     last character are the rows' alone. Shaker's D (U) reads the first once
     a frame and finds it wrong at the frame's last microsecond where it
     falls in the padding too; the two beside it are read the same way,
     which is ours, ch. 21.3.4.2's table writing each, as it writes the
     first, as an equality silicon does not keep for the first. */
  bool a_rows_last_character = row_and_line_ending && !crtc->vertical_adjustment_in_progress;
  if (a_rows_last_character && crtc->c4 == registers[4]) {
    status &= (uint8_t)~0x01; /* "Last char of screen" */
  }
  if (a_rows_last_character && crtc->c4 == (uint8_t)(registers[6] - 1)) {
    status &= (uint8_t)~0x02; /* "Last char displayed" */
  }
  if (a_rows_last_character && crtc->c4 == (uint8_t)(registers[7] - 1)) {
    status &= (uint8_t)~0x04; /* "Last char before Vsync" */
  }
  /* "Bit 3 of status 2 toggles from 1 to 0 and vice versa over the entire
     frame every 16 frames." */
  if ((crtc->frames_counted & 0x10) != 0) {
    status |= 0x08;
  }
  if (row_is_on_its_last_scanline(crtc)) {
    status &= (uint8_t)~0x20; /* "C9=R9 : C0=0 to R0", the whole line long */
  }
  /* Bit 4 is "Always 1" in the table, and stands so only on a frame that
     pads nothing. Shakerland photographs Shaker's D (U) reading it 0 at every
     line and character of a frame R5 pads by 8, and its R5 search, which
     counts the lines after the "last char of screen" until the bit reads 1,
     finding the 8 (R4 #25, R5 #08, R6 #19, R7 #1E): so it reads 1 on the
     adjustment's last character and 0 everywhere else. Under the interlace
     video mode with R9=6 it reads 0 in a lattice a row apart in alternate
     frames, which is the odd field's address passing R9 (ch. 19.8.4: "C9 >=
     R9"), and on the line the interlace adds to an even frame. All of it is
     ours, from those photographs; the Compendium gives the bit no event. */
  bool on_the_adjustments_last_line =
      crtc->interlace_line_given || (crtc->c9 + 1 >= registers[5] && !crtc->interlace_line_owed);
  bool the_adjustment_ends_here = crtc->vertical_adjustment_in_progress &&
                                  on_the_adjustments_last_line && crtc->c0 == registers[0];
  bool padded = registers[5] != 0 || crtc->vertical_adjustment_in_progress;
  if ((padded && !the_adjustment_ends_here) ||
      (crtc->interlace_video_mode && c9_vma(crtc) > registers[9])) {
    status &= (uint8_t)~0x10;
  }
  if (row_and_line_ending || (crtc->c9 == 0 && crtc->c0 < registers[0])) {
    status |= 0x80;
  }
  return status;
}

/* What the read port answers. Type 0 reads R12-R17; types 1 and 2 read only
   the cursor and the light pen, and for either "an attempt to read another
   register (0 to 255) returns the value 0" — except register 31 on type 1,
   which "returns a non-zero value (I got 127 or 255)", one UMC defined and
   this model never used (ch. 21.2.1, 21.2.2). Silicon does not settle which
   of the two it gives and this answers the larger.

   Ch. 28.1.9 says of a type 2 that the port "is used to read registers R16
   and R17", where ch. 21.2.2 gives it R14 to R17 as it gives type 1. The
   register table is followed over the identification chapter's summary of
   it, and nothing here grades the difference: the cursor is the only place
   the two disagree, and no suite on this disc reads it.

   Types 3 and 4 read a table of eight instead, "only the 3 least significant
   bits of the selected register number" choosing the row (ch. 21.2.3). The
   chapter prints it, and these are its eight: R16, R17, R10, R11, R12, R13,
   R14, R15, where R10 and R11 hold no register but "Asic CRTC Status 1" and
   "Asic CRTC Status 2". The same disagreement as above sits over it — ch.
   28.1.9's summary names R16, R17, R10, R11, R12 and R13 and leaves the
   cursor out — and the table is followed here as it is there. */
static uint8_t readable_register(const crtc_t *crtc) {
  uint8_t number = crtc->address_register;
  if (crtc->type == 3 || crtc->type == 4) {
    static const uint8_t taken_by_three_bits[8] = {16, 17, 10, 11, 12, 13, 14, 15};
    uint8_t chosen = taken_by_three_bits[number & 7];
    if (chosen == 10) {
      return status_1(crtc);
    }
    if (chosen == 11) {
      return status_2(crtc);
    }
    return crtc->registers[chosen];
  }
  if (number >= 14 && number <= 17) {
    return crtc->registers[number];
  }
  if (crtc->type == 0 && (number == 12 || number == 13)) {
    return crtc->registers[number];
  }
  if (crtc->type == 1 && number == 31) {
    return 0xFF;
  }
  return 0;
}

/* An R8 write that turns the interlace video mode on or off sets a type 1's
   parities outright, and hands types 3 and 4 the one they keep, where types
   0 and 2 take theirs from the counters alone. Ch. 19.5.3 gives a type 1's
   rules and the microseconds they fall on — "these updates are performed on
   the 3rd and 4th µseconds of the OUT(C),C instruction" — and since both
   fall inside the one instruction, they are taken here in that order. What
   they are for is stated plainly: "if IVM mode is toggled on and off on an
   even C9 line, regardless of the value of R9, the parity is set to EVEN. It
   is thus possible to fix the parity quite easily on this CRTC". */
static void take_up_r8_parity(crtc_t *crtc, bool was_video_mode) {
  if (!holds_its_c9_parity(crtc) || was_video_mode == interlace_video_asked(crtc)) {
    return;
  }
  if (crtc->type != 1) {
    /* Types 3 and 4 take the line's own parity and nothing else: "when R8
       changes to 1 or 3, Parityc9=C9.0" (ch. 19.5.5, 19.8.4). Their
       ParityFrame is not touched by the write. Taking it on the way in alone
       is a reading: the chapter's "to 1 or 3" covers an R8 driven to 1 from
       0, from 2 or from 3, and none of those is taken here. Nothing can tell
       the two apart, because the bit assigned is the one the address already
       carries while the doubling stands, and a line cannot move under the two
       writes of a pulse that never latches it — so a write on any of those
       edges sets what was already there, and "this C9 parity is managed only
       when R8 = 3 to update C9" while any later return to 3 assigns afresh.
       The toggle a C4 brings reaches nothing a program can see while the mode
       is off, for the same reason, though a test reading the state could hold
       it. Both stand where their chapter puts them. */
    if (interlace_video_asked(crtc)) {
      crtc->parity_c9_held = (c9_vma(crtc) & 1) != 0;
    }
    return;
  }
  /* "C4.0 and not (R9.0)", which stands for the whole of the third rule's
     correction and again for the fourth's. */
  bool c4_carries_it = (crtc->c4 & 1) != 0 && (crtc->registers[9] & 1) == 0;
  /* The third microsecond, whichever way the mode is going: "ParityC9 =
     C9.0", then "ParityC9 = ParityC9 xor (C4.0 and not (R9.0))". The
     frame's own parity is not touched by it. While the mode stands, C9's
     low bit is the parity itself and not the counter's — "C9 = ParityC9"
     (ch. 19.8.2) — so leaving reads back what entering installed, which is
     what makes a pulse of the mode settle the parity at all. */
  bool c9_bit_0 =
      (was_video_mode || crtc->interlace_video_mode) ? crtc->parity_c9_held : (crtc->c9 & 1) != 0;
  crtc->parity_c9_held = c9_bit_0 != c4_carries_it;
  if (interlace_video_asked(crtc)) {
    /* And the fourth, entering: the frame's parity survives only where it
       and ParityC9 were both odd — "Parityframe changes to even, except for
       cases where ParityFrame and ParityC9 were odd before the request". */
    if (!crtc->parity_frame) {
      crtc->parity_c9_held = c4_carries_it;
    }
    crtc->parity_frame = crtc->parity_frame && (crtc->parity_c9_held != c4_carries_it);
  } else {
    /* Leaving, the frame takes what the row held: "ParityFrame=ParityC9". */
    crtc->parity_frame = crtc->parity_c9_held;
  }
  /* And the counter moves with the parity: "the parity and/or bit 0 of
     C9 are updated" by the write itself (ch. 19.5.3), which the same
     page says is not free — "deactivate the IVM mode can also modify C9,
     and modify the end condition of character C4". That a type 1's
     counter moves inside a line at all is ch. 19.5.5's, said of the two
     types that do not: "unlike CRTC's 1 and 2, and as CRTC 0, C9 does
     not change during the line". Ch. 19.5.3's sixteen diagrams draw the
     bit through both writes of a pulse, and a pulse landing on an odd C9
     while the frame's parity is even puts the counter back to the line
     before, which is a line the frame gains. The 3rd microsecond's value
     and the 4th's are one write here, so what the diagrams draw between
     them is not ours to show; what stands after each write is.

     Only while the doubling is not standing, and that is a reading
     rather than a quotation. The C9 the chapter's rules move is ch.
     19.8.2's, the one counter a type 1 keeps, which is the address
     itself; this chip keeps a count and a parity instead, so while the
     mode is latched the bit named here is the one c9_vma already fills
     and this counter's own bit 0 is worth two lines of address. Writing
     it there would spend the parity twice and move the address two
     lines, either way. A pulse that stays inside a line never latches
     the mode, which is where all sixteen diagrams draw it; the counters
     are handed back to each other at the edges instead, where a pulse
     does latch. */
  if (!crtc->interlace_video_mode) {
    crtc->c9 = (uint8_t)((crtc->c9 & ~1u) | (crtc->parity_c9_held ? 1u : 0u));
  }
}

/* What a type 2's chapters call "a noticeable bug on the management of the
   additional line": "if the IVM mode is activated on the first line of an odd
   frame, then this line will become an additional line, and a new line 0 will
   follow the old line 0, which will extend the size of the frame by R0 µsec.
   This is true whatever the value of C0 (0 to R0) on which the IVM mode is
   activated" (ch. 19.6.3, and ch. 19.5.4 in nearly the same words). Ch. 19.8.3
   names that line by its counters, "When C4=C9=0", and says what follows it:
   "C9 and C9.IVM are cleared on the 2nd line". Ch. 19.5.4 says what a program
   has it for: "it is possible to test the existence of the additional line to
   determine parity".

   The first of ch. 19.8.3's own switching diagrams draws the other answer: its
   odd frame, given the mode on C4=0 and C9=0, runs on to C9=1 with no new line
   0. The prose is taken, in three places against one table, and Shaker takes
   it too: the routine settling the parity before its C (O), C (P), C (S)
   and C (8) reads this line to learn which frame it is on, and C (P), which
   grades itself, with C (S) and C (O), which print only what is wrong, agree
   with silicon only where it is here. What ch. 19.6.3 says the line shows
   meanwhile — "the C9 displayed as soon as R8=3 on this line will be odd
   (i.e. C9=1)" — is here too, the address taking the mode at once (c9_vma),
   though the table shows every one of its rows that carries a write with
   the address from before it.

   The mode given up again inside that line takes the line back: "if the IVM
   mode is disabled during the additional line (C4 being then greater than R4),
   then C4 will not be automatically reset to 0 on the next line. C9 will count
   until it reaches R9" (ch. 19.6.3), which on a frame's first line is the count
   going on as it always does. That the paragraph reaches this line as well as
   the one a frame's end adds, whose C4 it names, is our reading, and nothing we
   can run grades it.

   The line after is a frame's head by its counters, and ParityFrame takes
   ParityR6 there as at any other (ch. 19.5.4). Where R6 is 0, C4 has already
   turned ParityR6 on the first line, so the frame goes on even; nothing says
   whether silicon's does, and nothing grades it. */
static void take_up_r8_on_a_frames_first_line(crtc_t *crtc, bool was_video_mode) {
  if (crtc->type != 2 || was_video_mode == interlace_video_asked(crtc)) {
    return;
  }
  crtc->frame_begins_again =
      !was_video_mode && crtc->c4 == 0 && crtc->c9 == 0 && crtc->parity_frame;
}

static bool takes_r1s_equality_where_written(const crtc_t *crtc) { return crtc->type <= 2; }

static bool leaves_the_pointer_where_r1_is_written(const crtc_t *crtc) {
  return crtc->type == 0 || crtc->type == 1;
}

static bool takes_the_pointer_back_where_r1_is_written_away(const crtc_t *crtc) {
  return crtc->type == 1;
}

/* R1 written during a character is compared with C0 there and then as well as
   where C0 next meets it: "the condition C0=R1 is considered immediately on a
   line" (ch. 17.3). Each type reads the character's two comparisons, the old
   R1's and the new one's, its own way.

   On types 0, 1 and 2 an equality the write makes shuts the display, and ch.
   17.5.1 draws an R1 of 0 written on C0=0 arriving "just in time" to border
   that character itself, whose pins have already left the chip: the host is
   told (crtc.h). Shakerland's photographs of Shaker's A (O) G and H on all
   three border it. The two ASICs take no equality from the write: ch. 17.5.2
   has the same R1 of 0 written on C0=0 "too late", only one written on C0=R0 in
   time, and their photographs of those pages draw the whole row the write
   lands on.

   VMA' is left where C0 meets R1 on a row's last line (move_video_pointer). A
   type 1 reads the new comparison alone, an equality the write makes leaving
   the pointer and one it unmakes taking it back: "if the R1 update takes place
   exactly when C0=R1 (R1.JIT), then the condition C0=R1 is no longer true and
   VMA' is not updated" (ch. 17.4.2). Shakerland's A (O) B on a type 1, R1 moved
   off C0 on that character, draws the row the pointer was not left for. A type
   0 reads both, which the chapters do not say: its photograph of A (O) I, R1
   written onto C0 on the line's last character, draws the rows the pointer left
   there gives, where without it the screen repeats a row. A type 2 reads the
   old alone — "an update of R1 on position C0=R1 arrives too late. VMA' update
   has already taken place using the old value of R1" (ch. 17.4.3) — and so do
   the ASICs. */
static void compare_c0_with_a_written_r1(crtc_t *crtc, uint8_t r1_before) {
  bool c0_meets_r1 = crtc->c0 == crtc->registers[1];
  if (c0_meets_r1 && takes_r1s_equality_where_written(crtc)) {
    crtc->display_r1 = true;
    if (!(pins_of(crtc) & CRTC_DISPTMG)) {
      crtc->display_shut_since_the_tick = true;
    }
  }
  if (c0_meets_r1 && leaves_the_pointer_where_r1_is_written(crtc) &&
      the_pointer_is_left_on_this_scanline(crtc) && !crtc->row_end_test_is_faulty) {
    leave_the_pointer(crtc);
  }
  if (!c0_meets_r1 && r1_before == crtc->c0 && crtc->pointer_left_on_this_character &&
      takes_the_pointer_back_where_r1_is_written_away(crtc)) {
    crtc->vma_ = crtc->latch_before_the_pointer_was_left;
    crtc->vma_takes_the_offset = crtc->offset_taken_before_the_pointer_was_left;
    crtc->pointer_left_on_this_character = false;
  }
}

/* What sets off a type 1's RFD (ch. 11.6, 13.7.1.2). "On the CRTC 1, there
   is a very interesting bug when R5 is updated with a value different from 0
   on the position C0=R0 of some C9s when R5 is equal to 0. Note that this
   bug can be triggered by other less practical methods (see chapter
   13.7.1.2 ...)", which is "If R0 is modified on position C0=R0 of this last
   line of the frame (C9=R9/C4=R4/R5=0) in order to enlarge it, and the last
   line condition is canceled (by modifying R9 and/or R4) during this
   enlargement". "On CRTC 1-B, value #10 in R5 deactivates parity management in
   test C9=R9, while other values activate this parity management", and "if a
   RFD activates this status, an RFD#10 can no longer deactivate it" (ch.
   11.6.2). Shaker's B (O) on this machine answers 1-B, as one of Shakerland's
   two type 1 photographs of it does. */
static void notice_an_rfd(crtc_t *crtc, uint8_t value_before, bool on_the_lines_last_character) {
  if (crtc->type != 1) {
    return;
  }
  const uint8_t *registers = crtc->registers;
  bool a_frames_last_line = crtc->c4 == registers[4] && row_is_on_its_last_scanline(crtc) &&
                            registers[5] == 0 && !crtc->vertical_adjustment_in_progress;
  switch (crtc->address_register) {
    case 5:
      if (value_before == 0 && registers[5] != 0 && on_the_lines_last_character) {
        crtc->rfd_at_the_line_end = true;
        crtc->rfd_takes_the_parity = registers[5] != 0x10;
      }
      break;
    case 0:
      if (on_the_lines_last_character && registers[0] > value_before && a_frames_last_line) {
        crtc->r0_widened_on_the_last_line = true;
      }
      break;
    case 4:
    case 9:
      if (crtc->r0_widened_on_the_last_line && !a_frames_last_line) {
        crtc->rfd_at_the_line_end = true;
        crtc->rfd_takes_the_parity = true;
      }
      break;
    default:
      break;
  }
}

uint64_t crtc_access(crtc_t *crtc, uint64_t pins) {
  if (!(pins & CRTC_CS)) {
    return pins;
  }
  if (pins & CRTC_RW) {
    if (!(pins & CRTC_RS)) {
      /* The status port. Types 0 and 2 "do not have a status register", and
         what a program reads there is a bus nobody drives: "my CPC CRTC 2
         always returns 255 ... my CPC CRTC 0 randomly returns 255 or 127"
         (ch. 21.3.2), so the pins pass through for the machine to answer.
         Type 1 has one, and drives it (ch. 21.3.1, 21.3.3). Types 3 and 4
         have none of their own either: that port "is a mirror of the read
         port for CRTC's 3 and 4, which handle status differently" (ch.
         21.3.1), the difference being the two status bytes the read port's
         own table carries (ch. 21.2.3, 28.1.8). */
      if (crtc->type == 3 || crtc->type == 4) {
        return crtc_set_data(pins, readable_register(crtc));
      }
      if (crtc->type != 1) {
        return pins;
      }
      /* Bits 0 to 4 and bit 7 are unused and "repeated readings of this
         register return 0 on these bits" (ch. 21.3.3). Bit 6 says a light
         pen reading stands, and no host here wires that pin, so it is 0
         wherever a real one would have something to report. */
      return crtc_set_data(pins, crtc->status_border_r6 ? 0x20 : 0x00);
    }
    return crtc_set_data(pins, readable_register(crtc));
  }
  if (!(pins & CRTC_RS)) {
    crtc->address_register = crtc_data(pins) & 0x1F;
    return pins;
  }
  if (crtc->address_register < 18) {
    uint8_t mask = writable_bits_of(crtc, crtc->address_register);
    if (mask != 0) {
      bool was_video_mode = interlace_video_asked(crtc);
      uint8_t width_before = crtc->registers[0];
      if ((crtc->address_register == 4 || crtc->address_register == 9) &&
          crtc->c0 == crtc->registers[0] && (crtc->registers[0] >= 2 || crtc->type != 0) &&
          !crtc->r4_or_r9_written_on_the_last_character) {
        crtc->r4_or_r9_written_on_the_last_character = true;
        crtc->row_ended_before_that_write = row_is_on_its_last_scanline(crtc);
        crtc->c4_stood_on_r4_before_that_write = crtc->c4 == crtc->registers[4];
      }
      uint8_t value_before = crtc->registers[crtc->address_register];
      bool on_the_lines_last_character = crtc->c0 == crtc->registers[0];
      crtc->registers[crtc->address_register] = crtc_data(pins) & mask;
      notice_an_rfd(crtc, value_before, on_the_lines_last_character);
      if (crtc->address_register == 0 && crtc->registers[0] == 0) {
        /* A width of nothing leaves the counter nothing to count to. The
           chapters put that only from a counter already home — "if R0=0,
           then C0 never reaches 1 (and therefore remains at 0)"
           (ch. 13.2.1), "when R0 is 0 and C0=0, then C0 remains at 0"
           (ch. 13.2.6) — and ch. 6.1.4 draws the rule as the comparison
           itself, "If C0=R0 / Then C0=0", which under a counter past 0 gives
           the overflow a narrowed width gives any running counter instead.
           The reach past C0=0 is this chip's own, and Shaker's B (6) is all
           that stands behind it: its "OUTI ON C0=0,R0=0" writes the width
           seven microseconds before the OUTI's write lands, and reads that
           write landing on C0=0, which a counter spending those microseconds
           climbing cannot do. The disc grades it on the type 0, 1, 2 and 4
           records and agrees on all four, the type 1's once that type's
           write could reach the end before the one standing. The type 3's
           record never grades it, that group not naming the machine there.
           Where a line's end is standing, the take-back below outranks this,
           save on the two ASICs: it restores the character the ending was
           taken on and the counter goes on from there, the premature
           comparison of ch. 13.3's third note being made against a width of
           nothing like any other. */
        crtc->c0 = 0;
      }
      if (crtc->address_register == 0 && crtc->type == 0 && width_before == 1 && crtc->c0 == 1 &&
          crtc->registers[0] > 1 && crtc->c4_increment_armed) {
        /* An R0 of 1 widened on C0=1: "the C0=R0 test (with a value of 1)
           takes place before the register is updated, causing 'additional
           management to begin'. But the R0 register was however updated early
           enough to be taken into account for the increment of C0", so where
           C9=R9 "this causes an overflow of C4 without C0 and C9 being reset
           to 0, even if C4 is not equal to R4" — C4 "incremented from C0=2" —
           and on a frame's last line "incrementing C4 without C9 returning to
           0 leaves the additional management activated", C9 running on to R5
           (ch. 13.7.2, 13.7.2.1, 13.7.2.2), a last line C4 has left at C0=2
           being spent on an adjustment (begin_vertical_adjustment). Shaker's B
           (7) is built on it and its A (4) reads it, both photographed on a
           type 0. */
        crtc->c4_increment_armed = false;
        enter_character_row(crtc, (uint8_t)(crtc->c4 + 1));
      }
      if (crtc->address_register == 0 && crtc->a_line_end_is_kept &&
          (pins & CRTC_ON_THE_CHARACTER_CLOCK) != 0) {
        /* Ch. 13.3's third note draws it: "on the position where C0 should
           have gone to 0, if R0 is modified on the last µsecond of the OUTI
           instruction, then C0 is compared with the new value of R0, which
           can lead to an overflow of C0". So the line that had just ended did
           not end, and the counter goes on from the characters actually
           drawn. Ch. 13.6.2 gives a type 1's OUTI one placement more than
           ch. 13.6.1 gives the others, which is ch. 13.7.1's "internal
           processing phase shift between this CRTC and CRTCs 0 and 2";
           "the comparison of C0 with R0 ... takes place after R0 is updated
           at the 5th µsecond of the instruction of the OUTI instruction" is
           that chip's own sentence (the doubled words are ch. 13.7.1.1's
           own). The second character this chip gives it is one placement
           past that again, which the disc asks for and the chapter does
           not. */
        /* Where the end before is still kept the write reaches that one,
           and what stands after it is the line as the new width would have
           run it. */
        bool from_the_line_end_before = crtc->the_line_end_before_is_kept;
        crtc_t *room = &crtc->line_end_rooms[from_the_line_end_before ? 1 : 0];
        uint8_t the_character_it_ended_on = room->c0;
        /* Read before the copy comes back, which would carry the room's own
           stale answer to this question. */
        bool a_character_was_drawn_since =
            from_the_line_end_before || crtc->a_character_was_drawn_since;
        /* On the ASICs a width written under the character the ending
           was taken on takes nothing back: their counter "never exceeds the
           value of R0" (ch. 13.6.3), and the line it ended stays ended. That
           a write landing on the clock is held to it is ours. */
        if (crtc->registers[0] != the_character_it_ended_on &&
            !(never_runs_past_r0(crtc) && crtc->registers[0] < the_character_it_ended_on)) {
          /* What is taken back is the line's ending, not the write that
             cancelled it: the copy was taken before the host touched the
             chip, so the register file and the register a write is aimed at
             cross over as they stand rather than as they stood. */
          for (unsigned which = 0; which < sizeof crtc->registers; which++) {
            room->registers[which] = crtc->registers[which];
          }
          room->address_register = crtc->address_register;
          room->line_end_rooms = crtc->line_end_rooms;
          *crtc = *room;
          crtc->a_line_end_is_kept = false;
          /* The line did not end, so no write was made on its last
             character. */
          crtc->r4_or_r9_written_on_the_last_character = false;
          crtc->the_line_end_before_is_kept = false;
          crtc->a_character_was_drawn_since = false;
          /* An R7 written before the ending was read by that character's own
             decisions, which the copy predates. */
          crtc->r7_was_written_in_the_hsync = false;
          crtc->c0 = (uint8_t)(the_character_it_ended_on + (a_character_was_drawn_since ? 2 : 1));
          /* No decision was made on the characters the line runs on
             through, so the latch says none of them stood on the frame's
             head, whatever the copy says. Where one wraps to C0=0 — a line
             of 256, or of 255 on a type 1's second character — it may have
             stood there; its turn of the parity is lost, or taken by the next
             head where that head is the frame's too. */
          crtc->stood_on_the_frame_head = false;
          if (a_character_was_drawn_since) {
            /* That character was drawn, and the copy predates it. */
            pass_a_character(crtc);
          }
          if (crtc->c0 == 1 || (a_character_was_drawn_since && crtc->c0 == 2)) {
            /* The one line whose management was never given back is the one
               C0 could not carry to 1, and the counter now stands there, or
               stood there on the character the ending was taken on
               (ch. 13.2.4). On every wider line it was given back where the
               chip gives it, and this says again what already stands. */
            crtc->c9_processing_managed = true;
          }
          if (a_character_was_drawn_since &&
              crtc->registers[0] == (uint8_t)(the_character_it_ended_on + 1)) {
            /* The new width names the character the ending was taken on, and
               "C0 is compared with the new value of R0" (ch. 13.3, note 3) on
               the character drawn since: the line ends there and that
               character is the next line's head, decided as any head is, so
               a line of nothing given a width of 1 is a line of two characters
               rather than a counter run round. That end is kept for no write
               to take back, no instruction landing two on a width a
               microsecond apart. */
            crtc->c0 = 0;
            crtc->c0_reached_r0 = true;
            enter_scanline(crtc);
            decide_on_the_character(crtc);
          }
        }
      }
      if (crtc->address_register == 4) {
        crtc->r4_moved_at_a_lines_end = crtc->registers[4] > 0 && crtc->c0 == crtc->registers[0];
      }
      if (crtc->address_register == 6 && crtc->type == 1 && crtc->registers[6] == 0 &&
          crtc->c4 == 0) {
        /* "However, if C4=R6=0 (1st line-character of a new frame) during
           this update, BORDER R6 becomes true first for all the rest of the
           frame, until the new frame" (ch. 18.3.3), and on any line of that
           character row: the border comes "when C4=R6 (1st line-character
           R6). This rule is true whatever the value of C9" (ch. 18.1), and
           "if the condition C4=R6 is also fulfilled when C4=0, then this
           BORDER becomes definitive until C4=C9=C0=0" (ch. 18.2.3).
           Shakerland's A (P) C and E on a type 1, R6=0 written on C4=0 at
           C9=1, draw the thin line that leaves. */
        crtc->display_r6 = true;
      }
      if (crtc->address_register == 8) {
        take_up_r8_parity(crtc, was_video_mode);
        take_up_r8_on_a_frames_first_line(crtc, was_video_mode);
      }
      if (crtc->address_register == 3) {
        crtc->r3_written_for_this_character = true;
      }
      if (crtc->type == 2 && (crtc->address_register == 4 || crtc->address_register == 9)) {
        read_a_type_2s_r4_or_r9_write(crtc);
      }
      if ((crtc->address_register == 12 || crtc->address_register == 13) &&
          crtc->offset_taken_where_c0_met_r1) {
        /* Ch. 20.3.3 draws an OUT R12 whose write falls on the R1 character
           itself still in time for the next frame, and only one falling on
           the character after too late: a type 2 compares C0 with R1 early
           in the character, an R1 written there arriving "too late" (ch.
           17.4.3), and takes R12/R13 late in it. */
        crtc->vma_ = the_offset(crtc);
      }
      if (crtc->address_register == 1) {
        compare_c0_with_a_written_r1(crtc, value_before);
      }
      if (crtc->address_register == 7) {
        /* Where blocks_an_equality_made_by_hand says, an equality made by
           hand is a blocked VSYNC rather than a VSYNC: on a type 0 "if the
           modification of R7 with the value of C4 took place when C0vs<2, we
           are in a BLOCKED VSYNC" (ch. 16.4.1.1). Otherwise the write lifts
           no block on types 0 to 2: ch. 16.3 lifts it where C4 moves or where
           "R7 is modified and C4 is different from R7 when C9 goes back to 0"
           (enter_scanline). Shaker's A (I) reads it so on silicon: an R7
           written onto C4 at C0=0 or 1, then moved off and back on that line
           and on the next, raises nothing in the row on Shakerland's
           photograph of a type 0, where the same writes begun at C0=2 raise
           the pulse at the first. A write that does not set the block lifts
           it on the two ASICs (has_no_vsync_reentrancy_protection). */
        if (c4_stands_on_r7(crtc) && blocks_an_equality_made_by_hand(crtc)) {
          crtc->vsync_blocked = true;
        } else if (has_no_vsync_reentrancy_protection(crtc)) {
          crtc->vsync_blocked = false;
        }
        /* And on a type 1 the equality a write makes is read on the character
           the write lands on, not on the one after it, where the board
           reports the write finishing on the character clock. It is the same
           quarter-character ch. 13.7.1's phase shift gives R0, and the
           chapters time it: a PPI read answers such a write "at the earliest
           5 μsec after" on this chip (ch. 16.4.2) where ch. 16.4.1.1 has a
           type 0 read "6 µsec later". What it buys a program is the last
           chance of ch. 16.4 one microsecond later than the rest of them
           have it: C4 has already walked onto the value being written, and
           the others do not read that equality until the character after,
           where the block above has already spent it. A type 2 reads it there
           too, and that rests on the disc rather than on ch. 13.7.1, which
           sets a type 2 with type 0 in its phase: ch. 16.4.3 gives it no
           timing, only "triggered immediately" and a triggered pulse counted
           word for word as ch. 16.4.2 counts a type 1's, and Shaker's B (6)
           settles the character, its "R7 LAST CHANCE 4TH uSec" landing on the
           last character of the row C4 stands on, the one character the
           equality holds, and wanting the sync of a type 2 as of a type 1.
           That the edge is the character clock's for a type 2 as well is
           taken from the type 1, not settled. */
        if ((crtc->type == 1 || crtc->type == 2) && (pins & CRTC_ON_THE_CHARACTER_CLOCK) != 0) {
          begin_the_vsync(crtc, crtc->hsync || crtc->hsync_ended_here);
        } else if (crtc->type == 2) {
          crtc->r7_was_written_in_the_hsync =
              c4_stands_on_r7(crtc) && (crtc->hsync || crtc->hsync_ended_here);
        }
      }
    }
  }
  return pins;
}
