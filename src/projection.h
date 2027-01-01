/* All balance choices live here. Use the GU series on the equipment record,
 * not the cosmetic model, an index in the item box or an English name. */
#pragma once
#include "catalog.h"

enum { NO_GEM=255, INHERIT=0, NATIVE_SKILLS=5 };
typedef struct {
    uint16_t id;
    Grant skill[2];
} NativeGem;
typedef struct {
    char label[96];
    uint16_t series,appearance;
    uint32_t charm_traits;
    uint8_t kind,rank,holes[SOCKETS],special,template_id;
    int power,bonus,affinity,resist[5],element[2],amount[2];
    unsigned edge,sharp[7];
    Grant skill[NATIVE_SKILLS];
    NativeGem original[SOCKETS];
} Piece;
typedef struct {
    Piece piece[PARTS];
    unsigned material[MATERIALS],hr;
    int extra_raw,extra_def;
} Gear;

/* Translate positive points from each original source. A GU penalty does
 * not consume a level. Values are original balance choices, not a claim
 * that GU and Rise have a one-to-one progression curve. */
static const uint8_t tree_skill[206]={
    [1]=73,[2]=74,[3]=75,[4]=76,[5]=61,[6]=62,[7]=63,[8]=77,
    [18]=1,[19]=56,[21]=67,[22]=68,[23]=70,[24]=69,[25]=71,[26]=72,
    [27]=13,[28]=14,[29]=16,[30]=15,[31]=17,[34]=85,[35]=22,
    [36]=23,[37]=26,[38]=25,[39]=28,[40]=38,[41]=39,[42]=40,[44]=128,
    [67]=51,[69]=24,[70]=6,[71]=8,[72]=131,[74]=11,[75]=7,
    [77]=30,[78]=32,[79]=33,[80]=34,[81]=32,[82]=65,[83]=66,[84]=64,
    [85]=35,[86]=36,[87]=41,[88]=42,[91]=81,[92]=86,[93]=9,[94]=2,
    [95]=3,[97]=103,[98]=91,[99]=92,[102]=132,[115]=57,[117]=58,
    [118]=59,[119]=88,[120]=89,[121]=96,[123]=60,[124]=90,[126]=87,
    [135]=84,[137]=82,
    /* Combined skill trees use the closest relevant effect for this pilot. */
    [150]=65,[152]=8,[153]=131,[155]=25,[157]=23,[158]=65,[159]=131,
    [168]=65,[170]=8,[171]=131,[173]=25,[175]=23,[176]=65,[177]=131,
    [181]=23,[187]=1,[191]=65,[192]=40,[194]=8,[196]=66,[197]=31
};
static Grant convert_tree(unsigned tree,int points,int charm){
    if(tree>=sizeof tree_skill||!tree_skill[tree]||points<=0)return (Grant){0};
    unsigned id=tree_skill[tree],cap=skills[id].cap;
    unsigned levels=((unsigned)points+2)/3;
    if(charm&&levels>3)levels=3;
    if(levels>cap)levels=cap;
    return (Grant){(uint8_t)id,(uint8_t)levels};
}
/* The point budget of a GU jewel can be raised to +10/+15 by a point
 * system mod. Its socket cost is a stable upper bound for this conversion.
 * Stock GU jewels with 1/2 slots yield one level, 3 slots yield two. */
static Grant convert_gem(unsigned tree,int points,unsigned size){
    Grant g=convert_tree(tree,points,0);
    unsigned cap=size==3?2:1;
    if(g.level>cap)g.level=(uint8_t)cap;
    return g;
}
typedef struct {
    uint8_t part;
    uint16_t series;
    uint8_t rank;
    uint16_t slots;
    Grant bonus;
} Conversion;
/* Exact rows outrank the slot template. Rank is the visible GU level.
 * A team item can opt in by adding one row here, without a combat fork. */
static const Conversion conversion[]={
    {WEAPON,1,1,200,{0}}, {WEAPON,1,3,210,{0}},
    {HEAD,611,1,200,{0}},
    {CHEST,1004,1,210,{0}}, {ARMS,1004,1,310,{0}},
    {WAIST,1004,1,310,{0}}, {LEGS,1082,1,410,{0}},
};
static void project(Piece *p,unsigned part,unsigned sockets){
    if(!p->series)return;
    static const unsigned standard[]={0,200,310,421};
    unsigned code=standard[sockets<=3?sockets:3];
    if(part==WEAPON){
        if(!code)code=p->rank>=5?310:200;
        p->special=p->rank>=3?3:2;
    }
    if(part>=HEAD&&part<=LEGS){
        int mapped=0;
        for(unsigned i=0;i<NATIVE_SKILLS;i++)mapped|=p->skill[i].id;
        if(!mapped){
            /* Even a GU-only composite or a cosmetic armor series has a use.
             * No template is ever applied to an empty equipment slot. */
            static const unsigned fallback[]={0,6,56,1,104,31};
            p->skill[0]=(Grant){(uint8_t)fallback[part],1};
            p->template_id=1;
        }
    }
    unsigned best=0;
    for(unsigned i=0;i<sizeof conversion/sizeof *conversion;i++){
        const Conversion *c=conversion+i;
        if(c->part!=part||c->series!=p->series||c->rank>p->rank||c->rank<=best)continue;
        best=c->rank;code=c->slots;
        if(c->bonus.id)p->skill[NATIVE_SKILLS-1]=c->bonus;
    }
    for(unsigned j=SOCKETS;j--;code/=10)p->holes[j]=(uint8_t)(code%10);
}
static int blade_skill_id(unsigned id){
    for(unsigned i=0;i<SB_LEVELS;i++)if(blade_skill[i]==id)return 1;
    return 0;
}
