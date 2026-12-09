/*
 * png.c — chunks, two checksums, and a deflate that looks in two places.
 */
#include "png.h"

#include <stdio.h>
#include <stdlib.h>
#include <string.h>

static uint32_t crc32_of(const uint8_t *data, size_t length, uint32_t crc) {
  for (size_t index = 0; index < length; index++) {
    crc ^= data[index];
    for (int bit = 0; bit < 8; bit++) {
      /* The polynomial the PNG specification prints, reflected. */
      crc = (crc & 1) ? (0xEDB88320u ^ (crc >> 1)) : (crc >> 1);
    }
  }
  return crc;
}

static uint32_t adler32_of(const uint8_t *data, size_t length) {
  uint32_t low = 1;
  uint32_t high = 0;
  for (size_t index = 0; index < length; index++) {
    low = (low + data[index]) % 65521;
    high = (high + low) % 65521;
  }
  return (high << 16) | low;
}

static void put_be32(uint8_t *out, uint32_t value) {
  out[0] = (uint8_t)(value >> 24);
  out[1] = (uint8_t)(value >> 16);
  out[2] = (uint8_t)(value >> 8);
  out[3] = (uint8_t)value;
}

static bool write_chunk(FILE *file, const char *type, const uint8_t *data, size_t length) {
  uint8_t header[8];
  put_be32(header, (uint32_t)length);
  memcpy(header + 4, type, 4);
  uint32_t crc = crc32_of(header + 4, 4, 0xFFFFFFFFu);
  crc = crc32_of(data, length, crc) ^ 0xFFFFFFFFu;
  uint8_t trailer[4];
  put_be32(trailer, crc);
  /* IEND carries nothing, and fwrite may not be handed a null pointer even
     for no bytes. */
  return fwrite(header, 1, 8, file) == 8 &&
         (length == 0 || fwrite(data, 1, length, file) == length) &&
         fwrite(trailer, 1, 4, file) == 4;
}

/* The deflate stream being written, and the bits of it not yet a whole byte.
   Bits fill each byte from its low end (RFC 1951 3.1.1). */
typedef struct {
  uint8_t *bytes;
  size_t length;
  uint32_t pending;
  int pending_count;
} deflate_t;

static void put_bits(deflate_t *deflate, uint32_t value, int count) {
  deflate->pending |= value << deflate->pending_count;
  deflate->pending_count += count;
  while (deflate->pending_count >= 8) {
    deflate->bytes[deflate->length++] = (uint8_t)deflate->pending;
    deflate->pending >>= 8;
    deflate->pending_count -= 8;
  }
}

/* A Huffman code goes in from its high bit, where everything else goes in
   from its low one (RFC 1951 3.1.1). */
static void put_code(deflate_t *deflate, uint32_t code, int length) {
  uint32_t reversed = 0;
  for (int bit = 0; bit < length; bit++) {
    reversed = (reversed << 1) | ((code >> bit) & 1);
  }
  put_bits(deflate, reversed, length);
}

#define END_OF_BLOCK 256
#define FIRST_LENGTH_SYMBOL 257

/* A literal byte, the end of the block or a copy's length, in the fixed code
   RFC 1951 3.2.6 tabulates. */
static void put_symbol(deflate_t *deflate, uint32_t symbol) {
  if (symbol < 144) {
    put_code(deflate, 0x030 + symbol, 8);
  } else if (symbol < 256) {
    put_code(deflate, 0x190 + (symbol - 144), 9);
  } else if (symbol < 280) {
    put_code(deflate, symbol - 256, 7);
  } else {
    put_code(deflate, 0x0C0 + (symbol - 280), 8);
  }
}

#define SHORTEST_COPY 3
#define LONGEST_COPY 258
#define FARTHEST_COPY 32768

/* The shortest length and the nearest distance each code stands for, and how
   many bits follow it to say which of its own is meant (RFC 1951 3.2.5). */
static const uint16_t length_base[29] = {3,  4,  5,  6,   7,   8,   9,   10,  11, 13,
                                         15, 17, 19, 23,  27,  31,  35,  43,  51, 59,
                                         67, 83, 99, 115, 131, 163, 195, 227, 258};
static const uint8_t length_extra_bits[29] = {0, 0, 0, 0, 0, 0, 0, 0, 1, 1, 1, 1, 2, 2, 2,
                                              2, 3, 3, 3, 3, 4, 4, 4, 4, 5, 5, 5, 5, 0};
static const uint16_t distance_base[30] = {
    1,   2,   3,   4,   5,   7,    9,    13,   17,   25,   33,   49,   65,    97,    129,
    193, 257, 385, 513, 769, 1025, 1537, 2049, 3073, 4097, 6145, 8193, 12289, 16385, 24577};
static const uint8_t distance_extra_bits[30] = {0, 0, 0,  0,  1,  1,  2,  2,  3,  3,
                                                4, 4, 5,  5,  6,  6,  7,  7,  8,  8,
                                                9, 9, 10, 10, 11, 11, 12, 12, 13, 13};

static void put_copy(deflate_t *deflate, size_t length, size_t distance) {
  int length_code = 28;
  while (length_base[length_code] > length) {
    length_code--;
  }
  put_symbol(deflate, FIRST_LENGTH_SYMBOL + (uint32_t)length_code);
  put_bits(deflate, (uint32_t)(length - length_base[length_code]), length_extra_bits[length_code]);
  int distance_code = 29;
  while (distance_base[distance_code] > distance) {
    distance_code--;
  }
  put_code(deflate, (uint32_t)distance_code, 5);
  put_bits(deflate, (uint32_t)(distance - distance_base[distance_code]),
           distance_extra_bits[distance_code]);
}

/* How many bytes from `at` on repeat the bytes `distance` before them. A copy
   may run on into what it has itself just written, which is how a run of one
   colour is copied from the pixel before. */
static size_t repeat_length(const uint8_t *raw, size_t size, size_t at, size_t distance) {
  if (distance > at || distance > FARTHEST_COPY) {
    return 0;
  }
  size_t length = 0;
  while (length < LONGEST_COPY && at + length < size &&
         raw[at + length] == raw[at + length - distance]) {
    length++;
  }
  return length;
}

bool png_write(const char *path, const uint8_t *pixels, uint32_t width, uint32_t height) {
  /* Each row is prefixed with its filter type, which is always none. */
  size_t row_size = (size_t)width * 3 + 1;
  size_t raw_size = row_size * height;
  uint8_t *raw = malloc(raw_size);
  if (raw == NULL) {
    fprintf(stderr, "cannot hold %zu bytes of image\n", raw_size);
    return false;
  }
  for (uint32_t row = 0; row < height; row++) {
    raw[row * row_size] = 0;
    memcpy(raw + row * row_size + 1, pixels + (size_t)row * width * 3, (size_t)width * 3);
  }

  /* A zlib header, one block in the fixed codes, then Adler-32. The room is
     for the costliest picture: a byte that finds no copy takes nine bits at
     most (RFC 1951 3.2.6) and a copy fewer for each of its bytes, 25 at most
     for the shortest, of three; the three bytes more hold the block's three
     bits of header, the seven of its end and what the division drops. Only
     two places are tried for a copy, the pixel before and the byte above: a
     machine's picture is runs of one colour and rows like the row before. */
  size_t stream_size = 2 + raw_size + raw_size / 8 + 3 + 4;
  uint8_t *stream = malloc(stream_size);
  if (stream == NULL) {
    free(raw);
    fprintf(stderr, "cannot hold %zu bytes of stream\n", stream_size);
    return false;
  }
  stream[0] = 0x78; /* deflate, 32K window */
  stream[1] = 0x01; /* no preset dictionary, check bits to suit */
  deflate_t deflate = {.bytes = stream, .length = 2};
  put_bits(&deflate, 1, 1); /* the last block */
  put_bits(&deflate, 1, 2); /* in the fixed codes */
  for (size_t at = 0; at < raw_size;) {
    size_t beside = repeat_length(raw, raw_size, at, 3);
    size_t above = repeat_length(raw, raw_size, at, row_size);
    size_t length = above > beside ? above : beside;
    if (length < SHORTEST_COPY) {
      put_symbol(&deflate, raw[at]);
      at++;
    } else {
      put_copy(&deflate, length, above > beside ? row_size : 3);
      at += length;
    }
  }
  put_symbol(&deflate, END_OF_BLOCK);
  put_bits(&deflate, 0, 7); /* out to a whole byte */
  size_t written = deflate.length;
  put_be32(stream + written, adler32_of(raw, raw_size));
  written += 4;
  free(raw);

  uint8_t header[13];
  put_be32(header, width);
  put_be32(header + 4, height);
  header[8] = 8;  /* bits per sample */
  header[9] = 2;  /* colour type: truecolour */
  header[10] = 0; /* compression: deflate */
  header[11] = 0; /* filtering: the standard set */
  header[12] = 0; /* interlacing: none */

  static const uint8_t signature[8] = {0x89, 'P', 'N', 'G', '\r', '\n', 0x1A, '\n'};
  FILE *file = fopen(path, "wb");
  if (file == NULL) {
    free(stream);
    fprintf(stderr, "cannot open %s for writing\n", path);
    return false;
  }
  bool ok = fwrite(signature, 1, 8, file) == 8 && write_chunk(file, "IHDR", header, 13) &&
            write_chunk(file, "IDAT", stream, written) && write_chunk(file, "IEND", NULL, 0);
  free(stream);
  if (fclose(file) != 0) {
    ok = false;
  }
  if (!ok) {
    fprintf(stderr, "cannot write %s\n", path);
  }
  return ok;
}
