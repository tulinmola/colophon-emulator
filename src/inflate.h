/*
 * inflate.h — DEFLATE undone: a zlib stream expanded into a buffer the
 * caller gives, for the snapshot formats that compress with zlib.
 *
 * A zlib stream is two bytes of header, a run of DEFLATE blocks and the
 * Adler-32 of what they expand to (RFC 1950). Each block is stored as it
 * was, or coded with Huffman codes, the fixed ones RFC 1951 gives or ones
 * the block describes first, into literal bytes and copies of what came
 * before (RFC 1951). The whole stream is expanded at once, into exactly the
 * room the caller asks for: a stream that expands to more or to less is
 * refused, as is one that ends early, one whose checksum does not match, one
 * with bytes after its end, and every malformation Mark Adler's puff names —
 * a block of type 3, a stored block whose length its complement denies, a
 * description of more codes than DEFLATE uses, an incomplete or over-full
 * code for code lengths, a length repeated before any is given or past the
 * last code, a literal or distance code over-full, or incomplete unless it is
 * a single code of one bit (which RFC 1951 allows a distance code, and puff a
 * literal and length code too), no end-of-block code, a code the block does
 * not define, and a copy from before the start. A header naming a method
 * other than DEFLATE, a window larger than DEFLATE's, or a preset dictionary
 * is refused too, and so is a header that fails its own check. The window a
 * header names is not held against the distances its copies reach.
 *
 * There is no allocation here, and no I/O: the tables are built on the
 * stack, about two and a half kilobytes of it, and the output is the window
 * the copies reach back into.
 *
 * Sources:
 * - RFC 1950, "ZLIB Compressed Data Format Specification version 3.3" (P.
 *   Deutsch, J-L. Gailly, 1996), https://www.rfc-editor.org/rfc/rfc1950.txt
 *   — the header: CM 8 for deflate, CINFO "Values of CINFO above 7 are not
 *   allowed", "The FCHECK value must be such that CMF and FLG, when viewed
 *   as a 16-bit unsigned integer stored in MSB order (CMF*256 + FLG), is a
 *   multiple of 31", FDICT; and the Adler-32, "stored as s2*65536 + s1 in
 *   most-significant-byte first (network) order".
 * - RFC 1951, "DEFLATE Compressed Data Format Specification version 1.3" (P.
 *   Deutsch, 1996), https://www.rfc-editor.org/rfc/rfc1951.txt — the
 *   blocks, the bit order ("Data elements are packed into bytes in order of
 *   increasing bit number"; Huffman codes "packed starting with the
 *   most-significant bit of the code"), canonical codes from code lengths,
 *   the fixed codes, the dynamic block's code for code lengths and its
 *   order, the length and distance tables.
 * - Mark Adler's puff.c, version 2.3, zlib's contrib/puff,
 *   https://github.com/madler/zlib/blob/a28e8d5acad59823917e4e556a87584a803ac15e/contrib/puff/puff.c
 *   — "written to be an unambiguous way to specify the deflate format": its
 *   eleven errors are the malformations refused here, and its rule that an
 *   incomplete code is "ok only for single length 1 code".
 */
#ifndef COLOPHON_INFLATE_H
#define COLOPHON_INFLATE_H

#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>

/* Expand the zlib stream of `length` bytes at `in` into exactly `size`
 * bytes at `out`. Returns false having pointed `problem` at a sentence saying
 * what is wrong with the stream; what `out` then holds is unspecified. */
bool inflate_zlib(const uint8_t *in, size_t length, uint8_t *out, size_t size,
                  const char **problem);

#endif
