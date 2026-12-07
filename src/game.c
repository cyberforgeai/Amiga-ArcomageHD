#include "game.h"
#include <string.h>
#include <limits.h>

int maxv(int a, int b) { return a > b ? a : b; }
int halfup(int n) { return (n + 1) / 2; }
void put(Person *p, int prop, int n) { p->v[prop] = maxv(prop >= BRICKPROD ? 1 : 0, n); }
void chg(Person *p, int prop, int n) { put(p, prop, p->v[prop] + n); }
void damage(Person *p, int n) {
    int d = p->v[WALL] - n;
    chg(p, WALL, -n);
    if (d < 0) chg(p, TOWER, d);
}
static uint32_t random32(Game *g) {
    uint32_t x = g->rng;
    x ^= x << 13; x ^= x >> 17; x ^= x << 5;
    return g->rng = x;
}
static void draw(Game *g, int who) {
    unsigned int total = 0, n;
    int i;
    if (g->count[who] >= HAND_MAX) return;
    for (i=0;i<CARD_COUNT;++i) total += cards[i].prob;
    n = random32(g) % total;
    for (i=0;i<CARD_COUNT-1 && n >= (unsigned)cards[i].prob;++i) n -= cards[i].prob;
    g->hand[who][g->count[who]++] = (unsigned char)i;
}
static void produce(Game *g) {
    int i;
    for (i=0;i<3;++i) chg(&g->p[g->turn], BRICKS+i, g->p[g->turn].v[BRICKPROD+i]);
}
void game_init(Game *g, uint32_t seed) {
    int i,j;
    static const int initial[FIELD_COUNT] = {20,10,5,5,5,2,2,2};
    memset(g,0,sizeof(*g));
    g->rng = seed ? seed : 1;
    g->last_card = g->last_actor = -1;
    for (i=0;i<2;++i) {
        for (j=0;j<FIELD_COUNT;++j) g->p[i].v[j]=initial[j];
        for (j=0;j<BASE_HAND;++j) draw(g,i);
    }
    produce(g); draw(g,0);
}
int game_result(const Game *g) {
    int wins[2],i;
    for (i=0;i<2;++i) wins[i] = g->p[1-i].v[TOWER] <= 0 || g->p[i].v[TOWER] >= 50 ||
        g->p[i].v[BRICKS] >= 100 || g->p[i].v[GEMS] >= 100 || g->p[i].v[RECRUITS] >= 100;
    return wins[0] && wins[1] ? 3 : wins[0] ? 1 : wins[1] ? 2 : 0;
}
int game_legal(const Game *g, const Command *c) {
    const Card *card;
    if (g->result || c->sequence != g->sequence || c->actor != g->turn ||
        c->actor < 0 || c->actor > 1 || c->slot < 0 || c->slot >= g->count[c->actor] ||
        (c->discard != 0 && c->discard != 1)) return 0;
    if (c->card != g->hand[c->actor][c->slot]) return 0;
    card = &cards[c->card];
    /* Upstream canDiscardUndiscardableWhenDDP is false, including forced discard. */
    if (c->discard) return !(card->flags & UNDISCARDABLE);
    return !g->forced_discard && g->p[c->actor].v[BRICKS+card->type] >= card->cost;
}
int game_apply(Game *g, const Command *c) {
    int i, actor, special;
    const Card *card;
    if (!game_legal(g,c)) return 0;
    actor = c->actor; card = &cards[c->card]; special = card->flags;
    if (!c->discard) {
        chg(&g->p[actor], BRICKS+card->type, -card->cost);
        card_effect(c->card,&g->p[actor],&g->p[1-actor]);
    }
    for (i=c->slot;i<g->count[actor]-1;++i) g->hand[actor][i]=g->hand[actor][i+1];
    g->hand[actor][--g->count[actor]]=0;
    g->last_card=c->card; g->last_actor=actor; ++g->sequence;
    g->result=game_result(g);
    if (g->result) return 1;
    if (g->forced_discard) { g->forced_discard=0; draw(g,actor); }
    else if (!c->discard && (special & DRAW_DISCARD)) { g->forced_discard=1; draw(g,actor); }
    else if (!c->discard && (special & AGAIN)) draw(g,actor);
    else { g->turn=1-actor; produce(g); g->result=game_result(g); if (!g->result) draw(g,g->turn); }
    return 1;
}
static int value(const Game *g,int a) {
    const int *p=g->p[a].v,*o=g->p[1-a].v;
    int i,n=0;
    if (g->result) return g->result==3 ? 0 : g->result==a+1 ? 100000 : -100000;
    n=10*(p[TOWER]-o[TOWER])+3*(p[WALL]-o[WALL]);
    for (i=0;i<3;++i) n+=p[BRICKS+i]-o[BRICKS+i]+15*(p[BRICKPROD+i]-o[BRICKPROD+i]);
    return n;
}
int game_ai(const Game *g,Command *out) {
    Command c;
    Game next;
    int slot,d,best=INT_MIN,score,found=0;
    c.sequence=g->sequence; c.actor=g->turn;
    for (slot=0;slot<g->count[g->turn];++slot) for (d=0;d<2;++d) {
        c.slot=slot;c.discard=d;c.card=g->hand[g->turn][slot];
        if (!game_legal(g,&c)) continue;
        next=*g;game_apply(&next,&c);
        score=value(&next,g->turn)-(d?2:0);
        if (!d && (cards[c.card].flags & (AGAIN|DRAW_DISCARD))) score+=8;
        if (!found || score>best) { best=score;*out=c;found=1; }
    }
    return found;
}
static void u32(unsigned char *p,uint32_t n) { p[0]=n>>24;p[1]=n>>16;p[2]=n>>8;p[3]=n; }
static uint32_t r32(const unsigned char *p) { return ((uint32_t)p[0]<<24)|((uint32_t)p[1]<<16)|((uint32_t)p[2]<<8)|p[3]; }
void game_pack(const Game *g,unsigned char b[WIRE_SIZE]) {
    int i,j,k=12;
    memset(b,0,WIRE_SIZE);memcpy(b,"ARCO",4);b[4]=1;
    b[5]=g->turn;b[6]=g->forced_discard;b[7]=g->result;
    u32(b+8,g->sequence);
    for(i=0;i<2;++i) for(j=0;j<FIELD_COUNT;++j) {u32(b+k,(uint32_t)g->p[i].v[j]);k+=4;}
    u32(b+k,g->rng);k+=4;
    for(i=0;i<2;++i) {b[k++]=g->count[i];memcpy(b+k,g->hand[i],HAND_MAX);k+=HAND_MAX;}
    b[k++]=g->last_card+1;b[k]=g->last_actor+1;
}
int game_unpack(Game *g,const unsigned char b[WIRE_SIZE]) {
    Game t;int i,j,k=12;uint32_t n;
    if(memcmp(b,"ARCO",4)||b[4]!=1||b[5]>1||b[6]>1||b[7]>3) return 0;
    memset(&t,0,sizeof(t));t.turn=b[5];t.forced_discard=b[6];t.result=b[7];t.sequence=r32(b+8);
    for(i=0;i<2;++i) for(j=0;j<FIELD_COUNT;++j) {
        n=r32(b+k);k+=4;
        if(n>1000000UL || (j>=BRICKPROD && n<1)) return 0;
        t.p[i].v[j]=(int)n;
    }
    t.rng=r32(b+k);k+=4;if(!t.rng) return 0;
    for(i=0;i<2;++i) {
        t.count[i]=b[k++];if(t.count[i]>HAND_MAX) return 0;
        memcpy(t.hand[i],b+k,HAND_MAX);k+=HAND_MAX;
        for(j=0;j<HAND_MAX;++j) if(t.hand[i][j]>=CARD_COUNT || (j>=t.count[i] && t.hand[i][j])) return 0;
    }
    t.last_card=(int)b[k++]-1;t.last_actor=(int)b[k++]-1;
    if(t.last_card>=CARD_COUNT||t.last_actor>1||((t.last_card<0)!=(t.last_actor<0))||t.result!=game_result(&t)) return 0;
    for(;k<WIRE_SIZE;++k) if(b[k]) return 0;
    *g=t;return 1;
}
uint32_t game_hash(const Game *g) {
    unsigned char b[WIRE_SIZE];uint32_t h=2166136261UL;int i;
    game_pack(g,b);for(i=0;i<WIRE_SIZE;++i) {h^=b[i];h*=16777619UL;}return h;
}
