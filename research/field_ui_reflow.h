/* SPDX-License-Identifier: MPL-2.0
 * HD presentation only, never alters mGBA video RAM or original game logic.
 * Relocates a proven standard Emerald dialogue window (real framebuffer
 * pixels) to the bottom of the 960x640 view; no font or art reconstruction.
 *
 * Conservative detection: only the well-documented standard BPEI teal
 * window pattern is handled. Other menus, choice windows, skins, transition
 * effects, and dialogues without this border stay at their native GBA
 * position. The backdrop at the original window location comes from the
 * genuine ROM map renderer, NOT an invented sprite or redraw of UI.
 */
#ifndef SMERALDO_FIELD_UI_REFLOW_H
#define SMERALDO_FIELD_UI_REFLOW_H
#include <stdint.h>
#include <stddef.h>
#include <string.h>
#define SM_HD_W 960
#define SM_HD_H 640
#define SM_GBA_W 240
#define SM_GBA_H 160
#define SM_TEXTBOX_TOP 114

static int sm_dialogue_teal(const uint8_t *rgb){
 return rgb[0]<=16 && rgb[1]>=240 && rgb[2]>=110 && rgb[2]<=215;
}
static int sm_dialogue_white(const uint8_t *rgb){
 return rgb[0]>=220 && rgb[1]>=220 && rgb[2]>=220;
}
static int sm_dialogue_native_visible(const uint8_t*live){
 if(!live)return 0;
 const int columns[5]={12,60,120,180,220};
 int top=0,bottom=0,inside=0;
 for(int i=0;i<5;i++){
  const uint8_t*pt=live+((size_t)115*SM_GBA_W+columns[i])*4;
  const uint8_t*pb=live+((size_t)155*SM_GBA_W+columns[i])*4;
  const uint8_t*pi=live+((size_t)120*SM_GBA_W+columns[i])*4;
  top+=sm_dialogue_teal(pt);
  bottom+=sm_dialogue_teal(pb);
  inside+=sm_dialogue_white(pi);
 }
 return top>=4 && bottom>=4 && inside>=3;
}
static void sm_copy_dialogue_to_bottom(uint8_t*hd,const uint8_t*live){
 /* The hardware 240x160 framebuffer remains authoritative.
  * Copy each ORIGINAL rendered pixel, preserve original alpha as opaque.
  */
 for(int sy=SM_TEXTBOX_TOP;sy<SM_GBA_H;sy++){
  const int dy=SM_HD_H-(SM_GBA_H-SM_TEXTBOX_TOP)+(sy-SM_TEXTBOX_TOP);
  const size_t from=(size_t)sy*SM_GBA_W*4u;
  const size_t to=((size_t)dy*SM_HD_W+(SM_HD_W-SM_GBA_W)/2u)*4u;
  memcpy(hd+to,live+from,SM_GBA_W*4u);
  for(int x=0;x<SM_GBA_W;x++)hd[to+(size_t)x*4u+3u]=255;
 }
}
#endif
