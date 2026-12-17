/* SPDX-License-Identifier: MPL-2.0
 * Single owner of the Italian BPEI RAM layout read by the HD presentation and
 * the QA probes. Pure data: no mGBA dependency, so raw-memory observers can
 * share it. Live readers that use the mGBA core are in bpei_live.h.
 *
 * Addresses were observed on the user's BPEI ROM in stock mGBA 0.10.5
 * (November 2026 replays). The English pokeemerald layout alone is not proof
 * of an Italian address. Nothing here writes emulated memory.
 */
#ifndef SMERALDO_BPEI_RAM_H
#define SMERALDO_BPEI_RAM_H
#include <stdint.h>

/* IWRAM slot holding gSaveBlock1Ptr. */
#define BPEI_SAVEBLOCK1_PTR_SLOT 0x03005D8Cu
/* SaveBlock1 relocates inside this EWRAM window (offsets 0, -12, +40 seen
 * during real wild encounters); never trust a fixed physical address. */
#define BPEI_SAVEBLOCK1_MIN 0x020259B8u
#define BPEI_SAVEBLOCK1_MAX 0x02025AB8u
/* SaveBlock1 fields: s16 pos.x, s16 pos.y, then the current map group/number. */
#define BPEI_SAVEBLOCK1_POS_X 0x00u
#define BPEI_SAVEBLOCK1_POS_Y 0x02u
#define BPEI_SAVEBLOCK1_MAP_GROUP 0x04u
#define BPEI_SAVEBLOCK1_MAP_NUMBER 0x05u
/* SaveBlock1.objectEventTemplates[64]: the copy TrySpawnObjectEvents respawns
 * culled actors from, which scripts may move or retype at runtime. Entries are
 * ROM ObjectEventTemplates (fields below). On 17 December 2026 the copies on maps 4:5
 * (Z08 seed) and 10:5 (league seed) equalled the ROM bytes, 9/9 entries. */
#define BPEI_SAVEBLOCK1_OBJECT_TEMPLATES 0xC70u
#define BPEI_OBJECT_TEMPLATE_SIZE 0x18u
#define BPEI_OBJECT_TEMPLATE_COUNT 64u
#define BPEI_OBJECT_TEMPLATE_LOCAL_ID 0x00u
#define BPEI_OBJECT_TEMPLATE_GRAPHICS_ID 0x01u
#define BPEI_OBJECT_TEMPLATE_X 0x04u
#define BPEI_OBJECT_TEMPLATE_Y 0x06u
#define BPEI_OBJECT_TEMPLATE_MOVEMENT_TYPE 0x09u
#define BPEI_OBJECT_TEMPLATE_FLAG_ID 0x14u

/* gObjectEvents[16] and gSprites[64]. */
#define BPEI_OBJECT_EVENTS 0x02037350u
#define BPEI_OBJECT_EVENT_COUNT 16u
#define BPEI_OBJECT_EVENT_SIZE 0x24u
#define BPEI_SPRITES 0x02020630u
#define BPEI_SPRITE_SIZE 0x44u
#define BPEI_SPRITE_COUNT 64u

/* gMain (IWRAM 0x030022C0), struct Main per pokeemerald include/main.h:
 * callback2 at +0x004, inBattle is bit 1 of the byte at +0x439. */
#define BPEI_GMAIN_CALLBACK2 0x030022C4u
#define BPEI_GMAIN_IN_BATTLE_BYTE 0x030026F9u
#define BPEI_GMAIN_IN_BATTLE_MASK 0x02u
/* CB2_Overworld in the BPEI ROM (Thumb bit stripped). */
#define BPEI_CB2_OVERWORLD 0x08085E70u

/* Map identifiers in the BPEI header table: 34 groups, at most 108 maps per
 * group (group 24 holds numbers 0..107 in data/Inventario_518_mappe). */
#define BPEI_MAP_GROUPS 34u
#define BPEI_MAX_MAPS_PER_GROUP 108u
/* Map coordinates fit the largest layout plus the 7-metatile camera margin. */
#define BPEI_MAX_PLAYER_COORD 160u

static inline int bpei_saveblock1_valid(uint32_t address) {
 return address >= BPEI_SAVEBLOCK1_MIN && address <= BPEI_SAVEBLOCK1_MAX &&
        ((address - 0x02000000u) & 3u) == 0u;
}
#endif
