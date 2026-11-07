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
 size_t to=((size_t)(bottom+(126-SM_TEXTBOX_TOP))*SM_HD_W+360+127)*4;
 assert(hd[to]==99 && hd[to+1]==107 && hd[to+2]==123 && hd[to+3]==255);
 size_t still_center=((size_t)(240+126)*SM_HD_W+360+127)*4;
 assert(hd[still_center]==0 && hd[still_center+1]==0);
 pix(gb,SM_GBA_W,12,155,255,255,255);
 pix(gb,SM_GBA_W,60,155,255,255,255);
 assert(!sm_dialogue_native_visible(gb)); /* reject incomplete border */
 free(hd);free(gb);
 puts("BPEI native dialogue UI relocation tests passed");
 return 0;
}
