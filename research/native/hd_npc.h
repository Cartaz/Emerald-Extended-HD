/* SPDX-License-Identifier: MPL-2.0
 * Experimental BPEI original-core object-event sprite visualization.
 *
 * Reads *actual* active ObjectEvents (not ROM-static guessed spawns) and
 * renders only outside the original 240x160 picture. Object event positions,
 * graphics IDs, facing directions and flags are the unmodified game state.
 * Gfx frame bytes/palettes are taken from the user's BPEI ROM at audited
 * offsets, never embedded in this code. No emulator RAM/ROM modification.
 *
 * Live original Sprite animation command, 4bpp OBJ palette RAM and the
 * BG1 metatile foreground are read without altering the emulated game.
 * Limits: objects despawned beyond vanilla's radius, dynamic map edits,
 * special effects and uncovered visual cases remain UNKNOWN.
 * Do NOT claim all offscreen NPCs or all animations are captured.
 */
#ifndef SMERALDO_HD_NPC_H
#define SMERALDO_HD_NPC_H
#include <mgba/core/core.h>
#include <stdint.h>
#include <stddef.h>
#include <string.h>
#include <stdio.h>
#include "emerald_world.h"
enum { SM_NPC_SLOTS=16, SM_NPC_SLOT_SIZE=36, SM_NPC_GBA_W=240, SM_NPC_GBA_H=160 };
typedef struct {
 int16_t last_x[SM_NPC_SLOTS],last_y[SM_NPC_SLOTS];
 uint8_t last_gid[SM_NPC_SLOTS],last_map_g[SM_NPC_SLOTS],last_map_n[SM_NPC_SLOTS];
 unsigned char stable[SM_NPC_SLOTS];
 int valid;
 int trace;
} SmHdNpcState;
static uint16_t sm_npc_u16(const uint8_t*b,size_t at){
 return (uint16_t)(b[at]|(unsigned)b[at+1]<<8);
}
static uint32_t sm_npc_u32(const uint8_t*b,size_t at){
 return (uint32_t)b[at]|(uint32_t)b[at+1]<<8|
        (uint32_t)b[at+2]<<16|(uint32_t)b[at+3]<<24;
}
static int sm_npc_romptr(const uint8_t*b,size_t len,size_t at,size_t*dest){
 if(at>len||len-at<4)return 0;
 uint32_t p=sm_npc_u32(b,at);
 if(p<0x08000000u)return 0;
 size_t offset=(size_t)(p-0x08000000u);
 if(offset>=len)return 0;
 *dest=offset;return 1;
}
static int sm_npc_palette(const uint8_t*rom,size_t len,uint16_t tag,size_t*addr){
 const size_t begin=0x50890cu;
 if(begin+32u*8u>len)return 0;
 for(unsigned k=0;k<32;k++){
  size_t at=begin+k*8u;
  if(sm_npc_u16(rom,at+4)!=tag)continue;
  if(!sm_npc_romptr(rom,len,at,addr))return 0;
  return *addr+32<=len;
 }
 return 0;
}
static int sm_npc_frame(const uint8_t*rom,size_t len,unsigned id,
 unsigned facing,size_t*frame,size_t*palette,int*width,int*height,int*flip){
 if(id>=284 || facing<1 || facing>4 || len<0x508a0c)return 0;
 size_t info,animtable,cmd,frames,asset;
 if(!sm_npc_romptr(rom,len,0x502364u+(size_t)id*4u,&info)||
    info+36>len)return 0;
 int w=(int16_t)sm_npc_u16(rom,info+8);
 int h=(int16_t)sm_npc_u16(rom,info+10);
 if(w<8||w>64||h<8||h>64||w%8||h%8)return 0;
 if(!sm_npc_palette(rom,len,sm_npc_u16(rom,info+2),palette))return 0;
 if(!sm_npc_romptr(rom,len,info+24,&animtable)||
    !sm_npc_romptr(rom,len,info+28,&frames)||
    !sm_npc_romptr(rom,len,animtable+(size_t)(facing-1)*4,&cmd)||
    cmd+4>len)return 0;
 unsigned image_index=sm_npc_u16(rom,cmd);
 if(image_index>=64||frames+(size_t)image_index*8+8>len)return 0;
 if(!sm_npc_romptr(rom,len,frames+(size_t)image_index*8,&asset))return 0;
 unsigned bytes=sm_npc_u32(rom,frames+(size_t)image_index*8+4);
 if(bytes!=(unsigned)(w*h)/2u||asset>len||bytes>len-asset)return 0;
 *frame=asset;*width=w;*height=h;
 *flip=(sm_npc_u16(rom,cmd+2)&0x40u)!=0;
 return 1;
}
static int sm_npc_live_base(struct mCore*core,unsigned g,unsigned n){
 if(!core || !core->busRead8 || !core->busRead16 || !core->busRead32)return 0;
 /* ROM-BPEI verified at native stock frames 7000,7300:
  * player object #0 localId=255 and coordinates from original RAM. */
 const uint32_t base=0x02037350u;
 unsigned player=core->busRead8(core,base+8);
 unsigned mg=core->busRead8(core,base+10),mn=core->busRead8(core,base+9);
 return player==255 && mg==g && mn==n && (core->busRead8(core,base)&1u);
}
static int sm_npc_color(const uint8_t*rom,size_t len,size_t pal,unsigned idx,
                        unsigned char out[3]){
 size_t off=pal+idx*2u;
 if(idx>=16||off+2>len)return 0;
 unsigned value=sm_npc_u16(rom,off);
 for(unsigned c=0;c<3;c++){
  unsigned n=(value>>(c*5))&31u;
  out[c]=(unsigned char)((n<<3)|(n>>2));
 }
 return 1;
}
static int sm_npc_draw_frame(uint8_t*canvas,unsigned cw,unsigned ch,
       const uint8_t*rom,size_t len,
       size_t frame,size_t palette,int w,int h,int flip,int left,int top){
 if(!canvas||!rom||w<=0||h<=0||cw<240||ch<160)return 0;
 const int gba_left=(int)(cw-240u)/2,gba_top=(int)(ch-160u)/2;
 int painted=0;
 for(int y=0;y<h;y++)for(int x=0;x<w;x++){
  int px=left+x,py=top+y;
  if(px<0||py<0||px>=(int)cw||py>=(int)ch)continue;
  if(px>=gba_left&&px<gba_left+240&&py>=gba_top&&py<gba_top+160)continue;
  int sx=flip?w-1-x:x;
  size_t tile=(size_t)(y/8)*(size_t)(w/8)+(size_t)(sx/8);
  size_t at=frame+tile*32u+(size_t)(y%8)*4u+(size_t)(sx%8)/2u;
  if(at>=len)continue;
  unsigned char packed=rom[at];
  unsigned color=(sx&1)?packed>>4:packed&15u;
  if(!color)continue;
  unsigned char rgb[3];
  if(!sm_npc_color(rom,len,palette,color,rgb))continue;
  unsigned char*dst=canvas+((size_t)py*cw+(unsigned)px)*4u;
  dst[0]=rgb[0];dst[1]=rgb[1];dst[2]=rgb[2];dst[3]=255;
  painted++;
 }
 return painted;
}

/* The running original Sprite.animNum and .animCmdIndex, not a guessed
 * idle facing, determine the frame and flips. See pret/pokeemerald/sprite.c.
 * The caller has independently matched gSprites to real ObjectEvents. */
static int sm_npc_frame_live(const uint8_t*rom,size_t len,unsigned id,
 unsigned anim_no,unsigned cmd_no,size_t*frame,size_t*palette,
 int*width,int*height,unsigned*flips){
 if(!rom||!frame||!palette||!width||!height||!flips||
    id>=284u||anim_no>=32u||cmd_no>=32u||len<0x508a0cu)return 0;
 size_t info,table,cmd,frames,asset;
 if(!sm_npc_romptr(rom,len,0x502364u+(size_t)id*4u,&info)||
    info+36u>len)return 0;
 int w=(int16_t)sm_npc_u16(rom,info+8u);
 int h=(int16_t)sm_npc_u16(rom,info+10u);
 if(w<8||w>64||h<8||h>64||w%8||h%8)return 0;
 if(!sm_npc_palette(rom,len,sm_npc_u16(rom,info+2u),palette))return 0;
 if(!sm_npc_romptr(rom,len,info+24u,&table)||
    !sm_npc_romptr(rom,len,info+28u,&frames)||
    table>len||(size_t)anim_no>(len-table)/4u||
    !sm_npc_romptr(rom,len,table+(size_t)anim_no*4u,&cmd)||
    (size_t)cmd_no>=(len-cmd)/4u)return 0;
 size_t command=cmd+(size_t)cmd_no*4u;
 unsigned image=sm_npc_u16(rom,command);
 /* 0xfffe/0xffff are animation controls, not sprite images. */
 if(image>=64u||frames>len||(size_t)image>=(len-frames)/8u)return 0;
 size_t at=frames+(size_t)image*8u;
 if(!sm_npc_romptr(rom,len,at,&asset))return 0;
 unsigned bytes=sm_npc_u32(rom,at+4u);
 if(bytes!=(unsigned)(w*h)/2u||bytes>len-asset)return 0;
 *frame=asset;*width=w;*height=h;
 *flips=(unsigned)((sm_npc_u16(rom,command+2u)>>6u)&3u);
 return 1;
}
/* Extension of the existing ROM pixel painter: both native h/v flips. */
static int sm_npc_draw_frame_flips(uint8_t*canvas,unsigned cw,unsigned ch,
 const uint8_t*rom,size_t len,size_t frame,size_t palette,
 int w,int h,unsigned flips,int left,int top,
 const uint8_t*bg1,int covered_by_bg1,const uint16_t*live_obj_palette){
 if(!canvas||!rom||w<=0||h<=0||cw<240||ch<160)return 0;
 const int gba_left=((int)cw-240)/2,gba_top=((int)ch-160)/2;
 int painted=0;
 for(int y=0;y<h;y++)for(int x=0;x<w;x++){
  int px=left+x,py=top+y;
  if(px<0||py<0||px>=(int)cw||py>=(int)ch)continue;
  if(px>=gba_left&&px<gba_left+240&&py>=gba_top&&py<gba_top+160)continue;
  int sx=(flips&1u)?w-1-x:x;
  int sy=(flips&2u)?h-1-y:y;
  size_t tile=(size_t)(sy/8)*(size_t)(w/8)+(size_t)(sx/8);
  size_t at=frame+tile*32u+(size_t)(sy%8)*4u+(size_t)(sx%8)/2u;
  if(at>=len)continue;
  unsigned char packed=rom[at];
  unsigned color=(sx&1)?packed>>4:packed&15u;
  if(!color)continue;
  unsigned char rgb[3];
  if(live_obj_palette){
   unsigned raw=live_obj_palette[color];
   for(unsigned c=0;c<3u;c++){
    unsigned v=(raw>>(c*5u))&31u;
    rgb[c]=(unsigned char)((v<<3u)|(v>>2u));
   }
  }else if(!sm_npc_color(rom,len,palette,color,rgb))continue;
  unsigned char*dst=canvas+((size_t)py*cw+(unsigned)px)*4u;
  if(bg1&&covered_by_bg1&&bg1[((size_t)py*cw+(unsigned)px)*4u+3u]){
   /* Original BG1 has higher hardware priority than standard OBJ sprites.
    * Keep the ROM-authentic foreground pixel instead of projecting a
    * character through a tree or wall. */
   memcpy(dst,bg1+((size_t)py*cw+(unsigned)px)*4u,4u);
   continue;
  }
  dst[0]=rgb[0];dst[1]=rgb[1];dst[2]=rgb[2];dst[3]=255;
  painted++;
 }
 return painted;
}
static int sm_npc_runtime_pointer_match(struct mCore*core,
 const uint8_t*rom,size_t len,unsigned gfx,uint32_t sprite,unsigned event_slot){
 if(gfx>=284||sprite<0x02000000u||sprite>=0x02040000u)return 0;
 size_t info;
 if(!sm_npc_romptr(rom,len,0x502364u+(size_t)gfx*4u,&info)||
    info+36>len)return 0;
 return (core->busRead32(core,sprite+8u)==sm_npc_u32(rom,info+24u)) &&
        (core->busRead32(core,sprite+12u)==sm_npc_u32(rom,info+28u)) &&
        (core->busRead16(core,sprite+0x2eu)==event_slot) &&
        (core->busRead16(core,sprite+0x3eu)&1u);
}
static int sm_npc_oam_x(unsigned x){return (x&0x100u)?(int)(x&511u)-512:(int)(x&511u);}
static int sm_npc_oam_y(unsigned y){return (y&0x80u)?(int)(y&255u)-256:(int)(y&255u);}
static int sm_npc_pos(struct mCore*core,uint32_t sprite,int*px,int*py){
 if(!core||!px||!py)return 0;
 *px=(int16_t)core->busRead16(core,sprite+0x20u)
    +(int16_t)core->busRead16(core,sprite+0x24u)
    +(int8_t)core->busRead8(core,sprite+0x28u);
 *py=(int16_t)core->busRead16(core,sprite+0x22u)
    +(int16_t)core->busRead16(core,sprite+0x26u)
    +(int8_t)core->busRead8(core,sprite+0x29u);
 return *px>=-1024&&*px<=1024&&*py>=-1024&&*py<=1024;
}

/* Verified original OBJ tile bytes from mGBA VRAM. When this loaded 4bpp
 * frame differs from the selected genuine ROM command, do not synthesize
 * a possibly stale/special actor. An unknown actor stays unrendered. */
static int sm_npc_read_verified_vram(struct mCore*core,const uint8_t*rom,
 size_t len,size_t asset,unsigned oam_tile,unsigned bytes,uint8_t*out){
 if(!core||!core->busRead8||!rom||!out||!bytes||bytes>2048u||
    asset>len||bytes>len-asset||oam_tile>=1024u||
    oam_tile*32u+bytes>0x8000u)return 0;
 unsigned equal=0;
 for(unsigned i=0;i<bytes;i++){
  uint8_t val=(uint8_t)core->busRead8(core,0x06010000u+oam_tile*32u+i);
  out[i]=val;
  equal+=(val==rom[asset+i]);
 }
 return equal==bytes;
}

/* All keys come from the active original Sprite RAM. The stock sprite.c
 * SortSprites puts smaller priority and larger Y earlier in the OAM list.
 * Since smaller OAM indices appear IN FRONT, our RGB compositing does the
 * reverse: largest priority, smallest Y and largest spriteId first. */
typedef struct {
 unsigned object_slot,sprite_id,priority,flips,behind_bg1,vram_index;
 int left,top,w,h;
 size_t frame,palette;
 uint16_t live_palette[16];
} SmNpcDrawCommand;

static int sm_npc_is_behind(const SmNpcDrawCommand*a,const SmNpcDrawCommand*b){
 if(a->priority!=b->priority)return a->priority>b->priority;
 if(a->top!=b->top)return a->top<b->top;
 return a->sprite_id>b->sprite_id;
}
static void sm_npc_sort_back_to_front(SmNpcDrawCommand*cmd,unsigned n){
 for(unsigned i=1u;i<n;i++){
  SmNpcDrawCommand value=cmd[i];
  unsigned j=i;
  while(j && sm_npc_is_behind(&value,&cmd[j-1u])){
   cmd[j]=cmd[j-1u];
   j--;
  }
  cmd[j]=value;
 }
}

static int sm_hd_draw_live_npcs(struct mCore*core,const uint8_t*rom,size_t len,
 unsigned group,unsigned number,int camera_x,int camera_y,
 uint8_t*canvas,const uint8_t*bg1,unsigned cw,unsigned ch,SmHdNpcState*state,
 unsigned*changed_pixels){
 if(changed_pixels)*changed_pixels=0;
 (void)camera_x;(void)camera_y;
 if(!core||!rom||!canvas||!state||!sm_npc_live_base(core,group,number)||
    len<0x508a0cu||memcmp(rom+0xac,"BPEI",4)!=0)return 0;
 const uint32_t ob=0x02037350u,sb=0x02020630u;
 unsigned player_id=core->busRead8(core,ob+4u);
 unsigned player_gfx=core->busRead8(core,ob+5u);
 if(player_id>=64u)return 0;
 uint32_t ps=sb+player_id*0x44u;
 if(!sm_npc_runtime_pointer_match(core,rom,len,player_gfx,ps,0u)||
    (core->busRead16(core,ps+0x3eu)&4u))return 0;
 int player_x,player_y;
 if(!sm_npc_pos(core,ps,&player_x,&player_y))return 0;
 int ox=sm_npc_oam_x(core->busRead16(core,ps+2u));
 int oy=sm_npc_oam_y(core->busRead16(core,ps));
 if(ox<0||ox>=240||oy<0||oy>=160)return 0;
 const int adjust_x=ox-player_x,adjust_y=oy-player_y;
 if(adjust_x< -256||adjust_x>256||adjust_y< -256||adjust_y>256)return 0;
 SmNpcDrawCommand commands[SM_NPC_SLOTS]={{0}};
 uint8_t loaded_tiles[SM_NPC_SLOTS][2048u];
 unsigned n=0;
 const unsigned bg1_priority=(unsigned)(core->busRead16(core,0x0400000au)&3u);
 for(unsigned k=1;k<SM_NPC_SLOTS;k++){
  uint32_t obj=ob+k*SM_NPC_SLOT_SIZE;
  uint32_t flags=core->busRead32(core,obj);
  if(!(flags&1u)||((flags>>13u)&1u)||
     core->busRead8(core,obj+9u)!=number||
     core->busRead8(core,obj+10u)!=group)continue;
  unsigned sprite_id=core->busRead8(core,obj+4u);
  unsigned gfx=core->busRead8(core,obj+5u);
  if(sprite_id>=64u)continue;
  uint32_t sprite=sb+sprite_id*0x44u;
  if(!sm_npc_runtime_pointer_match(core,rom,len,gfx,sprite,k))continue;
  unsigned sprite_flags=core->busRead16(core,sprite+0x3eu);
  /* Script-controlled invisible events never become HD inventions. */
  if((sprite_flags&4u)&&!(flags&(1u<<14u)))continue;
  unsigned anim=core->busRead8(core,sprite+0x2au);
  unsigned command=core->busRead8(core,sprite+0x2bu);
  SmNpcDrawCommand*item=&commands[n];
  if(!sm_npc_frame_live(rom,len,gfx,anim,command,
               &item->frame,&item->palette,&item->w,&item->h,&item->flips))
   continue;
  int sx,sy;
  if(!sm_npc_pos(core,sprite,&sx,&sy))continue;
  item->object_slot=k;
  item->sprite_id=sprite_id;
  item->left=(int)(cw-240u)/2+sx+adjust_x;
  item->top=(int)(ch-160u)/2+sy+adjust_y;
  unsigned attr2=core->busRead16(core,sprite+4u);
  unsigned bytes=(unsigned)(item->w*item->h)/2u;
  if((core->busRead16(core,sprite)&0x2000u) ||
     (core->busRead8(core,sprite+0x3fu)&0x40u) ||
     !sm_npc_read_verified_vram(core,rom,len,item->frame,attr2&1023u,
                                 bytes,loaded_tiles[n])){
   if(state->trace)fprintf(stderr,"NPC_VRAM_UNVERIFIED k=%u sprite=%u\n",k,sprite_id);
   continue;
  }
  item->vram_index=n;
  unsigned obj_priority=(attr2>>10u)&3u;
  unsigned subpriority=core->busRead8(core,sprite+0x43u);
  item->priority=(obj_priority<<8u)|subpriority;
  item->behind_bg1=obj_priority>bg1_priority;
  unsigned pal_bank=(attr2>>12u)&15u;
  for(unsigned c=0;c<16;c++)
   item->live_palette[c]=(uint16_t)core->busRead16(core,
                                  0x05000200u+pal_bank*32u+c*2u);
  if(state->trace)
   fprintf(stderr,"NPC_QUEUE k=%u sprite=%u anim=%u cmd=%u z=%u y=%d x=%d\n",
           k,sprite_id,anim,command,item->priority,item->top,item->left);
  n++;
 }
 sm_npc_sort_back_to_front(commands,n);
 int count=0;
 for(unsigned i=0;i<n;i++){
  const SmNpcDrawCommand*item=&commands[i];
  /* Paint only the runtime tiles confirmed byte-for-byte against the
   * loaded ROM frame; do not draw stale/unidentified OBJ VRAM contents. */
  int pixels=sm_npc_draw_frame_flips(canvas,cw,ch,
                  loaded_tiles[item->vram_index],(size_t)(item->w*item->h)/2u,
                  0u,item->palette,item->w,item->h,
                  item->flips,item->left,item->top,
                  bg1,(int)item->behind_bg1,item->live_palette);
  if(state->trace)
   fprintf(stderr,"NPC_LAYER k=%u sprite=%u order=%u z=%u pixels=%d\n",
           item->object_slot,item->sprite_id,i,item->priority,pixels);
  if(pixels){
   count++;
   if(changed_pixels)*changed_pixels+=(unsigned)pixels;
  }
 }
 state->valid=1;
 return count;
}

#endif
