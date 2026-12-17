/* SPDX-License-Identifier: MPL-2.0
 * Perimeter-only screenshot observer for the verified Italian BPEI.
 * Observe, never mutate: libmGBA memory and SDL texture are read-only.
 *
 * The EWRAM offsets below were established empirically from the private
 * Albanova_Checkpoint_12900.rawstate by comparing frames 1..180 while
 * walking RIGHT x=5..11, y=9. They are NOT proven universal across saves,
 * map loading, memory relocation, or all 518 maps. Restrict to Littleroot
 * group 0, map 9 and fail closed on a changed map identity.
 *
 * Build: cc -std=c11 -O2 -shared -fPIC -Wall -Wextra \
 *   -o libfieldwork_observer.so research/fieldwork_ewram_capture.c -ldl -lz
 * Run with SDL_VIDEODRIVER=dummy LD_PRELOAD=./libfieldwork_observer.so
 *   SM_CAPTURE_DIR=/private/fieldwork (folder must already exist).
 * The user supplies the verified BPEI ROM and private save/checkpoint to
 * mgba_sdl_world; neither ROM nor save nor checkpoint enters Git.
 */
#define _GNU_SOURCE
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
static void *core_ptr;
static unsigned frame=0, steps=0;
/* Only catalogued ROM dimensions; capture conservatively. Transition frames
 * with changed map identity never count as continuous motion. */
static struct FieldMap {
  unsigned g,n,w,h;
  unsigned char captured[400];
} field_maps[]={
 {0,9,20,20,{0}}, {0,16,20,20,{0}}, {0,10,20,20,{0}},
 {1,0,11,9,{0}}, {1,1,9,8,{0}},
 {1,2,11,9,{0}}, {1,3,9,8,{0}},
 {1,4,13,13,{0}}
};
static unsigned char frontiers_0_9[400],frontiers_0_16[400];
static int frontier_enabled;
static void load_frontiers(void){
 const char *target=getenv("SM_AUTO_TARGET");
 if(!target||!*target)return;
 FILE *f=fopen("data/fieldwork_outer_frontiers.csv","r");
 if(!f)return;
 char line[128];
 if(fgets(line,sizeof(line),f)){
  while(fgets(line,sizeof(line),f)){
    int g,n,x,y,collision,frontier;
    if(sscanf(line,"%d,%d,%d,%d,%d,%d",&g,&n,&x,&y,&collision,&frontier)!=6)continue;
    if(g!=0||x<0||x>=20||y<0||y>=20||collision!=0||frontier!=1)continue;
    unsigned char *dst=n==9?frontiers_0_9:n==16?frontiers_0_16:NULL;
    if(dst){dst[y*20+x]=1;frontier_enabled=1;}
  }
 }
 fclose(f);
}
static int prevx=-1,prevy=-1,prevg=-1,prevn=-1;
static uint32_t prev_saveblock_pointer=0;
static uint32_t sm_load_le32(const uint8_t*p){
 return (uint32_t)p[0]|(uint32_t)p[1]<<8|(uint32_t)p[2]<<16|(uint32_t)p[3]<<24;
}
static const char *directory;
static FILE *trace;
void *mCoreCreate(int platform) {
  static void *(*original)(int);
  if(!original)original=dlsym(RTLD_NEXT,"mCoreCreate");
  core_ptr=original(platform);
  return core_ptr;
}
static int capture(const char *name,const void *pixels,size_t pitch) {
  uint8_t *raw=malloc(SM_HD_W*SM_HD_H*4u);
  if(!raw)return -1;
  for(unsigned y=0;y<SM_HD_H;y++)
    memcpy(raw+y*SM_HD_W*4u,(const uint8_t*)pixels+y*pitch,SM_HD_W*4u);
  uLongf bound=compressBound(SM_HD_W*SM_HD_H*4u),encoded=bound;
  uint8_t *out=malloc(bound);
  if(!out){free(raw);return -2;}
  int status=compress2(out,&encoded,raw,SM_HD_W*SM_HD_H*4u,Z_BEST_SPEED);
  free(raw);
  if(status!=Z_OK){free(out);return -3;}
  char path[1024];
  snprintf(path,sizeof(path),"%s/%s.rgba.z",directory,name);
  FILE *fp=fopen(path,"wb");
  if(!fp){free(out);return -4;}
  int ok=fwrite(out,1,encoded,fp)==encoded;
  fclose(fp);free(out);
  return ok?0:-5;
}
int SDL_UpdateTexture(SDL_Texture *texture,const SDL_Rect *rect,
                      const void *pixels,int pitch) {
  static int (*original)(SDL_Texture*,const SDL_Rect*,const void*,int);
  static void *(*memblock)(void*,uint32_t,size_t*);
  if(!original)original=dlsym(RTLD_NEXT,"SDL_UpdateTexture");
  if(!memblock)memblock=dlsym(RTLD_DEFAULT,"mCoreGetMemoryBlock");
  frame++;
  if(!directory){
    load_frontiers();
    directory=getenv("SM_CAPTURE_DIR");
    if(directory){
      char path[1024];
      snprintf(path,sizeof(path),"%s/captured_steps.csv",directory);
      trace=fopen(path,"w");
      if(trace){
        fputs("local_step,frame,group,number,x,y,previous_x,previous_y,event,rgba_z_file\n",trace);
        fflush(trace);
      }
    }
  }
  if(!directory||!trace||!core_ptr||!pixels||pitch<SM_HD_W*4)
    return original(texture,rect,pixels,pitch);
  size_t len=0,iwlen=0;
  const uint8_t *ram=memblock(core_ptr,0x02000000u,&len);
  const uint8_t *iwram=memblock(core_ptr,0x03000000u,&iwlen);
  uint32_t ptr=0;
  if(iwram&&iwlen>=BPEI_SAVEBLOCK1_PTR_SLOT-0x03000000u+4u)
    ptr=sm_load_le32(iwram+(BPEI_SAVEBLOCK1_PTR_SLOT-0x03000000u));
  /* Fail closed unless the BPEI pointer stays inside the 128-byte
   * relocation window verified live in the source ROM. */
  if(ram&&len>0x25b00u&&bpei_saveblock1_valid(ptr)){
    size_t offset=(size_t)(ptr-0x02000000u);
    if(prev_saveblock_pointer!=ptr){
      prevg=-1;prevn=-1;prev_saveblock_pointer=ptr;
    }
    unsigned x=ram[offset]|((unsigned)ram[offset+1]<<8);
    unsigned y=ram[offset+2]|((unsigned)ram[offset+3]<<8);
    unsigned g=ram[offset+4],n=ram[offset+5];
    struct FieldMap *area=NULL;
    for(size_t i=0;i<sizeof(field_maps)/sizeof(field_maps[0]);i++)
      if(field_maps[i].g==g&&field_maps[i].n==n&&x<field_maps[i].w&&y<field_maps[i].h)
        {area=&field_maps[i];break;}
    if(area){
      if(prevg==(int)g&&prevn==(int)n&&
         (x!=(unsigned)prevx||y!=(unsigned)prevy)&&
         abs((int)x-prevx)+abs((int)y-prevy)==1){
        steps++; /* Every genuine movement stays in the CSV. */
        const unsigned width=area->w, height=area->h;
        /* North rows 0 and 1 are solid in original BPEI Albanova interiors.
         * At y=2 the player sees the real northern rendering boundary. */
        const int border=(x==0u || x+1u==width || y==0u || y+1u==height ||
                          (g==1 && n<=4 && y==2u) ||
                          (frontier_enabled && g==0 && n==9 && frontiers_0_9[y*20+x]) ||
                          (frontier_enabled && g==0 && n==16 && frontiers_0_16[y*20+x]));
        unsigned char *seen=area->captured;
        const unsigned index=y*width+x;
        int result=0, photographed=0;
        char name[128]={0};
        const char *event="verified_position_change";
        if(border && !seen[index]){
          snprintf(name,sizeof(name),"step_%05u_frame_%06u",steps,frame);
          result=capture(name,pixels,(size_t)pitch);
          if(result==0){seen[index]=1;photographed=1;}
          else {event="CAPTURE_ERROR";name[0]='\0';}
        }
        fprintf(trace,"%u,%u,%u,%u,%u,%u,%d,%d,%s,%s\n",
                steps,frame,g,n,x,y,prevx,prevy,event,
                photographed?name:"");
        fflush(trace);
        fprintf(stderr,"FIELD_STEP %u frame=%u map=%u:%u x=%u y=%u perimeter_photo=%d capture=%d\n",
                steps,frame,g,n,x,y,photographed,result);
      }
      prevx=(int)x;prevy=(int)y;prevg=(int)g;prevn=(int)n;
    }else{
      prevg=-1;prevn=-1;
    }
  }
  return original(texture,rect,pixels,pitch);
}
