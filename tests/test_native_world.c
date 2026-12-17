/* SPDX-License-Identifier: MPL-2.0
 * Synthetic world geometry tests. Does not contain commercial game assets.
 */
#include "emerald_world.h"
#include <assert.h>
#include <stdint.h>
#include <stdio.h>
#include <string.h>
static void put32(uint8_t*b,size_t pos,uint32_t v){
 b[pos]=(uint8_t)v;b[pos+1]=(uint8_t)(v>>8);
 b[pos+2]=(uint8_t)(v>>16);b[pos+3]=(uint8_t)(v>>24);
}
int main(void){
 uint8_t fake[256]={0};
 EmeraldWorld world={0};
 EmeraldPlacement found[EM_WORLD_PLACEMENTS]={0};
 world.group_start[0]=0;world.group_count[0]=2;
 world.maps[0].group=0;world.maps[0].number=0;
 world.maps[0].width=10;world.maps[0].height=8;
 world.maps[1].group=0;world.maps[1].number=1;
 world.maps[1].width=12;world.maps[1].height=8;
 world.maps[0].connections=32;world.maps[0].connection_count=1;
 world.maps[1].connections=64;world.maps[1].connection_count=1;
 put32(fake,32,4);put32(fake,36,0);fake[40]=0;fake[41]=1; /* east */
 put32(fake,64,3);put32(fake,68,0);fake[72]=0;fake[73]=0; /* west */
 unsigned conflicts=99;
 int count=emerald_world_plan(fake,sizeof(fake),&world,0,0,60,64,
                              240,160,found,EM_WORLD_PLACEMENTS,&conflicts);
 assert(count==2 && found[0].index==0 && found[1].index==1);
 assert(found[1].x==160 && found[1].y==0 && conflicts==0);
 count=emerald_world_plan(fake,sizeof(fake),&world,0,0,0,64,
                          240,160,found,EM_WORLD_PLACEMENTS,&conflicts);
 assert(count==1 && conflicts==0);
 count=emerald_world_plan(fake,sizeof(fake),&world,0,1,40,64,
                          240,160,found,EM_WORLD_PLACEMENTS,&conflicts);
 assert(count==2 && found[1].x==-160);
 /* Same map graph but inconsistent inverse; count a cycle conflict. */
 put32(fake,68,2);
 count=emerald_world_plan(fake,sizeof(fake),&world,0,0,60,64,
                          400,200,found,EM_WORLD_PLACEMENTS,&conflicts);
 assert(count==1 && conflicts==1);
 /* Capacity exhaustion is ambiguous, never a silently truncated chart. */
 put32(fake,68,0);
 count=emerald_world_plan(fake,sizeof(fake),&world,0,0,60,64,
                          400,200,found,1,&conflicts);
 assert(count==1 && conflicts>0);
 /* Reject invalid group and viewport. */
 assert(emerald_world_lookup(&world,33,0)==-1);
 assert(emerald_world_plan(fake,sizeof(fake),&world,0,0,60,64,
                          0,160,found,EM_WORLD_PLACEMENTS,&conflicts)<0);
 puts("Synthetic connected-world tests passed");
 return 0;
}
