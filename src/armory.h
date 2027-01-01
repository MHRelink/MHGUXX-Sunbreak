/* Inventory, named rolls and a pure loadout calculator. All counts include
 * items currently worn. Saved combinations are references, never extra stock. */
#pragma once
#include "catalog.h"
enum { PERSONAL, CLASSIC, SUNBREAK };
typedef struct {
    uint8_t part[PARTS], gem[PARTS][SOCKETS], rampage;
} Outfit;
typedef struct {
    char magic[4];
    uint32_t serial, slot;
    uint8_t gear, style, granted, sets, trial_levels, manual[SB_LEVELS], reserved;
    uint8_t stock[CAPACITY];
    Outfit outfit, saved[SETS];
    uint8_t padding[3];
    uint32_t selections; /* Two bits per row. Zero follows the weapon. */
    uint32_t tickets, check;
} Profile;
_Static_assert(sizeof(Outfit)==29 && sizeof(Profile)==368, "SB02 on-disk layout");

typedef struct {
    uint8_t total[SKILLS], level[SKILLS], armor[SKILLS], charm[SKILLS], gems[SKILLS];
    int raw, attack, affinity, defense, resist[5];
} Stats;

static int known(unsigned key){
    return key && key<CAPACITY && (catalog[key].family || catalog[key].name.zh);
}
static unsigned limit(unsigned key){
    if(!known(key))return 0;
    return catalog[key].kind==JEWEL?7u:1u;
}
static unsigned in_use(const Outfit *o, unsigned key){
    if(!key)return 0;
    unsigned n=o->rampage==key;
    for(unsigned i=0;i<PARTS;i++)
        for(unsigned j=0;j<SOCKETS;j++)n+=o->gem[i][j]==key;
    return n;
}
static int fits(unsigned key, unsigned size, unsigned type){
    return !key || (known(key) && catalog[key].kind==type && size>=catalog[key].special);
}
static int wearable(const Profile *p,const Outfit *o){
    uint8_t used[CAPACITY]={0};
    for(unsigned i=0;i<PARTS;i++){
        unsigned key=o->part[i];
        if(!known(key)||catalog[key].kind!=i||!p->stock[key])return 0;
        for(unsigned j=0;j<SOCKETS;j++){
            unsigned gem=o->gem[i][j];
            if(!fits(gem,catalog[key].hole[j],JEWEL)||(gem&&++used[gem]>p->stock[gem]))return 0;
        }
    }
    return fits(o->rampage,catalog[o->part[WEAPON]].special,RAMPAGE)&&
           (!o->rampage||p->stock[o->rampage]);
}
static unsigned selection(const Profile *p,unsigned scroll,unsigned row){
    return (p->selections>>(2*(scroll*SB_ACTIONS+row)))&3u;
}
static int set_action(Profile *p,unsigned scroll,unsigned row,unsigned value){
    if(scroll>=2||row>=SB_ACTIONS||value>(row==3?3u:2u))return 0;
    unsigned pos=2*(scroll*SB_ACTIONS+row);
    p->selections=(p->selections&~(3u<<pos))|(value<<pos);
    return 1;
}
static int valid(const Profile *p){
    if(p->padding[0]||p->padding[1]||p->padding[2]||p->selections>>(4*SB_ACTIONS))return 0;
    for(unsigned j=0;j<2;j++)for(unsigned k=0;k<SB_ACTIONS;k++)
        if(selection(p,j,k)>(k==3?3u:2u))return 0;
    if(p->slot>=3||p->gear>1||p->style>SUNBREAK||p->granted>1||
       p->trial_levels>1||p->reserved||!sb_levels_valid(p->manual)||
       (p->trial_levels&&(p->gear||p->style!=SUNBREAK))||p->tickets>9999)return 0;
    for(unsigned k=0;k<CAPACITY;k++)
        if(p->stock[k]>limit(k)||(!p->granted&&p->stock[k]))return 0;
    const Outfit empty={0};
    if(!p->granted)
        return !p->gear&&!p->sets&&!p->tickets&&!memcmp(&p->outfit,&empty,sizeof empty)&&
               !memcmp(p->saved,(Outfit[SETS]){0},sizeof p->saved);
    if(!wearable(p,&p->outfit))return 0;
    for(unsigned i=0;i<SETS;i++)
        if((p->sets>>i)&1 ? !wearable(p,p->saved+i):memcmp(p->saved+i,&empty,sizeof empty))return 0;
    return 1;
}
static void starter(Profile *p){
    if(p->granted)return;
    p->granted=1;
    p->outfit=(Outfit){.part={1,6,7,8,9,10,31}};
    for(unsigned i=0;i<PARTS;i++)p->stock[p->outfit.part[i]]=1;
    p->stock[36]=p->stock[37]=p->stock[38]=1;
    p->tickets=5;
}
static void configure(Profile *p,unsigned gear,unsigned style){
    if(gear)starter(p);
    p->gear=(uint8_t)gear;
    p->style=(uint8_t)style;
    p->trial_levels=0;
}
/* Preserve each matching socket. Removing an incompatible jewel makes it
 * available instantly. No stock mutation, including on a failed operation. */
static int equip(Profile *p,unsigned part,unsigned key){
    if(part>=PARTS||!known(key)||!p->stock[key]||catalog[key].kind!=part)return 0;
    Outfit next=p->outfit;
    next.part[part]=(uint8_t)key;
    for(unsigned j=0;j<SOCKETS;j++)
        if(!fits(next.gem[part][j],catalog[key].hole[j],JEWEL))next.gem[part][j]=0;
    if(part==WEAPON&&!fits(next.rampage,catalog[key].special,RAMPAGE))next.rampage=0;
    if(!wearable(p,&next))return 0;
    p->outfit=next;
    return 1;
}
static int socket_gem(Profile *p,unsigned part,unsigned hole,unsigned key){
    if(part>=PARTS || hole>SOCKETS || key>=CAPACITY || !p->granted)return 0;
    Outfit next=p->outfit;
    const Item *base=&catalog[next.part[part]];
    if(hole==SOCKETS){
        if(part!=WEAPON||!base->special)return 0;
        next.rampage=(uint8_t)key;
    }else{
        if(!base->hole[hole])return 0;
        next.gem[part][hole]=(uint8_t)key;
    }
    if(!wearable(p,&next))return 0;
    p->outfit=next;
    return 1;
}
static int combo(Profile *p,unsigned index,int save){
    if(!p->granted||index>=SETS)return 0;
    if(save){
        p->sets|=(uint8_t)(1u<<index);
        p->saved[index]=p->outfit;
    }else{
        if(!(p->sets&(1u<<index))||!wearable(p,p->saved+index))return 0;
        p->outfit=p->saved[index];
    }
    return 1;
}
static void add_grants(uint8_t *to,unsigned key){
    if(!key)return;
    const Item *item=catalog+key;
    for(unsigned j=0;j<4;j++){
        const Grant *g=&item->skill[j];
        to[g->id]+=g->level;
    }
}
static void calculate(const Outfit *o,Stats *s){
    static const int percent[]={100,100,100,100,105,106,108,110};
    static const int flat[]={0,3,6,9,7,8,9,10};
    static const int eye[]={0,5,10,15,20,25,30,40};
    static const int bonus[]={0,0,0,1,2,3};
    unsigned count[sizeof family/sizeof *family]={0};
    memset(s,0,sizeof *s);
    for(unsigned i=0;i<PARTS;i++){
        const Item *item=catalog+o->part[i];
        if(i==WEAPON){s->raw=item->power;s->affinity=item->affinity;s->defense=blades[o->part[i]].defense;}
        else if(i==CHARM)add_grants(s->charm,o->part[i]);
        else{
            s->defense+=item->power;
            count[item->family]++;
            for(unsigned n=0;n<5;n++)s->resist[n]+=family[item->family].resist[n];
            add_grants(s->armor,o->part[i]);
        }
        for(unsigned j=0;j<SOCKETS;j++)add_grants(s->gems,o->gem[i][j]);
    }
    add_grants(s->gems,o->rampage);
    for(unsigned k=1;k<sizeof count/sizeof *count;k++)
        for(unsigned n=0;n<5;n++)s->resist[n]+=bonus[count[k]];
    for(unsigned id=1;id<SKILLS;id++){
        unsigned v=s->armor[id]+s->gems[id]+s->charm[id];
        s->total[id]=(uint8_t)v;
        s->level[id]=v>skills[id].cap?skills[id].cap:(uint8_t)v;
    }
    s->attack=s->raw*percent[s->level[1]]/100+flat[s->level[1]];
    s->affinity+=eye[s->level[6]];
}
static void for_blades(const Stats *s,uint8_t *v){
    for(unsigned i=0;i<SB_LEVELS;i++)v[i]=s->level[blade_skill[i]];
    /* The current consumer only implements the perfect swap at level 2. */
    if(v[SB_REDIRECTION]==1)v[SB_REDIRECTION]=0;
}
