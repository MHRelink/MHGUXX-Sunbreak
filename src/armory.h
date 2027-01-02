/* The GU loadout is a read-only input, never part of a save transaction.
 * Edits are references into a shared pouch. Zero inherits a GU jewel.
 * NO_GEM masks that one jewel locally. Stock counts include equipped pieces. */
#pragma once
#include "projection.h"
typedef struct {
    uint16_t series[PARTS];
    uint8_t gem[PARTS][SOCKETS],charm,rampage,charm_holes[SOCKETS];
    uint32_t selections,charm_traits;
} Outfit;
typedef struct {
    Outfit outfit,saved[SETS];
    uint32_t sets;
} Loadouts;
typedef struct {
    char magic[4];
    uint32_t serial,slot;
    uint8_t stock[CAPACITY];
    Loadouts db;
    uint32_t check;
} Profile;
_Static_assert(sizeof(Outfit)==48&&sizeof(Profile)==476,"SB03 layout");
typedef struct {
    uint8_t total[SKILLS],level[SKILLS],armor[SKILLS],charm[SKILLS],gems[SKILLS];
    uint8_t source[PARTS][SKILLS];
    int raw,attack,affinity,defense,resist[5],element[2],amount[2];
#ifdef SB_PLANNER
    uint32_t base[6];
    uint32_t hand_base[2]; /* internal only; combine after blessings */
#endif
} Stats;

static unsigned selection(const Profile *p,unsigned scroll,unsigned row){
    return (p->db.outfit.selections>>(2*(scroll*SB_ACTIONS+row)))&3u;
}
static int set_action(Profile *p,unsigned scroll,unsigned row,unsigned value){
    if(scroll>=2||row>=SB_ACTIONS||value>(row==3?3u:2u))return 0;
    unsigned pos=2*(scroll*SB_ACTIONS+row);
    p->db.outfit.selections=(p->db.outfit.selections&~(3u<<pos))|(value<<pos);
    return 1;
}
static unsigned in_use(const Outfit *o,unsigned key){
    if(!known(key))return 0;
    unsigned n=(o->rampage==key)+(o->charm==key);
    for(unsigned i=0;i<PARTS;i++)
        for(unsigned j=0;j<SOCKETS;j++)n+=o->gem[i][j]==key;
    return n;
}
static unsigned socket_size(const Outfit *o,const Gear *g,unsigned part,unsigned hole){
    if(part>=PARTS||hole>SOCKETS)return 0;
    if(hole==SOCKETS)return part==WEAPON?g->piece[part].special:0;
    if(part==CHARM&&o->charm)return catalog[o->charm].hole[hole];
    return g->piece[part].holes[hole];
}
static int legal_outfit(const Profile *p,const Outfit *o){
    if(o->selections>>(4*SB_ACTIONS))return 0;
    if(o->charm&&(o->charm_traits||o->series[CHARM]))return 0;
    for(unsigned j=0;j<SOCKETS;j++)
        if(o->charm_holes[j]>4||(o->charm&&o->charm_holes[j]))return 0;
    for(unsigned j=0;j<2;j++)for(unsigned k=0;k<SB_ACTIONS;k++)
        if(((o->selections>>(2*(j*SB_ACTIONS+k)))&3u)>(k==3?3u:2u))return 0;
    if(!fits(o->charm,0,CHARM)||!fits(o->rampage,3,RAMPAGE))return 0;
    for(unsigned i=0;i<PARTS;i++)for(unsigned j=0;j<SOCKETS;j++){
        unsigned k=o->gem[i][j];
        if(k!=NO_GEM&&!fits(k,4,JEWEL))return 0;
    }
    for(unsigned k=1;k<CAPACITY;k++)if(in_use(o,k)>p->stock[k])return 0;
    return 1;
}
static int valid(const Profile *p){
    if(p->slot>=3||p->db.sets>=(1u<<SETS))return 0;
    for(unsigned k=0;k<CAPACITY;k++)if(p->stock[k]>catalog[k].limit)return 0;
    if(!legal_outfit(p,&p->db.outfit))return 0;
    for(unsigned i=0;i<SETS;i++)
        if(p->db.sets>>i&1u ? !legal_outfit(p,p->db.saved+i):
           memcmp(p->db.saved+i,&(Outfit){0},sizeof(Outfit)))return 0;
    return 1;
}
static void reconcile(Outfit *o,const Gear *g){
    for(unsigned i=0;i<PARTS;i++){
        uint16_t series=(i==CHARM&&o->charm)?0:g->piece[i].series;
        int different=series!=o->series[i];
        if(i==CHARM){
            uint32_t traits=o->charm?0:g->piece[i].charm_traits;
            different|=traits!=o->charm_traits;
            o->charm_traits=traits;
            for(unsigned j=0;j<SOCKETS;j++){
                unsigned size=o->charm?0:g->piece[i].holes[j];
                different|=size!=o->charm_holes[j];
                o->charm_holes[j]=(uint8_t)size;
            }
        }
        o->series[i]=series;
        for(unsigned j=0;j<SOCKETS;j++){
            unsigned k=o->gem[i][j],size=socket_size(o,g,i,j);
            if(different||!size||(k!=NO_GEM&&!fits(k,size,JEWEL)))o->gem[i][j]=INHERIT;
        }
        if(i==WEAPON&&(different||!fits(o->rampage,g->piece[i].special,RAMPAGE)))o->rampage=0;
    }
}
/* Only matching GU pieces can recall a set. The player changes GU gear at
 * the native box, so loading a preset can never equip a missing item. */
static int compatible(const Outfit *o,const Gear *g){
    Outfit copy=*o;
    reconcile(&copy,g);
    return !memcmp(&copy,o,sizeof copy);
}
static int combo(Profile *p,const Gear *g,unsigned index,int save){
    if(index>=SETS)return 0;
    if(save){
        p->db.saved[index]=p->db.outfit;
        p->db.sets|=1u<<index;
    }else{
        if(!(p->db.sets>>index&1u)||!compatible(p->db.saved+index,g))return 0;
        p->db.outfit=p->db.saved[index];
    }
    return 1;
}
static int change_charm(Profile *p,const Gear *g,unsigned key){
    if(!fits(key,0,CHARM)||(key&&!p->stock[key]))return 0;
    Outfit *o=&p->db.outfit;
    if(o->charm!=key)memset(o->gem[CHARM],0,SOCKETS);
    o->charm=(uint8_t)key;
    reconcile(o,g);
    return 1;
}
static int socket_gem(Profile *p,const Gear *g,unsigned part,unsigned hole,unsigned key){
    Outfit next=p->db.outfit;
    unsigned rank=socket_size(&next,g,part,hole);
    if(!rank)return 0;
    if(hole==SOCKETS){
        if(!fits(key,rank,RAMPAGE))return 0;
        next.rampage=(uint8_t)key;
    }else{
        if(key!=NO_GEM&&!fits(key,rank,JEWEL))return 0;
        if(key==NO_GEM&&((part==CHARM&&next.charm)||!g->piece[part].original[hole].id))key=0;
        next.gem[part][hole]=(uint8_t)key;
    }
    if(!legal_outfit(p,&next))return 0;
    p->db.outfit=next;
    return 1;
}
#ifdef SB_PLANNER
static const Skill planSkills[SKILLS];
#define ACTIVE_SKILLS planSkills
#else
#define ACTIVE_SKILLS skills
#endif
static void grant(Stats *s,unsigned part,uint8_t *group,Grant value){
    unsigned k=value.id;
    if(!k||k>=SKILLS||!ACTIVE_SKILLS[k].cap)return;
    group[k]+=value.level;
    s->source[part][k]+=value.level;
}
#ifdef SB_PLANNER
static const int status_pct[]={0,5,10,20},status_flat[]={0,1,2,5};
#endif
static void calculate(const Gear *g,const Outfit *o,Stats *s){
    static const int pct[]={100,100,100,100,105,106,108,110};
    static const int flat[]={0,3,6,9,7,8,9,10};
    static const int eye[]={0,5,10,15,20,25,30,40};
    static const int def_pct[]={100,100,100,105,105,108,108,110};
    static const int def_flat[]={0,5,10,10,20,20,35,35};
    static const int def_all[]={0,0,0,0,3,3,5,5};
    static const int resist[]={0,6,12,20};
    static const unsigned res_skill[]={67,68,70,69,71};
    const Piece *w=g->piece;
    memset(s,0,sizeof *s);
    s->raw=w->power;
    for(unsigned part=0;part<PARTS;part++){
        const Piece *p=g->piece+part;
        int borrowed=part==CHARM&&o->charm;
        if(part>0&&part<CHARM)s->defense+=p->power;
        if(part<CHARM)for(unsigned j=0;j<5;j++)s->resist[j]+=p->resist[j];
        if(borrowed)grant(s,part,s->charm,catalog[o->charm].skill);
        else for(unsigned k=0;k<NATIVE_SKILLS;k++)
            grant(s,part,part==CHARM?s->charm:s->armor,p->skill[k]);
        for(unsigned j=0;j<SOCKETS;j++){
            unsigned key=o->gem[part][j];
            if(known(key))grant(s,part,s->gems,catalog[key].skill);
            else if(!key&&!borrowed)for(unsigned n=0;n<2;n++)grant(s,part,s->gems,p->original[j].skill[n]);
        }
    }
    grant(s,WEAPON,s->gems,catalog[o->rampage].skill);
    for(unsigned k=1;k<SKILLS;k++){
        unsigned v=s->armor[k]+s->charm[k]+s->gems[k];
        s->total[k]=(uint8_t)v;
        s->level[k]=v>ACTIVE_SKILLS[k].cap?ACTIVE_SKILLS[k].cap:(uint8_t)v;
    }
    s->attack=s->raw*pct[s->level[1]]/100+flat[s->level[1]];
#ifdef SB_PLANNER
    s->base[0]=s->raw*pct[s->level[1]];
#endif
    s->affinity=w->affinity+eye[s->level[6]];
    if(s->affinity>100)s->affinity=100;
    unsigned d=s->level[56];
    s->defense=(s->defense+w->bonus)*def_pct[d]/100+def_flat[d];
    for(unsigned i=0;i<5;i++){
        unsigned n=s->level[res_skill[i]];
        s->resist[i]+=resist[n]+def_all[d];
        if(n==3)s->defense+=10;
    }
    for(unsigned j=0;j<2;j++){
#ifdef SB_PLANNER
        static const uint8_t elem_skill[]={0,13,14,16,15,17}; /* Ice, Dragon */
#else
        static const uint8_t elem_skill[]={0,13,14,16,17,15}; /* Dragon, Ice */
#endif
        static const int el_pct[]={100,100,100,105,110,120},el_flat[]={0,2,3,4,4,4};
        int type=w->element[j],amt=w->amount[j];
        unsigned rank=type>0&&type<6?s->level[elem_skill[type]]:0;
#ifdef SB_PLANNER
        if(type>=1&&type<=5&&amt>0&&amt<=1000)
            s->hand_base[j]=((unsigned)el_flat[rank]<<24)+(unsigned)amt*el_pct[rank]*100;
        if(type>=6&&type<=9){
            static const unsigned status_skill[]={18,20,19,21}; /* Poison, sleep, paralysis, blast */
            unsigned n=s->level[status_skill[type-6]];
            if(amt>0&&n&&n<=3)amt=amt*(100+status_pct[n])/100+status_flat[n];
        }
#endif
        s->element[j]=type;
        s->amount[j]=amt?amt*el_pct[rank]/100+el_flat[rank]:0;
    }
}
static void for_blades(const Stats *s,uint8_t *v){
    for(unsigned i=0;i<SB_LEVELS;i++)v[i]=s->level[blade_skill[i]];
    if(v[SB_REDIRECTION]==1)v[SB_REDIRECTION]=0;
}
