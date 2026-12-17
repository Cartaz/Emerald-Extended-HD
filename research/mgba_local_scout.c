/* SPDX-License-Identifier: MPL-2.0
 * Local headless mGBA exploratory runner (no ROM is included).
 * This tool explicitly saves game pixels ONLY when run by the ROM owner.
 * Never run with --shots in public CI or upload those outputs publicly.
 *
 * Reads a 16 MiB BPEI ROM from stdin. Input script is text:
 * frame button-mask   (A=1 B=2 SELECT=4 START=8 RIGHT=16 LEFT=32 UP=64 DOWN=128)
 * Held until next entry; examples: "480 1", "484 0".
 *
 * Emits native 240x160 GBA frames as raw 32-bit color_t image data locally.
 */
#include <mgba/core/core.h>
#include <mgba-util/vfs.h>
#include <mgba/internal/gba/input.h>
#include "active_map_probe.h"
#include <inttypes.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#ifdef _WIN32
#include <io.h>
#include <fcntl.h>
#endif
#include <zlib.h>
#include "qa_frame_capture.h"

#define ROM_SIZE (16u * 1024u * 1024u)
#define FLASH_SIZE (128u * 1024u)
#define W 240u
#define H 160u
struct KeyEvent { unsigned frame,mask; };
static int cmp_event(const void*a,const void*b) {
    const struct KeyEvent*x=a,*y=b;
    return (x->frame>y->frame)-(x->frame<y->frame);
}
static void screenshot(const char*base,unsigned frame,const color_t *pixels) {
    if(!base || !*base)return;
    char name[1024];
    if(snprintf(name,sizeof(name),"%s_%06u.bgra",base,frame)<0)return;
    FILE*f=fopen(name,"wb");
    if(!f){fprintf(stderr,"cannot save frame %u\n",frame);return;}
    fwrite(pixels,sizeof(*pixels),W*H,f);
    fclose(f);
    fprintf(stderr,"local-shot:%u\n",frame);
}
int main(int argc,char**argv) {
#ifdef _WIN32
    /* Binary ROM input: Windows CRT text mode translates bytes (CR/LF, ^Z). */
    if (_setmode(_fileno(stdin), _O_BINARY) == -1) {
        perror("set stdin binary mode");
        return 1;
    }
#endif
    unsigned frames=6000,interval=600,start_shots=0;
    const char *qa_record=NULL;
    unsigned qa_start=0,qa_every=2u,qa_count=90u;
    SmQaFrameCapture qa_capture={0};
    const char *prefix=NULL,*script=NULL,*samples_path=NULL;
    unsigned *sample_frames=NULL,nsamples=0,sample_index=0;
    unsigned auto_a_period=0,trace_map_every=0;
    const char *save_path=NULL;
    for(int a=1;a<argc;a++){
        if(!strcmp(argv[a],"--frames")&&a+1<argc)frames=(unsigned)strtoul(argv[++a],NULL,10);
        else if(!strcmp(argv[a],"--every")&&a+1<argc)interval=(unsigned)strtoul(argv[++a],NULL,10);
        else if(!strcmp(argv[a],"--start-shots")&&a+1<argc)start_shots=(unsigned)strtoul(argv[++a],NULL,10);
        else if(!strcmp(argv[a],"--shots")&&a+1<argc)prefix=argv[++a];
        else if(!strcmp(argv[a],"--script")&&a+1<argc)script=argv[++a];
        else if(!strcmp(argv[a],"--auto-a")&&a+1<argc)auto_a_period=(unsigned)strtoul(argv[++a],NULL,10);
        else if(!strcmp(argv[a],"--save")&&a+1<argc)save_path=argv[++a];
        else if(!strcmp(argv[a],"--sample-list")&&a+1<argc)samples_path=argv[++a];
        else if(!strcmp(argv[a],"--trace-map")&&a+1<argc)trace_map_every=(unsigned)strtoul(argv[++a],NULL,10);
        else if(!strcmp(argv[a],"--qa-record")&&a+1<argc)qa_record=argv[++a];
        else if(!strcmp(argv[a],"--qa-start")&&a+1<argc)qa_start=(unsigned)strtoul(argv[++a],NULL,10);
        else if(!strcmp(argv[a],"--qa-every")&&a+1<argc)qa_every=(unsigned)strtoul(argv[++a],NULL,10);
        else if(!strcmp(argv[a],"--qa-count")&&a+1<argc)qa_count=(unsigned)strtoul(argv[++a],NULL,10);
        else {fputs("Usage: scout --frames N [--every N] [--start-shots N] [--shots PREFIX] [--script FILE] [--auto-a PERIOD] [--save PRIVATE.sav] [--trace-map N]\n",stderr);return 2;}
    }
    if(frames>500000 || !frames || (prefix && !interval) || trace_map_every>500000)return 2;
    if(qa_record && (!qa_start||!qa_every||qa_every>4u||!qa_count||qa_count>180u||
       (uint64_t)qa_start+(uint64_t)(qa_count-1u)*qa_every>frames)){
        fputs("Invalid QA recording window\n",stderr);return 2;
    }
    struct KeyEvent *events=NULL;size_t event_count=0;
    if(script){
        FILE*f=fopen(script,"r");if(!f){perror("script");return 2;}
        events=calloc(4096,sizeof(*events));
        if(!events){fclose(f);return 2;}
        while(event_count<4096 && fscanf(f,"%u %u",&events[event_count].frame,&events[event_count].mask)==2)event_count++;
        fclose(f);
        qsort(events,event_count,sizeof(*events),cmp_event);
    }
    if(samples_path){
       FILE *sf=fopen(samples_path,"r");if(!sf){perror("sample-list");return 2;}
       sample_frames=calloc(1024,sizeof(unsigned));
       if(!sample_frames){fclose(sf);return 2;}
       unsigned f=0;
       while(nsamples<1024&&fscanf(sf,"%u",&f)==1){
         if(!f||(nsamples&&f<=sample_frames[nsamples-1])){
           fclose(sf);free(sample_frames);fputs("sample-list must be ordered unique positive frames\n",stderr);return 2;
         }
         sample_frames[nsamples++]=f;
       }
       fclose(sf);
       if(!nsamples||sample_frames[nsamples-1]>frames){
         fputs("sample-list empty or beyond frame budget\n",stderr);free(sample_frames);return 2;
       }
    }
    uint8_t*rom=malloc(ROM_SIZE);
    color_t*pixels=calloc(W*H,sizeof(*pixels));
    if(!rom||!pixels){fputs("OOM\n",stderr);return 1;}
    if(fread(rom,1,ROM_SIZE,stdin)!=ROM_SIZE || fgetc(stdin)!=EOF || memcmp(rom+0xac,"BPEI",4)){
        fputs("Expected 16 MiB BPEI ROM on stdin\n",stderr);return 1;
    }
    struct mCore*core=mCoreCreate(mPLATFORM_GBA);
    if(!core||!core->init(core)){fputs("mGBA init error\n",stderr);return 1;}
    mCoreInitConfig(core,"emerald-scout");mCoreLoadConfig(core);
    core->setVideoBuffer(core,pixels,W);
    struct VFile*vf=VFileFromConstMemory(rom,ROM_SIZE);
    if(!vf||!core->loadROM(core,vf)){fputs("ROM load failed\n",stderr);return 1;}
    /* Load a private Flash128 save through an in-memory VFile. This is a
     * temporary mask of emulated SRAM: never writes to the source file. */
    if(save_path){
        FILE*sf=fopen(save_path,"rb");
        if(!sf){perror("save");return 2;}
        /* Original mGBA may append a 16-byte RTC buffer to Flash128.
         * Load both authentic variants without dropping the RTC state. */
        const size_t cap=FLASH_SIZE+16u;
        uint8_t *buf=malloc(cap);
        if(!buf){fclose(sf);return 2;}
        size_t got=fread(buf,1,cap,sf);
        int valid=(got==FLASH_SIZE||got==cap) && fgetc(sf)==EOF && !ferror(sf);
        fclose(sf);
        if(!valid){
            fputs("Expected Flash128 or Flash128 plus mGBA RTC save\n",stderr);
            memset(buf,0,cap);free(buf);return 2;
        }
        struct VFile*save_vf=VFileMemChunk(buf,got);
        memset(buf,0,cap);free(buf);
        if(!save_vf || !core->loadTemporarySave(core,save_vf)){
            if(save_vf)save_vf->close(save_vf);
            fputs("Temporary save load failed\n",stderr);return 2;
        }
        fprintf(stderr,"Private Flash128 loaded into temporary mGBA storage\n");
    }
    core->reset(core);
    if(qa_record && sm_qa_capture_open(&qa_capture,qa_record,qa_start,qa_every,
                                        qa_count,W,H)!=0){
        fputs("Refused QA capture path\n",stderr);return 2;
    }
    size_t next=0;
    unsigned mask=0,prev_group=~0u,prev_number=~0u;
    int map_known=0;
    for(unsigned frame=1;frame<=frames;frame++){
        while(next<event_count && events[next].frame<=frame){mask=events[next].mask;next++;}
        unsigned effective=mask;
        if(!script && auto_a_period)effective=((frame%auto_a_period)<5)?1:0;
        core->setKeys(core,effective);
        core->runFrame(core);
        if(qa_record && sm_qa_capture_frame(&qa_capture,frame,pixels)!=0){
            fputs("QA stock recording write failed\n",stderr);return 3;
        }
        if(sample_index<nsamples&&frame==sample_frames[sample_index]){
          uint8_t rgb[W*H*3];
          for(size_t pixel=0;pixel<(size_t)W*H;pixel++)
             memcpy(rgb+pixel*3,(const uint8_t*)&pixels[pixel],3);
          uLong checksum=crc32(0L,Z_NULL,0);
          checksum=crc32(checksum,rgb,sizeof(rgb));
          printf("STOCK_RGB_CRC %u %08lx\n",frame,(unsigned long)checksum);
          fflush(stdout);sample_index++;
        }
        if(trace_map_every && (frame==1 || frame%trace_map_every==0)){
            struct SmeraldoMapIdentity id={0};
            if(sm_detect_map(core,rom,ROM_SIZE,&id)){
                if(!map_known || id.group!=prev_group || id.number!=prev_number){
                    printf("MAP frame=%u group=%u number=%u matched=%u\n",
                           frame,id.group,id.number,id.matched_bytes);
                    fflush(stdout);
                    prev_group=id.group;prev_number=id.number;
                }
                map_known=1;
            }else if(map_known){
                printf("MAP frame=%u unverified=1\n",frame);fflush(stdout);
                map_known=0;
            }
        }
        if(frame>=start_shots&&prefix&&(frame%interval==0||frame==frames))
            screenshot(prefix,frame,pixels);
    }
    int qa_failed=sm_qa_capture_close(&qa_capture)!=0;
    printf("headless scout done frames=%u count=%u\n",frames,core->frameCounter(core));
    mCoreConfigDeinit(&core->config);core->deinit(core);
    memset(rom,0,ROM_SIZE);free(rom);free(pixels);free(events);free(sample_frames);
    return qa_failed?3:0;
}
