#include "game.h"
#include <stdio.h>
#include <assert.h>
int main(void) {
    static const int ids[]={8,43,87};Game g;Command c;int i,id,resource,before,ok,failed=0;
    Person direct;for(i=0;i<FIELD_COUNT;++i)direct.v[i]=2;
    chg(&direct,BRICKS,-2);printf("direct chg bricks 2-2=%d maxv(0,0)=%d\n",direct.v[BRICKS],maxv(0,0));
    if(direct.v[BRICKS]!=0)failed=1;
    for(i=0;i<3;++i){
        id=ids[i];game_init(&g,1);g.hand[0][0]=(unsigned char)id;
        resource=BRICKS+cards[id].type;g.p[0].v[resource]=cards[id].cost;
        c.sequence=g.sequence;c.actor=0;c.slot=0;c.discard=0;c.card=id;
        before=g.p[0].v[resource];ok=game_apply(&g,&c);
        printf("card=%d type=%d cost=%d resource=%d before=%d after=%d played=%d\n",id,cards[id].type,cards[id].cost,resource,before,g.p[0].v[resource],ok);
        if(!ok||g.p[0].v[resource]!=0)failed=1;
    }
    assert(!failed);puts("PASS exact-price deduction for bricks, gems and recruits");return 0;
}
