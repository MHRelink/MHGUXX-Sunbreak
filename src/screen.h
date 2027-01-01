/* Original RM drawings in 1920 x 1080 Sunbreak menu coordinates. */
#pragma once
#include "paint.h"
#include "symbols.h"
#include "details.h"
#include "skills.h"
#include "equipment.h"
#include "production.h"
#include "scrolls.h"
#include "sets.h"
static const char *guidance(const Brush *b,const Preview *v){
    const BoxMenu *m=v->m;
    if(*m->notice)return m->notice;
    if(m->reader&&view(m)!=SKILL_LIST)
        return view(m)==ROOT?TR("查看状态。左右切换页面。","Use Left / Right to change status pages."):
            TR("上下选择部位，左右查看装备与能力值。","Up / Down selects a piece. Left / Right changes pages.");
    switch(view(m)){
    case ROOT:
        switch(active(m)){
        case 0:return TR("查看当前装备及其在曙光风格下的能力值。","Check your GU equipment and Sunbreak stats.");
        case 1:return TR("预览装备箱里的双刀和防具，比较能力值及技能。","Preview your Dual Blades and armor. Compare stats and skills.");
        case 2:return TR("为当前装备安装装饰品。保留 GU 原有装饰品。","Set decorations for Sunbreak. GU decorations stay in place.");
        case 3:return TR("选择曙光护石，或使用当前的 GU 护石。","Choose a Sunbreak talisman or keep your GU talisman.");
        case 4:return TR("变更迅速切换之书【朱】和【苍】的替换技。","Customize switch skills on both scrolls.");
        case 5:return TR("登记护石、装饰品及替换技。使用时需装备对应的 GU 装备。","Store talisman, jewels and scrolls for matching GU equipment.");
        case 6:return TR("查看所有技能的等级、效果和来源。","Check skill levels, effects and sources.");
        default:return TR("试用时解锁全部护石和装饰品，结束后恢复。","Try all accessories. Ending the trial restores the previous loadout.");
        }
    case ARMORY:return TR("选择部位查看装备箱，或选择护石更换曙光护石。","Browse your equipment by part, or select the talisman row to change talismans.");
    case BROWSE:return TR("按 A 在 GU 装备箱定位，按 B 取消预览。","Press A to locate this piece in GU and confirm there. B cancels preview.");
    case SLOT_PARTS:return TR("选择要装卸装饰品的装备。","Select equipment to manage its decorations.");
    case SLOTS:return TR("选择插槽。红色边框为百龙装饰品插槽。","Choose a slot. Red slots take Rampage Decorations.");
    case PICK_GEM:return TR("仅显示可装入的装饰品。蓝色为 GU 原有装饰品。","Only compatible jewels are listed. Blue denotes a GU jewel.");
    case PICK_CHARM:return TR("更换护石会卸下该护石上的曙光装饰品。","Changing talisman removes its Sunbreak decorations.");
    case SKILL_LIST:return TR("查看技能详情或各部位提供的技能等级。","View effects or see each piece's contribution.");
    case CATEGORIES:return TR("选择要生产的装备类别。","Choose a category to forge.");
    case RECIPES:return TR("选择要生产的装备。原珠仅用于确认生产条件。","Choose an accessory to forge. GU jewels are kept.");
    case COMBINATIONS:return TR("按 A 使用组合，按 Y 登记当前配装。","Press A to apply, or Y to register this build.");
    case BOOKS:return TR("选择要变更的迅速切换之书。","Choose a Swap Scroll.");
    case MOVE_ROWS:case MOVE_OPTIONS:return TR("选择替换技。按 Y 恢复跟随双刀个人设置。","Choose a switch skill. Y follows standalone settings.");
    default:return "";
    }
}
static void main_list(const Brush *b,const Preview *v){
    const BoxMenu *m=v->m;
    int smith=view(m)==CATEGORIES;
    for(unsigned i=0;i<m->count;i++){
        const char *label=name(m,smith?crafts[i]:commands[i]);
        if(!smith&&i==7&&v->state->sandbox)label=TR("结束试用","End Trial");
        ribbon(b,54,180+64*i,396,label,i==active(m));
    }
    detail(b,v);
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
    if(!m->reader||page!=ROOT){
        window_frame(b,24,933,731,135,0);
        lines(b,53,967,672,24,34,CREAM,3,guidance(b,v));
    }
    legend(b,&x,1043,"B",TR("返回","Back"),84);
    if(m->reader&&page!=SKILL_LIST){
        legend(b,&x,1043,"X",page==ARMORY?TR("状态","Status"):TR("装备详情","Equipment Info"),174);
        legend(b,&x,1043,"A",TR("技能详情","Skills"),118);
        legend(b,&x,1043,"Y",TR("GU 原页面","GU View"),159);
        legend(b,&x,1043,"ZR",TR("翻页","Next"),100);
        return;
    }
    legend(b,&x,1043,"A",page==SKILL_LIST?TR("切换","Switch"):TR("确定","Confirm"),113);
    float y=1890;
    if(page==SKILL_LIST){
        if(m->inspect_part<PARTS)legend(b,&x,1043,"R",TR("切换标签","Change Tab"),154);
        if(m->reader)legend(b,&x,1043,"Y",TR("GU 原页面","GU View"),159);
    }else{
        int move=page==MOVE_ROWS||page==MOVE_OPTIONS;
        if(page!=CATEGORIES&&page!=BOOKS&&!move)
            legend(b,&x,1043,"X",TR("技能详情","Skill Details"),164);
        if(page==RECIPES||page==PICK_GEM)
            legend(b,&x,1043,"Y",m->as_skill?TR("显示名称","Show Names"):TR("显示技能名","Show Skills"),171);
        if(page==SLOTS)legend(b,&x,1043,"Y",TR("恢复默认","Reset Slot"),145);
        if(page==COMBINATIONS)legend(b,&x,1043,"Y",TR("登记","Register"),133);
        if(move)legend(b,&x,1043,"Y",TR("还原为个人设置","Follow Local Settings"),260);
        legend(b,&y,999,"ZR",TR("切换显示","Next Page"),144);
        if(page==BROWSE)legend(b,&y,999,"R",TR("切换部位","Change Part"),167);
        if(page==RECIPES)legend(b,&y,999,"R",TR("生产类别","Category"),153);
    }
    if(m->count>page_rows(m))legend(b,&y,999,"<>",TR("翻页","Next Page"),126);
}
static void render_facility(const Facility *a,const RmHudFrame *f){
    float k=f->width/1920.f;
    if(f->height/1080.f<k)k=f->height/1080.f;
    Brush ctx={f,(f->width-1920*k)/2,(f->height-1080*k)/2,k,a->menu.zh};
    const Brush *b=&ctx;
    const BoxMenu *m=&a->menu;
    enum View page=view(m);
    if(page==ASK||page==OVERWRITE){
        Facility copy=*a;
        if(!pop(&copy.menu,&copy.profile))return;
        render_facility(&copy,f);
        if(page==ASK){
            char label[154];
            snprintf(label,sizeof label,TR("要生产%s吗？","Forge %s?"),item_name(m,m->recipe));
            choose_dialog(b,m,label,TR("确认生产","Forge"));
        }else choose_dialog(b,m,TR("要覆盖已登记的装备个人组合吗？","Overwrite this equipment loadout?"),TR("确认覆盖","Overwrite"));
        return;
    }
    Preview s;make_preview(&s,a);
    if(!m->reader){
        int smith=m->trail[0].view==CATEGORIES;
        signboard(b,smith?TR("加工店","Smithy"):TR("道具箱","Item Box"),smith);
        bevel(b,1550,25,314,43,21,0x0a0909ffu);
        bevel(b,1553,28,308,37,18,0x7c6930ffu);
        bevel(b,1556,31,302,31,15,0x080907ffu);
        symbol(b,WEAPON,1591,46,28,ACTIVE);
        word(b,1628,46,209,22,GOLD,0,TR("曙光 · 双刀","Sunbreak · Dual Blades"));
    }
    if(a->sandbox){
        bevel(b,618,25,240,48,9,0x7e1d1bf6u);
        word(b,738,48,221,23,CREAM,1,TR("试用中 · 不保存","Trial · No Save"));
    }
    switch(page){
    case ROOT:case CATEGORIES:
        if(m->reader)detail(b,&s);else main_list(b,&s);
        break;
    case BROWSE:inventory(b,&s);break;
    case ARMORY:equipment_list(b,&s,24,1);detail(b,&s);break;
    case SLOT_PARTS:case SLOTS:case PICK_GEM:case PICK_CHARM:decorations(b,&s);break;
    case SKILL_LIST:skill_window(b,&s);break;
    case BOOKS:case MOVE_ROWS:case MOVE_OPTIONS:scroll_window(b,&s);break;
    case COMBINATIONS:sets_window(b,&s);break;
    case RECIPES:catalog_page(b,&s);break;
    case ASK:case OVERWRITE:break;
    }
    footer(b,&s);
}
