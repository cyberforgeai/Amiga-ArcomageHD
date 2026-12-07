#include "visuals.h"
#include <exec/memory.h>
#include <proto/exec.h>
#include <proto/graphics.h>
#include <stdio.h>

#define FACE_PLANE_BYTES (12UL*CARD_H)
#define FACE_BYTES (FACE_PLANE_BYTES*SCREEN_DEPTH)
#define BACKGROUND_BYTES (40960UL*SCREEN_DEPTH)
static UBYTE *faces,*dim_faces,*cardback,*background;
static struct BitMap *cardstage,*red,*blue,*body,*wall;
static UBYTE *redmask,*bluemask,*wallmask;

static int readfile(const char *name,void *data,ULONG size) {
    FILE *f;char path[100];int ok;
    sprintf(path,"PROGDIR:Data/%s",name);f=fopen(path,"rb");if(!f)return 0;
    ok=fread(data,1,size,f)==size && fgetc(f)==EOF;fclose(f);return ok;
}
static UBYTE *load_fast(const char *name,ULONG bytes) {
    UBYTE *p=AllocMem(bytes,MEMF_FAST);
    if(!p)p=AllocMem(bytes,MEMF_ANY);
    if(p&&!readfile(name,p,bytes)){FreeMem(p,bytes);p=0;}
    return p;
}
static int load_bitmap(const char *name,struct BitMap **out,int w,int h,UBYTE **mask) {
    char path[100];FILE *f;int p,ok=1;ULONG size;
    *out=AllocBitMap(w,h,SCREEN_DEPTH,BMF_CLEAR,0);if(!*out)return 0;
    size=(*out)->BytesPerRow*h;
    sprintf(path,"PROGDIR:Data/%s",name);f=fopen(path,"rb");if(!f)return 0;
    for(p=0;p<SCREEN_DEPTH&&ok;++p)ok=fread((*out)->Planes[p],1,size,f)==size;
    if(mask){*mask=AllocMem(size,MEMF_CHIP);if(!*mask)ok=0;else if(ok)ok=fread(*mask,1,size,f)==size;}
    if(fgetc(f)!=EOF)ok=0;fclose(f);return ok;
}
int visuals_init(void) {
    faces=load_fast("Cards2.bin",FACE_BYTES*102);
    dim_faces=load_fast("CardsDim2.bin",FACE_BYTES*102);
    cardback=load_fast("CardBack2.bin",FACE_BYTES);
    background=load_fast("Background2.bin",BACKGROUND_BYTES);
    cardstage=AllocBitMap(CARD_W,CARD_H,SCREEN_DEPTH,BMF_CLEAR,0);
    return faces&&dim_faces&&cardback&&background&&cardstage&&
        load_bitmap("TowerRed2.bin",&red,96,132,&redmask)&&
        load_bitmap("TowerBlue2.bin",&blue,96,132,&bluemask)&&
        load_bitmap("TowerBody2.bin",&body,64,144,0)&&
        load_bitmap("Wall2.bin",&wall,32,168,&wallmask);
}
void visuals_background(struct RastPort *rp) {
    visuals_background_rows(rp,0,512);
}
void visuals_background_rows(struct RastPort *rp,int first,int rows) {
    int p,y;ULONG stride=rp->BitMap->BytesPerRow;
    WaitBlit();
    for(p=0;p<SCREEN_DEPTH;++p){
        if(stride==80)CopyMem(background+p*40960UL+first*80UL,rp->BitMap->Planes[p]+first*80UL,rows*80UL);
        else for(y=first;y<first+rows;++y)CopyMem(background+p*40960UL+y*80UL,rp->BitMap->Planes[p]+y*stride,80);
    }
}
void visuals_card(struct RastPort *rp,int id,int x,int y) {
    visuals_card_state(rp,id,x,y,0);
}
void visuals_card_state(struct RastPort *rp,int id,int x,int y,int dimmed) {
    visuals_prepare_card_state(id,dimmed);visuals_blit_card(rp,x,y);
}
void visuals_prepare_card(int id) {
    visuals_prepare_card_state(id,0);
}
void visuals_prepare_card_state(int id,int dimmed) {
    int p;UBYTE *source=id<0?cardback:(dimmed?dim_faces:faces)+id*FACE_BYTES;
    WaitBlit();for(p=0;p<SCREEN_DEPTH;++p)CopyMem(source+p*FACE_PLANE_BYTES,cardstage->Planes[p],FACE_PLANE_BYTES);
}
void visuals_blit_card(struct RastPort *rp,int x,int y) {
    BltBitMapRastPort(cardstage,0,0,rp,x,y,CARD_W,CARD_H,0xc0);WaitBlit();
}
void visuals_tower(struct RastPort *rp,int player,int value,int x,int baseline) {
    int h=value*124/50;
    if(h>124)h=124;if(h<0)h=0;
    if(h)BltBitMapRastPort(body,0,0,rp,x+16,baseline-h,64,h,0xc0);
    BltMaskBitMapRastPort(player?blue:red,0,0,rp,x,baseline-h-132,96,132,0xe0,player?bluemask:redmask);
}
void visuals_wall(struct RastPort *rp,int value,int x,int baseline) {
    int h=value*168/100;if(h>168)h=168;if(h<=0)return;
    BltMaskBitMapRastPort(wall,0,168-h,rp,x,baseline-h,32,h,0xe0,wallmask);
}
void visuals_close(void) {
    WaitBlit();
    if(faces)FreeMem(faces,FACE_BYTES*102);if(cardback)FreeMem(cardback,FACE_BYTES);
    if(dim_faces)FreeMem(dim_faces,FACE_BYTES*102);
    if(background)FreeMem(background,BACKGROUND_BYTES);
    if(cardstage)FreeBitMap(cardstage);if(red)FreeBitMap(red);if(blue)FreeBitMap(blue);if(body)FreeBitMap(body);if(wall)FreeBitMap(wall);
    if(redmask)FreeMem(redmask,1584);if(bluemask)FreeMem(bluemask,1584);if(wallmask)FreeMem(wallmask,672);
}
