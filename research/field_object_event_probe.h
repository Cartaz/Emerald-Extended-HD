/* SPDX-License-Identifier: MPL-2.0
 * Read-only ObjectEvent RAM correlation for authenticated Italian BPEI.
 * Candidate data never spawns, moves or draws a sprite. A ROM template
 * does not prove that the corresponding event exists at runtime.
 *
 * pret/pokeemerald/include/global.fieldmap.h:
 * ObjectEventTemplate stride 0x18, localId+0, graphicsId+1, pos+4, flag+0x14
 * ObjectEvent stride 0x24: active bit 0, player bit 16, spriteId+4,
 * graphicsId+5, localId+8, mapNum+9, mapGroup+10, currentCoords+0x10.
 * These are structural hypotheses until directly validated on BPEI RAM.
 */
#ifndef SMERALDO_FIELD_OBJECT_EVENT_PROBE_H
#define SMERALDO_FIELD_OBJECT_EVENT_PROBE_H
#include <mgba/core/core.h>
#include <stddef.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include "emerald_world.h"
#include "native/bpei_live.h"

#define SM_OBJECT_EVENT_MAX 128u
#define SM_OBJECT_SLOT_COUNT BPEI_OBJECT_EVENT_COUNT
#define SM_OBJECT_SLOT_BYTES BPEI_OBJECT_EVENT_SIZE

typedef struct {
 unsigned id,graphics;
 int x,y;
 unsigned flag;
} SmObjectTemplate;

typedef struct {
 unsigned local,graphics,sprite_id;
 int x,y;
 unsigned is_player;
} SmObjectLive;

typedef struct {
 int status; /* 1 verified correlation, 0 none, -1 ambiguous */
 uint32_t ram_base;
 unsigned confidence, template_hits, gfx_hits, live_count;
 unsigned tie_count;
 uint32_t candidate_bases[16];
 SmObjectLive live[SM_OBJECT_SLOT_COUNT];
} SmObjectProbe;

static uint16_t sm_obj_rd16(const uint8_t*b,size_t at){
 return (uint16_t)b[at] | (uint16_t)b[at+1]<<8;
}
static uint32_t sm_obj_rd32(const uint8_t*b,size_t at){
 return (uint32_t)b[at] | (uint32_t)b[at+1]<<8 |
        (uint32_t)b[at+2]<<16 | (uint32_t)b[at+3]<<24;
}
static int sm_obj_offset(const uint8_t*b,size_t len,size_t at,size_t*out){
 if(at>len||len-at<4)return 0;
 uint32_t value=sm_obj_rd32(b,at);
 if(value<0x08000000u)return 0;
 size_t offset=(size_t)(value-0x08000000u);
 if(offset>=len || (offset&3u))return 0;
 *out=offset;return 1;
}
static int sm_load_map_object_templates(const uint8_t*rom,size_t len,
 const EmeraldWorldMap*map,SmObjectTemplate out[SM_OBJECT_EVENT_MAX],
 unsigned*count){
 *count=0;
 if(!rom||!map||map->header>len||len-map->header<8)return 0;
 if(!sm_obj_rd32(rom,map->header+4))return 1;
 size_t ev;
 if(!sm_obj_offset(rom,len,map->header+4,&ev)||len-ev<20)return 0;
 unsigned n=rom[ev];
 if(n>SM_OBJECT_EVENT_MAX)return 0;
 if(!n)return 1;
 size_t first;
 if(!sm_obj_offset(rom,len,ev+4,&first)||
    (size_t)n>(len-first)/0x18u)return 0;
 for(unsigned i=0;i<n;i++){
  size_t at=first+i*0x18u;
  out[i].id=rom[at];
  out[i].graphics=rom[at+1];
  out[i].x=(int16_t)sm_obj_rd16(rom,at+4);
  out[i].y=(int16_t)sm_obj_rd16(rom,at+6);
  out[i].flag=sm_obj_rd16(rom,at+0x14u);
 }
 *count=n;
 return 1;
}
static int sm_object_matches_template(const SmObjectTemplate*ts,
 unsigned n,unsigned id,unsigned gfx,int x,int y,int*gfx_equal){
 for(unsigned k=0;k<n;k++)if(ts[k].id==id){
  /* map coordinates gain the original 7-metatile MAP_OFFSET.
   * Keep a conservative range to permit legitimate wandering but
   * reject random RAM records masquerading as NPCs.
   */
  int dx=x-(ts[k].x+7),dy=y-(ts[k].y+7);
  if(dx< -14||dx>14||dy< -14||dy>14)return 0;
  *gfx_equal=(gfx==ts[k].graphics);
  return 1;
 }
 return 0;
}
/* Independent stock-BPEI player witness shared by both reconnaissance
 * stages.  An ObjectEvent's map fields can lag seamless transitions,
 * whereas SaveBlock1 map+position and player localId remain checkable. */
static int sm_obj_authenticated_player(struct mCore*core,uint32_t base,
 unsigned group,unsigned number){
 if(!core||!core->busRead8||!core->busRead16||!core->busRead32)return 0;
 unsigned flags=core->busRead32(core,base);
 if(!(flags&1u)||!(flags&(1u<<16u))||
    core->busRead8(core,base+8u)!=255u||
    core->busRead8(core,base+4u)>=64u)return 0;
 uint32_t save=bpei_live_saveblock1(core);
 if(!save)return 0;
 unsigned sx=core->busRead16(core,save);
 unsigned sy=core->busRead16(core,save+2u);
 return sx<160u&&sy<160u&&
   core->busRead8(core,save+4u)==group&&
   core->busRead8(core,save+5u)==number&&
   core->busRead16(core,base+0x10u)==sx+7u&&
   core->busRead16(core,base+0x12u)==sy+7u;
}
static int sm_probe_object_events(struct mCore*core,const uint8_t*rom,size_t len,
 const EmeraldWorldMap*map,SmObjectProbe*out){
 if(!core||!rom||!map||!out)return 0;
 SmObjectTemplate ts[SM_OBJECT_EVENT_MAX];
 unsigned count=0;
 if(!sm_load_map_object_templates(rom,len,map,ts,&count))return 0;
 *out=(SmObjectProbe){0};
 if(!count)return 1;
 int best_score=-1,distinct_ties=0;
 for(uint32_t base=0x02000000u;
     base+SM_OBJECT_SLOT_COUNT*SM_OBJECT_SLOT_BYTES<0x02040000u;
     base+=4u){
  /* Unique slot-zero identity, anchored in the real current map. */
  if(!sm_obj_authenticated_player(core,base,map->group,map->number))continue;
  int hits=0,graphics_matches=0;
  unsigned active_count=0;
  uint8_t seen[256]={0};
  SmObjectLive items[SM_OBJECT_SLOT_COUNT]={{0}};
  for(unsigned slot=0;slot<SM_OBJECT_SLOT_COUNT;slot++){
   uint32_t addr=base+slot*SM_OBJECT_SLOT_BYTES;
   unsigned flag_byte=core->busRead8(core,addr);
   if(!(flag_byte&1u))continue;
   unsigned local=core->busRead8(core,addr+8u);
   unsigned mg=core->busRead8(core,addr+10u);
   unsigned mn=core->busRead8(core,addr+9u);
   unsigned gfx=core->busRead8(core,addr+5u);
   unsigned sprite=core->busRead8(core,addr+4u);
   int x=(int16_t)core->busRead16(core,addr+0x10u);
   int y=(int16_t)core->busRead16(core,addr+0x12u);
   if(sprite>=64u||mg!=map->group||mn!=map->number)continue;
   unsigned player=!!(core->busRead8(core,addr+2u)&1u);
   if(!player){
    int gfx_eq=0;
    if(!sm_object_matches_template(ts,count,local,gfx,x,y,&gfx_eq)||
       seen[local])continue;
    seen[local]=1;hits++;graphics_matches+=(unsigned)gfx_eq;
   }
   if(active_count<SM_OBJECT_SLOT_COUNT)
    items[active_count++]=(SmObjectLive){local,gfx,sprite,x,y,player};
  }
  int score=hits*3+graphics_matches;
  /* Require at least one ROM-confirmed nonplayer event as witness. */
  if(!hits)continue;
  if(score>best_score){
   best_score=score;distinct_ties=0;
   out->tie_count=1;
   out->candidate_bases[0]=base;
   out->ram_base=base;out->confidence=(unsigned)score;
   out->template_hits=(unsigned)hits;
   out->gfx_hits=(unsigned)graphics_matches;
   out->live_count=(unsigned)active_count;
   for(unsigned i=0;i<active_count;i++)out->live[i]=items[i];
  } else if(score==best_score){
   distinct_ties++;
   if(out->tie_count<16)out->candidate_bases[out->tie_count]=base;
   out->tie_count++;
  }
 }
 out->status=best_score<0 ? 0 : (distinct_ties? -1:1);
 return 1;
}
#endif
