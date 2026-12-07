#include "game.h"
#include <stdio.h>
int main(void) {
    int id,s,j;Person p,o;
    static const int values[]={0,1,2,5,10,20,49,99};
    for(id=0;id<CARD_COUNT;++id)for(s=0;s<64;++s) {
        for(j=0;j<FIELD_COUNT;++j) {p.v[j]=values[(s+j)%8];o.v[j]=values[((s/8)+j*3)%8];}
        card_effect(id,&p,&o);
        for(j=0;j<FIELD_COUNT;++j)printf("%d ",p.v[j]);
        for(j=0;j<FIELD_COUNT;++j)printf("%d%c",o.v[j],j==FIELD_COUNT-1?'\n':' ');
    }
    return 0;
}
