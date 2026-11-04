/* SPDX-License-Identifier: MPL-2.0
 * Experimental general-purpose 960x640 BPEI viewport, backed by live mGBA.
 * No ROM, save, sprites or game artwork is part of this source.
 *
 * Unlike the introductory prototype, this program uses the active MapHeader
 * plus the ROM's actual connection graph to compose any detectable scene.
 * Natural/outdoor map types are rendered from ROM; artificial INDOOR/SECRET_BASE
 * keeps the central mGBA viewport on black until border reproduction is verified.
 *
 * Static ROM imagery only outside original GBA viewport; no extra NPC sprites,
 * weather, camera scripts, animated tiles or native audio. Experimental.
 */
#define SMERALDO_NO_HEADLESS_MAIN 1
#include "mgba_live_extended.c" /* registration, original framebuffer helpers */
#include "active_map_probe.h"
#include "emerald_world.h"
#include <SDL.h>
#include "fieldwork_autopilot.h"
#include "fieldwork_zone_autopilot.h"
#include <fcntl.h>
#include <sys/stat.h>
#ifndef _WIN32
#include <unistd.h>
#endif

static unsigned key_mask(int key) {
 switch(key){
  case SDLK_z:return 1;
  case SDLK_x:return 2;
  case SDLK_BACKSPACE:return 4;
  case SDLK_RETURN:return 8;
  case SDLK_RIGHT:return 16;
  case SDLK_LEFT:return 32;
  case SDLK_UP:return 64;
  case SDLK_DOWN:return 128;
  default:return 0;
 }
}
static int drawable_type(unsigned type) {
 /* Town, city, route, underground, underwater and ocean routes. Original
  * ROM terrain only; no artificial extension outside map geometry. */
 return type>=1 && type<=6;
}
int main(int argc,char**argv){
 const char *rom_path=NULL,*script=NULL,*snapshot=NULL,*save_path=NULL,*checkpoint_in=NULL,*checkpoint_out=NULL,*export_save=NULL;
 unsigned max_frames=0,snapshot_frame=0;
 for(int i=1;i<argc;i++){
  if(!strcmp(argv[i],"--rom")&&i+1<argc)rom_path=argv[++i];
  else if(!strcmp(argv[i],"--frames")&&i+1<argc)max_frames=(unsigned)strtoul(argv[++i],NULL,10);
  else if(!strcmp(argv[i],"--script")&&i+1<argc)script=argv[++i];
  else if(!strcmp(argv[i],"--save")&&i+1<argc)save_path=argv[++i];
  else if(!strcmp(argv[i],"--export-save")&&i+1<argc)export_save=argv[++i];
  else if(!strcmp(argv[i],"--load-state")&&i+1<argc)checkpoint_in=argv[++i];
  else if(!strcmp(argv[i],"--save-state")&&i+1<argc)checkpoint_out=argv[++i];
  else if(!strcmp(argv[i],"--snapshot")&&i+1<argc)snapshot=argv[++i];
  else if(!strcmp(argv[i],"--snapshot-frame")&&i+1<argc)snapshot_frame=(unsigned)strtoul(argv[++i],NULL,10);
  else {fprintf(stderr,"Usage: SmeraldoHD_World [--rom personal.gba] [--save private_128kb.sav] [--load-state private.rawstate] [--save-state private.rawstate] [--frames N] [--script replay.txt] [--snapshot PREFIX --snapshot-frame N]\n");return 2;}
 }
 struct Event*events=calloc(8192,sizeof(*events));
 size_t event_count=0,event_cursor=0;
 if(script){
  FILE*f=fopen(script,"r");if(!f){perror("replay file");return 2;}
  while(event_count<8192&&fscanf(f,"%u %u",&events[event_count].frame,
                                 &events[event_count].mask)==2)event_count++;
  fclose(f);qsort(events,event_count,sizeof(*events),cmp_event);
 }
 uint8_t*rom=malloc(ROM_SIZE),*frame=malloc(EW*EH*4),
         *background=malloc(EW*EH*4),*scratch=malloc(EW*EH*4);
 color_t*live=calloc(W*H,sizeof(*live));
 EmeraldWorld*world=malloc(sizeof(*world));
 if(!rom||!frame||!background||!scratch||!live||!world){
  fputs("Out of memory\n",stderr);return 3;
 }
 FILE*input=rom_path?fopen(rom_path,"rb"):stdin;
 if(!input){fputs("Cannot open private ROM\n",stderr);return 3;}
 int ok=fread(rom,1,ROM_SIZE,input)==ROM_SIZE && fgetc(input)==EOF;
 if(rom_path)fclose(input);
 if(!ok || memcmp(rom+0xac,"BPEI",4)){
  fputs("Expected a 16MiB Italian BPEI ROM\n",stderr);return 3;
 }
 int world_status=emerald_world_init(rom,ROM_SIZE,world);
 if(world_status){
  fprintf(stderr,"ROM world index rejected (%d)\n",world_status);return 3;
 }
 struct mCore*core=mCoreCreate(mPLATFORM_GBA);
 if(!core||!core->init(core))return 3;
 mCoreInitConfig(core,"smeraldo-hd-world");mCoreLoadConfig(core);
 core->setVideoBuffer(core,live,W);
 struct VFile*vf=VFileFromConstMemory(rom,ROM_SIZE);
 if(!vf||!core->loadROM(core,vf)){fputs("mGBA ROM load error\n",stderr);return 3;}
 /* The user's recovered save is loaded into an in-memory temporary
  * mGBA VFile. Its on-disk source is read-only; closing mGBA never writes
  * the original save. The emulator remains the original 0.10.5 core. */
 if(save_path){
  FILE*sf=fopen(save_path,"rb");
  if(!sf){perror("private save");return 3;}
  uint8_t *data=malloc(128u*1024u);
  if(!data){fclose(sf);return 3;}
  int exact=fread(data,1,128u*1024u,sf)==128u*1024u && fgetc(sf)==EOF;
  fclose(sf);
  if(!exact){memset(data,0,128u*1024u);free(data);
   fputs("Expected exactly 128KiB Flash128 save\n",stderr);return 3;
  }
  struct VFile*in_memory=VFileMemChunk(data,128u*1024u);
  memset(data,0,128u*1024u);free(data);
  if(!in_memory || !core->loadTemporarySave(core,in_memory)){
   if(in_memory)in_memory->close(in_memory);
   fputs("mGBA temporary save setup failed\n",stderr);return 3;
  }
  fprintf(stderr,"Private Flash128 save loaded in memory\n");
 }
 core->reset(core);
 /* Binary mGBA state contains private game data. Load only a checkpoint made
  * with the exact same emulator/core/owned BPEI ROM. */
 if(checkpoint_in){
   size_t bytes=core->stateSize(core);
   if(!bytes||bytes>8u*1024u*1024u){fputs("Unsupported checkpoint state length\n",stderr);return 3;}
   uint8_t *data=malloc(bytes);
   FILE *f=fopen(checkpoint_in,"rb");
   if(!data||!f){if(f)fclose(f);free(data);fputs("Checkpoint not found\n",stderr);return 3;}
   int exact=fread(data,1,bytes,f)==bytes&&fgetc(f)==EOF;
   fclose(f);
   if(!exact||!core->loadState(core,data)){
     memset(data,0,bytes);free(data);fputs("Checkpoint rejected by mGBA\n",stderr);return 3;
   }
   memset(data,0,bytes);free(data);
   fprintf(stderr,"Private mGBA checkpoint loaded\n");
 }
 SDL_SetHint(SDL_HINT_RENDER_SCALE_QUALITY,"0");
 if(SDL_Init(SDL_INIT_VIDEO|SDL_INIT_EVENTS)!=0){
  fprintf(stderr,"SDL init failed: %s\n",SDL_GetError());return 3;
 }
 SDL_Window*win=SDL_CreateWindow("Smeraldo HD experimental - connected world",
                  SDL_WINDOWPOS_CENTERED,SDL_WINDOWPOS_CENTERED,EW,EH,
                  SDL_WINDOW_RESIZABLE|SDL_WINDOW_ALLOW_HIGHDPI);
 if(!win)return 3;
 SDL_Renderer*rend=SDL_CreateRenderer(win,-1,SDL_RENDERER_ACCELERATED);
 if(!rend)rend=SDL_CreateRenderer(win,-1,SDL_RENDERER_SOFTWARE);
 if(!rend)return 3;
 SDL_RenderSetLogicalSize(rend,EW,EH);
 SDL_RenderSetIntegerScale(rend,SDL_TRUE);
 SDL_Texture*tex=SDL_CreateTexture(rend,SDL_PIXELFORMAT_RGBA32,
                                  SDL_TEXTUREACCESS_STREAMING,EW,EH);
 if(!tex)return 3;
 int throttle=strcmp(SDL_GetCurrentVideoDriver(),"dummy")!=0;
 uint8_t*ref=NULL;
 unsigned rw=0,rh=0;
 int map_index=-1,registered=0,origin_x=0,origin_y=0,score=0;
 int cache_x=INT_MIN,cache_y=INT_MIN,cache_map=-1,render_extended=1;
 int running=1,fullscreen=0;
 unsigned frame_no=0,held=0,script_keys=0,matched=0,transitions=0;
 SmAuto autosurvey={0};
 ZoneAuto zone_survey={0};
 const char *zone_nav=getenv("SM_ZONE_NAV_FILE");
 const char *auto_target=getenv("SM_AUTO_TARGET");
 if(zone_nav&&*zone_nav){
  const char *zone_report=getenv("SM_ZONE_AUTONAV_REPORT");
  const char *activation=getenv("SM_ZONE_ACTIVATE_FRAME");
  if(!zone_report||!*zone_report){fputs("Zone agent requires isolated report path\n",stderr);return 4;}
  unsigned start=activation?(unsigned)strtoul(activation,NULL,10):300u;
  int initialized=zone_init(&zone_survey,zone_nav,zone_report,start);
  if(initialized!=1){fprintf(stderr,"ZONE_INIT_FAILED status=%d\n",initialized);return 4;}
 }else if(auto_target&&*auto_target){
  const char *auto_path=getenv("SM_AUTO_REPORT");
  if(!auto_path||!*auto_path)auto_path="/tmp/smeraldo-auto-trace.csv";
  int init=sm_auto_init(&autosurvey,auto_target,"data/fieldwork_outer_frontiers.csv",auto_path);
  if(init!=1){fprintf(stderr,"AUTO_INIT_FAILED status=%d\n",init);return 4;}
 }
 while(running&&(!max_frames||frame_no<max_frames)){
  SDL_Event e;
  while(SDL_PollEvent(&e)){
   if(e.type==SDL_QUIT){running=0;break;}
   if(e.type==SDL_KEYDOWN&&!e.key.repeat){
    if(e.key.keysym.sym==SDLK_ESCAPE){running=0;break;}
    if(e.key.keysym.sym==SDLK_F1){render_extended=!render_extended;continue;}
    if(e.key.keysym.sym==SDLK_F11){
     fullscreen=!fullscreen;
     SDL_SetWindowFullscreen(win,fullscreen?SDL_WINDOW_FULLSCREEN_DESKTOP:0);
     continue;
    }
    held|=key_mask(e.key.keysym.sym);
   }
   if(e.type==SDL_KEYUP)held&=~key_mask(e.key.keysym.sym);
  }
  if(!running)break;
  frame_no++;
  while(event_cursor<event_count&&events[event_cursor].frame<=frame_no){
   script_keys=events[event_cursor].mask;event_cursor++;
  }
  core->setKeys(core,zone_survey.enabled ? (zone_survey.started ? (unsigned)zone_survey.keys : held|script_keys) : (autosurvey.started ? (unsigned)autosurvey.keys : held|script_keys));
  core->runFrame(core);
  if(autosurvey.enabled)sm_auto_tick(&autosurvey,core,frame_no);
  if(zone_survey.enabled)zone_tick(&zone_survey,core,frame_no);
  /* ROM-first read-only probe: saveblock offsets may move after battle.
   * Bounded 256-byte window, emit only map coordinate candidates. */
  if(autosurvey.enabled && !zone_survey.enabled && (frame_no==18000u||frame_no==19400u||frame_no==20700u)){
    for(int delta=-128;delta<=128;delta+=4){
      uint32_t base=(uint32_t)(0x02025a38+delta);
      unsigned xx=core->busRead8(core,base)|((unsigned)core->busRead8(core,base+1)<<8);
      unsigned yy=core->busRead8(core,base+2)|((unsigned)core->busRead8(core,base+3)<<8);
      unsigned gg=core->busRead8(core,base+4);
      unsigned nn=core->busRead8(core,base+5);
      if(xx<20&&yy<20&&gg==0&&nn==16)
        fprintf(stderr,"AUTO_RAM_CANDIDATE frame=%u delta=%d x=%u y=%u\n",frame_no,delta,xx,yy);
      if(xx<20&&yy<20&&gg==0&&nn==16){
        /* Discover the IWRAM slot holding gSaveBlock1Ptr: its target is
         * the empirically matched BPEI SaveBlock1.pos/map ID pair. */
        for(uint32_t slot=0x03000000u;slot<0x03008000u;slot+=4u){
          if(core->busRead32(core,slot)==base)
            fprintf(stderr,"AUTO_SAVE_POINTER frame=%u slot=0x%08x delta=%d x=%u y=%u\n",
                    frame_no,slot,delta,xx,yy);
        }
      }
    }
  }
  /* Read-only active MapHeader detection every 30 frames and on snapshots.
   * A warp invalidates all cached artwork even if a transition fades out. */
  if((!autosurvey.enabled || sm_auto_target_live(&autosurvey,core)) &&
     (frame_no%30==0 || (snapshot_frame&&snapshot_frame==frame_no))){
   struct SmeraldoMapIdentity id={0};
   if(sm_detect_map(core,rom,ROM_SIZE,&id)){
    int next_index=emerald_world_lookup(world,id.group,id.number);
    if(next_index>=0 && next_index!=map_index){
     map_index=next_index;registered=0;
     cache_map=-1;cache_x=INT_MIN;cache_y=INT_MIN;
     transitions++;
     const EmeraldWorldMap*m=&world->maps[map_index];
     fprintf(stderr,"world-map-change:%u:%u frame=%u type=%u\n",
             m->group,m->number,frame_no,m->map_type);
     /* Only build a reference for scenes where it is meaningful to extend
      * ROM terrain. Black indoor space is an intentional original border. */
     if(drawable_type(m->map_type)){
      rw=(unsigned)m->width*16;rh=(unsigned)m->height*16;
      if(rw && rh && (size_t)rw*rh<=SIZE_MAX/4){
       uint8_t*new_ref=realloc(ref,(size_t)rw*rh*4);
       if(!new_ref){fputs("Reference allocation failed\n",stderr);break;}
       ref=new_ref;
       if(emerald_map_render(rom,ROM_SIZE,m->layout,(int)rw/2,(int)rh/2,
                             ref,(size_t)rw*4,rw,rh)){
        fprintf(stderr,"ROM reference unavailable: %u:%u\n",m->group,m->number);
        rw=rh=0;
       }
      }
     } else {rw=rh=0;}
    }
   }
  }
  if(map_index>=0&&rw&&rh && (registered||frame_no%6==0||
                               (snapshot_frame&&snapshot_frame==frame_no))){
   int found=locate(ref,(int)rw,(int)rh,(const uint8_t*)live,
                    &origin_x,&origin_y,&score,registered);
   if(!found&&registered)
    found=locate(ref,(int)rw,(int)rh,(const uint8_t*)live,
                 &origin_x,&origin_y,&score,0);
   if(found){
    registered=1;matched++;
   }else registered=0;
  }
  int use_world=render_extended&&registered&&map_index>=0&&rw&&rh;
  if(use_world){
   int cx=origin_x+W/2,cy=origin_y+H/2;
   if(cx!=cache_x||cy!=cache_y||map_index!=cache_map){
    const EmeraldWorldMap*m=&world->maps[map_index];
    /* Stock fieldmap behavior: draw only the active border and its direct
     * connection strips. Never stitch neighbor borders or second-hop maps. */
    if(emerald_world_draw_active(rom,ROM_SIZE,world,m->group,m->number,
                                 cx,cy,EW,EH,background,scratch)){
     fprintf(stderr,"world-active-map-render-failed: frame=%u\n",frame_no);
     registered=0;use_world=0;
    }else{
     cache_x=cx;cache_y=cy;cache_map=map_index;
    }
   }
  }
  if(use_world)memcpy(frame,background,EW*EH*4);
  else{
   memset(frame,0,EW*EH*4);
   for(size_t i=0;i<(size_t)EW*EH;i++)frame[4*i+3]=255;
  }
  for(unsigned y=0;y<H;y++)for(unsigned x=0;x<W;x++){
   const uint8_t*src=(const uint8_t*)&live[y*W+x];
   uint8_t*dst=frame+(((size_t)(y+(EH-H)/2)*EW)+(x+(EW-W)/2))*4;
   memcpy(dst,src,3);dst[3]=255;
  }
  SDL_UpdateTexture(tex,NULL,frame,EW*4);
  SDL_RenderClear(rend);SDL_RenderCopy(rend,tex,NULL,NULL);
  SDL_RenderPresent(rend);
  if(snapshot&&frame_no==snapshot_frame){
   if(saved_frame(snapshot,frame_no,frame))fputs("Snapshot error\n",stderr);
   fprintf(stderr,"world-snapshot:%u map=%d extended=%d registered=%d\n",
           frame_no,map_index,use_world,registered);
  }
  if(autosurvey.enabled&&autosurvey.done)running=0;
  if(zone_survey.enabled&&zone_survey.done)running=0;
  if(throttle)SDL_Delay(16);
 }
 if(autosurvey.enabled){
   if(!autosurvey.done)sm_auto_finish(&autosurvey,"frame_limit",frame_no,-1,-1);
   sm_auto_close(&autosurvey);
 }
 if(zone_survey.enabled){
   if(!zone_survey.done)zone_finish(&zone_survey,"frame_limit",frame_no,-1,-1);
   zone_close(&zone_survey);
 }
 fprintf(stderr,"world-runtime-finished frames=%u active_map_index=%d matched=%u transitions=%u\n",
         frame_no,map_index,matched,transitions);
 /* The caller must explicitly request game-save export, and the original
  * emulation must have reached an allowed zone using joypad-only input.
  * savedataClone is READ-ONLY; a later independent reboot and Flash sector
  * generation audit decide whether the bytes represent a real in-game save. */
 if(export_save){
#ifdef _WIN32
   /* The private seed exporter is Linux Actions-only; keep the Windows
    * research viewer buildable and refuse seed export rather than
    * weakening O_NOFOLLOW/fsync safety on native Windows. */
   fputs("Private seed export is available only on authenticated Linux runners\n",stderr);
   return 4;
#else
   if(!save_path || !zone_survey.enabled || !zone_survey.started ||
      strcmp(zone_survey.reason,"verified_start_only")!=0 ||
      !core->savedataClone){
     fputs("Refused save export without verified original-game start\n",stderr);
     return 4;
   }
   void *snapshot_save=NULL;
   size_t len=core->savedataClone(core,&snapshot_save);
   if(len!=128u*1024u||!snapshot_save){
     free(snapshot_save);
     fputs("Refused export of non-Flash128 save\n",stderr);
     return 4;
   }
   int fd=open(export_save,O_WRONLY|O_CREAT|O_EXCL|O_NOFOLLOW,0600);
   if(fd<0){
     memset(snapshot_save,0,len);free(snapshot_save);
     fputs("Private save-export path refused\n",stderr);
     return 4;
   }
   size_t written=0;
   while(written<len){
     ssize_t n=write(fd,(const unsigned char*)snapshot_save+written,len-written);
     if(n<=0)break;
     written+=(size_t)n;
   }
   int valid=(written==len&&fsync(fd)==0);
   if(close(fd)!=0)valid=0;
   memset(snapshot_save,0,len);free(snapshot_save);
   if(!valid){unlink(export_save);fputs("Private save export failed\n",stderr);return 4;}
   fputs("Private Flash128 snapshot exported for authenticity audit\n",stderr);
#endif
 }

 if(checkpoint_out){
   size_t bytes=core->stateSize(core);
   if(!bytes||bytes>8u*1024u*1024u){fputs("Invalid checkpoint size\n",stderr);return 4;}
   uint8_t *data=malloc(bytes);
   if(!data||!core->saveState(core,data)){
     free(data);fputs("mGBA failed to save checkpoint\n",stderr);return 4;
   }
   FILE *f=fopen(checkpoint_out,"wb");
   if(!f||fwrite(data,1,bytes,f)!=bytes){
     if(f)fclose(f);
     memset(data,0,bytes);free(data);fputs("Checkpoint write failure\n",stderr);return 4;
   }
   fclose(f);memset(data,0,bytes);free(data);
   fprintf(stderr,"Private mGBA checkpoint written bytes=%zu\n",bytes);
 }
 SDL_DestroyTexture(tex);SDL_DestroyRenderer(rend);SDL_DestroyWindow(win);SDL_Quit();
 mCoreConfigDeinit(&core->config);core->deinit(core);
 memset(rom,0,ROM_SIZE);free(rom);
 free(frame);free(background);free(scratch);free(live);free(ref);free(world);free(events);
 return 0;
}
