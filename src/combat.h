/* A+ affects transient answers for the local hunt only. No writes to the
 * equipment record, skill candidates/bitmap, item box or save data. */
#pragma once
enum { GET_BASE=0xe0b54, GET_SKILL=0xe0da0, ROLL_AFFINITY=0x17885c };
static int active_body(const Hunter *h){
    return h&&h->in_quest&&participating(h)&&h->subject&&h->actor;
}
static int owns_body(const Hunter *h){
    return active_body(h)&&correct_slot(h->profile.slot)&&
        local_actor(h->subject)==h->actor&&read_byte(h->subject+1236)==SB_DB&&
        read_byte(h->subject+1241)==0;
}
typedef struct {uint16_t gu;uint8_t skill,minimum,until;} Bridge;
/* Discrete GU equivalents. Only one tier per effect may answer true.
 * The menu explicitly labels these as GU effects, not SB timing curves. */
static const Bridge tiers[]={
    {1,73,3,0},{3,74,3,0},{5,75,3,0},{7,76,3,0},{8,76,1,3},
    {10,61,4,0},{11,61,2,4},{12,62,3,0},{13,62,1,3},{14,63,3,0},
    {15,77,2,0},{16,101,4,0},{60,72,3,0},
    {87,26,3,0},{90,28,3,0},{91,38,3,0},{92,39,3,0},
    {93,40,3,0},{154,32,3,0},{156,33,4,0},{157,33,2,4},{160,34,3,0},
    {163,65,4,0},{164,65,2,4},{166,66,2,0},{167,64,3,0},
#ifdef SB_PLANNER
    {177,81,3,0},
#endif
    {208,57,3,0},{211,58,3,0},{213,59,3,0},{214,59,1,3},{217,88,3,0}
};
static int tier_active(const Stats *s,const Bridge *t){
    unsigned v=s->level[t->skill];
#ifdef SB_PLANNER
    if(t->skill==62&&s->level[100]>=2)v=3;
#endif
    return v>=t->minimum&&(!t->until||v<t->until);
}
static int bridged(const Stats *s,unsigned id){
    int found=0;
    for(unsigned i=0;i<sizeof tiers/sizeof *tiers;i++)if(tiers[i].skill==id){
        if(tier_active(s,tiers+i))return 1;
        found=-1;
    }
    return found;
}
static int direct(unsigned k){
#ifdef SB_PLANNER
    if(k>=18&&k<=21)return 1;
#endif
    return k==1||k==2||k==3||k==6||k==7||k==8||k==56||
        (k>=13&&k<=17)||(k>=67&&k<=71)||blade_skill_id(k);
}
#ifdef SB_PLANNER
enum { PART_RATE=0x6c208 };
static RmF32GetFn part_get;
static RmF32SetFn part_set;
static Addr part_target;
static void part_rate(RmCallHandle *call,const RmHostApi *api,void *user){
    (void)user;
    Hunter *h=current;
    unsigned enemy=0;
    RmF32 rate={sizeof rate,1,RM_FP_RESULT,0,0};
    if(!part_target||!part_get||!owns_body(h)||api->call_arg(api,call,0,&enemy)||
       enemy!=part_target||part_get(api,call,&rate)||rate.value!=1.3f)return;
    unsigned lv=h->stats.level[81];
    /* Only replace the default GU x1.30 inside our local settlement. */
    if(lv==1||lv==2){
        rate.value=lv==1?1.1f:1.2f;
        part_set(api,call,&rate);
    }
}
#endif
static void skill_answer(RmCallHandle *call,const RmHostApi *api,void *user){
    (void)user;
    Hunter *h=current;
    uint32_t settings=0,id=0,old=0;
    if(!active_body(h)||api->call_arg(api,call,0,&settings)||settings!=h->subject+4||
       api->call_arg(api,call,1,&id)||!id||id>327||api->call_result(api,call,&old)||old>1)return;
    unsigned want=0;
    for(unsigned i=0;i<sizeof tiers/sizeof *tiers;i++)
        if(tiers[i].gu==id){want=tier_active(&h->stats,tiers+i);break;}
#ifdef SB_PLANNER
    if(id==177&&part_get&&h->vital&&h->stats.level[81])want=1;
    if(h->vital&&(id==211||id==213||id==214))want=0;
#endif
    if(old==want||!owns_body(h))return;
    /* Preserve virtual skills supplied by a peer when this hunter did not
     * activate the corresponding GU bit. Do not clear an injected result. */
    if(!want&&!gu_active(h->subject,id))return;
    if(!want&&!(h->crit_log&4)){
        h->crit_log|=4;log_line("suppressed GU skill id=%u",id);
    }
    api->call_set_result(api,call,want);
}
#ifdef SB_PLANNER
#include "conditions.h"
/* The GU to Sunbreak permutation is its own inverse. */
static int element_code(unsigned index){
    static const int type[]={0,1,2,3,5,4,6,8,7,9};
    return index<sizeof type/sizeof *type?type[index]:0;
}
#endif
static void base_answer(RmCallHandle *call,const RmHostApi *api,void *user){
    (void)user;
    Hunter *h=current;
    uint32_t settings=0,k=0,old=0;
    if(!active_body(h)||api->call_arg(api,call,0,&settings)||settings!=h->subject+4||
       api->call_arg(api,call,1,&k)||k>12||api->call_result(api,call,&old)||!owns_body(h))return;
    const Stats *s=&h->stats;
    int value,extra=0;
    if(k<=1){
        value=k?s->affinity:s->attack;
        if(s->level[2]&&method(h->actor,432,0)==1){
            static const int aff[]={0,3,5,7,10,15};
            extra+=k?aff[s->level[2]]:4*s->level[2];
        }
        if(!k&&s->level[3]&&signed_half(h->actor+0x13d6)>0&&half(h->actor+0x13d6)==half(h->actor+0x13d8)){
            static const int peak[]={0,5,10,20};extra+=peak[s->level[3]];
        }
#ifdef SB_PLANNER
    }else if(k==3||k==4){
        /* GU orders Dragon before Ice, and Paralysis before Sleep. */
        value=element_code((unsigned)s->element[k-3]);
#endif
    }else if(k==5||k==6)value=s->amount[k-5];
    else if(k==7)value=s->defense;
    else if(k>=8)value=s->resist[k-8];
    else return;
#ifdef SB_PLANNER
    if(s->level[4]||s->level[5]||s->level[116]||s->level[91]||s->level[103]||h->ramp==GROWTH){
        value=conditional_value(h,k,value,signed_half(h->actor+0x13d6),
                                signed_half(h->actor+0x13d8),signed_half(h->actor+0x13da),
                                k==0&&s->level[5]?ailments(h->actor):0);
    }
#endif
    value+=extra;
    /* The original getter returns a signed halfword. Keep a peer's explicit
     * adjustment to it. The GU caller still applies food and carried items. */
    int native=signed_half(settings+332+2*k);
    if(value==native||(int32_t)old!=native)return;
    api->call_set_result(api,call,(uint32_t)value);
}
static unsigned weak_bonus(unsigned level){return (unsigned[]){0,15,30,50}[level];}
static int weak_zone(Addr actor,Addr monster,Addr part){
    Addr zone=gu(0xbab60,monster,read_byte(part+6),0,0);
    if(!zone)return 0;
    unsigned cut=read_byte(zone),blunt=read_byte(zone+1);
    unsigned w=read_word(actor+0x2b70);
    return (cut*(w&255)>blunt*((w>>8)&255)?cut:blunt)>=45;
}
static unsigned contact_bonus(const Hunter *h,Addr actor,Addr target,Addr part){
    unsigned weak=h->stats.level[8]&&weak_zone(actor,target,part)?weak_bonus(h->stats.level[8]):0;
#ifdef SB_PLANNER
    weak+=roll_bonus(h);
#endif
    return weak;
}
#ifdef SB_PLANNER
#include "gauge.h"
#include "poison.h"
#include "hit_zones.h"
#include "edge.h"
#endif
static void critical(RmCallHandle *call,const RmHostApi *api,void *user){
    (void)user;
    Hunter *h=current;
    uint32_t hit=0,target=0,part=0,actor=0,factor=0;
    if(!owns_body(h)||(!h->stats.level[8]&&!h->stats.level[7]
#ifdef SB_PLANNER
       &&!h->stats.level[10]&&h->ramp!=DAORA&&h->ramp!=BRUTAL
#endif
       )||
       api->call_arg(api,call,1,&hit)||api->call_arg(api,call,2,&target)||
       api->call_arg(api,call,3,&part)||api->call_arg(api,call,4,&actor)||
       api->call_arg(api,call,5,&factor)||actor!=h->actor||!hit||!target||!part||!factor||
       read_word(hit+12)!=actor||read_byte(hit+16)||(read_word(hit+48)&0x20021)!=0x20020){
        api->call_next(api,call);return;
    }
    uint16_t id=(uint16_t)half(hit+0x34),old=(uint16_t)half(hit+0x90);
    unsigned bonus=contact_bonus(h,actor,target,part);
    unsigned weak=bonus;
#ifdef SB_PLANNER
    unsigned transient=roll_bonus(h);
    weak-=transient;
#endif
    int roll=(int16_t)old+(int)bonus;
    uint16_t adjusted=(uint16_t)(roll>INT16_MAX?INT16_MAX:roll);
    int wrote=bonus&&!api->guest_write_bytes(api,hit+0x90,&adjusted,2);
    api->call_next(api,call);
    if(read_word(hit+12)!=actor||half(hit+0x34)!=id)return;
    if(wrote&&half(hit+0x90)==adjusted)api->guest_write_bytes(api,hit+0x90,&old,2);
#ifdef SB_PLANNER
    if(h!=current||actor!=h->actor||!owns_body(h))return;
    if(wrote&&transient&&!(h->crit_log&256)){
        h->crit_log|=256;
        log_line("affinity roll base=%d transient=%u weak=%u applied=%d",
                 (int16_t)old,transient,weak,(int16_t)adjusted);
    }
    if(h->ramp==DAORA){
        daora_contact(&h->clock);
        unsigned bit=h->clock.hits==5?32:16;
        if(!(h->crit_log&bit)){
            h->crit_log|=bit;log_line("Daora chain=%u next affinity +%u",h->clock.hits,daora_bonus(&h->clock));
        }
    }
    /* Only the stock negative physical roll (0.75) is eligible. */
    if(h->ramp==BRUTAL&&read_word(factor)==0x3f400000&&brutal_roll(&h->clock)){
        float mult=1.5f;
        if(!api->guest_write_bytes(api,factor,&mult,sizeof mult)&&!(h->crit_log&64)){
            h->crit_log|=64;log_line("Brutal Strike negative crit -> x1.5");
        }
    }
#endif
    if(wrote&&weak&&!(h->crit_log&1)){
        h->crit_log|=1;log_line("weak point lv=%u bonus=%u",h->stats.level[8],weak);
    }
    /* Only replace the original positive physical crit multiplier of 1.25.
     * A negative roll, a competing multiplier or an elemental hit is left alone. */
    if(h->stats.level[7]&&read_byte(hit+0x54)==2&&read_word(factor)==0x3fa00000){
        float f=(125+5*h->stats.level[7])*.01f;
        if(!api->guest_write_bytes(api,factor,&f,sizeof f)&&!(h->crit_log&2)){
            h->crit_log|=2;log_line("critical boost lv=%u",h->stats.level[7]);
        }
    }
}
