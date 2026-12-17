/* SPDX-License-Identifier: MPL-2.0
 * Minimal portable SHA-1 for IDENTIFYING the one authorized 16 MiB BPEI dump.
 * SHA-1 is not used for signatures, encryption, or security decisions against
 * adversaries. This is the same ROM identity already pinned in AGENTS.md.
 * Independent standard digest vectors protect the implementation.
 */
#include "bpei_identity.h"
#include <string.h>

static uint32_t rol(uint32_t v,unsigned n){
 return (v<<n)|(v>>(32u-n));
}
static void sha1_block(uint32_t state[5],const uint8_t block[64]){
 uint32_t w[80];
 for(unsigned i=0;i<16u;i++){
  unsigned at=4u*i;
  w[i]=((uint32_t)block[at]<<24u)|((uint32_t)block[at+1u]<<16u)|
       ((uint32_t)block[at+2u]<<8u)|block[at+3u];
 }
 for(unsigned i=16u;i<80u;i++)
  w[i]=rol(w[i-3u]^w[i-8u]^w[i-14u]^w[i-16u],1u);
 uint32_t a=state[0],b=state[1],c=state[2],d=state[3],e=state[4];
 for(unsigned i=0;i<80u;i++){
  uint32_t f,k;
  if(i<20u){f=(b&c)|(~b&d);k=0x5A827999u;}
  else if(i<40u){f=b^c^d;k=0x6ED9EBA1u;}
  else if(i<60u){f=(b&c)|(b&d)|(c&d);k=0x8F1BBCDCu;}
  else {f=b^c^d;k=0xCA62C1D6u;}
  uint32_t t=rol(a,5u)+f+e+k+w[i];
  e=d;d=c;c=rol(b,30u);b=a;a=t;
 }
 state[0]+=a;state[1]+=b;state[2]+=c;state[3]+=d;state[4]+=e;
}
static void sha1_digest(const uint8_t *input,size_t bytes,uint8_t digest[20]){
 uint32_t state[5]={0x67452301u,0xEFCDAB89u,0x98BADCFEu,0x10325476u,
                     0xC3D2E1F0u};
 const uint64_t bits=(uint64_t)bytes*8u;
 size_t full=bytes/64u;
 for(size_t i=0;i<full;i++)sha1_block(state,input+i*64u);
 uint8_t padded[128]={0};
 size_t remain=bytes%64u;
 if(remain)memcpy(padded,input+full*64u,remain);
 padded[remain]=0x80;
 size_t padded_length=remain<56u?64u:128u;
 for(unsigned j=0;j<8u;j++)
  padded[padded_length-1u-j]=(uint8_t)(bits>>(8u*j));
 sha1_block(state,padded);
 if(padded_length==128u)sha1_block(state,padded+64u);
 for(unsigned i=0;i<5u;i++)for(unsigned j=0;j<4u;j++)
  digest[i*4u+j]=(uint8_t)(state[i]>>(24u-8u*j));
}
int sm_bpei_rom_verified(const uint8_t*rom,size_t size){
 /* SHA-1 1692db322400c3141c5de2db38469913ceb1f4d4:
  * the exact authorized Italian Emerald dump. Never trust just "BPEI". */
 static const uint8_t expected[20]={
   0x16,0x92,0xdb,0x32,0x24,0x00,0xc3,0x14,0x1c,0x5d,
   0xe2,0xdb,0x38,0x46,0x99,0x13,0xce,0xb1,0xf4,0xd4
 };
 if(!rom||size!=16u*1024u*1024u||memcmp(rom+0xacu,"BPEI",4u)!=0)return 0;
 uint8_t actual[20];
 sha1_digest(rom,size,actual);
 return memcmp(actual,expected,sizeof(expected))==0;
}
