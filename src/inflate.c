/*
 * inflate.c — the bits, the codes and the blocks of RFC 1951 inside the
 * wrapper of RFC 1950.
 */
#include "inflate.h"

#include <string.h>

#define LONGEST_CODE 15
#define LITERAL_LENGTH_CODES 286 /* in a dynamic block */
#define FEWEST_LITERAL_LENGTH_CODES 257
#define FIXED_LITERAL_LENGTH_CODES 288
#define DISTANCE_CODES 30
#define CODE_LENGTH_CODES 19
#define END_OF_BLOCK 256
#define FIRST_LENGTH_CODE 257

#define ENDS_EARLY "holds a zlib stream that ends early"
#define UNDEFINED_CODE "holds a zlib stream that uses a code it does not define"
#define TOO_LONG "holds a zlib stream that expands to more bytes than it should"

/* The stream as it is read, bits taken from each byte's least significant
   end first, and the output as it is written. */
typedef struct {
  const uint8_t *in;
  size_t length;
  size_t at;
  uint32_t bits;
  unsigned bit_count;
  bool ran_out; /* a take found the input spent, and answered 0 */
  uint8_t *out;
  size_t size;
  size_t produced;
} inflation;

static unsigned take(inflation *stream, unsigned wanted) {
  uint32_t value = stream->bits;
  while (stream->bit_count < wanted) {
    if (stream->at == stream->length) {
      stream->bits = value;
      stream->ran_out = true;
      return 0;
    }
    value |= (uint32_t)stream->in[stream->at++] << stream->bit_count;
    stream->bit_count += 8;
  }
  stream->bits = value >> wanted;
  stream->bit_count -= wanted;
  return (unsigned)(value & ((1U << wanted) - 1));
}

/* A canonical Huffman code: how many codes each length has, and the symbols
   in the order of their codes. */
typedef struct {
  uint16_t count[LONGEST_CODE + 1];
  uint16_t symbol[FIXED_LITERAL_LENGTH_CODES];
} code;

/* Builds the code `lengths` describe. Answers how many 15-bit codes the set
   leaves unused: 0 for a complete set, and 0 too for an empty one, though no
   bits decode it; more for an incomplete set; and less than 0 for one that
   asks for more codes than there are. */
static int build(code *built, const uint8_t *lengths, unsigned symbols) {
  memset(built->count, 0, sizeof built->count);
  for (unsigned symbol = 0; symbol < symbols; symbol++) {
    built->count[lengths[symbol]]++;
  }
  if (built->count[0] == symbols) {
    return 0;
  }
  int left = 1;
  for (unsigned length = 1; length <= LONGEST_CODE; length++) {
    left = left * 2 - built->count[length];
    if (left < 0) {
      return left;
    }
  }
  uint16_t offset[LONGEST_CODE + 1];
  offset[1] = 0;
  for (unsigned length = 1; length < LONGEST_CODE; length++) {
    offset[length + 1] = (uint16_t)(offset[length] + built->count[length]);
  }
  for (unsigned symbol = 0; symbol < symbols; symbol++) {
    if (lengths[symbol] != 0) {
      built->symbol[offset[lengths[symbol]]++] = (uint16_t)symbol;
    }
  }
  return left;
}

/* The next symbol, read a bit at a time, most significant first; -1 for a
   run of bits no code of the set begins. */
static int decode(inflation *stream, const code *with) {
  int pattern = 0;
  int first = 0;
  int index = 0;
  for (unsigned length = 1; length <= LONGEST_CODE; length++) {
    pattern |= (int)take(stream, 1);
    int count = with->count[length];
    if (pattern - count < first) {
      return with->symbol[index + (pattern - first)];
    }
    index += count;
    first = (first + count) * 2;
    pattern *= 2;
  }
  return -1;
}

/* Code 284 with all 31 of its extra bits is 258, which RFC 1951's table
   leaves out and puff reads, "not an error, and should be decoded
   properly", as does this. */
static const uint16_t length_base[29] = {3,  4,  5,  6,   7,   8,   9,   10,  11, 13,
                                         15, 17, 19, 23,  27,  31,  35,  43,  51, 59,
                                         67, 83, 99, 115, 131, 163, 195, 227, 258};
static const uint8_t length_extra[29] = {0, 0, 0, 0, 0, 0, 0, 0, 1, 1, 1, 1, 2, 2, 2,
                                         2, 3, 3, 3, 3, 4, 4, 4, 4, 5, 5, 5, 5, 0};
static const uint16_t distance_base[DISTANCE_CODES] = {
    1,   2,   3,   4,   5,   7,    9,    13,   17,   25,   33,   49,   65,    97,    129,
    193, 257, 385, 513, 769, 1025, 1537, 2049, 3073, 4097, 6145, 8193, 12289, 16385, 24577};
static const uint8_t distance_extra[DISTANCE_CODES] = {0, 0, 0,  0,  1,  1,  2,  2,  3,  3,
                                                       4, 4, 5,  5,  6,  6,  7,  7,  8,  8,
                                                       9, 9, 10, 10, 11, 11, 12, 12, 13, 13};

/* A coded block's symbols, to its end-of-block code. */
static const char *expand_codes(inflation *stream, const code *literals, const code *distances) {
  for (;;) {
    int symbol = decode(stream, literals);
    if (stream->ran_out) {
      return ENDS_EARLY;
    }
    if (symbol < 0) {
      return UNDEFINED_CODE;
    }
    if (symbol < END_OF_BLOCK) {
      if (stream->produced == stream->size) {
        return TOO_LONG;
      }
      stream->out[stream->produced++] = (uint8_t)symbol;
      continue;
    }
    if (symbol == END_OF_BLOCK) {
      return NULL;
    }
    unsigned which = (unsigned)(symbol - FIRST_LENGTH_CODE);
    if (which >= sizeof length_base / sizeof length_base[0]) {
      return UNDEFINED_CODE; /* 286 and 287 "will never actually occur" (RFC 1951) */
    }
    size_t copied = length_base[which] + take(stream, length_extra[which]);
    int distance_symbol = decode(stream, distances);
    if (stream->ran_out) {
      return ENDS_EARLY;
    }
    if (distance_symbol < 0) {
      return UNDEFINED_CODE;
    }
    size_t distance =
        distance_base[distance_symbol] + take(stream, distance_extra[distance_symbol]);
    if (stream->ran_out) {
      return ENDS_EARLY;
    }
    if (distance > stream->produced) {
      return "holds a zlib stream that copies from before its start";
    }
    if (stream->size - stream->produced < copied) {
      return TOO_LONG;
    }
    /* A byte at a time: a copy may overlap what it is writing. */
    for (size_t index = 0; index < copied; index++) {
      stream->out[stream->produced] = stream->out[stream->produced - distance];
      stream->produced++;
    }
  }
}

static const char *expand_stored(inflation *stream) {
  stream->bits = 0;
  stream->bit_count = 0;
  if (stream->length - stream->at < 4) {
    return ENDS_EARLY;
  }
  unsigned stored = stream->in[stream->at] | (unsigned)stream->in[stream->at + 1] << 8;
  unsigned complement = stream->in[stream->at + 2] | (unsigned)stream->in[stream->at + 3] << 8;
  stream->at += 4;
  if (stored != (~complement & 0xFFFFU)) {
    return "holds a zlib stream with a stored block whose length and its complement disagree";
  }
  if (stream->length - stream->at < stored) {
    return ENDS_EARLY;
  }
  if (stream->size - stream->produced < stored) {
    return TOO_LONG;
  }
  memcpy(stream->out + stream->produced, stream->in + stream->at, stored);
  stream->at += stored;
  stream->produced += stored;
  return NULL;
}

/* The fixed distance code has 32 codes of five bits, of which "distance
   codes 30-31 will never actually occur" (RFC 1951): built of 30, it leaves
   those two undefined. */
static const char *expand_fixed(inflation *stream) {
  uint8_t lengths[FIXED_LITERAL_LENGTH_CODES];
  for (unsigned symbol = 0; symbol < FIXED_LITERAL_LENGTH_CODES; symbol++) {
    lengths[symbol] = symbol < 144 ? 8 : symbol < 256 ? 9 : symbol < 280 ? 7 : 8;
  }
  code literals;
  build(&literals, lengths, FIXED_LITERAL_LENGTH_CODES);
  for (unsigned symbol = 0; symbol < DISTANCE_CODES; symbol++) {
    lengths[symbol] = 5;
  }
  code distances;
  build(&distances, lengths, DISTANCE_CODES);
  return expand_codes(stream, &literals, &distances);
}

/* The order in which a dynamic block gives the lengths of the code for code
   lengths. */
static const uint8_t code_length_order[CODE_LENGTH_CODES] = {16, 17, 18, 0, 8,  7, 9,  6, 10, 5,
                                                             11, 4,  12, 3, 13, 2, 14, 1, 15};

static const char *expand_dynamic(inflation *stream) {
  unsigned literal_count = take(stream, 5) + FEWEST_LITERAL_LENGTH_CODES;
  unsigned distance_count = take(stream, 5) + 1;
  unsigned code_length_count = take(stream, 4) + 4;
  if (stream->ran_out) {
    return ENDS_EARLY;
  }
  /* RFC 1951 gives HDIST a range of "(1 - 32)", though "distance codes
     30-31 will never actually occur"; puff and zlib refuse more than 30, and
     so does this. */
  if (literal_count > LITERAL_LENGTH_CODES || distance_count > DISTANCE_CODES) {
    return "holds a zlib stream that describes more codes than DEFLATE uses";
  }
  uint8_t lengths[LITERAL_LENGTH_CODES + DISTANCE_CODES];
  memset(lengths, 0, CODE_LENGTH_CODES);
  for (unsigned index = 0; index < code_length_count; index++) {
    lengths[code_length_order[index]] = (uint8_t)take(stream, 3);
  }
  if (stream->ran_out) {
    return ENDS_EARLY;
  }
  code code_lengths;
  if (build(&code_lengths, lengths, CODE_LENGTH_CODES) != 0) {
    return "holds a zlib stream whose code for code lengths is incomplete or over-full";
  }

  unsigned total = literal_count + distance_count;
  unsigned index = 0;
  while (index < total) {
    int symbol = decode(stream, &code_lengths);
    if (stream->ran_out) {
      return ENDS_EARLY;
    }
    if (symbol < 0) {
      return UNDEFINED_CODE;
    }
    if (symbol < 16) {
      lengths[index++] = (uint8_t)symbol;
      continue;
    }
    uint8_t repeated = 0;
    unsigned times;
    if (symbol == 16) {
      if (index == 0) {
        return "holds a zlib stream that repeats a code length before giving one";
      }
      repeated = lengths[index - 1];
      times = 3 + take(stream, 2);
    } else if (symbol == 17) {
      times = 3 + take(stream, 3);
    } else {
      times = 11 + take(stream, 7);
    }
    if (stream->ran_out) {
      return ENDS_EARLY;
    }
    if (total - index < times) {
      return "holds a zlib stream that repeats code lengths past its last code";
    }
    memset(lengths + index, repeated, times);
    index += times;
  }
  if (lengths[END_OF_BLOCK] == 0) {
    return "holds a zlib stream with no code for the end of a block";
  }

  /* An incomplete code is allowed only as a single code of one bit. RFC 1951
     gives one to a block that uses a single distance, "a single code length
     of one, with one unused code"; puff allows the same of a literal and
     length code, which can then hold only the end of the block. */
  code literals;
  int left = build(&literals, lengths, literal_count);
  if (left < 0 || (left > 0 && literal_count != (unsigned)literals.count[0] + literals.count[1])) {
    return "holds a zlib stream whose literal and length code is over-full or incomplete";
  }
  code distances;
  left = build(&distances, lengths + literal_count, distance_count);
  if (left < 0 ||
      (left > 0 && distance_count != (unsigned)distances.count[0] + distances.count[1])) {
    return "holds a zlib stream whose distance code is over-full or incomplete";
  }
  return expand_codes(stream, &literals, &distances);
}

static uint32_t adler32(const uint8_t *data, size_t length) {
  uint32_t low = 1;
  uint32_t high = 0;
  for (size_t index = 0; index < length; index++) {
    low = (low + data[index]) % 65521;
    high = (high + low) % 65521;
  }
  return high << 16 | low;
}

bool inflate_zlib(const uint8_t *in, size_t length, uint8_t *out, size_t size,
                  const char **problem) {
  if (length < 2) {
    *problem = ENDS_EARLY;
    return false;
  }
  unsigned cm = in[0] & 0x0F;  /* RFC 1950's CM, the compression method */
  unsigned cinfo = in[0] >> 4; /* RFC 1950's CINFO: the window's log2, less 8 */
  if (cm != 8) {
    *problem = "holds a zlib stream compressed by a method other than DEFLATE";
    return false;
  }
  if (cinfo > 7) {
    *problem = "holds a zlib stream that asks for a window larger than DEFLATE's";
    return false;
  }
  if ((in[0] << 8 | in[1]) % 31 != 0) {
    *problem = "holds a zlib stream whose header fails its own check";
    return false;
  }
  if ((in[1] & 0x20) != 0) {
    *problem = "holds a zlib stream that asks for a preset dictionary";
    return false;
  }

  inflation stream = {.in = in, .length = length, .at = 2, .out = out, .size = size};
  unsigned final = 0;
  while (final == 0) {
    final = take(&stream, 1);
    unsigned type = take(&stream, 2);
    if (stream.ran_out) {
      *problem = ENDS_EARLY;
      return false;
    }
    const char *refusal = type == 0   ? expand_stored(&stream)
                          : type == 1 ? expand_fixed(&stream)
                          : type == 2 ? expand_dynamic(&stream)
                                      : "holds a zlib stream with a block of an undefined type";
    if (refusal != NULL) {
      *problem = refusal;
      return false;
    }
  }

  /* The checksum begins at the next whole byte. */
  if (stream.length - stream.at < 4) {
    *problem = ENDS_EARLY;
    return false;
  }
  uint32_t stored_sum = (uint32_t)in[stream.at] << 24 | (uint32_t)in[stream.at + 1] << 16 |
                        (uint32_t)in[stream.at + 2] << 8 | in[stream.at + 3];
  if (stream.at + 4 != length) {
    *problem = "holds a zlib stream with bytes after its end";
    return false;
  }
  if (stream.produced != size) {
    *problem = "holds a zlib stream that expands to fewer bytes than it should";
    return false;
  }
  if (adler32(out, size) != stored_sum) {
    *problem = "holds a zlib stream whose checksum does not match what it expands to";
    return false;
  }
  return true;
}
