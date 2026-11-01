/* SPDX-License-Identifier: MPL-2.0
 * No Nintendo ROM or assets. Test C argument validation with synthetic bytes.
 */
#include <assert.h>
#include <stdint.h>
#include <stdio.h>
#include <string.h>
#include "emerald_map.h"
int main(void) {
    uint8_t fake[512] = {0};
    uint8_t output[16 * 16 * 4] = {0};
    size_t layout = 0;
    memcpy(fake + 0xAC, "BPEI", 4);
    assert(emerald_map_render(NULL, sizeof fake, 0, 0, 0, output, 64, 16, 16) < 0);
    assert(emerald_map_render(fake, sizeof fake, 0, 0, 0, output, 63, 16, 16) < 0);
    assert(emerald_map_render(fake, sizeof fake, 0, 0, 0, output, 64, 16, 16) < 0);
    assert(emerald_map_render(fake, sizeof fake, 0, 0, 0, output, 64, 0, 16) < 0);
    assert(emerald_map_layout_for_group(fake, sizeof fake, 0, 0, 0, &layout) < 0);
    puts("C renderer invalid-argument tests passed");
    return 0;
}
