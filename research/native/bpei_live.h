/* SPDX-License-Identifier: MPL-2.0
 * Read-only live BPEI state through the stock mGBA bus (layout in bpei_ram.h).
 */
#ifndef SMERALDO_BPEI_LIVE_H
#define SMERALDO_BPEI_LIVE_H
#include <mgba/core/core.h>
#include "bpei_ram.h"

/* Current SaveBlock1 address, or 0 when the pointer is not trustworthy. */
static inline uint32_t bpei_live_saveblock1(struct mCore *core) {
 if (!core || !core->busRead32) return 0u;
 const uint32_t address = core->busRead32(core, BPEI_SAVEBLOCK1_PTR_SLOT);
 return bpei_saveblock1_valid(address) ? address : 0u;
}

static inline unsigned bpei_live_u16(struct mCore *core, uint32_t address) {
 return core->busRead8(core, address) | ((unsigned)core->busRead8(core, address + 1u) << 8);
}

/* Player map and metatile position from SaveBlock1; 0 when implausible. */
static inline int bpei_live_player_location(struct mCore *core, int *group,
                                            int *number, int *x, int *y) {
 if (!core || !core->busRead8 || !group || !number || !x || !y) return 0;
 const uint32_t save = bpei_live_saveblock1(core);
 if (!save) return 0;
 const unsigned px = bpei_live_u16(core, save + BPEI_SAVEBLOCK1_POS_X);
 const unsigned py = bpei_live_u16(core, save + BPEI_SAVEBLOCK1_POS_Y);
 const unsigned pg = core->busRead8(core, save + BPEI_SAVEBLOCK1_MAP_GROUP);
 const unsigned pn = core->busRead8(core, save + BPEI_SAVEBLOCK1_MAP_NUMBER);
 if (px >= BPEI_MAX_PLAYER_COORD || py >= BPEI_MAX_PLAYER_COORD ||
     pg >= BPEI_MAP_GROUPS || pn >= BPEI_MAX_MAPS_PER_GROUP) return 0;
 *group = (int)pg; *number = (int)pn; *x = (int)px; *y = (int)py;
 return 1;
}
#endif
