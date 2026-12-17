/* SPDX-License-Identifier: MPL-2.0
 * Independent, read-only, authenticated BPEI ObjectEvent RAM reconnaissance.
 * No sprite recreation, no writes to ROM/RAM/save and no external transfers.
 */
#include <mgba/core/core.h>
#include <mgba-util/vfs.h>
#include <mgba/internal/gba/input.h>
#include "active_map_probe.h"
#include "emerald_world.h"
#include "field_object_event_probe.h"
#include "live_sprite_memory_probe.h"
#include "hd_npc.h"
#include <stdio.h>
#include <stdlib.h>
#include <stdint.h>
#include <string.h>
#ifdef _WIN32
#include <io.h>
#include <fcntl.h>
#endif

#define OBJECT_ROM_SIZE (16u*1024u*1024u)
#define OBJECT_SAVE_SIZE (128u*1024u)
struct SmInput {unsigned frame,keys;};
static int cmp_sm_input(const void*a,const void*b) {
 const struct SmInput*x=a,*y=b;
 return (x->frame>y->frame)-(x->frame<y->frame);
}

int main(int argc,char**argv) {
#ifdef _WIN32
 if(_setmode(_fileno(stdin),_O_BINARY)<0){perror("stdin binary");return 2;}
#endif
 const char*save=NULL,*replay=NULL;
 unsigned frames=7000;
 for(int i=1;i<argc;i++) {
  if(!strcmp(argv[i],"--save")&&i+1<argc)save=argv[++i];
  else if(!strcmp(argv[i],"--script")&&i+1<argc)replay=argv[++i];
  else if(!strcmp(argv[i],"--frames")&&i+1<argc)frames=(unsigned)strtoul(argv[++i],NULL,10);
  else {fputs("usage: object_event_runtime_probe [--save flash128] [--script replay] --frames N <ROM_STDIN\n",stderr);return 2;}
 }
 if(frames<600||frames>120000)return 2;
 struct SmInput inputs[8192];size_t count=0,next=0;
 if(replay) {
  FILE*f=fopen(replay,"r");if(!f)return 2;
  while(count<8192&&fscanf(f,"%u %u",&inputs[count].frame,&inputs[count].keys)==2)count++;
  fclose(f);
  qsort(inputs,count,sizeof(inputs[0]),cmp_sm_input);
 }
 uint8_t*rom=malloc(OBJECT_ROM_SIZE);
 EmeraldWorld*world=malloc(sizeof(*world));
 color_t*pixels=calloc(240u*160u,sizeof(*pixels));
 if(!rom||!world||!pixels)return 3;
 if(fread(rom,1,OBJECT_ROM_SIZE,stdin)!=OBJECT_ROM_SIZE ||
    fgetc(stdin)!=EOF || memcmp(rom+0xac,"BPEI",4))return 3;
 if(emerald_world_init(rom,OBJECT_ROM_SIZE,world))return 3;
 struct mCore*core=mCoreCreate(mPLATFORM_GBA);
 if(!core||!core->init(core))return 3;
 mCoreInitConfig(core,"emerald-event-probe");
 mCoreLoadConfig(core);
 core->setVideoBuffer(core,pixels,240);
 struct VFile*vf=VFileFromConstMemory(rom,OBJECT_ROM_SIZE);
 if(!vf||!core->loadROM(core,vf))return 3;
 if(save) {
  FILE*f=fopen(save,"rb");
  if(!f)return 3;
  uint8_t*buf=malloc(OBJECT_SAVE_SIZE+17u);
  if(!buf){fclose(f);return 3;}
  size_t save_bytes=fread(buf,1,OBJECT_SAVE_SIZE+17u,f);
  int valid=(save_bytes==OBJECT_SAVE_SIZE||save_bytes==OBJECT_SAVE_SIZE+16u)&&fgetc(f)==EOF;
  fclose(f);
  if(!valid){free(buf);return 3;}
  struct VFile*tmp=VFileMemChunk(buf,save_bytes);
  memset(buf,0,OBJECT_SAVE_SIZE+17u);free(buf);
  if(!tmp||!core->loadTemporarySave(core,tmp))return 3;
 }
 core->reset(core);
 unsigned keys=0;
 for(unsigned f=1;f<=frames;f++) {
  while(next<count&&inputs[next].frame<=f){
   keys=inputs[next].keys;
   next++;
  }
  core->setKeys(core,keys);
  core->runFrame(core);
 }
 struct SmeraldoMapIdentity id={0};
 if(!sm_detect_map(core,rom,OBJECT_ROM_SIZE,&id)){
  puts("EVENT_PROBE status=UNKNOWN_MAP; no state claim");return 4;
 }
 int mapidx=emerald_world_lookup(world,id.group,id.number);
 if(mapidx<0)return 4;
 const EmeraldWorldMap*map=world->maps+mapidx;
 SmObjectTemplate templates[SM_OBJECT_EVENT_MAX];unsigned n=0;
 if(!sm_load_map_object_templates(rom,OBJECT_ROM_SIZE,map,templates,&n))return 4;
 SmObjectProbe probe={0};
 if(!sm_probe_object_events(core,rom,OBJECT_ROM_SIZE,map,&probe))return 4;
 printf("EVENT_PROBE frame=%u map=%u:%u templates=%u status=%d memory_correlations=%u sprite_graphics_matches=%u live_records=%u\n",
        frames,id.group,id.number,n,probe.status,probe.template_hits,probe.gfx_hits,probe.live_count);
 if(probe.status==-1) {
  printf("EVENT_AMBIGUOUS count=%u scores=%u\n",probe.tie_count,probe.confidence);
  for(unsigned i=0;i<probe.tie_count&&i<16;i++){
   unsigned delta=0;
   for(unsigned k=0;k<SM_OBJECT_SLOT_COUNT*SM_OBJECT_SLOT_BYTES;k++)
    delta+=(core->busRead8(core,probe.candidate_bases[0]+k)!=
            core->busRead8(core,probe.candidate_bases[i]+k));
   uint32_t base=probe.candidate_bases[i];
   unsigned px=core->busRead16(core,base+0x10u);
   unsigned py=core->busRead16(core,base+0x12u);
   printf("EVENT_CANDIDATE addr=0x%08x difference_from_first=%u player_x=%u player_y=%u\n",
          base,delta,px,py);
  }
 }
 if(probe.status==1) {
  printf("EVENT_RAM_BASE 0x%08x confidence=%u\n",probe.ram_base,probe.confidence);
  for(unsigned i=0;i<probe.live_count;i++){
   SmObjectLive*obj=&probe.live[i];
   printf("EVENT_LIVE local=%u graphic=%u sprite_id=%u x=%d y=%d player=%u\n",
          obj->local,obj->graphics,obj->sprite_id,obj->x,obj->y,obj->is_player);
  }
  SmSpriteWitness witnesses[SM_OBJECT_SLOT_COUNT]={{0}};
  int nw=sm_sprite_witnesses(core,rom,OBJECT_ROM_SIZE,
                           probe.ram_base,id.group,id.number,witnesses);
  SmSpriteScan scan=sm_find_live_sprites(core,witnesses,(unsigned)nw);
  printf("SPRITE_SCAN status=%d base=0x%08x matches=%u witnesses=%u ties=%u\n",
         scan.status,scan.base,scan.matches,scan.witnesses,scan.ties);
  if(scan.status==1) {
   for(int i=0;i<nw;i++) {
    const SmSpriteWitness*ev=&witnesses[i];
    uint32_t at=scan.base+ev->sprite*SM_SPRITE_STRIDE;
    if(core->busRead32(core,at+8u)!=ev->anim_table ||
       core->busRead32(core,at+12u)!=ev->image_table ||
       core->busRead16(core,at+0x2eu)!=ev->slot)continue;
    printf("SPRITE_LIVE event_slot=%u sprite_id=%u graphics=%u anim=%u cmd=%u delay=%u inuse=%u invisible=%u subpriority=%u\n",
         ev->slot,ev->sprite,ev->graphics,
         (unsigned)core->busRead8(core,at+0x2au),
         (unsigned)core->busRead8(core,at+0x2bu),
         (unsigned)(core->busRead8(core,at+0x2cu)&63u),
         (unsigned)(core->busRead8(core,at+0x3eu)&1u),
         (unsigned)((core->busRead8(core,at+0x3eu)>>2)&1u),
         (unsigned)core->busRead8(core,at+0x43u));
    size_t info=0,pal=0;
    unsigned pal_idx=(unsigned)((core->busRead16(core,at+4u)>>12u)&15u);
    unsigned compared=0,identical=0;
    if(sm_npc_romptr(rom,OBJECT_ROM_SIZE,0x502364u+ev->graphics*4u,&info)&&
       info+36u<OBJECT_ROM_SIZE&&
       sm_npc_palette(rom,OBJECT_ROM_SIZE,sm_npc_u16(rom,info+2u),&pal)){
     for(unsigned c=0;c<16u;c++){
       uint16_t native=core->busRead16(core,0x05000200u+pal_idx*32u+c*2u);
       uint16_t decoded=sm_npc_u16(rom,pal+c*2u);
       identical+=(native==decoded);compared++;
     }
    }
    printf("SPRITE_PALETTE event_slot=%u palette_slot=%u matched=%u/%u\n",
           ev->slot,pal_idx,identical,compared);
    /* Read-only independent witness of the actual runtime OBJ VRAM tiles,
     * comparing with the original ROM's current animation command.
     * This detects sprites with runtime data that a static ROM image misses. */
    size_t sprite_frame=0,frame_pal=0;
    int sprite_w=0,sprite_h=0;
    unsigned sprite_flip=0;
    unsigned anim=core->busRead8(core,at+0x2au);
    unsigned cmd_idx=core->busRead8(core,at+0x2bu);
    unsigned attr2=core->busRead16(core,at+4u);
    unsigned tile_num=attr2&1023u;
    unsigned using_sheet=(core->busRead8(core,at+0x3fu)>>6u)&1u;
    if(!using_sheet && !(core->busRead16(core,at)&(1u<<13u)) &&
       sm_npc_frame_live(rom,OBJECT_ROM_SIZE,ev->graphics,anim,cmd_idx,
               &sprite_frame,&frame_pal,&sprite_w,&sprite_h,&sprite_flip)){
     unsigned size=(unsigned)(sprite_w*sprite_h)/2u;
     if(tile_num*32u+size<=0x8000u){
      unsigned equal=0;
      for(unsigned b=0;b<size;b++)
       equal+=(core->busRead8(core,0x06010000u+tile_num*32u+b)==rom[sprite_frame+b]);
      printf("SPRITE_VRAM event_slot=%u sprite=%u frame=%u anim=%u cmd=%u matched=%u/%u using_sheet=%u\n",
             ev->slot,ev->sprite,tile_num,anim,cmd_idx,equal,size,using_sheet);
     }
    }
    printf("SPRITE_EVENT_FLAGS event_slot=%u flags=0x%08x offscreen=%u invisible=%u\n",
         ev->slot,(unsigned)core->busRead32(core,probe.ram_base+ev->slot*SM_OBJECT_SLOT_BYTES),
         (unsigned)((core->busRead32(core,probe.ram_base+ev->slot*SM_OBJECT_SLOT_BYTES)>>14u)&1u),
         (unsigned)((core->busRead32(core,probe.ram_base+ev->slot*SM_OBJECT_SLOT_BYTES)>>13u)&1u));
    printf("SPRITE_POSITION event_slot=%u x=%d y=%d x2=%d y2=%d corner_x=%d corner_y=%d oam_x=%u oam_y=%u\n",
         ev->slot,(int16_t)core->busRead16(core,at+0x20u),
         (int16_t)core->busRead16(core,at+0x22u),
         (int16_t)core->busRead16(core,at+0x24u),
         (int16_t)core->busRead16(core,at+0x26u),
         (int8_t)core->busRead8(core,at+0x28u),
         (int8_t)core->busRead8(core,at+0x29u),
         (unsigned)(core->busRead16(core,at+2u)&0x1ffu),
         (unsigned)(core->busRead16(core,at)&255u));
   }
  }
 } else {
  puts("SPRITE_SCAN status=0 cause=AMBIGUOUS_OR_UNVERIFIED_OBJECT_EVENTS");
 }
 /* Read-only original BG control registers: source for animated tileset
  * / palette VRAM reconstruction research. No rendering assumption. */
 for(unsigned bg=1;bg<=3;bg++){
  unsigned ctrl=core->busRead16(core,0x04000008u+2u*bg);
  unsigned hofs=core->busRead16(core,0x04000010u+4u*bg);
  unsigned vofs=core->busRead16(core,0x04000012u+4u*bg);
  printf("BG_REGISTER bg=%u cnt=0x%04x charbase=%u priority=%u hofs=%u vofs=%u\n",
    bg,ctrl,(ctrl>>2u)&3u,ctrl&3u,hofs,vofs);
 }
 static const unsigned tiles[]={0u,1u,2u,3u,15u,64u,96u,128u,256u,400u,511u,512u,640u,700u,1023u};
 for(unsigned i=0;i<sizeof(tiles)/sizeof(tiles[0]);i++){
  uint32_t h=2166136261u;
  for(unsigned j=0;j<32u;j++){
   h^=core->busRead8(core,0x06000000u+tiles[i]*32u+j);
   h*=16777619u;
  }
  printf("BG_VRAM_TILE tile=%u fnv1a=0x%08x\n",tiles[i],h);
 }
 mCoreConfigDeinit(&core->config);
 core->deinit(core);
 memset(rom,0,OBJECT_ROM_SIZE);
 free(rom);free(world);free(pixels);
 return 0;
}
