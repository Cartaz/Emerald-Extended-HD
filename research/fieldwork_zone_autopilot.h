/* Read-only original BPEI zone-frontier explorer. Joypad inputs only. */
#ifndef SMERALDO_ZONE_AUTOPILOT_H
#define SMERALDO_ZONE_AUTOPILOT_H
#include <mgba/core/core.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "fieldwork_contour.h"
#define ZONE_MAX_MAPS 64
#define ZONE_MAX_CELLS 25600
#define ZONE_MAX_LINKS 4096
#define ZONE_MAX_WARPS 4096
typedef struct {
 int group,number,width,height;
 unsigned char *free_tiles,*goals,*visited,*blocked,*walked;
 unsigned long goals_total,goals_seen,contour_edges;
 int heading;
 int entered,has_parent,parent_group,parent_number,returned;
} ZoneMap;
typedef struct {
 int group,number,dest_group,dest_number,dir,x,y,failed;
} ZoneLink;
typedef struct {
 int group,number,dest_group,dest_number,warp_index,x,y,ax,ay,dir,elevation,failed;
} ZoneWarp;
typedef struct {
 int enabled,started,done,keys,phase,phase_left,dir,from_x,from_y,verify_only;
 int last_x,last_y,retry,wait,stable,invalid;
 int candidate_g,candidate_n,candidate_x,candidate_y;
 int explore_links,pending_link,link_count;
 int explore_warps,pending_warp,warp_count,warp_wait;
 unsigned long links_verified,links_blocked,warps_verified,warps_failed;
 ZoneLink links[ZONE_MAX_LINKS];
 ZoneWarp warps[ZONE_MAX_WARPS];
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
  m->walked=calloc(cells*4,1);
  m->heading=-1;
  if(!m->free_tiles||!m->goals||!m->visited||!m->blocked||!m->walked){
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
/* Same-zone connection endpoints are ROM-static hypotheses. Actual RAM map
 * transitions, not this geometry, are required to verify link traversal. */
static int zone_load_links(ZoneAuto*a,const char*filename){
 FILE*f=fopen(filename,"r");if(!f)return -20;
 char*line=NULL;size_t cap=0;
 if(zone_getline(&line,&cap,f)<=0){free(line);fclose(f);return -21;}
 if(strcmp(line,"group,number,dest_group,dest_number,direction,x,y\n")!=0){
  free(line);fclose(f);return -22;
 }
 while(zone_getline(&line,&cap,f)>0){
  if(a->link_count>=ZONE_MAX_LINKS){free(line);fclose(f);return -23;}
  int g,n,dg,dn,dir,x,y;char trailing=0;
  if(sscanf(line,"%d,%d,%d,%d,%d,%d,%d %c",
            &g,&n,&dg,&dn,&dir,&x,&y,&trailing)!=7){
   free(line);fclose(f);return -24;
  }
  ZoneMap*m=zone_lookup(a,g,n);
  if(!m||!zone_lookup(a,dg,dn)||(g==dg&&n==dn)||
     x<0||y<0||x>=m->width||y>=m->height||
     dir<1||dir>4||!m->free_tiles[y*m->width+x]||
     (dir==1&&y!=m->height-1)||
     (dir==2&&y!=0)||
     (dir==3&&x!=0)||
     (dir==4&&x!=m->width-1)){
   free(line);fclose(f);return -25;
  }
  for(int k=0;k<a->link_count;k++){
   ZoneLink*l=&a->links[k];
   if(l->group==g&&l->number==n&&l->dest_group==dg&&
      l->dest_number==dn&&l->dir==dir&&l->x==x&&l->y==y){
    free(line);fclose(f);return -26;
   }
  }
  a->links[a->link_count++]=(ZoneLink){g,n,dg,dn,dir,x,y,0};
 }
 free(line);fclose(f);
 return 1;
}
/* BFS on static walkable tiles, excluding dynamically blocked joypad edges.
 * Candidate selection merely chooses INPUT_DOWN; no synthetic transition. */
static int zone_choose_connection(ZoneAuto*a,ZoneMap*m,int x,int y,int*link_id,int allow_parent){
 int w=m->width,h=m->height;
 if(x<0||y<0||x>=w||y>=h)return -1;
 int root=y*w+x;
 if(!m->free_tiles[root])return -1;
 int q[ZONE_MAX_CELLS],dist[ZONE_MAX_CELLS],first[ZONE_MAX_CELLS];
 unsigned char seen[ZONE_MAX_CELLS]={0};
 int head=0,count=1;
 q[0]=root;dist[root]=0;first[root]=-1;seen[root]=1;
 while(head<count){
  int at=q[head++];
  for(int d=0;d<4;d++){
   int nx=at%w+zone_dx[d],ny=at/w+zone_dy[d];
   if(nx<0||ny<0||nx>=w||ny>=h||m->blocked[at*4+d])continue;
   int next=ny*w+nx;
   if(seen[next]||!m->free_tiles[next])continue;
   if(count>=ZONE_MAX_CELLS)break;
   q[count++]=next;seen[next]=1;
   dist[next]=dist[at]+1;first[next]=at==root?d:first[at];
  }
 }
 int best=-1,best_dist=INT32_MAX,best_priority=2;
 for(int k=0;k<a->link_count;k++){
  ZoneLink*l=&a->links[k];
  if(l->failed||l->group!=m->group||l->number!=m->number)continue;
  ZoneMap*dest=zone_lookup(a,l->dest_group,l->dest_number);
  if(!dest)continue;
  int backtrack=(dest->entered&&m->has_parent&&!m->returned&&
                 dest->group==m->parent_group&&
                 dest->number==m->parent_number);
  if(dest->entered&&(!allow_parent||!backtrack))continue;
  int pos=l->y*w+l->x;
  int d=l->dir==2?0:l->dir==1?1:l->dir==3?2:3;
  if(!seen[pos]||m->blocked[pos*4+d])continue;
  int priority=dest->entered?1:0;
  if(priority<best_priority||(priority==best_priority&&dist[pos]<best_dist)){
   best=k;best_dist=dist[pos];best_priority=priority;
  }
 }
 if(best<0)return -1;
 ZoneLink*exit=&a->links[best];
 *link_id=best_dist==0?best:-1;
 if(best_dist==0)return exit->dir==2?0:exit->dir==1?1:exit->dir==3?2:3;
 return first[exit->y*w+exit->x];
}
/* Input hypotheses from the original MapEvents/WarpEvent structs.
 * Each candidate is one real directional button press, not a teleport. */
static int zone_load_warps(ZoneAuto*a,const char*filename){
 FILE*f=fopen(filename,"r");if(!f)return -30;
 char*line=NULL;size_t cap=0;
 if(zone_getline(&line,&cap,f)<=0){free(line);fclose(f);return -31;}
 if(strcmp(line,"group,number,dest_group,dest_number,warp_index,x,y,approach_x,approach_y,direction,elevation\n")!=0){
  free(line);fclose(f);return -32;
 }
 while(zone_getline(&line,&cap,f)>0){
  if(a->warp_count>=ZONE_MAX_WARPS){free(line);fclose(f);return -33;}
  int g,n,dg,dn,index,x,y,ax,ay,dir,elev;char extra=0;
  if(sscanf(line,"%d,%d,%d,%d,%d,%d,%d,%d,%d,%d,%d %c",
            &g,&n,&dg,&dn,&index,&x,&y,&ax,&ay,&dir,&elev,&extra)!=11){
   free(line);fclose(f);return -34;
  }
  ZoneMap*m=zone_lookup(a,g,n);
  ZoneMap*dest=zone_lookup(a,dg,dn);
  /* Door entrances step INTO a warp; original arrow-warp exits can
   * require stepping OUT of the warp tile, notably at map bottom edges.
   * These are input hypotheses only, never a fabricated map transition. */
  int into=(dir==1&&(ax==x&&ay==y-1))||
           (dir==2&&(ax==x&&ay==y+1))||
           (dir==3&&(ax==x+1&&ay==y))||
           (dir==4&&(ax==x-1&&ay==y));
  int outward=m&&ax==x&&ay==y&&
       ((dir==1&&y==m->height-1)||(dir==2&&y==0)||
        (dir==3&&x==0)||(dir==4&&x==m->width-1));
  if(!m||!dest||(g==dg&&n==dn)||index<0||index>96||
     x<0||y<0||x>=m->width||y>=m->height||
     ax<0||ay<0||ax>=m->width||ay>=m->height||
     !m->free_tiles[ay*m->width+ax]||dir<1||dir>4||
     elev<0||elev>255||!(into||outward)){
   free(line);fclose(f);return -35;
  }
  for(int k=0;k<a->warp_count;k++){
   ZoneWarp*w=&a->warps[k];
   if(w->group==g&&w->number==n&&w->warp_index==index&&
      w->ax==ax&&w->ay==ay&&w->dir==dir){
    free(line);fclose(f);return -36;
   }
  }
  a->warps[a->warp_count++]=(ZoneWarp){g,n,dg,dn,index,x,y,ax,ay,dir,elev,0};
 }
 free(line);fclose(f);
 return 1;
}
/* BFS selects a walkable approach OR original-edge departure to a warp.
 * Never infer that the warp actually happened from the static event pointer. */
static int zone_choose_warp(ZoneAuto*a,ZoneMap*m,int x,int y,int*warp_id,int allow_parent){
 int w=m->width,h=m->height;
 if(x<0||y<0||x>=w||y>=h)return -1;
 int root=y*w+x;
 if(!m->free_tiles[root])return -1;
 int q[ZONE_MAX_CELLS],dist[ZONE_MAX_CELLS],first[ZONE_MAX_CELLS];
 unsigned char seen[ZONE_MAX_CELLS]={0};
 int head=0,count=1;
 q[0]=root;dist[root]=0;first[root]=-1;seen[root]=1;
 while(head<count){
  int at=q[head++];
  for(int d=0;d<4;d++){
   int nx=at%w+zone_dx[d],ny=at/w+zone_dy[d];
   if(nx<0||ny<0||nx>=w||ny>=h||m->blocked[at*4+d])continue;
   int next=ny*w+nx;
   if(seen[next]||!m->free_tiles[next])continue;
   if(count>=ZONE_MAX_CELLS)break;
   q[count++]=next;seen[next]=1;
   dist[next]=dist[at]+1;first[next]=at==root?d:first[at];
  }
 }
 int best=-1,best_dist=INT32_MAX,best_priority=2;
 for(int k=0;k<a->warp_count;k++){
  ZoneWarp*wp=&a->warps[k];
  if(wp->failed||wp->group!=m->group||wp->number!=m->number)continue;
  ZoneMap*dest=zone_lookup(a,wp->dest_group,wp->dest_number);
  if(!dest)continue;
  int backtrack=(dest->entered&&m->has_parent&&!m->returned&&
                 dest->group==m->parent_group&&
                 dest->number==m->parent_number);
  if(dest->entered&&(!allow_parent||!backtrack))continue;
  int at=wp->ay*w+wp->ax;
  int d=wp->dir==2?0:wp->dir==1?1:wp->dir==3?2:3;
  if(!seen[at]||m->blocked[at*4+d])continue;
  int priority=dest->entered?1:0;
  if(priority<best_priority||(priority==best_priority&&dist[at]<best_dist)){
   best=k;best_dist=dist[at];best_priority=priority;
  }
 }
 if(best<0)return -1;
 ZoneWarp*wp=&a->warps[best];
 *warp_id=best_dist==0?best:-1;
 if(best_dist==0)return wp->dir==2?0:wp->dir==1?1:wp->dir==3?2:3;
 return first[wp->ay*w+wp->ax];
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
 a->pending_link=-1;a->pending_warp=-1;
 const char*links=getenv("SM_ZONE_CONNECTION_FILE");
 a->explore_links=links&&*links;
 if(a->explore_links){
  int links_ok=zone_load_links(a,links);
  if(links_ok!=1)return links_ok;
 }
 const char*warps=getenv("SM_ZONE_WARP_FILE");
 a->explore_warps=warps&&*warps;
 if(a->explore_warps){
  int warps_ok=zone_load_warps(a,warps);
  if(warps_ok!=1)return warps_ok;
 }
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
  free(m->walked);
 }
}
/* Contour-first; route over verified edges before static hypotheses.
 * Exhaustion never certifies physical perimeter completion. */
static SmContourGrid zone_contour_grid(ZoneMap*m){
 SmContourGrid g={m->width,m->height,m->free_tiles,m->goals,
                  m->visited,m->blocked,m->walked};
 return g;
}
static int zone_choose(ZoneMap*m,int x,int y,int*mode){
 SmContourGrid g=zone_contour_grid(m);
 return sm_contour_choose(&g,x,y,m->heading,mode);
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
    m->entered=1;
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
 /* A door/stair event can make the original SaveBlock1 transiently
  * unreadable. Only the original destination map ID can verify the warp. */
 if((!valid||!m)&&a->pending_warp>=0){
  ZoneWarp*wp=&a->warps[a->pending_warp];
  if(a->invalid==0){
   fprintf(a->log,"%u,WARP_TRANSITION_PENDING,%d,%d,%d,%d,%d,%lu,await_original_map_id\n",
           frame,wp->group,wp->number,wp->x,wp->y,wp->dir,a->attempts);
  }
  if(a->keys){
   a->keys=0;a->phase=3;a->warp_wait=180;
   fprintf(a->log,"%u,INPUT_UP,%d,%d,%d,%d,-1,%lu,mask=0\n",
           frame+1,wp->group,wp->number,wp->ax,wp->ay,a->attempts);
   fflush(a->log);
  }
  if(++a->invalid>=180){
   zone_finish(a,"warp_destination_not_verified",frame,a->last_x,a->last_y);
  }
  return;
 }
 /* The original engine can temporarily expose coordinates outside one
  * MapLayout while executing a cardinal connection. Until a real map ID
  * change is observed, such a frame is NOT proof of an unowned map. Releasing
  * a pressed key must also be recorded for identical stock replay input. */
 if((!valid||!m)&&a->pending_link>=0){
  ZoneLink*l=&a->links[a->pending_link];
  if(a->invalid==0){
   fprintf(a->log,"%u,LINK_TRANSITION_PENDING,%d,%d,%d,%d,%d,%lu,await_original_map_id\n",
           frame,l->group,l->number,l->x,l->y,l->dir,a->attempts);
  }
  if(a->keys){
   a->keys=0;
   a->phase=2;a->phase_left=22;
   fprintf(a->log,"%u,INPUT_UP,%d,%d,%d,%d,-1,%lu,mask=0\n",
           frame+1,l->group,l->number,l->x,l->y,a->attempts);
   fflush(a->log);
  }
  if(++a->invalid>=180){
   zone_finish(a,"link_destination_not_verified",frame,a->last_x,a->last_y);
  }
  return;
 }
 /* The former controller discarded the actual group/number when it first
  * read a position outside the assigned zone and labeled the previous map
  * as FINISHED. This opt-in 180-frame grace records the genuine, read-only
  * candidate but NEVER navigates or captures inside an unowned map. */
 if(a->explore_links&&(!valid||!m)){
  if(a->invalid==0&&a->log){
   fprintf(a->log,"%u,UNOWNED_OR_UNTRUSTED_POSITION,%d,%d,%d,%d,-1,%lu,previous=%d:%d\n",
           frame,valid?g:-1,valid?n:-1,x,y,a->attempts,
           a->current?a->current->group:-1,
           a->current?a->current->number:-1);
   fflush(a->log);
  }
  if(a->keys){
   a->keys=0;a->phase=2;a->phase_left=22;
   fprintf(a->log,"%u,INPUT_UP,%d,%d,%d,%d,-1,%lu,mask=0\n",
           frame+1,a->current?a->current->group:-1,
           a->current?a->current->number:-1,
           a->last_x,a->last_y,a->attempts);
   fflush(a->log);
  }
  if(++a->invalid>=180){
   zone_finish(a,valid?"exited_assigned_zone_after_grace":
                          "untrusted_position_after_grace",
               frame,a->last_x,a->last_y);
  }
  return;
 }
 if(!valid){
  a->keys=0;
  if(++a->invalid>=180)zone_finish(a,"untrusted_position_or_menu",frame,a->last_x,a->last_y);
  return;
 }
 if(a->invalid>0&&a->explore_links&&a->log){
  fprintf(a->log,"%u,OWNED_ZONE_RESUMED,%d,%d,%d,%d,-1,%lu,read_only_recovery\n",
          frame,g,n,x,y,a->attempts);
 }
 a->invalid=0;
 if(!m){zone_finish(a,"exited_assigned_zone",frame,x,y);return;}
 if(m!=a->current){
  fprintf(a->log,"%u,WARP,%d,%d,%d,%d,-1,%lu,destination=%d:%d\n",frame,
          a->current->group,a->current->number,a->last_x,a->last_y,
          a->attempts,g,n);
  if(a->pending_link>=0){
   ZoneLink*l=&a->links[a->pending_link];
   if(l->dest_group==g&&l->dest_number==n){
    fprintf(a->log,"%u,LINK_VERIFIED,%d,%d,%d,%d,%d,%lu,destination=%d:%d\n",
            frame,l->group,l->number,l->x,l->y,l->dir,a->attempts,g,n);
    a->links_verified++;
   }else{
    fprintf(a->log,"%u,LINK_UNEXPECTED,%d,%d,%d,%d,%d,%lu,destination=%d:%d\n",
            frame,l->group,l->number,l->x,l->y,l->dir,a->attempts,g,n);
   }
  }
  a->pending_link=-1;
  if(a->pending_warp>=0){
   ZoneWarp*wp=&a->warps[a->pending_warp];
   if(wp->dest_group==g&&wp->dest_number==n){
    fprintf(a->log,"%u,WARP_VERIFIED,%d,%d,%d,%d,%d,%lu,destination=%d:%d\n",
            frame,wp->group,wp->number,wp->x,wp->y,wp->dir,a->attempts,g,n);
    a->warps_verified++;
   }else{
    fprintf(a->log,"%u,WARP_UNEXPECTED,%d,%d,%d,%d,%d,%lu,destination=%d:%d\n",
            frame,wp->group,wp->number,wp->x,wp->y,wp->dir,a->attempts,g,n);
   }
  }
  a->pending_warp=-1;
  /* Only an ORIGINAL-CORE observed map transition records a navigation
   * parent. This is exploration state, never written to game RAM/save. */
  ZoneMap*previous=a->current;
  if(!m->entered){
   m->has_parent=1;m->parent_group=previous->group;
   m->parent_number=previous->number;
  }else if(previous->has_parent&&!previous->returned&&
           m->group==previous->parent_group&&
           m->number==previous->parent_number){
   previous->returned=1;
   fprintf(a->log,"%u,BACKTRACK_VERIFIED,%d,%d,%d,%d,-1,%lu,parent=%d:%d\n",
           frame,previous->group,previous->number,
           a->last_x,a->last_y,a->attempts,g,n);
  }
  a->transitions++;a->current=m;m->entered=1;a->phase=0;a->keys=0;a->retry=0;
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
  if(a->pending_warp>=0){
   /* A normal in-game door animation can outlast the initial joypad
    * hold. Wait without sending new input, instead of assuming a warp. */
   a->phase=3;a->warp_wait=180;
   return;
  }
  if(x==a->from_x&&y==a->from_y){
   if(++a->retry<3){
    zone_press(a,a->dir,x,y,a->retry==1?11:18,frame);
    return;
   }
   m->blocked[(a->from_y*m->width+a->from_x)*4+a->dir]=1;
   a->blocked++;
   if(a->pending_link>=0){
    a->links[a->pending_link].failed=1;
    a->links_blocked++;
    fprintf(a->log,"%u,LINK_BLOCKED,%d,%d,%d,%d,%d,%lu,three_joypad_attempts\n",
            frame,g,n,x,y,a->dir,a->attempts);
   }
   fprintf(a->log,"%u,BLOCKED,%d,%d,%d,%d,%d,%lu,three_joypad_attempts\n",
           frame,g,n,x,y,a->dir,a->attempts);
  }else{
   a->moved++;
   SmContourGrid grid=zone_contour_grid(m);
   int edge=sm_contour_record(&grid,a->from_x,a->from_y,x,y);
   if(edge>=0)m->heading=a->dir;
   if(edge>0){
    m->contour_edges++;
    fprintf(a->log,"%u,CONTOUR_EDGE_VERIFIED,%d,%d,%d,%d,%d,%lu,from=%d:%d;to=%d:%d\n",
            frame,g,n,x,y,a->dir,a->attempts,a->from_x,a->from_y,x,y);
   }
   fprintf(a->log,"%u,MOVED,%d,%d,%d,%d,%d,%lu,real_ram_displacement\n",
           frame,g,n,x,y,a->dir,a->attempts);
  }
  a->retry=0;
  a->pending_link=-1;
 }
 if(a->phase==3){
  if(--a->warp_wait>0)return;
  if(a->pending_warp>=0){
   ZoneWarp*wp=&a->warps[a->pending_warp];
   wp->failed=1;a->warps_failed++;
   fprintf(a->log,"%u,WARP_NOT_CONFIRMED,%d,%d,%d,%d,%d,%lu,original_map_unchanged\n",
           frame,wp->group,wp->number,wp->x,wp->y,wp->dir,a->attempts);
   a->pending_warp=-1;
  }
  a->phase=0;
 }
 if(a->phase==0){
  int mode=0;
  int direction=zone_choose(m,x,y,&mode);
  int candidate=-1,warp=-1;
  /* First try NEW owned maps by cardinal links or game warp events.
   * Only then backtrack to the last ACTUALLY observed parent map.
   * No virtual transitions, no completion inferred. */
  if(direction<0&&a->explore_links)
   direction=zone_choose_connection(a,m,x,y,&candidate,0);
  if(direction<0&&a->explore_warps)
   direction=zone_choose_warp(a,m,x,y,&warp,0);
  if(direction<0&&a->explore_links)
   direction=zone_choose_connection(a,m,x,y,&candidate,1);
  if(direction<0&&a->explore_warps)
   direction=zone_choose_warp(a,m,x,y,&warp,1);
  if(direction<0){
   /* Diagnostic only: static candidates are NOT evidence of access.
    * Preserve fail-closed termination and never send extra joypad inputs. */
   unsigned links_here=0,links_failed=0,links_entered=0;
   unsigned warps_here=0,warps_failed=0,warps_entered=0;
   for(int i=0;i<a->link_count;i++){
    ZoneLink*l=&a->links[i];
    if(l->group!=g||l->number!=n)continue;
    links_here++;
    if(l->failed)links_failed++;
    ZoneMap*dest=zone_lookup(a,l->dest_group,l->dest_number);
    if(dest&&dest->entered)links_entered++;
   }
   for(int i=0;i<a->warp_count;i++){
    ZoneWarp*wp=&a->warps[i];
    if(wp->group!=g||wp->number!=n)continue;
    warps_here++;
    if(wp->failed)warps_failed++;
    ZoneMap*dest=zone_lookup(a,wp->dest_group,wp->dest_number);
    if(dest&&dest->entered)warps_entered++;
   }
   fprintf(a->log,"%u,EXHAUSTION_DIAGNOSTIC,%d,%d,%d,%d,-1,%lu,links=%u;links_failed=%u;links_dest_entered=%u;warp_approaches=%u;warp_failed=%u;warp_dest_entered=%u\n",
           frame,g,n,x,y,a->attempts,links_here,links_failed,links_entered,
           warps_here,warps_failed,warps_entered);
   fflush(a->log);
   zone_finish(a,"frontier_exhausted_or_unreachable",frame,x,y);return;
  }
  if(a->attempts>=12000){zone_finish(a,"attempt_budget_exceeded",frame,x,y);return;}
  if(mode&&candidate<0&&warp<0){
   const char*kind=mode==SM_CONTOUR_FOLLOW?"CONTOUR_FOLLOW":
       mode==SM_CONTOUR_KNOWN_ROUTE?"CONTOUR_KNOWN_ROUTE":"CONTOUR_STATIC_ROUTE";
   fprintf(a->log,"%u,%s,%d,%d,%d,%d,%d,%lu,planner_only_not_evidence\n",
           frame,kind,g,n,x,y,direction,a->attempts);
  }
  a->pending_link=candidate;a->pending_warp=warp;
  zone_press(a,direction,x,y,warp>=0?14:6,frame);
  if(a->attempts%20==0)fflush(a->log);
 }
}
#endif
