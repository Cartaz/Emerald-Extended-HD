/* Synthetic checks of the single BPEI RAM layout owner (no ROM, no save). */
#include "bpei_live.h"
#include <assert.h>
#include <stdio.h>
#include <string.h>

static uint32_t save_pointer;
static uint8_t save_block[8];
static uint32_t read8(struct mCore *core, uint32_t address) {
 (void)core;
 if (address >= save_pointer && address < save_pointer + sizeof save_block)
  return save_block[address - save_pointer];
 return 0u;
}
static uint32_t read32(struct mCore *core, uint32_t address) {
 (void)core;
 return address == BPEI_SAVEBLOCK1_PTR_SLOT ? save_pointer : 0u;
}
static void place(uint32_t pointer, unsigned x, unsigned y, unsigned group, unsigned number) {
 save_pointer = pointer;
 memset(save_block, 0, sizeof save_block);
 save_block[0] = (uint8_t)x; save_block[1] = (uint8_t)(x >> 8);
 save_block[2] = (uint8_t)y; save_block[3] = (uint8_t)(y >> 8);
 save_block[4] = (uint8_t)group; save_block[5] = (uint8_t)number;
}
static int locate(struct mCore *core, int *g, int *n, int *x, int *y) {
 return bpei_live_player_location(core, g, n, x, y);
}

int main(void) {
 struct mCore core;
 memset(&core, 0, sizeof core);
 core.busRead8 = read8;
 core.busRead32 = read32;
 int g = -1, n = -1, x = -1, y = -1;

 place(0x020259B8u, 9, 12, 0, 9); /* Albanova */
 assert(locate(&core, &g, &n, &x, &y) && g == 0 && n == 9 && x == 9 && y == 12);
 /* SaveBlock1 relocated within the observed window (+40). */
 place(0x020259B8u + 40u, 3, 4, 0, 16);
 assert(bpei_live_saveblock1(&core) == 0x020259B8u + 40u);
 assert(locate(&core, &g, &n, &x, &y) && n == 16);
 /* Group 24 holds maps 0..107: the former "number < 80" bound rejected
  * real dungeon maps 24:80..107 and 26:80..88. */
 place(0x020259B8u, 5, 5, 24, 107);
 assert(locate(&core, &g, &n, &x, &y) && g == 24 && n == 107);
 place(0x020259B8u, 5, 5, 26, 88);
 assert(locate(&core, &g, &n, &x, &y) && g == 26 && n == 88);

 /* Fail closed on untrustworthy pointers or implausible values. */
 place(0x020259B8u - 4u, 1, 1, 0, 9);
 assert(!bpei_live_saveblock1(&core) && !locate(&core, &g, &n, &x, &y));
 place(0x02025AB8u + 4u, 1, 1, 0, 9);
 assert(!locate(&core, &g, &n, &x, &y));
 place(0x020259B8u + 2u, 1, 1, 0, 9); /* misaligned */
 assert(!locate(&core, &g, &n, &x, &y));
 place(0x020259B8u, 1, 1, 24, 108);
 assert(!locate(&core, &g, &n, &x, &y));
 place(0x020259B8u, 1, 1, 34, 0);
 assert(!locate(&core, &g, &n, &x, &y));
 place(0x020259B8u, 160, 1, 0, 9);
 assert(!locate(&core, &g, &n, &x, &y));
 assert(!locate(NULL, &g, &n, &x, &y));

 puts("BPEI RAM layout tests passed");
 return 0;
}
