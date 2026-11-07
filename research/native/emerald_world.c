/* SPDX-License-Identifier: MPL-2.0 */
#include "emerald_world.h"
#include "emerald_map.h"
#include <limits.h>
#include <string.h>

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
int emerald_world_plan(const uint8_t*b,size_t len,const EmeraldWorld*w,
 unsigned g,unsigned n,int cx,int cy,int vw,int vh,
 EmeraldPlacement*out,unsigned cap,unsigned*conflicts){
 if(!b||!w||!out||!cap||cap>EM_WORLD_PLACEMENTS||
    vw<=0||vh<=0||vw>4096||vh>4096)return -1;
 int root=emerald_world_lookup(w,g,n);
 if(root<0)return -2;
 int origin_x=cx-vw/2,origin_y=cy-vh/2;
 unsigned conflicts_count=0,used=1;
 out[0]=(EmeraldPlacement){(uint16_t)root,0,0,0};
 for(unsigned i=0;i<used;i++){
  EmeraldPlacement cur=out[i];
  if(cur.depth>=8)continue;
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
   int px=cur.x,py=cur.y;
   if(direction==1){px+=offset*16;py+=(int)from->height*16;}
   if(direction==2){px+=offset*16;py-=(int)dest->height*16;}
   if(direction==3){px-=(int)dest->width*16;py+=offset*16;}
   if(direction==4){px+=(int)from->width*16;py+=offset*16;}
   if(!visible(dest,px,py,origin_x,origin_y,vw,vh))continue;
   unsigned k=0;
   for(;k<used;k++)if(out[k].index==(uint16_t)index)break;
   if(k<used){
    if((out[k].x!=px||out[k].y!=py)&&conflicts_count<UINT_MAX)
      conflicts_count++;
    continue;
   }
   if(used>=cap)continue;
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
/* HD-only geographic extension: draw the DIRECT neighboring map using
 * its own ROM tileset outside the exact 240x160 original GBA viewport.
 * The stock center keeps the original active-map tileset and its native
 * backup-strip semantics. No invented sprites, layouts or borders. */
static void copy_rect_outside_native(uint8_t*dst,const uint8_t*src,
 int x0,int y0,int x1,int y1,unsigned w,unsigned h){
 const int nx0=((int)w-240)/2,ny0=((int)h-160)/2;
 const int nx1=nx0+240,ny1=ny0+160;
 copy_rect(dst,src,x0,y0,x1,ny0,w,h);
 copy_rect(dst,src,x0,ny1,x1,y1,w,h);
 copy_rect(dst,src,x0,y0,nx0,y1,w,h);
 copy_rect(dst,src,nx1,y0,x1,y1,w,h);
}

/* HD terrain safety: a genuine connected map can have solid-black,
 * unused padding metatiles. When those metatiles overlap an already
 * ROM-confirmed active backup strip, preserve the backup rather than
 * replacing it with a new rectangular hole.
 *
 * Test entire 8x8 source tiles so actual black outlines/details in
 * otherwise nonblack artwork remain untouched. Tile alignment is relative
 * to the connected MapLayout origin (x0,y0), not the hardware viewport.
 * Does not touch the original 240x160 image or the separate BG1 mask. */
static void copy_neighbor_terrain_preserve_blank(uint8_t*dst,const uint8_t*src,
 int x0,int y0,int x1,int y1,unsigned w,unsigned h){
 const int nx0=((int)w-240)/2,ny0=((int)h-160)/2;
 const int nx1=nx0+240,ny1=ny0+160;
 if(!dst||!src||x0>=x1||y0>=y1)return;
 for(int by=y0;by<y1;by+=8){
  if(by+8<=0)continue;
  if(by>=(int)h)break;
  int ya=by<0?0:by,yb=by+8>(int)h?(int)h:by+8;
  if(yb>y1)yb=y1;
  for(int bx=x0;bx<x1;bx+=8){
   if(bx+8<=0)continue;
   if(bx>=(int)w)break;
   int xa=bx<0?0:bx,xb=bx+8>(int)w?(int)w:bx+8;
   if(xb>x1)xb=x1;
   int blank=1;
   for(int y=ya;y<yb&&blank;y++)for(int x=xa;x<xb;x++){
    const uint8_t*pixel=src+((size_t)y*w+(unsigned)x)*4u;
    if(pixel[0]||pixel[1]||pixel[2]){blank=0;break;}
   }
   for(int y=ya;y<yb;y++)for(int x=xa;x<xb;x++){
    if(x>=nx0&&x<nx1&&y>=ny0&&y<ny1)continue;
    size_t at=((size_t)y*w+(unsigned)x)*4u;
    uint8_t*dest=dst+at;
    /* Native backup is authoritative when the HD neighbor contributes
     * only an empty all-black tile; never erase valid vanilla pixels. */
    if(blank&&(dest[0]||dest[1]||dest[2]))continue;
    memcpy(dest,src+at,4u);
   }
  }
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
int emerald_world_draw_active(const uint8_t*b,size_t len,const EmeraldWorld*w,
 unsigned g,unsigned n,int cx,int cy,unsigned vw,unsigned vh,
 uint8_t*out,uint8_t*scratch){
 if(!b||!w||!out||!scratch||!vw||!vh||vw>4096||vh>4096)return -1;
 int index=emerald_world_lookup(w,g,n);
 if(index<0)return -2;
 const EmeraldWorldMap*active=&w->maps[index];
 /* The only repeating border pattern belongs to the currently active map. */
 if(emerald_map_render_active_backup_border(b,len,active->layout,cx,cy,
                                           out,(size_t)vw*4,vw,vh))return -3;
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
  if(emerald_map_render_in_active_tileset(b,len,other->layout,active->layout,
                                          cx-px*16,cy-py*16,
                                          scratch,(size_t)vw*4,vw,vh))return -6;
  copy_rect(out,scratch,sx0,sy0,sx1,sy1,vw,vh);
 }
 return 0;
}

/* HD-only geographic reveal of full DIRECT neighbors, without changing
 * the original game's finite backup-strip semantics near the player.
 * The original 7/8 tile band is rendered first by emerald_world_draw_active.
 * More distant parts of a direct map use THAT map's genuine ROM tilesets,
 * since the original active map has no corresponding far-off GBA tiles.
 * Nonconnected terrain and second-hop connections remain BLACK.
 */
int emerald_world_draw_hd(const uint8_t*b,size_t len,const EmeraldWorld*w,
 unsigned g,unsigned n,int cx,int cy,unsigned vw,unsigned vh,
 uint8_t*out,uint8_t*scratch){
 int rc=emerald_world_draw_active(b,len,w,g,n,cx,cy,vw,vh,out,scratch);
 if(rc)return rc;
 int idx=emerald_world_lookup(w,g,n);
 if(idx<0)return -7;
 const EmeraldWorldMap*active=&w->maps[idx];
 const int mw=active->width,mh=active->height;
 const int ox=cx-(int)vw/2,oy=cy-(int)vh/2;
 for(unsigned i=0;i<active->connection_count;i++){
  size_t at=active->connections+(size_t)i*12;
  if(at>len||len-at<12)return -8;
  unsigned dir=rd32(b,at);
  int32_t off=(int32_t)rd32(b,at+4);
  if(dir<1||dir>4)continue;
  if(off< -2048||off>2048)return -9;
  int otheridx=emerald_world_lookup(w,b[at+8],b[at+9]);
  if(otheridx<0)continue;
  const EmeraldWorldMap*other=&w->maps[otheridx];
  int px=0,py=0;
  if(dir==1){px=off;py=mh;}
  if(dir==2){px=off;py=-(int)other->height;}
  if(dir==3){px=-(int)other->width;py=off;}
  if(dir==4){px=mw;py=off;}
  int x0=px*16-ox,y0=py*16-oy;
  int x1=x0+(int)other->width*16,y1=y0+(int)other->height*16;
  if(x0>=(int)vw||x1<=0||y0>=(int)vh||y1<=0)continue;
  rc=emerald_map_render(b,len,other->layout,cx-px*16,cy-py*16,
                       scratch,(size_t)vw*4,vw,vh);
  if(rc)return -10;
  /* Outside the native center even the 7/8-metatile band must use the
   * genuine connected map's own graphics: extending the stock active
   * tileset there yields mismatched colors and a false stripe/seam. */
  copy_neighbor_terrain_preserve_blank(out,scratch,x0,y0,x1,y1,vw,vh);
 }
 return 0;
}

/* BG1 layer geometry matches the terrain composer exactly; using
 * the same copied connection strips avoids false occluders at seams. */
static int emerald_world_draw_active_bg1_mask(const uint8_t*b,size_t len,const EmeraldWorld*w,
 unsigned g,unsigned n,int cx,int cy,unsigned vw,unsigned vh,
 uint8_t*out,uint8_t*scratch){
 if(!b||!w||!out||!scratch||!vw||!vh||vw>4096||vh>4096)return -1;
 int index=emerald_world_lookup(w,g,n);
 if(index<0)return -2;
 const EmeraldWorldMap*active=&w->maps[index];
 /* The only repeating border pattern belongs to the currently active map. */
 if(emerald_map_render_bg1_active_backup_mask(b,len,active->layout,cx,cy,
                                           out,(size_t)vw*4,vw,vh))return -3;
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
  if(emerald_map_render_bg1_in_active_tileset(b,len,other->layout,active->layout,
                                          cx-px*16,cy-py*16,
                                          scratch,(size_t)vw*4,vw,vh))return -6;
  copy_rect(out,scratch,sx0,sy0,sx1,sy1,vw,vh);
 }
 return 0;
}
int emerald_world_draw_hd_bg1_mask(const uint8_t*b,size_t len,const EmeraldWorld*w,
 unsigned g,unsigned n,int cx,int cy,unsigned vw,unsigned vh,
 uint8_t*out,uint8_t*scratch){
 int rc=emerald_world_draw_active_bg1_mask(b,len,w,g,n,cx,cy,vw,vh,out,scratch);
 if(rc)return rc;
 int idx=emerald_world_lookup(w,g,n);
 if(idx<0)return -7;
 const EmeraldWorldMap*active=&w->maps[idx];
 const int mw=active->width,mh=active->height;
 const int ox=cx-(int)vw/2,oy=cy-(int)vh/2;
 for(unsigned i=0;i<active->connection_count;i++){
  size_t at=active->connections+(size_t)i*12;
  if(at>len||len-at<12)return -8;
  unsigned dir=rd32(b,at);
  int32_t off=(int32_t)rd32(b,at+4);
  if(dir<1||dir>4)continue;
  if(off< -2048||off>2048)return -9;
  int otheridx=emerald_world_lookup(w,b[at+8],b[at+9]);
  if(otheridx<0)continue;
  const EmeraldWorldMap*other=&w->maps[otheridx];
  int px=0,py=0;
  if(dir==1){px=off;py=mh;}
  if(dir==2){px=off;py=-(int)other->height;}
  if(dir==3){px=-(int)other->width;py=off;}
  if(dir==4){px=mw;py=off;}
  int x0=px*16-ox,y0=py*16-oy;
  int x1=x0+(int)other->width*16,y1=y0+(int)other->height*16;
  if(x0>=(int)vw||x1<=0||y0>=(int)vh||y1<=0)continue;
  rc=emerald_map_render_bg1_mask(b,len,other->layout,cx-px*16,cy-py*16,
                       scratch,(size_t)vw*4,vw,vh);
  if(rc)return -10;
  /* Outside the native center even the 7/8-metatile band must use the
   * genuine connected map's own graphics: extending the stock active
   * tileset there yields mismatched colors and a false stripe/seam. */
  copy_rect_outside_native(out,scratch,x0,y0,x1,y1,vw,vh);
 }
 return 0;
}
