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
int emerald_world_draw(const uint8_t*b,size_t len,const EmeraldWorld*w,
 const EmeraldPlacement*placed,unsigned count,int cx,int cy,
 unsigned vw,unsigned vh,uint8_t*out,uint8_t*scratch){
 if(!b||!w||!placed||!count||count>EM_WORLD_PLACEMENTS||!out||!scratch||
    !vw||!vh||vw>4096||vh>4096)return -1;
 size_t stride=(size_t)vw*4;
 for(size_t i=0;i<(size_t)vw*vh;i++){
  out[i*4]=out[i*4+1]=out[i*4+2]=0;out[i*4+3]=255;
 }
 const int origin_x=cx-(int)vw/2,origin_y=cy-(int)vh/2;
 /* Reverse BFS: the active map is painted last to preserve its own pixels. */
 for(int i=(int)count-1;i>=0;i--){
  EmeraldPlacement p=placed[i];
  if(p.index>=EM_WORLD_MAPS)return -2;
  const EmeraldWorldMap*m=&w->maps[p.index];
  int left=p.x-origin_x,top=p.y-origin_y;
  int right=left+(int)m->width*16,bottom=top+(int)m->height*16;
  if(right<=0||bottom<=0||left>=(int)vw||top>=(int)vh)continue;
  if(emerald_map_render(b,len,m->layout,cx-p.x,cy-p.y,
                         scratch,stride,vw,vh))return -3;
  if(left<0)left=0;
  if(top<0)top=0;
  if(right>(int)vw)right=(int)vw;
  if(bottom>(int)vh)bottom=(int)vh;
  for(int y=top;y<bottom;y++){
   size_t off=((size_t)y*vw+(unsigned)left)*4;
   memcpy(out+off,scratch+off,(size_t)(right-left)*4);
  }
 }
 return 0;
}
