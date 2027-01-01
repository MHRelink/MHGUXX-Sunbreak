#pragma once
/* All previews are value copies. Never call GU from the render callback. */
typedef struct {
    const BoxMenu *m;
    const Facility *state;
    Profile proposed;
    Stats stats,before;
    unsigned page,part,first,previewing;
} Preview;
static void make_preview(Preview *v,const Facility *a){
    const BoxMenu *m=&a->menu;
    *v=(Preview){.m=m,.state=a,.proposed=a->profile,.part=part_of(m),.page=m->detail,.first=page_index(m)};
    v->previewing=preview(m,&v->proposed);
    Gear original=m->gear;
    if(view(m)==BROWSE||(m->depth&&m->trail[m->depth-1].view==BROWSE))
        original.piece[m->part]=m->current_piece;
    calculate(&original,&a->profile.db.outfit,&v->before);
    calculate(&m->gear,&v->proposed.db.outfit,&v->stats);
    if(a->hunt&&a->basic.live){
        v->before.attack=v->stats.attack=a->basic.attack;
        v->before.affinity=v->stats.affinity=a->basic.affinity;
        v->before.defense=v->stats.defense=a->basic.defense;
    }else{
        v->before.attack+=m->gear.extra_raw;v->stats.attack+=m->gear.extra_raw;
        v->before.defense+=m->gear.extra_def;v->stats.defense+=m->gear.extra_def;
    }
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
    word(b,x+340,361,171,24,CREAM,2,TR("GU 装备","GU Gear"));
    line_rule(b,x,380,343);
    point(b,x+6,399);
    word(b,x+24,399,146,24,CREAM,0,TR("战斗风格","Style"));
    word(b,x+340,399,175,24,CREAM,2,TR("曙光","Sunbreak"));
    line_rule(b,x,418,343);
    if(p->hp)value(b,x,454,343,TR("体力","Health"),p->hp,p->hp,"%d");
    if(p->stamina)value(b,x,492,343,TR("耐力","Stamina"),p->stamina,p->stamina,"%d");
    point(b,x+6,530);
    word(b,x+24,530,311,24,CREAM,0,TR("装备武器","Equipped Weapon"));
    word(b,x+340,568,319,24,CREAM,2,piece_name(m,&v->proposed.db.outfit,WEAPON));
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
        unsigned id=action_index(p,s,book,i);
        point(b,x+6,y);
        number(b,x+24,y,240,24,CREAM,0,TR("替换%u","Switch %u"),i+1);
        word(b,x+340,y+38,332,24,CREAM,2,s->catalog[i][id].name[!b->zh]);
        line_rule(b,x,y+57,344);
    }
    heading(b,x,684,338,TR("替换技设置","Switch Skill Settings"));
    unsigned custom=0;
    for(unsigned i=0;i<SB_ACTIONS;i++)custom+=!!selection(p,book,i);
    value(b,x,749,344,TR("已登记","Overridden"),custom,custom,"%d");
    value(b,x,787,344,TR("跟随个人设置","Local defaults"),SB_ACTIONS-custom,SB_ACTIONS-custom,"%d");
    if(v->state->hunt&&s->present&&s->active==book&&(v->state->flags&SB_OWNS))
        word(b,x+170,877,318,23,JADE,1,TR("当前使用中","Active Scroll"));
}
static void element_lines(const Brush *b,float x,float y,const Stats *s,const Stats *old){
    static const Name labels[]={{"无","None"},{"火","Fire"},{"水","Water"},{"雷","Thunder"},
        {"龙","Dragon"},{"冰","Ice"},{"毒","Poison"},{"麻痹","Paralysis"},{"睡眠","Sleep"},{"爆破","Blast"}};
    for(unsigned i=0;i<2;i++){
        unsigned id=(unsigned)s->element[i];
        if(i&&!id)break;
        point(b,x+8,y);
        word(b,x+25,y,95,24,CREAM,0,TR("属性","Element"));
        word(b,x+128,y,117,24,CREAM,0,TR(labels[id].zh,labels[id].en));
        if(id)number(b,x+342,y,88,27,delta(old->amount[i],s->amount[i]),2,"%d",s->amount[i]);
        line_rule(b,x,y+19,343);y+=38;
    }
}
static void numeric_status(const Brush *b,const Preview *v,float x){
    const Stats *s=&v->stats,*old=&v->before;
    heading(b,x,228,338,TR("攻击状态","Attack Status"));
    value(b,x,283,344,TR("攻击力","Attack"),old->attack,s->attack,"%d");
    element_lines(b,x,321,s,old);
    value(b,x,397,344,TR("会心率","Affinity"),old->affinity,s->affinity,"%d%%");
    heading(b,x,456,338,TR("防御状态","Defense Status"));
    value(b,x,511,344,TR("防御力","Defense"),old->defense,s->defense,"%d");
    resistances(b,x,549,344,s->resist,old->resist);
    if(v->state->hunt&&v->state->basic.live)
        word(b,x+169,852,321,22,GOLD,1,TR("任务中 · 当前能力值","Quest · Current Stats"));
    else {
        value(b,x,804,344,TR("武器基础攻击力","Weapon Base"),s->raw,s->raw,"%d");
        if(v->m->gear.extra_raw||v->m->gear.extra_def)
            number(b,x+169,864,329,21,DIM,1,TR("含携带加成  攻击 +%d  防御 +%d","Includes items   ATK +%d   DEF +%d"),
                   v->m->gear.extra_raw,v->m->gear.extra_def);
    }
}
static void sockets(const Brush *b,const BoxMenu *m,float x,float y,const Outfit *o,unsigned part){
    for(unsigned j=0;j<SOCKETS;j++){
        unsigned key=jewel_at(o,part,j);
        unsigned icon_id=known(key)?key:!key&&original(m,o,part,j)?NO_GEM:0;
        socket_icon(b,x+42*j,y,socket_size(o,&m->gear,part,j),icon_id,0);
    }
}
static Ink part_color(const BoxMenu *m,const Outfit *o,unsigned i){
    if(i==CHARM&&o->charm)return hue(o->charm);
    const Piece *p=m->gear.piece+i;
    return !p->series?RULE:p->rank>8?0xff8357ffu:p->rank>4?0xbe8fffffu:p->rank>2?JADE:CREAM;
}
static void item_header(const Brush *b,const BoxMenu *m,float x,float y,const Outfit *o,unsigned part){
    band(b,x,y,341,55,0x272626ffu);
    symbol(b,part,x+28,y+28,44,part_color(m,o,part));
    word(b,x+63,y+27,269,25,CREAM,0,piece_name(m,o,part));
}
static void sharpness(const Brush *b,float x,float y,const Piece *w){
    static const Ink bars[]={0xe14536ffu,0xf88933ffu,0xfdd742ffu,0x81c944ffu,0x5186d7ffu,0xf8f9ffffu,0x9944caffu};
    word(b,x,y,110,24,CREAM,0,TR("锋利度","Sharpness"));
    fill(b,x+114,y-10,226,20,0x030405ffu);
    /* GU stores cumulative color cutoffs. The upgrade field selects an
     * absolute blade length, 150 + 25 per step, with a 450-unit maximum. */
    unsigned len=w->edge<12?150+25*w->edge:450,prev=0;
    const float scale=220.f/450;
    for(unsigned i=0;i<7&&prev<len;i++){
        unsigned stop=w->sharp[i]<len?w->sharp[i]:len;
        if(stop<=prev)continue;
        fill(b,x+117+prev*scale,y-7,(stop-prev)*scale,14,bars[i]);
        prev=stop;
    }
}
static void item_info(const Brush *b,const Preview *v,float x){
    const BoxMenu *m=v->m;
    const Outfit *o=&v->proposed.db.outfit;
    unsigned i=v->part;
    const Piece *p=m->gear.piece+i;
    item_header(b,m,x,227,o,i);
    if(!p->series&&!(i==CHARM&&o->charm))return;
    point(b,x+8,313);
    word(b,x+25,313,135,24,CREAM,0,name(m,kinds[i]));
    if(i!=CHARM)number(b,x+342,313,127,25,GOLD,2,"Lv    %u",p->rank);
    else word(b,x+342,313,140,23,GOLD,2,o->charm?TR("曙光","Sunbreak"):"GU");
    line_rule(b,x,332,344);
    point(b,x+8,357);
    word(b,x+25,357,182,24,CREAM,0,TR("插槽","Slots"));
    sockets(b,m,x+236,357,o,i);
    line_rule(b,x,378,344);
    if(i==WEAPON){
        point(b,x+8,401);
        word(b,x+25,401,216,24,CREAM,0,TR("百龙装饰品插槽","Rampage Slot"));
        socket_icon(b,x+320,401,p->special,o->rampage,1);
        line_rule(b,x,420,344);
        value(b,x,451,344,TR("攻击力","Attack"),p->power,p->power,"%d");
        sharpness(b,x,498,p);
        Stats raw={0};
        for(unsigned j=0;j<2;j++){raw.element[j]=p->element[j];raw.amount[j]=p->amount[j];}
        element_lines(b,x,551,&raw,&raw);
        value(b,x,627,344,TR("会心率","Affinity"),p->affinity,p->affinity,"%d%%");
        value(b,x,665,344,TR("防御力加成","Defense Bonus"),p->bonus,p->bonus,"%+d");
        heading(b,x,722,338,TR("百龙技能","Rampage Skill"));
        if(o->rampage)skill_row(b,m,x,776,334,HELLION,1,1);
        else word(b,x+169,813,302,25,DIM,1,TR("未装备","Unequipped"));
    }else if(i!=CHARM){
        value(b,x,417,344,TR("防御力","Defense"),p->power,p->power,"%d");
        resistances(b,x,455,344,p->resist,p->resist);
        heading(b,x,672,338,TR("外观装备","Layered Armor"));
        if(p->appearance)number(b,x+169,749,320,24,BLUE,1,TR("GU 幻化    #%u","GU Layered    #%u"),p->appearance);
        else word(b,x+169,749,312,24,CREAM,1,TR("使用原装备外观","Original appearance"));
        if(p->template_id)word(b,x+169,856,312,23,GOLD,1,TR("采用部位基础技能","Default skill for this piece"));
    }else{
        heading(b,x,416,338,TR("装备技能","Equipment Skills"));
        unsigned n=0;
        for(unsigned j=1;j<SKILLS&&n<5;j++)if(v->stats.source[i][j]){
            unsigned lv=v->stats.source[i][j];
            skill_row(b,m,x,481+76*n++,337,j,lv>skills[j].cap?skills[j].cap:lv,lv);
        }
    }
}
static void detail(const Brush *b,const Preview *v){
    const BoxMenu *m=v->m;
    unsigned page=v->page;
    float x=1530;
    window_frame(b,1510,148,378,783,0);
    plaque(b,1542,130,314,page<BASIC?TR("装备详情","Equipment Info"):TR("状态","Status"));
    page_tabs(b,x+4,194,332,v->first,page_count(m));
    if(page==BASIC)basic_status(b,v,x);
    if(page==SCROLL_RED||page==SCROLL_BLUE)switch_skills(b,v,x);
    if(page==PART_INFO)item_info(b,v,x);
    if(page==HUNTER_STATS)numeric_status(b,v,x);
    if(page==GEAR_SKILLS){
        item_header(b,m,x,226,&v->proposed.db.outfit,v->part);
        heading(b,x,305,338,TR("装备技能","Equipment Skills"));
        unsigned n=0;
        for(unsigned id=1;id<SKILLS;id++){
            unsigned lv=v->stats.source[v->part][id];
            if(!lv)continue;
            if(n>=7){word(b,x+169,895,302,21,DIM,1,TR("在技能详情中查看全部","Open Skill Info for all"));break;}
            if(lv>skills[id].cap)lv=skills[id].cap;
            skill_row(b,m,x,352+76*n++,338,id,lv,lv);
        }
        if(!n)word(b,x+169,409,302,25,DIM,1,TR("没有技能","No skills"));
    }
}
