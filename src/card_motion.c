/* Two attached AGA sprites only while a card moves; screen palette is untouched. */
#include "card_motion.h"
#include "visuals.h"
#include <graphics/sprite.h>
#include <graphics/videocontrol.h>
#include <graphics/gfxbase.h>
#include <graphics/copper.h>
#include <exec/memory.h>
#include <proto/exec.h>
#include <proto/graphics.h>
#include <proto/intuition.h>
#include <stdio.h>

#define SPRITE_PLANE (8UL*CARD_H)
#define SPRITE_FACE (SPRITE_PLANE*4)
static struct Screen *display;
static UBYTE *faces,*dim_faces,*backface;
static struct ExtSprite *even,*odd;
static int even_num=-1,odd_num=-1,lace;
static struct BitMap bitmap;
static const char *reason="not initialized";
const char *card_motion_reason(void){return reason;}

static int dma_slots_available(void){
    UWORD *c=GfxBase->LOFlist;int i,fetch=-1;
    if(!c)return 0;
    for(i=0;i<4096;i+=2){
        if(c[i]==0xffff&&c[i+1]==0xfffe)break;
        if(c[i]==0x0092)fetch=c[i+1];
    }
    /* Channels 2/3 use the slots through $23. GetExtSprite only reserves
       engines; it does not promise that bitplane DMA leaves those slots free.
       Native DBLPAL uses $18 here, whereas the PAL control uses $38. */
    return fetch>=0x24;
}

static UBYTE *load(const char *name,ULONG bytes){
    char path[100];FILE *f;UBYTE *data=AllocMem(bytes,MEMF_FAST);int ok;
    if(!data)return 0;
    sprintf(path,"PROGDIR:Data/%s",name);f=fopen(path,"rb");
    if(!f){FreeMem(data,bytes);return 0;}
    ok=fread(data,1,bytes,f)==bytes&&fgetc(f)==EOF;fclose(f);
    if(!ok){FreeMem(data,bytes);return 0;}return data;
}
int card_motion_init(struct Screen *s,int pixel_ns,int interlaced){
    struct TagItem tags[]={{VTAG_SPRITERESN_SET,0},{VTAG_SPODD_BASE_SET,0},{VTAG_PF1_TO_SPRITEPRI_SET,4},{TAG_DONE,0}};
    display=s;lace=interlaced;
    if(!dma_slots_available()){reason="bitplane fetch overlaps sprite 2/3 DMA slots; using BOBs";return 0;}
    reason="sprite assets or video-control setup failed";
    faces=load("SpriteCards2.bin",SPRITE_FACE*102);
    dim_faces=load("SpriteCardsDim2.bin",SPRITE_FACE*102);
    backface=load("SpriteBack2.bin",SPRITE_FACE);
    if(!faces||!dim_faces||!backface)return 0;
    tags[0].ti_Data=pixel_ns<=35?SPRITERESN_70NS:SPRITERESN_140NS;
    /* Attached pairs take their bank from SPODD. Leave SPEVEN alone so the
       Workbench pointer retains its normal colour bank. BASE[0..15] is fixed. */
    if(VideoControl(s->ViewPort.ColorMap,tags))return 0;
    /* VideoControl stores these attributes; the already opened screen's
       copper list must be rebuilt before the hardware uses them. */
    MakeScreen(s);RethinkDisplay();
    InitBitMap(&bitmap,4,64,CARD_H);reason="ready";return 1;
}
int card_motion_start(int id,int dimmed,int x,int y){
    struct TagItem normal[]={{SPRITEA_Width,64},{SPRITEA_YReplication,0},{SPRITEA_OutputHeight,CARD_H},{TAG_DONE,0}};
    struct TagItem attached[]={{SPRITEA_Width,64},{SPRITEA_YReplication,0},{SPRITEA_OutputHeight,CARD_H},{SPRITEA_Attached,TRUE},{TAG_DONE,0}};
    struct TagItem get_even[]={{GSTAG_SPRITE_NUM,2},{TAG_DONE,0}};
    struct TagItem get_odd[]={{GSTAG_SPRITE_NUM,3},{TAG_DONE,0}};
    struct TagItem change[]={{TAG_DONE,0}};
    UBYTE *source;int p;
    if(!display||!faces||!dim_faces||!backface)return 0;
    source=id<0?backface:(dimmed?dim_faces:faces)+id*SPRITE_FACE;
    for(p=0;p<4;++p)bitmap.Planes[p]=source+p*SPRITE_PLANE;
    if(lace){normal[1].ti_Data=attached[1].ti_Data=(ULONG)-1;normal[2].ti_Data=attached[2].ti_Data=CARD_H/2;}
    even=AllocSpriteDataA(&bitmap,normal);odd=AllocSpriteDataA(&bitmap,attached);
    if(even&&odd){even_num=GetExtSpriteA(even,get_even);if(even_num>=0)odd_num=GetExtSpriteA(odd,get_odd);}
    if(even_num<0||odd_num<0){card_motion_finish();return 0;}
    /* Reservation alone does not install image pointers into the viewport. */
    if(!ChangeExtSpriteA(&display->ViewPort,even,even,change)||
       !ChangeExtSpriteA(&display->ViewPort,odd,odd,change)){
        card_motion_finish();return 0;
    }
    card_motion_move(x,y);return 1;
}
void card_motion_move(int x,int y){
    if(even_num>=0)MoveSprite(&display->ViewPort,&even->es_SimpleSprite,x,y);
    if(odd_num>=0)MoveSprite(&display->ViewPort,&odd->es_SimpleSprite,x,y);
}
void card_motion_debug(void){
    FILE *f=fopen("PROGDIR:SpriteDebug.txt","w");
    UWORD *c=GfxBase->LOFlist;int i,n;struct ExtSprite *s;
    if(!f)return;
    if(even){
        int x=even->es_SimpleSprite.x,y=even->es_SimpleSprite.y;
        UWORD ignored,on,off;
        card_motion_move(-128,-256);WaitTOF();ignored=*(volatile UWORD *)0xdff00eUL;
        WaitTOF();off=*(volatile UWORD *)0xdff00eUL;
        card_motion_move(x,y);WaitTOF();ignored=*(volatile UWORD *)0xdff00eUL;
        WaitTOF();on=*(volatile UWORD *)0xdff00eUL;
        fprintf(f,"fresh collision off=%04x on=%04x ignored=%04x\n",(unsigned)off,(unsigned)on,(unsigned)ignored);
    }
    fprintf(f,"gfx=%d width=%d fmode=%04x reserved=%02x ext=%02x disable=%d dma=%04x collision=%04x\n",
        (int)GfxBase->LibNode.lib_Version,(int)GfxBase->SpriteWidth,(unsigned)GfxBase->SpriteFMode,
        (unsigned)GfxBase->SpriteReserved,(unsigned)GfxBase->ExtSprites,(int)GfxBase->SprMoveDisable,
        (unsigned)*(volatile UWORD *)0xdff002UL,(unsigned)*(volatile UWORD *)0xdff00eUL);
    for(n=0;n<2;++n){
        s=n?odd:even;if(!s)continue;
        fprintf(f,"sprite%d num=%d x=%d y=%d height=%d words=%d flags=%04x ptr=%08lx mem=%lx\n",
            n,(int)s->es_SimpleSprite.num,(int)s->es_SimpleSprite.x,(int)s->es_SimpleSprite.y,
            (int)s->es_SimpleSprite.height,(int)s->es_wordwidth,(unsigned)s->es_flags,
            (unsigned long)s->es_SimpleSprite.posctldata,(unsigned long)TypeOfMem(s->es_SimpleSprite.posctldata));
        for(i=0;i<32;++i)fprintf(f,"%04x%c",s->es_SimpleSprite.posctldata[i],i%8==7?'\n':' ');
    }
    c=(UWORD *)GfxBase->copinit;
    if(c)for(i=0;i<sizeof(struct copinit)/2;i+=2)
        fprintf(f,"init[%d] %04x=%04x\n",i,(unsigned)c[i],(unsigned)c[i+1]);
    c=GfxBase->LOFlist;
    if(c)for(i=0;i<4096;i+=2){
        UWORD reg=c[i],value=c[i+1];
        if(reg==0xffff&&value==0xfffe)break;
        if(!(reg&1)&&((reg>=0x120&&reg<=0x13e)||(reg>=0x100&&reg<=0x10c)||reg==0x1fc||(reg>=0x8e&&reg<=0x96)))
            fprintf(f,"cop[%d] %04x=%04x\n",i,reg,value);
    }
    fclose(f);
}
void card_motion_finish(void){
    if(even_num>=0||odd_num>=0){card_motion_move(-128,-256);WaitTOF();}
    if(odd_num>=0)FreeSprite(odd_num);if(even_num>=0)FreeSprite(even_num);
    odd_num=even_num=-1;
    if(odd)FreeSpriteData(odd);if(even)FreeSpriteData(even);odd=even=0;
}
void card_motion_close(void){
    card_motion_finish();
    if(faces)FreeMem(faces,SPRITE_FACE*102);if(dim_faces)FreeMem(dim_faces,SPRITE_FACE*102);
    if(backface)FreeMem(backface,SPRITE_FACE);faces=dim_faces=backface=0;display=0;
}
