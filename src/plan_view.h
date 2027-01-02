#pragma once
/* The frame owns rendering. No guest access from here. */
enum { PLAN_TEXTURES=7 };
static atomic_int tex[PLAN_TEXTURES];
static void atlas(const Brush *b,int t,float x,float y,float w,float h,
                  int u,int v,int uw,int vh,Ink c){
    if(!tex[t]||!b->f->image)return;
    float tw=t==2||t==4||t==6?512:256,th=t==4||t==6?1024:t==5?256:512;
    b->f->image(tex[t],b->x+b->k*x,b->y+b->k*y,b->x+b->k*(x+w),b->y+b->k*(y+h),
        (u+.5f)/tw,(v+.5f)/th,(u+uw-.5f)/tw,(v+vh-.5f)/th,c);
}
static const char *pn(const Brush *b,const Entry *e){
    return !e->id?TR("未装备","None"):b->zh?e->name.zh:e->name.en;
}
static const char *ps(const Brush *b,unsigned id){
    return b->zh?planSkills[id].name.zh:planSkills[id].name.en;
}
static void plan_badge(const Brush *b,unsigned p,float x,float y,float size){
    static const int pos[][2]={{144,144},{0,0},{48,0},{96,0},{144,0},{192,0},
        {0,48},{192,240},{144,240},{240,240}};
    atlas(b,p>=8?4:1,x,y,size,size,pos[p][0],pos[p][1],48,48,
          p==0?0xffb0baff:p==6?JADE:p>=8?BLUE:0xf4d3ffff);
}
static void item_badge(const Brush *b,const Entry *e,int x,int y,int size){
    if(e->part!=NORMAL){plan_badge(b,e->part,x,y,size);return;}
    if(e->size==4)atlas(b,6,x,y,size,size,0,0,48,48,GOLD);
    else atlas(b,4,x,y,size,size,192+(e->size-1)*48,288,48,48,BLUE);
}
static void box_frame(const Brush *b,int x,int y,int w,int h,const char *title){
    fill(b,x,y,w,h,0x060506bbu);
    atlas(b,2,x+5,y+5,w-10,h-10,358,236,151,201,0x211e29ad);
    edge(b,x+6,y+6,w-12,h-12,1,0x987833ff);
    for(int i=0;i<4;i++){
        int l=i&1,r=i>>1;
        atlas(b,3,x+(l?w:0),y+(r?h:0),l?-56:56,r?-56:56,2,1,35,35,0xffffffff);
    }
    float cx=x+w*.5f;
    atlas(b,3,cx-204,y-18,408,44,3,72,134,24,0xffffffff);
    word(b,cx,y+3,318,26,CREAM,1,title);
}
static void bar(const Brush *b,int x,int y,int w,int h,int active_row){
    fill(b,x,y,w,h,active_row?0x997649e8:0x44404364);
    if(active_row){
        atlas(b,0,x,y,24,h,36,315,20,65,0xffffffff);
        atlas(b,0,x+w,y,-24,h,36,315,20,65,0xffffffff);
        edge(b,x+3,y+1,w-6,h-2,2,GOLD);
    }
}
static void plan_slots(const Brush *b,const Entry *e,int x,int y,const Plan *p){
    for(int j=0;j<3;j++)if(e->holes[j]){
        unsigned lv=e->holes[j];
        unsigned k=p&&e->part<7?p->gem[e->part][j]:0;
        if(k)item_badge(b,items+k,x+45*j,y-3,32);
        else if(lv==4)atlas(b,5,x+45*j,y,31,27,2,29,33,29,0xffffffff);
        else atlas(b,0,x+45*j,y,31,27,69,301+(lv-1)*28,29,24,0xffffffff);
        number(b,x+45*j+30,y+16,14,19,lv==4?GOLD:CREAM,0,"%u",lv);
    }
    if(e->special)number(b,x+153,y+17,137,20,p&&p->ramp?JADE:CORAL,0,p&&p->ramp?TR("百龙 %d +","Rampage %d +"):TR("百龙 %d","Rampage %d"),e->special);
}
static void plan_row(const Brush *b,int y,const char *label,int value,int old,int percent){
    word(b,1436,y,242,25,CREAM,0,label);
    number(b,1815,y,137,26,value>old?JADE:value<old?CORAL:CREAM,2,percent?"%d%%":"%d",value);
}
static const char *ramp_label(const Brush *b,int effect){
    switch(effect){
    case ELEMBANE:return TR("属性肉质 ≥25 时属性 ×1.15","Element ×1.15 at zone 25+");
    case ANTI_WYVERN:return TR("龙种特效 · 物理 ×1.05","Wyverns · Raw ×1.05");
    case ANTI_AERIAL:return TR("空栖特效 · 物理 ×1.05","Aerial · Raw ×1.05");
    case ANTI_AQUATIC:return TR("水栖特效 · 物理 ×1.05","Aquatic · Raw ×1.05");
    case ANTI_SMALL:return TR("小型特效 · 物理 ×1.5","Small monsters · Raw ×1.5");
    case ANTI_BEAST:return TR("牙兽特效 · 物理 ×1.05","Fanged beasts · Raw ×1.05");
    case BRUTAL:return TR("负会心时概率增伤","Chance on negative crit");
    case RAGING:return TR("鬼人激化 · 曙光双刀","Hellion · Dual Blades");
    case VALSTRAX:return TR("龙气活性时龙属性 +20%","Dragonheart · Dragon +20%");
    case DAORA:return TR("连续命中提升会心率","Successive hits boost affinity");
    case IBUSHI:return TR("鸣神防具提升防御力","Narwa armor boosts defense");
    case NARWA:return TR("风卷防具提升会心率","Ibushi armor boosts affinity");
    case GROWTH:return TR("每五分钟提升攻防","ATK/DEF every 5 min");
    default:return TR("仅预览","Preview only");
    }
}
static void plan_detail(const Brush *b,const Entry *e,const Stats *s,const Stats *old){
    box_frame(b,1380,149,492,837,TR("装备详情","Equipment Info"));
    if(e->id)item_badge(b,e,1424,203,60);
    word(b,1505,232,326,29,GOLD,0,pn(b,e));
    if(e->part<=6)plan_slots(b,e,1436,280,NULL);
    if(e->part>=1&&e->part<=5)
        number(b,1815,298,98,21,JADE,2,"Lv %d",e->level);
    if(e->id&&e->part<=5)word(b,1814,183,160,19,0xf7a6caff,2,"RARE 10");
    if(e->id&&e->part==0){
        const Ink color[]={0xff4545ff,0xff952cff,0xffdc36ff,JADE,BLUE,CREAM,0xbb81eeff};
        BladeGauge g=make_gauge(e->sharp,e->takumi,s->level[22]);
        int x=1435;
        fill(b,x,336,348,13,0x15130fff);
        for(unsigned i=0;i<7;i++){
            int end=1435+(int)(g.ends[i]*87/100);
            if(end>x)fill(b,x,336,end-x,13,color[i]);
            x=end;
        }
        number(b,1435,363,362,19,CREAM,0,TR("斩味 %u   匠 Lv%u","Sharpness %u   Handicraft Lv%u"),g.cap,s->level[22]);
    }
    plan_row(b,398,TR("攻击力","Attack"),s->attack,old->attack,0);
    plan_row(b,442,TR("会心率","Affinity"),s->affinity,old->affinity,1);
    plan_row(b,486,TR("防御力","Defense"),s->defense,old->defense,0);
    const char *el[]={"",TR("火","Fire"),TR("水","Water"),TR("雷","Thunder"),TR("冰","Ice"),
        TR("龙","Dragon"),TR("毒","Poison"),TR("睡眠","Sleep"),TR("麻痹","Paralysis"),TR("爆破","Blast")};
    for(int j=0;j<2;j++)if(s->element[j]>0&&s->element[j]<10)
        number(b,1440+194*j,537,184,24,BLUE,0,"%s  %d",el[s->element[j]],s->amount[j]);
    for(int j=0;j<5;j++)number(b,1436+j*79,595,76,19,s->resist[j]<0?CORAL:CREAM,0,
        "%s%+d",el[j+1],s->resist[j]);
    word(b,1436,662,380,24,GOLD,0,e->part==7?TR("强化上限","Buff limits"):TR("装备技能","Equipment Skills"));
    if(e->part==7){
        const char *n[]={TR("体力","Health"),TR("耐力","Stamina"),TR("攻击","Attack"),TR("防御","Defense")};
        for(int j=0;j<4;j++)number(b,1436,723+j*49,350,23,CREAM,0,"%s    +%d",n[j],e->limits[j]);
    }
    for(int j=0;j<5;j++)if(e->skills[j].id){
        word(b,1436,720+j*48,285,24,CREAM,0,ps(b,e->skills[j].id));
        number(b,1815,720+j*48,88,24,JADE,2,"Lv %u",e->skills[j].level);
    }
    if(e->part==RAMP)word(b,1436,724,370,24,JADE,0,ramp_label(b,e->effect));
}
/* Wrapped UTF-8 lines are emitted by the local data builder. */
static void skill_lines(const Brush *b,Name pair,int y,int height,int size){
    const char *text=b->zh?pair.zh:pair.en;
    unsigned lines=1;
    for(const char *p=text;*p;p++)if(*p=='\n')lines++;
    int step=height/(int)lines;
    if(step>size+9)step=size+9;
    if(size>step-3)size=step-3;
    char line[256];
    while(*text){
        size_t len=strcspn(text,"\n");
        if(len>=sizeof line)break;
        memcpy(line,text,len);line[len]=0;
        word(b,1428,y+step/2,394,size,CREAM,0,line);
        y+=step;text+=len;
        if(*text)text++;
    }
}
static void skill_panel(const Brush *b,const Planner *m,const Stats *s,const Stats *old,unsigned id){
    box_frame(b,1380,149,492,837,TR("技能详情","Skill Info"));
    unsigned level=s->level[id],cap=planSkills[id].cap,rank=m->rank?m->rank:level;
    word(b,1428,233,285,31,GOLD,0,ps(b,id));
    number(b,1822,233,99,25,level>old->level[id]?JADE:CREAM,2,"Lv %u",level);
    for(unsigned j=0;j<cap;j++){
        int x=1428+55*j;
        fill(b,x,278,48,21,j<level?GOLD:DARK);
        edge(b,x,278,48,21,2,j+1==rank?ACTIVE:BRASS);
        if(j+1==rank)fill(b,x,304,48,4,ACTIVE);
    }
    skill_lines(b,planText[id][0],333,220,23);
    fill(b,1426,561,400,1,RULE);
    number(b,1428,602,390,24,BLUE,0,TR("合计 %u    等级 %u    上限 %u","Total %u    Level %u    Max %u"),
           s->total[id],level,cap);
    bar(b,1425,658,402,56,1);
    number(b,1626,686,352,26,CREAM,1,"<    Lv %u / %u    >",rank,cap);
    skill_lines(b,planText[id][rank],745,172,24);
    word(b,1626,937,390,21,rank==level?JADE:DIM,1,
         rank!=level?TR("等级预览","Level preview"):
         skill_route(b,s,id));
}
static void hunt_status(const Brush *b,const Stats *s,const Vitals *v){
    box_frame(b,606,149,748,837,TR("能力值","Status"));
    if(!v->live){
        word(b,980,540,600,30,DIM,1,TR("等待猎人数据","Waiting for hunter stats"));
        return;
    }
    number(b,655,235,308,27,JADE,0,TR("体力上限   %u","Max HP   %u"),v->hp);
    number(b,1000,235,298,27,GOLD,0,TR("耐力上限   %u","Max Stamina   %u"),v->stamina);
    fill(b,655,265,295,8,DARK);fill(b,1000,265,295,8,DARK);
    fill(b,655,265,v->hp>150?295:v->hp*295/150,8,JADE);
    fill(b,1000,265,v->stamina>150?295:v->stamina*295/150,8,GOLD);
    word(b,1098,319,158,23,GOLD,2,TR("配装","Loadout"));
    word(b,1292,319,161,23,ACTIVE,2,TR("任务中","Current"));
    const char *label[]={TR("攻击力","Attack"),TR("会心率","Affinity"),TR("防御力","Defense"),
        TR("火耐性","Fire Res."),TR("水耐性","Water Res."),TR("雷耐性","Thunder Res."),
        TR("冰耐性","Ice Res."),TR("龙耐性","Dragon Res.")};
    const int baseValues[]={s->attack,s->affinity,s->defense};
    const int liveValues[]={v->attack,v->affinity,v->defense};
    for(unsigned i=0;i<8;i++){
        int a=i<3?baseValues[i]:s->resist[i-3],c=i<3?liveValues[i]:v->resist[i-3];
        int y=354+65*i;
        bar(b,640,y,680,59,0);
        word(b,663,y+29,290,25,CREAM,0,label[i]);
        const char *fmt=i==1?"%d%%":i>=3?"%+d":"%d";
        number(b,1098,y+29,150,25,DIM,2,fmt,a);
        number(b,1292,y+29,150,28,c>a?JADE:c<a?CORAL:CREAM,2,fmt,c);
    }
    const char *el[]={TR("无","None"),TR("火","Fire"),TR("水","Water"),TR("雷","Thunder"),
        TR("冰","Ice"),TR("龙","Dragon"),TR("毒","Poison"),TR("睡眠","Sleep"),
        TR("麻痹","Paralysis"),TR("爆破","Blast")};
    word(b,663,917,188,24,GOLD,0,TR("当前属性","Element"));
    for(unsigned j=0;j<2;j++){
        unsigned type=v->element[j];
        if(type&&type<10)number(b,860+j*235,917,208,25,BLUE,0,"%s  %d",el[type],v->amount[j]);
        else if(!j)word(b,860,917,210,25,DIM,0,el[0]);
    }
}
static void hunt_sockets(const Brush *b,const Plan *p,unsigned part){
    box_frame(b,606,149,748,837,TR("装饰品","Decorations"));
    unsigned n=0;
    for(unsigned j=0;j<4;j++){
        unsigned lv=room(p,part,j);
        if(!lv)continue;
        unsigned k=j==3?p->ramp:p->gem[part][j];
        const Entry *e=items+k;
        int y=215+185*n++;
        bar(b,638,y,682,169,0);
        number(b,665,y+43,177,24,j==3?CORAL:GOLD,0,j==3?TR("百龙 %u","Rampage %u"):TR("插槽 %u","Slot %u"),lv);
        if(k)item_badge(b,e,838,y+13,56);
        word(b,908,y+43,377,26,CREAM,0,k?pn(b,e):TR("空","Empty"));
        if(k&&j==3)word(b,670,y+115,602,24,JADE,0,ramp_label(b,e->effect));
        for(unsigned i=0;i<2&&e->skills[i].id;i++)
            number(b,670,y+95+41*i,590,23,BLUE,0,"%s    Lv %u",ps(b,e->skills[i].id),e->skills[i].level);
    }
    if(!n)word(b,980,536,600,28,DIM,1,TR("无装饰品插槽","No decoration slots"));
}
static void build_notes(const Brush *b,unsigned row,const Stats *stats){
    const char *tips[][3]={
        {TR("先破坏部位，再集中攻击该部位。","Break a part, then focus attacks there."),
         TR("吸血累计 50 / 150 点进入两档强化。","Drain 50 / 150 HP for the two stages."),
         TR("满血仍然累计，每档维持 30 秒。","Full HP counts. Each stage lasts 30 s.")},
        {TR("苍书维持红血，体力达 60% 时奋斗满档。","Blue scroll: keep 60% HP for full Strife."),
         TR("活力剂让钢壳回复加快，受击后及时切书。","Immunizer speeds healing. Swap after a hit."),
         TR("追打破坏部位，体力过低时切回朱书。","Target broken parts. Swap to red at low HP.")},
        {TR("苍书命中大型怪物 40 次后切朱书。","Land 40 large-monster hits on blue, then swap."),
         TR("蓄满前停手 10 秒，命中数清零。","A 10 s gap resets an incomplete charge."),
         TR("朱书把正耐性转为属性，防御耐性归零。","Red converts positive resists and sets them to 0.")}
    };
    if(row>=PRIMORDIAL_SETS)return;
    fill(b,638,508,684,358,0x121725a8);
    word(b,668,552,617,27,GOLD,0,TR("配装要点","Build notes"));
    number(b,668,610,617,25,JADE,0,TR("破坏王 %u    气血 %u    气血觉醒 %u","Partbreaker %u   Blood Rite %u   Awakening %u"),
           stats->level[81],stats->level[112],stats->level[144]);
    for(unsigned i=0;i<3;i++)word(b,668,685+58*i,617,25,CREAM,0,tips[row][i]);
}
static void plan_draw(const Planner *m,const RmHudFrame *f,unsigned zh,const Vitals *live){
    float k=f->width/1920.f;if(f->height/1080.f<k)k=f->height/1080.f;
    Brush ctx={f,(f->width-1920*k)/2,(f->height-1080*k)/2,k,zh};
    const Brush *b=&ctx;
    unsigned page=m->page;
    Plan p=plan_preview(m);
    Stats stats,old;plan_stats(&p,&stats);plan_stats(&m->file.live,&old);
    fill(b,0,0,1920,1080,0x00000042);
    atlas(b,2,24,12,573,92,65,1,282,70,0xffffffff);
    plan_badge(b,0,53,30,54);
    word(b,132,57,400,36,CREAM,0,live?TR("曙光双刀","Sunbreak DB"):TR("更换装备","Change Equipment"));
    const char *status=live?TR("任务中 · 配装已锁定","On quest · Loadout locked"):m->readonly?TR("记录只读 · 双刀独立运行","Read only · Standalone"):
        !m->file.revision?TR("尚未保存 · 双刀独立运行","No saved gear · Standalone"):
        TR("曙光双刀 · 出发时锁定已保存配装","Dual Blades · Saved gear locks at departure");
    word(b,1868,57,1100,28,GOLD,2,status);
    const char *parts[]={TR("双刀","Dual Blades"),TR("头部","Head"),TR("身体","Chest"),TR("腕部","Arms"),
        TR("腰部","Waist"),TR("脚部","Legs"),TR("护石","Talisman"),TR("花链","Petalace")};
    box_frame(b,48,149,535,837,TR("装备一览","Equipped"));
    for(unsigned i=0;i<8;i++){
        int y=196+95*i;const Entry *e=items+p.part[i];
        bar(b,77,y,478,89,m->part==i);
        plan_badge(b,i,96,y+11,62);
        word(b,175,y+30,345,27,CREAM,0,pn(b,e));
        if(e->id)plan_slots(b,e,175,y+47,&p);
        word(b,534,y+66,95,18,GOLD,2,parts[i]);
    }
    const Entry *focus=items+p.part[m->part];
    unsigned selectedSkill=0;
    if(live&&page==PART_LIST)hunt_status(b,&stats,live);
    else if(live&&page==SOCKET_LIST)hunt_sockets(b,&p,m->part);
    else if(page==PART_LIST||page==SUMMARY){
        box_frame(b,606,149,748,837,TR("技能等级明细","Skill Details"));
        unsigned ids[SKILLS],n=collect_skills(&stats,ids);
        unsigned start=page?m->offset/12*12:0;
        if(page==SUMMARY&&m->offset<n)selectedSkill=ids[m->offset];
        if(start>=n)start=n?(n-1)/12*12:0;
        for(unsigned j=0;j<7;j++)plan_badge(b,j,932+j*43,196,40);
        for(unsigned i=start;i<n&&i<start+12;i++){
            unsigned id=ids[i];int y=254+(i-start)*54;
            bar(b,640,y,676,49,id==selectedSkill);
            word(b,659,y+19,264,22,CREAM,0,ps(b,id));
            for(unsigned j=0;j<planSkills[id].cap;j++){
                int x=660+30*j;
                fill(b,x,y+36,25,7,j<stats.level[id]?GOLD:DARK);
                edge(b,x,y+36,25,7,1,BRASS);
            }
            for(unsigned j=0;j<7;j++)if(stats.source[j][id])
                number(b,952+j*43,y+25,40,22,JADE,1,"%u",stats.source[j][id]);
            number(b,1306,y+25,52,20,stats.total[id]>stats.level[id]?CORAL:GOLD,2,
                   "%u/%u",stats.level[id],planSkills[id].cap);
        }
        if(!n)word(b,980,480,580,29,DIM,1,live?TR("无技能","No skills"):TR("按 A 选择装备","Select equipment with A"));
        number(b,980,941,270,22,CREAM,1,"%u / %u",1+start/12,n?1+(n-1)/12:1);
    }else{
        box_frame(b,606,149,748,837,page==PRESETS?
            (m->cursor>=USER_SETS?TR("原初双刀 · 推荐配装","Primordial DB · Builds"):TR("装备个人组合","Loadouts")):
            page==ITEM_LIST?parts[m->part]:TR("装卸装饰品","Set Decorations"));
        unsigned start=m->cursor/8*8,n=page==PRESETS?TOTAL_SETS:m->count;
        for(unsigned i=start;i<n&&i<start+8;i++){
            int y=210+(i-start)*86;
            bar(b,637,y,686,77,i==m->cursor);
            if(page==PRESETS&&i>=USER_SETS){
                const char *names[]={TR("气血觉醒","Blood Awakening"),TR("狂化 · 奋斗","Berserk · Strife"),TR("龙气转换 · 激昂","Conversion · Furious")};
                const char *books[]={TR("朱书","Red"),TR("苍书","Blue"),TR("苍 → 朱","Blue → Red")};
                word(b,674,y+39,421,27,CREAM,0,names[i-USER_SETS]);
                word(b,1280,y+39,168,24,GOLD,2,books[i-USER_SETS]);
                continue;
            }
            if(page==PRESETS){
                number(b,680,y+39,153,24,GOLD,0,TR("组合 %02u","Set %02u"),i+1);
                word(b,857,y+39,427,26,CREAM,0,m->file.mask>>i&1?pn(b,items+m->file.sets[i].part[0]):TR("空","Empty"));
                continue;
            }
            unsigned a=m->choices[i],slot=page==SOCKET_LIST;
            unsigned key=slot?*gem_ref(&p,m->part,a):a;
            const Entry *e=items+key;
            if(i==m->cursor&&page!=ITEM_LIST&&key)focus=e;
            if(slot)number(b,666,y+39,152,22,a==3?CORAL:GOLD,0,a==3?TR("百龙 %u","Rampage %u"):TR("插槽 %u","Slot %u"),room(&p,m->part,a));
            int x=slot?847:668;
            if(key)item_badge(b,e,x,y+11,54);
            word(b,x+76,y+39,slot?365:340,27,CREAM,0,pn(b,e));
            if(!slot&&key)plan_slots(b,e,1090,y+23,NULL);
        }
        if(page==GEM_LIST){
            if(m->filter)number(b,659,939,210,22,GOLD,0,TR("珠子等级 %u","Jewel Lv %u"),m->filter);
            else word(b,659,939,210,22,GOLD,0,TR("全部等级","All levels"));
        }
        if(page==PRESETS&&m->cursor>=USER_SETS){
            Plan candidate;
            if(primordial(m->cursor-USER_SETS,&candidate))
                build_notes(b,m->cursor-USER_SETS,&stats);
            else word(b,980,552,617,26,CORAL,1,TR("缺少配装数据","Missing gear"));
            if(m->luna_challenge)
                word(b,680,894,607,24,CORAL,0,TR("冰狼龙劫血挑战    开启","Lunagaron Bloodblight    On"));
            else word(b,680,894,607,24,DIM,0,TR("冰狼龙劫血挑战    关闭","Lunagaron Bloodblight    Off"));
        }
        if(page==ITEM_LIST)word(b,659,939,210,22,GOLD,0,!m->sorted?TR("编号顺序","ID order"):
            !m->part?TR("攻击力","Attack"):m->part==6?TR("技能等级","Skill level"):
            m->part==7?TR("体力","Health"):TR("防御力","Defense"));
        if(page==GEM_LIST||page==ITEM_LIST)
            number(b,1300,939,152,22,DIM,2,"%u / %u",m->cursor+1,n);
        number(b,980,939,250,23,CREAM,1,"<    %u / %u    >",m->cursor/8+1,(n+7)/8);
    }
    if(selectedSkill)skill_panel(b,m,&stats,&old,selectedSkill);
    else plan_detail(b,focus,&stats,&old);
    if(m->confirm){
        fill(b,0,0,1920,1080,0x00000095);
        fill(b,560,397,800,275,DARK);
        box_frame(b,560,397,800,275,TR("个人组合","Loadouts"));
        if(m->confirm==4){
            word(b,960,495,730,27,CREAM,1,m->luna_challenge?
                 TR("关闭冰狼龙劫血挑战？","Disable Lunagaron Bloodblight?"):
                 TR("冰狼龙的直接攻击将施加劫血。开启挑战？","Enable Bloodblight on direct hits from Lunagaron?"));
            word(b,960,543,730,23,DIM,1,TR("仅本角色本次游戏有效，不会替换配装。","This session and character only. Gear stays unchanged."));
        }else if(m->confirm==3)
            word(b,960,512,724,29,CREAM,1,TR("替换当前配装？已登记组合将保留","Replace current gear? Saved sets will stay."));
        else number(b,960,512,712,32,CREAM,1,m->confirm==2?
               TR("删除组合 %02u？","Delete loadout %02u?"):
               TR("用当前配装覆盖组合 %02u？","Overwrite loadout %02u with current gear?"),m->cursor+1);
        word(b,960,604,680,27,GOLD,1,TR("A 确认       B 取消","A Confirm       B Cancel"));
    }
    fill(b,0,1009,1920,71,0x090908ef);
    const char *help[]={TR("A  更换装备     X  装饰品     Y  个人组合     ZR  技能     B  返回","A Change   X Jewels   Y Loadouts   ZR Skills   B Back"),
        TR("Y 排序    左右 翻页    L / R 部位    X 技能    A 确定    B 返回","Y Sort    Left/Right Page    L/R Part    X Skills    A Confirm    B Back"),
        TR("A  选择插槽       B  返回","A Select slot    B Back"),TR("Y 等级筛选    左右 翻页    X 技能    A 确定    B 返回","Y Filter    Left/Right Page    X Skills    A Confirm    B Back"),
        TR("上下 技能    左右 等级    ZL/ZR 翻页    A 当前等级    B 返回","Up/Down Skill    Left/Right Level    ZL/ZR Page    A Current    B Back"),
        m->cursor>=USER_SETS?
        TR("左右 个人组合    X 劫血挑战    ZR 技能    A 应用    B 返回","Left/Right My sets    X Bloodblight    ZR Skills    A Apply    B Back"):
        TR("左右 推荐配装    Y 登记或覆盖    X 删除    ZR 技能    A 应用    B 返回","Left/Right Builds   Y Save   X Delete   ZR Skills   A Apply   B Back")};
    if(live){
        const char *hint=page==SUMMARY?
            TR("上下 技能    左右 等级    ZL/ZR 翻页    A 当前等级    Y 原版    B 返回",
               "Up/Down Skill    Left/Right Level    ZL/ZR Page    A Current    Y GU    B Back"):
            TR("上下 部位    X 能力值 / 装饰品    A 技能明细    Y 原版    B 返回",
               "Up/Down Part    X Status / Decorations    A Skills    Y GU    B Back");
        word(b,57,1043,1800,25,CREAM,0,hint);
        return;
    }
    const char *notice[]={"",TR("已保存","Saved"),TR("保存失败","Save failed"),TR("没有插槽","No slots"),TR("组合为空","Empty set"),TR("缺少配装数据","Missing gear"),TR("推荐配装只读","Preset locked")};
    word(b,57,1043,1460,25,CREAM,0,m->confirm?"":help[page]);
    word(b,1854,1043,316,23,m->readonly||m->notice>1?CORAL:JADE,2,m->readonly?TR("只读","Read only"):notice[m->notice]);
}
