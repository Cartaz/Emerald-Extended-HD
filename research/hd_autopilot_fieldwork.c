/* SPDX-License-Identifier: MPL-2.0
 * Fieldwork build: joypad-only survey autopilots driving the original core.
 * SM_ZONE_NAV_FILE selects the generic zone agent, SM_AUTO_TARGET the
 * legacy Albanova/Route 101 frontier agent. Each needs an explicit report.
 */
#include "hd_autopilot.h"
#include "fieldwork_autopilot.h"
#include "fieldwork_zone_autopilot.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

struct SmAutopilot {
 SmAuto frontier;
 ZoneAuto zone;
};

static const char *env_value(const char *name) {
 const char *value = getenv(name);
 return value && *value ? value : NULL;
}

int sm_autopilot_check(void) {
 if (env_value("SM_ZONE_NAV_FILE")) {
  if (!env_value("SM_ZONE_AUTONAV_REPORT")) {
   fputs("Zone agent requires isolated report path\n", stderr);
   return 4;
  }
 } else if (env_value("SM_AUTO_TARGET") && !env_value("SM_AUTO_REPORT")) {
  fputs("Frontier agent requires SM_AUTO_REPORT\n", stderr);
  return 4;
 }
 return 0;
}

int sm_autopilot_start(SmAutopilot **out) {
 *out = NULL;
 const char *zone_nav = env_value("SM_ZONE_NAV_FILE");
 const char *target = env_value("SM_AUTO_TARGET");
 if (!zone_nav && !target) return 0;
 const int refused = sm_autopilot_check();
 if (refused) return refused;
 /* ZoneAuto holds large static maps: heap, never the stack. */
 SmAutopilot *a = calloc(1, sizeof(*a));
 if (!a) { fputs("Out of memory\n", stderr); return 3; }
 if (zone_nav) {
  const char *activation = getenv("SM_ZONE_ACTIVATE_FRAME");
  unsigned start = activation ? (unsigned)strtoul(activation, NULL, 10) : 300u;
  int status = zone_init(&a->zone, zone_nav, env_value("SM_ZONE_AUTONAV_REPORT"), start);
  if (status != 1) {
   fprintf(stderr, "ZONE_INIT_FAILED status=%d\n", status);
   zone_close(&a->zone); free(a); return 4;
  }
 } else {
  int status = sm_auto_init(&a->frontier, target, "data/fieldwork_outer_frontiers.csv",
                            env_value("SM_AUTO_REPORT"));
  if (status != 1) {
   fprintf(stderr, "AUTO_INIT_FAILED status=%d\n", status);
   sm_auto_close(&a->frontier); free(a); return 4;
  }
 }
 *out = a;
 return 0;
}

unsigned sm_autopilot_keys(const SmAutopilot *a, unsigned manual_keys) {
 if (!a) return manual_keys;
 if (a->zone.enabled) return a->zone.started ? (unsigned)a->zone.keys : manual_keys;
 return a->frontier.started ? (unsigned)a->frontier.keys : manual_keys;
}

void sm_autopilot_tick(SmAutopilot *a, struct mCore *core, unsigned frame) {
 if (!a) return;
 if (a->frontier.enabled) sm_auto_tick(&a->frontier, core, frame);
 if (a->zone.enabled) zone_tick(&a->zone, core, frame);
}

int sm_autopilot_view_allowed(const SmAutopilot *a, struct mCore *core) {
 return !a || !a->frontier.enabled || sm_auto_target_live(&a->frontier, core);
}

int sm_autopilot_done(const SmAutopilot *a) {
 return a && ((a->frontier.enabled && a->frontier.done) || (a->zone.enabled && a->zone.done));
}

int sm_autopilot_verified_start(const SmAutopilot *a) {
 return a && a->zone.enabled && a->zone.started &&
        strcmp(a->zone.reason, "verified_start_only") == 0;
}

void sm_autopilot_stop(SmAutopilot *a, unsigned frame) {
 if (!a) return;
 if (a->frontier.enabled) {
  if (!a->frontier.done) sm_auto_finish(&a->frontier, "frame_limit", frame, -1, -1);
  sm_auto_close(&a->frontier);
 }
 if (a->zone.enabled) {
  if (!a->zone.done) zone_finish(&a->zone, "frame_limit", frame, -1, -1);
  zone_close(&a->zone);
 }
 free(a);
}
