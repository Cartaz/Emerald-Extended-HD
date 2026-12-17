/* SPDX-License-Identifier: MPL-2.0
 * ROM-only renderer for original Italian Pokémon Emerald BPEI.
 * No game assets are embedded; reads a ROM buffer supplied by the caller.
 * Produces map-only pixels, not sprites, connections or animations.
 */
#ifndef SMERALDO_HD_ROM_MAP_H
#define SMERALDO_HD_ROM_MAP_H
#include <stddef.h>
#include <stdint.h>
#ifdef __cplusplus
extern "C" {
#endif
/* Return 0 on success, negative on error. output is RGBA8888, stride bytes.
 * layout_offset is ROM-relative. center coordinates are pixel coordinates in
 * this map, NOT GBA screen coordinates. No ROM bytes are modified.
 */
int emerald_map_render(const uint8_t* rom, size_t rom_size,
        size_t layout_offset, int center_x, int center_y,
        uint8_t* output, size_t output_stride, unsigned width, unsigned height);
/* The GBA uses ACTIVE map tilesets when decoding copied metatile IDs from
 * its direct connections (pret/pokeemerald fieldmap.c). ROM bytes are read-only.
 */
int emerald_map_render_in_active_tileset(const uint8_t*rom,size_t rom_size,
        size_t connected_layout,size_t active_layout,int center_x,int center_y,
        uint8_t*output,size_t output_stride,unsigned width,unsigned height);

/* Stock active backup map: original 7 metatiles west/north/south and
 * 8 east. The extra eastern column is required by MAP_OFFSET_W=15. */
int emerald_map_render_active_backup_border(const uint8_t* rom,size_t rom_size,
 size_t layout_offset,int center_x,int center_y,uint8_t* output,
 size_t output_stride,unsigned width,unsigned height);

/* Top BG1 foreground pixels: transparent RGBA mask from the source ROM.
 * NORMAL and SPLIT metatiles use their second layer on BG1; COVERED does
 * not. Unknown/unsupported graphics cause a nonzero return, never guesses.
 */
int emerald_map_render_bg1_mask(const uint8_t*rom,size_t len,size_t layout,
 int center_x,int center_y,uint8_t*out,size_t pitch,unsigned w,unsigned h);

/* Alpha-transparent original BG1 for active 7/8-metatile backup and
 * direct connection strips, using the active map's tilesets. */
int emerald_map_render_bg1_active_backup_mask(const uint8_t*rom,size_t len,
 size_t layout,int cx,int cy,uint8_t*out,size_t pitch,unsigned w,unsigned h);
int emerald_map_render_bg1_in_active_tileset(const uint8_t*rom,size_t len,
 size_t linked_layout,size_t active_layout,int cx,int cy,
 uint8_t*out,size_t pitch,unsigned w,unsigned h);

/* Draw original 2x2 MapLayout.border metatiles in a finite band outside
 * a map. border_radius_metatiles = 0 gives the original black-outside
 * behavior. 7 is the vanilla MAP_OFFSET, the maximum supported band here.
 * Coordinates are layout-local; in the original backup map, +MAP_OFFSET
 * and the +1 phase in GetBorderBlockAt cancel (MAP_OFFSET=7).
 * This is decorative only; never changes collision, scripts or warps.
 */
int emerald_map_render_with_border(const uint8_t* rom, size_t rom_size,
        size_t layout_offset, int center_x, int center_y,
        uint8_t* output, size_t output_stride, unsigned width, unsigned height,
        unsigned border_radius_metatiles);

/* Resolve a MapHeader layout from the ROM map group table.
 * For the verified original BPEI SHA-1, the table is ROM-relative 0x4832BC.
 */
int emerald_map_layout_for_group(const uint8_t* rom, size_t rom_size,
        size_t group_table_offset, unsigned group, unsigned map,
        size_t* layout_offset);
#ifdef __cplusplus
}
#endif
#endif
