/* SPDX-License-Identifier: MPL-2.0
 * Experimental BPEI original-core object-event sprite visualization.
 *
 * Reads *actual* active ObjectEvents (not ROM-static guessed spawns) and
 * renders only outside the original 240x160 picture. Object event positions,
 * graphics IDs, facing directions and flags are the unmodified game state.
 * Gfx frame bytes/palettes are taken from the user's BPEI ROM at audited
 * offsets, never embedded in this code. No emulator RAM/ROM modification.
 *
 * Limits: graphics are idle-frame only; complex animation/covering BG1 and
 * objects despawned beyond vanilla's object radius remain UNKNOWN.
 * Do NOT claim all offscreen NPCs are captured.
 */
#ifndef SMERALDO_HD_NPC_H
#define SMERALDO_HD_NPC_H
#include <mgba/core/core.h>
#include <stdint.h>
#include <stddef.h>
#include <string.h>
#include "emerald_world.h"
enum { SM_NPC_SLOTS=16, SM_NPC_SLOT_SIZE=36, SM_NPC_GBA_W=240, SM_NPC_GBA_H=160 };
typedef struct {
 int16_t last_x[SM_NPC_SLOTS],last_y[SM_NPC_SLOTS];
 uint8_t last_gid[SM_NPC_SLOTS],last_map_g[SM_NPC_SLOTS],last_map_n[SM_NPC_SLOTS];
 unsigned char stable[SM_NPC_SLOTS];
 int valid;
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
static int sm_hd_draw_live_npcs(struct mCore*core,const uint8_t*rom,size_t len,
 unsigned group,unsigned number,int camera_x,int camera_y,
 uint8_t*canvas,unsigned cw,unsigned ch,SmHdNpcState*state,
 unsigned*changed_pixels){
 if(changed_pixels)*changed_pixels=0;
 if(!core||!rom||!canvas||!state||!sm_npc_live_base(core,group,number)||
    len<0x508a0cu||memcmp(rom+0xac,"BPEI",4)!=0)return 0;
 int count=0;
 const uint32_t base=0x02037350u;
 for(unsigned k=1;k<SM_NPC_SLOTS;k++){
  uint32_t a=base+k*SM_NPC_SLOT_SIZE;
  uint32_t flags=core->busRead32(core,a);
  unsigned map_n=core->busRead8(core,a+9);
  unsigned map_g=core->busRead8(core,a+10);
  unsigned gfx=core->busRead8(core,a+5);
  int x=(int16_t)core->busRead16(core,a+16);
  int y=(int16_t)core->busRead16(core,a+18);
  if(!(flags&1u)||map_g!=group||map_n!=number||
     ((flags>>13)&1u)||x<7||y<7||x>165||y>165||
     gfx>=284){
   state->stable[k]=0;continue;
  }
  int same=state->valid&&state->last_x[k]==x&&state->last_y[k]==y&&
           state->last_gid[k]==gfx&&state->last_map_g[k]==map_g&&
           state->last_map_n[k]==map_n;
  if(same){
   if(state->stable[k]<255)state->stable[k]++;
  }else state->stable[k]=0;
  state->last_x[k]=(int16_t)x;state->last_y[k]=(int16_t)y;
  state->last_gid[k]=(uint8_t)gfx;
  state->last_map_g[k]=(uint8_t)map_g;
  state->last_map_n[k]=(uint8_t)map_n;
  if(state->stable[k]<4 || (flags&(2u|64u)))continue;
  unsigned face=core->busRead8(core,a+24)&15u;
  size_t asset,palette;int w,h,flip;
  if(!sm_npc_frame(rom,len,gfx,face,&asset,&palette,&w,&h,&flip))continue;
  const int left=(int)cw/2-camera_x+(x-7)*16+(16-w)/2;
  const int top=(int)ch/2-camera_y+(y-7)*16+16-h;
  int pix=sm_npc_draw_frame(canvas,cw,ch,rom,len,asset,palette,w,h,flip,left,top);
  if(pix){
   count++;
   if(changed_pixels)*changed_pixels+=(unsigned)pix;
  }
 }
 state->valid=1;
 return count;
}
#endif
