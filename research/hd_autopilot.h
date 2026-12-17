/* SPDX-License-Identifier: MPL-2.0
 * Optional fieldwork autopilot for the HD runtime.
 *
 * An autopilot drives the ORIGINAL core only through standard joypad input
 * (see fieldwork_autopilot.h and fieldwork_zone_autopilot.h). The game
 * binary links hd_autopilot_none.c, which carries no autopilot code and
 * refuses any autopilot request; the fieldwork binary links
 * hd_autopilot_fieldwork.c. Every function accepts NULL, meaning "no
 * autopilot": manual input, view allowed, never done.
 */
#ifndef SMERALDO_HD_AUTOPILOT_H
#define SMERALDO_HD_AUTOPILOT_H
#include <mgba/core/core.h>

typedef struct SmAutopilot SmAutopilot;

/* Validates an autopilot request (SM_ZONE_NAV_FILE or SM_AUTO_TARGET) from
 * the environment without touching any file: call it before any window,
 * audio, save or output file is opened. Returns 0, or a process exit status
 * (> 0) after printing why it refused; the game build refuses every request. */
int sm_autopilot_check(void);
/* Starts the requested autopilot, which opens and truncates its report.
 * Returns 0 with *out NULL when none is requested, 0 with an instance when
 * started, or a process exit status (> 0) after printing why it failed. */
int sm_autopilot_start(SmAutopilot **out);
/* GBA key mask for this frame: the autopilot's once it has started. */
unsigned sm_autopilot_keys(const SmAutopilot *a, unsigned manual_keys);
void sm_autopilot_tick(SmAutopilot *a, struct mCore *core, unsigned frame);
/* Whether the HD view may register a camera this frame. */
int sm_autopilot_view_allowed(const SmAutopilot *a, struct mCore *core);
int sm_autopilot_done(const SmAutopilot *a);
/* Zone agent reached a verified original-game start (save export gate). */
int sm_autopilot_verified_start(const SmAutopilot *a);
/* Records an unfinished run as frame_limit, closes reports, frees. */
void sm_autopilot_stop(SmAutopilot *a, unsigned frame);
#endif
