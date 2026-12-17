/* SPDX-License-Identifier: MPL-2.0
 * Native frame capture and exact-RGB camera registration shared by the HD bridge.
 * Reads original pixels; no emulated game state is changed.
 */
#ifndef SMERALDO_HD_FRAMEBUFFER_H
#define SMERALDO_HD_FRAMEBUFFER_H
#include <mgba/core/core.h>
#include <mgba-util/vfs.h>
#include "emerald_map.h"
#include <stdint.h>
#include <inttypes.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <limits.h>

#define ROM_SIZE (16u*1024u*1024u)
#define W 240
#define H 160
#include "native/hd_viewport.h"
#define EW SM_HD_W
#define EH SM_HD_H
struct Event { unsigned frame,mask; };
static int cmp_event(const void*a,const void*b){
 const struct Event*x=a,*y=b;return (x->frame>y->frame)-(x->frame<y->frame);
}
static int saved_frame(const char*prefix,unsigned frame,const uint8_t*buffer){
 if(!prefix)return 0;
 char path[1024];
 int n=snprintf(path,sizeof path,"%s_%06u.rgba",prefix,frame);
 if(n<0||(size_t)n>=sizeof path)return -1;
 FILE*f=fopen(path,"wb");if(!f)return -1;
 size_t written=fwrite(buffer,1,EW*EH*4,f);
 int err=fclose(f);return written==EW*EH*4&&!err?0:-1;
}
static int similarity(const uint8_t*map,int mw,int mh,const uint8_t*live,
                      int ox,int oy,int step){
 int score=0,valid=0;
 for(int sy=4;sy<H-4;sy+=step)for(int sx=4;sx<W-4;sx+=step){
  int mx=sx+ox,my=sy+oy;
  if(mx<0||my<0||mx>=mw||my>=mh)continue;
  size_t a=((size_t)my*mw+mx)*4,b=((size_t)sy*W+sx)*4;
  valid++;
  if(map[a]==live[b]&&map[a+1]==live[b+1]&&map[a+2]==live[b+2])score++;
 }
 return valid<30?-1:score;
}
static int locate(const uint8_t*static_map,int mw,int mh,const uint8_t*live,
                  int *out_x,int *out_y,int *out_score,int previous){
 int best=-1,bx=0,by=0;
 int x0=previous?(*out_x-10):(-W/2),x1=previous?(*out_x+10):(mw-W/2);
 int y0=previous?(*out_y-10):(-H/2),y1=previous?(*out_y+10):(mh-H/2);
 int sweep=previous?2:8;
 for(int y=y0;y<=y1;y+=sweep)for(int x=x0;x<=x1;x+=sweep){
  int score=similarity(static_map,mw,mh,live,x,y,8);
  if(score>best){best=score;bx=x;by=y;}
 }
 int qx=bx,qy=by;
 for(int y=qy-8;y<=qy+8;y++)for(int x=qx-8;x<=qx+8;x++){
  int score=similarity(static_map,mw,mh,live,x,y,8);
  if(score>best){best=score;bx=x;by=y;}
 }
 /* Refuse ambiguous registration during fades or scripted transitions.
  * A fresh lock requires 80% exact static pixels; a tracked lock tolerates
  * overlays/dialogue once the world alignment has been established. */
 int tested=0;
 for(int sy=4;sy<H-4;sy+=8)for(int sx=4;sx<W-4;sx+=8){
  int mx=sx+bx,my=sy+by;
  if(mx>=0&&my>=0&&mx<mw&&my<mh)tested++;
 }
 if(tested<30 || best<70 || best*100 < tested*(previous?35:80))return 0;
 *out_x=bx;*out_y=by;*out_score=best;
 return 1;
}

#endif
