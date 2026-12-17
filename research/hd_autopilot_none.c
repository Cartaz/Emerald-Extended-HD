/* SPDX-License-Identifier: MPL-2.0
 * Game build: no fieldwork autopilot. An autopilot request is refused
 * loudly so a fieldwork runner pointed at the game binary cannot silently
 * record a manual, idle session as a survey.
 */
#include "hd_autopilot.h"
#include <stdio.h>
#include <stdlib.h>

static int requested(const char *name) {
 const char *value = getenv(name);
 return value && *value;
}

int sm_autopilot_check(void) {
 if (requested("SM_ZONE_NAV_FILE") || requested("SM_AUTO_TARGET")) {
  fputs("Autopilot requested, but this is the game binary: use SmeraldoHD_Fieldwork\n", stderr);
  return 4;
 }
 return 0;
}
int sm_autopilot_start(SmAutopilot **out) {
 *out = NULL;
 return sm_autopilot_check();
}
unsigned sm_autopilot_keys(const SmAutopilot *a, unsigned manual_keys) { (void)a; return manual_keys; }
void sm_autopilot_tick(SmAutopilot *a, struct mCore *core, unsigned frame) { (void)a; (void)core; (void)frame; }
int sm_autopilot_view_allowed(const SmAutopilot *a, struct mCore *core) { (void)a; (void)core; return 1; }
int sm_autopilot_done(const SmAutopilot *a) { (void)a; return 0; }
int sm_autopilot_verified_start(const SmAutopilot *a) { (void)a; return 0; }
void sm_autopilot_stop(SmAutopilot *a, unsigned frame) { (void)a; (void)frame; }
