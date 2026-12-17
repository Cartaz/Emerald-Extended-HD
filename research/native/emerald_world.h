/* SPDX-License-Identifier: MPL-2.0
 * BPEI ROM world geometry. No Nintendo assets embedded.
 * All positions are map-relative 16px metatiles, NEVER global world coords.
 */
#ifndef EMERALD_WORLD_H
#define EMERALD_WORLD_H
#include <stddef.h>
#include <stdint.h>
#define EM_WORLD_MAPS 518
#define EM_WORLD_GROUPS 34
#define EM_WORLD_PLACEMENTS 64
typedef struct {
 uint16_t group,number;
 uint8_t map_type;
 uint16_t width,height;
 size_t header,layout,connections;
 uint32_t connection_count;
} EmeraldWorldMap;
typedef struct {
 EmeraldWorldMap maps[EM_WORLD_MAPS];
 uint16_t group_start[EM_WORLD_GROUPS],group_count[EM_WORLD_GROUPS];
} EmeraldWorld;
typedef struct {
 uint16_t index;
 int32_t x,y; /* top-left of layout, relative to currently active map; pixels */
 uint8_t depth;
} EmeraldPlacement;
/* Parse and validate known BPEI map table. 0 success, negative invalid. */
int emerald_world_init(const uint8_t *rom,size_t len,EmeraldWorld *world);
int emerald_world_lookup(const EmeraldWorld *world,unsigned group,unsigned map);
/* Bounded local chart of reciprocal cardinal ROM connections. Only
 * layouts intersecting the requested rectangle enter the traversal.
 * conflicts reports inconsistent cycles or capacity exhaustion: callers
 * must fail closed instead of rendering a partial/first-path chart. */
int emerald_world_plan(const uint8_t *rom,size_t len,const EmeraldWorld *world,
 unsigned group,unsigned map,int camera_x,int camera_y,int view_w,int view_h,
 EmeraldPlacement *out,unsigned cap,unsigned *conflicts);
/* Native backup reference: only ACTIVE layout's 2x2 border and
 * direct connection strips of its MapHeader, exactly in recorded order.
 * Connected metatile IDs are rendered with the ACTIVE map's tilesets.
 * Periphery beyond the conservative 7-tile backup margin stays black.
 * The centered hardware 240x160 GBA display must still be overlaid by mGBA.
 * Returns 0 on success, negative on invalid/incomplete render. */
int emerald_world_draw_active(const uint8_t *rom,size_t len,
 const EmeraldWorld *world,unsigned active_group,unsigned active_number,
 int camera_x,int camera_y,unsigned view_w,unsigned view_h,
 uint8_t *out,uint8_t *scratch);

/* Expanded geographic presentation from a reciprocal local ROM chart.
 * Layouts take precedence over finite 7/8-metatile ROM borders.
 * Conflicting layouts/borders are unknown black. The padded chart covers
 * all finite border candidates, independent of the currently active map.
 * No global atlas, infinite terrain, game-state changes or cached pixels.
 * Hardware 240x160 semantics are preserved inside the original window.
 */
int emerald_world_draw_hd(const uint8_t *rom,size_t len,
 const EmeraldWorld *world,unsigned active_group,unsigned active_number,
 int camera_x,int camera_y,unsigned view_w,unsigned view_h,
 uint8_t *out,uint8_t *scratch);

/* Source of the logical ROM-stage background at each pixel. UNKNOWN_BLACK
 * means NO authenticated layout/border/connection geometry. A valid black
 * tile remains ROM_LAYOUT or CONNECTED_LAYOUT: color is not a validity bit.
 * The mGBA live 240x160 overlay, UI and sprites are applied AFTER this
 * stage and are not classified by this enum. */
enum EmeraldROMSource {
 EM_SOURCE_UNKNOWN_BLACK=0,
 EM_SOURCE_ACTIVE_LAYOUT=1,
 EM_SOURCE_ROM_BORDER=2,
 EM_SOURCE_CONNECTED_LAYOUT=3
};
/* One geometry owner for terrain AND foreground. If a destination pixel
 * selects a connected map, both layers use that map, even when its
 * terrain is black or BG1 alpha=0. Invalid geometry fails closed.
 * Each output is optional except one of terrain/bg1, and must not alias
 * scratch or the other output. provenance may be NULL; if present it must
 * hold view_w*view_h bytes. Neither provenance nor the ROM are mutated
 * outside their explicit output ownership.
 */
int emerald_world_draw_hd_layers(const uint8_t*rom,size_t len,
 const EmeraldWorld*world,unsigned group,unsigned number,
 int camera_x,int camera_y,unsigned view_w,unsigned view_h,
 uint8_t*terrain,uint8_t*bg1,uint8_t*provenance,uint8_t*scratch);

/* Original BG1 mask for foreground occlusion of external NPCs. RGBA
 * alpha=255 for ROM-authentic top background pixels, zero otherwise.
 * Uses precisely the same finite ROM geometry and local source plan as
 * emerald_world_draw_hd; never draws backgrounds on the GBA center. */
int emerald_world_draw_hd_bg1_mask(const uint8_t*rom,size_t len,
 const EmeraldWorld*world,unsigned group,unsigned number,int camera_x,
 int camera_y,unsigned view_w,unsigned view_h,uint8_t*out,uint8_t*scratch);

/* DIAGNOSTIC ONLY: legacy GLOBAL-ATLAS approximation. Stitches all placed
 * maps and their own borders, which is NOT stock-game fieldmap behavior.
 * NEVER select this mode for normal emulation or claim vanilla fidelity.
 */
/* Draws only original map pixels and their authentic connections into RGBA8888.
 * All pixels outside original maps remain opaque black. Active map drawn last.
 * Uses scratch of view_w*view_h*4 bytes. No additional gameplay geometry.
 */
int emerald_world_draw(const uint8_t *rom,size_t len,const EmeraldWorld *world,
 const EmeraldPlacement *placed,unsigned count,int camera_x,int camera_y,
 unsigned view_w,unsigned view_h,uint8_t *out,uint8_t *scratch);
#endif
