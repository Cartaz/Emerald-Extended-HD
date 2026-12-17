/* ROM-free pixel identity and transition contract of fixed-screen scenes. */
#include "../research/native/hd_scene_presentation.h"
#include <assert.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
int main(void) {
 const size_t src_size=(size_t)240*160*4, dst_size=(size_t)SM_HD_W*SM_HD_H*4;
 uint8_t *src=malloc(src_size),*dst=malloc(dst_size),*backup=malloc(src_size);
 assert(src&&dst&&backup);
 for(unsigned y=0;y<160;y++)for(unsigned x=0;x<240;x++) {
  size_t at=((size_t)y*240u+x)*4u;
  src[at]=(uint8_t)(x*17u+y);
  src[at+1u]=(uint8_t)(x+3u*y);
  src[at+2u]=(uint8_t)(x^y);
  src[at+3u]=(uint8_t)(x&127u); /* never change input alpha */
 }
 memcpy(backup,src,src_size);
 assert(sm_scene_render_original_full(dst,src)==0);
 for(unsigned y=0;y<SM_HD_H;y++)for(unsigned x=0;x<SM_HD_W;x++) {
  const uint8_t *a=src+(((size_t)y/SM_HD_SCENE_SCALE*240u+x/SM_HD_SCENE_SCALE)*4u);
  const uint8_t *b=dst+(((size_t)y*SM_HD_W+x)*4u);
  assert(!memcmp(a,b,3u) && b[3u]==255u);
 }
 assert(!memcmp(src,backup,src_size));
 assert(sm_scene_render_original_full(NULL,src)!=0);
 assert(sm_scene_render_original_full(dst,NULL)!=0);
 assert(sm_scene_render_original_full(src,src)!=0);
 SmScenePresentation state;
 sm_scene_init(&state);
 /* An intro fade may expose a stale ObjectEvent before any active field
  * callback. Even a uniform frame and a plausible player are NOT proof
  * that intro/title have ended. This was frame 214 of the live recording:
  * the old policy shrank every subsequent title frame to 240x160. */
 memset(src,0,src_size);
 assert(sm_scene_select(&state,src,0,78,1,1,0,0)==SM_SCENE_FULL);
 assert(sm_scene_select(&state,src,0,78,1,1,0,0)==SM_SCENE_FULL);
 /* Even a spurious camera match is insufficient while the engine is
  * still executing a title/cinematic callback. */
 assert(sm_scene_select(&state,src,1,78,1,1,0,0)==SM_SCENE_FULL);
 assert(!state.has_seen_world);
 /* When a genuine field callback starts during its fade, native staging
  * remains allowed until the world camera is authenticated. */
 assert(sm_scene_select(&state,src,0,78,1,1,1,0)==SM_SCENE_NATIVE);
 memcpy(src,backup,src_size);
 sm_scene_init(&state);
 /* At startup a stale, valid-looking MapHeader is NOT a world.
  * Intro/title remain FULL until an original active player exists. */
 assert(sm_scene_select(&state,src,0,0,1,0,1,0)==SM_SCENE_FULL);
 /* The first world may already be prepared under an authentic fade.
  * Switching away from FULL on a nonuniform frame would visibly jump. */
 assert(sm_scene_select(&state,src,0,386,1,1,1,0)==SM_SCENE_FULL);
 memset(src,0,src_size);
 assert(sm_scene_select(&state,src,0,386,1,1,1,0)==SM_SCENE_NATIVE);
 src[100]=20u;
 assert(sm_scene_select(&state,src,0,386,1,1,1,0)==SM_SCENE_NATIVE);
 sm_scene_init(&state);
 assert(sm_scene_select(&state,src,0,-1,1,0,1,0)==SM_SCENE_FULL);
 assert(sm_scene_select(&state,src,1,1,1,0,1,0)==SM_SCENE_WORLD);
 assert(state.has_seen_world && state.last_map==1);
 /* No sudden scale jump as the field camera becomes temporarily invalid. */
 assert(sm_scene_select(&state,src,0,1,1,0,1,0)==SM_SCENE_NATIVE);
 /* A genuine full-black fade permits a seamless mode change. */
 memset(src,0,src_size);
 assert(sm_scene_is_uniform(src));
 assert(sm_scene_select(&state,src,0,1,1,0,1,0)==SM_SCENE_FULL);
 assert(sm_scene_select(&state,src,1,1,1,0,1,0)==SM_SCENE_WORLD);
 /* Warp to new map: do not enlarge the dying field map into a 4x scene. */
 assert(sm_scene_select(&state,src,0,2,1,0,1,0)==SM_SCENE_NATIVE);
 assert(state.map_transition);
 assert(sm_scene_select(&state,src,1,2,1,0,1,0)==SM_SCENE_WORLD);
 /* Explicit F1 native-size diagnostic cannot render as full-scene. */
 assert(sm_scene_select(&state,src,0,2,0,0,1,0)==SM_SCENE_NATIVE);
 /* White screen still counts as no-information cut. */
 memset(src,255,src_size);
 assert(sm_scene_is_uniform(src));
 src[100]=254;
 assert(!sm_scene_is_uniform(src));
 /* Avoid stale fullscreen result when another authenticated world appears. */
 assert(sm_scene_select(&state,src,1,3,1,0,1,0)==SM_SCENE_WORLD);
 /* A separate battle/menu callback may not have a flat-color transition.
  * After 45 invisible-world frames it must still fill the screen with the
  * actual emulated image rather than leaving the 240x160 center forever. */
 for(unsigned i=0;i<44u;i++)
  assert(sm_scene_select(&state,src,0,3,1,0,1,0)==SM_SCENE_NATIVE);
 assert(sm_scene_select(&state,src,0,3,1,0,1,0)==SM_SCENE_FULL);
 /* A newly identified map remains a native fallback until its camera
  * is verified; it must not be mistaken for a fixed-scene battle. */
 assert(sm_scene_select(&state,src,0,4,1,0,1,0)==SM_SCENE_NATIVE);
 assert(state.map_transition);
 assert(sm_scene_select(&state,src,1,4,1,0,1,0)==SM_SCENE_WORLD);
 /* Original BPEI callback2 is a stronger witness than a sparse tile match.
  * During a wild battle intro, the old field's camera briefly matches
  * authentic pixels. Once FULL was established under nonfield callback,
  * it must not return to WORLD until the field callback is restored. */
 sm_scene_init(&state);
 assert(sm_scene_select(&state,src,1,5,1,1,1,0)==SM_SCENE_WORLD);
 assert(sm_scene_select(&state,src,0,5,1,1,0,0)==SM_SCENE_NATIVE);
 memset(src,0,src_size);
 assert(sm_scene_select(&state,src,0,5,1,1,0,0)==SM_SCENE_FULL);
 assert(sm_scene_select(&state,src,1,5,1,1,0,0)==SM_SCENE_FULL);
 assert(sm_scene_select(&state,src,1,5,1,1,0,1)==SM_SCENE_FULL);
 assert(sm_scene_select(&state,src,1,5,1,1,1,0)==SM_SCENE_WORLD);
 /* Different map with authenticated camera can return immediately
  * even if callback2 is still in an inter-map return transition. */
 assert(sm_scene_select(&state,src,0,6,1,1,0,0)==SM_SCENE_NATIVE);
 assert(sm_scene_select(&state,src,1,6,1,1,0,0)==SM_SCENE_WORLD);
 /* No fake sprites/map dependencies: all scenes are original GBA pixels. */
 free(src);free(dst);free(backup);
 puts("HD_FIXED_SCENE_ORIGINAL_PIXEL_IDENTITY_PASS");
 return 0;
}
