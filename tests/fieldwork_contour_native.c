/* Synthetic geometry only: NO commercial ROM, save or screenshot.
 * Compiles the EXACT contour planner used by the authentic mGBA controller.
 */
#include <assert.h>
#include <stdio.h>
#include <string.h>
#include "research/fieldwork_contour.h"

typedef struct {
 unsigned char free_tiles[160*160],frontier[160*160],visited[160*160];
 unsigned char blocked[160*160*4],walked[160*160*4];
 SmContourGrid grid;
} Fixture;

static void init(Fixture*f,int w,int h) {
 memset(f,0,sizeof(*f));
 f->grid=(SmContourGrid){w,h,f->free_tiles,f->frontier,
                         f->visited,f->blocked,f->walked};
}
static void ring(Fixture*f) {
 init(f,5,5);
 for(int y=1;y<4;y++)for(int x=1;x<4;x++){
  int at=y*5+x;
  f->free_tiles[at]=1;
  f->frontier[at]=(unsigned char)(x==1||x==3||y==1||y==3);
 }
}
static void test_rectangle_continuous() {
 Fixture f;ring(&f);
 int x=1,y=1,heading=3,mode=0,edges=0;
 f.visited[y*5+x]=1;
 for(int i=0;i<8;i++){
  int d=sm_contour_choose(&f.grid,x,y,heading,&mode);
  assert(d>=0&&mode==SM_CONTOUR_FOLLOW);
  int nx=x+sm_cont_dx[d],ny=y+sm_cont_dy[d];
  assert(sm_contour_record(&f.grid,x,y,nx,ny)==1);
  x=nx;y=ny;heading=d;f.visited[y*5+x]=1;edges++;
 }
 assert(edges==8&&x==1&&y==1);
 assert(sm_contour_choose(&f.grid,x,y,heading,&mode)==-1&&mode==0);
}
static void test_blocked_edge_turns_without_fabrication() {
 Fixture f;ring(&f);
 int at=1*5+1,mode=0;
 f.visited[at]=1;
 f.blocked[at*4+3]=1; /* A real joypad attempt has blocked EAST. */
 int d=sm_contour_choose(&f.grid,1,1,3,&mode);
 assert(d==1&&mode==SM_CONTOUR_FOLLOW);
 assert(f.walked[at*4+3]==0); /* Merely planning proves nothing. */
 assert(sm_contour_record(&f.grid,1,1,1,2)==1);
 assert(f.walked[at*4+1]==1);
 assert(sm_contour_record(&f.grid,1,2,1,1)==0); /* Same edge, other way. */
}
static void test_narrow_dead_end_no_ping_pong() {
 Fixture f;init(&f,5,3);
 for(int x=1;x<=3;x++){
  f.free_tiles[5+x]=1;f.frontier[5+x]=1;
 }
 int x=1,mode=0,head=3;
 f.visited[5+x]=1;
 for(int i=0;i<2;i++){
  int d=sm_contour_choose(&f.grid,x,1,head,&mode);
  assert(d==3&&mode==SM_CONTOUR_FOLLOW);
  assert(sm_contour_record(&f.grid,x,1,x+1,1)==1);
  x++;head=d;f.visited[5+x]=1;
 }
 assert(sm_contour_choose(&f.grid,x,1,head,&mode)==-1);
}
static void test_static_reposition_to_disconnected_frontier() {
 Fixture f;init(&f,5,3);
 for(int x=1;x<=3;x++)f.free_tiles[5+x]=1;
 f.frontier[5+1]=f.frontier[5+3]=1;
 f.visited[5+1]=1;
 int mode=0;
 assert(sm_contour_choose(&f.grid,1,1,-1,&mode)==3);
 assert(mode==SM_CONTOUR_STATIC_ROUTE);
 assert(sm_contour_record(&f.grid,1,1,2,1)==0);
 f.visited[5+2]=1;
 assert(sm_contour_choose(&f.grid,2,1,3,&mode)==3);
 assert(sm_contour_record(&f.grid,2,1,3,1)==0);
 f.visited[5+3]=1;
 assert(sm_contour_choose(&f.grid,3,1,3,&mode)==-1);
}
static void test_known_route_precedes_shorter_unverified_shortcut() {
 Fixture f;init(&f,7,5);
 for(int y=0;y<5;y++)for(int x=0;x<7;x++)
  f.free_tiles[y*7+x]=1;
 /* Source frontier and a second frontier with one unwalked border arc. */
 f.frontier[1*7+1]=f.frontier[1*7+4]=f.frontier[2*7+4]=1;
 for(int i=0;i<35;i++)f.visited[i]=1;
 /* A verified route from (1,1) to (4,1) via a detour. */
 assert(sm_contour_record(&f.grid,1,1,1,2)==0);
 assert(sm_contour_record(&f.grid,1,2,2,2)==0);
 assert(sm_contour_record(&f.grid,2,2,3,2)==0);
 assert(sm_contour_record(&f.grid,3,2,4,2)==0);
 /* (4,2) already connects to (4,1) by an untraversed frontier arc. */
 int mode=0;
 int d=sm_contour_choose(&f.grid,1,1,-1,&mode);
 assert(d==1&&mode==SM_CONTOUR_KNOWN_ROUTE);
}
static void test_invalid_displacement_cannot_create_evidence() {
 Fixture f;ring(&f);
 int at=1*5+1;
 assert(sm_contour_record(&f.grid,1,1,3,1)==-1);
 assert(sm_contour_record(&f.grid,1,1,2,2)==-1);
 assert(sm_contour_record(&f.grid,1,1,1,1)==-1);
 assert(sm_contour_record(&f.grid,1,1,-1,1)==-1);
 assert(sm_contour_record(&f.grid,1,1,1,0)==-1);
 for(int d=0;d<4;d++)assert(f.walked[at*4+d]==0);
}
static void test_large_map_bounded_bfs() {
 Fixture f;init(&f,160,160);
 memset(f.free_tiles,1,160*160);
 f.frontier[159*160+159]=1;
 int mode=0;
 int d=sm_contour_choose(&f.grid,80,80,-1,&mode);
 assert(d>=0&&d<4&&mode==SM_CONTOUR_STATIC_ROUTE);
}
int main(void) {
 test_rectangle_continuous();
 test_blocked_edge_turns_without_fabrication();
 test_narrow_dead_end_no_ping_pong();
 test_static_reposition_to_disconnected_frontier();
 test_known_route_precedes_shorter_unverified_shortcut();
 test_invalid_displacement_cannot_create_evidence();
 test_large_map_bounded_bfs();
 puts("contour planner: 7 ROM-free native regression tests PASS");
 return 0;
}
