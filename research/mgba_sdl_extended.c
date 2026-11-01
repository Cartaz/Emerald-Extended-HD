/* SPDX-License-Identifier: MPL-2.0
 * Smeraldo HD — first interactive SDL2 960x640 prototype.
 * The GBA hardware/core still renders its exact original 240x160 pixels.
 * Peripheral scenery comes from ROM metatiles with live camera registration.
 * Scope for now: Littleroot Town + north Route 101; no off-screen sprites.
 *
 * Run only with the game owner's 16 MiB BPEI ROM supplied through stdin.
 * Never publish game assets or raw savestates.
 */
#define SMERALDO_NO_HEADLESS_MAIN 1
#include "mgba_live_extended.c"
#include <SDL.h>
#include "active_map_probe.h"

static unsigned sdl_key(int key) {
 switch(key) {
  case SDLK_z: return 1;                /* A */
  case SDLK_x: return 2;                /* B */
  case SDLK_BACKSPACE: return 4;        /* Select */
  case SDLK_RETURN: return 8;           /* Start */
  case SDLK_RIGHT: return 16;
  case SDLK_LEFT: return 32;
  case SDLK_UP: return 64;
  case SDLK_DOWN: return 128;
  default: return 0;
 }
}

int main(int argc,char **argv) {
 unsigned max_frames=0,sample_frame=0;
 const char*script=NULL,*snapshot=NULL,*rom_path=NULL;
 for(int i=1;i<argc;i++) {
  if(!strcmp(argv[i],"--rom")&&i+1<argc)rom_path=argv[++i];
  else if(!strcmp(argv[i],"--frames")&&i+1<argc)max_frames=(unsigned)strtoul(argv[++i],NULL,10);
  else if(!strcmp(argv[i],"--script")&&i+1<argc)script=argv[++i];
  else if(!strcmp(argv[i],"--snapshot")&&i+1<argc)snapshot=argv[++i];
  else if(!strcmp(argv[i],"--snapshot-frame")&&i+1<argc)sample_frame=(unsigned)strtoul(argv[++i],NULL,10);
  else {fputs("Usage: emerald_hd_sdl [--rom local.gba] [--frames N] [--script INPUT.txt] [--snapshot PREFIX] [--snapshot-frame N]\n",stderr);return 2;}
 }
 struct Event*events=calloc(8192,sizeof(*events));
 size_t count=0, next=0;
 if(script){
  FILE*f=fopen(script,"r");if(!f){perror("script");return 2;}
  while(count<8192 && fscanf(f,"%u %u",&events[count].frame,&events[count].mask)==2)count++;
  fclose(f);qsort(events,count,sizeof(*events),cmp_event);
 }
 uint8_t*rom=malloc(ROM_SIZE);
 color_t*live=calloc(W*H,sizeof(*live));
 uint8_t*reference=malloc(320*320*4);
 uint8_t*frame=malloc(EW*EH*4);
 uint8_t*background=malloc(EW*EH*4);
 uint8_t*scratch=malloc(EW*EH*4);
 if(!rom||!live||!reference||!frame||!background||!scratch) return 2;
 FILE*input=rom_path?fopen(rom_path,"rb"):stdin;
 if(!input){fprintf(stderr,"Cannot open private ROM file\n");return 2;}
 int rom_read_ok=fread(rom,1,ROM_SIZE,input)==ROM_SIZE && fgetc(input)==EOF;
 if(rom_path)fclose(input);
 if(!rom_read_ok || memcmp(rom+0xac,"BPEI",4)){
  fputs("Expected one locally supplied 16 MiB BPEI ROM\n",stderr);
  return 2;
 }
 size_t littleroot=0,route101=0;
 if(emerald_map_layout_for_group(rom,ROM_SIZE,0x4832bc,0,9,&littleroot) ||
    emerald_map_layout_for_group(rom,ROM_SIZE,0x4832bc,0,16,&route101) ||
    emerald_map_render(rom,ROM_SIZE,littleroot,160,160,reference,320*4,320,320))return 2;
 struct mCore*core=mCoreCreate(mPLATFORM_GBA);
 if(!core||!core->init(core))return 2;
 mCoreInitConfig(core,"emerald-hd-sdl");mCoreLoadConfig(core);
 core->setVideoBuffer(core,live,W);
 struct VFile*vf=VFileFromConstMemory(rom,ROM_SIZE);
 if(!vf||!core->loadROM(core,vf))return 2;
 core->reset(core);
 SDL_SetHint(SDL_HINT_RENDER_SCALE_QUALITY,"0");
 if(SDL_Init(SDL_INIT_VIDEO|SDL_INIT_EVENTS)!=0){fputs("SDL initialization failed\n",stderr);return 3;}
 SDL_Window*window=SDL_CreateWindow("Pokemon Smeraldo Extended HD - experimental",
                  SDL_WINDOWPOS_CENTERED,SDL_WINDOWPOS_CENTERED,
                  EW,EH,SDL_WINDOW_RESIZABLE|SDL_WINDOW_ALLOW_HIGHDPI);
 if(!window){fputs("SDL window unavailable\n",stderr);return 3;}
 SDL_Renderer*renderer=SDL_CreateRenderer(window,-1,SDL_RENDERER_ACCELERATED);
 if(!renderer)renderer=SDL_CreateRenderer(window,-1,SDL_RENDERER_SOFTWARE);
 if(!renderer){fputs("SDL renderer unavailable\n",stderr);return 3;}
 SDL_RenderSetLogicalSize(renderer,EW,EH);
 SDL_RenderSetIntegerScale(renderer,SDL_TRUE);
 SDL_Texture*texture=SDL_CreateTexture(renderer,SDL_PIXELFORMAT_RGBA32,
                         SDL_TEXTUREACCESS_STREAMING,EW,EH);
 if(!texture){fputs("SDL texture unavailable\n",stderr);return 3;}
 const char*driver=SDL_GetCurrentVideoDriver();
 int throttle=!driver||strcmp(driver,"dummy")!=0;
 unsigned frame_no=0,buttons=0,script_buttons=0,matched=0;
 int origin_x=0,origin_y=0,score=0,tracked=0;
 int cache_x=INT_MIN,cache_y=INT_MIN;
 int show_960=1, running=1, fullscreen=0;
 unsigned map_group=UINT_MAX,map_number=UINT_MAX;
 int map_identity_known=0;
 while(running && (!max_frames || frame_no<max_frames)){
  SDL_Event event;
  while(SDL_PollEvent(&event)){
   if(event.type==SDL_QUIT){running=0;break;}
   if(event.type==SDL_KEYDOWN && !event.key.repeat){
    if(event.key.keysym.sym==SDLK_ESCAPE){running=0;break;}
    if(event.key.keysym.sym==SDLK_F1){show_960=!show_960;continue;}
    if(event.key.keysym.sym==SDLK_F11){
     fullscreen=!fullscreen;
     if(SDL_SetWindowFullscreen(window,fullscreen?SDL_WINDOW_FULLSCREEN_DESKTOP:0)!=0)
      fprintf(stderr,"SDL fullscreen toggle failed: %s\n",SDL_GetError());
     continue;
    }
    buttons |= sdl_key(event.key.keysym.sym);
   }
   if(event.type==SDL_KEYUP)buttons &= ~sdl_key(event.key.keysym.sym);
  }
  if(!running)break;
  frame_no++;
  while(next<count && events[next].frame<=frame_no){script_buttons=events[next].mask;next++;}
  core->setKeys(core,buttons|script_buttons);
  core->runFrame(core);
  /* Refresh map identity frequently enough to reject stale outdoor
   * backgrounds when a warp moves to an indoor or another map. */
  if(frame_no%30==0 || (sample_frame && frame_no==sample_frame)){
   struct SmeraldoMapIdentity id={0};
   if(sm_detect_map(core,rom,ROM_SIZE,&id)){
    if(!map_identity_known || id.group!=map_group || id.number!=map_number){
     fprintf(stderr,"active-map-transition: frame=%u group=%u map=%u matched_bytes=%u\n",
             frame_no,id.group,id.number,id.matched_bytes);
     map_group=id.group;map_number=id.number;map_identity_known=1;
     tracked=0;cache_x=INT_MIN;cache_y=INT_MIN;
    }
   }
  }
  if((!map_identity_known || (map_group==0 && map_number==9)) &&
     (tracked || frame_no%6==0 || (sample_frame && frame_no==sample_frame))){
   int found=locate(reference,320,320,(const uint8_t*)live,
                    &origin_x,&origin_y,&score,tracked);
   if(!found&&tracked)found=locate(reference,320,320,(const uint8_t*)live,
                                   &origin_x,&origin_y,&score,0);
   if(found) {
    tracked=1;
    if(!matched)fprintf(stderr,"SDL overworld camera registered at frame %u\n",frame_no);
    matched++;
   } else tracked=0;
  }
  if(show_960&&tracked && (!map_identity_known || (map_group==0 && map_number==9))){
   int cx=origin_x+W/2,cy=origin_y+H/2;
   if(cx!=cache_x||cy!=cache_y){
    memset(background,0,EW*EH*4);
    for(unsigned i=0;i<EW*EH;i++)background[4*i+3]=255;
    if(paint_map(rom,ROM_SIZE,route101,0,-320,cx,cy,background,scratch)||
       paint_map(rom,ROM_SIZE,littleroot,0,0,cx,cy,background,scratch)){
       fputs("Rendering error\n",stderr);break;
    }
    cache_x=cx;cache_y=cy;
   }
   memcpy(frame,background,EW*EH*4);
  }else{
   memset(frame,0,EW*EH*4);
   for(unsigned i=0;i<EW*EH;i++)frame[4*i+3]=255;
  }
  for(unsigned y=0;y<H;y++)for(unsigned x=0;x<W;x++){
   const uint8_t*src=(const uint8_t*)&live[y*W+x];
   uint8_t*dst=frame+(((size_t)(y+(EH-H)/2)*EW)+(x+(EW-W)/2))*4;
   memcpy(dst,src,3);dst[3]=255;
  }
  SDL_UpdateTexture(texture,NULL,frame,EW*4);
  SDL_RenderClear(renderer);
  SDL_RenderCopy(renderer,texture,NULL,NULL);
  SDL_RenderPresent(renderer);
  if(snapshot && frame_no==sample_frame){
   if(saved_frame(snapshot,frame_no,frame)!=0)fputs("Snapshot failed\n",stderr);
   else fprintf(stderr,"SDL screenshot captured frame=%u camera=(%d,%d)\n",
                frame_no,origin_x+W/2,origin_y+H/2);
  }
  if(throttle)SDL_Delay(16);
 }
 fprintf(stderr,"SDL live viewport frames=%u camera_matches=%u active=%d\n",
         frame_no,matched,tracked);
 SDL_DestroyTexture(texture);SDL_DestroyRenderer(renderer);
 SDL_DestroyWindow(window);SDL_Quit();
 mCoreConfigDeinit(&core->config);core->deinit(core);
 memset(rom,0,ROM_SIZE);free(rom);
 free(live);free(reference);free(background);free(frame);free(scratch);free(events);
 return 0;
}
