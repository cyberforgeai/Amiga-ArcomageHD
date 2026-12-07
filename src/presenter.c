/* Only completed hidden frames are installed. Respect both DBufInfo replies. */
#include "presenter.h"
#include <graphics/view.h>
#include <proto/exec.h>
#include <proto/graphics.h>
#include <proto/intuition.h>

static struct Screen *display;
static struct ScreenBuffer *buffers[2];
static struct MsgPort *safe_port,*display_port;
static int front,dx,dy,dw,dh;
static unsigned long swaps;
static int pending_safe,pending_display;

static void wait_safe(void){if(pending_safe){WaitPort(safe_port);GetMsg(safe_port);pending_safe=0;}}
static void wait_display(void){if(pending_display){WaitPort(display_port);GetMsg(display_port);pending_display=0;}}

int presenter_init(struct Screen *s) {
    int i;display=s;front=0;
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
int presenter_back_index(void) {return 1-front;}
struct BitMap *presenter_front_bitmap(void) {return buffers[front]->sb_BitMap;}
unsigned long presenter_swaps(void) {return swaps;}
void presenter_begin(struct RastPort *rp,int preserve) {
    wait_safe();
    rp->BitMap=buffers[1-front]->sb_BitMap;
    if(preserve&&dw&&dh) {
        BltBitMap(buffers[front]->sb_BitMap,dx,dy,rp->BitMap,dx,dy,dw,dh,0xc0,255,0);
        WaitBlit();
    }
}
int presenter_show(int x,int y,int w,int h) {
    int next=1-front,tries=0;
    WaitBlit();
    wait_display();
    while(!ChangeScreenBuffer(display,buffers[next])) {
        if(++tries>=100)return 0;
        WaitTOF();
    }
    /* Safe is consumed before drawing the former front; display is consumed
       before the next change. Rendering can overlap the display notification. */
    pending_safe=pending_display=1;
    front=next;dx=x;dy=y;dw=w;dh=h;++swaps;
    return 1;
}
void presenter_close(void) {
    int i;
    WaitBlit();
    wait_safe();wait_display();
    for(i=0;i<2;++i)if(buffers[i]) {
        buffers[i]->sb_DBufInfo->dbi_SafeMessage.mn_ReplyPort=0;
        buffers[i]->sb_DBufInfo->dbi_DispMessage.mn_ReplyPort=0;
        FreeScreenBuffer(display,buffers[i]);buffers[i]=0;
    }
    if(safe_port){DeleteMsgPort(safe_port);safe_port=0;}
    if(display_port){DeleteMsgPort(display_port);display_port=0;}
}
