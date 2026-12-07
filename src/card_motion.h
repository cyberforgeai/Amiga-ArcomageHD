#ifndef ARCO_CARD_MOTION_H
#define ARCO_CARD_MOTION_H
#include <intuition/screens.h>
int card_motion_init(struct Screen *,int,int);
const char *card_motion_reason(void);
int card_motion_start(int,int,int,int);
void card_motion_move(int,int);
void card_motion_debug(void);
void card_motion_finish(void);
void card_motion_close(void);
#endif
