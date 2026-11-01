/* SPDX-License-Identifier: MPL-2.0
 * Smeraldo HD experimental live viewport — headless proof of concept.
 *
 * Uses the *actual* mGBA 240x160 framebuffer for the centre; only original ROM
 * metatiles outside the centre. Automatically registers the moving camera to
 * a specified ROM map by exact pixel matching, not by guessed RAM addresses.
 *
 * Restricted proof of concept: for the initial Littleroot scene only, group=0
 * map=9 with its north connection group=0 map=16. Does not extend sprite OAM,
 * animated tiles or map transitions. No ROM/assets embedded or published.
 *
 * Consumes 16 MiB BPEI ROM on stdin. With --shots, writes RGB(A) captures
 * locally; never use that flag in a public CI run.
 */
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
#define EW 960
#define EH 640
struct Event { unsigned frame,mask; };
static int cmp_event(const void*a,const void*b){
 const struct Event*x=a,*y=b;return (x->frame>y->frame)-(x->frame<y->frame);
}
static int u32(const uint8_t*p,size_t at){return (int)(p[at]|(unsigned)p[at+1]<<8|(unsigned)p[at+2]<<16|(unsigned)p[at+3]<<24);}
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
static int paint_map(const uint8_t*rom,size_t romlen,size_t layout,
  int world_x,int world_y,int cx,int cy,uint8_t*target,uint8_t*scratch){
 const int lw=u32(rom,layout),lh=u32(rom,layout+4);
 if(lw<1||lh<1||lw>160||lh>160)return -1;
 if(emerald_map_render(rom,romlen,layout,cx-world_x,cy-world_y,
                      scratch,EW*4,EW,EH)!=0)return -1;
 int sx=world_x-(cx-EW/2),sy=world_y-(cy-EH/2);
 int left=sx>0?sx:0,top=sy>0?sy:0;
 int right=sx+lw*16<EW?sx+lw*16:EW;
 int bottom=sy+lh*16<EH?sy+lh*16:EH;
 if(right<=left||bottom<=top)return 0;
 for(int y=top;y<bottom;y++){
  const size_t off=((size_t)y*EW+left)*4;
  memcpy(target+off,scratch+off,(size_t)(right-left)*4);
 }
 return 0;
}
#ifndef SMERALDO_NO_HEADLESS_MAIN
int main(int argc,char**argv){
 unsigned frames=7500,interval=300,shot_start=6600;
 const char *shots=NULL,*script=NULL;
 for(int i=1;i<argc;i++){
  if(!strcmp(argv[i],"--frames")&&i+1<argc)frames=strtoul(argv[++i],NULL,10);
  else if(!strcmp(argv[i],"--every")&&i+1<argc)interval=strtoul(argv[++i],NULL,10);
  else if(!strcmp(argv[i],"--start-shots")&&i+1<argc)shot_start=strtoul(argv[++i],NULL,10);
  else if(!strcmp(argv[i],"--shots")&&i+1<argc)shots=argv[++i];
  else if(!strcmp(argv[i],"--script")&&i+1<argc)script=argv[++i];
  else {fprintf(stderr,"invalid argument\n");return 2;}
 }
 if(!frames||frames>500000||!interval)return 2;
 struct Event *events=calloc(8192,sizeof(*events));
 size_t count=0;
 if(script){
  FILE*f=fopen(script,"r");if(!f){perror("script");return 2;}
  while(count<8192&&fscanf(f,"%u %u",&events[count].frame,&events[count].mask)==2)count++;
  fclose(f);qsort(events,count,sizeof(*events),cmp_event);
 }
 uint8_t*rom=malloc(ROM_SIZE);
 color_t*live=calloc(W*H,sizeof(*live));
 uint8_t*reference=malloc(320*320*4);
 uint8_t*frame=malloc(EW*EH*4),*scratch=malloc(EW*EH*4);
 if(!rom||!live||!reference||!frame||!scratch)return 2;
 if(fread(rom,1,ROM_SIZE,stdin)!=ROM_SIZE||fgetc(stdin)!=EOF||memcmp(rom+0xac,"BPEI",4))return 2;
 size_t littleroot,route101;
 if(emerald_map_layout_for_group(rom,ROM_SIZE,0x4832bc,0,9,&littleroot)
   ||emerald_map_layout_for_group(rom,ROM_SIZE,0x4832bc,0,16,&route101))return 2;
 if(emerald_map_render(rom,ROM_SIZE,littleroot,160,160,reference,320*4,320,320))return 2;
 struct mCore*core=mCoreCreate(mPLATFORM_GBA);
 if(!core||!core->init(core))return 2;
 mCoreInitConfig(core,"emerald-extended");mCoreLoadConfig(core);
 core->setVideoBuffer(core,live,W);
 struct VFile*vf=VFileFromConstMemory(rom,ROM_SIZE);
 if(!vf||!core->loadROM(core,vf))return 2;
 core->reset(core);
 size_t next=0;unsigned mask=0;
 int cam_x=0,cam_y=0,match=0,valid=0;
 unsigned rendered=0;
 for(unsigned f=1;f<=frames;f++){
  while(next<count && events[next].frame<=f){mask=events[next].mask;next++;}
  core->setKeys(core,mask);
  core->runFrame(core);
  if(f>=shot_start&&(f%interval==0||f==frames)){
   /* Matching on current RGB channels of the *real* mGBA framebuffer. */
   int found=locate(reference,320,320,(const uint8_t*)live,
                    &cam_x,&cam_y,&match,valid);
   if(!found && valid)
     found=locate(reference,320,320,(const uint8_t*)live,
                  &cam_x,&cam_y,&match,0);
   if(!found){fprintf(stderr,"frame=%u scene-mismatch (not yet Littleroot)\n",f);valid=0;continue;}
   valid=1;
   int cx=cam_x+W/2,cy=cam_y+H/2;
   memset(frame,0,EW*EH*4);
   for(unsigned pix=0;pix<EW*EH;pix++)frame[pix*4+3]=255;
   /* True ROM map connections: Route 101 begins 320 px north of Littleroot. */
   if(paint_map(rom,ROM_SIZE,route101,0,-320,cx,cy,frame,scratch) ||
      paint_map(rom,ROM_SIZE,littleroot,0,0,cx,cy,frame,scratch))return 3;
   /* Preserve all original, dynamically rendered sprite/UI/effect pixels */
   /* GBA default mGBA color_t is packed RGBX in memory on this Linux build. */
   for(unsigned y=0;y<H;y++)for(unsigned x=0;x<W;x++){
    const uint8_t*src=(const uint8_t*)&live[y*W+x];
    uint8_t*dst=frame+(((size_t)(y+(EH-H)/2)*EW)+(x+(EW-W)/2))*4;
    memcpy(dst,src,3);dst[3]=255;
   }
   if(saved_frame(shots,f,frame)!=0)return 3;
   rendered++;
   fprintf(stderr,"extended-frame:%u origin=(%d,%d) camera=(%d,%d) exact_samples=%d\n",
           f,cam_x,cam_y,cx,cy,match);
  }
 }
 fprintf(stderr,"live-mgba-extended-rendered=%u width=%d height=%d actual_frames=%u\n",
         rendered,EW,EH,core->frameCounter(core));
 mCoreConfigDeinit(&core->config);core->deinit(core);
 memset(rom,0,ROM_SIZE);free(rom);free(live);free(reference);free(frame);free(scratch);free(events);
 return rendered?0:4;
}

#endif /* SMERALDO_NO_HEADLESS_MAIN */
