/* SPDX-License-Identifier: MPL-2.0
 * Experimental general-purpose 960x640 BPEI viewport, backed by live mGBA.
 * No ROM, save, sprites or game artwork is part of this source.
 *
 * Unlike the introductory prototype, this program uses the active MapHeader
 * plus the ROM's actual connection graph to compose any detectable scene.
 * Natural/outdoor map types are rendered from ROM; artificial INDOOR/SECRET_BASE
 * keeps the central mGBA viewport on black until border reproduction is verified.
 *
 * Original ROM layouts are visible beyond the GBA window, including genuine
 * indoor geometry and entire directly connected map layouts. Original GBA
 * sprites/UI remain native; recognized standard dialogue is moved intact
 * to the HD screen bottom. Offscreen NPCs, weather and map animations remain
 * a separate original-engine parity requirement. No native audio. Experimental.
 */
#define SMERALDO_NO_HEADLESS_MAIN 1
#include "mgba_live_extended.c" /* registration, original framebuffer helpers */
#include "active_map_probe.h"
#include "emerald_world.h"
#include "hd_npc.h"
#include "live_background.h"
#include <SDL.h>
#include "fieldwork_autopilot.h"
#include "fieldwork_zone_autopilot.h"
#include "field_ui_reflow.h"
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
/* Fail-closed secondary camera lock: stock SaveBlock1 contains a current
 * map ID and exact player metatile coordinates (gSaveBlock1Ptr). A matching
 * screenshot is ALSO mandatory; this never invents a map or pixels.
 * Used only outdoors when the global ROM framebuffer matcher rejects
 * a scene with a dynamic tileset/overlay/transition. */
static int sm_locate_authenticated_save(struct mCore*core,
 unsigned group,unsigned number,const uint8_t*reference,int mw,int mh,
 const uint8_t*native,int bias_x,int bias_y,
 int*out_x,int*out_y,int*out_score){
 int g=0,n=0,px=0,py=0;
 if(!core||!reference||!native||!out_x||!out_y||!out_score||
    !sm_auto_pos(core,&g,&n,&px,&py)||
    g!=(int)group||n!=(int)number||mw<=0||mh<=0)return 0;
 int expected_x=px*16+8-W/2+bias_x;
 int expected_y=py*16+8-H/2+bias_y;
 int best=-1,bx=0,by=0;
 for(int y=expected_y-128;y<=expected_y+128;y+=8)
  for(int x=expected_x-128;x<=expected_x+128;x+=8){
   int sc=similarity(reference,mw,mh,native,x,y,8);
   if(sc>best){best=sc;bx=x;by=y;}
  }
 int initial_x=bx,initial_y=by;
 for(int y=initial_y-7;y<=initial_y+7;y++)
  for(int x=initial_x-7;x<=initial_x+7;x++){
   int sc=similarity(reference,mw,mh,native,x,y,8);
   if(sc>best){best=sc;bx=x;by=y;}
  }
 int tested=0;
 for(int sy=4;sy<H-4;sy+=8)for(int sx=4;sx<W-4;sx+=8){
  int mx=sx+bx,my=sy+by;
  if(mx>=0&&my>=0&&mx<mw&&my<mh)tested++;
 }
 /* Original-first thresholds: valid screen coverage >=150 samples and
  * 68% RGB exact on the authenticated map within 128px of save position.
  * Fades or arbitrary grass/tile patterns must not fabricate alignment. */
 if(tested<150||best<102||best*100<tested*68)return 0;
 *out_x=bx;*out_y=by;*out_score=best;
 return 1;
}

int main(int argc,char**argv){
 const char *rom_path=NULL,*script=NULL,*snapshot=NULL,*save_path=NULL,*checkpoint_in=NULL,*checkpoint_out=NULL,*export_save=NULL;
 unsigned max_frames=0,snapshot_frame=0;
 int native_ui_only=0,diagnose_oam=0;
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
  else if(!strcmp(argv[i],"--classic-ui"))native_ui_only=1;
  else if(!strcmp(argv[i],"--diagnose-oam"))diagnose_oam=1;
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
         *background=malloc(EW*EH*4),*scratch=malloc(EW*EH*4),
         *bg1=malloc(EW*EH*4),*live_bg_overlay=malloc(EW*EH*4);
 uint8_t*live_vram=malloc(SM_BG_LIVE_TILES_BYTES),
        *live_vram_previous=malloc(SM_BG_LIVE_TILES_BYTES);
 uint16_t live_pal[SM_BG_LIVE_PAL_COLORS]={0};
 uint16_t live_pal_previous[SM_BG_LIVE_PAL_COLORS]={0};
 color_t*live=calloc(W*H,sizeof(*live));
 EmeraldWorld*world=malloc(sizeof(*world));
 if(!rom||!frame||!background||!scratch||!bg1||!live_bg_overlay||
    !live_vram||!live_vram_previous||!live||!world){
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
 int reference_bias_x=0,reference_bias_y=0;
 int cache_x=INT_MIN,cache_y=INT_MIN,cache_map=-1,render_extended=1;
 int bg1_registered=0,live_bg_visible=0,live_prev_valid=0;
 const int enable_live_bg=getenv("SM_LIVE_BG")&&strcmp(getenv("SM_LIVE_BG"),"1")==0;
 int running=1,fullscreen=0;
 int view_state_last=-1;
 unsigned camera_unregistered_streak=0;
 int hd_dialogue_enabled=!native_ui_only;
 unsigned frame_no=0,held=0,script_keys=0,matched=0,transitions=0;
 SmAuto autosurvey={0};
 ZoneAuto zone_survey={0};
 SmHdNpcState hd_npc_state={0};
 const char *zone_nav=getenv("SM_ZONE_NAV_FILE");
 const char *auto_target=getenv("SM_AUTO_TARGET");
 /* Optional game-only input trace: one frame and button mask per actual
  * change. No operating-system keystrokes, ROM bytes or save contents.
  * The launcher enables this locally to reproduce user-reported warps. */
 const char *trace_path=getenv("SM_INPUT_REPLAY_OUTPUT");
 FILE *input_trace=NULL;
 unsigned previous_input_mask=~0u;
 if(trace_path&&*trace_path){
  input_trace=fopen(trace_path,"wb");
  if(input_trace)
   fprintf(stderr,"HD_INPUT_TRACE_ENABLED format=frame+gba_mask\n");
  else
   fprintf(stderr,"HD_INPUT_TRACE_UNAVAILABLE\n");
 }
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
    if(e.key.keysym.sym==SDLK_F1){
     render_extended=!render_extended;
     fprintf(stderr,"HD_USER_TOGGLE frame=%u key=F1 terrain_extended=%d\n",
             frame_no,render_extended);
     continue;
    }
    if(e.key.keysym.sym==SDLK_F2){
     hd_dialogue_enabled=!hd_dialogue_enabled;
     fprintf(stderr,"HD_USER_TOGGLE frame=%u key=F2 dialogue_bottom=%d\n",
             frame_no,hd_dialogue_enabled);
     continue;
    }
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
  unsigned current_gba_keys=zone_survey.enabled ?
      (zone_survey.started ? (unsigned)zone_survey.keys : held|script_keys) :
      (autosurvey.started ? (unsigned)autosurvey.keys : held|script_keys);
  if(input_trace&&current_gba_keys!=previous_input_mask){
   if(fprintf(input_trace,"%u %u\n",frame_no,current_gba_keys)<0||
      fflush(input_trace)!=0){
    fclose(input_trace);input_trace=NULL;
    fprintf(stderr,"HD_INPUT_TRACE_WRITE_FAILED\n");
   }else previous_input_mask=current_gba_keys;
  }
  core->setKeys(core,current_gba_keys);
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
   int header_valid=sm_detect_map(core,rom,ROM_SIZE,&id);
   int sg=0,sn=0,sx=0,sy=0;
   int save_valid=sm_auto_pos(core,&sg,&sn,&sx,&sy);
   /* If the ROM header is temporarily not identifiable during a real
    * transition, a guarded genuine save map ID is enough to LOOK UP a
    * candidate, but never enough to paint it without pixel correlation. */
   if(!header_valid&&save_valid){
    id.group=(unsigned)sg;id.number=(unsigned)sn;
    header_valid=1;
   }else if(header_valid&&save_valid &&
            (id.group!=(unsigned)sg||id.number!=(unsigned)sn)){
    header_valid=0; /* map/save disagree during transition; fail closed */
   }
   if(header_valid){
    int next_index=emerald_world_lookup(world,id.group,id.number);
    if(next_index>=0 && next_index!=map_index){
     map_index=next_index;registered=0;
     cache_map=-1;cache_x=INT_MIN;cache_y=INT_MIN;bg1_registered=0;
     live_bg_visible=0;live_prev_valid=0;
     transitions++;
     const EmeraldWorldMap*m=&world->maps[map_index];
     fprintf(stderr,"world-map-change:%u:%u frame=%u type=%u\n",
             m->group,m->number,frame_no,m->map_type);
     /* Only build a reference for scenes where it is meaningful to extend
      * ROM terrain. Black indoor space is an intentional original border. */
     /* All maps, including INDOOR, are genuine ROM layouts. The previous
      * viewer unconditionally disabled interior registration and therefore
      * drew nothing outside the GBA 240x160 center. A 7/8-metatile
      * original backup reference allows matching rooms against the LIVE core
      * even when the room is smaller than the hardware viewport. */
     const int indoor=(m->map_type==8 || m->map_type==7);
     reference_bias_x=indoor?112:0;
     reference_bias_y=indoor?112:0;
     rw=(unsigned)m->width*16+(indoor?240u:0u);
     rh=(unsigned)m->height*16+(indoor?224u:0u);
     if(rw && rh && (size_t)rw*rh<=SIZE_MAX/4){
      uint8_t*new_ref=realloc(ref,(size_t)rw*rh*4);
      if(!new_ref){fputs("Reference allocation failed\n",stderr);break;}
      ref=new_ref;
      int rc=indoor?
       emerald_map_render_active_backup_border(rom,ROM_SIZE,m->layout,
                     (int)rw/2-reference_bias_x,(int)rh/2-reference_bias_y,
                     ref,(size_t)rw*4,rw,rh):
       emerald_map_render(rom,ROM_SIZE,m->layout,(int)rw/2,(int)rh/2,
                          ref,(size_t)rw*4,rw,rh);
      if(rc){
       fprintf(stderr,"ROM reference unavailable: %u:%u\n",m->group,m->number);
       rw=rh=0;
      }
     }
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
   /* Isolated regression build only: compel the original SaveBlock1 +
    * stock RGB witness to prove it can recover registration on its own.
    * Production binaries NEVER define SM_TEST_FORCE_SAVE_CAMERA. */
#ifdef SM_TEST_FORCE_SAVE_CAMERA
   if(map_index>=0 && drawable_type(world->maps[map_index].map_type))found=0;
#endif
   if(!found&&map_index>=0){
    const EmeraldWorldMap*map=&world->maps[map_index];
    if(drawable_type(map->map_type)){
     found=sm_locate_authenticated_save(core,map->group,map->number,
                            ref,(int)rw,(int)rh,(const uint8_t*)live,
                            reference_bias_x,reference_bias_y,
                            &origin_x,&origin_y,&score);
     if(found)
      fprintf(stderr,"HD_SAVE_CAMERA_LOCK map=%u:%u frame=%u score=%d cam=%d,%d\n",
              map->group,map->number,frame_no,score,
              origin_x+W/2-reference_bias_x,
              origin_y+H/2-reference_bias_y);
    }
   }
   if(found){
    registered=1;matched++;
   }else registered=0;
  }
  int use_world=render_extended&&registered&&map_index>=0&&rw&&rh;
  if(use_world!=view_state_last){
   fprintf(stderr,"HD_VIEW_STATE frame=%u enabled=%d map_index=%d registered=%d terrain_key=%d score=%d\n",
           frame_no,use_world,map_index,registered,render_extended,score);
   view_state_last=use_world;
  }
  if(render_extended&&map_index>=0&&!registered){
   if(++camera_unregistered_streak==60u)
    fprintf(stderr,"HD_CAMERA_UNREGISTERED_60_FRAMES frame=%u map=%u:%u score=%d reference=%ux%u\n",
            frame_no,world->maps[map_index].group,world->maps[map_index].number,
            score,rw,rh);
  }else camera_unregistered_streak=0;
  if(use_world){
   int cx=origin_x+W/2-reference_bias_x;
   int cy=origin_y+H/2-reference_bias_y;
   /* Capture authentic, current GBA BG graphics & 16 BG palette banks.
    * Only active overworld mode with common 4bpp character base 0.
    * This is a presentation-only feature, opt-in until runtime proof. */
   int live_ready=enable_live_bg &&
       sm_live_bg_capture(core,live_vram,live_pal);
   int live_changed=enable_live_bg &&
       (live_ready!=live_prev_valid ||
        (live_ready&&(!live_prev_valid||
          memcmp(live_vram,live_vram_previous,SM_BG_LIVE_TILES_BYTES)!=0||
          memcmp(live_pal,live_pal_previous,sizeof(live_pal))!=0)));
   if(cx!=cache_x||cy!=cache_y||map_index!=cache_map||live_changed){
    const EmeraldWorldMap*m=&world->maps[map_index];
    /* Stock fieldmap behavior: draw only the active border and its direct
     * connection strips. Never stitch neighbor borders or second-hop maps. */
    if(emerald_world_draw_hd(rom,ROM_SIZE,world,m->group,m->number,
                              cx,cy,EW,EH,background,scratch)){
     fprintf(stderr,"world-active-map-render-failed: frame=%u\n",frame_no);
     registered=0;use_world=0;
    }else{
     /* Active ROM map BG1 is a transparent overlay on top of eligible
      * object sprites, not a second invented terrain layer. */
     bg1_registered=!emerald_world_draw_hd_bg1_mask(rom,ROM_SIZE,world,
                    m->group,m->number,cx,cy,EW,EH,bg1,scratch);
     live_bg_visible=0;
     if(live_ready){
      /* The ROM supplies the ORIGINAL active layout. Only its on-screen
       * pixels may be replaced by actual mGBA VRAM graphics, so linked
       * maps and original backup geography remain unchanged. */
      int layer_ok=!sm_live_bg_render(rom,ROM_SIZE,m->layout,cx,cy,
                                live_bg_overlay,EW,EH,live_vram,live_pal,0u);
      if(layer_ok){
       sm_live_bg_copy_active(background,live_bg_overlay,EW,EH,cx,cy,
                              m->width,m->height);
       live_bg_visible=1;
      }
      if(layer_ok&&bg1_registered&&
         !sm_live_bg_render(rom,ROM_SIZE,m->layout,cx,cy,
                           live_bg_overlay,EW,EH,live_vram,live_pal,1u))
       sm_live_bg_copy_active(bg1,live_bg_overlay,EW,EH,cx,cy,
                              m->width,m->height);
      memcpy(live_vram_previous,live_vram,SM_BG_LIVE_TILES_BYTES);
      memcpy(live_pal_previous,live_pal,sizeof(live_pal));
      live_prev_valid=1;
     }else live_prev_valid=0;
     cache_x=cx;cache_y=cy;cache_map=map_index;
    }
   }
  }
  if(use_world)memcpy(frame,background,EW*EH*4);
  else{
   memset(frame,0,EW*EH*4);
   for(size_t i=0;i<(size_t)EW*EH;i++)frame[4*i+3]=255;
  }
  /* Draw ROM-authentic pixels for original game-state objects that the
   * 240x160 hardware framebuffer clipped. Never draw inside the hardware
   * rectangle. Absent/untrusted actors remain unknown, never fabricated. */
  unsigned extra_npc_pixels=0;
  int extra_npcs=0;
  if(use_world){
   const EmeraldWorldMap*m=&world->maps[map_index];
   hd_npc_state.trace=(snapshot && frame_no==snapshot_frame && getenv("SM_NPC_TRACE")!=NULL);
   extra_npcs=sm_hd_draw_live_npcs(core,rom,ROM_SIZE,m->group,m->number,
       origin_x+W/2-reference_bias_x,origin_y+H/2-reference_bias_y,
       frame,bg1_registered?bg1:NULL,EW,EH,&hd_npc_state,&extra_npc_pixels);
  }
  /* Only relocate PROVEN original lower dialogs (standard teal or the
   * verified mint-rimmed notification). Without reliable camera registration
   * preserve native pixels, including text and characters. Background
   * under a relocated window comes from genuine ROM map pixels. */
  int dialogue_first_row=(hd_dialogue_enabled&&use_world)?
      sm_dialogue_native_top((const uint8_t*)live):-1;
  int lift_dialogue=dialogue_first_row>=0;
  for(unsigned y=0;y<H;y++)for(unsigned x=0;x<W;x++){
   if(lift_dialogue&&(int)y>=dialogue_first_row)continue;
   const uint8_t*src=(const uint8_t*)&live[y*W+x];
   uint8_t*dst=frame+(((size_t)(y+(EH-H)/2)*EW)+(x+(EW-W)/2))*4;
   memcpy(dst,src,3);dst[3]=255;
  }
  if(lift_dialogue)
   sm_copy_dialogue_to_bottom_from(frame,(const uint8_t*)live,dialogue_first_row);
  SDL_UpdateTexture(tex,NULL,frame,EW*4);
  SDL_RenderClear(rend);SDL_RenderCopy(rend,tex,NULL,NULL);
  SDL_RenderPresent(rend);
  if(snapshot&&frame_no==snapshot_frame){
   unsigned bg1_opaque=0;
   if(bg1_registered)for(size_t i=0;i<(size_t)EW*EH;i++)
    bg1_opaque+=(unsigned)(bg1[4u*i+3u]!=0u);
   fprintf(stderr,"HD_BG1_MASK valid=%d opaque_pixels=%u\n",bg1_registered,bg1_opaque);
   fprintf(stderr,"HD_LIVE_BG enabled=%d active=%d\n",enable_live_bg,live_bg_visible);
   int save_group=0,save_number=0,save_x=0,save_y=0;
   if(sm_auto_pos(core,&save_group,&save_number,&save_x,&save_y))
    fprintf(stderr,"HD_SAVE_WITNESS frame=%u save_map=%d:%d save_pos=%d,%d authenticated_pointer=1\n",
            frame_no,save_group,save_number,save_x,save_y);
   if(map_index>=0){
    const EmeraldWorldMap*map=&world->maps[map_index];
    if(ref&&rw&&rh&&drawable_type(map->map_type)){
     int tx=0,ty=0,ts=0;
     int ok=sm_locate_authenticated_save(core,map->group,map->number,
                   ref,(int)rw,(int)rh,(const uint8_t*)live,
                   reference_bias_x,reference_bias_y,&tx,&ty,&ts);
     fprintf(stderr,"HD_SAVE_CAMERA_DIAG frame=%u map=%u:%u valid=%d score=%d proposed_cam=%d,%d original_cam=%d,%d\n",
             frame_no,map->group,map->number,ok,ts,
             tx+W/2-reference_bias_x,ty+H/2-reference_bias_y,
             origin_x+W/2-reference_bias_x,origin_y+H/2-reference_bias_y);
    }
    const uint32_t object=0x02037350u;
    unsigned sprite_id=(unsigned)core->busRead8(core,object+4u);
    if(sprite_id<64u){
     uint32_t sprite=0x02020630u+sprite_id*0x44u;
     int sx=(int16_t)core->busRead16(core,sprite+0x20u)
           +(int16_t)core->busRead16(core,sprite+0x24u);
     int sy=(int16_t)core->busRead16(core,sprite+0x22u)
           +(int16_t)core->busRead16(core,sprite+0x26u);
     fprintf(stderr,"HD_CAMERA_WITNESS frame=%u map=%u:%u registered=%d cam=%d,%d event=%d,%d sprite_center=%d,%d event_sprite=%u\n",
       frame_no,map->group,map->number,registered,
       origin_x+W/2-reference_bias_x,origin_y+H/2-reference_bias_y,
       (int16_t)core->busRead16(core,object+0x10u),
       (int16_t)core->busRead16(core,object+0x12u),
       sx,sy,sprite_id);
    }
   }
   if(saved_frame(snapshot,frame_no,frame))fputs("Snapshot error\n",stderr);
   fprintf(stderr,"world-snapshot:%u map=%d extended=%d registered=%d ui_relocated=%d npcs_extra=%d npc_pixels=%u\n",
           frame_no,map_index,use_world,registered,lift_dialogue,extra_npcs,extra_npc_pixels);
   if(diagnose_oam){
    static const unsigned dims[3][4][2]={
      {{8,8},{16,16},{32,32},{64,64}},
      {{16,8},{32,8},{32,16},{64,32}},
      {{8,16},{8,32},{16,32},{32,64}}};
    unsigned active_oam=0,native_oam=0,offscreen_oam=0;
    for(unsigned slot=0;slot<128;slot++){
     uint32_t base=0x07000000u+slot*8u;
     uint16_t a0=core->busRead16(core,base);
     uint16_t a1=core->busRead16(core,base+2u);
     uint16_t a2=core->busRead16(core,base+4u);
     /* The engine fills unused OAM with the offscreen sentinel
      * x=304,y=160, tile 0. Those are NOT hidden NPC sprites and
      * must not be projected as authentic characters. */
     if((a0&255u)==160u&&(a1&511u)==304u&&(a2&1023u)==0u)continue;
     unsigned mode=(a0>>8)&3u,shape=(a0>>14)&3u;
     unsigned size=(a1>>14)&3u;
     if(mode==2||shape==3)continue; /* disabled/invalid */
     int w=(int)dims[shape][size][0],h=(int)dims[shape][size][1];
     if(mode==3){w*=2;h*=2;}
     int x=(int)(a1&511u),y=(int)(a0&255u);
     if(x>=256)x-=512;
     if(y>=160)y-=256;
     int native=x<240&&y<160&&x+w>0&&y+h>0;
     int wide=x<600&&y<400&&x+w> -360&&y+h> -240;
     active_oam++;
     if(native)native_oam++;
     if(!native&&wide){
      offscreen_oam++;
      if(offscreen_oam<=18)
       fprintf(stderr,"OAM_CANDIDATE frame=%u slot=%u x=%d y=%d w=%d h=%d tile=%u palette=%u mode=%u\n",
               frame_no,slot,x,y,w,h,(unsigned)(a2&1023u),
               (unsigned)(a2>>12),mode);
     }
    }
    fprintf(stderr,"OAM_DIAG frame=%u active=%u native=%u offscreen_within_hd=%u\n",
            frame_no,active_oam,native_oam,offscreen_oam);
   }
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
 if(input_trace){
  if(fclose(input_trace)!=0)fprintf(stderr,"HD_INPUT_TRACE_CLOSE_FAILED\n");
 }
 SDL_DestroyTexture(tex);SDL_DestroyRenderer(rend);SDL_DestroyWindow(win);SDL_Quit();
 mCoreConfigDeinit(&core->config);core->deinit(core);
 memset(rom,0,ROM_SIZE);free(rom);
 free(frame);free(background);free(scratch);free(bg1);free(live_bg_overlay);
 free(live_vram);free(live_vram_previous);free(live);free(ref);free(world);free(events);
 return 0;
}
