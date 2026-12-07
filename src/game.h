#ifndef ARCO_GAME_H
#define ARCO_GAME_H
#include <stdint.h>
#define CARD_COUNT 102
#define HAND_MAX 8
#define BASE_HAND 5
#define WIRE_SIZE 112
enum { TOWER, WALL, BRICKS, GEMS, RECRUITS, BRICKPROD, GEMPROD, RECRUITPROD, FIELD_COUNT };
enum { AGAIN=1, DRAW_DISCARD=2, UNDISCARDABLE=4 };
typedef struct { int v[FIELD_COUNT]; } Person;
typedef struct { const char *name, *desc; int type, cost, prob, flags; } Card;
typedef struct {
    Person p[2];
    uint32_t rng, sequence;
    unsigned char hand[2][HAND_MAX], count[2];
    int turn, forced_discard, result, last_card, last_actor;
} Game;
typedef struct { uint32_t sequence; int actor, slot, discard, card; } Command;
extern const Card cards[CARD_COUNT];
void put(Person *, int, int);
void chg(Person *, int, int);
void damage(Person *, int);
int maxv(int, int);
int halfup(int);
void card_effect(int, Person *, Person *);
void game_init(Game *, uint32_t);
int game_apply(Game *, const Command *);
int game_legal(const Game *, const Command *);
int game_ai(const Game *, Command *);
int game_result(const Game *);
void game_pack(const Game *, unsigned char [WIRE_SIZE]);
int game_unpack(Game *, const unsigned char [WIRE_SIZE]);
uint32_t game_hash(const Game *);
#endif
