/* SPDX-License-Identifier: MPL-2.0
 * HD presentation only, never alters mGBA video RAM or original game logic.
 * Relocates a proven standard Emerald dialogue window (real framebuffer
 * pixels) to the bottom of the 480x320 view; no font or art reconstruction.
 *
 * Conservative detection: the standard BPEI teal box and the independently
 * confirmed thin mint-rimmed item/notification dialogue are supported.
 * Other menus, choice windows, skins, transition effects and unrecognized
 * dialogue patterns stay at their native GBA position.
 * The backdrop at the original window location comes from the
 * genuine ROM map renderer, NOT an invented sprite or redraw of UI.
 */
#ifndef SMERALDO_FIELD_UI_REFLOW_H
#define SMERALDO_FIELD_UI_REFLOW_H
#include <stdint.h>
#include <stddef.h>
#include <string.h>
#include "native/hd_viewport.h"
#define SM_TEXTBOX_TOP 114

static int sm_dialogue_teal(const uint8_t *rgb){
 /* Both genuine BPEI frame palettes have green-dominant rims.
  * Geometry + white body remain mandatory; a green pixel alone is not UI. */
 return rgb[0]<=190 && rgb[1]>=210 && rgb[1]>rgb[0]+50 &&
        rgb[2]>=110 && rgb[2]<=215;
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
/* Item/notification strip proven by the 2026-11-07 10:43:32 BPEI
 * recording: a thin lime/teal horizontal rim at y119..122, followed by
 * a wide white panel that extends to the original last scanline.
 * The standard window test above rejects this legitimate alternate UI.
 * Anchor all five well-separated screen columns; neither arbitrary grass
 * nor a menu's white background alone is sufficient evidence. */
static int sm_dialogue_mint_rim(const uint8_t*rgb){
 return rgb[0]>=45u && rgb[0]<=174u &&
        rgb[1]>=210u && rgb[1]>rgb[0]+50u &&
        rgb[2]>=105u && rgb[2]<=214u;
}
static int sm_notification_native_visible(const uint8_t*live){
 if(!live)return 0;
 const int columns[5]={25,60,120,180,220};
 int upper=0,lower=0,white_inside=0,white_bottom=0;
 for(int i=0;i<5;i++){
  const size_t x=(size_t)columns[i];
  upper+=sm_dialogue_mint_rim(live+((size_t)119*SM_GBA_W+x)*4u);
  lower+=sm_dialogue_mint_rim(live+((size_t)121*SM_GBA_W+x)*4u);
  white_inside+=sm_dialogue_white(live+((size_t)130*SM_GBA_W+x)*4u);
  white_bottom+=sm_dialogue_white(live+((size_t)155*SM_GBA_W+x)*4u);
 }
 return upper>=4&&lower>=4&&white_inside>=4&&white_bottom>=4;
}
/* -1: no proven dialog. Otherwise the first original scanline to remove
 * from the native center and copy, without redrawing text or borders. */
static int sm_dialogue_native_top(const uint8_t*live){
 if(sm_dialogue_native_visible(live)){
  /* Gemma's portrait frame includes the outer rim at y112..113.
   * Copy it too: leaving these rows centered creates a ghost border. */
  const int columns[5]={12,60,120,180,220};
  int outer=0;
  for(int i=0;i<5;i++)
   outer+=sm_dialogue_teal(live+((size_t)112*SM_GBA_W+columns[i])*4);
  return outer>=4?112:SM_TEXTBOX_TOP;
 }
 if(sm_notification_native_visible(live))return 118;
 return -1;
}
static void sm_copy_dialogue_to_bottom_from(uint8_t*hd,const uint8_t*live,
 int first_row){
 if(!hd||!live||first_row<0||first_row>=SM_GBA_H)return;
 for(int sy=first_row;sy<SM_GBA_H;sy++){
  const int dy=SM_HD_H-(SM_GBA_H-first_row)+(sy-first_row);
  const size_t from=(size_t)sy*SM_GBA_W*4u;
  const size_t to=((size_t)dy*SM_HD_W+(SM_HD_W-SM_GBA_W)/2u)*4u;
  memcpy(hd+to,live+from,SM_GBA_W*4u);
  for(int x=0;x<SM_GBA_W;x++)hd[to+(size_t)x*4u+3u]=255;
 }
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
