/* Read-only native display diagnostics: never opens a screen or changes prefs. */
#include <intuition/intuition.h>
#include <intuition/screens.h>
#include <graphics/gfxbase.h>
#include <graphics/displayinfo.h>
#include <proto/exec.h>
#include <proto/intuition.h>
#include <proto/graphics.h>
#include <stdio.h>
#include <string.h>

struct IntuitionBase *IntuitionBase;
struct GfxBase *GfxBase;

static void report(const char *label,ULONG id) {
    struct NameInfo name;
    struct DisplayInfo display;
    struct DimensionInfo dims;
    struct MonitorInfo monitor;
    memset(&name,0,sizeof(name));memset(&display,0,sizeof(display));
    memset(&dims,0,sizeof(dims));memset(&monitor,0,sizeof(monitor));
    printf("%s id=%08lx availability=%08lx\n",label,id,ModeNotAvailable(id));
    if(GetDisplayInfoData(0,(UBYTE *)&name,sizeof(name),DTAG_NAME,id))printf("  name=%s\n",name.Name);
    if(GetDisplayInfoData(0,(UBYTE *)&display,sizeof(display),DTAG_DISP,id))
        printf("  interlaced=%d attached_sprites=%d sprite_resolution_change=%d flags=%08lx pixel_ns=%d ticks=%d,%d sprite_ticks=%d,%d\n",
            !!(display.PropertyFlags&DIPF_IS_LACE),!!(display.PropertyFlags&DIPF_IS_SPRITES_ATT),
            !!(display.PropertyFlags&DIPF_IS_SPRITES_CHNG_RES),display.PropertyFlags,(int)display.PixelSpeed,
            (int)display.Resolution.x,(int)display.Resolution.y,(int)display.SpriteResolution.x,(int)display.SpriteResolution.y);
    if(GetDisplayInfoData(0,(UBYTE *)&dims,sizeof(dims),DTAG_DIMS,id))
        printf("  nominal=%dx%d max_depth=%d overscan=%dx%d\n",
            dims.Nominal.MaxX-dims.Nominal.MinX+1,dims.Nominal.MaxY-dims.Nominal.MinY+1,
            (int)dims.MaxDepth,dims.MaxOScan.MaxX-dims.MaxOScan.MinX+1,dims.MaxOScan.MaxY-dims.MaxOScan.MinY+1);
    if(GetDisplayInfoData(0,(UBYTE *)&monitor,sizeof(monitor),DTAG_MNTR,id))
        printf("  total_rows=%d color_clocks_per_line=%d\n",(int)monitor.TotalRows,(int)monitor.TotalColorClocks);
}
int main(void) {
    struct Screen *wb;
    IntuitionBase=(struct IntuitionBase *)OpenLibrary("intuition.library",40);
    GfxBase=(struct GfxBase *)OpenLibrary("graphics.library",40);
    if(!IntuitionBase||!GfxBase)return 20;
    wb=LockPubScreen("Workbench");
    if(wb){printf("WORKBENCH actual=%dx%d depth=%d\n",(int)wb->Width,(int)wb->Height,(int)wb->RastPort.BitMap->Depth);report("WORKBENCH",GetVPModeID(&wb->ViewPort));UnlockPubScreen(0,wb);}
    report("DBLPAL_NO_FLICKER",DBLPALHIRESFF_KEY);
    CloseLibrary((struct Library *)GfxBase);CloseLibrary((struct Library *)IntuitionBase);
    return wb?0:20;
}
