#pragma once
#include "ranks.h"
/* X opens a full two-tab skill window. Each source column includes jewels
 * on that part, so capped levels remain traceable to the contributing slots. */
static const char *effect_line(const Brush *b,unsigned id,unsigned rank,char *out,size_t size){
    static const unsigned inc[]={0,3,6,9,7,8,9,10};
    static const unsigned pct[]={0,0,0,0,5,6,8,10};
    static const unsigned aff[]={0,5,10,15,20,25,30,40};
    switch(id){
    case 1:
        if(pct[rank])snprintf(out,size,TR("攻击力 +%u%%，额外 +%u","Attack +%u%% and +%u"),pct[rank],inc[rank]);
        else snprintf(out,size,TR("攻击力 +%u","Attack +%u"),inc[rank]);
        break;
    case 2:snprintf(out,size,TR("怪物发怒时攻击力 +%u，会心率 +%u%%","Enraged monster grants +%u attack and +%u%% affinity"),
                    4*rank,(unsigned[]){0,3,5,7,10,15}[rank]);break;
    case 3:snprintf(out,size,TR("体力全满时攻击力 +%u","Attack +%u at full health"),(unsigned[]){0,5,10,20}[rank]);break;
    case 9:snprintf(out,size,TR("发动时会心率 +%u%%，耐力消耗减少 %u%%","Active: affinity +%u%%, stamina cost -%u%%"),10*rank,rank<3?30:50);break;
    case 8:snprintf(out,size,TR("攻击弱点时会心率 +%u%%","Weak points gain +%u%% affinity"),weak_bonus(rank));break;
    case 13:case 14:case 15:case 16:case 17:
        snprintf(out,size,TR("对应属性值 +%u%%，额外 +%u","Element +%u%% and +%u"),
            (unsigned[]){0,0,0,5,10,20}[rank],(unsigned[]){0,2,3,4,4,4}[rank]);break;
    case 56:
        if(rank<=2){snprintf(out,size,TR("防御力 +%u","Defense +%u"),rank*5);break;}
        if(rank<=3){snprintf(out,size,TR("防御力 +5%%，额外 +10","Defense +5%% and +10"));break;}
        snprintf(out,size,TR("防御 +%u%% +%u  全耐性 +%u","DEF +%u%% +%u  All Res. +%u"),
            (unsigned[]){0,0,0,5,5,8,8,10}[rank],(unsigned[]){0,5,10,10,20,20,35,35}[rank],
            (unsigned[]){0,0,0,0,3,3,5,5}[rank]);break;
    case 67:case 68:case 69:case 70:case 71:
        snprintf(out,size,TR("对应耐性 +%u，防御 +%u","Resistance +%u, defense +%u"),
             (unsigned[]){0,6,12,20}[rank],rank==3?10u:0u);break;
    case 6:snprintf(out,size,TR("会心率 +%u%%","Affinity +%u%%"),aff[rank]);break;
#ifdef SB_PLANNER
    case 18:case 19:case 20:case 21:
        snprintf(out,size,TR("对应异常累积值 +%u%%，额外 +%u","Status buildup +%u%% and +%u"),
            (unsigned)status_pct[rank],(unsigned)status_flat[rank]);break;
    case 100:
        if(rank==1)return TR("鬼火鸟效果未接入","Spiribirds unavailable");
        if(rank==2)return TR("风压无效（GU 高阶）","Windproof (GU high tier)");
        return TR("风压无效，双刀施毒时间延长","Windproof and longer blade poison");
    case 113:
        snprintf(out,size,TR("每秒消耗 1，朱书属性 +%u～%u，苍书攻击 +%u～%u","−1 HP/s. Red element +%u–%u, Blue attack +%u–%u"),
            (unsigned[]){0,5,7,10}[rank],(unsigned[]){0,12,15,20}[rank],10+5*rank,20+5*rank);break;
    case 115:
        snprintf(out,size,TR("朱书攻 +%u 防 −%u，苍书属性 +%u%% 耐性 −%u","Red ATK +%u DEF −%u, Blue element +%u%% res −%u"),
            5+10*rank,25+25*rank,(unsigned[]){0,5,10,20}[rank],(unsigned[]){0,10,25,50}[rank]);break;
    case 125:
        snprintf(out,size,TR("目标中毒或麻痹时攻击 +%u，会心 +%u%%","Poisoned or paralyzed foe: +%u attack, +%u%% affinity"),
                 rank==3?15u:10u,10u*(rank-1));break;
    case 134:
        snprintf(out,size,TR("精准回避后 %u 秒必定累积异常","Guaranteed buildup for %u s after a perfect evade"),
                 (unsigned[]){0,5,8,12}[rank]);break;
    case 136:
        snprintf(out,size,TR("累积异常的命中物理伤害 +%u%%","Raw damage +%u%% on buildup hits"),
            (unsigned[]){0,10,15,20}[rank]);break;
#endif
    case 22:snprintf(out,size,TR("按武器上限延长斩味，最多 +%u","Extends sharpness by up to %u"),10*rank);break;
    case 85:snprintf(out,size,TR("缩短磨刀动作，目标 %u 次","Sharpen in %u cycles"),4-rank);break;
    case 12:snprintf(out,size,TR("正会心时 %u%% 概率不消耗斩味","Critical hits save sharpness %u%% of the time"),(unsigned[]){0,20,40,80}[rank]);break;
    case 23:snprintf(out,size,TR("%u%% 概率不消耗斩味","%u%% chance to save sharpness"),(unsigned[]){0,10,25,50}[rank]);break;
    case 25:snprintf(out,size,TR("完成磨刀后 %u 秒内不消耗斩味","Preserves sharpness for %u s after sharpening"),30*rank);break;
    case HELLION:return TR("鬼人化时会心率 +20%，斩味消耗加倍","Demon Mode adds 20% affinity and doubles sharpness cost");
    case 31:return rank==1?TR("略微延长鬼人强化","Slightly extends Archdemon Mode"):rank==2?
        TR("延长鬼人强化","Extends Archdemon Mode"):TR("大幅延长鬼人强化","Greatly extends Archdemon Mode");
    case 104:return rank==1?TR("延长野生翔虫的使用时间","Wild Wirebugs last longer"):rank==2?
        TR("加快受身后的翔虫回复","Faster recovery after Wirefall"):TR("加快地面上的翔虫回复","Faster Wirebug recovery on the ground");
    case 114:snprintf(out,size,TR("朱书防御 +%u，全耐性 +%u，蓄满切苍书耐力不减 %u 秒","Red: +%u defense, +%u resists. Charged blue: free stamina for %us"),10*rank,(unsigned[]){0,5,10,20}[rank],30*rank);break;
    case 141:snprintf(out,size,TR("朱书转化正耐性总和的 %u%%，苍书命中 40 次全耐性再 +%u","Red converts %u%% of positive resists. 40 blue hits add %u to each"),rank==3?25:15,rank==1?10:15);break;
    case 117:return TR("感染 120 秒未克服，发病 90 秒不留红血","Fail after 120s: no recoverable HP for 90s");
    case 120:snprintf(out,size,TR("精准回避后攻击力 +%u","Attack +%u after a perfect evade"),(unsigned[]){0,10,15,30}[rank]);break;
    case 122:return rank==1?TR("疾替迎击减伤约七成，抵抗击退","Timed swap reduces damage and knockback"):TR("疾替成功时自动后撤并回复翔虫","A timed swap evades and restores Wirebug recovery");
    case 128:snprintf(out,size,TR("精准回避时有 %u%% 概率回复斩味","Perfect evade has %u%% chance to restore sharpness"),25+25*rank);break;
    case 131:snprintf(out,size,TR("连续命中五次，攻击 +%u，属性 +%u","After five hits, attack +%u and element +%u"),
                     (unsigned[]){0,10,12,15}[rank],(unsigned[]){0,6,8,12}[rank]);break;
    case 137:snprintf(out,size,TR("苍书将体力转为红血，每秒消耗 %u","Blue scroll drains %u red HP per second"),4-rank);break;
    case 138:return rank==1?TR("铁虫丝技后回虫加快","Silkbinds speed Wirebug recovery"):rank==2?
        TR("进一步加快回虫","Faster Wirebug recovery"):TR("回虫速度提升至最高","Maximum Wirebug recovery bonus");
    case 145:return rank<3?TR("红血时提升会心率与属性","Red health boosts affinity and element"):
                             TR("红血达六成时不消耗耐力","At 60% red health, stamina costs are removed");
    default:return preview_rank(b,id,rank,out,size);
    }
    return out;
}
static const char *skill_route(const Brush *b,const Stats *stats,unsigned id){
#ifdef SB_PLANNER
    if(id==113||id==115)return TR("按当前书结算，需要双刀 v2.6","Per scroll with DB v2.6");
    if(id==125||id==134)return TR("需要曙光双刀 v2.5","Requires DB v2.5");
    if(id==100)return stats->level[id]<2?TR("鬼火鸟未接入","No Spiribirds"):TR("GU 风压与施毒判定","GU wind and poison");
    if(id==136)return TR("仅限本次命中累积异常","Only on status buildup hits");
    if(id>=18&&id<=21)return TR("按左右手分别计入面板","Included per blade");
    if(id==22)return TR("按武器斩味表扩展","Weapon-specific extension");
    if(id==85)return TR("使用砥石时生效","When using a whetstone");
    if(id==12)return TR("正会心时判定斩味免耗","Save sharpness on positive crits");
    if(id==23)return TR("消耗斩味时判定免耗","Chance to prevent sharpness loss");
    if(id==25)return TR("完成磨刀后锁定斩味","Protect after sharpening");
    if(id==11||id==130)return TR("按本次命中属性结算","Per-hit elemental damage");
    if(id==5)return TR("龙气、属性异常、毒、裂伤、爆破","Dragonheart, blights, poison, bleed, blast");
    if(id==116)return TR("属性异常、毒、裂伤、爆破解除","Blights, poison, bleed, blast");
    if(id==4)return TR("可恢复红血或苍书狂化时生效","Recoverable red HP or blue Berserk");
    if(id==10||id==91||id==103)return TR("满足条件时生效","Conditional effect");
    if(id==111)return TR("雷、龙属性与防具技能","Thunder, dragon and armor ranks");
    if(id==109||id==110)return TR("仅计入属性耐性","Resistance only");
    if(id==139||id==142||id==143)return TR("曙光双刀 v2.8 结算","Requires DB v2.8");
    if(id==81)return TR("仅增加部位破坏积蓄","Part damage only");
    if(id==132)return TR("曙光双刀 v3.4 结算","Requires DB v3.4");
    if(id==112||id==144)return TR("曙光双刀 v3.2 结算","Requires DB v3.2");
    if(id==58||id==59)return TR("曙光双刀 v2.7 结算","Requires DB v2.7");
    if(id==101&&stats->level[id]==4)return TR("水冰强化、持续回复、GU 耐暑","Water, ice, healing and GU Heat Cancel");
    if(id==101&&stats->level[id]>=3)return TR("水冰强化、活力剂加速回复","Water, ice, Immunizer regen");
    if(id==101||id==102)return TR("仅计入属性与累积值","Element or buildup only");
#endif
    if(id==114||id==141)return TR("曙光双刀 v3.0 战斗结算","DB v3.0 in combat");
    if(id==9||id==117||id==122)return TR("曙光双刀 v2.9 结算","Requires DB v2.9");
    if(blade_skill_id(id))return TR("曙光双刀","SB Dual Blades");
    if(direct(id))return id==2||id==3||id==7||id==8?
        TR("满足条件时生效","Conditional effect"):TR("已计入能力值","Included in stats");
    int tier=bridged(stats,id);
    if(tier>0)return TR("按 GU 对应技能生效","GU equivalent active");
    if(tier<0)return TR("未达到 GU 对应等级","Below GU effect threshold");
    return TR("仅计算等级","Preview only");
}
static const char *implementation(const Brush *b,const Preview *v,unsigned id){
    return skill_route(b,&v->stats,id);
}
static unsigned skill_amount(const Preview *v,unsigned id){
    if(v->m->one_part&&v->m->inspect_part<PARTS){
        unsigned n=v->stats.source[v->m->inspect_part][id];
        return n>skills[id].cap?skills[id].cap:n;
    }
    return v->stats.level[id];
}
static void ranks(const Brush *b,const Preview *v,unsigned id,unsigned level){
    float x=1530;
    window_frame(b,1510,148,378,783,0);
    plaque(b,1542,130,314,TR("技能详情","Skill Details"));
    if(!id){
        lozenge(b,x+169,531,86,86,0x272727ffu);
        lozenge(b,x+169,531,66,66,0x030303ffu);
        word(b,x+169,531,114,23,DIM,1,TR("无信息","No info"));
        return;
    }
    heading(b,x,193,338,name(v->m,skills[id].name));
    unsigned cap=skills[id].cap;
    float step=cap<=3?189:cap<=5?126:91;
    for(unsigned i=1;i<=cap;i++){
        float y=245+step*(i-1);
        char tmp[156];
        Ink color=level==i?0x57fc43ffu:CREAM;
        fill(b,x,y-6,340,2,0x646565aau);
        number(b,x+6,y+20,136,24,color,0,"Lv       %u",i);
        lines(b,x+6,y+52,329,cap>5?20:24,31,color,cap>5?1:cap>3?2:4,effect_line(b,id,i,tmp,sizeof tmp));
    }
    fill(b,x,239+cap*step,340,2,0x646565aau);
    if(cap<=5)word(b,x+170,890,329,22,GOLD,1,implementation(b,v,id));
}
static void skill_window(const Brush *b,const Preview *v){
    const BoxMenu *m=v->m;
    const Stats *s=&v->stats;
    unsigned k=active(m),idx=index_of(m);
    unsigned start=idx/12*12;
    float x=475;
    window_frame(b,x,147,1038,784,1);
    tab_pair(b,x+273,104,505,m->inspect_part<PARTS?TR("装备的技能","Equipment Skills"):TR("技能内容","Skill Info"),
            TR("全身的技能","All Skills"),m->inspect_part<PARTS?!m->one_part:m->breakdown);
    divider(b,x+267,196,506,m->breakdown?TR("技能等级明细","Skill Level Details"):TR("技能内容","Skill Info"),GOLD);
    band(b,x+25,246,376,38,0x2a2929f6u);
    word(b,x+206,264,302,24,GOLD,1,TR("发动技能","Active Skills"));
    if(m->breakdown){
        for(unsigned j=0;j<PARTS;j++){
            float dx=x+426+j*85;
            lozenge(b,dx,263,37,37,0x5c5b59ffu);
            lozenge(b,dx,263,35,35,0x212124ffu);
            symbol(b,j,dx,263,43,CREAM);
        }
    }else fill(b,x+414,243,2,649,0x78787890u);
    for(unsigned r=0;r<12&&start+r<m->count;r++){
        unsigned i=start+r,id=m->choice[i];
        float y=309+49*r;
        float width=m->breakdown?968:366;
        if(idx==i)selected(b,x+26,y,width,46);
        gem_mark(b,x+53,y+23,id);
        word(b,x+79,y+22,m->breakdown?289:208,24,CREAM,0,name(m,skills[id].name));
        if(!m->breakdown)number(b,x+368,y+23,76,24,CREAM,2,"Lv   %u",skill_amount(v,id));
        else for(unsigned j=0;j<PARTS;j++){
            unsigned n=v->stats.source[j][id];
            float at=x+426+j*85;
            fill(b,at-42,y+4,2,37,0x777263aau);
            if(n)number(b,at,y+22,65,25,CREAM,1,"%u",n);
        }
        line_rule(b,x+27,y+47,width);
    }
    if(!m->breakdown){
        char text[156];
        unsigned lv=skill_amount(v,k);
        lines(b,x+476,335,471,26,37,CREAM,5,effect_line(b,k,lv,text,sizeof text));
        word(b,x+476,625,468,23,GOLD,0,implementation(b,v,k));
        number(b,x+477,721,469,23,CREAM,0,TR("防具 %u    护石 %u    装饰品 %u","Armor %u   Talisman %u   Jewels %u"),
               s->armor[k],s->charm[k],s->gems[k]);
        if(s->total[k]>s->level[k])number(b,x+477,844,464,23,GOLD,0,
            TR("超过技能上限  +%u","Over the level cap by %u"),s->total[k]-s->level[k]);
        levels(b,x+481,772,s->level[k],skills[k].cap);
        number(b,x+934,781,190,24,CREAM,2,"Lv %u / %u",s->level[k],skills[k].cap);
    }
    if(m->count>12)number(b,x+518,905,110,20,CREAM,1,"%u / %u",idx/12+1,(m->count+11)/12);
    ranks(b,v,k,skill_amount(v,k));
}
