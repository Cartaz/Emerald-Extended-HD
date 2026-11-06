/* ROM-free, bounded contour-first routing for original BPEI joypad navigation.
 *
 * This is a planner, never a source of observations. "Walked" edges are
 * populated only after the original mGBA core confirms adjacent positions.
 * Static free/frontier tiles are hypotheses; no completeness claim follows
 * from exhausting this search.
 */
#ifndef SMERALDO_FIELDWORK_CONTOUR_H
#define SMERALDO_FIELDWORK_CONTOUR_H

#define SM_CONTOUR_MAX_CELLS 25600
#define SM_CONTOUR_FOLLOW 1
#define SM_CONTOUR_KNOWN_ROUTE 2
#define SM_CONTOUR_STATIC_ROUTE 3

/* Original fieldwork controller direction order: N, S, W, E. */
static const int sm_cont_dx[4] = {0, 0, -1, 1};
static const int sm_cont_dy[4] = {-1, 1, 0, 0};
static const int sm_cont_left[4] = {2, 3, 1, 0};
static const int sm_cont_right[4] = {3, 2, 0, 1};
static const int sm_cont_reverse[4] = {1, 0, 3, 2};

typedef struct {
 int width, height;
 const unsigned char *free_tiles, *frontier, *visited, *blocked;
 unsigned char *walked; /* Directed edges confirmed by real cardinal movement. */
} SmContourGrid;

static int sm_contour_ok(const SmContourGrid *g) {
 return g && g->width>0 && g->height>0 && g->width<=160 &&
  g->height<=160 && g->free_tiles && g->frontier && g->visited &&
  g->blocked && g->walked;
}
static int sm_contour_neighbor(const SmContourGrid *g, int at, int dir) {
 if(dir<0||dir>3)return -1;
 int x=at%g->width+sm_cont_dx[dir];
 int y=at/g->width+sm_cont_dy[dir];
 if(x<0||y<0||x>=g->width||y>=g->height)return -1;
 int next=y*g->width+x;
 if(!g->free_tiles[next]||g->blocked[at*4+dir])return -1;
 return next;
}
/* A side is a static wall hypothesis, NOT proof of a real collision. */
static int sm_contour_wall(const SmContourGrid *g,int at,int dir) {
 int x=at%g->width+sm_cont_dx[dir];
 int y=at/g->width+sm_cont_dy[dir];
 if(x<0||y<0||x>=g->width||y>=g->height)return 1;
 return !g->free_tiles[y*g->width+x];
}
static int sm_contour_open_edge(const SmContourGrid *g,int at,int dir) {
 int next=sm_contour_neighbor(g,at,dir);
 return next>=0 && g->frontier[at] && g->frontier[next] &&
  !g->walked[at*4+dir] &&
  !g->walked[next*4+sm_cont_reverse[dir]];
}
static int sm_contour_has_open_edge(const SmContourGrid *g,int at) {
 if(!g->frontier[at])return 0;
 for(int d=0;d<4;d++)if(sm_contour_open_edge(g,at,d))return 1;
 return 0;
}
/* Follow the next as-yet-untraversed adjacent frontier segment first.
 * Left-hand wall contact favors a stable orientation, including concave
 * corners; the second pass covers narrow/ambiguous static geometry.
 */
static int sm_contour_local(const SmContourGrid *g,int at,int heading) {
 if(!g->frontier[at])return -1;
 int order[4]={3,1,2,0};
 if(heading>=0&&heading<4){
  order[0]=sm_cont_left[heading];
  order[1]=heading;
  order[2]=sm_cont_right[heading];
  order[3]=sm_cont_reverse[heading];
 }
 for(int pass=0;pass<2;pass++){
  for(int i=0;i<4;i++){
   int d=order[i];
   if(!sm_contour_open_edge(g,at,d))continue;
   int next=sm_contour_neighbor(g,at,d);
   if(pass==0 && !sm_contour_wall(g,at,sm_cont_left[d]) &&
      !sm_contour_wall(g,next,sm_cont_left[d]))continue;
   return d;
  }
 }
 return -1;
}
/* Route to another unvisited frontier coordinate OR an untraversed
 * contour edge. Prefer confirmed directed movement edges; only if those
 * cannot reach a new boundary segment use speculative ROM-static routes.
 */
static int sm_contour_route(const SmContourGrid *g,int root,int known_only) {
 int queue[SM_CONTOUR_MAX_CELLS],first[SM_CONTOUR_MAX_CELLS];
 unsigned char seen[SM_CONTOUR_MAX_CELLS]={0};
 int head=0,count=1;
 queue[0]=root;seen[root]=1;first[root]=-1;
 while(head<count){
  int at=queue[head++];
  if(at!=root && g->frontier[at] &&
     (!g->visited[at] || sm_contour_has_open_edge(g,at)))
   return first[at];
  for(int d=0;d<4;d++){
   int next=sm_contour_neighbor(g,at,d);
   if(next<0||seen[next]||(known_only&&!g->walked[at*4+d]))
    continue;
   seen[next]=1;first[next]=at==root?d:first[at];
   queue[count++]=next; /* <= width * height <= 25600 */
  }
 }
 return -1;
}
static int sm_contour_choose(const SmContourGrid *g,int x,int y,
                              int heading,int *mode) {
 if(mode)*mode=0;
 if(!sm_contour_ok(g)||x<0||y<0||x>=g->width||y>=g->height)
  return -1;
 int root=y*g->width+x;
 if(!g->free_tiles[root])return -1;
 int d=sm_contour_local(g,root,heading);
 if(d>=0){if(mode)*mode=SM_CONTOUR_FOLLOW;return d;}
 d=sm_contour_route(g,root,1);
 if(d>=0){if(mode)*mode=SM_CONTOUR_KNOWN_ROUTE;return d;}
 d=sm_contour_route(g,root,0);
 if(d>=0){if(mode)*mode=SM_CONTOUR_STATIC_ROUTE;return d;}
 return -1;
}
/* Record a real, one-tile original-core displacement. An edge observed in
 * either orientation counts only once toward border coverage. No movement,
 * diagonal displacement or inferred collision can mark a contour edge.
 * Returns -1 invalid, 0 valid movement not a new contour edge,
 * 1 newly verified boundary edge.
 */
static int sm_contour_record(SmContourGrid *g,int from_x,int from_y,
                             int to_x,int to_y) {
 if(!sm_contour_ok(g)||from_x<0||from_y<0||
    from_x>=g->width||from_y>=g->height||
    to_x<0||to_y<0||to_x>=g->width||to_y>=g->height)
  return -1;
 int dir=-1;
 for(int d=0;d<4;d++)
  if(to_x-from_x==sm_cont_dx[d]&&to_y-from_y==sm_cont_dy[d])
   {dir=d;break;}
 if(dir<0)return -1;
 int from=from_y*g->width+from_x,to=to_y*g->width+to_x;
 if(!g->free_tiles[from]||!g->free_tiles[to])return -1;
 int is_new=g->frontier[from]&&g->frontier[to]&&
  !g->walked[from*4+dir]&&!g->walked[to*4+sm_cont_reverse[dir]];
 g->walked[from*4+dir]=1;
 return is_new;
}
#endif
