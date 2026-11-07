/* ROM-free regression of read-only ObjectEvent->gSprites correlation. */
#include "live_sprite_memory_probe.h"
#include <assert.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#define ROM_N 0x510000u
#define EWRAM_N 0x40000u
static uint8_t ewram[EWRAM_N];
static void w16(uint8_t*p,size_t x,uint16_t v){p[x]=v&255u;p[x+1]=v>>8;}
static void w32(uint8_t*p,size_t x,uint32_t v){w16(p,x,(uint16_t)v);w16(p,x+2,(uint16_t)(v>>16));}
static uint32_t rd8(struct mCore*c,uint32_t a){
 (void)c;return a>=0x02000000u&&a<0x02040000u?ewram[a-0x02000000u]:0;
}
static uint32_t rd16(struct mCore*c,uint32_t a){
 return (uint16_t)(rd8(c,a)|((unsigned)rd8(c,a+1)<<8));
}
static uint32_t rd32(struct mCore*c,uint32_t a){
 return (uint32_t)rd16(c,a)|((uint32_t)rd16(c,a+2)<<16);
}
int main(void){
 struct mCore core={0};
 core.busRead8=rd8;core.busRead16=rd16;core.busRead32=rd32;
 uint8_t*rom=calloc(1,ROM_N);
 assert(rom);
 const uint32_t ob=0x02037350u,sb=0x02020630u;
 const unsigned sprites[2]={0u,3u},gfx[2]={0u,9u};
 for(unsigned i=0;i<2;i++){
  size_t ev=(size_t)(ob-0x02000000u)+i*SM_OBJECT_SLOT_BYTES;
  ewram[ev]=1u;ewram[ev+4]=sprites[i];ewram[ev+5]=gfx[i];
  ewram[ev+9]=9;ewram[ev+10]=0;
  size_t info=0x1000u+i*0x100u;
  w32(rom,0x502364u+gfx[i]*4u,0x08000000u+(uint32_t)info);
  w32(rom,info+24u,0x08002000u+i*0x100u);
  w32(rom,info+28u,0x08003000u+i*0x100u);
  size_t sp=(size_t)(sb-0x02000000u)+sprites[i]*SM_SPRITE_STRIDE;
  w32(ewram,sp+8u,0x08002000u+i*0x100u);
  w32(ewram,sp+12u,0x08003000u+i*0x100u);
  w16(ewram,sp+0x2eu,(uint16_t)i);
  w16(ewram,sp+0x3eu,1);
 }
 SmSpriteWitness items[SM_OBJECT_SLOT_COUNT]={0};
 int n=sm_sprite_witnesses(&core,rom,ROM_N,ob,0,9,items);
 assert(n==2);
 SmSpriteScan scan=sm_find_live_sprites(&core,items,(unsigned)n);
 assert(scan.status==1&&scan.base==sb&&scan.matches==2&&scan.ties==1);
 size_t faulty=(size_t)(sb-0x02000000u)+sprites[1]*SM_SPRITE_STRIDE;
 w16(ewram,faulty+0x2eu,7);
 scan=sm_find_live_sprites(&core,items,(unsigned)n);
 assert(scan.status==0);
 w16(ewram,faulty+0x2eu,1);
 /* Two completely indistinguishable matches must fail closed. */
 const uint32_t shadow=0x02024000u;
 for(unsigned i=0;i<2;i++){
  size_t from=(size_t)(sb-0x02000000u)+sprites[i]*SM_SPRITE_STRIDE;
  size_t to=(size_t)(shadow-0x02000000u)+sprites[i]*SM_SPRITE_STRIDE;
  memcpy(ewram+to,ewram+from,SM_SPRITE_STRIDE);
 }
 scan=sm_find_live_sprites(&core,items,(unsigned)n);
 assert(scan.status==-1&&scan.matches==2&&scan.ties==2);
 /* One unmatched event cannot make a trusted runtime source. */
 assert(sm_find_live_sprites(&core,items,1u).status==0);
 free(rom);
 puts("Read-only sprite EWRAM scan, uniqueness and ambiguity gate OK");
 return 0;
}
