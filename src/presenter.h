#ifndef ARCO_PRESENTER_H
#define ARCO_PRESENTER_H
#include <intuition/screens.h>
#include <graphics/rastport.h>
int presenter_init(struct Screen *);
void presenter_begin(struct RastPort *,int);
int presenter_show(int,int,int,int);
int presenter_back_index(void);
struct BitMap *presenter_front_bitmap(void);
unsigned long presenter_swaps(void);
void presenter_wait_display(void);
int presenter_reserve_back(void);
int presenter_show_reserved(void);
void presenter_cancel_reserved(void);
void presenter_close(void);
#endif
