/* ROM-free contract: exact native scale, UI placement and allocation bounds. */
#include "../research/native/hd_scene_presentation.h"
#include "../research/field_ui_reflow.h"
#include <assert.h>
#include <stdlib.h>
#include <stdio.h>
int main(void) {
 size_t bytes=(size_t)SM_HD_W*SM_HD_H*4;
 uint8_t *src=malloc(240*160*4),*out=malloc(bytes+32);
 assert(src&&out);
 for(unsigned y=0;y<160;y++)for(unsigned x=0;x<240;x++) {
  size_t i=((size_t)y*240+x)*4;
  src[i]=(uint8_t)x;src[i+1]=(uint8_t)y;src[i+2]=(uint8_t)(x^y);src[i+3]=127;
 }
 memset(out,0xa5,bytes+32);
 assert(!sm_scene_render_original_full(out,src));
 for(unsigned y=0;y<SM_HD_H;y++)for(unsigned x=0;x<SM_HD_W;x++) {
  size_t a=((size_t)(y/SM_HD_SCENE_SCALE)*240+x/SM_HD_SCENE_SCALE)*4;
  size_t b=((size_t)y*SM_HD_W+x)*4;
  assert(!memcmp(src+a,out+b,3)&&out[b+3]==255);
 }
 memset(out,0,bytes);
 sm_copy_dialogue_to_bottom_from(out,src,114);
 for(int sy=114;sy<160;sy++)for(int x=0;x<240;x++) {
  size_t a=((size_t)sy*240+x)*4;
  size_t b=((size_t)(SM_HD_H-160+sy)*SM_HD_W+(SM_HD_W-240)/2+x)*4;
  assert(!memcmp(src+a,out+b,3)&&out[b+3]==255);
 }
 for(size_t i=bytes;i<bytes+32;i++)assert(out[i]==0xa5);
 free(src);free(out);puts("VIEWPORT_GEOMETRY_PASS");return 0;
}
