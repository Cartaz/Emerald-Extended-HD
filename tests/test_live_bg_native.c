/* ROM-free test of original active-map BG VRAM source, never a game ROM. */
#include "live_background.h"
#include <assert.h>
#include <stdio.h>
#include <stdlib.h>
#define ROM_N 0x10000u
#define WIDTH 48u
static void w16(uint8_t*p,size_t x,uint16_t v){p[x]=v&255u;p[x+1]=v>>8u;}
static void w32(uint8_t*p,size_t x,uint32_t v){
 w16(p,x,(uint16_t)v);w16(p,x+2u,(uint16_t)(v>>16u));
}
static void ptr(uint8_t*r,size_t at,size_t to){w32(r,at,0x08000000u+(uint32_t)to);}
static uint8_t gpu_vram[32768];
static uint16_t gpu_palette[256];
static unsigned gpu_ctrl[3]={0x1d41u,0x1c42u,0x1e43u};
static uint32_t bus8(struct mCore*c,uint32_t addr){
 (void)c;
 if(addr>=0x06000000u&&addr<0x06008000u)return gpu_vram[addr-0x06000000u];
 return 0;
}
static uint32_t bus16(struct mCore*c,uint32_t addr){
 (void)c;
 if(addr>=0x05000000u&&addr<0x05000200u)return gpu_palette[(addr-0x05000000u)/2u];
 for(unsigned bg=1;bg<=3;bg++)if(addr==0x04000008u+bg*2u)return gpu_ctrl[bg-1u];
 return 0;
}
static uint8_t*px(uint8_t*r,unsigned x){return r+4u*x;}
int main(void){
 uint8_t*rom=calloc(1,ROM_N);
 uint8_t*full=calloc(1,WIDTH*16u*4u);
 uint8_t*fg=calloc(1,WIDTH*16u*4u);
 uint8_t*dst=calloc(1,WIDTH*16u*4u);
 uint8_t*tile=calloc(1,32768u);
 uint16_t pal[256]={0};
 assert(rom&&full&&fg&&dst&&tile);
 memcpy(rom+0xacu,"BPEI",4);
 w32(rom,0x100u,3u);w32(rom,0x104u,1u);
 ptr(rom,0x10cu,0x200u);
 ptr(rom,0x110u,0x300u);
 ptr(rom,0x114u,0x340u);
 for(unsigned i=0;i<3;i++)w16(rom,0x200u+2u*i,(uint16_t)i);
 for(size_t ts=0x300u;ts<=0x340u;ts+=0x40u){
  ptr(rom,ts+12u,0x2000u);ptr(rom,ts+16u,0x3000u);
 }
 for(unsigned i=0;i<3u;i++){
  for(unsigned subtile=0;subtile<4u;subtile++){
   w16(rom,0x2000u+i*16u+subtile*2u,0u);
   w16(rom,0x2000u+i*16u+8u+subtile*2u,1u);
  }
  w16(rom,0x3000u+i*2u,(uint16_t)(i<<12u)); /* 0=NORMAL,1=COVERED,2=SPLIT */
 }
 memset(tile,0x11,32u);
 memset(tile+32u,0x22,32u);
 pal[1]=0x001fu; /* red */
 pal[2]=0x03e0u; /* green */
 assert(!sm_live_bg_render(rom,ROM_N,0x100u,24,8,full,WIDTH,16u,tile,pal,0u));
 assert(px(full,4u)[0]==0u&&px(full,4u)[1]==255u);
 assert(px(full,20u)[1]==255u&&px(full,36u)[1]==255u);
 assert(!sm_live_bg_render(rom,ROM_N,0x100u,24,8,fg,WIDTH,16u,tile,pal,1u));
 assert(px(fg,4u)[3]==255u);
 assert(px(fg,20u)[3]==0u);
 assert(px(fg,36u)[3]==255u);
 /* A true live tile swap changes pixels even when original ROM geometry
  * and metatile identifiers remain absolutely unchanged. */
 memset(tile+32u,0x11,32u);
 assert(!sm_live_bg_render(rom,ROM_N,0x100u,24,8,full,WIDTH,16u,tile,pal,0u));
 assert(px(full,4u)[0]==255u&&px(full,4u)[1]==0u);
 /* BG1 H-flip samples tile byte at x=7 first; live pixel index differs. */
 memset(tile+32u,0x11,32u);
 tile[32u]=0x12u;
 w16(rom,0x2000u+8u,0x0401u);
 assert(!sm_live_bg_render(rom,ROM_N,0x100u,24,8,full,WIDTH,16u,tile,pal,0u));
 assert(px(full,0u)[0]==255u); /* x=7 from a non-special nibble */
 w16(rom,0x2000u+8u,1u);
 assert(!sm_live_bg_render(rom,ROM_N,0x100u,24,8,full,WIDTH,16u,tile,pal,0u));
 assert(px(full,0u)[1]==255u);
 memset(dst,5u,WIDTH*16u*4u);
 sm_live_bg_copy_active(dst,full,WIDTH,16u,24,8,3u,1u);
 assert(!memcmp(dst,full,WIDTH*16u*4u));
 assert(sm_live_bg_render(rom,ROM_N,0x11000u,24,8,full,WIDTH,16u,tile,pal,0u)!=0);
 /* Synthetic mCore validates actual live VRAM+PRAM interface and display
  * register guards before any pixel can be used. */
 memcpy(gpu_vram,tile,sizeof(gpu_vram));
 memcpy(gpu_palette,pal,sizeof(gpu_palette));
 struct mCore core={0};
 core.busRead8=bus8;core.busRead16=bus16;
 uint8_t captured[32768]={0};
 uint16_t live_colors[256]={0};
 assert(sm_live_bg_capture(&core,captured,live_colors));
 assert(!memcmp(captured,tile,32768u)&&!memcmp(live_colors,pal,512u));
 gpu_ctrl[0]|=4u; /* charbase !=0 -> refuse live texture assumption */
 assert(!sm_live_bg_capture(&core,captured,live_colors));
 free(rom);free(full);free(fg);free(dst);free(tile);
 puts("Original-live BG renderer synthetic tile source, palette and mode gate OK");
 return 0;
}
