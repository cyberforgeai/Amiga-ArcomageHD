/* Native Amiga front end. Core rules derive from Tom Chen's MIT ArcoMage HD. */
#include <exec/memory.h>
#include <dos/dos.h>
#include <intuition/intuition.h>
#include <intuition/screens.h>
#include <graphics/gfxbase.h>
#include <graphics/sprite.h>
#include <graphics/videocontrol.h>
#include <graphics/modeid.h>
#include <graphics/displayinfo.h>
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
#include "presenter.h"
#include "card_motion.h"
#include "palette.h"

struct IntuitionBase *IntuitionBase;
struct GfxBase *GfxBase;
struct Library *IconBase;
static struct Screen *screen;
static struct Window *window;
static struct BitMap *bob_base;
static struct RastPort rp;
static Game game;
static int selected=0, discard_mode=0, quit=0, hotseat=0;
static const char *notice="Left click: play   Right click / D: discard   Esc: quit";
static FILE *logfile;
static int bob_ok,bob_failed;
static int use_bobs,sprite_ready,sprite_ok,sprite_failed,sprite_active;
static int sprite_proof;
static int hidden_slot=-1,shown_tower[2]={-1,-1};
static ULONG render_ticks,render_calls;
static ULONG ticks_now(void) {struct DateStamp t;DateStamp(&t);return ((ULONG)t.ds_Days*1440UL+t.ds_Minute)*3000UL+t.ds_Tick;}

/* vbcc's stdio runtime calls this hook before DOS I/O. Convert Ctrl-C into
   a normal event-loop exit instead of the default immediate runtime abort. */
void _chkabort(void) {if(SetSignal(0,SIGBREAKF_CTRL_C)&SIGBREAKF_CTRL_C)quit=1;}

static void logline(const char *s) {if(logfile){fputs(s,logfile);fputc('\n',logfile);fflush(logfile);}}
static void text(int x,int y,int pen,const char *s) {SetAPen(&rp,pen);Move(&rp,x,y);Text(&rp,(STRPTR)s,(LONG)strlen(s));}
static void rect(int x,int y,int w,int h,int pen) {SetAPen(&rp,pen);RectFill(&rp,x,y,x+w-1,y+h-1);}
static void clear_felt(struct RastPort *target,int x,int y,int w,int h,int world_y) {
    int lo=world_y<314?314:world_y,hi=world_y+h-1<315?world_y+h-1:315;
    SetAPen(target,14);RectFill(target,x,y,x+w-1,y+h-1);
    if(lo<=hi){SetAPen(target,7);RectFill(target,x,y+lo-world_y,x+w-1,y+hi-world_y);}
}
static int who_view(void) {return hotseat?game.turn:0;}
static int card_x(int slot) {return (640-(game.count[who_view()]*104-8))/2+104*slot;}
static int affordable(int actor,int id) {return game.p[actor].v[BRICKS+cards[id].type]>=cards[id].cost;}
static void paint_card(int id,int x,int y,int picked,int face,int dimmed) {
    if(picked){rect(x-2,y-2,CARD_W+4,CARD_H+4,7);}
    visuals_card_state(&rp,face?id:-1,x,y,dimmed);
}
static void paint_hand_card(int slot,int picked) {
    int actor=who_view(),id=game.hand[actor][slot];
    paint_card(id,card_x(slot),HAND_Y-(picked?6:0),picked,1,!affordable(actor,id));
}
static void draw_player(int a,int x,const char *name) {
    char b[40];Person *p=&game.p[a];int i,y,tower_x=a?436:108,wall_x=a?396:212;
    rect(x-1,25,84,14,8);text(x+1,35,game.turn==a?7:1,name);
    for(i=0;i<3;++i) {
        y=43+i*76;
        sprintf(b,"+%d",p->v[BRICKPROD+i]);text(x+5,y+29,2,b);text(x+4,y+28,7,b);
        sprintf(b,"%d",p->v[BRICKS+i]);text(x+6,y+63,2,b);
    }
    visuals_tower(&rp,a,shown_tower[a]>=0?shown_tower[a]:p->v[TOWER],tower_x,290);
    visuals_wall(&rp,p->v[WALL],wall_x,290);
    rect(tower_x,291,96,20,8);sprintf(b,"TOWER %d",p->v[TOWER]);text(tower_x+8,305,7,b);
    rect(wall_x-2,291,36,20,8);sprintf(b,"%d",p->v[WALL]);text(wall_x+4,305,7,b);
}
static void render_into(int scene,int hand,int publish) {
    int i,who=who_view(),first=scene?0:HAND_Y-8,rows=scene?(hand?512:HAND_Y-8):512-(HAND_Y-8);char b[100];
    ULONG started=ticks_now();
    presenter_begin(&rp,!(scene&&hand));
    visuals_background_rows(&rp,first,rows);
    if(scene) {
        draw_player(0,10,hotseat?"PLAYER 1":"CYBERIAN");draw_player(1,548,hotseat?"PLAYER 2":"OPPONENT");
        if(game.last_card>=0)paint_card(game.last_card,272,90,0,1,0);
        rect(0,0,640,22,8);text(12,15,7,"ARCOMAGE HD");
        sprintf(b,"%s   TURN %lu   Tower 50 / Resources 100",hotseat?"HOTSEAT":"VS CPU",(unsigned long)game.sequence);text(216,15,1,b);
        if(game.forced_discard||discard_mode){rect(166,28,308,22,8);text(176,43,7,game.forced_discard?"DISCARD ONE, THEN PLAY AGAIN":"DISCARD MODE: choose a card");}
        if(game.result){rect(156,292,328,20,8);text(168,306,7,game.result==3?"DRAW - N FOR NEW GAME":game.result==1?"PLAYER ONE WINS - N FOR NEW GAME":"PLAYER TWO WINS - N FOR NEW GAME");}
    }
    if(selected>=game.count[who])selected=0;
    if(hand) {
        for(i=0;i<game.count[who];++i)if(i!=hidden_slot)paint_hand_card(i,i==selected);
        rect(0,497,640,15,8);text(12,508,1,notice);
    }
    if(publish&&!presenter_show(0,first,SCREEN_W,rows)){logline("FAIL screen buffer change");quit=1;}
    render_ticks+=ticks_now()-started;++render_calls;
}
static void render_parts(int scene,int hand) {render_into(scene,hand,1);}
static void render(void) {render_parts(1,1);}
static void hover_card(int next) {
    int previous=selected,left,right;
    presenter_begin(&rp,1);
    clear_felt(&rp,card_x(previous)-2,HAND_Y-8,CARD_W+4,CARD_H+10,HAND_Y-8);
    clear_felt(&rp,card_x(next)-2,HAND_Y-8,CARD_W+4,CARD_H+10,HAND_Y-8);
    selected=next;
    paint_hand_card(previous,0);
    paint_hand_card(next,1);
    left=card_x(previous)<card_x(next)?card_x(previous):card_x(next);
    right=card_x(previous)>card_x(next)?card_x(previous):card_x(next);
    if(!presenter_show(left-2,HAND_Y-8,right-left+CARD_W+4,CARD_H+10)){quit=1;logline("FAIL hover buffer change");}
}
static void animate_card_bob(int id,int slot,int actor) {
    int i,index,x0,y0,x,y,oldx[3]={0,0,0},oldy[3]={0,0,0},valid[3]={0,0,0},frames=0;
    int bx,by,bw,bh,left,right,bottom;
    char debug[100];
    struct RastPort cache_rp;
    ULONG first_tick=0,last_tick=0,stamp,max_frame=0,dt;
    x0=actor==who_view()?card_x(slot):272;
    y0=actor==who_view()?HAND_Y-(slot==selected?6:0):28;
    presenter_begin(&rp,1);
    left=x0<272?x0:272;right=(x0>272?x0:272)+CARD_W;
    bx=left-2;by=(y0<90?y0:90)-2;bottom=(y0>90?y0:90)+CARD_H+2;
    bw=right+2-bx;bh=bottom-by;
    if(bw>368||bh>406){logline("FAIL BOB cache bounds");++bob_failed;quit=1;return;}
    BltBitMap(rp.BitMap,bx,by,bob_base,0,0,bw,bh,0xc0,255,0);WaitBlit();
    if(actor==who_view()){
        InitRastPort(&cache_rp);cache_rp.BitMap=bob_base;
        clear_felt(&cache_rp,x0-bx-2,y0-by-2,CARD_W+4,CARD_H+4,y0-2);WaitBlit();
    }
    visuals_prepare_card_state(actor==who_view()?id:-1,actor==who_view()&&!affordable(actor,id));
    for(i=0;i<=20&&!quit;++i) {
        _chkabort();if(quit)break;
        index=presenter_back_index();
        presenter_begin(&rp,0);
        if(!valid[index]){
            if(actor==who_view())BltBitMap(bob_base,x0-bx-2,y0-by-2,rp.BitMap,x0-2,y0-2,CARD_W+4,CARD_H+4,0xc0,255,0);
        }
        else BltBitMap(bob_base,oldx[index]-bx,oldy[index]-by,rp.BitMap,oldx[index],oldy[index],CARD_W,CARD_H,0xc0,255,0);
        x=x0+(272-x0)*i/20;y=y0+(90-y0)*i/20;
        visuals_blit_card(&rp,x,y);oldx[index]=x;oldy[index]=y;valid[index]=1;
        if(!presenter_show(0,0,SCREEN_W,SCREEN_H)){++bob_failed;quit=1;break;}
        if(sprite_proof&&i==10){
            int hold;presenter_wait_display();logline("BOB VISUAL PROOF holding midpoint for ten seconds");
            for(hold=0;hold<500&&!quit;++hold){_chkabort();WaitTOF();}
        }
        stamp=ticks_now();
        if(!frames)first_tick=stamp;else {dt=stamp-last_tick;if(dt>max_frame)max_frame=dt;}
        last_tick=stamp;
        ++frames;
    }
    if(frames==21)++bob_ok;
    sprintf(debug,"BOB frames=%d depth=%d swaps=%lu elapsed_ticks=%lu max_frame_ticks=%lu",frames,SCREEN_DEPTH,presenter_swaps(),last_tick-first_tick,max_frame);logline(debug);
}
static int animate_card_sprite(int id,int slot,int actor) {
    enum {STEPS=30};
    int i,x0=actor==who_view()?card_x(slot):272;
    int y0=actor==who_view()?HAND_Y-(slot==selected?6:0):28;
    int t,eased;
    ULONG first=0,last=0,stamp,dt,max_frame=0;char debug[140];
    if(!card_motion_start(actor==who_view()?id:-1,actor==who_view()&&!affordable(actor,id),x0,y0)){
        ++sprite_failed;logline("SPRITE2 allocation failed; BOB fallback");return 0;
    }
    sprite_active=1;
    sprintf(debug,"SPRITE2 images_bound=2 priority=front prepared_buffers=3 bank=0 chip_free=%lu",AvailMem(MEMF_CHIP));logline(debug);
    if(actor==who_view()){
        presenter_begin(&rp,1);
        clear_felt(&rp,x0-2,y0-2,CARD_W+4,CARD_H+4,y0-2);
        if(!presenter_show(x0-2,y0-2,CARD_W+4,CARD_H+4)){quit=1;return 0;}
        presenter_wait_display();
    }
    for(i=0;i<=STEPS&&!quit;++i){
        _chkabort();if(quit)break;
        /* Update immediately after vertical blank. Integer smoothstep gives
           zero velocity at both ends without an FPU or per-frame rendering. */
        WaitTOF();t=i*1024/STEPS;eased=t*t*(3072-2*t)/(1024*1024);
        card_motion_move(x0+(272-x0)*eased/1024,y0+(90-y0)*eased/1024);
        if(sprite_proof&&i==STEPS/2){
            int hold;
            card_motion_debug();
            logline("SPRITE2 VISUAL PROOF holding midpoint for ten seconds");
            for(hold=0;hold<500&&!quit;++hold){_chkabort();WaitTOF();}
        }
        stamp=ticks_now();if(!i)first=stamp;else{dt=stamp-last;if(dt>max_frame)max_frame=dt;}last=stamp;
    }
    sprintf(debug,"SPRITE2 frames=%d channels=2,3 source=48x170 output=96x170 ease=smoothstep elapsed_ticks=%lu max_frame_ticks=%lu",i,last-first,max_frame);logline(debug);
    if(i!=STEPS+1)return 0;++sprite_ok;return 1;
}
static void action(Command *c,int animate) {
    Game before,after;int i,who=c->actor,old_selected=selected,old_discard=discard_mode,used_sprite=0;
    const char *old_notice=notice;char b[100];
    if(!game_legal(&game,c)){notice="Cannot play/discard that card";render();return;}
    before=game;after=game;if(!game_apply(&after,c))return;
    if(animate&&!use_bobs&&sprite_ready){
        /* Prepare the full-quality final frame before movement. A third buffer
           keeps it protected while the original hand is removed from view. */
        game=after;selected=0;discard_mode=0;
        notice="Click: play   Right click/D: discard   N:new S:save L:load Esc:exit";
        render_into(1,1,0);
        i=presenter_reserve_back();
        game=before;selected=old_selected;discard_mode=old_discard;notice=old_notice;
        if(i)used_sprite=animate_card_sprite(c->card,c->slot,c->actor);
        else{++sprite_failed;logline("SPRITE2 final-frame reservation failed; BOB fallback");}
        if(!used_sprite)presenter_cancel_reserved();
    }
    if(animate&&!used_sprite&&!quit){
        /* A failed sprite setup may leave rp on the prepared endpoint. The
           BOB cache must always begin with the currently displayed old game. */
        presenter_wait_display();rp.BitMap=presenter_front_bitmap();
        if(!bob_base)bob_base=AllocBitMap(368,406,SCREEN_DEPTH,BMF_CLEAR,0);
        if(!bob_base){logline("FAIL BOB cache allocation");++bob_failed;quit=1;}
        else animate_card_bob(c->card,c->slot,c->actor);
    }
    if(quit){card_motion_finish();sprite_active=0;presenter_cancel_reserved();return;}
    game=after;audio_play("deal");
    if(game.result)audio_play(game.result==1?"victory":"defeat");
    else if(game.p[1-who].v[TOWER]<before.p[1-who].v[TOWER]||game.p[1-who].v[WALL]<before.p[1-who].v[WALL])audio_play("damage");
    else if(game.p[who].v[TOWER]>before.p[who].v[TOWER])audio_play("tower_up");
    else if(game.p[who].v[WALL]>before.p[who].v[WALL])audio_play("wall_up");
    else for(i=0;i<3;++i)if(game.p[who].v[BRICKS+i]>before.p[who].v[BRICKS+i]){audio_play(i==0?"brick_up":i==1?"gem_up":"recruit_up");break;}
    sprintf(b,"MOVE seq=%lu actor=%d card=%d discard=%d hash=%08lx",(unsigned long)game.sequence,who,c->card,c->discard,(unsigned long)game_hash(&game));logline(b);
    discard_mode=0;selected=0;notice="Click: play   Right click/D: discard   N:new S:save L:load Esc:exit";
    if(used_sprite){
        if(!presenter_show_reserved()){logline("FAIL full-quality final frame");quit=1;}
        else{presenter_wait_display();logline("SPRITE2 RESTORE full-resolution 96x170 256-colour frame displayed");}
        card_motion_finish();sprite_active=0;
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
    audio_close();if(GfxBase){card_motion_close();WaitBlit();}
    if(window)CloseWindow(window);
    if(bob_base)FreeBitMap(bob_base);
    if(GfxBase)visuals_close();
    if(GfxBase)presenter_close();
    if(screen)CloseScreen(screen);
    if(GfxBase)CloseLibrary((struct Library *)GfxBase);
    if(IntuitionBase)CloseLibrary((struct Library *)IntuitionBase);
    if(logfile)fclose(logfile);
}
int main(int argc,char **argv) {
    int i,frames=0,smoke=0,autoplay=0,motion_test=0;ULONG cls;UWORD code,qual;WORD mx,my;Command c;struct IntuiMessage *msg;
    ULONG display_id=DBLPALHIRESFF_KEY;
    struct DisplayInfo display;char mode_log[160];
    if(argc>2&&!strcmp(argv[1],"--icon"))return make_icon(argv[2]);
    for(i=1;i<argc;++i) {
        if(!strcmp(argv[i],"--smoke")){smoke=1;autoplay=1;}
        else if(!strcmp(argv[i],"--motion-test")){motion_test=1;autoplay=1;}
        else if(!strcmp(argv[i],"--demo"))autoplay=1;
        else if(!strcmp(argv[i],"--bobs"))use_bobs=1;
        else if(!strcmp(argv[i],"--sprite-proof"))sprite_proof=1;
        else if(!strcmp(argv[i],"--pal"))display_id=PAL_MONITOR_ID|HIRESLACE_KEY;
        else if(!strcmp(argv[i],"--dblpal"))display_id=DBLPALHIRESFF_KEY;
    }
    logfile=fopen("PROGDIR:Arcomage.log","w");
    if(argc>1&&!strcmp(argv[1],"--intro-test")) {
        ULONG started;int ok=audio_init()&&audio_loaded()==15&&audio_lanes()==2;
        started=ticks_now();
        if(ok){audio_play("start");Delay(50);audio_play("deal");ok=!audio_wait();}
        sprintf(mode_log,"AUDIO INTRO %s lanes=%d elapsed_ticks=%lu (effect played after 50 ticks)",ok&&ticks_now()-started>=430?"PASS":"FAIL",audio_lanes(),ticks_now()-started);logline(mode_log);
        ok=ok&&ticks_now()-started>=430;audio_close();if(logfile)fclose(logfile);return ok?0:20;
    }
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
    memset(&display,0,sizeof(display));
    if(ModeNotAvailable(display_id)||!GetDisplayInfoData(0,(UBYTE *)&display,sizeof(display),DTAG_DISP,display_id)) {
        logline("FAIL selected display mode unavailable; use --pal for PAL interlace");cleanup();return 20;
    }
    sprintf(mode_log,"MODE id=%08lx interlaced=%d pixel_ns=%d renderer=%s",display_id,!!(display.PropertyFlags&DIPF_IS_LACE),(int)display.PixelSpeed,use_bobs?"BOB":"SPRITE2 hybrid");logline(mode_log);
    screen=OpenScreenTags(0,SA_Width,SCREEN_W,SA_Height,SCREEN_H,SA_Depth,SCREEN_DEPTH,SA_DisplayID,display_id,SA_Title,(ULONG)"Arcomage HD / Amiga",SA_Quiet,TRUE,SA_ShowTitle,FALSE,SA_Type,CUSTOMSCREEN,TAG_DONE);
    if(!screen){logline("FAIL screen");cleanup();return 20;}
    for(i=0;i<256;++i)SetRGB32(&screen->ViewPort,i,(ULONG)palette[i][0]*0x01010101UL,(ULONG)palette[i][1]*0x01010101UL,(ULONG)palette[i][2]*0x01010101UL);
    window=OpenWindowTags(0,WA_CustomScreen,(ULONG)screen,WA_Left,0,WA_Top,0,WA_Width,SCREEN_W,WA_Height,SCREEN_H,WA_Borderless,TRUE,WA_Backdrop,TRUE,WA_Activate,TRUE,WA_RMBTrap,TRUE,WA_IDCMP,IDCMP_RAWKEY|IDCMP_MOUSEBUTTONS|IDCMP_MOUSEMOVE,WA_ReportMouse,TRUE,TAG_DONE);
    if(!window||!presenter_init(screen)||!visuals_init()){logline("FAIL allocation or visual assets");cleanup();return 20;}
    if(!use_bobs)sprite_ready=card_motion_init(screen,(int)display.PixelSpeed,!!(display.PropertyFlags&DIPF_IS_LACE));
    if(!use_bobs&&!sprite_ready){logline(card_motion_reason());use_bobs=1;}
    InitRastPort(&rp);SetFont(&rp,screen->RastPort.Font);SetDrMd(&rp,JAM1);
    logline(use_bobs?"SCREEN 640x512 depth8 256-colour cards 96x170; renderer=BOB":"SCREEN 640x512 depth8 256-colour cards 96x170; renderer=SPRITE2 with prepared sharp endpoint");
    logline(audio_init()?"AUDIO opened audio.device":"AUDIO unavailable");
    sprintf(mode_log,"MEM chip_free=%lu fast_free=%lu",AvailMem(MEMF_CHIP),AvailMem(MEMF_FAST));logline(mode_log);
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
                    if(i!=selected)hover_card(i);
                    if(cls==IDCMP_MOUSEBUTTONS&&(code==SELECTDOWN||code==MENUDOWN))choose(i,discard_mode||code==MENUDOWN);
                }
            }
        }
        if(!game.result && (autoplay||(!hotseat&&game.turn==1)) && frames%40==0 && game_ai(&game,&c))action(&c,1);
        if(smoke && game.sequence>=8){
            logline(use_bobs?(bob_ok==8&&!bob_failed?"SMOKE PASS eight native BOB moves":"SMOKE FAIL BOB animation unavailable"):(sprite_ok==8&&!sprite_failed?"SMOKE PASS eight native SPRITE2 moves and full-quality restoration":"SMOKE FAIL SPRITE2 motion unavailable"));quit=1;
        }
        if(motion_test&&game.sequence>=1){sprintf(mode_log,"PERF render_calls=%lu render_ticks=%lu",render_calls,render_ticks);logline(mode_log);quit=1;}
        ++frames;WaitTOF();
    }
    logline("EXIT clean");cleanup();return (smoke&&(bob_failed||game.sequence<8||(!use_bobs&&(sprite_failed||sprite_ok!=8))))||(motion_test&&(bob_failed||game.sequence<1||(!use_bobs&&sprite_ok!=1)))?20:0;
}
