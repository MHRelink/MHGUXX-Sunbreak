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
typedef struct {
    Scrolls scrolls;
    Profile profile;
#if SB_TEST_UNLOCK
    Profile before_trial;
#endif
    unsigned loaded,readonly,recovered,imported,in_quest,flags,sandbox;
    unsigned started,finished,reward,connected;
    SbSnapshot frozen;
    uint32_t custom;
    uint8_t locked[2][SB_ACTIONS];
    SbEquipmentSnapshot equipment;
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
#include "workshop.h"

static Hunter *select_hunter(unsigned slot){
    if(slot>=3)return NULL;
    Hunter *h=hunters+slot;
    if(current!=h){
        if(current&&current->in_quest)return NULL;
        current=h;
        if(!h->loaded)load(h,slot);
    }
    return h;
}
static unsigned policy(const Profile *p,unsigned flags){
    if(p->trial_levels)return SB_LOADOUT;
    if(p->style==PERSONAL&&!p->gear)return SB_LOCAL;
    if(p->style==CLASSIC||(p->style==PERSONAL&&!(flags&SB_LOCAL_ON)))return SB_GU;
    return p->gear?SB_LOADOUT:SB_STYLE;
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
static void send_frozen(const Hunter *h,SbSnapshot *out){
    int extend=out->size>=sizeof(SbScrollSnapshot)&&h->custom;
    *out=h->frozen;
    if(!extend)return;
    SbScrollSnapshot *extra=(SbScrollSnapshot *)out;
    memcpy(extra->choice,h->locked,sizeof h->locked);
    extra->tag=SB_SCROLLS_TAG;
    out->size=sizeof *extra;
}
static int resolve(const SbRequest *in,SbSnapshot *out){
    if(!host||!in||in->size<sizeof *in||!out||out->size<sizeof *out||
       in->slot>=3||in->weapon!=SB_DB||in->phase>SB_REPORT||!in->module||
       strcmp(in->module,"rise-db")||(in->supported&SB_DB_MASK)!=SB_DB_MASK)return -1;
    if(in->phase==SB_REPORT){
        if(current!=hunters+in->slot||!current->in_quest)return -1;
        current->flags=in->flags;
        if(in->size>=sizeof(SbScrollRequest)){
            const SbScrollRequest *ext=(const SbScrollRequest *)in;
            if(ext->tag==SB_SCROLLS_TAG&&ext->active<2)current->scrolls.active=ext->active;
        }
        *out=current->frozen;
        return 0;
    }
    if(in->phase==SB_TOWN&&current&&current->in_quest){
        release_hunt(current);
    }
    Hunter *h=select_hunter(in->slot);
    if(!h)return -1;
    if(h->in_quest){send_frozen(h,out);return 0;}
    uint32_t capacity=out->size;
    h->flags=in->flags;
    h->connected=1;
    read_scrolls(&h->scrolls,in);
    const Profile *p=&h->profile;
    *out=(SbSnapshot){.size=sizeof *out,.slot=in->slot,.weapon=in->weapon,
                      .revision=p->serial,.mode=policy(p,in->flags)};
    Stats s;
    if(p->gear)calculate(&p->outfit,&s);
    if(out->mode==SB_LOADOUT){
        out->valid=SB_DB_MASK;
        if(p->gear)for_blades(&s,out->level);
        else memcpy(out->level,p->manual,SB_LEVELS);
    }
    if(in->phase==SB_DEPART){
        if(!++sequence)++sequence;
        out->departure=sequence;
        h->frozen=*out;
        h->custom=p->style==SUNBREAK&&p->selections&&h->scrolls.present;
        if(h->custom)for(unsigned j=0;j<2;j++)for(unsigned k=0;k<SB_ACTIONS;k++)
            h->locked[j][k]=(uint8_t)action_index(p,&h->scrolls,j,k);
        h->in_quest=1;
        out->size=capacity;
        send_frozen(h,out);
        h->equipment=(SbEquipmentSnapshot){0};
        if(p->gear){
            h->equipment=(SbEquipmentSnapshot){.size=sizeof h->equipment,.slot=in->slot,.weapon=SB_DB,
                .revision=p->serial,.departure=sequence,.attack=s.attack,.affinity=s.affinity,.defense=s.defense};
            memcpy(h->equipment.resist,s.resist,sizeof s.resist);
        }
        log_line("lock slot=%u departure=%u revision=%u mode=%u gear=%u attack=%d affinity=%d defense=%d",
                 in->slot,sequence,p->serial,out->mode,p->gear,h->equipment.attack,
                 h->equipment.affinity,h->equipment.defense);
    }
    return 0;
}
static int read_equipment(const SbSnapshot *rules,SbEquipmentSnapshot *out){
    if(!host||!current||!current->in_quest||!rules||rules->size<sizeof *rules||
       !out||out->size<sizeof *out)return -1;
    const SbEquipmentSnapshot *e=&current->equipment;
    if(!e->departure||rules->slot!=e->slot||rules->weapon!=e->weapon||
       rules->revision!=e->revision||rules->departure!=e->departure||
       rules->mode!=current->frozen.mode)return -1;
    *out=*e;
    return 0;
}
static const SbRules rules={{sizeof(SbRules),SB_ABI},resolve};
static const SbEquipment equipment={{sizeof(SbEquipment),SB_ABI},read_equipment};
RM_NATIVE_EXPORT const RmInterfaceHeader *rmod_query_interface(const char *name,uint32_t abi){
    if(!host||!native_ready||!name||abi!=SB_ABI)return NULL;
    if(!strcmp(name,SB_RULES))return &rules.header;
    if(!strcmp(name,SB_EQUIPMENT))return &equipment.header;
    return NULL;
}

#include "menu.h"
#include "village.h"

/* F1 is a read-only diagnostic. All edits require a live village menu. */
static void page(const RmHostApi *api,void *user){
    (void)user;
    const Hunter *h=current;
    api->ui_text(api,"道具箱 → 更改·出售装备 → X / Item Box → Change/Sell Equipment → X");
    if(!native_ready)api->ui_text(api,"原生菜单不可用 / Native menu unavailable");
    if(!h){api->ui_text(api,"等待角色 / Waiting for hunter");return;}
    char text[172];
    const Profile *p=&h->profile;
    snprintf(text,sizeof text,"猎人 / Hunter %u   #%u   %s   %s",p->slot+1,p->serial,
            p->gear?"曙光装备 / SB gear":"GU 装备 / GU gear",
            p->style==PERSONAL?"个人 / Personal":p->style==CLASSIC?"GU 风格 / GU style":"曙光风格 / SB style");
    api->ui_text(api,text);
    if(h->readonly)api->ui_text(api,"记录不可用，独立运行 / Profile unavailable. Standalone.");
    if(h->recovered)api->ui_text(api,"已跳过损坏记录 / Skipped invalid record");
    if(p->trial_levels)api->ui_text(api,"保留旧版试配 / Keeping v0.1 trial levels");
    if(h->sandbox)api->ui_text(api,"测试中，不写入 / Trial active. No writes.");
    if(p->granted){
        Stats s;calculate(&p->outfit,&s);
        snprintf(text,sizeof text,"曙光配装 / Loadout    ATK %d   AFF %+d%%   DEF %d",s.attack,s.affinity,s.defense);
        api->ui_text(api,text);
    }
    if(h->in_quest)api->ui_text(api,"任务中已锁定 / Locked until town");
    if(h->flags&SB_OWNS)api->ui_text(api,"曙光动作生效 / Sunbreak moves active");
    else if(policy(p,h->flags)>=SB_STYLE&&!(h->flags&SB_GUILD))
        api->ui_text(api,"曙光动作需要公会双刀 / Equip Guild Dual Blades for Sunbreak moves");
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
    log_line("v0.3 rules ABI 1 ready, village=%u test=%u",native_ready,SB_TEST_UNLOCK);
    return 0;
}
RM_NATIVE_EXPORT void rmod_shutdown(void){
    native_shutdown();
    host=NULL;current=NULL;
    memset(hunters,0,sizeof hunters);
    sequence=0;panel=0;
}
