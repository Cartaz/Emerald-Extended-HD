/* SPDX-License-Identifier: MPL-2.0
 * Original mGBA blip-channel playback + host-only frame pacing.
 *
 * Call start once after mGBA reset, frame once after each core->runFrame
 * and stop before core->deinit. The game clock, audio generation and SRAM
 * are never changed. A missing audio device does not stop emulation.
 */
#ifndef SMERALDO_HD_HOST_AV_H
#define SMERALDO_HD_HOST_AV_H
#include <mgba/core/core.h>
#include <stdint.h>

typedef struct SmHostAV SmHostAV;

/* realtime=0 is the deterministic headless default. probe_audio=1
 * exercises the real playback path with SDL_AUDIODRIVER=dummy during QA. */
SmHostAV *sm_host_av_start(struct mCore *core, int realtime, int probe_audio);
void sm_host_av_frame(SmHostAV *host);
void sm_host_av_stop(SmHostAV *host);

#endif
