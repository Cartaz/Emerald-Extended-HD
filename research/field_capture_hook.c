/* SPDX-License-Identifier: MPL-2.0
 * Capture frames from the actual SDL2 960x640 texture used by the running
 * mGBA-based HD frontend. Only acts when explicit environment variables are
 * supplied. Does not contain Pokémon assets or manipulate game logic.
 *
 * Build (Linux): cc -std=c11 -O2 -shared -fPIC -o libfieldcapture.so
 *                research/field_capture_hook.c -ldl
 * Run: SDL_VIDEODRIVER=dummy LD_PRELOAD=./libfieldcapture.so
 *      SM_HD_CAPTURE_DIR=/private/raw SM_HD_CAPTURE_FRAMES=7000,7150
 *      <private emulator launcher with owned BPEI ROM on stdin>
 */
#define _GNU_SOURCE
#include <dlfcn.h>
#include <stdint.h>
#include "native/hd_viewport.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
typedef struct SDL_Texture SDL_Texture;
typedef struct SDL_Rect { int x,y,w,h; } SDL_Rect;
static unsigned long captured_frame;
int SDL_UpdateTexture(SDL_Texture *texture, const SDL_Rect *rect,
                      const void *pixels, int pitch) {
    static int (*original)(SDL_Texture *,const SDL_Rect *,const void *,int);
    if (!original) original=dlsym(RTLD_NEXT,"SDL_UpdateTexture");
    captured_frame++;
    const char *dir=getenv("SM_HD_CAPTURE_DIR");
    const char *selection=getenv("SM_HD_CAPTURE_FRAMES");
    if (dir && selection && pixels && pitch>=SM_HD_W*4 &&
        (!rect || (rect->x==0 && rect->y==0 &&
                    rect->w==SM_HD_W && rect->h==SM_HD_H))) {
        const char *pos=selection;
        while (*pos) {
            char *end;
            long chosen=strtol(pos,&end,10);
            if(end==pos)break;
            if(chosen==(long)captured_frame) {
                char path[2048];
                int n=snprintf(path,sizeof(path),
                               "%s/frame_%06lu.rgba",dir,captured_frame);
                if(n>0 && n<(int)sizeof(path)){
                    FILE *f=fopen(path,"wb");
                    if(f){
                        for(int y=0;y<SM_HD_H;y++)
                            fwrite((const uint8_t*)pixels+(size_t)y*pitch,
                                   1,SM_HD_W*4,f);
                        fclose(f);
                        fprintf(stderr,"field-capture frame=%lu\n",captured_frame);
                    }
                }
                break;
            }
            pos=end;
            if(*pos==',')pos++;
            else break;
        }
    }
    return original(texture,rect,pixels,pitch);
}
