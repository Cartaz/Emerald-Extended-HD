/* SPDX-License-Identifier: MPL-2.0
 * Automated, read-only exploration controller for a personal BPEI ROM.
 * Never writes EWRAM, collision, save memory, or player coordinates.
 * Drives the ORIGINAL mGBA core solely through standard joypad inputs.
 * Static collision is ONLY a navigation hint; every step must be confirmed.
 */
#ifndef SMERALDO_FIELDWORK_AUTO_H
#define SMERALDO_FIELDWORK_AUTO_H
#include <mgba/core/core.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
enum { SM_AUTO_W=20,SM_AUTO_CELLS=400,SM_AUTO_DIRS=4 };
typedef struct {
 int enabled,started,done,group,number,width,height;
 unsigned char free_map[SM_AUTO_CELLS],goal[SM_AUTO_CELLS],visited[SM_AUTO_CELLS];
 unsigned char blocked[SM_AUTO_CELLS][SM_AUTO_DIRS];
 int seen_frames,phase,phase_frames,keys,dir,from_x,from_y,retries,recovery_rounds;
 int menu_rounds,menu_pulses,last_x,last_y,priority_east;
 unsigned long unknown_state_frames;
 unsigned long frames,attempts,succeeded,failed,visited_goals,warps,unexpected;
 char reason[64];
 FILE *log;
} SmAuto;
static const int sm_dx[4]={0,0,-1,1},sm_dy[4]={-1,1,0,0},sm_mask[4]={64,128,32,16};
/* Real controls: B cancels an action, RIGHT+DOWN navigate to RUN, A confirms.
 * Other A presses advance text/action prompts. No memory patching. */
static int sm_menu_key(int pulse){
 static const int seq[]={2,16,128,1,1,1,1,1};
 return seq[(unsigned)pulse%8u];
}
static int sm_auto_pos(struct mCore *core,int *g,int *n,int *x,int *y){
 if(!core||!core->busRead8||!core->busRead32)return 0;
 /* Verified on original Italian BPEI, November 2 2026:
  * gSaveBlock1Ptr is stored at IWRAM 0x03005D8C. The referred EWRAM
  * SaveBlock1 structure moves during a real wild encounter (offsets
  * 0, -12, +40 observed). Never trust the old physical RAM address. */
 const uint32_t base=core->busRead32(core,0x03005d8cu);
 if(base<0x020259b8u||base>0x02025ab8u||((base-0x02000000u)&3u))return 0;
 unsigned px=core->busRead8(core,base)|((unsigned)core->busRead8(core,base+1)<<8);
 unsigned py=core->busRead8(core,base+2)|((unsigned)core->busRead8(core,base+3)<<8);
 unsigned pg=core->busRead8(core,base+4),pn=core->busRead8(core,base+5);
 if(px>=160||py>=160||pg>=34||pn>=80)return 0;
 *g=(int)pg;*n=(int)pn;*x=(int)px;*y=(int)py;
 return 1;
}
static int sm_auto_init(SmAuto *a,const char*target,const char *csv,const char*logfile){
 memset(a,0,sizeof(*a));
 if(!target||sscanf(target,"%d:%d",&a->group,&a->number)!=2)return 0;
 if(!((a->group==0&&a->number==9)||(a->group==0&&a->number==16)))return -1;
 a->width=20;a->height=20;a->enabled=1;
 const char *priority=getenv("SM_AUTO_PRIORITY");
 a->priority_east=priority && !strcmp(priority,"east");
 FILE *f=fopen(csv,"r");if(!f)return -2;
 char line[128];if(!fgets(line,sizeof line,f)){fclose(f);return -3;}
 int total=0,candidates=0;
 while(fgets(line,sizeof line,f)){
  int g,n,x,y,collision,frontier;
  if(sscanf(line,"%d,%d,%d,%d,%d,%d",&g,&n,&x,&y,&collision,&frontier)!=6){
   fclose(f);return -4;
  }
  if(g!=a->group||n!=a->number)continue;
  if(x<0||x>=20||y<0||y>=20||collision<0||collision>3||frontier<0||frontier>1){
   fclose(f);return -5;
  }
  const int index=y*20+x;
  a->free_map[index]=(unsigned char)(collision==0);
  a->goal[index]=(unsigned char)(frontier!=0 && collision==0);
  candidates+=a->goal[index];total++;
 }
 fclose(f);
 if(total!=400||candidates<20)return -6;
 a->log=fopen(logfile,"w");if(!a->log)return -7;
 fputs("frame,event,group,number,x,y,direction,attempt,detail\n",a->log);
 fprintf(a->log,"0,INIT,%d,%d,-1,-1,-1,0,frontier_candidates=%d\n",a->group,a->number,candidates);
 fflush(a->log);
 return 1;
}
static int sm_auto_target_live(const SmAuto*a,struct mCore *core){
 int g,n,x,y;
 return a->enabled && sm_auto_pos(core,&g,&n,&x,&y) &&
        g==a->group && n==a->number;
}
static void sm_auto_finish(SmAuto*a,const char*reason,unsigned frame,int x,int y){
 if(a->done)return;
 a->done=1;a->keys=0;
 snprintf(a->reason,sizeof(a->reason),"%s",reason);
 if(a->log){
  fprintf(a->log,"%u,FINISHED,%d,%d,%d,%d,-1,%lu,%s\n",frame,a->group,a->number,x,y,a->attempts,reason);
  fflush(a->log);
 }
 fprintf(stderr,"AUTO_DONE target=%d:%d reason=%s steps=%lu blocked=%lu goal=%lu warp=%lu unknown_frames=%lu\n",
         a->group,a->number,reason,a->succeeded,a->failed,a->visited_goals,a->warps,
         a->unknown_state_frames);
}
static int sm_auto_choose(SmAuto*a,int x,int y){
 int root=y*a->width+x,q[SM_AUTO_CELLS],prev[SM_AUTO_CELLS],dirs[SM_AUTO_CELLS];
 unsigned char queued[SM_AUTO_CELLS]={0};
 int read=0,count=1;
 q[0]=root;queued[root]=1;prev[root]=-1;dirs[root]=-1;
 int goal=-1;
 while(read<count){
  int cur=q[read++];
  if(a->goal[cur]&&!a->visited[cur]){
     /* Route 101 north/south borders lead to different live maps. Defer
      * these exit cells until all other exterior positions were probed. */
     int y=cur/20;
     if(!(a->group==0 && a->number==16 && (y==0||y==19)) &&
        !(a->priority_east && cur%20<10)){
        goal=cur;break;
     }
  }
  for(int d=0;d<4;d++){
   int nx=cur%20+sm_dx[d],ny=cur/20+sm_dy[d],next=ny*20+nx;
   if(nx<0||ny<0||nx>=20||ny>=20||a->blocked[cur][d])continue;
   if(!a->free_map[next]||queued[next])continue;
   queued[next]=1;prev[next]=cur;dirs[next]=d;q[count++]=next;
  }
 }
 if(goal<0 && a->priority_east){
    a->priority_east=0;
    fprintf(a->log,"0,PRIORITY_SWITCH,%d,%d,%d,%d,-1,%lu,east_frontier_exhausted\n",
            a->group,a->number,x,y,a->attempts);
    return sm_auto_choose(a,x,y);
 }
 if(goal<0){
   /* Revisit connection exits only after the safe frontier is exhausted.
    * Record one actual warp; do not claim all exit-lane tiles visited. */
   for(int i=0;i<count;i++){
     int candidate=q[i],y=candidate/20;
     if(a->goal[candidate]&&!a->visited[candidate] &&
        (a->group!=0||a->number!=16||y==0||y==19)){
        goal=candidate;break;
     }
   }
   if(goal<0)return -1;
 }
 int at=goal;
 while(prev[at]>=0&&prev[at]!=root)at=prev[at];
 if(prev[at]<0)return -1;
 return dirs[at];
}
static void sm_auto_press(SmAuto*a,int dir,int x,int y,int frames,unsigned frame){
 a->dir=dir;a->from_x=x;a->from_y=y;
 a->keys=sm_mask[dir];a->phase=1;a->phase_frames=frames;
 a->attempts++;
 if(a->log)fprintf(a->log,"%u,INPUT_DOWN,%d,%d,%d,%d,%d,%lu,mask=%d\n",
                   frame+1,a->group,a->number,x,y,dir,a->attempts,sm_mask[dir]);
}
static void sm_auto_tick(SmAuto*a,struct mCore *core,unsigned frame){
 if(!a->enabled||a->done)return;
 int g=0,n=0,x=-1,y=-1;
 int valid=sm_auto_pos(core,&g,&n,&x,&y);
 a->frames++;
 if(!valid){
    if(!a->started){a->seen_frames=0;return;}
    a->unknown_state_frames++;
    if(a->menu_rounds>=4){
       sm_auto_finish(a,"position_untrusted_during_menu",frame,a->last_x,a->last_y);
       return;
    }
    /* Genuine battles/menus can temporarily invalidate empirical EWRAM
     * positions. Keep pressing only A, NEVER infer player movement. */
    if(a->phase!=3 && a->phase!=4){
       a->menu_rounds++;a->menu_pulses=0;
       a->phase=3;a->phase_frames=5;a->keys=sm_menu_key(0);
       fprintf(a->log,"%u,POSITION_UNKNOWN,%d,%d,%d,%d,-1,%lu,menu_probe=%d\n",
               frame,a->group,a->number,a->last_x,a->last_y,a->attempts,a->menu_rounds);
       fprintf(a->log,"%u,INPUT_DOWN,%d,%d,%d,%d,-1,%lu,mask=%d\n",
               frame+1,a->group,a->number,a->last_x,a->last_y,a->attempts,
               a->keys);
    }
    g=a->group;n=a->number;x=a->last_x;y=a->last_y;
 }
 if(!a->started){
  if(g==a->group&&n==a->number&&x>=0&&x<20&&y>=0&&y<20){
    a->seen_frames++;
    if(a->seen_frames>=16){
      a->started=1;a->keys=0;a->phase=0;
      fprintf(a->log,"%u,INPUT_UP,%d,%d,%d,%d,-1,0,mask=0\n",
              frame+1,g,n,x,y);
      a->visited[y*20+x]=1;
      if(a->goal[y*20+x])a->visited_goals++;
      a->last_x=x;a->last_y=y;
      fprintf(a->log,"%u,START,%d,%d,%d,%d,-1,0,real_ewram_position\n",frame,g,n,x,y);
      fflush(a->log);
      fprintf(stderr,"AUTO_START target=%d:%d position=%d:%d frame=%u\n",g,n,x,y,frame);
    }
  }else a->seen_frames=0;
  return;
 }
 if(g!=a->group||n!=a->number){
   a->warps++;
   fprintf(a->log,"%u,WARP,%d,%d,%d,%d,%d,%lu,destination=%d:%d\n",
           frame,a->group,a->number,a->from_x,a->from_y,a->dir,a->attempts,g,n);
   sm_auto_finish(a,"map_transition",frame,x,y);
   return;
 }
 if(x<0||x>=20||y<0||y>=20){
   sm_auto_finish(a,"untrusted_position",frame,x,y);return;
 }
 if(valid){a->last_x=x;a->last_y=y;}
 int cell=y*20+x;
 if(valid&&!a->visited[cell]){
   a->visited[cell]=1;
   if(a->goal[cell])a->visited_goals++;
 }
 if(a->phase==3){
   if(--a->phase_frames<=0){
      a->keys=0;a->phase=4;a->phase_frames=16;
      fprintf(a->log,"%u,INPUT_UP,%d,%d,%d,%d,-1,%lu,mask=0\n",
              frame+1,g,n,x,y,a->attempts);
   }
   return;
 }
 if(a->phase==4){
   if(--a->phase_frames>0)return;
   a->menu_pulses++;
   if(a->menu_pulses<48){
      a->phase=3;a->phase_frames=5;a->keys=sm_menu_key(a->menu_pulses);
      fprintf(a->log,"%u,INPUT_DOWN,%d,%d,%d,%d,-1,%lu,mask=%d\n",
              frame+1,g,n,x,y,a->attempts,a->keys);
      return;
   }
   a->phase=0;a->keys=0;
   memset(a->blocked,0,sizeof(a->blocked));
   fprintf(a->log,"%u,MENU_RECOVERED_ATTEMPT,%d,%d,%d,%d,-1,%lu,48_real_A_inputs\n",
           frame,g,n,x,y,a->attempts);
 }
 if(a->phase==1){
   if(--a->phase_frames<=0){
      a->keys=0;a->phase=2;a->phase_frames=22;
      fprintf(a->log,"%u,INPUT_UP,%d,%d,%d,%d,-1,%lu,mask=0\n",
              frame+1,g,n,x,y,a->attempts);
   }
   return;
 }
 if(a->phase==2){
   if(--a->phase_frames>0)return;
   a->phase=0;a->keys=0;
   int intended_x=a->from_x+sm_dx[a->dir],intended_y=a->from_y+sm_dy[a->dir];
   if(x==a->from_x&&y==a->from_y){
      a->retries++;
      if(a->retries<3){
        fprintf(a->log,"%u,RETRY,%d,%d,%d,%d,%d,%lu,key_hold_increased\n",
                frame,g,n,x,y,a->dir,a->attempts);
        sm_auto_press(a,a->dir,x,y,a->retries==1?11:18,frame);
        return;
      }
      a->blocked[a->from_y*20+a->from_x][a->dir]=1;
      a->failed++;
      fprintf(a->log,"%u,BLOCKED,%d,%d,%d,%d,%d,%lu,three_actual_input_attempts\n",
              frame,g,n,x,y,a->dir,a->attempts);
   }else{
      a->succeeded++;
      fprintf(a->log,"%u,MOVED,%d,%d,%d,%d,%d,%lu,%s\n",frame,g,n,x,y,a->dir,
              a->attempts,(x==intended_x&&y==intended_y)?"expected_adjacent":"actual_displacement_replan");
      if(x!=intended_x||y!=intended_y)a->unexpected++;
   }
   if(a->log&&a->attempts%20==0)fflush(a->log);
   a->retries=0;
 }
 if(a->phase==0){
   if(!valid){
     if(a->menu_rounds<4){
        a->menu_rounds++;a->menu_pulses=0;
        a->phase=3;a->phase_frames=5;a->keys=sm_menu_key(0);
        fprintf(a->log,"%u,INPUT_DOWN,%d,%d,%d,%d,-1,%lu,mask=%d\n",
                frame+1,g,n,x,y,a->attempts,a->keys);
        return;
     }
     sm_auto_finish(a,"unverified_battle_or_dialogue",frame,x,y);return;
   }
   int d=sm_auto_choose(a,x,y);
   if(d<0 && a->failed>0 && a->recovery_rounds<2){
      /* Dynamic objects/brief cutscenes can invalidate one movement probe.
       * Re-test previously blocked joypad edges after other routes exhausted.
       * These are new REAL inputs, never collision or coordinate edits. */
      a->recovery_rounds++;
      memset(a->blocked,0,sizeof(a->blocked));
      fprintf(a->log,"%u,REPROBE,%d,%d,%d,%d,-1,%lu,recovery_round=%d\n",
              frame,g,n,x,y,a->attempts,a->recovery_rounds);
      d=sm_auto_choose(a,x,y);
   }
   if(d<0 && a->failed>0 && a->menu_rounds<2){
      /* In Route 101, random encounters/battle menus leave position static.
       * The ONLY intervention is 48 normal A-button presses. Never change RAM. */
      a->menu_rounds++;
      a->menu_pulses=0;a->phase=3;a->phase_frames=5;a->keys=sm_menu_key(0);
      fprintf(a->log,"%u,MENU_RECOVERY_START,%d,%d,%d,%d,-1,%lu,round=%d\n",
              frame,g,n,x,y,a->attempts,a->menu_rounds);
      fprintf(a->log,"%u,INPUT_DOWN,%d,%d,%d,%d,-1,%lu,mask=%d\n",
              frame+1,g,n,x,y,a->attempts,a->keys);
      return;
   }
   if(d<0){sm_auto_finish(a,"frontier_exhausted_or_unreachable",frame,x,y);return;}
   sm_auto_press(a,d,x,y,5,frame);
   if(a->attempts>=15000){sm_auto_finish(a,"attempt_budget_exceeded",frame,x,y);return;}
 }
}
static void sm_auto_close(SmAuto*a){
 if(a->log){fflush(a->log);fclose(a->log);a->log=NULL;}
}
#endif
