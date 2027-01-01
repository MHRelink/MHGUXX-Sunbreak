/* Facilities use the Switch Sunbreak 1920x1080 layout. The game world and
 * GU hunter remain live behind the panels. No third-party texture is used. */
#pragma once
#include "paint.h"
#include "symbols.h"
#include "showcase.h"
#include "details.h"
#include "skills.h"
#include "equipment.h"
#include "figure.h"
#include "production.h"
#include "scrolls.h"
#include "sets.h"
static const Name commands[]={
    {"装备系统","Gear System"},{"战斗风格","Combat Style"},{"管理装备","Manage Equipment"},
    {"变更替换技","Switch Skills"},{"技能详情","Skill Details"},{"个人组合与预设","Loadouts & Presets"}};
static const Name manage[]={{"更换装备","Change Equipment"},{"穿脱装饰品","Set Decorations"},{"装备个人组合","Equipment Loadouts"}};
static const Name presets[]={{"装备个人组合","Equipment Loadouts"},{"全部曙光","All Sunbreak"},{"全部 GU","All GU"},
    {"恢复独立管理","Standalone Mods"}};
static const char *guidance(const Brush *b,const Preview *v){
    const BoxMenu *m=v->m;
    const Profile *p=&v->state->profile;
    unsigned k=active(m);
    if(m->reader&&view(m)!=SKILL_LIST)
        return view(m)==ROOT?TR("查看状态。左右切换页面。","Change status pages with Left / Right."):
            TR("上下选择部位，左右查看装备与能力值。","Select equipment with Up / Down. Left / Right changes pages.");
    if(*m->notice)return m->notice;
    switch(view(m)){
    case ROOT:
        if(k==0&&!p->granted)return TR("启用曙光装备，领取初始套装和 5 张工票。","Activate Sunbreak gear to claim your starter kit and five tickets.");
        if(k==0)return p->gear?TR("切回 GU 装备。保留配装和战斗风格。","Use GU gear. Keep your loadout and combat style."):
                              TR("使用曙光配装。保留战斗风格。","Apply your Sunbreak loadout and keep your combat style.");
        if(k==1)return TR("选择战斗风格。曙光动作需要 GU 公会双刀。","Select a combat style. Sunbreak moves need Guild Dual Blades.");
        if(k==2)return TR("更换装备、穿脱装饰品或管理装备个人组合。","Change gear, set jewels or manage loadouts.");
        if(k==3)return TR("变更迅速切换之书【朱】和【苍】的替换技。","Change the skills on your Red and Blue Swap Scrolls.");
        if(k==4)return TR("查看装备技能的效果和来源。","View equipment skill effects and their sources.");
        return TR("登记装备组合，或切回 GU 和独立设置。","Register sets or return to GU or standalone settings.");
    case MANAGE:
        if(!k)return TR("更换武器、防具和护石。","Change weapons, armor or talismans.");
        if(k==1)return TR("在装备插槽中穿脱装饰品。","Set or remove decorations in your gear.");
        return TR("登记或调用装备个人组合。","Register or use an equipment loadout.");
    case BOOKS:return TR("请选择要变更替换技的迅速切换之书。","Choose a Swap Scroll to edit.");
    case MOVE_ROWS:case MOVE_OPTIONS:return TR("请选择要变更的替换技。","Select the switch skill to change.");
    case STYLES:
        if(k==PERSONAL)return TR("沿用双刀 MOD 的个人开关。","Follow your personal Dual Blades toggle.");
        if(k==CLASSIC)return TR("使用 GU 动作、狩技与 SP。装备系统不变。","Use GU moves, Hunter Arts and SP. Keep gear unchanged.");
        return TR("使用曙光动作。请在 GU 装备公会双刀。","Use Sunbreak moves with GU Guild Dual Blades.");
    case ARMORY:return TR("选择想要更换的装备。","Choose equipment to change.");
    case PICK_ITEM:case ALL_ITEMS:case SUIT:return TR("确认后更换装备。不匹配的装饰品会退回库存。","Equip your selection. Incompatible jewels return to the box.");
    case SLOT_PARTS:return TR("选择想要穿脱装饰品的装备。","Select equipment to set decorations.");
    case SLOTS:return TR("选择插槽。百龙装饰品需要百龙插槽。","Select a slot. Rampage decorations require a Rampage slot.");
    case PICK_GEM:return TR("仅显示可装入的装饰品。数字为剩余数 / 持有数。","Compatible jewels only. Counts show free / owned.");
    case SKILL_LIST:return m->breakdown?TR("各栏包含该部位镶嵌的装饰品。总等级受技能上限限制。","Columns include installed jewels. Total levels are capped."):
                              TR("查看技能效果。未接入战斗的技能仅计算等级。","Inspect skill effects. Preview skills only contribute levels.");
    case PRESETS:
        if(k==0)return TR("登记或调用装备个人组合。不会改变战斗风格。","Register or use a loadout. Combat style is unchanged.");
        if(k==1)return TR("同时切换为曙光装备和曙光风格。","Enable Sunbreak gear and combat style.");
        if(k==2)return TR("恢复 GU 装备与动作。保留曙光装备箱。","Restore GU gear and moves. Keep your Sunbreak box.");
        if(k==3)return TR("使用 GU 装备，动作和技能由双刀 MOD 独立管理。","Use GU gear and the standalone Dual Blades settings.");
        return TR("临时解锁所有装备和装饰品。结束或重启后还原。","Unlock all gear and jewels until you end the trial or restart.");
    case CATEGORIES:return p->granted?TR("选择生产类别。使用曙光工票生产装备。","Choose a category. Forge gear with Sunbreak tickets."):
                                    TR("请先在道具箱启用曙光装备。","Activate Sunbreak gear at the Item Box first.");
    case RECIPES:case ASK:return TR("只消耗曙光工票，不消耗 GU 素材或金钱。","Only Sunbreak tickets are spent. GU materials and money are preserved.");
    default:return TR("装备组合只记录装备与装饰品。","Loadouts store equipment and decorations only.");
    }
}
static void main_list(const Brush *b,const Preview *v){
    const BoxMenu *m=v->m;
    const Profile *p=&v->state->profile;
    int smith=view(m)==CATEGORIES;
    unsigned first=m->trail[0].index;
    for(unsigned i=0;i<(smith?4:6);i++){
        const char *label=name(m,smith?crafts[i]:commands[i]);
        float y=180+64*i;
        ribbon(b,54,y,369,!smith&&i<2?"":label,i==first);
        if(!smith&&i<2){
            word(b,116+(i==first?10:0),y+22,155,25,CREAM,0,label);
            const char *current=i?name(m,styles[p->style]):(p->gear?TR("曙光","Sunbreak"):"GU");
            word(b,390+(i==first?10:0),y+22,109,21,GOLD,2,current);
        }
    }
    if(view(m)==STYLES||view(m)==MANAGE||view(m)==PRESETS){
        for(unsigned i=0;i<m->count;i++){
            const char *label;
            if(view(m)==STYLES)label=name(m,styles[i]);
            else if(view(m)==MANAGE)label=name(m,manage[i]);
            else label=i==4?(v->state->sandbox?TR("结束试用","End Trial"):TR("测试全解锁","Unlock Trial")):name(m,presets[i]);
            float y=180+first*64+i*64;
            ribbon(b,446,y,369,label,i==active(m));
            if(view(m)==STYLES&&i==p->style)lozenge(b,772,y+22,7,7,JADE);
        }
    }
    if(!p->granted&&view(m)==ROOT&&!first){
        window_frame(b,30,649,430,241,0);
        plaque(b,93,633,307,TR("初始装备","Starter Kit"));
        for(unsigned i=0;i<PARTS;i++)icon(b,72+i*58,737,42,v->proposed.outfit.part[i]);
        word(b,247,801,375,26,GOLD,1,TR("炎火装备与连击护石","Kamura Set & Burst Talisman"));
        word(b,247,847,373,24,CREAM,1,TR("装饰品 × 3     工票 × 5","3 Jewels    5 Tickets"));
    }
}
static void legend(const Brush *b,float *x,float y,const char *key,const char *label,float w){
    *x-=w+60;
    band(b,*x-17,y-18,w+85,39,0x0b0b0bb8u);
    badge(b,*x+25,y,key);
    word(b,*x+53,y,w,24,CREAM,0,label);
}
static void footer(const Brush *b,const Preview *v){
    const BoxMenu *m=v->m;
    enum View page=view(m);
    float x=1890;
    int dialog=page==ASK||page==OVERWRITE;
    if(!dialog&&(!m->reader||page==SKILL_LIST||page==ARMORY)){
        window_frame(b,24,933,731,135,0);
        lines(b,53,967,672,24,34,CREAM,3,guidance(b,v));
    }
    legend(b,&x,1043,"B",TR("返回","Back"),73);
    if(m->reader&&page!=SKILL_LIST){
        legend(b,&x,1043,"X",page==ARMORY?TR("状态","Status"):TR("装备详情","Equipment Info"),156);
        legend(b,&x,1043,"A",TR("技能详情","Skills"),118);
        legend(b,&x,1043,"Y",TR("GU 原页面","GU View"),159);
        legend(b,&x,1043,"ZR",TR("翻页","Next"),100);
        return;
    }
    legend(b,&x,1043,"A",page==SKILL_LIST?TR("切换","Switch"):TR("确定","Confirm"),103);
    if(dialog)return;
    if(page==SKILL_LIST){
        legend(b,&x,1043,"R",TR("切换标签","Change Tab"),154);
        if(m->count>12)legend(b,&x,1043,"<>",TR("翻页","Next"),103);
        return;
    }
    int gem=page==PICK_GEM||(page==RECIPES&&m->category==3);
    int move=page==MOVE_ROWS||page==MOVE_OPTIONS;
    if(gem)legend(b,&x,1043,"X",m->as_skill?TR("显示装饰品名","Show Jewel Names"):TR("显示技能名","Show Skill Names"),210);
    else if(v->state->profile.granted&&page!=CATEGORIES&&page!=BOOKS&&!move)
        legend(b,&x,1043,"X",TR("技能信息画面","Skill Details"),188);
    if(page==ARMORY)legend(b,&x,1043,"Y",TR("整套防具","Armor Sets"),164);
    if(page==SLOTS)legend(b,&x,1043,"Y",TR("卸下","Remove"),112);
    if(page==ROOT&&v->state->profile.granted)legend(b,&x,1043,"Y",TR("更换装备","Change Gear"),175);
    if(move)legend(b,&x,1043,"Y",TR("还原为个人设置","Follow Local Settings"),260);
    if(page==PICK_ITEM||page==ALL_ITEMS||page==SUIT||(page==RECIPES&&!gem))
        legend(b,&x,1043,"Y",m->compare?TR("关闭比较","Close Comparison"):TR("比较装备性能","Compare Gear"),204);
    x=1890;
    if(page==ARMORY||page==PICK_ITEM||page==ALL_ITEMS||page==SUIT||page==SLOT_PARTS||
       page==SLOTS||page==COMBINATIONS||page==KIT||move||(page==RECIPES&&!gem))
        legend(b,&x,999,"ZR",TR("切换显示","Next Page"),144);
    if(page==RECIPES)legend(b,&x,999,"R",TR("生产类别","Category"),153);
    if(gem&&m->count>8)legend(b,&x,999,"<>",TR("翻页","Next Page"),126);
    if(page==PICK_ITEM)legend(b,&x,999,"R",TR("切换部位","Change Part"),154);
    if(model_page(m)){
        legend(b,&x,999,"R3",TR("切换武器显示","Weapon Pose"),179);
        legend(b,&x,999,"RS",TR("旋转预览","Rotate Preview"),169);
    }
}
static void render_facility(const Facility *a,const RmHudFrame *f){
    float k=f->width/1920;
    if(f->height/1080<k)k=f->height/1080;
    Brush ctx={f,(f->width-1920*k)/2,(f->height-1080*k)/2,k,a->menu.zh};
    const Brush *b=&ctx;
    const BoxMenu *m=&a->menu;
    enum View page=view(m);
    if(page==ASK||page==OVERWRITE){
        Facility base=*a;
        if(!pop(&base.menu,&base.profile))return;
        render_facility(&base,f);
        if(page==ASK){
            char label[154];
            snprintf(label,sizeof label,TR("花费 %u 张工票生产%s？","Spend %u tickets to forge %s?"),
                     price(m->recipe),item_name(m,m->recipe));
            choose_dialog(b,m,label,TR("确认生产","Forge"));
        }else choose_dialog(b,m,TR("要覆盖已登记的装备个人组合吗？","Overwrite this equipment loadout?"),TR("确认覆盖","Overwrite"));
        if(*m->notice)word(b,960,735,600,24,CORAL,1,m->notice);
        return;
    }
    Preview s;make_preview(&s,a);
    if(!m->reader){
        int smith=m->trail[0].view==CATEGORIES;
        signboard(b,smith?TR("加工店","Smithy"):TR("道具箱","Item Box"),smith);
        bevel(b,1590,25,274,43,21,0x0a0909ffu);
        bevel(b,1593,28,268,37,18,0x7c6930ffu);
        bevel(b,1596,31,262,31,15,0x080907ffu);
        lozenge(b,1627,46,12,12,ACTIVE);lozenge(b,1627,46,6,6,0x967631ffu);
        word(b,1650,46,115,22,GOLD,0,TR("曙光工票","SB Tickets"));
        number(b,1832,46,74,24,ACTIVE,2,"%u",a->profile.tickets);
    }
    if(a->sandbox){
        bevel(b,618,25,240,48,9,0x7e1d1bf6u);
        word(b,738,48,221,23,CREAM,1,TR("试用中 · 不保存","Trial · No Save"));
    }
    switch(page){
    case ROOT:case STYLES:case MANAGE:case PRESETS:case CATEGORIES:
        if(m->reader)detail(b,&s);else main_list(b,&s);
        break;
    case ARMORY:case PICK_ITEM:case ALL_ITEMS:case SUIT:
        if(!m->reader)mannequin(b,&s);
        change_gear(b,&s);detail(b,&s);
        break;
    case SLOT_PARTS:case SLOTS:case PICK_GEM:
        decorations(b,&s);if(page!=PICK_GEM)detail(b,&s);
        break;
    case SKILL_LIST:skill_window(b,&s);break;
    case BOOKS:case MOVE_ROWS:case MOVE_OPTIONS:scroll_window(b,&s);break;
    case COMBINATIONS:case KIT:sets_window(b,&s);break;
    case RECIPES:catalog_page(b,&s);if(m->category!=3)detail(b,&s);break;
    case ASK:case OVERWRITE:break;
    }
    if(m->compare&&s.part<PARTS)compare_panel(b,&s);
    footer(b,&s);
}
