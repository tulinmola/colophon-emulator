/*
 * main.c — the emulator's command line.
 *
 * The core allocates nothing and does no I/O; this side does both, so that
 * a WASM host can hand the same core its own buffers and never inherit a
 * FILE pointer. Everything here is deterministic: a run is a machine, a ROM
 * and a number of frames, and the same three produce the same bytes.
 */
#include <ctype.h>
#include <stdbool.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "cpc.h"
#include "cpc_snapshot.h"
#include "dsk.h"
#include "png.h"
#include "resampler.h"
#include "spectrum.h"
#include "spectrum_snapshot.h"
#include "tape.h"
#include "tzx.h"
#include "wav.h"

/* The 6128's boot screen stops changing at frame 42, measured by counting
   the text's pixels frame by frame; the other two settle sooner. Twice that
   costs a fraction of a second and leaves room for a machine that dawdles.
   Wait states moved this only from 39: the firmware's boot waits on the
   300Hz ticker far more than it computes, so a processor a quarter slower
   barely shows. */
#define CPC_DEFAULT_FRAMES 78

/* A 48K shows its copyright message by frame 50 and its cursor by 65, but
   does not take a keystroke until 85 — measured by typing PRINT 2+2 one
   frame later each time and reading the answer back off the screen. Before
   that the first key is dropped and the rest arrive as nonsense. This is
   half again as long, which leaves room and still costs under three seconds
   of the machine's own time. */
#define SPECTRUM_48K_DEFAULT_FRAMES 128

/* A +2 tests its eight banks and shows its menu by frame 62, and takes a
   key held from frame 59, still down when the menu begins reading — the
   frame at which cursor down and ENTER, typed one frame later each time,
   first reach 128 BASIC. Before that the cursor is dropped and the ENTER
   chooses the Tape Loader. Half again, as on the 48K. */
#define SPECTRUM_PLUS2_DEFAULT_FRAMES 89

/* The window a machine's raster is cropped to: the picture with a border
   around it, and the frame flyback left out. On a CPC the display sits at
   samples 272-911 of 1024 and lines 70-269 of 312, so this is 64 samples of
   border either side and a little over 30 lines above and below. */
#define CPC_CROP_LEFT 208
#define CPC_CROP_TOP 34
#define CPC_CROP_WIDTH 768
#define CPC_CROP_HEIGHT 272

/* A 48K's picture sits at samples 116-371 of 448 and, once the frame sync
   has taken its four lines, at raster lines 60-251 of 312; a +2's at
   samples 130-385 of 456 and lines 59-250 of 311. Each window is 352
   samples across — on a 48K the whole of its border, 22 T-states to the
   left and 26 to the right, and on a +2 its 24 to the left and 24 of its 27
   to the right — and takes enough lines above and below to leave it four
   across for three down. */
#define SPECTRUM_48K_CROP_LEFT 72
#define SPECTRUM_48K_CROP_TOP 24
#define SPECTRUM_PLUS2_CROP_LEFT 82
#define SPECTRUM_PLUS2_CROP_TOP 23
#define SPECTRUM_CROP_WIDTH 352
#define SPECTRUM_CROP_HEIGHT 264

typedef enum {
  MACHINE_CPC,
  MACHINE_SPECTRUM,
} machine_kind;

typedef struct {
  machine_kind kind;
  const char *name;
  /* Its firmware, as the images are fetched: one, or a +2's two, which lie
     one after the other in its ROM. */
  const char *rom_files[2];
  uint32_t ram_size;
  spectrum_model spectrum_model; /* a Spectrum's */
  bool disc_interface;           /* built in; a 464 gets one plugged in with a disc */
  const char *description;

  /* The raster this machine's monitor paints, the window a picture is cut
     from it, and what one sample of it is worth on the cable. A host cannot
     ask the core any of this: the core hands over colour codes and leaves
     the reading of them to whoever plugged the monitor in. */
  uint32_t raster_width;
  uint32_t raster_height;
  uint32_t crop_left;
  uint32_t crop_top;
  uint32_t crop_width;
  uint32_t crop_height;
  uint32_t (*sample_rgb)(uint8_t sample);
  /* Frames to run before typing. Measured per machine: a keystroke sent
     before the firmware is reading the keyboard is not queued, it is lost,
     and what follows it lands in the wrong order. */
  long default_frames;
  /* A CPC's raster is sixteen samples to the microsecond and 312 lines, so
     its picture is far wider than it is tall until every line is drawn
     twice. A Spectrum's is already near enough square. */
  bool double_lines;
} machine_t;

/* The picture each machine paints, named by field so that adding one to the
   struct cannot silently shift another out of place. */
#define CPC_RASTER                                                                                 \
  .raster_width = CPC_FRAMEBUFFER_WIDTH, .raster_height = CPC_FRAMEBUFFER_HEIGHT,                  \
  .crop_left = CPC_CROP_LEFT, .crop_top = CPC_CROP_TOP, .crop_width = CPC_CROP_WIDTH,              \
  .crop_height = CPC_CROP_HEIGHT, .sample_rgb = gate_array_rgb,                                    \
  .default_frames = CPC_DEFAULT_FRAMES, .double_lines = true
#define SPECTRUM_48K_RASTER                                                                        \
  .raster_width = SPECTRUM_48K_RASTER_WIDTH, .raster_height = SPECTRUM_48K_RASTER_HEIGHT,          \
  .crop_left = SPECTRUM_48K_CROP_LEFT, .crop_top = SPECTRUM_48K_CROP_TOP,                          \
  .crop_width = SPECTRUM_CROP_WIDTH, .crop_height = SPECTRUM_CROP_HEIGHT, .sample_rgb = ula_rgb,   \
  .default_frames = SPECTRUM_48K_DEFAULT_FRAMES, .double_lines = false
#define SPECTRUM_PLUS2_RASTER                                                                      \
  .raster_width = SPECTRUM_PLUS2_RASTER_WIDTH, .raster_height = SPECTRUM_PLUS2_RASTER_HEIGHT,      \
  .crop_left = SPECTRUM_PLUS2_CROP_LEFT, .crop_top = SPECTRUM_PLUS2_CROP_TOP,                      \
  .crop_width = SPECTRUM_CROP_WIDTH, .crop_height = SPECTRUM_CROP_HEIGHT, .sample_rgb = ula_rgb,   \
  .default_frames = SPECTRUM_PLUS2_DEFAULT_FRAMES, .double_lines = false

/* One machine per name the --machine option accepts. A name earns its place
   here the day the machine behind it boots to its prompt, not before. */
static const machine_t machines[] = {
    {.kind = MACHINE_CPC,
     .name = "cpc6128",
     .rom_files = {"cpc6128.rom"},
     .ram_size = 0x20000,
     .disc_interface = true,
     .description = "Amstrad CPC 6128, 128K, BASIC 1.1",
     CPC_RASTER},
    {.kind = MACHINE_CPC,
     .name = "cpc664",
     .rom_files = {"cpc664.rom"},
     .ram_size = 0x10000,
     .disc_interface = true,
     .description = "Amstrad CPC 664, 64K, BASIC 1.1",
     CPC_RASTER},
    {.kind = MACHINE_CPC,
     .name = "cpc464",
     .rom_files = {"cpc464.rom"},
     .ram_size = 0x10000,
     .disc_interface = false,
     .description = "Amstrad CPC 464, 64K, BASIC 1.0",
     CPC_RASTER},
    {.kind = MACHINE_SPECTRUM,
     .name = "spectrum48",
     .rom_files = {"spectrum48.rom"},
     .ram_size = SPECTRUM_RAM_48K,
     .spectrum_model = SPECTRUM_48K,
     .disc_interface = false,
     .description = "Sinclair ZX Spectrum 48K",
     SPECTRUM_48K_RASTER},
    /* The description carries Sinclair's name, though Amstrad made the
       machine. The introduction of the manual that Amstrad published for it
       is headed "Sinclair ZX Spectrum +2" over "128K Home Computer" (printed
       page 1 of https://archive.org/details/sinclair-zx-spectrum-plus-2-manual;
       its imprint, printed page 2, reads "Typeset and published by Amstrad").
       Sinclair User's preview of October 1986
       (https://oldwww.nvg.ntnu.no/sinclair/computers/zxspectrum/spec_su1086.htm)
       found "the only physical evidence that this is a machine manufactured
       by Amstrad (the Sinclair label is the only one used on the outside)" on
       the machine's ROM chip, "which has the Amstrad name stamped on to it".
       "grey" in the description is the case's colour, "smart battleship grey"
       in the same preview, not part of the name. */
    {.kind = MACHINE_SPECTRUM,
     .name = "spectrumplus2",
     .rom_files = {"spectrumplus2-0.rom", "spectrumplus2-1.rom"},
     .ram_size = SPECTRUM_RAM_128K,
     .spectrum_model = SPECTRUM_PLUS2,
     .disc_interface = false,
     .description = "Sinclair ZX Spectrum +2, grey, 128K",
     SPECTRUM_PLUS2_RASTER},
};
static const size_t machine_count = sizeof machines / sizeof machines[0];

/* Both firmwares scan the keyboard off their 50Hz interrupt, so a key must
   be held for at least one scan to be seen and released for at least one
   more to be seen let go. Three frames each way suits a CPC.

   A Spectrum needs the keyboard clear for longer before it will take the
   same key twice: its ROM keeps a key in KSTATE with a five-frame counter
   and will not take it again until that has run out. Typing `""` proves it
   — one quote arrives with three frames of release and two with six. */
#define FRAMES_KEY_HELD_CPC 3
#define FRAMES_KEY_RELEASED_CPC 3
#define FRAMES_KEY_HELD_SPECTRUM 3
#define FRAMES_KEY_RELEASED_SPECTRUM 6

/* A --type or a --wait. They are done after the boot's frames, in the order
   given, so that a machine that must be given time between two things typed
   at it — a +2 opening 128 BASIC from its menu — can be given it. */
typedef struct {
  const char *text; /* to type, or NULL for a wait */
  long frames;      /* to run, for a wait */
} step_t;
#define MOST_STEPS 64

typedef struct {
  const machine_t *machine;
  const char *rom_directory;
  const char *screenshot_path;
  const char *writes_path;
  const char *sound_path;       /* the machine's sound heard, at SOUND_RATE */
  const char *sound_steps_path; /* and at each step of it */
  const char *snapshot_path;    /* one to load, for `run` */
  const char *tape_path;        /* one to put in the deck */
  const char *save_path;        /* one to write when the frames are done */
  const char *disc_paths[2];    /* images for drives A and B */
  const char *save_disc_path;   /* where drive A's disc goes when done */
  /* As given, and judged once the machine is known: a Spectrum refuses any
     value, a good one or not. */
  const char *crtc_type;
  const char *drive_b_heads; /* for the drive on connector B */
  long frames;
  step_t steps[MOST_STEPS];
  size_t step_count;
  bool full_raster;
  bool double_lines;
  bool fifty_hz;
} options_t;

static size_t longest_machine_name(void) {
  size_t longest = 0;
  for (size_t index = 0; index < machine_count; index++) {
    size_t length = strlen(machines[index].name);
    longest = length > longest ? length : longest;
  }
  return longest;
}

static void print_usage(FILE *out) {
  fprintf(out, "usage: emulator boot [options]\n");
  fprintf(out, "       emulator run SNAPSHOT [options]\n\n");
  fprintf(out, "  boot starts a machine from reset; run picks one up from a\n");
  fprintf(out, "  snapshot: an SNA, or for a Spectrum a .z80 or a .szx if its\n");
  fprintf(out, "  name ends so, in either case. Both then run for a number of\n");
  fprintf(out, "  frames, type what they are told to, and write out what they\n");
  fprintf(out, "  are asked for.\n\n");
  fprintf(out, "  --machine NAME      which machine to build; there is no default\n");
  for (size_t index = 0; index < machine_count; index++) {
    fprintf(out, "                        %-*s %s\n", (int)longest_machine_name(),
            machines[index].name, machines[index].description);
  }
  fprintf(out, "  --crtc-type N       which CRTC a CPC is built with, 0 to 4 (default 0)\n");
  fprintf(out, "  --roms DIRECTORY    where the ROM images are (default roms)\n");
  fprintf(out, "  --frames N          frames to run before typing (each machine its own)\n");
  fprintf(out, "  --type TEXT         type this once the machine has booted\n");
  fprintf(out, "                        --type and --wait may come more than once,\n");
  fprintf(out, "                        and are done in the order given\n");
  fprintf(out, "                        \\n Return or ENTER  \\b Del or DELETE\n");
  fprintf(out, "                        \\u \\d \\l \\r the cursor up, down, left, right\n");
  fprintf(out, "                        \\e Esc on a CPC, BREAK on a Spectrum\n");
  fprintf(out, "                        \\t Tab and \\\\ backslash, a CPC's\n");
  fprintf(out, "  --wait N            run this many frames more\n");
  fprintf(out, "  --sixty-hz          wire the refresh link for 60Hz\n");
  fprintf(out, "  --screenshot PATH   write the screen here as a PNG\n");
  fprintf(out, "  --writes PATH       write a map of memory writes here as a PNG\n");
  fprintf(out, "  --sound PATH        write the sound here as a 48kHz WAV: a CPC's\n");
  fprintf(out, "                        stereo socket, a 48K's speaker, a +2's TV\n");
  fprintf(out, "                        modulator input\n");
  fprintf(out, "  --sound-steps PATH  and here as it stands at each step of it, 125kHz\n");
  fprintf(out, "                        on a CPC and every T-state on a Spectrum; both\n");
  fprintf(out, "                        in tenths of a millivolt\n");
  fprintf(out, "  --save PATH         write the machine here as an SNA snapshot\n");
  fprintf(out, "                        each machine writes its own; they share a name\n");
  fprintf(out, "  --tape PATH         put this TZX, CDT or TAP image in the deck\n");
  fprintf(out, "                        a TAP carries the Spectrum ROM's timings alone\n");
  fprintf(out, "  --disc PATH         put this DSK image in drive A\n");
  fprintf(out, "  --disc-b PATH       and this one in a drive on B, with two heads\n");
  fprintf(out, "                        unless --drive-b says otherwise\n");
  fprintf(out, "  --drive-b HEADS     connect a drive with 1 or 2 heads to B\n");
  fprintf(out, "  --save-disc PATH    write drive A's disc here when done\n");
  fprintf(out, "\n");
  fprintf(out, "  a CPC alone does --crtc-type, --writes, --disc, --disc-b,\n");
  fprintf(out, "  --drive-b, --save-disc and --sixty-hz.\n\n");
  fprintf(out, "  --full-raster       the whole beam path, sync and blanking and all\n");
  fprintf(out, "  --no-double         one image line per raster line, squashed\n");
}

static const machine_t *machine_named(const char *name) {
  for (size_t index = 0; index < machine_count; index++) {
    if (strcmp(machines[index].name, name) == 0) {
      return &machines[index];
    }
  }
  return NULL;
}

/* Whether a file's name ends in `extension`, given in lower case, matched
   whatever the name's case: World of Spectrum's archive names most of its
   snapshots GAME.Z80 and some game.z80. */
static bool has_extension(const char *path, const char *extension) {
  size_t path_length = strlen(path);
  size_t extension_length = strlen(extension);
  if (path_length < extension_length) {
    return false;
  }
  const char *tail = path + path_length - extension_length;
  for (size_t index = 0; index < extension_length; index++) {
    if (tolower((unsigned char)tail[index]) != extension[index]) {
      return false;
    }
  }
  return true;
}

/* Returns false having reported the problem. */
static bool parse_options(int argc, char **argv, int from, options_t *options) {
  for (int index = from; index < argc; index++) {
    const char *argument = argv[index];
    const char *value = (index + 1 < argc) ? argv[index + 1] : NULL;
    if (strcmp(argument, "--full-raster") == 0) {
      options->full_raster = true;
      continue;
    }
    if (strcmp(argument, "--no-double") == 0) {
      options->double_lines = false;
      continue;
    }
    if (strcmp(argument, "--sixty-hz") == 0) {
      options->fifty_hz = false;
      continue;
    }
    if (value == NULL) {
      fprintf(stderr, "%s needs a value\n", argument);
      return false;
    }
    index++;
    if (strcmp(argument, "--machine") == 0) {
      options->machine = machine_named(value);
      if (options->machine == NULL) {
        fprintf(stderr, "no machine is called %s\n", value);
        return false;
      }
    } else if (strcmp(argument, "--crtc-type") == 0) {
      options->crtc_type = value;
    } else if (strcmp(argument, "--roms") == 0) {
      options->rom_directory = value;
    } else if (strcmp(argument, "--screenshot") == 0) {
      options->screenshot_path = value;
    } else if (strcmp(argument, "--writes") == 0) {
      options->writes_path = value;
    } else if (strcmp(argument, "--sound") == 0) {
      options->sound_path = value;
    } else if (strcmp(argument, "--sound-steps") == 0) {
      options->sound_steps_path = value;
    } else if (strcmp(argument, "--type") == 0 || strcmp(argument, "--wait") == 0) {
      if (options->step_count == MOST_STEPS) {
        fprintf(stderr, "--type and --wait are taken %d times at most\n", MOST_STEPS);
        return false;
      }
      step_t *step = &options->steps[options->step_count++];
      step->text = NULL;
      step->frames = 0;
      if (argument[2] == 't') {
        step->text = value;
        continue;
      }
      char *end = NULL;
      step->frames = strtol(value, &end, 10);
      if (end == value || *end != '\0' || step->frames < 0) {
        fprintf(stderr, "--wait wants a number of frames, not %s\n", value);
        return false;
      }
    } else if (strcmp(argument, "--save") == 0) {
      options->save_path = value;
    } else if (strcmp(argument, "--tape") == 0) {
      options->tape_path = value;
    } else if (strcmp(argument, "--disc") == 0) {
      options->disc_paths[0] = value;
    } else if (strcmp(argument, "--disc-b") == 0) {
      options->disc_paths[1] = value;
    } else if (strcmp(argument, "--drive-b") == 0) {
      options->drive_b_heads = value;
    } else if (strcmp(argument, "--save-disc") == 0) {
      options->save_disc_path = value;
    } else if (strcmp(argument, "--frames") == 0) {
      char *end = NULL;
      options->frames = strtol(value, &end, 10);
      if (*end != '\0' || options->frames < 1) {
        fprintf(stderr, "--frames wants a positive number, not %s\n", value);
        return false;
      }
    } else {
      fprintf(stderr, "no such option: %s\n", argument);
      return false;
    }
  }
  return true;
}

static bool load_rom(const char *directory, const char *file, uint8_t *rom, size_t size) {
  char path[1024];
  int length = snprintf(path, sizeof path, "%s/%s", directory, file);
  if (length < 0 || (size_t)length >= sizeof path) {
    fprintf(stderr, "the path to %s is too long\n", file);
    return false;
  }
  FILE *handle = fopen(path, "rb");
  if (handle == NULL) {
    fprintf(stderr, "cannot open %s\n", path);
    fprintf(stderr, "run 'make roms' to fetch the firmware images\n");
    return false;
  }
  size_t read = fread(rom, 1, size, handle);
  bool longer = read == size && fgetc(handle) != EOF;
  fclose(handle);
  if (read != size || longer) {
    fprintf(stderr, "%s holds %s%zu bytes, expected %zu\n", path, longer ? "more than " : "", read,
            size);
    return false;
  }
  return true;
}

/* Crop the raster and turn hardware colour codes into pixels. */
static uint8_t *render(const uint8_t *framebuffer, const options_t *options, uint32_t *width_out,
                       uint32_t *height_out) {
  const machine_t *machine = options->machine;
  uint32_t left = options->full_raster ? 0 : machine->crop_left;
  uint32_t top = options->full_raster ? 0 : machine->crop_top;
  uint32_t width = options->full_raster ? machine->raster_width : machine->crop_width;
  uint32_t lines = options->full_raster ? machine->raster_height : machine->crop_height;
  uint32_t repeat = options->double_lines && machine->double_lines ? 2 : 1;
  uint32_t height = lines * repeat;

  uint8_t *pixels = malloc((size_t)width * height * 3);
  if (pixels == NULL) {
    fprintf(stderr, "cannot hold a %ux%u image\n", width, height);
    return NULL;
  }
  uint8_t *out = pixels;
  for (uint32_t line = 0; line < lines; line++) {
    const uint8_t *row = framebuffer + (size_t)(top + line) * machine->raster_width + left;
    for (uint32_t again = 0; again < repeat; again++) {
      for (uint32_t column = 0; column < width; column++) {
        uint32_t rgb = machine->sample_rgb(row[column]);
        *out++ = (uint8_t)(rgb >> 16);
        *out++ = (uint8_t)(rgb >> 8);
        *out++ = (uint8_t)rgb;
      }
    }
  }
  *width_out = width;
  *height_out = height;
  return pixels;
}

/* Writes per byte of RAM, or NULL when nobody asked for the map. The
   machine is told nothing about this: cpc_tick already returns the bus, and
   every write the CPU makes crosses it. */
static uint32_t *cpc_writes;

/* Which byte of RAM the beam painted at each sample of the raster, held as
   the address plus one so that zero means the beam showed no byte there —
   border, sync or blanking. Rewritten every frame, so what survives the run
   is the screen as the machine last drew it.

   It is recorded rather than calculated. Where a byte lands on the picture
   depends on the whole CRTC configuration, and a program that reprograms it
   mid-frame has no single answer; watching the addresses the chip actually
   emits costs the same and stays true through a split screen. */
static uint32_t *cpc_displayed;

/* Base-2 logarithm in 8.8 fixed point: the position of the highest set bit,
   refined by the eight beneath it. Integer-only, so nothing links libm. */
static uint32_t log2_fixed(uint32_t value) {
  uint32_t bit = 31;
  while ((value >> bit) == 0) {
    bit--;
  }
  uint32_t fraction = bit >= 8 ? (value >> (bit - 8)) : (value << (8 - bit));
  return bit * 256 + (fraction & 0xFF);
}

/* Black where nothing was ever written, then a ramp through blue, magenta
   and yellow to white. Logarithmic because the range is four orders of
   magnitude: a byte written once and a stack byte written half a million
   times must both stay legible. */
static uint32_t heat_colour(uint32_t count, uint32_t peak) {
  if (count == 0) {
    return 0x000000;
  }
  uint32_t top = log2_fixed(peak);
  uint32_t level = top == 0 ? 255 : 16 + log2_fixed(count) * 239 / top;
  uint32_t red = 0;
  uint32_t green = 0;
  uint32_t blue = 0;
  if (level < 64) {
    blue = 64 + level * 3;
  } else if (level < 128) {
    red = (level - 64) * 4;
    blue = 255;
  } else if (level < 192) {
    red = 255;
    green = (level - 128) * 4;
    blue = 255 - (level - 128) * 4;
  } else {
    red = 255;
    green = 255;
    blue = (level - 192) * 4;
  }
  return (red << 16) | (green << 8) | blue;
}

/* The heat where the beam put it: the same crop and the same line doubling
   the screenshot uses, so the two images lie over one another. The scale is
   taken over the bytes that reached the screen alone — the firmware's stack
   is written a hundred times harder than any pixel, and letting it set the
   top of the range would flatten everything the picture is for. */
static uint8_t *cpc_render_writes(const options_t *options, uint32_t *width_out,
                                  uint32_t *height_out) {
  const machine_t *machine = options->machine;
  uint32_t left = options->full_raster ? 0 : machine->crop_left;
  uint32_t top = options->full_raster ? 0 : machine->crop_top;
  uint32_t width = options->full_raster ? machine->raster_width : machine->crop_width;
  uint32_t lines = options->full_raster ? machine->raster_height : machine->crop_height;
  uint32_t repeat = options->double_lines && machine->double_lines ? 2 : 1;
  uint32_t height = lines * repeat;

  uint32_t peak = 0;
  for (uint32_t at = 0; at < machine->raster_width * machine->raster_height; at++) {
    if (cpc_displayed[at] != 0 && cpc_writes[cpc_displayed[at] - 1] > peak) {
      peak = cpc_writes[cpc_displayed[at] - 1];
    }
  }

  uint8_t *pixels = malloc((size_t)width * height * 3);
  if (pixels == NULL) {
    fprintf(stderr, "cannot hold a %ux%u image\n", width, height);
    return NULL;
  }
  uint8_t *out = pixels;
  for (uint32_t line = 0; line < lines; line++) {
    const uint32_t *row = cpc_displayed + (size_t)(top + line) * machine->raster_width + left;
    for (uint32_t again = 0; again < repeat; again++) {
      for (uint32_t column = 0; column < width; column++) {
        uint32_t rgb = row[column] == 0 ? 0 : heat_colour(cpc_writes[row[column] - 1], peak);
        *out++ = (uint8_t)(rgb >> 16);
        *out++ = (uint8_t)(rgb >> 8);
        *out++ = (uint8_t)rgb;
      }
    }
  }
  *width_out = width;
  *height_out = height;
  return pixels;
}

/* Room past a disc image for every track the medium can hold to be
   formatted once more, a revolution's worth each. */
#define FORMAT_ROOM ((size_t)FLOPPY_MAX_CYLINDERS * FLOPPY_MAX_SIDES * FLOPPY_BYTES_PER_REVOLUTION)

/* Read a whole file into a fresh buffer with `room` spare bytes after it;
   the caller frees it. */
static uint8_t *read_file_with_room(const char *path, size_t *size_out, size_t room) {
  FILE *handle = fopen(path, "rb");
  if (handle == NULL) {
    fprintf(stderr, "cannot open %s\n", path);
    return NULL;
  }
  fseek(handle, 0, SEEK_END);
  long size = ftell(handle);
  fseek(handle, 0, SEEK_SET);
  if (size <= 0) {
    fprintf(stderr, "%s is empty\n", path);
    fclose(handle);
    return NULL;
  }
  uint8_t *contents = malloc((size_t)size + room);
  if (contents == NULL || fread(contents, 1, (size_t)size, handle) != (size_t)size) {
    fprintf(stderr, "cannot read %s\n", path);
    free(contents);
    fclose(handle);
    return NULL;
  }
  fclose(handle);
  *size_out = (size_t)size;
  return contents;
}

static uint8_t *read_file(const char *path, size_t *size_out) {
  return read_file_with_room(path, size_out, 0);
}

static bool write_file(const char *path, const uint8_t *contents, size_t size) {
  FILE *handle = fopen(path, "wb");
  if (handle == NULL) {
    fprintf(stderr, "cannot open %s for writing\n", path);
    return false;
  }
  bool ok = fwrite(contents, 1, size, handle) == size;
  if (fclose(handle) != 0 || !ok) {
    fprintf(stderr, "cannot write %s\n", path);
    return false;
  }
  return true;
}

static bool cpc_save_snapshot(const cpc_t *cpc, const char *path) {
  size_t size = cpc_snapshot_size(cpc);
  uint8_t *contents = malloc(size);
  if (contents == NULL) {
    fprintf(stderr, "cannot hold a snapshot of %zu bytes\n", size);
    return false;
  }
  const char *problem = NULL;
  bool ok = cpc_snapshot_save(cpc, contents, size, &problem);
  if (!ok) {
    fprintf(stderr, "cannot make a snapshot: %s\n", problem);
  } else {
    ok = write_file(path, contents, size);
  }
  free(contents);
  return ok;
}

static void cpc_record_displayed(const cpc_t *cpc) {
  /* The Gate Array shows a character one microsecond after the CRTC hands
     over its address, so the samples just painted came from the address
     fetched last time — and blanking is judged now, as the chip judges it. */
  static uint16_t pending_address;
  static bool pending_display[2];

  uint16_t beam_x = cpc->monitor.beam_x;
  uint16_t beam_y = cpc->monitor.beam_y;
  bool blanked = cpc->gate_array.black_hsync || cpc->gate_array.black_vsync;
  /* The board has sent the character drawn at this clock as far as the sample
     a colour still reaches it from, so the beam stands that far into it. */
  uint16_t sent = cpc->character_held_from;
  if ((pending_display[0] || pending_display[1]) && !blanked && beam_y < CPC_FRAMEBUFFER_HEIGHT &&
      beam_x >= sent && beam_x - sent + GATE_ARRAY_SAMPLES_PER_CHARACTER <= CPC_FRAMEBUFFER_WIDTH) {
    uint32_t start = (uint32_t)beam_y * CPC_FRAMEBUFFER_WIDTH + beam_x - sent;
    for (uint8_t sample = 0; sample < GATE_ARRAY_SAMPLES_PER_CHARACTER; sample++) {
      /* Two bytes make sixteen samples, eight each, whatever the mode — and
         the border can have one of them without the other, which leaves that
         byte painted from no address, and it must not be claimed for one. */
      uint8_t half = sample < 8 ? 0 : 1;
      if (!pending_display[half]) {
        continue;
      }
      cpc_displayed[start + sample] = (uint32_t)(pending_address | half) + 1;
    }
  }
  pending_address = cpc_video_address(cpc);
  pending_display[0] = (cpc->crtc_pins & CRTC_DISPTMG) != 0;
  pending_display[1] = (cpc->crtc_pins & CRTC_DISPTMG_SECOND_BYTE) != 0;
}

/* A machine's sound on its way to the files: its levels go to the resampler
   as they change, timed to the tick, and come out at SOUND_RATE; and they
   are written as they stand at each of the machine's sound steps,
   unfiltered. The machine is told nothing: its levels are read after every
   tick. */
#define SOUND_RATE 48000
#define SOUND_FRAMES_A_RUN 64
typedef struct {
  bool hearing;
  bool stepping;
  int channels;
  uint32_t ticks_per_second;
  /* Few enough that the samples they finish, at most ticks × ratio + 2 by
     resampler.h, fit SOUND_FRAMES_A_RUN. */
  uint32_t ticks_a_run;
  wav_t heard;
  wav_t steps;
  resampler_t resampler;
  int32_t levels[RESAMPLER_CHANNELS];
  uint32_t ticks_unrun;
  /* The first samples are the filter's run-in, before the machine's time
     begins, and are not written. */
  uint32_t run_in;
  size_t steps_held;
  int16_t step_frames[RESAMPLER_CHANNELS * 512];
} recorder_t;
static recorder_t *recording; /* NULL when nobody asked */

static int16_t sample_of(float value) {
  if (value >= 32767.0f) {
    return INT16_MAX;
  }
  if (value <= -32768.0f) {
    return INT16_MIN;
  }
  return (int16_t)(value < 0.0f ? value - 0.5f : value + 0.5f);
}

static void recorder_run(recorder_t *recorder, uint32_t ticks) {
  float heard[RESAMPLER_CHANNELS * SOUND_FRAMES_A_RUN];
  int16_t frames[sizeof heard / sizeof heard[0]];
  size_t count = resampler_run(&recorder->resampler, ticks, heard, SOUND_FRAMES_A_RUN);
  size_t skip = count < recorder->run_in ? count : recorder->run_in;
  recorder->run_in -= (uint32_t)skip;
  size_t channels = (size_t)recorder->channels;
  for (size_t index = channels * skip; index < channels * count; index++) {
    frames[index - channels * skip] = sample_of(heard[index]);
  }
  wav_write(&recorder->heard, frames, count - skip);
}

/* Once after every tick, with the levels it left: each call is one tick. */
static void recorder_hear(recorder_t *recorder, const int32_t levels[RESAMPLER_CHANNELS]) {
  bool changed = false;
  for (int channel = 0; channel < recorder->channels; channel++) {
    changed = changed || levels[channel] != recorder->levels[channel];
    recorder->levels[channel] = levels[channel];
  }
  if (!recorder->hearing) {
    return;
  }
  if (changed) {
    recorder_run(recorder, recorder->ticks_unrun);
    recorder->ticks_unrun = 0;
    for (int channel = 0; channel < recorder->channels; channel++) {
      resampler_change(&recorder->resampler, channel, levels[channel]);
    }
  }
  if (++recorder->ticks_unrun == recorder->ticks_a_run) {
    recorder_run(recorder, recorder->ticks_unrun);
    recorder->ticks_unrun = 0;
  }
}

/* The machine has taken a step of its sound: the levels last heard are
   written as they stand. */
static void recorder_step(recorder_t *recorder) {
  if (!recorder->stepping) {
    return;
  }
  size_t channels = (size_t)recorder->channels;
  for (size_t channel = 0; channel < channels; channel++) {
    recorder->step_frames[channels * recorder->steps_held + channel] =
        (int16_t)recorder->levels[channel];
  }
  if (++recorder->steps_held ==
      sizeof recorder->step_frames / sizeof recorder->step_frames[0] / channels) {
    wav_write(&recorder->steps, recorder->step_frames, recorder->steps_held);
    recorder->steps_held = 0;
  }
}

/* Begin at `levels`, since a machine picked up from a snapshot may be
 * sounding already. */
static recorder_t *recorder_open(const options_t *options, int channels, uint32_t ticks_per_second,
                                 uint32_t steps_per_second,
                                 const int32_t levels[RESAMPLER_CHANNELS]) {
  recorder_t *recorder = calloc(1, sizeof *recorder);
  if (recorder == NULL) {
    fprintf(stderr, "cannot hold the sound\n");
    return NULL;
  }
  recorder->hearing = options->sound_path != NULL;
  recorder->stepping = options->sound_steps_path != NULL;
  bool heard_open = recorder->hearing &&
                    wav_open(&recorder->heard, options->sound_path, SOUND_RATE, (uint16_t)channels);
  if ((recorder->hearing && !heard_open) ||
      (recorder->stepping && !wav_open(&recorder->steps, options->sound_steps_path,
                                       steps_per_second, (uint16_t)channels))) {
    if (heard_open) {
      wav_close(&recorder->heard);
      remove(options->sound_path);
    }
    free(recorder);
    return NULL;
  }
  recorder->channels = channels;
  recorder->ticks_per_second = ticks_per_second;
  recorder->ticks_a_run =
      (uint32_t)((uint64_t)(SOUND_FRAMES_A_RUN - 2) * ticks_per_second / SOUND_RATE);
  resampler_init(&recorder->resampler, channels, (double)SOUND_RATE / ticks_per_second);
  recorder->run_in = RESAMPLER_LATENCY;
  for (int channel = 0; channel < channels; channel++) {
    recorder->levels[channel] = levels[channel];
    resampler_start_at(&recorder->resampler, channel, levels[channel]);
  }
  return recorder;
}

/* The last samples are finished by running on as long as the filter lags. */
static bool recorder_close(recorder_t *recorder) {
  bool ok = true;
  if (recorder->hearing) {
    recorder_run(recorder, recorder->ticks_unrun);
    uint32_t lag =
        (uint32_t)(((uint64_t)RESAMPLER_LATENCY * recorder->ticks_per_second + SOUND_RATE - 1) /
                   SOUND_RATE);
    recorder_run(recorder, lag);
    ok = wav_close(&recorder->heard) && ok;
  }
  if (recorder->stepping) {
    wav_write(&recorder->steps, recorder->step_frames, recorder->steps_held);
    ok = wav_close(&recorder->steps) && ok;
  }
  free(recorder);
  return ok;
}

/* The socket, heard every tick and written at each of the sound chip's
   steps. */
static void cpc_record_sound(const cpc_t *cpc) {
  uint16_t left = 0;
  uint16_t right = 0;
  cpc_sound_socket(cpc, &left, &right);
  const int32_t levels[RESAMPLER_CHANNELS] = {left, right};
  recorder_hear(recording, levels);
  if (cpc->psg.divider == AY38910_PHASE_COMPARE && gate_array_character_clock(&cpc->gate_array)) {
    recorder_step(recording);
  }
}

static void cpc_run_frames(cpc_t *cpc, long frames) {
  for (long tick = 0; tick < frames * CPC_TICKS_PER_STANDARD_FRAME; tick++) {
    uint64_t pins = cpc_tick(cpc);
    if (recording != NULL) {
      cpc_record_sound(cpc);
    }
    if (cpc_writes == NULL) {
      continue;
    }
    if ((pins & (Z80_MREQ | Z80_WR)) == (Z80_MREQ | Z80_WR)) {
      /* Counted against the byte it landed in rather than the address it
         was sent to: under banking, two writes to &4000 can reach different
         halves of the machine. */
      uint16_t address = z80_address(pins);
      cpc_writes[cpc->write_page[address >> 14] + (address & 0x3FFF) - cpc->ram]++;
    }
    if (gate_array_character_clock(&cpc->gate_array)) {
      cpc_record_displayed(cpc);
    }
  }
}

/* Hold a key, with shift if the character needs it, then let go. */
static void cpc_press_and_release(cpc_t *cpc, keyboard_key key, bool shifted) {
  if (shifted) {
    keyboard_press(&cpc->keyboard, CPC_SHIFT);
  }
  keyboard_press(&cpc->keyboard, key);
  cpc_run_frames(cpc, FRAMES_KEY_HELD_CPC);
  keyboard_release_all(&cpc->keyboard);
  cpc_run_frames(cpc, FRAMES_KEY_RELEASED_CPC);
}

/* Type text, taking the escapes the usage message lists. Returns false
 * having reported a character this keyboard cannot produce. */
static bool cpc_type_text(cpc_t *cpc, const char *text) {
  for (const char *at = text; *at != '\0'; at++) {
    char character = *at;
    keyboard_key key = KEYBOARD_NO_KEY;
    bool shifted = false;
    if (character == '\\' && at[1] != '\0') {
      at++;
      switch (*at) {
        case 'n':
          key = CPC_RETURN;
          break;
        case 't':
          key = CPC_TAB;
          break;
        case 'e':
          key = CPC_ESCAPE;
          break;
        case 'b':
          key = CPC_DELETE;
          break;
        case 'u':
          key = CPC_CURSOR_UP;
          break;
        case 'd':
          key = CPC_CURSOR_DOWN;
          break;
        case 'l':
          key = CPC_CURSOR_LEFT;
          break;
        case 'r':
          key = CPC_CURSOR_RIGHT;
          break;
        case '\\':
          key = cpc_key_for_character('\\', &shifted);
          break;
        default:
          fprintf(stderr, "no such escape: \\%c\n", *at);
          return false;
      }
    } else {
      key = cpc_key_for_character(character, &shifted);
      if (key == KEYBOARD_NO_KEY) {
        fprintf(stderr, "this keyboard has no '%c'\n", character);
        return false;
      }
    }
    cpc_press_and_release(cpc, key, shifted);
  }
  return true;
}

/* The sound, heard and written every tick: any of them can move it. */
static void spectrum_record_sound(const spectrum_t *spectrum) {
  const int32_t levels[RESAMPLER_CHANNELS] = {spectrum_sound(spectrum)};
  recorder_hear(recording, levels);
  recorder_step(recording);
}

static void spectrum_run_frames(spectrum_t *spectrum, long frames) {
  for (long frame = 0; frame < frames; frame++) {
    for (uint32_t tick = 0; tick < spectrum->ula.frame.ticks_per_frame; tick++) {
      spectrum_tick(spectrum);
      if (recording != NULL) {
        spectrum_record_sound(spectrum);
      }
    }
  }
}

/* The screenshot both machines write, from whichever raster they painted. */
static int write_screenshot(const options_t *options, const uint8_t *framebuffer) {
  long frames = options->frames;
  for (size_t index = 0; index < options->step_count; index++) {
    frames += options->steps[index].frames;
  }
  if (options->screenshot_path == NULL) {
    printf("%s: %ld frames\n", options->machine->name, frames);
    return 0;
  }
  uint32_t width = 0;
  uint32_t height = 0;
  uint8_t *pixels = render(framebuffer, options, &width, &height);
  int status = 0;
  if (pixels == NULL || !png_write(options->screenshot_path, pixels, width, height)) {
    status = 1;
  } else {
    printf("%s: %ld frames, %ux%u to %s\n", options->machine->name, frames, width, height,
           options->screenshot_path);
  }
  free(pixels);
  return status;
}

/* Hold a key, with whichever shift the character needs, then let go. */
static void spectrum_press_and_release(spectrum_t *spectrum, keyboard_key key,
                                       spectrum_shift shift) {
  if (shift == SPECTRUM_WITH_CAPS_SHIFT) {
    keyboard_press(&spectrum->keyboard, SPECTRUM_CAPS_SHIFT);
  } else if (shift == SPECTRUM_WITH_SYMBOL_SHIFT) {
    keyboard_press(&spectrum->keyboard, SPECTRUM_SYMBOL_SHIFT);
  }
  keyboard_press(&spectrum->keyboard, key);
  spectrum_run_frames(spectrum, FRAMES_KEY_HELD_SPECTRUM);
  keyboard_release_all(&spectrum->keyboard);
  spectrum_run_frames(spectrum, FRAMES_KEY_RELEASED_SPECTRUM);
}

/* The keys a Spectrum's escapes stand for that print nothing: each is a
   key pressed with CAPS SHIFT, as the legends above them read — the arrows
   over 5 to 8, DELETE over 0 and BREAK over SPACE. */
static const struct {
  char escape;
  char key;
} spectrum_caps_shifted[] = {
    {'l', '5'}, {'d', '6'}, {'u', '7'}, {'r', '8'}, {'b', '0'}, {'e', ' '},
};

static bool spectrum_type_text(spectrum_t *spectrum, const char *text) {
  for (const char *at = text; *at != '\0'; at++) {
    char character = *at;
    keyboard_key key = KEYBOARD_NO_KEY;
    spectrum_shift shift = SPECTRUM_NO_SHIFT;
    if (character == '\\' && at[1] != '\0') {
      character = *++at;
      if (character == 'n') {
        key = SPECTRUM_ENTER;
      } else if (character == '\\') {
        key = spectrum_key_for_character('\\', &shift);
      } else {
        for (size_t index = 0;
             index < sizeof spectrum_caps_shifted / sizeof spectrum_caps_shifted[0]; index++) {
          if (spectrum_caps_shifted[index].escape == character) {
            key = spectrum_key_for_character(spectrum_caps_shifted[index].key, &shift);
            shift = SPECTRUM_WITH_CAPS_SHIFT;
          }
        }
        if (key == KEYBOARD_NO_KEY) {
          fprintf(stderr, "no such escape: \\%c\n", character);
          return false;
        }
      }
    } else {
      key = spectrum_key_for_character(character, &shift);
    }
    if (key == KEYBOARD_NO_KEY) {
      fprintf(stderr, "this keyboard has no '%c'\n", character);
      return false;
    }
    spectrum_press_and_release(spectrum, key, shift);
  }
  return true;
}

/* A Spectrum has no CRTC, no disc and no links to solder, so the options
   that reach those are refused rather than quietly ignored; and an SNA is
   not written under a name `run` would read back as a .z80 or a .szx. */
static bool spectrum_refuses(const options_t *options) {
  if (options->crtc_type != NULL) {
    fprintf(stderr, "%s has no CRTC; --crtc-type is for ", options->machine->name);
    size_t cpcs = 0;
    for (size_t index = 0; index < machine_count; index++) {
      cpcs += machines[index].kind == MACHINE_CPC;
    }
    size_t named = 0;
    for (size_t index = 0; index < machine_count; index++) {
      if (machines[index].kind == MACHINE_CPC) {
        named++;
        const char *before = named == 1 ? "" : named == cpcs ? " and " : ", ";
        fprintf(stderr, "%s%s", before, machines[index].name);
      }
    }
    fprintf(stderr, "\n");
    return true;
  }
  if (options->save_path != NULL &&
      (has_extension(options->save_path, ".z80") || has_extension(options->save_path, ".szx"))) {
    fprintf(stderr, "--save writes an SNA, and %s would read %s back as another format\n",
            options->machine->name, options->save_path);
    return true;
  }
  const struct {
    bool given;
    const char *what;
  } unsupported[] = {
      {options->writes_path != NULL, "--writes"},
      {options->disc_paths[0] != NULL || options->disc_paths[1] != NULL, "--disc"},
      {options->drive_b_heads != NULL, "--drive-b"},
      {options->save_disc_path != NULL, "--save-disc"},
      {!options->fifty_hz, "--sixty-hz"},
  };
  for (size_t index = 0; index < sizeof unsupported / sizeof unsupported[0]; index++) {
    if (unsupported[index].given) {
      fprintf(stderr, "%s does not do %s yet\n", options->machine->name, unsupported[index].what);
      return true;
    }
  }
  return false;
}

static bool spectrum_save_snapshot(const spectrum_t *spectrum, const char *path) {
  size_t size = spectrum_snapshot_sna_size(spectrum);
  if (size == 0) {
    fprintf(stderr, "no snapshot format describes this machine\n");
    return false;
  }
  uint8_t *contents = malloc(size);
  if (contents == NULL) {
    fprintf(stderr, "cannot hold %zu bytes of snapshot\n", size);
    return false;
  }
  const char *problem = NULL;
  bool ok = spectrum_snapshot_save_sna(spectrum, contents, size, &problem);
  if (!ok) {
    fprintf(stderr, "this machine %s\n", problem);
  } else {
    ok = write_file(path, contents, size);
  }
  free(contents);
  return ok;
}

static bool spectrum_answers_about_48k_mode(const void *machine) {
  return spectrum_in_48k_mode(machine);
}

static int run_spectrum(const options_t *options) {
  if (spectrum_refuses(options)) {
    return 1;
  }
  static uint8_t rom[SPECTRUM_PLUS2_ROM_SIZE];
  spectrum_model model = options->machine->spectrum_model;
  size_t image_size = model == SPECTRUM_PLUS2 ? SPECTRUM_PLUS2_ROM_SIZE / 2 : SPECTRUM_48K_ROM_SIZE;
  for (size_t image = 0; image < 2 && options->machine->rom_files[image] != NULL; image++) {
    if (!load_rom(options->rom_directory, options->machine->rom_files[image],
                  rom + image * image_size, image_size)) {
      return 1;
    }
  }

  size_t raster = (size_t)options->machine->raster_width * options->machine->raster_height;
  uint8_t *ram = calloc(options->machine->ram_size, 1);
  uint8_t *framebuffer = calloc(raster, 1);
  spectrum_t *spectrum = calloc(1, sizeof *spectrum);
  if (ram == NULL || framebuffer == NULL || spectrum == NULL) {
    fprintf(stderr, "cannot hold the machine\n");
    free(spectrum);
    free(framebuffer);
    free(ram);
    return 1;
  }
  spectrum_init(spectrum, model, ram, options->machine->ram_size, rom);
  spectrum_connect_monitor(spectrum, framebuffer);

  int status = 0;
  tape_t tape;
  tzx_t reader;
  uint8_t *tape_image = NULL;
  tape_init(&tape);
  if (options->tape_path != NULL) {
    size_t size = 0;
    tape_image = read_file(options->tape_path, &size);
    const char *problem = NULL;
    if (tape_image == NULL) {
      status = 1;
    } else if (!tzx_open(&reader, tape_image, (uint32_t)size,
                         (tzx_machine){.rules = TZX_SPECTRUM,
                                       .clock_hertz = spectrum_clock_hertz(spectrum),
                                       .in_48k_mode = spectrum_answers_about_48k_mode,
                                       .asked = spectrum},
                         &problem)) {
      fprintf(stderr, "%s %s\n", options->tape_path, problem);
      status = 1;
    } else {
      tape_insert(&tape, tzx_next_pulse, &reader);
      spectrum_insert_tape(spectrum, &tape);
    }
  }
  if (status != 0) {
    free(tape_image);
    free(spectrum);
    free(framebuffer);
    free(ram);
    return status;
  }
  if (options->snapshot_path != NULL) {
    size_t size = 0;
    uint8_t *contents = read_file(options->snapshot_path, &size);
    if (contents == NULL) {
      status = 1;
    } else {
      const char *problem = NULL;
      static uint8_t scratch[SPECTRUM_SNAPSHOT_SZX_SCRATCH_SIZE];
      bool loaded = has_extension(options->snapshot_path, ".z80")
                        ? spectrum_snapshot_load_z80(spectrum, contents, size, &problem)
                    : has_extension(options->snapshot_path, ".szx")
                        ? spectrum_snapshot_load_szx(spectrum, contents, size, scratch, &problem)
                        : spectrum_snapshot_load_sna(spectrum, contents, size, &problem);
      if (!loaded) {
        fprintf(stderr, "%s %s\n", options->snapshot_path, problem);
        status = 1;
      }
      free(contents);
    }
  }
  if (status == 0 && (options->sound_path != NULL || options->sound_steps_path != NULL)) {
    const int32_t levels[RESAMPLER_CHANNELS] = {spectrum_sound(spectrum)};
    recording = recorder_open(options, 1, spectrum_clock_hertz(spectrum),
                              spectrum_clock_hertz(spectrum), levels);
    if (recording == NULL) {
      status = 1;
    }
  }
  if (status == 0) {
    spectrum_run_frames(spectrum, options->frames);
  }
  /* PLAY is pressed when the machine is first left to run after something
     was typed at it, and not when the tape went in, because a header's
     pilot runs for five seconds behind the cassette's leader tape, and a
     machine can spend longer than both booting and being typed at. A tape
     started at power-on could play its pilot out before anything asks for
     it. With nothing typed, it is pressed as soon as the boot's frames are
     done. */
  size_t play_at = options->step_count;
  bool typed = false;
  for (size_t index = 0; index < options->step_count && play_at == options->step_count; index++) {
    if (options->steps[index].text != NULL) {
      typed = true;
    } else if (typed) {
      play_at = index;
    }
  }
  if (!typed) {
    play_at = 0;
  }
  for (size_t index = 0; index <= options->step_count && status == 0; index++) {
    if (index == play_at) {
      tape_play(&tape);
    }
    if (index == options->step_count) {
      break;
    }
    const step_t *step = &options->steps[index];
    if (step->text == NULL) {
      spectrum_run_frames(spectrum, step->frames);
    } else if (!spectrum_type_text(spectrum, step->text)) {
      status = 1;
    }
  }
  if (recording != NULL) {
    if (!recorder_close(recording)) {
      status = 1;
    }
    recording = NULL;
  }
  if (status == 0 && options->save_path != NULL) {
    spectrum_finish_instruction(spectrum);
    if (!spectrum_save_snapshot(spectrum, options->save_path)) {
      status = 1;
    }
  }
  if (status == 0) {
    status = write_screenshot(options, framebuffer);
  }

  free(tape_image);
  free(spectrum);
  free(framebuffer);
  free(ram);
  return status;
}

/* Which CRTC a CPC is built with. Amstrad fitted whichever part it had
   bought, and the Compendium's ch. 4.2 says in its third note that it
   "cannot be excluded even at present, that some series of CPC's may be
   equipped with different CRTC models", so this is a choice about a unit
   rather than a fact about the model. Type 0 is the one the chip implements
   as itself, the other four being type 0 but for thirteen exceptions
   (crtc.h), so it is the default. Returns false having reported a value
   that names none of the five. */
static bool crtc_type_chosen(const char *given, uint8_t *type) {
  if (given == NULL) {
    *type = 0;
    return true;
  }
  if (given[0] < '0' || given[0] > '4' || given[1] != '\0') {
    fprintf(stderr, "--crtc-type wants a CRTC type from 0 to 4, not %s\n", given);
    return false;
  }
  *type = (uint8_t)(given[0] - '0');
  return true;
}

static bool drive_b_heads_chosen(const options_t *options, uint8_t *heads) {
  const char *given = options->drive_b_heads;
  if (given == NULL) {
    *heads = options->disc_paths[1] != NULL ? 2 : 0;
    return true;
  }
  if ((given[0] != '1' && given[0] != '2') || given[1] != '\0') {
    fprintf(stderr, "--drive-b wants 1 or 2 heads, not %s\n", given);
    return false;
  }
  *heads = (uint8_t)(given[0] - '0');
  return true;
}

/* One machine per kind, each with its own run: they share the options, the
   rendering and the file handling, and nothing else. */
static int run_cpc(const options_t *options) {
  uint8_t crtc_type = 0;
  uint8_t drive_b_heads = 0;
  if (!crtc_type_chosen(options->crtc_type, &crtc_type) ||
      !drive_b_heads_chosen(options, &drive_b_heads)) {
    return 1;
  }
  if (options->save_disc_path != NULL && options->disc_paths[0] == NULL) {
    fprintf(stderr, "--save-disc needs a disc in drive A to write\n");
    return 1;
  }

  static uint8_t rom[0x8000];
  if (!load_rom(options->rom_directory, options->machine->rom_files[0], rom, sizeof rom)) {
    return 1;
  }
  /* The disc interface brings its own ROM, as upper ROM 7. */
  bool disc_interface = options->machine->disc_interface || options->disc_paths[0] != NULL ||
                        options->disc_paths[1] != NULL || options->drive_b_heads != NULL;
  static uint8_t amsdos[0x4000];
  if (disc_interface && !load_rom(options->rom_directory, "amsdos.rom", amsdos, sizeof amsdos)) {
    return 1;
  }

  uint8_t *ram = calloc(options->machine->ram_size, 1);
  size_t raster = (size_t)options->machine->raster_width * options->machine->raster_height;
  uint8_t *framebuffer = calloc(raster, 1);
  cpc_t *cpc = calloc(1, sizeof *cpc);
  if (options->writes_path != NULL) {
    cpc_writes = calloc(options->machine->ram_size, sizeof *cpc_writes);
    cpc_displayed = calloc(raster, sizeof *cpc_displayed);
  }
  if (ram == NULL || framebuffer == NULL || cpc == NULL ||
      (options->writes_path != NULL && (cpc_writes == NULL || cpc_displayed == NULL))) {
    fprintf(stderr, "cannot hold the machine\n");
    free(cpc_displayed);
    free(cpc_writes);
    free(cpc);
    free(framebuffer);
    free(ram);
    return 1;
  }

  /* The operating system fills the lower 16K, BASIC the upper as ROM 0. */
  cpc_init(cpc, ram, options->machine->ram_size, rom, crtc_type);
  cpc_set_upper_rom(cpc, 0, rom + 0x4000);
  if (disc_interface) {
    cpc_fit_disc_interface(cpc, true);
    cpc_set_upper_rom(cpc, 7, amsdos);
  }
  if (drive_b_heads != 0) {
    cpc_connect_drive(cpc, 1, drive_b_heads);
  }
  cpc_connect_monitor(cpc, framebuffer);
  cpc_set_links(cpc, options->fifty_hz, CPC_MANUFACTURER_AMSTRAD);

  int status = 0;
  tape_t tape;
  tzx_t reader;
  uint8_t *tape_image = NULL;
  tape_init(&tape);
  if (options->tape_path != NULL) {
    size_t size = 0;
    tape_image = read_file(options->tape_path, &size);
    const char *problem = NULL;
    if (tape_image == NULL) {
      status = 1;
    } else if (!tzx_open(&reader, tape_image, (uint32_t)size,
                         (tzx_machine){.rules = TZX_AMSTRAD, .clock_hertz = CPC_CLOCK_HERTZ},
                         &problem)) {
      fprintf(stderr, "%s %s\n", options->tape_path, problem);
      status = 1;
    } else {
      tape_insert(&tape, tzx_next_pulse, &reader);
      cpc_insert_tape(cpc, &tape);
    }
  }

  if (status != 0) {
    free(tape_image);
    free(cpc_displayed);
    free(cpc_writes);
    free(cpc);
    free(framebuffer);
    free(ram);
    return status;
  }

  /* The discs. An image is read into a buffer of its own that the medium
     borrows for the run, and written back only where asked. */
  uint8_t *images[2] = {NULL, NULL};
  static floppy_t discs[2]; /* the machine borrows them; 190K apiece */
  for (uint8_t drive = 0; drive < 2 && status == 0; drive++) {
    if (options->disc_paths[drive] == NULL) {
      continue;
    }
    size_t size = 0;
    images[drive] = read_file_with_room(options->disc_paths[drive], &size, FORMAT_ROOM);
    const char *problem = NULL;
    if (images[drive] == NULL) {
      status = 1;
    } else if (!dsk_read(&discs[drive], images[drive], size, &problem)) {
      fprintf(stderr, "%s: %s\n", options->disc_paths[drive], problem);
      status = 1;
    } else {
      floppy_give_room(&discs[drive], size + FORMAT_ROOM);
      cpc_insert_disc(cpc, drive, &discs[drive]);
    }
  }
  if (options->snapshot_path != NULL) {
    size_t size = 0;
    uint8_t *contents = read_file(options->snapshot_path, &size);
    if (contents == NULL) {
      status = 1;
    } else {
      const char *problem = NULL;
      if (!cpc_snapshot_load(cpc, contents, size, &problem)) {
        fprintf(stderr, "%s %s\n", options->snapshot_path, problem);
        status = 1;
      }
      free(contents);
    }
  }
  if (status == 0 && (options->sound_path != NULL || options->sound_steps_path != NULL)) {
    uint16_t left = 0;
    uint16_t right = 0;
    cpc_sound_socket(cpc, &left, &right);
    const int32_t levels[RESAMPLER_CHANNELS] = {left, right};
    recording = recorder_open(options, 2, CPC_CLOCK_HERTZ, CPC_SOUND_STEPS_PER_SECOND, levels);
    if (recording == NULL) {
      status = 1;
    }
  }
  if (status == 0) {
    cpc_run_frames(cpc, options->frames);
  }
  for (size_t index = 0; index < options->step_count && status == 0; index++) {
    const step_t *step = &options->steps[index];
    if (step->text == NULL) {
      cpc_run_frames(cpc, step->frames);
    } else if (!cpc_type_text(cpc, step->text)) {
      status = 1;
    }
  }
  if (recording != NULL) {
    if (!recorder_close(recording)) {
      status = 1;
    }
    recording = NULL;
  }
  if (status == 0 && options->save_path != NULL) {
    cpc_finish_instruction(cpc);
    if (!cpc_save_snapshot(cpc, options->save_path)) {
      status = 1;
    }
  }
  if (status == 0 && options->save_disc_path != NULL) {
    size_t needed = dsk_write(&discs[0], NULL, 0);
    uint8_t *out = needed == 0 ? NULL : malloc(needed);
    if (needed == 0) {
      fprintf(stderr, "the disc in drive A holds a track the image format cannot describe\n");
      status = 1;
    } else if (out == NULL) {
      fprintf(stderr, "cannot hold the image\n");
      status = 1;
    } else {
      dsk_write(&discs[0], out, needed);
      if (!write_file(options->save_disc_path, out, needed)) {
        status = 1;
      } else {
        printf("%s: disc to %s%s\n", options->machine->name, options->save_disc_path,
               discs[0].modified ? "" : " (unchanged)");
      }
    }
    free(out);
  }
  if (status == 0 && options->writes_path != NULL) {
    uint32_t width = 0;
    uint32_t height = 0;
    uint8_t *pixels = cpc_render_writes(options, &width, &height);
    if (pixels == NULL || !png_write(options->writes_path, pixels, width, height)) {
      status = 1;
    } else {
      printf("%s: writes %ux%u to %s\n", options->machine->name, width, height,
             options->writes_path);
    }
    free(pixels);
  }
  if (status == 0) {
    status = write_screenshot(options, framebuffer);
  }

  free(tape_image);
  free(images[1]);
  free(images[0]);
  free(cpc_displayed);
  free(cpc_writes);
  free(cpc);
  free(framebuffer);
  free(ram);
  return status;
}

static int run_machine(int argc, char **argv, bool from_snapshot) {
  options_t options = {
      .machine = NULL,
      .rom_directory = "roms",
      .screenshot_path = NULL,
      .writes_path = NULL,
      .crtc_type = NULL,
      .snapshot_path = NULL,
      .save_path = NULL,
      .disc_paths = {NULL, NULL},
      .drive_b_heads = NULL,
      .save_disc_path = NULL,
      .frames = -1,
      .step_count = 0,
      .full_raster = false,
      .double_lines = true,
      .fifty_hz = true,
  };
  int first_option = 2;
  if (from_snapshot) {
    if (argc < 3 || argv[2][0] == '-') {
      fprintf(stderr, "run needs a snapshot to start from\n");
      return 1;
    }
    options.snapshot_path = argv[2];
    first_option = 3;
  }
  if (!parse_options(argc, argv, first_option, &options)) {
    return 1;
  }
  if (options.machine == NULL) {
    fprintf(stderr, "which machine? --machine takes one of:\n");
    for (size_t index = 0; index < machine_count; index++) {
      fprintf(stderr, "  %-*s %s\n", (int)longest_machine_name(), machines[index].name,
              machines[index].description);
    }
    return 1;
  }
  if (options.frames < 0) {
    options.frames = options.machine->default_frames;
  }
  switch (options.machine->kind) {
    case MACHINE_CPC:
      return run_cpc(&options);
    case MACHINE_SPECTRUM:
      return run_spectrum(&options);
  }
  return 1;
}

int main(int argc, char **argv) {
  if (argc < 2) {
    print_usage(stderr);
    return 1;
  }
  if (strcmp(argv[1], "boot") == 0) {
    return run_machine(argc, argv, false);
  }
  if (strcmp(argv[1], "run") == 0) {
    return run_machine(argc, argv, true);
  }
  if (strcmp(argv[1], "--help") == 0 || strcmp(argv[1], "help") == 0) {
    print_usage(stdout);
    return 0;
  }
  fprintf(stderr, "no such command: %s\n", argv[1]);
  print_usage(stderr);
  return 1;
}
