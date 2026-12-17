/* Synthetic original-core pointer/position tests. No ROM, secret, or save. */
#include <assert.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>
#include "../research/fieldwork_zone_autopilot.h"

#define FAKE_SAVE_PTR 0x020259b8u
static uint8_t fake_save[6];

static uint32_t fake_read8(struct mCore *core, uint32_t address) {
 (void)core;
 if(address>=FAKE_SAVE_PTR&&address<FAKE_SAVE_PTR+sizeof(fake_save))
  return fake_save[address-FAKE_SAVE_PTR];
 return 0;
}
static uint32_t fake_read32(struct mCore *core, uint32_t address) {
 (void)core;
 return address==0x03005d8cu?FAKE_SAVE_PTR:0;
}
static void fake_position(int group,int number,int x,int y) {
 fake_save[0]=(uint8_t)x;fake_save[1]=(uint8_t)(x>>8);
 fake_save[2]=(uint8_t)y;fake_save[3]=(uint8_t)(y>>8);
 fake_save[4]=(uint8_t)group;fake_save[5]=(uint8_t)number;
}
static void initialize(struct mCore *core,ZoneAuto *agent) {
 memset(core,0,sizeof(*core));core->busRead8=fake_read8;core->busRead32=fake_read32;
 memset(agent,0,sizeof(*agent));agent->enabled=agent->started=1;
 agent->activation=0;agent->log=tmpfile();assert(agent->log);
 agent->count=2;agent->current=&agent->maps[0];agent->maps[0].entered=1;
 for(int k=0;k<2;k++){
  ZoneMap*m=&agent->maps[k];
  m->group=0;m->number=k==0?9:16;m->width=20;m->height=20;
  m->free_tiles=malloc(400);m->goals=calloc(400,1);
  m->visited=calloc(400,1);m->blocked=calloc(400*4,1);
  m->walked=calloc(400*4,1);m->heading=-1;
  assert(m->free_tiles&&m->goals&&m->visited&&m->blocked&&m->walked);
  memset(m->free_tiles,1,400);
 }
 agent->pending_link=0;agent->pending_warp=-1;agent->link_count=1;
 agent->links[0]=(ZoneLink){0,9,0,16,2,10,0,0};
 agent->keys=64;agent->dir=0;
 agent->from_x=10;agent->from_y=0;agent->last_x=10;agent->last_y=0;
 agent->phase=1;agent->phase_left=6;agent->attempts=1;
}
static int trace_contains(FILE*stream,const char*event) {
 fflush(stream);
 long offset=ftell(stream);assert(offset>=0);
 rewind(stream);
 int found=0;char line[256];
 while(fgets(line,sizeof(line),stream)){
  if(strstr(line,event)){found=1;break;}
 }
 clearerr(stream);
 assert(fseek(stream,offset,SEEK_SET)==0);
 return found;
}
static void test_transitional_outside_layout_confirms_only_real_target(void) {
 struct mCore core;ZoneAuto agent;
 initialize(&core,&agent);
 /* Valid SaveBlock1 fields but Y is OUTSIDE layout height, as may occur
  * at a genuine cardinal connection boundary. Never certify prematurely. */
 fake_position(0,9,10,20);
 zone_tick(&agent,&core,500);
 assert(!agent.done&&agent.invalid==1&&agent.keys==0);
 assert(agent.pending_link==0&&agent.phase==2&&agent.links_verified==0);
 assert(trace_contains(agent.log,"LINK_TRANSITION_PENDING"));
 assert(trace_contains(agent.log,"INPUT_UP"));
 /* The first actual destination ID observed by the simulated mCore. */
 fake_position(0,16,10,18);
 zone_tick(&agent,&core,501);
 assert(agent.links_verified==1);
 assert(agent.current==&agent.maps[1]&&agent.maps[1].entered);
 assert(trace_contains(agent.log,"LINK_VERIFIED"));
 zone_close(&agent);
}
static void test_unverified_connection_times_out_without_fake_warp(void) {
 struct mCore core;ZoneAuto agent;initialize(&core,&agent);
 fake_position(0,9,10,20);
 for(unsigned frame=500;frame<680;frame++)zone_tick(&agent,&core,frame);
 assert(agent.done&&strcmp(agent.reason,"link_destination_not_verified")==0);
 assert(agent.links_verified==0);
 assert(!trace_contains(agent.log,"LINK_VERIFIED"));
 zone_close(&agent);
}
static void test_no_connection_does_not_obscure_unowned_map(void) {
 struct mCore core;ZoneAuto agent;initialize(&core,&agent);
 agent.pending_link=-1;
 fake_position(0,9,10,20);
 zone_tick(&agent,&core,500);
 assert(agent.done&&strcmp(agent.reason,"exited_assigned_zone")==0);
 assert(agent.links_verified==0);
 zone_close(&agent);
}
static void test_unowned_royally_unverified_map_waits_without_input(void) {
 struct mCore core;ZoneAuto agent;initialize(&core,&agent);
 agent.pending_link=-1;agent.explore_links=1;
 fake_position(0,0,3,2); /* Petalburg City is not a Z01-owned map */
 zone_tick(&agent,&core,500);
 assert(!agent.done&&agent.invalid==1&&agent.keys==0);
 assert(trace_contains(agent.log,"UNOWNED_OR_UNTRUSTED_POSITION"));
 assert(trace_contains(agent.log,"500,UNOWNED_OR_UNTRUSTED_POSITION,0,0,3,2"));
 assert(!trace_contains(agent.log,"LINK_VERIFIED"));
 for(unsigned frame=501;frame<680;frame++)zone_tick(&agent,&core,frame);
 assert(agent.done);
 assert(strcmp(agent.reason,"exited_assigned_zone_after_grace")==0);
 assert(agent.links_verified==0);
 zone_close(&agent);
}
static void test_unowned_transient_can_return_to_verified_zone(void) {
 struct mCore core;ZoneAuto agent;initialize(&core,&agent);
 agent.pending_link=-1;agent.explore_links=1;
 fake_position(0,0,3,2);
 for(unsigned frame=500;frame<530;frame++)zone_tick(&agent,&core,frame);
 assert(agent.invalid==30&&!agent.done&&agent.keys==0);
 /* A real owned map returns without teleports or forced memory changes. */
 fake_position(0,16,9,9);
 /* Keep one reachable unvisited goal; the controller is allowed to finish
  * immediately if its current map genuinely has no other goal. */
 agent.maps[1].goals[9*20+10]=1;
 zone_tick(&agent,&core,530);
 assert(!agent.done&&agent.invalid==0);
 assert(agent.current==&agent.maps[1]);
 assert(trace_contains(agent.log,"OWNED_ZONE_RESUMED"));
 assert(trace_contains(agent.log,"WARP"));
 zone_close(&agent);
}
static void test_original_warp_approach_needs_real_destination_map_id(void) {
 struct mCore core;ZoneAuto agent;initialize(&core,&agent);
 agent.pending_link=-1;agent.pending_warp=-1;agent.explore_warps=1;
 agent.warp_count=1;
 agent.warps[0]=(ZoneWarp){0,9,0,16,0,10,0,10,1,2,0,0};
 int selected=-1;
 assert(zone_choose_warp(&agent,&agent.maps[0],10,1,&selected,0)==0);
 assert(selected==0);
 agent.pending_warp=selected;
 fake_position(0,16,9,9);
 zone_tick(&agent,&core,500);
 assert(agent.warps_verified==1&&agent.pending_warp==-1);
 assert(trace_contains(agent.log,"WARP_VERIFIED"));
 zone_close(&agent);
}
static void test_original_warp_timeout_never_fakes_a_door(void) {
 struct mCore core;ZoneAuto agent;initialize(&core,&agent);
 agent.pending_link=-1;agent.pending_warp=0;agent.explore_warps=1;
 agent.warp_count=1;
 agent.warps[0]=(ZoneWarp){0,9,0,16,0,10,0,10,1,2,0,0};
 agent.phase=2;agent.phase_left=1;agent.keys=0;
 fake_position(0,9,10,1);
 for(unsigned frame=500;frame<681;frame++)zone_tick(&agent,&core,frame);
 assert(agent.warps_verified==0&&agent.warps_failed==1);
 assert(agent.warps[0].failed==1);
 assert(trace_contains(agent.log,"WARP_NOT_CONFIRMED"));
 assert(!trace_contains(agent.log,"WARP_VERIFIED"));
 zone_close(&agent);
}
static void test_invalid_door_approach_does_not_create_verified_warp(void) {
 struct mCore core;ZoneAuto agent;initialize(&core,&agent);
 agent.explore_warps=1;agent.warp_count=1;
 agent.warps[0]=(ZoneWarp){0,9,0,16,0,10,0,10,1,2,0,1};
 agent.maps[0].blocked[(1*20+10)*4+0]=1;
 int candidate=-1;
 assert(zone_choose_warp(&agent,&agent.maps[0],10,1,&candidate,0)==-1);
 assert(candidate==-1&&agent.warps_verified==0);
 zone_close(&agent);
}
static void test_only_original_parent_can_be_revisited_after_new_targets(void) {
 struct mCore core;ZoneAuto agent;initialize(&core,&agent);
 ZoneMap*child=&agent.maps[0];ZoneMap*parent=&agent.maps[1];
 child->has_parent=1;child->parent_group=0;child->parent_number=16;
 parent->entered=1;
 agent.explore_warps=1;agent.warp_count=1;
 agent.warps[0]=(ZoneWarp){0,9,0,16,0,10,0,10,1,2,0,0};
 int chosen=-1;
 assert(zone_choose_warp(&agent,child,10,1,&chosen,0)==-1);
 assert(chosen==-1);
 assert(zone_choose_warp(&agent,child,10,1,&chosen,1)==0);
 assert(chosen==0);
 /* A parent is not "returned" merely for choosing its static record. */
 assert(!child->returned);
 agent.pending_link=-1;agent.pending_warp=0;
 fake_position(0,16,9,9);
 zone_tick(&agent,&core,700);
 assert(child->returned);
 assert(trace_contains(agent.log,"BACKTRACK_VERIFIED"));
 assert(trace_contains(agent.log,"WARP_VERIFIED"));
 chosen=-1;
 assert(zone_choose_warp(&agent,child,10,1,&chosen,1)==-1);
 zone_close(&agent);
}
static void test_prefer_unvisited_warp_over_already_visited_parent(void) {
 struct mCore core;ZoneAuto agent;initialize(&core,&agent);
 ZoneMap*child=&agent.maps[0];ZoneMap*parent=&agent.maps[1];
 child->has_parent=1;child->parent_group=0;child->parent_number=16;
 parent->entered=1;
 agent.explore_warps=1;agent.warp_count=2;
 agent.warps[0]=(ZoneWarp){0,9,0,16,0,10,0,10,1,2,0,0};
 /* A second synthetic unentered original map, with independent memory. */
 agent.count=3;ZoneMap*other=&agent.maps[2];
 other->group=2;other->number=0;other->width=20;other->height=20;
 other->free_tiles=malloc(400);other->goals=calloc(400,1);
 other->visited=calloc(400,1);other->blocked=calloc(400*4,1);
 other->walked=calloc(400*4,1);other->heading=-1;
 assert(other->free_tiles&&other->goals&&other->visited&&other->blocked&&other->walked);
 memset(other->free_tiles,1,400);
 agent.warps[1]=(ZoneWarp){0,9,2,0,1,14,0,14,1,2,0,0};
 int selected=-1;
 assert(zone_choose_warp(&agent,child,10,1,&selected,0)==3);
 assert(selected==-1); /* Travel toward x=14, not parent return */
 zone_close(&agent);
}
static void test_original_cardinal_parent_return_is_demand_driven(void) {
 struct mCore core;ZoneAuto agent;initialize(&core,&agent);
 ZoneMap*child=&agent.maps[0];ZoneMap*parent=&agent.maps[1];
 child->has_parent=1;child->parent_group=0;child->parent_number=16;
 parent->entered=1;
 agent.links[0]=(ZoneLink){0,9,0,16,2,10,0,0};
 int candidate=-1;
 assert(zone_choose_connection(&agent,child,10,0,&candidate,0)==-1);
 assert(candidate==-1);
 assert(zone_choose_connection(&agent,child,10,0,&candidate,1)==0);
 assert(candidate==0);
 agent.pending_link=candidate;agent.pending_warp=-1;
 fake_position(0,16,10,19);
 zone_tick(&agent,&core,720);
 assert(child->returned);
 assert(agent.links_verified==1);
 assert(trace_contains(agent.log,"BACKTRACK_VERIFIED"));
 assert(trace_contains(agent.log,"LINK_VERIFIED"));
 zone_close(&agent);
}
/* A bottom-row arrow warp is triggered by a real SOUTH joypad press
 * from ON the original WarpEvent tile, not necessarily by stepping onto it.
 * A warp is verified only after the mGBA original map ID actually changes.
 */
static void test_original_arrow_warp_departure_needs_real_map_id(void) {
 struct mCore core;ZoneAuto agent;initialize(&core,&agent);
 agent.pending_link=-1;agent.pending_warp=-1;agent.explore_warps=1;
 /* Authentic shared House5 layout: 10x9, bottom warp at 4:8. */
 agent.maps[0].group=7;agent.maps[0].number=6;
 agent.maps[0].width=10;agent.maps[0].height=9;
 agent.maps[1].group=0;agent.maps[1].number=15;
 /* Portable temporary file: MinGW has no /tmp, Linux may set TMPDIR. */
 const char*tmpdir=getenv("TMPDIR");
 if(!tmpdir||!*tmpdir)tmpdir=getenv("TEMP");
 if(!tmpdir||!*tmpdir)tmpdir="/tmp";
 char path[1024];
 int written=snprintf(path,sizeof path,"%s/smeraldo-arrow-warp-XXXXXX",tmpdir);
 assert(written>0&&written<(int)sizeof path);
 int fd=mkstemp(path);assert(fd>=0);
 FILE*f=fdopen(fd,"w");assert(f);
 fputs("group,number,dest_group,dest_number,warp_index,x,y,approach_x,approach_y,direction,elevation\n",f);
 fputs("7,6,0,15,0,4,8,4,8,1,0\n",f);
 assert(fclose(f)==0);
 assert(zone_load_warps(&agent,path)==1);
 assert(unlink(path)==0);
 assert(agent.warp_count==1);
 int chosen=-1;
 assert(zone_choose_warp(&agent,&agent.maps[0],4,8,&chosen,0)==1);
 assert(chosen==0);
 /* Planning a real input never mints a verified warp. */
 assert(agent.warps_verified==0);
 agent.pending_warp=chosen;
 fake_position(0,15,9,9);
 zone_tick(&agent,&core,500);
 assert(agent.warps_verified==1);
 assert(trace_contains(agent.log,"WARP_VERIFIED"));
 zone_close(&agent);
}

int main(void) {
 test_transitional_outside_layout_confirms_only_real_target();
 test_unverified_connection_times_out_without_fake_warp();
 test_no_connection_does_not_obscure_unowned_map();
 test_unowned_royally_unverified_map_waits_without_input();
 test_unowned_transient_can_return_to_verified_zone();
 test_original_warp_approach_needs_real_destination_map_id();
 test_original_warp_timeout_never_fakes_a_door();
 test_invalid_door_approach_does_not_create_verified_warp();
 test_only_original_parent_can_be_revisited_after_new_targets();
 test_prefer_unvisited_warp_over_already_visited_parent();
 test_original_cardinal_parent_return_is_demand_driven();
 test_original_arrow_warp_departure_needs_real_map_id();
 puts("Synthetic cardinal transition grace / real warp / fail-closed tests passed");
 return 0;
}
