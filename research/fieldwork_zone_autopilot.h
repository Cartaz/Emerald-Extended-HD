/* Read-only original BPEI zone-frontier explorer. Joypad inputs only. */
#ifndef SMERALDO_ZONE_AUTOPILOT_H
#define SMERALDO_ZONE_AUTOPILOT_H
#include <mgba/core/core.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#define ZONE_MAX_MAPS 64
#define ZONE_MAX_CELLS 25600
typedef struct {
 int group,number,width,height;
 unsigned char *free_tiles,*goals,*visited,*blocked;
 unsigned long goals_total,goals_seen;
} ZoneMap;
typedef struct {
 int enabled,started,done,keys,phase,phase_left,dir,from_x,from_y,verify_only;
 int last_x,last_y,retry,wait,stable,invalid;
 int candidate_g,candidate_n,candidate_x,candidate_y;
 unsigned long attempts,moved,blocked,transitions;
 unsigned activation;
 ZoneMap maps[ZONE_MAX_MAPS],*current;
 int count;
 FILE *log;
 char reason[96];
} ZoneAuto;
static const int zone_dx[4]={0,0,-1,1},zone_dy[4]={-1,1,0,0};
static const int zone_key[4]={64,128,32,16};
static ZoneMap*zone_lookup(ZoneAuto*a,int g,int n){
 for(int i=0;i<a->count;i++)if(a->maps[i].group==g&&a->maps[i].number==n)return &a->maps[i];
 return NULL;
}
/* A bounded portable reader for the 51 KiB numeric zone navigation rows.
 * Unlike POSIX getline, this compiles on MinGW without nonstandard libc.
 * The map format remains unchanged; do not truncate or reinterpret geometry. */
static long zone_getline(char **buf, size_t *cap, FILE *f){
 if(!buf||!cap||!f)return -1;
 size_t n=0;
 if(!*buf){*cap=1024;*buf=malloc(*cap);if(!*buf)return -1;}
 for(;;){
  int ch=fgetc(f);
  if(ch==EOF){if(!n)return -1;break;}
  if(n+2>*cap){
   size_t grow=*cap*2;
   const size_t max_row=ZONE_MAX_CELLS*2u+1024u;
   if(*cap>=max_row)return -1;
   if(grow>max_row)grow=max_row;
   char*next=realloc(*buf,grow);
   if(!next)return -1;
   *buf=next;*cap=grow;
  }
  (*buf)[n++]=(char)ch;
  if(ch=='\n')break;
 }
 (*buf)[n]=0;
 return (long)n;
}
static int zone_load(ZoneAuto*a,const char*filename){
 FILE*f=fopen(filename,"r");if(!f)return -1;
 char*line=NULL;size_t cap=0;
 if(zone_getline(&line,&cap,f)<=0){free(line);fclose(f);return -2;}
 while(zone_getline(&line,&cap,f)>0){
  if(a->count==ZONE_MAX_MAPS){free(line);fclose(f);return -3;}
  char*fields[6],*context=NULL;
  fields[0]=strtok_r(line,",\r\n",&context);
  for(int i=1;i<6;i++)fields[i]=strtok_r(NULL,",\r\n",&context);
  for(int i=0;i<6;i++)if(!fields[i]){free(line);fclose(f);return -4;}
  int g=atoi(fields[0]),n=atoi(fields[1]),w=atoi(fields[2]),h=atoi(fields[3]);
  if(g<0||g>=34||n<0||n>=112||w<1||w>160||h<1||h>160||zone_lookup(a,g,n)){
   free(line);fclose(f);return -5;
  }
  size_t cells=(size_t)w*h;
  if(strlen(fields[4])!=cells||strlen(fields[5])!=cells){
   free(line);fclose(f);return -6;
  }
  ZoneMap*m=&a->maps[a->count];
  m->group=g;m->number=n;m->width=w;m->height=h;
  m->free_tiles=calloc(cells,1);
  m->goals=calloc(cells,1);
  m->visited=calloc(cells,1);
  m->blocked=calloc(cells*4,1);
  if(!m->free_tiles||!m->goals||!m->visited||!m->blocked){
   free(line);fclose(f);return -7;
  }
  for(size_t i=0;i<cells;i++){
   char b=fields[4][i],goal=fields[5][i];
   if((b!='0'&&b!='1')||(goal!='0'&&goal!='1')||(goal=='1'&&b!='1')){
    free(line);fclose(f);return -8;
   }
   m->free_tiles[i]=(unsigned char)(b=='1');
   m->goals[i]=(unsigned char)(goal=='1');
   m->goals_total+=(unsigned long)m->goals[i];
  }
  a->count++;
 }
 free(line);fclose(f);
 return a->count>0?1:-9;
}
static int zone_pos(struct mCore*core,int*g,int*n,int*x,int*y){
 if(!core||!core->busRead8||!core->busRead32)return 0;
 uint32_t p=core->busRead32(core,0x03005d8cu);
 /* Bounded by observed Italian BPEI SaveBlock1 relocation window. */
 if(p<0x020259b8u||p>0x02025ab8u||((p-0x02000000u)&3u))return 0;
 unsigned xx=core->busRead8(core,p)|((unsigned)core->busRead8(core,p+1)<<8);
 unsigned yy=core->busRead8(core,p+2)|((unsigned)core->busRead8(core,p+3)<<8);
 unsigned gg=core->busRead8(core,p+4),nn=core->busRead8(core,p+5);
 if(xx>=160||yy>=160||gg>=34||nn>=112)return 0;
 *g=(int)gg;*n=(int)nn;*x=(int)xx;*y=(int)yy;return 1;
}
static void zone_finish(ZoneAuto*a,const char*reason,unsigned frame,int x,int y){
 if(a->done)return;
 a->done=1;a->keys=0;
 snprintf(a->reason,sizeof(a->reason),"%s",reason);
 if(a->log){
  fprintf(a->log,"%u,FINISHED,%d,%d,%d,%d,-1,%lu,%s\n",frame,
          a->current?a->current->group:-1,a->current?a->current->number:-1,
          x,y,a->attempts,reason);
  fflush(a->log);
 }
 fprintf(stderr,"ZONE_DONE reason=%s attempted=%lu moved=%lu blocked=%lu transitions=%lu\n",
         reason,a->attempts,a->moved,a->blocked,a->transitions);
}
static int zone_init(ZoneAuto*a,const char*nav,const char*path,unsigned activation){
 memset(a,0,sizeof(*a));
 int loaded=zone_load(a,nav);if(loaded!=1)return loaded;
 a->log=fopen(path,"w");if(!a->log)return -10;
 fputs("frame,event,group,number,x,y,direction,attempt,detail\n",a->log);
 a->activation=activation;a->enabled=1;
 a->candidate_g=a->candidate_n=a->candidate_x=a->candidate_y=-1;
 /* A read-only start probe used only while validating an authentic game save.
  * Prevent all automatic zone movement when verification is requested. */
 const char*only=getenv("SM_ZONE_VERIFY_ONLY");
 a->verify_only=only&&strcmp(only,"1")==0;
 fprintf(a->log,"0,INIT,-1,-1,-1,-1,-1,0,zone_maps=%d\n",a->count);
 fflush(a->log);
 return 1;
}
static void zone_close(ZoneAuto*a){
 if(a->log){fflush(a->log);fclose(a->log);a->log=NULL;}
 for(int i=0;i<a->count;i++){
  ZoneMap*m=&a->maps[i];
  free(m->free_tiles);free(m->goals);free(m->visited);free(m->blocked);
 }
}
static int zone_choose(ZoneMap*m,int x,int y){
 int w=m->width,h=m->height;
 if(x<0||y<0||x>=w||y>=h)return -1;
 int root=y*w+x;
 if(!m->free_tiles[root])return -1;
 int q[ZONE_MAX_CELLS],prev[ZONE_MAX_CELLS],directions[ZONE_MAX_CELLS];
 unsigned char seen[ZONE_MAX_CELLS]={0};
 int head=0,count=1,target=-1;
 q[0]=root;prev[root]=-1;directions[root]=-1;seen[root]=1;
 while(head<count){
  int at=q[head++];
  if(m->goals[at]&&!m->visited[at]){target=at;break;}
  for(int d=0;d<4;d++){
   int nx=at%w+zone_dx[d],ny=at/w+zone_dy[d];
   if(nx<0||ny<0||nx>=w||ny>=h||m->blocked[at*4+d])continue;
   int next=ny*w+nx;
   if(seen[next]||!m->free_tiles[next])continue;
   q[count]=next;prev[next]=at;directions[next]=d;seen[next]=1;count++;
  }
 }
 if(target<0)return -1;
 while(prev[target]>=0&&prev[target]!=root)target=prev[target];
 return prev[target]<0?-1:directions[target];
}
static void zone_press(ZoneAuto*a,int dir,int x,int y,int hold,unsigned frame){
 a->dir=dir;a->from_x=x;a->from_y=y;a->keys=zone_key[dir];
 a->phase=1;a->phase_left=hold;a->attempts++;
 fprintf(a->log,"%u,INPUT_DOWN,%d,%d,%d,%d,%d,%lu,mask=%d\n",frame+1,
         a->current->group,a->current->number,x,y,dir,a->attempts,a->keys);
}
static void zone_tick(ZoneAuto*a,struct mCore*core,unsigned frame){
 if(!a->enabled||a->done||frame<a->activation)return;
 int g=0,n=0,x=-1,y=-1;
 int valid=zone_pos(core,&g,&n,&x,&y);
 ZoneMap*m=valid?zone_lookup(a,g,n):NULL;
 if(m&&(x<0||y<0||x>=m->width||y>=m->height))m=NULL;
 if(!a->started){
  if(m){
   /* The same ROM-backed position must persist for all 16 frames.
    * A moving player or transition cannot be certified as a stable seed. */
   if(a->candidate_g!=g||a->candidate_n!=n||a->candidate_x!=x||a->candidate_y!=y){
    a->candidate_g=g;a->candidate_n=n;a->candidate_x=x;a->candidate_y=y;
    a->stable=0;
   }
   if(++a->stable>=16){
    a->started=1;a->current=m;a->keys=0;a->phase=0;
    a->last_x=x;a->last_y=y;
    int at=y*m->width+x;m->visited[at]=1;
    if(m->goals[at])m->goals_seen++;
    fprintf(a->log,"%u,START,%d,%d,%d,%d,-1,0,verified_original_ram\n",frame,g,n,x,y);
    fflush(a->log);
    fprintf(stderr,"ZONE_START map=%d:%d x=%d y=%d frame=%u\n",g,n,x,y,frame);
    if(a->verify_only)zone_finish(a,"verified_start_only",frame,x,y);
   }
  }else a->stable=0;
  if(++a->wait>=600&&!a->started)
   zone_finish(a,"start_outside_zone_or_position_unverified",frame,x,y);
  return;
 }
 if(!valid){
  a->keys=0;
  if(++a->invalid>=180)zone_finish(a,"untrusted_position_or_menu",frame,a->last_x,a->last_y);
  return;
 }
 a->invalid=0;
 if(!m){zone_finish(a,"exited_assigned_zone",frame,x,y);return;}
 if(m!=a->current){
  fprintf(a->log,"%u,WARP,%d,%d,%d,%d,-1,%lu,destination=%d:%d\n",frame,
          a->current->group,a->current->number,a->last_x,a->last_y,
          a->attempts,g,n);
  a->transitions++;a->current=m;a->phase=0;a->keys=0;a->retry=0;
 }
 a->last_x=x;a->last_y=y;
 int cell=y*m->width+x;
 if(!m->visited[cell]){
  m->visited[cell]=1;
  if(m->goals[cell])m->goals_seen++;
 }
 if(a->phase==1){
  if(--a->phase_left<=0){
   a->keys=0;a->phase=2;a->phase_left=22;
   fprintf(a->log,"%u,INPUT_UP,%d,%d,%d,%d,-1,%lu,mask=0\n",
           frame+1,g,n,x,y,a->attempts);
  }
  return;
 }
 if(a->phase==2){
  if(--a->phase_left>0)return;
  a->phase=0;a->keys=0;
  if(x==a->from_x&&y==a->from_y){
   if(++a->retry<3){
    zone_press(a,a->dir,x,y,a->retry==1?11:18,frame);
    return;
   }
   m->blocked[(a->from_y*m->width+a->from_x)*4+a->dir]=1;
   a->blocked++;
   fprintf(a->log,"%u,BLOCKED,%d,%d,%d,%d,%d,%lu,three_joypad_attempts\n",
           frame,g,n,x,y,a->dir,a->attempts);
  }else{
   a->moved++;
   fprintf(a->log,"%u,MOVED,%d,%d,%d,%d,%d,%lu,real_ram_displacement\n",
           frame,g,n,x,y,a->dir,a->attempts);
  }
  a->retry=0;
 }
 if(a->phase==0){
  int direction=zone_choose(m,x,y);
  if(direction<0){zone_finish(a,"frontier_exhausted_or_unreachable",frame,x,y);return;}
  if(a->attempts>=12000){zone_finish(a,"attempt_budget_exceeded",frame,x,y);return;}
  zone_press(a,direction,x,y,6,frame);
  if(a->attempts%20==0)fflush(a->log);
 }
}
#endif
