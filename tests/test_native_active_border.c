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
 world->maps[1].connections=0x320;world->maps[1].connection_count=2;
 word(rom,0x32c,3);word(rom,0x330,0);rom[0x334]=0;rom[0x335]=0;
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
 /* A tile filled with zero RGB is STILL an authentic ROM tile. Black
  * artwork cannot be reclassified as absent graphics by RGB inspection.
  * The native 240x160 pixels remain protected by the frontend overlay. */
 rom[0xb00u+5u*32u]=0u;
 assert(!emerald_world_draw_hd(rom,N,world,0,0,16,16,960,640,hd,bigtemp));
 assert(hd[seam]==0u); /* single black source pixel remains black */
 memset(rom+0xb00u+5u*32u,0u,32u);
 assert(!emerald_world_draw_hd(rom,N,world,0,0,16,16,960,640,hd,bigtemp));
 assert(hd[seam]==0u); /* valid authored black now wins outside GBA */
 assert(!memcmp(hd+near,stock+near,4u)); /* native center identical */
 memset(rom+0xb00u+5u*32u,0x88,32u);
 const size_t second=((size_t)320*960+848)*4;
 /* This lies in B's finite border. Provenance below distinguishes
  * that authored border from the unverified second layout C. */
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
 assert(fg[second+3u]==255u);   /* genuine finite B border, not C layout */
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
 assert(fg[seam+3u]==0u); /* same direct neighbor source as terrain */
 assert(fg[far+3u]==0u); /* whole neighbor follows own attr */
 /* A single ROM-stage source plan is used for both terrain and BG1.
  * Genuine ROM-black artwork remains a DIRECT_CONNECTION source, not
  * UNKNOWN_BLACK, even when an older native backup is colorful. */
 uint8_t*source=calloc(1u,(size_t)960*640);
 uint8_t*single=calloc(1u,bigbytes);
 assert(source && single);
 memset(rom+0xb00u+5u*32u,0u,32u);
 memset(rom+0xb00u,0u,32u); /* authentic top art is black too */
 assert(!emerald_world_draw_hd_layers(rom,N,world,0,0,16,16,960,640,
                                      hd,fg,source,bigtemp));
 assert(hd[seam]==0u && fg[seam+3u]==0u); /* one source, transparent BG1 */
 assert(source[seam/4u]==EM_SOURCE_CONNECTED_LAYOUT);
 assert(source[far/4u]==EM_SOURCE_CONNECTED_LAYOUT);
 assert(source[near/4u]==EM_SOURCE_CONNECTED_LAYOUT);
 assert(source[original/4u]==EM_SOURCE_ACTIVE_LAYOUT);
 assert(source[((size_t)320*960u+424u)]==EM_SOURCE_ROM_BORDER); /* native hardware window preserved */
 assert(source[second/4u]==EM_SOURCE_ROM_BORDER); /* C not authenticated */
 assert(source[0]==EM_SOURCE_UNKNOWN_BLACK);
 assert(!emerald_world_draw_hd(rom,N,world,0,0,16,16,960,640,single,bigtemp));
 assert(!memcmp(hd,single,bigbytes)); /* legacy terrain entry point */
 assert(!emerald_world_draw_hd_bg1_mask(rom,N,world,0,0,16,16,960,640,single,bigtemp));
 assert(!memcmp(fg,single,bigbytes)); /* legacy BG1 entry point */

 /* With no direct connection the formerly connected pixels do not
  * become an invented second map: native backup or UNKNOWN only. */
 world->maps[0].connection_count=0;
 assert(!emerald_world_draw_hd_layers(rom,N,world,0,0,16,16,960,640,
                                      hd,fg,source,bigtemp));
 assert(source[seam/4u]==EM_SOURCE_ROM_BORDER);
 assert(source[far/4u]==EM_SOURCE_UNKNOWN_BLACK);
 world->maps[0].connection_count=1;
 /* Albanova regression 2026-11-07: a NORTH neighbor ends above the
  * 240x160 window top. Neither terrain nor BG1 may copy the unused
  * scratch rectangle below that neighbor, especially over the active
  * map's authentic buildings/trees. */
 word(rom,0x300u,2u); /* north, aligned to active layout */
 word(rom,0x32cu,1u); /* authenticated inverse: B south to A */
 const int raised_camera_y=140;
 const size_t active_pixel=((size_t)188u*960u+472u)*4u;
 const size_t border_pixel=((size_t)220u*960u+472u)*4u;
 assert(!emerald_world_draw_active(rom,N,world,0,0,16,raised_camera_y,
                                   960,640,stock,bigtemp));
 assert(!emerald_world_draw_hd_layers(rom,N,world,0,0,16,raised_camera_y,
                                      960,640,hd,fg,source,bigtemp));
 assert(!memcmp(hd+active_pixel,stock+active_pixel,4u));
 assert(hd[border_pixel]==0u); /* conflicting finite ROM borders */
 assert(source[active_pixel/4u]==EM_SOURCE_ACTIVE_LAYOUT);
 assert(source[border_pixel/4u]==EM_SOURCE_UNKNOWN_BLACK);
 /* Symmetric WEST-edge case: never extend a connected map to the
  * hardware left edge after its own ROM rectangle has already ended. */
 word(rom,0x300u,3u);
 word(rom,0x32cu,4u); /* authenticated inverse: B east to A */
 const int raised_camera_x=140;
 const size_t west_active=((size_t)312u*960u+348u)*4u;
 assert(!emerald_world_draw_active(rom,N,world,0,0,raised_camera_x,16,
                                   960,640,stock,bigtemp));
 assert(!emerald_world_draw_hd_layers(rom,N,world,0,0,
                                      raised_camera_x,16,960,640,
                                      hd,fg,source,bigtemp));
 assert(!memcmp(hd+west_active,stock+west_active,4u));
 assert(source[west_active/4u]==EM_SOURCE_ACTIVE_LAYOUT);
 /* A map alone still has a finite geographic border, outdoors too. */
 world->maps[0].map_type=3;
 world->maps[0].connection_count=0;
 assert(!emerald_world_draw_hd_layers(rom,N,world,0,0,16,16,960,640,
                                      hd,fg,source,bigtemp));
 assert(source[far/4u]==EM_SOURCE_UNKNOWN_BLACK && hd[far]==0);
 assert(source[second/4u]==EM_SOURCE_UNKNOWN_BLACK);
 /* Native backup remains byte-exact, including its finite black edge. */
 const size_t center_bytes=240u*4u;
 assert(!emerald_world_draw_active(rom,N,world,0,0,16,16,960,640,stock,bigtemp));
 for(unsigned y=240;y<400;y++)
  assert(!memcmp(hd+((size_t)y*960u+360u)*4u,
                 stock+((size_t)y*960u+360u)*4u,center_bytes));
 /* An indoor map still fails closed outside its finite original border. */
 world->maps[0].map_type=8;
 assert(!emerald_world_draw_hd_layers(rom,N,world,0,0,16,16,960,640,
                                      hd,fg,source,bigtemp));
 assert(source[far/4u]==EM_SOURCE_UNKNOWN_BLACK && hd[far]==0);

 /* Three reciprocal geographic layouts. The same physical viewport
  * must be byte-identical when anchored on either side of the seam.
  * Third-map data is authenticated by ROM edges, never fabricated. */
 world->maps[0].map_type=3;world->maps[1].map_type=3;world->maps[2].map_type=3;
 world->maps[0].connection_count=1;
 word(rom,0x300,4);word(rom,0x304,0);
 word(rom,0x32c,3);word(rom,0x330,0);
 word(rom,0x340,3);word(rom,0x344,0);rom[0x348]=0;rom[0x349]=1;
 world->maps[2].connections=0x340;world->maps[2].connection_count=1;
 assert(!emerald_world_draw_hd_layers(rom,N,world,0,0,16,16,960,640,
                                      hd,fg,source,bigtemp));
 const size_t third=((size_t)320u*960u+832u)*4u;
 assert(source[third/4u]==EM_SOURCE_CONNECTED_LAYOUT);
 assert(!emerald_world_draw_hd_layers(rom,N,world,0,1,16-32,16,960,640,
                                      single,NULL,NULL,bigtemp));
 for(unsigned y=0;y<640;y++)for(unsigned x=0;x<960;x++){
  if(x>=360&&x<600&&y>=240&&y<400)continue;
  size_t at=((size_t)y*960u+x)*4u;
  assert(!memcmp(hd+at,single+at,4u));
 }
 /* Conflicting decorative fallback never changes with the active map:
  * different genuine border IDs/tilesets must stay black on BOTH sides. */
 const size_t ambiguous=((size_t)208u*960u+584u)*4u;
 assert(source[ambiguous/4u]==EM_SOURCE_UNKNOWN_BLACK);
 assert(hd[ambiguous]==0 && single[ambiguous]==0);
 /* A connected border beyond the active map's storage is still finite,
  * authentic and stable. No repeated room or infinite field fill. */
 const size_t linked_border=((size_t)256u*960u+664u)*4u;
 assert(source[linked_border/4u]==EM_SOURCE_ROM_BORDER);
 assert(!memcmp(hd+linked_border,single+linked_border,4u));
 /* Reject contradictory inverse coordinates; do not select graph order. */
 word(rom,0x330,1);
 assert(!emerald_world_draw_hd_layers(rom,N,world,0,0,16,16,960,640,
                                      hd,fg,source,bigtemp));
 assert(source[second/4u]==EM_SOURCE_UNKNOWN_BLACK && hd[second]==0);
 free(source);free(single);
 free(fg);
 free(stock);free(hd);free(bigtemp);
 free(world);free(tmp);free(out);free(rom);
 puts("Original-first direct connection & active border tests passed");
 return 0;
}
