/* SPDX-License-Identifier: MPL-2.0
 * Detect active Pokemon Emerald BPEI map group / map number from a copied
 * MapHeader in emulated WRAM. Never assumes US ROM or hard-coded WRAM address.
 * This is an exploratory read-only heuristic until validated on multiple maps.
 */
#ifndef SMERALDO_HD_ACTIVE_MAP_H
#define SMERALDO_HD_ACTIVE_MAP_H
#include <mgba/core/core.h>
#include <stddef.h>
#include <stdint.h>
#include <string.h>

struct SmeraldoMapIdentity {
    unsigned group,number;
    uint32_t ram_address;
    unsigned matched_bytes;
    unsigned candidates;
};
static uint32_t sm_read32(const uint8_t*b,size_t at){
 return (uint32_t)b[at]|(uint32_t)b[at+1]<<8|(uint32_t)b[at+2]<<16|(uint32_t)b[at+3]<<24;
}
static int sm_romptr(const uint8_t*rom,size_t len,size_t at,size_t*out){
 if(at>len||len-at<4)return 0;
 uint32_t p=sm_read32(rom,at);
 if(p<0x08000000u)return 0;
 size_t off=(size_t)(p-0x08000000u);
 if(off>=len||off%4)return 0;
 *out=off;return 1;
}
static unsigned sm_compare_at(struct mCore*core,uint32_t addr,const uint8_t*rom,size_t off,size_t len){
 unsigned n=0;
 for(size_t i=0;i<len;i+=4){
  uint32_t actual=core->busRead32(core,addr+(uint32_t)i);
  if(actual!=sm_read32(rom,off+i))break;
  n+=4;
 }
 return n;
}
static int sm_detect_map(struct mCore*core,const uint8_t*rom,size_t len,
                          struct SmeraldoMapIdentity*out){
 if(!core||!rom||!out||len<0x500000)return 0;
 size_t starts[34],hdrs[518];unsigned ids_g[518],ids_n[518],count=0;
 const size_t tbl=0x4832bcu;
 if(len<tbl+34*4)return 0;
 for(unsigned g=0;g<34;g++)if(!sm_romptr(rom,len,tbl+g*4,&starts[g]))return 0;
 for(unsigned g=0;g<34;g++){
  size_t end=g<33?starts[g+1]:tbl;
  if(end<starts[g]||(end-starts[g])%4)return 0;
  unsigned nr=(unsigned)((end-starts[g])/4);
  for(unsigned n=0;n<nr;n++){
   size_t h;
   if(!sm_romptr(rom,len,starts[g]+4*n,&h)||h>len||len-h<28||count>=518)return 0;
   hdrs[count]=h;ids_g[count]=g;ids_n[count]=n;count++;
  }
 }
 if(count!=518)return 0;
 struct SmeraldoMapIdentity best={0};
 /* The current map header is a ROM-derived struct copied into EWRAM/IWRAM.
  * First compare pointer to MapLayout, then second through sixth fields.
  */
 static const uint32_t regions[][2]={
   {0x02000000u,0x02040000u},{0x03000000u,0x03008000u}
 };
 for(size_t r=0;r<2;r++)for(uint32_t at=regions[r][0];at+28<=regions[r][1];at+=4){
  uint32_t first=core->busRead32(core,at);
  if(first<0x08000000u||first>=0x0a000000u)continue;
  for(unsigned i=0;i<count;i++){
   if(first!=sm_read32(rom,hdrs[i]))continue;
   unsigned same=sm_compare_at(core,at,rom,hdrs[i],28);
   if(same<16)continue;
   if(same>best.matched_bytes){
     best.group=ids_g[i];best.number=ids_n[i];
     best.ram_address=at;best.matched_bytes=same;best.candidates=1;
   }else if(same==best.matched_bytes && (ids_g[i]!=best.group||ids_n[i]!=best.number)){
     best.candidates++;
   }
  }
 }
 if(best.matched_bytes<24||best.candidates!=1)return 0;
 *out=best;return 1;
}
#endif
