/*
 * docs_examples — what the C examples in docs/ take for granted.
 *
 * A page shows a call and not the host around it. `make docs-check` sets
 * every example after these declarations and compiles it without running
 * it, so a signature cannot change and leave a page showing the old one.
 */
#ifndef COLOPHON_DOCS_EXAMPLES_H
#define COLOPHON_DOCS_EXAMPLES_H

#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>

#include "cpc.h"
#include "spectrum.h"
#include "z80.h"

extern cpc_t cpc;
extern spectrum_t spectrum;
extern uint64_t pins;

extern uint8_t *ram;
extern uint32_t ram_size;
extern const uint8_t *lower_rom;
extern const uint8_t *basic_rom;
extern const uint8_t *rom;
extern uint8_t *framebuffer;

extern uint32_t *writes;

#endif
