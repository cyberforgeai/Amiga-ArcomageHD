#include "audio.h"
#include <exec/memory.h>
#include <devices/audio.h>
#include <proto/exec.h>
#include <clib/alib_protos.h>
#include <stdio.h>
#include <string.h>

typedef struct {const char *name;UBYTE *data;ULONG length;UWORD period;} Sample;
typedef struct {struct MsgPort *port;struct IOAudio *request,*tail;UBYTE *dma;ULONG capacity;int opened,pending,tail_pending;} Lane;
static Lane effects,intro;
static int intro_on_effect_lane;
static Sample samples[]={
 {"deal"},{"damage"},{"tower_up"},{"wall_up"},{"victory"},{"defeat"},{"start"},
 {"brick_up"},{"brick_down"},{"gem_up"},{"gem_down"},{"recruit_up"},{"recruit_down"},{"shuffle"},{"typing"}
};
static ULONG be32(const UBYTE *p){return ((ULONG)p[0]<<24)|((ULONG)p[1]<<16)|((ULONG)p[2]<<8)|p[3];}
static void load_sample(Sample *s) {
    char name[100];UBYTE h[12],ch[8],vh[20];FILE *f;ULONG size,n,remaining;int valid=0;
    sprintf(name,"PROGDIR:Data/%s.8svx",s->name);f=fopen(name,"rb");if(!f)return;
    if(fread(h,1,12,f)!=12||memcmp(h,"FORM",4)||memcmp(h+8,"8SVX",4))goto done;
    remaining=be32(h+4);if(remaining<4||remaining>2000000)goto done;remaining-=4;
    while(remaining>=8&&fread(ch,1,8,f)==8){
        n=be32(ch+4);size=n+(n&1);remaining-=8;if(size>remaining)break;
        if(!memcmp(ch,"VHDR",4)&&n==20){
            if(fread(vh,1,20,f)!=20)break;
            valid=vh[14]==1&&vh[15]==0&&vh[12]*256+vh[13]>=8000;
            if(valid)s->period=(UWORD)(3546895UL/(vh[12]*256+vh[13]));
        }else if(!memcmp(ch,"BODY",4)&&valid&&n>0&&n<=250000&&!(n&1)){
            s->data=AllocMem(n,MEMF_FAST);if(!s->data)s->data=AllocMem(n,MEMF_ANY);if(!s->data)break;
            s->length=n;if(fread(s->data,1,n,f)!=n){FreeMem(s->data,n);s->data=0;s->length=0;}break;
        }else if(fseek(f,(long)size,SEEK_CUR))break;
        remaining-=size;
    }
done:fclose(f);
}
static void stop_lane(Lane *l){
    if(l->tail_pending&&!CheckIO((struct IORequest *)l->tail))AbortIO((struct IORequest *)l->tail);
    if(l->pending&&!CheckIO((struct IORequest *)l->request))AbortIO((struct IORequest *)l->request);
    if(l->pending){WaitIO((struct IORequest *)l->request);l->pending=0;}
    if(l->tail_pending){WaitIO((struct IORequest *)l->tail);l->tail_pending=0;}
}
static int open_lane(Lane *l,ULONG capacity){
    static UBYTE channels[]={1,2,4,8};
    l->port=CreateMsgPort();if(!l->port)return 0;
    l->request=(struct IOAudio *)CreateIORequest(l->port,sizeof(*l->request));if(!l->request)return 0;
    l->tail=(struct IOAudio *)CreateIORequest(l->port,sizeof(*l->tail));if(!l->tail)return 0;
    l->request->ioa_Request.io_Message.mn_Node.ln_Pri=0;
    l->request->ioa_Data=channels;l->request->ioa_Length=4;
    if(OpenDevice("audio.device",0,(struct IORequest *)l->request,0))return 0;
    l->opened=1;l->capacity=capacity;l->dma=AllocMem(capacity,MEMF_CHIP);return l->dma!=0;
}
static void close_lane(Lane *l){
    stop_lane(l);if(l->opened)CloseDevice((struct IORequest *)l->request);
    if(l->dma)FreeMem(l->dma,l->capacity);
    if(l->request)DeleteIORequest((struct IORequest *)l->request);
    if(l->tail)DeleteIORequest((struct IORequest *)l->tail);
    if(l->port)DeleteMsgPort(l->port);memset(l,0,sizeof(*l));
}
int audio_loaded(void){int i,n=0;for(i=0;i<15;++i)if(samples[i].data)++n;return n;}
int audio_lanes(void){return (effects.opened&&effects.dma!=0)+(intro.opened&&intro.dma!=0);}
int audio_init(void){
    int i;ULONG effect_max=0,intro_max=0;
    for(i=0;i<15;++i){load_sample(&samples[i]);if(i==6)intro_max=samples[i].length;else if(samples[i].length>effect_max)effect_max=samples[i].length;}
    if(!effect_max)return 0;
    if(!open_lane(&effects,effect_max))return 0;
    /* A separate hardware channel lets the entire introduction overlap moves.
       Only bounded playback buffers live in Chip RAM; PCM masters stay Fast. */
    if(intro_max&&!open_lane(&intro,intro_max))close_lane(&intro);
    if(!intro.dma&&intro_max>effects.capacity){
        FreeMem(effects.dma,effects.capacity);effects.capacity=intro_max;
        effects.dma=AllocMem(intro_max,MEMF_CHIP);if(!effects.dma)return 0;
    }
    return 1;
}
static void play_lane(Lane *l,Sample *s){
    ULONG first;
    if(!l->opened||!l->dma||s->length>l->capacity)return;
    stop_lane(l);CopyMem(s->data,l->dma,s->length);
    l->request->ioa_Request.io_Command=CMD_WRITE;l->request->ioa_Request.io_Flags=ADIOF_PERVOL;
    first=s->length>131070UL?131070UL:s->length;
    l->request->ioa_Data=l->dma;l->request->ioa_Length=first;l->request->ioa_Period=s->period;
    l->tail->ioa_Request.io_Device=l->request->ioa_Request.io_Device;
    l->tail->ioa_Request.io_Unit=l->request->ioa_Request.io_Unit;
    l->tail->ioa_AllocKey=l->request->ioa_AllocKey;
    l->request->ioa_Volume=64;l->request->ioa_Cycles=1;BeginIO((struct IORequest *)l->request);l->pending=1;
    if(s->length>first){
        /* Paula's 16-bit word counter cannot represent a single >128 KiB write.
           Queue the continuation before the first block completes. */
        l->tail->ioa_Request.io_Command=CMD_WRITE;l->tail->ioa_Request.io_Flags=ADIOF_PERVOL;
        l->tail->ioa_Data=l->dma+first;l->tail->ioa_Length=s->length-first;l->tail->ioa_Period=s->period;
        l->tail->ioa_Volume=64;l->tail->ioa_Cycles=1;BeginIO((struct IORequest *)l->tail);l->tail_pending=1;
    }
}
void audio_play(const char *name){
    int i;Sample *s=0;
    for(i=0;i<15;++i)if(!strcmp(samples[i].name,name))s=&samples[i];
    if(!s||!s->data)return;
    if(s==&samples[6]){intro_on_effect_lane=!intro.dma;play_lane(intro.dma?&intro:&effects,s);return;}
    if(intro_on_effect_lane&&((effects.pending&&!CheckIO((struct IORequest *)effects.request))||(effects.tail_pending&&!CheckIO((struct IORequest *)effects.tail))))return;
    intro_on_effect_lane=0;play_lane(&effects,s);
}
int audio_wait(void){
    int error=0;
    if(effects.pending){WaitIO((struct IORequest *)effects.request);error=effects.request->ioa_Request.io_Error;effects.pending=0;}
    if(effects.tail_pending){WaitIO((struct IORequest *)effects.tail);if(effects.tail->ioa_Request.io_Error)error=effects.tail->ioa_Request.io_Error;effects.tail_pending=0;}
    if(intro.pending){WaitIO((struct IORequest *)intro.request);if(intro.request->ioa_Request.io_Error)error=intro.request->ioa_Request.io_Error;intro.pending=0;}
    if(intro.tail_pending){WaitIO((struct IORequest *)intro.tail);if(intro.tail->ioa_Request.io_Error)error=intro.tail->ioa_Request.io_Error;intro.tail_pending=0;}
    return error;
}
void audio_close(void){
    int i;close_lane(&intro);close_lane(&effects);
    for(i=0;i<15;++i)if(samples[i].data){FreeMem(samples[i].data,samples[i].length);samples[i].data=0;}
    intro_on_effect_lane=0;
}
