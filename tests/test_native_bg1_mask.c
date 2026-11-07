/* Source-gated synthetic BG1 occlusion mask, original field_camera.c. */
#include "emerald_map.h"
#include <assert.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#define N 0x10000u
static void word(uint8_t*r,size_t p,uint32_t v){
 r[p]=v&255u;r[p+1]=(v>>8)&255u;r[p+2]=(v>>16)&255u;r[p+3]=v>>24u;
}
static void half(uint8_t*r,size_t p,uint16_t v){r[p]=v&255u;r[p+1]=v>>8u;}
static void ptr(uint8_t*r,size_t p,size_t to){
 word(r,p,0x08000000u+(uint32_t)to);
}
static uint8_t*pixel(uint8_t*frame,unsigned x,unsigned y){
 return frame+((size_t)y*48u+x)*4u;
}
int main(void){
 uint8_t*rom=calloc(1,N);
 uint8_t*mask=calloc(1,48u*16u*4u);
 uint8_t*full=calloc(1,48u*16u*4u);
 assert(rom&&mask&&full);
 memcpy(rom+0xac,"BPEI",4);
 word(rom,0x100u,3u);word(rom,0x104u,1u);
 ptr(rom,0x10cu,0x200u);
 ptr(rom,0x110u,0x300u);
 ptr(rom,0x114u,0x340u);
 for(unsigned i=0;i<3u;i++)half(rom,0x200u+2u*i,(uint16_t)i);
 for(size_t ts=0x300u;ts<=0x340u;ts+=0x40u){
  ptr(rom,ts+4u,0x1000u);ptr(rom,ts+8u,0x1800u);
  ptr(rom,ts+12u,0x2000u);ptr(rom,ts+16u,0x3000u);
 }
 memset(rom+0x1000u,0x11,32u);
 memset(rom+0x1020u,0x22,32u);
 half(rom,0x1802u,0x001fu); /* background red */
 half(rom,0x1804u,0x03e0u); /* foreground green */
 for(unsigned m=0;m<3u;m++){
  for(unsigned tile=0;tile<4u;tile++){
   half(rom,0x2000u+m*16u+tile*2u,0u);
   half(rom,0x2000u+m*16u+8u+tile*2u,1u);
  }
  half(rom,0x3000u+2u*m,(uint16_t)(m<<12u));
 }
 assert(emerald_map_render_bg1_mask(rom,N,0x100u,24,8,mask,48u*4u,48u,16u)==0);
 assert(pixel(mask,4u,4u)[3]==255u); /* NORMAL: top BG1 */
 assert(pixel(mask,4u,4u)[1]==255u);
 assert(pixel(mask,20u,4u)[3]==0u); /* COVERED: top on BG2, not BG1 */
 assert(pixel(mask,36u,4u)[3]==255u); /* SPLIT: top BG1 */
 assert(emerald_map_render(rom,N,0x100u,24,8,full,48u*4u,48u,16u)==0);
 assert(pixel(full,4u,4u)[1]==255u);
 assert(pixel(full,20u,4u)[1]==255u);
 ptr(rom,0x310u,0x10000u); /* out-of-ROM layer attrs fail closed */
 assert(emerald_map_render_bg1_mask(rom,N,0x100u,24,8,mask,48u*4u,48u,16u)!=0);
 free(rom);free(mask);free(full);
 puts("Native original BG1 metatile occlusion mask passed");
 return 0;
}
