/* SPDX-License-Identifier: MPL-2.0
 * Verify the exact original Italian BPEI ROM before dereferencing offsets.
 * Presentation-only; never changes ROM, SRAM or emulated game memory.
 */
#ifndef SMERALDO_BPEI_IDENTITY_H
#define SMERALDO_BPEI_IDENTITY_H
#include <stddef.h>
#include <stdint.h>
int sm_bpei_rom_verified(const uint8_t *rom, size_t size);
#endif
