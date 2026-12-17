/* ROM-free standard SHA-1 vectors and exact-ROM identity rejection. */
#include <assert.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "../research/native/bpei_identity.c"

static void check(const uint8_t *data,size_t size,const char *expect){
 uint8_t hash[20];char hex[41];
 const char digits[]="0123456789abcdef";
 sha1_digest(data,size,hash);
 for(unsigned i=0;i<20u;i++){
  hex[i*2u]=digits[hash[i]>>4u];
  hex[i*2u+1u]=digits[hash[i]&15u];
 }
 hex[40]='\0';
 assert(strcmp(hex,expect)==0);
}
int main(void){
 check((const uint8_t*)"",0u,"da39a3ee5e6b4b0d3255bfef95601890afd80709");
 check((const uint8_t*)"abc",3u,"a9993e364706816aba3e25717850c26c9cd0d89d");
 const char *long_vector="abcdbcdecdefdefgefghfghighijhijkijkljklmklmnlmnomnopnopq";
 check((const uint8_t*)long_vector,strlen(long_vector),"84983e441c3bd26ebaae4aa1f95129e5e54670f1");
 uint8_t *a=malloc(1000000u);
 assert(a);
 memset(a,'a',1000000u);
 check(a,1000000u,"34aa973cd4c4daa4f61eeb2bdbad27316534016f");
 free(a);
 uint8_t fixture[0xb0u]={0};
 memcpy(fixture+0xacu,"BPEI",4u);
 assert(!sm_bpei_rom_verified(fixture,sizeof(fixture)));
 assert(!sm_bpei_rom_verified(NULL,16u*1024u*1024u));
 puts("BPEI identity ROM-free tests passed");
 return 0;
}
