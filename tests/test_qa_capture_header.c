/* SPDX-License-Identifier: MPL-2.0
 * ROM-free regression of the exact raw QA capture contract.
 * Exercises exclusive creation, frame alignment, incomplete/invalid cases.
 */
#include "../research/qa_frame_capture.h"
#include <assert.h>
#include <stdint.h>
#include <stdio.h>
#include <string.h>

int main(int argc,char**argv) {
 assert(argc==2);
 const char*path=argv[1];
 SmQaFrameCapture cap={0};
 uint8_t image[8]={1,2,3,255,4,5,6,255};
 assert(sm_qa_capture_open(&cap,path,10,2,2,2,1)==0);
 assert(sm_qa_capture_frame(&cap,9,image)==0);
 assert(cap.written==0);
 assert(sm_qa_capture_frame(&cap,10,image)==0);
 assert(cap.written==1);
 assert(sm_qa_capture_frame(&cap,11,image)==0);
 assert(cap.written==1);
 assert(sm_qa_capture_frame(&cap,12,image)==0);
 assert(cap.written==2);
 assert(sm_qa_capture_close(&cap)==0);
 FILE*f=fopen(path,"rb");
 assert(f);
 uint8_t result[16]={0};
 assert(fread(result,1,sizeof(result),f)==sizeof(result));
 assert(fgetc(f)==EOF);
 fclose(f);
 assert(memcmp(result,image,sizeof(image))==0);
 assert(memcmp(result+sizeof(image),image,sizeof(image))==0);
 assert(sm_qa_capture_open(&cap,path,10,2,2,2,1)==-2);
 assert(sm_qa_capture_open(&cap,path,0,2,2,2,1)==-1);
 assert(sm_qa_capture_open(&cap,path,10,0,2,2,1)==-1);
 assert(sm_qa_capture_open(&cap,path,10,2,181,2,1)==-1);
 /* A later startup failure discards a freshly created capture so the same
  * path can be reused; discarding a capture never opened is a no-op. */
 char other[1024];
 assert(snprintf(other,sizeof other,"%s.discard",path)<(int)sizeof other);
 assert(sm_qa_capture_open(&cap,other,10,2,2,2,1)==0);
 sm_qa_capture_discard(&cap,other);
 assert(!cap.stream);
 assert(!fopen(other,"rb"));
 assert(sm_qa_capture_open(&cap,other,10,2,2,2,1)==0);
 sm_qa_capture_discard(&cap,other);
 SmQaFrameCapture never={0};
 sm_qa_capture_discard(&never,path);
 f=fopen(path,"rb");
 assert(f);
 fclose(f);
 puts("QA_CAPTURE_ROM_FREE_PASS");
 return 0;
}
