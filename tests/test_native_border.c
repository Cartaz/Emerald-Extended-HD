/* SPDX-License-Identifier: MPL-2.0
 * Entirely synthetic GBA image data: a different solid colour per metatile.
 * Regression for original 2x2 border parity, finite extension and the
 * crucial rule that connected REAL terrain wins over a decorative border.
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
static void word(uint8_t*r,size_t pos,uint32_t v){
 r[pos]=v&255;r[pos+1]=(v>>8)&255;r[pos+2]=(v>>16)&255;r[pos+3]=(v>>24)&255;
}
static void half(uint8_t*r,size_t pos,uint16_t v){r[pos]=v&255;r[pos+1]=v>>8;}
static void ptr(uint8_t*r,size_t pos,size_t to){word(r,pos,BASE+(uint32_t)to);}
static void setup(uint8_t*r){
 memcpy(r+0xac,"BPEI",4);
 for(int which=0;which<2;which++){
  const size_t layout=which?0x120:0x100;
  word(r,layout,2);word(r,layout+4,2);
  ptr(r,layout+8,0x180);
  ptr(r,layout+12,which?0x1b0:0x190);
  ptr(r,layout+16,0x200);ptr(r,layout+20,0x220);
 }
 for(unsigned i=0;i<4;i++){
  half(r,0x180+i*2,(uint16_t)(1+i));
  half(r,0x190+i*2,0);
  half(r,0x1b0+i*2,5);
 }
 ptr(r,0x204,0x300);ptr(r,0x208,0x400);ptr(r,0x20c,0x600);
 ptr(r,0x224,0x800);ptr(r,0x228,0xa00);ptr(r,0x22c,0xc00);
 for(unsigned ti=0;ti<=5;ti++){
  const unsigned id=ti+1;
  memset(r+0x300+ti*32,(int)(id*17),32);
  /* Every metatile's two layers: bottom solid, top transparent tile 6. */
  for(unsigned q=0;q<4;q++){
   half(r,0x600+ti*16+q*2,(uint16_t)ti);
   half(r,0x600+ti*16+8+q*2,6);
  }
  /* Different visible RGB555 values for each palette index. */
  half(r,0x400+id*2,(uint16_t)(id));
 }
}
static uint8_t red_at(const uint8_t*image,unsigned width,unsigned x,unsigned y){
 return image[((size_t)y*width+x)*4];
}
int main(void){
 uint8_t*rom=calloc(1,N);
 uint8_t*rgba=calloc(1,320*320*4);
 uint8_t*scratch=calloc(1,320*320*4);
 EmeraldWorld*world=calloc(1,sizeof(*world));
 assert(rom&&rgba&&scratch&&world);
 setup(rom);
 /* Main map is 32x32, centered in 96x96 at screen [32,64). */
 assert(!emerald_map_render(rom,N,0x100,16,16,rgba,96*4,96,96));
 assert(red_at(rgba,96,0,0)==0); /* unchanged black outside */
 assert(!emerald_map_render_with_border(rom,N,0x100,16,16,
                                        rgba,96*4,96,96,7));
 assert(red_at(rgba,96,0,0)==(uint8_t)(2u<<3 | 2u>>2));  /* border ID 1 => palette index 2 */
 assert(red_at(rgba,96,16,0)==(uint8_t)(3u<<3 | 3u>>2)); /* border ID 2 */
 assert(red_at(rgba,96,0,16)==(uint8_t)(4u<<3 | 4u>>2)); /* border ID 3 */
 assert(red_at(rgba,96,16,16)==(uint8_t)(5u<<3 | 5u>>2)); /* border ID 4 */
 assert(red_at(rgba,96,40,40)==(uint8_t)(1u<<3 | 1u>>2)); /* actual map */
 assert(emerald_map_render_with_border(rom,N,0x100,16,16,
                                      rgba,96*4,96,96,8)<0);
 /* Border reaches -7 metatiles, no farther; -8 is still black. */
 assert(!emerald_map_render_with_border(rom,N,0x100,32,16,
                                        rgba,320*4,320,96,7));
 assert(red_at(rgba,320,0,32)==0);
 assert(red_at(rgba,320,16,32)>0);
 /* Original backup width=layout width+15: seven west, EIGHT east.
  * The historical symmetric 7-band helper intentionally stays unchanged. */
 assert(!emerald_map_render_with_border(rom,N,0x100,145,16,
                                        rgba,160*4,160,64,7));
 assert(red_at(rgba,160,80,32)==0); /* east column x=+7 beyond map */
 assert(!emerald_map_render_active_backup_border(rom,N,0x100,145,16,
                                                 rgba,160*4,160,64));
 assert(red_at(rgba,160,80,32)==(uint8_t)(5u<<3 | 5u>>2)); /* east +7 original */
 /* Real adjacent map must beat the original border of active map. */
 world->maps[0]=(EmeraldWorldMap){.width=2,.height=2,.layout=0x100};
 world->maps[1]=(EmeraldWorldMap){.width=2,.height=2,.layout=0x120};
 const EmeraldPlacement placements[2]={
  {.index=0,.x=0,.y=0,.depth=0},
  {.index=1,.x=32,.y=0,.depth=1}
 };
 assert(!emerald_world_draw(rom,N,world,placements,2,16,16,96,96,rgba,scratch));
 assert(red_at(rgba,96,40,40)==(uint8_t)(1u<<3 | 1u>>2));
 assert(red_at(rgba,96,72,40)==(uint8_t)(6u<<3 | 6u>>2));
 assert(red_at(rgba,96,4,40)>0); /* west original border remains */
 assert(red_at(rgba,96,40,4)>0); /* north original border remains */
 free(world);free(scratch);free(rgba);free(rom);
 puts("Authentic bounded ROM border + connection priority tests passed");
 return 0;
}
