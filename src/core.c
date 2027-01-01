/* Optional rules provider. No game hooks, global content IDs or ROM overlays. */
#if defined(_WIN32)
#define WIN32_LEAN_AND_MEAN
#include <windows.h>
#elif defined(__ANDROID__)
#define _GNU_SOURCE 1
#include <dlfcn.h>
#endif
#include <stddef.h>
#include <stdio.h>
#include <string.h>
#include "mod_native.h"
#include "sunbreak_api.h"
#include "focus.h"

enum { OWN, CLASSIC, SUNBREAK, CUSTOM };
typedef struct {
    char magic[4];
    uint32_t serial, slot, preset;
    uint8_t style, source, level[SB_LEVELS];
    uint32_t check;
} Profile;
_Static_assert(sizeof(Profile)==32, "SB01 layout");
/* Current headers append v18 fields. The manifest requests the frozen v17 view. */
_Static_assert(offsetof(RmHostApi,last_error)+sizeof(((RmHostApi *)0)->last_error)==992,
               "Review RM ABI 17 prefix");

typedef struct {
    Profile profile, edit;
    unsigned loaded, readonly, in_quest, departure, flags, recovered;
    SbSnapshot frozen;
} Hunter;
static Hunter hunters[3];
static Hunter *current;
static const RmHostApi *host;
static uint32_t sequence;
static const char *message;
static int panel;

/* Alternate two complete records per slot. Ignore a torn record, keep foreign
 * or future formats read-only, and never write on initial load or departure. */
static uint32_t checksum(const Profile *p){
    const unsigned char *s=(const unsigned char *)p;
    uint32_t hash=2166136261u;
    for(size_t i=0;i<sizeof(*p)-4;i++) hash=(hash^s[i])*16777619u;
    return hash;
}
static int valid(const Profile *p){
    return p->slot<3 && p->preset<=CUSTOM && p->style<=1 && p->source<=1 &&
           sb_levels_valid(p->level);
}
static void filename(char *out,unsigned slot,unsigned index){
    snprintf(out,48,"save_0/sunbreak_%u_%c.bin",slot,index?'b':'a');
}
static void load(Hunter *h,unsigned slot){
    Profile p={{'S','B','0','1'},0,slot,OWN,1,1,{0,0,2,0,0,0,0,0,3,2},0};
    for(unsigned i=0;i<2;i++){
        char path[48]; filename(path,slot,i);
        if(!host->save_exists(host,path))continue;
        int n=0;
        void *data=NULL;
        if(host->save_read(host,path,&data,&n,4096)||!data){
            h->readonly=1;
            continue;
        }
        Profile f;
        if(n==sizeof f)memcpy(&f,data,sizeof f);
        host->asset_free(data);
        if(n<(int)sizeof f){h->recovered=1;continue;}
        if(n!=sizeof f || memcmp(f.magic,"SB01",4) || f.slot!=slot){
            h->readonly=1; continue;
        }
        if(!valid(&f)||!f.serial||((f.serial-1)&1u)!=i||f.check!=checksum(&f)){
            h->recovered=1;continue;
        }
        if(f.serial>p.serial)p=f;
    }
    if(h->readonly)p.preset=OWN;
    h->profile=h->edit=p;
    h->loaded=1;
    char line[144];
    snprintf(line,sizeof line,"[sunbreak] slot=%u revision=%u preset=%u readonly=%u recovered=%u",
             slot,p.serial,p.preset,h->readonly,h->recovered);
    host->log(host,1,line);
}
static int apply(Hunter *h,Profile next){
    if(h!=current||h->readonly||h->in_quest||!valid(&next)||
       next.slot!=h->profile.slot||next.serial!=h->profile.serial||next.serial==UINT32_MAX)return -1;
    char path[48]; filename(path,next.slot,next.serial&1u);
    next.serial++;
    next.check=checksum(&next);
    if(host->save_write(host,path,&next,sizeof next))return -1;
    h->profile=h->edit=next;
    char line[128];
    snprintf(line,sizeof line,"[sunbreak] saved slot=%u revision=%u preset=%u",next.slot,next.serial,next.preset);
    host->log(host,1,line);
    return 0;
}

static unsigned policy(const Profile *p){
    if(p->preset==OWN)return SB_LOCAL;
    if(p->preset==CLASSIC)return SB_GU;
    if(p->preset==SUNBREAK)return SB_LOADOUT;
    if(!p->style)return SB_GU;
    return p->source?SB_LOADOUT:SB_STYLE;
}
static int resolve(const SbRequest *in,SbSnapshot *out){
    if(!host||!in||in->size<sizeof *in||!out||out->size<sizeof *out||
       in->slot>=3||in->weapon!=SB_DB||in->phase>SB_REPORT||!in->module||
       strcmp(in->module,"rise-db")||(in->supported&SB_DB_MASK)!=SB_DB_MASK)return -1;
    Hunter *h=hunters+in->slot;
    if(in->phase==SB_REPORT){
        if(current!=h||!h->in_quest)return -1;
        h->flags=in->flags;
        *out=h->frozen;
        return 0;
    }
    if(current!=h){
        if(current)current->in_quest=0;
        current=h;
        message=NULL;
        if(!h->loaded)load(h,in->slot);
        h->edit=h->profile;
    }
    h->flags=in->flags;
    if(in->phase==SB_TOWN && h->in_quest){
        h->in_quest=0;
        host->log(host,1,"[sunbreak] quest released");
    }
    if(h->in_quest){*out=h->frozen;return 0;}
    *out=(SbSnapshot){.size=sizeof *out,.slot=in->slot,.weapon=in->weapon,
                      .revision=h->profile.serial,.mode=policy(&h->profile)};
    if(out->mode==SB_LOADOUT){
        out->valid=SB_DB_MASK;
        memcpy(out->level,h->profile.level,sizeof out->level);
    }
    if(in->phase==SB_DEPART){
        if(!++sequence)++sequence;
        out->departure=sequence;
        h->frozen=*out;
        h->in_quest=1;
        h->edit=h->profile;
        message=NULL;
    }
    return 0;
}
static const SbRules rules={{sizeof(SbRules),SB_ABI},resolve};
RM_NATIVE_EXPORT const RmInterfaceHeader *rmod_query_interface(const char *name,uint32_t abi){
    if(!host||!name||abi!=SB_ABI||strcmp(name,SB_RULES))return NULL;
    return &rules.header;
}

static void choose(Hunter *h,unsigned preset){
    Profile next=preset==CUSTOM?h->edit:h->profile;
    next.preset=preset;
    message=apply(h,next)?"保存失败，保留原设置 / Save failed. Previous settings retained.":
                         "已保存 / Saved";
}
static void page(const RmHostApi *a,void *user){
    (void)user;
    static const char *const labels[]={
        "独立管理 / Standalone","GU 经典 / Classic","曙光 / Sunbreak","自由搭配 / Custom"
    };
    static const char *const skills[SB_LEVELS]={
        "鬼人激化 / Hellion","强化持续 / Power Prolonger","连击 / Burst",
        "巧击 / Adrenaline Rush","刃鳞打磨 / Bladescale Hone","风绕 / Wind Mantle",
        "狂化 / Berserk","奋斗 / Strife","翔虫使 / Wirebug Whisperer","合气 / Redirection"
    };
    Hunter *h=current;
    a->ui_text(a,"曙光双刀 / Sunbreak Dual Blades");
    if(!h){
        a->ui_text(a,"等待角色与双刀接口 / Waiting for hunter and rise-db 2.3");
        return;
    }
    char line[152];
    snprintf(line,sizeof line,"角色 / Hunter %u    %s    #%u",h->profile.slot+1,
             labels[h->profile.preset],h->profile.serial);
    a->ui_text(a,line);
    if(h->readonly){
        a->ui_text(a,"设置不可读或版本不同，沿用独立设置 / Profile unavailable. Using standalone.");
        return;
    }
    if(h->recovered)a->ui_text(a,"已跳过损坏的记录 / Invalid record skipped");
    if(policy(&h->profile)>=SB_STYLE && !(h->flags&SB_GUILD))a->ui_text(a,"曙光动作需要公会双刀 / Equip Guild Dual Blades for Sunbreak moves");
    if(h->in_quest){
        a->ui_text(a,"本次任务已锁定，请回村切换 / Locked for this quest. Change in town.");
        a->ui_text(a,(h->flags&SB_OWNS)?"曙光动作生效 / Style active":"未接管动作 / Style inactive");
        return;
    }
    if(message)a->ui_text(a,message);
    for(unsigned i=0;i<CUSTOM;i++) if(a->ui_button(a,labels[i]))choose(h,i);
    a->ui_text(a,"自由搭配 · 试用技能 / Custom · Trial skills");
    Profile *e=&h->edit;
    e->style=a->ui_checkbox(a,"曙光动作 / Sunbreak moves",e->style)?1:0;
    e->source=a->ui_checkbox(a,"使用下方等级 / Use levels below",e->source)?1:0;
    if(!e->style)a->ui_text(a,"GU 动作不启用双刀专属效果 / GU moves ignore these effects");
    else if(!e->source)a->ui_text(a,"沿用双刀自己的技能 / Keep personal Dual Blades skills");
    else for(unsigned i=0;i<SB_LEVELS;i++){
        const char *options=i==SB_HELLION?"0|1":i==SB_BERSERK?"0|1|2":
                            i==SB_REDIRECTION?"0|2":"0|1|2|3";
        int scale=i==SB_REDIRECTION?2:1;
        int v=a->ui_select(a,skills[i],options,e->level[i]/scale);
        if(v>=0&&v<=3)e->level[i]=(uint8_t)(v*scale);
    }
    if(a->ui_button(a,"保存并应用自由搭配 / Apply custom"))choose(h,CUSTOM);
    if(a->ui_button(a,"撤销编辑 / Discard edits")){h->edit=h->profile;message=NULL;}
}
static void open_editor(const RmHostApi *api,void *user){
    (void)user;
    FocusPanel focus=panel_focus(api);
    if(panel&&focus&&focus(api,panel,1)>0)return;
    if(panel&&!focus)api->ui_panel_remove(api,panel);
    panel=0;
    if(current)current->edit=current->profile;
    message=NULL;
    if(api->ui_page_add(api,"曙光系统 / Sunbreak",page,NULL,&panel))
        api->log(api,3,api->last_error(api));
    else if(focus)focus(api,panel,1);
}
RM_NATIVE_EXPORT int rmod_init(const RmHostApi *api){
    if(!api||api->version!=17||api->size!=992)return -1;
    if(api->setting_action(api,"sunbreak_rules","mods","曙光系统 / Sunbreak",
                           "双刀预设与技能 / Dual Blades presets and skills",open_editor,NULL)<1)return -1;
    host=api;
    api->log(api,1,"[sunbreak] v0.1 rules ABI 1 ready");
    return 0;
}
RM_NATIVE_EXPORT void rmod_shutdown(void){
    host=NULL;current=NULL;message=NULL;
    memset(hunters,0,sizeof hunters);
    sequence=0;panel=0;
}
