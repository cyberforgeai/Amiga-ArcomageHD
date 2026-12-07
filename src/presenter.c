/* Only completed hidden frames are installed. Respect both DBufInfo replies. */
#include "presenter.h"
#include <graphics/view.h>
#include <proto/exec.h>
#include <proto/graphics.h>
#include <proto/intuition.h>

static struct Screen *display;
static struct ScreenBuffer *buffers[3];
static struct MsgPort *safe_port,*display_port;
static int front,dx,dy,dw,dh;
static unsigned long swaps;
static unsigned long version,buffer_version[3];
static int reserved=-1;
static int pending_safe,pending_display;

static void wait_safe(void){if(pending_safe){WaitPort(safe_port);GetMsg(safe_port);pending_safe=0;}}
static void wait_display(void){if(pending_display){WaitPort(display_port);GetMsg(display_port);pending_display=0;}}
void presenter_wait_display(void){wait_display();}

int presenter_init(struct Screen *s) {
    int i;display=s;front=0;reserved=-1;version=0;
    buffer_version[0]=0;buffer_version[1]=buffer_version[2]=~0UL;
    safe_port=CreateMsgPort();display_port=CreateMsgPort();
    if(!safe_port||!display_port)return 0;
    buffers[0]=AllocScreenBuffer(s,0,SB_SCREEN_BITMAP);
    buffers[1]=AllocScreenBuffer(s,0,0);
    if(!buffers[0]||!buffers[1])return 0;
    for(i=0;i<2;++i) {
        buffers[i]->sb_DBufInfo->dbi_SafeMessage.mn_ReplyPort=safe_port;
        buffers[i]->sb_DBufInfo->dbi_DispMessage.mn_ReplyPort=display_port;
    }
    return 1;
}
int presenter_back_index(void) {int i;for(i=0;i<3;++i)if(buffers[i]&&i!=front&&i!=reserved)return i;return -1;}
struct BitMap *presenter_front_bitmap(void) {return buffers[front]->sb_BitMap;}
unsigned long presenter_swaps(void) {return swaps;}
void presenter_begin(struct RastPort *rp,int preserve) {
    int target=presenter_back_index();
    wait_safe();
    rp->BitMap=buffers[target]->sb_BitMap;
    if(preserve&&buffer_version[target]!=version) {
        if(buffer_version[target]+1==version&&dw&&dh)
            BltBitMap(buffers[front]->sb_BitMap,dx,dy,rp->BitMap,dx,dy,dw,dh,0xc0,255,0);
        else BltBitMap(buffers[front]->sb_BitMap,0,0,rp->BitMap,0,0,display->Width,display->Height,0xc0,255,0);
        WaitBlit();buffer_version[target]=version;
    }
    /* A prepared but abandoned full frame must never masquerade as an old
       mirror when its buffer is later reused for a partial redraw. */
    if(!preserve)buffer_version[target]=~0UL;
}
static int show_buffer(int next,int x,int y,int w,int h) {
    int tries=0;
    WaitBlit();
    wait_display();
    while(!ChangeScreenBuffer(display,buffers[next])) {
        if(++tries>=100)return 0;
        WaitTOF();
    }
    /* Safe is consumed before drawing the former front; display is consumed
       before the next change. Rendering can overlap the display notification. */
    pending_safe=pending_display=1;
    front=next;dx=x;dy=y;dw=w;dh=h;++swaps;buffer_version[next]=++version;
    return 1;
}
int presenter_show(int x,int y,int w,int h){return show_buffer(presenter_back_index(),x,y,w,h);}
int presenter_reserve_back(void){
    int target=presenter_back_index();
    if(!buffers[2]){
        buffers[2]=AllocScreenBuffer(display,0,0);if(!buffers[2])return 0;
        buffers[2]->sb_DBufInfo->dbi_SafeMessage.mn_ReplyPort=safe_port;
        buffers[2]->sb_DBufInfo->dbi_DispMessage.mn_ReplyPort=display_port;
        buffer_version[2]=~0UL;
    }
    reserved=target;return 1;
}
int presenter_show_reserved(void){
    int target=reserved;if(target<0)return 0;
    reserved=-1;return show_buffer(target,0,0,display->Width,display->Height);
}
void presenter_cancel_reserved(void){reserved=-1;}
void presenter_close(void) {
    int i;
    WaitBlit();
    wait_safe();wait_display();
    for(i=0;i<3;++i)if(buffers[i]) {
        buffers[i]->sb_DBufInfo->dbi_SafeMessage.mn_ReplyPort=0;
        buffers[i]->sb_DBufInfo->dbi_DispMessage.mn_ReplyPort=0;
        FreeScreenBuffer(display,buffers[i]);buffers[i]=0;
    }
    if(safe_port){DeleteMsgPort(safe_port);safe_port=0;}
    if(display_port){DeleteMsgPort(display_port);display_port=0;}
}
