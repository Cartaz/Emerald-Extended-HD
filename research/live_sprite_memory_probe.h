/* SPDX-License-Identifier: MPL-2.0
 * Read-only stock BPEI correlation of gObjectEvents -> gSprites.
 * Source layout hypotheses: pret/pokeemerald/include/sprite.h and
 * include/global.fieldmap.h. No RAM writes and no rendered pixels.
 */
#ifndef SMERALDO_LIVE_SPRITE_MEMORY_PROBE_H
#define SMERALDO_LIVE_SPRITE_MEMORY_PROBE_H
#include <mgba/core/core.h>
#include <stdint.h>
#include <stddef.h>
#include "field_object_event_probe.h"
#define SM_SPRITE_STRIDE BPEI_SPRITE_SIZE
#define SM_SPRITE_COUNT BPEI_SPRITE_COUNT

typedef struct {
 unsigned slot,sprite,graphics;
 uint32_t anim_table,image_table;
} SmSpriteWitness;
typedef struct {
 int status; /* 1: unique and >=2 original references; 0: none; -1: ambiguous */
 uint32_t base;
 unsigned matches,witnesses,ties;
} SmSpriteScan;

static int sm_sprite_witnesses(struct mCore*core,const uint8_t*rom,size_t len,
                             uint32_t object_base,unsigned group,unsigned map,
                             SmSpriteWitness out[SM_OBJECT_SLOT_COUNT]) {
 if(!core||!core->busRead8||!core->busRead32||!rom||len<0x502364u+284u*4u)
  return 0;
 unsigned count=0,seen_ids=0;
 for(unsigned slot=0;slot<SM_OBJECT_SLOT_COUNT;slot++){
  uint32_t at=object_base+slot*SM_OBJECT_SLOT_BYTES;
  if(!(core->busRead8(core,at)&1u))continue;
  if(slot==0u){
   if(!sm_obj_authenticated_player(core,at,group,map))continue;
  }else if(core->busRead8(core,at+9u)!=map||
           core->busRead8(core,at+10u)!=group)continue;
  unsigned sprite=core->busRead8(core,at+4u);
  unsigned gfx=core->busRead8(core,at+5u);
  if(sprite>=SM_SPRITE_COUNT||gfx>=284u)continue;
  size_t info;
  if(!sm_obj_offset(rom,len,0x502364u+(size_t)gfx*4u,&info) ||
     len-info<36u)continue;
  uint32_t anim=sm_obj_rd32(rom,info+24u);
  uint32_t image=sm_obj_rd32(rom,info+28u);
  if(anim<0x08000000u||image<0x08000000u||
     (uint32_t)(anim-0x08000000u)>=len||
     (uint32_t)(image-0x08000000u)>=len)continue;
  int duplicate=0;
  for(unsigned j=0;j<count;j++)if(out[j].sprite==sprite)duplicate=1;
  if(duplicate)continue;
  out[count++]=(SmSpriteWitness){slot,sprite,gfx,anim,image};
  seen_ids|=(slot==0?1u:2u);
 }
 return (seen_ids==3u)?(int)count:0;
}

static SmSpriteScan sm_find_live_sprites(struct mCore*core,
                              const SmSpriteWitness*events,unsigned count) {
 SmSpriteScan out={0};
 if(!core||!events||count<2u||!core->busRead32||
    !core->busRead16||!core->busRead8)return out;
 out.witnesses=count;
 /* 65 sprites in gSprites, including the sentinel at the end. */
 for(uint32_t base=0x02000000u;
     base+(SM_SPRITE_COUNT+1u)*SM_SPRITE_STRIDE<=0x02040000u;
     base+=4u) {
  unsigned matches=0,player_found=0,nonplayer_found=0;
  for(unsigned j=0;j<count;j++) {
   const SmSpriteWitness*ev=&events[j];
   uint32_t sp=base+ev->sprite*SM_SPRITE_STRIDE;
   /* Both ROM pointer identities, the original ObjectEvent slot
    * and inUse are required, to reject arbitrary EWRAM patterns. */
   if(core->busRead32(core,sp+8u)!=ev->anim_table ||
      core->busRead32(core,sp+12u)!=ev->image_table ||
      !(core->busRead16(core,sp+0x3eu)&1u) ||
      core->busRead16(core,sp+0x2eu)!=ev->slot)
    continue;
   matches++;
   if(ev->slot==0)player_found=1;
   else nonplayer_found=1;
  }
  if(!player_found||!nonplayer_found)continue;
  if(matches>out.matches) {
   out.base=base;out.matches=matches;out.ties=1;
  } else if(matches==out.matches)out.ties++;
 }
 out.status=out.matches<2u?0:(out.ties==1u?1:-1);
 return out;
}
#endif
