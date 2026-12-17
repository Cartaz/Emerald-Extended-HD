/* SPDX-License-Identifier: MPL-2.0
 * Presentation only: authentic fixed-screen GBA scenes in an HD viewport.
 *
 * Every source pixel is shown as an integer square, derived from hd_viewport.h. No artwork, clipping,
 * interpolation, game-state classification or emulated pixels are generated.
 * World/map warps are staged through an original-native-only fallback; the
 * viewport never jumps from a field camera to full-scale while still visible.
 *
 * Contract: input is the current real 240x160 RGBA mGBA frame. The output
 * is the configured logical HD viewport but may not alias the input. States:
 *  - WORLD: a real map/camera was authenticated by the runtime bridge
 *  - NATIVE: original centered view while awaiting a map/transition
 *  - FULL: original fixed scene magnified by SM_HD_SCENE_SCALE
 */
#ifndef SMERALDO_HD_SCENE_PRESENTATION_H
#define SMERALDO_HD_SCENE_PRESENTATION_H
#include <stdint.h>
#include <stddef.h>
#include <string.h>
#include "hd_viewport.h"

enum { SM_SCENE_NATIVE=0, SM_SCENE_WORLD=1, SM_SCENE_FULL=2 };
enum { SM_SCENE_GBA_W=240, SM_SCENE_GBA_H=160,
       SM_SCENE_HD_W=SM_HD_W, SM_SCENE_HD_H=SM_HD_H };

typedef struct {
 unsigned mode, unavailable_frames;
 int has_seen_world, last_map, map_transition;
} SmScenePresentation;

static void sm_scene_init(SmScenePresentation *s) {
 if(!s)return;
 *s=(SmScenePresentation){ .mode=SM_SCENE_FULL, .last_map=-1 };
}
static int sm_scene_is_uniform(const uint8_t *rgba) {
 if(!rgba)return 0;
 /* Original GBA RGB: alpha is not presentation content. Exact equality
  * to a solid color captures black, white and palette-color fades. */
 for(size_t i=4;i<(size_t)SM_SCENE_GBA_W*SM_SCENE_GBA_H*4;i+=4)
  if(rgba[i]!=rgba[0]||rgba[i+1]!=rgba[1]||rgba[i+2]!=rgba[2])
   return 0;
 return 1;
}
static unsigned sm_scene_select(SmScenePresentation *s,
 const uint8_t *gba,int verified_world,int map_index,int extension_enabled,
 int authenticated_player_object,int original_overworld_cb,int original_in_battle) {
 if(!s)return SM_SCENE_NATIVE;
 if(!extension_enabled) {
  s->mode=SM_SCENE_NATIVE;
  return s->mode; /* F1 manual original-size override */
 }
 /* Battle is an original engine state, not a camera-score guess. The
  * emulated frame is authoritative even if a few ROM tiles still match. */
 if(original_in_battle) {
  s->mode=SM_SCENE_FULL;
  return s->mode;
 }
 /* Fullscreen fixed-scene callback owns presentation until original
  * overworld callback resumes. A map-to-map warp may instead restore a
  * different authenticated map; don't hold its camera hostage.
  * This prevents alternating WORLD/FULL during the authentic wild
  * encounter transition (one false WORLD window lasted 29 frames).
  * No fixed-duration latch or guessed graphic content is needed. */
 /* Before the first real field callback, old RAM map data may still
  * happen to align with the frame of an intro/title scene. Camera evidence
  * does not authorize WORLD while the original engine is not in field mode. */
 int allow_world=verified_world &&
   (s->has_seen_world || original_overworld_cb) &&
   (s->mode!=SM_SCENE_FULL || original_overworld_cb ||
    !s->has_seen_world ||
    (map_index>=0 && s->last_map>=0 && map_index!=s->last_map));
 if(allow_world) {
  s->has_seen_world=1;
  s->map_transition=0;
  s->last_map=map_index;
  s->unavailable_frames=0;
  s->mode=SM_SCENE_WORLD;
  return s->mode;
 }
 if(!s->has_seen_world) {
  /* ROM map identifiers can be stale while the intro/title is playing.
   * An ObjectEvent can also look active during the intro, before the GBA
   * has entered its real overworld callback (observed at frame 214).
   * Require both original callback and player witness before staging a
   * native fade; otherwise title/cinematics remain fullscreen.
   * This avoids a visible 4x -> world jump on the first playable frame. */
  if(original_overworld_cb && authenticated_player_object &&
      (s->mode==SM_SCENE_NATIVE || sm_scene_is_uniform(gba)))
   s->mode=SM_SCENE_NATIVE;
  else
   s->mode=SM_SCENE_FULL;
  return s->mode;
 }
 if(map_index>=0 && s->last_map>=0 && map_index!=s->last_map) {
  s->map_transition=1;
  s->last_map=map_index;
 }
 if(s->unavailable_frames<UINT32_MAX)s->unavailable_frames++;
 if(s->map_transition && s->unavailable_frames<120u) {
  s->mode=SM_SCENE_NATIVE; /* No surprise 4x map warp */
  return s->mode;
 }
 if(s->mode==SM_SCENE_FULL || sm_scene_is_uniform(gba) ||
    s->unavailable_frames>=45u) {
  s->mode=SM_SCENE_FULL;
 } else {
  s->mode=SM_SCENE_NATIVE;
 }
 return s->mode;
}
static int sm_scene_render_original_full(uint8_t *hd,const uint8_t *gba) {
 if(!hd||!gba||hd==gba)return -1;
 for(unsigned y=0;y<SM_SCENE_GBA_H;y++)
  for(unsigned x=0;x<SM_SCENE_GBA_W;x++){
   const uint8_t*src=gba+((size_t)y*SM_SCENE_GBA_W+x)*4u;
   for(unsigned dy=0;dy<SM_HD_SCENE_SCALE;dy++){
    uint8_t *dst=hd+(((size_t)(y*SM_HD_SCENE_SCALE+dy)*SM_SCENE_HD_W+x*SM_HD_SCENE_SCALE)*4u);
    /* Keep channel order explicit, independent of endian/SDL backend. */
    for(unsigned dx=0;dx<SM_HD_SCENE_SCALE;dx++){
     dst[dx*4u]=src[0];dst[dx*4u+1u]=src[1];
     dst[dx*4u+2u]=src[2];dst[dx*4u+3u]=255u;
    }
   }
  }
 return 0;
}
#endif
