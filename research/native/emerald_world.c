/* SPDX-License-Identifier: MPL-2.0 */
#include "emerald_world.h"
#include "emerald_map.h"
#include <limits.h>
#include <string.h>
#include <stdlib.h>

#define GROUP_TABLE 0x4832bcu
#define BASE 0x08000000u

static uint32_t rd32(const uint8_t*b,size_t at) {
 return (uint32_t)b[at]|(uint32_t)b[at+1]<<8|
        (uint32_t)b[at+2]<<16|(uint32_t)b[at+3]<<24;
}
static int rdptr(const uint8_t*b,size_t len,size_t at,size_t*result) {
 if(at>len || len-at<4)return 0;
 uint32_t value=rd32(b,at);
 if(value<BASE)return 0;
 size_t off=(size_t)(value-BASE);
 if(off>=len || (off&3))return 0;
 *result=off;return 1;
}
int emerald_world_lookup(const EmeraldWorld*w,unsigned g,unsigned n) {
 if(!w||g>=EM_WORLD_GROUPS||n>=w->group_count[g])return -1;
 return (int)(w->group_start[g]+n);
}
int emerald_world_init(const uint8_t*b,size_t len,EmeraldWorld*w) {
 if(!w||!b||len<GROUP_TABLE+EM_WORLD_GROUPS*4||len<0xc0||
    memcmp(b+0xac,"BPEI",4))return -1;
 size_t starts[EM_WORLD_GROUPS];
 for(unsigned i=0;i<EM_WORLD_GROUPS;i++)
  if(!rdptr(b,len,GROUP_TABLE+i*4,&starts[i]))return -2;
 unsigned k=0;
 memset(w,0,sizeof(*w));
 for(unsigned g=0;g<EM_WORLD_GROUPS;g++){
  size_t end=g+1<EM_WORLD_GROUPS?starts[g+1]:GROUP_TABLE;
  if(end<starts[g]||(end-starts[g])%4)return -3;
  size_t n=(end-starts[g])/4;
  if(n>UINT16_MAX || k+n>EM_WORLD_MAPS)return -4;
  w->group_start[g]=(uint16_t)k;w->group_count[g]=(uint16_t)n;
  for(unsigned id=0;id<n;id++){
   size_t hdr,layout,blocks;
   if(!rdptr(b,len,starts[g]+4*id,&hdr)||hdr>len||len-hdr<28 ||
      !rdptr(b,len,hdr,&layout)||layout>len||len-layout<24 ||
      !rdptr(b,len,layout+12,&blocks))return -5;
   uint32_t width=rd32(b,layout),height=rd32(b,layout+4);
   if(!width||!height||width>160||height>160 ||
      blocks>len || (size_t)width*height>(len-blocks)/2)return -6;
   EmeraldWorldMap*m=&w->maps[k++];
   m->group=(uint16_t)g;m->number=(uint16_t)id;
   m->map_type=b[hdr+23];
   m->header=hdr;m->layout=layout;
   m->width=(uint16_t)width;m->height=(uint16_t)height;
   if(rd32(b,hdr+12)!=0){
    size_t conn,items;
    if(!rdptr(b,len,hdr+12,&conn)||conn>len||len-conn<8 ||
       !rdptr(b,len,conn+4,&items))return -7;
    uint32_t count=rd32(b,conn);
    if(count>64||items>len ||count>(len-items)/12)return -8;
    m->connections=items;m->connection_count=count;
   }
  }
 }
 return k==EM_WORLD_MAPS?0:-9;
}
static int visible(const EmeraldWorldMap*m,int x,int y,int origin_x,int origin_y,int vw,int vh){
 return x<origin_x+vw&&y<origin_y+vh &&
        x+(int)m->width*16>origin_x &&
        y+(int)m->height*16>origin_y;
}

/* All cardinal coordinates have one owner, including inverse validation. */
static int connection_delta(const EmeraldWorldMap*from,
 const EmeraldWorldMap*dest,uint32_t direction,int32_t offset,int*x,int*y){
 if(direction<1||direction>4||offset< -2048||offset>2048)return 0;
 *x=*y=0;
 if(direction==1){*x=offset*16;*y=(int)from->height*16;}
 if(direction==2){*x=offset*16;*y=-(int)dest->height*16;}
 if(direction==3){*x=-(int)dest->width*16;*y=offset*16;}
 if(direction==4){*x=(int)from->width*16;*y=offset*16;}
 return 1;
}
/* A geographic edge must lead back to exactly the same placement.
 * A one-way/invalid record cannot authenticate a larger local chart. */
static int reciprocal_connection(const uint8_t*b,size_t len,
 const EmeraldWorld*w,unsigned source,unsigned target,int dx,int dy){
 const EmeraldWorldMap*dest=&w->maps[target];
 int found=0;
 for(unsigned j=0;j<dest->connection_count;j++){
  size_t at=dest->connections+(size_t)j*12;
  if(at>len||len-at<12)return -1;
  if(emerald_world_lookup(w,b[at+8],b[at+9])!=(int)source)continue;
  int rx,ry;
  if(!connection_delta(dest,&w->maps[source],rd32(b,at),
                       (int32_t)rd32(b,at+4),&rx,&ry))continue;
  if(rx!=-dx||ry!=-dy)return -1;
  found=1;
 }
 return found;
}

int emerald_world_plan(const uint8_t*b,size_t len,const EmeraldWorld*w,
 unsigned g,unsigned n,int cx,int cy,int vw,int vh,
 EmeraldPlacement*out,unsigned cap,unsigned*conflicts){
 if(!b||!w||!out||!cap||cap>EM_WORLD_PLACEMENTS||
    vw<=0||vh<=0||vw>8192||vh>8192)return -1;
 int root=emerald_world_lookup(w,g,n);
 if(root<0)return -2;
 int origin_x=cx-vw/2,origin_y=cy-vh/2;
 unsigned conflicts_count=0,used=1;
 out[0]=(EmeraldPlacement){(uint16_t)root,0,0,0};
 for(unsigned i=0;i<used;i++){
  EmeraldPlacement cur=out[i];
  const EmeraldWorldMap*from=&w->maps[cur.index];
  for(unsigned j=0;j<from->connection_count;j++){
   size_t at=from->connections+(size_t)j*12;
   if(at>len ||len-at<12)continue;
   int direction=(int)rd32(b,at);
   if(direction<1||direction>4)continue;
   int32_t offset=(int32_t)rd32(b,at+4);
   /* Match the verified ROM parser; malformed offsets must never overflow
    * integer-to-pixel conversion or produce arbitrary distant placements. */
   if(offset< -2048 || offset>2048)continue;
   unsigned dg=b[at+8],dn=b[at+9];
   int index=emerald_world_lookup(w,dg,dn);
   if(index<0)continue;
   const EmeraldWorldMap*dest=&w->maps[index];
   int dx,dy;
   if(!connection_delta(from,dest,(uint32_t)direction,offset,&dx,&dy))continue;
   int px=cur.x+dx,py=cur.y+dy;
   if(!visible(dest,px,py,origin_x,origin_y,vw,vh))continue;
   int reciprocal=reciprocal_connection(b,len,w,cur.index,(unsigned)index,dx,dy);
   if(reciprocal<0){if(conflicts_count<UINT_MAX)conflicts_count++;continue;}
   if(!reciprocal)continue;
   unsigned k=0;
   for(;k<used;k++)if(out[k].index==(uint16_t)index)break;
   if(k<used){
    if((out[k].x!=px||out[k].y!=py)&&conflicts_count<UINT_MAX)
      conflicts_count++;
    continue;
   }
   if(used>=cap){if(conflicts_count<UINT_MAX)conflicts_count++;continue;}
   out[used++]=(EmeraldPlacement){(uint16_t)index,px,py,(uint8_t)(cur.depth+1)};
  }
 }
 if(conflicts)*conflicts=conflicts_count;
 return (int)used;
}
/* Copy a rectangle from a pre-rendered RGBA viewport, clipping to screen. */
static void copy_rect(uint8_t *dest,const uint8_t *src,int x0,int y0,int x1,int y1,
                      unsigned w,unsigned h){
 if(x0<0)x0=0;
 if(y0<0)y0=0;
 if(x1>(int)w)x1=(int)w;
 if(y1>(int)h)y1=(int)h;
 if(x0>=x1||y0>=y1)return;
 for(int y=y0;y<y1;y++){
  size_t off=((size_t)y*w+(unsigned)x0)*4;
  memcpy(dest+off,src+off,(size_t)(x1-x0)*4);
 }
}
int emerald_world_draw(const uint8_t*b,size_t len,const EmeraldWorld*w,
 const EmeraldPlacement*placed,unsigned count,int cx,int cy,
 unsigned vw,unsigned vh,uint8_t*out,uint8_t*scratch){
 if(!b||!w||!placed||!count||count>EM_WORLD_PLACEMENTS||!out||!scratch||
    !vw||!vh||vw>4096||vh>4096)return -1;
 const size_t stride=(size_t)vw*4;
 for(size_t i=0;i<(size_t)vw*vh;i++){
  out[i*4]=out[i*4+1]=out[i*4+2]=0;
  out[i*4+3]=255;
 }
 const int origin_x=cx-(int)vw/2,origin_y=cy-(int)vh/2;
 const int border_px=7*16; /* original MAP_OFFSET: finite vanilla border band */
 /* Background pass: copy only each map's ORIGINAL 2x2 border, under every
  * real layout. Never let decorative border cover connected map data.
  * The current map has the last say where two border patterns overlap. */
 for(int i=(int)count-1;i>=0;i--){
  EmeraldPlacement p=placed[i];
  if(p.index>=EM_WORLD_MAPS)return -2;
  const EmeraldWorldMap*m=&w->maps[p.index];
  int left=p.x-origin_x,top=p.y-origin_y;
  int right=left+(int)m->width*16,bottom=top+(int)m->height*16;
  if(right+border_px<=0||bottom+border_px<=0||
     left-border_px>=(int)vw||top-border_px>=(int)vh)continue;
  if(emerald_map_render_with_border(b,len,m->layout,cx-p.x,cy-p.y,
                                    scratch,stride,vw,vh,7))return -3;
  int x0=left-border_px,x1=right+border_px;
  int y0=top-border_px,y1=bottom+border_px;
  copy_rect(out,scratch,x0,y0,x1,top,vw,vh);
  copy_rect(out,scratch,x0,bottom,x1,y1,vw,vh);
  copy_rect(out,scratch,x0,top,left,bottom,vw,vh);
  copy_rect(out,scratch,right,top,x1,bottom,vw,vh);
 }
 /* Terrain pass: real connected layout tiles always override decoration. */
 for(int i=(int)count-1;i>=0;i--){
  EmeraldPlacement p=placed[i];
  if(p.index>=EM_WORLD_MAPS)return -2;
  const EmeraldWorldMap*m=&w->maps[p.index];
  int left=p.x-origin_x,top=p.y-origin_y;
  int right=left+(int)m->width*16,bottom=top+(int)m->height*16;
  if(right<=0||bottom<=0||left>=(int)vw||top>=(int)vh)continue;
  if(emerald_map_render(b,len,m->layout,cx-p.x,cy-p.y,
                         scratch,stride,vw,vh))return -4;
  copy_rect(out,scratch,left,top,right,bottom,vw,vh);
 }
 return 0;
}


/* Stock BPEI behavior: prepare one active layout and use only the direct
 * CONNECTION_NORTH/SOUTH/WEST/EAST strips from that active MapHeader.
 * Order matters: later connection records overwrite earlier ones.
 *
 * Deliberate conservative limit: output beyond the original 7-metatile
 * backup region is UNKNOWN_BLACK, not more connected maps or guessed terrain.
 * The original software never had a 960x640 framebuffer, therefore this
 * function is a conservative static approximation; stock replay comparisons
 * are still necessary for full fidelity.
 */
static void sm_mark_active_rom_source(uint8_t*source,
 unsigned w,unsigned h,int cx,int cy,unsigned mw,unsigned mh){
 if(!source)return;
 const int ox=cx-(int)w/2, oy=cy-(int)h/2;
 memset(source,EM_SOURCE_UNKNOWN_BLACK,(size_t)w*h);
 for(unsigned y=0;y<h;y++){
  int world_y=oy+(int)y;
  int my=world_y>=0?world_y/16:(world_y-15)/16;
  if(my< -7 || my>=(int)mh+7)continue;
  for(unsigned x=0;x<w;x++){
   int world_x=ox+(int)x;
   int mx=world_x>=0?world_x/16:(world_x-15)/16;
   if(mx< -7 || mx>=(int)mw+8)continue;
   source[(size_t)y*w+x]=
    mx>=0&&my>=0&&mx<(int)mw&&my<(int)mh ?
     EM_SOURCE_ACTIVE_LAYOUT:EM_SOURCE_ROM_BORDER;
  }
 }
}


static int draw_active_layer(const uint8_t*b,size_t len,const EmeraldWorld*w,
 unsigned g,unsigned n,int cx,int cy,unsigned vw,unsigned vh,
 uint8_t*out,uint8_t*scratch,int foreground_only,uint8_t*source){
 if(!b||!w||!out||!scratch||!vw||!vh||vw>4096||vh>4096)return -1;
 int index=emerald_world_lookup(w,g,n);
 if(index<0)return -2;
 const EmeraldWorldMap*active=&w->maps[index];
 /* The only repeating border pattern belongs to the currently active map. */
 int base_rc=foreground_only?
  emerald_map_render_bg1_active_backup_mask(b,len,active->layout,cx,cy,
                                            out,(size_t)vw*4,vw,vh):
  emerald_map_render_active_backup_border(b,len,active->layout,cx,cy,
                                           out,(size_t)vw*4,vw,vh);
 if(base_rc)return -3;
 sm_mark_active_rom_source(source,vw,vh,cx,cy,active->width,active->height);
 const int ox=cx-(int)vw/2,oy=cy-(int)vh/2;
 const int mw=active->width,mh=active->height;
 for(unsigned i=0;i<active->connection_count;i++){
  size_t at=active->connections+(size_t)i*12;
  if(at>len||len-at<12)return -4;
  uint32_t dir=rd32(b,at);
  int32_t offset=(int32_t)rd32(b,at+4);
  if(dir<1||dir>4)continue;
  if(offset< -2048 || offset>2048)return -5;
  int target=emerald_world_lookup(w,b[at+8],b[at+9]);
  if(target<0)continue;
  const EmeraldWorldMap*other=&w->maps[target];
  const int sw=other->width,sh=other->height;
  /* map-relative origins of connected layout, in metatiles */
  int px=0,py=0;
  if(dir==1){px=offset;py=mh;}
  if(dir==2){px=offset;py=-sh;}
  if(dir==3){px=-sw;py=offset;}
  if(dir==4){px=mw;py=offset;}
  /* Exact native backup-map *strip* geometry, not full neighboring layout.
   * West/north/south: MAP_OFFSET=7. East: MAP_OFFSET+1=8. */
  int mx0=px,my0=py,mx1=px+sw,my1=py+sh;
  if(dir==1){my0=mh;my1=mh+7;}
  if(dir==2){my0=-7;my1=0;}
  if(dir==3){mx0=-7;mx1=0;}
  if(dir==4){mx0=mw;mx1=mw+8;}
  if(mx0<px)mx0=px;
  if(my0<py)my0=py;
  if(mx1>px+sw)mx1=px+sw;
  if(my1>py+sh)my1=py+sh;
  /* Clamp to the active backup map (+7 in each direction; east gets
   * one additional column), never any second-hop map. */
  if(mx0< -7)mx0=-7;
  if(my0< -7)my0=-7;
  if(mx1>mw+8)mx1=mw+8;
  if(my1>mh+7)my1=mh+7;
  if(mx0>=mx1||my0>=my1)continue;
  int sx0=mx0*16-ox,sy0=my0*16-oy;
  int sx1=mx1*16-ox,sy1=my1*16-oy;
  if(sx0>=(int)vw||sy0>=(int)vh||sx1<=0||sy1<=0)continue;
  /* The original GBA decodes copied connection IDs against the ACTIVE
   * tilesets/palettes, not the secondary map's own tileset. */
  int rc=foreground_only?
   emerald_map_render_bg1_in_active_tileset(b,len,other->layout,active->layout,
                                          cx-px*16,cy-py*16,
                                          scratch,(size_t)vw*4,vw,vh):
   emerald_map_render_in_active_tileset(b,len,other->layout,active->layout,
                                       cx-px*16,cy-py*16,
                                       scratch,(size_t)vw*4,vw,vh);
  if(rc)return -6;
  copy_rect(out,scratch,sx0,sy0,sx1,sy1,vw,vh);
  if(source){
   if(sx0<0)sx0=0;
   if(sy0<0)sy0=0;
   if(sx1>(int)vw)sx1=(int)vw;
   if(sy1>(int)vh)sy1=(int)vh;
   for(int y=sy0;y<sy1;y++)
    for(int x=sx0;x<sx1;x++)
     source[(size_t)y*vw+(unsigned)x]=EM_SOURCE_CONNECTED_LAYOUT;
  }
 }
 return 0;
}

int emerald_world_draw_active(const uint8_t*b,size_t len,const EmeraldWorld*w,
 unsigned g,unsigned n,int cx,int cy,unsigned vw,unsigned vh,
 uint8_t*out,uint8_t*scratch){
 return draw_active_layer(b,len,w,g,n,cx,cy,vw,vh,out,scratch,0,NULL);
}

/* Backward-compatible single-layer entry point. The HD scene selects
 * one authenticated ROM source for both terrain and BG1 per destination. */
int emerald_world_draw_hd(const uint8_t*b,size_t len,const EmeraldWorld*w,
 unsigned g,unsigned n,int cx,int cy,unsigned vw,unsigned vh,
 uint8_t*out,uint8_t*scratch){
 return emerald_world_draw_hd_layers(b,len,w,g,n,cx,cy,vw,vh,
                                      out,NULL,NULL,scratch);
}


/* Local geographic source: a unique layout, or a finite original ROM
 * border. A border is eligible only within its OWN 7/8-metatile footprint.
 * Agreeing candidates have identical metatile + tileset resources for
 * both terrain and BG1. Conflicts stay unknown, without map-order priority.
 * Layout owners are 1..64; border owners 65..128; 0/255 are unknown. */
#define BORDER_OWNER_BASE (EM_WORLD_PLACEMENTS+1u)
static uint8_t border_owner(const uint8_t*b,size_t len,const EmeraldWorld*w,
 const EmeraldPlacement*placed,unsigned count,int wx,int wy){
 size_t primary=0,secondary=0;
 unsigned metatile=0;
 uint8_t owner=0;
 for(unsigned i=0;i<count;i++){
  const EmeraldWorldMap*m=&w->maps[placed[i].index];
  int x=wx-placed[i].x,y=wy-placed[i].y;
  int mx=x>=0?x/16:(x-15)/16,my=y>=0?y/16:(y-15)/16;
  if(mx< -7||my< -7||mx>=(int)m->width+8||my>=(int)m->height+7)continue;
  size_t bp,pp,sp;
  if(!rdptr(b,len,m->layout+8,&bp)||bp>len||len-bp<8||
     !rdptr(b,len,m->layout+16,&pp)||!rdptr(b,len,m->layout+20,&sp))return 255;
  unsigned phase=((unsigned)mx&1u)|(((unsigned)my&1u)<<1);
  unsigned mid=(unsigned)b[bp+phase*2u]|(unsigned)b[bp+phase*2u+1u]<<8;
  mid&=1023u;
  if(!owner){
   primary=pp;secondary=sp;metatile=mid;
   owner=(uint8_t)(BORDER_OWNER_BASE+i);
  }else if(primary!=pp||secondary!=sp||metatile!=mid)return 255;
 }
 return owner;
}
static int outside_native(unsigned x,unsigned y,unsigned w,unsigned h){
 int left=((int)w-240)/2,top=((int)h-160)/2;
 return (int)x<left||(int)x>=left+240||(int)y<top||(int)y>=top+160;
}
static void clear_geographic_pixel(uint8_t*terrain,uint8_t*bg1,
 uint8_t*source,size_t i){
 if(terrain){memset(terrain+i*4u,0,4);terrain[i*4u+3u]=255;}
 if(bg1)memset(bg1+i*4u,0,4);
 if(source)source[i]=EM_SOURCE_UNKNOWN_BLACK;
}

int emerald_world_draw_hd_layers(const uint8_t*b,size_t len,const EmeraldWorld*w,
 unsigned g,unsigned n,int cx,int cy,unsigned vw,unsigned vh,
 uint8_t*terrain,uint8_t*bg1,uint8_t*source,uint8_t*scratch){
 if(!b||!w||!scratch||(!terrain&&!bg1)||!vw||!vh||
    vw>4096||vh>4096||terrain==scratch||bg1==scratch||
    (terrain&&bg1&&terrain==bg1))return -1;
 int index=emerald_world_lookup(w,g,n);
 if(index<0)return -2;
 if(terrain){
  int rc=draw_active_layer(b,len,w,g,n,cx,cy,vw,vh,terrain,scratch,0,source);
  if(rc)return rc;
 }
 if(bg1){
  int rc=draw_active_layer(b,len,w,g,n,cx,cy,vw,vh,bg1,scratch,1,source);
  if(rc)return rc;
 }
 EmeraldPlacement placed[EM_WORLD_PLACEMENTS];
 unsigned conflicts=0;
 /* Padding includes every layout whose finite border can cover a
  * viewport pixel; eligibility never depends on entering the screen. */
 int count=emerald_world_plan(b,len,w,g,n,cx,cy,(int)vw+256,(int)vh+256,
                             placed,EM_WORLD_PLACEMENTS,&conflicts);
 if(count<0)return -8;
 /* A conflicting cycle or exhausted chart cannot authenticate geography.
  * Preserve the core window; never pick the first convenient graph path. */
 if(conflicts){
  for(unsigned y=0;y<vh;y++)for(unsigned x=0;x<vw;x++)
   if(outside_native(x,y,vw,vh))
    clear_geographic_pixel(terrain,bg1,source,(size_t)y*vw+x);
  return 0;
 }
 const int ox=cx-(int)vw/2,oy=cy-(int)vh/2;
 uint8_t*owner=calloc((size_t)vw*vh,1);
 if(!owner)return -9;
 /* Unique genuine layout wins over decoration. Overlapping distinct
  * layouts are unresolved, independently of draw order or pixel colors. */
 for(int i=0;i<count;i++){
  const EmeraldWorldMap*m=&w->maps[placed[i].index];
  int x0=placed[i].x-ox,y0=placed[i].y-oy;
  int x1=x0+(int)m->width*16,y1=y0+(int)m->height*16;
  if(x0<0)x0=0;
  if(y0<0)y0=0;
  if(x1>(int)vw)x1=(int)vw;
  if(y1>(int)vh)y1=(int)vh;
  for(int y=y0;y<y1;y++)for(int x=x0;x<x1;x++){
   uint8_t*at=owner+(size_t)y*vw+(unsigned)x;
   *at=*at?255u:(uint8_t)(i+1);
  }
 }

 for(unsigned y=0;y<vh;y++)for(unsigned x=0;x<vw;x++){
  if(!outside_native(x,y,vw,vh))continue;
  size_t at=(size_t)y*vw+x;
  if(!owner[at])
   owner[at]=border_owner(b,len,w,placed,(unsigned)count,ox+(int)x,oy+(int)y);
  if(!owner[at]||owner[at]==255u){
   clear_geographic_pixel(terrain,bg1,source,at);
  }else if(source){
   source[at]=owner[at]>=BORDER_OWNER_BASE?EM_SOURCE_ROM_BORDER:
             owner[at]==1u?EM_SOURCE_ACTIVE_LAYOUT:EM_SOURCE_CONNECTED_LAYOUT;
  }
 }
 for(int i=0;i<count;i++){
  const EmeraldWorldMap*m=&w->maps[placed[i].index];
  for(unsigned layer=0;layer<2;layer++){
   uint8_t*dest=layer?bg1:terrain;
   if(!dest)continue;
   int rc=layer?
    emerald_map_render_bg1_active_backup_mask(b,len,m->layout,cx-placed[i].x,cy-placed[i].y,
                                scratch,(size_t)vw*4,vw,vh):
    emerald_map_render_active_backup_border(b,len,m->layout,cx-placed[i].x,cy-placed[i].y,
                       scratch,(size_t)vw*4,vw,vh);
   if(rc){free(owner);return -12;}
   for(unsigned y=0;y<vh;y++)for(unsigned x=0;x<vw;x++){
    size_t at=(size_t)y*vw+x;
    if((owner[at]==(unsigned)(i+1)||
        owner[at]==BORDER_OWNER_BASE+(unsigned)i)&&outside_native(x,y,vw,vh))
     memcpy(dest+at*4u,scratch+at*4u,4);
   }
  }
 }
 free(owner);
 return 0;
}
int emerald_world_draw_hd_bg1_mask(const uint8_t*b,size_t len,const EmeraldWorld*w,
 unsigned g,unsigned n,int cx,int cy,unsigned vw,unsigned vh,
 uint8_t*out,uint8_t*scratch){
 return emerald_world_draw_hd_layers(b,len,w,g,n,cx,cy,vw,vh,
                                      NULL,out,NULL,scratch);
}
