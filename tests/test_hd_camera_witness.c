/* ROM-free reproduction of an indoor black-fade false camera lock. */
#include "../research/hd_camera_witness.h"
#include <assert.h>
#include <stdlib.h>
#include <string.h>
#include <stdio.h>
int main(void){
 const int w=240,h=160;
 size_t bytes=(size_t)w*h*4u;
 unsigned char *reference=calloc(1,bytes),*live=calloc(1,bytes);
 assert(reference&&live);
 /* Room has 50 colored sampled points and the rest is authentic black. */
 int added=0;
 for(int sy=4;sy<h-4;sy+=8)for(int sx=4;sx<w-4;sx+=8){
   if(added>=50)break;
   size_t at=((size_t)sy*w+sx)*4u;
   reference[at]=120u;reference[at+1]=160u;reference[at+2]=42u;
   added++;
 }
 assert(added==50);
 /* Completely black native frame MUST NEVER reveal a bright ROM room. */
 SmCameraColorEvidence e=sm_camera_color_evidence(reference,w,h,live,0,0);
 assert(e.reference_colored==50&&e.exact_colored==0);
 assert(!sm_camera_has_color_witness(e));
 /* Even after 20 of 50 pixels match, the evidence is incomplete. */
 for(int sy=4;sy<h-4;sy+=8)
  for(int sx=4;sx<w-4;sx+=8){
   size_t at=((size_t)sy*w+sx)*4u;
   if(reference[at] && added>30){
    memcpy(live+at,reference+at,4u);
    added--;
   }
  }
 e=sm_camera_color_evidence(reference,w,h,live,0,0);
 assert(e.exact_colored==20&&!sm_camera_has_color_witness(e));
 /* A completely restored authentic source confirms a valid map. */
 memcpy(live,reference,bytes);
 e=sm_camera_color_evidence(reference,w,h,live,0,0);
 assert(e.exact_colored==50 && sm_camera_has_color_witness(e));
 /* A GBA semi-transparent fog overlay can keep the scene bright while
  * destroying the exact source RGB at every sampled room pixel.
  * Brightness or a verified map ID must not replace color evidence. */
 for(size_t i=0;i<bytes;i+=4u){
  live[i]=235u;live[i+1u]=240u;live[i+2u]=230u;live[i+3u]=255u;
 }
 e=sm_camera_color_evidence(reference,w,h,live,0,0);
 assert(e.reference_colored==50&&e.exact_colored==0);
 assert(!sm_camera_has_color_witness(e));
 /* A uniformly dark genuine scene may not extend; fail closed. */
 memset(reference,0,bytes);memset(live,0,bytes);
 e=sm_camera_color_evidence(reference,w,h,live,0,0);
 assert(e.reference_colored==0&&!sm_camera_has_color_witness(e));
 free(reference);free(live);
 puts("HD_CAMERA_COLOR_EVIDENCE_PASS");
 return 0;
}
