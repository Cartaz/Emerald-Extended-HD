/* SPDX-License-Identifier: MPL-2.0
 * Authenticated read-only scene witness for the retail Italian BPEI ROM.
 * ROM SHA-1 1692db322400c3141c5de2db38469913ceb1f4d4.
 *
 * gMain and CB2_Overworld are independently documented for this EXACT ROM
 * by signature-ported symbols. struct Main offsets follow original
 * pokeemerald include/main.h. The main executable enforces ROM SHA-1
 * before calling this probe. Never write to emulated memory.
 */
#ifndef SMERALDO_HD_BPEI_SCENE_WITNESS_H
#define SMERALDO_HD_BPEI_SCENE_WITNESS_H
#include <mgba/core/core.h>
#include "bpei_ram.h"
#include <stdint.h>
typedef struct {
 uint32_t callback2;
 unsigned valid,overworld,battle;
} SmBpeiSceneWitness;

static SmBpeiSceneWitness sm_bpei_scene_witness(struct mCore*core) {
 SmBpeiSceneWitness w={0};
 if(!core||!core->busRead32||!core->busRead8)return w;
 w.callback2=core->busRead32(core,BPEI_GMAIN_CALLBACK2);
 uint32_t cb=w.callback2&~1u;
 w.valid=(cb>=0x08000000u&&cb<0x0a000000u);
 /* Callback starts in Thumb mode, so strip only the low ISA bit. */
 w.overworld=w.valid && cb==BPEI_CB2_OVERWORLD;
 w.battle=(core->busRead8(core,BPEI_GMAIN_IN_BATTLE_BYTE)&BPEI_GMAIN_IN_BATTLE_MASK)!=0u;
 return w;
}
#endif
