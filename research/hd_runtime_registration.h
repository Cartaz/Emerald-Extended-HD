/* SPDX-License-Identifier: MPL-2.0
 * Original-first runtime view registration for BPEI + stock mGBA.
 *
 * Owns the single current ROM map, authenticated camera, and reference
 * buffer. No emulated RAM or SRAM writes, no guessed camera. A mismatching
 * valid SaveBlock1 map ID invalidates the old camera immediately. The
 * second map is displayed ONLY after original framebuffer registration.
 *
 * Internal header: included after hd_framebuffer.h, active_map_probe.h and
 * emerald_world.h, whose proven read-only helpers implement locate(),
 * sm_detect_map() and render routines. SaveBlock1 is read via bpei_live.h.
 */
#ifndef SMERALDO_HD_RUNTIME_REGISTRATION_H
#define SMERALDO_HD_RUNTIME_REGISTRATION_H
#include <stdint.h>
#include <stdlib.h>
#include <stdio.h>
#include <string.h>
#include <limits.h>
#include "hd_camera_witness.h"
#include "native/bpei_live.h"

typedef struct SmHdRuntimeView {
 int map_index, registered;
 int origin_x,origin_y,score;
 int reference_bias_x,reference_bias_y;
 unsigned reference_width,reference_height;
 uint8_t *reference;
 unsigned matched_frames, transitions;
 unsigned unregistered_streak;
 int last_visible;
 unsigned early_map_checks;
 unsigned save_map_disagreements;
} SmHdRuntimeView;

static void sm_hd_runtime_init(SmHdRuntimeView *v){
 memset(v,0,sizeof(*v));
 v->map_index=-1;
 v->last_visible=-1;
}
static void sm_hd_runtime_destroy(SmHdRuntimeView *v){
 if(!v)return;
 free(v->reference);
 v->reference=NULL;
}
/* Verify map AND real frame evidence; only outdoors, same as original
 * fallback. A player coordinate alone is not a camera or a map witness. */
static int sm_hd_runtime_save_camera(struct mCore*core,
 unsigned group,unsigned number,const uint8_t*reference,int mw,int mh,
 const uint8_t*native,int bias_x,int bias_y,
 int*out_x,int*out_y,int*out_score){
 int g=0,n=0,px=0,py=0;
 if(!core||!reference||!native||!out_x||!out_y||!out_score||
    !bpei_live_player_location(core,&g,&n,&px,&py)||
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
 if(tested<150||best<102||best*100<tested*68)return 0;
 *out_x=bx;*out_y=by;*out_score=best;
 return 1;
}
static int sm_hd_runtime_outdoor(unsigned type) {
 return type>=1u && type<=6u;
}
static int sm_hd_runtime_map_changed(SmHdRuntimeView *v,
 const uint8_t *rom,size_t len,const EmeraldWorld *world,
 int next_index,unsigned frame){
 if(next_index<0||next_index>=EM_WORLD_MAPS) return -1;
 const EmeraldWorldMap *m=&world->maps[next_index];
 const int indoor=(m->map_type==8u||m->map_type==7u);
 const int bias_x=indoor?112:0,bias_y=indoor?112:0;
 const unsigned width=(unsigned)m->width*16u+(indoor?240u:0u);
 const unsigned height=(unsigned)m->height*16u+(indoor?224u:0u);
 /* Fail closed without replacing a previously owned reference on OOM. */
 if(!width||!height||(size_t)width>SIZE_MAX/4u/height)return -2;
 uint8_t *new_reference=malloc((size_t)width*height*4u);
 if(!new_reference)return -2;
 int err=indoor?
  emerald_map_render_active_backup_border(rom,len,m->layout,
               (int)width/2-bias_x,(int)height/2-bias_y,
               new_reference,(size_t)width*4u,width,height):
  emerald_map_render(rom,len,m->layout,(int)width/2,(int)height/2,
               new_reference,(size_t)width*4u,width,height);
 if(err){
  free(new_reference);
  fprintf(stderr,"HD_ROM_REFERENCE_UNAVAILABLE frame=%u map=%u:%u\n",
          frame,m->group,m->number);
  return -3;
 }
 free(v->reference);
 v->reference=new_reference;
 v->reference_width=width;v->reference_height=height;
 v->reference_bias_x=bias_x;v->reference_bias_y=bias_y;
 v->map_index=next_index;v->registered=0;
 v->origin_x=0;v->origin_y=0;v->score=0;
 v->unregistered_streak=0;
 v->transitions++;
 fprintf(stderr,"world-map-change:%u:%u frame=%u type=%u\n",
         m->group,m->number,frame,m->map_type);
 return 0;
}
/* Zero on normal frame. Negative only when a verified map cannot be
 * prepared: caller must refuse HD extension rather than use stale tiles.
 * Expensive MapHeader scan happens every 30 frames at rest, every 3 when
 * the authenticated SaveBlock1 map disagrees, and every 6 before first map.
 * Tracking is revalidated with stock RGB every frame while registered.
 */
static int sm_hd_runtime_tick(SmHdRuntimeView*v,struct mCore*core,
 const uint8_t*rom,size_t len,const EmeraldWorld*world,
 const uint8_t*native,unsigned frame,int allowed,int forced){
 if(!v||!core||!rom||!world||!native)return -1;
 int g=0,n=0,px=0,py=0;
 const int save_valid=bpei_live_player_location(core,&g,&n,&px,&py);
 int mismatch=0;
 if(save_valid&&v->map_index>=0){
  const EmeraldWorldMap*m=&world->maps[v->map_index];
  mismatch=(m->group!=(unsigned)g||m->number!=(unsigned)n);
  if(mismatch){
   /* Never keep a camera valid for a different, authenticated map. */
   if(v->registered)
    fprintf(stderr,"HD_RUNTIME_MAP_CONFLICT frame=%u selected=%u:%u save=%d:%d\n",
            frame,m->group,m->number,g,n);
   v->registered=0;
   v->save_map_disagreements++;
  }
 }
 int is_probe=allowed && (forced || frame%30u==0u ||
                  (mismatch&&frame%3u==0u) ||
                  (v->map_index<0&&frame%6u==0u));
 int just_changed=0;
 if(is_probe){
  if(mismatch&&frame%30u!=0u)v->early_map_checks++;
  struct SmeraldoMapIdentity id={0};
  int header_valid=sm_detect_map(core,rom,len,&id);
  if(!header_valid && save_valid){
   id.group=(unsigned)g;id.number=(unsigned)n;
   header_valid=1;
  }else if(header_valid && save_valid &&
     (id.group!=(unsigned)g||id.number!=(unsigned)n)){
   header_valid=0;
  }
  if(header_valid){
   int next_index=emerald_world_lookup(world,id.group,id.number);
   if(next_index>=0&&next_index!=v->map_index){
    int rc=sm_hd_runtime_map_changed(v,rom,len,world,next_index,frame);
    if(rc){v->registered=0;return rc;}
    just_changed=1;
    mismatch=0; /* New map must be allowed a fresh RGB registration. */
   }
  }
 }
 if(v->map_index>=0&&v->reference&&
    (v->registered||just_changed||frame%6u==0u||forced) && !mismatch){
  int found=locate(v->reference,(int)v->reference_width,
     (int)v->reference_height,native,&v->origin_x,&v->origin_y,
     &v->score,v->registered);
  if(!found&&v->registered)
   found=locate(v->reference,(int)v->reference_width,
     (int)v->reference_height,native,&v->origin_x,&v->origin_y,
     &v->score,0);
#ifdef SM_TEST_FORCE_SAVE_CAMERA
  if(sm_hd_runtime_outdoor(world->maps[v->map_index].map_type))found=0;
#endif
  int fallback_lock=0;
  if(!found){
   const EmeraldWorldMap*m=&world->maps[v->map_index];
   if(sm_hd_runtime_outdoor(m->map_type)){
    found=sm_hd_runtime_save_camera(core,m->group,m->number,
       v->reference,(int)v->reference_width,(int)v->reference_height,
       native,v->reference_bias_x,v->reference_bias_y,
       &v->origin_x,&v->origin_y,&v->score);
    fallback_lock=found;

   }
  }
  if(found){
   SmCameraColorEvidence evidence=sm_camera_color_evidence(
        v->reference,(int)v->reference_width,(int)v->reference_height,
        native,v->origin_x,v->origin_y);
   if(!sm_camera_has_color_witness(evidence)){
    if(frame%30u==0u||just_changed)
     fprintf(stderr,"HD_CAMERA_REJECT_BLACK_FADE frame=%u map=%d colored=%d reference_colored=%d\n",
       frame,v->map_index,evidence.exact_colored,evidence.reference_colored);
    found=0;
   }
  }
  v->registered=found!=0;
  if(found){
   v->matched_frames++;
   if(fallback_lock){
    const EmeraldWorldMap*m=&world->maps[v->map_index];
    fprintf(stderr,"HD_SAVE_CAMERA_LOCK map=%u:%u frame=%u score=%d cam=%d,%d\n",
      m->group,m->number,frame,v->score,
      v->origin_x+W/2-v->reference_bias_x,
      v->origin_y+H/2-v->reference_bias_y);
   }
  }
 }
 if(v->map_index>=0&&!v->registered){
  if(++v->unregistered_streak==60u)
   fprintf(stderr,"HD_CAMERA_UNREGISTERED_60_FRAMES frame=%u map=%u:%u score=%d reference=%ux%u\n",
     frame,world->maps[v->map_index].group,
     world->maps[v->map_index].number,v->score,
     v->reference_width,v->reference_height);
 }else v->unregistered_streak=0;
 return 0;
}
static int sm_hd_runtime_visible(const SmHdRuntimeView*v,int enabled) {
 return enabled && v->registered && v->map_index>=0 &&
        v->reference && v->reference_width && v->reference_height;
}
static void sm_hd_runtime_camera(const SmHdRuntimeView*v,int*cx,int*cy){
 *cx=v->origin_x+W/2-v->reference_bias_x;
 *cy=v->origin_y+H/2-v->reference_bias_y;
}
#endif
