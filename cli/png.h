/*
 * png.h — a PNG writer, the little of one we need.
 *
 * Eight-bit RGB, no interlacing, no filtering, and a deflate that copies
 * from two places only, the pixel before and the row above, in the fixed
 * codes. That is most of what a machine's picture repeats: a 6128's boot
 * screen, 768 by 544, comes to 13KB, a hundredth of its pixels' bytes and
 * four times what zlib makes of it.
 *
 * Sources:
 * - "Portable Network Graphics (PNG) Specification (Third Edition)",
 *   https://www.w3.org/TR/png-3/ — the signature, the chunk layout, the
 *   CRC-32 the chunks carry, and IHDR/IDAT/IEND.
 * - RFC 1950, https://www.rfc-editor.org/rfc/rfc1950 — the zlib wrapper
 *   IDAT holds, and its Adler-32.
 * - RFC 1951, https://www.rfc-editor.org/rfc/rfc1951 — deflate: the order
 *   bits and codes are packed in (3.1.1), the codes for a copy's length and
 *   distance (3.2.5), and the fixed codes, the only ones we write (3.2.6).
 */
#ifndef COLOPHON_PNG_H
#define COLOPHON_PNG_H

#include <stdbool.h>
#include <stdint.h>

/* Write `width` by `height` pixels, three bytes each in red, green, blue
 * order, row by row from the top. Returns false if the file could not be
 * written, having reported why. */
bool png_write(const char *path, const uint8_t *pixels, uint32_t width, uint32_t height);

#endif
