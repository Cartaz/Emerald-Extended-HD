/* SPDX-License-Identifier: MPL-2.0 */
#include "emerald_map.h"
#include <stdlib.h>
#include <string.h>
#define GBA_ROM_BASE 0x08000000u
#define TILE_BYTES 32
#define MAX_TILES 512

struct Src {const uint8_t *b; size_t len;};
static int u16(struct Src s,size_t o,uint16_t *v){if(o>s.len||s.len-o<2)return 0;*v=(uint16_t)(s.b[o]|s.b[o+1]<<8);return 1;}
static int u32(struct Src s,size_t o,uint32_t *v){if(o>s.len||s.len-o<4)return 0;*v=(uint32_t)s.b[o]|(uint32_t)s.b[o+1]<<8|(uint32_t)s.b[o+2]<<16|(uint32_t)s.b[o+3]<<24;return 1;}
static int ptr(struct Src s,size_t o,size_t *dest){uint32_t u;if(!u32(s,o,&u)||u<GBA_ROM_BASE)return 0;*dest=(size_t)(u-GBA_ROM_BASE);return *dest<s.len;}
static int lz77(struct Src s,size_t pos,uint8_t *out,size_t max_len,size_t *written){
 if(pos>s.len||s.len-pos<4||s.b[pos]!=0x10)return 0;
 size_t total=(size_t)s.b[pos+1]|((size_t)s.b[pos+2]<<8)|((size_t)s.b[pos+3]<<16);
 if(total>max_len||total==0)return 0;
 pos+=4;size_t n=0;
 while(n<total){
  if(pos>=s.len)return 0;
  unsigned flags=s.b[pos++];
  for(int bit=7;bit>=0&&n<total;--bit){
   if((flags>>bit)&1){
    if(pos>s.len||s.len-pos<2)return 0;
    unsigned a=s.b[pos++],b=s.b[pos++];size_t distance=((a&0xfu)<<8|b)+1u,run=(a>>4)+3u;
    if(distance>n)return 0;
    for(size_t k=0;k<run&&n<total;k++){out[n]=out[n-distance];n++;}
   }else{if(pos>=s.len)return 0;out[n++]=s.b[pos++];}
  }
 }
 *written=total;return 1;
}
struct Tileset {size_t pal,meta,attrs;uint8_t*tiles;size_t tiles_length;};
static int load_tileset(struct Src s,size_t pos,struct Tileset *out){
 if(pos>s.len||s.len-pos<24||s.b[pos]>1||s.b[pos+1]>1)return 0;
 size_t tiles;if(!ptr(s,pos+4,&tiles)||!ptr(s,pos+8,&out->pal)||!ptr(s,pos+12,&out->meta))return 0;
 /* Layer attributes are an optional diagnostic resource for the
  * background renderer, but mandatory for its exact BG1 mask. */
 if(!ptr(s,pos+16,&out->attrs))out->attrs=0;
 out->tiles=calloc(MAX_TILES,TILE_BYTES);if(!out->tiles)return 0;
 if(s.b[pos]){
   if(!lz77(s,tiles,out->tiles,MAX_TILES*TILE_BYTES,&out->tiles_length))return 0;
 }else{
   size_t bytes=s.len-tiles;
   if(bytes>MAX_TILES*TILE_BYTES)bytes=MAX_TILES*TILE_BYTES;
   memcpy(out->tiles,s.b+tiles,bytes);out->tiles_length=bytes;
 }
 return 1;
}
static void bg555(uint16_t c,uint8_t *rgb){for(int a=0;a<3;a++){unsigned n=(c>>(a*5))&31;rgb[a]=(uint8_t)((n<<3)|(n>>2));}}
static void tile8(uint8_t* out,size_t pitch,unsigned width,unsigned height,
 unsigned x,unsigned y,uint16_t e,const struct Tileset *primary,const struct Tileset *secondary,
 const uint8_t palettes[16][16][3]){
 unsigned ti=e&1023;const struct Tileset *source=ti<512?primary:secondary;
 if(ti>=512)ti-=512;
 if((size_t)(ti+1)*32>source->tiles_length)return;
 const uint8_t* t=source->tiles+(size_t)ti*32;
 for(unsigned sy=0;sy<8;sy++)for(unsigned sx=0;sx<8;sx++){
  unsigned px=x+sx,py=y+sy;if(px>=width||py>=height)continue;
  unsigned tx=e&0x400?7-sx:sx,ty=e&0x800?7-sy:sy;
  uint8_t byte=t[ty*4+tx/2];unsigned id=tx&1?byte>>4:byte&15;
  if(id==0)continue;
  uint8_t* dest=out+(size_t)py*pitch+px*4;
  memcpy(dest,palettes[(e>>12)&15][id],3);dest[3]=255;
 }
}
static int emerald_map_render_internal(const uint8_t*rom,size_t len,size_t layout,
 size_t tileset_layout,int cx,int cy,
 uint8_t*out,size_t pitch,unsigned w,unsigned h,unsigned border_radius_metatiles,
 unsigned extra_east_metatiles,int foreground_only){
 if(!rom||!out||len<0xC0||memcmp(rom+0xAC,"BPEI",4)!=0||!w||!h||w>4096||h>4096||
    pitch<(size_t)w*4 || pitch>SIZE_MAX/h || border_radius_metatiles>7 || extra_east_metatiles>1)return -1;
 struct Src s={rom,len};uint32_t lw,lh;size_t blocks,p,s2,border=0;
 if(!u32(s,layout,&lw)||!u32(s,layout+4,&lh)||
    lw==0||lh==0||lw>1024||lh>1024||
    !ptr(s,layout+12,&blocks)||!ptr(s,tileset_layout+16,&p)||!ptr(s,tileset_layout+20,&s2)||
    (size_t)lw*lh>(len-blocks)/2)return -2;
 if(border_radius_metatiles && (!ptr(s,layout+8,&border)||len-border<8))return -2;
 struct Tileset primary={0},secondary={0};int status=-3;
 if(!load_tileset(s,p,&primary)||!load_tileset(s,s2,&secondary))goto done;
 uint8_t pal[16][16][3];
 for(unsigned k=0;k<16;k++){
  size_t po=(k<6?primary.pal:secondary.pal)+k*32;
  for(unsigned c=0;c<16;c++){
   uint16_t raw;if(!u16(s,po+c*2,&raw))goto done;
   bg555(raw,pal[k][c]);
  }
 }
 for(unsigned y=0;y<h;y++){
  uint8_t *row=out+(size_t)y*pitch;
  for(unsigned x=0;x<w;x++){memset(row+4*x,0,4);if(!foreground_only)row[4*x+3]=255;}
 }
 int left=cx-(int)w/2,top=cy-(int)h/2;
 int first_x=(left>=0?left:left-15)/16,first_y=(top>=0?top:top-15)/16;
 int last_x=(left+(int)w-1>=0?left+(int)w-1:left+(int)w-1-15)/16;
 int last_y=(top+(int)h-1>=0?top+(int)h-1:top+(int)h-1-15)/16;
 for(int my=first_y;my<=last_y;my++)for(int mx=first_x;mx<=last_x;mx++){
  const int inside=(my>=0 && mx>=0 && my<(int)lh && mx<(int)lw);
  if(!inside && (!border_radius_metatiles ||
       mx<-(int)border_radius_metatiles || my<-(int)border_radius_metatiles ||
       mx>=(int)lw+(int)border_radius_metatiles+(int)extra_east_metatiles ||
       my>=(int)lh+(int)border_radius_metatiles))continue;
  uint16_t block;
  if(inside){
   if(!u16(s,blocks+((size_t)my*lw+mx)*2,&block))goto done;
  }else{
   /* pret/pokeemerald fieldmap.c GetBorderBlockAt(x,y): (x+1)&1.
    * Layout-relative x = backup-x - MAP_OFFSET (7), so the two +1/+7
    * offsets cancel. Use local metatile parity even for negative positions. */
   unsigned phase=((unsigned)mx&1u)|(((unsigned)my&1u)<<1);
   if(!u16(s,border+(size_t)phase*2,&block))goto done;
  }
  unsigned mid=block&1023;size_t maddr=(mid<512?primary.meta:secondary.meta)+(size_t)(mid<512?mid:mid-512)*16;
  if(maddr>len||len-maddr<16)goto done;
  int base_x=mx*16-left,base_y=my*16-top;
  for(int by=0;by<16;by++)for(int bx=0;bx<16;bx++){
    int px=base_x+bx,py=base_y+by;
    if(!foreground_only&&px>=0&&py>=0&&px<(int)w&&py<(int)h){
      uint8_t *dst=out+(size_t)py*pitch+(size_t)px*4;
      memcpy(dst,pal[0][0],3);dst[3]=255;
    }
  }
  if(foreground_only){
   const struct Tileset*which=mid<512?&primary:&secondary;
   size_t idx=mid<512?mid:mid-512;
   uint16_t attr;
   if(!which->attrs||!u16(s,which->attrs+idx*2u,&attr))goto done;
   unsigned kind=(attr>>12u)&15u;
   /* field_camera.c: NORMAL and SPLIT use tiles[4..7] as BG1.
    * COVERED uses BG2 and leaves BG1 transparent. */
   if(kind!=0u&&kind!=2u)continue;
  }
  for(unsigned layer=foreground_only?1u:0u;layer<2;layer++)for(unsigned k=0;k<4;k++){
   uint16_t entry;if(!u16(s,maddr+(layer*4+k)*2,&entry))goto done;
   int tile_x=base_x+(int)(k%2)*8,tile_y=base_y+(int)(k/2)*8;
   // Clip partially visible 8x8 tile by rendering in a temporary buffer.
   uint8_t temp[8*8*4];
   for(unsigned q=0;q<64;q++){
    memcpy(temp+q*4,pal[0][0],3);temp[q*4+3]=255;
   }
   tile8(temp,8*4,8,8,0,0,entry,&primary,&secondary,pal);
   for(int j=0;j<8;j++)for(int i=0;i<8;i++){
    int px=tile_x+i,py=tile_y+j;
    if(px<0||py<0||px>=(int)w||py>=(int)h)continue;
    // Palette index 0 is transparent, not just a colour equal to backdrop.
    unsigned ix=(entry&0x400)?7-i:i,iy=(entry&0x800)?7-j:j;
    unsigned tid=entry&1023;
    const struct Tileset *t=tid<512?&primary:&secondary;
    if(tid>=512)tid-=512;
    if((size_t)(tid+1)*32>t->tiles_length)continue;
    uint8_t byte=t->tiles[(size_t)tid*32+iy*4+ix/2];
    if(((ix&1)?byte>>4:byte&15)==0)continue;
    memcpy(out+(size_t)py*pitch+(size_t)px*4,temp+(j*8+i)*4,4);
   }
  }
 }
 status=0;
done:
 free(primary.tiles);free(secondary.tiles);return status;
}

/* Connected maps contribute metatile IDs while the GBA keeps the active
 * map's palettes and tileset definitions; see pret/pokeemerald fieldmap.c.
 * Preserve the target's layout ID but render through active tileset resources.
 */
int emerald_map_render_in_active_tileset(const uint8_t*rom,size_t len,
 size_t connected_layout,size_t active_layout,int cx,int cy,
 uint8_t*out,size_t pitch,unsigned w,unsigned h){
 return emerald_map_render_internal(rom,len,connected_layout,active_layout,
                                   cx,cy,out,pitch,w,h,0,0,0);
}

int emerald_map_render_with_border(const uint8_t*rom,size_t len,size_t layout,
 int cx,int cy,uint8_t*out,size_t pitch,unsigned w,unsigned h,
 unsigned border_radius_metatiles){
 return emerald_map_render_internal(rom,len,layout,layout,cx,cy,
                                   out,pitch,w,h,border_radius_metatiles,0,0);
}

/* The stock active map backup is width+15, height+14:
 * 7 metatiles west/north/south and 8 east. This asymmetric renderer
 * is for original fieldmap semantics only. */
int emerald_map_render_active_backup_border(const uint8_t*rom,size_t len,
 size_t layout,int cx,int cy,uint8_t*out,size_t pitch,unsigned w,unsigned h){
 return emerald_map_render_internal(rom,len,layout,layout,cx,cy,
                                   out,pitch,w,h,7,1,0);
}

/* Transparent alpha mask of BG1 from the active map's genuine ROM
 * metatile attributes; only NORMAL and SPLIT top tiles cover sprites.
 * No border/connection inference; unresolved terrain remains transparent. */
int emerald_map_render_bg1_mask(const uint8_t*rom,size_t len,size_t layout,
 int cx,int cy,uint8_t*out,size_t pitch,unsigned w,unsigned h){
 return emerald_map_render_internal(rom,len,layout,layout,cx,cy,
                                   out,pitch,w,h,0,0,1);
}

/* Foreground alpha: faithfully reuse the stock finite backup/connection
 * metatile placements. It has transparent pixels when vanilla BG1 is absent. */
int emerald_map_render_bg1_active_backup_mask(const uint8_t*rom,size_t len,
 size_t layout,int cx,int cy,uint8_t*out,size_t pitch,unsigned w,unsigned h){
 return emerald_map_render_internal(rom,len,layout,layout,cx,cy,
                                    out,pitch,w,h,7,1,1);
}
int emerald_map_render_bg1_in_active_tileset(const uint8_t*rom,size_t len,
 size_t linked_layout,size_t active_layout,int cx,int cy,
 uint8_t*out,size_t pitch,unsigned w,unsigned h){
 return emerald_map_render_internal(rom,len,linked_layout,active_layout,
                                    cx,cy,out,pitch,w,h,0,0,1);
}

/* Preserve the historical black-outside API for all existing callers. */
int emerald_map_render(const uint8_t*rom,size_t len,size_t layout,int cx,int cy,
 uint8_t*out,size_t pitch,unsigned w,unsigned h){
 return emerald_map_render_with_border(rom,len,layout,cx,cy,out,pitch,w,h,0);
}

int emerald_map_layout_for_group(const uint8_t*rom,size_t len,size_t table,
        unsigned group,unsigned map,size_t*layout){
 if(!rom||!layout||len<0xC0||memcmp(rom+0xac,"BPEI",4)!=0||group>=256||map>=256)return -1;
 struct Src src={rom,len};size_t header_array,header;
 if(!ptr(src,table+(size_t)group*4,&header_array)||
    !ptr(src,header_array+(size_t)map*4,&header)||
    !ptr(src,header,layout))return -2;
 return 0;
}
