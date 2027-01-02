/* MHGU 1.4.0. Offsets below are relative to RM game_base.
 * Leave the original selector, strings, list count and command tables alone.
 * The native X entry owns the controller only until B at the facility root. */
#pragma once
#include <stdatomic.h>
#ifdef SB_PLANNER
#include "planner.h"
static atomic_uint blight_hud; /* game-thread snapshot for RM draw, no guest pointers */
#endif
static int hud_handle;
typedef struct {Addr screen,node;unsigned index; } Hidden;
static struct {
    Addr ui,widget,guide,guide_screen;
    unsigned open,smith,slot,zh,hidden;
    Hidden covered[8];
    BoxMenu menu;
} village;
typedef struct {
    char name[33];
    unsigned hr,hp,stamina,live;
    int attack,affinity,defense,element[2],amount[2],resist[5];
} Vitals;
static Vitals basic_stats(void);
typedef struct {
    unsigned open,flags,sandbox,connected,hunt;
    Scrolls scrolls;
#ifdef SB_PLANNER
    Planner plan;
#endif
    Vitals basic;
    BoxMenu menu;
    Profile profile;
} Facility;
static Facility published;
static atomic_flag painting=ATOMIC_FLAG_INIT;
static void publish(void){
    Facility next={0};
    if(village.open&&current){
        next=(Facility){.open=1,.flags=current->flags,.sandbox=current->sandbox,
            .connected=current->connected,.hunt=current->in_quest,
#ifdef SB_PLANNER
            .plan=village.menu.reader?observer:planner,
#endif
            .scrolls=current->scrolls,.basic=basic_stats(),.menu=village.menu,.profile=current->profile};
    }
    while(atomic_flag_test_and_set_explicit(&painting,memory_order_acquire)){}
    published=next;
    atomic_flag_clear_explicit(&painting,memory_order_release);
}
#include "screen.h"
#ifdef SB_PLANNER
#include "plan_view.h"
#endif
static void draw_facility(const RmHostApi *api,void *user,const RmHudFrame *f){
    (void)api;(void)user;
    if(!f||f->size<sizeof *f||f->version!=RM_HUD_VERSION||f->menu_open||
       f->width<1||f->height<1||!f->text||!f->measure||!f->rect||!f->circle||!f->triangle)return;
    if(atomic_flag_test_and_set_explicit(&painting,memory_order_acquire))return;
    Facility copy=published;
    atomic_flag_clear_explicit(&painting,memory_order_release);
#ifdef SB_PLANNER
    if(copy.open){
        plan_draw(&copy.plan,f,copy.menu.zh,copy.menu.reader?&copy.basic:NULL);
        return;
    }
    unsigned status=atomic_load(&blight_hud);
    if(status){
        float k=f->width/1920.f;if(f->height/1080.f<k)k=f->height/1080.f;
        Brush ctx={f,(f->width-1920*k)/2,(f->height-1080*k)/2,k,status>>16};
        const Brush *b=&ctx;
        unsigned left=status&65535;
        fill(b,1230,33,264,47,0x170d19dfu);
        fill(b,1230,79,264.f*left/1200.f,4,CORAL);
        number(b,1362,57,248,25,CREAM,1,TR("劫血    %u 秒","Bloodblight    %u s"),(left+59)/60);
        return;
    }
#endif
    if(copy.open)render_facility(&copy,f);
}
/* sGameControl's local player index is not the save slot. These display
 * values are copied on the game thread and never logged or persisted. */
static Vitals basic_stats(void){
    Vitals v={0};
    Addr game=read_word(base+GAME_CONTROL),players=read_word(base+PLAYER_MANAGER);
    if(!game||!players)return v;
    unsigned slot=read_word(game+0x30);
    if(slot>=4)return v;
    Addr actor=read_word(players+0x1c+4*slot);
    if(!actor)return v;
    Addr vt=read_word(actor);
    if(vt!=base+0x174f2b4&&vt!=base+0x1748534)return v;
    Addr data=read_word(actor+0x13c4);
    if(!data||read_word(data)!=base+0x1747bb4)return v;
    if(!host->guest_read_bytes(host,data+0x514,v.name,sizeof v.name-1)){
        for(unsigned i=0;v.name[i];i++)if((unsigned char)v.name[i]<32)v.name[i]=0;
    }else v.name[0]=0;
    v.hr=read_word(data+0x554)&65535;
    v.hp=read_word(actor+0x13d8)&65535;
    uint32_t raw=read_word(actor+0x13e4);
    float stamina;
    memcpy(&stamina,&raw,sizeof stamina);
    if(stamina>0&&stamina<=6000.f)v.stamina=(unsigned)(stamina/6.f+.5f);
    if(active_body(current)&&current->actor==actor&&current->subject==data){
        v.attack=signed_half(data+0x320);
        v.affinity=signed_half(data+0x322);
        v.defense=signed_half(data+0x34a);
#ifdef SB_PLANNER
        v.affinity+=(int)roll_bonus(current);
        if(v.affinity>100)v.affinity=100;
        for(unsigned i=0;i<2;i++){
            unsigned type=half(data+0x342+2*i);
            v.element[i]=element_code(type);
            v.amount[i]=signed_half(data+0x346+2*i);
        }
        for(unsigned i=0;i<5;i++)v.resist[i]=signed_half(data+0x34c+2*i);
#endif
        v.live=v.attack>0&&v.defense>=0;
    }
    if(v.hr>999)v.hr=0;
    if(v.hp>999)v.hp=0;
    return v;
}
static unsigned chinese(void){
    /* Use the same language selector as the standalone DB menu. The
     * village string group is unloaded in hunts. */
    Addr loc=read_word(base+0x1838eb8),context=loc?read_word(loc):0;
    if(context){
        unsigned lang=read_word(context+0x24);
        if(lang<=12)return lang==7||lang==8;
    }
    if(current&&current->in_quest)return village.zh;
    unsigned bank=read_word(base+STRINGS);
    Addr p=bank?gu(LABEL_TEXT,bank,1,2,24):0;
    char label[sizeof "道具箱"]={0};
    return p&&!host->guest_read_bytes(host,p,label,sizeof label)&&!memcmp(label,"道具箱",sizeof label);
}
static Addr help_widget(void){
    Addr gui=read_word(read_word(base+UI_ROOT));
    Addr screen=gui?gu(SCREEN,gui,0,0,0):0;
    Addr panel=screen?gu(GET_PANEL,screen,4,0,0):0;
    return panel&&read_word(read_word(panel)+0x64)==base+HELP?panel:0;
}
static void show_help(const char *text){
    Addr panel=help_widget();
    if(!panel||strlen(text)>=NOTE)return;
    uint16_t reset=0;
    host->guest_write_bytes(host,panel+0x5a,&reset,sizeof reset);
    host->guest_write_bytes(host,strings+LABEL,text,(int)strlen(text)+1);
    gu(HELP,panel,strings+LABEL,0,0);
}
static void smith_hint(void){
    Addr p=help_widget();
    char text[NOTE]={0};
    if(!p)return;
    Addr bank=read_word(base+STRINGS);
    unsigned group=read_word(p+0x56)&65535,id=read_word(p+0x58)&65535;
    Addr s=bank&&group<2048&&id<8192?gu(LABEL_TEXT,bank,1,group,id):0;
    /* Retain the original description on the unmodified GU command. */
    if(s&&read_byte(s)){
        for(unsigned i=0;i<NOTE-64;i++){
            text[i]=(char)read_byte(s+i);
            if(!text[i])break;
            if(i==NOTE-65){text[0]=0;break;}
        }
    }
    if(*text)strcat(text,"\n");
    strcat(text,village.zh?"X  曙光加工店":"X  Sunbreak Smithy");
    show_help(text);
}
static Addr node_of(Addr screen,unsigned index){
    if(!screen||index>=read_word(screen+0x298)||index>=256)return 0;
    Addr nodes=read_word(screen+0xf8);
    return nodes?read_word(nodes+4*index):0;
}
static int cover(Addr w,unsigned index){
    if(!w||village.hidden>=sizeof village.covered/sizeof *village.covered)return 0;
    Addr screen=read_word(w+0x24);
    Addr node=node_of(screen,index);
    if(!node||!(read_word(node+0x54)&2))return 0;
    village.covered[village.hidden++]=(Hidden){screen,node,index};
    gu(SHOW_NODE,screen,index,0,0);
    return 1;
}
/* GU renders the camera help and smithy title separately from their list
 * nodes. These two widgets consult an independent one-byte visibility flag.
 * Restore it only on the same live widget, frame and layout instance. */
static Addr extra_widget(void){
    Addr root=read_word(base+UI_ROOT);
    Addr manager=root?read_word(root):0;
    Addr ui=village.smith?(manager?read_word(manager+0x15c):0):
                          (manager?gu(SCREEN,manager,0,0,0):0);
    unsigned idx=village.smith?4:5;
    if(!ui||read_word(ui+0x30)<=idx||(village.smith&&ui!=village.ui))return 0;
    Addr w=gu(GET_PANEL,ui,idx,0,0);
    Addr vtable=base+(village.smith?0x1775fe0:0x1777c60);
    return w&&read_word(w)==vtable&&read_word(w+0x28)==(village.smith?0u:4u)?w:0;
}
static void hide_controls(void){
    Addr w=extra_widget();
    if(!w||read_byte(w+0x18)!=1)return;
    uint8_t value=0;
    if(!host->guest_write_bytes(host,w+0x18,&value,1)){
        village.guide=w;
        village.guide_screen=read_word(w+0x24);
    }
}
static void uncover(void){
    if(village.guide){
        Addr w=extra_widget();
        if(w==village.guide&&read_word(w+0x24)==village.guide_screen&&!read_byte(w+0x18)){
            uint8_t value=1;
            host->guest_write_bytes(host,w+0x18,&value,1);
        }
        village.guide=village.guide_screen=0;
    }
    while(village.hidden){
        Hidden h=village.covered[--village.hidden];
        if(node_of(h.screen,h.index)==h.node&&!(read_word(h.node+0x54)&2))
            gu(SHOW_NODE,h.screen,h.index,1,0);
    }
}
static int mask_widgets(void){
    if(!cover(village.widget,village.smith?7:0))return 0;
    if(!village.smith&&!cover(village.widget,15)){uncover();return 0;}
    Addr help=help_widget();
    if(help)cover(help,0);
    hide_controls();
    Addr root_ui=read_word(read_word(base+UI_ROOT)),scr=gu(SCREEN,root_ui,0,0,0);
    if(scr){
        Addr h5=gu(GET_PANEL,scr,5,0,0),h6=gu(GET_PANEL,scr,6,0,0);
        if(h5&&read_word(h5)==base+0x1777c60&&read_word(h5+0x28)==4)cover(h5,4);
        if(h6&&read_word(h6)==base+0x17719a8&&read_word(h6+0x28)==10)cover(h6,10);
    }
    return 1;
}
/* Another RM can draw its own selector while GU keeps ticking this menu.
 * Require the native first command and its help resource together. In
 * particular a custom string (type 0xff) can retain the previous text ID. */
static int native_command(int smith,unsigned row,unsigned resource,unsigned id){
    /* +54 is the byte type, +56 the group. +55 varies even for the
     * same command and must not be compared as part of the type. */
    return row==0&&(resource&0xffff00ffu)==(smith?0x000e0001u:0x00160001u)&&
           (id&0xffffu)==(smith?0x3du:0x75u);
}
static int shortcut_focus(Addr ui,int smith){
    uint8_t row;
    if(host->guest_read_bytes(host,ui+(smith?SMITH_CURSOR+13:0x15d),&row,1)||row)return 0;
    Addr p=help_widget();
    return p&&native_command(smith,row,read_word(p+0x54),read_word(p+0x58));
}
static int observe(Addr ui,int smith){
#ifdef SB_PLANNER
    if(smith)return 0;
#endif
    if(!ui||!participating(current)||current->in_quest)return 0;
    Addr manager=read_word(base+SLOT_MANAGER);
    unsigned slot=manager?read_word(manager+64):3;
    if(slot>=3||slot!=current->profile.slot)return 0;
    Addr w=read_word(read_word(ui+0x34));
    if(!w)return 0;
    if(smith){
        if(read_byte(ui+4)!=1||read_byte(ui+SMITH_CURSOR+14)!=4||
           (read_word(ui+SMITH_CURSOR+20)&0xffff)!=4||read_byte(ui+SMITH_CURSOR+13)>=4||
           read_word(w+0x4c)!=ui+SMITH_CURSOR||read_word(w+0x54)!=ui+SMITH_LIST||
           read_word(w+0x48)!=7)return 0;
    }else{
        if(read_word(ui+0x40)!=3||read_word(ui+0x74)!=5||read_word(ui+0x58)!=1||
           read_word(ui+0x3c)>1||read_word(w+0x9c)!=3||read_word(w+0x54)!=ui+0x12c||
           read_byte(ui+0x15e)!=6||(read_word(ui+0x164)&0xffff)!=6||read_byte(ui+0x15d)>=6)return 0;
        Addr list=read_word(w+0xb4);
        if(!list||read_word(list+0x64)!=6||read_word(list+0x48)!=15||
           read_word(list+0x24)!=read_word(w+0x24))return 0;
    }
    int changed=village.ui!=ui||village.widget!=w||village.smith!=(unsigned)smith||village.slot!=slot;
    if((changed||!village.open)&&!shortcut_focus(ui,smith))return 0;
    if(changed){
        if(village.hidden||village.guide)uncover();
        memset(&village,0,sizeof village);
        publish();
        village.ui=ui;village.widget=w;village.zh=chinese();
        village.slot=slot;village.smith=(unsigned)smith;
        if(smith)smith_hint();
        else{
            const char *s=village.zh?"道具箱    X  曙光系统":"Item Box   X  Sunbreak";
            host->guest_write_bytes(host,strings,s,(int)strlen(s)+1);
        }
        log_line("village %s slot=%u language=%s",smith?"smithy":"box",slot,village.zh?"zh":"en");
    }
    return current==hunters+slot;
}
static void forget(void){
    if(!village.ui)return;
    if(village.hidden||village.guide)uncover();
    memset(&village,0,sizeof village);
    publish();
}
static void controller(RmCallHandle *call,const RmHostApi *api,int smith){
    uint32_t ui=0;
    if(api->call_arg(api,call,0,&ui)||!observe(ui,smith)){
        if(village.smith==(unsigned)smith)forget();
        api->call_next(api,call);return;
    }
    Addr pad=read_word(base+PAD_MANAGER);
    unsigned keys=pad?read_word(pad+0x6bfc):0;
    unsigned sound=1;
    if(!village.open){
        if(!(keys&OPEN)||(keys&(ACCEPT|CANCEL))){
            api->call_next(api,call);
            if(keys&(ACCEPT|CANCEL))forget();
            return;
        }
        if(!editable(current)){
            show_help(village.zh?"装备记录不可用，已保留原文件。":"Profile unavailable. Files preserved.");
            sound=3;
#ifndef SB_PLANNER
        }else if(!capture(current,smith)){
            show_help(village.zh?"无法读取当前双刀配装。":"Current Dual Blades loadout unavailable.");
            log_line("snapshot unavailable");
            sound=3;
#endif
        }else if(!mask_widgets()){
            log_line("unsupported facility layout");
            sound=3;
        }else{
#ifdef SB_PLANNER
            plan_start(current->profile.slot);
#endif
            village.open=1;
            begin_menu(&village.menu,current,village.zh,smith?CATEGORIES:ROOT);
            log_line("open %s",smith?"smithy":"box");
        }
    }else{
        keys&=ACCEPT|CANCEL|OPEN|ALT|L|R|ZL|ZR|UP|DOWN|LEFT|RIGHT;
        if(!keys&&pad)keys=read_word(pad+0x6c34)&(UP|DOWN|LEFT|RIGHT);
        if(!keys){api->call_skip(api,call,smith?0:1);return;}
#ifdef SB_PLANNER
        int action=smith?operate(&village.menu,current,keys):plan_input(&planner,keys);
#else
        int action=operate(&village.menu,current,keys);
#endif
        if(action==-3&&!smith){
            BoxMenu *m=&village.menu;
            unsigned slot=m->vault.slot[active(m)],limit=m->vault.limit,part=m->part;
            Piece selected=m->gear.piece[part];
            forget();
            api->call_next(api,call);
            int positioned=position_native(ui,slot,limit,part,&selected);
            log_line("native selector part=%u slot=%u positioned=%d",part,slot,positioned);
            return;
        }
        if(action<0){
            uncover();
            village.open=0;
            log_line("close %s",smith?"smithy":"box");
            sound=2;
        }else sound=action==3?0:action==2?2:action==1?1:3;
    }
    publish();
    gu(SOUND,0,sound,0,0);
    api->call_skip(api,call,smith?0:1);
}
static void box_tick(RmCallHandle *call,const RmHostApi *api,void *user){
    (void)user;controller(call,api,0);
}
static void smith_tick(RmCallHandle *call,const RmHostApi *api,void *user){
    (void)user;controller(call,api,1);
}
static void box_draw(RmCallHandle *call,const RmHostApi *api,void *user){
    (void)user;
    uint32_t w=0;
    api->call_arg(api,call,0,&w);
    api->call_next(api,call);
    if(!w||village.smith||w!=village.widget||read_word(w+0x9c)!=3||
       read_word(w+0x54)!=village.ui+0x12c)return;
    if(village.open){
        Addr screen=read_word(w+0x24);
        if(village.hidden>1&&village.covered[1].screen==screen)gu(SHOW_NODE,screen,15,0,0);
    }else if(shortcut_focus(village.ui,0))gu(SET_TEXT,w,14,3,strings);
}
/* Both main-menu commands enter in state zero. Stay there while reading the
 * Sunbreak profile. Y gives GU its original initialization, B returns the
 * native "back" result. Neither path edits the profile or the GU selector. */
static int reading(Addr ui,unsigned entry){
#ifdef SB_PLANNER
    if(!current||!current->in_quest||!current->frozen.revision)return 0;
#endif
    if(!ui||!participating(current)||(current->in_quest&&!owns_body(current)))return 0;
    Addr manager=read_word(base+SLOT_MANAGER);
    Addr gui=read_word(read_word(base+UI_ROOT));
    /* The same two functions are dispatched by distinct menu classes.
     * Their selectors are (9,10) at home and (7,8) during a hunt. */
    Addr expected=base+(current->in_quest?HUNT_MENU:MAIN_MENU);
    unsigned selector=current->in_quest?entry-2:entry;
    return manager&&read_word(manager+64)==current->profile.slot&&gui&&
        read_word(gui+0x154)==ui&&read_word(ui)==expected&&
        read_word(ui+0x4c)==selector&&read_word(ui+0x58)==0;
}
static void reader_tick(RmCallHandle *call,const RmHostApi *api,unsigned entry){
    uint32_t ui=0;
    if(api->call_arg(api,call,0,&ui)||!reading(ui,entry)||
       (village.open&&!village.menu.reader)){
        if(village.menu.reader)forget();
        api->call_next(api,call);return;
    }
    if(village.ui!=ui||village.menu.reader!=entry){
        forget();
        if(!current->in_quest&&!capture(current,0)){api->call_next(api,call);return;}
        village.ui=ui;village.open=1;village.slot=current->profile.slot;
        begin_menu(&village.menu,current,chinese(),entry==9?ROOT:ARMORY);
        village.menu.reader=entry;
#ifdef SB_PLANNER
        observe_hunt(&observer,current,entry==10);
#endif
        list_choices(&village.menu,&current->profile);
        village.menu.detail=entry==10?PART_INFO:BASIC;
        cover(help_widget(),0);
        if(current->in_quest)hide_controls();
        log_line("read-only %s slot=%u quest=%u",entry==9?"status":"equipment",village.slot,current->in_quest);
        publish();
    }else{
        Addr pad=read_word(base+PAD_MANAGER);
        unsigned keys=pad?read_word(pad+0x6bfc):0;
        if(!keys&&pad)keys=read_word(pad+0x6c34)&(UP|DOWN|LEFT|RIGHT);
        if(keys){
#ifdef SB_PLANNER
            int action=observe_input(&observer,keys);
#else
            int action=read_page(&village.menu,&current->profile,keys);
#endif
            if(action==-2){
                forget();
                api->call_next(api,call);return;
            }
            if(action==-1){
                gu(SOUND,0,2,0,0);
                forget();api->call_skip(api,call,2);return;
            }
            if(action>0){gu(SOUND,0,action==3?0:action,0,0);publish();}
        }
    }
    api->call_skip(api,call,0);
}
static void status_tick(RmCallHandle *call,const RmHostApi *api,void *user){
    (void)user;reader_tick(call,api,9);
}
static void info_tick(RmCallHandle *call,const RmHostApi *api,void *user){
    (void)user;reader_tick(call,api,10);
}
static void quest_frame(const RmHostApi *api,void *user,const char *event,double dt){
    (void)api;(void)user;(void)event;(void)dt;
    ++frame;
#ifdef SB_PLANNER
    bind_gauge(current);
    condition_tick(current);
    unsigned status=0;
    if(current&&current->clock.blight_full&&current->clock.blight>0&&
       owns_body(current)&&half(current->actor+0x2506)<256){
        status=(unsigned)(current->clock.blight+.999f)|(chinese()<<16);
    }
    atomic_store(&blight_hud,status);
    if(frame==90&&api->ui_texture_file){
        static const char *files[]={"assets/common.png","assets/cmn_equipicon.png","assets/lobby_common.png","assets/message_window.png","assets/cmn_icon.png",
            "assets/common_mr.png","assets/cmn_icon_mr.png"};
        _Static_assert(sizeof files/sizeof *files==PLAN_TEXTURES,"planner texture count");
        for(int i=0;i<PLAN_TEXTURES;i++)tex[i]=api->ui_texture_file(api,files[i]);
        log_line("planner textures %d %d %d %d %d %d %d",tex[0],tex[1],tex[2],tex[3],tex[4],tex[5],tex[6]);
    }
#endif
    if((village.menu.reader&&!reading(village.ui,village.menu.reader))||
       (village.ui&&!participating(current)))forget();
#ifdef SB_PLANNER
    if(village.open&&village.menu.reader&&frame%6==0)publish();
#endif
    if(!active_body(current)||current->reported||frame-current->started<90||!owns_body(current))return;
    Vitals v=basic_stats();
    if(!v.live)return;
    current->reported=1;
    Addr info=current->subject;
    log_line("settled atk=%d affinity=%d defense=%d types=%d,%d amounts=%d,%d resist=%d,%d,%d,%d,%d",
             v.attack,v.affinity,v.defense,signed_half(info+0x342),signed_half(info+0x344),
             signed_half(info+0x346),signed_half(info+0x348),signed_half(info+0x34c),
             signed_half(info+0x34e),signed_half(info+0x350),signed_half(info+0x352),signed_half(info+0x354));
}
static void native_shutdown(void){
#ifdef SB_PLANNER
    atomic_store(&blight_hud,0);
    for(int i=0;i<PLAN_TEXTURES;i++){
        int handle=atomic_exchange(&tex[i],0);
        if(handle>0&&host&&host->ui_texture_destroy)host->ui_texture_destroy(handle);
    }
#endif
    /* RM has already detached the game thread at shutdown. SHUTDOWN may
     * release allocations but must never try to run guest widget methods. */
    memset(&village,0,sizeof village);
    publish();
    if(strings&&host)host->guest_free(host,strings);
#ifdef SB_PLANNER
    part_get=NULL;part_set=NULL;part_target=0;
#endif
    base=strings=native_ready=0;
    hud_handle=0;
}
#ifdef SB_PLANNER
/* RM apply AFTER confirms actual HP loss. GU 1.4.0 INFO_PARTS matches
 * Relink runtime/net/partsync.c. Never credit aggregate or foreign hits. */
/* GU's break table uses four bytes per row. A flinch on a part
 * absent from the table never establishes Blood Rite eligibility. */
static unsigned break_reached(unsigned row,unsigned part,unsigned count,int g){
    unsigned limit=(row>>(g?16:8))&255;
    return (row&255)==part&&limit&&limit!=255&&count>=limit;
}
static unsigned broken_before(Addr enemy,unsigned part,unsigned count){
    if(!count)return 0;
    Addr dt=read_word(enemy+0x75f0);
    if(!dt)return 0;
    unsigned n=read_byte(dt+0x8c);
    Addr rows=read_word(dt+0x64),quest=read_word(read_word(base+0x1838d28));
    if(!rows||!n||n>64||!quest)return 0;
    Addr info=read_word(quest+0xa4);
    unsigned g=info&&read_byte(info+15)==5;
    for(unsigned j=0;j<n;j++){
        unsigned row=read_word(rows+4*j);
        if((row&255)==255)break;
        if(break_reached(row,part,count,g))return 1;
    }
    return 0;
}
/* One poll can contain several settlements. Keep every motion for
 * Frenzy but only the first eligible hit for Blood Rite. The client
 * consumes the pulse even during its 0.2 s cooldown, never banking it. */
static unsigned vital_pulse(unsigned pending,unsigned mv,unsigned broken,unsigned hp_loss){
    unsigned motion=(pending>>16)+mv,loss=pending&65535u;
    if(!loss&&broken&&hp_loss<=65535u)loss=hp_loss;
    return ((motion>65535?65535:motion)<<16)|loss;
}
static void vital_settle(RmCallHandle *call,const RmHostApi *api,void *before){
    Hunter *h=current;
    RmHitInfo i={0};
    part_target=0;
    if(!h||!h->vital)return;
    /* A cure can land between BEFORE and AFTER, even when no other
     * skill is watching hits. Only finish the matching in-flight hit. */
    int pending_only=!h->clock.blight&&!h->stats.level[81]&&!h->stats.level[114]&&
        !h->stats.level[141]&&!h->stats.level[9]&&!h->stats.level[112]&&
        !h->stats.level[117]&&!h->stats.level[139]&&!h->stats.level[142];
    if((pending_only&&(before||!h->clock.blight_token))||
       !owns_body(h)||api->hit_context(api,call,&i)||i.aggregate||
       i.pending_count!=1||!i.is_local||i.attacker!=h->actor||i.attribution!=1||
       !i.target||i.target_id>=10000||i.part>=8||!i.settle_id||
       i.settle_id==h->clock.settlement)return;
    unsigned st=read_word(i.target+0x1428);
    if(!st||!i.attack||!i.attacker_is_player)return;
    struct VitalTarget *t=h->clock.vital_targets+(i.target_id%8);
    if(pending_only&&(!t->blighted||t->settle!=i.settle_id||t->part!=i.part||
                      t->status!=st||t->enemy!=i.target))return;
    if(t->status!=st||t->enemy!=i.target)*t=(struct VitalTarget){.status=st,.enemy=i.target};
    unsigned at=st+0x3bc+12*i.part,bit=1u<<i.part;
    /* +0 counts flinches, not breaks. +1 is an independent break stage.
     * A species mask is not indexed by part. Associate a newly raised
     * mask bit only with a confirmed single-hit flinch on this part. */
    if(before){
        if(h->stats.level[81])part_target=i.target;
        t->blighted=h->clock.blight>0;
        t->mask=half(st+0x3b4);
        t->before=half(at);
        if(h->stats.level[112]&&broken_before(i.target,i.part,t->before&255))
            t->confirmed|=bit;
        t->part=i.part;t->settle=i.settle_id;
        return;
    }
    if(!i.positive)return;
    h->clock.settlement=i.settle_id;
    if(i.motion_value>0&&i.motion_value<=500){
        unsigned n=h->clock.contacts&255;
        h->clock.contacts=(i.target_id<<16)|(i.part<<8)|(n==255?n:n+1);
    }
    unsigned matched=t->settle==i.settle_id&&t->part==i.part;
    /* Independent of broken parts. Consume the first attributable loss
     * once, even if the status expires before the next actor update. */
    if(matched&&t->blighted&&i.hp_loss>0&&i.hp_loss<=65535&&!h->clock.blight_loss)
        h->clock.blight_loss=i.hp_loss;
    unsigned broken=matched&&((t->confirmed&bit)||(t->before>>8));
    if(matched&&read_byte(at)>(t->before&255u)&&(half(st+0x3b4)&~t->mask))
        t->confirmed|=bit;
    t->settle=0;
    unsigned mv=i.motion_value>0&&i.motion_value<=500?(unsigned)i.motion_value:0;
    h->clock.pulse=vital_pulse(h->clock.pulse,mv,broken,i.hp_loss);
}
#endif
static void native_install(void){
    static const uint32_t checks[][3]={
        {GU_LIMIT,0xe92d4830,0xe59f0054},{GU_ROW,0xe92d4bf0,0xe1a08000},
        {GU_WORN,0xe92d4070,0xe59f00c4},{0x7201cc,0xe92d4ff0,0xe24dd014},
        {0x71f108,0xe92d4bf0,0xe28db018},{0x13f290,0xe59000fc,0xeaffba37},
        {0xdb7e0,0xe92d4830,0xe1a05000},{0xdb88c,0xe92d4830,0xe1a05000},
        {0xdb900,0xe92d4830,0xe1a05000},{0xdb984,0xe92d4830,0xe1a05001},
        {0xdba5c,0xe92d4830,0xe1a05000},{0xdbe74,0xe92d4830,0xe1a05000},
        {0xdbf78,0xe92d4830,0xe1a05001},{0x4d2fdc,0xe92d4800,0xe59f0030},
        {0x4d2fa0,0xe92d4800,0xe59f002c},
        {GET_BASE,0xe0800081,0xe3a01f53},{GET_SKILL,0xe5900188,0xe3500000},
#ifdef SB_PLANNER
        {GAUGE_COLOUR,0xe92d48f0,0xe1a04001},
        {EDGE_CHANGE,0xe92d48f0,0xe1a06002},{SHARPEN_STEP,0xe92d4830,0xe24dd008},
        {POISON_ADD,0xe92d4bf0,0xe1a06001},{POISON_TICK,0xe92d48f0,0xed2d8b02},
        {0x71078,0xe30715ec,0xe7900001},
        {MELEE_OUTPUTS,0xe92d4ff0,0xe24dd004},{0x2864c4,0xe30123c4,0xe7900002},
        {0x27c90c,0xe92d4830,0xe1a04000},{0x27c96c,0xe30113c4,0xe7900001},
#endif
        {ROLL_AFFINITY,0xe92d41f0,0xed2d8b02},{0xbab60,0xe3510008,0x3a000002},
        {0x275a30,0xe3091c5c,0xe7d02001},{0x13f03c,0xe1d120b4,0xe202301f},
        {0xdb5c4,0xe92d4830,0xe1a05000},{0x199048,0xe92d4ff0,0xe24dd004},
        {0x194230,0xe3002a4e,0xe0411002},
        {EQUIP_TICK,0xe92d4830,0xe1a05000},{LEFT_DRAW,0xe92d4010,0xe1a04000},
        {SET_TEXT,0xe92d4070,0xe1a06000},{SHOW_NODE,0xe5903298,0xe1530001},
        {SOUND,0xe3500006,0x812fff1e},{LABEL_TEXT,0xe92d4070,0xe1a04003},
        {SCREEN,0xe0800101,0xe5900148},{GET_PANEL,0xe5900034,0xe7900101},
        {HELP,0xe92d41f0,0xe24ddc02},{SMITH_TICK,0xe92d41f0,0xe24dd018},
        {STATUS_TICK,0xe92d4070,0xe1a04000},{INFO_TICK,0xe92d4070,0xe1a05000}
    };
    RmHudAddFn add=hud_export(host);
    if(!add||!host->game_base||!host->guest_read_u32||!host->hook_add_addr||!host->event_add)return;
    base=host->game_base(host);
    for(unsigned i=0;i<sizeof checks/sizeof *checks;i++){
        Addr p=base+checks[i][0];
        if(read_word(p)!=checks[i][1]||read_word(p+4)!=checks[i][2]){
            log_line("unsupported menu entry +%x",checks[i][0]);
            return;
        }
    }
    strings=host->guest_alloc(host,LABEL+NOTE);
    if(!strings)return;
    const unsigned offsets[]={EQUIP_TICK,LEFT_DRAW,SMITH_TICK,STATUS_TICK,INFO_TICK,GET_BASE,GET_SKILL,ROLL_AFFINITY,
#ifdef SB_PLANNER
        MELEE_OUTPUTS,EDGE_CHANGE,SHARPEN_STEP,GAUGE_COLOUR,POISON_ADD,POISON_TICK,
#endif
    };
    RmHookFn callbacks[]={box_tick,box_draw,smith_tick,status_tick,info_tick,base_answer,skill_answer,critical,
#ifdef SB_PLANNER
        edge_melee,edge_change,sharpen_step,gauge_colour,poison_add,poison_tick,
#endif
    };
    _Static_assert(sizeof offsets/sizeof *offsets==sizeof callbacks/sizeof *callbacks,"menu hooks");
    int hooks[sizeof callbacks/sizeof *callbacks]={0},frame=0;
    unsigned n=0;
    for(;n<sizeof hooks/sizeof *hooks;n++){
        int after=offsets[n]==GET_BASE||offsets[n]==GET_SKILL;
#ifdef SB_PLANNER
        after|=offsets[n]==GAUGE_COLOUR||offsets[n]==POISON_ADD||offsets[n]==POISON_TICK;
#endif
        int priority=after?40:offsets[n]==ROLL_AFFINITY?20:0;
#ifdef SB_PLANNER
        if(offsets[n]==MELEE_OUTPUTS||offsets[n]==EDGE_CHANGE)priority=40;
        /* Inside progressive-sharpen (0): its partial strokes happen
         * after call_next. Only GU's final restoration is in scope. */
        if(offsets[n]==SHARPEN_STEP)priority=-40;
#endif
        if(host->hook_add_addr(host,base+offsets[n],after?RM_HOOK_AFTER:RM_HOOK_AROUND,
                priority,callbacks[n],NULL,0,hooks+n))goto fail;
    }
    if(host->event_add(host,"host.frame",0,quest_frame,NULL,&frame))goto fail;
    RmHudSpec spec={sizeof spec,RM_HUD_VERSION,draw_facility,NULL};
    if(add(host,&spec,&hud_handle)){
        host->event_remove(host,frame);
        goto fail;
    }
#ifdef SB_PLANNER
    static int before_marker;
    int before_hook=0,vital_hook=0;
    if(!host->hook_add||!host->hit_context||
       host->hook_add(host,"game.hit.settle",RM_HOOK_BEFORE,80,vital_settle,&before_marker,0,&before_hook)||
       host->hook_add(host,"game.hit.settle",RM_HOOK_AFTER,80,vital_settle,NULL,0,&vital_hook))
        log_line("hit recovery unavailable");
    else{
        RmF32GetFn get=(RmF32GetFn)runtime_symbol(host,"rm_native_call_f32_get");
        RmF32SetFn set=(RmF32SetFn)runtime_symbol(host,"rm_native_call_f32_set");
        int hook=0;
        if(get&&set&&
           read_word(base+PART_RATE)==0xed9f0a00&&read_word(base+PART_RATE+4)==0xe12fff1e&&
           read_word(base+PART_RATE+8)==0x3fa66666&&
           !host->hook_add_addr(host,base+PART_RATE,RM_HOOK_AFTER,40,part_rate,NULL,0,&hook))
            {part_get=get;part_set=set;}
        else log_line("Partbreaker Lv1/2 unavailable");
    }
#endif
    screen_font(host);
    native_ready=1;
    return;
fail:
    while(n)host->hook_remove(host,hooks[--n]);
    native_shutdown();
}
