/* ROM-free native tests for genuine-pixel BPEI HUD relocation. */
#include "field_ui_reflow.h"
#include <assert.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
static void pix(uint8_t*p,int w,int x,int y,unsigned a,unsigned b,unsigned c){
 size_t k=((size_t)y*w+x)*4;
 p[k]=a;p[k+1]=b;p[k+2]=c;p[k+3]=255;
}
int main(void){
 uint8_t*gb=calloc(SM_GBA_W*SM_GBA_H,4);
 uint8_t*hd=calloc(SM_HD_W*SM_HD_H,4);
 assert(gb&&hd);
 assert(!sm_dialogue_native_visible(gb));
 int x[5]={12,60,120,180,220};
 for(int i=0;i<5;i++){
  pix(gb,SM_GBA_W,x[i],115,0,255,156);
  pix(gb,SM_GBA_W,x[i],155,0,255,156);
  pix(gb,SM_GBA_W,x[i],120,255,255,255);
 }
 assert(sm_dialogue_native_visible(gb));
 pix(gb,SM_GBA_W,127,126,99,107,123);
 sm_copy_dialogue_to_bottom(hd,gb);
 const int bottom=SM_HD_H-(SM_GBA_H-SM_TEXTBOX_TOP);
 size_t to=((size_t)(bottom+(126-SM_TEXTBOX_TOP))*SM_HD_W+(SM_HD_W-SM_GBA_W)/2+127)*4;
 assert(hd[to]==99 && hd[to+1]==107 && hd[to+2]==123 && hd[to+3]==255);
 size_t still_center=((size_t)((SM_HD_H-SM_GBA_H)/2+126)*SM_HD_W+(SM_HD_W-SM_GBA_W)/2+127)*4;
 assert(hd[still_center]==0 && hd[still_center+1]==0);
 pix(gb,SM_GBA_W,12,155,255,255,255);
 pix(gb,SM_GBA_W,60,155,255,255,255);
 assert(!sm_dialogue_native_visible(gb)); /* reject incomplete border */
 assert(sm_dialogue_native_top(gb)==-1); /* no alternate notification */
 memset(gb,0,SM_GBA_W*SM_GBA_H*4u);
 /* Real Italian BPEI Gemma speech frame 1564 uses a second palette:
  * upper border (107,239,181), lower border (33,222,148), white center.
  * It was mistakenly left at the GBA screen center instead of bottom. */
 for(int i=0;i<5;i++){
  pix(gb,SM_GBA_W,x[i],115,107,239,181);
  pix(gb,SM_GBA_W,x[i],155,33,222,148);
  pix(gb,SM_GBA_W,x[i],120,255,255,255);
 }
 assert(sm_dialogue_native_top(gb)==SM_TEXTBOX_TOP);
 /* Actual stock frame also has its outer rim at 112. All original
  * rows must move, including these two rows above the usual frame. */
 for(int i=0;i<5;i++)pix(gb,SM_GBA_W,x[i],112,181,255,214);
 assert(sm_dialogue_native_top(gb)==112);
 memset(hd,0,SM_HD_W*SM_HD_H*4u);
 sm_copy_dialogue_to_bottom_from(hd,gb,112);
 size_t rim=((size_t)(SM_HD_H-48)*SM_HD_W+(SM_HD_W-SM_GBA_W)/2u+60u)*4u;
 assert(hd[rim]==181 && hd[rim+1]==255 && hd[rim+2]==214);
 pix(gb,SM_GBA_W,x[1],115,0,0,0);
 pix(gb,SM_GBA_W,x[2],115,0,0,0);
 assert(sm_dialogue_native_top(gb)==-1); /* geometry is mandatory */
 memset(gb,0,SM_GBA_W*SM_GBA_H*4u);
 /* Genuine BPEI notification pattern sampled from user recording:
  * colored thin mint rim + bottom-anchored pure white message body. */
 const int notification_columns[5]={25,60,120,180,220};
 for(int i=0;i<5;i++){
  pix(gb,SM_GBA_W,notification_columns[i],119,142,243,173);
  pix(gb,SM_GBA_W,notification_columns[i],121,110,251,173);
  pix(gb,SM_GBA_W,notification_columns[i],130,254,254,252);
  pix(gb,SM_GBA_W,notification_columns[i],155,255,255,255);
 }
 assert(!sm_dialogue_native_visible(gb));
 assert(sm_notification_native_visible(gb));
 assert(sm_dialogue_native_top(gb)==118);
 pix(gb,SM_GBA_W,120,146,18,46,72);
 memset(hd,0,SM_HD_W*SM_HD_H*4u);
 sm_copy_dialogue_to_bottom_from(hd,gb,118);
 size_t new_at=((size_t)(SM_HD_H-SM_GBA_H+146)*SM_HD_W+(SM_HD_W-SM_GBA_W)/2u+120u)*4u;
 size_t old_at=((size_t)((SM_HD_H-SM_GBA_H)/2+146)*SM_HD_W+(SM_HD_W-SM_GBA_W)/2u+120u)*4u;
 assert(hd[new_at]==18&&hd[new_at+1]==46&&hd[new_at+2]==72);
 assert(hd[old_at]==0&&hd[old_at+1]==0);
 /* Grass, menus and transient white screens cannot be misrecognized
  * simply because there are 5 green and 5 white samples. */
 pix(gb,SM_GBA_W,notification_columns[1],121,0,0,0);
 pix(gb,SM_GBA_W,notification_columns[2],121,0,0,0);
 assert(sm_dialogue_native_top(gb)==-1);
 free(hd);free(gb);
 puts("BPEI native dialogue UI relocation tests passed");
 return 0;
}
