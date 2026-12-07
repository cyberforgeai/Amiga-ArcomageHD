/* Native Amiga front end. Core rules derive from Tom Chen's MIT ArcoMage HD. */
#include <exec/memory.h>
#include <intuition/intuition.h>
#include <intuition/screens.h>
#include <graphics/gfxbase.h>
#include <graphics/sprite.h>
#include <graphics/videocontrol.h>
#include <graphics/modeid.h>
#include <workbench/startup.h>
#include <workbench/workbench.h>
#include <proto/exec.h>
#include <proto/intuition.h>
#include <proto/graphics.h>
#include <proto/dos.h>
#include <proto/icon.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "game.h"
#include "audio.h"
#include "visuals.h"
#include "palette.h"

struct IntuitionBase *IntuitionBase;
struct GfxBase *GfxBase;
struct Library *IconBase;
static struct Screen *screen;
static struct Window *window;
static struct BitMap *back,*card_bitmap;
static struct RastPort rp;
static Game game;
static int selected=0, discard_mode=0, quit=0, hotseat=0;
static const char *notice="Left click: play   Right click / D: discard   Esc: quit";
static FILE *logfile;
static int sprite_ok, sprite_failed;
static int hidden_slot=-1,shown_tower[2]={-1,-1};
static int sprite_x_div=2,sprite_y_div=2,sprite_units_checked;

/* vbcc's stdio runtime calls this hook before DOS I/O. Convert Ctrl-C into
   a normal event-loop exit instead of the default immediate runtime abort. */
void _chkabort(void) {if(SetSignal(0,SIGBREAKF_CTRL_C)&SIGBREAKF_CTRL_C)quit=1;}

static void logline(const char *s) {if(logfile){fputs(s,logfile);fputc('\n',logfile);fflush(logfile);}}
static void text(int x,int y,int pen,const char *s) {SetAPen(&rp,pen);Move(&rp,x,y);Text(&rp,(STRPTR)s,(LONG)strlen(s));}
static void rect(int x,int y,int w,int h,int pen) {SetAPen(&rp,pen);RectFill(&rp,x,y,x+w-1,y+h-1);}
static int who_view(void) {return hotseat?game.turn:0;}
static int card_x(int slot) {return (640-(game.count[who_view()]*104-8))/2+104*slot;}
static void paint_card(int id,int x,int y,int picked,int face) {
    if(picked){rect(x-2,y-2,CARD_W+4,CARD_H+4,7);}
    visuals_card(&rp,face?id:-1,x,y);
}
static void draw_player(int a,int x,const char *name) {
    char b[40];Person *p=&game.p[a];int i,y,tower_x=a?436:108,wall_x=a?396:212;
    rect(x-1,25,84,14,8);text(x+1,35,game.turn==a?7:1,name);
    for(i=0;i<3;++i) {
        y=43+i*76;
        sprintf(b,"+%d",p->v[BRICKPROD+i]);text(x+5,y+29,2,b);text(x+4,y+28,7,b);
        sprintf(b,"%d",p->v[BRICKS+i]);text(x+6,y+63,2,b);
    }
    visuals_tower(&rp,a,shown_tower[a]>=0?shown_tower[a]:p->v[TOWER],tower_x,270);
    visuals_wall(&rp,p->v[WALL],wall_x,270);
    rect(tower_x,271,96,20,8);sprintf(b,"TOWER %d",p->v[TOWER]);text(tower_x+8,285,7,b);
    rect(wall_x-2,271,36,20,8);sprintf(b,"%d",p->v[WALL]);text(wall_x+4,285,7,b);
}
static void render_parts(int scene,int hand) {
    int i,who=who_view(),first=scene?0:294,rows=scene?(hand?512:294):218;char b[100];
    visuals_background_rows(&rp,first,rows);
    if(scene) {
        draw_player(0,10,hotseat?"PLAYER 1":"CYBERIAN");draw_player(1,548,hotseat?"PLAYER 2":"OPPONENT");
        if(game.last_card>=0)paint_card(game.last_card,272,70,0,1);
        rect(0,0,640,22,8);text(12,15,7,"ARCOMAGE HD");
        sprintf(b,"%s   TURN %lu   Tower 50 / Resources 100",hotseat?"HOTSEAT":"VS CPU",(unsigned long)game.sequence);text(216,15,1,b);
        if(game.forced_discard||discard_mode){rect(166,28,308,22,8);text(176,43,7,game.forced_discard?"DISCARD ONE, THEN PLAY AGAIN":"DISCARD MODE: choose a card");}
        if(game.result){rect(156,272,328,20,8);text(168,286,7,game.result==3?"DRAW - N FOR NEW GAME":game.result==1?"PLAYER ONE WINS - N FOR NEW GAME":"PLAYER TWO WINS - N FOR NEW GAME");}
    }
    if(selected>=game.count[who])selected=0;
    if(hand) {
        for(i=0;i<game.count[who];++i)if(i!=hidden_slot)paint_card(game.hand[who][i],card_x(i),HAND_Y-(i==selected?6:0),i==selected,1);
        rect(0,497,640,15,8);text(12,508,1,notice);
    }
    WaitBlit();BltBitMapRastPort(back,0,first,window->RPort,0,first,SCREEN_W,rows,0xc0);WaitBlit();
}
static void render(void) {render_parts(1,1);}
static void animate_card(int id,int slot,int actor) {
    struct ExtSprite *even=0,*odd=0;struct RastPort crp;
    struct TagItem at[]={{SPRITEA_Width,64},{SPRITEA_XReplication,-1},{SPRITEA_YReplication,-1},{SPRITEA_OutputHeight,CARD_H/2},{TAG_DONE,0}};
    struct TagItem bt[]={{SPRITEA_Width,64},{SPRITEA_XReplication,-1},{SPRITEA_YReplication,-1},{SPRITEA_OutputHeight,CARD_H/2},{SPRITEA_Attached,TRUE},{TAG_DONE,0}};
    struct TagItem gt[]={{GSTAG_SPRITE_NUM,2},{TAG_DONE,0}};
    struct TagItem ot[]={{GSTAG_SPRITE_NUM,3},{TAG_DONE,0}};
    int n=-1,m=-1,i,x0,y0,x,y;char debug[128];
    InitRastPort(&crp);crp.BitMap=card_bitmap;
    x0=card_x(slot);y0=HAND_Y;
    if(actor!=who_view()){x0=272;y0=28;paint_card(id,x0,y0,0,0);}
    else paint_card(id,x0,y0,0,1);
    WaitBlit();SetRast(&crp,0);WaitBlit();BltBitMap(back,x0,y0,card_bitmap,0,0,CARD_W,CARD_H,0xc0,15,0);WaitBlit();
    even=AllocSpriteDataA(card_bitmap,at);odd=AllocSpriteDataA(card_bitmap,bt);
    sprintf(debug,"SPRITE data even=%lx odd=%lx reserved=%02x gfxflags=%04x",(ULONG)even,(ULONG)odd,(unsigned)GfxBase->SpriteReserved,(unsigned)GfxBase->ChipRevBits0);logline(debug);
    if(even&&odd) {n=GetExtSpriteA(even,gt);if(n>=0)m=GetExtSpriteA(odd,ot);}
    sprintf(debug,"SPRITE allocation even=%d odd=%d",n,m);logline(debug);
    if(n>=0&&m<0){FreeSprite(n);n=-1;}
    if(n>=0) {
        ++sprite_ok;
        logline("SPRITE attached pair 2/3 width64 allocated");
        if(!sprite_units_checked) {
            int hx0,hy0,hx1,hy1;UWORD *d=even->es_SimpleSprite.posctldata;
            MoveSprite(&screen->ViewPort,&even->es_SimpleSprite,0,0);
            hx0=(d[0]&255)*2+(d[4]&1);hy0=(d[0]>>8)+((d[4]&4)<<6);
            MoveSprite(&screen->ViewPort,&even->es_SimpleSprite,100,100);
            hx1=(d[0]&255)*2+(d[4]&1);hy1=(d[0]>>8)+((d[4]&4)<<6);
            sprite_x_div=hx1-hx0==50?1:2;sprite_y_div=hy1-hy0==50?1:2;
            sprintf(debug,"SPRITE units dx=%d dy=%d divide=%d,%d height=%d",hx1-hx0,hy1-hy0,sprite_x_div,sprite_y_div,(int)even->es_SimpleSprite.height);logline(debug);sprite_units_checked=1;
        }
        hidden_slot=actor==who_view()?slot:-1;render();hidden_slot=-1;
        for(i=0;i<=20&&!quit;++i) {
            _chkabort();
            x=x0+(272-x0)*i/20;y=y0+(70-y0)*i/20;
            MoveSprite(&screen->ViewPort,&even->es_SimpleSprite,x/sprite_x_div,y/sprite_y_div);
            MoveSprite(&screen->ViewPort,&odd->es_SimpleSprite,x/sprite_x_div,y/sprite_y_div);WaitTOF();
        }
        MoveSprite(&screen->ViewPort,&even->es_SimpleSprite,-128,-128);
        MoveSprite(&screen->ViewPort,&odd->es_SimpleSprite,-128,-128);WaitTOF();
        FreeSprite(m);FreeSprite(n);
    }else {++sprite_failed;logline("SPRITE allocation failed");notice="Sprite pair unavailable - please close other sprite users";}
    if(odd)FreeSpriteData(odd);if(even)FreeSpriteData(even);
}
static void action(Command *c,int animate) {
    Game before;int i,who=c->actor;char b[100];
    if(!game_legal(&game,c)){notice="Cannot play/discard that card";render();return;}
    before=game;
    if(animate)animate_card(c->card,c->slot,c->actor);
    if(quit)return;
    game_apply(&game,c);audio_play("deal");
    if(game.result)audio_play(game.result==1?"victory":"defeat");
    else if(game.p[1-who].v[TOWER]<before.p[1-who].v[TOWER]||game.p[1-who].v[WALL]<before.p[1-who].v[WALL])audio_play("damage");
    else if(game.p[who].v[TOWER]>before.p[who].v[TOWER])audio_play("tower_up");
    else if(game.p[who].v[WALL]>before.p[who].v[WALL])audio_play("wall_up");
    else for(i=0;i<3;++i)if(game.p[who].v[BRICKS+i]>before.p[who].v[BRICKS+i]){audio_play(i==0?"brick_up":i==1?"gem_up":"recruit_up");break;}
    sprintf(b,"MOVE seq=%lu actor=%d card=%d discard=%d hash=%08lx",(unsigned long)game.sequence,who,c->card,c->discard,(unsigned long)game_hash(&game));logline(b);
    discard_mode=0;selected=0;notice="Click: play   Right click/D: discard   N:new S:save L:load Esc:exit";
    if(animate&&(before.p[0].v[TOWER]!=game.p[0].v[TOWER]||before.p[1].v[TOWER]!=game.p[1].v[TOWER])) {
        shown_tower[0]=before.p[0].v[TOWER];shown_tower[1]=before.p[1].v[TOWER];render();
        for(i=1;i<=4&&!quit;++i){_chkabort();shown_tower[0]=before.p[0].v[TOWER]+(game.p[0].v[TOWER]-before.p[0].v[TOWER])*i/4;shown_tower[1]=before.p[1].v[TOWER]+(game.p[1].v[TOWER]-before.p[1].v[TOWER])*i/4;render_parts(1,0);WaitTOF();}
        shown_tower[0]=shown_tower[1]=-1;
    }else render();
}
static void choose(int slot,int discard) {
    Command c;
    if(game.result||(!hotseat&&game.turn!=0)||slot<0||slot>=game.count[game.turn])return;
    c.sequence=game.sequence;c.actor=game.turn;c.slot=slot;c.discard=discard||game.forced_discard;c.card=game.hand[c.actor][slot];
    action(&c,1);
}
static void save_load(int load) {
    unsigned char b[WIRE_SIZE];FILE *f;Game candidate;int ok=0;
    f=fopen("PROGDIR:Arcomage.sav",load?"rb":"wb");
    if(f) {
        if(load){if(fread(b,1,WIRE_SIZE,f)==WIRE_SIZE && fgetc(f)==EOF && game_unpack(&candidate,b)){game=candidate;ok=1;}}
        else {game_pack(&game,b);ok=fwrite(b,1,WIRE_SIZE,f)==WIRE_SIZE;}
        if(fclose(f))ok=0;
    }
    notice=ok?(load?"Saved game loaded":"Game saved"):(load?"Load failed - original game kept":"Save failed");render();
}
static void new_game(void) {game_init(&game,(uint32_t)(ULONG)FindTask(0)^(uint32_t)game.sequence^0x4152434fUL);selected=0;discard_mode=0;audio_play("start");render();}
static int make_icon(const char *path) {
    struct DiskObject *obj;int ok=0;
    IconBase=OpenLibrary("icon.library",39);if(!IconBase)return 20;
    obj=GetDefDiskObject(WBTOOL);
    if(obj){obj->do_CurrentX=NO_ICON_POSITION;obj->do_CurrentY=NO_ICON_POSITION;ok=PutDiskObject((STRPTR)path,obj);FreeDiskObject(obj);}
    CloseLibrary(IconBase);IconBase=0;return ok?0:20;
}
static void cleanup(void) {
    audio_close();if(GfxBase)WaitBlit();
    if(window)CloseWindow(window);
    if(card_bitmap)FreeBitMap(card_bitmap);if(back)FreeBitMap(back);
    if(GfxBase)visuals_close();
    if(screen)CloseScreen(screen);
    if(GfxBase)CloseLibrary((struct Library *)GfxBase);
    if(IntuitionBase)CloseLibrary((struct Library *)IntuitionBase);
    if(logfile)fclose(logfile);
}
int main(int argc,char **argv) {
    int i,frames=0,smoke=0,autoplay=0;ULONG cls;UWORD code,qual;WORD mx,my;Command c;struct IntuiMessage *msg;
    struct TagItem video[]={{VTAG_SPRITERESN_SET,SPRITERESN_140NS},{TAG_DONE,0}};
    if(argc>2&&!strcmp(argv[1],"--icon"))return make_icon(argv[2]);
    if(argc>1&&!strcmp(argv[1],"--smoke")){smoke=1;autoplay=1;}
    if(argc>1&&!strcmp(argv[1],"--demo"))autoplay=1;
    logfile=fopen("PROGDIR:Arcomage.log","w");
    if(argc>1&&!strcmp(argv[1],"--audio-test")) {
        int ok=audio_init()&&audio_loaded()==15;
        const char *names[]={"deal","tower_up","damage"};
        for(i=0;i<3&&ok;++i){audio_play(names[i]);if(audio_wait())ok=0;}
        logline(ok?"AUDIO PASS 15 loaded, three writes completed without device error":"AUDIO FAIL");
        audio_close();if(logfile)fclose(logfile);return ok?0:20;
    }
    IntuitionBase=(struct IntuitionBase *)OpenLibrary("intuition.library",40);
    GfxBase=(struct GfxBase *)OpenLibrary("graphics.library",40);
    if(!IntuitionBase||!GfxBase){logline("FAIL requires AmigaOS 3.1+");cleanup();return 20;}
    screen=OpenScreenTags(0,SA_Width,SCREEN_W,SA_Height,SCREEN_H,SA_Depth,SCREEN_DEPTH,SA_DisplayID,PAL_MONITOR_ID|HIRESLACE_KEY,SA_Title,(ULONG)"Arcomage HD / Amiga",SA_Quiet,TRUE,SA_ShowTitle,FALSE,SA_Type,CUSTOMSCREEN,TAG_DONE);
    if(!screen){logline("FAIL screen");cleanup();return 20;}
    VideoControl(screen->ViewPort.ColorMap,video);
    for(i=0;i<64;++i)SetRGB32(&screen->ViewPort,i,(ULONG)palette[i][0]*0x01010101UL,(ULONG)palette[i][1]*0x01010101UL,(ULONG)palette[i][2]*0x01010101UL);
    window=OpenWindowTags(0,WA_CustomScreen,(ULONG)screen,WA_Left,0,WA_Top,0,WA_Width,SCREEN_W,WA_Height,SCREEN_H,WA_Borderless,TRUE,WA_Backdrop,TRUE,WA_Activate,TRUE,WA_RMBTrap,TRUE,WA_IDCMP,IDCMP_RAWKEY|IDCMP_MOUSEBUTTONS|IDCMP_MOUSEMOVE,WA_ReportMouse,TRUE,TAG_DONE);
    back=AllocBitMap(SCREEN_W,SCREEN_H,SCREEN_DEPTH,BMF_CLEAR,0);card_bitmap=AllocBitMap(128,CARD_H,4,BMF_CLEAR,0);
    if(!window||!back||!card_bitmap||!visuals_init()){logline("FAIL allocation or visual assets");cleanup();return 20;}
    InitRastPort(&rp);rp.BitMap=back;SetFont(&rp,screen->RastPort.Font);SetDrMd(&rp,JAM1);
    logline("SCREEN 640x512 depth6 OS-managed AGA with original scenery and complete card text");
    logline(audio_init()?"AUDIO opened audio.device":"AUDIO unavailable");
    game_init(&game,1);render();audio_play("start");
    while(!quit) {
        _chkabort();if(quit)break;
        while((msg=(struct IntuiMessage *)GetMsg(window->UserPort))) {
            cls=msg->Class;code=msg->Code;qual=msg->Qualifier;mx=msg->MouseX;my=msg->MouseY;ReplyMsg((struct Message *)msg);
            if(cls==IDCMP_RAWKEY && !(code&0x80)) {
                if(code==0x45||code==0x10)quit=1;
                else if(code==0x36)new_game();
                else if(code==0x22){discard_mode=!discard_mode;render();}
                else if(code==0x25){hotseat=!hotseat;render();}
                else if(code==0x21)save_load(0);
                else if(code==0x28)save_load(1);
                else if(code>=1&&code<=6)choose(code-1,discard_mode||(qual&IEQUALIFIER_LSHIFT));
                else if(code==0x44)choose(selected,discard_mode);
            } else if(cls==IDCMP_MOUSEMOVE||cls==IDCMP_MOUSEBUTTONS) {
                i=(mx-card_x(0))/104;
                if(mx>=card_x(0)&&my>=HAND_Y-8&&my<HAND_Y+CARD_H&&i>=0&&i<game.count[who_view()]&&mx<card_x(i)+CARD_W) {
                    if(i!=selected){selected=i;render_parts(0,1);}
                    if(cls==IDCMP_MOUSEBUTTONS&&(code==SELECTDOWN||code==MENUDOWN))choose(i,discard_mode||code==MENUDOWN);
                }
            }
        }
        if(!game.result && (autoplay||(!hotseat&&game.turn==1)) && frames%40==0 && game_ai(&game,&c))action(&c,1);
        if(smoke && game.sequence>=8){logline(sprite_ok==8&&!sprite_failed?"SMOKE PASS eight native sprite moves":"SMOKE FAIL sprite animation unavailable");quit=1;}
        ++frames;WaitTOF();
    }
    logline("EXIT clean");cleanup();return smoke&&sprite_failed?20:0;
}
