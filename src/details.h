#pragma once
/* Status and item detail share one right-hand window. The displayed outfit
 * is a value copy; comparison never sends a snapshot to a weapon client. */
typedef struct {
    const Facility *state;
    const BoxMenu *m;
    Profile proposed;
    Stats before,stats;
    unsigned page,first,part,item,preview;
} Preview;
static void make_preview(Preview *v,const Facility *a){
    const BoxMenu *m=&a->menu;
    *v=(Preview){.state=a,.m=m,.proposed=a->profile,.part=part_of(m)};
    if(!v->proposed.granted)starter(&v->proposed);
    calculate(&v->proposed.outfit,&v->before);
    v->preview=preview(m,&v->proposed);
    if(view(m)==SKILL_LIST)v->proposed.outfit=m->inspected;
    calculate(&v->proposed.outfit,&v->stats);
    v->item=v->proposed.outfit.part[v->part];
    enum View kind=view(m);
    if(kind==SUIT){v->part=HEAD;v->item=active(m);}
    if(kind==RECIPES||kind==ASK){
        v->item=kind==ASK?m->recipe:active(m);
        v->part=catalog[v->item].kind;
    }
    if(kind==PICK_GEM&&active(m))v->item=active(m);
    v->first=page_index(m);
    v->page=page_key(m,v->first);
}
static void heading(const Brush *b,float x,float y,float width,const char *label){
    bevel(b,x,y,width,31,15,0x202022fdu);
    braid(b,x+9,y+5,width-18,39,22,0x32323488u);
    word(b,x+width/2,y+14,width-32,24,GOLD,1,label);
}
static void divider(const Brush *b,float x,float y,float w,const char *title,Ink ink){
    fill(b,x,y+20,w,2,0x606065afu);
    for(unsigned i=0;i<2;i++){
        float at=x+(i?w-86:0);
        for(int j=0;j<3;j++)crest(b,at+16+j*26,y-10,16,20,0x55565abbu);
    }
    word(b,x+w/2,y+1,w-128,26,ink,1,title);
}
static Ink delta(int before,int n){return n>before?0x4aff35ffU:n<before?0xff3939ffU:CREAM;}
static void point(const Brush *b,float x,float y){
    lozenge(b,x,y,10,10,0x070707ffu);lozenge(b,x,y,8,8,CREAM);
}
static void value(const Brush *b,float x,float y,float w,const char *label,int old,int now,const char *fmt){
    point(b,x+8,y);
    word(b,x+25,y,w*.61f,24,CREAM,0,label);
    number(b,x+w-2,y,103,27,delta(old,now),2,fmt,now);
    line_rule(b,x,y+19,w);
}
static void resistances(const Brush *b,float x,float y,float w,const int *v,const int *old){
    static const Name types[]={{"火耐性","Fire Res."},{"水耐性","Water Res."},{"雷耐性","Thunder Res."},
        {"冰耐性","Ice Res."},{"龙耐性","Dragon Res."}};
    static const Ink tones[]={0xff734affu,0x67b4ffffu,0xffdf64ffu,0x8fe6edffu,0xcf76edffu};
    for(unsigned i=0;i<5;i++){
        float sy=y+38*i;
        Ink c=tones[i];
        if(i==0){disc(b,x+16,sy+4,10,c);tri(b,x+7,sy+4,x+17,sy-15,x+23,sy+2,c);lozenge(b,x+16,sy+8,4,6,0x702000ffu);}
        if(i==1){disc(b,x+16,sy+4,10,c);tri(b,x+6,sy+4,x+16,sy-14,x+26,sy+4,c);disc(b,x+13,sy+6,3,CREAM);}
        if(i==2){tri(b,x+20,sy-14,x+4,sy+4,x+16,sy+4,c);tri(b,x+14,sy-3,x+26,sy-3,x+9,sy+15,c);}
        if(i==3){lozenge(b,x+16,sy,5,14,c);lozenge(b,x+16,sy,14,5,c);lozenge(b,x+16,sy,3,3,DARK);}
        if(i==4){tri(b,x+4,sy-12,x+28,sy-2,x+11,sy+3,c);tri(b,x+6,sy+15,x+28,sy-1,x+13,sy+2,c);}
        word(b,x+35,sy,209,24,CREAM,0,TR(types[i].zh,types[i].en));
        number(b,x+w-2,sy,104,27,delta(old[i],v[i]),2,"%d",v[i]);
        line_rule(b,x,sy+19,w);
    }
}
static void page_tabs(const Brush *b,float x,float y,float w,unsigned page,unsigned pages){
    band(b,x,y-11,w,23,0x292929ceu);
    badge(b,x+47,y,"ZL");badge(b,x+w-47,y,"ZR");
    tri(b,x+5,y,x+22,y-8,x+22,y+8,CREAM);
    tri(b,x+w-5,y,x+w-22,y-8,x+w-22,y+8,CREAM);
    number(b,x+w/2,y,156,27,CREAM,1,"%u   /   %u",page+1,pages);
}
static void skill_row(const Brush *b,const BoxMenu *m,float x,float y,float w,unsigned id,
                      unsigned lv,unsigned old){
    gem_mark(b,x+14,y+18,id);
    word(b,x+38,y+18,w-41,24,CREAM,0,name(m,skills[id].name));
    levels(b,x+42,y+47,lv,skills[id].cap);
    number(b,x+w-4,y+54,94,24,delta(old,lv),2,"Lv    %u",lv);
    line_rule(b,x,y+73,w);
}
static void basic_status(const Brush *b,const Preview *v,float x){
    const Facility *a=v->state;
    const Vitals *p=&a->basic;
    const BoxMenu *m=v->m;
    heading(b,x,228,338,TR("基本状态","Basic Status"));
    point(b,x+6,283);
    word(b,x+24,283,110,24,CREAM,0,TR("名称","Name"));
    if(*p->name)word(b,x+340,283,211,24,CREAM,2,p->name);
    else number(b,x+340,283,206,24,DIM,2,TR("猎人 %u","Hunter %u"),a->profile.slot+1);
    line_rule(b,x,302,344);
    if(p->hr)value(b,x,323,343,TR("猎人等级","Hunter Rank"),p->hr,p->hr,"%d");
    else word(b,x+24,323,230,24,DIM,0,TR("猎人等级   --","Hunter Rank  --"));
    point(b,x+6,361);
    word(b,x+24,361,160,24,CREAM,0,TR("装备系统","Equipment"));
    word(b,x+340,361,171,24,CREAM,2,v->proposed.gear?TR("曙光","Sunbreak"):"GU");
    line_rule(b,x,380,343);
    point(b,x+6,399);
    word(b,x+24,399,146,24,CREAM,0,TR("战斗风格","Style"));
    word(b,x+340,399,175,24,CREAM,2,name(m,styles[v->proposed.style]));
    line_rule(b,x,418,343);
    if(p->hp)value(b,x,454,343,TR("体力","Health"),p->hp,p->hp,"%d");
    if(p->stamina)value(b,x,492,343,TR("耐力","Stamina"),p->stamina,p->stamina,"%d");
    point(b,x+6,530);
    word(b,x+24,530,311,24,CREAM,0,TR("装备武器","Equipped Weapon"));
    word(b,x+340,568,319,24,CREAM,2,item_name(m,v->proposed.outfit.part[WEAPON]));
    line_rule(b,x,587,343);
    if(!a->connected||!(a->flags&SB_EQUIPPED)||a->hunt){
        const char *note=!a->connected?TR("未连接双刀 MOD","DB mod not connected"):
            !(a->flags&SB_EQUIPPED)?TR("请在 GU 装备双刀","Equip Dual Blades in GU"):
            TR("任务中 · 配装已锁定","Locked for this quest");
        word(b,x+169,847,318,23,GOLD,1,note);
    }
}
static void switch_skills(const Brush *b,const Preview *v,float x){
    const Scrolls *s=&v->state->scrolls;
    const Profile *p=&v->proposed;
    unsigned book=v->page==SCROLL_BLUE;
    heading(b,x,228,338,book?TR("迅速切换之书【苍】","Blue Swap Scroll"):
                                  TR("迅速切换之书【朱】","Red Swap Scroll"));
    lozenge(b,x+25,243,11,13,book?BLUE:CORAL);
    if(!s->present)word(b,x+169,342,321,24,DIM,1,TR("无替换技信息","No switch skill data"));
    else for(unsigned i=0;i<SB_ACTIONS;i++){
        float y=282+i*76;
        unsigned id=p->style==SUNBREAK||view(v->m)==MOVE_ROWS||view(v->m)==MOVE_OPTIONS?
                    action_index(p,s,book,i):s->local[book][i];
        point(b,x+6,y);
        number(b,x+24,y,240,24,CREAM,0,TR("替换%u","Switch %u"),i+1);
        word(b,x+340,y+38,332,24,CREAM,2,s->catalog[i][id].name[!b->zh]);
        line_rule(b,x,y+57,344);
    }
    heading(b,x,684,338,TR("系列耐性值加成","Set Resistance Bonus"));
    unsigned counts[6]={0},best=0;
    for(unsigned j=HEAD;j<=LEGS;j++){
        unsigned n=++counts[catalog[p->outfit.part[j]].family];
        if(n>best)best=n;
    }
    for(unsigned i=3;i<=5;i++){
        float y=739+38*(i-3);
        number(b,x+1,y,340,23,best>=i?CREAM:0x858585ffu,0,
            TR("%u部位装备时  全耐性值+%u","%u pieces     All Res. +%u"),i,i-2);
        line_rule(b,x,y+18,341);
    }
    if(v->state->hunt&&s->present&&s->active==book&&(v->state->flags&SB_OWNS))
        word(b,x+170,877,318,23,JADE,1,TR("当前使用中","Active Scroll"));
}
static void numeric_status(const Brush *b,const Preview *v,float x){
    const Stats *s=&v->stats,*old=&v->before;
    heading(b,x,228,338,TR("攻击状态","Attack Status"));
    value(b,x,283,344,TR("攻击力","Attack"),old->attack,s->attack,"%d");
    point(b,x+8,321);
    word(b,x+25,321,126,24,CREAM,0,TR("属性","Element"));
    word(b,x+160,321,158,24,CREAM,0,TR("无","None"));
    line_rule(b,x,341,343);
    value(b,x,397,344,TR("会心率","Affinity"),old->affinity,s->affinity,"%d%%");
    heading(b,x,456,338,TR("防御状态","Defense Status"));
    value(b,x,511,344,TR("防御力","Defense"),old->defense,s->defense,"%d");
    resistances(b,x,549,344,s->resist,old->resist);
}
static void sockets(const Brush *b,float x,float y,const Outfit *o,unsigned part){
    const Item *item=catalog+o->part[part];
    for(unsigned i=0;i<3;i++)socket_icon(b,x+i*41,y,item->hole[i],o->gem[part][i],0);
    if(!part)socket_icon(b,x+133,y,item->special,o->rampage,1);
}
static void item_header(const Brush *b,const BoxMenu *m,float x,float y,unsigned k){
    bevel(b,x,y,338,34,16,0x202022f5u);
    braid(b,x+5,y+5,323,38,24,0x3b3b3b77u);
    lozenge(b,x+24,y+16,27,27,0x39393bffu);
    lozenge(b,x+24,y+16,25,25,0x141417ffu);
    icon(b,x+24,y+16,31,k);
    word(b,x+53,y+15,278,24,GOLD,0,item_name(m,k));
}
static void sharpness(const Brush *b,float x,float y,unsigned key){
    const Ink colors[]={0xef2614ffu,0xf78213ffu,0xffea48ffu,0x31db50ffu,0x3479eaffu,CREAM,0xc65feaffu};
    bevel(b,x-13,y-14,192,30,13,0x49494affu);
    bevel(b,x-8,y-10,179,22,10,0x151516ffu);
    for(int i=0;i<7;i++){
        float w=blades[key].sharp[i]*.39f;
        fill(b,x,y-6,w,10,colors[i]);
        x+=w;
    }
}
static void slot_line(const Brush *b,const Outfit *o,unsigned part,float x,float y){
    point(b,x+8,y);
    word(b,x+25,y,159,24,CREAM,0,TR("插槽","Slots"));
    const Item *i=catalog+o->part[part];
    for(unsigned j=0;j<3;j++){
        float xx=x+222+j*48;
        if(i->hole[j])socket_icon(b,xx,y,i->hole[j],o->gem[part][j],0);
        else fill(b,xx-16,y-1,32,3,CREAM);
    }
    line_rule(b,x,y+19,344);
}
static void item_info(const Brush *b,const Preview *v,float x){
    const BoxMenu *m=v->m;
    const Item *g=catalog+v->item;
    unsigned part=g->kind;
    const Item *old=part<PARTS?catalog+v->state->profile.outfit.part[part]:g;
    const Outfit *o=&v->proposed.outfit;
    item_header(b,m,x,228,v->item);
    unsigned rare=rarity(v->item);
    if(rare)number(b,x+340,285,180,25,hue(v->item),2,"RARE %u",rare);
    line_rule(b,x,302,343);
    if(part>=JEWEL){
        heading(b,x,338,338,TR("所需插槽","Required Slot"));
        socket_icon(b,x+33,413,g->special,v->item,part==RAMPAGE);
        number(b,x+79,410,205,28,GOLD,0,"Lv %u",g->special);
        heading(b,x,465,338,TR("装备技能","Equipment Skills"));
        skill_row(b,m,x,518,338,g->skill[0].id,g->skill[0].level,g->skill[0].level);
        return;
    }
    if(part==WEAPON){
        unsigned prev=v->state->profile.outfit.part[WEAPON];
        value(b,x,322,343,TR("攻击力","Attack"),old->power,g->power,"%d");
        point(b,x+8,360);
        word(b,x+25,360,230,24,CREAM,0,TR("锋利度","Sharpness"));
        sharpness(b,x+167,395,v->item);
        line_rule(b,x,418,341);
        point(b,x+8,435);
        word(b,x+25,435,126,24,CREAM,0,TR("属性","Element"));
        word(b,x+186,435,140,24,CREAM,0,TR("无","None"));
        line_rule(b,x,454,342);
        value(b,x,511,343,TR("会心率","Affinity"),old->affinity,g->affinity,"%d%%");
        value(b,x,549,343,TR("防御力加成","Defense Bonus"),blades[prev].defense,blades[v->item].defense,"%d");
        slot_line(b,o,part,x,587);
        point(b,x+8,626);
        word(b,x+25,626,181,24,CREAM,0,TR("百龙装饰品","Rampage Slot"));
        socket_icon(b,x+222,626,g->special,o->rampage,1);
        line_rule(b,x,645,343);
        word(b,x+169,879,326,21,DIM,1,TR("战斗时沿用 GU 锋利度","Combat uses GU sharpness"));
    }else if(part==CHARM){
        slot_line(b,o,part,x,322);
        heading(b,x,387,338,TR("装备技能","Equipment Skills"));
        for(unsigned j=0;j<4&&g->skill[j].id;j++)
            skill_row(b,m,x,438+j*76,338,g->skill[j].id,g->skill[j].level,g->skill[j].level);
    }else{
        value(b,x,322,344,"Lv",1,1,"%d");
        value(b,x,360,344,TR("防御力","Defense"),old->power,g->power,"%d");
        slot_line(b,o,part,x,398);
        int now[5],prev[5];
        for(int i=0;i<5;i++){now[i]=family[g->family].resist[i];prev[i]=family[old->family].resist[i];}
        resistances(b,x,436,344,now,prev);
    }
}
static unsigned granted_level(unsigned key,unsigned id){
    unsigned amount=0;
    for(unsigned i=0;i<4&&key;i++)if(catalog[key].skill[i].id==id)amount+=catalog[key].skill[i].level;
    return amount;
}
static unsigned part_level(const Outfit *o,unsigned part,unsigned id){
    unsigned n=granted_level(o->part[part],id);
    if(part==WEAPON)n+=granted_level(o->rampage,id);
    for(unsigned j=0;j<SOCKETS;j++)n+=granted_level(o->gem[part][j],id);
    return n;
}
static void detail(const Brush *b,const Preview *v){
    const BoxMenu *m=v->m;
    unsigned page=v->page;
    const Outfit *o=&v->proposed.outfit;
    float x=1530;
    window_frame(b,1510,148,378,783,0);
    plaque(b,1542,130,314,page<BASIC?TR("装备详情","Equipment Info"):TR("状态","Status"));
    page_tabs(b,x+4,194,332,v->first,page_count(m));
    if(page==BASIC){basic_status(b,v,x);return;}
    if(page==SCROLL_RED||page==SCROLL_BLUE){switch_skills(b,v,x);return;}
    if(page==PART_INFO){item_info(b,v,x);return;}
    if(page==HUNTER_STATS){numeric_status(b,v,x);return;}
    if(page==GEAR_SKILLS){
        item_header(b,m,x,226,v->item);
        heading(b,x,305,338,TR("装备技能","Equipment Skills"));
        unsigned n=0;
        for(unsigned id=1;id<SKILLS;id++){
            unsigned lv=v->part<PARTS&&catalog[v->item].kind<PARTS?part_level(o,v->part,id):
                                 granted_level(v->item,id);
            if(lv){
                if(lv>skills[id].cap)lv=skills[id].cap;
                skill_row(b,m,x,352+76*n++,338,id,lv,lv);
            }
        }
        if(!n)word(b,x+169,409,302,25,DIM,1,TR("没有技能","No skills"));
        return;
    }
}
static void compare_panel(const Brush *b,const Preview *v){
    Preview old=*v;
    old.item=v->state->profile.outfit.part[v->part];
    old.proposed=v->state->profile;old.stats=v->before;
    Brush left=*b;
    left.x-=377*b->k;
    fill(b,1138,151,370,770,0x010101f8u);
    detail(&left,&old);
}
