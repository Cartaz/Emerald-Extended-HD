/* SPDX-License-Identifier: MPL-2.0
 * Read-only local ROM geometric renderer for audit, no assets bundled.
 * Never upload its .rgba output publicly: it is copyrighted game artwork.
 */
#include "emerald_world.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <stdint.h>
#define ROM_SIZE (16u*1024u*1024u)
#include "hd_viewport.h"
#define VIEW_W SM_HD_W
#define VIEW_H SM_HD_H

int main(int argc,char**argv){
 const char*rom_path=NULL,*out_path=NULL;
 int group=-1,number=-1,cx=0,cy=0;
 for(int i=1;i<argc;i++){
  if(!strcmp(argv[i],"--rom")&&i+1<argc)rom_path=argv[++i];
  else if(!strcmp(argv[i],"--group")&&i+1<argc)group=atoi(argv[++i]);
  else if(!strcmp(argv[i],"--map")&&i+1<argc)number=atoi(argv[++i]);
  else if(!strcmp(argv[i],"--center-x")&&i+1<argc)cx=atoi(argv[++i]);
  else if(!strcmp(argv[i],"--center-y")&&i+1<argc)cy=atoi(argv[++i]);
  else if(!strcmp(argv[i],"--output")&&i+1<argc)out_path=argv[++i];
  else {fputs("Invalid arguments\n",stderr);return 2;}
 }
 if(group<0||group>=EM_WORLD_GROUPS||number<0||number>255)return 2;
 uint8_t*rom=malloc(ROM_SIZE);
 EmeraldWorld*world=malloc(sizeof(*world));
 uint8_t*image=malloc(VIEW_W*VIEW_H*4),*scratch=malloc(VIEW_W*VIEW_H*4);
 if(!rom||!world||!image||!scratch)return 2;
 FILE*f=rom_path?fopen(rom_path,"rb"):stdin;
 if(!f){fputs("Cannot read private ROM\n",stderr);return 2;}
 int valid=fread(rom,1,ROM_SIZE,f)==ROM_SIZE&&fgetc(f)==EOF;
 if(rom_path)fclose(f);
 if(!valid)return 2;
 int code=emerald_world_init(rom,ROM_SIZE,world);
 if(code){fprintf(stderr,"world index error %d\n",code);return 3;}
 int index=emerald_world_lookup(world,(unsigned)group,(unsigned)number);
 if(index<0)return 4;
 EmeraldPlacement placements[EM_WORLD_PLACEMENTS];
 unsigned conflicts=0;
 int n=emerald_world_plan(rom,ROM_SIZE,world,(unsigned)group,(unsigned)number,
                          cx,cy,VIEW_W,VIEW_H,placements,EM_WORLD_PLACEMENTS,&conflicts);
 if(n<=0)return 5;
 if(emerald_world_draw(rom,ROM_SIZE,world,placements,(unsigned)n,
                       cx,cy,VIEW_W,VIEW_H,image,scratch))return 6;
 printf("{\"group\":%d,\"map\":%d,\"map_type\":%u,\"width\":%u,\"height\":%u,"
        "\"placements\":%d,\"conflicts\":%u,\"placed\":[",
        group,number,world->maps[index].map_type,world->maps[index].width,
        world->maps[index].height,n,conflicts);
 for(int i=0;i<n;i++){
  const EmeraldPlacement*p=&placements[i];
  const EmeraldWorldMap*m=&world->maps[p->index];
  printf("%s{\"group\":%u,\"map\":%u,\"x\":%d,\"y\":%d}",
         i?",":"",m->group,m->number,p->x,p->y);
 }
 puts("]}");
 if(out_path){
  FILE*out=fopen(out_path,"wb");
  if(!out)return 7;
  size_t written=fwrite(image,1,VIEW_W*VIEW_H*4,out);
  int err=fclose(out);
  if(written!=(size_t)VIEW_W*VIEW_H*4||err)return 8;
 }
 memset(rom,0,ROM_SIZE);
 free(rom);free(world);free(image);free(scratch);
 return 0;
}
