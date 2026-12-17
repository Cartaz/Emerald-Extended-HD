/* SPDX-License-Identifier: MPL-2.0
 * Evidence that a registered map is actually VISIBLE in original mGBA RGB.
 *
 * A room backup has lots of authentic black. During a black fade, naive
 * matching counts black-on-black tiles and can reveal unfaded HD room
 * graphics before the original game permits it. Exact pixel matching must
 * therefore be backed by a minimum number of non-black ROM pixels whose
 * actual RGB also matches the original live framebuffer. This is not a
 * brightness override or a synthetic fade: it rejects uninformative locks.
 *
 * Pure 8-bit RGB comparison. No core access or game writes.
 */
#ifndef SMERALDO_HD_CAMERA_WITNESS_H
#define SMERALDO_HD_CAMERA_WITNESS_H
#include <stddef.h>
#include <stdint.h>
typedef struct {
 int reference_colored;
 int exact_colored;
} SmCameraColorEvidence;
static SmCameraColorEvidence sm_camera_color_evidence(
  const uint8_t*reference,int rw,int rh,
  const uint8_t*live,int ox,int oy) {
 SmCameraColorEvidence result={0};
 if(!reference||!live||rw<=0||rh<=0)return result;
 for(int sy=4;sy<160-4;sy+=8)
  for(int sx=4;sx<240-4;sx+=8){
   int x=sx+ox,y=sy+oy;
   if(x<0||y<0||x>=rw||y>=rh)continue;
   size_t at=((size_t)y*(size_t)rw+(size_t)x)*4u;
   size_t source=((size_t)sy*240u+(size_t)sx)*4u;
   const uint8_t *a=reference+at,*b=live+source;
   if(!(a[0]||a[1]||a[2]))continue;
   result.reference_colored++;
   if(a[0]==b[0]&&a[1]==b[1]&&a[2]==b[2])
    result.exact_colored++;
  }
 return result;
}
static int sm_camera_has_color_witness(SmCameraColorEvidence e) {
 /* 24 scattered 8px samples, at least 20% of actually colored reference.
  * This cannot pass a fully black fade even in a largely black room.
  * Map and camera position still need their independent ROM/SaveBlock and
  * full-frame matcher witnesses; this is additional evidence, not a
  * replacement for registration. */
 return e.exact_colored>=24 && e.reference_colored>=24 &&
        e.exact_colored*100>=e.reference_colored*20;
}
#endif
