/* SPDX-License-Identifier: MPL-2.0
 * Headless, read-only mGBA experiment.
 * Consumes a verified personal GBA ROM from stdin, never a ROM path.
 * Outputs ONLY numerical frame fingerprints; no image, save, or ROM dump.
 */
#include <mgba/core/core.h>
#include <mgba-util/vfs.h>
#include <inttypes.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#define ROM_SIZE (16u * 1024u * 1024u)
#define WIDTH 240u
#define HEIGHT 160u
#define FRAMES 420u
#define PHASE(label) do { fprintf(stderr, "probe-stage:%s\n", label); fflush(stderr); } while (0)

static uint64_t fnv64(const void *src, size_t bytes) {
    const uint8_t *p = src;
    uint64_t h = UINT64_C(14695981039346656037);
    for (size_t i = 0; i < bytes; ++i) {
        h ^= p[i];
        h *= UINT64_C(1099511628211);
    }
    return h;
}

int main(void) {
    int rc = 1;
    uint8_t *rom = malloc(ROM_SIZE);
    color_t *pixels = NULL;
    struct mCore *core = NULL;
    int config_initialized = 0;
    struct VFile *vf = NULL;
    if (!rom) { fputs("Allocation failure\n", stderr); goto end; }
    if (fread(rom, 1, ROM_SIZE, stdin) != ROM_SIZE || fgetc(stdin) != EOF) {
        fputs("Invalid ROM byte count\n", stderr); goto end;
    }
    if (memcmp(rom + 0xAC, "BPEI", 4) != 0) {
        fputs("Unrecognized game code\n", stderr); goto end;
    }

    PHASE("input-verified");
    core = mCoreCreate(mPLATFORM_GBA);
    if (!core || !core->init(core)) {
        fputs("Failed to initialize GBA core\n", stderr); goto end;
    }
    PHASE("core-initialized");
    mCoreInitConfig(core, "emerald-hd-headless");
    config_initialized = 1;
    mCoreLoadConfig(core);
    PHASE("core-configured");
    unsigned width = 0, height = 0;
    core->desiredVideoDimensions(core, &width, &height);
    if (width != WIDTH || height != HEIGHT) {
        fputs("Unexpected emulated video size\n", stderr); goto end;
    }
    pixels = calloc((size_t)WIDTH * HEIGHT, sizeof(*pixels));
    if (!pixels) { fputs("Video allocation failed\n", stderr); goto end; }
    core->setVideoBuffer(core, pixels, WIDTH);
    PHASE("video-buffer-set");

    vf = VFileFromConstMemory(rom, ROM_SIZE);
    if (!vf) { fputs("Failed to open memory ROM\n", stderr); goto end; }
    if (!core->loadROM(core, vf)) {
        fputs("GBA core rejected ROM\n", stderr);
        vf->close(vf);
        vf = NULL;
        goto end;
    }
    PHASE("rom-loaded");
    /* loadROM transfers VFile ownership to mGBA. */
    vf = NULL;
    core->reset(core);
    PHASE("core-reset");
    char game_code[9] = {0};
    core->getGameCode(core, game_code);
    PHASE("game-code-fetched");
    if (memcmp(game_code, "AGB-BPEI", 8) != 0) {
        fputs("GBA core reported incorrect game code\n", stderr);
        goto end;
    }
    char report[2048];
    size_t report_pos = 0;
    int written = snprintf(report, sizeof report,
        "{\"platform\":\"GBA\",\"game_code\":\"BPEI\",\"resolution\":[240,160],\"frame_samples\":[");
    if (written < 0 || (size_t)written >= sizeof report) goto end;
    report_pos = (size_t)written;
    const unsigned samples[] = {1, 60, 180, 420};
    size_t next = 0;
    PHASE("frames-start");
    for (unsigned i = 1; i <= FRAMES; ++i) {
        core->runFrame(core);
        if (next < sizeof samples / sizeof *samples && samples[next] == i) {
            written = snprintf(report + report_pos, sizeof report - report_pos,
                "%s{\"requested_frame\":%u,\"emulator_frame_counter\":%u,"
                "\"native_frame_fnv64\":\"%016" PRIx64 "\"}",
                next ? "," : "", i, core->frameCounter(core),
                fnv64(pixels, (size_t)WIDTH * HEIGHT * sizeof *pixels));
            if (written < 0 || (size_t)written >= sizeof report - report_pos) goto end;
            report_pos += (size_t)written;
            ++next;
        }
    }
    PHASE("frames-complete");
    written = snprintf(report + report_pos, sizeof report - report_pos,
        "],\"rom_written_to_disk\":false,\"pixel_dumped\":false,"
        "\"note\":\"Headless mGBA boot only; no overworld camera position yet\"}");
    if (written < 0 || (size_t)written >= sizeof report - report_pos) goto end;
    /* A single, tagged line survives arbitrary mGBA stdout logging. */
    fprintf(stderr, "probe-result:%s\n", report);
    fflush(stderr);
    rc = 0;
end:
    /* The core owns its VFile after a successful loadROM. */
    if (core) {
        if (config_initialized) mCoreConfigDeinit(&core->config);
        core->deinit(core);
    }
    if (vf) vf->close(vf);
    if (rom) { memset(rom, 0, ROM_SIZE); free(rom); }
    if (pixels) { memset(pixels, 0, (size_t)WIDTH * HEIGHT * sizeof(*pixels)); free(pixels); }
    return rc;
}
