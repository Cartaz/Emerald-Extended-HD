/* Isolated BPEI zone observer: authentic movement and outer-frontier frames.
 * Reads core EWRAM and the original 960x640 SDL texture. NEVER mutates RAM.
 * Retains screenshots only at collision-derived outside frontier coordinates
 * after an actual adjacent position change in the original mGBA core.
 */
#ifndef _GNU_SOURCE
#define _GNU_SOURCE
#endif
#include <dlfcn.h>
#include <stdint.h>
#include "native/hd_viewport.h"
#include "native/bpei_ram.h"
#include <stdio.h>
#include <stdlib.h>
#include <stddef.h>
#include <string.h>
#include <zlib.h>
typedef struct SDL_Texture SDL_Texture;
typedef struct SDL_Rect {int x,y,w,h;} SDL_Rect;
#define OBS_MAX_MAPS 64
typedef struct {unsigned g,n,w,h;unsigned char *frontier,*seen;} ObsMap;
static ObsMap maps[OBS_MAX_MAPS];
static size_t map_count;
static void*core_ptr;
static unsigned frame,steps;
static FILE *trace;
static const char *directory;
static int prevx=-1,prevy=-1,prevg=-1,prevn=-1,loaded;
static uint32_t prev_ptr;
static uint32_t rd32(const unsigned char*p){
 return (uint32_t)p[0]|(uint32_t)p[1]<<8|(uint32_t)p[2]<<16|(uint32_t)p[3]<<24;
}
static void load_zone(void){
 if(loaded)return;
 loaded=1;
 const char *file=getenv("SM_ZONE_NAV_FILE");
 directory=getenv("SM_CAPTURE_DIR");
 if(!file||!directory)return;
 FILE*f=fopen(file,"r");if(!f)return;
 char*line=NULL;size_t cap=0;
 if(getline(&line,&cap,f)>0){
  while(getline(&line,&cap,f)>0&&map_count<OBS_MAX_MAPS){
   char*cols[6],*save=NULL;
   cols[0]=strtok_r(line,",\r\n",&save);
   for(int i=1;i<6;i++)cols[i]=strtok_r(NULL,",\r\n",&save);
   int valid=1;
   for(int i=0;i<6;i++)if(!cols[i])valid=0;
   if(!valid)break;
   unsigned g=(unsigned)atoi(cols[0]),n=(unsigned)atoi(cols[1]);
   unsigned w=(unsigned)atoi(cols[2]),h=(unsigned)atoi(cols[3]);
   if(g>=34||n>=112||w==0||h==0||w>160||h>160)break;
   size_t cells=(size_t)w*h;
   if(strlen(cols[4])!=cells||strlen(cols[5])!=cells)break;
   ObsMap*m=&maps[map_count];
   m->g=g;m->n=n;m->w=w;m->h=h;
   m->frontier=calloc(cells,1);m->seen=calloc(cells,1);
   if(!m->frontier||!m->seen)break;
   for(size_t i=0;i<cells;i++)m->frontier[i]=(unsigned char)(cols[5][i]=='1');
   map_count++;
  }
 }
 free(line);fclose(f);
 if(!map_count)return;
 char path[1024];
 if(snprintf(path,sizeof(path),"%s/captured_steps.csv",directory)>=(int)sizeof(path))return;
 trace=fopen(path,"w");
 if(trace){
  fputs("local_step,frame,group,number,x,y,previous_x,previous_y,event,rgba_z_file\n",trace);
  fflush(trace);
 }
}
void *mCoreCreate(int platform){
 static void *(*original)(int);
 if(!original)original=dlsym(RTLD_NEXT,"mCoreCreate");
 core_ptr=original(platform);
 return core_ptr;
}
static int capture(const char *name,const void *pixels,int pitch){
 const size_t bytes=SM_HD_W*SM_HD_H*4u;
 unsigned char*raw=malloc(bytes);if(!raw)return -1;
 for(unsigned y=0;y<SM_HD_H;y++)
  memcpy(raw+y*SM_HD_W*4u,(const unsigned char*)pixels+(size_t)y*pitch,SM_HD_W*4u);
 uLongf bound=compressBound(bytes),count=bound;
 unsigned char*packed=malloc(bound);
 if(!packed){free(raw);return -2;}
 int status=compress2(packed,&count,raw,bytes,Z_BEST_SPEED);
 free(raw);
 if(status!=Z_OK){free(packed);return -3;}
 char namebuf[1024];
 if(snprintf(namebuf,sizeof(namebuf),"%s/%s.rgba.z",directory,name)>=(int)sizeof(namebuf)){
  free(packed);return -4;
 }
 FILE*f=fopen(namebuf,"wb");if(!f){free(packed);return -5;}
 int ok=fwrite(packed,1,count,f)==count;
 fclose(f);free(packed);
 return ok?0:-6;
}
int SDL_UpdateTexture(SDL_Texture*texture,const SDL_Rect*rect,const void*pixels,int pitch){
 static int (*original)(SDL_Texture*,const SDL_Rect*,const void*,int);
 static void *(*memblock)(void*,uint32_t,size_t*);
 if(!original)original=dlsym(RTLD_NEXT,"SDL_UpdateTexture");
 if(!memblock)memblock=dlsym(RTLD_DEFAULT,"mCoreGetMemoryBlock");
 frame++;load_zone();
 if(!trace||!core_ptr||!pixels||pitch<SM_HD_W*4||!memblock)
  return original(texture,rect,pixels,pitch);
 size_t len=0,iwlen=0;
 const unsigned char*ram=memblock(core_ptr,0x02000000u,&len);
 const unsigned char*iwram=memblock(core_ptr,0x03000000u,&iwlen);
 uint32_t ptr=0;
 if(iwram&&iwlen>=BPEI_SAVEBLOCK1_PTR_SLOT-0x03000000u+4u)ptr=rd32(iwram+(BPEI_SAVEBLOCK1_PTR_SLOT-0x03000000u));
 if(ram&&len>0x25b00u&&bpei_saveblock1_valid(ptr)){
  size_t off=(size_t)(ptr-0x02000000u);
  if(prev_ptr!=ptr){
   prev_ptr=ptr;
   prevx=prevy=prevg=prevn=-1;
  }
  unsigned x=ram[off]|((unsigned)ram[off+1]<<8);
  unsigned y=ram[off+2]|((unsigned)ram[off+3]<<8);
  unsigned g=ram[off+4],n=ram[off+5];
  ObsMap*m=NULL;
  for(size_t i=0;i<map_count;i++)
   if(maps[i].g==g&&maps[i].n==n&&x<maps[i].w&&y<maps[i].h){m=&maps[i];break;}
  if(m){
   if(prevg==(int)g&&prevn==(int)n&&(x!=(unsigned)prevx||y!=(unsigned)prevy)
      &&abs((int)x-prevx)+abs((int)y-prevy)==1){
    steps++;
    char filename[128]={0};
    const char*event="verified_position_change";
    size_t pos=(size_t)y*m->w+x;
    if(m->frontier[pos]&&!m->seen[pos]){
     snprintf(filename,sizeof(filename),"step_%05u_frame_%06u",steps,frame);
     if(capture(filename,pixels,pitch)==0)m->seen[pos]=1;
     else{event="CAPTURE_ERROR";filename[0]=0;}
    }
    fprintf(trace,"%u,%u,%u,%u,%u,%u,%d,%d,%s,%s\n",
            steps,frame,g,n,x,y,prevx,prevy,event,filename);
    fflush(trace);
   }
   prevx=(int)x;prevy=(int)y;prevg=(int)g;prevn=(int)n;
  }else{prevx=prevy=prevg=prevn=-1;}
 }else{prevx=prevy=prevg=prevn=-1;}
 return original(texture,rect,pixels,pitch);
}
