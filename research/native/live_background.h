/* SPDX-License-Identifier: MPL-2.0
 * Experimental original GBA live BG VRAM + palette renderer.
 * The original mGBA core is read-only; only the expanded presentation
 * is composited. Source: pret/pokeemerald/field_camera.c, tileset_anims.c.
 * No guessed map pixels or commercial graphics in source.
 */
#ifndef SMERALDO_LIVE_BACKGROUND_H
#define SMERALDO_LIVE_BACKGROUND_H
#include <mgba/core/core.h>
#include <stdint.h>
#include <stddef.h>
#include <string.h>
#define SM_BG_LIVE_TILES_BYTES 32768u
#define SM_BG_LIVE_PAL_COLORS 256u
typedef struct {
 unsigned width,height;
 size_t blocks,primary_meta,secondary_meta,primary_attrs,secondary_attrs;
} SmLiveBgLayout;
static uint16_t sm_bg_u16(const uint8_t*r,size_t at){
 return (uint16_t)(r[at]|((unsigned)r[at+1]<<8u));
}
static uint32_t sm_bg_u32(const uint8_t*r,size_t at){
 return (uint32_t)r[at]|((uint32_t)r[at+1]<<8u)|
        ((uint32_t)r[at+2]<<16u)|((uint32_t)r[at+3]<<24u);
}
static int sm_bg_pointer(const uint8_t*r,size_t len,size_t at,size_t*o){
 if(!r||!o||at>len||len-at<4)return 0;
 uint32_t p=sm_bg_u32(r,at);
 if(p<0x08000000u)return 0;
 *o=(size_t)(p-0x08000000u);
 return *o<len&&((*o&1u)==0u);
}
static int sm_live_bg_layout(const uint8_t*r,size_t len,size_t layout,SmLiveBgLayout*out){
 if(!r||!out||len<0xb0u||memcmp(r+0xacu,"BPEI",4u)||
    layout>len||len-layout<24u)return 0;
 unsigned mw=sm_bg_u32(r,layout),mh=sm_bg_u32(r,layout+4u);
 if(!mw||!mh||mw>1024u||mh>1024u)return 0;
 size_t blocks,primary,secondary,meta0,meta1,attr0,attr1;
 if(!sm_bg_pointer(r,len,layout+12u,&blocks)||
    (size_t)mw*mh>(len-blocks)/2u||
    !sm_bg_pointer(r,len,layout+16u,&primary)||
    !sm_bg_pointer(r,len,layout+20u,&secondary)||
    !sm_bg_pointer(r,len,primary+12u,&meta0)||
    !sm_bg_pointer(r,len,secondary+12u,&meta1)||
    !sm_bg_pointer(r,len,primary+16u,&attr0)||
    !sm_bg_pointer(r,len,secondary+16u,&attr1))return 0;
 *out=(SmLiveBgLayout){mw,mh,blocks,meta0,meta1,attr0,attr1};
 return 1;
}
/* Need each original overworld BG to share charbase 0, 4bpp graphics.
 * Do not assume this in battles, menus, affine backgrounds or unusual maps.
 */
static int sm_live_bg_capture(struct mCore*core,
 uint8_t tiles[SM_BG_LIVE_TILES_BYTES],
 uint16_t pal[SM_BG_LIVE_PAL_COLORS]){
 if(!core||!core->busRead16||!core->busRead8||!tiles||!pal)return 0;
 for(unsigned bg=1;bg<=3;bg++){
  unsigned reg=core->busRead16(core,0x04000008u+bg*2u);
  if(((reg>>2u)&3u)!=0u || (reg&0x80u))return 0;
 }
 for(unsigned i=0;i<SM_BG_LIVE_TILES_BYTES;i++)
  tiles[i]=(uint8_t)core->busRead8(core,0x06000000u+i);
 for(unsigned i=0;i<SM_BG_LIVE_PAL_COLORS;i++)
  pal[i]=(uint16_t)core->busRead16(core,0x05000000u+i*2u);
 return 1;
}
static void sm_bg_color(uint16_t raw,uint8_t*out){
 for(unsigned i=0;i<3;i++){
  unsigned v=(raw>>(5u*i))&31u;
  out[i]=(uint8_t)((v<<3u)|(v>>2u));
 }
 out[3]=255u;
}
/* Returns 0 on success. mode=0: opaque entire active layout;
 * mode=1: transparent except BG1 top pixels (NORMAL/SPLIT only).
 * Outside the genuine active ROM layout always remains alpha=0.
 * Character graphics and BG palettes are taken from ORIGINAL live RAM.
 */
static int sm_live_bg_render(const uint8_t*rom,size_t len,size_t layout,
 int camera_x,int camera_y,uint8_t*out,unsigned width,unsigned height,
 const uint8_t tiles[SM_BG_LIVE_TILES_BYTES],
 const uint16_t pal[SM_BG_LIVE_PAL_COLORS],unsigned mode){
 if(!rom||!out||!tiles||!pal||!width||!height||width>4096u||
    height>4096u||mode>1u)return -1;
 SmLiveBgLayout l;
 if(!sm_live_bg_layout(rom,len,layout,&l))return -2;
 memset(out,0,(size_t)width*height*4u);
 int left=camera_x-(int)width/2;
 int top=camera_y-(int)height/2;
 int x0=left>0?left/16:0;
 int y0=top>0?top/16:0;
 int x1=left+(int)width>0?(left+(int)width+15)/16:0;
 int y1=top+(int)height>0?(top+(int)height+15)/16:0;
 if(x1>(int)l.width)x1=(int)l.width;
 if(y1>(int)l.height)y1=(int)l.height;
 if(x0>=x1||y0>=y1)return 0;
 for(int my=y0;my<y1;my++)for(int mx=x0;mx<x1;mx++){
  size_t at=l.blocks+((size_t)my*l.width+(unsigned)mx)*2u;
  if(at>len||len-at<2u)return -3;
  unsigned metatile=sm_bg_u16(rom,at)&1023u;
  unsigned local=metatile>=512u?metatile-512u:metatile;
  size_t metabase=(metatile>=512u?l.secondary_meta:l.primary_meta)+(size_t)local*16u;
  size_t attrbase=(metatile>=512u?l.secondary_attrs:l.primary_attrs)+(size_t)local*2u;
  if(metabase>len||len-metabase<16u||attrbase>len||len-attrbase<2u)return -4;
  unsigned kind=(sm_bg_u16(rom,attrbase)>>12u)&15u;
  if(mode==1u&&kind!=0u&&kind!=2u)continue;
  for(unsigned iy=0;iy<16u;iy++)for(unsigned ix=0;ix<16u;ix++){
   int sx=mx*16+(int)ix-left,sy=my*16+(int)iy-top;
   if(sx<0||sy<0||sx>=(int)width||sy>=(int)height)continue;
   uint16_t color=pal[0];
   int opaque=mode==0u;
   unsigned first=mode==1u?1u:0u;
   unsigned subtile=(iy/8u)*2u+ix/8u;
   for(unsigned layer=first;layer<2u;layer++){
    unsigned ent=sm_bg_u16(rom,metabase+(layer*4u+subtile)*2u);
    unsigned tile=ent&1023u;
    unsigned tx=(ent&0x400u)?(7u-(ix%8u)):(ix%8u);
    unsigned ty=(ent&0x800u)?(7u-(iy%8u)):(iy%8u);
    size_t off=(size_t)tile*32u+ty*4u+tx/2u;
    unsigned packed=tiles[off];
    unsigned index=(tx&1u)?packed>>4u:packed&15u;
    if(!index)continue;
    color=pal[((ent>>12u)&15u)*16u+index];
    opaque=1;
   }
   if(opaque)sm_bg_color(color,out+((size_t)sy*width+(unsigned)sx)*4u);
  }
 }
 return 0;
}
/* Replace ONLY actual active map pixels, including transparent BG1
 * clearing within its proven map layout, never invented neighbor tiles.
 */
static void sm_live_bg_copy_active(uint8_t*target,const uint8_t*source,
 unsigned width,unsigned height,int camera_x,int camera_y,
 unsigned map_width,unsigned map_height){
 if(!target||!source)return;
 int left=camera_x-(int)width/2,top=camera_y-(int)height/2;
 int x0= -left; if(x0<0)x0=0;
 int y0= -top;if(y0<0)y0=0;
 int x1=(int)map_width*16-left;if(x1>(int)width)x1=(int)width;
 int y1=(int)map_height*16-top;if(y1>(int)height)y1=(int)height;
 if(x0>=x1||y0>=y1)return;
 for(int y=y0;y<y1;y++)
  memcpy(target+((size_t)y*width+(unsigned)x0)*4u,
         source+((size_t)y*width+(unsigned)x0)*4u,(size_t)(x1-x0)*4u);
}
#endif
