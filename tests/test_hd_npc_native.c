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
 /* Native Sprite animNum/animCmdIndex decoding (including vertical flip)
  * must select the current ROM animation command, not an idle guess. */
 unsigned flips=0;
 assert(sm_npc_frame_live(rom,RLEN,9u,0u,0u,&frame,&pal,&w,&h,&flips));
 assert(frame==0x4000u&&flips==0u);
 half(rom,0x3204u,1u);
 half(rom,0x3206u,0xc8u);
 assert(sm_npc_frame_live(rom,RLEN,9u,0u,1u,&frame,&pal,&w,&h,&flips));
 assert(frame==0x4100u&&flips==3u);
 rom[0x4100u]=0x21u;
 memset(canvas,0,960u*640u*4u);
 assert(sm_npc_draw_frame_flips(canvas,960,640,rom,RLEN,frame,pal,w,h,
                              flips,700,500,NULL,0,NULL)==512);
 size_t corner=((size_t)(500+31)*960u+700u+15u)*4u;
 assert(canvas[corner]==255&&canvas[corner+1]==0u);
 uint8_t*bg1=calloc(960u*640u,4u);
 assert(bg1);
 bg1[corner]=10u;bg1[corner+1]=20u;bg1[corner+2]=30u;bg1[corner+3]=255u;
 assert(sm_npc_draw_frame_flips(canvas,960,640,rom,RLEN,frame,pal,w,h,
                              flips,700,500,bg1,1,NULL)==511);
 assert(canvas[corner]==10u&&canvas[corner+1]==20u&&canvas[corner+2]==30u);
 assert(sm_npc_draw_frame_flips(canvas,960,640,rom,RLEN,frame,pal,w,h,
                              flips,700,500,bg1,0,NULL)==512);
 assert(canvas[corner]==255u&&canvas[corner+1]==0u);
 /* Read live GBA palette RAM instead of frozen ROM RGB: test explicit blue
  * recoloring of a real 4bpp opaque pixel without changing the ROM asset. */
 uint16_t runtime_colors[16]={0};
 runtime_colors[1]=0x7c00u; /* saturated blue in BGR555 */
 runtime_colors[2]=0x03e0u;
 assert(sm_npc_draw_frame_flips(canvas,960,640,rom,RLEN,frame,pal,w,h,
                               flips,700,500,bg1,0,runtime_colors)==512);
 assert(canvas[corner]==0u&&canvas[corner+1]==0u&&canvas[corner+2]==255u);
 free(bg1);
 half(rom,0x3208u,0xfffeu);
 assert(!sm_npc_frame_live(rom,RLEN,9u,0u,2u,
                          &frame,&pal,&w,&h,&flips));
 assert(!sm_npc_frame_live(rom,RLEN,9u,32u,0u,
                          &frame,&pal,&w,&h,&flips));
 half(rom,0x2000u+2u,0x9999u);
 assert(!sm_npc_frame(rom,RLEN,9u,1u,&frame,&pal,&w,&h,&flip));
 free(canvas);free(rom);
 puts("ROM-free dynamic event sprite decode and center clipping OK");
 return 0;
}
