#include "audio.h"
#include <exec/memory.h>
#include <devices/audio.h>
#include <proto/exec.h>
#include <clib/alib_protos.h>
#include <stdio.h>
#include <string.h>

static struct MsgPort *port;
static struct IOAudio *request;
static int opened, pending;
typedef struct { const char *name; UBYTE *data; ULONG length; UWORD period; } Sample;
static Sample samples[] = {
 {"deal"},{"damage"},{"tower_up"},{"wall_up"},{"victory"},{"defeat"},{"start"},
 {"brick_up"},{"brick_down"},{"gem_up"},{"gem_down"},{"recruit_up"},{"recruit_down"},{"shuffle"},{"typing"}
};
int audio_loaded(void) {int i,n=0;for(i=0;i<sizeof(samples)/sizeof(samples[0]);++i)if(samples[i].data)++n;return n;}
int audio_wait(void) {
    int error=0;
    if(pending){WaitIO((struct IORequest *)request);error=request->ioa_Request.io_Error;pending=0;}
    return error;
}
static ULONG be32(const UBYTE *p) {return ((ULONG)p[0]<<24)|((ULONG)p[1]<<16)|((ULONG)p[2]<<8)|p[3];}
static void load_sample(Sample *s) {
    char name[100];UBYTE h[12],ch[8],vh[20];FILE *f;ULONG size,n,remaining;int valid=0;
    sprintf(name,"PROGDIR:Data/%s.8svx",s->name);f=fopen(name,"rb");if(!f)return;
    if(fread(h,1,12,f)!=12||memcmp(h,"FORM",4)||memcmp(h+8,"8SVX",4))goto done;
    remaining=be32(h+4);if(remaining<4||remaining>2000000)goto done;remaining-=4;
    while(remaining>=8 && fread(ch,1,8,f)==8) {
        n=be32(ch+4);size=n+(n&1);remaining-=8;if(size>remaining)break;
        if(!memcmp(ch,"VHDR",4)&&n==20) {
            if(fread(vh,1,20,f)!=20)break;
            valid=vh[14]==1&&vh[15]==0&&vh[12]*256+vh[13]>=8000;
            if(valid)s->period=(UWORD)(3546895UL/(vh[12]*256+vh[13]));
        } else if(!memcmp(ch,"BODY",4)&&valid&&n>0&&n<=250000&&!(n&1)) {
            s->data=AllocMem(n,MEMF_CHIP);if(!s->data)break;
            s->length=n;if(fread(s->data,1,n,f)!=n){FreeMem(s->data,n);s->data=0;s->length=0;}
            break;
        } else if(fseek(f,(long)size,SEEK_CUR))break;
        remaining-=size;
    }
done: fclose(f);
}
int audio_init(void) {
    static UBYTE channels[]={1,2,4,8};int i;
    port=CreateMsgPort();if(!port)return 0;
    request=(struct IOAudio *)CreateIORequest(port,sizeof(*request));if(!request)return 0;
    request->ioa_Request.io_Message.mn_Node.ln_Pri=0;
    request->ioa_Data=channels;request->ioa_Length=4;
    if(OpenDevice("audio.device",0,(struct IORequest *)request,0))return 0;
    opened=1;
    for(i=0;i<sizeof(samples)/sizeof(samples[0]);++i)load_sample(&samples[i]);
    return 1;
}
void audio_play(const char *name) {
    int i;Sample *s=0;
    if(!opened)return;
    for(i=0;i<sizeof(samples)/sizeof(samples[0]);++i)if(!strcmp(samples[i].name,name))s=&samples[i];
    if(!s||!s->data)return;
    if(pending) {
        if(!CheckIO((struct IORequest *)request))AbortIO((struct IORequest *)request);
        WaitIO((struct IORequest *)request);pending=0;
    }
    request->ioa_Request.io_Command=CMD_WRITE;
    request->ioa_Request.io_Flags=ADIOF_PERVOL;
    request->ioa_Data=s->data;request->ioa_Length=s->length;
    request->ioa_Period=s->period;request->ioa_Volume=64;request->ioa_Cycles=1;
    BeginIO((struct IORequest *)request);pending=1;
}
void audio_close(void) {
    int i;
    if(pending){if(!CheckIO((struct IORequest *)request))AbortIO((struct IORequest *)request);WaitIO((struct IORequest *)request);pending=0;}
    if(opened){CloseDevice((struct IORequest *)request);opened=0;}
    if(request){DeleteIORequest((struct IORequest *)request);request=0;}
    if(port){DeleteMsgPort(port);port=0;}
    for(i=0;i<sizeof(samples)/sizeof(samples[0]);++i)if(samples[i].data){FreeMem(samples[i].data,samples[i].length);samples[i].data=0;}
}
