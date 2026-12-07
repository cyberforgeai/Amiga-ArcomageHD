#ifndef ARCO_VISUALS_H
#define ARCO_VISUALS_H
#include <graphics/rastport.h>
#define SCREEN_W 640
#define SCREEN_H 512
#define SCREEN_DEPTH 8
#define CARD_W 96
#define CARD_H 170
#define HAND_Y 322
int visuals_init(void);
void visuals_background(struct RastPort *);
void visuals_background_rows(struct RastPort *,int,int);
void visuals_card(struct RastPort *,int,int,int);
void visuals_card_state(struct RastPort *,int,int,int,int);
void visuals_prepare_card(int);
void visuals_prepare_card_state(int,int);
void visuals_blit_card(struct RastPort *,int,int);
void visuals_tower(struct RastPort *,int,int,int,int);
void visuals_wall(struct RastPort *,int,int,int);
void visuals_close(void);
#endif
