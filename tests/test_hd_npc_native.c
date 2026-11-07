/* ROM-free regression: known GBA ObjectEvent graphics layout & HD clipping. */
#include "hd_npc.h"
#include <assert.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#define RLEN 0x510000u
static void word(uint8_t*r,size_t p,uint32_t v){
 r[p]=v&255u;r[p+1]=(v>>8)&255u;r[p+2]=(v>>16)&255u;r[p+3]=(v>>24)&255u;
}
static void half(uint8_t*r,size_t p,uint16_t v){
 r[p]=v&255u;r[p+1]=v>>8;
}
static void ptr(uint8_t*r,size_t p,size_t offset){
 word(r,p,0x08000000u+(uint32_t)offset);
}
int main(void){
 uint8_t*rom=calloc(1,RLEN);
 uint8_t*canvas=calloc(960u*640u,4);
 assert(rom&&canvas);
 memcpy(rom+0xac,"BPEI",4);
 ptr(rom,0x502364u+9u*4u,0x2000u);
 half(rom,0x2000u+2u,0x1103u);
 half(rom,0x2000u+8u,16u);
 half(rom,0x2000u+10u,32u);
 ptr(rom,0x2000u+24u,0x3000u);
 ptr(rom,0x2000u+28u,0x3100u);
 ptr(rom,0x50890cu,0x1000u);
 half(rom,0x50890cu+4u,0x1103u);
 half(rom,0x1000u+2u,0x001fu);
 half(rom,0x1000u+4u,0x03e0u);
 for(unsigned i=0;i<4;i++){
   ptr(rom,0x3000u+(size_t)i*4u,0x3200u+(size_t)i*8u);
   half(rom,0x3200u+(size_t)i*8u,(uint16_t)(i>2?2:i));
   half(rom,0x3200u+(size_t)i*8u+2u,(uint16_t)(i==3?0x50:0x10));
 }
 for(unsigned i=0;i<3;i++){
   ptr(rom,0x3100u+(size_t)i*8u,0x4000u+(size_t)i*256u);
   word(rom,0x3100u+(size_t)i*8u+4u,256u);
 }
 memset(rom+0x4000u,0x11,256u);
 memset(rom+0x4100u,0x22,256u);
 for(unsigned k=0;k<8;k++)memset(rom+0x4200u+(size_t)k*32u,
   k%2?0x22:0x11,32u);
 size_t frame,pal;int w,h,flip;
 assert(sm_npc_frame(rom,RLEN,9u,1u,&frame,&pal,&w,&h,&flip));
 assert(frame==0x4000u&&pal==0x1000u&&w==16&&h==32&&!flip);
 assert(sm_npc_draw_frame(canvas,960,640,rom,RLEN,frame,pal,w,h,flip,700,500)==512);
 size_t k=((size_t)500*960u+700u)*4u;
 assert(canvas[k]==255&&canvas[k+1]==0&&canvas[k+2]==0);
 memset(canvas,0,960u*640u*4u);
 assert(sm_npc_draw_frame(canvas,960,640,rom,RLEN,frame,pal,w,h,flip,470,300)==0);
 assert(sm_npc_frame(rom,RLEN,9u,3u,&frame,&pal,&w,&h,&flip));
 assert(frame==0x4200u&&!flip);
 assert(sm_npc_draw_frame(canvas,960,640,rom,RLEN,frame,pal,w,h,flip,700,500)==512);
 k=((size_t)500*960u+700u)*4u;
 assert(canvas[k]==255&&canvas[k+1]==0);
 assert(sm_npc_frame(rom,RLEN,9u,4u,&frame,&pal,&w,&h,&flip));
 assert(frame==0x4200u&&flip);
 memset(canvas,0,960u*640u*4u);
 assert(sm_npc_draw_frame(canvas,960,640,rom,RLEN,frame,pal,w,h,flip,700,500)==512);
 k=((size_t)500*960u+700u)*4u;
 assert(canvas[k]==0&&canvas[k+1]==255);
 assert(!sm_npc_frame(rom,RLEN,9u,0u,&frame,&pal,&w,&h,&flip));
 half(rom,0x2000u+2u,0x9999u);
 assert(!sm_npc_frame(rom,RLEN,9u,1u,&frame,&pal,&w,&h,&flip));
 free(canvas);free(rom);
 puts("ROM-free dynamic event sprite decode and center clipping OK");
 return 0;
}
