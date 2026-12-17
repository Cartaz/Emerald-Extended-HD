/* ROM-free regression: known GBA ObjectEvent graphics layout & HD clipping. */
#include "hd_npc.h"
#include <assert.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#define RLEN 0x510000u
static uint8_t simulated_vram[4096u];
static uint32_t fake_vram_read8(struct mCore*unused,uint32_t addr){
 (void)unused;
 return addr>=0x06010000u&&addr-0x06010000u<sizeof(simulated_vram)?
        simulated_vram[addr-0x06010000u]:0u;
}
/* A seamless route connection can leave player ObjectEvent.mapNum stale;
 * the actual SaveBlock1 owns map identity. Synthetic read-only bus fixtures. */
static uint8_t fake_player_object[36u],fake_save_block[0x1270u];
static uint32_t fake_save_ptr=0x020259b8u;
static uint32_t npc_bus_read8(struct mCore*unused,uint32_t addr){
 (void)unused;
 if(addr>=0x02037350u&&addr<0x02037350u+sizeof(fake_player_object))
  return fake_player_object[addr-0x02037350u];
 if(addr>=0x020259b8u&&addr<0x020259b8u+sizeof(fake_save_block))
  return fake_save_block[addr-0x020259b8u];
 return 0u;
}
static uint32_t npc_bus_read16(struct mCore*core,uint32_t addr){
 return npc_bus_read8(core,addr)|(npc_bus_read8(core,addr+1u)<<8u);
}
static uint32_t npc_bus_read32(struct mCore*core,uint32_t addr){
 if(addr==0x03005d8cu)return fake_save_ptr;
 return npc_bus_read16(core,addr)|(npc_bus_read16(core,addr+2u)<<16u);
}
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
 /* sprite.c SortSprites: sort the HD draw queue in OAM reverse order,
  * so a lower priority number and a larger Y appear in FRONT. */
 SmNpcDrawCommand objects[4]={
  {.priority=300u,.top=50,.sprite_id=1u},
  {.priority=200u,.top=80,.sprite_id=1u},
  {.priority=300u,.top=40,.sprite_id=2u},
  {.priority=200u,.top=80,.sprite_id=3u}
 };
 sm_npc_sort_back_to_front(objects,4u);
 assert(objects[0].priority==300u&&objects[0].top==40);
 assert(objects[1].priority==300u&&objects[1].top==50);
 assert(objects[2].priority==200u&&objects[2].sprite_id==3u);
 assert(objects[3].priority==200u&&objects[3].sprite_id==1u);
 /* Hard fail-closed: accept native OBJ tile bytes only when they match
  * current original ROM animation. One flipped VRAM byte rejects the frame. */
 struct mCore fake={0};
 fake.busRead8=fake_vram_read8;
 uint8_t verified[2048u]={0};
 memcpy(simulated_vram+32u,rom+0x4000u,256u);
 assert(sm_npc_read_verified_vram(&fake,rom,RLEN,0x4000u,1u,256u,verified));
 assert(!memcmp(verified,rom+0x4000u,256u));
 simulated_vram[32u+8u]^=1u;
 assert(!sm_npc_read_verified_vram(&fake,rom,RLEN,0x4000u,1u,256u,verified));
 assert(!sm_npc_read_verified_vram(&fake,rom,RLEN,0x4000u,1023u,256u,verified));
 half(rom,0x3208u,0xfffeu);
 assert(!sm_npc_frame_live(rom,RLEN,9u,0u,2u,
                          &frame,&pal,&w,&h,&flips));
 assert(!sm_npc_frame_live(rom,RLEN,9u,32u,0u,
                          &frame,&pal,&w,&h,&flips));
 half(rom,0x2000u+2u,0x9999u);
 assert(!sm_npc_frame(rom,RLEN,9u,1u,&frame,&pal,&w,&h,&flip));
 /* A cached static NPC must have an actual previously observed pose,
  * a ROM-confirmed unconditional fixed-facing template and no spoofed state. */
 ptr(rom,0x8000u+4u,0x8100u);
 rom[0x8100u]=1u;
 ptr(rom,0x8100u+4u,0x8200u);
 rom[0x8200u]=2u;
 rom[0x8201u]=9u;
 rom[0x8202u]=0u;
 half(rom,0x8204u,7u);half(rom,0x8206u,8u);
 rom[0x8209u]=7u;half(rom,0x8214u,0u);
 half(rom,0x2002u,0x1103u);
 half(rom,0x3208u,1u); /* restore valid idle frame after corruption gate */
 EmeraldWorldMap fixed_map={0};
 fixed_map.header=0x8000u;
 assert(sm_npc_frame(rom,RLEN,9u,2u,&frame,&pal,&w,&h,&flip));
 assert(sm_npc_proven_stationary(rom,RLEN,&fixed_map,
           2u,9u,7u,14,15,frame,(unsigned)flip,w,h));
 assert(!sm_npc_proven_stationary(rom,RLEN,&fixed_map,
           2u,9u,8u,14,15,frame,(unsigned)flip,w,h));
 assert(!sm_npc_proven_stationary(rom,RLEN,&fixed_map,
           2u,9u,7u,14,16,frame,(unsigned)flip,w,h));
 assert(!sm_npc_proven_stationary(rom,RLEN,&fixed_map,
           2u,9u,7u,14,15,frame+256u,(unsigned)flip,w,h));
 half(rom,0x8214u,123u);
 assert(!sm_npc_proven_stationary(rom,RLEN,&fixed_map,
           2u,9u,7u,14,15,frame,(unsigned)flip,w,h));
 half(rom,0x8214u,0u);
 rom[0x8209u]=2u;
 assert(!sm_npc_proven_stationary(rom,RLEN,&fixed_map,
           2u,9u,7u,14,15,frame,(unsigned)flip,w,h));
 rom[0x8209u]=7u;
 SmHdNpcState*cache_state=calloc(1,sizeof(*cache_state));
 assert(cache_state);
 SmNpcDrawCommand observed={0};
 observed.w=w;observed.h=h;observed.flips=(unsigned)flip;
 observed.left=7*16+8-w/2;observed.top=8*16+16-h;
 observed.priority=528u;observed.sprite_id=4u;
 observed.live_palette[1]=0x001fu;
 sm_npc_observe_static(cache_state,2u,9u,7u,14,15,
                       &observed,rom+frame,3u);
 assert(cache_state->cache[0].stable==1u);
 sm_npc_observe_static(cache_state,2u,9u,7u,14,15,
                       &observed,rom+frame,3u);
 assert(cache_state->cache[0].stable==2u);
 assert(sm_npc_cache_matches_live(&cache_state->cache[0],
          9u,7u,14,15,1u));
 assert(!sm_npc_cache_matches_live(&cache_state->cache[0],
          9u,8u,14,15,1u));
 assert(!sm_npc_cache_matches_live(&cache_state->cache[0],
          9u,7u,14,15,1u<<13u));
 assert(sm_npc_cache_outside_native_radius(22,21,&cache_state->cache[0]));
 assert(!sm_npc_cache_outside_native_radius(14,15,&cache_state->cache[0]));
 cache_state->map_valid=1;
 sm_npc_cache_clear(cache_state);
 assert(!cache_state->map_valid&&!cache_state->cache[0].valid);
 free(cache_state);
 /* BPEI Route 117: actual SaveBlock1=0:32 while player event can still
  * report previous map 0:2; renderer must retain real offscreen actors. */
 struct mCore npc_core={0};
 npc_core.busRead8=npc_bus_read8;
 npc_core.busRead16=npc_bus_read16;
 npc_core.busRead32=npc_bus_read32;
 fake_player_object[0]=1u;
 fake_player_object[8]=255u;
 fake_player_object[9]=2u;  /* intentionally stale city map number */
 fake_player_object[10]=0u;
 fake_player_object[0x10]=63u;  /* save x 56 + 7 */
 fake_player_object[0x12]=15u;  /* save y 8 + 7 */
 fake_save_block[0]=56u;
 fake_save_block[2]=8u;
 fake_save_block[4]=0u;
 fake_save_block[5]=32u;
 assert(sm_npc_live_base(&npc_core,0u,32u));
 assert(!sm_npc_live_base(&npc_core,0u,2u));
 fake_player_object[0x10]=64u;
 assert(!sm_npc_live_base(&npc_core,0u,32u));
 fake_player_object[0x10]=63u;
 fake_player_object[8]=254u;
 assert(!sm_npc_live_base(&npc_core,0u,32u));
 fake_player_object[8]=255u;
 /* Stock respawns culled actors from SaveBlock1's template copy: a witness
  * survives only while that copy still describes it. Index 3 is arbitrary;
  * the game looks a template up by localId. */
 SmNpcStaticWitness spawned={0};
 spawned.valid=1;spawned.local=2u;spawned.gfx=9u;spawned.movement_type=7u;
 spawned.event_x=14;spawned.event_y=15;
 uint8_t*tpl=fake_save_block+BPEI_SAVEBLOCK1_OBJECT_TEMPLATES+3u*BPEI_OBJECT_TEMPLATE_SIZE;
 assert(!sm_npc_spawn_template_matches(&npc_core,&spawned)); /* no template */
 tpl[0]=2u;tpl[1]=9u;half(tpl,4u,7u);half(tpl,6u,8u);tpl[9]=7u;
 assert(sm_npc_spawn_template_matches(&npc_core,&spawned));
 half(tpl,4u,12u); /* setobjectxyperm while the actor is culled */
 assert(!sm_npc_spawn_template_matches(&npc_core,&spawned));
 half(tpl,4u,7u);tpl[9]=2u; /* setobjectmovementtype */
 assert(!sm_npc_spawn_template_matches(&npc_core,&spawned));
 tpl[9]=7u;half(tpl,0x14u,0x4b0u); /* a hide flag is not a static witness */
 assert(!sm_npc_spawn_template_matches(&npc_core,&spawned));
 half(tpl,0x14u,0u);tpl[1]=10u;
 assert(!sm_npc_spawn_template_matches(&npc_core,&spawned));
 tpl[1]=9u;
 assert(sm_npc_spawn_template_matches(&npc_core,&spawned));
 fake_save_ptr=0x02025700u; /* unverified memory must fail closed */
 assert(!sm_npc_spawn_template_matches(&npc_core,&spawned));
 assert(!sm_npc_live_base(&npc_core,0u,32u));
 free(canvas);free(rom);
 puts("ROM-free dynamic event sprite decode and center clipping OK");
 return 0;
}
