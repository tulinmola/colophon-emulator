/*
 * png_test — write a PNG, then read it back and insist it says the same.
 *
 * The reader is the tests' own, png_read.h, which says what it shares with
 * the writer and what it does not.
 */
#include <stdbool.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "png.h"
#include "png_read.h"
#include "test.h"

static const char *output_path;

/* The check value the CRC publishes for the string "123456789". If it
   fails, the reader is not evidence of anything. */
static void the_readers_crc_matches_its_published_value(void) {
  const uint8_t digits[] = "123456789";
  TEST_EQUAL(png_read_crc32(digits, 9, 0xFFFFFFFFu) ^ 0xFFFFFFFFu, 0xCBF43926u);
}

/* Write the pixels, read them back, insist every byte survived. Takes the
   pixels for its own and frees them. */
static void survives(uint8_t *pixels, uint32_t width, uint32_t height) {
  TEST_CHECK(png_write(output_path, pixels, width, height));
  uint32_t read_width = 0;
  uint32_t read_height = 0;
  char problem[256];
  uint8_t *read_back = png_read(output_path, &read_width, &read_height, problem, sizeof problem);
  if (read_back == NULL) {
    TEST_FAIL("%s", problem);
    free(pixels);
    return;
  }
  TEST_EQUAL(read_width, width);
  TEST_EQUAL(read_height, height);
  if (memcmp(pixels, read_back, (size_t)width * height * 3) != 0) {
    TEST_FAIL("the pixels read back differ from the ones written");
  }
  free(read_back);
  free(pixels);
}

/* Bytes that seldom repeat where a copy looks, so nearly every one is written
   as itself: Numerical Recipes' generator, its high byte taken, begun again
   for every picture so that none depends on the tests run before it. Each
   byte is at least `lowest`. */
static uint8_t *noise_pixels(uint32_t width, uint32_t height, uint8_t lowest) {
  uint32_t state = 0;
  uint8_t *pixels = malloc((size_t)width * height * 3);
  for (size_t index = 0; index < (size_t)width * height * 3; index++) {
    state = state * 1664525u + 1013904223u;
    pixels[index] = (uint8_t)(lowest + (state >> 24) % (256u - lowest));
  }
  return pixels;
}

static void a_gradient_survives(uint32_t width, uint32_t height) {
  uint8_t *pixels = malloc((size_t)width * height * 3);
  for (size_t index = 0; index < (size_t)width * height * 3; index++) {
    pixels[index] = (uint8_t)(index * 7 + index / 13);
  }
  survives(pixels, width, height);
}

static void a_single_pixel_survives(void) { a_gradient_survives(1, 1); }

static void a_small_image_survives(void) { a_gradient_survives(16, 9); }

static void a_screenshot_sized_image_survives(void) { a_gradient_survives(768, 544); }

static void noise_survives(void) { survives(noise_pixels(200, 200, 0), 200, 200); }

static long size_of_the_file(void) {
  FILE *file = fopen(output_path, "rb");
  if (file == NULL) {
    return -1;
  }
  fseek(file, 0, SEEK_END);
  long size = ftell(file);
  fclose(file);
  return size;
}

/* Every byte from 144 up, which the fixed codes give nine bits, and next to
   none a copy: nine bits for each eight is the most a picture can come to. The
   room the writer takes for itself is graded where a write past it shows,
   under the sanitizers. */
static void the_costliest_picture_survives(void) {
  uint32_t width = 200;
  uint32_t height = 200;
  survives(noise_pixels(width, height, 144), width, height);
  long pixel_bytes = (long)width * height * 3;
  long size = size_of_the_file();
  if (size < pixel_bytes + pixel_bytes / 9) {
    TEST_FAIL("the costliest %ux%u picture came to only %ld bytes", width, height, size);
  }
}

/* One colour, as a border is. Looking in both places such a picture comes
   to under 9000 bytes; looking only at the pixel before, or only at the row
   above, it comes to more. */
static void a_picture_of_one_colour_is_a_small_file(void) {
  uint32_t width = 768;
  uint32_t height = 544;
  uint8_t *pixels = malloc((size_t)width * height * 3);
  for (size_t index = 0; index < (size_t)width * height * 3; index += 3) {
    pixels[index] = 0x00;
    pixels[index + 1] = 0x00;
    pixels[index + 2] = 0x80;
  }
  survives(pixels, width, height);
  long size = size_of_the_file();
  if (size < 0 || size > 9000) {
    TEST_FAIL("a %ux%u picture of one colour came to %ld bytes", width, height, size);
  }
}

/* Row n repeats the row above for n bytes and then parts from it, and parts
   from it again on its last byte, so that no copy begins before the row
   does. With the filter byte every row begins with, row n's copy is n + 1
   bytes long: every length from 3 to 258, and then rows whose repeat is
   longer than one copy holds. */
static void a_copy_of_every_length_survives(void) {
  uint32_t width = 100;
  uint32_t height = 264;
  size_t row_bytes = (size_t)width * 3;
  uint8_t *pixels = noise_pixels(width, height, 0);
  for (uint32_t row = 1; row < height; row++) {
    uint8_t *above = pixels + (row - 1) * row_bytes;
    uint8_t *here = above + row_bytes;
    memcpy(here, above, row);
    here[row] = (uint8_t)~above[row];
    here[row_bytes - 1] = (uint8_t)~above[row_bytes - 1];
  }
  survives(pixels, width, height);
}

/* A row copied whole from the one above, which lies one byte more than
   three times the width back. RFC 1951 gives distances a code for each of
   30 ranges, and these are the narrowest and the widest picture whose row
   falls in each range a row can fall in; the last of them puts the row above
   at 32770, two bytes past the farthest a copy reaches. */
static void a_copy_from_every_distance_survives(void) {
  static const uint32_t widths[] = {1,    2,    3,    4,    5,    6,    7,    8,    10,    11,
                                    15,   16,   21,   22,   31,   32,   42,   43,   63,    64,
                                    85,   86,   127,  128,  170,  171,  255,  256,  341,   342,
                                    511,  512,  682,  683,  1023, 1024, 1365, 1366, 2047,  2048,
                                    2730, 2731, 4095, 4096, 5461, 5462, 8191, 8192, 10922, 10923};
  for (size_t index = 0; index < sizeof widths / sizeof widths[0]; index++) {
    uint32_t width = widths[index];
    uint8_t *pixels = noise_pixels(width, 3, 144);
    memcpy(pixels + (size_t)width * 3, pixels, (size_t)width * 3);
    survives(pixels, width, 3);
    /* Three rows of nine-bit bytes come to more than their pixels unless
       the second is copied from the first, which a copy reaches while a
       row, with its filter byte, is at most 32768 bytes. */
    long pixel_bytes = (long)width * 3 * 3;
    bool within_reach = 1 + width * 3 <= 32768;
    if (width >= 64 && (size_of_the_file() < pixel_bytes) != within_reach) {
      TEST_FAIL("three rows %u wide, the second the first again, came to %ld bytes", width,
                size_of_the_file());
    }
  }
}

/* Pixels in pairs, each pair unlike the one before it in all three bytes: a
   repeat of three bytes and no more, which is the shortest a copy may be.
   Written as copies the picture is smaller than its pixels; written as
   themselves, at nine bits a byte, it is larger. */
static void a_repeat_of_three_bytes_is_a_copy(void) {
  uint32_t width = 2000;
  uint8_t *pixels = malloc((size_t)width * 3);
  for (size_t pixel = 0; pixel < width; pixel++) {
    size_t pair = pixel / 2;
    pixels[pixel * 3] = (uint8_t)(144 + pair % 100);
    pixels[pixel * 3 + 1] = (uint8_t)(144 + pair * 7 % 100);
    pixels[pixel * 3 + 2] = (uint8_t)(144 + pair * 13 % 100);
  }
  survives(pixels, width, 1);
  if (size_of_the_file() >= (long)width * 3) {
    TEST_FAIL("pairs of pixels came to %ld bytes", size_of_the_file());
  }
}

int main(int argc, char **argv) {
  if (argc != 2) {
    fprintf(stderr, "usage: png_test FILE\n");
    return 1;
  }
  output_path = argv[1];
  TEST_RUN(the_readers_crc_matches_its_published_value);
  TEST_RUN(a_single_pixel_survives);
  TEST_RUN(a_small_image_survives);
  TEST_RUN(a_screenshot_sized_image_survives);
  TEST_RUN(noise_survives);
  TEST_RUN(the_costliest_picture_survives);
  TEST_RUN(a_picture_of_one_colour_is_a_small_file);
  TEST_RUN(a_copy_of_every_length_survives);
  TEST_RUN(a_copy_from_every_distance_survives);
  TEST_RUN(a_repeat_of_three_bytes_is_a_copy);
  remove(output_path);
  return TEST_REPORT("png");
}
