#include "game.h"
#include <assert.h>
#include <stdio.h>
#include <string.h>
int main(void) {
    Game g,h,before;Command c;unsigned char b[WIRE_SIZE];int seed,i,id,resource,done=0;
    static const int price_cases[]={8,43,87};
    for(i=0;i<3;++i){
        id=price_cases[i];game_init(&g,1);g.hand[0][0]=(unsigned char)id;
        resource=BRICKS+cards[id].type;g.p[0].v[resource]=cards[id].cost-1;
        c.sequence=g.sequence;c.actor=0;c.slot=0;c.discard=0;c.card=id;
        before=g;assert(!game_apply(&g,&c));assert(!memcmp(&g,&before,sizeof(g)));
        g.p[0].v[resource]=cards[id].cost;
        assert(game_apply(&g,&c));assert(g.p[0].v[resource]==0);
    }
    for(seed=1;seed<=100;++seed) {
        game_init(&g,(uint32_t)seed);
        assert(g.count[0]==6 && g.count[1]==5 && g.p[0].v[BRICKS]==7);
        for(i=0;i<2000 && !g.result;++i) {
            assert(game_ai(&g,&c));before=g;
            c.sequence++;assert(!game_apply(&g,&c));assert(!memcmp(&g,&before,sizeof(g)));c.sequence--;
            assert(game_apply(&g,&c));
            game_pack(&g,b);assert(game_unpack(&h,b));assert(game_hash(&g)==game_hash(&h));
            assert(!memcmp(&g,&h,sizeof(g)));
            b[4]=2;assert(!game_unpack(&h,b));
        }
        if(g.result)++done;
    }
    assert(done==100);
    game_init(&g,1);g.hand[0][0]=38;g.p[0].v[GEMS]=10;
    c.sequence=0;c.actor=0;c.slot=0;c.discard=0;c.card=38;
    assert(game_apply(&g,&c));assert(g.forced_discard && g.count[0]==6 && g.turn==0);
    c.sequence=1;c.card=g.hand[0][0];assert(!game_apply(&g,&c));
    c.discard=1;assert(game_apply(&g,&c));assert(!g.forced_discard && g.count[0]==6 && g.turn==0);
    game_init(&g,2);g.hand[0][0]=39;c.sequence=0;c.card=39;c.discard=1;assert(!game_apply(&g,&c));
    g.forced_discard=1;assert(!game_apply(&g,&c));
    g.p[0].v[TOWER]=0;g.p[1].v[TOWER]=0;assert(game_result(&g)==3);
    puts("PASS: exact-price deductions for all resources, 100 completed AI games, deterministic state roundtrips, stale-command rejection, Prism, Lodestone and draw result");
    return 0;
}
