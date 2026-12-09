/*
 * diagrams — the line art the pages under docs/ show, each drawn from the
 * part it is a diagram of. A diagram runs that part, writes down what it did
 * and draws that, so `make test-figures` holds a diagram to the machine as it
 * holds a picture. What a diagram labels is measured, or checked against the
 * measurement; a part that no longer does what its diagram can show stops
 * the tool before any diagram is written.
 *
 * usage: diagrams ROMS OUTPUT
 *
 * ROMS holds cpc6128.rom. OUTPUT/docs/cpc and OUTPUT/docs/spectrum must
 * exist, as tools/figures.sh leaves them.
 */
#include <stdarg.h>
#include <stdbool.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "cpc.h"
#include "floppy.h"
#include "spectrum.h"
#include "tzx.h"
#include "ula.h"
#include "z80.h"

/* The Colophon Project's palette (its src/css/tokens.css), light and then
   dark: an SVG shown as an image cannot read the page's tokens, and follows
   the reader's scheme only through a query of its own. */
static const char style[] =
    "<style>\n"
    "text { font-family: ui-serif, Charter, \"Bitstream Charter\", \"Iowan Old Style\", Georgia, "
    "serif; font-size: 12px; fill: #221f1a }\n"
    ".quiet { fill: #6d6555 }\n"
    ".on-dark { fill: #faf8f3 }\n"
    ".rule { stroke: #6d6555; stroke-width: 1; fill: none }\n"
    ".trace { stroke: #221f1a; stroke-width: 1.5; fill: none }\n"
    ".ink { fill: #221f1a }\n"
    ".blue { fill: #00697f; fill-opacity: 0.45 }\n"
    ".amber { fill: #9a5b00; fill-opacity: 0.45 }\n"
    ".grey { fill: #6d6555; fill-opacity: 0.25 }\n"
    ".dark { fill: #221f1a; fill-opacity: 0.75 }\n"
    ".red { fill: #8a3324 }\n"
    ".empty { fill: none; stroke: #6d6555; stroke-opacity: 0.6 }\n"
    ".red-words { fill: #8a3324 }\n"
    "@media (prefers-color-scheme: dark) {\n"
    "  text { fill: #e6e1d7 }\n"
    "  .quiet { fill: #9a9384 }\n"
    "  .on-dark { fill: #14130f }\n"
    "  .rule { stroke: #9a9384 }\n"
    "  .trace { stroke: #e6e1d7 }\n"
    "  .ink { fill: #e6e1d7 }\n"
    "  .blue { fill: #55c8e0 }\n"
    "  .amber { fill: #f0b055 }\n"
    "  .grey { fill: #9a9384 }\n"
    "  .dark { fill: #e6e1d7 }\n"
    "  .red { fill: #d3866a }\n"
    "  .empty { stroke: #9a9384 }\n"
    "  .red-words { fill: #d3866a }\n"
    "}\n"
    "</style>\n";

static FILE *drawing;
static char drawing_path[4096];

static void refuse(const char *what) {
  fprintf(stderr, "diagrams: %s\n", what);
  exit(1);
}

static void begin_drawing(const char *output, const char *name, int width, int height) {
  snprintf(drawing_path, sizeof drawing_path, "%s/docs/%s", output, name);
  drawing = fopen(drawing_path, "w");
  if (drawing == NULL) {
    fprintf(stderr, "diagrams: cannot write %s\n", drawing_path);
    exit(1);
  }
  fprintf(drawing,
          "<svg xmlns=\"http://www.w3.org/2000/svg\" width=\"%d\" height=\"%d\" "
          "viewBox=\"0 0 %d %d\">\n%s",
          width, height, width, height, style);
}

static void end_drawing(void) {
  fprintf(drawing, "</svg>\n");
  if (fclose(drawing) != 0) {
    fprintf(stderr, "diagrams: cannot finish %s\n", drawing_path);
    exit(1);
  }
}

static void box(const char *class, int x, int y, int width, int height) {
  if (width <= 0 || height <= 0) {
    return;
  }
  fprintf(drawing, "<rect class=\"%s\" x=\"%d\" y=\"%d\" width=\"%d\" height=\"%d\"/>\n", class, x,
          y, width, height);
}

static void rule(int x1, int y1, int x2, int y2) {
  fprintf(drawing, "<line class=\"rule\" x1=\"%d\" y1=\"%d\" x2=\"%d\" y2=\"%d\"/>\n", x1, y1, x2,
          y2);
}

static void bracket(int x1, int x2, int y) {
  fprintf(drawing, "<path class=\"rule\" d=\"M%d %dV%dH%dV%d\"/>\n", x1, y + 4, y, x2, y + 4);
}

/* Two slants across a run drawn shorter than it is. */
static void elision(int x, int y, int height) {
  fprintf(drawing, "<path class=\"rule\" d=\"M%d %dl6 %dM%d %dl6 %d\"/>\n", x - 5, y + height,
          -height, x, y + height, -height);
}

/* Words placed by their anchor, never by a measured width: the reader's
   system chooses the font, and each sets a label at a width of its own.
   NULL for the class gives the ink. */
static void words(const char *class, const char *anchor, int x, int y, const char *format, ...) {
  char text[256];
  va_list arguments;
  va_start(arguments, format);
  vsnprintf(text, sizeof text, format, arguments);
  va_end(arguments);
  fputs("<text", drawing);
  if (class != NULL) {
    fprintf(drawing, " class=\"%s\"", class);
  }
  fprintf(drawing, " text-anchor=\"%s\" x=\"%d\" y=\"%d\">", anchor, x, y);
  for (const char *letter = text; *letter != '\0'; letter++) {
    if (*letter == '&') {
      fputs("&amp;", drawing);
    } else if (*letter == '<') {
      fputs("&lt;", drawing);
    } else {
      fputc(*letter, drawing);
    }
  }
  fputs("</text>\n", drawing);
}

static void key(int x, int y, int spacing, int count, const char *const classes[],
                const char *const names[]) {
  for (int entry = 0; entry < count; entry++) {
    box(classes[entry], x + entry * spacing, y - 9, 10, 10);
    words(NULL, "start", x + entry * spacing + 15, y, "%s", names[entry]);
  }
}

static void load(const char *roms, const char *file, uint8_t *bytes, size_t size) {
  char path[4096];
  snprintf(path, sizeof path, "%s/%s", roms, file);
  FILE *handle = fopen(path, "rb");
  if (handle == NULL) {
    fprintf(stderr, "diagrams: cannot open %s\n", path);
    exit(1);
  }
  size_t read = fread(bytes, 1, size, handle);
  fclose(handle);
  if (read != size) {
    fprintf(stderr, "diagrams: %s holds fewer than %zu bytes\n", path, size);
    exit(1);
  }
}

/* One line of a Spectrum's picture, T-state by T-state from the first one
   the ULA contends: what the beam draws, how long an access beginning there
   is held, and what the chip fetches. */

#define SPECTRUM_LONGEST_LINE 228
#define SPECTRUM_SLOT 8
#define SPECTRUM_RED 2
#define SPECTRUM_YELLOW 6
#define SPECTRUM_YELLOW_PAPER 0x30
#define SPECTRUM_FIRST_ATTRIBUTE 0x5800

typedef enum { BEAM_BORDER, BEAM_PICTURE, BEAM_BLANKING, BEAM_SYNC } beam;

typedef struct {
  const char *name;
  uint32_t first_contended;
  uint16_t length;
  uint16_t contended; /* the T-states of the slots the ULA contends */
  beam drawn[SPECTRUM_LONGEST_LINE];
  uint8_t held[SPECTRUM_LONGEST_LINE];
  bool bitmap_fetched[SPECTRUM_LONGEST_LINE];
  bool attribute_fetched[SPECTRUM_LONGEST_LINE];
} spectrum_line;

static beam beam_of(uint8_t sample, bool sync) {
  if (sync) {
    return BEAM_SYNC;
  }
  if (sample == SPECTRUM_YELLOW) {
    return BEAM_PICTURE;
  }
  if (sample == SPECTRUM_RED) {
    return BEAM_BORDER;
  }
  if (sample != 0) {
    refuse("a Spectrum drew a colour neither its border, its paper nor black");
  }
  return BEAM_BLANKING;
}

/* Each slot must hold an access as the first does and fetch two bitmap and
   two attribute bytes, and nothing outside the slots may be held or
   fetched: the diagram says so once for the whole line. */
static void check_slots(spectrum_line *line) {
  size_t contended = 0;
  while (contended + SPECTRUM_SLOT <= line->length && line->held[contended] > 0) {
    contended += SPECTRUM_SLOT;
  }
  if (contended == 0) {
    refuse("a Spectrum's line has no contended slot");
  }
  line->contended = (uint16_t)contended;
  for (size_t slot = 0; slot < line->length; slot += SPECTRUM_SLOT) {
    int bitmaps = 0;
    int attributes = 0;
    for (size_t at = slot; at < slot + SPECTRUM_SLOT && at < line->length; at++) {
      if (line->held[at] != (at < contended ? line->held[at % SPECTRUM_SLOT] : 0)) {
        refuse("a Spectrum's slots are not held alike");
      }
      bitmaps += line->bitmap_fetched[at];
      attributes += line->attribute_fetched[at];
    }
    int expected = slot < contended ? 2 : 0;
    if (bitmaps != expected || attributes != expected) {
      refuse("a Spectrum's slot fetches other than two bitmap and two attribute bytes");
    }
  }
}

/* The border red and every character yellow paper, so each sample says what
   drew it. The chip is run from a line before, for what it draws to come
   from what it fetched. */
static void measure_spectrum_line(spectrum_line *line, const char *name, ula_type type) {
  ula_t ula;
  ula_init(&ula, type);
  ula_write(&ula, SPECTRUM_RED);
  line->name = name;
  line->length = ula.frame.ticks_per_line;
  if (line->length > SPECTRUM_LONGEST_LINE) {
    refuse("a Spectrum's line is longer than this diagram holds");
  }
  line->first_contended = 0;
  while (ula_contention(&ula, line->first_contended) == 0) {
    if (++line->first_contended == ula.frame.ticks_per_frame) {
      refuse("a Spectrum contends nothing in its frame");
    }
  }
  if (line->first_contended < line->length) {
    refuse("a Spectrum contends its frame's first line");
  }
  ula_seek(&ula, line->first_contended - line->length);
  for (uint32_t step = 0; step < 2u * line->length; step++) {
    uint32_t frame_tick = ula.frame_tick;
    uint16_t address = 0;
    bool fetched = ula_fetch(&ula, &address);
    if (fetched) {
      ula_latch(&ula, address < SPECTRUM_FIRST_ATTRIBUTE ? 0x00 : SPECTRUM_YELLOW_PAPER);
    }
    uint8_t samples[ULA_SAMPLES_PER_TICK];
    ula_video(&ula, samples);
    if (samples[0] != samples[1]) {
      refuse("a Spectrum drew a T-state in two colours");
    }
    if (step >= line->length) {
      uint32_t at = step - line->length;
      line->drawn[at] = beam_of(samples[0], ula_csync(&ula));
      line->held[at] = ula_contention(&ula, frame_tick);
      line->bitmap_fetched[at] = fetched && address < SPECTRUM_FIRST_ATTRIBUTE;
      line->attribute_fetched[at] = fetched && address >= SPECTRUM_FIRST_ATTRIBUTE;
    }
    ula_tick(&ula);
  }
  check_slots(line);
}

#define LINE_LEFT 68
#define LINE_UNIT 3
#define LINE_PANEL 190

static int line_x(uint32_t at) { return LINE_LEFT + (int)at * LINE_UNIT; }

/* Blanking and the sync inside it are one stretch of the beam. */
static bool blank(beam drawn) { return drawn == BEAM_BLANKING || drawn == BEAM_SYNC; }

static void draw_spectrum_line(const spectrum_line *line, int top) {
  static const char *const classes[] = {"amber", "blue", "grey", "dark"};
  static const char *const names[] = {"border", "picture", "blanking", "sync"};
  words(NULL, "start", 0, top + 14,
        "%s, from the first contended T-state, %u T-states after the interrupt", line->name,
        line->first_contended);

  int band = top + 44;
  words("quiet", "end", LINE_LEFT - 8, band + 15, "beam");
  for (uint32_t from = 0; from < line->length;) {
    uint32_t to = from;
    while (to < line->length && line->drawn[to] == line->drawn[from]) {
      to++;
    }
    box(classes[line->drawn[from]], line_x(from), band, (int)(to - from) * LINE_UNIT, 22);
    if (line->drawn[from] == BEAM_SYNC) {
      words("on-dark", "middle", (line_x(from) + line_x(to)) / 2, band + 15, "sync %u", to - from);
    }
    from = to;
  }
  for (uint32_t from = 0; from < line->length;) {
    uint32_t to = from;
    while (to < line->length && (blank(line->drawn[from]) ? blank(line->drawn[to])
                                                          : line->drawn[to] == line->drawn[from])) {
      to++;
    }
    words(NULL, "middle", (line_x(from) + line_x(to)) / 2, band - 8, "%s %u",
          blank(line->drawn[from]) ? "blanking" : names[line->drawn[from]], to - from);
    from = to;
  }

  int floor = top + 98;
  words("quiet", "end", LINE_LEFT - 8, floor - 4, "held");
  for (uint32_t at = 0; at < line->length; at++) {
    box("red", line_x(at), floor - line->held[at] * 3, LINE_UNIT - 1, line->held[at] * 3);
  }
  words("red-words", "start", line_x(0), floor + 14,
        "an access begun here is held %u %u %u %u %u %u %u %u T-states, in each %u of the %u "
        "contended",
        line->held[0], line->held[1], line->held[2], line->held[3], line->held[4], line->held[5],
        line->held[6], line->held[7], SPECTRUM_SLOT, line->contended);

  int bitmap = top + 124;
  int attribute = top + 140;
  words("quiet", "end", LINE_LEFT - 8, bitmap + 9, "bitmap");
  words("quiet", "end", LINE_LEFT - 8, attribute + 9, "attribute");
  for (uint32_t at = 0; at < line->length; at++) {
    if (line->bitmap_fetched[at]) {
      box("ink", line_x(at), bitmap, LINE_UNIT - 1, 10);
    }
    if (line->attribute_fetched[at]) {
      box("ink", line_x(at), attribute, LINE_UNIT - 1, 10);
    }
  }

  int axis = top + 166;
  words("quiet", "end", LINE_LEFT - 8, axis + 4, "T-state");
  rule(line_x(0), axis, line_x(line->length), axis);
  for (uint32_t at = 0; at <= line->length; at++) {
    bool labelled = at == line->length || (at % 32 == 0 && at + 16 < line->length);
    if (at % SPECTRUM_SLOT == 0 || labelled) {
      rule(line_x(at), axis, line_x(at), axis + (labelled ? 5 : 3));
    }
    if (labelled) {
      bool last = at == line->length;
      words("quiet", last ? "end" : "middle", line_x(at) + (last ? 4 : 0), axis + 17, "%u", at);
    }
  }
}

static void draw_spectrum_lines(const char *output, const spectrum_line lines[2]) {
  begin_drawing(output, "spectrum/line.svg", line_x(SPECTRUM_LONGEST_LINE) + 8, 2 * LINE_PANEL);
  draw_spectrum_line(&lines[0], 0);
  draw_spectrum_line(&lines[1], LINE_PANEL);
  end_drawing();
}

/* A CPC's frame as its firmware programs it, character by character from
   the CRTC's own outputs: where it displays and where its syncs fall. */

#define FRAME_MOST_CHARACTERS 128
#define FRAME_MOST_LINES 400

typedef enum { FRAME_NEITHER, FRAME_DISPLAY, FRAME_HSYNC, FRAME_VSYNC } frame_part;

/* Where a part first and last appears in the frame, in characters and
   lines. */
typedef struct {
  int first_character, last_character, first_line, last_line;
} extent;

typedef struct {
  uint8_t registers[10];
  int width;
  int height;
  uint8_t parts[FRAME_MOST_LINES][FRAME_MOST_CHARACTERS];
  extent display, hsync, vsync;
} cpc_frame;

static frame_part part_of(uint64_t pins) {
  if (pins & CRTC_VSYNC) {
    return FRAME_VSYNC;
  }
  if (pins & CRTC_HSYNC) {
    return FRAME_HSYNC;
  }
  return (pins & CRTC_DISPTMG) ? FRAME_DISPLAY : FRAME_NEITHER;
}

static bool frame_begins(const cpc_t *cpc) {
  return cpc->crtc.c0 == 0 && cpc->crtc.c4 == 0 && cpc->crtc.c9 == 0;
}

static void tick_to_the_character_clock(cpc_t *cpc) {
  do {
    cpc_tick(cpc);
  } while (!gate_array_character_clock(&cpc->gate_array));
}

static extent extent_of(const cpc_frame *frame, frame_part part) {
  extent found = {FRAME_MOST_CHARACTERS, -1, FRAME_MOST_LINES, -1};
  for (int line = 0; line < frame->height; line++) {
    for (int character = 0; character < frame->width; character++) {
      if (frame->parts[line][character] == part) {
        if (character < found.first_character) {
          found.first_character = character;
        }
        if (character > found.last_character) {
          found.last_character = character;
        }
        if (line < found.first_line) {
          found.first_line = line;
        }
        found.last_line = line;
      }
    }
  }
  if (found.last_line < 0) {
    refuse("a CPC's frame lacks a part its diagram labels");
  }
  return found;
}

/* The diagram labels each extent with the registers that set it, so each
   must be what those registers ask for. */
static void check_frame(const cpc_frame *frame) {
  const uint8_t *registers = frame->registers;
  int row = registers[9] + 1;
  const extent *display = &frame->display;
  const extent *hsync = &frame->hsync;
  const extent *vsync = &frame->vsync;
  bool agree = frame->width == registers[0] + 1 && display->first_character == 0 &&
               display->last_character + 1 == registers[1] && display->first_line == 0 &&
               display->last_line + 1 == registers[6] * row &&
               frame->height == (registers[4] + 1) * row + registers[5] &&
               hsync->first_character == registers[2] &&
               hsync->last_character + 1 - hsync->first_character == (registers[3] & 0x0F) &&
               vsync->first_line == registers[7] * row &&
               vsync->last_line + 1 - vsync->first_line == registers[3] >> 4;
  if (!agree) {
    refuse("a CPC's frame is not the one its CRTC's registers ask for");
  }
}

/* A 6128's firmware, without the disc interface, left to boot for a second,
   by which time it has long since programmed its frame; then one frame from
   its first character. */
static void measure_cpc_frame(cpc_frame *frame, const char *roms) {
  static uint8_t rom[0x8000];
  static uint8_t ram[0x20000];
  static cpc_t cpc;
  load(roms, "cpc6128.rom", rom, sizeof rom);
  cpc_init(&cpc, ram, sizeof ram, rom, 0);
  cpc_set_upper_rom(&cpc, 0, rom + 0x4000);
  for (uint32_t tick = 0; tick < CPC_CLOCK_HERTZ; tick++) {
    cpc_tick(&cpc);
  }
  int characters = 0;
  do {
    tick_to_the_character_clock(&cpc);
    if (++characters > 2 * FRAME_MOST_CHARACTERS * FRAME_MOST_LINES) {
      refuse("a CPC's CRTC never began a frame");
    }
  } while (!frame_begins(&cpc));
  memcpy(frame->registers, cpc.crtc.registers, sizeof frame->registers);
  int line = 0;
  frame->width = 0;
  do {
    if (cpc.crtc.c0 == 0 && frame->width > 0) {
      line++;
    }
    if (line >= FRAME_MOST_LINES || cpc.crtc.c0 >= FRAME_MOST_CHARACTERS) {
      refuse("a CPC's frame is larger than this diagram holds");
    }
    frame->parts[line][cpc.crtc.c0] = (uint8_t)part_of(cpc.crtc_pins);
    if (line == 0) {
      frame->width = cpc.crtc.c0 + 1;
    }
    tick_to_the_character_clock(&cpc);
  } while (!frame_begins(&cpc));
  frame->height = line + 1;
  frame->display = extent_of(frame, FRAME_DISPLAY);
  frame->hsync = extent_of(frame, FRAME_HSYNC);
  frame->vsync = extent_of(frame, FRAME_VSYNC);
  check_frame(frame);
}

#define FRAME_LEFT 150
#define FRAME_TOP 54
#define FRAME_UNIT 7

static int frame_x(int character) { return FRAME_LEFT + character * FRAME_UNIT; }
static int frame_y(int line) { return FRAME_TOP + line; }

static void draw_cpc_frame(const char *output, const cpc_frame *frame) {
  static const char *const classes[] = {"amber", "blue", "dark", "dark"};
  const uint8_t *registers = frame->registers;
  const extent *display = &frame->display;
  const extent *hsync = &frame->hsync;
  const extent *vsync = &frame->vsync;
  begin_drawing(output, "cpc/frame.svg", frame_x(frame->width) + 150, frame_y(frame->height) + 60);

  /* Lines alike are drawn as one band, and each run of a part across the
     band as one box. */
  for (int top = 0; top < frame->height;) {
    int bottom = top;
    while (bottom < frame->height &&
           memcmp(frame->parts[bottom], frame->parts[top], (size_t)frame->width) == 0) {
      bottom++;
    }
    for (int from = 0; from < frame->width;) {
      int to = from;
      while (to < frame->width && frame->parts[top][to] == frame->parts[top][from]) {
        to++;
      }
      box(classes[frame->parts[top][from]], frame_x(from), frame_y(top), (to - from) * FRAME_UNIT,
          bottom - top);
      from = to;
    }
    top = bottom;
  }

  int displayed = display->last_line + 1 - display->first_line;
  bracket(frame_x(0), frame_x(frame->width), 16);
  words(NULL, "middle", frame_x(frame->width / 2), 11, "R0 = %u: a line of %d characters",
        registers[0], frame->width);
  bracket(frame_x(display->first_character), frame_x(display->last_character + 1), 40);
  words(NULL, "middle", frame_x((display->first_character + display->last_character + 1) / 2), 35,
        "R1 = %u: %d displayed", registers[1],
        display->last_character + 1 - display->first_character);
  int hsync_middle = frame_x((hsync->first_character + hsync->last_character + 1) / 2);
  bracket(frame_x(hsync->first_character), frame_x(hsync->last_character + 1), 40);
  words(NULL, "middle", hsync_middle, 35, "R2 = %u, R3l = %u", registers[2], registers[3] & 0x0F);
  words("on-dark", "middle", hsync_middle, frame_y(displayed / 2), "HSYNC");
  words("on-dark", "middle", hsync_middle, frame_y(displayed / 2) + 15, "%d characters",
        hsync->last_character + 1 - hsync->first_character);

  int left = FRAME_LEFT - 10;
  words(NULL, "end", left, frame_y(displayed / 2) - 8, "R6 = %u, R9 = %u:", registers[6],
        registers[9]);
  words(NULL, "end", left, frame_y(displayed / 2) + 7, "%u rows of %u,", registers[6],
        registers[9] + 1);
  words(NULL, "end", left, frame_y(displayed / 2) + 22, "%d lines displayed", displayed);
  words(NULL, "end", left, frame_y(vsync->first_line) + 4, "R7 = %u, R3h = %u:", registers[7],
        registers[3] >> 4);
  words(NULL, "end", left, frame_y(vsync->first_line) + 19, "VSYNC from line %d,",
        vsync->first_line);
  words(NULL, "end", left, frame_y(vsync->first_line) + 34, "%d lines",
        vsync->last_line + 1 - vsync->first_line);

  int right = frame_x(frame->width) + 10;
  fprintf(drawing, "<path class=\"rule\" d=\"M%d %dH%dV%dH%d\"/>\n", right - 4, frame_y(0), right,
          frame_y(frame->height), right - 4);
  const int marked[] = {0, display->last_line + 1, vsync->first_line, frame->height};
  for (size_t mark = 0; mark < sizeof marked / sizeof marked[0]; mark++) {
    rule(right, frame_y(marked[mark]), right + 4, frame_y(marked[mark]));
    words("quiet", "start", right + 8, frame_y(marked[mark]) + 4, "%d", marked[mark]);
  }
  int middle = frame_y(frame->height / 2);
  words(NULL, "start", right + 8, middle - 23, "R4 = %u, R9 = %u,", registers[4], registers[9]);
  words(NULL, "start", right + 8, middle - 8, "R5 = %u:", registers[5]);
  words(NULL, "start", right + 8, middle + 7, "%u rows of %u,", registers[4] + 1, registers[9] + 1);
  words(NULL, "start", right + 8, middle + 22, "%d lines", frame->height);

  int axis = frame_y(frame->height) + 6;
  rule(frame_x(0), axis, frame_x(frame->width), axis);
  for (int character = 0; character <= frame->width; character += 8) {
    rule(frame_x(character), axis, frame_x(character), axis + 4);
    words("quiet", "middle", frame_x(character), axis + 18, "%d", character);
  }
  words("quiet", "end", left, axis + 4, "C0");

  static const char *const key_classes[] = {"blue", "amber", "dark"};
  static const char *const key_names[] = {"displayed", "neither displayed nor in a sync",
                                          "HSYNC or VSYNC"};
  key(frame_x(0), axis + 44, 225, 3, key_classes, key_names);
  end_drawing();
}

/* Instructions on a CPC against the same instructions on a Z80 alone: the
   Gate Array's WAIT holds each memory and I/O access until the fourth cycle
   of a microsecond. */

#define BUS_LONGEST 256

typedef struct {
  uint64_t signals[BUS_LONGEST];
  uint16_t address[BUS_LONGEST];
  bool microsecond_ends[BUS_LONGEST];
  bool held[BUS_LONGEST];
  int length;
} bus_trace;

/* LD BC,&FFFF and four NOPs to settle into the Gate Array's rhythm; then
   the instructions drawn; then a NOP, whose fetch closes the last. &FFFF is
   a port no CPC device answers. */
static const uint8_t timed_program[] = {0x01, 0xFF, 0xFF, 0x00, 0x00, 0x00, 0x00,
                                        0x00, 0x23, 0x7E, 0xC5, 0xED, 0x79, 0x00};
static const struct {
  uint16_t address;
  const char *name;
} timed[] = {{7, "NOP"},      {8, "INC HL"},     {9, "LD A,(HL)"},
             {10, "PUSH BC"}, {11, "OUT (C),A"}, {13, "the closing NOP"}};
#define TIMED_COUNT ((int)(sizeof timed / sizeof timed[0]) - 1)

typedef struct {
  bus_trace trace;
  int first;                      /* the first drawn instruction's M1 rises */
  int read_ends[TIMED_COUNT + 1]; /* the tick after each opcode's read */
} timed_run;

typedef struct {
  timed_run alone;
  timed_run cpc;
} timed_runs;

static const uint64_t bus_signals = Z80_M1 | Z80_MREQ | Z80_IORQ | Z80_RD | Z80_WR | Z80_RFSH;

static bool m1_rises(const bus_trace *trace, int at) {
  return (trace->signals[at] & Z80_M1) && (at == 0 || !(trace->signals[at - 1] & Z80_M1));
}

static int rise_at(const bus_trace *trace, uint16_t address) {
  for (int at = 0; at < trace->length; at++) {
    if (m1_rises(trace, at) && trace->address[at] == address) {
      return at;
    }
  }
  return -1;
}

static int read_end_at(const bus_trace *trace, uint16_t address) {
  int at = rise_at(trace, address);
  if (at < 0) {
    refuse("a timed instruction was never fetched");
  }
  while (at < trace->length && (trace->signals[at] & Z80_M1)) {
    at++;
  }
  return at;
}

/* A trace runs until the closing NOP's opcode has been read. */
static bool trace_complete(const bus_trace *trace) {
  return rise_at(trace, timed[TIMED_COUNT].address) >= 0 &&
         !(trace->signals[trace->length - 1] & Z80_M1);
}

static void note_tick(bus_trace *trace, uint64_t pins, bool microsecond_ends) {
  if (trace->length == BUS_LONGEST) {
    refuse("the timed instructions ran longer than their trace holds");
  }
  trace->signals[trace->length] = pins & bus_signals;
  trace->address[trace->length] = z80_address(pins);
  trace->microsecond_ends[trace->length] = microsecond_ends;
  trace->length++;
}

static void trace_z80_alone(bus_trace *trace) {
  static uint8_t memory[0x10000];
  memcpy(memory, timed_program, sizeof timed_program);
  z80_t cpu;
  z80_init(&cpu);
  uint64_t pins = 0;
  while (!trace_complete(trace)) {
    pins = z80_tick(&cpu, pins);
    if ((pins & (Z80_MREQ | Z80_RD)) == (Z80_MREQ | Z80_RD)) {
      pins = z80_set_data(pins, memory[z80_address(pins)]);
    } else if ((pins & (Z80_MREQ | Z80_WR)) == (Z80_MREQ | Z80_WR)) {
      memory[z80_address(pins)] = z80_data(pins);
    }
    note_tick(trace, pins, false);
  }
}

static void trace_cpc(bus_trace *trace) {
  static uint8_t rom[0x4000];
  static uint8_t ram[0x10000];
  static cpc_t cpc;
  memcpy(rom, timed_program, sizeof timed_program);
  cpc_init(&cpc, ram, sizeof ram, rom, 0);
  while (!trace_complete(trace)) {
    uint64_t pins = cpc_tick(&cpc);
    note_tick(trace, pins, gate_array_character_clock(&cpc.gate_array));
  }
}

/* The CPC's trace must be the Z80's run for run, a run being ticks of the
   same signals on the same address, with only the runs of a request longer:
   z80_tick repeats a request's tick while WAIT is asserted, so a run's extra
   ticks are the ones WAIT held. */
static void find_held_ticks(bus_trace *cpc, const bus_trace *alone) {
  int at_cpc = 0;
  int at_alone = 0;
  while (at_cpc < cpc->length && at_alone < alone->length) {
    uint64_t signals = cpc->signals[at_cpc];
    if (alone->signals[at_alone] != signals || alone->address[at_alone] != cpc->address[at_cpc]) {
      refuse("a CPC ran the timed instructions through other cycles than a Z80 alone");
    }
    int cpc_end = at_cpc;
    while (cpc_end < cpc->length && cpc->signals[cpc_end] == signals) {
      cpc_end++;
    }
    int alone_end = at_alone;
    while (alone_end < alone->length && alone->signals[alone_end] == signals) {
      alone_end++;
    }
    int extra = (cpc_end - at_cpc) - (alone_end - at_alone);
    if (extra < 0 || (extra > 0 && !(signals & (Z80_MREQ | Z80_IORQ)))) {
      refuse("a CPC stretched a run of ticks no request was in");
    }
    for (int at = cpc_end - extra; at < cpc_end; at++) {
      cpc->held[at] = true;
    }
    at_cpc = cpc_end;
    at_alone = alone_end;
  }
  if (at_cpc != cpc->length || at_alone != alone->length) {
    refuse("a CPC and a Z80 alone ran the timed instructions to different ends");
  }
}

static void find_read_ends(timed_run *run) {
  run->first = rise_at(&run->trace, timed[0].address);
  for (int instruction = 0; instruction <= TIMED_COUNT; instruction++) {
    run->read_ends[instruction] = read_end_at(&run->trace, timed[instruction].address);
  }
}

static void measure_timing(timed_runs *timing) {
  trace_z80_alone(&timing->alone.trace);
  trace_cpc(&timing->cpc.trace);
  find_held_ticks(&timing->cpc.trace, &timing->alone.trace);
  find_read_ends(&timing->alone);
  find_read_ends(&timing->cpc);
  const bus_trace *cpc = &timing->cpc.trace;
  for (int at = timing->cpc.first + 1; at < cpc->length; at++) {
    bool read_ends = (cpc->signals[at - 1] & Z80_M1) && !(cpc->signals[at] & Z80_M1);
    if (read_ends && !cpc->microsecond_ends[at - 1]) {
      refuse("an opcode's read on a CPC ended inside a microsecond");
    }
  }
}

/* The microseconds that end on the ticks from `from` up to `to`. */
static int microseconds_between(const bus_trace *trace, int from, int to) {
  int count = 0;
  for (int at = from; at < to; at++) {
    count += trace->microsecond_ends[at];
  }
  return count;
}

#define BUS_LEFT 112
#define BUS_UNIT 11

/* Both rows are drawn from their first instruction's read end, the lead
   before it the longer of the two. */
static int bus_lead(const timed_runs *timing) {
  int alone = timing->alone.read_ends[0] - timing->alone.first;
  int cpc = timing->cpc.read_ends[0] - timing->cpc.first;
  return alone > cpc ? alone : cpc;
}

static int bus_x(const timed_runs *timing, const timed_run *run, int at) {
  return BUS_LEFT + (bus_lead(timing) + at - run->read_ends[0]) * BUS_UNIT;
}

static void draw_bus_row(const timed_runs *timing, const timed_run *run, int row,
                         bool microseconds) {
  const bus_trace *trace = &run->trace;
  for (int instruction = 0; instruction < TIMED_COUNT; instruction++) {
    int from = bus_x(timing, run, run->read_ends[instruction]);
    int to = bus_x(timing, run, run->read_ends[instruction + 1]);
    int ticks = run->read_ends[instruction + 1] - run->read_ends[instruction];
    bracket(from + 1, to - 1, row - 12);
    int y = row - 18 - (instruction % 2) * 13;
    if (microseconds) {
      words(NULL, "middle", (from + to) / 2, y, "%s %dµs", timed[instruction].name,
            microseconds_between(trace, run->read_ends[instruction],
                                 run->read_ends[instruction + 1]));
    } else {
      words(NULL, "middle", (from + to) / 2, y, "%s %d", timed[instruction].name, ticks);
    }
  }
  int last = run->read_ends[TIMED_COUNT];
  for (int at = run->first; at < last; at++) {
    const char *class = trace->held[at]                      ? "red"
                        : (trace->signals[at] & Z80_M1) != 0 ? "blue"
                                                             : "empty";
    box(class, bus_x(timing, run, at) + 1, row, BUS_UNIT - 2, 20);
  }
  int origin = run->read_ends[0];
  for (int at = run->first; at <= last; at++) {
    int x = bus_x(timing, run, at);
    if (microseconds && at > 0 && trace->microsecond_ends[at - 1]) {
      rule(x, row - 3, x, row + 25);
      if (at >= origin) {
        words("quiet", "middle", x, row + 38, "%d", microseconds_between(trace, origin, at));
      }
    }
    if (!microseconds && at >= origin && (at - origin) % 4 == 0) {
      rule(x, row + 23, x, row + 27);
      words("quiet", "middle", x, row + 38, "%d", at - origin);
    }
  }
  words("quiet", "end", BUS_LEFT - 8, row + 38, microseconds ? "µs" : "T-states");
}

static void draw_timing(const char *output, const timed_runs *timing) {
  begin_drawing(output, "cpc/microseconds.svg",
                bus_x(timing, &timing->cpc, timing->cpc.read_ends[TIMED_COUNT]) + 16, 266);
  words(NULL, "start", 0, 14, "On a CPC");
  draw_bus_row(timing, &timing->cpc, 60, true);
  words(NULL, "start", 0, 122, "On a Z80 alone");
  draw_bus_row(timing, &timing->alone, 168, false);
  words("quiet", "start", BUS_LEFT, 232,
        "Each instruction runs from the end of its opcode's read to the end of the next one's.");
  static const char *const classes[] = {"blue", "empty", "red"};
  static const char *const names[] = {"opcode fetch, while M1 is low", "other T-states",
                                      "held by WAIT"};
  key(BUS_LEFT, 256, 225, 3, classes, names);
  end_drawing();
}

/* The pulses a .tap block is played as: the end of its pilot, its two syncs
   and its first two bytes, as the reader hands them to a 48K. */

#define TAPE_MOST_PULSES 16384
#define TAPE_SHOWN_PILOT 6
#define TAPE_SHOWN_BYTES 2

/* A header for a block of code: flag 0x00, type 3, a name of ten spaces,
   then its length, start and an unused word, and the check of them all. */
static uint8_t tape_image[2 + 19] = {19,  0,   0x00, 0x03, ' ',  ' ',  ' ',  ' ',  ' ',  ' ', ' ',
                                     ' ', ' ', ' ',  0x00, 0x40, 0x00, 0x40, 0x00, 0x80, 0x00};
static const char *const tape_byte_names[TAPE_SHOWN_BYTES] = {"flag", "type"};

#define TAPE_SYNCS TAPE_SHOWN_PILOT
#define TAPE_BITS (TAPE_SHOWN_PILOT + 2)
#define TAPE_SHOWN (TAPE_BITS + 16 * TAPE_SHOWN_BYTES)

typedef struct {
  uint32_t clock_hertz;
  uint32_t pilot_pulses;
  bool level_before; /* of the pilot pulse before the first shown */
  tape_pulse_t shown[TAPE_SHOWN];
  uint32_t zero_ticks;
  uint32_t one_ticks;
  uint8_t bytes[TAPE_SHOWN_BYTES];
} tape_block;

/* Past the silence the tape leads in with, the pilot is the first run of
   pulses alike. The bits after the syncs are decoded as the ROM reads them,
   a pair of pulses alike for each, the longer a 1, the first bit a byte's
   highest, and must give back the bytes the image holds. */
static void measure_tape(tape_block *block) {
  uint8_t check = 0;
  for (size_t at = 2; at + 1 < sizeof tape_image; at++) {
    check ^= tape_image[at];
  }
  tape_image[sizeof tape_image - 1] = check;
  static tzx_t tzx;
  const char *problem = NULL;
  block->clock_hertz = SPECTRUM_48K_CLOCK_HERTZ;
  tzx_machine machine = {TZX_SPECTRUM, block->clock_hertz, NULL, NULL};
  if (!tzx_open(&tzx, tape_image, sizeof tape_image, machine, &problem)) {
    refuse(problem);
  }
  static tape_pulse_t pulses[TAPE_MOST_PULSES];
  uint32_t count = 0;
  while (count < TAPE_MOST_PULSES && tzx_next_pulse(&tzx, &pulses[count])) {
    count++;
  }
  uint32_t pilot = 0;
  while (pilot + 1 < count && pulses[pilot].ticks != pulses[pilot + 1].ticks) {
    pilot++;
  }
  uint32_t syncs = pilot;
  while (syncs < count && pulses[syncs].ticks == pulses[pilot].ticks) {
    syncs++;
  }
  block->pilot_pulses = syncs - pilot;
  if (block->pilot_pulses < TAPE_SHOWN_PILOT || syncs <= TAPE_SHOWN_PILOT ||
      syncs - TAPE_SHOWN_PILOT + TAPE_SHOWN > count) {
    refuse("a .tap block was played without a pilot, syncs or its bytes");
  }
  memcpy(block->shown, &pulses[syncs - TAPE_SHOWN_PILOT], sizeof block->shown);
  block->level_before = pulses[syncs - TAPE_SHOWN_PILOT - 1].level;

  block->zero_ticks = UINT32_MAX;
  block->one_ticks = 0;
  for (int bit = TAPE_BITS; bit < TAPE_SHOWN; bit += 2) {
    uint32_t ticks = block->shown[bit].ticks;
    if (block->shown[bit + 1].ticks != ticks) {
      refuse("a bit on the tape is two pulses of different lengths");
    }
    block->zero_ticks = ticks < block->zero_ticks ? ticks : block->zero_ticks;
    block->one_ticks = ticks > block->one_ticks ? ticks : block->one_ticks;
  }
  memset(block->bytes, 0, sizeof block->bytes);
  for (int bit = 0; bit < 8 * TAPE_SHOWN_BYTES; bit++) {
    uint32_t ticks = block->shown[TAPE_BITS + 2 * bit].ticks;
    if (ticks != block->zero_ticks && ticks != block->one_ticks) {
      refuse("the bits on the tape come in more than two lengths");
    }
    block->bytes[bit / 8] |= (uint8_t)((ticks == block->one_ticks) << (7 - bit % 8));
  }
  if (block->zero_ticks == block->one_ticks ||
      memcmp(block->bytes, &tape_image[2], TAPE_SHOWN_BYTES) != 0) {
    refuse("the bits on the tape do not read back as the block's bytes");
  }
}

static void draw_tape(const char *output, const tape_block *block) {
  const int left = 28;
  const int width = 680;
  const int high = 46;
  const int low = 76;
  uint64_t shown = 0;
  for (int at = 0; at < TAPE_SHOWN; at++) {
    shown += block->shown[at].ticks;
  }
  int marks[TAPE_SHOWN + 1];
  uint64_t elapsed = 0;
  for (int at = 0; at <= TAPE_SHOWN; at++) {
    marks[at] = left + (int)(elapsed * (uint64_t)width / shown);
    if (at < TAPE_SHOWN) {
      elapsed += block->shown[at].ticks;
    }
  }

  begin_drawing(output, "spectrum/pulses.svg", left + width + 12, 140);
  /* A stub of the pilot pulse before the first shown, at its own level. */
  fprintf(drawing, "<path class=\"trace\" d=\"M%d %dH%d", left - 16,
          block->level_before ? high : low, left);
  for (int at = 0; at < TAPE_SHOWN; at++) {
    fprintf(drawing, "V%dH%d", block->shown[at].level ? high : low, marks[at + 1]);
  }
  fprintf(drawing, "\"/>\n");
  elision(left - 8, high - 4, low - high + 8);

  bracket(marks[0] + 1, marks[TAPE_SYNCS] - 1, 26);
  bracket(marks[TAPE_SYNCS] + 1, marks[TAPE_BITS] - 1, 26);
  words(NULL, "middle", (marks[0] + marks[TAPE_SYNCS]) / 2, 20, "pilot: %u pulses of %u",
        block->pilot_pulses, block->shown[0].ticks);
  words(NULL, "middle", (marks[TAPE_SYNCS] + marks[TAPE_BITS]) / 2, 20, "syncs");
  words("quiet", "middle", (marks[TAPE_SYNCS] + marks[TAPE_BITS]) / 2, 114, "%u, %u",
        block->shown[TAPE_SYNCS].ticks, block->shown[TAPE_SYNCS + 1].ticks);
  for (int byte = 0; byte < TAPE_SHOWN_BYTES; byte++) {
    char binary[9];
    for (int bit = 0; bit < 8; bit++) {
      binary[bit] = (block->bytes[byte] >> (7 - bit)) & 1 ? '1' : '0';
    }
    binary[8] = '\0';
    int from = TAPE_BITS + 16 * byte;
    bracket(marks[from] + 1, marks[from + 16] - 1, 26);
    words(NULL, "middle", (marks[from] + marks[from + 16]) / 2, 20, "%s 0x%02X (%s)",
          tape_byte_names[byte], block->bytes[byte], binary);
    for (int bit = 0; bit < 8; bit++) {
      words("quiet", "middle", (marks[from + 2 * bit] + marks[from + 2 * bit + 2]) / 2, 94, "%c",
            binary[bit]);
    }
  }
  words("quiet", "middle", (marks[TAPE_BITS] + marks[TAPE_SHOWN]) / 2, 114,
        "a 0 bit is two pulses of %u, a 1 two of %u", block->zero_ticks, block->one_ticks);
  words("quiet", "start", left, 134, "Drawn to scale; pulse lengths in T-states at %gMHz",
        block->clock_hertz / 1e6);
  end_drawing();
}

/* A track formatted with nine sectors numbered from &C1 and a format gap of
   &52, as AMSDOS's table of formats gives its data format (its ROM at &C5CA),
   and sectors of 512 bytes filled with &E5, as its parameter block at &CA43
   has them; then read back byte by byte, each field's check computed. */

#define TRACK_SECTORS 9
#define TRACK_SIZE_CODE 2
#define TRACK_FIRST_SECTOR 0xC1
#define TRACK_GAP 0x52
#define TRACK_FILLER 0xE5
#define TRACK_MOST_FIELDS 128

typedef enum { FIELD_GAP, FIELD_SYNC, FIELD_MARK, FIELD_IDENTITY, FIELD_CHECK, FIELD_DATA } field;

typedef struct {
  field kind;
  uint32_t from;
  uint32_t length;
} field_run;

typedef struct {
  const floppy_t *floppy;
  uint32_t length;
  field_run runs[TRACK_MOST_FIELDS];
  int count;
  uint32_t at;
  int sector_begins[FLOPPY_MAX_SECTORS]; /* the run of each sector's sync */
  int data_runs[FLOPPY_MAX_SECTORS];
  field_run last_gap;                  /* from the last sector's data to the index */
  uint8_t numbers[FLOPPY_MAX_SECTORS]; /* R, as the identity field holds it */
  uint8_t sectors;
} track_reading;

static uint8_t byte_at(const track_reading *reading, uint32_t position) {
  return floppy_byte(reading->floppy, 0, 0, position, 0);
}

static void take(track_reading *reading, field kind, uint32_t length) {
  if (reading->count == TRACK_MOST_FIELDS) {
    refuse("a formatted track has more fields than its diagram holds");
  }
  reading->runs[reading->count++] = (field_run){kind, reading->at, length};
  reading->at += length;
}

/* A gap or a sync is as long as its byte repeats. */
static void take_run(track_reading *reading, field kind, uint8_t byte) {
  uint32_t to = reading->at;
  while (to < reading->length && byte_at(reading, to) == byte) {
    to++;
  }
  take(reading, kind, to - reading->at);
}

static void take_mark(track_reading *reading, uint8_t sync, uint8_t mark) {
  for (uint32_t at = 0; at < FLOPPY_MARK_BYTES; at++) {
    if (byte_at(reading, reading->at + at) != (at + 1 < FLOPPY_MARK_BYTES ? sync : mark)) {
      refuse("a formatted track holds something else where a mark should be");
    }
  }
  take(reading, FIELD_MARK, FLOPPY_MARK_BYTES);
}

/* A field and its check, from its mark: the check run through them all
   leaves zero when the field is sound. */
static void take_checked_field(track_reading *reading, field kind, uint32_t length) {
  uint16_t crc = FLOPPY_CRC_INITIAL;
  uint32_t mark = reading->at - FLOPPY_MARK_BYTES;
  for (uint32_t at = mark; at < reading->at + length + FLOPPY_CHECK_BYTES; at++) {
    crc = floppy_crc(crc, byte_at(reading, at));
  }
  if (crc != 0) {
    refuse("a formatted field fails its check");
  }
  take(reading, kind, length);
  take(reading, FIELD_CHECK, FLOPPY_CHECK_BYTES);
}

static void read_track(track_reading *reading) {
  reading->length = floppy_track_length(reading->floppy, 0, 0);
  take_run(reading, FIELD_GAP, FLOPPY_GAP_BYTE);
  take_run(reading, FIELD_SYNC, 0x00);
  take_mark(reading, 0xC2, 0xFC);
  take_run(reading, FIELD_GAP, FLOPPY_GAP_BYTE);
  reading->sectors = floppy_sector_count(reading->floppy, 0, 0);
  for (uint8_t index = 0; index < reading->sectors; index++) {
    const floppy_sector_t *sector = floppy_sector(reading->floppy, 0, 0, index);
    if (sector->position != reading->at) {
      refuse("a sector lies elsewhere than the bytes before it say");
    }
    reading->sector_begins[index] = reading->count;
    take_run(reading, FIELD_SYNC, 0x00);
    take_mark(reading, 0xA1, 0xFE);
    reading->numbers[index] = byte_at(reading, reading->at + 2);
    take_checked_field(reading, FIELD_IDENTITY, FLOPPY_IDENTITY_BYTES);
    take_run(reading, FIELD_GAP, FLOPPY_GAP_BYTE);
    take_run(reading, FIELD_SYNC, 0x00);
    take_mark(reading, 0xA1, FLOPPY_DATA_MARK);
    for (uint32_t at = 0; at < sector->extent; at++) {
      if (byte_at(reading, reading->at + at) != TRACK_FILLER) {
        refuse("a formatted sector holds something other than its filler");
      }
    }
    reading->data_runs[index] = reading->count;
    take_checked_field(reading, FIELD_DATA, sector->extent);
    take_run(reading, FIELD_GAP, FLOPPY_GAP_BYTE);
  }
  if (reading->at != reading->length || reading->sectors < 2) {
    refuse("a formatted track's fields do not add up to its revolution");
  }
  reading->last_gap = reading->runs[reading->count - 1];
}

static void measure_track(track_reading *reading) {
  static floppy_t floppy;
  static uint8_t image[TRACK_SECTORS * (128 << TRACK_SIZE_CODE)];
  floppy_init(&floppy);
  floppy_mount(&floppy, image, 0);
  floppy_give_room(&floppy, sizeof image);
  uint8_t identities[TRACK_SECTORS][FLOPPY_IDENTITY_BYTES];
  for (int sector = 0; sector < TRACK_SECTORS; sector++) {
    identities[sector][0] = 0;
    identities[sector][1] = 0;
    identities[sector][2] = (uint8_t)(TRACK_FIRST_SECTOR + sector);
    identities[sector][3] = TRACK_SIZE_CODE;
  }
  if (!floppy_format_track(&floppy, 0, 0, (const uint8_t (*)[FLOPPY_IDENTITY_BYTES])identities,
                           TRACK_SECTORS, TRACK_SIZE_CODE, TRACK_GAP, TRACK_FILLER)) {
    refuse("a track would not format");
  }
  reading->floppy = &floppy;
  read_track(reading);
}

static const char *const field_classes[] = {"grey", "amber", "dark", "dark", "dark", "blue"};

#define TRACK_LEFT 16
#define TRACK_WIDTH 690
#define SECTOR_UNIT 6
#define SECTOR_SHORTENED 32 /* runs longer than this are drawn shortened */
#define SECTOR_ELIDED 60

static int track_x(const track_reading *reading, uint32_t at) {
  return TRACK_LEFT + (int)((uint64_t)at * TRACK_WIDTH / reading->length);
}

static uint32_t run_end(const field_run *run) { return run->from + run->length; }

static void draw_track(const char *output, const track_reading *reading) {
  const field_run *runs = reading->runs;
  begin_drawing(output, "cpc/track.svg", TRACK_LEFT + TRACK_WIDTH + 12, 254);
  words(NULL, "start", TRACK_LEFT, 14, "A turn of the disc from the index, %u bytes, to scale",
        reading->length);

  /* The whole track is drawn in bytes and scaled, so that sectors alike
     look alike whatever pixels their fields fall on. */
  int strip = 74;
  fprintf(drawing, "<g transform=\"translate(%d %d) scale(%.6f 1)\">\n", TRACK_LEFT, strip,
          (double)TRACK_WIDTH / reading->length);
  for (int run = 0; run < reading->count; run++) {
    box(field_classes[runs[run].kind], (int)runs[run].from, 0, (int)runs[run].length, 22);
  }
  fprintf(drawing, "</g>\n");
  for (uint8_t index = 0; index < reading->sectors; index++) {
    const field_run *data = &runs[reading->data_runs[index]];
    words(NULL, "middle", (track_x(reading, data->from) + track_x(reading, run_end(data))) / 2,
          strip + 15, "&%02X", reading->numbers[index]);
  }
  uint32_t first_sector = runs[reading->sector_begins[0]].from;
  uint32_t first_check_end = run_end(&runs[reading->data_runs[0] + 1]);
  const field_run *last_gap = &reading->last_gap;
  bracket(track_x(reading, 0), track_x(reading, first_sector) - 1, strip - 36);
  words(NULL, "start", track_x(reading, 0), strip - 42, "preamble %u", first_sector);
  bracket(track_x(reading, first_sector) + 1, track_x(reading, first_check_end) - 1, strip - 12);
  words(NULL, "middle", (track_x(reading, first_sector) + track_x(reading, first_check_end)) / 2,
        strip - 18, "a sector, %u", first_check_end - first_sector);
  bracket(track_x(reading, last_gap->from) + 1, track_x(reading, reading->length), strip - 12);
  words(NULL, "end", track_x(reading, reading->length), strip - 18, "gap to the index, %u",
        last_gap->length);
  rule(track_x(reading, 0), strip + 28, track_x(reading, reading->length), strip + 28);
  for (uint32_t at = 0; at <= reading->length; at += 1000) {
    rule(track_x(reading, at), strip + 28, track_x(reading, at), strip + 32);
    words("quiet", "middle", track_x(reading, at), strip + 45, "%u", at);
  }

  static const char *const above[] = {"gap", "sync", NULL, "C H R N", NULL, "data"};
  words(NULL, "start", TRACK_LEFT, 156,
        "Sector &%02X byte by byte, runs of more than %d bytes shortened", reading->numbers[0],
        SECTOR_SHORTENED);
  int zoom = 192;
  int x = TRACK_LEFT;
  bool data_seen = false;
  for (int run = reading->sector_begins[0]; run < reading->sector_begins[1]; run++) {
    const field_run *field = &runs[run];
    bool shortened = field->length > SECTOR_SHORTENED;
    int width = shortened ? SECTOR_ELIDED : (int)field->length * SECTOR_UNIT;
    box(field_classes[field->kind], x, zoom, width - 1, 22);
    if (shortened) {
      elision(x + width / 2, zoom - 4, 30);
    }
    int middle = x + width / 2;
    if (field->kind == FIELD_IDENTITY) {
      words(NULL, "middle", middle, zoom - 8, "%s", above[field->kind]);
    } else if (above[field->kind] != NULL) {
      words(NULL, "middle", middle, zoom - 8, "%s %u", above[field->kind], field->length);
    }
    if (field->kind == FIELD_MARK) {
      words(NULL, "middle", middle, zoom + 36, "%s", data_seen ? "data mark" : "identity mark");
      data_seen = true;
    }
    if (field->kind == FIELD_CHECK) {
      words(NULL, "middle", middle, zoom + 52, "check");
    }
    x += width;
  }
  end_drawing();
}

int main(int argc, char **argv) {
  if (argc != 3) {
    fprintf(stderr, "usage: diagrams ROMS OUTPUT\n");
    return 2;
  }
  const char *roms = argv[1];
  const char *output = argv[2];

  static spectrum_line lines[2];
  static cpc_frame frame;
  static timed_runs timing;
  static tape_block block;
  static track_reading reading;
  measure_spectrum_line(&lines[0], "48K", ULA_5C_6C_EARLY);
  measure_spectrum_line(&lines[1], "+2", ULA_7K010_LATE);
  measure_cpc_frame(&frame, roms);
  measure_timing(&timing);
  measure_tape(&block);
  measure_track(&reading);

  draw_spectrum_lines(output, lines);
  draw_cpc_frame(output, &frame);
  draw_timing(output, &timing);
  draw_tape(output, &block);
  draw_track(output, &reading);
  return 0;
}
