/* SPDX-License-Identifier: MPL-2.0
 * Experimental general-purpose BPEI viewport, backed by live mGBA.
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
 * a separate original-engine parity requirement. Audio uses the stock mGBA
 * blip channels; HD presentation remains experimental.
 */
#include "hd_framebuffer.h"
#include "active_map_probe.h"
#include "emerald_world.h"
#include "hd_npc.h"
#include "live_background.h"
#include "hd_host_av.h"
#include "bpei_identity.h"
#include "qa_frame_capture.h"
#include <SDL.h>
#include <errno.h>
#ifdef _WIN32
#include <windows.h>
#endif
#include "fieldwork_autopilot.h"
#include "fieldwork_zone_autopilot.h"
#include "hd_runtime_registration.h"
#include "field_ui_reflow.h"
#include "hd_scene_presentation.h"
#include "hd_bpei_scene_witness.h"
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
 const char *rom_path=NULL,*script=NULL,*snapshot=NULL,*save_path=NULL,*session_save_path=NULL,*checkpoint_in=NULL,*checkpoint_out=NULL,*export_save=NULL;
 unsigned max_frames=0,snapshot_frame=0;
 const char *qa_record=NULL,*qa_stage_path=NULL;
 unsigned qa_start=0,qa_every=2u,qa_count=90u;
 SmQaFrameCapture qa_capture={0},qa_stage={0};
 int native_ui_only=0,diagnose_oam=0,probe_audio=0,start_fullscreen=0;
 for(int i=1;i<argc;i++){
  if(!strcmp(argv[i],"--rom")&&i+1<argc)rom_path=argv[++i];
  else if(!strcmp(argv[i],"--frames")&&i+1<argc)max_frames=(unsigned)strtoul(argv[++i],NULL,10);
  else if(!strcmp(argv[i],"--script")&&i+1<argc)script=argv[++i];
  else if(!strcmp(argv[i],"--save")&&i+1<argc)save_path=argv[++i];
  else if(!strcmp(argv[i],"--save-session")&&i+1<argc)session_save_path=argv[++i];
  else if(!strcmp(argv[i],"--export-save")&&i+1<argc)export_save=argv[++i];
  else if(!strcmp(argv[i],"--load-state")&&i+1<argc)checkpoint_in=argv[++i];
  else if(!strcmp(argv[i],"--save-state")&&i+1<argc)checkpoint_out=argv[++i];
  else if(!strcmp(argv[i],"--snapshot")&&i+1<argc)snapshot=argv[++i];
  else if(!strcmp(argv[i],"--snapshot-frame")&&i+1<argc)snapshot_frame=(unsigned)strtoul(argv[++i],NULL,10);
  else if(!strcmp(argv[i],"--qa-record")&&i+1<argc)qa_record=argv[++i];
  else if(!strcmp(argv[i],"--qa-stage")&&i+1<argc)qa_stage_path=argv[++i];
  else if(!strcmp(argv[i],"--qa-start")&&i+1<argc)qa_start=(unsigned)strtoul(argv[++i],NULL,10);
  else if(!strcmp(argv[i],"--qa-every")&&i+1<argc)qa_every=(unsigned)strtoul(argv[++i],NULL,10);
  else if(!strcmp(argv[i],"--qa-count")&&i+1<argc)qa_count=(unsigned)strtoul(argv[++i],NULL,10);
  else if(!strcmp(argv[i],"--classic-ui"))native_ui_only=1;
  else if(!strcmp(argv[i],"--diagnose-oam"))diagnose_oam=1;
  else if(!strcmp(argv[i],"--probe-audio"))probe_audio=1;
  else if(!strcmp(argv[i],"--fullscreen"))start_fullscreen=1;
  else {fprintf(stderr,"Usage: SmeraldoHD_World [--rom personal.gba] [--save readonly_seed.sav | --save-session private_slot.sav] [--load-state private.rawstate] [--save-state private.rawstate] [--frames N] [--script replay.txt] [--snapshot PREFIX --snapshot-frame N] [--probe-audio]\n");return 2;}
 }
 if((qa_stage_path && (!qa_record || !strcmp(qa_stage_path,qa_record))) ||
    (qa_record && (!qa_start||!qa_every||qa_every>4u||!qa_count||qa_count>180u||
    !max_frames||(uint64_t)qa_start+(uint64_t)(qa_count-1u)*qa_every>max_frames))){
  fputs("Invalid QA capture window; specify frames, start, count (max 180) and step (1..4)\n",stderr);
  return 2;
 }
 if(session_save_path && (save_path || export_save || checkpoint_in || !rom_path ||
   (rom_path && !strcmp(session_save_path,rom_path)))){
  fputs("A persistent save requires its own path, a ROM, and no research seed/checkpoint/export\n",stderr);
  return 2;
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
 /* ROM stage only: source ownership, before the live GBA center/sprites/UI. */
 uint8_t*rom_sources=malloc(EW*EH);
 uint8_t*live_vram=malloc(SM_BG_LIVE_TILES_BYTES),
        *live_vram_previous=malloc(SM_BG_LIVE_TILES_BYTES);
 uint16_t live_pal[SM_BG_LIVE_PAL_COLORS]={0};
 uint16_t live_pal_previous[SM_BG_LIVE_PAL_COLORS]={0};
 color_t*live=calloc(W*H,sizeof(*live));
 EmeraldWorld*world=malloc(sizeof(*world));
 if(!rom||!frame||!background||!scratch||!bg1||!live_bg_overlay||!rom_sources||
    !live_vram||!live_vram_previous||!live||!world){
  fputs("Out of memory\n",stderr);return 3;
 }
 FILE*input=rom_path?fopen(rom_path,"rb"):stdin;
 if(!input){fputs("Cannot open private ROM\n",stderr);return 3;}
 int ok=fread(rom,1,ROM_SIZE,input)==ROM_SIZE && fgetc(input)==EOF;
 if(rom_path)fclose(input);
 if(!ok || !sm_bpei_rom_verified(rom,ROM_SIZE)){
  fputs("Refused non-authenticated Italian BPEI ROM (exact SHA-1 required)\n",stderr);return 3;
 }
 int world_status=emerald_world_init(rom,ROM_SIZE,world);
 if(world_status){
  fprintf(stderr,"ROM world index rejected (%d)\n",world_status);return 3;
 }
 struct mCore*core=mCoreCreate(mPLATFORM_GBA);
 if(!core||!core->init(core))return 3;
 /* Stock mGBA's SDL frontend sets volume=0x100 before loading config.
  * Without this default our standalone viewer produced only silent samples.
  * A user's explicit mGBA mute/volume setting still takes precedence. */
 mCoreInitConfig(core,"smeraldo-hd-world");
 mCoreConfigSetDefaultIntValue(&core->config,"volume",0x100);
 mCoreLoadConfig(core);
 core->setVideoBuffer(core,live,W);
 struct VFile*vf=VFileFromConstMemory(rom,ROM_SIZE);
 if(!vf||!core->loadROM(core,vf)){fputs("mGBA ROM load error\n",stderr);return 3;}
 /* The research seed is NEVER a writable session. Explicit game sessions
  * use mGBA's own persistent save mapping and an exclusive per-slot lock.
  * Different HD instances cannot write the same .sav concurrently. */
#ifdef _WIN32
 HANDLE game_save_lock=INVALID_HANDLE_VALUE;
#endif
 if(session_save_path){
  size_t slen=strlen(session_save_path);
  if(slen<5u || strcmp(session_save_path+slen-4u,".sav")!=0 || slen>2040u){
   fputs("Persistent slot must be a separate .sav path\n",stderr);return 3;
  }
#ifdef _WIN32
  char lock_path[2048];
  if(snprintf(lock_path,sizeof(lock_path),"%s.lock",session_save_path)<0 ||
     strlen(session_save_path)+5u>=sizeof(lock_path)){
   fputs("Save lock path too long\n",stderr);return 3;
  }
  game_save_lock=CreateFileA(lock_path,GENERIC_READ|GENERIC_WRITE,0,NULL,
                             OPEN_ALWAYS,FILE_ATTRIBUTE_NORMAL,NULL);
  if(game_save_lock==INVALID_HANDLE_VALUE){
   fputs("Persistent save slot already in use or inaccessible\n",stderr);return 3;
  }
#endif
  FILE *existing=fopen(session_save_path,"rb");
  if(existing){
   int readable=fseek(existing,0,SEEK_END)==0;
   long bytes=readable?ftell(existing):-1;
   fclose(existing);
   /* Original mGBA saves BPEI Flash128 plus a 16-byte RTC buffer
    * after the first real in-game save (GBASavedataRTCWrite). It reloads
    * this suffix unchanged in GBASavedataRTCRead. Never truncate it. */
   if(bytes!=0 && bytes!=128L*1024L && bytes!=128L*1024L+16L){
    fputs("Refused unexpected persistent save size (Flash128 or Flash128+RTC expected)\n",stderr);
    return 3;
   }
  }else if(errno!=ENOENT){
   fputs("Persistent save slot cannot be read\n",stderr);return 3;
  }
  if(!mCoreLoadSaveFile(core,session_save_path,false)){
   fputs("mGBA persistent Flash128 slot setup failed\n",stderr);return 3;
  }
  fprintf(stderr,"HD_SAVE_SESSION persistent_original_mgba_api=1\n");
 }
 /* Read-only research seed: in-memory mGBA VFile, no disk writeback. */
 if(save_path){
  FILE*sf=fopen(save_path,"rb");
  if(!sf){perror("private save");return 3;}
  /* The original mGBA writes an optional 16-byte RTC suffix to Flash128.
   * Retain it for the original RTC loader; do not strip or invent bytes. */
  const size_t cap=128u*1024u+16u;
  uint8_t *data=malloc(cap);
  if(!data){fclose(sf);return 3;}
  size_t got=fread(data,1,cap,sf);
  int exact=(got==128u*1024u||got==cap) && fgetc(sf)==EOF && !ferror(sf);
  fclose(sf);
  if(!exact){memset(data,0,cap);free(data);
   fputs("Expected Flash128 save or Flash128+16-byte mGBA RTC\n",stderr);return 3;
  }
  struct VFile*in_memory=VFileMemChunk(data,got);
  memset(data,0,cap);free(data);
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
 SDL_SetHint(SDL_HINT_WINDOWS_DPI_AWARENESS,"permonitorv2");
 if(SDL_Init(SDL_INIT_VIDEO|SDL_INIT_EVENTS)!=0){
  fprintf(stderr,"SDL init failed: %s\n",SDL_GetError());return 3;
 }
 char window_title[96];
 snprintf(window_title,sizeof(window_title),"Emerald HD %dx%d",EW,EH);
 SDL_Window*win=SDL_CreateWindow(window_title,
                  SDL_WINDOWPOS_CENTERED,SDL_WINDOWPOS_CENTERED,EW,EH,
                  SDL_WINDOW_RESIZABLE|SDL_WINDOW_ALLOW_HIGHDPI|
                  (start_fullscreen?SDL_WINDOW_FULLSCREEN_DESKTOP:0));
 if(!win)return 3;
 SDL_Renderer*rend=SDL_CreateRenderer(win,-1,SDL_RENDERER_ACCELERATED);
 if(!rend)rend=SDL_CreateRenderer(win,-1,SDL_RENDERER_SOFTWARE);
 if(!rend)return 3;
 SDL_RenderSetLogicalSize(rend,EW,EH);
 SDL_RenderSetIntegerScale(rend,SDL_FALSE);
 int output_width=0,output_height=0;
 SDL_GetRendererOutputSize(rend,&output_width,&output_height);
 float display_scale_x=0.0f,display_scale_y=0.0f;
 SDL_RenderGetScale(rend,&display_scale_x,&display_scale_y);
 fprintf(stderr,"HD_DISPLAY output=%dx%d scale_x=%.6g scale_y=%.6g integer_scale=0 nearest=1\n",
         output_width,output_height,(double)display_scale_x,(double)display_scale_y);
 SDL_Texture*tex=SDL_CreateTexture(rend,SDL_PIXELFORMAT_RGBA32,
                                  SDL_TEXTUREACCESS_STREAMING,EW,EH);
 if(!tex)return 3;
 int throttle=strcmp(SDL_GetCurrentVideoDriver(),"dummy")!=0;
 SmHostAV *host_av=sm_host_av_start(core,throttle,probe_audio);
 if(qa_record && sm_qa_capture_open(&qa_capture,qa_record,qa_start,qa_every,
                                     qa_count,EW,EH)!=0){
  fputs("Refused QA capture path or invalid capture window\n",stderr);return 3;
 }
 uint8_t *qa_stage_frame=NULL;
 if(qa_stage_path){
  qa_stage_frame=malloc((size_t)EW*EH*4u);
  if(!qa_stage_frame || sm_qa_capture_open(&qa_stage,qa_stage_path,
      qa_start,qa_every,qa_count,EW,EH)!=0){
   fputs("Refused private terrain stage capture\n",stderr);return 3;
  }
 }
 SmHdRuntimeView view;
 sm_hd_runtime_init(&view);
 SmScenePresentation scene;
 sm_scene_init(&scene);
 unsigned scene_frame_counts[3]={0};
 int cache_x=INT_MIN,cache_y=INT_MIN,cache_map=-1,render_extended=1;
 int bg1_registered=0,live_bg_visible=0,live_prev_valid=0;
 const int enable_live_bg=getenv("SM_LIVE_BG")&&strcmp(getenv("SM_LIVE_BG"),"1")==0;
 int running=1,fullscreen=start_fullscreen,runtime_failure=0;
 fprintf(stderr,"HD_LOGICAL_VIEWPORT width=%d height=%d scene_scale=%d fullscreen=%d\n",
         EW,EH,SM_HD_SCENE_SCALE,fullscreen);
 int hd_dialogue_enabled=!native_ui_only;
 unsigned frame_no=0,held=0,script_keys=0;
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
  /* A single owner checks SaveBlock1/map identity and verifies the camera
   * against real mGBA RGB. A prior map cannot remain visible merely
   * because its next 30-frame scan is pending. */
  int allowed=!autosurvey.enabled || sm_auto_target_live(&autosurvey,core);
  int view_error=sm_hd_runtime_tick(&view,core,rom,ROM_SIZE,world,
          (const uint8_t*)live,frame_no,allowed,
          snapshot_frame && snapshot_frame==frame_no);
  if(view_error){
   fprintf(stderr,"HD_RUNTIME_REGISTRATION_ERROR frame=%u rc=%d\n",
           frame_no,view_error);
   view.registered=0;runtime_failure=1;running=0;
  }
  const SmBpeiSceneWitness original_scene=sm_bpei_scene_witness(core);
  const int camera_world=sm_hd_runtime_visible(&view,render_extended);
  int field_player=0;
  if(view.map_index>=0){
   const EmeraldWorldMap*current=&world->maps[view.map_index];
   field_player=sm_npc_live_base(core,current->group,current->number);
  }
  unsigned previous_scene=scene.mode;
  unsigned presentation=sm_scene_select(&scene,(const uint8_t*)live,
          camera_world,view.map_index,render_extended,field_player,
          original_scene.overworld,original_scene.battle);
  /* Presentation is the only owner of which output goes to the screen.
   * A valid camera alone is insufficient in battle/cinematic callbacks. */
  int use_world=camera_world && presentation==SM_SCENE_WORLD;
  if(presentation!=previous_scene)
   fprintf(stderr,"HD_PRESENTATION_CHANGE frame=%u from=%u to=%u map=%d\n",
           frame_no,previous_scene,presentation,view.map_index);
  if(use_world!=view.last_visible){
   fprintf(stderr,"HD_VIEW_STATE frame=%u enabled=%d map_index=%d registered=%d terrain_key=%d score=%d\n",
           frame_no,use_world,view.map_index,view.registered,render_extended,view.score);
   view.last_visible=use_world;
  }
  int cx=0,cy=0;
  sm_hd_runtime_camera(&view,&cx,&cy);
  if(use_world){
   /* cx/cy come from authenticated view; no duplicate formula. */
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
   if(cx!=cache_x||cy!=cache_y||view.map_index!=cache_map||live_changed){
    const EmeraldWorldMap*m=&world->maps[view.map_index];
    /* Stock fieldmap behavior: draw only the active border and its direct
     * connection strips. Peripheral layouts use the reciprocal local ROM chart. */
    if(emerald_world_draw_hd_layers(rom,ROM_SIZE,world,m->group,m->number,
          cx,cy,EW,EH,background,bg1,rom_sources,scratch)){
     fprintf(stderr,"world-active-map-render-failed: frame=%u\n",frame_no);
     view.registered=0;use_world=0;
     presentation=SM_SCENE_NATIVE;
     scene.mode=SM_SCENE_NATIVE;
    }else{
     /* One authenticated geographic source for both terrain and BG1.
      * A transparent BG1 pixel is still owned by its selected map. */
     bg1_registered=1;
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
     cache_x=cx;cache_y=cy;cache_map=view.map_index;
    }
   }
  }
  if(use_world)memcpy(frame,background,EW*EH*4);
  else if(presentation==SM_SCENE_FULL){
   /* Original 240x160 frame, exact integer replication. No artwork. */
   if(sm_scene_render_original_full(frame,(const uint8_t*)live)!=0){
    fputs("HD_FIXED_SCENE_COPY_FAILED\n",stderr);runtime_failure=1;running=0;
   }
  }else{
   memset(frame,0,EW*EH*4);
   for(size_t i=0;i<(size_t)EW*EH;i++)frame[4*i+3]=255;
  }
  /* Draw ROM-authentic pixels for actual game-state objects beyond the
   * 240x160 hardware frame. Authenticated fixed-pose witnesses may survive
   * vanilla viewport culling; unobserved actors remain unknown. */
  unsigned extra_npc_pixels=0;
  int extra_npcs=0;
  if(use_world){
   const EmeraldWorldMap*m=&world->maps[view.map_index];
   hd_npc_state.trace=(snapshot && frame_no==snapshot_frame && getenv("SM_NPC_TRACE")!=NULL);
   extra_npcs=sm_hd_draw_live_npcs(core,rom,ROM_SIZE,m,
       view.origin_x+W/2-view.reference_bias_x,view.origin_y+H/2-view.reference_bias_y,
       frame,bg1_registered?bg1:NULL,EW,EH,&hd_npc_state,&extra_npc_pixels);
  }else sm_npc_cache_clear(&hd_npc_state);
  /* Only relocate PROVEN original lower dialogs (standard teal or the
   * verified mint-rimmed notification). Without reliable camera registration
   * preserve native pixels, including text and characters. Background
   * under a relocated window comes from genuine ROM map pixels. */
  int dialogue_first_row=(hd_dialogue_enabled&&use_world)?
      sm_dialogue_native_top((const uint8_t*)live):-1;
  int lift_dialogue=dialogue_first_row>=0;
  if(presentation!=SM_SCENE_FULL)
  for(unsigned y=0;y<H;y++)for(unsigned x=0;x<W;x++){
   if(lift_dialogue&&(int)y>=dialogue_first_row)continue;
   const uint8_t*src=(const uint8_t*)&live[y*W+x];
   uint8_t*dst=frame+(((size_t)(y+(EH-H)/2)*EW)+(x+(EW-W)/2))*4;
   memcpy(dst,src,3);dst[3]=255;
  }
  if(lift_dialogue)
   sm_copy_dialogue_to_bottom_from(frame,(const uint8_t*)live,dialogue_first_row);
  if(presentation<3u)scene_frame_counts[presentation]++;
  /* Read-only terrain-stage evidence, prior to NPC, center and UI overlay.
   * RGB is the actual rendered ROM/live terrain; alpha is its source class
   * (0 unknown, 1 active layout, 2 backup border, 3 direct connection).
   * This optional QA stream is not part of the visible frame or save. */
  if(qa_stage_frame && sm_qa_capture_due(&qa_stage,frame_no)){
   if(use_world){
    memcpy(qa_stage_frame,background,(size_t)EW*EH*4u);
    for(size_t i=0;i<(size_t)EW*EH;i++)
     qa_stage_frame[4u*i+3u]=rom_sources[i];
   }else memset(qa_stage_frame,0,(size_t)EW*EH*4u);
   if(sm_qa_capture_frame(&qa_stage,frame_no,qa_stage_frame)!=0){
    fputs("QA terrain stage capture failed\n",stderr);running=0;
   }
  }
  /* Exact post-compositor frame recorded before SDL presentation/encoding. */
  if(qa_record && sm_qa_capture_frame(&qa_capture,frame_no,frame)!=0){
   fputs("QA capture frame write failed\n",stderr);running=0;
  }
  if(qa_record && frame_no>=qa_start && (frame_no-qa_start)%qa_every==0u &&
     frame_no<qa_start+qa_count*qa_every){
   const EmeraldWorldMap*qm=view.map_index>=0?&world->maps[view.map_index]:NULL;
   fprintf(stderr,"QA_HD_STAGE frame=%u map=%d group=%d number=%d cx=%d cy=%d world=%d npcs=%d npc_pixels=%u npc_cached=%u npc_cached_pixels=%u\n",
     frame_no,view.map_index,qm?(int)qm->group:-1,qm?(int)qm->number:-1,
     cx,cy,use_world,extra_npcs,extra_npc_pixels,
     hd_npc_state.last_cached_npcs,hd_npc_state.last_cached_pixels);
   fprintf(stderr,"QA_HD_FRAME frame=%u map=%d registered=%d extended=%d score=%d ui_top=%d presentation=%u field_player=%d callback2=0x%08x battle=%u field_cb=%u valid_cb=%u\n",
           frame_no,view.map_index,view.registered,use_world,view.score,
           dialogue_first_row,presentation,field_player,
           original_scene.callback2,original_scene.battle,
           original_scene.overworld,original_scene.valid);
  }
  SDL_UpdateTexture(tex,NULL,frame,EW*4);
  SDL_RenderClear(rend);SDL_RenderCopy(rend,tex,NULL,NULL);
  SDL_RenderPresent(rend);
  if(snapshot&&frame_no==snapshot_frame){
   unsigned bg1_opaque=0;
   if(bg1_registered)for(size_t i=0;i<(size_t)EW*EH;i++)
    bg1_opaque+=(unsigned)(bg1[4u*i+3u]!=0u);
   fprintf(stderr,"HD_BG1_MASK valid=%d opaque_pixels=%u\n",bg1_registered,bg1_opaque);
   fprintf(stderr,"HD_LIVE_BG enabled=%d active=%d\n",enable_live_bg,live_bg_visible);
   if(use_world){
    size_t sources[4]={0};
    for(size_t pixel=0;pixel<(size_t)EW*EH;pixel++){
     unsigned kind=rom_sources[pixel];
     if(kind<4u)sources[kind]++;
    }
    /* ROM geography only; center, NPCs and UI overlay afterwards. */
    fprintf(stderr,"HD_ROM_STAGE_PROVENANCE unknown=%zu active=%zu border=%zu connected=%zu\n",
            sources[0],sources[1],sources[2],sources[3]);
   }
   int save_group=0,save_number=0,save_x=0,save_y=0;
   if(sm_auto_pos(core,&save_group,&save_number,&save_x,&save_y))
    fprintf(stderr,"HD_SAVE_WITNESS frame=%u save_map=%d:%d save_pos=%d,%d authenticated_pointer=1\n",
            frame_no,save_group,save_number,save_x,save_y);
   if(view.map_index>=0){
    const EmeraldWorldMap*map=&world->maps[view.map_index];
    if(view.reference&&view.reference_width&&view.reference_height&&drawable_type(map->map_type)){
     int tx=0,ty=0,ts=0;
     int ok=sm_hd_runtime_save_camera(core,map->group,map->number,
                   view.reference,(int)view.reference_width,(int)view.reference_height,(const uint8_t*)live,
                   view.reference_bias_x,view.reference_bias_y,&tx,&ty,&ts);
     fprintf(stderr,"HD_SAVE_CAMERA_DIAG frame=%u map=%u:%u valid=%d score=%d proposed_cam=%d,%d original_cam=%d,%d\n",
             frame_no,map->group,map->number,ok,ts,
             tx+W/2-view.reference_bias_x,ty+H/2-view.reference_bias_y,
             view.origin_x+W/2-view.reference_bias_x,view.origin_y+H/2-view.reference_bias_y);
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
       frame_no,map->group,map->number,view.registered,
       view.origin_x+W/2-view.reference_bias_x,view.origin_y+H/2-view.reference_bias_y,
       (int16_t)core->busRead16(core,object+0x10u),
       (int16_t)core->busRead16(core,object+0x12u),
       sx,sy,sprite_id);
    }
   }
   if(saved_frame(snapshot,frame_no,frame))fputs("Snapshot error\n",stderr);
   fprintf(stderr,"world-snapshot:%u map=%d extended=%d registered=%d ui_relocated=%d npcs_extra=%d npc_pixels=%u npc_cached=%u npc_cached_pixels=%u\n",
           frame_no,view.map_index,use_world,view.registered,lift_dialogue,
           extra_npcs,extra_npc_pixels,hd_npc_state.last_cached_npcs,
           hd_npc_state.last_cached_pixels);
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
  sm_host_av_frame(host_av);
 }
 int qa_capture_failed=sm_qa_capture_close(&qa_capture)!=0;
 if(sm_qa_capture_close(&qa_stage)!=0)qa_capture_failed=1;
 free(qa_stage_frame);
 if(autosurvey.enabled){
   if(!autosurvey.done)sm_auto_finish(&autosurvey,"frame_limit",frame_no,-1,-1);
   sm_auto_close(&autosurvey);
 }
 if(zone_survey.enabled){
   if(!zone_survey.done)zone_finish(&zone_survey,"frame_limit",frame_no,-1,-1);
   zone_close(&zone_survey);
 }
 fprintf(stderr,"world-runtime-finished frames=%u active_map_index=%d matched=%u transitions=%u\n",
         frame_no,view.map_index,view.matched_frames,view.transitions);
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
 sm_host_av_stop(host_av);
 SDL_DestroyTexture(tex);SDL_DestroyRenderer(rend);SDL_DestroyWindow(win);SDL_Quit();
 mCoreConfigDeinit(&core->config);core->deinit(core);
#ifdef _WIN32
 if(game_save_lock!=INVALID_HANDLE_VALUE)CloseHandle(game_save_lock);
#endif
 memset(rom,0,ROM_SIZE);free(rom);
 free(frame);free(background);free(scratch);free(bg1);free(live_bg_overlay);free(rom_sources);
 free(live_vram);free(live_vram_previous);free(live);sm_hd_runtime_destroy(&view);free(world);free(events);
 return runtime_failure?4:(qa_capture_failed?3:0);
}
