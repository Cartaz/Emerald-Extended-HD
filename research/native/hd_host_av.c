/* SPDX-License-Identifier: MPL-2.0 */
#include "hd_host_av.h"
#include <SDL.h>
#include <mgba/core/blip_buf.h>
#include <inttypes.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

enum { SM_AUDIO_FRAMES_PER_BATCH = 1024 };
struct SmHostAV {
 struct mCore *core;
 SDL_AudioDeviceID device;
 SDL_AudioSpec audio_format;
 uint64_t samples, nonzero_samples, dropped_samples;
 uint64_t next_deadline;
 uint64_t first_frame_tick,last_frame_tick,rendered_frames;
 double tick_period;
 int realtime;
};

/* The stock mGBA SDL frontend uses the SAME two blip channels and their
 * original resampler (sdl-audio.c). We consume them on the emulation thread
 * rather than adding a second callback thread with shared-core locking.
 * SDL_QueueAudio makes a copy; it must never retain pointers into mGBA. */
static void sm_audio_drain(SmHostAV *host) {
 if(!host->device) return;
 blip_t *left=host->core->getAudioChannel(host->core,0);
 blip_t *right=host->core->getAudioChannel(host->core,1);
 if(!left||!right)return;
 int16_t pcm[SM_AUDIO_FRAMES_PER_BATCH*2];
 int available=blip_samples_avail(left);
 while(available>0){
  int count=available>SM_AUDIO_FRAMES_PER_BATCH?SM_AUDIO_FRAMES_PER_BATCH:available;
  int produced=blip_read_samples(left,pcm,count,1);
  int other=blip_read_samples(right,pcm+1,produced,1);
  if(produced<=0||other!=produced) {
   fprintf(stderr,"HD_AUDIO_CHANNEL_MISMATCH left=%d right=%d\n",produced,other);
   return;
  }
  for(int i=0;i<produced;i++)
   host->nonzero_samples+=(unsigned)(pcm[i*2]!=0||pcm[i*2+1]!=0);
  host->samples+=(unsigned)produced;
  Uint32 bytes=(Uint32)(produced*2*sizeof(int16_t));
  Uint32 max_queued=(Uint32)host->audio_format.freq*4u/4u;
  if(SDL_GetQueuedAudioSize(host->device)>max_queued){
   host->dropped_samples+=SDL_GetQueuedAudioSize(host->device)/4u;
   SDL_ClearQueuedAudio(host->device);
  }
  if(SDL_QueueAudio(host->device,pcm,bytes)!=0){
   fprintf(stderr,"HD_AUDIO_QUEUE_ERROR %s\n",SDL_GetError());
   SDL_CloseAudioDevice(host->device);
   host->device=0;
   return;
  }
  available=blip_samples_avail(left);
 }
}

SmHostAV *sm_host_av_start(struct mCore *core,int realtime,int probe_audio) {
 if(!core)return NULL;
 SmHostAV *host=calloc(1,sizeof(*host));
 if(!host)return NULL;
 host->core=core;
 host->realtime=realtime;
 if(realtime){
  uint64_t freq=SDL_GetPerformanceFrequency();
  /* Original GBA frame: 280896 ARM cycles at 16777216 cycles/second,
   * not a guessed fixed 16-ms delay (which runs ~4.6% too fast). */
  host->tick_period=(double)freq*280896.0/16777216.0;
 }
 if(!realtime && !probe_audio)return host;
 if(SDL_InitSubSystem(SDL_INIT_AUDIO)!=0){
  fprintf(stderr,"HD_AUDIO_UNAVAILABLE sdl=%s\n",SDL_GetError());
  return host;
 }
 SDL_AudioSpec desired={0}, obtained={0};
 desired.freq=44100;
 desired.format=AUDIO_S16SYS;
 desired.channels=2;
 desired.samples=1024;
 desired.callback=NULL;
 host->device=SDL_OpenAudioDevice(NULL,0,&desired,&obtained,
                                   SDL_AUDIO_ALLOW_FREQUENCY_CHANGE);
 if(!host->device||obtained.format!=AUDIO_S16SYS||obtained.channels!=2){
  fprintf(stderr,"HD_AUDIO_UNAVAILABLE device=%s\n",SDL_GetError());
  if(host->device)SDL_CloseAudioDevice(host->device);
  host->device=0;
  return host;
 }
 host->audio_format=obtained;
 blip_t *left=core->getAudioChannel(core,0);
 blip_t *right=core->getAudioChannel(core,1);
 if(!left||!right||!core->frequency||core->frequency(core)<=0){
  fprintf(stderr,"HD_AUDIO_UNAVAILABLE core channels\n");
  SDL_CloseAudioDevice(host->device);
  host->device=0;
  return host;
 }
 int32_t clock_rate=core->frequency(core);
 blip_set_rates(left,clock_rate,obtained.freq);
 blip_set_rates(right,clock_rate,obtained.freq);
 SDL_PauseAudioDevice(host->device,0);
 fprintf(stderr,"HD_AUDIO_STARTED source=original_mgba_blip rate=%d channels=2\n",
         obtained.freq);
 return host;
}

static void sm_host_pace(SmHostAV *host){
 if(!host->realtime||host->tick_period<=0)return;
 uint64_t now=SDL_GetPerformanceCounter();
 if(!host->next_deadline){
  host->next_deadline=now+(uint64_t)host->tick_period;
  return;
 }
 uint64_t deadline=host->next_deadline;
 uint64_t frequency=SDL_GetPerformanceFrequency();
 /* Coarse sleep, then short precise sleeps; no permanently busy spin. */
 while(now<deadline){
  uint64_t remaining=deadline-now;
  if(remaining<frequency/1000u)break;
  uint32_t delay_ms=(uint32_t)(remaining*1000u/frequency);
  SDL_Delay(delay_ms>1u?delay_ms-1u:1u);
  now=SDL_GetPerformanceCounter();
 }
 now=SDL_GetPerformanceCounter();
 if(now>deadline && (double)(now-deadline)>host->tick_period*3.0){
  host->next_deadline=now+(uint64_t)host->tick_period;
 }else{
  host->next_deadline=deadline+(uint64_t)host->tick_period;
 }
}

void sm_host_av_frame(SmHostAV *host) {
 if(!host)return;
 if(!host->first_frame_tick)host->first_frame_tick=SDL_GetPerformanceCounter();
 if(host->device)sm_audio_drain(host);
 sm_host_pace(host);
 host->last_frame_tick=SDL_GetPerformanceCounter();
 host->rendered_frames++;
}

void sm_host_av_stop(SmHostAV *host){
 if(!host)return;
 fprintf(stderr,"HD_AUDIO_SUMMARY enabled=%d samples=%" PRIu64
         " nonzero=%" PRIu64 " dropped=%" PRIu64 " realtime=%d\n",
         host->device!=0,host->samples,host->nonzero_samples,
         host->dropped_samples,host->realtime);
 if(host->realtime && host->rendered_frames>1 &&
    host->last_frame_tick>host->first_frame_tick){
  double elapsed=(double)(host->last_frame_tick-host->first_frame_tick)/
                 (double)SDL_GetPerformanceFrequency();
  fprintf(stderr,"HD_PACING_METRICS frames=%" PRIu64
          " span_seconds=%.3f observed_fps=%.3f target_fps=%.3f\n",
          host->rendered_frames,elapsed,
          (double)(host->rendered_frames-1u)/elapsed,
          16777216.0/280896.0);
 }
 if(host->device){
  SDL_ClearQueuedAudio(host->device);
  SDL_CloseAudioDevice(host->device);
 }
 free(host);
}
