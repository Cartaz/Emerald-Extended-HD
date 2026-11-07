/* SPDX-License-Identifier: MPL-2.0
 * Source-gated test for pret/pokeemerald fieldmap.c:
 * - ONLY the active layout's border;
 * - ONLY direct connections, copied in active-header order;
 * - connection metatile IDs decoded with active map's tilesets;
 * - no recursive global map border overlays.
 *
 * Synthetic fixture only. No copyrighted ROM bytes.
 */
#include "emerald_map.h"
#include "emerald_world.h"
#include <assert.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#define N 0x10000
#define BASE 0x08000000u
static void word(uint8_t*r,size_t p,uint32_t v){r[p]=v&255;r[p+1]=v>>8;r[p+2]=v>>16;r[p+3]=v>>24;}
static void half(uint8_t*r,size_t p,uint16_t v){r[p]=v&255;r[p+1]=v>>8;}
static void ptr(uint8_t*r,size_t p,size_t to){word(r,p,BASE+(uint32_t)to);}
static void make_rom(uint8_t*r){
 memcpy(r+0xac,"BPEI",4);
 for(int i=0;i<3;i++){
  size_t layout=0x100u+(unsigned)i*32u,block=0x200u+(unsigned)i*16u,border=0x260u+(unsigned)i*16u;
  word(r,layout,2);word(r,layout+4,2);
  ptr(r,layout+8,border);ptr(r,layout+12,block);
  ptr(r,layout+16,i==1?0x540:0x400);
  ptr(r,layout+20,i==1?0x560:0x420);
  for(unsigned k=0;k<4;k++){
   half(r,block+k*2,(uint16_t)(i==0?0:i==1?5:4));
   half(r,border+k*2,(uint16_t)(i==0?1+k:5));
  }
 }
 /* Primary graphics: each 4bpp 8x8 tile has palette index corresponding
  * to metatile ID + 1, so a tile's red channel identifies its metatile. */
 for(unsigned ti=0;ti<6;ti++){
  memset(r+0x700+ti*32,(int)((ti+1)*0x11),32);
  for(unsigned q=0;q<4;q++){
   half(r,0x900+ti*16+q*2,(uint16_t)ti);
   half(r,0x900+ti*16+8+q*2,6); /* transparent top */
  }
 }
 /* Distinct gfx for secondary map: palette index 8 everywhere.
  * If the copy mistakenly uses its own tilesets the output differs. */
 for(unsigned ti=0;ti<6;ti++)memset(r+0xb00+ti*32,0x88,32);
 ptr(r,0x400+4,0x700);ptr(r,0x400+8,0x800);ptr(r,0x400+12,0x900);
 ptr(r,0x420+4,0x700);ptr(r,0x420+8,0x800);ptr(r,0x420+12,0x900);
 ptr(r,0x540+4,0xb00);ptr(r,0x540+8,0x800);ptr(r,0x540+12,0x900);
 ptr(r,0x560+4,0xb00);ptr(r,0x560+8,0x800);ptr(r,0x560+12,0x900);
 for(unsigned i=0;i<16;i++){
  half(r,0x800+i*2,(uint16_t)i);
 }
}
static uint8_t red(const uint8_t*img,unsigned w,unsigned x,unsigned y){
 return img[((size_t)y*w+x)*4];
}
int main(void){
 uint8_t*rom=calloc(1,N);
 uint8_t*out=calloc(1,160*160*4),*tmp=calloc(1,160*160*4);
 EmeraldWorld*world=calloc(1,sizeof(*world));
 assert(rom&&out&&tmp&&world);
 make_rom(rom);
 world->group_count[0]=3;
 for(int i=0;i<3;i++){
  world->maps[i]=(EmeraldWorldMap){
   .group=0,.number=(uint16_t)i,.width=2,.height=2,
   .layout=0x100u+(unsigned)i*32u
  };
 }
 /* Active A → B east; B → C east (second hop must never appear). */
 word(rom,0x300,4);word(rom,0x304,0);rom[0x308]=0;rom[0x309]=1;
 world->maps[0].connections=0x300;world->maps[0].connection_count=1;
 word(rom,0x320,4);word(rom,0x324,0);rom[0x328]=0;rom[0x329]=2;
 world->maps[1].connections=0x320;world->maps[1].connection_count=1;
 /* Screen origin = world -64px on X/Y (center is 16px). */
 assert(!emerald_world_draw_active(rom,N,world,0,0,16,16,160,160,out,tmp));
 assert(red(out,160,72,72)==(uint8_t)(1u<<3|1u>>2)); /* active layout */
 assert(red(out,160,104,72)==(uint8_t)(6u<<3|6u>>2));/* direct B, active tileset */
 assert(red(out,160,136,72)!=(uint8_t)(5u<<3|5u>>2));/* not second hop C */
 assert(red(out,160,24,72)>0); /* west uses active border */
 assert(red(out,160,136,24)>0);/* other map's 2x2 border NOT pasted */
 /* No direct links: every outside slot must use active border, not B. */
 world->maps[0].connection_count=0;
 assert(!emerald_world_draw_active(rom,N,world,0,0,16,16,160,160,out,tmp));
 assert(red(out,160,104,72)!=(uint8_t)(6u<<3|6u>>2));
 /* Connections never change the contents of the selected map itself. */
 assert(red(out,160,72,72)==(uint8_t)(1u<<3|1u>>2));
 assert(emerald_world_draw_active(rom,N,world,0,8,16,16,160,160,out,tmp)<0);
 /* HD extension regression: the vanilla backup stops after 8 east
  * metatiles, while the neighboring AUTHENTIC ROM layout continues.
  * Never expand to a second-hop or change native backup pixels. */
 word(rom,0x120,20);word(rom,0x124,4);
 ptr(rom,0x12c,0x4000);
 for(unsigned i=0;i<80;i++)half(rom,0x4000+i*2,5);
 world->maps[1].width=20;world->maps[1].height=4;
 world->maps[0].connection_count=1;
 const size_t bigbytes=960u*640u*4u;
 uint8_t*stock=calloc(1,bigbytes),*hd=calloc(1,bigbytes),*bigtemp=calloc(1,bigbytes);
 assert(stock&&hd&&bigtemp);
 assert(!emerald_world_draw_active(rom,N,world,0,0,16,16,960,640,stock,bigtemp));
 assert(!emerald_world_draw_hd(rom,N,world,0,0,16,16,960,640,hd,bigtemp));
 const size_t far=((size_t)320*960+664)*4;
 assert(stock[far]==0 && hd[far]!=0); /* 13th column past east backup */
 const size_t near=((size_t)320*960+544)*4;
 assert(!memcmp(stock+near,hd+near,4)); /* native backup untouched */
 /* Real-world regression: the 7/8-metatile native connection strip may
  * use the ACTIVE map's incompatible tileset. Only inside 240x160 is
  * this original quirk allowed to survive in the HD presentation. */
 const size_t seam=((size_t)320*960u+608u)*4u;
 assert(stock[seam]==(uint8_t)(6u<<3u|6u>>2u));
 assert(hd[seam]==(uint8_t)(8u<<3u|8u>>2u));
 assert(hd[seam]!=stock[seam]);
 /* Video 2026-11-07 10:21: the direct connected layout may carry an
  * entirely BLACK 8x8 source tile across a real vanilla backup strip.
  * Never overwrite source-authentic nonblack backup with this empty tile.
  * Conversely, do not discard genuine black linework in a colored tile. */
 rom[0xb00u+5u*32u]=0u;
 assert(!emerald_world_draw_hd(rom,N,world,0,0,16,16,960,640,hd,bigtemp));
 assert(hd[seam]==0u); /* single black source pixel remains black */
 memset(rom+0xb00u+5u*32u,0u,32u);
 assert(!emerald_world_draw_hd(rom,N,world,0,0,16,16,960,640,hd,bigtemp));
 assert(!memcmp(hd+seam,stock+seam,4u)); /* preserve original 7/8 strip */
 assert(!memcmp(hd+near,stock+near,4u)); /* native center identical */
 memset(rom+0xb00u+5u*32u,0x88,32u);
 const size_t second=((size_t)320*960+848)*4;
 assert(hd[second]==0); /* C is connected to B, not to active A */
  /* invalid index must fail even in HD mode */
 assert(emerald_world_draw_hd(rom,N,world,0,100,16,16,960,640,hd,bigtemp)<0);
 /* BG1 priority mask must follow EXACTLY the same active strip and genuine
  * direct HD neighbor as the terrain. It must not show a second hop. */
 for(unsigned k=0;k<4;k++){
  half(rom,0x900u+5u*16u+8u+k*2u,0u); /* non-transparent top tile */
 }
 ptr(rom,0x400u+16u,0x1800u);
 ptr(rom,0x420u+16u,0x1800u);
 ptr(rom,0x540u+16u,0x1800u);
 ptr(rom,0x560u+16u,0x1800u);
 uint8_t*fg=calloc(1,bigbytes);
 assert(fg);
 assert(!emerald_world_draw_hd_bg1_mask(rom,N,world,0,0,16,16,960,640,fg,bigtemp));
 assert(fg[far+3u]==255u);      /* top BG1 across genuine far connection */
 assert(fg[near+3u]==255u);     /* same BG1 mask inside native backup */
 assert(fg[second+3u]==0u);     /* no invented second-hop foreground */
 size_t original=((size_t)320*960u+472u)*4u;
 assert(fg[original+3u]==0u);   /* original active map has transparent top */
 half(rom,0x1800u+5u*2u,0x1000u); /* COVERED uses BG2, NOT BG1 */
 assert(!emerald_world_draw_hd_bg1_mask(rom,N,world,0,0,16,16,960,640,fg,bigtemp));
 assert(fg[near+3u]==0u && fg[far+3u]==0u);
 /* BG1 must follow the neighboring map's OWN metatile attributes in HD
  * extra pixels; the real native center still uses original active rules. */
 half(rom,0x1800u+5u*2u,0u); /* active NORMAL again */
 ptr(rom,0x540u+16u,0x1a00u);
 ptr(rom,0x560u+16u,0x1a00u);
 half(rom,0x1a00u+5u*2u,0x1000u); /* neighbor COVERED */
 assert(!emerald_world_draw_hd_bg1_mask(rom,N,world,0,0,16,16,960,640,fg,bigtemp));
 assert(fg[near+3u]==255u); /* native GBA unchanged */
 assert(fg[seam+3u]==0u); /* false foreground stripe eliminated */
 assert(fg[far+3u]==0u); /* whole neighbor follows own attr */
 free(fg);
 free(stock);free(hd);free(bigtemp);
 free(world);free(tmp);free(out);free(rom);
 puts("Original-first direct connection & active border tests passed");
 return 0;
}
