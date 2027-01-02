/* Relink RM provider. All calls, including native menu actions, run on the
 * game thread. No persistent host pointers are exposed to other modules. */
#if defined(_WIN32)
#define WIN32_LEAN_AND_MEAN
#include <windows.h>
#elif defined(__ANDROID__)
#define _GNU_SOURCE 1
#include <dlfcn.h>
#endif
#include <stddef.h>
#include <stdio.h>
#include <stdarg.h>
#include <string.h>
#include "mod_native.h"
#include "sunbreak_api.h"
#include "focus.h"
#include "armory.h"

#ifndef SB_TEST_UNLOCK
#define SB_TEST_UNLOCK 0
#endif

_Static_assert(offsetof(RmHostApi,last_error)+sizeof(((RmHostApi *)0)->last_error)==992,
               "Review RM ABI 17 prefix");

typedef struct {char name[2][SB_LABEL_BYTES],help[2][SB_HELP_BYTES];} Action;
typedef struct {
    unsigned present,active,count[SB_ACTIONS];
    uint8_t local[2][SB_ACTIONS];
    Action catalog[SB_ACTIONS][SB_OPTIONS];
} Scrolls;
#ifdef SB_PLANNER
typedef struct {
    uint16_t part[8],gem[7][3],ramp;
} Plan;
typedef struct {
    unsigned ends[7],cap,actor,native_max,native_now,native_colour,seen;
} BladeGauge;
enum { GAUGE_COLOUR=0x29cdfc };
enum { MELEE_OUTPUTS=0x178030, ELEMBANE=261, ANTI_WYVERN=269, ANTI_AERIAL=270,
       ANTI_AQUATIC=271, ANTI_SMALL=272, ANTI_BEAST=287 };
enum { BRUTAL=260, RAGING=264, VALSTRAX=278, DAORA=280, IBUSHI=282, NARWA=283, GROWTH=290 };
typedef struct {
    unsigned target,status,seen,pending,period,left;
} Poison;
typedef struct {
    Poison poison[8];
    float full,spent,chain,elapsed,recovery,polish;
    unsigned ailments;
    struct VitalTarget {
        unsigned status,enemy,mask,confirmed,before,part,settle,blighted;
    } vital_targets[8];
    unsigned hits,seed,pulse,settlement,contacts,heaven;
    unsigned blight_token,blight_loss,blight_full,blight_capable;
    float blight;
} CombatClock;
#endif
typedef struct {
#ifdef SB_PLANNER
    Plan hunt_plan;
    BladeGauge gauge;
    unsigned ramp;
    CombatClock clock;
    unsigned vital,berserk_pool,luna_challenge;
#endif
    Scrolls scrolls;
    Profile profile;
#if SB_TEST_UNLOCK
    Profile before_trial;
#endif
    Gear gear;
    Stats stats;
    unsigned loaded,readonly,recovered,in_quest,flags,sandbox;
    unsigned connected,active,seen,reported,started,crit_log;
    uint32_t actor,subject;
    SbSnapshot frozen;
    uint32_t custom;
    uint8_t locked[2][SB_ACTIONS];
} Hunter;
static Hunter hunters[3];
static Hunter *current;
static const RmHostApi *host;
static uint32_t sequence;
static int panel;
static unsigned native_ready;
static void log_line(const char *fmt,...){
    char msg[256]="[sunbreak] ";
    va_list args;
    va_start(args,fmt);
    vsnprintf(msg+11,sizeof msg-11,fmt,args);
    va_end(args);
    host->log(host,1,msg);
}
#include "storage.h"
#ifdef SB_PLANNER
#include "skill_owner.h"
static void unbind_gauge(Hunter *h);
static void bind_gauge(Hunter *h);
#endif
#include "workshop.h"

static Hunter *select_hunter(unsigned slot){
    if(slot>=3)return NULL;
    Hunter *h=hunters+slot;
    if(current!=h){
        if(current&&current->in_quest)return NULL;
        current=h;
#ifdef SB_PLANNER
        if(!h->loaded){h->profile=initial(slot);h->loaded=1;}
#else
        if(!h->loaded)load(h,slot);
#endif
    }
    return h;
}
static int label_copy(char *dest,size_t cap,const char *text){
    if(!text||!*text)return 0;
    size_t n=0;
    while(n<cap&&text[n]){
        if((unsigned char)text[n]<32)return 0;
        n++;
    }
    if(n==cap)return 0;
    memcpy(dest,text,n+1);
    return 1;
}
static void read_scrolls(Scrolls *s,const SbRequest *in){
    s->present=0;
    if(in->size<sizeof(SbScrollRequest))return;
    const SbScrollRequest *ext=(const SbScrollRequest *)in;
    if(ext->tag!=SB_SCROLLS_TAG||ext->active>1||!ext->catalog)return;
    for(unsigned k=0;k<SB_ACTIONS;k++){
        unsigned n=0;
        for(;n<SB_OPTIONS;n++){
            const SbAction *src=&ext->catalog[k][n];
            Action *dest=&s->catalog[k][n];
            if(!src->name[0])break;
            for(unsigned i=0;i<2;i++)
                if(!label_copy(dest->name[i],SB_LABEL_BYTES,src->name[i])||
                   !label_copy(dest->help[i],SB_HELP_BYTES,src->help[i]))return;
        }
        if(n!=(k==3?3u:2u)||ext->local[0][k]>=n||ext->local[1][k]>=n)return;
        s->count[k]=n;
    }
    memcpy(s->local,ext->local,sizeof s->local);
    s->active=ext->active;s->present=1;
}
static unsigned action_index(const Profile *p,const Scrolls *s,unsigned j,unsigned k){
    unsigned value=selection(p,j,k);
    return value&&value<=s->count[k]?value-1:s->local[j][k];
}
static void send_frozen(Hunter *h,SbSnapshot *out){
#ifdef SB_PLANNER
    unsigned capacity=out->size;
    int capacity_status=out->size>=sizeof(SbStatusSnapshot)&&h->frozen.mode==SB_LOADOUT;
#endif
    int extend=out->size>=sizeof(SbScrollSnapshot)&&h->custom;
    *out=h->frozen;
#ifdef SB_PLANNER
    if(capacity_status){
        SbStatusSnapshot *status=(SbStatusSnapshot *)out;
        status->status_tag=SB_STATUS_TAG;
        status->foray=h->stats.level[125];
        status->trigger=h->stats.level[134];
        status->scroll.tag=0;
        if(capacity>=sizeof(SbSwapSnapshot)){
            SbSwapSnapshot *swap=(SbSwapSnapshot *)out;
            swap->swap_tag=SB_SWAP_TAG;
            swap->mail=h->stats.level[115];
            swap->dereliction=h->stats.level[113];
            out->size=sizeof *swap;
            if(capacity>=sizeof(SbVitalSnapshot)){
                SbVitalSnapshot *v=(SbVitalSnapshot *)out;
                v->vital_tag=SB_VITAL_TAG;
                v->up=h->stats.level[58];v->speed=h->stats.level[59];
                v->kushala=h->stats.level[101];v->rite=h->stats.level[112];
                v->lust=h->stats.level[117];
                h->vital=1;
                out->size=sizeof *v;
                if(capacity>=sizeof(SbMantleSnapshot)){
                    SbMantleSnapshot *m=(SbMantleSnapshot *)out;
                    m->mantle_tag=SB_MANTLE_TAG;
                    m->powder=h->stats.level[139];m->heaven=h->stats.level[142];
                    m->extra_wire=h->stats.level[143];m->attack=h->stats.attack;
                    out->size=sizeof *m;
                    if(capacity>=sizeof(SbConditionSnapshot)){
                        SbConditionSnapshot *c=(SbConditionSnapshot *)out;
                        c->condition_tag=SB_CONDITION_TAG;
                        c->latent=h->stats.level[9];
                        c->redirect=h->stats.level[122];
                        out->size=sizeof *c;
                        if(capacity>=sizeof(SbDragonSnapshot)){
                            SbDragonSnapshot *d=(SbDragonSnapshot *)out;
                            d->dragon_tag=SB_DRAGON_TAG;
                            d->conversion=h->stats.level[141];d->furious=h->stats.level[114];
                            d->heart=h->stats.level[103];
                            for(unsigned i=0;i<5;i++)d->resist[i]=h->stats.resist[i];
                            out->size=sizeof *d;
                            if(capacity>=sizeof(SbBloodSnapshot)){
                                SbBloodSnapshot *b=(SbBloodSnapshot *)out;
                                b->blood_tag=SB_BLOOD_TAG;
                                b->awakening=h->stats.level[144];
                                out->size=sizeof *b;
                                if(capacity>=sizeof(SbSurvivalSnapshot)){
                                    SbSurvivalSnapshot *survival=(SbSurvivalSnapshot *)out;
                                    survival->survival_tag=SB_SURVIVAL_TAG;
                                    survival->guts=h->stats.level[132];
                                    out->size=sizeof *survival;
                                    if(capacity>=sizeof(SbBasesSnapshot)){
                                        SbBasesSnapshot *b2=(SbBasesSnapshot *)out;
                                        b2->bases_tag=SB_BASES_TAG;
                                        memcpy(b2->base,h->stats.base,sizeof b2->base);
                                        out->size=sizeof *b2;
                                    }
                                }
                            }
                        }
                    }
                }
            }
        }else out->size=sizeof *status;
    }
#endif
    if(!extend)return;
    SbScrollSnapshot *extra=(SbScrollSnapshot *)out;
    memcpy(extra->choice,h->locked,sizeof h->locked);
    extra->tag=SB_SCROLLS_TAG;
    if(out->size<sizeof *extra)out->size=sizeof *extra;
}
#include "gu_gear.h"
#define STYLE_FLAGS (SB_LOCAL_ON|SB_EQUIPPED|SB_GUILD)
#define OWNER_FLAGS (STYLE_FLAGS|SB_ENABLED|SB_OWNS)
static unsigned frame;
static int follows(unsigned flags){return (flags&STYLE_FLAGS)==STYLE_FLAGS;}
static int participating(const Hunter *h){
    return native_ready&&h&&h->connected&&!h->readonly&&h->active&&
        (h->in_quest?(h->flags&OWNER_FLAGS)==OWNER_FLAGS:(frame-h->seen<8&&follows(h->flags)));
}
#ifdef SB_PLANNER
static int freeze_plan(Hunter *h,unsigned slot,SbSnapshot *out);
static int owns_body(const Hunter *h);
static uint32_t blight_token(uint32_t actor);
static int blight_inflict(uint32_t actor,uint32_t token,uint32_t ticks);
/* This is an opt-in contact rule for the team's single-monster Hub hunt.
 * Never infer the source from HP change, the last enemy hit or proximity. */
static int luna_quest(const Hunter *h){
    if(!h->luna_challenge||!h->actor||read_byte(h->actor+0x1054)!=1)return 0;
    Addr quest=read_word(base+0x188ad90),stage=read_word(base+GAME_CONTROL);
    return quest&&stage&&read_byte(quest+80)==2&&read_word(quest+224)==12000133&&
           read_byte(stage+0x48)==17;
}
static int luna_contact(Hunter *h,Addr enemy){
    if(!enemy||!luna_quest(h))return 0;
    Addr roster=read_word(base+0x1851fe0);
    if(!roster)return 0;
    for(unsigned i=0;i<10;i++){
        if(read_word(roster+28+i*4)!=enemy)continue;
        Addr st=read_word(enemy+0x1428);
        return st&&half(st+0x1b6)<10000&&half(enemy+46576)==181&&
               read_byte(enemy+0x1054)==1&&(int)read_word(st+0x370)>0;
    }
    return 0;
}
static unsigned blight_poll(Hunter *h,unsigned detail){
    CombatClock *c=&h->clock;
    static uint32_t serial;
    if(!c->blight_token){
        if(!++serial)++serial;
        c->blight_token=serial;
    }
    unsigned pulse=c->blight_loss;
    c->blight_loss=0;
    c->blight_capable=!!(detail&SB_BLIGHT_DETAIL);
    if(c->blight_capable){
        if(h->gear.piece[0].series==481)pulse|=SB_SILVER_SLICERS;
        if(luna_quest(h))pulse|=SB_LUNA_CHALLENGE;
        if(c->blight_full&&c->blight>0)pulse|=(unsigned)(c->blight+.999f)<<16;
    }
    return pulse;
}
#endif
static int resolve(const SbRequest *in,SbSnapshot *out){
    if(!host||!native_ready||!in||in->size<sizeof *in||!out||out->size<sizeof *out||
       in->slot>=3||in->weapon!=SB_DB||!in->module||
       strcmp(in->module,"rise-db")||(in->supported&SB_DB_MASK)!=SB_DB_MASK)return -1;
    if(in->phase>SB_REPORT){
        if(in->phase!=SB_VITAL_POLL&&in->phase!=SB_MANTLE_POLL&&
           in->phase!=SB_BLIGHT_POLL&&in->phase!=SB_BLIGHT_CONTACT&&
           in->phase!=SB_BLIGHT_RELIEF)return -1;
#ifdef SB_PLANNER
        Hunter *h=current;
        if(!h||h!=hunters+in->slot||!h->vital||!h->in_quest||!participating(h)||
           h->frozen.mode!=SB_LOADOUT)return -1;
        if(out->size<sizeof(SbVitalPulse))return -1;
        if(in->phase==SB_BLIGHT_POLL||in->phase==SB_BLIGHT_CONTACT||in->phase==SB_BLIGHT_RELIEF){
            unsigned pulse;
            if(in->phase==SB_BLIGHT_CONTACT){
                if(!luna_contact(h,in->flags)||
                   blight_inflict(h->actor,h->clock.blight_token,1200))return -1;
                pulse=1200;
            }else if(in->phase==SB_BLIGHT_RELIEF){
                CombatClock *c=&h->clock;
                if(in->flags||h->stats.level[142]!=3||!c->blight_full||!c->blight_capable||
                   !blight_token(h->actor))return -1;
                /* Adapt Quick Breath's 20% to the remaining duration.
                 * Heaven-Sent does not cure Bloodblight outright. */
                c->blight*=.8f;
                pulse=(unsigned)(c->blight+.999f);
            }else pulse=blight_poll(h,in->flags);
            *out=h->frozen;
            out->size=sizeof(SbVitalPulse);
            ((SbVitalPulse *)out)->pulse=pulse;
            return 0;
        }
        if(in->phase==SB_MANTLE_POLL){
            h->clock.heaven=(in->flags&SB_HEAVEN_ACTIVE)&&h->stats.level[142]==3;
            *out=h->frozen;
            out->size=sizeof(SbVitalPulse);
            ((SbVitalPulse *)out)->pulse=h->clock.contacts;
            h->clock.contacts=0;
            return 0;
        }
        if((in->flags&SB_CLEANSE)&&h->stats.level[117]&&h->stats.level[116])
            h->clock.recovery=1800;
        *out=h->frozen;
        out->size=sizeof(SbVitalPulse);
        ((SbVitalPulse *)out)->pulse=h->clock.pulse;
        h->clock.pulse=0;
        return 0;
#else
        return -1;
#endif
    }
    if(in->phase==SB_REPORT){
        Hunter *h=current;
        if(h!=hunters+in->slot||!h->in_quest)return -1;
#ifdef SB_PLANNER
        Addr previous=h->actor;
#endif
        h->flags=in->flags;
        h->active=0;h->actor=0;
        if(h->frozen.mode==SB_LOADOUT&&(in->flags&OWNER_FLAGS)==OWNER_FLAGS&&
           correct_slot(in->slot)&&h->subject==equipped_info()){
            h->actor=local_actor(h->subject);
            h->active=h->actor!=0;
        }
#ifdef SB_PLANNER
        if(previous&&previous!=h->actor)unbind_gauge(h);
        if(h->active)bind_gauge(h);
        if(previous&&previous!=h->actor)
            h->clock=(CombatClock){.seed=h->clock.seed,.elapsed=h->clock.elapsed};
#endif
        /* Only a valid owner report confirms the current book. Missing or
         * invalid tails must not carry blue over from a previous report. */
        const SbScrollRequest *ext=(const SbScrollRequest *)in;
        unsigned book_known=in->size>=sizeof *ext&&ext->tag==SB_SCROLLS_TAG&&ext->active<2;
        if(book_known)h->scrolls.active=ext->active;
#ifdef SB_PLANNER
        unsigned pool=h->active&&book_known&&ext->active==1&&h->frozen.level[SB_BERSERK];
        if(pool!=h->berserk_pool&&h->stats.level[4]){
            h->reported=0;
            h->started=frame;
        }
        h->berserk_pool=pool;
        publish_owner(h->active);
#endif
        log_line("owner slot=%u flags=%02x active=%u",in->slot,in->flags,h->active);
        *out=h->frozen;
        return 0;
    }
    if(in->phase==SB_TOWN&&current&&current->in_quest)release_hunt(current);
    unsigned capacity=out->size;
    *out=(SbSnapshot){.size=sizeof *out,.slot=in->slot,.weapon=SB_DB,.mode=SB_LOCAL};
    /* The weapon's own switch remains authoritative. Do not even load a
     * sidecar when an unrelated weapon or Guild (non-Rise) style is used. */
    if(!follows(in->flags)){
        if(current&&!current->in_quest)current->connected=current->active=0;
        return 0;
    }
    Hunter *h=select_hunter(in->slot);
    if(!h||h->readonly)return 0;
    if(h->in_quest){out->size=capacity;send_frozen(h,out);return 0;}
#ifdef SB_PLANNER
    h->vital=0;
#endif
    h->flags=in->flags;
    h->seen=frame;
    if(!h->connected||!h->scrolls.present||in->phase==SB_DEPART)read_scrolls(&h->scrolls,in);
    else if(in->size>=sizeof(SbScrollRequest)){
        const SbScrollRequest *ext=(const SbScrollRequest *)in;
        if(ext->tag==SB_SCROLLS_TAG&&ext->active<2){
            int legal=1;
            for(unsigned j=0;j<2;j++)for(unsigned k=0;k<SB_ACTIONS;k++)
                if(ext->local[j][k]>=h->scrolls.count[k])legal=0;
            if(legal)memcpy(h->scrolls.local,ext->local,sizeof h->scrolls.local);
        }
    }
    h->connected=1;
    h->active=in->phase==SB_TOWN;
    out->revision=h->profile.serial;
    if(in->phase==SB_TOWN)return 0;
#ifdef SB_PLANNER
    if(!freeze_plan(h,in->slot,out)){
        h->connected=h->active=0;
        log_line("no usable committed plan, standalone");
        return 0;
    }
#else
    /* Preview and combat resolve the same outfit. A failed snapshot gives
     * the weapon its private options back and does not register an owner. */
    if(!capture(h,0)){log_line("no matching live loadout, standalone");return 0;}
    const Profile *p=&h->profile;
    calculate(&h->gear,&p->db.outfit,&h->stats);
#endif
    out->mode=SB_LOADOUT;
    out->valid=SB_DB_MASK;
    for_blades(&h->stats,out->level);
    if(!++sequence)++sequence;
    out->departure=sequence;
    h->frozen=*out;
    h->custom=h->profile.db.outfit.selections&&h->scrolls.present;
    if(h->custom)for(unsigned j=0;j<2;j++)for(unsigned k=0;k<SB_ACTIONS;k++)
        h->locked[j][k]=(uint8_t)action_index(&h->profile,&h->scrolls,j,k);
    h->reported=h->crit_log=0;h->started=frame;
    h->in_quest=1;
    out->size=capacity;
    send_frozen(h,out);
    log_line("lock slot=%u departure=%u rev=%u W11=%u rank=%u raw=%d atk=%d eye=%d def=%d WEX=%u CB=%u",
             in->slot,sequence,h->frozen.revision,h->gear.piece[0].series,h->gear.piece[0].rank,h->stats.raw,
             h->stats.attack,h->stats.affinity,h->stats.defense,h->stats.level[8],h->stats.level[7]);
    return 0;
}
static const SbRules rules={{sizeof(SbRules),SB_ABI},resolve};
#ifdef SB_PLANNER
static uint32_t blight_token(uint32_t actor){
    Hunter *h=current;
    if(!actor||!h||h->actor!=actor||!h->vital||h->frozen.mode!=SB_LOADOUT||
       !owns_body(h)||signed_half(actor+0x13d6)<=0||half(actor+0x2506)>=256||
       read_byte(actor+0x1054)==255)return 0;
    return h->clock.blight_token;
}
static int blight_set(uint32_t actor,uint32_t token,uint32_t ticks,unsigned full){
    if(!token||token!=blight_token(actor)||ticks>1200)return -1;
    CombatClock *c=&current->clock;
    if((full&&!c->blight_capable)||(c->blight>0&&c->blight_full!=full))return -1;
    c->blight_full=full&&ticks;
    c->blight=(float)ticks;
    return 0;
}
static int blight_apply(uint32_t actor,uint32_t token,uint32_t ticks){
    return blight_set(actor,token,ticks,0);
}
static int blight_inflict(uint32_t actor,uint32_t token,uint32_t ticks){
    return blight_set(actor,token,ticks,1);
}
static const SbBloodblight blight_service={
    {sizeof(SbBloodblight),SB_ABI},blight_token,blight_apply,blight_inflict
};
#endif
/* The old absolute-stat service would replace food, pouch and temporary
 * buffs during collision. A+ publishes only rules and projects base values. */
RM_NATIVE_EXPORT const RmInterfaceHeader *rmod_query_interface(const char *name,uint32_t abi){
    if(!host||!native_ready||!name||abi!=SB_ABI)return NULL;
#ifdef SB_PLANNER
    if(!strcmp(name,SB_BLIGHT))return &blight_service.header;
#endif
    return !strcmp(name,SB_RULES)?&rules.header:NULL;
}

#include "combat.h"
#include "menu.h"
#include "village.h"

static void page(const RmHostApi *api,void *user){
    (void)user;
    if(!native_ready){api->ui_text(api,"原生入口不可用 / Native menu unavailable");return;}
    if(!participating(current)){
        api->ui_text(api,"未启用 · 请装备双刀并选择曙光风格 / Inactive. Equip Dual Blades and select Sunbreak Style.");
        if(current&&current->readonly)api->ui_text(api,"记录异常，保留原文件 / Profile unavailable. Files preserved.");
        return;
    }
    api->ui_text(api,current->in_quest?"曙光双刀 · 任务已锁定 / Active. Locked until town":
        "曙光双刀 · 道具箱 → 更改·出售装备 → 选择装备 → X / Item Box → Change/Sell Equipment → X");
    if(current->recovered)api->ui_text(api,"已跳过损坏记录 / Skipped invalid record");
    if(current->sandbox)api->ui_text(api,"试用中，不保存 / Trial active. No writes.");
}
static void open_editor(const RmHostApi *api,void *user){
    (void)user;
    FocusPanel focus=panel_focus(api);
    if(panel&&focus&&focus(api,panel,1)>0)return;
    if(panel&&!focus)api->ui_panel_remove(api,panel);
    panel=0;
    if(api->ui_page_add(api,"曙光系统 / Sunbreak",page,NULL,&panel))
        api->log(api,3,api->last_error(api));
    else if(focus)focus(api,panel,1);
}
RM_NATIVE_EXPORT int rmod_init(const RmHostApi *api){
    if(!api||api->version!=17||api->size!=992)return -1;
    if(api->setting_action(api,"sunbreak_rules","mods","曙光系统 / Sunbreak",
                           "装备和战斗状态 / Equipment and style status",open_editor,NULL)<1)return -1;
    host=api;
    native_install();
#ifdef SB_PLANNER
    reset_owner();
    log_line("v2.9 combat ABI 1 ready, village=%u",native_ready);
#else
    log_line("v0.4 GU projection ABI 1 ready, village=%u test=%u",native_ready,SB_TEST_UNLOCK);
#endif
    return 0;
}
RM_NATIVE_EXPORT void rmod_shutdown(void){
    /* RM shutdown runs outside the game thread. Town/owner callbacks
     * already release live gauges; never guest_call during teardown. */
#ifdef SB_PLANNER
    reset_owner();
#endif
    native_shutdown();
    host=NULL;current=NULL;
    memset(hunters,0,sizeof hunters);
    sequence=frame=0;panel=0;
}
